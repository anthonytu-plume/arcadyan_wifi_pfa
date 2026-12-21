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
#include "drv_ldpc_ldpc_ag.h"
bdmf_error_t ag_drv_ldpc_ldpc_soft_reset_set(const ldpc_ldpc_soft_reset *ldpc_soft_reset)
{
    uint32_t reg_ldpc_soft_reset=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_soft_reset)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ldpc_soft_reset->ldpc_stats_rst_n >= _1BITS_MAX_VAL_) ||
       (ldpc_soft_reset->wanh_ldpc_enc_rst_n >= _1BITS_MAX_VAL_) ||
       (ldpc_soft_reset->wanh_ldpc_dec_rst_n >= _1BITS_MAX_VAL_) ||
       (ldpc_soft_reset->wanx_ldpc_enc_rst_n >= _1BITS_MAX_VAL_) ||
       (ldpc_soft_reset->wanx_ldpc_dec_rst_n >= _1BITS_MAX_VAL_) ||
       (ldpc_soft_reset->itu_ldpc_enc_rst_n >= _1BITS_MAX_VAL_) ||
       (ldpc_soft_reset->itu_ldpc_dec_rst_n >= _1BITS_MAX_VAL_) ||
       (ldpc_soft_reset->ieee_ldpc_enc_rst_n >= _1BITS_MAX_VAL_) ||
       (ldpc_soft_reset->ieee_ldpc_dec_rst_n >= _1BITS_MAX_VAL_) ||
       (ldpc_soft_reset->ldpc_cwb_rst_n >= _1BITS_MAX_VAL_) ||
       (ldpc_soft_reset->ldpc_encoder_rst_n >= _1BITS_MAX_VAL_) ||
       (ldpc_soft_reset->ldpc_decoder_rst_n >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_soft_reset = RU_FIELD_SET(0, LDPC, LDPC_SOFT_RESET, LDPC_STATS_RST_N, reg_ldpc_soft_reset, ldpc_soft_reset->ldpc_stats_rst_n);
    reg_ldpc_soft_reset = RU_FIELD_SET(0, LDPC, LDPC_SOFT_RESET, WANH_LDPC_ENC_RST_N, reg_ldpc_soft_reset, ldpc_soft_reset->wanh_ldpc_enc_rst_n);
    reg_ldpc_soft_reset = RU_FIELD_SET(0, LDPC, LDPC_SOFT_RESET, WANH_LDPC_DEC_RST_N, reg_ldpc_soft_reset, ldpc_soft_reset->wanh_ldpc_dec_rst_n);
    reg_ldpc_soft_reset = RU_FIELD_SET(0, LDPC, LDPC_SOFT_RESET, WANX_LDPC_ENC_RST_N, reg_ldpc_soft_reset, ldpc_soft_reset->wanx_ldpc_enc_rst_n);
    reg_ldpc_soft_reset = RU_FIELD_SET(0, LDPC, LDPC_SOFT_RESET, WANX_LDPC_DEC_RST_N, reg_ldpc_soft_reset, ldpc_soft_reset->wanx_ldpc_dec_rst_n);
    reg_ldpc_soft_reset = RU_FIELD_SET(0, LDPC, LDPC_SOFT_RESET, ITU_LDPC_ENC_RST_N, reg_ldpc_soft_reset, ldpc_soft_reset->itu_ldpc_enc_rst_n);
    reg_ldpc_soft_reset = RU_FIELD_SET(0, LDPC, LDPC_SOFT_RESET, ITU_LDPC_DEC_RST_N, reg_ldpc_soft_reset, ldpc_soft_reset->itu_ldpc_dec_rst_n);
    reg_ldpc_soft_reset = RU_FIELD_SET(0, LDPC, LDPC_SOFT_RESET, IEEE_LDPC_ENC_RST_N, reg_ldpc_soft_reset, ldpc_soft_reset->ieee_ldpc_enc_rst_n);
    reg_ldpc_soft_reset = RU_FIELD_SET(0, LDPC, LDPC_SOFT_RESET, IEEE_LDPC_DEC_RST_N, reg_ldpc_soft_reset, ldpc_soft_reset->ieee_ldpc_dec_rst_n);
    reg_ldpc_soft_reset = RU_FIELD_SET(0, LDPC, LDPC_SOFT_RESET, LDPC_CWB_RST_N, reg_ldpc_soft_reset, ldpc_soft_reset->ldpc_cwb_rst_n);
    reg_ldpc_soft_reset = RU_FIELD_SET(0, LDPC, LDPC_SOFT_RESET, LDPC_ENCODER_RST_N, reg_ldpc_soft_reset, ldpc_soft_reset->ldpc_encoder_rst_n);
    reg_ldpc_soft_reset = RU_FIELD_SET(0, LDPC, LDPC_SOFT_RESET, LDPC_DECODER_RST_N, reg_ldpc_soft_reset, ldpc_soft_reset->ldpc_decoder_rst_n);

    RU_REG_WRITE(0, LDPC, LDPC_SOFT_RESET, reg_ldpc_soft_reset);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_soft_reset_get(ldpc_ldpc_soft_reset *ldpc_soft_reset)
{
    uint32_t reg_ldpc_soft_reset=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_soft_reset)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_SOFT_RESET, reg_ldpc_soft_reset);

    ldpc_soft_reset->ldpc_stats_rst_n = RU_FIELD_GET(0, LDPC, LDPC_SOFT_RESET, LDPC_STATS_RST_N, reg_ldpc_soft_reset);
    ldpc_soft_reset->wanh_ldpc_enc_rst_n = RU_FIELD_GET(0, LDPC, LDPC_SOFT_RESET, WANH_LDPC_ENC_RST_N, reg_ldpc_soft_reset);
    ldpc_soft_reset->wanh_ldpc_dec_rst_n = RU_FIELD_GET(0, LDPC, LDPC_SOFT_RESET, WANH_LDPC_DEC_RST_N, reg_ldpc_soft_reset);
    ldpc_soft_reset->wanx_ldpc_enc_rst_n = RU_FIELD_GET(0, LDPC, LDPC_SOFT_RESET, WANX_LDPC_ENC_RST_N, reg_ldpc_soft_reset);
    ldpc_soft_reset->wanx_ldpc_dec_rst_n = RU_FIELD_GET(0, LDPC, LDPC_SOFT_RESET, WANX_LDPC_DEC_RST_N, reg_ldpc_soft_reset);
    ldpc_soft_reset->itu_ldpc_enc_rst_n = RU_FIELD_GET(0, LDPC, LDPC_SOFT_RESET, ITU_LDPC_ENC_RST_N, reg_ldpc_soft_reset);
    ldpc_soft_reset->itu_ldpc_dec_rst_n = RU_FIELD_GET(0, LDPC, LDPC_SOFT_RESET, ITU_LDPC_DEC_RST_N, reg_ldpc_soft_reset);
    ldpc_soft_reset->ieee_ldpc_enc_rst_n = RU_FIELD_GET(0, LDPC, LDPC_SOFT_RESET, IEEE_LDPC_ENC_RST_N, reg_ldpc_soft_reset);
    ldpc_soft_reset->ieee_ldpc_dec_rst_n = RU_FIELD_GET(0, LDPC, LDPC_SOFT_RESET, IEEE_LDPC_DEC_RST_N, reg_ldpc_soft_reset);
    ldpc_soft_reset->ldpc_cwb_rst_n = RU_FIELD_GET(0, LDPC, LDPC_SOFT_RESET, LDPC_CWB_RST_N, reg_ldpc_soft_reset);
    ldpc_soft_reset->ldpc_encoder_rst_n = RU_FIELD_GET(0, LDPC, LDPC_SOFT_RESET, LDPC_ENCODER_RST_N, reg_ldpc_soft_reset);
    ldpc_soft_reset->ldpc_decoder_rst_n = RU_FIELD_GET(0, LDPC, LDPC_SOFT_RESET, LDPC_DECODER_RST_N, reg_ldpc_soft_reset);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_int_set(const ldpc_ldpc_int *ldpc_int)
{
    uint32_t reg_ldpc_int=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_int)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ldpc_int->int_ldpc_aeth_prbs_mode_sync_lost_0 >= _1BITS_MAX_VAL_) ||
       (ldpc_int->dev_err_intr >= _1BITS_MAX_VAL_) ||
       (ldpc_int->int_ldpc_decoder_1 >= _1BITS_MAX_VAL_) ||
       (ldpc_int->int_ldpc_decoder_0 >= _1BITS_MAX_VAL_) ||
       (ldpc_int->int_cwb_buffer_ovrn_3 >= _1BITS_MAX_VAL_) ||
       (ldpc_int->int_cwb_buffer_ovrn_2 >= _1BITS_MAX_VAL_) ||
       (ldpc_int->int_cwb_buffer_ovrn_1 >= _1BITS_MAX_VAL_) ||
       (ldpc_int->int_cwb_buffer_ovrn_0 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_int = RU_FIELD_SET(0, LDPC, LDPC_INT, INT_LDPC_AETH_PRBS_MODE_SYNC_LOST_0, reg_ldpc_int, ldpc_int->int_ldpc_aeth_prbs_mode_sync_lost_0);
    reg_ldpc_int = RU_FIELD_SET(0, LDPC, LDPC_INT, DEV_ERR_INTR, reg_ldpc_int, ldpc_int->dev_err_intr);
    reg_ldpc_int = RU_FIELD_SET(0, LDPC, LDPC_INT, INT_LDPC_DECODER_1, reg_ldpc_int, ldpc_int->int_ldpc_decoder_1);
    reg_ldpc_int = RU_FIELD_SET(0, LDPC, LDPC_INT, INT_LDPC_DECODER_0, reg_ldpc_int, ldpc_int->int_ldpc_decoder_0);
    reg_ldpc_int = RU_FIELD_SET(0, LDPC, LDPC_INT, INT_CWB_BUFFER_OVRN_3, reg_ldpc_int, ldpc_int->int_cwb_buffer_ovrn_3);
    reg_ldpc_int = RU_FIELD_SET(0, LDPC, LDPC_INT, INT_CWB_BUFFER_OVRN_2, reg_ldpc_int, ldpc_int->int_cwb_buffer_ovrn_2);
    reg_ldpc_int = RU_FIELD_SET(0, LDPC, LDPC_INT, INT_CWB_BUFFER_OVRN_1, reg_ldpc_int, ldpc_int->int_cwb_buffer_ovrn_1);
    reg_ldpc_int = RU_FIELD_SET(0, LDPC, LDPC_INT, INT_CWB_BUFFER_OVRN_0, reg_ldpc_int, ldpc_int->int_cwb_buffer_ovrn_0);

    RU_REG_WRITE(0, LDPC, LDPC_INT, reg_ldpc_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_int_get(ldpc_ldpc_int *ldpc_int)
{
    uint32_t reg_ldpc_int=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_int)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_INT, reg_ldpc_int);

    ldpc_int->int_ldpc_aeth_prbs_mode_sync_lost_0 = RU_FIELD_GET(0, LDPC, LDPC_INT, INT_LDPC_AETH_PRBS_MODE_SYNC_LOST_0, reg_ldpc_int);
    ldpc_int->dev_err_intr = RU_FIELD_GET(0, LDPC, LDPC_INT, DEV_ERR_INTR, reg_ldpc_int);
    ldpc_int->int_ldpc_decoder_1 = RU_FIELD_GET(0, LDPC, LDPC_INT, INT_LDPC_DECODER_1, reg_ldpc_int);
    ldpc_int->int_ldpc_decoder_0 = RU_FIELD_GET(0, LDPC, LDPC_INT, INT_LDPC_DECODER_0, reg_ldpc_int);
    ldpc_int->int_cwb_buffer_ovrn_3 = RU_FIELD_GET(0, LDPC, LDPC_INT, INT_CWB_BUFFER_OVRN_3, reg_ldpc_int);
    ldpc_int->int_cwb_buffer_ovrn_2 = RU_FIELD_GET(0, LDPC, LDPC_INT, INT_CWB_BUFFER_OVRN_2, reg_ldpc_int);
    ldpc_int->int_cwb_buffer_ovrn_1 = RU_FIELD_GET(0, LDPC, LDPC_INT, INT_CWB_BUFFER_OVRN_1, reg_ldpc_int);
    ldpc_int->int_cwb_buffer_ovrn_0 = RU_FIELD_GET(0, LDPC, LDPC_INT, INT_CWB_BUFFER_OVRN_0, reg_ldpc_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_int_mask_set(const ldpc_ldpc_int_mask *ldpc_int_mask)
{
    uint32_t reg_ldpc_int_mask=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_int_mask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ldpc_int_mask->int_ldpc_aeth_prbs_mode_sync_lost_0_mask >= _1BITS_MAX_VAL_) ||
       (ldpc_int_mask->dev_err_intr_mask >= _1BITS_MAX_VAL_) ||
       (ldpc_int_mask->int_ldpc_decoder_1_mask >= _1BITS_MAX_VAL_) ||
       (ldpc_int_mask->int_ldpc_decoder_0_mask >= _1BITS_MAX_VAL_) ||
       (ldpc_int_mask->int_cwb_buffer_ovrn_3_mask >= _1BITS_MAX_VAL_) ||
       (ldpc_int_mask->int_cwb_buffer_ovrn_2_mask >= _1BITS_MAX_VAL_) ||
       (ldpc_int_mask->int_cwb_buffer_ovrn_1_mask >= _1BITS_MAX_VAL_) ||
       (ldpc_int_mask->int_cwb_buffer_ovrn_0_mask >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_int_mask = RU_FIELD_SET(0, LDPC, LDPC_INT_MASK, INT_LDPC_AETH_PRBS_MODE_SYNC_LOST_0_MASK, reg_ldpc_int_mask, ldpc_int_mask->int_ldpc_aeth_prbs_mode_sync_lost_0_mask);
    reg_ldpc_int_mask = RU_FIELD_SET(0, LDPC, LDPC_INT_MASK, DEV_ERR_INTR_MASK, reg_ldpc_int_mask, ldpc_int_mask->dev_err_intr_mask);
    reg_ldpc_int_mask = RU_FIELD_SET(0, LDPC, LDPC_INT_MASK, INT_LDPC_DECODER_1_MASK, reg_ldpc_int_mask, ldpc_int_mask->int_ldpc_decoder_1_mask);
    reg_ldpc_int_mask = RU_FIELD_SET(0, LDPC, LDPC_INT_MASK, INT_LDPC_DECODER_0_MASK, reg_ldpc_int_mask, ldpc_int_mask->int_ldpc_decoder_0_mask);
    reg_ldpc_int_mask = RU_FIELD_SET(0, LDPC, LDPC_INT_MASK, INT_CWB_BUFFER_OVRN_3_MASK, reg_ldpc_int_mask, ldpc_int_mask->int_cwb_buffer_ovrn_3_mask);
    reg_ldpc_int_mask = RU_FIELD_SET(0, LDPC, LDPC_INT_MASK, INT_CWB_BUFFER_OVRN_2_MASK, reg_ldpc_int_mask, ldpc_int_mask->int_cwb_buffer_ovrn_2_mask);
    reg_ldpc_int_mask = RU_FIELD_SET(0, LDPC, LDPC_INT_MASK, INT_CWB_BUFFER_OVRN_1_MASK, reg_ldpc_int_mask, ldpc_int_mask->int_cwb_buffer_ovrn_1_mask);
    reg_ldpc_int_mask = RU_FIELD_SET(0, LDPC, LDPC_INT_MASK, INT_CWB_BUFFER_OVRN_0_MASK, reg_ldpc_int_mask, ldpc_int_mask->int_cwb_buffer_ovrn_0_mask);

    RU_REG_WRITE(0, LDPC, LDPC_INT_MASK, reg_ldpc_int_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_int_mask_get(ldpc_ldpc_int_mask *ldpc_int_mask)
{
    uint32_t reg_ldpc_int_mask=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_int_mask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_INT_MASK, reg_ldpc_int_mask);

    ldpc_int_mask->int_ldpc_aeth_prbs_mode_sync_lost_0_mask = RU_FIELD_GET(0, LDPC, LDPC_INT_MASK, INT_LDPC_AETH_PRBS_MODE_SYNC_LOST_0_MASK, reg_ldpc_int_mask);
    ldpc_int_mask->dev_err_intr_mask = RU_FIELD_GET(0, LDPC, LDPC_INT_MASK, DEV_ERR_INTR_MASK, reg_ldpc_int_mask);
    ldpc_int_mask->int_ldpc_decoder_1_mask = RU_FIELD_GET(0, LDPC, LDPC_INT_MASK, INT_LDPC_DECODER_1_MASK, reg_ldpc_int_mask);
    ldpc_int_mask->int_ldpc_decoder_0_mask = RU_FIELD_GET(0, LDPC, LDPC_INT_MASK, INT_LDPC_DECODER_0_MASK, reg_ldpc_int_mask);
    ldpc_int_mask->int_cwb_buffer_ovrn_3_mask = RU_FIELD_GET(0, LDPC, LDPC_INT_MASK, INT_CWB_BUFFER_OVRN_3_MASK, reg_ldpc_int_mask);
    ldpc_int_mask->int_cwb_buffer_ovrn_2_mask = RU_FIELD_GET(0, LDPC, LDPC_INT_MASK, INT_CWB_BUFFER_OVRN_2_MASK, reg_ldpc_int_mask);
    ldpc_int_mask->int_cwb_buffer_ovrn_1_mask = RU_FIELD_GET(0, LDPC, LDPC_INT_MASK, INT_CWB_BUFFER_OVRN_1_MASK, reg_ldpc_int_mask);
    ldpc_int_mask->int_cwb_buffer_ovrn_0_mask = RU_FIELD_GET(0, LDPC, LDPC_INT_MASK, INT_CWB_BUFFER_OVRN_0_MASK, reg_ldpc_int_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_cwb_ctrl_0_set(bdmf_boolean cfg_swap_ldpc_word_out_0, bdmf_boolean cfg_swap_ldpc_word_in_0, bdmf_boolean cfg_fec_bypass_0, uint8_t cfg_num_fec_fails_0)
{
    uint32_t reg_ldpc_cwb_ctrl_0=0;

#ifdef VALIDATE_PARMS
    if((cfg_swap_ldpc_word_out_0 >= _1BITS_MAX_VAL_) ||
       (cfg_swap_ldpc_word_in_0 >= _1BITS_MAX_VAL_) ||
       (cfg_fec_bypass_0 >= _1BITS_MAX_VAL_) ||
       (cfg_num_fec_fails_0 >= _5BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_cwb_ctrl_0 = RU_FIELD_SET(0, LDPC, LDPC_CWB_CTRL_0, CFG_SWAP_LDPC_WORD_OUT_0, reg_ldpc_cwb_ctrl_0, cfg_swap_ldpc_word_out_0);
    reg_ldpc_cwb_ctrl_0 = RU_FIELD_SET(0, LDPC, LDPC_CWB_CTRL_0, CFG_SWAP_LDPC_WORD_IN_0, reg_ldpc_cwb_ctrl_0, cfg_swap_ldpc_word_in_0);
    reg_ldpc_cwb_ctrl_0 = RU_FIELD_SET(0, LDPC, LDPC_CWB_CTRL_0, CFG_FEC_BYPASS_0, reg_ldpc_cwb_ctrl_0, cfg_fec_bypass_0);
    reg_ldpc_cwb_ctrl_0 = RU_FIELD_SET(0, LDPC, LDPC_CWB_CTRL_0, CFG_NUM_FEC_FAILS_0, reg_ldpc_cwb_ctrl_0, cfg_num_fec_fails_0);

    RU_REG_WRITE(0, LDPC, LDPC_CWB_CTRL_0, reg_ldpc_cwb_ctrl_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_cwb_ctrl_0_get(bdmf_boolean *cfg_swap_ldpc_word_out_0, bdmf_boolean *cfg_swap_ldpc_word_in_0, bdmf_boolean *cfg_fec_bypass_0, uint8_t *cfg_num_fec_fails_0)
{
    uint32_t reg_ldpc_cwb_ctrl_0=0;

#ifdef VALIDATE_PARMS
    if(!cfg_swap_ldpc_word_out_0 || !cfg_swap_ldpc_word_in_0 || !cfg_fec_bypass_0 || !cfg_num_fec_fails_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_CWB_CTRL_0, reg_ldpc_cwb_ctrl_0);

    *cfg_swap_ldpc_word_out_0 = RU_FIELD_GET(0, LDPC, LDPC_CWB_CTRL_0, CFG_SWAP_LDPC_WORD_OUT_0, reg_ldpc_cwb_ctrl_0);
    *cfg_swap_ldpc_word_in_0 = RU_FIELD_GET(0, LDPC, LDPC_CWB_CTRL_0, CFG_SWAP_LDPC_WORD_IN_0, reg_ldpc_cwb_ctrl_0);
    *cfg_fec_bypass_0 = RU_FIELD_GET(0, LDPC, LDPC_CWB_CTRL_0, CFG_FEC_BYPASS_0, reg_ldpc_cwb_ctrl_0);
    *cfg_num_fec_fails_0 = RU_FIELD_GET(0, LDPC, LDPC_CWB_CTRL_0, CFG_NUM_FEC_FAILS_0, reg_ldpc_cwb_ctrl_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_cwb_ctrl_1_set(bdmf_boolean cfg_swap_ldpc_word_out_1, bdmf_boolean cfg_swap_ldpc_word_in_1, bdmf_boolean cfg_fec_bypass_1, uint8_t cfg_num_fec_fails_1)
{
    uint32_t reg_ldpc_cwb_ctrl_1=0;

#ifdef VALIDATE_PARMS
    if((cfg_swap_ldpc_word_out_1 >= _1BITS_MAX_VAL_) ||
       (cfg_swap_ldpc_word_in_1 >= _1BITS_MAX_VAL_) ||
       (cfg_fec_bypass_1 >= _1BITS_MAX_VAL_) ||
       (cfg_num_fec_fails_1 >= _5BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_cwb_ctrl_1 = RU_FIELD_SET(0, LDPC, LDPC_CWB_CTRL_1, CFG_SWAP_LDPC_WORD_OUT_1, reg_ldpc_cwb_ctrl_1, cfg_swap_ldpc_word_out_1);
    reg_ldpc_cwb_ctrl_1 = RU_FIELD_SET(0, LDPC, LDPC_CWB_CTRL_1, CFG_SWAP_LDPC_WORD_IN_1, reg_ldpc_cwb_ctrl_1, cfg_swap_ldpc_word_in_1);
    reg_ldpc_cwb_ctrl_1 = RU_FIELD_SET(0, LDPC, LDPC_CWB_CTRL_1, CFG_FEC_BYPASS_1, reg_ldpc_cwb_ctrl_1, cfg_fec_bypass_1);
    reg_ldpc_cwb_ctrl_1 = RU_FIELD_SET(0, LDPC, LDPC_CWB_CTRL_1, CFG_NUM_FEC_FAILS_1, reg_ldpc_cwb_ctrl_1, cfg_num_fec_fails_1);

    RU_REG_WRITE(0, LDPC, LDPC_CWB_CTRL_1, reg_ldpc_cwb_ctrl_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_cwb_ctrl_1_get(bdmf_boolean *cfg_swap_ldpc_word_out_1, bdmf_boolean *cfg_swap_ldpc_word_in_1, bdmf_boolean *cfg_fec_bypass_1, uint8_t *cfg_num_fec_fails_1)
{
    uint32_t reg_ldpc_cwb_ctrl_1=0;

#ifdef VALIDATE_PARMS
    if(!cfg_swap_ldpc_word_out_1 || !cfg_swap_ldpc_word_in_1 || !cfg_fec_bypass_1 || !cfg_num_fec_fails_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_CWB_CTRL_1, reg_ldpc_cwb_ctrl_1);

    *cfg_swap_ldpc_word_out_1 = RU_FIELD_GET(0, LDPC, LDPC_CWB_CTRL_1, CFG_SWAP_LDPC_WORD_OUT_1, reg_ldpc_cwb_ctrl_1);
    *cfg_swap_ldpc_word_in_1 = RU_FIELD_GET(0, LDPC, LDPC_CWB_CTRL_1, CFG_SWAP_LDPC_WORD_IN_1, reg_ldpc_cwb_ctrl_1);
    *cfg_fec_bypass_1 = RU_FIELD_GET(0, LDPC, LDPC_CWB_CTRL_1, CFG_FEC_BYPASS_1, reg_ldpc_cwb_ctrl_1);
    *cfg_num_fec_fails_1 = RU_FIELD_GET(0, LDPC, LDPC_CWB_CTRL_1, CFG_NUM_FEC_FAILS_1, reg_ldpc_cwb_ctrl_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_cwb_ctrl_2_set(bdmf_boolean cfg_swap_ldpc_word_out_2, bdmf_boolean cfg_swap_ldpc_word_in_2, bdmf_boolean cfg_fec_bypass_2, uint8_t cfg_num_fec_fails_2)
{
    uint32_t reg_ldpc_cwb_ctrl_2=0;

#ifdef VALIDATE_PARMS
    if((cfg_swap_ldpc_word_out_2 >= _1BITS_MAX_VAL_) ||
       (cfg_swap_ldpc_word_in_2 >= _1BITS_MAX_VAL_) ||
       (cfg_fec_bypass_2 >= _1BITS_MAX_VAL_) ||
       (cfg_num_fec_fails_2 >= _5BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_cwb_ctrl_2 = RU_FIELD_SET(0, LDPC, LDPC_CWB_CTRL_2, CFG_SWAP_LDPC_WORD_OUT_2, reg_ldpc_cwb_ctrl_2, cfg_swap_ldpc_word_out_2);
    reg_ldpc_cwb_ctrl_2 = RU_FIELD_SET(0, LDPC, LDPC_CWB_CTRL_2, CFG_SWAP_LDPC_WORD_IN_2, reg_ldpc_cwb_ctrl_2, cfg_swap_ldpc_word_in_2);
    reg_ldpc_cwb_ctrl_2 = RU_FIELD_SET(0, LDPC, LDPC_CWB_CTRL_2, CFG_FEC_BYPASS_2, reg_ldpc_cwb_ctrl_2, cfg_fec_bypass_2);
    reg_ldpc_cwb_ctrl_2 = RU_FIELD_SET(0, LDPC, LDPC_CWB_CTRL_2, CFG_NUM_FEC_FAILS_2, reg_ldpc_cwb_ctrl_2, cfg_num_fec_fails_2);

    RU_REG_WRITE(0, LDPC, LDPC_CWB_CTRL_2, reg_ldpc_cwb_ctrl_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_cwb_ctrl_2_get(bdmf_boolean *cfg_swap_ldpc_word_out_2, bdmf_boolean *cfg_swap_ldpc_word_in_2, bdmf_boolean *cfg_fec_bypass_2, uint8_t *cfg_num_fec_fails_2)
{
    uint32_t reg_ldpc_cwb_ctrl_2=0;

#ifdef VALIDATE_PARMS
    if(!cfg_swap_ldpc_word_out_2 || !cfg_swap_ldpc_word_in_2 || !cfg_fec_bypass_2 || !cfg_num_fec_fails_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_CWB_CTRL_2, reg_ldpc_cwb_ctrl_2);

    *cfg_swap_ldpc_word_out_2 = RU_FIELD_GET(0, LDPC, LDPC_CWB_CTRL_2, CFG_SWAP_LDPC_WORD_OUT_2, reg_ldpc_cwb_ctrl_2);
    *cfg_swap_ldpc_word_in_2 = RU_FIELD_GET(0, LDPC, LDPC_CWB_CTRL_2, CFG_SWAP_LDPC_WORD_IN_2, reg_ldpc_cwb_ctrl_2);
    *cfg_fec_bypass_2 = RU_FIELD_GET(0, LDPC, LDPC_CWB_CTRL_2, CFG_FEC_BYPASS_2, reg_ldpc_cwb_ctrl_2);
    *cfg_num_fec_fails_2 = RU_FIELD_GET(0, LDPC, LDPC_CWB_CTRL_2, CFG_NUM_FEC_FAILS_2, reg_ldpc_cwb_ctrl_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_cwb_ctrl_3_set(bdmf_boolean cfg_swap_ldpc_word_out_3, bdmf_boolean cfg_swap_ldpc_word_in_3, bdmf_boolean cfg_fec_bypass_3, uint8_t cfg_num_fec_fails_3)
{
    uint32_t reg_ldpc_cwb_ctrl_3=0;

#ifdef VALIDATE_PARMS
    if((cfg_swap_ldpc_word_out_3 >= _1BITS_MAX_VAL_) ||
       (cfg_swap_ldpc_word_in_3 >= _1BITS_MAX_VAL_) ||
       (cfg_fec_bypass_3 >= _1BITS_MAX_VAL_) ||
       (cfg_num_fec_fails_3 >= _5BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_cwb_ctrl_3 = RU_FIELD_SET(0, LDPC, LDPC_CWB_CTRL_3, CFG_SWAP_LDPC_WORD_OUT_3, reg_ldpc_cwb_ctrl_3, cfg_swap_ldpc_word_out_3);
    reg_ldpc_cwb_ctrl_3 = RU_FIELD_SET(0, LDPC, LDPC_CWB_CTRL_3, CFG_SWAP_LDPC_WORD_IN_3, reg_ldpc_cwb_ctrl_3, cfg_swap_ldpc_word_in_3);
    reg_ldpc_cwb_ctrl_3 = RU_FIELD_SET(0, LDPC, LDPC_CWB_CTRL_3, CFG_FEC_BYPASS_3, reg_ldpc_cwb_ctrl_3, cfg_fec_bypass_3);
    reg_ldpc_cwb_ctrl_3 = RU_FIELD_SET(0, LDPC, LDPC_CWB_CTRL_3, CFG_NUM_FEC_FAILS_3, reg_ldpc_cwb_ctrl_3, cfg_num_fec_fails_3);

    RU_REG_WRITE(0, LDPC, LDPC_CWB_CTRL_3, reg_ldpc_cwb_ctrl_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_cwb_ctrl_3_get(bdmf_boolean *cfg_swap_ldpc_word_out_3, bdmf_boolean *cfg_swap_ldpc_word_in_3, bdmf_boolean *cfg_fec_bypass_3, uint8_t *cfg_num_fec_fails_3)
{
    uint32_t reg_ldpc_cwb_ctrl_3=0;

#ifdef VALIDATE_PARMS
    if(!cfg_swap_ldpc_word_out_3 || !cfg_swap_ldpc_word_in_3 || !cfg_fec_bypass_3 || !cfg_num_fec_fails_3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_CWB_CTRL_3, reg_ldpc_cwb_ctrl_3);

    *cfg_swap_ldpc_word_out_3 = RU_FIELD_GET(0, LDPC, LDPC_CWB_CTRL_3, CFG_SWAP_LDPC_WORD_OUT_3, reg_ldpc_cwb_ctrl_3);
    *cfg_swap_ldpc_word_in_3 = RU_FIELD_GET(0, LDPC, LDPC_CWB_CTRL_3, CFG_SWAP_LDPC_WORD_IN_3, reg_ldpc_cwb_ctrl_3);
    *cfg_fec_bypass_3 = RU_FIELD_GET(0, LDPC, LDPC_CWB_CTRL_3, CFG_FEC_BYPASS_3, reg_ldpc_cwb_ctrl_3);
    *cfg_num_fec_fails_3 = RU_FIELD_GET(0, LDPC, LDPC_CWB_CTRL_3, CFG_NUM_FEC_FAILS_3, reg_ldpc_cwb_ctrl_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_cwb_fill_thresh_0_set(const ldpc_ldpc_cwb_fill_thresh_0 *ldpc_cwb_fill_thresh_0)
{
    uint32_t reg_ldpc_cwb_fill_thresh_0=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_cwb_fill_thresh_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ldpc_cwb_fill_thresh_0->cfg_cwb_fill_thresh_hi_0 >= _4BITS_MAX_VAL_) ||
       (ldpc_cwb_fill_thresh_0->cfg_cwb_fill_thresh_lo_0 >= _4BITS_MAX_VAL_) ||
       (ldpc_cwb_fill_thresh_0->cfg_ldpc_iter_cnt_hi_0 >= _4BITS_MAX_VAL_) ||
       (ldpc_cwb_fill_thresh_0->cfg_ldpc_iter_cnt_lo_0 >= _4BITS_MAX_VAL_) ||
       (ldpc_cwb_fill_thresh_0->cfg_cwb_ldpc_iter_en_0 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_cwb_fill_thresh_0 = RU_FIELD_SET(0, LDPC, LDPC_CWB_FILL_THRESH_0, CFG_CWB_FILL_THRESH_HI_0, reg_ldpc_cwb_fill_thresh_0, ldpc_cwb_fill_thresh_0->cfg_cwb_fill_thresh_hi_0);
    reg_ldpc_cwb_fill_thresh_0 = RU_FIELD_SET(0, LDPC, LDPC_CWB_FILL_THRESH_0, CFG_CWB_FILL_THRESH_LO_0, reg_ldpc_cwb_fill_thresh_0, ldpc_cwb_fill_thresh_0->cfg_cwb_fill_thresh_lo_0);
    reg_ldpc_cwb_fill_thresh_0 = RU_FIELD_SET(0, LDPC, LDPC_CWB_FILL_THRESH_0, CFG_LDPC_ITER_CNT_HI_0, reg_ldpc_cwb_fill_thresh_0, ldpc_cwb_fill_thresh_0->cfg_ldpc_iter_cnt_hi_0);
    reg_ldpc_cwb_fill_thresh_0 = RU_FIELD_SET(0, LDPC, LDPC_CWB_FILL_THRESH_0, CFG_LDPC_ITER_CNT_LO_0, reg_ldpc_cwb_fill_thresh_0, ldpc_cwb_fill_thresh_0->cfg_ldpc_iter_cnt_lo_0);
    reg_ldpc_cwb_fill_thresh_0 = RU_FIELD_SET(0, LDPC, LDPC_CWB_FILL_THRESH_0, CFG_CWB_LDPC_ITER_EN_0, reg_ldpc_cwb_fill_thresh_0, ldpc_cwb_fill_thresh_0->cfg_cwb_ldpc_iter_en_0);

    RU_REG_WRITE(0, LDPC, LDPC_CWB_FILL_THRESH_0, reg_ldpc_cwb_fill_thresh_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_cwb_fill_thresh_0_get(ldpc_ldpc_cwb_fill_thresh_0 *ldpc_cwb_fill_thresh_0)
{
    uint32_t reg_ldpc_cwb_fill_thresh_0=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_cwb_fill_thresh_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_CWB_FILL_THRESH_0, reg_ldpc_cwb_fill_thresh_0);

    ldpc_cwb_fill_thresh_0->cfg_cwb_fill_thresh_hi_0 = RU_FIELD_GET(0, LDPC, LDPC_CWB_FILL_THRESH_0, CFG_CWB_FILL_THRESH_HI_0, reg_ldpc_cwb_fill_thresh_0);
    ldpc_cwb_fill_thresh_0->cfg_cwb_fill_thresh_lo_0 = RU_FIELD_GET(0, LDPC, LDPC_CWB_FILL_THRESH_0, CFG_CWB_FILL_THRESH_LO_0, reg_ldpc_cwb_fill_thresh_0);
    ldpc_cwb_fill_thresh_0->cfg_ldpc_iter_cnt_hi_0 = RU_FIELD_GET(0, LDPC, LDPC_CWB_FILL_THRESH_0, CFG_LDPC_ITER_CNT_HI_0, reg_ldpc_cwb_fill_thresh_0);
    ldpc_cwb_fill_thresh_0->cfg_ldpc_iter_cnt_lo_0 = RU_FIELD_GET(0, LDPC, LDPC_CWB_FILL_THRESH_0, CFG_LDPC_ITER_CNT_LO_0, reg_ldpc_cwb_fill_thresh_0);
    ldpc_cwb_fill_thresh_0->cfg_cwb_ldpc_iter_en_0 = RU_FIELD_GET(0, LDPC, LDPC_CWB_FILL_THRESH_0, CFG_CWB_LDPC_ITER_EN_0, reg_ldpc_cwb_fill_thresh_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_cwb_fill_thresh_1_set(const ldpc_ldpc_cwb_fill_thresh_1 *ldpc_cwb_fill_thresh_1)
{
    uint32_t reg_ldpc_cwb_fill_thresh_1=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_cwb_fill_thresh_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ldpc_cwb_fill_thresh_1->cfg_cwb_fill_thresh_hi_1 >= _4BITS_MAX_VAL_) ||
       (ldpc_cwb_fill_thresh_1->cfg_cwb_fill_thresh_lo_1 >= _4BITS_MAX_VAL_) ||
       (ldpc_cwb_fill_thresh_1->cfg_ldpc_iter_cnt_hi_1 >= _4BITS_MAX_VAL_) ||
       (ldpc_cwb_fill_thresh_1->cfg_ldpc_iter_cnt_lo_1 >= _4BITS_MAX_VAL_) ||
       (ldpc_cwb_fill_thresh_1->cfg_cwb_ldpc_iter_en_1 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_cwb_fill_thresh_1 = RU_FIELD_SET(0, LDPC, LDPC_CWB_FILL_THRESH_1, CFG_CWB_FILL_THRESH_HI_1, reg_ldpc_cwb_fill_thresh_1, ldpc_cwb_fill_thresh_1->cfg_cwb_fill_thresh_hi_1);
    reg_ldpc_cwb_fill_thresh_1 = RU_FIELD_SET(0, LDPC, LDPC_CWB_FILL_THRESH_1, CFG_CWB_FILL_THRESH_LO_1, reg_ldpc_cwb_fill_thresh_1, ldpc_cwb_fill_thresh_1->cfg_cwb_fill_thresh_lo_1);
    reg_ldpc_cwb_fill_thresh_1 = RU_FIELD_SET(0, LDPC, LDPC_CWB_FILL_THRESH_1, CFG_LDPC_ITER_CNT_HI_1, reg_ldpc_cwb_fill_thresh_1, ldpc_cwb_fill_thresh_1->cfg_ldpc_iter_cnt_hi_1);
    reg_ldpc_cwb_fill_thresh_1 = RU_FIELD_SET(0, LDPC, LDPC_CWB_FILL_THRESH_1, CFG_LDPC_ITER_CNT_LO_1, reg_ldpc_cwb_fill_thresh_1, ldpc_cwb_fill_thresh_1->cfg_ldpc_iter_cnt_lo_1);
    reg_ldpc_cwb_fill_thresh_1 = RU_FIELD_SET(0, LDPC, LDPC_CWB_FILL_THRESH_1, CFG_CWB_LDPC_ITER_EN_1, reg_ldpc_cwb_fill_thresh_1, ldpc_cwb_fill_thresh_1->cfg_cwb_ldpc_iter_en_1);

    RU_REG_WRITE(0, LDPC, LDPC_CWB_FILL_THRESH_1, reg_ldpc_cwb_fill_thresh_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_cwb_fill_thresh_1_get(ldpc_ldpc_cwb_fill_thresh_1 *ldpc_cwb_fill_thresh_1)
{
    uint32_t reg_ldpc_cwb_fill_thresh_1=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_cwb_fill_thresh_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_CWB_FILL_THRESH_1, reg_ldpc_cwb_fill_thresh_1);

    ldpc_cwb_fill_thresh_1->cfg_cwb_fill_thresh_hi_1 = RU_FIELD_GET(0, LDPC, LDPC_CWB_FILL_THRESH_1, CFG_CWB_FILL_THRESH_HI_1, reg_ldpc_cwb_fill_thresh_1);
    ldpc_cwb_fill_thresh_1->cfg_cwb_fill_thresh_lo_1 = RU_FIELD_GET(0, LDPC, LDPC_CWB_FILL_THRESH_1, CFG_CWB_FILL_THRESH_LO_1, reg_ldpc_cwb_fill_thresh_1);
    ldpc_cwb_fill_thresh_1->cfg_ldpc_iter_cnt_hi_1 = RU_FIELD_GET(0, LDPC, LDPC_CWB_FILL_THRESH_1, CFG_LDPC_ITER_CNT_HI_1, reg_ldpc_cwb_fill_thresh_1);
    ldpc_cwb_fill_thresh_1->cfg_ldpc_iter_cnt_lo_1 = RU_FIELD_GET(0, LDPC, LDPC_CWB_FILL_THRESH_1, CFG_LDPC_ITER_CNT_LO_1, reg_ldpc_cwb_fill_thresh_1);
    ldpc_cwb_fill_thresh_1->cfg_cwb_ldpc_iter_en_1 = RU_FIELD_GET(0, LDPC, LDPC_CWB_FILL_THRESH_1, CFG_CWB_LDPC_ITER_EN_1, reg_ldpc_cwb_fill_thresh_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_cwb_fill_thresh_2_set(const ldpc_ldpc_cwb_fill_thresh_2 *ldpc_cwb_fill_thresh_2)
{
    uint32_t reg_ldpc_cwb_fill_thresh_2=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_cwb_fill_thresh_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ldpc_cwb_fill_thresh_2->cfg_cwb_fill_thresh_hi_2 >= _4BITS_MAX_VAL_) ||
       (ldpc_cwb_fill_thresh_2->cfg_cwb_fill_thresh_lo_2 >= _4BITS_MAX_VAL_) ||
       (ldpc_cwb_fill_thresh_2->cfg_ldpc_iter_cnt_hi_2 >= _4BITS_MAX_VAL_) ||
       (ldpc_cwb_fill_thresh_2->cfg_ldpc_iter_cnt_lo_2 >= _4BITS_MAX_VAL_) ||
       (ldpc_cwb_fill_thresh_2->cfg_cwb_ldpc_iter_en_2 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_cwb_fill_thresh_2 = RU_FIELD_SET(0, LDPC, LDPC_CWB_FILL_THRESH_2, CFG_CWB_FILL_THRESH_HI_2, reg_ldpc_cwb_fill_thresh_2, ldpc_cwb_fill_thresh_2->cfg_cwb_fill_thresh_hi_2);
    reg_ldpc_cwb_fill_thresh_2 = RU_FIELD_SET(0, LDPC, LDPC_CWB_FILL_THRESH_2, CFG_CWB_FILL_THRESH_LO_2, reg_ldpc_cwb_fill_thresh_2, ldpc_cwb_fill_thresh_2->cfg_cwb_fill_thresh_lo_2);
    reg_ldpc_cwb_fill_thresh_2 = RU_FIELD_SET(0, LDPC, LDPC_CWB_FILL_THRESH_2, CFG_LDPC_ITER_CNT_HI_2, reg_ldpc_cwb_fill_thresh_2, ldpc_cwb_fill_thresh_2->cfg_ldpc_iter_cnt_hi_2);
    reg_ldpc_cwb_fill_thresh_2 = RU_FIELD_SET(0, LDPC, LDPC_CWB_FILL_THRESH_2, CFG_LDPC_ITER_CNT_LO_2, reg_ldpc_cwb_fill_thresh_2, ldpc_cwb_fill_thresh_2->cfg_ldpc_iter_cnt_lo_2);
    reg_ldpc_cwb_fill_thresh_2 = RU_FIELD_SET(0, LDPC, LDPC_CWB_FILL_THRESH_2, CFG_CWB_LDPC_ITER_EN_2, reg_ldpc_cwb_fill_thresh_2, ldpc_cwb_fill_thresh_2->cfg_cwb_ldpc_iter_en_2);

    RU_REG_WRITE(0, LDPC, LDPC_CWB_FILL_THRESH_2, reg_ldpc_cwb_fill_thresh_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_cwb_fill_thresh_2_get(ldpc_ldpc_cwb_fill_thresh_2 *ldpc_cwb_fill_thresh_2)
{
    uint32_t reg_ldpc_cwb_fill_thresh_2=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_cwb_fill_thresh_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_CWB_FILL_THRESH_2, reg_ldpc_cwb_fill_thresh_2);

    ldpc_cwb_fill_thresh_2->cfg_cwb_fill_thresh_hi_2 = RU_FIELD_GET(0, LDPC, LDPC_CWB_FILL_THRESH_2, CFG_CWB_FILL_THRESH_HI_2, reg_ldpc_cwb_fill_thresh_2);
    ldpc_cwb_fill_thresh_2->cfg_cwb_fill_thresh_lo_2 = RU_FIELD_GET(0, LDPC, LDPC_CWB_FILL_THRESH_2, CFG_CWB_FILL_THRESH_LO_2, reg_ldpc_cwb_fill_thresh_2);
    ldpc_cwb_fill_thresh_2->cfg_ldpc_iter_cnt_hi_2 = RU_FIELD_GET(0, LDPC, LDPC_CWB_FILL_THRESH_2, CFG_LDPC_ITER_CNT_HI_2, reg_ldpc_cwb_fill_thresh_2);
    ldpc_cwb_fill_thresh_2->cfg_ldpc_iter_cnt_lo_2 = RU_FIELD_GET(0, LDPC, LDPC_CWB_FILL_THRESH_2, CFG_LDPC_ITER_CNT_LO_2, reg_ldpc_cwb_fill_thresh_2);
    ldpc_cwb_fill_thresh_2->cfg_cwb_ldpc_iter_en_2 = RU_FIELD_GET(0, LDPC, LDPC_CWB_FILL_THRESH_2, CFG_CWB_LDPC_ITER_EN_2, reg_ldpc_cwb_fill_thresh_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_cwb_fill_thresh_3_set(const ldpc_ldpc_cwb_fill_thresh_3 *ldpc_cwb_fill_thresh_3)
{
    uint32_t reg_ldpc_cwb_fill_thresh_3=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_cwb_fill_thresh_3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ldpc_cwb_fill_thresh_3->cfg_cwb_fill_thresh_hi_3 >= _4BITS_MAX_VAL_) ||
       (ldpc_cwb_fill_thresh_3->cfg_cwb_fill_thresh_lo_3 >= _4BITS_MAX_VAL_) ||
       (ldpc_cwb_fill_thresh_3->cfg_ldpc_iter_cnt_hi_3 >= _4BITS_MAX_VAL_) ||
       (ldpc_cwb_fill_thresh_3->cfg_ldpc_iter_cnt_lo_3 >= _4BITS_MAX_VAL_) ||
       (ldpc_cwb_fill_thresh_3->cfg_cwb_ldpc_iter_en_3 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_cwb_fill_thresh_3 = RU_FIELD_SET(0, LDPC, LDPC_CWB_FILL_THRESH_3, CFG_CWB_FILL_THRESH_HI_3, reg_ldpc_cwb_fill_thresh_3, ldpc_cwb_fill_thresh_3->cfg_cwb_fill_thresh_hi_3);
    reg_ldpc_cwb_fill_thresh_3 = RU_FIELD_SET(0, LDPC, LDPC_CWB_FILL_THRESH_3, CFG_CWB_FILL_THRESH_LO_3, reg_ldpc_cwb_fill_thresh_3, ldpc_cwb_fill_thresh_3->cfg_cwb_fill_thresh_lo_3);
    reg_ldpc_cwb_fill_thresh_3 = RU_FIELD_SET(0, LDPC, LDPC_CWB_FILL_THRESH_3, CFG_LDPC_ITER_CNT_HI_3, reg_ldpc_cwb_fill_thresh_3, ldpc_cwb_fill_thresh_3->cfg_ldpc_iter_cnt_hi_3);
    reg_ldpc_cwb_fill_thresh_3 = RU_FIELD_SET(0, LDPC, LDPC_CWB_FILL_THRESH_3, CFG_LDPC_ITER_CNT_LO_3, reg_ldpc_cwb_fill_thresh_3, ldpc_cwb_fill_thresh_3->cfg_ldpc_iter_cnt_lo_3);
    reg_ldpc_cwb_fill_thresh_3 = RU_FIELD_SET(0, LDPC, LDPC_CWB_FILL_THRESH_3, CFG_CWB_LDPC_ITER_EN_3, reg_ldpc_cwb_fill_thresh_3, ldpc_cwb_fill_thresh_3->cfg_cwb_ldpc_iter_en_3);

    RU_REG_WRITE(0, LDPC, LDPC_CWB_FILL_THRESH_3, reg_ldpc_cwb_fill_thresh_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_cwb_fill_thresh_3_get(ldpc_ldpc_cwb_fill_thresh_3 *ldpc_cwb_fill_thresh_3)
{
    uint32_t reg_ldpc_cwb_fill_thresh_3=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_cwb_fill_thresh_3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_CWB_FILL_THRESH_3, reg_ldpc_cwb_fill_thresh_3);

    ldpc_cwb_fill_thresh_3->cfg_cwb_fill_thresh_hi_3 = RU_FIELD_GET(0, LDPC, LDPC_CWB_FILL_THRESH_3, CFG_CWB_FILL_THRESH_HI_3, reg_ldpc_cwb_fill_thresh_3);
    ldpc_cwb_fill_thresh_3->cfg_cwb_fill_thresh_lo_3 = RU_FIELD_GET(0, LDPC, LDPC_CWB_FILL_THRESH_3, CFG_CWB_FILL_THRESH_LO_3, reg_ldpc_cwb_fill_thresh_3);
    ldpc_cwb_fill_thresh_3->cfg_ldpc_iter_cnt_hi_3 = RU_FIELD_GET(0, LDPC, LDPC_CWB_FILL_THRESH_3, CFG_LDPC_ITER_CNT_HI_3, reg_ldpc_cwb_fill_thresh_3);
    ldpc_cwb_fill_thresh_3->cfg_ldpc_iter_cnt_lo_3 = RU_FIELD_GET(0, LDPC, LDPC_CWB_FILL_THRESH_3, CFG_LDPC_ITER_CNT_LO_3, reg_ldpc_cwb_fill_thresh_3);
    ldpc_cwb_fill_thresh_3->cfg_cwb_ldpc_iter_en_3 = RU_FIELD_GET(0, LDPC, LDPC_CWB_FILL_THRESH_3, CFG_CWB_LDPC_ITER_EN_3, reg_ldpc_cwb_fill_thresh_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_arb_config_set(uint8_t cfg_cwb_arb_mode_1, uint8_t cfg_cwb_arb_mode_0)
{
    uint32_t reg_ldpc_arb_config=0;

#ifdef VALIDATE_PARMS
    if((cfg_cwb_arb_mode_1 >= _2BITS_MAX_VAL_) ||
       (cfg_cwb_arb_mode_0 >= _2BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_arb_config = RU_FIELD_SET(0, LDPC, LDPC_ARB_CONFIG, CFG_CWB_ARB_MODE_1, reg_ldpc_arb_config, cfg_cwb_arb_mode_1);
    reg_ldpc_arb_config = RU_FIELD_SET(0, LDPC, LDPC_ARB_CONFIG, CFG_CWB_ARB_MODE_0, reg_ldpc_arb_config, cfg_cwb_arb_mode_0);

    RU_REG_WRITE(0, LDPC, LDPC_ARB_CONFIG, reg_ldpc_arb_config);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_arb_config_get(uint8_t *cfg_cwb_arb_mode_1, uint8_t *cfg_cwb_arb_mode_0)
{
    uint32_t reg_ldpc_arb_config=0;

#ifdef VALIDATE_PARMS
    if(!cfg_cwb_arb_mode_1 || !cfg_cwb_arb_mode_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_ARB_CONFIG, reg_ldpc_arb_config);

    *cfg_cwb_arb_mode_1 = RU_FIELD_GET(0, LDPC, LDPC_ARB_CONFIG, CFG_CWB_ARB_MODE_1, reg_ldpc_arb_config);
    *cfg_cwb_arb_mode_0 = RU_FIELD_GET(0, LDPC, LDPC_ARB_CONFIG, CFG_CWB_ARB_MODE_0, reg_ldpc_arb_config);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_ctrl_0_set(const ldpc_ldpc_dec_ctrl_0 *ldpc_dec_ctrl_0)
{
    uint32_t reg_ldpc_dec_ctrl_0=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_dec_ctrl_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ldpc_dec_ctrl_0->cfg_ldpc_dec_softdata_en_0 >= _1BITS_MAX_VAL_) ||
       (ldpc_dec_ctrl_0->cfg_wan_onu_mode_0 >= _1BITS_MAX_VAL_) ||
       (ldpc_dec_ctrl_0->cfg_hsp_high_margin_mode_en_0 >= _2BITS_MAX_VAL_) ||
       (ldpc_dec_ctrl_0->cfg_itu_hsp_puncturing_mode_0 >= _1BITS_MAX_VAL_) ||
       (ldpc_dec_ctrl_0->cfg_itu_hsp_mode_0 >= _1BITS_MAX_VAL_) ||
       (ldpc_dec_ctrl_0->cfg_ldpc_fwd_init_hd_if_cw_max_iter_0 >= _1BITS_MAX_VAL_) ||
       (ldpc_dec_ctrl_0->cfg_xxv_ldpc_dec_internal_endian_swap_0 >= _1BITS_MAX_VAL_) ||
       (ldpc_dec_ctrl_0->cfg_xxv_ldpc_dec_layer_7_start_swap_0 >= _1BITS_MAX_VAL_) ||
       (ldpc_dec_ctrl_0->cfg_xxv_ldpc_dec_max_iter_fail_0 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_ctrl_0->cfg_xxv_ldpc_enc_bypass_full_itlvr_0 >= _1BITS_MAX_VAL_) ||
       (ldpc_dec_ctrl_0->cfg_xxv_ldpc_enc_bypass_user_ditlvr_0 >= _1BITS_MAX_VAL_) ||
       (ldpc_dec_ctrl_0->cfg_xxv_ldpc_dec_bypass_itlvr_0 >= _1BITS_MAX_VAL_) ||
       (ldpc_dec_ctrl_0->cfg_xxv_ldpc_dec_bypass_ditlvr_0 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_dec_ctrl_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_CTRL_0, CFG_LDPC_DEC_SOFTDATA_EN_0, reg_ldpc_dec_ctrl_0, ldpc_dec_ctrl_0->cfg_ldpc_dec_softdata_en_0);
    reg_ldpc_dec_ctrl_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_CTRL_0, CFG_WAN_ONU_MODE_0, reg_ldpc_dec_ctrl_0, ldpc_dec_ctrl_0->cfg_wan_onu_mode_0);
    reg_ldpc_dec_ctrl_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_CTRL_0, CFG_HSP_HIGH_MARGIN_MODE_EN_0, reg_ldpc_dec_ctrl_0, ldpc_dec_ctrl_0->cfg_hsp_high_margin_mode_en_0);
    reg_ldpc_dec_ctrl_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_CTRL_0, CFG_ITU_HSP_PUNCTURING_MODE_0, reg_ldpc_dec_ctrl_0, ldpc_dec_ctrl_0->cfg_itu_hsp_puncturing_mode_0);
    reg_ldpc_dec_ctrl_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_CTRL_0, CFG_ITU_HSP_MODE_0, reg_ldpc_dec_ctrl_0, ldpc_dec_ctrl_0->cfg_itu_hsp_mode_0);
    reg_ldpc_dec_ctrl_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_CTRL_0, CFG_LDPC_FWD_INIT_HD_IF_CW_MAX_ITER_0, reg_ldpc_dec_ctrl_0, ldpc_dec_ctrl_0->cfg_ldpc_fwd_init_hd_if_cw_max_iter_0);
    reg_ldpc_dec_ctrl_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_CTRL_0, CFG_XXV_LDPC_DEC_INTERNAL_ENDIAN_SWAP_0, reg_ldpc_dec_ctrl_0, ldpc_dec_ctrl_0->cfg_xxv_ldpc_dec_internal_endian_swap_0);
    reg_ldpc_dec_ctrl_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_CTRL_0, CFG_XXV_LDPC_DEC_LAYER_7_START_SWAP_0, reg_ldpc_dec_ctrl_0, ldpc_dec_ctrl_0->cfg_xxv_ldpc_dec_layer_7_start_swap_0);
    reg_ldpc_dec_ctrl_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_CTRL_0, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_0, reg_ldpc_dec_ctrl_0, ldpc_dec_ctrl_0->cfg_xxv_ldpc_dec_max_iter_fail_0);
    reg_ldpc_dec_ctrl_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_CTRL_0, CFG_XXV_LDPC_ENC_BYPASS_FULL_ITLVR_0, reg_ldpc_dec_ctrl_0, ldpc_dec_ctrl_0->cfg_xxv_ldpc_enc_bypass_full_itlvr_0);
    reg_ldpc_dec_ctrl_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_CTRL_0, CFG_XXV_LDPC_ENC_BYPASS_USER_DITLVR_0, reg_ldpc_dec_ctrl_0, ldpc_dec_ctrl_0->cfg_xxv_ldpc_enc_bypass_user_ditlvr_0);
    reg_ldpc_dec_ctrl_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_CTRL_0, CFG_XXV_LDPC_DEC_BYPASS_ITLVR_0, reg_ldpc_dec_ctrl_0, ldpc_dec_ctrl_0->cfg_xxv_ldpc_dec_bypass_itlvr_0);
    reg_ldpc_dec_ctrl_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_CTRL_0, CFG_XXV_LDPC_DEC_BYPASS_DITLVR_0, reg_ldpc_dec_ctrl_0, ldpc_dec_ctrl_0->cfg_xxv_ldpc_dec_bypass_ditlvr_0);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_CTRL_0, reg_ldpc_dec_ctrl_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_ctrl_0_get(ldpc_ldpc_dec_ctrl_0 *ldpc_dec_ctrl_0)
{
    uint32_t reg_ldpc_dec_ctrl_0=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_dec_ctrl_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_CTRL_0, reg_ldpc_dec_ctrl_0);

    ldpc_dec_ctrl_0->cfg_ldpc_dec_softdata_en_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_CTRL_0, CFG_LDPC_DEC_SOFTDATA_EN_0, reg_ldpc_dec_ctrl_0);
    ldpc_dec_ctrl_0->cfg_wan_onu_mode_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_CTRL_0, CFG_WAN_ONU_MODE_0, reg_ldpc_dec_ctrl_0);
    ldpc_dec_ctrl_0->cfg_hsp_high_margin_mode_en_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_CTRL_0, CFG_HSP_HIGH_MARGIN_MODE_EN_0, reg_ldpc_dec_ctrl_0);
    ldpc_dec_ctrl_0->cfg_itu_hsp_puncturing_mode_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_CTRL_0, CFG_ITU_HSP_PUNCTURING_MODE_0, reg_ldpc_dec_ctrl_0);
    ldpc_dec_ctrl_0->cfg_itu_hsp_mode_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_CTRL_0, CFG_ITU_HSP_MODE_0, reg_ldpc_dec_ctrl_0);
    ldpc_dec_ctrl_0->cfg_ldpc_fwd_init_hd_if_cw_max_iter_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_CTRL_0, CFG_LDPC_FWD_INIT_HD_IF_CW_MAX_ITER_0, reg_ldpc_dec_ctrl_0);
    ldpc_dec_ctrl_0->cfg_xxv_ldpc_dec_internal_endian_swap_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_CTRL_0, CFG_XXV_LDPC_DEC_INTERNAL_ENDIAN_SWAP_0, reg_ldpc_dec_ctrl_0);
    ldpc_dec_ctrl_0->cfg_xxv_ldpc_dec_layer_7_start_swap_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_CTRL_0, CFG_XXV_LDPC_DEC_LAYER_7_START_SWAP_0, reg_ldpc_dec_ctrl_0);
    ldpc_dec_ctrl_0->cfg_xxv_ldpc_dec_max_iter_fail_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_CTRL_0, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_0, reg_ldpc_dec_ctrl_0);
    ldpc_dec_ctrl_0->cfg_xxv_ldpc_enc_bypass_full_itlvr_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_CTRL_0, CFG_XXV_LDPC_ENC_BYPASS_FULL_ITLVR_0, reg_ldpc_dec_ctrl_0);
    ldpc_dec_ctrl_0->cfg_xxv_ldpc_enc_bypass_user_ditlvr_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_CTRL_0, CFG_XXV_LDPC_ENC_BYPASS_USER_DITLVR_0, reg_ldpc_dec_ctrl_0);
    ldpc_dec_ctrl_0->cfg_xxv_ldpc_dec_bypass_itlvr_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_CTRL_0, CFG_XXV_LDPC_DEC_BYPASS_ITLVR_0, reg_ldpc_dec_ctrl_0);
    ldpc_dec_ctrl_0->cfg_xxv_ldpc_dec_bypass_ditlvr_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_CTRL_0, CFG_XXV_LDPC_DEC_BYPASS_DITLVR_0, reg_ldpc_dec_ctrl_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_scale_0_set(uint8_t cfg_xxv_ldpc_dec_scale_0)
{
    uint32_t reg_ldpc_dec_scale_0=0;

#ifdef VALIDATE_PARMS
    if((cfg_xxv_ldpc_dec_scale_0 >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_dec_scale_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SCALE_0, CFG_XXV_LDPC_DEC_SCALE_0, reg_ldpc_dec_scale_0, cfg_xxv_ldpc_dec_scale_0);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SCALE_0, reg_ldpc_dec_scale_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_scale_0_get(uint8_t *cfg_xxv_ldpc_dec_scale_0)
{
    uint32_t reg_ldpc_dec_scale_0=0;

#ifdef VALIDATE_PARMS
    if(!cfg_xxv_ldpc_dec_scale_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SCALE_0, reg_ldpc_dec_scale_0);

    *cfg_xxv_ldpc_dec_scale_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SCALE_0, CFG_XXV_LDPC_DEC_SCALE_0, reg_ldpc_dec_scale_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_llr_max_0_set(uint8_t cfg_xxv_ldpc_dec_llr_max_0)
{
    uint32_t reg_ldpc_dec_llr_max_0=0;

#ifdef VALIDATE_PARMS
    if((cfg_xxv_ldpc_dec_llr_max_0 >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_dec_llr_max_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_LLR_MAX_0, CFG_XXV_LDPC_DEC_LLR_MAX_0, reg_ldpc_dec_llr_max_0, cfg_xxv_ldpc_dec_llr_max_0);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_LLR_MAX_0, reg_ldpc_dec_llr_max_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_llr_max_0_get(uint8_t *cfg_xxv_ldpc_dec_llr_max_0)
{
    uint32_t reg_ldpc_dec_llr_max_0=0;

#ifdef VALIDATE_PARMS
    if(!cfg_xxv_ldpc_dec_llr_max_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_LLR_MAX_0, reg_ldpc_dec_llr_max_0);

    *cfg_xxv_ldpc_dec_llr_max_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_LLR_MAX_0, CFG_XXV_LDPC_DEC_LLR_MAX_0, reg_ldpc_dec_llr_max_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_llr_scale_0_set(uint8_t cfg_xxv_ldpc_dec_llr_offset_pos_0, uint8_t cfg_xxv_ldpc_dec_llr_max_offset_0, uint8_t cfg_xxv_ldpc_dec_llr_scale_0)
{
    uint32_t reg_ldpc_dec_llr_scale_0=0;

#ifdef VALIDATE_PARMS
    if((cfg_xxv_ldpc_dec_llr_offset_pos_0 >= _6BITS_MAX_VAL_) ||
       (cfg_xxv_ldpc_dec_llr_max_offset_0 >= _4BITS_MAX_VAL_) ||
       (cfg_xxv_ldpc_dec_llr_scale_0 >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_dec_llr_scale_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_LLR_SCALE_0, CFG_XXV_LDPC_DEC_LLR_OFFSET_POS_0, reg_ldpc_dec_llr_scale_0, cfg_xxv_ldpc_dec_llr_offset_pos_0);
    reg_ldpc_dec_llr_scale_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_LLR_SCALE_0, CFG_XXV_LDPC_DEC_LLR_MAX_OFFSET_0, reg_ldpc_dec_llr_scale_0, cfg_xxv_ldpc_dec_llr_max_offset_0);
    reg_ldpc_dec_llr_scale_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_LLR_SCALE_0, CFG_XXV_LDPC_DEC_LLR_SCALE_0, reg_ldpc_dec_llr_scale_0, cfg_xxv_ldpc_dec_llr_scale_0);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_LLR_SCALE_0, reg_ldpc_dec_llr_scale_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_llr_scale_0_get(uint8_t *cfg_xxv_ldpc_dec_llr_offset_pos_0, uint8_t *cfg_xxv_ldpc_dec_llr_max_offset_0, uint8_t *cfg_xxv_ldpc_dec_llr_scale_0)
{
    uint32_t reg_ldpc_dec_llr_scale_0=0;

#ifdef VALIDATE_PARMS
    if(!cfg_xxv_ldpc_dec_llr_offset_pos_0 || !cfg_xxv_ldpc_dec_llr_max_offset_0 || !cfg_xxv_ldpc_dec_llr_scale_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_LLR_SCALE_0, reg_ldpc_dec_llr_scale_0);

    *cfg_xxv_ldpc_dec_llr_offset_pos_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_LLR_SCALE_0, CFG_XXV_LDPC_DEC_LLR_OFFSET_POS_0, reg_ldpc_dec_llr_scale_0);
    *cfg_xxv_ldpc_dec_llr_max_offset_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_LLR_SCALE_0, CFG_XXV_LDPC_DEC_LLR_MAX_OFFSET_0, reg_ldpc_dec_llr_scale_0);
    *cfg_xxv_ldpc_dec_llr_scale_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_LLR_SCALE_0, CFG_XXV_LDPC_DEC_LLR_SCALE_0, reg_ldpc_dec_llr_scale_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_per_onu_iter_profiles_0_set(const ldpc_ldpc_dec_per_onu_iter_profiles_0 *ldpc_dec_per_onu_iter_profiles_0)
{
    uint32_t reg_ldpc_dec_per_onu_iter_profiles_0=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_dec_per_onu_iter_profiles_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ldpc_dec_per_onu_iter_profiles_0->cfg_xxv_ldpc_dec_max_iter_fail_prof_3_0 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_per_onu_iter_profiles_0->cfg_xxv_ldpc_dec_max_iter_fail_prof_2_0 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_per_onu_iter_profiles_0->cfg_xxv_ldpc_dec_max_iter_fail_prof_1_0 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_per_onu_iter_profiles_0->cfg_xxv_ldpc_dec_max_iter_fail_prof_0_0 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_per_onu_iter_profiles_0->cfg_xxv_ldpc_dec_max_iter_fail_prof_en_0 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_dec_per_onu_iter_profiles_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILES_0, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_3_0, reg_ldpc_dec_per_onu_iter_profiles_0, ldpc_dec_per_onu_iter_profiles_0->cfg_xxv_ldpc_dec_max_iter_fail_prof_3_0);
    reg_ldpc_dec_per_onu_iter_profiles_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILES_0, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_2_0, reg_ldpc_dec_per_onu_iter_profiles_0, ldpc_dec_per_onu_iter_profiles_0->cfg_xxv_ldpc_dec_max_iter_fail_prof_2_0);
    reg_ldpc_dec_per_onu_iter_profiles_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILES_0, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_1_0, reg_ldpc_dec_per_onu_iter_profiles_0, ldpc_dec_per_onu_iter_profiles_0->cfg_xxv_ldpc_dec_max_iter_fail_prof_1_0);
    reg_ldpc_dec_per_onu_iter_profiles_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILES_0, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_0_0, reg_ldpc_dec_per_onu_iter_profiles_0, ldpc_dec_per_onu_iter_profiles_0->cfg_xxv_ldpc_dec_max_iter_fail_prof_0_0);
    reg_ldpc_dec_per_onu_iter_profiles_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILES_0, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_EN_0, reg_ldpc_dec_per_onu_iter_profiles_0, ldpc_dec_per_onu_iter_profiles_0->cfg_xxv_ldpc_dec_max_iter_fail_prof_en_0);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILES_0, reg_ldpc_dec_per_onu_iter_profiles_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_per_onu_iter_profiles_0_get(ldpc_ldpc_dec_per_onu_iter_profiles_0 *ldpc_dec_per_onu_iter_profiles_0)
{
    uint32_t reg_ldpc_dec_per_onu_iter_profiles_0=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_dec_per_onu_iter_profiles_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILES_0, reg_ldpc_dec_per_onu_iter_profiles_0);

    ldpc_dec_per_onu_iter_profiles_0->cfg_xxv_ldpc_dec_max_iter_fail_prof_3_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILES_0, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_3_0, reg_ldpc_dec_per_onu_iter_profiles_0);
    ldpc_dec_per_onu_iter_profiles_0->cfg_xxv_ldpc_dec_max_iter_fail_prof_2_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILES_0, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_2_0, reg_ldpc_dec_per_onu_iter_profiles_0);
    ldpc_dec_per_onu_iter_profiles_0->cfg_xxv_ldpc_dec_max_iter_fail_prof_1_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILES_0, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_1_0, reg_ldpc_dec_per_onu_iter_profiles_0);
    ldpc_dec_per_onu_iter_profiles_0->cfg_xxv_ldpc_dec_max_iter_fail_prof_0_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILES_0, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_0_0, reg_ldpc_dec_per_onu_iter_profiles_0);
    ldpc_dec_per_onu_iter_profiles_0->cfg_xxv_ldpc_dec_max_iter_fail_prof_en_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILES_0, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_EN_0, reg_ldpc_dec_per_onu_iter_profiles_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_early_fail_det_0_set(uint16_t cfg_ldpc_early_cw_fail_par_cnt_thresh_0, uint8_t cfg_ldpc_early_cw_fail_det_iter_0, bdmf_boolean cfg_ldpc_early_cw_fail_det_en_0)
{
    uint32_t reg_ldpc_dec_early_fail_det_0=0;

#ifdef VALIDATE_PARMS
    if((cfg_ldpc_early_cw_fail_par_cnt_thresh_0 >= _11BITS_MAX_VAL_) ||
       (cfg_ldpc_early_cw_fail_det_iter_0 >= _4BITS_MAX_VAL_) ||
       (cfg_ldpc_early_cw_fail_det_en_0 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_dec_early_fail_det_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_EARLY_FAIL_DET_0, CFG_LDPC_EARLY_CW_FAIL_PAR_CNT_THRESH_0, reg_ldpc_dec_early_fail_det_0, cfg_ldpc_early_cw_fail_par_cnt_thresh_0);
    reg_ldpc_dec_early_fail_det_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_EARLY_FAIL_DET_0, CFG_LDPC_EARLY_CW_FAIL_DET_ITER_0, reg_ldpc_dec_early_fail_det_0, cfg_ldpc_early_cw_fail_det_iter_0);
    reg_ldpc_dec_early_fail_det_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_EARLY_FAIL_DET_0, CFG_LDPC_EARLY_CW_FAIL_DET_EN_0, reg_ldpc_dec_early_fail_det_0, cfg_ldpc_early_cw_fail_det_en_0);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_EARLY_FAIL_DET_0, reg_ldpc_dec_early_fail_det_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_early_fail_det_0_get(uint16_t *cfg_ldpc_early_cw_fail_par_cnt_thresh_0, uint8_t *cfg_ldpc_early_cw_fail_det_iter_0, bdmf_boolean *cfg_ldpc_early_cw_fail_det_en_0)
{
    uint32_t reg_ldpc_dec_early_fail_det_0=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_early_cw_fail_par_cnt_thresh_0 || !cfg_ldpc_early_cw_fail_det_iter_0 || !cfg_ldpc_early_cw_fail_det_en_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_EARLY_FAIL_DET_0, reg_ldpc_dec_early_fail_det_0);

    *cfg_ldpc_early_cw_fail_par_cnt_thresh_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_EARLY_FAIL_DET_0, CFG_LDPC_EARLY_CW_FAIL_PAR_CNT_THRESH_0, reg_ldpc_dec_early_fail_det_0);
    *cfg_ldpc_early_cw_fail_det_iter_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_EARLY_FAIL_DET_0, CFG_LDPC_EARLY_CW_FAIL_DET_ITER_0, reg_ldpc_dec_early_fail_det_0);
    *cfg_ldpc_early_cw_fail_det_en_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_EARLY_FAIL_DET_0, CFG_LDPC_EARLY_CW_FAIL_DET_EN_0, reg_ldpc_dec_early_fail_det_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_dyn_scaling_0_set(bdmf_boolean cfg_ldpc_dynamic_c2v_scaling_en_0)
{
    uint32_t reg_ldpc_dec_dyn_scaling_0=0;

#ifdef VALIDATE_PARMS
    if((cfg_ldpc_dynamic_c2v_scaling_en_0 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_dec_dyn_scaling_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALING_0, CFG_LDPC_DYNAMIC_C2V_SCALING_EN_0, reg_ldpc_dec_dyn_scaling_0, cfg_ldpc_dynamic_c2v_scaling_en_0);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_DYN_SCALING_0, reg_ldpc_dec_dyn_scaling_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_dyn_scaling_0_get(bdmf_boolean *cfg_ldpc_dynamic_c2v_scaling_en_0)
{
    uint32_t reg_ldpc_dec_dyn_scaling_0=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_dynamic_c2v_scaling_en_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_DYN_SCALING_0, reg_ldpc_dec_dyn_scaling_0);

    *cfg_ldpc_dynamic_c2v_scaling_en_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALING_0, CFG_LDPC_DYNAMIC_C2V_SCALING_EN_0, reg_ldpc_dec_dyn_scaling_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_0_0_set(const ldpc_ldpc_dec_dyn_scale_thresh_0_0 *ldpc_dec_dyn_scale_thresh_0_0)
{
    uint32_t reg_ldpc_dec_dyn_scale_thresh_0_0=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_dec_dyn_scale_thresh_0_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ldpc_dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_7_0 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_6_0 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_5_0 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_4_0 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_3_0 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_2_0 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_1_0 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_0_0 >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_dec_dyn_scale_thresh_0_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_7_0, reg_ldpc_dec_dyn_scale_thresh_0_0, ldpc_dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_7_0);
    reg_ldpc_dec_dyn_scale_thresh_0_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_6_0, reg_ldpc_dec_dyn_scale_thresh_0_0, ldpc_dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_6_0);
    reg_ldpc_dec_dyn_scale_thresh_0_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_5_0, reg_ldpc_dec_dyn_scale_thresh_0_0, ldpc_dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_5_0);
    reg_ldpc_dec_dyn_scale_thresh_0_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_4_0, reg_ldpc_dec_dyn_scale_thresh_0_0, ldpc_dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_4_0);
    reg_ldpc_dec_dyn_scale_thresh_0_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_3_0, reg_ldpc_dec_dyn_scale_thresh_0_0, ldpc_dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_3_0);
    reg_ldpc_dec_dyn_scale_thresh_0_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_2_0, reg_ldpc_dec_dyn_scale_thresh_0_0, ldpc_dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_2_0);
    reg_ldpc_dec_dyn_scale_thresh_0_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_1_0, reg_ldpc_dec_dyn_scale_thresh_0_0, ldpc_dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_1_0);
    reg_ldpc_dec_dyn_scale_thresh_0_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_0_0, reg_ldpc_dec_dyn_scale_thresh_0_0, ldpc_dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_0_0);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_0, reg_ldpc_dec_dyn_scale_thresh_0_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_0_0_get(ldpc_ldpc_dec_dyn_scale_thresh_0_0 *ldpc_dec_dyn_scale_thresh_0_0)
{
    uint32_t reg_ldpc_dec_dyn_scale_thresh_0_0=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_dec_dyn_scale_thresh_0_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_0, reg_ldpc_dec_dyn_scale_thresh_0_0);

    ldpc_dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_7_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_7_0, reg_ldpc_dec_dyn_scale_thresh_0_0);
    ldpc_dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_6_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_6_0, reg_ldpc_dec_dyn_scale_thresh_0_0);
    ldpc_dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_5_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_5_0, reg_ldpc_dec_dyn_scale_thresh_0_0);
    ldpc_dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_4_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_4_0, reg_ldpc_dec_dyn_scale_thresh_0_0);
    ldpc_dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_3_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_3_0, reg_ldpc_dec_dyn_scale_thresh_0_0);
    ldpc_dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_2_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_2_0, reg_ldpc_dec_dyn_scale_thresh_0_0);
    ldpc_dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_1_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_1_0, reg_ldpc_dec_dyn_scale_thresh_0_0);
    ldpc_dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_0_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_0_0, reg_ldpc_dec_dyn_scale_thresh_0_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_1_0_set(const ldpc_ldpc_dec_dyn_scale_thresh_1_0 *ldpc_dec_dyn_scale_thresh_1_0)
{
    uint32_t reg_ldpc_dec_dyn_scale_thresh_1_0=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_dec_dyn_scale_thresh_1_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ldpc_dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_15_0 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_14_0 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_13_0 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_12_0 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_11_0 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_10_0 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_9_0 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_8_0 >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_dec_dyn_scale_thresh_1_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_15_0, reg_ldpc_dec_dyn_scale_thresh_1_0, ldpc_dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_15_0);
    reg_ldpc_dec_dyn_scale_thresh_1_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_14_0, reg_ldpc_dec_dyn_scale_thresh_1_0, ldpc_dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_14_0);
    reg_ldpc_dec_dyn_scale_thresh_1_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_13_0, reg_ldpc_dec_dyn_scale_thresh_1_0, ldpc_dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_13_0);
    reg_ldpc_dec_dyn_scale_thresh_1_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_12_0, reg_ldpc_dec_dyn_scale_thresh_1_0, ldpc_dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_12_0);
    reg_ldpc_dec_dyn_scale_thresh_1_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_11_0, reg_ldpc_dec_dyn_scale_thresh_1_0, ldpc_dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_11_0);
    reg_ldpc_dec_dyn_scale_thresh_1_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_10_0, reg_ldpc_dec_dyn_scale_thresh_1_0, ldpc_dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_10_0);
    reg_ldpc_dec_dyn_scale_thresh_1_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_9_0, reg_ldpc_dec_dyn_scale_thresh_1_0, ldpc_dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_9_0);
    reg_ldpc_dec_dyn_scale_thresh_1_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_8_0, reg_ldpc_dec_dyn_scale_thresh_1_0, ldpc_dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_8_0);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_0, reg_ldpc_dec_dyn_scale_thresh_1_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_1_0_get(ldpc_ldpc_dec_dyn_scale_thresh_1_0 *ldpc_dec_dyn_scale_thresh_1_0)
{
    uint32_t reg_ldpc_dec_dyn_scale_thresh_1_0=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_dec_dyn_scale_thresh_1_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_0, reg_ldpc_dec_dyn_scale_thresh_1_0);

    ldpc_dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_15_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_15_0, reg_ldpc_dec_dyn_scale_thresh_1_0);
    ldpc_dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_14_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_14_0, reg_ldpc_dec_dyn_scale_thresh_1_0);
    ldpc_dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_13_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_13_0, reg_ldpc_dec_dyn_scale_thresh_1_0);
    ldpc_dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_12_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_12_0, reg_ldpc_dec_dyn_scale_thresh_1_0);
    ldpc_dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_11_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_11_0, reg_ldpc_dec_dyn_scale_thresh_1_0);
    ldpc_dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_10_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_10_0, reg_ldpc_dec_dyn_scale_thresh_1_0);
    ldpc_dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_9_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_9_0, reg_ldpc_dec_dyn_scale_thresh_1_0);
    ldpc_dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_8_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_8_0, reg_ldpc_dec_dyn_scale_thresh_1_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_load_det_0_set(bdmf_boolean cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_0, uint8_t ldpc_dec_rt_status_avg_iter_cnt_0)
{
    uint32_t reg_ldpc_dec_load_det_0=0;

#ifdef VALIDATE_PARMS
    if((cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_0 >= _1BITS_MAX_VAL_) ||
       (ldpc_dec_rt_status_avg_iter_cnt_0 >= _5BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_dec_load_det_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_LOAD_DET_0, CFG_LDPC_DEC_CLR_RT_STATUS_AVG_ITER_CNT_0, reg_ldpc_dec_load_det_0, cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_0);
    reg_ldpc_dec_load_det_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_LOAD_DET_0, LDPC_DEC_RT_STATUS_AVG_ITER_CNT_0, reg_ldpc_dec_load_det_0, ldpc_dec_rt_status_avg_iter_cnt_0);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_LOAD_DET_0, reg_ldpc_dec_load_det_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_load_det_0_get(bdmf_boolean *cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_0, uint8_t *ldpc_dec_rt_status_avg_iter_cnt_0)
{
    uint32_t reg_ldpc_dec_load_det_0=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_0 || !ldpc_dec_rt_status_avg_iter_cnt_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_LOAD_DET_0, reg_ldpc_dec_load_det_0);

    *cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_LOAD_DET_0, CFG_LDPC_DEC_CLR_RT_STATUS_AVG_ITER_CNT_0, reg_ldpc_dec_load_det_0);
    *ldpc_dec_rt_status_avg_iter_cnt_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_LOAD_DET_0, LDPC_DEC_RT_STATUS_AVG_ITER_CNT_0, reg_ldpc_dec_load_det_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_stat_cw_cnt_0_set(uint32_t xxv_ldpc_dec_stat_cw_cnt_0)
{
    uint32_t reg_ldpc_dec_stat_cw_cnt_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_stat_cw_cnt_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_STAT_CW_CNT_0, XXV_LDPC_DEC_STAT_CW_CNT_0, reg_ldpc_dec_stat_cw_cnt_0, xxv_ldpc_dec_stat_cw_cnt_0);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_STAT_CW_CNT_0, reg_ldpc_dec_stat_cw_cnt_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_stat_cw_cnt_0_get(uint32_t *xxv_ldpc_dec_stat_cw_cnt_0)
{
    uint32_t reg_ldpc_dec_stat_cw_cnt_0=0;

#ifdef VALIDATE_PARMS
    if(!xxv_ldpc_dec_stat_cw_cnt_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_STAT_CW_CNT_0, reg_ldpc_dec_stat_cw_cnt_0);

    *xxv_ldpc_dec_stat_cw_cnt_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_STAT_CW_CNT_0, XXV_LDPC_DEC_STAT_CW_CNT_0, reg_ldpc_dec_stat_cw_cnt_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_stat_cw_fail_cnt_0_set(uint32_t xxv_ldpc_dec_stat_cw_fail_cnt_0)
{
    uint32_t reg_ldpc_dec_stat_cw_fail_cnt_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_stat_cw_fail_cnt_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_STAT_CW_FAIL_CNT_0, XXV_LDPC_DEC_STAT_CW_FAIL_CNT_0, reg_ldpc_dec_stat_cw_fail_cnt_0, xxv_ldpc_dec_stat_cw_fail_cnt_0);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_STAT_CW_FAIL_CNT_0, reg_ldpc_dec_stat_cw_fail_cnt_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_stat_cw_fail_cnt_0_get(uint32_t *xxv_ldpc_dec_stat_cw_fail_cnt_0)
{
    uint32_t reg_ldpc_dec_stat_cw_fail_cnt_0=0;

#ifdef VALIDATE_PARMS
    if(!xxv_ldpc_dec_stat_cw_fail_cnt_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_STAT_CW_FAIL_CNT_0, reg_ldpc_dec_stat_cw_fail_cnt_0);

    *xxv_ldpc_dec_stat_cw_fail_cnt_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_STAT_CW_FAIL_CNT_0, XXV_LDPC_DEC_STAT_CW_FAIL_CNT_0, reg_ldpc_dec_stat_cw_fail_cnt_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_stat_biterr_01_cnt_0_set(uint32_t xxv_ldpc_dec_stat_biterr_01_cnt_0)
{
    uint32_t reg_ldpc_dec_stat_biterr_01_cnt_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_stat_biterr_01_cnt_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_STAT_BITERR_01_CNT_0, XXV_LDPC_DEC_STAT_BITERR_01_CNT_0, reg_ldpc_dec_stat_biterr_01_cnt_0, xxv_ldpc_dec_stat_biterr_01_cnt_0);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_STAT_BITERR_01_CNT_0, reg_ldpc_dec_stat_biterr_01_cnt_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_stat_biterr_01_cnt_0_get(uint32_t *xxv_ldpc_dec_stat_biterr_01_cnt_0)
{
    uint32_t reg_ldpc_dec_stat_biterr_01_cnt_0=0;

#ifdef VALIDATE_PARMS
    if(!xxv_ldpc_dec_stat_biterr_01_cnt_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_STAT_BITERR_01_CNT_0, reg_ldpc_dec_stat_biterr_01_cnt_0);

    *xxv_ldpc_dec_stat_biterr_01_cnt_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_STAT_BITERR_01_CNT_0, XXV_LDPC_DEC_STAT_BITERR_01_CNT_0, reg_ldpc_dec_stat_biterr_01_cnt_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_stat_biterr_10_cnt_0_set(uint32_t xxv_ldpc_dec_stat_biterr_10_cnt_0)
{
    uint32_t reg_ldpc_dec_stat_biterr_10_cnt_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_stat_biterr_10_cnt_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_STAT_BITERR_10_CNT_0, XXV_LDPC_DEC_STAT_BITERR_10_CNT_0, reg_ldpc_dec_stat_biterr_10_cnt_0, xxv_ldpc_dec_stat_biterr_10_cnt_0);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_STAT_BITERR_10_CNT_0, reg_ldpc_dec_stat_biterr_10_cnt_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_stat_biterr_10_cnt_0_get(uint32_t *xxv_ldpc_dec_stat_biterr_10_cnt_0)
{
    uint32_t reg_ldpc_dec_stat_biterr_10_cnt_0=0;

#ifdef VALIDATE_PARMS
    if(!xxv_ldpc_dec_stat_biterr_10_cnt_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_STAT_BITERR_10_CNT_0, reg_ldpc_dec_stat_biterr_10_cnt_0);

    *xxv_ldpc_dec_stat_biterr_10_cnt_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_STAT_BITERR_10_CNT_0, XXV_LDPC_DEC_STAT_BITERR_10_CNT_0, reg_ldpc_dec_stat_biterr_10_cnt_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_enc_itu_onu_tx_latency_cfg_set(uint16_t cfg_ldpc_enc_itu_onu_tx_latency_threshold)
{
    uint32_t reg_ldpc_enc_itu_onu_tx_latency_cfg=0;

#ifdef VALIDATE_PARMS
    if((cfg_ldpc_enc_itu_onu_tx_latency_threshold >= _9BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_enc_itu_onu_tx_latency_cfg = RU_FIELD_SET(0, LDPC, LDPC_ENC_ITU_ONU_TX_LATENCY_CFG, CFG_LDPC_ENC_ITU_ONU_TX_LATENCY_THRESHOLD, reg_ldpc_enc_itu_onu_tx_latency_cfg, cfg_ldpc_enc_itu_onu_tx_latency_threshold);

    RU_REG_WRITE(0, LDPC, LDPC_ENC_ITU_ONU_TX_LATENCY_CFG, reg_ldpc_enc_itu_onu_tx_latency_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_enc_itu_onu_tx_latency_cfg_get(uint16_t *cfg_ldpc_enc_itu_onu_tx_latency_threshold)
{
    uint32_t reg_ldpc_enc_itu_onu_tx_latency_cfg=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_enc_itu_onu_tx_latency_threshold)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_ENC_ITU_ONU_TX_LATENCY_CFG, reg_ldpc_enc_itu_onu_tx_latency_cfg);

    *cfg_ldpc_enc_itu_onu_tx_latency_threshold = RU_FIELD_GET(0, LDPC, LDPC_ENC_ITU_ONU_TX_LATENCY_CFG, CFG_LDPC_ENC_ITU_ONU_TX_LATENCY_THRESHOLD, reg_ldpc_enc_itu_onu_tx_latency_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_ctrl_1_set(const ldpc_ldpc_dec_ctrl_1 *ldpc_dec_ctrl_1)
{
    uint32_t reg_ldpc_dec_ctrl_1=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_dec_ctrl_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ldpc_dec_ctrl_1->cfg_itu_hsp_puncturing_mode_1 >= _1BITS_MAX_VAL_) ||
       (ldpc_dec_ctrl_1->cfg_itu_hsp_mode_1 >= _1BITS_MAX_VAL_) ||
       (ldpc_dec_ctrl_1->cfg_ldpc_fwd_init_hd_if_cw_max_iter_1 >= _1BITS_MAX_VAL_) ||
       (ldpc_dec_ctrl_1->cfg_xxv_ldpc_dec_internal_endian_swap_1 >= _1BITS_MAX_VAL_) ||
       (ldpc_dec_ctrl_1->cfg_xxv_ldpc_dec_layer_7_start_swap_1 >= _1BITS_MAX_VAL_) ||
       (ldpc_dec_ctrl_1->cfg_xxv_ldpc_dec_max_iter_fail_1 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_ctrl_1->cfg_xxv_ldpc_enc_bypass_full_itlvr_1 >= _1BITS_MAX_VAL_) ||
       (ldpc_dec_ctrl_1->cfg_xxv_ldpc_enc_bypass_user_ditlvr_1 >= _1BITS_MAX_VAL_) ||
       (ldpc_dec_ctrl_1->cfg_xxv_ldpc_dec_bypass_itlvr_1 >= _1BITS_MAX_VAL_) ||
       (ldpc_dec_ctrl_1->cfg_xxv_ldpc_dec_bypass_ditlvr_1 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_dec_ctrl_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_CTRL_1, CFG_ITU_HSP_PUNCTURING_MODE_1, reg_ldpc_dec_ctrl_1, ldpc_dec_ctrl_1->cfg_itu_hsp_puncturing_mode_1);
    reg_ldpc_dec_ctrl_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_CTRL_1, CFG_ITU_HSP_MODE_1, reg_ldpc_dec_ctrl_1, ldpc_dec_ctrl_1->cfg_itu_hsp_mode_1);
    reg_ldpc_dec_ctrl_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_CTRL_1, CFG_LDPC_FWD_INIT_HD_IF_CW_MAX_ITER_1, reg_ldpc_dec_ctrl_1, ldpc_dec_ctrl_1->cfg_ldpc_fwd_init_hd_if_cw_max_iter_1);
    reg_ldpc_dec_ctrl_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_CTRL_1, CFG_XXV_LDPC_DEC_INTERNAL_ENDIAN_SWAP_1, reg_ldpc_dec_ctrl_1, ldpc_dec_ctrl_1->cfg_xxv_ldpc_dec_internal_endian_swap_1);
    reg_ldpc_dec_ctrl_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_CTRL_1, CFG_XXV_LDPC_DEC_LAYER_7_START_SWAP_1, reg_ldpc_dec_ctrl_1, ldpc_dec_ctrl_1->cfg_xxv_ldpc_dec_layer_7_start_swap_1);
    reg_ldpc_dec_ctrl_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_CTRL_1, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_1, reg_ldpc_dec_ctrl_1, ldpc_dec_ctrl_1->cfg_xxv_ldpc_dec_max_iter_fail_1);
    reg_ldpc_dec_ctrl_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_CTRL_1, CFG_XXV_LDPC_ENC_BYPASS_FULL_ITLVR_1, reg_ldpc_dec_ctrl_1, ldpc_dec_ctrl_1->cfg_xxv_ldpc_enc_bypass_full_itlvr_1);
    reg_ldpc_dec_ctrl_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_CTRL_1, CFG_XXV_LDPC_ENC_BYPASS_USER_DITLVR_1, reg_ldpc_dec_ctrl_1, ldpc_dec_ctrl_1->cfg_xxv_ldpc_enc_bypass_user_ditlvr_1);
    reg_ldpc_dec_ctrl_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_CTRL_1, CFG_XXV_LDPC_DEC_BYPASS_ITLVR_1, reg_ldpc_dec_ctrl_1, ldpc_dec_ctrl_1->cfg_xxv_ldpc_dec_bypass_itlvr_1);
    reg_ldpc_dec_ctrl_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_CTRL_1, CFG_XXV_LDPC_DEC_BYPASS_DITLVR_1, reg_ldpc_dec_ctrl_1, ldpc_dec_ctrl_1->cfg_xxv_ldpc_dec_bypass_ditlvr_1);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_CTRL_1, reg_ldpc_dec_ctrl_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_ctrl_1_get(ldpc_ldpc_dec_ctrl_1 *ldpc_dec_ctrl_1)
{
    uint32_t reg_ldpc_dec_ctrl_1=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_dec_ctrl_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_CTRL_1, reg_ldpc_dec_ctrl_1);

    ldpc_dec_ctrl_1->cfg_itu_hsp_puncturing_mode_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_CTRL_1, CFG_ITU_HSP_PUNCTURING_MODE_1, reg_ldpc_dec_ctrl_1);
    ldpc_dec_ctrl_1->cfg_itu_hsp_mode_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_CTRL_1, CFG_ITU_HSP_MODE_1, reg_ldpc_dec_ctrl_1);
    ldpc_dec_ctrl_1->cfg_ldpc_fwd_init_hd_if_cw_max_iter_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_CTRL_1, CFG_LDPC_FWD_INIT_HD_IF_CW_MAX_ITER_1, reg_ldpc_dec_ctrl_1);
    ldpc_dec_ctrl_1->cfg_xxv_ldpc_dec_internal_endian_swap_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_CTRL_1, CFG_XXV_LDPC_DEC_INTERNAL_ENDIAN_SWAP_1, reg_ldpc_dec_ctrl_1);
    ldpc_dec_ctrl_1->cfg_xxv_ldpc_dec_layer_7_start_swap_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_CTRL_1, CFG_XXV_LDPC_DEC_LAYER_7_START_SWAP_1, reg_ldpc_dec_ctrl_1);
    ldpc_dec_ctrl_1->cfg_xxv_ldpc_dec_max_iter_fail_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_CTRL_1, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_1, reg_ldpc_dec_ctrl_1);
    ldpc_dec_ctrl_1->cfg_xxv_ldpc_enc_bypass_full_itlvr_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_CTRL_1, CFG_XXV_LDPC_ENC_BYPASS_FULL_ITLVR_1, reg_ldpc_dec_ctrl_1);
    ldpc_dec_ctrl_1->cfg_xxv_ldpc_enc_bypass_user_ditlvr_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_CTRL_1, CFG_XXV_LDPC_ENC_BYPASS_USER_DITLVR_1, reg_ldpc_dec_ctrl_1);
    ldpc_dec_ctrl_1->cfg_xxv_ldpc_dec_bypass_itlvr_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_CTRL_1, CFG_XXV_LDPC_DEC_BYPASS_ITLVR_1, reg_ldpc_dec_ctrl_1);
    ldpc_dec_ctrl_1->cfg_xxv_ldpc_dec_bypass_ditlvr_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_CTRL_1, CFG_XXV_LDPC_DEC_BYPASS_DITLVR_1, reg_ldpc_dec_ctrl_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_scale_1_set(uint8_t cfg_xxv_ldpc_dec_scale_1)
{
    uint32_t reg_ldpc_dec_scale_1=0;

#ifdef VALIDATE_PARMS
    if((cfg_xxv_ldpc_dec_scale_1 >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_dec_scale_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SCALE_1, CFG_XXV_LDPC_DEC_SCALE_1, reg_ldpc_dec_scale_1, cfg_xxv_ldpc_dec_scale_1);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SCALE_1, reg_ldpc_dec_scale_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_scale_1_get(uint8_t *cfg_xxv_ldpc_dec_scale_1)
{
    uint32_t reg_ldpc_dec_scale_1=0;

#ifdef VALIDATE_PARMS
    if(!cfg_xxv_ldpc_dec_scale_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SCALE_1, reg_ldpc_dec_scale_1);

    *cfg_xxv_ldpc_dec_scale_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SCALE_1, CFG_XXV_LDPC_DEC_SCALE_1, reg_ldpc_dec_scale_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_llr_max_1_set(uint8_t cfg_xxv_ldpc_dec_llr_max_1)
{
    uint32_t reg_ldpc_dec_llr_max_1=0;

#ifdef VALIDATE_PARMS
    if((cfg_xxv_ldpc_dec_llr_max_1 >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_dec_llr_max_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_LLR_MAX_1, CFG_XXV_LDPC_DEC_LLR_MAX_1, reg_ldpc_dec_llr_max_1, cfg_xxv_ldpc_dec_llr_max_1);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_LLR_MAX_1, reg_ldpc_dec_llr_max_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_llr_max_1_get(uint8_t *cfg_xxv_ldpc_dec_llr_max_1)
{
    uint32_t reg_ldpc_dec_llr_max_1=0;

#ifdef VALIDATE_PARMS
    if(!cfg_xxv_ldpc_dec_llr_max_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_LLR_MAX_1, reg_ldpc_dec_llr_max_1);

    *cfg_xxv_ldpc_dec_llr_max_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_LLR_MAX_1, CFG_XXV_LDPC_DEC_LLR_MAX_1, reg_ldpc_dec_llr_max_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_llr_scale_1_set(uint8_t cfg_xxv_ldpc_dec_llr_offset_pos_1, uint8_t cfg_xxv_ldpc_dec_llr_max_offset_1, uint8_t cfg_xxv_ldpc_dec_llr_scale_1)
{
    uint32_t reg_ldpc_dec_llr_scale_1=0;

#ifdef VALIDATE_PARMS
    if((cfg_xxv_ldpc_dec_llr_offset_pos_1 >= _6BITS_MAX_VAL_) ||
       (cfg_xxv_ldpc_dec_llr_max_offset_1 >= _4BITS_MAX_VAL_) ||
       (cfg_xxv_ldpc_dec_llr_scale_1 >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_dec_llr_scale_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_LLR_SCALE_1, CFG_XXV_LDPC_DEC_LLR_OFFSET_POS_1, reg_ldpc_dec_llr_scale_1, cfg_xxv_ldpc_dec_llr_offset_pos_1);
    reg_ldpc_dec_llr_scale_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_LLR_SCALE_1, CFG_XXV_LDPC_DEC_LLR_MAX_OFFSET_1, reg_ldpc_dec_llr_scale_1, cfg_xxv_ldpc_dec_llr_max_offset_1);
    reg_ldpc_dec_llr_scale_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_LLR_SCALE_1, CFG_XXV_LDPC_DEC_LLR_SCALE_1, reg_ldpc_dec_llr_scale_1, cfg_xxv_ldpc_dec_llr_scale_1);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_LLR_SCALE_1, reg_ldpc_dec_llr_scale_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_llr_scale_1_get(uint8_t *cfg_xxv_ldpc_dec_llr_offset_pos_1, uint8_t *cfg_xxv_ldpc_dec_llr_max_offset_1, uint8_t *cfg_xxv_ldpc_dec_llr_scale_1)
{
    uint32_t reg_ldpc_dec_llr_scale_1=0;

#ifdef VALIDATE_PARMS
    if(!cfg_xxv_ldpc_dec_llr_offset_pos_1 || !cfg_xxv_ldpc_dec_llr_max_offset_1 || !cfg_xxv_ldpc_dec_llr_scale_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_LLR_SCALE_1, reg_ldpc_dec_llr_scale_1);

    *cfg_xxv_ldpc_dec_llr_offset_pos_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_LLR_SCALE_1, CFG_XXV_LDPC_DEC_LLR_OFFSET_POS_1, reg_ldpc_dec_llr_scale_1);
    *cfg_xxv_ldpc_dec_llr_max_offset_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_LLR_SCALE_1, CFG_XXV_LDPC_DEC_LLR_MAX_OFFSET_1, reg_ldpc_dec_llr_scale_1);
    *cfg_xxv_ldpc_dec_llr_scale_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_LLR_SCALE_1, CFG_XXV_LDPC_DEC_LLR_SCALE_1, reg_ldpc_dec_llr_scale_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_per_onu_iter_profiles_1_set(const ldpc_ldpc_dec_per_onu_iter_profiles_1 *ldpc_dec_per_onu_iter_profiles_1)
{
    uint32_t reg_ldpc_dec_per_onu_iter_profiles_1=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_dec_per_onu_iter_profiles_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ldpc_dec_per_onu_iter_profiles_1->cfg_xxv_ldpc_dec_max_iter_fail_prof_3_1 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_per_onu_iter_profiles_1->cfg_xxv_ldpc_dec_max_iter_fail_prof_2_1 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_per_onu_iter_profiles_1->cfg_xxv_ldpc_dec_max_iter_fail_prof_1_1 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_per_onu_iter_profiles_1->cfg_xxv_ldpc_dec_max_iter_fail_prof_0_1 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_per_onu_iter_profiles_1->cfg_xxv_ldpc_dec_max_iter_fail_prof_en_1 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_dec_per_onu_iter_profiles_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILES_1, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_3_1, reg_ldpc_dec_per_onu_iter_profiles_1, ldpc_dec_per_onu_iter_profiles_1->cfg_xxv_ldpc_dec_max_iter_fail_prof_3_1);
    reg_ldpc_dec_per_onu_iter_profiles_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILES_1, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_2_1, reg_ldpc_dec_per_onu_iter_profiles_1, ldpc_dec_per_onu_iter_profiles_1->cfg_xxv_ldpc_dec_max_iter_fail_prof_2_1);
    reg_ldpc_dec_per_onu_iter_profiles_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILES_1, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_1_1, reg_ldpc_dec_per_onu_iter_profiles_1, ldpc_dec_per_onu_iter_profiles_1->cfg_xxv_ldpc_dec_max_iter_fail_prof_1_1);
    reg_ldpc_dec_per_onu_iter_profiles_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILES_1, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_0_1, reg_ldpc_dec_per_onu_iter_profiles_1, ldpc_dec_per_onu_iter_profiles_1->cfg_xxv_ldpc_dec_max_iter_fail_prof_0_1);
    reg_ldpc_dec_per_onu_iter_profiles_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILES_1, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_EN_1, reg_ldpc_dec_per_onu_iter_profiles_1, ldpc_dec_per_onu_iter_profiles_1->cfg_xxv_ldpc_dec_max_iter_fail_prof_en_1);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILES_1, reg_ldpc_dec_per_onu_iter_profiles_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_per_onu_iter_profiles_1_get(ldpc_ldpc_dec_per_onu_iter_profiles_1 *ldpc_dec_per_onu_iter_profiles_1)
{
    uint32_t reg_ldpc_dec_per_onu_iter_profiles_1=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_dec_per_onu_iter_profiles_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILES_1, reg_ldpc_dec_per_onu_iter_profiles_1);

    ldpc_dec_per_onu_iter_profiles_1->cfg_xxv_ldpc_dec_max_iter_fail_prof_3_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILES_1, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_3_1, reg_ldpc_dec_per_onu_iter_profiles_1);
    ldpc_dec_per_onu_iter_profiles_1->cfg_xxv_ldpc_dec_max_iter_fail_prof_2_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILES_1, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_2_1, reg_ldpc_dec_per_onu_iter_profiles_1);
    ldpc_dec_per_onu_iter_profiles_1->cfg_xxv_ldpc_dec_max_iter_fail_prof_1_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILES_1, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_1_1, reg_ldpc_dec_per_onu_iter_profiles_1);
    ldpc_dec_per_onu_iter_profiles_1->cfg_xxv_ldpc_dec_max_iter_fail_prof_0_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILES_1, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_0_1, reg_ldpc_dec_per_onu_iter_profiles_1);
    ldpc_dec_per_onu_iter_profiles_1->cfg_xxv_ldpc_dec_max_iter_fail_prof_en_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILES_1, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_EN_1, reg_ldpc_dec_per_onu_iter_profiles_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_early_fail_det_1_set(uint16_t cfg_ldpc_early_cw_fail_par_cnt_thresh_1, uint8_t cfg_ldpc_early_cw_fail_det_iter_1, bdmf_boolean cfg_ldpc_early_cw_fail_det_en_1)
{
    uint32_t reg_ldpc_dec_early_fail_det_1=0;

#ifdef VALIDATE_PARMS
    if((cfg_ldpc_early_cw_fail_par_cnt_thresh_1 >= _11BITS_MAX_VAL_) ||
       (cfg_ldpc_early_cw_fail_det_iter_1 >= _4BITS_MAX_VAL_) ||
       (cfg_ldpc_early_cw_fail_det_en_1 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_dec_early_fail_det_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_EARLY_FAIL_DET_1, CFG_LDPC_EARLY_CW_FAIL_PAR_CNT_THRESH_1, reg_ldpc_dec_early_fail_det_1, cfg_ldpc_early_cw_fail_par_cnt_thresh_1);
    reg_ldpc_dec_early_fail_det_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_EARLY_FAIL_DET_1, CFG_LDPC_EARLY_CW_FAIL_DET_ITER_1, reg_ldpc_dec_early_fail_det_1, cfg_ldpc_early_cw_fail_det_iter_1);
    reg_ldpc_dec_early_fail_det_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_EARLY_FAIL_DET_1, CFG_LDPC_EARLY_CW_FAIL_DET_EN_1, reg_ldpc_dec_early_fail_det_1, cfg_ldpc_early_cw_fail_det_en_1);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_EARLY_FAIL_DET_1, reg_ldpc_dec_early_fail_det_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_early_fail_det_1_get(uint16_t *cfg_ldpc_early_cw_fail_par_cnt_thresh_1, uint8_t *cfg_ldpc_early_cw_fail_det_iter_1, bdmf_boolean *cfg_ldpc_early_cw_fail_det_en_1)
{
    uint32_t reg_ldpc_dec_early_fail_det_1=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_early_cw_fail_par_cnt_thresh_1 || !cfg_ldpc_early_cw_fail_det_iter_1 || !cfg_ldpc_early_cw_fail_det_en_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_EARLY_FAIL_DET_1, reg_ldpc_dec_early_fail_det_1);

    *cfg_ldpc_early_cw_fail_par_cnt_thresh_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_EARLY_FAIL_DET_1, CFG_LDPC_EARLY_CW_FAIL_PAR_CNT_THRESH_1, reg_ldpc_dec_early_fail_det_1);
    *cfg_ldpc_early_cw_fail_det_iter_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_EARLY_FAIL_DET_1, CFG_LDPC_EARLY_CW_FAIL_DET_ITER_1, reg_ldpc_dec_early_fail_det_1);
    *cfg_ldpc_early_cw_fail_det_en_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_EARLY_FAIL_DET_1, CFG_LDPC_EARLY_CW_FAIL_DET_EN_1, reg_ldpc_dec_early_fail_det_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_dyn_scaling_1_set(bdmf_boolean cfg_ldpc_dynamic_c2v_scaling_en_1)
{
    uint32_t reg_ldpc_dec_dyn_scaling_1=0;

#ifdef VALIDATE_PARMS
    if((cfg_ldpc_dynamic_c2v_scaling_en_1 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_dec_dyn_scaling_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALING_1, CFG_LDPC_DYNAMIC_C2V_SCALING_EN_1, reg_ldpc_dec_dyn_scaling_1, cfg_ldpc_dynamic_c2v_scaling_en_1);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_DYN_SCALING_1, reg_ldpc_dec_dyn_scaling_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_dyn_scaling_1_get(bdmf_boolean *cfg_ldpc_dynamic_c2v_scaling_en_1)
{
    uint32_t reg_ldpc_dec_dyn_scaling_1=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_dynamic_c2v_scaling_en_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_DYN_SCALING_1, reg_ldpc_dec_dyn_scaling_1);

    *cfg_ldpc_dynamic_c2v_scaling_en_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALING_1, CFG_LDPC_DYNAMIC_C2V_SCALING_EN_1, reg_ldpc_dec_dyn_scaling_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_0_1_set(const ldpc_ldpc_dec_dyn_scale_thresh_0_1 *ldpc_dec_dyn_scale_thresh_0_1)
{
    uint32_t reg_ldpc_dec_dyn_scale_thresh_0_1=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_dec_dyn_scale_thresh_0_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ldpc_dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_7_1 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_6_1 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_5_1 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_4_1 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_3_1 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_2_1 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_1_1 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_0_1 >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_dec_dyn_scale_thresh_0_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_7_1, reg_ldpc_dec_dyn_scale_thresh_0_1, ldpc_dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_7_1);
    reg_ldpc_dec_dyn_scale_thresh_0_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_6_1, reg_ldpc_dec_dyn_scale_thresh_0_1, ldpc_dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_6_1);
    reg_ldpc_dec_dyn_scale_thresh_0_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_5_1, reg_ldpc_dec_dyn_scale_thresh_0_1, ldpc_dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_5_1);
    reg_ldpc_dec_dyn_scale_thresh_0_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_4_1, reg_ldpc_dec_dyn_scale_thresh_0_1, ldpc_dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_4_1);
    reg_ldpc_dec_dyn_scale_thresh_0_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_3_1, reg_ldpc_dec_dyn_scale_thresh_0_1, ldpc_dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_3_1);
    reg_ldpc_dec_dyn_scale_thresh_0_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_2_1, reg_ldpc_dec_dyn_scale_thresh_0_1, ldpc_dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_2_1);
    reg_ldpc_dec_dyn_scale_thresh_0_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_1_1, reg_ldpc_dec_dyn_scale_thresh_0_1, ldpc_dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_1_1);
    reg_ldpc_dec_dyn_scale_thresh_0_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_0_1, reg_ldpc_dec_dyn_scale_thresh_0_1, ldpc_dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_0_1);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_1, reg_ldpc_dec_dyn_scale_thresh_0_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_0_1_get(ldpc_ldpc_dec_dyn_scale_thresh_0_1 *ldpc_dec_dyn_scale_thresh_0_1)
{
    uint32_t reg_ldpc_dec_dyn_scale_thresh_0_1=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_dec_dyn_scale_thresh_0_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_1, reg_ldpc_dec_dyn_scale_thresh_0_1);

    ldpc_dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_7_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_7_1, reg_ldpc_dec_dyn_scale_thresh_0_1);
    ldpc_dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_6_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_6_1, reg_ldpc_dec_dyn_scale_thresh_0_1);
    ldpc_dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_5_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_5_1, reg_ldpc_dec_dyn_scale_thresh_0_1);
    ldpc_dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_4_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_4_1, reg_ldpc_dec_dyn_scale_thresh_0_1);
    ldpc_dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_3_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_3_1, reg_ldpc_dec_dyn_scale_thresh_0_1);
    ldpc_dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_2_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_2_1, reg_ldpc_dec_dyn_scale_thresh_0_1);
    ldpc_dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_1_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_1_1, reg_ldpc_dec_dyn_scale_thresh_0_1);
    ldpc_dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_0_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_0_1, reg_ldpc_dec_dyn_scale_thresh_0_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_1_1_set(const ldpc_ldpc_dec_dyn_scale_thresh_1_1 *ldpc_dec_dyn_scale_thresh_1_1)
{
    uint32_t reg_ldpc_dec_dyn_scale_thresh_1_1=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_dec_dyn_scale_thresh_1_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ldpc_dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_15_1 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_14_1 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_13_1 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_12_1 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_11_1 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_10_1 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_9_1 >= _4BITS_MAX_VAL_) ||
       (ldpc_dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_8_1 >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_dec_dyn_scale_thresh_1_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_15_1, reg_ldpc_dec_dyn_scale_thresh_1_1, ldpc_dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_15_1);
    reg_ldpc_dec_dyn_scale_thresh_1_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_14_1, reg_ldpc_dec_dyn_scale_thresh_1_1, ldpc_dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_14_1);
    reg_ldpc_dec_dyn_scale_thresh_1_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_13_1, reg_ldpc_dec_dyn_scale_thresh_1_1, ldpc_dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_13_1);
    reg_ldpc_dec_dyn_scale_thresh_1_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_12_1, reg_ldpc_dec_dyn_scale_thresh_1_1, ldpc_dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_12_1);
    reg_ldpc_dec_dyn_scale_thresh_1_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_11_1, reg_ldpc_dec_dyn_scale_thresh_1_1, ldpc_dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_11_1);
    reg_ldpc_dec_dyn_scale_thresh_1_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_10_1, reg_ldpc_dec_dyn_scale_thresh_1_1, ldpc_dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_10_1);
    reg_ldpc_dec_dyn_scale_thresh_1_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_9_1, reg_ldpc_dec_dyn_scale_thresh_1_1, ldpc_dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_9_1);
    reg_ldpc_dec_dyn_scale_thresh_1_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_8_1, reg_ldpc_dec_dyn_scale_thresh_1_1, ldpc_dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_8_1);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_1, reg_ldpc_dec_dyn_scale_thresh_1_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_1_1_get(ldpc_ldpc_dec_dyn_scale_thresh_1_1 *ldpc_dec_dyn_scale_thresh_1_1)
{
    uint32_t reg_ldpc_dec_dyn_scale_thresh_1_1=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_dec_dyn_scale_thresh_1_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_1, reg_ldpc_dec_dyn_scale_thresh_1_1);

    ldpc_dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_15_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_15_1, reg_ldpc_dec_dyn_scale_thresh_1_1);
    ldpc_dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_14_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_14_1, reg_ldpc_dec_dyn_scale_thresh_1_1);
    ldpc_dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_13_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_13_1, reg_ldpc_dec_dyn_scale_thresh_1_1);
    ldpc_dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_12_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_12_1, reg_ldpc_dec_dyn_scale_thresh_1_1);
    ldpc_dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_11_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_11_1, reg_ldpc_dec_dyn_scale_thresh_1_1);
    ldpc_dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_10_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_10_1, reg_ldpc_dec_dyn_scale_thresh_1_1);
    ldpc_dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_9_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_9_1, reg_ldpc_dec_dyn_scale_thresh_1_1);
    ldpc_dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_8_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_8_1, reg_ldpc_dec_dyn_scale_thresh_1_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_load_det_1_set(bdmf_boolean cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_1, uint8_t ldpc_dec_rt_status_avg_iter_cnt_1)
{
    uint32_t reg_ldpc_dec_load_det_1=0;

#ifdef VALIDATE_PARMS
    if((cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_1 >= _1BITS_MAX_VAL_) ||
       (ldpc_dec_rt_status_avg_iter_cnt_1 >= _5BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_dec_load_det_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_LOAD_DET_1, CFG_LDPC_DEC_CLR_RT_STATUS_AVG_ITER_CNT_1, reg_ldpc_dec_load_det_1, cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_1);
    reg_ldpc_dec_load_det_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_LOAD_DET_1, LDPC_DEC_RT_STATUS_AVG_ITER_CNT_1, reg_ldpc_dec_load_det_1, ldpc_dec_rt_status_avg_iter_cnt_1);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_LOAD_DET_1, reg_ldpc_dec_load_det_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_load_det_1_get(bdmf_boolean *cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_1, uint8_t *ldpc_dec_rt_status_avg_iter_cnt_1)
{
    uint32_t reg_ldpc_dec_load_det_1=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_1 || !ldpc_dec_rt_status_avg_iter_cnt_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_LOAD_DET_1, reg_ldpc_dec_load_det_1);

    *cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_LOAD_DET_1, CFG_LDPC_DEC_CLR_RT_STATUS_AVG_ITER_CNT_1, reg_ldpc_dec_load_det_1);
    *ldpc_dec_rt_status_avg_iter_cnt_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_LOAD_DET_1, LDPC_DEC_RT_STATUS_AVG_ITER_CNT_1, reg_ldpc_dec_load_det_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_stat_cw_cnt_1_set(uint32_t xxv_ldpc_dec_stat_cw_cnt_1)
{
    uint32_t reg_ldpc_dec_stat_cw_cnt_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_stat_cw_cnt_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_STAT_CW_CNT_1, XXV_LDPC_DEC_STAT_CW_CNT_1, reg_ldpc_dec_stat_cw_cnt_1, xxv_ldpc_dec_stat_cw_cnt_1);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_STAT_CW_CNT_1, reg_ldpc_dec_stat_cw_cnt_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_stat_cw_cnt_1_get(uint32_t *xxv_ldpc_dec_stat_cw_cnt_1)
{
    uint32_t reg_ldpc_dec_stat_cw_cnt_1=0;

#ifdef VALIDATE_PARMS
    if(!xxv_ldpc_dec_stat_cw_cnt_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_STAT_CW_CNT_1, reg_ldpc_dec_stat_cw_cnt_1);

    *xxv_ldpc_dec_stat_cw_cnt_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_STAT_CW_CNT_1, XXV_LDPC_DEC_STAT_CW_CNT_1, reg_ldpc_dec_stat_cw_cnt_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_stat_cw_fail_cnt_1_set(uint32_t xxv_ldpc_dec_stat_cw_fail_cnt_1)
{
    uint32_t reg_ldpc_dec_stat_cw_fail_cnt_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_stat_cw_fail_cnt_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_STAT_CW_FAIL_CNT_1, XXV_LDPC_DEC_STAT_CW_FAIL_CNT_1, reg_ldpc_dec_stat_cw_fail_cnt_1, xxv_ldpc_dec_stat_cw_fail_cnt_1);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_STAT_CW_FAIL_CNT_1, reg_ldpc_dec_stat_cw_fail_cnt_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_stat_cw_fail_cnt_1_get(uint32_t *xxv_ldpc_dec_stat_cw_fail_cnt_1)
{
    uint32_t reg_ldpc_dec_stat_cw_fail_cnt_1=0;

#ifdef VALIDATE_PARMS
    if(!xxv_ldpc_dec_stat_cw_fail_cnt_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_STAT_CW_FAIL_CNT_1, reg_ldpc_dec_stat_cw_fail_cnt_1);

    *xxv_ldpc_dec_stat_cw_fail_cnt_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_STAT_CW_FAIL_CNT_1, XXV_LDPC_DEC_STAT_CW_FAIL_CNT_1, reg_ldpc_dec_stat_cw_fail_cnt_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_stat_biterr_01_cnt_1_set(uint32_t xxv_ldpc_dec_stat_biterr_01_cnt_1)
{
    uint32_t reg_ldpc_dec_stat_biterr_01_cnt_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_stat_biterr_01_cnt_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_STAT_BITERR_01_CNT_1, XXV_LDPC_DEC_STAT_BITERR_01_CNT_1, reg_ldpc_dec_stat_biterr_01_cnt_1, xxv_ldpc_dec_stat_biterr_01_cnt_1);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_STAT_BITERR_01_CNT_1, reg_ldpc_dec_stat_biterr_01_cnt_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_stat_biterr_01_cnt_1_get(uint32_t *xxv_ldpc_dec_stat_biterr_01_cnt_1)
{
    uint32_t reg_ldpc_dec_stat_biterr_01_cnt_1=0;

#ifdef VALIDATE_PARMS
    if(!xxv_ldpc_dec_stat_biterr_01_cnt_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_STAT_BITERR_01_CNT_1, reg_ldpc_dec_stat_biterr_01_cnt_1);

    *xxv_ldpc_dec_stat_biterr_01_cnt_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_STAT_BITERR_01_CNT_1, XXV_LDPC_DEC_STAT_BITERR_01_CNT_1, reg_ldpc_dec_stat_biterr_01_cnt_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_stat_biterr_10_cnt_1_set(uint32_t xxv_ldpc_dec_stat_biterr_10_cnt_1)
{
    uint32_t reg_ldpc_dec_stat_biterr_10_cnt_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_stat_biterr_10_cnt_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_STAT_BITERR_10_CNT_1, XXV_LDPC_DEC_STAT_BITERR_10_CNT_1, reg_ldpc_dec_stat_biterr_10_cnt_1, xxv_ldpc_dec_stat_biterr_10_cnt_1);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_STAT_BITERR_10_CNT_1, reg_ldpc_dec_stat_biterr_10_cnt_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_stat_biterr_10_cnt_1_get(uint32_t *xxv_ldpc_dec_stat_biterr_10_cnt_1)
{
    uint32_t reg_ldpc_dec_stat_biterr_10_cnt_1=0;

#ifdef VALIDATE_PARMS
    if(!xxv_ldpc_dec_stat_biterr_10_cnt_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_STAT_BITERR_10_CNT_1, reg_ldpc_dec_stat_biterr_10_cnt_1);

    *xxv_ldpc_dec_stat_biterr_10_cnt_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_STAT_BITERR_10_CNT_1, XXV_LDPC_DEC_STAT_BITERR_10_CNT_1, reg_ldpc_dec_stat_biterr_10_cnt_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_0_set(uint32_t cfg_ldpc_dec_per_onu_profile_map_0)
{
    uint32_t reg_ldpc_dec_per_onu_iter_profile_map_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_per_onu_iter_profile_map_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_0, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_0, reg_ldpc_dec_per_onu_iter_profile_map_0, cfg_ldpc_dec_per_onu_profile_map_0);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_0, reg_ldpc_dec_per_onu_iter_profile_map_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_0_get(uint32_t *cfg_ldpc_dec_per_onu_profile_map_0)
{
    uint32_t reg_ldpc_dec_per_onu_iter_profile_map_0=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_dec_per_onu_profile_map_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_0, reg_ldpc_dec_per_onu_iter_profile_map_0);

    *cfg_ldpc_dec_per_onu_profile_map_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_0, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_0, reg_ldpc_dec_per_onu_iter_profile_map_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_1_set(uint32_t cfg_ldpc_dec_per_onu_profile_map_1)
{
    uint32_t reg_ldpc_dec_per_onu_iter_profile_map_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_per_onu_iter_profile_map_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_1, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_1, reg_ldpc_dec_per_onu_iter_profile_map_1, cfg_ldpc_dec_per_onu_profile_map_1);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_1, reg_ldpc_dec_per_onu_iter_profile_map_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_1_get(uint32_t *cfg_ldpc_dec_per_onu_profile_map_1)
{
    uint32_t reg_ldpc_dec_per_onu_iter_profile_map_1=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_dec_per_onu_profile_map_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_1, reg_ldpc_dec_per_onu_iter_profile_map_1);

    *cfg_ldpc_dec_per_onu_profile_map_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_1, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_1, reg_ldpc_dec_per_onu_iter_profile_map_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_2_set(uint32_t cfg_ldpc_dec_per_onu_profile_map_2)
{
    uint32_t reg_ldpc_dec_per_onu_iter_profile_map_2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_per_onu_iter_profile_map_2 = RU_FIELD_SET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_2, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_2, reg_ldpc_dec_per_onu_iter_profile_map_2, cfg_ldpc_dec_per_onu_profile_map_2);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_2, reg_ldpc_dec_per_onu_iter_profile_map_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_2_get(uint32_t *cfg_ldpc_dec_per_onu_profile_map_2)
{
    uint32_t reg_ldpc_dec_per_onu_iter_profile_map_2=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_dec_per_onu_profile_map_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_2, reg_ldpc_dec_per_onu_iter_profile_map_2);

    *cfg_ldpc_dec_per_onu_profile_map_2 = RU_FIELD_GET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_2, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_2, reg_ldpc_dec_per_onu_iter_profile_map_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_3_set(uint32_t cfg_ldpc_dec_per_onu_profile_map_3)
{
    uint32_t reg_ldpc_dec_per_onu_iter_profile_map_3=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_per_onu_iter_profile_map_3 = RU_FIELD_SET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_3, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_3, reg_ldpc_dec_per_onu_iter_profile_map_3, cfg_ldpc_dec_per_onu_profile_map_3);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_3, reg_ldpc_dec_per_onu_iter_profile_map_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_3_get(uint32_t *cfg_ldpc_dec_per_onu_profile_map_3)
{
    uint32_t reg_ldpc_dec_per_onu_iter_profile_map_3=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_dec_per_onu_profile_map_3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_3, reg_ldpc_dec_per_onu_iter_profile_map_3);

    *cfg_ldpc_dec_per_onu_profile_map_3 = RU_FIELD_GET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_3, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_3, reg_ldpc_dec_per_onu_iter_profile_map_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_4_set(uint32_t cfg_ldpc_dec_per_onu_profile_map_4)
{
    uint32_t reg_ldpc_dec_per_onu_iter_profile_map_4=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_per_onu_iter_profile_map_4 = RU_FIELD_SET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_4, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_4, reg_ldpc_dec_per_onu_iter_profile_map_4, cfg_ldpc_dec_per_onu_profile_map_4);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_4, reg_ldpc_dec_per_onu_iter_profile_map_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_4_get(uint32_t *cfg_ldpc_dec_per_onu_profile_map_4)
{
    uint32_t reg_ldpc_dec_per_onu_iter_profile_map_4=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_dec_per_onu_profile_map_4)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_4, reg_ldpc_dec_per_onu_iter_profile_map_4);

    *cfg_ldpc_dec_per_onu_profile_map_4 = RU_FIELD_GET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_4, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_4, reg_ldpc_dec_per_onu_iter_profile_map_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_5_set(uint32_t cfg_ldpc_dec_per_onu_profile_map_5)
{
    uint32_t reg_ldpc_dec_per_onu_iter_profile_map_5=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_per_onu_iter_profile_map_5 = RU_FIELD_SET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_5, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_5, reg_ldpc_dec_per_onu_iter_profile_map_5, cfg_ldpc_dec_per_onu_profile_map_5);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_5, reg_ldpc_dec_per_onu_iter_profile_map_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_5_get(uint32_t *cfg_ldpc_dec_per_onu_profile_map_5)
{
    uint32_t reg_ldpc_dec_per_onu_iter_profile_map_5=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_dec_per_onu_profile_map_5)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_5, reg_ldpc_dec_per_onu_iter_profile_map_5);

    *cfg_ldpc_dec_per_onu_profile_map_5 = RU_FIELD_GET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_5, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_5, reg_ldpc_dec_per_onu_iter_profile_map_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_6_set(uint32_t cfg_ldpc_dec_per_onu_profile_map_6)
{
    uint32_t reg_ldpc_dec_per_onu_iter_profile_map_6=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_per_onu_iter_profile_map_6 = RU_FIELD_SET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_6, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_6, reg_ldpc_dec_per_onu_iter_profile_map_6, cfg_ldpc_dec_per_onu_profile_map_6);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_6, reg_ldpc_dec_per_onu_iter_profile_map_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_6_get(uint32_t *cfg_ldpc_dec_per_onu_profile_map_6)
{
    uint32_t reg_ldpc_dec_per_onu_iter_profile_map_6=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_dec_per_onu_profile_map_6)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_6, reg_ldpc_dec_per_onu_iter_profile_map_6);

    *cfg_ldpc_dec_per_onu_profile_map_6 = RU_FIELD_GET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_6, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_6, reg_ldpc_dec_per_onu_iter_profile_map_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_7_set(uint32_t cfg_ldpc_dec_per_onu_profile_map_7)
{
    uint32_t reg_ldpc_dec_per_onu_iter_profile_map_7=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_per_onu_iter_profile_map_7 = RU_FIELD_SET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_7, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_7, reg_ldpc_dec_per_onu_iter_profile_map_7, cfg_ldpc_dec_per_onu_profile_map_7);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_7, reg_ldpc_dec_per_onu_iter_profile_map_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_7_get(uint32_t *cfg_ldpc_dec_per_onu_profile_map_7)
{
    uint32_t reg_ldpc_dec_per_onu_iter_profile_map_7=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_dec_per_onu_profile_map_7)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_7, reg_ldpc_dec_per_onu_iter_profile_map_7);

    *cfg_ldpc_dec_per_onu_profile_map_7 = RU_FIELD_GET(0, LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_7, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_7, reg_ldpc_dec_per_onu_iter_profile_map_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dp_command_set(const ldpc_ldpc_dp_command *ldpc_dp_command)
{
    uint32_t reg_ldpc_dp_command=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_dp_command)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ldpc_dp_command->dp_busy >= _1BITS_MAX_VAL_) ||
       (ldpc_dp_command->dp_error >= _1BITS_MAX_VAL_) ||
       (ldpc_dp_command->dp_ramsel >= _6BITS_MAX_VAL_) ||
       (ldpc_dp_command->dp_command >= _3BITS_MAX_VAL_) ||
       (ldpc_dp_command->dp_address >= _13BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_dp_command = RU_FIELD_SET(0, LDPC, LDPC_DP_COMMAND, DP_BUSY, reg_ldpc_dp_command, ldpc_dp_command->dp_busy);
    reg_ldpc_dp_command = RU_FIELD_SET(0, LDPC, LDPC_DP_COMMAND, DP_ERROR, reg_ldpc_dp_command, ldpc_dp_command->dp_error);
    reg_ldpc_dp_command = RU_FIELD_SET(0, LDPC, LDPC_DP_COMMAND, DP_RAMSEL, reg_ldpc_dp_command, ldpc_dp_command->dp_ramsel);
    reg_ldpc_dp_command = RU_FIELD_SET(0, LDPC, LDPC_DP_COMMAND, DP_COMMAND, reg_ldpc_dp_command, ldpc_dp_command->dp_command);
    reg_ldpc_dp_command = RU_FIELD_SET(0, LDPC, LDPC_DP_COMMAND, DP_ADDRESS, reg_ldpc_dp_command, ldpc_dp_command->dp_address);

    RU_REG_WRITE(0, LDPC, LDPC_DP_COMMAND, reg_ldpc_dp_command);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dp_command_get(ldpc_ldpc_dp_command *ldpc_dp_command)
{
    uint32_t reg_ldpc_dp_command=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_dp_command)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DP_COMMAND, reg_ldpc_dp_command);

    ldpc_dp_command->dp_busy = RU_FIELD_GET(0, LDPC, LDPC_DP_COMMAND, DP_BUSY, reg_ldpc_dp_command);
    ldpc_dp_command->dp_error = RU_FIELD_GET(0, LDPC, LDPC_DP_COMMAND, DP_ERROR, reg_ldpc_dp_command);
    ldpc_dp_command->dp_ramsel = RU_FIELD_GET(0, LDPC, LDPC_DP_COMMAND, DP_RAMSEL, reg_ldpc_dp_command);
    ldpc_dp_command->dp_command = RU_FIELD_GET(0, LDPC, LDPC_DP_COMMAND, DP_COMMAND, reg_ldpc_dp_command);
    ldpc_dp_command->dp_address = RU_FIELD_GET(0, LDPC, LDPC_DP_COMMAND, DP_ADDRESS, reg_ldpc_dp_command);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dp_data0_set(uint32_t dp_data0)
{
    uint32_t reg_ldpc_dp_data0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dp_data0 = RU_FIELD_SET(0, LDPC, LDPC_DP_DATA0, DP_DATA0, reg_ldpc_dp_data0, dp_data0);

    RU_REG_WRITE(0, LDPC, LDPC_DP_DATA0, reg_ldpc_dp_data0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dp_data0_get(uint32_t *dp_data0)
{
    uint32_t reg_ldpc_dp_data0=0;

#ifdef VALIDATE_PARMS
    if(!dp_data0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DP_DATA0, reg_ldpc_dp_data0);

    *dp_data0 = RU_FIELD_GET(0, LDPC, LDPC_DP_DATA0, DP_DATA0, reg_ldpc_dp_data0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dp_data1_set(uint32_t dp_data1)
{
    uint32_t reg_ldpc_dp_data1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dp_data1 = RU_FIELD_SET(0, LDPC, LDPC_DP_DATA1, DP_DATA1, reg_ldpc_dp_data1, dp_data1);

    RU_REG_WRITE(0, LDPC, LDPC_DP_DATA1, reg_ldpc_dp_data1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dp_data1_get(uint32_t *dp_data1)
{
    uint32_t reg_ldpc_dp_data1=0;

#ifdef VALIDATE_PARMS
    if(!dp_data1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DP_DATA1, reg_ldpc_dp_data1);

    *dp_data1 = RU_FIELD_GET(0, LDPC, LDPC_DP_DATA1, DP_DATA1, reg_ldpc_dp_data1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dp_data2_set(uint32_t dp_data2)
{
    uint32_t reg_ldpc_dp_data2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dp_data2 = RU_FIELD_SET(0, LDPC, LDPC_DP_DATA2, DP_DATA2, reg_ldpc_dp_data2, dp_data2);

    RU_REG_WRITE(0, LDPC, LDPC_DP_DATA2, reg_ldpc_dp_data2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dp_data2_get(uint32_t *dp_data2)
{
    uint32_t reg_ldpc_dp_data2=0;

#ifdef VALIDATE_PARMS
    if(!dp_data2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DP_DATA2, reg_ldpc_dp_data2);

    *dp_data2 = RU_FIELD_GET(0, LDPC, LDPC_DP_DATA2, DP_DATA2, reg_ldpc_dp_data2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dp_data3_set(uint32_t dp_data3)
{
    uint32_t reg_ldpc_dp_data3=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dp_data3 = RU_FIELD_SET(0, LDPC, LDPC_DP_DATA3, DP_DATA3, reg_ldpc_dp_data3, dp_data3);

    RU_REG_WRITE(0, LDPC, LDPC_DP_DATA3, reg_ldpc_dp_data3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dp_data3_get(uint32_t *dp_data3)
{
    uint32_t reg_ldpc_dp_data3=0;

#ifdef VALIDATE_PARMS
    if(!dp_data3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DP_DATA3, reg_ldpc_dp_data3);

    *dp_data3 = RU_FIELD_GET(0, LDPC, LDPC_DP_DATA3, DP_DATA3, reg_ldpc_dp_data3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dp_data4_set(uint32_t dp_data4)
{
    uint32_t reg_ldpc_dp_data4=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dp_data4 = RU_FIELD_SET(0, LDPC, LDPC_DP_DATA4, DP_DATA4, reg_ldpc_dp_data4, dp_data4);

    RU_REG_WRITE(0, LDPC, LDPC_DP_DATA4, reg_ldpc_dp_data4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dp_data4_get(uint32_t *dp_data4)
{
    uint32_t reg_ldpc_dp_data4=0;

#ifdef VALIDATE_PARMS
    if(!dp_data4)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DP_DATA4, reg_ldpc_dp_data4);

    *dp_data4 = RU_FIELD_GET(0, LDPC, LDPC_DP_DATA4, DP_DATA4, reg_ldpc_dp_data4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dp_data5_set(uint32_t dp_data5)
{
    uint32_t reg_ldpc_dp_data5=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dp_data5 = RU_FIELD_SET(0, LDPC, LDPC_DP_DATA5, DP_DATA5, reg_ldpc_dp_data5, dp_data5);

    RU_REG_WRITE(0, LDPC, LDPC_DP_DATA5, reg_ldpc_dp_data5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dp_data5_get(uint32_t *dp_data5)
{
    uint32_t reg_ldpc_dp_data5=0;

#ifdef VALIDATE_PARMS
    if(!dp_data5)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DP_DATA5, reg_ldpc_dp_data5);

    *dp_data5 = RU_FIELD_GET(0, LDPC, LDPC_DP_DATA5, DP_DATA5, reg_ldpc_dp_data5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dp_data6_set(uint32_t dp_data6)
{
    uint32_t reg_ldpc_dp_data6=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dp_data6 = RU_FIELD_SET(0, LDPC, LDPC_DP_DATA6, DP_DATA6, reg_ldpc_dp_data6, dp_data6);

    RU_REG_WRITE(0, LDPC, LDPC_DP_DATA6, reg_ldpc_dp_data6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dp_data6_get(uint32_t *dp_data6)
{
    uint32_t reg_ldpc_dp_data6=0;

#ifdef VALIDATE_PARMS
    if(!dp_data6)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DP_DATA6, reg_ldpc_dp_data6);

    *dp_data6 = RU_FIELD_GET(0, LDPC, LDPC_DP_DATA6, DP_DATA6, reg_ldpc_dp_data6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dp_data7_set(uint32_t dp_data7)
{
    uint32_t reg_ldpc_dp_data7=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dp_data7 = RU_FIELD_SET(0, LDPC, LDPC_DP_DATA7, DP_DATA7, reg_ldpc_dp_data7, dp_data7);

    RU_REG_WRITE(0, LDPC, LDPC_DP_DATA7, reg_ldpc_dp_data7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dp_data7_get(uint32_t *dp_data7)
{
    uint32_t reg_ldpc_dp_data7=0;

#ifdef VALIDATE_PARMS
    if(!dp_data7)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DP_DATA7, reg_ldpc_dp_data7);

    *dp_data7 = RU_FIELD_GET(0, LDPC, LDPC_DP_DATA7, DP_DATA7, reg_ldpc_dp_data7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_config_0_set(const ldpc_ldpc_dec_self_test_config_0 *ldpc_dec_self_test_config_0)
{
    uint32_t reg_ldpc_dec_self_test_config_0=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_dec_self_test_config_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ldpc_dec_self_test_config_0->cfg_ldpc_dec_prbs_lock_cnt_tol_0 >= _3BITS_MAX_VAL_) ||
       (ldpc_dec_self_test_config_0->cfg_ldpc_selftest_prbs_seed_ld_0 >= _1BITS_MAX_VAL_) ||
       (ldpc_dec_self_test_config_0->cfg_ldpc_selftest_prbs_sel_0 >= _1BITS_MAX_VAL_) ||
       (ldpc_dec_self_test_config_0->cfg_ldpc_aeth_prbs_mode_en_0 >= _1BITS_MAX_VAL_) ||
       (ldpc_dec_self_test_config_0->cfg_ldpc_selftest_en_0 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_dec_self_test_config_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_0, CFG_LDPC_AETH_PRBS_MODE_HEADER_SYNC_TOL_0, reg_ldpc_dec_self_test_config_0, ldpc_dec_self_test_config_0->cfg_ldpc_aeth_prbs_mode_header_sync_tol_0);
    reg_ldpc_dec_self_test_config_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_0, CFG_LDPC_AETH_PRBS_BD_HAM_DIST_0, reg_ldpc_dec_self_test_config_0, ldpc_dec_self_test_config_0->cfg_ldpc_aeth_prbs_bd_ham_dist_0);
    reg_ldpc_dec_self_test_config_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_0, CFG_LDPC_DEC_PRBS_LOCK_CNT_TOL_0, reg_ldpc_dec_self_test_config_0, ldpc_dec_self_test_config_0->cfg_ldpc_dec_prbs_lock_cnt_tol_0);
    reg_ldpc_dec_self_test_config_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_0, CFG_LDPC_SELFTEST_PRBS_SEED_LD_0, reg_ldpc_dec_self_test_config_0, ldpc_dec_self_test_config_0->cfg_ldpc_selftest_prbs_seed_ld_0);
    reg_ldpc_dec_self_test_config_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_0, CFG_LDPC_SELFTEST_PRBS_SEL_0, reg_ldpc_dec_self_test_config_0, ldpc_dec_self_test_config_0->cfg_ldpc_selftest_prbs_sel_0);
    reg_ldpc_dec_self_test_config_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_0, CFG_LDPC_AETH_PRBS_MODE_EN_0, reg_ldpc_dec_self_test_config_0, ldpc_dec_self_test_config_0->cfg_ldpc_aeth_prbs_mode_en_0);
    reg_ldpc_dec_self_test_config_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_0, CFG_LDPC_SELFTEST_EN_0, reg_ldpc_dec_self_test_config_0, ldpc_dec_self_test_config_0->cfg_ldpc_selftest_en_0);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_0, reg_ldpc_dec_self_test_config_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_config_0_get(ldpc_ldpc_dec_self_test_config_0 *ldpc_dec_self_test_config_0)
{
    uint32_t reg_ldpc_dec_self_test_config_0=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_dec_self_test_config_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_0, reg_ldpc_dec_self_test_config_0);

    ldpc_dec_self_test_config_0->cfg_ldpc_aeth_prbs_mode_header_sync_tol_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_0, CFG_LDPC_AETH_PRBS_MODE_HEADER_SYNC_TOL_0, reg_ldpc_dec_self_test_config_0);
    ldpc_dec_self_test_config_0->cfg_ldpc_aeth_prbs_bd_ham_dist_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_0, CFG_LDPC_AETH_PRBS_BD_HAM_DIST_0, reg_ldpc_dec_self_test_config_0);
    ldpc_dec_self_test_config_0->cfg_ldpc_dec_prbs_lock_cnt_tol_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_0, CFG_LDPC_DEC_PRBS_LOCK_CNT_TOL_0, reg_ldpc_dec_self_test_config_0);
    ldpc_dec_self_test_config_0->cfg_ldpc_selftest_prbs_seed_ld_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_0, CFG_LDPC_SELFTEST_PRBS_SEED_LD_0, reg_ldpc_dec_self_test_config_0);
    ldpc_dec_self_test_config_0->cfg_ldpc_selftest_prbs_sel_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_0, CFG_LDPC_SELFTEST_PRBS_SEL_0, reg_ldpc_dec_self_test_config_0);
    ldpc_dec_self_test_config_0->cfg_ldpc_aeth_prbs_mode_en_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_0, CFG_LDPC_AETH_PRBS_MODE_EN_0, reg_ldpc_dec_self_test_config_0);
    ldpc_dec_self_test_config_0->cfg_ldpc_selftest_en_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_0, CFG_LDPC_SELFTEST_EN_0, reg_ldpc_dec_self_test_config_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_0_set(uint32_t cfg_ldpc_selftest_prbs_seed_0_0)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_0_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_prbs_seed_0_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_0, CFG_LDPC_SELFTEST_PRBS_SEED_0_0, reg_ldpc_dec_self_test_prbs_seed_0_0, cfg_ldpc_selftest_prbs_seed_0_0);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_0, reg_ldpc_dec_self_test_prbs_seed_0_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_0_get(uint32_t *cfg_ldpc_selftest_prbs_seed_0_0)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_0_0=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_0_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_0, reg_ldpc_dec_self_test_prbs_seed_0_0);

    *cfg_ldpc_selftest_prbs_seed_0_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_0, CFG_LDPC_SELFTEST_PRBS_SEED_0_0, reg_ldpc_dec_self_test_prbs_seed_0_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_1_set(uint32_t cfg_ldpc_selftest_prbs_seed_0_1)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_0_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_prbs_seed_0_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_1, CFG_LDPC_SELFTEST_PRBS_SEED_0_1, reg_ldpc_dec_self_test_prbs_seed_0_1, cfg_ldpc_selftest_prbs_seed_0_1);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_1, reg_ldpc_dec_self_test_prbs_seed_0_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_1_get(uint32_t *cfg_ldpc_selftest_prbs_seed_0_1)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_0_1=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_0_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_1, reg_ldpc_dec_self_test_prbs_seed_0_1);

    *cfg_ldpc_selftest_prbs_seed_0_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_1, CFG_LDPC_SELFTEST_PRBS_SEED_0_1, reg_ldpc_dec_self_test_prbs_seed_0_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_2_set(uint32_t cfg_ldpc_selftest_prbs_seed_0_2)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_0_2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_prbs_seed_0_2 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_2, CFG_LDPC_SELFTEST_PRBS_SEED_0_2, reg_ldpc_dec_self_test_prbs_seed_0_2, cfg_ldpc_selftest_prbs_seed_0_2);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_2, reg_ldpc_dec_self_test_prbs_seed_0_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_2_get(uint32_t *cfg_ldpc_selftest_prbs_seed_0_2)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_0_2=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_0_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_2, reg_ldpc_dec_self_test_prbs_seed_0_2);

    *cfg_ldpc_selftest_prbs_seed_0_2 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_2, CFG_LDPC_SELFTEST_PRBS_SEED_0_2, reg_ldpc_dec_self_test_prbs_seed_0_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_3_set(uint32_t cfg_ldpc_selftest_prbs_seed_0_3)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_0_3=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_prbs_seed_0_3 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_3, CFG_LDPC_SELFTEST_PRBS_SEED_0_3, reg_ldpc_dec_self_test_prbs_seed_0_3, cfg_ldpc_selftest_prbs_seed_0_3);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_3, reg_ldpc_dec_self_test_prbs_seed_0_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_3_get(uint32_t *cfg_ldpc_selftest_prbs_seed_0_3)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_0_3=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_0_3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_3, reg_ldpc_dec_self_test_prbs_seed_0_3);

    *cfg_ldpc_selftest_prbs_seed_0_3 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_3, CFG_LDPC_SELFTEST_PRBS_SEED_0_3, reg_ldpc_dec_self_test_prbs_seed_0_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_4_set(uint32_t cfg_ldpc_selftest_prbs_seed_0_4)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_0_4=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_prbs_seed_0_4 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_4, CFG_LDPC_SELFTEST_PRBS_SEED_0_4, reg_ldpc_dec_self_test_prbs_seed_0_4, cfg_ldpc_selftest_prbs_seed_0_4);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_4, reg_ldpc_dec_self_test_prbs_seed_0_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_4_get(uint32_t *cfg_ldpc_selftest_prbs_seed_0_4)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_0_4=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_0_4)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_4, reg_ldpc_dec_self_test_prbs_seed_0_4);

    *cfg_ldpc_selftest_prbs_seed_0_4 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_4, CFG_LDPC_SELFTEST_PRBS_SEED_0_4, reg_ldpc_dec_self_test_prbs_seed_0_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_5_set(uint32_t cfg_ldpc_selftest_prbs_seed_0_5)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_0_5=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_prbs_seed_0_5 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_5, CFG_LDPC_SELFTEST_PRBS_SEED_0_5, reg_ldpc_dec_self_test_prbs_seed_0_5, cfg_ldpc_selftest_prbs_seed_0_5);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_5, reg_ldpc_dec_self_test_prbs_seed_0_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_5_get(uint32_t *cfg_ldpc_selftest_prbs_seed_0_5)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_0_5=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_0_5)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_5, reg_ldpc_dec_self_test_prbs_seed_0_5);

    *cfg_ldpc_selftest_prbs_seed_0_5 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_5, CFG_LDPC_SELFTEST_PRBS_SEED_0_5, reg_ldpc_dec_self_test_prbs_seed_0_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_6_set(uint32_t cfg_ldpc_selftest_prbs_seed_0_6)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_0_6=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_prbs_seed_0_6 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_6, CFG_LDPC_SELFTEST_PRBS_SEED_0_6, reg_ldpc_dec_self_test_prbs_seed_0_6, cfg_ldpc_selftest_prbs_seed_0_6);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_6, reg_ldpc_dec_self_test_prbs_seed_0_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_6_get(uint32_t *cfg_ldpc_selftest_prbs_seed_0_6)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_0_6=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_0_6)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_6, reg_ldpc_dec_self_test_prbs_seed_0_6);

    *cfg_ldpc_selftest_prbs_seed_0_6 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_6, CFG_LDPC_SELFTEST_PRBS_SEED_0_6, reg_ldpc_dec_self_test_prbs_seed_0_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_7_set(uint32_t cfg_ldpc_selftest_prbs_seed_0_7)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_0_7=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_prbs_seed_0_7 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_7, CFG_LDPC_SELFTEST_PRBS_SEED_0_7, reg_ldpc_dec_self_test_prbs_seed_0_7, cfg_ldpc_selftest_prbs_seed_0_7);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_7, reg_ldpc_dec_self_test_prbs_seed_0_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_7_get(uint32_t *cfg_ldpc_selftest_prbs_seed_0_7)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_0_7=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_0_7)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_7, reg_ldpc_dec_self_test_prbs_seed_0_7);

    *cfg_ldpc_selftest_prbs_seed_0_7 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_7, CFG_LDPC_SELFTEST_PRBS_SEED_0_7, reg_ldpc_dec_self_test_prbs_seed_0_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_rate_0_set(uint32_t cfg_ldpc_selftest_enc_error_rate_0)
{
    uint32_t reg_ldpc_dec_self_test_error_rate_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_error_rate_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_RATE_0, CFG_LDPC_SELFTEST_ENC_ERROR_RATE_0, reg_ldpc_dec_self_test_error_rate_0, cfg_ldpc_selftest_enc_error_rate_0);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_RATE_0, reg_ldpc_dec_self_test_error_rate_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_rate_0_get(uint32_t *cfg_ldpc_selftest_enc_error_rate_0)
{
    uint32_t reg_ldpc_dec_self_test_error_rate_0=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_rate_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_RATE_0, reg_ldpc_dec_self_test_error_rate_0);

    *cfg_ldpc_selftest_enc_error_rate_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_RATE_0, CFG_LDPC_SELFTEST_ENC_ERROR_RATE_0, reg_ldpc_dec_self_test_error_rate_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_0_set(uint32_t cfg_ldpc_selftest_enc_error_mask_0_0)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_0_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_error_mask_0_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_0, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_0, reg_ldpc_dec_self_test_error_mask_0_0, cfg_ldpc_selftest_enc_error_mask_0_0);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_0, reg_ldpc_dec_self_test_error_mask_0_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_0_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_0_0)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_0_0=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_0_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_0, reg_ldpc_dec_self_test_error_mask_0_0);

    *cfg_ldpc_selftest_enc_error_mask_0_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_0, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_0, reg_ldpc_dec_self_test_error_mask_0_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_1_set(uint32_t cfg_ldpc_selftest_enc_error_mask_0_1)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_0_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_error_mask_0_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_1, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_1, reg_ldpc_dec_self_test_error_mask_0_1, cfg_ldpc_selftest_enc_error_mask_0_1);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_1, reg_ldpc_dec_self_test_error_mask_0_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_1_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_0_1)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_0_1=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_0_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_1, reg_ldpc_dec_self_test_error_mask_0_1);

    *cfg_ldpc_selftest_enc_error_mask_0_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_1, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_1, reg_ldpc_dec_self_test_error_mask_0_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_2_set(uint32_t cfg_ldpc_selftest_enc_error_mask_0_2)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_0_2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_error_mask_0_2 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_2, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_2, reg_ldpc_dec_self_test_error_mask_0_2, cfg_ldpc_selftest_enc_error_mask_0_2);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_2, reg_ldpc_dec_self_test_error_mask_0_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_2_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_0_2)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_0_2=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_0_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_2, reg_ldpc_dec_self_test_error_mask_0_2);

    *cfg_ldpc_selftest_enc_error_mask_0_2 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_2, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_2, reg_ldpc_dec_self_test_error_mask_0_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_3_set(uint32_t cfg_ldpc_selftest_enc_error_mask_0_3)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_0_3=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_error_mask_0_3 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_3, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_3, reg_ldpc_dec_self_test_error_mask_0_3, cfg_ldpc_selftest_enc_error_mask_0_3);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_3, reg_ldpc_dec_self_test_error_mask_0_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_3_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_0_3)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_0_3=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_0_3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_3, reg_ldpc_dec_self_test_error_mask_0_3);

    *cfg_ldpc_selftest_enc_error_mask_0_3 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_3, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_3, reg_ldpc_dec_self_test_error_mask_0_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_4_set(uint32_t cfg_ldpc_selftest_enc_error_mask_0_4)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_0_4=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_error_mask_0_4 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_4, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_4, reg_ldpc_dec_self_test_error_mask_0_4, cfg_ldpc_selftest_enc_error_mask_0_4);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_4, reg_ldpc_dec_self_test_error_mask_0_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_4_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_0_4)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_0_4=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_0_4)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_4, reg_ldpc_dec_self_test_error_mask_0_4);

    *cfg_ldpc_selftest_enc_error_mask_0_4 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_4, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_4, reg_ldpc_dec_self_test_error_mask_0_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_5_set(uint32_t cfg_ldpc_selftest_enc_error_mask_0_5)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_0_5=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_error_mask_0_5 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_5, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_5, reg_ldpc_dec_self_test_error_mask_0_5, cfg_ldpc_selftest_enc_error_mask_0_5);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_5, reg_ldpc_dec_self_test_error_mask_0_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_5_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_0_5)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_0_5=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_0_5)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_5, reg_ldpc_dec_self_test_error_mask_0_5);

    *cfg_ldpc_selftest_enc_error_mask_0_5 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_5, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_5, reg_ldpc_dec_self_test_error_mask_0_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_6_set(uint32_t cfg_ldpc_selftest_enc_error_mask_0_6)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_0_6=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_error_mask_0_6 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_6, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_6, reg_ldpc_dec_self_test_error_mask_0_6, cfg_ldpc_selftest_enc_error_mask_0_6);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_6, reg_ldpc_dec_self_test_error_mask_0_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_6_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_0_6)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_0_6=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_0_6)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_6, reg_ldpc_dec_self_test_error_mask_0_6);

    *cfg_ldpc_selftest_enc_error_mask_0_6 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_6, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_6, reg_ldpc_dec_self_test_error_mask_0_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_7_set(uint32_t cfg_ldpc_selftest_enc_error_mask_0_7)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_0_7=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_error_mask_0_7 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_7, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_7, reg_ldpc_dec_self_test_error_mask_0_7, cfg_ldpc_selftest_enc_error_mask_0_7);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_7, reg_ldpc_dec_self_test_error_mask_0_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_7_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_0_7)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_0_7=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_0_7)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_7, reg_ldpc_dec_self_test_error_mask_0_7);

    *cfg_ldpc_selftest_enc_error_mask_0_7 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_7, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_7, reg_ldpc_dec_self_test_error_mask_0_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_chk_status_0_get(bdmf_boolean *ldpc_dec_prbs_chk_lock_0)
{
    uint32_t reg_ldpc_dec_self_test_prbs_chk_status_0=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_dec_prbs_chk_lock_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_0, reg_ldpc_dec_self_test_prbs_chk_status_0);

    *ldpc_dec_prbs_chk_lock_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_0, LDPC_DEC_PRBS_CHK_LOCK_0, reg_ldpc_dec_self_test_prbs_chk_status_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_chk_prbs_errors_0_set(uint32_t ldpc_dec_prbs_chk_error_cnt_0)
{
    uint32_t reg_ldpc_dec_self_test_prbs_chk_prbs_errors_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_prbs_chk_prbs_errors_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_0, LDPC_DEC_PRBS_CHK_ERROR_CNT_0, reg_ldpc_dec_self_test_prbs_chk_prbs_errors_0, ldpc_dec_prbs_chk_error_cnt_0);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_0, reg_ldpc_dec_self_test_prbs_chk_prbs_errors_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_chk_prbs_errors_0_get(uint32_t *ldpc_dec_prbs_chk_error_cnt_0)
{
    uint32_t reg_ldpc_dec_self_test_prbs_chk_prbs_errors_0=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_dec_prbs_chk_error_cnt_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_0, reg_ldpc_dec_self_test_prbs_chk_prbs_errors_0);

    *ldpc_dec_prbs_chk_error_cnt_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_0, LDPC_DEC_PRBS_CHK_ERROR_CNT_0, reg_ldpc_dec_self_test_prbs_chk_prbs_errors_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_config_1_set(const ldpc_ldpc_dec_self_test_config_1 *ldpc_dec_self_test_config_1)
{
    uint32_t reg_ldpc_dec_self_test_config_1=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_dec_self_test_config_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ldpc_dec_self_test_config_1->cfg_ldpc_dec_prbs_lock_cnt_tol_1 >= _3BITS_MAX_VAL_) ||
       (ldpc_dec_self_test_config_1->cfg_ldpc_selftest_prbs_seed_ld_1 >= _1BITS_MAX_VAL_) ||
       (ldpc_dec_self_test_config_1->cfg_ldpc_selftest_prbs_sel_1 >= _1BITS_MAX_VAL_) ||
       (ldpc_dec_self_test_config_1->cfg_ldpc_aeth_prbs_mode_en_1 >= _1BITS_MAX_VAL_) ||
       (ldpc_dec_self_test_config_1->cfg_ldpc_selftest_en_1 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_dec_self_test_config_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_1, CFG_LDPC_AETH_PRBS_MODE_HEADER_SYNC_TOL_1, reg_ldpc_dec_self_test_config_1, ldpc_dec_self_test_config_1->cfg_ldpc_aeth_prbs_mode_header_sync_tol_1);
    reg_ldpc_dec_self_test_config_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_1, CFG_LDPC_AETH_PRBS_BD_HAM_DIST_1, reg_ldpc_dec_self_test_config_1, ldpc_dec_self_test_config_1->cfg_ldpc_aeth_prbs_bd_ham_dist_1);
    reg_ldpc_dec_self_test_config_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_1, CFG_LDPC_DEC_PRBS_LOCK_CNT_TOL_1, reg_ldpc_dec_self_test_config_1, ldpc_dec_self_test_config_1->cfg_ldpc_dec_prbs_lock_cnt_tol_1);
    reg_ldpc_dec_self_test_config_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_1, CFG_LDPC_SELFTEST_PRBS_SEED_LD_1, reg_ldpc_dec_self_test_config_1, ldpc_dec_self_test_config_1->cfg_ldpc_selftest_prbs_seed_ld_1);
    reg_ldpc_dec_self_test_config_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_1, CFG_LDPC_SELFTEST_PRBS_SEL_1, reg_ldpc_dec_self_test_config_1, ldpc_dec_self_test_config_1->cfg_ldpc_selftest_prbs_sel_1);
    reg_ldpc_dec_self_test_config_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_1, CFG_LDPC_AETH_PRBS_MODE_EN_1, reg_ldpc_dec_self_test_config_1, ldpc_dec_self_test_config_1->cfg_ldpc_aeth_prbs_mode_en_1);
    reg_ldpc_dec_self_test_config_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_1, CFG_LDPC_SELFTEST_EN_1, reg_ldpc_dec_self_test_config_1, ldpc_dec_self_test_config_1->cfg_ldpc_selftest_en_1);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_1, reg_ldpc_dec_self_test_config_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_config_1_get(ldpc_ldpc_dec_self_test_config_1 *ldpc_dec_self_test_config_1)
{
    uint32_t reg_ldpc_dec_self_test_config_1=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_dec_self_test_config_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_1, reg_ldpc_dec_self_test_config_1);

    ldpc_dec_self_test_config_1->cfg_ldpc_aeth_prbs_mode_header_sync_tol_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_1, CFG_LDPC_AETH_PRBS_MODE_HEADER_SYNC_TOL_1, reg_ldpc_dec_self_test_config_1);
    ldpc_dec_self_test_config_1->cfg_ldpc_aeth_prbs_bd_ham_dist_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_1, CFG_LDPC_AETH_PRBS_BD_HAM_DIST_1, reg_ldpc_dec_self_test_config_1);
    ldpc_dec_self_test_config_1->cfg_ldpc_dec_prbs_lock_cnt_tol_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_1, CFG_LDPC_DEC_PRBS_LOCK_CNT_TOL_1, reg_ldpc_dec_self_test_config_1);
    ldpc_dec_self_test_config_1->cfg_ldpc_selftest_prbs_seed_ld_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_1, CFG_LDPC_SELFTEST_PRBS_SEED_LD_1, reg_ldpc_dec_self_test_config_1);
    ldpc_dec_self_test_config_1->cfg_ldpc_selftest_prbs_sel_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_1, CFG_LDPC_SELFTEST_PRBS_SEL_1, reg_ldpc_dec_self_test_config_1);
    ldpc_dec_self_test_config_1->cfg_ldpc_aeth_prbs_mode_en_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_1, CFG_LDPC_AETH_PRBS_MODE_EN_1, reg_ldpc_dec_self_test_config_1);
    ldpc_dec_self_test_config_1->cfg_ldpc_selftest_en_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_CONFIG_1, CFG_LDPC_SELFTEST_EN_1, reg_ldpc_dec_self_test_config_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_0_set(uint32_t cfg_ldpc_selftest_prbs_seed_1_0)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_1_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_prbs_seed_1_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_0, CFG_LDPC_SELFTEST_PRBS_SEED_1_0, reg_ldpc_dec_self_test_prbs_seed_1_0, cfg_ldpc_selftest_prbs_seed_1_0);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_0, reg_ldpc_dec_self_test_prbs_seed_1_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_0_get(uint32_t *cfg_ldpc_selftest_prbs_seed_1_0)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_1_0=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_1_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_0, reg_ldpc_dec_self_test_prbs_seed_1_0);

    *cfg_ldpc_selftest_prbs_seed_1_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_0, CFG_LDPC_SELFTEST_PRBS_SEED_1_0, reg_ldpc_dec_self_test_prbs_seed_1_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_1_set(uint32_t cfg_ldpc_selftest_prbs_seed_1_1)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_1_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_prbs_seed_1_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_1, CFG_LDPC_SELFTEST_PRBS_SEED_1_1, reg_ldpc_dec_self_test_prbs_seed_1_1, cfg_ldpc_selftest_prbs_seed_1_1);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_1, reg_ldpc_dec_self_test_prbs_seed_1_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_1_get(uint32_t *cfg_ldpc_selftest_prbs_seed_1_1)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_1_1=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_1_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_1, reg_ldpc_dec_self_test_prbs_seed_1_1);

    *cfg_ldpc_selftest_prbs_seed_1_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_1, CFG_LDPC_SELFTEST_PRBS_SEED_1_1, reg_ldpc_dec_self_test_prbs_seed_1_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_2_set(uint32_t cfg_ldpc_selftest_prbs_seed_1_2)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_1_2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_prbs_seed_1_2 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_2, CFG_LDPC_SELFTEST_PRBS_SEED_1_2, reg_ldpc_dec_self_test_prbs_seed_1_2, cfg_ldpc_selftest_prbs_seed_1_2);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_2, reg_ldpc_dec_self_test_prbs_seed_1_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_2_get(uint32_t *cfg_ldpc_selftest_prbs_seed_1_2)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_1_2=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_1_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_2, reg_ldpc_dec_self_test_prbs_seed_1_2);

    *cfg_ldpc_selftest_prbs_seed_1_2 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_2, CFG_LDPC_SELFTEST_PRBS_SEED_1_2, reg_ldpc_dec_self_test_prbs_seed_1_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_3_set(uint32_t cfg_ldpc_selftest_prbs_seed_1_3)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_1_3=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_prbs_seed_1_3 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_3, CFG_LDPC_SELFTEST_PRBS_SEED_1_3, reg_ldpc_dec_self_test_prbs_seed_1_3, cfg_ldpc_selftest_prbs_seed_1_3);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_3, reg_ldpc_dec_self_test_prbs_seed_1_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_3_get(uint32_t *cfg_ldpc_selftest_prbs_seed_1_3)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_1_3=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_1_3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_3, reg_ldpc_dec_self_test_prbs_seed_1_3);

    *cfg_ldpc_selftest_prbs_seed_1_3 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_3, CFG_LDPC_SELFTEST_PRBS_SEED_1_3, reg_ldpc_dec_self_test_prbs_seed_1_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_4_set(uint32_t cfg_ldpc_selftest_prbs_seed_1_4)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_1_4=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_prbs_seed_1_4 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_4, CFG_LDPC_SELFTEST_PRBS_SEED_1_4, reg_ldpc_dec_self_test_prbs_seed_1_4, cfg_ldpc_selftest_prbs_seed_1_4);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_4, reg_ldpc_dec_self_test_prbs_seed_1_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_4_get(uint32_t *cfg_ldpc_selftest_prbs_seed_1_4)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_1_4=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_1_4)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_4, reg_ldpc_dec_self_test_prbs_seed_1_4);

    *cfg_ldpc_selftest_prbs_seed_1_4 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_4, CFG_LDPC_SELFTEST_PRBS_SEED_1_4, reg_ldpc_dec_self_test_prbs_seed_1_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_5_set(uint32_t cfg_ldpc_selftest_prbs_seed_1_5)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_1_5=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_prbs_seed_1_5 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_5, CFG_LDPC_SELFTEST_PRBS_SEED_1_5, reg_ldpc_dec_self_test_prbs_seed_1_5, cfg_ldpc_selftest_prbs_seed_1_5);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_5, reg_ldpc_dec_self_test_prbs_seed_1_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_5_get(uint32_t *cfg_ldpc_selftest_prbs_seed_1_5)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_1_5=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_1_5)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_5, reg_ldpc_dec_self_test_prbs_seed_1_5);

    *cfg_ldpc_selftest_prbs_seed_1_5 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_5, CFG_LDPC_SELFTEST_PRBS_SEED_1_5, reg_ldpc_dec_self_test_prbs_seed_1_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_6_set(uint32_t cfg_ldpc_selftest_prbs_seed_1_6)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_1_6=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_prbs_seed_1_6 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_6, CFG_LDPC_SELFTEST_PRBS_SEED_1_6, reg_ldpc_dec_self_test_prbs_seed_1_6, cfg_ldpc_selftest_prbs_seed_1_6);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_6, reg_ldpc_dec_self_test_prbs_seed_1_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_6_get(uint32_t *cfg_ldpc_selftest_prbs_seed_1_6)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_1_6=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_1_6)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_6, reg_ldpc_dec_self_test_prbs_seed_1_6);

    *cfg_ldpc_selftest_prbs_seed_1_6 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_6, CFG_LDPC_SELFTEST_PRBS_SEED_1_6, reg_ldpc_dec_self_test_prbs_seed_1_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_7_set(uint32_t cfg_ldpc_selftest_prbs_seed_1_7)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_1_7=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_prbs_seed_1_7 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_7, CFG_LDPC_SELFTEST_PRBS_SEED_1_7, reg_ldpc_dec_self_test_prbs_seed_1_7, cfg_ldpc_selftest_prbs_seed_1_7);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_7, reg_ldpc_dec_self_test_prbs_seed_1_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_7_get(uint32_t *cfg_ldpc_selftest_prbs_seed_1_7)
{
    uint32_t reg_ldpc_dec_self_test_prbs_seed_1_7=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_1_7)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_7, reg_ldpc_dec_self_test_prbs_seed_1_7);

    *cfg_ldpc_selftest_prbs_seed_1_7 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_7, CFG_LDPC_SELFTEST_PRBS_SEED_1_7, reg_ldpc_dec_self_test_prbs_seed_1_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_rate_1_set(uint32_t cfg_ldpc_selftest_enc_error_rate_1)
{
    uint32_t reg_ldpc_dec_self_test_error_rate_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_error_rate_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_RATE_1, CFG_LDPC_SELFTEST_ENC_ERROR_RATE_1, reg_ldpc_dec_self_test_error_rate_1, cfg_ldpc_selftest_enc_error_rate_1);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_RATE_1, reg_ldpc_dec_self_test_error_rate_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_rate_1_get(uint32_t *cfg_ldpc_selftest_enc_error_rate_1)
{
    uint32_t reg_ldpc_dec_self_test_error_rate_1=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_rate_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_RATE_1, reg_ldpc_dec_self_test_error_rate_1);

    *cfg_ldpc_selftest_enc_error_rate_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_RATE_1, CFG_LDPC_SELFTEST_ENC_ERROR_RATE_1, reg_ldpc_dec_self_test_error_rate_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_0_set(uint32_t cfg_ldpc_selftest_enc_error_mask_1_0)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_1_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_error_mask_1_0 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_0, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_0, reg_ldpc_dec_self_test_error_mask_1_0, cfg_ldpc_selftest_enc_error_mask_1_0);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_0, reg_ldpc_dec_self_test_error_mask_1_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_0_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_1_0)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_1_0=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_1_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_0, reg_ldpc_dec_self_test_error_mask_1_0);

    *cfg_ldpc_selftest_enc_error_mask_1_0 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_0, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_0, reg_ldpc_dec_self_test_error_mask_1_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_1_set(uint32_t cfg_ldpc_selftest_enc_error_mask_1_1)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_1_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_error_mask_1_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_1, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_1, reg_ldpc_dec_self_test_error_mask_1_1, cfg_ldpc_selftest_enc_error_mask_1_1);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_1, reg_ldpc_dec_self_test_error_mask_1_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_1_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_1_1)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_1_1=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_1_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_1, reg_ldpc_dec_self_test_error_mask_1_1);

    *cfg_ldpc_selftest_enc_error_mask_1_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_1, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_1, reg_ldpc_dec_self_test_error_mask_1_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_2_set(uint32_t cfg_ldpc_selftest_enc_error_mask_1_2)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_1_2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_error_mask_1_2 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_2, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_2, reg_ldpc_dec_self_test_error_mask_1_2, cfg_ldpc_selftest_enc_error_mask_1_2);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_2, reg_ldpc_dec_self_test_error_mask_1_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_2_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_1_2)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_1_2=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_1_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_2, reg_ldpc_dec_self_test_error_mask_1_2);

    *cfg_ldpc_selftest_enc_error_mask_1_2 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_2, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_2, reg_ldpc_dec_self_test_error_mask_1_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_3_set(uint32_t cfg_ldpc_selftest_enc_error_mask_1_3)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_1_3=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_error_mask_1_3 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_3, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_3, reg_ldpc_dec_self_test_error_mask_1_3, cfg_ldpc_selftest_enc_error_mask_1_3);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_3, reg_ldpc_dec_self_test_error_mask_1_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_3_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_1_3)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_1_3=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_1_3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_3, reg_ldpc_dec_self_test_error_mask_1_3);

    *cfg_ldpc_selftest_enc_error_mask_1_3 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_3, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_3, reg_ldpc_dec_self_test_error_mask_1_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_4_set(uint32_t cfg_ldpc_selftest_enc_error_mask_1_4)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_1_4=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_error_mask_1_4 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_4, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_4, reg_ldpc_dec_self_test_error_mask_1_4, cfg_ldpc_selftest_enc_error_mask_1_4);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_4, reg_ldpc_dec_self_test_error_mask_1_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_4_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_1_4)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_1_4=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_1_4)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_4, reg_ldpc_dec_self_test_error_mask_1_4);

    *cfg_ldpc_selftest_enc_error_mask_1_4 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_4, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_4, reg_ldpc_dec_self_test_error_mask_1_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_5_set(uint32_t cfg_ldpc_selftest_enc_error_mask_1_5)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_1_5=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_error_mask_1_5 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_5, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_5, reg_ldpc_dec_self_test_error_mask_1_5, cfg_ldpc_selftest_enc_error_mask_1_5);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_5, reg_ldpc_dec_self_test_error_mask_1_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_5_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_1_5)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_1_5=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_1_5)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_5, reg_ldpc_dec_self_test_error_mask_1_5);

    *cfg_ldpc_selftest_enc_error_mask_1_5 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_5, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_5, reg_ldpc_dec_self_test_error_mask_1_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_6_set(uint32_t cfg_ldpc_selftest_enc_error_mask_1_6)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_1_6=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_error_mask_1_6 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_6, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_6, reg_ldpc_dec_self_test_error_mask_1_6, cfg_ldpc_selftest_enc_error_mask_1_6);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_6, reg_ldpc_dec_self_test_error_mask_1_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_6_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_1_6)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_1_6=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_1_6)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_6, reg_ldpc_dec_self_test_error_mask_1_6);

    *cfg_ldpc_selftest_enc_error_mask_1_6 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_6, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_6, reg_ldpc_dec_self_test_error_mask_1_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_7_set(uint32_t cfg_ldpc_selftest_enc_error_mask_1_7)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_1_7=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_error_mask_1_7 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_7, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_7, reg_ldpc_dec_self_test_error_mask_1_7, cfg_ldpc_selftest_enc_error_mask_1_7);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_7, reg_ldpc_dec_self_test_error_mask_1_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_7_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_1_7)
{
    uint32_t reg_ldpc_dec_self_test_error_mask_1_7=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_1_7)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_7, reg_ldpc_dec_self_test_error_mask_1_7);

    *cfg_ldpc_selftest_enc_error_mask_1_7 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_7, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_7, reg_ldpc_dec_self_test_error_mask_1_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_chk_status_1_get(bdmf_boolean *ldpc_dec_prbs_chk_lock_1)
{
    uint32_t reg_ldpc_dec_self_test_prbs_chk_status_1=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_dec_prbs_chk_lock_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_1, reg_ldpc_dec_self_test_prbs_chk_status_1);

    *ldpc_dec_prbs_chk_lock_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_1, LDPC_DEC_PRBS_CHK_LOCK_1, reg_ldpc_dec_self_test_prbs_chk_status_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_chk_prbs_errors_1_set(uint32_t ldpc_dec_prbs_chk_error_cnt_1)
{
    uint32_t reg_ldpc_dec_self_test_prbs_chk_prbs_errors_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_dec_self_test_prbs_chk_prbs_errors_1 = RU_FIELD_SET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_1, LDPC_DEC_PRBS_CHK_ERROR_CNT_1, reg_ldpc_dec_self_test_prbs_chk_prbs_errors_1, ldpc_dec_prbs_chk_error_cnt_1);

    RU_REG_WRITE(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_1, reg_ldpc_dec_self_test_prbs_chk_prbs_errors_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_dec_self_test_prbs_chk_prbs_errors_1_get(uint32_t *ldpc_dec_prbs_chk_error_cnt_1)
{
    uint32_t reg_ldpc_dec_self_test_prbs_chk_prbs_errors_1=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_dec_prbs_chk_error_cnt_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_1, reg_ldpc_dec_self_test_prbs_chk_prbs_errors_1);

    *ldpc_dec_prbs_chk_error_cnt_1 = RU_FIELD_GET(0, LDPC, LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_1, LDPC_DEC_PRBS_CHK_ERROR_CNT_1, reg_ldpc_dec_self_test_prbs_chk_prbs_errors_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_bpcm_zone_active_get(uint8_t *ldpc_zone_reset_state, uint8_t *ldpc_zone_clock_state)
{
    uint32_t reg_ldpc_bpcm_zone_active=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_zone_reset_state || !ldpc_zone_clock_state)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_BPCM_ZONE_ACTIVE, reg_ldpc_bpcm_zone_active);

    *ldpc_zone_reset_state = RU_FIELD_GET(0, LDPC, LDPC_BPCM_ZONE_ACTIVE, LDPC_ZONE_RESET_STATE, reg_ldpc_bpcm_zone_active);
    *ldpc_zone_clock_state = RU_FIELD_GET(0, LDPC, LDPC_BPCM_ZONE_ACTIVE, LDPC_ZONE_CLOCK_STATE, reg_ldpc_bpcm_zone_active);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_0_set(uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_0)
{
    uint32_t reg_ldpc_aeth_prbs_self_test_ham_pat_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_aeth_prbs_self_test_ham_pat_0 = RU_FIELD_SET(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_0, CFG_LDPC_AETH_PRBS_BD_HAM_PAT_0, reg_ldpc_aeth_prbs_self_test_ham_pat_0, cfg_ldpc_aeth_prbs_bd_ham_pat_0);

    RU_REG_WRITE(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_0, reg_ldpc_aeth_prbs_self_test_ham_pat_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_0_get(uint32_t *cfg_ldpc_aeth_prbs_bd_ham_pat_0)
{
    uint32_t reg_ldpc_aeth_prbs_self_test_ham_pat_0=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_aeth_prbs_bd_ham_pat_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_0, reg_ldpc_aeth_prbs_self_test_ham_pat_0);

    *cfg_ldpc_aeth_prbs_bd_ham_pat_0 = RU_FIELD_GET(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_0, CFG_LDPC_AETH_PRBS_BD_HAM_PAT_0, reg_ldpc_aeth_prbs_self_test_ham_pat_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_1_set(uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_1)
{
    uint32_t reg_ldpc_aeth_prbs_self_test_ham_pat_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_aeth_prbs_self_test_ham_pat_1 = RU_FIELD_SET(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_1, CFG_LDPC_AETH_PRBS_BD_HAM_PAT_1, reg_ldpc_aeth_prbs_self_test_ham_pat_1, cfg_ldpc_aeth_prbs_bd_ham_pat_1);

    RU_REG_WRITE(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_1, reg_ldpc_aeth_prbs_self_test_ham_pat_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_1_get(uint32_t *cfg_ldpc_aeth_prbs_bd_ham_pat_1)
{
    uint32_t reg_ldpc_aeth_prbs_self_test_ham_pat_1=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_aeth_prbs_bd_ham_pat_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_1, reg_ldpc_aeth_prbs_self_test_ham_pat_1);

    *cfg_ldpc_aeth_prbs_bd_ham_pat_1 = RU_FIELD_GET(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_1, CFG_LDPC_AETH_PRBS_BD_HAM_PAT_1, reg_ldpc_aeth_prbs_self_test_ham_pat_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_2_set(uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_2)
{
    uint32_t reg_ldpc_aeth_prbs_self_test_ham_pat_2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_aeth_prbs_self_test_ham_pat_2 = RU_FIELD_SET(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_2, CFG_LDPC_AETH_PRBS_BD_HAM_PAT_2, reg_ldpc_aeth_prbs_self_test_ham_pat_2, cfg_ldpc_aeth_prbs_bd_ham_pat_2);

    RU_REG_WRITE(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_2, reg_ldpc_aeth_prbs_self_test_ham_pat_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_2_get(uint32_t *cfg_ldpc_aeth_prbs_bd_ham_pat_2)
{
    uint32_t reg_ldpc_aeth_prbs_self_test_ham_pat_2=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_aeth_prbs_bd_ham_pat_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_2, reg_ldpc_aeth_prbs_self_test_ham_pat_2);

    *cfg_ldpc_aeth_prbs_bd_ham_pat_2 = RU_FIELD_GET(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_2, CFG_LDPC_AETH_PRBS_BD_HAM_PAT_2, reg_ldpc_aeth_prbs_self_test_ham_pat_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_3_set(uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_3)
{
    uint32_t reg_ldpc_aeth_prbs_self_test_ham_pat_3=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_aeth_prbs_self_test_ham_pat_3 = RU_FIELD_SET(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_3, CFG_LDPC_AETH_PRBS_BD_HAM_PAT_3, reg_ldpc_aeth_prbs_self_test_ham_pat_3, cfg_ldpc_aeth_prbs_bd_ham_pat_3);

    RU_REG_WRITE(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_3, reg_ldpc_aeth_prbs_self_test_ham_pat_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_3_get(uint32_t *cfg_ldpc_aeth_prbs_bd_ham_pat_3)
{
    uint32_t reg_ldpc_aeth_prbs_self_test_ham_pat_3=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_aeth_prbs_bd_ham_pat_3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_3, reg_ldpc_aeth_prbs_self_test_ham_pat_3);

    *cfg_ldpc_aeth_prbs_bd_ham_pat_3 = RU_FIELD_GET(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_3, CFG_LDPC_AETH_PRBS_BD_HAM_PAT_3, reg_ldpc_aeth_prbs_self_test_ham_pat_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_4_set(uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_4)
{
    uint32_t reg_ldpc_aeth_prbs_self_test_ham_pat_4=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_aeth_prbs_self_test_ham_pat_4 = RU_FIELD_SET(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_4, CFG_LDPC_AETH_PRBS_BD_HAM_PAT_4, reg_ldpc_aeth_prbs_self_test_ham_pat_4, cfg_ldpc_aeth_prbs_bd_ham_pat_4);

    RU_REG_WRITE(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_4, reg_ldpc_aeth_prbs_self_test_ham_pat_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_4_get(uint32_t *cfg_ldpc_aeth_prbs_bd_ham_pat_4)
{
    uint32_t reg_ldpc_aeth_prbs_self_test_ham_pat_4=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_aeth_prbs_bd_ham_pat_4)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_4, reg_ldpc_aeth_prbs_self_test_ham_pat_4);

    *cfg_ldpc_aeth_prbs_bd_ham_pat_4 = RU_FIELD_GET(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_4, CFG_LDPC_AETH_PRBS_BD_HAM_PAT_4, reg_ldpc_aeth_prbs_self_test_ham_pat_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_5_set(uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_5)
{
    uint32_t reg_ldpc_aeth_prbs_self_test_ham_pat_5=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_aeth_prbs_self_test_ham_pat_5 = RU_FIELD_SET(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_5, CFG_LDPC_AETH_PRBS_BD_HAM_PAT_5, reg_ldpc_aeth_prbs_self_test_ham_pat_5, cfg_ldpc_aeth_prbs_bd_ham_pat_5);

    RU_REG_WRITE(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_5, reg_ldpc_aeth_prbs_self_test_ham_pat_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_5_get(uint32_t *cfg_ldpc_aeth_prbs_bd_ham_pat_5)
{
    uint32_t reg_ldpc_aeth_prbs_self_test_ham_pat_5=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_aeth_prbs_bd_ham_pat_5)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_5, reg_ldpc_aeth_prbs_self_test_ham_pat_5);

    *cfg_ldpc_aeth_prbs_bd_ham_pat_5 = RU_FIELD_GET(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_5, CFG_LDPC_AETH_PRBS_BD_HAM_PAT_5, reg_ldpc_aeth_prbs_self_test_ham_pat_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_6_set(uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_6)
{
    uint32_t reg_ldpc_aeth_prbs_self_test_ham_pat_6=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ldpc_aeth_prbs_self_test_ham_pat_6 = RU_FIELD_SET(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_6, CFG_LDPC_AETH_PRBS_BD_HAM_PAT_6, reg_ldpc_aeth_prbs_self_test_ham_pat_6, cfg_ldpc_aeth_prbs_bd_ham_pat_6);

    RU_REG_WRITE(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_6, reg_ldpc_aeth_prbs_self_test_ham_pat_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_6_get(uint32_t *cfg_ldpc_aeth_prbs_bd_ham_pat_6)
{
    uint32_t reg_ldpc_aeth_prbs_self_test_ham_pat_6=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_aeth_prbs_bd_ham_pat_6)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_6, reg_ldpc_aeth_prbs_self_test_ham_pat_6);

    *cfg_ldpc_aeth_prbs_bd_ham_pat_6 = RU_FIELD_GET(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_6, CFG_LDPC_AETH_PRBS_BD_HAM_PAT_6, reg_ldpc_aeth_prbs_self_test_ham_pat_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_aeth_prbs_self_test_gen_rate_set(uint16_t cfg_ldpc_enc_prbs_gen_rate)
{
    uint32_t reg_ldpc_aeth_prbs_self_test_gen_rate=0;

#ifdef VALIDATE_PARMS
    if((cfg_ldpc_enc_prbs_gen_rate >= _10BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ldpc_aeth_prbs_self_test_gen_rate = RU_FIELD_SET(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_GEN_RATE, CFG_LDPC_ENC_PRBS_GEN_RATE, reg_ldpc_aeth_prbs_self_test_gen_rate, cfg_ldpc_enc_prbs_gen_rate);

    RU_REG_WRITE(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_GEN_RATE, reg_ldpc_aeth_prbs_self_test_gen_rate);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_ldpc_aeth_prbs_self_test_gen_rate_get(uint16_t *cfg_ldpc_enc_prbs_gen_rate)
{
    uint32_t reg_ldpc_aeth_prbs_self_test_gen_rate=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_enc_prbs_gen_rate)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_GEN_RATE, reg_ldpc_aeth_prbs_self_test_gen_rate);

    *cfg_ldpc_enc_prbs_gen_rate = RU_FIELD_GET(0, LDPC, LDPC_AETH_PRBS_SELF_TEST_GEN_RATE, CFG_LDPC_ENC_PRBS_GEN_RATE, reg_ldpc_aeth_prbs_self_test_gen_rate);

    return BDMF_ERR_OK;
}

#ifdef USE_BDMF_SHELL
enum
{
    BDMF_ldpc_soft_reset,
    BDMF_ldpc_int,
    BDMF_ldpc_int_mask,
    BDMF_ldpc_cwb_ctrl_0,
    BDMF_ldpc_cwb_ctrl_1,
    BDMF_ldpc_cwb_ctrl_2,
    BDMF_ldpc_cwb_ctrl_3,
    BDMF_ldpc_cwb_fill_thresh_0,
    BDMF_ldpc_cwb_fill_thresh_1,
    BDMF_ldpc_cwb_fill_thresh_2,
    BDMF_ldpc_cwb_fill_thresh_3,
    BDMF_ldpc_arb_config,
    BDMF_ldpc_dec_ctrl_0,
    BDMF_ldpc_dec_scale_0,
    BDMF_ldpc_dec_llr_max_0,
    BDMF_ldpc_dec_llr_scale_0,
    BDMF_ldpc_dec_per_onu_iter_profiles_0,
    BDMF_ldpc_dec_early_fail_det_0,
    BDMF_ldpc_dec_dyn_scaling_0,
    BDMF_ldpc_dec_dyn_scale_thresh_0_0,
    BDMF_ldpc_dec_dyn_scale_thresh_1_0,
    BDMF_ldpc_dec_load_det_0,
    BDMF_ldpc_dec_stat_cw_cnt_0,
    BDMF_ldpc_dec_stat_cw_fail_cnt_0,
    BDMF_ldpc_dec_stat_biterr_01_cnt_0,
    BDMF_ldpc_dec_stat_biterr_10_cnt_0,
    BDMF_ldpc_enc_itu_onu_tx_latency_cfg,
    BDMF_ldpc_dec_ctrl_1,
    BDMF_ldpc_dec_scale_1,
    BDMF_ldpc_dec_llr_max_1,
    BDMF_ldpc_dec_llr_scale_1,
    BDMF_ldpc_dec_per_onu_iter_profiles_1,
    BDMF_ldpc_dec_early_fail_det_1,
    BDMF_ldpc_dec_dyn_scaling_1,
    BDMF_ldpc_dec_dyn_scale_thresh_0_1,
    BDMF_ldpc_dec_dyn_scale_thresh_1_1,
    BDMF_ldpc_dec_load_det_1,
    BDMF_ldpc_dec_stat_cw_cnt_1,
    BDMF_ldpc_dec_stat_cw_fail_cnt_1,
    BDMF_ldpc_dec_stat_biterr_01_cnt_1,
    BDMF_ldpc_dec_stat_biterr_10_cnt_1,
    BDMF_ldpc_dec_per_onu_iter_profile_map_0,
    BDMF_ldpc_dec_per_onu_iter_profile_map_1,
    BDMF_ldpc_dec_per_onu_iter_profile_map_2,
    BDMF_ldpc_dec_per_onu_iter_profile_map_3,
    BDMF_ldpc_dec_per_onu_iter_profile_map_4,
    BDMF_ldpc_dec_per_onu_iter_profile_map_5,
    BDMF_ldpc_dec_per_onu_iter_profile_map_6,
    BDMF_ldpc_dec_per_onu_iter_profile_map_7,
    BDMF_ldpc_dp_command,
    BDMF_ldpc_dp_data0,
    BDMF_ldpc_dp_data1,
    BDMF_ldpc_dp_data2,
    BDMF_ldpc_dp_data3,
    BDMF_ldpc_dp_data4,
    BDMF_ldpc_dp_data5,
    BDMF_ldpc_dp_data6,
    BDMF_ldpc_dp_data7,
    BDMF_ldpc_dec_self_test_config_0,
    BDMF_ldpc_dec_self_test_prbs_seed_0_0,
    BDMF_ldpc_dec_self_test_prbs_seed_0_1,
    BDMF_ldpc_dec_self_test_prbs_seed_0_2,
    BDMF_ldpc_dec_self_test_prbs_seed_0_3,
    BDMF_ldpc_dec_self_test_prbs_seed_0_4,
    BDMF_ldpc_dec_self_test_prbs_seed_0_5,
    BDMF_ldpc_dec_self_test_prbs_seed_0_6,
    BDMF_ldpc_dec_self_test_prbs_seed_0_7,
    BDMF_ldpc_dec_self_test_error_rate_0,
    BDMF_ldpc_dec_self_test_error_mask_0_0,
    BDMF_ldpc_dec_self_test_error_mask_0_1,
    BDMF_ldpc_dec_self_test_error_mask_0_2,
    BDMF_ldpc_dec_self_test_error_mask_0_3,
    BDMF_ldpc_dec_self_test_error_mask_0_4,
    BDMF_ldpc_dec_self_test_error_mask_0_5,
    BDMF_ldpc_dec_self_test_error_mask_0_6,
    BDMF_ldpc_dec_self_test_error_mask_0_7,
    BDMF_ldpc_dec_self_test_prbs_chk_status_0,
    BDMF_ldpc_dec_self_test_prbs_chk_prbs_errors_0,
    BDMF_ldpc_dec_self_test_config_1,
    BDMF_ldpc_dec_self_test_prbs_seed_1_0,
    BDMF_ldpc_dec_self_test_prbs_seed_1_1,
    BDMF_ldpc_dec_self_test_prbs_seed_1_2,
    BDMF_ldpc_dec_self_test_prbs_seed_1_3,
    BDMF_ldpc_dec_self_test_prbs_seed_1_4,
    BDMF_ldpc_dec_self_test_prbs_seed_1_5,
    BDMF_ldpc_dec_self_test_prbs_seed_1_6,
    BDMF_ldpc_dec_self_test_prbs_seed_1_7,
    BDMF_ldpc_dec_self_test_error_rate_1,
    BDMF_ldpc_dec_self_test_error_mask_1_0,
    BDMF_ldpc_dec_self_test_error_mask_1_1,
    BDMF_ldpc_dec_self_test_error_mask_1_2,
    BDMF_ldpc_dec_self_test_error_mask_1_3,
    BDMF_ldpc_dec_self_test_error_mask_1_4,
    BDMF_ldpc_dec_self_test_error_mask_1_5,
    BDMF_ldpc_dec_self_test_error_mask_1_6,
    BDMF_ldpc_dec_self_test_error_mask_1_7,
    BDMF_ldpc_dec_self_test_prbs_chk_status_1,
    BDMF_ldpc_dec_self_test_prbs_chk_prbs_errors_1,
    BDMF_ldpc_bpcm_zone_active,
    BDMF_ldpc_aeth_prbs_self_test_ham_pat_0,
    BDMF_ldpc_aeth_prbs_self_test_ham_pat_1,
    BDMF_ldpc_aeth_prbs_self_test_ham_pat_2,
    BDMF_ldpc_aeth_prbs_self_test_ham_pat_3,
    BDMF_ldpc_aeth_prbs_self_test_ham_pat_4,
    BDMF_ldpc_aeth_prbs_self_test_ham_pat_5,
    BDMF_ldpc_aeth_prbs_self_test_ham_pat_6,
    BDMF_ldpc_aeth_prbs_self_test_gen_rate,
};

typedef enum
{
    bdmf_address_ldpc_soft_reset,
    bdmf_address_ldpc_int,
    bdmf_address_ldpc_int_mask,
    bdmf_address_ldpc_cwb_ctrl_0,
    bdmf_address_ldpc_cwb_ctrl_1,
    bdmf_address_ldpc_cwb_ctrl_2,
    bdmf_address_ldpc_cwb_ctrl_3,
    bdmf_address_ldpc_cwb_fill_thresh_0,
    bdmf_address_ldpc_cwb_fill_thresh_1,
    bdmf_address_ldpc_cwb_fill_thresh_2,
    bdmf_address_ldpc_cwb_fill_thresh_3,
    bdmf_address_ldpc_arb_config,
    bdmf_address_ldpc_dec_ctrl_0,
    bdmf_address_ldpc_dec_scale_0,
    bdmf_address_ldpc_dec_llr_max_0,
    bdmf_address_ldpc_dec_llr_scale_0,
    bdmf_address_ldpc_dec_per_onu_iter_profiles_0,
    bdmf_address_ldpc_dec_early_fail_det_0,
    bdmf_address_ldpc_dec_dyn_scaling_0,
    bdmf_address_ldpc_dec_dyn_scale_thresh_0_0,
    bdmf_address_ldpc_dec_dyn_scale_thresh_1_0,
    bdmf_address_ldpc_dec_load_det_0,
    bdmf_address_ldpc_dec_stat_cw_cnt_0,
    bdmf_address_ldpc_dec_stat_cw_fail_cnt_0,
    bdmf_address_ldpc_dec_stat_biterr_01_cnt_0,
    bdmf_address_ldpc_dec_stat_biterr_10_cnt_0,
    bdmf_address_ldpc_enc_itu_onu_tx_latency_cfg,
    bdmf_address_ldpc_dec_ctrl_1,
    bdmf_address_ldpc_dec_scale_1,
    bdmf_address_ldpc_dec_llr_max_1,
    bdmf_address_ldpc_dec_llr_scale_1,
    bdmf_address_ldpc_dec_per_onu_iter_profiles_1,
    bdmf_address_ldpc_dec_early_fail_det_1,
    bdmf_address_ldpc_dec_dyn_scaling_1,
    bdmf_address_ldpc_dec_dyn_scale_thresh_0_1,
    bdmf_address_ldpc_dec_dyn_scale_thresh_1_1,
    bdmf_address_ldpc_dec_load_det_1,
    bdmf_address_ldpc_dec_stat_cw_cnt_1,
    bdmf_address_ldpc_dec_stat_cw_fail_cnt_1,
    bdmf_address_ldpc_dec_stat_biterr_01_cnt_1,
    bdmf_address_ldpc_dec_stat_biterr_10_cnt_1,
    bdmf_address_ldpc_dec_per_onu_iter_profile_map_0,
    bdmf_address_ldpc_dec_per_onu_iter_profile_map_1,
    bdmf_address_ldpc_dec_per_onu_iter_profile_map_2,
    bdmf_address_ldpc_dec_per_onu_iter_profile_map_3,
    bdmf_address_ldpc_dec_per_onu_iter_profile_map_4,
    bdmf_address_ldpc_dec_per_onu_iter_profile_map_5,
    bdmf_address_ldpc_dec_per_onu_iter_profile_map_6,
    bdmf_address_ldpc_dec_per_onu_iter_profile_map_7,
    bdmf_address_ldpc_dp_command,
    bdmf_address_ldpc_dp_data0,
    bdmf_address_ldpc_dp_data1,
    bdmf_address_ldpc_dp_data2,
    bdmf_address_ldpc_dp_data3,
    bdmf_address_ldpc_dp_data4,
    bdmf_address_ldpc_dp_data5,
    bdmf_address_ldpc_dp_data6,
    bdmf_address_ldpc_dp_data7,
    bdmf_address_ldpc_dec_self_test_config_0,
    bdmf_address_ldpc_dec_self_test_prbs_seed_0_0,
    bdmf_address_ldpc_dec_self_test_prbs_seed_0_1,
    bdmf_address_ldpc_dec_self_test_prbs_seed_0_2,
    bdmf_address_ldpc_dec_self_test_prbs_seed_0_3,
    bdmf_address_ldpc_dec_self_test_prbs_seed_0_4,
    bdmf_address_ldpc_dec_self_test_prbs_seed_0_5,
    bdmf_address_ldpc_dec_self_test_prbs_seed_0_6,
    bdmf_address_ldpc_dec_self_test_prbs_seed_0_7,
    bdmf_address_ldpc_dec_self_test_error_rate_0,
    bdmf_address_ldpc_dec_self_test_error_mask_0_0,
    bdmf_address_ldpc_dec_self_test_error_mask_0_1,
    bdmf_address_ldpc_dec_self_test_error_mask_0_2,
    bdmf_address_ldpc_dec_self_test_error_mask_0_3,
    bdmf_address_ldpc_dec_self_test_error_mask_0_4,
    bdmf_address_ldpc_dec_self_test_error_mask_0_5,
    bdmf_address_ldpc_dec_self_test_error_mask_0_6,
    bdmf_address_ldpc_dec_self_test_error_mask_0_7,
    bdmf_address_ldpc_dec_self_test_prbs_chk_status_0,
    bdmf_address_ldpc_dec_self_test_prbs_chk_prbs_errors_0,
    bdmf_address_ldpc_dec_self_test_config_1,
    bdmf_address_ldpc_dec_self_test_prbs_seed_1_0,
    bdmf_address_ldpc_dec_self_test_prbs_seed_1_1,
    bdmf_address_ldpc_dec_self_test_prbs_seed_1_2,
    bdmf_address_ldpc_dec_self_test_prbs_seed_1_3,
    bdmf_address_ldpc_dec_self_test_prbs_seed_1_4,
    bdmf_address_ldpc_dec_self_test_prbs_seed_1_5,
    bdmf_address_ldpc_dec_self_test_prbs_seed_1_6,
    bdmf_address_ldpc_dec_self_test_prbs_seed_1_7,
    bdmf_address_ldpc_dec_self_test_error_rate_1,
    bdmf_address_ldpc_dec_self_test_error_mask_1_0,
    bdmf_address_ldpc_dec_self_test_error_mask_1_1,
    bdmf_address_ldpc_dec_self_test_error_mask_1_2,
    bdmf_address_ldpc_dec_self_test_error_mask_1_3,
    bdmf_address_ldpc_dec_self_test_error_mask_1_4,
    bdmf_address_ldpc_dec_self_test_error_mask_1_5,
    bdmf_address_ldpc_dec_self_test_error_mask_1_6,
    bdmf_address_ldpc_dec_self_test_error_mask_1_7,
    bdmf_address_ldpc_dec_self_test_prbs_chk_status_1,
    bdmf_address_ldpc_dec_self_test_prbs_chk_prbs_errors_1,
    bdmf_address_ldpc_bpcm_zone_active,
    bdmf_address_ldpc_aeth_prbs_self_test_ham_pat_0,
    bdmf_address_ldpc_aeth_prbs_self_test_ham_pat_1,
    bdmf_address_ldpc_aeth_prbs_self_test_ham_pat_2,
    bdmf_address_ldpc_aeth_prbs_self_test_ham_pat_3,
    bdmf_address_ldpc_aeth_prbs_self_test_ham_pat_4,
    bdmf_address_ldpc_aeth_prbs_self_test_ham_pat_5,
    bdmf_address_ldpc_aeth_prbs_self_test_ham_pat_6,
    bdmf_address_ldpc_aeth_prbs_self_test_gen_rate,
}
bdmf_address;

static int bcm_ldpc_cli_set(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err;

    switch(parm[0].value.unumber)
    {
    case BDMF_ldpc_soft_reset:
    {
        ldpc_ldpc_soft_reset ldpc_soft_reset = { .ldpc_stats_rst_n=parm[1].value.unumber, .wanh_ldpc_enc_rst_n=parm[2].value.unumber, .wanh_ldpc_dec_rst_n=parm[3].value.unumber, .wanx_ldpc_enc_rst_n=parm[4].value.unumber, .wanx_ldpc_dec_rst_n=parm[5].value.unumber, .itu_ldpc_enc_rst_n=parm[6].value.unumber, .itu_ldpc_dec_rst_n=parm[7].value.unumber, .ieee_ldpc_enc_rst_n=parm[8].value.unumber, .ieee_ldpc_dec_rst_n=parm[9].value.unumber, .ldpc_cwb_rst_n=parm[10].value.unumber, .ldpc_encoder_rst_n=parm[11].value.unumber, .ldpc_decoder_rst_n=parm[12].value.unumber};
        err = ag_drv_ldpc_ldpc_soft_reset_set(&ldpc_soft_reset);
        break;
    }
    case BDMF_ldpc_int:
    {
        ldpc_ldpc_int ldpc_int = { .int_ldpc_aeth_prbs_mode_sync_lost_0=parm[1].value.unumber, .dev_err_intr=parm[2].value.unumber, .int_ldpc_decoder_1=parm[3].value.unumber, .int_ldpc_decoder_0=parm[4].value.unumber, .int_cwb_buffer_ovrn_3=parm[5].value.unumber, .int_cwb_buffer_ovrn_2=parm[6].value.unumber, .int_cwb_buffer_ovrn_1=parm[7].value.unumber, .int_cwb_buffer_ovrn_0=parm[8].value.unumber};
        err = ag_drv_ldpc_ldpc_int_set(&ldpc_int);
        break;
    }
    case BDMF_ldpc_int_mask:
    {
        ldpc_ldpc_int_mask ldpc_int_mask = { .int_ldpc_aeth_prbs_mode_sync_lost_0_mask=parm[1].value.unumber, .dev_err_intr_mask=parm[2].value.unumber, .int_ldpc_decoder_1_mask=parm[3].value.unumber, .int_ldpc_decoder_0_mask=parm[4].value.unumber, .int_cwb_buffer_ovrn_3_mask=parm[5].value.unumber, .int_cwb_buffer_ovrn_2_mask=parm[6].value.unumber, .int_cwb_buffer_ovrn_1_mask=parm[7].value.unumber, .int_cwb_buffer_ovrn_0_mask=parm[8].value.unumber};
        err = ag_drv_ldpc_ldpc_int_mask_set(&ldpc_int_mask);
        break;
    }
    case BDMF_ldpc_cwb_ctrl_0:
        err = ag_drv_ldpc_ldpc_cwb_ctrl_0_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case BDMF_ldpc_cwb_ctrl_1:
        err = ag_drv_ldpc_ldpc_cwb_ctrl_1_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case BDMF_ldpc_cwb_ctrl_2:
        err = ag_drv_ldpc_ldpc_cwb_ctrl_2_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case BDMF_ldpc_cwb_ctrl_3:
        err = ag_drv_ldpc_ldpc_cwb_ctrl_3_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case BDMF_ldpc_cwb_fill_thresh_0:
    {
        ldpc_ldpc_cwb_fill_thresh_0 ldpc_cwb_fill_thresh_0 = { .cfg_cwb_fill_thresh_hi_0=parm[1].value.unumber, .cfg_cwb_fill_thresh_lo_0=parm[2].value.unumber, .cfg_ldpc_iter_cnt_hi_0=parm[3].value.unumber, .cfg_ldpc_iter_cnt_lo_0=parm[4].value.unumber, .cfg_cwb_ldpc_iter_en_0=parm[5].value.unumber};
        err = ag_drv_ldpc_ldpc_cwb_fill_thresh_0_set(&ldpc_cwb_fill_thresh_0);
        break;
    }
    case BDMF_ldpc_cwb_fill_thresh_1:
    {
        ldpc_ldpc_cwb_fill_thresh_1 ldpc_cwb_fill_thresh_1 = { .cfg_cwb_fill_thresh_hi_1=parm[1].value.unumber, .cfg_cwb_fill_thresh_lo_1=parm[2].value.unumber, .cfg_ldpc_iter_cnt_hi_1=parm[3].value.unumber, .cfg_ldpc_iter_cnt_lo_1=parm[4].value.unumber, .cfg_cwb_ldpc_iter_en_1=parm[5].value.unumber};
        err = ag_drv_ldpc_ldpc_cwb_fill_thresh_1_set(&ldpc_cwb_fill_thresh_1);
        break;
    }
    case BDMF_ldpc_cwb_fill_thresh_2:
    {
        ldpc_ldpc_cwb_fill_thresh_2 ldpc_cwb_fill_thresh_2 = { .cfg_cwb_fill_thresh_hi_2=parm[1].value.unumber, .cfg_cwb_fill_thresh_lo_2=parm[2].value.unumber, .cfg_ldpc_iter_cnt_hi_2=parm[3].value.unumber, .cfg_ldpc_iter_cnt_lo_2=parm[4].value.unumber, .cfg_cwb_ldpc_iter_en_2=parm[5].value.unumber};
        err = ag_drv_ldpc_ldpc_cwb_fill_thresh_2_set(&ldpc_cwb_fill_thresh_2);
        break;
    }
    case BDMF_ldpc_cwb_fill_thresh_3:
    {
        ldpc_ldpc_cwb_fill_thresh_3 ldpc_cwb_fill_thresh_3 = { .cfg_cwb_fill_thresh_hi_3=parm[1].value.unumber, .cfg_cwb_fill_thresh_lo_3=parm[2].value.unumber, .cfg_ldpc_iter_cnt_hi_3=parm[3].value.unumber, .cfg_ldpc_iter_cnt_lo_3=parm[4].value.unumber, .cfg_cwb_ldpc_iter_en_3=parm[5].value.unumber};
        err = ag_drv_ldpc_ldpc_cwb_fill_thresh_3_set(&ldpc_cwb_fill_thresh_3);
        break;
    }
    case BDMF_ldpc_arb_config:
        err = ag_drv_ldpc_ldpc_arb_config_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_ldpc_dec_ctrl_0:
    {
        ldpc_ldpc_dec_ctrl_0 ldpc_dec_ctrl_0 = { .cfg_ldpc_dec_softdata_en_0=parm[1].value.unumber, .cfg_wan_onu_mode_0=parm[2].value.unumber, .cfg_hsp_high_margin_mode_en_0=parm[3].value.unumber, .cfg_itu_hsp_puncturing_mode_0=parm[4].value.unumber, .cfg_itu_hsp_mode_0=parm[5].value.unumber, .cfg_ldpc_fwd_init_hd_if_cw_max_iter_0=parm[6].value.unumber, .cfg_xxv_ldpc_dec_internal_endian_swap_0=parm[7].value.unumber, .cfg_xxv_ldpc_dec_layer_7_start_swap_0=parm[8].value.unumber, .cfg_xxv_ldpc_dec_max_iter_fail_0=parm[9].value.unumber, .cfg_xxv_ldpc_enc_bypass_full_itlvr_0=parm[10].value.unumber, .cfg_xxv_ldpc_enc_bypass_user_ditlvr_0=parm[11].value.unumber, .cfg_xxv_ldpc_dec_bypass_itlvr_0=parm[12].value.unumber, .cfg_xxv_ldpc_dec_bypass_ditlvr_0=parm[13].value.unumber};
        err = ag_drv_ldpc_ldpc_dec_ctrl_0_set(&ldpc_dec_ctrl_0);
        break;
    }
    case BDMF_ldpc_dec_scale_0:
        err = ag_drv_ldpc_ldpc_dec_scale_0_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_llr_max_0:
        err = ag_drv_ldpc_ldpc_dec_llr_max_0_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_llr_scale_0:
        err = ag_drv_ldpc_ldpc_dec_llr_scale_0_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case BDMF_ldpc_dec_per_onu_iter_profiles_0:
    {
        ldpc_ldpc_dec_per_onu_iter_profiles_0 ldpc_dec_per_onu_iter_profiles_0 = { .cfg_xxv_ldpc_dec_max_iter_fail_prof_3_0=parm[1].value.unumber, .cfg_xxv_ldpc_dec_max_iter_fail_prof_2_0=parm[2].value.unumber, .cfg_xxv_ldpc_dec_max_iter_fail_prof_1_0=parm[3].value.unumber, .cfg_xxv_ldpc_dec_max_iter_fail_prof_0_0=parm[4].value.unumber, .cfg_xxv_ldpc_dec_max_iter_fail_prof_en_0=parm[5].value.unumber};
        err = ag_drv_ldpc_ldpc_dec_per_onu_iter_profiles_0_set(&ldpc_dec_per_onu_iter_profiles_0);
        break;
    }
    case BDMF_ldpc_dec_early_fail_det_0:
        err = ag_drv_ldpc_ldpc_dec_early_fail_det_0_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case BDMF_ldpc_dec_dyn_scaling_0:
        err = ag_drv_ldpc_ldpc_dec_dyn_scaling_0_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_dyn_scale_thresh_0_0:
    {
        ldpc_ldpc_dec_dyn_scale_thresh_0_0 ldpc_dec_dyn_scale_thresh_0_0 = { .cfg_ldpc_dynamic_c2v_scale_thresh_7_0=parm[1].value.unumber, .cfg_ldpc_dynamic_c2v_scale_thresh_6_0=parm[2].value.unumber, .cfg_ldpc_dynamic_c2v_scale_thresh_5_0=parm[3].value.unumber, .cfg_ldpc_dynamic_c2v_scale_thresh_4_0=parm[4].value.unumber, .cfg_ldpc_dynamic_c2v_scale_thresh_3_0=parm[5].value.unumber, .cfg_ldpc_dynamic_c2v_scale_thresh_2_0=parm[6].value.unumber, .cfg_ldpc_dynamic_c2v_scale_thresh_1_0=parm[7].value.unumber, .cfg_ldpc_dynamic_c2v_scale_thresh_0_0=parm[8].value.unumber};
        err = ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_0_0_set(&ldpc_dec_dyn_scale_thresh_0_0);
        break;
    }
    case BDMF_ldpc_dec_dyn_scale_thresh_1_0:
    {
        ldpc_ldpc_dec_dyn_scale_thresh_1_0 ldpc_dec_dyn_scale_thresh_1_0 = { .cfg_ldpc_dynamic_c2v_scale_thresh_15_0=parm[1].value.unumber, .cfg_ldpc_dynamic_c2v_scale_thresh_14_0=parm[2].value.unumber, .cfg_ldpc_dynamic_c2v_scale_thresh_13_0=parm[3].value.unumber, .cfg_ldpc_dynamic_c2v_scale_thresh_12_0=parm[4].value.unumber, .cfg_ldpc_dynamic_c2v_scale_thresh_11_0=parm[5].value.unumber, .cfg_ldpc_dynamic_c2v_scale_thresh_10_0=parm[6].value.unumber, .cfg_ldpc_dynamic_c2v_scale_thresh_9_0=parm[7].value.unumber, .cfg_ldpc_dynamic_c2v_scale_thresh_8_0=parm[8].value.unumber};
        err = ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_1_0_set(&ldpc_dec_dyn_scale_thresh_1_0);
        break;
    }
    case BDMF_ldpc_dec_load_det_0:
        err = ag_drv_ldpc_ldpc_dec_load_det_0_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_ldpc_dec_stat_cw_cnt_0:
        err = ag_drv_ldpc_ldpc_dec_stat_cw_cnt_0_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_stat_cw_fail_cnt_0:
        err = ag_drv_ldpc_ldpc_dec_stat_cw_fail_cnt_0_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_stat_biterr_01_cnt_0:
        err = ag_drv_ldpc_ldpc_dec_stat_biterr_01_cnt_0_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_stat_biterr_10_cnt_0:
        err = ag_drv_ldpc_ldpc_dec_stat_biterr_10_cnt_0_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_enc_itu_onu_tx_latency_cfg:
        err = ag_drv_ldpc_ldpc_enc_itu_onu_tx_latency_cfg_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_ctrl_1:
    {
        ldpc_ldpc_dec_ctrl_1 ldpc_dec_ctrl_1 = { .cfg_itu_hsp_puncturing_mode_1=parm[1].value.unumber, .cfg_itu_hsp_mode_1=parm[2].value.unumber, .cfg_ldpc_fwd_init_hd_if_cw_max_iter_1=parm[3].value.unumber, .cfg_xxv_ldpc_dec_internal_endian_swap_1=parm[4].value.unumber, .cfg_xxv_ldpc_dec_layer_7_start_swap_1=parm[5].value.unumber, .cfg_xxv_ldpc_dec_max_iter_fail_1=parm[6].value.unumber, .cfg_xxv_ldpc_enc_bypass_full_itlvr_1=parm[7].value.unumber, .cfg_xxv_ldpc_enc_bypass_user_ditlvr_1=parm[8].value.unumber, .cfg_xxv_ldpc_dec_bypass_itlvr_1=parm[9].value.unumber, .cfg_xxv_ldpc_dec_bypass_ditlvr_1=parm[10].value.unumber};
        err = ag_drv_ldpc_ldpc_dec_ctrl_1_set(&ldpc_dec_ctrl_1);
        break;
    }
    case BDMF_ldpc_dec_scale_1:
        err = ag_drv_ldpc_ldpc_dec_scale_1_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_llr_max_1:
        err = ag_drv_ldpc_ldpc_dec_llr_max_1_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_llr_scale_1:
        err = ag_drv_ldpc_ldpc_dec_llr_scale_1_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case BDMF_ldpc_dec_per_onu_iter_profiles_1:
    {
        ldpc_ldpc_dec_per_onu_iter_profiles_1 ldpc_dec_per_onu_iter_profiles_1 = { .cfg_xxv_ldpc_dec_max_iter_fail_prof_3_1=parm[1].value.unumber, .cfg_xxv_ldpc_dec_max_iter_fail_prof_2_1=parm[2].value.unumber, .cfg_xxv_ldpc_dec_max_iter_fail_prof_1_1=parm[3].value.unumber, .cfg_xxv_ldpc_dec_max_iter_fail_prof_0_1=parm[4].value.unumber, .cfg_xxv_ldpc_dec_max_iter_fail_prof_en_1=parm[5].value.unumber};
        err = ag_drv_ldpc_ldpc_dec_per_onu_iter_profiles_1_set(&ldpc_dec_per_onu_iter_profiles_1);
        break;
    }
    case BDMF_ldpc_dec_early_fail_det_1:
        err = ag_drv_ldpc_ldpc_dec_early_fail_det_1_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case BDMF_ldpc_dec_dyn_scaling_1:
        err = ag_drv_ldpc_ldpc_dec_dyn_scaling_1_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_dyn_scale_thresh_0_1:
    {
        ldpc_ldpc_dec_dyn_scale_thresh_0_1 ldpc_dec_dyn_scale_thresh_0_1 = { .cfg_ldpc_dynamic_c2v_scale_thresh_7_1=parm[1].value.unumber, .cfg_ldpc_dynamic_c2v_scale_thresh_6_1=parm[2].value.unumber, .cfg_ldpc_dynamic_c2v_scale_thresh_5_1=parm[3].value.unumber, .cfg_ldpc_dynamic_c2v_scale_thresh_4_1=parm[4].value.unumber, .cfg_ldpc_dynamic_c2v_scale_thresh_3_1=parm[5].value.unumber, .cfg_ldpc_dynamic_c2v_scale_thresh_2_1=parm[6].value.unumber, .cfg_ldpc_dynamic_c2v_scale_thresh_1_1=parm[7].value.unumber, .cfg_ldpc_dynamic_c2v_scale_thresh_0_1=parm[8].value.unumber};
        err = ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_0_1_set(&ldpc_dec_dyn_scale_thresh_0_1);
        break;
    }
    case BDMF_ldpc_dec_dyn_scale_thresh_1_1:
    {
        ldpc_ldpc_dec_dyn_scale_thresh_1_1 ldpc_dec_dyn_scale_thresh_1_1 = { .cfg_ldpc_dynamic_c2v_scale_thresh_15_1=parm[1].value.unumber, .cfg_ldpc_dynamic_c2v_scale_thresh_14_1=parm[2].value.unumber, .cfg_ldpc_dynamic_c2v_scale_thresh_13_1=parm[3].value.unumber, .cfg_ldpc_dynamic_c2v_scale_thresh_12_1=parm[4].value.unumber, .cfg_ldpc_dynamic_c2v_scale_thresh_11_1=parm[5].value.unumber, .cfg_ldpc_dynamic_c2v_scale_thresh_10_1=parm[6].value.unumber, .cfg_ldpc_dynamic_c2v_scale_thresh_9_1=parm[7].value.unumber, .cfg_ldpc_dynamic_c2v_scale_thresh_8_1=parm[8].value.unumber};
        err = ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_1_1_set(&ldpc_dec_dyn_scale_thresh_1_1);
        break;
    }
    case BDMF_ldpc_dec_load_det_1:
        err = ag_drv_ldpc_ldpc_dec_load_det_1_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_ldpc_dec_stat_cw_cnt_1:
        err = ag_drv_ldpc_ldpc_dec_stat_cw_cnt_1_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_stat_cw_fail_cnt_1:
        err = ag_drv_ldpc_ldpc_dec_stat_cw_fail_cnt_1_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_stat_biterr_01_cnt_1:
        err = ag_drv_ldpc_ldpc_dec_stat_biterr_01_cnt_1_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_stat_biterr_10_cnt_1:
        err = ag_drv_ldpc_ldpc_dec_stat_biterr_10_cnt_1_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_per_onu_iter_profile_map_0:
        err = ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_0_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_per_onu_iter_profile_map_1:
        err = ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_1_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_per_onu_iter_profile_map_2:
        err = ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_2_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_per_onu_iter_profile_map_3:
        err = ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_3_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_per_onu_iter_profile_map_4:
        err = ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_4_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_per_onu_iter_profile_map_5:
        err = ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_5_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_per_onu_iter_profile_map_6:
        err = ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_6_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_per_onu_iter_profile_map_7:
        err = ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_7_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dp_command:
    {
        ldpc_ldpc_dp_command ldpc_dp_command = { .dp_busy=parm[1].value.unumber, .dp_error=parm[2].value.unumber, .dp_ramsel=parm[3].value.unumber, .dp_command=parm[4].value.unumber, .dp_address=parm[5].value.unumber};
        err = ag_drv_ldpc_ldpc_dp_command_set(&ldpc_dp_command);
        break;
    }
    case BDMF_ldpc_dp_data0:
        err = ag_drv_ldpc_ldpc_dp_data0_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dp_data1:
        err = ag_drv_ldpc_ldpc_dp_data1_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dp_data2:
        err = ag_drv_ldpc_ldpc_dp_data2_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dp_data3:
        err = ag_drv_ldpc_ldpc_dp_data3_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dp_data4:
        err = ag_drv_ldpc_ldpc_dp_data4_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dp_data5:
        err = ag_drv_ldpc_ldpc_dp_data5_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dp_data6:
        err = ag_drv_ldpc_ldpc_dp_data6_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dp_data7:
        err = ag_drv_ldpc_ldpc_dp_data7_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_config_0:
    {
        ldpc_ldpc_dec_self_test_config_0 ldpc_dec_self_test_config_0 = { .cfg_ldpc_aeth_prbs_mode_header_sync_tol_0=parm[1].value.unumber, .cfg_ldpc_aeth_prbs_bd_ham_dist_0=parm[2].value.unumber, .cfg_ldpc_dec_prbs_lock_cnt_tol_0=parm[3].value.unumber, .cfg_ldpc_selftest_prbs_seed_ld_0=parm[4].value.unumber, .cfg_ldpc_selftest_prbs_sel_0=parm[5].value.unumber, .cfg_ldpc_aeth_prbs_mode_en_0=parm[6].value.unumber, .cfg_ldpc_selftest_en_0=parm[7].value.unumber};
        err = ag_drv_ldpc_ldpc_dec_self_test_config_0_set(&ldpc_dec_self_test_config_0);
        break;
    }
    case BDMF_ldpc_dec_self_test_prbs_seed_0_0:
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_0_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_prbs_seed_0_1:
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_1_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_prbs_seed_0_2:
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_2_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_prbs_seed_0_3:
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_3_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_prbs_seed_0_4:
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_4_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_prbs_seed_0_5:
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_5_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_prbs_seed_0_6:
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_6_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_prbs_seed_0_7:
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_7_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_error_rate_0:
        err = ag_drv_ldpc_ldpc_dec_self_test_error_rate_0_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_error_mask_0_0:
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_0_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_error_mask_0_1:
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_1_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_error_mask_0_2:
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_2_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_error_mask_0_3:
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_3_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_error_mask_0_4:
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_4_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_error_mask_0_5:
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_5_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_error_mask_0_6:
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_6_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_error_mask_0_7:
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_7_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_prbs_chk_prbs_errors_0:
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_chk_prbs_errors_0_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_config_1:
    {
        ldpc_ldpc_dec_self_test_config_1 ldpc_dec_self_test_config_1 = { .cfg_ldpc_aeth_prbs_mode_header_sync_tol_1=parm[1].value.unumber, .cfg_ldpc_aeth_prbs_bd_ham_dist_1=parm[2].value.unumber, .cfg_ldpc_dec_prbs_lock_cnt_tol_1=parm[3].value.unumber, .cfg_ldpc_selftest_prbs_seed_ld_1=parm[4].value.unumber, .cfg_ldpc_selftest_prbs_sel_1=parm[5].value.unumber, .cfg_ldpc_aeth_prbs_mode_en_1=parm[6].value.unumber, .cfg_ldpc_selftest_en_1=parm[7].value.unumber};
        err = ag_drv_ldpc_ldpc_dec_self_test_config_1_set(&ldpc_dec_self_test_config_1);
        break;
    }
    case BDMF_ldpc_dec_self_test_prbs_seed_1_0:
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_0_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_prbs_seed_1_1:
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_1_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_prbs_seed_1_2:
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_2_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_prbs_seed_1_3:
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_3_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_prbs_seed_1_4:
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_4_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_prbs_seed_1_5:
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_5_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_prbs_seed_1_6:
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_6_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_prbs_seed_1_7:
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_7_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_error_rate_1:
        err = ag_drv_ldpc_ldpc_dec_self_test_error_rate_1_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_error_mask_1_0:
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_0_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_error_mask_1_1:
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_1_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_error_mask_1_2:
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_2_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_error_mask_1_3:
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_3_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_error_mask_1_4:
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_4_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_error_mask_1_5:
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_5_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_error_mask_1_6:
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_6_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_error_mask_1_7:
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_7_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_dec_self_test_prbs_chk_prbs_errors_1:
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_chk_prbs_errors_1_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_aeth_prbs_self_test_ham_pat_0:
        err = ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_0_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_aeth_prbs_self_test_ham_pat_1:
        err = ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_1_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_aeth_prbs_self_test_ham_pat_2:
        err = ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_2_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_aeth_prbs_self_test_ham_pat_3:
        err = ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_3_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_aeth_prbs_self_test_ham_pat_4:
        err = ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_4_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_aeth_prbs_self_test_ham_pat_5:
        err = ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_5_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_aeth_prbs_self_test_ham_pat_6:
        err = ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_6_set(parm[1].value.unumber);
        break;
    case BDMF_ldpc_aeth_prbs_self_test_gen_rate:
        err = ag_drv_ldpc_ldpc_aeth_prbs_self_test_gen_rate_set(parm[1].value.unumber);
        break;
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

static int bcm_ldpc_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err;

    switch(parm[0].value.unumber)
    {
    case BDMF_ldpc_soft_reset:
    {
        ldpc_ldpc_soft_reset ldpc_soft_reset;
        err = ag_drv_ldpc_ldpc_soft_reset_get(&ldpc_soft_reset);
        bdmf_session_print(session, "ldpc_stats_rst_n = %u = 0x%x\n", ldpc_soft_reset.ldpc_stats_rst_n, ldpc_soft_reset.ldpc_stats_rst_n);
        bdmf_session_print(session, "wanh_ldpc_enc_rst_n = %u = 0x%x\n", ldpc_soft_reset.wanh_ldpc_enc_rst_n, ldpc_soft_reset.wanh_ldpc_enc_rst_n);
        bdmf_session_print(session, "wanh_ldpc_dec_rst_n = %u = 0x%x\n", ldpc_soft_reset.wanh_ldpc_dec_rst_n, ldpc_soft_reset.wanh_ldpc_dec_rst_n);
        bdmf_session_print(session, "wanx_ldpc_enc_rst_n = %u = 0x%x\n", ldpc_soft_reset.wanx_ldpc_enc_rst_n, ldpc_soft_reset.wanx_ldpc_enc_rst_n);
        bdmf_session_print(session, "wanx_ldpc_dec_rst_n = %u = 0x%x\n", ldpc_soft_reset.wanx_ldpc_dec_rst_n, ldpc_soft_reset.wanx_ldpc_dec_rst_n);
        bdmf_session_print(session, "itu_ldpc_enc_rst_n = %u = 0x%x\n", ldpc_soft_reset.itu_ldpc_enc_rst_n, ldpc_soft_reset.itu_ldpc_enc_rst_n);
        bdmf_session_print(session, "itu_ldpc_dec_rst_n = %u = 0x%x\n", ldpc_soft_reset.itu_ldpc_dec_rst_n, ldpc_soft_reset.itu_ldpc_dec_rst_n);
        bdmf_session_print(session, "ieee_ldpc_enc_rst_n = %u = 0x%x\n", ldpc_soft_reset.ieee_ldpc_enc_rst_n, ldpc_soft_reset.ieee_ldpc_enc_rst_n);
        bdmf_session_print(session, "ieee_ldpc_dec_rst_n = %u = 0x%x\n", ldpc_soft_reset.ieee_ldpc_dec_rst_n, ldpc_soft_reset.ieee_ldpc_dec_rst_n);
        bdmf_session_print(session, "ldpc_cwb_rst_n = %u = 0x%x\n", ldpc_soft_reset.ldpc_cwb_rst_n, ldpc_soft_reset.ldpc_cwb_rst_n);
        bdmf_session_print(session, "ldpc_encoder_rst_n = %u = 0x%x\n", ldpc_soft_reset.ldpc_encoder_rst_n, ldpc_soft_reset.ldpc_encoder_rst_n);
        bdmf_session_print(session, "ldpc_decoder_rst_n = %u = 0x%x\n", ldpc_soft_reset.ldpc_decoder_rst_n, ldpc_soft_reset.ldpc_decoder_rst_n);
        break;
    }
    case BDMF_ldpc_int:
    {
        ldpc_ldpc_int ldpc_int;
        err = ag_drv_ldpc_ldpc_int_get(&ldpc_int);
        bdmf_session_print(session, "int_ldpc_aeth_prbs_mode_sync_lost_0 = %u = 0x%x\n", ldpc_int.int_ldpc_aeth_prbs_mode_sync_lost_0, ldpc_int.int_ldpc_aeth_prbs_mode_sync_lost_0);
        bdmf_session_print(session, "dev_err_intr = %u = 0x%x\n", ldpc_int.dev_err_intr, ldpc_int.dev_err_intr);
        bdmf_session_print(session, "int_ldpc_decoder_1 = %u = 0x%x\n", ldpc_int.int_ldpc_decoder_1, ldpc_int.int_ldpc_decoder_1);
        bdmf_session_print(session, "int_ldpc_decoder_0 = %u = 0x%x\n", ldpc_int.int_ldpc_decoder_0, ldpc_int.int_ldpc_decoder_0);
        bdmf_session_print(session, "int_cwb_buffer_ovrn_3 = %u = 0x%x\n", ldpc_int.int_cwb_buffer_ovrn_3, ldpc_int.int_cwb_buffer_ovrn_3);
        bdmf_session_print(session, "int_cwb_buffer_ovrn_2 = %u = 0x%x\n", ldpc_int.int_cwb_buffer_ovrn_2, ldpc_int.int_cwb_buffer_ovrn_2);
        bdmf_session_print(session, "int_cwb_buffer_ovrn_1 = %u = 0x%x\n", ldpc_int.int_cwb_buffer_ovrn_1, ldpc_int.int_cwb_buffer_ovrn_1);
        bdmf_session_print(session, "int_cwb_buffer_ovrn_0 = %u = 0x%x\n", ldpc_int.int_cwb_buffer_ovrn_0, ldpc_int.int_cwb_buffer_ovrn_0);
        break;
    }
    case BDMF_ldpc_int_mask:
    {
        ldpc_ldpc_int_mask ldpc_int_mask;
        err = ag_drv_ldpc_ldpc_int_mask_get(&ldpc_int_mask);
        bdmf_session_print(session, "int_ldpc_aeth_prbs_mode_sync_lost_0_mask = %u = 0x%x\n", ldpc_int_mask.int_ldpc_aeth_prbs_mode_sync_lost_0_mask, ldpc_int_mask.int_ldpc_aeth_prbs_mode_sync_lost_0_mask);
        bdmf_session_print(session, "dev_err_intr_mask = %u = 0x%x\n", ldpc_int_mask.dev_err_intr_mask, ldpc_int_mask.dev_err_intr_mask);
        bdmf_session_print(session, "int_ldpc_decoder_1_mask = %u = 0x%x\n", ldpc_int_mask.int_ldpc_decoder_1_mask, ldpc_int_mask.int_ldpc_decoder_1_mask);
        bdmf_session_print(session, "int_ldpc_decoder_0_mask = %u = 0x%x\n", ldpc_int_mask.int_ldpc_decoder_0_mask, ldpc_int_mask.int_ldpc_decoder_0_mask);
        bdmf_session_print(session, "int_cwb_buffer_ovrn_3_mask = %u = 0x%x\n", ldpc_int_mask.int_cwb_buffer_ovrn_3_mask, ldpc_int_mask.int_cwb_buffer_ovrn_3_mask);
        bdmf_session_print(session, "int_cwb_buffer_ovrn_2_mask = %u = 0x%x\n", ldpc_int_mask.int_cwb_buffer_ovrn_2_mask, ldpc_int_mask.int_cwb_buffer_ovrn_2_mask);
        bdmf_session_print(session, "int_cwb_buffer_ovrn_1_mask = %u = 0x%x\n", ldpc_int_mask.int_cwb_buffer_ovrn_1_mask, ldpc_int_mask.int_cwb_buffer_ovrn_1_mask);
        bdmf_session_print(session, "int_cwb_buffer_ovrn_0_mask = %u = 0x%x\n", ldpc_int_mask.int_cwb_buffer_ovrn_0_mask, ldpc_int_mask.int_cwb_buffer_ovrn_0_mask);
        break;
    }
    case BDMF_ldpc_cwb_ctrl_0:
    {
        bdmf_boolean cfg_swap_ldpc_word_out_0;
        bdmf_boolean cfg_swap_ldpc_word_in_0;
        bdmf_boolean cfg_fec_bypass_0;
        uint8_t cfg_num_fec_fails_0;
        err = ag_drv_ldpc_ldpc_cwb_ctrl_0_get(&cfg_swap_ldpc_word_out_0, &cfg_swap_ldpc_word_in_0, &cfg_fec_bypass_0, &cfg_num_fec_fails_0);
        bdmf_session_print(session, "cfg_swap_ldpc_word_out_0 = %u = 0x%x\n", cfg_swap_ldpc_word_out_0, cfg_swap_ldpc_word_out_0);
        bdmf_session_print(session, "cfg_swap_ldpc_word_in_0 = %u = 0x%x\n", cfg_swap_ldpc_word_in_0, cfg_swap_ldpc_word_in_0);
        bdmf_session_print(session, "cfg_fec_bypass_0 = %u = 0x%x\n", cfg_fec_bypass_0, cfg_fec_bypass_0);
        bdmf_session_print(session, "cfg_num_fec_fails_0 = %u = 0x%x\n", cfg_num_fec_fails_0, cfg_num_fec_fails_0);
        break;
    }
    case BDMF_ldpc_cwb_ctrl_1:
    {
        bdmf_boolean cfg_swap_ldpc_word_out_1;
        bdmf_boolean cfg_swap_ldpc_word_in_1;
        bdmf_boolean cfg_fec_bypass_1;
        uint8_t cfg_num_fec_fails_1;
        err = ag_drv_ldpc_ldpc_cwb_ctrl_1_get(&cfg_swap_ldpc_word_out_1, &cfg_swap_ldpc_word_in_1, &cfg_fec_bypass_1, &cfg_num_fec_fails_1);
        bdmf_session_print(session, "cfg_swap_ldpc_word_out_1 = %u = 0x%x\n", cfg_swap_ldpc_word_out_1, cfg_swap_ldpc_word_out_1);
        bdmf_session_print(session, "cfg_swap_ldpc_word_in_1 = %u = 0x%x\n", cfg_swap_ldpc_word_in_1, cfg_swap_ldpc_word_in_1);
        bdmf_session_print(session, "cfg_fec_bypass_1 = %u = 0x%x\n", cfg_fec_bypass_1, cfg_fec_bypass_1);
        bdmf_session_print(session, "cfg_num_fec_fails_1 = %u = 0x%x\n", cfg_num_fec_fails_1, cfg_num_fec_fails_1);
        break;
    }
    case BDMF_ldpc_cwb_ctrl_2:
    {
        bdmf_boolean cfg_swap_ldpc_word_out_2;
        bdmf_boolean cfg_swap_ldpc_word_in_2;
        bdmf_boolean cfg_fec_bypass_2;
        uint8_t cfg_num_fec_fails_2;
        err = ag_drv_ldpc_ldpc_cwb_ctrl_2_get(&cfg_swap_ldpc_word_out_2, &cfg_swap_ldpc_word_in_2, &cfg_fec_bypass_2, &cfg_num_fec_fails_2);
        bdmf_session_print(session, "cfg_swap_ldpc_word_out_2 = %u = 0x%x\n", cfg_swap_ldpc_word_out_2, cfg_swap_ldpc_word_out_2);
        bdmf_session_print(session, "cfg_swap_ldpc_word_in_2 = %u = 0x%x\n", cfg_swap_ldpc_word_in_2, cfg_swap_ldpc_word_in_2);
        bdmf_session_print(session, "cfg_fec_bypass_2 = %u = 0x%x\n", cfg_fec_bypass_2, cfg_fec_bypass_2);
        bdmf_session_print(session, "cfg_num_fec_fails_2 = %u = 0x%x\n", cfg_num_fec_fails_2, cfg_num_fec_fails_2);
        break;
    }
    case BDMF_ldpc_cwb_ctrl_3:
    {
        bdmf_boolean cfg_swap_ldpc_word_out_3;
        bdmf_boolean cfg_swap_ldpc_word_in_3;
        bdmf_boolean cfg_fec_bypass_3;
        uint8_t cfg_num_fec_fails_3;
        err = ag_drv_ldpc_ldpc_cwb_ctrl_3_get(&cfg_swap_ldpc_word_out_3, &cfg_swap_ldpc_word_in_3, &cfg_fec_bypass_3, &cfg_num_fec_fails_3);
        bdmf_session_print(session, "cfg_swap_ldpc_word_out_3 = %u = 0x%x\n", cfg_swap_ldpc_word_out_3, cfg_swap_ldpc_word_out_3);
        bdmf_session_print(session, "cfg_swap_ldpc_word_in_3 = %u = 0x%x\n", cfg_swap_ldpc_word_in_3, cfg_swap_ldpc_word_in_3);
        bdmf_session_print(session, "cfg_fec_bypass_3 = %u = 0x%x\n", cfg_fec_bypass_3, cfg_fec_bypass_3);
        bdmf_session_print(session, "cfg_num_fec_fails_3 = %u = 0x%x\n", cfg_num_fec_fails_3, cfg_num_fec_fails_3);
        break;
    }
    case BDMF_ldpc_cwb_fill_thresh_0:
    {
        ldpc_ldpc_cwb_fill_thresh_0 ldpc_cwb_fill_thresh_0;
        err = ag_drv_ldpc_ldpc_cwb_fill_thresh_0_get(&ldpc_cwb_fill_thresh_0);
        bdmf_session_print(session, "cfg_cwb_fill_thresh_hi_0 = %u = 0x%x\n", ldpc_cwb_fill_thresh_0.cfg_cwb_fill_thresh_hi_0, ldpc_cwb_fill_thresh_0.cfg_cwb_fill_thresh_hi_0);
        bdmf_session_print(session, "cfg_cwb_fill_thresh_lo_0 = %u = 0x%x\n", ldpc_cwb_fill_thresh_0.cfg_cwb_fill_thresh_lo_0, ldpc_cwb_fill_thresh_0.cfg_cwb_fill_thresh_lo_0);
        bdmf_session_print(session, "cfg_ldpc_iter_cnt_hi_0 = %u = 0x%x\n", ldpc_cwb_fill_thresh_0.cfg_ldpc_iter_cnt_hi_0, ldpc_cwb_fill_thresh_0.cfg_ldpc_iter_cnt_hi_0);
        bdmf_session_print(session, "cfg_ldpc_iter_cnt_lo_0 = %u = 0x%x\n", ldpc_cwb_fill_thresh_0.cfg_ldpc_iter_cnt_lo_0, ldpc_cwb_fill_thresh_0.cfg_ldpc_iter_cnt_lo_0);
        bdmf_session_print(session, "cfg_cwb_ldpc_iter_en_0 = %u = 0x%x\n", ldpc_cwb_fill_thresh_0.cfg_cwb_ldpc_iter_en_0, ldpc_cwb_fill_thresh_0.cfg_cwb_ldpc_iter_en_0);
        break;
    }
    case BDMF_ldpc_cwb_fill_thresh_1:
    {
        ldpc_ldpc_cwb_fill_thresh_1 ldpc_cwb_fill_thresh_1;
        err = ag_drv_ldpc_ldpc_cwb_fill_thresh_1_get(&ldpc_cwb_fill_thresh_1);
        bdmf_session_print(session, "cfg_cwb_fill_thresh_hi_1 = %u = 0x%x\n", ldpc_cwb_fill_thresh_1.cfg_cwb_fill_thresh_hi_1, ldpc_cwb_fill_thresh_1.cfg_cwb_fill_thresh_hi_1);
        bdmf_session_print(session, "cfg_cwb_fill_thresh_lo_1 = %u = 0x%x\n", ldpc_cwb_fill_thresh_1.cfg_cwb_fill_thresh_lo_1, ldpc_cwb_fill_thresh_1.cfg_cwb_fill_thresh_lo_1);
        bdmf_session_print(session, "cfg_ldpc_iter_cnt_hi_1 = %u = 0x%x\n", ldpc_cwb_fill_thresh_1.cfg_ldpc_iter_cnt_hi_1, ldpc_cwb_fill_thresh_1.cfg_ldpc_iter_cnt_hi_1);
        bdmf_session_print(session, "cfg_ldpc_iter_cnt_lo_1 = %u = 0x%x\n", ldpc_cwb_fill_thresh_1.cfg_ldpc_iter_cnt_lo_1, ldpc_cwb_fill_thresh_1.cfg_ldpc_iter_cnt_lo_1);
        bdmf_session_print(session, "cfg_cwb_ldpc_iter_en_1 = %u = 0x%x\n", ldpc_cwb_fill_thresh_1.cfg_cwb_ldpc_iter_en_1, ldpc_cwb_fill_thresh_1.cfg_cwb_ldpc_iter_en_1);
        break;
    }
    case BDMF_ldpc_cwb_fill_thresh_2:
    {
        ldpc_ldpc_cwb_fill_thresh_2 ldpc_cwb_fill_thresh_2;
        err = ag_drv_ldpc_ldpc_cwb_fill_thresh_2_get(&ldpc_cwb_fill_thresh_2);
        bdmf_session_print(session, "cfg_cwb_fill_thresh_hi_2 = %u = 0x%x\n", ldpc_cwb_fill_thresh_2.cfg_cwb_fill_thresh_hi_2, ldpc_cwb_fill_thresh_2.cfg_cwb_fill_thresh_hi_2);
        bdmf_session_print(session, "cfg_cwb_fill_thresh_lo_2 = %u = 0x%x\n", ldpc_cwb_fill_thresh_2.cfg_cwb_fill_thresh_lo_2, ldpc_cwb_fill_thresh_2.cfg_cwb_fill_thresh_lo_2);
        bdmf_session_print(session, "cfg_ldpc_iter_cnt_hi_2 = %u = 0x%x\n", ldpc_cwb_fill_thresh_2.cfg_ldpc_iter_cnt_hi_2, ldpc_cwb_fill_thresh_2.cfg_ldpc_iter_cnt_hi_2);
        bdmf_session_print(session, "cfg_ldpc_iter_cnt_lo_2 = %u = 0x%x\n", ldpc_cwb_fill_thresh_2.cfg_ldpc_iter_cnt_lo_2, ldpc_cwb_fill_thresh_2.cfg_ldpc_iter_cnt_lo_2);
        bdmf_session_print(session, "cfg_cwb_ldpc_iter_en_2 = %u = 0x%x\n", ldpc_cwb_fill_thresh_2.cfg_cwb_ldpc_iter_en_2, ldpc_cwb_fill_thresh_2.cfg_cwb_ldpc_iter_en_2);
        break;
    }
    case BDMF_ldpc_cwb_fill_thresh_3:
    {
        ldpc_ldpc_cwb_fill_thresh_3 ldpc_cwb_fill_thresh_3;
        err = ag_drv_ldpc_ldpc_cwb_fill_thresh_3_get(&ldpc_cwb_fill_thresh_3);
        bdmf_session_print(session, "cfg_cwb_fill_thresh_hi_3 = %u = 0x%x\n", ldpc_cwb_fill_thresh_3.cfg_cwb_fill_thresh_hi_3, ldpc_cwb_fill_thresh_3.cfg_cwb_fill_thresh_hi_3);
        bdmf_session_print(session, "cfg_cwb_fill_thresh_lo_3 = %u = 0x%x\n", ldpc_cwb_fill_thresh_3.cfg_cwb_fill_thresh_lo_3, ldpc_cwb_fill_thresh_3.cfg_cwb_fill_thresh_lo_3);
        bdmf_session_print(session, "cfg_ldpc_iter_cnt_hi_3 = %u = 0x%x\n", ldpc_cwb_fill_thresh_3.cfg_ldpc_iter_cnt_hi_3, ldpc_cwb_fill_thresh_3.cfg_ldpc_iter_cnt_hi_3);
        bdmf_session_print(session, "cfg_ldpc_iter_cnt_lo_3 = %u = 0x%x\n", ldpc_cwb_fill_thresh_3.cfg_ldpc_iter_cnt_lo_3, ldpc_cwb_fill_thresh_3.cfg_ldpc_iter_cnt_lo_3);
        bdmf_session_print(session, "cfg_cwb_ldpc_iter_en_3 = %u = 0x%x\n", ldpc_cwb_fill_thresh_3.cfg_cwb_ldpc_iter_en_3, ldpc_cwb_fill_thresh_3.cfg_cwb_ldpc_iter_en_3);
        break;
    }
    case BDMF_ldpc_arb_config:
    {
        uint8_t cfg_cwb_arb_mode_1;
        uint8_t cfg_cwb_arb_mode_0;
        err = ag_drv_ldpc_ldpc_arb_config_get(&cfg_cwb_arb_mode_1, &cfg_cwb_arb_mode_0);
        bdmf_session_print(session, "cfg_cwb_arb_mode_1 = %u = 0x%x\n", cfg_cwb_arb_mode_1, cfg_cwb_arb_mode_1);
        bdmf_session_print(session, "cfg_cwb_arb_mode_0 = %u = 0x%x\n", cfg_cwb_arb_mode_0, cfg_cwb_arb_mode_0);
        break;
    }
    case BDMF_ldpc_dec_ctrl_0:
    {
        ldpc_ldpc_dec_ctrl_0 ldpc_dec_ctrl_0;
        err = ag_drv_ldpc_ldpc_dec_ctrl_0_get(&ldpc_dec_ctrl_0);
        bdmf_session_print(session, "cfg_ldpc_dec_softdata_en_0 = %u = 0x%x\n", ldpc_dec_ctrl_0.cfg_ldpc_dec_softdata_en_0, ldpc_dec_ctrl_0.cfg_ldpc_dec_softdata_en_0);
        bdmf_session_print(session, "cfg_wan_onu_mode_0 = %u = 0x%x\n", ldpc_dec_ctrl_0.cfg_wan_onu_mode_0, ldpc_dec_ctrl_0.cfg_wan_onu_mode_0);
        bdmf_session_print(session, "cfg_hsp_high_margin_mode_en_0 = %u = 0x%x\n", ldpc_dec_ctrl_0.cfg_hsp_high_margin_mode_en_0, ldpc_dec_ctrl_0.cfg_hsp_high_margin_mode_en_0);
        bdmf_session_print(session, "cfg_itu_hsp_puncturing_mode_0 = %u = 0x%x\n", ldpc_dec_ctrl_0.cfg_itu_hsp_puncturing_mode_0, ldpc_dec_ctrl_0.cfg_itu_hsp_puncturing_mode_0);
        bdmf_session_print(session, "cfg_itu_hsp_mode_0 = %u = 0x%x\n", ldpc_dec_ctrl_0.cfg_itu_hsp_mode_0, ldpc_dec_ctrl_0.cfg_itu_hsp_mode_0);
        bdmf_session_print(session, "cfg_ldpc_fwd_init_hd_if_cw_max_iter_0 = %u = 0x%x\n", ldpc_dec_ctrl_0.cfg_ldpc_fwd_init_hd_if_cw_max_iter_0, ldpc_dec_ctrl_0.cfg_ldpc_fwd_init_hd_if_cw_max_iter_0);
        bdmf_session_print(session, "cfg_xxv_ldpc_dec_internal_endian_swap_0 = %u = 0x%x\n", ldpc_dec_ctrl_0.cfg_xxv_ldpc_dec_internal_endian_swap_0, ldpc_dec_ctrl_0.cfg_xxv_ldpc_dec_internal_endian_swap_0);
        bdmf_session_print(session, "cfg_xxv_ldpc_dec_layer_7_start_swap_0 = %u = 0x%x\n", ldpc_dec_ctrl_0.cfg_xxv_ldpc_dec_layer_7_start_swap_0, ldpc_dec_ctrl_0.cfg_xxv_ldpc_dec_layer_7_start_swap_0);
        bdmf_session_print(session, "cfg_xxv_ldpc_dec_max_iter_fail_0 = %u = 0x%x\n", ldpc_dec_ctrl_0.cfg_xxv_ldpc_dec_max_iter_fail_0, ldpc_dec_ctrl_0.cfg_xxv_ldpc_dec_max_iter_fail_0);
        bdmf_session_print(session, "cfg_xxv_ldpc_enc_bypass_full_itlvr_0 = %u = 0x%x\n", ldpc_dec_ctrl_0.cfg_xxv_ldpc_enc_bypass_full_itlvr_0, ldpc_dec_ctrl_0.cfg_xxv_ldpc_enc_bypass_full_itlvr_0);
        bdmf_session_print(session, "cfg_xxv_ldpc_enc_bypass_user_ditlvr_0 = %u = 0x%x\n", ldpc_dec_ctrl_0.cfg_xxv_ldpc_enc_bypass_user_ditlvr_0, ldpc_dec_ctrl_0.cfg_xxv_ldpc_enc_bypass_user_ditlvr_0);
        bdmf_session_print(session, "cfg_xxv_ldpc_dec_bypass_itlvr_0 = %u = 0x%x\n", ldpc_dec_ctrl_0.cfg_xxv_ldpc_dec_bypass_itlvr_0, ldpc_dec_ctrl_0.cfg_xxv_ldpc_dec_bypass_itlvr_0);
        bdmf_session_print(session, "cfg_xxv_ldpc_dec_bypass_ditlvr_0 = %u = 0x%x\n", ldpc_dec_ctrl_0.cfg_xxv_ldpc_dec_bypass_ditlvr_0, ldpc_dec_ctrl_0.cfg_xxv_ldpc_dec_bypass_ditlvr_0);
        break;
    }
    case BDMF_ldpc_dec_scale_0:
    {
        uint8_t cfg_xxv_ldpc_dec_scale_0;
        err = ag_drv_ldpc_ldpc_dec_scale_0_get(&cfg_xxv_ldpc_dec_scale_0);
        bdmf_session_print(session, "cfg_xxv_ldpc_dec_scale_0 = %u = 0x%x\n", cfg_xxv_ldpc_dec_scale_0, cfg_xxv_ldpc_dec_scale_0);
        break;
    }
    case BDMF_ldpc_dec_llr_max_0:
    {
        uint8_t cfg_xxv_ldpc_dec_llr_max_0;
        err = ag_drv_ldpc_ldpc_dec_llr_max_0_get(&cfg_xxv_ldpc_dec_llr_max_0);
        bdmf_session_print(session, "cfg_xxv_ldpc_dec_llr_max_0 = %u = 0x%x\n", cfg_xxv_ldpc_dec_llr_max_0, cfg_xxv_ldpc_dec_llr_max_0);
        break;
    }
    case BDMF_ldpc_dec_llr_scale_0:
    {
        uint8_t cfg_xxv_ldpc_dec_llr_offset_pos_0;
        uint8_t cfg_xxv_ldpc_dec_llr_max_offset_0;
        uint8_t cfg_xxv_ldpc_dec_llr_scale_0;
        err = ag_drv_ldpc_ldpc_dec_llr_scale_0_get(&cfg_xxv_ldpc_dec_llr_offset_pos_0, &cfg_xxv_ldpc_dec_llr_max_offset_0, &cfg_xxv_ldpc_dec_llr_scale_0);
        bdmf_session_print(session, "cfg_xxv_ldpc_dec_llr_offset_pos_0 = %u = 0x%x\n", cfg_xxv_ldpc_dec_llr_offset_pos_0, cfg_xxv_ldpc_dec_llr_offset_pos_0);
        bdmf_session_print(session, "cfg_xxv_ldpc_dec_llr_max_offset_0 = %u = 0x%x\n", cfg_xxv_ldpc_dec_llr_max_offset_0, cfg_xxv_ldpc_dec_llr_max_offset_0);
        bdmf_session_print(session, "cfg_xxv_ldpc_dec_llr_scale_0 = %u = 0x%x\n", cfg_xxv_ldpc_dec_llr_scale_0, cfg_xxv_ldpc_dec_llr_scale_0);
        break;
    }
    case BDMF_ldpc_dec_per_onu_iter_profiles_0:
    {
        ldpc_ldpc_dec_per_onu_iter_profiles_0 ldpc_dec_per_onu_iter_profiles_0;
        err = ag_drv_ldpc_ldpc_dec_per_onu_iter_profiles_0_get(&ldpc_dec_per_onu_iter_profiles_0);
        bdmf_session_print(session, "cfg_xxv_ldpc_dec_max_iter_fail_prof_3_0 = %u = 0x%x\n", ldpc_dec_per_onu_iter_profiles_0.cfg_xxv_ldpc_dec_max_iter_fail_prof_3_0, ldpc_dec_per_onu_iter_profiles_0.cfg_xxv_ldpc_dec_max_iter_fail_prof_3_0);
        bdmf_session_print(session, "cfg_xxv_ldpc_dec_max_iter_fail_prof_2_0 = %u = 0x%x\n", ldpc_dec_per_onu_iter_profiles_0.cfg_xxv_ldpc_dec_max_iter_fail_prof_2_0, ldpc_dec_per_onu_iter_profiles_0.cfg_xxv_ldpc_dec_max_iter_fail_prof_2_0);
        bdmf_session_print(session, "cfg_xxv_ldpc_dec_max_iter_fail_prof_1_0 = %u = 0x%x\n", ldpc_dec_per_onu_iter_profiles_0.cfg_xxv_ldpc_dec_max_iter_fail_prof_1_0, ldpc_dec_per_onu_iter_profiles_0.cfg_xxv_ldpc_dec_max_iter_fail_prof_1_0);
        bdmf_session_print(session, "cfg_xxv_ldpc_dec_max_iter_fail_prof_0_0 = %u = 0x%x\n", ldpc_dec_per_onu_iter_profiles_0.cfg_xxv_ldpc_dec_max_iter_fail_prof_0_0, ldpc_dec_per_onu_iter_profiles_0.cfg_xxv_ldpc_dec_max_iter_fail_prof_0_0);
        bdmf_session_print(session, "cfg_xxv_ldpc_dec_max_iter_fail_prof_en_0 = %u = 0x%x\n", ldpc_dec_per_onu_iter_profiles_0.cfg_xxv_ldpc_dec_max_iter_fail_prof_en_0, ldpc_dec_per_onu_iter_profiles_0.cfg_xxv_ldpc_dec_max_iter_fail_prof_en_0);
        break;
    }
    case BDMF_ldpc_dec_early_fail_det_0:
    {
        uint16_t cfg_ldpc_early_cw_fail_par_cnt_thresh_0;
        uint8_t cfg_ldpc_early_cw_fail_det_iter_0;
        bdmf_boolean cfg_ldpc_early_cw_fail_det_en_0;
        err = ag_drv_ldpc_ldpc_dec_early_fail_det_0_get(&cfg_ldpc_early_cw_fail_par_cnt_thresh_0, &cfg_ldpc_early_cw_fail_det_iter_0, &cfg_ldpc_early_cw_fail_det_en_0);
        bdmf_session_print(session, "cfg_ldpc_early_cw_fail_par_cnt_thresh_0 = %u = 0x%x\n", cfg_ldpc_early_cw_fail_par_cnt_thresh_0, cfg_ldpc_early_cw_fail_par_cnt_thresh_0);
        bdmf_session_print(session, "cfg_ldpc_early_cw_fail_det_iter_0 = %u = 0x%x\n", cfg_ldpc_early_cw_fail_det_iter_0, cfg_ldpc_early_cw_fail_det_iter_0);
        bdmf_session_print(session, "cfg_ldpc_early_cw_fail_det_en_0 = %u = 0x%x\n", cfg_ldpc_early_cw_fail_det_en_0, cfg_ldpc_early_cw_fail_det_en_0);
        break;
    }
    case BDMF_ldpc_dec_dyn_scaling_0:
    {
        bdmf_boolean cfg_ldpc_dynamic_c2v_scaling_en_0;
        err = ag_drv_ldpc_ldpc_dec_dyn_scaling_0_get(&cfg_ldpc_dynamic_c2v_scaling_en_0);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scaling_en_0 = %u = 0x%x\n", cfg_ldpc_dynamic_c2v_scaling_en_0, cfg_ldpc_dynamic_c2v_scaling_en_0);
        break;
    }
    case BDMF_ldpc_dec_dyn_scale_thresh_0_0:
    {
        ldpc_ldpc_dec_dyn_scale_thresh_0_0 ldpc_dec_dyn_scale_thresh_0_0;
        err = ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_0_0_get(&ldpc_dec_dyn_scale_thresh_0_0);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_7_0 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_7_0, ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_7_0);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_6_0 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_6_0, ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_6_0);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_5_0 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_5_0, ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_5_0);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_4_0 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_4_0, ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_4_0);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_3_0 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_3_0, ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_3_0);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_2_0 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_2_0, ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_2_0);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_1_0 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_1_0, ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_1_0);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_0_0 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_0_0, ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_0_0);
        break;
    }
    case BDMF_ldpc_dec_dyn_scale_thresh_1_0:
    {
        ldpc_ldpc_dec_dyn_scale_thresh_1_0 ldpc_dec_dyn_scale_thresh_1_0;
        err = ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_1_0_get(&ldpc_dec_dyn_scale_thresh_1_0);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_15_0 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_15_0, ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_15_0);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_14_0 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_14_0, ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_14_0);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_13_0 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_13_0, ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_13_0);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_12_0 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_12_0, ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_12_0);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_11_0 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_11_0, ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_11_0);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_10_0 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_10_0, ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_10_0);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_9_0 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_9_0, ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_9_0);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_8_0 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_8_0, ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_8_0);
        break;
    }
    case BDMF_ldpc_dec_load_det_0:
    {
        bdmf_boolean cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_0;
        uint8_t ldpc_dec_rt_status_avg_iter_cnt_0;
        err = ag_drv_ldpc_ldpc_dec_load_det_0_get(&cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_0, &ldpc_dec_rt_status_avg_iter_cnt_0);
        bdmf_session_print(session, "cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_0 = %u = 0x%x\n", cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_0, cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_0);
        bdmf_session_print(session, "ldpc_dec_rt_status_avg_iter_cnt_0 = %u = 0x%x\n", ldpc_dec_rt_status_avg_iter_cnt_0, ldpc_dec_rt_status_avg_iter_cnt_0);
        break;
    }
    case BDMF_ldpc_dec_stat_cw_cnt_0:
    {
        uint32_t xxv_ldpc_dec_stat_cw_cnt_0;
        err = ag_drv_ldpc_ldpc_dec_stat_cw_cnt_0_get(&xxv_ldpc_dec_stat_cw_cnt_0);
        bdmf_session_print(session, "xxv_ldpc_dec_stat_cw_cnt_0 = %u = 0x%x\n", xxv_ldpc_dec_stat_cw_cnt_0, xxv_ldpc_dec_stat_cw_cnt_0);
        break;
    }
    case BDMF_ldpc_dec_stat_cw_fail_cnt_0:
    {
        uint32_t xxv_ldpc_dec_stat_cw_fail_cnt_0;
        err = ag_drv_ldpc_ldpc_dec_stat_cw_fail_cnt_0_get(&xxv_ldpc_dec_stat_cw_fail_cnt_0);
        bdmf_session_print(session, "xxv_ldpc_dec_stat_cw_fail_cnt_0 = %u = 0x%x\n", xxv_ldpc_dec_stat_cw_fail_cnt_0, xxv_ldpc_dec_stat_cw_fail_cnt_0);
        break;
    }
    case BDMF_ldpc_dec_stat_biterr_01_cnt_0:
    {
        uint32_t xxv_ldpc_dec_stat_biterr_01_cnt_0;
        err = ag_drv_ldpc_ldpc_dec_stat_biterr_01_cnt_0_get(&xxv_ldpc_dec_stat_biterr_01_cnt_0);
        bdmf_session_print(session, "xxv_ldpc_dec_stat_biterr_01_cnt_0 = %u = 0x%x\n", xxv_ldpc_dec_stat_biterr_01_cnt_0, xxv_ldpc_dec_stat_biterr_01_cnt_0);
        break;
    }
    case BDMF_ldpc_dec_stat_biterr_10_cnt_0:
    {
        uint32_t xxv_ldpc_dec_stat_biterr_10_cnt_0;
        err = ag_drv_ldpc_ldpc_dec_stat_biterr_10_cnt_0_get(&xxv_ldpc_dec_stat_biterr_10_cnt_0);
        bdmf_session_print(session, "xxv_ldpc_dec_stat_biterr_10_cnt_0 = %u = 0x%x\n", xxv_ldpc_dec_stat_biterr_10_cnt_0, xxv_ldpc_dec_stat_biterr_10_cnt_0);
        break;
    }
    case BDMF_ldpc_enc_itu_onu_tx_latency_cfg:
    {
        uint16_t cfg_ldpc_enc_itu_onu_tx_latency_threshold;
        err = ag_drv_ldpc_ldpc_enc_itu_onu_tx_latency_cfg_get(&cfg_ldpc_enc_itu_onu_tx_latency_threshold);
        bdmf_session_print(session, "cfg_ldpc_enc_itu_onu_tx_latency_threshold = %u = 0x%x\n", cfg_ldpc_enc_itu_onu_tx_latency_threshold, cfg_ldpc_enc_itu_onu_tx_latency_threshold);
        break;
    }
    case BDMF_ldpc_dec_ctrl_1:
    {
        ldpc_ldpc_dec_ctrl_1 ldpc_dec_ctrl_1;
        err = ag_drv_ldpc_ldpc_dec_ctrl_1_get(&ldpc_dec_ctrl_1);
        bdmf_session_print(session, "cfg_itu_hsp_puncturing_mode_1 = %u = 0x%x\n", ldpc_dec_ctrl_1.cfg_itu_hsp_puncturing_mode_1, ldpc_dec_ctrl_1.cfg_itu_hsp_puncturing_mode_1);
        bdmf_session_print(session, "cfg_itu_hsp_mode_1 = %u = 0x%x\n", ldpc_dec_ctrl_1.cfg_itu_hsp_mode_1, ldpc_dec_ctrl_1.cfg_itu_hsp_mode_1);
        bdmf_session_print(session, "cfg_ldpc_fwd_init_hd_if_cw_max_iter_1 = %u = 0x%x\n", ldpc_dec_ctrl_1.cfg_ldpc_fwd_init_hd_if_cw_max_iter_1, ldpc_dec_ctrl_1.cfg_ldpc_fwd_init_hd_if_cw_max_iter_1);
        bdmf_session_print(session, "cfg_xxv_ldpc_dec_internal_endian_swap_1 = %u = 0x%x\n", ldpc_dec_ctrl_1.cfg_xxv_ldpc_dec_internal_endian_swap_1, ldpc_dec_ctrl_1.cfg_xxv_ldpc_dec_internal_endian_swap_1);
        bdmf_session_print(session, "cfg_xxv_ldpc_dec_layer_7_start_swap_1 = %u = 0x%x\n", ldpc_dec_ctrl_1.cfg_xxv_ldpc_dec_layer_7_start_swap_1, ldpc_dec_ctrl_1.cfg_xxv_ldpc_dec_layer_7_start_swap_1);
        bdmf_session_print(session, "cfg_xxv_ldpc_dec_max_iter_fail_1 = %u = 0x%x\n", ldpc_dec_ctrl_1.cfg_xxv_ldpc_dec_max_iter_fail_1, ldpc_dec_ctrl_1.cfg_xxv_ldpc_dec_max_iter_fail_1);
        bdmf_session_print(session, "cfg_xxv_ldpc_enc_bypass_full_itlvr_1 = %u = 0x%x\n", ldpc_dec_ctrl_1.cfg_xxv_ldpc_enc_bypass_full_itlvr_1, ldpc_dec_ctrl_1.cfg_xxv_ldpc_enc_bypass_full_itlvr_1);
        bdmf_session_print(session, "cfg_xxv_ldpc_enc_bypass_user_ditlvr_1 = %u = 0x%x\n", ldpc_dec_ctrl_1.cfg_xxv_ldpc_enc_bypass_user_ditlvr_1, ldpc_dec_ctrl_1.cfg_xxv_ldpc_enc_bypass_user_ditlvr_1);
        bdmf_session_print(session, "cfg_xxv_ldpc_dec_bypass_itlvr_1 = %u = 0x%x\n", ldpc_dec_ctrl_1.cfg_xxv_ldpc_dec_bypass_itlvr_1, ldpc_dec_ctrl_1.cfg_xxv_ldpc_dec_bypass_itlvr_1);
        bdmf_session_print(session, "cfg_xxv_ldpc_dec_bypass_ditlvr_1 = %u = 0x%x\n", ldpc_dec_ctrl_1.cfg_xxv_ldpc_dec_bypass_ditlvr_1, ldpc_dec_ctrl_1.cfg_xxv_ldpc_dec_bypass_ditlvr_1);
        break;
    }
    case BDMF_ldpc_dec_scale_1:
    {
        uint8_t cfg_xxv_ldpc_dec_scale_1;
        err = ag_drv_ldpc_ldpc_dec_scale_1_get(&cfg_xxv_ldpc_dec_scale_1);
        bdmf_session_print(session, "cfg_xxv_ldpc_dec_scale_1 = %u = 0x%x\n", cfg_xxv_ldpc_dec_scale_1, cfg_xxv_ldpc_dec_scale_1);
        break;
    }
    case BDMF_ldpc_dec_llr_max_1:
    {
        uint8_t cfg_xxv_ldpc_dec_llr_max_1;
        err = ag_drv_ldpc_ldpc_dec_llr_max_1_get(&cfg_xxv_ldpc_dec_llr_max_1);
        bdmf_session_print(session, "cfg_xxv_ldpc_dec_llr_max_1 = %u = 0x%x\n", cfg_xxv_ldpc_dec_llr_max_1, cfg_xxv_ldpc_dec_llr_max_1);
        break;
    }
    case BDMF_ldpc_dec_llr_scale_1:
    {
        uint8_t cfg_xxv_ldpc_dec_llr_offset_pos_1;
        uint8_t cfg_xxv_ldpc_dec_llr_max_offset_1;
        uint8_t cfg_xxv_ldpc_dec_llr_scale_1;
        err = ag_drv_ldpc_ldpc_dec_llr_scale_1_get(&cfg_xxv_ldpc_dec_llr_offset_pos_1, &cfg_xxv_ldpc_dec_llr_max_offset_1, &cfg_xxv_ldpc_dec_llr_scale_1);
        bdmf_session_print(session, "cfg_xxv_ldpc_dec_llr_offset_pos_1 = %u = 0x%x\n", cfg_xxv_ldpc_dec_llr_offset_pos_1, cfg_xxv_ldpc_dec_llr_offset_pos_1);
        bdmf_session_print(session, "cfg_xxv_ldpc_dec_llr_max_offset_1 = %u = 0x%x\n", cfg_xxv_ldpc_dec_llr_max_offset_1, cfg_xxv_ldpc_dec_llr_max_offset_1);
        bdmf_session_print(session, "cfg_xxv_ldpc_dec_llr_scale_1 = %u = 0x%x\n", cfg_xxv_ldpc_dec_llr_scale_1, cfg_xxv_ldpc_dec_llr_scale_1);
        break;
    }
    case BDMF_ldpc_dec_per_onu_iter_profiles_1:
    {
        ldpc_ldpc_dec_per_onu_iter_profiles_1 ldpc_dec_per_onu_iter_profiles_1;
        err = ag_drv_ldpc_ldpc_dec_per_onu_iter_profiles_1_get(&ldpc_dec_per_onu_iter_profiles_1);
        bdmf_session_print(session, "cfg_xxv_ldpc_dec_max_iter_fail_prof_3_1 = %u = 0x%x\n", ldpc_dec_per_onu_iter_profiles_1.cfg_xxv_ldpc_dec_max_iter_fail_prof_3_1, ldpc_dec_per_onu_iter_profiles_1.cfg_xxv_ldpc_dec_max_iter_fail_prof_3_1);
        bdmf_session_print(session, "cfg_xxv_ldpc_dec_max_iter_fail_prof_2_1 = %u = 0x%x\n", ldpc_dec_per_onu_iter_profiles_1.cfg_xxv_ldpc_dec_max_iter_fail_prof_2_1, ldpc_dec_per_onu_iter_profiles_1.cfg_xxv_ldpc_dec_max_iter_fail_prof_2_1);
        bdmf_session_print(session, "cfg_xxv_ldpc_dec_max_iter_fail_prof_1_1 = %u = 0x%x\n", ldpc_dec_per_onu_iter_profiles_1.cfg_xxv_ldpc_dec_max_iter_fail_prof_1_1, ldpc_dec_per_onu_iter_profiles_1.cfg_xxv_ldpc_dec_max_iter_fail_prof_1_1);
        bdmf_session_print(session, "cfg_xxv_ldpc_dec_max_iter_fail_prof_0_1 = %u = 0x%x\n", ldpc_dec_per_onu_iter_profiles_1.cfg_xxv_ldpc_dec_max_iter_fail_prof_0_1, ldpc_dec_per_onu_iter_profiles_1.cfg_xxv_ldpc_dec_max_iter_fail_prof_0_1);
        bdmf_session_print(session, "cfg_xxv_ldpc_dec_max_iter_fail_prof_en_1 = %u = 0x%x\n", ldpc_dec_per_onu_iter_profiles_1.cfg_xxv_ldpc_dec_max_iter_fail_prof_en_1, ldpc_dec_per_onu_iter_profiles_1.cfg_xxv_ldpc_dec_max_iter_fail_prof_en_1);
        break;
    }
    case BDMF_ldpc_dec_early_fail_det_1:
    {
        uint16_t cfg_ldpc_early_cw_fail_par_cnt_thresh_1;
        uint8_t cfg_ldpc_early_cw_fail_det_iter_1;
        bdmf_boolean cfg_ldpc_early_cw_fail_det_en_1;
        err = ag_drv_ldpc_ldpc_dec_early_fail_det_1_get(&cfg_ldpc_early_cw_fail_par_cnt_thresh_1, &cfg_ldpc_early_cw_fail_det_iter_1, &cfg_ldpc_early_cw_fail_det_en_1);
        bdmf_session_print(session, "cfg_ldpc_early_cw_fail_par_cnt_thresh_1 = %u = 0x%x\n", cfg_ldpc_early_cw_fail_par_cnt_thresh_1, cfg_ldpc_early_cw_fail_par_cnt_thresh_1);
        bdmf_session_print(session, "cfg_ldpc_early_cw_fail_det_iter_1 = %u = 0x%x\n", cfg_ldpc_early_cw_fail_det_iter_1, cfg_ldpc_early_cw_fail_det_iter_1);
        bdmf_session_print(session, "cfg_ldpc_early_cw_fail_det_en_1 = %u = 0x%x\n", cfg_ldpc_early_cw_fail_det_en_1, cfg_ldpc_early_cw_fail_det_en_1);
        break;
    }
    case BDMF_ldpc_dec_dyn_scaling_1:
    {
        bdmf_boolean cfg_ldpc_dynamic_c2v_scaling_en_1;
        err = ag_drv_ldpc_ldpc_dec_dyn_scaling_1_get(&cfg_ldpc_dynamic_c2v_scaling_en_1);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scaling_en_1 = %u = 0x%x\n", cfg_ldpc_dynamic_c2v_scaling_en_1, cfg_ldpc_dynamic_c2v_scaling_en_1);
        break;
    }
    case BDMF_ldpc_dec_dyn_scale_thresh_0_1:
    {
        ldpc_ldpc_dec_dyn_scale_thresh_0_1 ldpc_dec_dyn_scale_thresh_0_1;
        err = ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_0_1_get(&ldpc_dec_dyn_scale_thresh_0_1);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_7_1 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_7_1, ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_7_1);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_6_1 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_6_1, ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_6_1);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_5_1 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_5_1, ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_5_1);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_4_1 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_4_1, ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_4_1);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_3_1 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_3_1, ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_3_1);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_2_1 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_2_1, ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_2_1);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_1_1 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_1_1, ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_1_1);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_0_1 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_0_1, ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_0_1);
        break;
    }
    case BDMF_ldpc_dec_dyn_scale_thresh_1_1:
    {
        ldpc_ldpc_dec_dyn_scale_thresh_1_1 ldpc_dec_dyn_scale_thresh_1_1;
        err = ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_1_1_get(&ldpc_dec_dyn_scale_thresh_1_1);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_15_1 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_15_1, ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_15_1);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_14_1 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_14_1, ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_14_1);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_13_1 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_13_1, ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_13_1);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_12_1 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_12_1, ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_12_1);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_11_1 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_11_1, ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_11_1);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_10_1 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_10_1, ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_10_1);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_9_1 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_9_1, ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_9_1);
        bdmf_session_print(session, "cfg_ldpc_dynamic_c2v_scale_thresh_8_1 = %u = 0x%x\n", ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_8_1, ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_8_1);
        break;
    }
    case BDMF_ldpc_dec_load_det_1:
    {
        bdmf_boolean cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_1;
        uint8_t ldpc_dec_rt_status_avg_iter_cnt_1;
        err = ag_drv_ldpc_ldpc_dec_load_det_1_get(&cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_1, &ldpc_dec_rt_status_avg_iter_cnt_1);
        bdmf_session_print(session, "cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_1 = %u = 0x%x\n", cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_1, cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_1);
        bdmf_session_print(session, "ldpc_dec_rt_status_avg_iter_cnt_1 = %u = 0x%x\n", ldpc_dec_rt_status_avg_iter_cnt_1, ldpc_dec_rt_status_avg_iter_cnt_1);
        break;
    }
    case BDMF_ldpc_dec_stat_cw_cnt_1:
    {
        uint32_t xxv_ldpc_dec_stat_cw_cnt_1;
        err = ag_drv_ldpc_ldpc_dec_stat_cw_cnt_1_get(&xxv_ldpc_dec_stat_cw_cnt_1);
        bdmf_session_print(session, "xxv_ldpc_dec_stat_cw_cnt_1 = %u = 0x%x\n", xxv_ldpc_dec_stat_cw_cnt_1, xxv_ldpc_dec_stat_cw_cnt_1);
        break;
    }
    case BDMF_ldpc_dec_stat_cw_fail_cnt_1:
    {
        uint32_t xxv_ldpc_dec_stat_cw_fail_cnt_1;
        err = ag_drv_ldpc_ldpc_dec_stat_cw_fail_cnt_1_get(&xxv_ldpc_dec_stat_cw_fail_cnt_1);
        bdmf_session_print(session, "xxv_ldpc_dec_stat_cw_fail_cnt_1 = %u = 0x%x\n", xxv_ldpc_dec_stat_cw_fail_cnt_1, xxv_ldpc_dec_stat_cw_fail_cnt_1);
        break;
    }
    case BDMF_ldpc_dec_stat_biterr_01_cnt_1:
    {
        uint32_t xxv_ldpc_dec_stat_biterr_01_cnt_1;
        err = ag_drv_ldpc_ldpc_dec_stat_biterr_01_cnt_1_get(&xxv_ldpc_dec_stat_biterr_01_cnt_1);
        bdmf_session_print(session, "xxv_ldpc_dec_stat_biterr_01_cnt_1 = %u = 0x%x\n", xxv_ldpc_dec_stat_biterr_01_cnt_1, xxv_ldpc_dec_stat_biterr_01_cnt_1);
        break;
    }
    case BDMF_ldpc_dec_stat_biterr_10_cnt_1:
    {
        uint32_t xxv_ldpc_dec_stat_biterr_10_cnt_1;
        err = ag_drv_ldpc_ldpc_dec_stat_biterr_10_cnt_1_get(&xxv_ldpc_dec_stat_biterr_10_cnt_1);
        bdmf_session_print(session, "xxv_ldpc_dec_stat_biterr_10_cnt_1 = %u = 0x%x\n", xxv_ldpc_dec_stat_biterr_10_cnt_1, xxv_ldpc_dec_stat_biterr_10_cnt_1);
        break;
    }
    case BDMF_ldpc_dec_per_onu_iter_profile_map_0:
    {
        uint32_t cfg_ldpc_dec_per_onu_profile_map_0;
        err = ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_0_get(&cfg_ldpc_dec_per_onu_profile_map_0);
        bdmf_session_print(session, "cfg_ldpc_dec_per_onu_profile_map_0 = %u = 0x%x\n", cfg_ldpc_dec_per_onu_profile_map_0, cfg_ldpc_dec_per_onu_profile_map_0);
        break;
    }
    case BDMF_ldpc_dec_per_onu_iter_profile_map_1:
    {
        uint32_t cfg_ldpc_dec_per_onu_profile_map_1;
        err = ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_1_get(&cfg_ldpc_dec_per_onu_profile_map_1);
        bdmf_session_print(session, "cfg_ldpc_dec_per_onu_profile_map_1 = %u = 0x%x\n", cfg_ldpc_dec_per_onu_profile_map_1, cfg_ldpc_dec_per_onu_profile_map_1);
        break;
    }
    case BDMF_ldpc_dec_per_onu_iter_profile_map_2:
    {
        uint32_t cfg_ldpc_dec_per_onu_profile_map_2;
        err = ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_2_get(&cfg_ldpc_dec_per_onu_profile_map_2);
        bdmf_session_print(session, "cfg_ldpc_dec_per_onu_profile_map_2 = %u = 0x%x\n", cfg_ldpc_dec_per_onu_profile_map_2, cfg_ldpc_dec_per_onu_profile_map_2);
        break;
    }
    case BDMF_ldpc_dec_per_onu_iter_profile_map_3:
    {
        uint32_t cfg_ldpc_dec_per_onu_profile_map_3;
        err = ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_3_get(&cfg_ldpc_dec_per_onu_profile_map_3);
        bdmf_session_print(session, "cfg_ldpc_dec_per_onu_profile_map_3 = %u = 0x%x\n", cfg_ldpc_dec_per_onu_profile_map_3, cfg_ldpc_dec_per_onu_profile_map_3);
        break;
    }
    case BDMF_ldpc_dec_per_onu_iter_profile_map_4:
    {
        uint32_t cfg_ldpc_dec_per_onu_profile_map_4;
        err = ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_4_get(&cfg_ldpc_dec_per_onu_profile_map_4);
        bdmf_session_print(session, "cfg_ldpc_dec_per_onu_profile_map_4 = %u = 0x%x\n", cfg_ldpc_dec_per_onu_profile_map_4, cfg_ldpc_dec_per_onu_profile_map_4);
        break;
    }
    case BDMF_ldpc_dec_per_onu_iter_profile_map_5:
    {
        uint32_t cfg_ldpc_dec_per_onu_profile_map_5;
        err = ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_5_get(&cfg_ldpc_dec_per_onu_profile_map_5);
        bdmf_session_print(session, "cfg_ldpc_dec_per_onu_profile_map_5 = %u = 0x%x\n", cfg_ldpc_dec_per_onu_profile_map_5, cfg_ldpc_dec_per_onu_profile_map_5);
        break;
    }
    case BDMF_ldpc_dec_per_onu_iter_profile_map_6:
    {
        uint32_t cfg_ldpc_dec_per_onu_profile_map_6;
        err = ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_6_get(&cfg_ldpc_dec_per_onu_profile_map_6);
        bdmf_session_print(session, "cfg_ldpc_dec_per_onu_profile_map_6 = %u = 0x%x\n", cfg_ldpc_dec_per_onu_profile_map_6, cfg_ldpc_dec_per_onu_profile_map_6);
        break;
    }
    case BDMF_ldpc_dec_per_onu_iter_profile_map_7:
    {
        uint32_t cfg_ldpc_dec_per_onu_profile_map_7;
        err = ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_7_get(&cfg_ldpc_dec_per_onu_profile_map_7);
        bdmf_session_print(session, "cfg_ldpc_dec_per_onu_profile_map_7 = %u = 0x%x\n", cfg_ldpc_dec_per_onu_profile_map_7, cfg_ldpc_dec_per_onu_profile_map_7);
        break;
    }
    case BDMF_ldpc_dp_command:
    {
        ldpc_ldpc_dp_command ldpc_dp_command;
        err = ag_drv_ldpc_ldpc_dp_command_get(&ldpc_dp_command);
        bdmf_session_print(session, "dp_busy = %u = 0x%x\n", ldpc_dp_command.dp_busy, ldpc_dp_command.dp_busy);
        bdmf_session_print(session, "dp_error = %u = 0x%x\n", ldpc_dp_command.dp_error, ldpc_dp_command.dp_error);
        bdmf_session_print(session, "dp_ramsel = %u = 0x%x\n", ldpc_dp_command.dp_ramsel, ldpc_dp_command.dp_ramsel);
        bdmf_session_print(session, "dp_command = %u = 0x%x\n", ldpc_dp_command.dp_command, ldpc_dp_command.dp_command);
        bdmf_session_print(session, "dp_address = %u = 0x%x\n", ldpc_dp_command.dp_address, ldpc_dp_command.dp_address);
        break;
    }
    case BDMF_ldpc_dp_data0:
    {
        uint32_t dp_data0;
        err = ag_drv_ldpc_ldpc_dp_data0_get(&dp_data0);
        bdmf_session_print(session, "dp_data0 = %u = 0x%x\n", dp_data0, dp_data0);
        break;
    }
    case BDMF_ldpc_dp_data1:
    {
        uint32_t dp_data1;
        err = ag_drv_ldpc_ldpc_dp_data1_get(&dp_data1);
        bdmf_session_print(session, "dp_data1 = %u = 0x%x\n", dp_data1, dp_data1);
        break;
    }
    case BDMF_ldpc_dp_data2:
    {
        uint32_t dp_data2;
        err = ag_drv_ldpc_ldpc_dp_data2_get(&dp_data2);
        bdmf_session_print(session, "dp_data2 = %u = 0x%x\n", dp_data2, dp_data2);
        break;
    }
    case BDMF_ldpc_dp_data3:
    {
        uint32_t dp_data3;
        err = ag_drv_ldpc_ldpc_dp_data3_get(&dp_data3);
        bdmf_session_print(session, "dp_data3 = %u = 0x%x\n", dp_data3, dp_data3);
        break;
    }
    case BDMF_ldpc_dp_data4:
    {
        uint32_t dp_data4;
        err = ag_drv_ldpc_ldpc_dp_data4_get(&dp_data4);
        bdmf_session_print(session, "dp_data4 = %u = 0x%x\n", dp_data4, dp_data4);
        break;
    }
    case BDMF_ldpc_dp_data5:
    {
        uint32_t dp_data5;
        err = ag_drv_ldpc_ldpc_dp_data5_get(&dp_data5);
        bdmf_session_print(session, "dp_data5 = %u = 0x%x\n", dp_data5, dp_data5);
        break;
    }
    case BDMF_ldpc_dp_data6:
    {
        uint32_t dp_data6;
        err = ag_drv_ldpc_ldpc_dp_data6_get(&dp_data6);
        bdmf_session_print(session, "dp_data6 = %u = 0x%x\n", dp_data6, dp_data6);
        break;
    }
    case BDMF_ldpc_dp_data7:
    {
        uint32_t dp_data7;
        err = ag_drv_ldpc_ldpc_dp_data7_get(&dp_data7);
        bdmf_session_print(session, "dp_data7 = %u = 0x%x\n", dp_data7, dp_data7);
        break;
    }
    case BDMF_ldpc_dec_self_test_config_0:
    {
        ldpc_ldpc_dec_self_test_config_0 ldpc_dec_self_test_config_0;
        err = ag_drv_ldpc_ldpc_dec_self_test_config_0_get(&ldpc_dec_self_test_config_0);
        bdmf_session_print(session, "cfg_ldpc_aeth_prbs_mode_header_sync_tol_0 = %u = 0x%x\n", ldpc_dec_self_test_config_0.cfg_ldpc_aeth_prbs_mode_header_sync_tol_0, ldpc_dec_self_test_config_0.cfg_ldpc_aeth_prbs_mode_header_sync_tol_0);
        bdmf_session_print(session, "cfg_ldpc_aeth_prbs_bd_ham_dist_0 = %u = 0x%x\n", ldpc_dec_self_test_config_0.cfg_ldpc_aeth_prbs_bd_ham_dist_0, ldpc_dec_self_test_config_0.cfg_ldpc_aeth_prbs_bd_ham_dist_0);
        bdmf_session_print(session, "cfg_ldpc_dec_prbs_lock_cnt_tol_0 = %u = 0x%x\n", ldpc_dec_self_test_config_0.cfg_ldpc_dec_prbs_lock_cnt_tol_0, ldpc_dec_self_test_config_0.cfg_ldpc_dec_prbs_lock_cnt_tol_0);
        bdmf_session_print(session, "cfg_ldpc_selftest_prbs_seed_ld_0 = %u = 0x%x\n", ldpc_dec_self_test_config_0.cfg_ldpc_selftest_prbs_seed_ld_0, ldpc_dec_self_test_config_0.cfg_ldpc_selftest_prbs_seed_ld_0);
        bdmf_session_print(session, "cfg_ldpc_selftest_prbs_sel_0 = %u = 0x%x\n", ldpc_dec_self_test_config_0.cfg_ldpc_selftest_prbs_sel_0, ldpc_dec_self_test_config_0.cfg_ldpc_selftest_prbs_sel_0);
        bdmf_session_print(session, "cfg_ldpc_aeth_prbs_mode_en_0 = %u = 0x%x\n", ldpc_dec_self_test_config_0.cfg_ldpc_aeth_prbs_mode_en_0, ldpc_dec_self_test_config_0.cfg_ldpc_aeth_prbs_mode_en_0);
        bdmf_session_print(session, "cfg_ldpc_selftest_en_0 = %u = 0x%x\n", ldpc_dec_self_test_config_0.cfg_ldpc_selftest_en_0, ldpc_dec_self_test_config_0.cfg_ldpc_selftest_en_0);
        break;
    }
    case BDMF_ldpc_dec_self_test_prbs_seed_0_0:
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_0_0;
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_0_get(&cfg_ldpc_selftest_prbs_seed_0_0);
        bdmf_session_print(session, "cfg_ldpc_selftest_prbs_seed_0_0 = %u = 0x%x\n", cfg_ldpc_selftest_prbs_seed_0_0, cfg_ldpc_selftest_prbs_seed_0_0);
        break;
    }
    case BDMF_ldpc_dec_self_test_prbs_seed_0_1:
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_0_1;
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_1_get(&cfg_ldpc_selftest_prbs_seed_0_1);
        bdmf_session_print(session, "cfg_ldpc_selftest_prbs_seed_0_1 = %u = 0x%x\n", cfg_ldpc_selftest_prbs_seed_0_1, cfg_ldpc_selftest_prbs_seed_0_1);
        break;
    }
    case BDMF_ldpc_dec_self_test_prbs_seed_0_2:
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_0_2;
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_2_get(&cfg_ldpc_selftest_prbs_seed_0_2);
        bdmf_session_print(session, "cfg_ldpc_selftest_prbs_seed_0_2 = %u = 0x%x\n", cfg_ldpc_selftest_prbs_seed_0_2, cfg_ldpc_selftest_prbs_seed_0_2);
        break;
    }
    case BDMF_ldpc_dec_self_test_prbs_seed_0_3:
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_0_3;
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_3_get(&cfg_ldpc_selftest_prbs_seed_0_3);
        bdmf_session_print(session, "cfg_ldpc_selftest_prbs_seed_0_3 = %u = 0x%x\n", cfg_ldpc_selftest_prbs_seed_0_3, cfg_ldpc_selftest_prbs_seed_0_3);
        break;
    }
    case BDMF_ldpc_dec_self_test_prbs_seed_0_4:
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_0_4;
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_4_get(&cfg_ldpc_selftest_prbs_seed_0_4);
        bdmf_session_print(session, "cfg_ldpc_selftest_prbs_seed_0_4 = %u = 0x%x\n", cfg_ldpc_selftest_prbs_seed_0_4, cfg_ldpc_selftest_prbs_seed_0_4);
        break;
    }
    case BDMF_ldpc_dec_self_test_prbs_seed_0_5:
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_0_5;
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_5_get(&cfg_ldpc_selftest_prbs_seed_0_5);
        bdmf_session_print(session, "cfg_ldpc_selftest_prbs_seed_0_5 = %u = 0x%x\n", cfg_ldpc_selftest_prbs_seed_0_5, cfg_ldpc_selftest_prbs_seed_0_5);
        break;
    }
    case BDMF_ldpc_dec_self_test_prbs_seed_0_6:
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_0_6;
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_6_get(&cfg_ldpc_selftest_prbs_seed_0_6);
        bdmf_session_print(session, "cfg_ldpc_selftest_prbs_seed_0_6 = %u = 0x%x\n", cfg_ldpc_selftest_prbs_seed_0_6, cfg_ldpc_selftest_prbs_seed_0_6);
        break;
    }
    case BDMF_ldpc_dec_self_test_prbs_seed_0_7:
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_0_7;
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_7_get(&cfg_ldpc_selftest_prbs_seed_0_7);
        bdmf_session_print(session, "cfg_ldpc_selftest_prbs_seed_0_7 = %u = 0x%x\n", cfg_ldpc_selftest_prbs_seed_0_7, cfg_ldpc_selftest_prbs_seed_0_7);
        break;
    }
    case BDMF_ldpc_dec_self_test_error_rate_0:
    {
        uint32_t cfg_ldpc_selftest_enc_error_rate_0;
        err = ag_drv_ldpc_ldpc_dec_self_test_error_rate_0_get(&cfg_ldpc_selftest_enc_error_rate_0);
        bdmf_session_print(session, "cfg_ldpc_selftest_enc_error_rate_0 = %u = 0x%x\n", cfg_ldpc_selftest_enc_error_rate_0, cfg_ldpc_selftest_enc_error_rate_0);
        break;
    }
    case BDMF_ldpc_dec_self_test_error_mask_0_0:
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_0_0;
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_0_get(&cfg_ldpc_selftest_enc_error_mask_0_0);
        bdmf_session_print(session, "cfg_ldpc_selftest_enc_error_mask_0_0 = %u = 0x%x\n", cfg_ldpc_selftest_enc_error_mask_0_0, cfg_ldpc_selftest_enc_error_mask_0_0);
        break;
    }
    case BDMF_ldpc_dec_self_test_error_mask_0_1:
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_0_1;
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_1_get(&cfg_ldpc_selftest_enc_error_mask_0_1);
        bdmf_session_print(session, "cfg_ldpc_selftest_enc_error_mask_0_1 = %u = 0x%x\n", cfg_ldpc_selftest_enc_error_mask_0_1, cfg_ldpc_selftest_enc_error_mask_0_1);
        break;
    }
    case BDMF_ldpc_dec_self_test_error_mask_0_2:
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_0_2;
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_2_get(&cfg_ldpc_selftest_enc_error_mask_0_2);
        bdmf_session_print(session, "cfg_ldpc_selftest_enc_error_mask_0_2 = %u = 0x%x\n", cfg_ldpc_selftest_enc_error_mask_0_2, cfg_ldpc_selftest_enc_error_mask_0_2);
        break;
    }
    case BDMF_ldpc_dec_self_test_error_mask_0_3:
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_0_3;
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_3_get(&cfg_ldpc_selftest_enc_error_mask_0_3);
        bdmf_session_print(session, "cfg_ldpc_selftest_enc_error_mask_0_3 = %u = 0x%x\n", cfg_ldpc_selftest_enc_error_mask_0_3, cfg_ldpc_selftest_enc_error_mask_0_3);
        break;
    }
    case BDMF_ldpc_dec_self_test_error_mask_0_4:
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_0_4;
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_4_get(&cfg_ldpc_selftest_enc_error_mask_0_4);
        bdmf_session_print(session, "cfg_ldpc_selftest_enc_error_mask_0_4 = %u = 0x%x\n", cfg_ldpc_selftest_enc_error_mask_0_4, cfg_ldpc_selftest_enc_error_mask_0_4);
        break;
    }
    case BDMF_ldpc_dec_self_test_error_mask_0_5:
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_0_5;
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_5_get(&cfg_ldpc_selftest_enc_error_mask_0_5);
        bdmf_session_print(session, "cfg_ldpc_selftest_enc_error_mask_0_5 = %u = 0x%x\n", cfg_ldpc_selftest_enc_error_mask_0_5, cfg_ldpc_selftest_enc_error_mask_0_5);
        break;
    }
    case BDMF_ldpc_dec_self_test_error_mask_0_6:
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_0_6;
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_6_get(&cfg_ldpc_selftest_enc_error_mask_0_6);
        bdmf_session_print(session, "cfg_ldpc_selftest_enc_error_mask_0_6 = %u = 0x%x\n", cfg_ldpc_selftest_enc_error_mask_0_6, cfg_ldpc_selftest_enc_error_mask_0_6);
        break;
    }
    case BDMF_ldpc_dec_self_test_error_mask_0_7:
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_0_7;
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_7_get(&cfg_ldpc_selftest_enc_error_mask_0_7);
        bdmf_session_print(session, "cfg_ldpc_selftest_enc_error_mask_0_7 = %u = 0x%x\n", cfg_ldpc_selftest_enc_error_mask_0_7, cfg_ldpc_selftest_enc_error_mask_0_7);
        break;
    }
    case BDMF_ldpc_dec_self_test_prbs_chk_status_0:
    {
        bdmf_boolean ldpc_dec_prbs_chk_lock_0;
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_chk_status_0_get(&ldpc_dec_prbs_chk_lock_0);
        bdmf_session_print(session, "ldpc_dec_prbs_chk_lock_0 = %u = 0x%x\n", ldpc_dec_prbs_chk_lock_0, ldpc_dec_prbs_chk_lock_0);
        break;
    }
    case BDMF_ldpc_dec_self_test_prbs_chk_prbs_errors_0:
    {
        uint32_t ldpc_dec_prbs_chk_error_cnt_0;
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_chk_prbs_errors_0_get(&ldpc_dec_prbs_chk_error_cnt_0);
        bdmf_session_print(session, "ldpc_dec_prbs_chk_error_cnt_0 = %u = 0x%x\n", ldpc_dec_prbs_chk_error_cnt_0, ldpc_dec_prbs_chk_error_cnt_0);
        break;
    }
    case BDMF_ldpc_dec_self_test_config_1:
    {
        ldpc_ldpc_dec_self_test_config_1 ldpc_dec_self_test_config_1;
        err = ag_drv_ldpc_ldpc_dec_self_test_config_1_get(&ldpc_dec_self_test_config_1);
        bdmf_session_print(session, "cfg_ldpc_aeth_prbs_mode_header_sync_tol_1 = %u = 0x%x\n", ldpc_dec_self_test_config_1.cfg_ldpc_aeth_prbs_mode_header_sync_tol_1, ldpc_dec_self_test_config_1.cfg_ldpc_aeth_prbs_mode_header_sync_tol_1);
        bdmf_session_print(session, "cfg_ldpc_aeth_prbs_bd_ham_dist_1 = %u = 0x%x\n", ldpc_dec_self_test_config_1.cfg_ldpc_aeth_prbs_bd_ham_dist_1, ldpc_dec_self_test_config_1.cfg_ldpc_aeth_prbs_bd_ham_dist_1);
        bdmf_session_print(session, "cfg_ldpc_dec_prbs_lock_cnt_tol_1 = %u = 0x%x\n", ldpc_dec_self_test_config_1.cfg_ldpc_dec_prbs_lock_cnt_tol_1, ldpc_dec_self_test_config_1.cfg_ldpc_dec_prbs_lock_cnt_tol_1);
        bdmf_session_print(session, "cfg_ldpc_selftest_prbs_seed_ld_1 = %u = 0x%x\n", ldpc_dec_self_test_config_1.cfg_ldpc_selftest_prbs_seed_ld_1, ldpc_dec_self_test_config_1.cfg_ldpc_selftest_prbs_seed_ld_1);
        bdmf_session_print(session, "cfg_ldpc_selftest_prbs_sel_1 = %u = 0x%x\n", ldpc_dec_self_test_config_1.cfg_ldpc_selftest_prbs_sel_1, ldpc_dec_self_test_config_1.cfg_ldpc_selftest_prbs_sel_1);
        bdmf_session_print(session, "cfg_ldpc_aeth_prbs_mode_en_1 = %u = 0x%x\n", ldpc_dec_self_test_config_1.cfg_ldpc_aeth_prbs_mode_en_1, ldpc_dec_self_test_config_1.cfg_ldpc_aeth_prbs_mode_en_1);
        bdmf_session_print(session, "cfg_ldpc_selftest_en_1 = %u = 0x%x\n", ldpc_dec_self_test_config_1.cfg_ldpc_selftest_en_1, ldpc_dec_self_test_config_1.cfg_ldpc_selftest_en_1);
        break;
    }
    case BDMF_ldpc_dec_self_test_prbs_seed_1_0:
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_1_0;
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_0_get(&cfg_ldpc_selftest_prbs_seed_1_0);
        bdmf_session_print(session, "cfg_ldpc_selftest_prbs_seed_1_0 = %u = 0x%x\n", cfg_ldpc_selftest_prbs_seed_1_0, cfg_ldpc_selftest_prbs_seed_1_0);
        break;
    }
    case BDMF_ldpc_dec_self_test_prbs_seed_1_1:
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_1_1;
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_1_get(&cfg_ldpc_selftest_prbs_seed_1_1);
        bdmf_session_print(session, "cfg_ldpc_selftest_prbs_seed_1_1 = %u = 0x%x\n", cfg_ldpc_selftest_prbs_seed_1_1, cfg_ldpc_selftest_prbs_seed_1_1);
        break;
    }
    case BDMF_ldpc_dec_self_test_prbs_seed_1_2:
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_1_2;
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_2_get(&cfg_ldpc_selftest_prbs_seed_1_2);
        bdmf_session_print(session, "cfg_ldpc_selftest_prbs_seed_1_2 = %u = 0x%x\n", cfg_ldpc_selftest_prbs_seed_1_2, cfg_ldpc_selftest_prbs_seed_1_2);
        break;
    }
    case BDMF_ldpc_dec_self_test_prbs_seed_1_3:
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_1_3;
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_3_get(&cfg_ldpc_selftest_prbs_seed_1_3);
        bdmf_session_print(session, "cfg_ldpc_selftest_prbs_seed_1_3 = %u = 0x%x\n", cfg_ldpc_selftest_prbs_seed_1_3, cfg_ldpc_selftest_prbs_seed_1_3);
        break;
    }
    case BDMF_ldpc_dec_self_test_prbs_seed_1_4:
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_1_4;
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_4_get(&cfg_ldpc_selftest_prbs_seed_1_4);
        bdmf_session_print(session, "cfg_ldpc_selftest_prbs_seed_1_4 = %u = 0x%x\n", cfg_ldpc_selftest_prbs_seed_1_4, cfg_ldpc_selftest_prbs_seed_1_4);
        break;
    }
    case BDMF_ldpc_dec_self_test_prbs_seed_1_5:
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_1_5;
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_5_get(&cfg_ldpc_selftest_prbs_seed_1_5);
        bdmf_session_print(session, "cfg_ldpc_selftest_prbs_seed_1_5 = %u = 0x%x\n", cfg_ldpc_selftest_prbs_seed_1_5, cfg_ldpc_selftest_prbs_seed_1_5);
        break;
    }
    case BDMF_ldpc_dec_self_test_prbs_seed_1_6:
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_1_6;
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_6_get(&cfg_ldpc_selftest_prbs_seed_1_6);
        bdmf_session_print(session, "cfg_ldpc_selftest_prbs_seed_1_6 = %u = 0x%x\n", cfg_ldpc_selftest_prbs_seed_1_6, cfg_ldpc_selftest_prbs_seed_1_6);
        break;
    }
    case BDMF_ldpc_dec_self_test_prbs_seed_1_7:
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_1_7;
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_7_get(&cfg_ldpc_selftest_prbs_seed_1_7);
        bdmf_session_print(session, "cfg_ldpc_selftest_prbs_seed_1_7 = %u = 0x%x\n", cfg_ldpc_selftest_prbs_seed_1_7, cfg_ldpc_selftest_prbs_seed_1_7);
        break;
    }
    case BDMF_ldpc_dec_self_test_error_rate_1:
    {
        uint32_t cfg_ldpc_selftest_enc_error_rate_1;
        err = ag_drv_ldpc_ldpc_dec_self_test_error_rate_1_get(&cfg_ldpc_selftest_enc_error_rate_1);
        bdmf_session_print(session, "cfg_ldpc_selftest_enc_error_rate_1 = %u = 0x%x\n", cfg_ldpc_selftest_enc_error_rate_1, cfg_ldpc_selftest_enc_error_rate_1);
        break;
    }
    case BDMF_ldpc_dec_self_test_error_mask_1_0:
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_1_0;
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_0_get(&cfg_ldpc_selftest_enc_error_mask_1_0);
        bdmf_session_print(session, "cfg_ldpc_selftest_enc_error_mask_1_0 = %u = 0x%x\n", cfg_ldpc_selftest_enc_error_mask_1_0, cfg_ldpc_selftest_enc_error_mask_1_0);
        break;
    }
    case BDMF_ldpc_dec_self_test_error_mask_1_1:
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_1_1;
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_1_get(&cfg_ldpc_selftest_enc_error_mask_1_1);
        bdmf_session_print(session, "cfg_ldpc_selftest_enc_error_mask_1_1 = %u = 0x%x\n", cfg_ldpc_selftest_enc_error_mask_1_1, cfg_ldpc_selftest_enc_error_mask_1_1);
        break;
    }
    case BDMF_ldpc_dec_self_test_error_mask_1_2:
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_1_2;
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_2_get(&cfg_ldpc_selftest_enc_error_mask_1_2);
        bdmf_session_print(session, "cfg_ldpc_selftest_enc_error_mask_1_2 = %u = 0x%x\n", cfg_ldpc_selftest_enc_error_mask_1_2, cfg_ldpc_selftest_enc_error_mask_1_2);
        break;
    }
    case BDMF_ldpc_dec_self_test_error_mask_1_3:
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_1_3;
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_3_get(&cfg_ldpc_selftest_enc_error_mask_1_3);
        bdmf_session_print(session, "cfg_ldpc_selftest_enc_error_mask_1_3 = %u = 0x%x\n", cfg_ldpc_selftest_enc_error_mask_1_3, cfg_ldpc_selftest_enc_error_mask_1_3);
        break;
    }
    case BDMF_ldpc_dec_self_test_error_mask_1_4:
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_1_4;
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_4_get(&cfg_ldpc_selftest_enc_error_mask_1_4);
        bdmf_session_print(session, "cfg_ldpc_selftest_enc_error_mask_1_4 = %u = 0x%x\n", cfg_ldpc_selftest_enc_error_mask_1_4, cfg_ldpc_selftest_enc_error_mask_1_4);
        break;
    }
    case BDMF_ldpc_dec_self_test_error_mask_1_5:
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_1_5;
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_5_get(&cfg_ldpc_selftest_enc_error_mask_1_5);
        bdmf_session_print(session, "cfg_ldpc_selftest_enc_error_mask_1_5 = %u = 0x%x\n", cfg_ldpc_selftest_enc_error_mask_1_5, cfg_ldpc_selftest_enc_error_mask_1_5);
        break;
    }
    case BDMF_ldpc_dec_self_test_error_mask_1_6:
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_1_6;
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_6_get(&cfg_ldpc_selftest_enc_error_mask_1_6);
        bdmf_session_print(session, "cfg_ldpc_selftest_enc_error_mask_1_6 = %u = 0x%x\n", cfg_ldpc_selftest_enc_error_mask_1_6, cfg_ldpc_selftest_enc_error_mask_1_6);
        break;
    }
    case BDMF_ldpc_dec_self_test_error_mask_1_7:
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_1_7;
        err = ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_7_get(&cfg_ldpc_selftest_enc_error_mask_1_7);
        bdmf_session_print(session, "cfg_ldpc_selftest_enc_error_mask_1_7 = %u = 0x%x\n", cfg_ldpc_selftest_enc_error_mask_1_7, cfg_ldpc_selftest_enc_error_mask_1_7);
        break;
    }
    case BDMF_ldpc_dec_self_test_prbs_chk_status_1:
    {
        bdmf_boolean ldpc_dec_prbs_chk_lock_1;
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_chk_status_1_get(&ldpc_dec_prbs_chk_lock_1);
        bdmf_session_print(session, "ldpc_dec_prbs_chk_lock_1 = %u = 0x%x\n", ldpc_dec_prbs_chk_lock_1, ldpc_dec_prbs_chk_lock_1);
        break;
    }
    case BDMF_ldpc_dec_self_test_prbs_chk_prbs_errors_1:
    {
        uint32_t ldpc_dec_prbs_chk_error_cnt_1;
        err = ag_drv_ldpc_ldpc_dec_self_test_prbs_chk_prbs_errors_1_get(&ldpc_dec_prbs_chk_error_cnt_1);
        bdmf_session_print(session, "ldpc_dec_prbs_chk_error_cnt_1 = %u = 0x%x\n", ldpc_dec_prbs_chk_error_cnt_1, ldpc_dec_prbs_chk_error_cnt_1);
        break;
    }
    case BDMF_ldpc_bpcm_zone_active:
    {
        uint8_t ldpc_zone_reset_state;
        uint8_t ldpc_zone_clock_state;
        err = ag_drv_ldpc_ldpc_bpcm_zone_active_get(&ldpc_zone_reset_state, &ldpc_zone_clock_state);
        bdmf_session_print(session, "ldpc_zone_reset_state = %u = 0x%x\n", ldpc_zone_reset_state, ldpc_zone_reset_state);
        bdmf_session_print(session, "ldpc_zone_clock_state = %u = 0x%x\n", ldpc_zone_clock_state, ldpc_zone_clock_state);
        break;
    }
    case BDMF_ldpc_aeth_prbs_self_test_ham_pat_0:
    {
        uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_0;
        err = ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_0_get(&cfg_ldpc_aeth_prbs_bd_ham_pat_0);
        bdmf_session_print(session, "cfg_ldpc_aeth_prbs_bd_ham_pat_0 = %u = 0x%x\n", cfg_ldpc_aeth_prbs_bd_ham_pat_0, cfg_ldpc_aeth_prbs_bd_ham_pat_0);
        break;
    }
    case BDMF_ldpc_aeth_prbs_self_test_ham_pat_1:
    {
        uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_1;
        err = ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_1_get(&cfg_ldpc_aeth_prbs_bd_ham_pat_1);
        bdmf_session_print(session, "cfg_ldpc_aeth_prbs_bd_ham_pat_1 = %u = 0x%x\n", cfg_ldpc_aeth_prbs_bd_ham_pat_1, cfg_ldpc_aeth_prbs_bd_ham_pat_1);
        break;
    }
    case BDMF_ldpc_aeth_prbs_self_test_ham_pat_2:
    {
        uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_2;
        err = ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_2_get(&cfg_ldpc_aeth_prbs_bd_ham_pat_2);
        bdmf_session_print(session, "cfg_ldpc_aeth_prbs_bd_ham_pat_2 = %u = 0x%x\n", cfg_ldpc_aeth_prbs_bd_ham_pat_2, cfg_ldpc_aeth_prbs_bd_ham_pat_2);
        break;
    }
    case BDMF_ldpc_aeth_prbs_self_test_ham_pat_3:
    {
        uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_3;
        err = ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_3_get(&cfg_ldpc_aeth_prbs_bd_ham_pat_3);
        bdmf_session_print(session, "cfg_ldpc_aeth_prbs_bd_ham_pat_3 = %u = 0x%x\n", cfg_ldpc_aeth_prbs_bd_ham_pat_3, cfg_ldpc_aeth_prbs_bd_ham_pat_3);
        break;
    }
    case BDMF_ldpc_aeth_prbs_self_test_ham_pat_4:
    {
        uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_4;
        err = ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_4_get(&cfg_ldpc_aeth_prbs_bd_ham_pat_4);
        bdmf_session_print(session, "cfg_ldpc_aeth_prbs_bd_ham_pat_4 = %u = 0x%x\n", cfg_ldpc_aeth_prbs_bd_ham_pat_4, cfg_ldpc_aeth_prbs_bd_ham_pat_4);
        break;
    }
    case BDMF_ldpc_aeth_prbs_self_test_ham_pat_5:
    {
        uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_5;
        err = ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_5_get(&cfg_ldpc_aeth_prbs_bd_ham_pat_5);
        bdmf_session_print(session, "cfg_ldpc_aeth_prbs_bd_ham_pat_5 = %u = 0x%x\n", cfg_ldpc_aeth_prbs_bd_ham_pat_5, cfg_ldpc_aeth_prbs_bd_ham_pat_5);
        break;
    }
    case BDMF_ldpc_aeth_prbs_self_test_ham_pat_6:
    {
        uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_6;
        err = ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_6_get(&cfg_ldpc_aeth_prbs_bd_ham_pat_6);
        bdmf_session_print(session, "cfg_ldpc_aeth_prbs_bd_ham_pat_6 = %u = 0x%x\n", cfg_ldpc_aeth_prbs_bd_ham_pat_6, cfg_ldpc_aeth_prbs_bd_ham_pat_6);
        break;
    }
    case BDMF_ldpc_aeth_prbs_self_test_gen_rate:
    {
        uint16_t cfg_ldpc_enc_prbs_gen_rate;
        err = ag_drv_ldpc_ldpc_aeth_prbs_self_test_gen_rate_get(&cfg_ldpc_enc_prbs_gen_rate);
        bdmf_session_print(session, "cfg_ldpc_enc_prbs_gen_rate = %u = 0x%x\n", cfg_ldpc_enc_prbs_gen_rate, cfg_ldpc_enc_prbs_gen_rate);
        break;
    }
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

static int bcm_ldpc_cli_test(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_test_method m = parm[0].value.unumber;
    bdmf_error_t err = BDMF_ERR_OK;

    {
        ldpc_ldpc_soft_reset ldpc_soft_reset = {.ldpc_stats_rst_n=gtmv(m, 1), .wanh_ldpc_enc_rst_n=gtmv(m, 1), .wanh_ldpc_dec_rst_n=gtmv(m, 1), .wanx_ldpc_enc_rst_n=gtmv(m, 1), .wanx_ldpc_dec_rst_n=gtmv(m, 1), .itu_ldpc_enc_rst_n=gtmv(m, 1), .itu_ldpc_dec_rst_n=gtmv(m, 1), .ieee_ldpc_enc_rst_n=gtmv(m, 1), .ieee_ldpc_dec_rst_n=gtmv(m, 1), .ldpc_cwb_rst_n=gtmv(m, 1), .ldpc_encoder_rst_n=gtmv(m, 1), .ldpc_decoder_rst_n=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_soft_reset_set( %u %u %u %u %u %u %u %u %u %u %u %u)\n", ldpc_soft_reset.ldpc_stats_rst_n, ldpc_soft_reset.wanh_ldpc_enc_rst_n, ldpc_soft_reset.wanh_ldpc_dec_rst_n, ldpc_soft_reset.wanx_ldpc_enc_rst_n, ldpc_soft_reset.wanx_ldpc_dec_rst_n, ldpc_soft_reset.itu_ldpc_enc_rst_n, ldpc_soft_reset.itu_ldpc_dec_rst_n, ldpc_soft_reset.ieee_ldpc_enc_rst_n, ldpc_soft_reset.ieee_ldpc_dec_rst_n, ldpc_soft_reset.ldpc_cwb_rst_n, ldpc_soft_reset.ldpc_encoder_rst_n, ldpc_soft_reset.ldpc_decoder_rst_n);
        if(!err) ag_drv_ldpc_ldpc_soft_reset_set(&ldpc_soft_reset);
        if(!err) ag_drv_ldpc_ldpc_soft_reset_get( &ldpc_soft_reset);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_soft_reset_get( %u %u %u %u %u %u %u %u %u %u %u %u)\n", ldpc_soft_reset.ldpc_stats_rst_n, ldpc_soft_reset.wanh_ldpc_enc_rst_n, ldpc_soft_reset.wanh_ldpc_dec_rst_n, ldpc_soft_reset.wanx_ldpc_enc_rst_n, ldpc_soft_reset.wanx_ldpc_dec_rst_n, ldpc_soft_reset.itu_ldpc_enc_rst_n, ldpc_soft_reset.itu_ldpc_dec_rst_n, ldpc_soft_reset.ieee_ldpc_enc_rst_n, ldpc_soft_reset.ieee_ldpc_dec_rst_n, ldpc_soft_reset.ldpc_cwb_rst_n, ldpc_soft_reset.ldpc_encoder_rst_n, ldpc_soft_reset.ldpc_decoder_rst_n);
        if(err || ldpc_soft_reset.ldpc_stats_rst_n!=gtmv(m, 1) || ldpc_soft_reset.wanh_ldpc_enc_rst_n!=gtmv(m, 1) || ldpc_soft_reset.wanh_ldpc_dec_rst_n!=gtmv(m, 1) || ldpc_soft_reset.wanx_ldpc_enc_rst_n!=gtmv(m, 1) || ldpc_soft_reset.wanx_ldpc_dec_rst_n!=gtmv(m, 1) || ldpc_soft_reset.itu_ldpc_enc_rst_n!=gtmv(m, 1) || ldpc_soft_reset.itu_ldpc_dec_rst_n!=gtmv(m, 1) || ldpc_soft_reset.ieee_ldpc_enc_rst_n!=gtmv(m, 1) || ldpc_soft_reset.ieee_ldpc_dec_rst_n!=gtmv(m, 1) || ldpc_soft_reset.ldpc_cwb_rst_n!=gtmv(m, 1) || ldpc_soft_reset.ldpc_encoder_rst_n!=gtmv(m, 1) || ldpc_soft_reset.ldpc_decoder_rst_n!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        ldpc_ldpc_int ldpc_int = {.int_ldpc_aeth_prbs_mode_sync_lost_0=gtmv(m, 1), .dev_err_intr=gtmv(m, 1), .int_ldpc_decoder_1=gtmv(m, 1), .int_ldpc_decoder_0=gtmv(m, 1), .int_cwb_buffer_ovrn_3=gtmv(m, 1), .int_cwb_buffer_ovrn_2=gtmv(m, 1), .int_cwb_buffer_ovrn_1=gtmv(m, 1), .int_cwb_buffer_ovrn_0=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_int_set( %u %u %u %u %u %u %u %u)\n", ldpc_int.int_ldpc_aeth_prbs_mode_sync_lost_0, ldpc_int.dev_err_intr, ldpc_int.int_ldpc_decoder_1, ldpc_int.int_ldpc_decoder_0, ldpc_int.int_cwb_buffer_ovrn_3, ldpc_int.int_cwb_buffer_ovrn_2, ldpc_int.int_cwb_buffer_ovrn_1, ldpc_int.int_cwb_buffer_ovrn_0);
        if(!err) ag_drv_ldpc_ldpc_int_set(&ldpc_int);
        if(!err) ag_drv_ldpc_ldpc_int_get( &ldpc_int);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_int_get( %u %u %u %u %u %u %u %u)\n", ldpc_int.int_ldpc_aeth_prbs_mode_sync_lost_0, ldpc_int.dev_err_intr, ldpc_int.int_ldpc_decoder_1, ldpc_int.int_ldpc_decoder_0, ldpc_int.int_cwb_buffer_ovrn_3, ldpc_int.int_cwb_buffer_ovrn_2, ldpc_int.int_cwb_buffer_ovrn_1, ldpc_int.int_cwb_buffer_ovrn_0);
        if(err || ldpc_int.int_ldpc_aeth_prbs_mode_sync_lost_0!=gtmv(m, 1) || ldpc_int.dev_err_intr!=gtmv(m, 1) || ldpc_int.int_ldpc_decoder_1!=gtmv(m, 1) || ldpc_int.int_ldpc_decoder_0!=gtmv(m, 1) || ldpc_int.int_cwb_buffer_ovrn_3!=gtmv(m, 1) || ldpc_int.int_cwb_buffer_ovrn_2!=gtmv(m, 1) || ldpc_int.int_cwb_buffer_ovrn_1!=gtmv(m, 1) || ldpc_int.int_cwb_buffer_ovrn_0!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        ldpc_ldpc_int_mask ldpc_int_mask = {.int_ldpc_aeth_prbs_mode_sync_lost_0_mask=gtmv(m, 1), .dev_err_intr_mask=gtmv(m, 1), .int_ldpc_decoder_1_mask=gtmv(m, 1), .int_ldpc_decoder_0_mask=gtmv(m, 1), .int_cwb_buffer_ovrn_3_mask=gtmv(m, 1), .int_cwb_buffer_ovrn_2_mask=gtmv(m, 1), .int_cwb_buffer_ovrn_1_mask=gtmv(m, 1), .int_cwb_buffer_ovrn_0_mask=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_int_mask_set( %u %u %u %u %u %u %u %u)\n", ldpc_int_mask.int_ldpc_aeth_prbs_mode_sync_lost_0_mask, ldpc_int_mask.dev_err_intr_mask, ldpc_int_mask.int_ldpc_decoder_1_mask, ldpc_int_mask.int_ldpc_decoder_0_mask, ldpc_int_mask.int_cwb_buffer_ovrn_3_mask, ldpc_int_mask.int_cwb_buffer_ovrn_2_mask, ldpc_int_mask.int_cwb_buffer_ovrn_1_mask, ldpc_int_mask.int_cwb_buffer_ovrn_0_mask);
        if(!err) ag_drv_ldpc_ldpc_int_mask_set(&ldpc_int_mask);
        if(!err) ag_drv_ldpc_ldpc_int_mask_get( &ldpc_int_mask);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_int_mask_get( %u %u %u %u %u %u %u %u)\n", ldpc_int_mask.int_ldpc_aeth_prbs_mode_sync_lost_0_mask, ldpc_int_mask.dev_err_intr_mask, ldpc_int_mask.int_ldpc_decoder_1_mask, ldpc_int_mask.int_ldpc_decoder_0_mask, ldpc_int_mask.int_cwb_buffer_ovrn_3_mask, ldpc_int_mask.int_cwb_buffer_ovrn_2_mask, ldpc_int_mask.int_cwb_buffer_ovrn_1_mask, ldpc_int_mask.int_cwb_buffer_ovrn_0_mask);
        if(err || ldpc_int_mask.int_ldpc_aeth_prbs_mode_sync_lost_0_mask!=gtmv(m, 1) || ldpc_int_mask.dev_err_intr_mask!=gtmv(m, 1) || ldpc_int_mask.int_ldpc_decoder_1_mask!=gtmv(m, 1) || ldpc_int_mask.int_ldpc_decoder_0_mask!=gtmv(m, 1) || ldpc_int_mask.int_cwb_buffer_ovrn_3_mask!=gtmv(m, 1) || ldpc_int_mask.int_cwb_buffer_ovrn_2_mask!=gtmv(m, 1) || ldpc_int_mask.int_cwb_buffer_ovrn_1_mask!=gtmv(m, 1) || ldpc_int_mask.int_cwb_buffer_ovrn_0_mask!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_swap_ldpc_word_out_0=gtmv(m, 1);
        bdmf_boolean cfg_swap_ldpc_word_in_0=gtmv(m, 1);
        bdmf_boolean cfg_fec_bypass_0=gtmv(m, 1);
        uint8_t cfg_num_fec_fails_0=gtmv(m, 5);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_cwb_ctrl_0_set( %u %u %u %u)\n", cfg_swap_ldpc_word_out_0, cfg_swap_ldpc_word_in_0, cfg_fec_bypass_0, cfg_num_fec_fails_0);
        if(!err) ag_drv_ldpc_ldpc_cwb_ctrl_0_set(cfg_swap_ldpc_word_out_0, cfg_swap_ldpc_word_in_0, cfg_fec_bypass_0, cfg_num_fec_fails_0);
        if(!err) ag_drv_ldpc_ldpc_cwb_ctrl_0_get( &cfg_swap_ldpc_word_out_0, &cfg_swap_ldpc_word_in_0, &cfg_fec_bypass_0, &cfg_num_fec_fails_0);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_cwb_ctrl_0_get( %u %u %u %u)\n", cfg_swap_ldpc_word_out_0, cfg_swap_ldpc_word_in_0, cfg_fec_bypass_0, cfg_num_fec_fails_0);
        if(err || cfg_swap_ldpc_word_out_0!=gtmv(m, 1) || cfg_swap_ldpc_word_in_0!=gtmv(m, 1) || cfg_fec_bypass_0!=gtmv(m, 1) || cfg_num_fec_fails_0!=gtmv(m, 5))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_swap_ldpc_word_out_1=gtmv(m, 1);
        bdmf_boolean cfg_swap_ldpc_word_in_1=gtmv(m, 1);
        bdmf_boolean cfg_fec_bypass_1=gtmv(m, 1);
        uint8_t cfg_num_fec_fails_1=gtmv(m, 5);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_cwb_ctrl_1_set( %u %u %u %u)\n", cfg_swap_ldpc_word_out_1, cfg_swap_ldpc_word_in_1, cfg_fec_bypass_1, cfg_num_fec_fails_1);
        if(!err) ag_drv_ldpc_ldpc_cwb_ctrl_1_set(cfg_swap_ldpc_word_out_1, cfg_swap_ldpc_word_in_1, cfg_fec_bypass_1, cfg_num_fec_fails_1);
        if(!err) ag_drv_ldpc_ldpc_cwb_ctrl_1_get( &cfg_swap_ldpc_word_out_1, &cfg_swap_ldpc_word_in_1, &cfg_fec_bypass_1, &cfg_num_fec_fails_1);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_cwb_ctrl_1_get( %u %u %u %u)\n", cfg_swap_ldpc_word_out_1, cfg_swap_ldpc_word_in_1, cfg_fec_bypass_1, cfg_num_fec_fails_1);
        if(err || cfg_swap_ldpc_word_out_1!=gtmv(m, 1) || cfg_swap_ldpc_word_in_1!=gtmv(m, 1) || cfg_fec_bypass_1!=gtmv(m, 1) || cfg_num_fec_fails_1!=gtmv(m, 5))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_swap_ldpc_word_out_2=gtmv(m, 1);
        bdmf_boolean cfg_swap_ldpc_word_in_2=gtmv(m, 1);
        bdmf_boolean cfg_fec_bypass_2=gtmv(m, 1);
        uint8_t cfg_num_fec_fails_2=gtmv(m, 5);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_cwb_ctrl_2_set( %u %u %u %u)\n", cfg_swap_ldpc_word_out_2, cfg_swap_ldpc_word_in_2, cfg_fec_bypass_2, cfg_num_fec_fails_2);
        if(!err) ag_drv_ldpc_ldpc_cwb_ctrl_2_set(cfg_swap_ldpc_word_out_2, cfg_swap_ldpc_word_in_2, cfg_fec_bypass_2, cfg_num_fec_fails_2);
        if(!err) ag_drv_ldpc_ldpc_cwb_ctrl_2_get( &cfg_swap_ldpc_word_out_2, &cfg_swap_ldpc_word_in_2, &cfg_fec_bypass_2, &cfg_num_fec_fails_2);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_cwb_ctrl_2_get( %u %u %u %u)\n", cfg_swap_ldpc_word_out_2, cfg_swap_ldpc_word_in_2, cfg_fec_bypass_2, cfg_num_fec_fails_2);
        if(err || cfg_swap_ldpc_word_out_2!=gtmv(m, 1) || cfg_swap_ldpc_word_in_2!=gtmv(m, 1) || cfg_fec_bypass_2!=gtmv(m, 1) || cfg_num_fec_fails_2!=gtmv(m, 5))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_swap_ldpc_word_out_3=gtmv(m, 1);
        bdmf_boolean cfg_swap_ldpc_word_in_3=gtmv(m, 1);
        bdmf_boolean cfg_fec_bypass_3=gtmv(m, 1);
        uint8_t cfg_num_fec_fails_3=gtmv(m, 5);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_cwb_ctrl_3_set( %u %u %u %u)\n", cfg_swap_ldpc_word_out_3, cfg_swap_ldpc_word_in_3, cfg_fec_bypass_3, cfg_num_fec_fails_3);
        if(!err) ag_drv_ldpc_ldpc_cwb_ctrl_3_set(cfg_swap_ldpc_word_out_3, cfg_swap_ldpc_word_in_3, cfg_fec_bypass_3, cfg_num_fec_fails_3);
        if(!err) ag_drv_ldpc_ldpc_cwb_ctrl_3_get( &cfg_swap_ldpc_word_out_3, &cfg_swap_ldpc_word_in_3, &cfg_fec_bypass_3, &cfg_num_fec_fails_3);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_cwb_ctrl_3_get( %u %u %u %u)\n", cfg_swap_ldpc_word_out_3, cfg_swap_ldpc_word_in_3, cfg_fec_bypass_3, cfg_num_fec_fails_3);
        if(err || cfg_swap_ldpc_word_out_3!=gtmv(m, 1) || cfg_swap_ldpc_word_in_3!=gtmv(m, 1) || cfg_fec_bypass_3!=gtmv(m, 1) || cfg_num_fec_fails_3!=gtmv(m, 5))
            return err ? err : BDMF_ERR_IO;
    }
    {
        ldpc_ldpc_cwb_fill_thresh_0 ldpc_cwb_fill_thresh_0 = {.cfg_cwb_fill_thresh_hi_0=gtmv(m, 4), .cfg_cwb_fill_thresh_lo_0=gtmv(m, 4), .cfg_ldpc_iter_cnt_hi_0=gtmv(m, 4), .cfg_ldpc_iter_cnt_lo_0=gtmv(m, 4), .cfg_cwb_ldpc_iter_en_0=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_cwb_fill_thresh_0_set( %u %u %u %u %u)\n", ldpc_cwb_fill_thresh_0.cfg_cwb_fill_thresh_hi_0, ldpc_cwb_fill_thresh_0.cfg_cwb_fill_thresh_lo_0, ldpc_cwb_fill_thresh_0.cfg_ldpc_iter_cnt_hi_0, ldpc_cwb_fill_thresh_0.cfg_ldpc_iter_cnt_lo_0, ldpc_cwb_fill_thresh_0.cfg_cwb_ldpc_iter_en_0);
        if(!err) ag_drv_ldpc_ldpc_cwb_fill_thresh_0_set(&ldpc_cwb_fill_thresh_0);
        if(!err) ag_drv_ldpc_ldpc_cwb_fill_thresh_0_get( &ldpc_cwb_fill_thresh_0);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_cwb_fill_thresh_0_get( %u %u %u %u %u)\n", ldpc_cwb_fill_thresh_0.cfg_cwb_fill_thresh_hi_0, ldpc_cwb_fill_thresh_0.cfg_cwb_fill_thresh_lo_0, ldpc_cwb_fill_thresh_0.cfg_ldpc_iter_cnt_hi_0, ldpc_cwb_fill_thresh_0.cfg_ldpc_iter_cnt_lo_0, ldpc_cwb_fill_thresh_0.cfg_cwb_ldpc_iter_en_0);
        if(err || ldpc_cwb_fill_thresh_0.cfg_cwb_fill_thresh_hi_0!=gtmv(m, 4) || ldpc_cwb_fill_thresh_0.cfg_cwb_fill_thresh_lo_0!=gtmv(m, 4) || ldpc_cwb_fill_thresh_0.cfg_ldpc_iter_cnt_hi_0!=gtmv(m, 4) || ldpc_cwb_fill_thresh_0.cfg_ldpc_iter_cnt_lo_0!=gtmv(m, 4) || ldpc_cwb_fill_thresh_0.cfg_cwb_ldpc_iter_en_0!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        ldpc_ldpc_cwb_fill_thresh_1 ldpc_cwb_fill_thresh_1 = {.cfg_cwb_fill_thresh_hi_1=gtmv(m, 4), .cfg_cwb_fill_thresh_lo_1=gtmv(m, 4), .cfg_ldpc_iter_cnt_hi_1=gtmv(m, 4), .cfg_ldpc_iter_cnt_lo_1=gtmv(m, 4), .cfg_cwb_ldpc_iter_en_1=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_cwb_fill_thresh_1_set( %u %u %u %u %u)\n", ldpc_cwb_fill_thresh_1.cfg_cwb_fill_thresh_hi_1, ldpc_cwb_fill_thresh_1.cfg_cwb_fill_thresh_lo_1, ldpc_cwb_fill_thresh_1.cfg_ldpc_iter_cnt_hi_1, ldpc_cwb_fill_thresh_1.cfg_ldpc_iter_cnt_lo_1, ldpc_cwb_fill_thresh_1.cfg_cwb_ldpc_iter_en_1);
        if(!err) ag_drv_ldpc_ldpc_cwb_fill_thresh_1_set(&ldpc_cwb_fill_thresh_1);
        if(!err) ag_drv_ldpc_ldpc_cwb_fill_thresh_1_get( &ldpc_cwb_fill_thresh_1);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_cwb_fill_thresh_1_get( %u %u %u %u %u)\n", ldpc_cwb_fill_thresh_1.cfg_cwb_fill_thresh_hi_1, ldpc_cwb_fill_thresh_1.cfg_cwb_fill_thresh_lo_1, ldpc_cwb_fill_thresh_1.cfg_ldpc_iter_cnt_hi_1, ldpc_cwb_fill_thresh_1.cfg_ldpc_iter_cnt_lo_1, ldpc_cwb_fill_thresh_1.cfg_cwb_ldpc_iter_en_1);
        if(err || ldpc_cwb_fill_thresh_1.cfg_cwb_fill_thresh_hi_1!=gtmv(m, 4) || ldpc_cwb_fill_thresh_1.cfg_cwb_fill_thresh_lo_1!=gtmv(m, 4) || ldpc_cwb_fill_thresh_1.cfg_ldpc_iter_cnt_hi_1!=gtmv(m, 4) || ldpc_cwb_fill_thresh_1.cfg_ldpc_iter_cnt_lo_1!=gtmv(m, 4) || ldpc_cwb_fill_thresh_1.cfg_cwb_ldpc_iter_en_1!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        ldpc_ldpc_cwb_fill_thresh_2 ldpc_cwb_fill_thresh_2 = {.cfg_cwb_fill_thresh_hi_2=gtmv(m, 4), .cfg_cwb_fill_thresh_lo_2=gtmv(m, 4), .cfg_ldpc_iter_cnt_hi_2=gtmv(m, 4), .cfg_ldpc_iter_cnt_lo_2=gtmv(m, 4), .cfg_cwb_ldpc_iter_en_2=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_cwb_fill_thresh_2_set( %u %u %u %u %u)\n", ldpc_cwb_fill_thresh_2.cfg_cwb_fill_thresh_hi_2, ldpc_cwb_fill_thresh_2.cfg_cwb_fill_thresh_lo_2, ldpc_cwb_fill_thresh_2.cfg_ldpc_iter_cnt_hi_2, ldpc_cwb_fill_thresh_2.cfg_ldpc_iter_cnt_lo_2, ldpc_cwb_fill_thresh_2.cfg_cwb_ldpc_iter_en_2);
        if(!err) ag_drv_ldpc_ldpc_cwb_fill_thresh_2_set(&ldpc_cwb_fill_thresh_2);
        if(!err) ag_drv_ldpc_ldpc_cwb_fill_thresh_2_get( &ldpc_cwb_fill_thresh_2);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_cwb_fill_thresh_2_get( %u %u %u %u %u)\n", ldpc_cwb_fill_thresh_2.cfg_cwb_fill_thresh_hi_2, ldpc_cwb_fill_thresh_2.cfg_cwb_fill_thresh_lo_2, ldpc_cwb_fill_thresh_2.cfg_ldpc_iter_cnt_hi_2, ldpc_cwb_fill_thresh_2.cfg_ldpc_iter_cnt_lo_2, ldpc_cwb_fill_thresh_2.cfg_cwb_ldpc_iter_en_2);
        if(err || ldpc_cwb_fill_thresh_2.cfg_cwb_fill_thresh_hi_2!=gtmv(m, 4) || ldpc_cwb_fill_thresh_2.cfg_cwb_fill_thresh_lo_2!=gtmv(m, 4) || ldpc_cwb_fill_thresh_2.cfg_ldpc_iter_cnt_hi_2!=gtmv(m, 4) || ldpc_cwb_fill_thresh_2.cfg_ldpc_iter_cnt_lo_2!=gtmv(m, 4) || ldpc_cwb_fill_thresh_2.cfg_cwb_ldpc_iter_en_2!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        ldpc_ldpc_cwb_fill_thresh_3 ldpc_cwb_fill_thresh_3 = {.cfg_cwb_fill_thresh_hi_3=gtmv(m, 4), .cfg_cwb_fill_thresh_lo_3=gtmv(m, 4), .cfg_ldpc_iter_cnt_hi_3=gtmv(m, 4), .cfg_ldpc_iter_cnt_lo_3=gtmv(m, 4), .cfg_cwb_ldpc_iter_en_3=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_cwb_fill_thresh_3_set( %u %u %u %u %u)\n", ldpc_cwb_fill_thresh_3.cfg_cwb_fill_thresh_hi_3, ldpc_cwb_fill_thresh_3.cfg_cwb_fill_thresh_lo_3, ldpc_cwb_fill_thresh_3.cfg_ldpc_iter_cnt_hi_3, ldpc_cwb_fill_thresh_3.cfg_ldpc_iter_cnt_lo_3, ldpc_cwb_fill_thresh_3.cfg_cwb_ldpc_iter_en_3);
        if(!err) ag_drv_ldpc_ldpc_cwb_fill_thresh_3_set(&ldpc_cwb_fill_thresh_3);
        if(!err) ag_drv_ldpc_ldpc_cwb_fill_thresh_3_get( &ldpc_cwb_fill_thresh_3);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_cwb_fill_thresh_3_get( %u %u %u %u %u)\n", ldpc_cwb_fill_thresh_3.cfg_cwb_fill_thresh_hi_3, ldpc_cwb_fill_thresh_3.cfg_cwb_fill_thresh_lo_3, ldpc_cwb_fill_thresh_3.cfg_ldpc_iter_cnt_hi_3, ldpc_cwb_fill_thresh_3.cfg_ldpc_iter_cnt_lo_3, ldpc_cwb_fill_thresh_3.cfg_cwb_ldpc_iter_en_3);
        if(err || ldpc_cwb_fill_thresh_3.cfg_cwb_fill_thresh_hi_3!=gtmv(m, 4) || ldpc_cwb_fill_thresh_3.cfg_cwb_fill_thresh_lo_3!=gtmv(m, 4) || ldpc_cwb_fill_thresh_3.cfg_ldpc_iter_cnt_hi_3!=gtmv(m, 4) || ldpc_cwb_fill_thresh_3.cfg_ldpc_iter_cnt_lo_3!=gtmv(m, 4) || ldpc_cwb_fill_thresh_3.cfg_cwb_ldpc_iter_en_3!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cfg_cwb_arb_mode_1=gtmv(m, 2);
        uint8_t cfg_cwb_arb_mode_0=gtmv(m, 2);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_arb_config_set( %u %u)\n", cfg_cwb_arb_mode_1, cfg_cwb_arb_mode_0);
        if(!err) ag_drv_ldpc_ldpc_arb_config_set(cfg_cwb_arb_mode_1, cfg_cwb_arb_mode_0);
        if(!err) ag_drv_ldpc_ldpc_arb_config_get( &cfg_cwb_arb_mode_1, &cfg_cwb_arb_mode_0);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_arb_config_get( %u %u)\n", cfg_cwb_arb_mode_1, cfg_cwb_arb_mode_0);
        if(err || cfg_cwb_arb_mode_1!=gtmv(m, 2) || cfg_cwb_arb_mode_0!=gtmv(m, 2))
            return err ? err : BDMF_ERR_IO;
    }
    {
        ldpc_ldpc_dec_ctrl_0 ldpc_dec_ctrl_0 = {.cfg_ldpc_dec_softdata_en_0=gtmv(m, 1), .cfg_wan_onu_mode_0=gtmv(m, 1), .cfg_hsp_high_margin_mode_en_0=gtmv(m, 2), .cfg_itu_hsp_puncturing_mode_0=gtmv(m, 1), .cfg_itu_hsp_mode_0=gtmv(m, 1), .cfg_ldpc_fwd_init_hd_if_cw_max_iter_0=gtmv(m, 1), .cfg_xxv_ldpc_dec_internal_endian_swap_0=gtmv(m, 1), .cfg_xxv_ldpc_dec_layer_7_start_swap_0=gtmv(m, 1), .cfg_xxv_ldpc_dec_max_iter_fail_0=gtmv(m, 4), .cfg_xxv_ldpc_enc_bypass_full_itlvr_0=gtmv(m, 1), .cfg_xxv_ldpc_enc_bypass_user_ditlvr_0=gtmv(m, 1), .cfg_xxv_ldpc_dec_bypass_itlvr_0=gtmv(m, 1), .cfg_xxv_ldpc_dec_bypass_ditlvr_0=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_ctrl_0_set( %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", ldpc_dec_ctrl_0.cfg_ldpc_dec_softdata_en_0, ldpc_dec_ctrl_0.cfg_wan_onu_mode_0, ldpc_dec_ctrl_0.cfg_hsp_high_margin_mode_en_0, ldpc_dec_ctrl_0.cfg_itu_hsp_puncturing_mode_0, ldpc_dec_ctrl_0.cfg_itu_hsp_mode_0, ldpc_dec_ctrl_0.cfg_ldpc_fwd_init_hd_if_cw_max_iter_0, ldpc_dec_ctrl_0.cfg_xxv_ldpc_dec_internal_endian_swap_0, ldpc_dec_ctrl_0.cfg_xxv_ldpc_dec_layer_7_start_swap_0, ldpc_dec_ctrl_0.cfg_xxv_ldpc_dec_max_iter_fail_0, ldpc_dec_ctrl_0.cfg_xxv_ldpc_enc_bypass_full_itlvr_0, ldpc_dec_ctrl_0.cfg_xxv_ldpc_enc_bypass_user_ditlvr_0, ldpc_dec_ctrl_0.cfg_xxv_ldpc_dec_bypass_itlvr_0, ldpc_dec_ctrl_0.cfg_xxv_ldpc_dec_bypass_ditlvr_0);
        if(!err) ag_drv_ldpc_ldpc_dec_ctrl_0_set(&ldpc_dec_ctrl_0);
        if(!err) ag_drv_ldpc_ldpc_dec_ctrl_0_get( &ldpc_dec_ctrl_0);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_ctrl_0_get( %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", ldpc_dec_ctrl_0.cfg_ldpc_dec_softdata_en_0, ldpc_dec_ctrl_0.cfg_wan_onu_mode_0, ldpc_dec_ctrl_0.cfg_hsp_high_margin_mode_en_0, ldpc_dec_ctrl_0.cfg_itu_hsp_puncturing_mode_0, ldpc_dec_ctrl_0.cfg_itu_hsp_mode_0, ldpc_dec_ctrl_0.cfg_ldpc_fwd_init_hd_if_cw_max_iter_0, ldpc_dec_ctrl_0.cfg_xxv_ldpc_dec_internal_endian_swap_0, ldpc_dec_ctrl_0.cfg_xxv_ldpc_dec_layer_7_start_swap_0, ldpc_dec_ctrl_0.cfg_xxv_ldpc_dec_max_iter_fail_0, ldpc_dec_ctrl_0.cfg_xxv_ldpc_enc_bypass_full_itlvr_0, ldpc_dec_ctrl_0.cfg_xxv_ldpc_enc_bypass_user_ditlvr_0, ldpc_dec_ctrl_0.cfg_xxv_ldpc_dec_bypass_itlvr_0, ldpc_dec_ctrl_0.cfg_xxv_ldpc_dec_bypass_ditlvr_0);
        if(err || ldpc_dec_ctrl_0.cfg_ldpc_dec_softdata_en_0!=gtmv(m, 1) || ldpc_dec_ctrl_0.cfg_wan_onu_mode_0!=gtmv(m, 1) || ldpc_dec_ctrl_0.cfg_hsp_high_margin_mode_en_0!=gtmv(m, 2) || ldpc_dec_ctrl_0.cfg_itu_hsp_puncturing_mode_0!=gtmv(m, 1) || ldpc_dec_ctrl_0.cfg_itu_hsp_mode_0!=gtmv(m, 1) || ldpc_dec_ctrl_0.cfg_ldpc_fwd_init_hd_if_cw_max_iter_0!=gtmv(m, 1) || ldpc_dec_ctrl_0.cfg_xxv_ldpc_dec_internal_endian_swap_0!=gtmv(m, 1) || ldpc_dec_ctrl_0.cfg_xxv_ldpc_dec_layer_7_start_swap_0!=gtmv(m, 1) || ldpc_dec_ctrl_0.cfg_xxv_ldpc_dec_max_iter_fail_0!=gtmv(m, 4) || ldpc_dec_ctrl_0.cfg_xxv_ldpc_enc_bypass_full_itlvr_0!=gtmv(m, 1) || ldpc_dec_ctrl_0.cfg_xxv_ldpc_enc_bypass_user_ditlvr_0!=gtmv(m, 1) || ldpc_dec_ctrl_0.cfg_xxv_ldpc_dec_bypass_itlvr_0!=gtmv(m, 1) || ldpc_dec_ctrl_0.cfg_xxv_ldpc_dec_bypass_ditlvr_0!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cfg_xxv_ldpc_dec_scale_0=gtmv(m, 4);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_scale_0_set( %u)\n", cfg_xxv_ldpc_dec_scale_0);
        if(!err) ag_drv_ldpc_ldpc_dec_scale_0_set(cfg_xxv_ldpc_dec_scale_0);
        if(!err) ag_drv_ldpc_ldpc_dec_scale_0_get( &cfg_xxv_ldpc_dec_scale_0);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_scale_0_get( %u)\n", cfg_xxv_ldpc_dec_scale_0);
        if(err || cfg_xxv_ldpc_dec_scale_0!=gtmv(m, 4))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cfg_xxv_ldpc_dec_llr_max_0=gtmv(m, 4);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_llr_max_0_set( %u)\n", cfg_xxv_ldpc_dec_llr_max_0);
        if(!err) ag_drv_ldpc_ldpc_dec_llr_max_0_set(cfg_xxv_ldpc_dec_llr_max_0);
        if(!err) ag_drv_ldpc_ldpc_dec_llr_max_0_get( &cfg_xxv_ldpc_dec_llr_max_0);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_llr_max_0_get( %u)\n", cfg_xxv_ldpc_dec_llr_max_0);
        if(err || cfg_xxv_ldpc_dec_llr_max_0!=gtmv(m, 4))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cfg_xxv_ldpc_dec_llr_offset_pos_0=gtmv(m, 6);
        uint8_t cfg_xxv_ldpc_dec_llr_max_offset_0=gtmv(m, 4);
        uint8_t cfg_xxv_ldpc_dec_llr_scale_0=gtmv(m, 4);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_llr_scale_0_set( %u %u %u)\n", cfg_xxv_ldpc_dec_llr_offset_pos_0, cfg_xxv_ldpc_dec_llr_max_offset_0, cfg_xxv_ldpc_dec_llr_scale_0);
        if(!err) ag_drv_ldpc_ldpc_dec_llr_scale_0_set(cfg_xxv_ldpc_dec_llr_offset_pos_0, cfg_xxv_ldpc_dec_llr_max_offset_0, cfg_xxv_ldpc_dec_llr_scale_0);
        if(!err) ag_drv_ldpc_ldpc_dec_llr_scale_0_get( &cfg_xxv_ldpc_dec_llr_offset_pos_0, &cfg_xxv_ldpc_dec_llr_max_offset_0, &cfg_xxv_ldpc_dec_llr_scale_0);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_llr_scale_0_get( %u %u %u)\n", cfg_xxv_ldpc_dec_llr_offset_pos_0, cfg_xxv_ldpc_dec_llr_max_offset_0, cfg_xxv_ldpc_dec_llr_scale_0);
        if(err || cfg_xxv_ldpc_dec_llr_offset_pos_0!=gtmv(m, 6) || cfg_xxv_ldpc_dec_llr_max_offset_0!=gtmv(m, 4) || cfg_xxv_ldpc_dec_llr_scale_0!=gtmv(m, 4))
            return err ? err : BDMF_ERR_IO;
    }
    {
        ldpc_ldpc_dec_per_onu_iter_profiles_0 ldpc_dec_per_onu_iter_profiles_0 = {.cfg_xxv_ldpc_dec_max_iter_fail_prof_3_0=gtmv(m, 4), .cfg_xxv_ldpc_dec_max_iter_fail_prof_2_0=gtmv(m, 4), .cfg_xxv_ldpc_dec_max_iter_fail_prof_1_0=gtmv(m, 4), .cfg_xxv_ldpc_dec_max_iter_fail_prof_0_0=gtmv(m, 4), .cfg_xxv_ldpc_dec_max_iter_fail_prof_en_0=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_per_onu_iter_profiles_0_set( %u %u %u %u %u)\n", ldpc_dec_per_onu_iter_profiles_0.cfg_xxv_ldpc_dec_max_iter_fail_prof_3_0, ldpc_dec_per_onu_iter_profiles_0.cfg_xxv_ldpc_dec_max_iter_fail_prof_2_0, ldpc_dec_per_onu_iter_profiles_0.cfg_xxv_ldpc_dec_max_iter_fail_prof_1_0, ldpc_dec_per_onu_iter_profiles_0.cfg_xxv_ldpc_dec_max_iter_fail_prof_0_0, ldpc_dec_per_onu_iter_profiles_0.cfg_xxv_ldpc_dec_max_iter_fail_prof_en_0);
        if(!err) ag_drv_ldpc_ldpc_dec_per_onu_iter_profiles_0_set(&ldpc_dec_per_onu_iter_profiles_0);
        if(!err) ag_drv_ldpc_ldpc_dec_per_onu_iter_profiles_0_get( &ldpc_dec_per_onu_iter_profiles_0);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_per_onu_iter_profiles_0_get( %u %u %u %u %u)\n", ldpc_dec_per_onu_iter_profiles_0.cfg_xxv_ldpc_dec_max_iter_fail_prof_3_0, ldpc_dec_per_onu_iter_profiles_0.cfg_xxv_ldpc_dec_max_iter_fail_prof_2_0, ldpc_dec_per_onu_iter_profiles_0.cfg_xxv_ldpc_dec_max_iter_fail_prof_1_0, ldpc_dec_per_onu_iter_profiles_0.cfg_xxv_ldpc_dec_max_iter_fail_prof_0_0, ldpc_dec_per_onu_iter_profiles_0.cfg_xxv_ldpc_dec_max_iter_fail_prof_en_0);
        if(err || ldpc_dec_per_onu_iter_profiles_0.cfg_xxv_ldpc_dec_max_iter_fail_prof_3_0!=gtmv(m, 4) || ldpc_dec_per_onu_iter_profiles_0.cfg_xxv_ldpc_dec_max_iter_fail_prof_2_0!=gtmv(m, 4) || ldpc_dec_per_onu_iter_profiles_0.cfg_xxv_ldpc_dec_max_iter_fail_prof_1_0!=gtmv(m, 4) || ldpc_dec_per_onu_iter_profiles_0.cfg_xxv_ldpc_dec_max_iter_fail_prof_0_0!=gtmv(m, 4) || ldpc_dec_per_onu_iter_profiles_0.cfg_xxv_ldpc_dec_max_iter_fail_prof_en_0!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfg_ldpc_early_cw_fail_par_cnt_thresh_0=gtmv(m, 11);
        uint8_t cfg_ldpc_early_cw_fail_det_iter_0=gtmv(m, 4);
        bdmf_boolean cfg_ldpc_early_cw_fail_det_en_0=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_early_fail_det_0_set( %u %u %u)\n", cfg_ldpc_early_cw_fail_par_cnt_thresh_0, cfg_ldpc_early_cw_fail_det_iter_0, cfg_ldpc_early_cw_fail_det_en_0);
        if(!err) ag_drv_ldpc_ldpc_dec_early_fail_det_0_set(cfg_ldpc_early_cw_fail_par_cnt_thresh_0, cfg_ldpc_early_cw_fail_det_iter_0, cfg_ldpc_early_cw_fail_det_en_0);
        if(!err) ag_drv_ldpc_ldpc_dec_early_fail_det_0_get( &cfg_ldpc_early_cw_fail_par_cnt_thresh_0, &cfg_ldpc_early_cw_fail_det_iter_0, &cfg_ldpc_early_cw_fail_det_en_0);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_early_fail_det_0_get( %u %u %u)\n", cfg_ldpc_early_cw_fail_par_cnt_thresh_0, cfg_ldpc_early_cw_fail_det_iter_0, cfg_ldpc_early_cw_fail_det_en_0);
        if(err || cfg_ldpc_early_cw_fail_par_cnt_thresh_0!=gtmv(m, 11) || cfg_ldpc_early_cw_fail_det_iter_0!=gtmv(m, 4) || cfg_ldpc_early_cw_fail_det_en_0!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_ldpc_dynamic_c2v_scaling_en_0=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_dyn_scaling_0_set( %u)\n", cfg_ldpc_dynamic_c2v_scaling_en_0);
        if(!err) ag_drv_ldpc_ldpc_dec_dyn_scaling_0_set(cfg_ldpc_dynamic_c2v_scaling_en_0);
        if(!err) ag_drv_ldpc_ldpc_dec_dyn_scaling_0_get( &cfg_ldpc_dynamic_c2v_scaling_en_0);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_dyn_scaling_0_get( %u)\n", cfg_ldpc_dynamic_c2v_scaling_en_0);
        if(err || cfg_ldpc_dynamic_c2v_scaling_en_0!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        ldpc_ldpc_dec_dyn_scale_thresh_0_0 ldpc_dec_dyn_scale_thresh_0_0 = {.cfg_ldpc_dynamic_c2v_scale_thresh_7_0=gtmv(m, 4), .cfg_ldpc_dynamic_c2v_scale_thresh_6_0=gtmv(m, 4), .cfg_ldpc_dynamic_c2v_scale_thresh_5_0=gtmv(m, 4), .cfg_ldpc_dynamic_c2v_scale_thresh_4_0=gtmv(m, 4), .cfg_ldpc_dynamic_c2v_scale_thresh_3_0=gtmv(m, 4), .cfg_ldpc_dynamic_c2v_scale_thresh_2_0=gtmv(m, 4), .cfg_ldpc_dynamic_c2v_scale_thresh_1_0=gtmv(m, 4), .cfg_ldpc_dynamic_c2v_scale_thresh_0_0=gtmv(m, 4)};
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_0_0_set( %u %u %u %u %u %u %u %u)\n", ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_7_0, ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_6_0, ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_5_0, ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_4_0, ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_3_0, ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_2_0, ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_1_0, ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_0_0);
        if(!err) ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_0_0_set(&ldpc_dec_dyn_scale_thresh_0_0);
        if(!err) ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_0_0_get( &ldpc_dec_dyn_scale_thresh_0_0);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_0_0_get( %u %u %u %u %u %u %u %u)\n", ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_7_0, ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_6_0, ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_5_0, ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_4_0, ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_3_0, ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_2_0, ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_1_0, ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_0_0);
        if(err || ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_7_0!=gtmv(m, 4) || ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_6_0!=gtmv(m, 4) || ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_5_0!=gtmv(m, 4) || ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_4_0!=gtmv(m, 4) || ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_3_0!=gtmv(m, 4) || ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_2_0!=gtmv(m, 4) || ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_1_0!=gtmv(m, 4) || ldpc_dec_dyn_scale_thresh_0_0.cfg_ldpc_dynamic_c2v_scale_thresh_0_0!=gtmv(m, 4))
            return err ? err : BDMF_ERR_IO;
    }
    {
        ldpc_ldpc_dec_dyn_scale_thresh_1_0 ldpc_dec_dyn_scale_thresh_1_0 = {.cfg_ldpc_dynamic_c2v_scale_thresh_15_0=gtmv(m, 4), .cfg_ldpc_dynamic_c2v_scale_thresh_14_0=gtmv(m, 4), .cfg_ldpc_dynamic_c2v_scale_thresh_13_0=gtmv(m, 4), .cfg_ldpc_dynamic_c2v_scale_thresh_12_0=gtmv(m, 4), .cfg_ldpc_dynamic_c2v_scale_thresh_11_0=gtmv(m, 4), .cfg_ldpc_dynamic_c2v_scale_thresh_10_0=gtmv(m, 4), .cfg_ldpc_dynamic_c2v_scale_thresh_9_0=gtmv(m, 4), .cfg_ldpc_dynamic_c2v_scale_thresh_8_0=gtmv(m, 4)};
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_1_0_set( %u %u %u %u %u %u %u %u)\n", ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_15_0, ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_14_0, ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_13_0, ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_12_0, ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_11_0, ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_10_0, ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_9_0, ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_8_0);
        if(!err) ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_1_0_set(&ldpc_dec_dyn_scale_thresh_1_0);
        if(!err) ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_1_0_get( &ldpc_dec_dyn_scale_thresh_1_0);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_1_0_get( %u %u %u %u %u %u %u %u)\n", ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_15_0, ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_14_0, ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_13_0, ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_12_0, ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_11_0, ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_10_0, ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_9_0, ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_8_0);
        if(err || ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_15_0!=gtmv(m, 4) || ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_14_0!=gtmv(m, 4) || ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_13_0!=gtmv(m, 4) || ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_12_0!=gtmv(m, 4) || ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_11_0!=gtmv(m, 4) || ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_10_0!=gtmv(m, 4) || ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_9_0!=gtmv(m, 4) || ldpc_dec_dyn_scale_thresh_1_0.cfg_ldpc_dynamic_c2v_scale_thresh_8_0!=gtmv(m, 4))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_0=gtmv(m, 1);
        uint8_t ldpc_dec_rt_status_avg_iter_cnt_0=gtmv(m, 5);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_load_det_0_set( %u %u)\n", cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_0, ldpc_dec_rt_status_avg_iter_cnt_0);
        if(!err) ag_drv_ldpc_ldpc_dec_load_det_0_set(cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_0, ldpc_dec_rt_status_avg_iter_cnt_0);
        if(!err) ag_drv_ldpc_ldpc_dec_load_det_0_get( &cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_0, &ldpc_dec_rt_status_avg_iter_cnt_0);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_load_det_0_get( %u %u)\n", cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_0, ldpc_dec_rt_status_avg_iter_cnt_0);
        if(err || cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_0!=gtmv(m, 1) || ldpc_dec_rt_status_avg_iter_cnt_0!=gtmv(m, 5))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t xxv_ldpc_dec_stat_cw_cnt_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_stat_cw_cnt_0_set( %u)\n", xxv_ldpc_dec_stat_cw_cnt_0);
        if(!err) ag_drv_ldpc_ldpc_dec_stat_cw_cnt_0_set(xxv_ldpc_dec_stat_cw_cnt_0);
        if(!err) ag_drv_ldpc_ldpc_dec_stat_cw_cnt_0_get( &xxv_ldpc_dec_stat_cw_cnt_0);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_stat_cw_cnt_0_get( %u)\n", xxv_ldpc_dec_stat_cw_cnt_0);
        if(err || xxv_ldpc_dec_stat_cw_cnt_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t xxv_ldpc_dec_stat_cw_fail_cnt_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_stat_cw_fail_cnt_0_set( %u)\n", xxv_ldpc_dec_stat_cw_fail_cnt_0);
        if(!err) ag_drv_ldpc_ldpc_dec_stat_cw_fail_cnt_0_set(xxv_ldpc_dec_stat_cw_fail_cnt_0);
        if(!err) ag_drv_ldpc_ldpc_dec_stat_cw_fail_cnt_0_get( &xxv_ldpc_dec_stat_cw_fail_cnt_0);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_stat_cw_fail_cnt_0_get( %u)\n", xxv_ldpc_dec_stat_cw_fail_cnt_0);
        if(err || xxv_ldpc_dec_stat_cw_fail_cnt_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t xxv_ldpc_dec_stat_biterr_01_cnt_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_stat_biterr_01_cnt_0_set( %u)\n", xxv_ldpc_dec_stat_biterr_01_cnt_0);
        if(!err) ag_drv_ldpc_ldpc_dec_stat_biterr_01_cnt_0_set(xxv_ldpc_dec_stat_biterr_01_cnt_0);
        if(!err) ag_drv_ldpc_ldpc_dec_stat_biterr_01_cnt_0_get( &xxv_ldpc_dec_stat_biterr_01_cnt_0);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_stat_biterr_01_cnt_0_get( %u)\n", xxv_ldpc_dec_stat_biterr_01_cnt_0);
        if(err || xxv_ldpc_dec_stat_biterr_01_cnt_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t xxv_ldpc_dec_stat_biterr_10_cnt_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_stat_biterr_10_cnt_0_set( %u)\n", xxv_ldpc_dec_stat_biterr_10_cnt_0);
        if(!err) ag_drv_ldpc_ldpc_dec_stat_biterr_10_cnt_0_set(xxv_ldpc_dec_stat_biterr_10_cnt_0);
        if(!err) ag_drv_ldpc_ldpc_dec_stat_biterr_10_cnt_0_get( &xxv_ldpc_dec_stat_biterr_10_cnt_0);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_stat_biterr_10_cnt_0_get( %u)\n", xxv_ldpc_dec_stat_biterr_10_cnt_0);
        if(err || xxv_ldpc_dec_stat_biterr_10_cnt_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfg_ldpc_enc_itu_onu_tx_latency_threshold=gtmv(m, 9);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_enc_itu_onu_tx_latency_cfg_set( %u)\n", cfg_ldpc_enc_itu_onu_tx_latency_threshold);
        if(!err) ag_drv_ldpc_ldpc_enc_itu_onu_tx_latency_cfg_set(cfg_ldpc_enc_itu_onu_tx_latency_threshold);
        if(!err) ag_drv_ldpc_ldpc_enc_itu_onu_tx_latency_cfg_get( &cfg_ldpc_enc_itu_onu_tx_latency_threshold);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_enc_itu_onu_tx_latency_cfg_get( %u)\n", cfg_ldpc_enc_itu_onu_tx_latency_threshold);
        if(err || cfg_ldpc_enc_itu_onu_tx_latency_threshold!=gtmv(m, 9))
            return err ? err : BDMF_ERR_IO;
    }
    {
        ldpc_ldpc_dec_ctrl_1 ldpc_dec_ctrl_1 = {.cfg_itu_hsp_puncturing_mode_1=gtmv(m, 1), .cfg_itu_hsp_mode_1=gtmv(m, 1), .cfg_ldpc_fwd_init_hd_if_cw_max_iter_1=gtmv(m, 1), .cfg_xxv_ldpc_dec_internal_endian_swap_1=gtmv(m, 1), .cfg_xxv_ldpc_dec_layer_7_start_swap_1=gtmv(m, 1), .cfg_xxv_ldpc_dec_max_iter_fail_1=gtmv(m, 4), .cfg_xxv_ldpc_enc_bypass_full_itlvr_1=gtmv(m, 1), .cfg_xxv_ldpc_enc_bypass_user_ditlvr_1=gtmv(m, 1), .cfg_xxv_ldpc_dec_bypass_itlvr_1=gtmv(m, 1), .cfg_xxv_ldpc_dec_bypass_ditlvr_1=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_ctrl_1_set( %u %u %u %u %u %u %u %u %u %u)\n", ldpc_dec_ctrl_1.cfg_itu_hsp_puncturing_mode_1, ldpc_dec_ctrl_1.cfg_itu_hsp_mode_1, ldpc_dec_ctrl_1.cfg_ldpc_fwd_init_hd_if_cw_max_iter_1, ldpc_dec_ctrl_1.cfg_xxv_ldpc_dec_internal_endian_swap_1, ldpc_dec_ctrl_1.cfg_xxv_ldpc_dec_layer_7_start_swap_1, ldpc_dec_ctrl_1.cfg_xxv_ldpc_dec_max_iter_fail_1, ldpc_dec_ctrl_1.cfg_xxv_ldpc_enc_bypass_full_itlvr_1, ldpc_dec_ctrl_1.cfg_xxv_ldpc_enc_bypass_user_ditlvr_1, ldpc_dec_ctrl_1.cfg_xxv_ldpc_dec_bypass_itlvr_1, ldpc_dec_ctrl_1.cfg_xxv_ldpc_dec_bypass_ditlvr_1);
        if(!err) ag_drv_ldpc_ldpc_dec_ctrl_1_set(&ldpc_dec_ctrl_1);
        if(!err) ag_drv_ldpc_ldpc_dec_ctrl_1_get( &ldpc_dec_ctrl_1);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_ctrl_1_get( %u %u %u %u %u %u %u %u %u %u)\n", ldpc_dec_ctrl_1.cfg_itu_hsp_puncturing_mode_1, ldpc_dec_ctrl_1.cfg_itu_hsp_mode_1, ldpc_dec_ctrl_1.cfg_ldpc_fwd_init_hd_if_cw_max_iter_1, ldpc_dec_ctrl_1.cfg_xxv_ldpc_dec_internal_endian_swap_1, ldpc_dec_ctrl_1.cfg_xxv_ldpc_dec_layer_7_start_swap_1, ldpc_dec_ctrl_1.cfg_xxv_ldpc_dec_max_iter_fail_1, ldpc_dec_ctrl_1.cfg_xxv_ldpc_enc_bypass_full_itlvr_1, ldpc_dec_ctrl_1.cfg_xxv_ldpc_enc_bypass_user_ditlvr_1, ldpc_dec_ctrl_1.cfg_xxv_ldpc_dec_bypass_itlvr_1, ldpc_dec_ctrl_1.cfg_xxv_ldpc_dec_bypass_ditlvr_1);
        if(err || ldpc_dec_ctrl_1.cfg_itu_hsp_puncturing_mode_1!=gtmv(m, 1) || ldpc_dec_ctrl_1.cfg_itu_hsp_mode_1!=gtmv(m, 1) || ldpc_dec_ctrl_1.cfg_ldpc_fwd_init_hd_if_cw_max_iter_1!=gtmv(m, 1) || ldpc_dec_ctrl_1.cfg_xxv_ldpc_dec_internal_endian_swap_1!=gtmv(m, 1) || ldpc_dec_ctrl_1.cfg_xxv_ldpc_dec_layer_7_start_swap_1!=gtmv(m, 1) || ldpc_dec_ctrl_1.cfg_xxv_ldpc_dec_max_iter_fail_1!=gtmv(m, 4) || ldpc_dec_ctrl_1.cfg_xxv_ldpc_enc_bypass_full_itlvr_1!=gtmv(m, 1) || ldpc_dec_ctrl_1.cfg_xxv_ldpc_enc_bypass_user_ditlvr_1!=gtmv(m, 1) || ldpc_dec_ctrl_1.cfg_xxv_ldpc_dec_bypass_itlvr_1!=gtmv(m, 1) || ldpc_dec_ctrl_1.cfg_xxv_ldpc_dec_bypass_ditlvr_1!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cfg_xxv_ldpc_dec_scale_1=gtmv(m, 4);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_scale_1_set( %u)\n", cfg_xxv_ldpc_dec_scale_1);
        if(!err) ag_drv_ldpc_ldpc_dec_scale_1_set(cfg_xxv_ldpc_dec_scale_1);
        if(!err) ag_drv_ldpc_ldpc_dec_scale_1_get( &cfg_xxv_ldpc_dec_scale_1);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_scale_1_get( %u)\n", cfg_xxv_ldpc_dec_scale_1);
        if(err || cfg_xxv_ldpc_dec_scale_1!=gtmv(m, 4))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cfg_xxv_ldpc_dec_llr_max_1=gtmv(m, 4);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_llr_max_1_set( %u)\n", cfg_xxv_ldpc_dec_llr_max_1);
        if(!err) ag_drv_ldpc_ldpc_dec_llr_max_1_set(cfg_xxv_ldpc_dec_llr_max_1);
        if(!err) ag_drv_ldpc_ldpc_dec_llr_max_1_get( &cfg_xxv_ldpc_dec_llr_max_1);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_llr_max_1_get( %u)\n", cfg_xxv_ldpc_dec_llr_max_1);
        if(err || cfg_xxv_ldpc_dec_llr_max_1!=gtmv(m, 4))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cfg_xxv_ldpc_dec_llr_offset_pos_1=gtmv(m, 6);
        uint8_t cfg_xxv_ldpc_dec_llr_max_offset_1=gtmv(m, 4);
        uint8_t cfg_xxv_ldpc_dec_llr_scale_1=gtmv(m, 4);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_llr_scale_1_set( %u %u %u)\n", cfg_xxv_ldpc_dec_llr_offset_pos_1, cfg_xxv_ldpc_dec_llr_max_offset_1, cfg_xxv_ldpc_dec_llr_scale_1);
        if(!err) ag_drv_ldpc_ldpc_dec_llr_scale_1_set(cfg_xxv_ldpc_dec_llr_offset_pos_1, cfg_xxv_ldpc_dec_llr_max_offset_1, cfg_xxv_ldpc_dec_llr_scale_1);
        if(!err) ag_drv_ldpc_ldpc_dec_llr_scale_1_get( &cfg_xxv_ldpc_dec_llr_offset_pos_1, &cfg_xxv_ldpc_dec_llr_max_offset_1, &cfg_xxv_ldpc_dec_llr_scale_1);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_llr_scale_1_get( %u %u %u)\n", cfg_xxv_ldpc_dec_llr_offset_pos_1, cfg_xxv_ldpc_dec_llr_max_offset_1, cfg_xxv_ldpc_dec_llr_scale_1);
        if(err || cfg_xxv_ldpc_dec_llr_offset_pos_1!=gtmv(m, 6) || cfg_xxv_ldpc_dec_llr_max_offset_1!=gtmv(m, 4) || cfg_xxv_ldpc_dec_llr_scale_1!=gtmv(m, 4))
            return err ? err : BDMF_ERR_IO;
    }
    {
        ldpc_ldpc_dec_per_onu_iter_profiles_1 ldpc_dec_per_onu_iter_profiles_1 = {.cfg_xxv_ldpc_dec_max_iter_fail_prof_3_1=gtmv(m, 4), .cfg_xxv_ldpc_dec_max_iter_fail_prof_2_1=gtmv(m, 4), .cfg_xxv_ldpc_dec_max_iter_fail_prof_1_1=gtmv(m, 4), .cfg_xxv_ldpc_dec_max_iter_fail_prof_0_1=gtmv(m, 4), .cfg_xxv_ldpc_dec_max_iter_fail_prof_en_1=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_per_onu_iter_profiles_1_set( %u %u %u %u %u)\n", ldpc_dec_per_onu_iter_profiles_1.cfg_xxv_ldpc_dec_max_iter_fail_prof_3_1, ldpc_dec_per_onu_iter_profiles_1.cfg_xxv_ldpc_dec_max_iter_fail_prof_2_1, ldpc_dec_per_onu_iter_profiles_1.cfg_xxv_ldpc_dec_max_iter_fail_prof_1_1, ldpc_dec_per_onu_iter_profiles_1.cfg_xxv_ldpc_dec_max_iter_fail_prof_0_1, ldpc_dec_per_onu_iter_profiles_1.cfg_xxv_ldpc_dec_max_iter_fail_prof_en_1);
        if(!err) ag_drv_ldpc_ldpc_dec_per_onu_iter_profiles_1_set(&ldpc_dec_per_onu_iter_profiles_1);
        if(!err) ag_drv_ldpc_ldpc_dec_per_onu_iter_profiles_1_get( &ldpc_dec_per_onu_iter_profiles_1);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_per_onu_iter_profiles_1_get( %u %u %u %u %u)\n", ldpc_dec_per_onu_iter_profiles_1.cfg_xxv_ldpc_dec_max_iter_fail_prof_3_1, ldpc_dec_per_onu_iter_profiles_1.cfg_xxv_ldpc_dec_max_iter_fail_prof_2_1, ldpc_dec_per_onu_iter_profiles_1.cfg_xxv_ldpc_dec_max_iter_fail_prof_1_1, ldpc_dec_per_onu_iter_profiles_1.cfg_xxv_ldpc_dec_max_iter_fail_prof_0_1, ldpc_dec_per_onu_iter_profiles_1.cfg_xxv_ldpc_dec_max_iter_fail_prof_en_1);
        if(err || ldpc_dec_per_onu_iter_profiles_1.cfg_xxv_ldpc_dec_max_iter_fail_prof_3_1!=gtmv(m, 4) || ldpc_dec_per_onu_iter_profiles_1.cfg_xxv_ldpc_dec_max_iter_fail_prof_2_1!=gtmv(m, 4) || ldpc_dec_per_onu_iter_profiles_1.cfg_xxv_ldpc_dec_max_iter_fail_prof_1_1!=gtmv(m, 4) || ldpc_dec_per_onu_iter_profiles_1.cfg_xxv_ldpc_dec_max_iter_fail_prof_0_1!=gtmv(m, 4) || ldpc_dec_per_onu_iter_profiles_1.cfg_xxv_ldpc_dec_max_iter_fail_prof_en_1!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfg_ldpc_early_cw_fail_par_cnt_thresh_1=gtmv(m, 11);
        uint8_t cfg_ldpc_early_cw_fail_det_iter_1=gtmv(m, 4);
        bdmf_boolean cfg_ldpc_early_cw_fail_det_en_1=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_early_fail_det_1_set( %u %u %u)\n", cfg_ldpc_early_cw_fail_par_cnt_thresh_1, cfg_ldpc_early_cw_fail_det_iter_1, cfg_ldpc_early_cw_fail_det_en_1);
        if(!err) ag_drv_ldpc_ldpc_dec_early_fail_det_1_set(cfg_ldpc_early_cw_fail_par_cnt_thresh_1, cfg_ldpc_early_cw_fail_det_iter_1, cfg_ldpc_early_cw_fail_det_en_1);
        if(!err) ag_drv_ldpc_ldpc_dec_early_fail_det_1_get( &cfg_ldpc_early_cw_fail_par_cnt_thresh_1, &cfg_ldpc_early_cw_fail_det_iter_1, &cfg_ldpc_early_cw_fail_det_en_1);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_early_fail_det_1_get( %u %u %u)\n", cfg_ldpc_early_cw_fail_par_cnt_thresh_1, cfg_ldpc_early_cw_fail_det_iter_1, cfg_ldpc_early_cw_fail_det_en_1);
        if(err || cfg_ldpc_early_cw_fail_par_cnt_thresh_1!=gtmv(m, 11) || cfg_ldpc_early_cw_fail_det_iter_1!=gtmv(m, 4) || cfg_ldpc_early_cw_fail_det_en_1!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_ldpc_dynamic_c2v_scaling_en_1=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_dyn_scaling_1_set( %u)\n", cfg_ldpc_dynamic_c2v_scaling_en_1);
        if(!err) ag_drv_ldpc_ldpc_dec_dyn_scaling_1_set(cfg_ldpc_dynamic_c2v_scaling_en_1);
        if(!err) ag_drv_ldpc_ldpc_dec_dyn_scaling_1_get( &cfg_ldpc_dynamic_c2v_scaling_en_1);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_dyn_scaling_1_get( %u)\n", cfg_ldpc_dynamic_c2v_scaling_en_1);
        if(err || cfg_ldpc_dynamic_c2v_scaling_en_1!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        ldpc_ldpc_dec_dyn_scale_thresh_0_1 ldpc_dec_dyn_scale_thresh_0_1 = {.cfg_ldpc_dynamic_c2v_scale_thresh_7_1=gtmv(m, 4), .cfg_ldpc_dynamic_c2v_scale_thresh_6_1=gtmv(m, 4), .cfg_ldpc_dynamic_c2v_scale_thresh_5_1=gtmv(m, 4), .cfg_ldpc_dynamic_c2v_scale_thresh_4_1=gtmv(m, 4), .cfg_ldpc_dynamic_c2v_scale_thresh_3_1=gtmv(m, 4), .cfg_ldpc_dynamic_c2v_scale_thresh_2_1=gtmv(m, 4), .cfg_ldpc_dynamic_c2v_scale_thresh_1_1=gtmv(m, 4), .cfg_ldpc_dynamic_c2v_scale_thresh_0_1=gtmv(m, 4)};
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_0_1_set( %u %u %u %u %u %u %u %u)\n", ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_7_1, ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_6_1, ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_5_1, ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_4_1, ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_3_1, ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_2_1, ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_1_1, ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_0_1);
        if(!err) ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_0_1_set(&ldpc_dec_dyn_scale_thresh_0_1);
        if(!err) ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_0_1_get( &ldpc_dec_dyn_scale_thresh_0_1);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_0_1_get( %u %u %u %u %u %u %u %u)\n", ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_7_1, ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_6_1, ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_5_1, ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_4_1, ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_3_1, ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_2_1, ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_1_1, ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_0_1);
        if(err || ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_7_1!=gtmv(m, 4) || ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_6_1!=gtmv(m, 4) || ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_5_1!=gtmv(m, 4) || ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_4_1!=gtmv(m, 4) || ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_3_1!=gtmv(m, 4) || ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_2_1!=gtmv(m, 4) || ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_1_1!=gtmv(m, 4) || ldpc_dec_dyn_scale_thresh_0_1.cfg_ldpc_dynamic_c2v_scale_thresh_0_1!=gtmv(m, 4))
            return err ? err : BDMF_ERR_IO;
    }
    {
        ldpc_ldpc_dec_dyn_scale_thresh_1_1 ldpc_dec_dyn_scale_thresh_1_1 = {.cfg_ldpc_dynamic_c2v_scale_thresh_15_1=gtmv(m, 4), .cfg_ldpc_dynamic_c2v_scale_thresh_14_1=gtmv(m, 4), .cfg_ldpc_dynamic_c2v_scale_thresh_13_1=gtmv(m, 4), .cfg_ldpc_dynamic_c2v_scale_thresh_12_1=gtmv(m, 4), .cfg_ldpc_dynamic_c2v_scale_thresh_11_1=gtmv(m, 4), .cfg_ldpc_dynamic_c2v_scale_thresh_10_1=gtmv(m, 4), .cfg_ldpc_dynamic_c2v_scale_thresh_9_1=gtmv(m, 4), .cfg_ldpc_dynamic_c2v_scale_thresh_8_1=gtmv(m, 4)};
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_1_1_set( %u %u %u %u %u %u %u %u)\n", ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_15_1, ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_14_1, ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_13_1, ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_12_1, ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_11_1, ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_10_1, ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_9_1, ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_8_1);
        if(!err) ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_1_1_set(&ldpc_dec_dyn_scale_thresh_1_1);
        if(!err) ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_1_1_get( &ldpc_dec_dyn_scale_thresh_1_1);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_dyn_scale_thresh_1_1_get( %u %u %u %u %u %u %u %u)\n", ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_15_1, ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_14_1, ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_13_1, ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_12_1, ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_11_1, ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_10_1, ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_9_1, ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_8_1);
        if(err || ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_15_1!=gtmv(m, 4) || ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_14_1!=gtmv(m, 4) || ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_13_1!=gtmv(m, 4) || ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_12_1!=gtmv(m, 4) || ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_11_1!=gtmv(m, 4) || ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_10_1!=gtmv(m, 4) || ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_9_1!=gtmv(m, 4) || ldpc_dec_dyn_scale_thresh_1_1.cfg_ldpc_dynamic_c2v_scale_thresh_8_1!=gtmv(m, 4))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_1=gtmv(m, 1);
        uint8_t ldpc_dec_rt_status_avg_iter_cnt_1=gtmv(m, 5);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_load_det_1_set( %u %u)\n", cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_1, ldpc_dec_rt_status_avg_iter_cnt_1);
        if(!err) ag_drv_ldpc_ldpc_dec_load_det_1_set(cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_1, ldpc_dec_rt_status_avg_iter_cnt_1);
        if(!err) ag_drv_ldpc_ldpc_dec_load_det_1_get( &cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_1, &ldpc_dec_rt_status_avg_iter_cnt_1);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_load_det_1_get( %u %u)\n", cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_1, ldpc_dec_rt_status_avg_iter_cnt_1);
        if(err || cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_1!=gtmv(m, 1) || ldpc_dec_rt_status_avg_iter_cnt_1!=gtmv(m, 5))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t xxv_ldpc_dec_stat_cw_cnt_1=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_stat_cw_cnt_1_set( %u)\n", xxv_ldpc_dec_stat_cw_cnt_1);
        if(!err) ag_drv_ldpc_ldpc_dec_stat_cw_cnt_1_set(xxv_ldpc_dec_stat_cw_cnt_1);
        if(!err) ag_drv_ldpc_ldpc_dec_stat_cw_cnt_1_get( &xxv_ldpc_dec_stat_cw_cnt_1);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_stat_cw_cnt_1_get( %u)\n", xxv_ldpc_dec_stat_cw_cnt_1);
        if(err || xxv_ldpc_dec_stat_cw_cnt_1!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t xxv_ldpc_dec_stat_cw_fail_cnt_1=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_stat_cw_fail_cnt_1_set( %u)\n", xxv_ldpc_dec_stat_cw_fail_cnt_1);
        if(!err) ag_drv_ldpc_ldpc_dec_stat_cw_fail_cnt_1_set(xxv_ldpc_dec_stat_cw_fail_cnt_1);
        if(!err) ag_drv_ldpc_ldpc_dec_stat_cw_fail_cnt_1_get( &xxv_ldpc_dec_stat_cw_fail_cnt_1);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_stat_cw_fail_cnt_1_get( %u)\n", xxv_ldpc_dec_stat_cw_fail_cnt_1);
        if(err || xxv_ldpc_dec_stat_cw_fail_cnt_1!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t xxv_ldpc_dec_stat_biterr_01_cnt_1=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_stat_biterr_01_cnt_1_set( %u)\n", xxv_ldpc_dec_stat_biterr_01_cnt_1);
        if(!err) ag_drv_ldpc_ldpc_dec_stat_biterr_01_cnt_1_set(xxv_ldpc_dec_stat_biterr_01_cnt_1);
        if(!err) ag_drv_ldpc_ldpc_dec_stat_biterr_01_cnt_1_get( &xxv_ldpc_dec_stat_biterr_01_cnt_1);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_stat_biterr_01_cnt_1_get( %u)\n", xxv_ldpc_dec_stat_biterr_01_cnt_1);
        if(err || xxv_ldpc_dec_stat_biterr_01_cnt_1!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t xxv_ldpc_dec_stat_biterr_10_cnt_1=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_stat_biterr_10_cnt_1_set( %u)\n", xxv_ldpc_dec_stat_biterr_10_cnt_1);
        if(!err) ag_drv_ldpc_ldpc_dec_stat_biterr_10_cnt_1_set(xxv_ldpc_dec_stat_biterr_10_cnt_1);
        if(!err) ag_drv_ldpc_ldpc_dec_stat_biterr_10_cnt_1_get( &xxv_ldpc_dec_stat_biterr_10_cnt_1);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_stat_biterr_10_cnt_1_get( %u)\n", xxv_ldpc_dec_stat_biterr_10_cnt_1);
        if(err || xxv_ldpc_dec_stat_biterr_10_cnt_1!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_dec_per_onu_profile_map_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_0_set( %u)\n", cfg_ldpc_dec_per_onu_profile_map_0);
        if(!err) ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_0_set(cfg_ldpc_dec_per_onu_profile_map_0);
        if(!err) ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_0_get( &cfg_ldpc_dec_per_onu_profile_map_0);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_0_get( %u)\n", cfg_ldpc_dec_per_onu_profile_map_0);
        if(err || cfg_ldpc_dec_per_onu_profile_map_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_dec_per_onu_profile_map_1=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_1_set( %u)\n", cfg_ldpc_dec_per_onu_profile_map_1);
        if(!err) ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_1_set(cfg_ldpc_dec_per_onu_profile_map_1);
        if(!err) ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_1_get( &cfg_ldpc_dec_per_onu_profile_map_1);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_1_get( %u)\n", cfg_ldpc_dec_per_onu_profile_map_1);
        if(err || cfg_ldpc_dec_per_onu_profile_map_1!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_dec_per_onu_profile_map_2=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_2_set( %u)\n", cfg_ldpc_dec_per_onu_profile_map_2);
        if(!err) ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_2_set(cfg_ldpc_dec_per_onu_profile_map_2);
        if(!err) ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_2_get( &cfg_ldpc_dec_per_onu_profile_map_2);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_2_get( %u)\n", cfg_ldpc_dec_per_onu_profile_map_2);
        if(err || cfg_ldpc_dec_per_onu_profile_map_2!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_dec_per_onu_profile_map_3=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_3_set( %u)\n", cfg_ldpc_dec_per_onu_profile_map_3);
        if(!err) ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_3_set(cfg_ldpc_dec_per_onu_profile_map_3);
        if(!err) ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_3_get( &cfg_ldpc_dec_per_onu_profile_map_3);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_3_get( %u)\n", cfg_ldpc_dec_per_onu_profile_map_3);
        if(err || cfg_ldpc_dec_per_onu_profile_map_3!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_dec_per_onu_profile_map_4=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_4_set( %u)\n", cfg_ldpc_dec_per_onu_profile_map_4);
        if(!err) ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_4_set(cfg_ldpc_dec_per_onu_profile_map_4);
        if(!err) ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_4_get( &cfg_ldpc_dec_per_onu_profile_map_4);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_4_get( %u)\n", cfg_ldpc_dec_per_onu_profile_map_4);
        if(err || cfg_ldpc_dec_per_onu_profile_map_4!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_dec_per_onu_profile_map_5=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_5_set( %u)\n", cfg_ldpc_dec_per_onu_profile_map_5);
        if(!err) ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_5_set(cfg_ldpc_dec_per_onu_profile_map_5);
        if(!err) ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_5_get( &cfg_ldpc_dec_per_onu_profile_map_5);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_5_get( %u)\n", cfg_ldpc_dec_per_onu_profile_map_5);
        if(err || cfg_ldpc_dec_per_onu_profile_map_5!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_dec_per_onu_profile_map_6=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_6_set( %u)\n", cfg_ldpc_dec_per_onu_profile_map_6);
        if(!err) ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_6_set(cfg_ldpc_dec_per_onu_profile_map_6);
        if(!err) ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_6_get( &cfg_ldpc_dec_per_onu_profile_map_6);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_6_get( %u)\n", cfg_ldpc_dec_per_onu_profile_map_6);
        if(err || cfg_ldpc_dec_per_onu_profile_map_6!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_dec_per_onu_profile_map_7=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_7_set( %u)\n", cfg_ldpc_dec_per_onu_profile_map_7);
        if(!err) ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_7_set(cfg_ldpc_dec_per_onu_profile_map_7);
        if(!err) ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_7_get( &cfg_ldpc_dec_per_onu_profile_map_7);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_per_onu_iter_profile_map_7_get( %u)\n", cfg_ldpc_dec_per_onu_profile_map_7);
        if(err || cfg_ldpc_dec_per_onu_profile_map_7!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        ldpc_ldpc_dp_command ldpc_dp_command = {.dp_busy=gtmv(m, 1), .dp_error=gtmv(m, 1), .dp_ramsel=gtmv(m, 6), .dp_command=gtmv(m, 3), .dp_address=gtmv(m, 13)};
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dp_command_set( %u %u %u %u %u)\n", ldpc_dp_command.dp_busy, ldpc_dp_command.dp_error, ldpc_dp_command.dp_ramsel, ldpc_dp_command.dp_command, ldpc_dp_command.dp_address);
        if(!err) ag_drv_ldpc_ldpc_dp_command_set(&ldpc_dp_command);
        if(!err) ag_drv_ldpc_ldpc_dp_command_get( &ldpc_dp_command);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dp_command_get( %u %u %u %u %u)\n", ldpc_dp_command.dp_busy, ldpc_dp_command.dp_error, ldpc_dp_command.dp_ramsel, ldpc_dp_command.dp_command, ldpc_dp_command.dp_address);
        if(err || ldpc_dp_command.dp_busy!=gtmv(m, 1) || ldpc_dp_command.dp_error!=gtmv(m, 1) || ldpc_dp_command.dp_ramsel!=gtmv(m, 6) || ldpc_dp_command.dp_command!=gtmv(m, 3) || ldpc_dp_command.dp_address!=gtmv(m, 13))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t dp_data0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dp_data0_set( %u)\n", dp_data0);
        if(!err) ag_drv_ldpc_ldpc_dp_data0_set(dp_data0);
        if(!err) ag_drv_ldpc_ldpc_dp_data0_get( &dp_data0);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dp_data0_get( %u)\n", dp_data0);
        if(err || dp_data0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t dp_data1=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dp_data1_set( %u)\n", dp_data1);
        if(!err) ag_drv_ldpc_ldpc_dp_data1_set(dp_data1);
        if(!err) ag_drv_ldpc_ldpc_dp_data1_get( &dp_data1);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dp_data1_get( %u)\n", dp_data1);
        if(err || dp_data1!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t dp_data2=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dp_data2_set( %u)\n", dp_data2);
        if(!err) ag_drv_ldpc_ldpc_dp_data2_set(dp_data2);
        if(!err) ag_drv_ldpc_ldpc_dp_data2_get( &dp_data2);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dp_data2_get( %u)\n", dp_data2);
        if(err || dp_data2!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t dp_data3=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dp_data3_set( %u)\n", dp_data3);
        if(!err) ag_drv_ldpc_ldpc_dp_data3_set(dp_data3);
        if(!err) ag_drv_ldpc_ldpc_dp_data3_get( &dp_data3);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dp_data3_get( %u)\n", dp_data3);
        if(err || dp_data3!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t dp_data4=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dp_data4_set( %u)\n", dp_data4);
        if(!err) ag_drv_ldpc_ldpc_dp_data4_set(dp_data4);
        if(!err) ag_drv_ldpc_ldpc_dp_data4_get( &dp_data4);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dp_data4_get( %u)\n", dp_data4);
        if(err || dp_data4!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t dp_data5=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dp_data5_set( %u)\n", dp_data5);
        if(!err) ag_drv_ldpc_ldpc_dp_data5_set(dp_data5);
        if(!err) ag_drv_ldpc_ldpc_dp_data5_get( &dp_data5);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dp_data5_get( %u)\n", dp_data5);
        if(err || dp_data5!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t dp_data6=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dp_data6_set( %u)\n", dp_data6);
        if(!err) ag_drv_ldpc_ldpc_dp_data6_set(dp_data6);
        if(!err) ag_drv_ldpc_ldpc_dp_data6_get( &dp_data6);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dp_data6_get( %u)\n", dp_data6);
        if(err || dp_data6!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t dp_data7=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dp_data7_set( %u)\n", dp_data7);
        if(!err) ag_drv_ldpc_ldpc_dp_data7_set(dp_data7);
        if(!err) ag_drv_ldpc_ldpc_dp_data7_get( &dp_data7);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dp_data7_get( %u)\n", dp_data7);
        if(err || dp_data7!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        ldpc_ldpc_dec_self_test_config_0 ldpc_dec_self_test_config_0 = {.cfg_ldpc_aeth_prbs_mode_header_sync_tol_0=gtmv(m, 8), .cfg_ldpc_aeth_prbs_bd_ham_dist_0=gtmv(m, 8), .cfg_ldpc_dec_prbs_lock_cnt_tol_0=gtmv(m, 3), .cfg_ldpc_selftest_prbs_seed_ld_0=gtmv(m, 1), .cfg_ldpc_selftest_prbs_sel_0=gtmv(m, 1), .cfg_ldpc_aeth_prbs_mode_en_0=gtmv(m, 1), .cfg_ldpc_selftest_en_0=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_config_0_set( %u %u %u %u %u %u %u)\n", ldpc_dec_self_test_config_0.cfg_ldpc_aeth_prbs_mode_header_sync_tol_0, ldpc_dec_self_test_config_0.cfg_ldpc_aeth_prbs_bd_ham_dist_0, ldpc_dec_self_test_config_0.cfg_ldpc_dec_prbs_lock_cnt_tol_0, ldpc_dec_self_test_config_0.cfg_ldpc_selftest_prbs_seed_ld_0, ldpc_dec_self_test_config_0.cfg_ldpc_selftest_prbs_sel_0, ldpc_dec_self_test_config_0.cfg_ldpc_aeth_prbs_mode_en_0, ldpc_dec_self_test_config_0.cfg_ldpc_selftest_en_0);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_config_0_set(&ldpc_dec_self_test_config_0);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_config_0_get( &ldpc_dec_self_test_config_0);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_config_0_get( %u %u %u %u %u %u %u)\n", ldpc_dec_self_test_config_0.cfg_ldpc_aeth_prbs_mode_header_sync_tol_0, ldpc_dec_self_test_config_0.cfg_ldpc_aeth_prbs_bd_ham_dist_0, ldpc_dec_self_test_config_0.cfg_ldpc_dec_prbs_lock_cnt_tol_0, ldpc_dec_self_test_config_0.cfg_ldpc_selftest_prbs_seed_ld_0, ldpc_dec_self_test_config_0.cfg_ldpc_selftest_prbs_sel_0, ldpc_dec_self_test_config_0.cfg_ldpc_aeth_prbs_mode_en_0, ldpc_dec_self_test_config_0.cfg_ldpc_selftest_en_0);
        if(err || ldpc_dec_self_test_config_0.cfg_ldpc_aeth_prbs_mode_header_sync_tol_0!=gtmv(m, 8) || ldpc_dec_self_test_config_0.cfg_ldpc_aeth_prbs_bd_ham_dist_0!=gtmv(m, 8) || ldpc_dec_self_test_config_0.cfg_ldpc_dec_prbs_lock_cnt_tol_0!=gtmv(m, 3) || ldpc_dec_self_test_config_0.cfg_ldpc_selftest_prbs_seed_ld_0!=gtmv(m, 1) || ldpc_dec_self_test_config_0.cfg_ldpc_selftest_prbs_sel_0!=gtmv(m, 1) || ldpc_dec_self_test_config_0.cfg_ldpc_aeth_prbs_mode_en_0!=gtmv(m, 1) || ldpc_dec_self_test_config_0.cfg_ldpc_selftest_en_0!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_0_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_0_set( %u)\n", cfg_ldpc_selftest_prbs_seed_0_0);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_0_set(cfg_ldpc_selftest_prbs_seed_0_0);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_0_get( &cfg_ldpc_selftest_prbs_seed_0_0);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_0_get( %u)\n", cfg_ldpc_selftest_prbs_seed_0_0);
        if(err || cfg_ldpc_selftest_prbs_seed_0_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_0_1=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_1_set( %u)\n", cfg_ldpc_selftest_prbs_seed_0_1);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_1_set(cfg_ldpc_selftest_prbs_seed_0_1);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_1_get( &cfg_ldpc_selftest_prbs_seed_0_1);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_1_get( %u)\n", cfg_ldpc_selftest_prbs_seed_0_1);
        if(err || cfg_ldpc_selftest_prbs_seed_0_1!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_0_2=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_2_set( %u)\n", cfg_ldpc_selftest_prbs_seed_0_2);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_2_set(cfg_ldpc_selftest_prbs_seed_0_2);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_2_get( &cfg_ldpc_selftest_prbs_seed_0_2);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_2_get( %u)\n", cfg_ldpc_selftest_prbs_seed_0_2);
        if(err || cfg_ldpc_selftest_prbs_seed_0_2!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_0_3=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_3_set( %u)\n", cfg_ldpc_selftest_prbs_seed_0_3);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_3_set(cfg_ldpc_selftest_prbs_seed_0_3);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_3_get( &cfg_ldpc_selftest_prbs_seed_0_3);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_3_get( %u)\n", cfg_ldpc_selftest_prbs_seed_0_3);
        if(err || cfg_ldpc_selftest_prbs_seed_0_3!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_0_4=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_4_set( %u)\n", cfg_ldpc_selftest_prbs_seed_0_4);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_4_set(cfg_ldpc_selftest_prbs_seed_0_4);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_4_get( &cfg_ldpc_selftest_prbs_seed_0_4);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_4_get( %u)\n", cfg_ldpc_selftest_prbs_seed_0_4);
        if(err || cfg_ldpc_selftest_prbs_seed_0_4!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_0_5=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_5_set( %u)\n", cfg_ldpc_selftest_prbs_seed_0_5);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_5_set(cfg_ldpc_selftest_prbs_seed_0_5);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_5_get( &cfg_ldpc_selftest_prbs_seed_0_5);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_5_get( %u)\n", cfg_ldpc_selftest_prbs_seed_0_5);
        if(err || cfg_ldpc_selftest_prbs_seed_0_5!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_0_6=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_6_set( %u)\n", cfg_ldpc_selftest_prbs_seed_0_6);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_6_set(cfg_ldpc_selftest_prbs_seed_0_6);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_6_get( &cfg_ldpc_selftest_prbs_seed_0_6);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_6_get( %u)\n", cfg_ldpc_selftest_prbs_seed_0_6);
        if(err || cfg_ldpc_selftest_prbs_seed_0_6!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_0_7=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_7_set( %u)\n", cfg_ldpc_selftest_prbs_seed_0_7);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_7_set(cfg_ldpc_selftest_prbs_seed_0_7);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_7_get( &cfg_ldpc_selftest_prbs_seed_0_7);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_0_7_get( %u)\n", cfg_ldpc_selftest_prbs_seed_0_7);
        if(err || cfg_ldpc_selftest_prbs_seed_0_7!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_enc_error_rate_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_rate_0_set( %u)\n", cfg_ldpc_selftest_enc_error_rate_0);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_rate_0_set(cfg_ldpc_selftest_enc_error_rate_0);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_rate_0_get( &cfg_ldpc_selftest_enc_error_rate_0);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_rate_0_get( %u)\n", cfg_ldpc_selftest_enc_error_rate_0);
        if(err || cfg_ldpc_selftest_enc_error_rate_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_0_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_0_set( %u)\n", cfg_ldpc_selftest_enc_error_mask_0_0);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_0_set(cfg_ldpc_selftest_enc_error_mask_0_0);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_0_get( &cfg_ldpc_selftest_enc_error_mask_0_0);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_0_get( %u)\n", cfg_ldpc_selftest_enc_error_mask_0_0);
        if(err || cfg_ldpc_selftest_enc_error_mask_0_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_0_1=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_1_set( %u)\n", cfg_ldpc_selftest_enc_error_mask_0_1);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_1_set(cfg_ldpc_selftest_enc_error_mask_0_1);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_1_get( &cfg_ldpc_selftest_enc_error_mask_0_1);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_1_get( %u)\n", cfg_ldpc_selftest_enc_error_mask_0_1);
        if(err || cfg_ldpc_selftest_enc_error_mask_0_1!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_0_2=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_2_set( %u)\n", cfg_ldpc_selftest_enc_error_mask_0_2);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_2_set(cfg_ldpc_selftest_enc_error_mask_0_2);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_2_get( &cfg_ldpc_selftest_enc_error_mask_0_2);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_2_get( %u)\n", cfg_ldpc_selftest_enc_error_mask_0_2);
        if(err || cfg_ldpc_selftest_enc_error_mask_0_2!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_0_3=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_3_set( %u)\n", cfg_ldpc_selftest_enc_error_mask_0_3);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_3_set(cfg_ldpc_selftest_enc_error_mask_0_3);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_3_get( &cfg_ldpc_selftest_enc_error_mask_0_3);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_3_get( %u)\n", cfg_ldpc_selftest_enc_error_mask_0_3);
        if(err || cfg_ldpc_selftest_enc_error_mask_0_3!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_0_4=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_4_set( %u)\n", cfg_ldpc_selftest_enc_error_mask_0_4);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_4_set(cfg_ldpc_selftest_enc_error_mask_0_4);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_4_get( &cfg_ldpc_selftest_enc_error_mask_0_4);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_4_get( %u)\n", cfg_ldpc_selftest_enc_error_mask_0_4);
        if(err || cfg_ldpc_selftest_enc_error_mask_0_4!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_0_5=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_5_set( %u)\n", cfg_ldpc_selftest_enc_error_mask_0_5);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_5_set(cfg_ldpc_selftest_enc_error_mask_0_5);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_5_get( &cfg_ldpc_selftest_enc_error_mask_0_5);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_5_get( %u)\n", cfg_ldpc_selftest_enc_error_mask_0_5);
        if(err || cfg_ldpc_selftest_enc_error_mask_0_5!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_0_6=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_6_set( %u)\n", cfg_ldpc_selftest_enc_error_mask_0_6);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_6_set(cfg_ldpc_selftest_enc_error_mask_0_6);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_6_get( &cfg_ldpc_selftest_enc_error_mask_0_6);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_6_get( %u)\n", cfg_ldpc_selftest_enc_error_mask_0_6);
        if(err || cfg_ldpc_selftest_enc_error_mask_0_6!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_0_7=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_7_set( %u)\n", cfg_ldpc_selftest_enc_error_mask_0_7);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_7_set(cfg_ldpc_selftest_enc_error_mask_0_7);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_7_get( &cfg_ldpc_selftest_enc_error_mask_0_7);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_0_7_get( %u)\n", cfg_ldpc_selftest_enc_error_mask_0_7);
        if(err || cfg_ldpc_selftest_enc_error_mask_0_7!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean ldpc_dec_prbs_chk_lock_0=gtmv(m, 1);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_chk_status_0_get( &ldpc_dec_prbs_chk_lock_0);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_chk_status_0_get( %u)\n", ldpc_dec_prbs_chk_lock_0);
    }
    {
        uint32_t ldpc_dec_prbs_chk_error_cnt_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_chk_prbs_errors_0_set( %u)\n", ldpc_dec_prbs_chk_error_cnt_0);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_chk_prbs_errors_0_set(ldpc_dec_prbs_chk_error_cnt_0);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_chk_prbs_errors_0_get( &ldpc_dec_prbs_chk_error_cnt_0);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_chk_prbs_errors_0_get( %u)\n", ldpc_dec_prbs_chk_error_cnt_0);
        if(err || ldpc_dec_prbs_chk_error_cnt_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        ldpc_ldpc_dec_self_test_config_1 ldpc_dec_self_test_config_1 = {.cfg_ldpc_aeth_prbs_mode_header_sync_tol_1=gtmv(m, 8), .cfg_ldpc_aeth_prbs_bd_ham_dist_1=gtmv(m, 8), .cfg_ldpc_dec_prbs_lock_cnt_tol_1=gtmv(m, 3), .cfg_ldpc_selftest_prbs_seed_ld_1=gtmv(m, 1), .cfg_ldpc_selftest_prbs_sel_1=gtmv(m, 1), .cfg_ldpc_aeth_prbs_mode_en_1=gtmv(m, 1), .cfg_ldpc_selftest_en_1=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_config_1_set( %u %u %u %u %u %u %u)\n", ldpc_dec_self_test_config_1.cfg_ldpc_aeth_prbs_mode_header_sync_tol_1, ldpc_dec_self_test_config_1.cfg_ldpc_aeth_prbs_bd_ham_dist_1, ldpc_dec_self_test_config_1.cfg_ldpc_dec_prbs_lock_cnt_tol_1, ldpc_dec_self_test_config_1.cfg_ldpc_selftest_prbs_seed_ld_1, ldpc_dec_self_test_config_1.cfg_ldpc_selftest_prbs_sel_1, ldpc_dec_self_test_config_1.cfg_ldpc_aeth_prbs_mode_en_1, ldpc_dec_self_test_config_1.cfg_ldpc_selftest_en_1);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_config_1_set(&ldpc_dec_self_test_config_1);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_config_1_get( &ldpc_dec_self_test_config_1);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_config_1_get( %u %u %u %u %u %u %u)\n", ldpc_dec_self_test_config_1.cfg_ldpc_aeth_prbs_mode_header_sync_tol_1, ldpc_dec_self_test_config_1.cfg_ldpc_aeth_prbs_bd_ham_dist_1, ldpc_dec_self_test_config_1.cfg_ldpc_dec_prbs_lock_cnt_tol_1, ldpc_dec_self_test_config_1.cfg_ldpc_selftest_prbs_seed_ld_1, ldpc_dec_self_test_config_1.cfg_ldpc_selftest_prbs_sel_1, ldpc_dec_self_test_config_1.cfg_ldpc_aeth_prbs_mode_en_1, ldpc_dec_self_test_config_1.cfg_ldpc_selftest_en_1);
        if(err || ldpc_dec_self_test_config_1.cfg_ldpc_aeth_prbs_mode_header_sync_tol_1!=gtmv(m, 8) || ldpc_dec_self_test_config_1.cfg_ldpc_aeth_prbs_bd_ham_dist_1!=gtmv(m, 8) || ldpc_dec_self_test_config_1.cfg_ldpc_dec_prbs_lock_cnt_tol_1!=gtmv(m, 3) || ldpc_dec_self_test_config_1.cfg_ldpc_selftest_prbs_seed_ld_1!=gtmv(m, 1) || ldpc_dec_self_test_config_1.cfg_ldpc_selftest_prbs_sel_1!=gtmv(m, 1) || ldpc_dec_self_test_config_1.cfg_ldpc_aeth_prbs_mode_en_1!=gtmv(m, 1) || ldpc_dec_self_test_config_1.cfg_ldpc_selftest_en_1!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_1_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_0_set( %u)\n", cfg_ldpc_selftest_prbs_seed_1_0);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_0_set(cfg_ldpc_selftest_prbs_seed_1_0);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_0_get( &cfg_ldpc_selftest_prbs_seed_1_0);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_0_get( %u)\n", cfg_ldpc_selftest_prbs_seed_1_0);
        if(err || cfg_ldpc_selftest_prbs_seed_1_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_1_1=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_1_set( %u)\n", cfg_ldpc_selftest_prbs_seed_1_1);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_1_set(cfg_ldpc_selftest_prbs_seed_1_1);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_1_get( &cfg_ldpc_selftest_prbs_seed_1_1);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_1_get( %u)\n", cfg_ldpc_selftest_prbs_seed_1_1);
        if(err || cfg_ldpc_selftest_prbs_seed_1_1!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_1_2=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_2_set( %u)\n", cfg_ldpc_selftest_prbs_seed_1_2);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_2_set(cfg_ldpc_selftest_prbs_seed_1_2);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_2_get( &cfg_ldpc_selftest_prbs_seed_1_2);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_2_get( %u)\n", cfg_ldpc_selftest_prbs_seed_1_2);
        if(err || cfg_ldpc_selftest_prbs_seed_1_2!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_1_3=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_3_set( %u)\n", cfg_ldpc_selftest_prbs_seed_1_3);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_3_set(cfg_ldpc_selftest_prbs_seed_1_3);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_3_get( &cfg_ldpc_selftest_prbs_seed_1_3);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_3_get( %u)\n", cfg_ldpc_selftest_prbs_seed_1_3);
        if(err || cfg_ldpc_selftest_prbs_seed_1_3!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_1_4=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_4_set( %u)\n", cfg_ldpc_selftest_prbs_seed_1_4);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_4_set(cfg_ldpc_selftest_prbs_seed_1_4);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_4_get( &cfg_ldpc_selftest_prbs_seed_1_4);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_4_get( %u)\n", cfg_ldpc_selftest_prbs_seed_1_4);
        if(err || cfg_ldpc_selftest_prbs_seed_1_4!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_1_5=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_5_set( %u)\n", cfg_ldpc_selftest_prbs_seed_1_5);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_5_set(cfg_ldpc_selftest_prbs_seed_1_5);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_5_get( &cfg_ldpc_selftest_prbs_seed_1_5);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_5_get( %u)\n", cfg_ldpc_selftest_prbs_seed_1_5);
        if(err || cfg_ldpc_selftest_prbs_seed_1_5!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_1_6=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_6_set( %u)\n", cfg_ldpc_selftest_prbs_seed_1_6);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_6_set(cfg_ldpc_selftest_prbs_seed_1_6);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_6_get( &cfg_ldpc_selftest_prbs_seed_1_6);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_6_get( %u)\n", cfg_ldpc_selftest_prbs_seed_1_6);
        if(err || cfg_ldpc_selftest_prbs_seed_1_6!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_prbs_seed_1_7=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_7_set( %u)\n", cfg_ldpc_selftest_prbs_seed_1_7);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_7_set(cfg_ldpc_selftest_prbs_seed_1_7);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_7_get( &cfg_ldpc_selftest_prbs_seed_1_7);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_seed_1_7_get( %u)\n", cfg_ldpc_selftest_prbs_seed_1_7);
        if(err || cfg_ldpc_selftest_prbs_seed_1_7!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_enc_error_rate_1=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_rate_1_set( %u)\n", cfg_ldpc_selftest_enc_error_rate_1);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_rate_1_set(cfg_ldpc_selftest_enc_error_rate_1);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_rate_1_get( &cfg_ldpc_selftest_enc_error_rate_1);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_rate_1_get( %u)\n", cfg_ldpc_selftest_enc_error_rate_1);
        if(err || cfg_ldpc_selftest_enc_error_rate_1!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_1_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_0_set( %u)\n", cfg_ldpc_selftest_enc_error_mask_1_0);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_0_set(cfg_ldpc_selftest_enc_error_mask_1_0);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_0_get( &cfg_ldpc_selftest_enc_error_mask_1_0);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_0_get( %u)\n", cfg_ldpc_selftest_enc_error_mask_1_0);
        if(err || cfg_ldpc_selftest_enc_error_mask_1_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_1_1=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_1_set( %u)\n", cfg_ldpc_selftest_enc_error_mask_1_1);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_1_set(cfg_ldpc_selftest_enc_error_mask_1_1);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_1_get( &cfg_ldpc_selftest_enc_error_mask_1_1);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_1_get( %u)\n", cfg_ldpc_selftest_enc_error_mask_1_1);
        if(err || cfg_ldpc_selftest_enc_error_mask_1_1!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_1_2=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_2_set( %u)\n", cfg_ldpc_selftest_enc_error_mask_1_2);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_2_set(cfg_ldpc_selftest_enc_error_mask_1_2);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_2_get( &cfg_ldpc_selftest_enc_error_mask_1_2);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_2_get( %u)\n", cfg_ldpc_selftest_enc_error_mask_1_2);
        if(err || cfg_ldpc_selftest_enc_error_mask_1_2!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_1_3=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_3_set( %u)\n", cfg_ldpc_selftest_enc_error_mask_1_3);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_3_set(cfg_ldpc_selftest_enc_error_mask_1_3);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_3_get( &cfg_ldpc_selftest_enc_error_mask_1_3);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_3_get( %u)\n", cfg_ldpc_selftest_enc_error_mask_1_3);
        if(err || cfg_ldpc_selftest_enc_error_mask_1_3!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_1_4=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_4_set( %u)\n", cfg_ldpc_selftest_enc_error_mask_1_4);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_4_set(cfg_ldpc_selftest_enc_error_mask_1_4);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_4_get( &cfg_ldpc_selftest_enc_error_mask_1_4);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_4_get( %u)\n", cfg_ldpc_selftest_enc_error_mask_1_4);
        if(err || cfg_ldpc_selftest_enc_error_mask_1_4!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_1_5=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_5_set( %u)\n", cfg_ldpc_selftest_enc_error_mask_1_5);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_5_set(cfg_ldpc_selftest_enc_error_mask_1_5);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_5_get( &cfg_ldpc_selftest_enc_error_mask_1_5);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_5_get( %u)\n", cfg_ldpc_selftest_enc_error_mask_1_5);
        if(err || cfg_ldpc_selftest_enc_error_mask_1_5!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_1_6=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_6_set( %u)\n", cfg_ldpc_selftest_enc_error_mask_1_6);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_6_set(cfg_ldpc_selftest_enc_error_mask_1_6);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_6_get( &cfg_ldpc_selftest_enc_error_mask_1_6);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_6_get( %u)\n", cfg_ldpc_selftest_enc_error_mask_1_6);
        if(err || cfg_ldpc_selftest_enc_error_mask_1_6!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_selftest_enc_error_mask_1_7=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_7_set( %u)\n", cfg_ldpc_selftest_enc_error_mask_1_7);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_7_set(cfg_ldpc_selftest_enc_error_mask_1_7);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_7_get( &cfg_ldpc_selftest_enc_error_mask_1_7);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_error_mask_1_7_get( %u)\n", cfg_ldpc_selftest_enc_error_mask_1_7);
        if(err || cfg_ldpc_selftest_enc_error_mask_1_7!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean ldpc_dec_prbs_chk_lock_1=gtmv(m, 1);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_chk_status_1_get( &ldpc_dec_prbs_chk_lock_1);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_chk_status_1_get( %u)\n", ldpc_dec_prbs_chk_lock_1);
    }
    {
        uint32_t ldpc_dec_prbs_chk_error_cnt_1=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_chk_prbs_errors_1_set( %u)\n", ldpc_dec_prbs_chk_error_cnt_1);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_chk_prbs_errors_1_set(ldpc_dec_prbs_chk_error_cnt_1);
        if(!err) ag_drv_ldpc_ldpc_dec_self_test_prbs_chk_prbs_errors_1_get( &ldpc_dec_prbs_chk_error_cnt_1);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_dec_self_test_prbs_chk_prbs_errors_1_get( %u)\n", ldpc_dec_prbs_chk_error_cnt_1);
        if(err || ldpc_dec_prbs_chk_error_cnt_1!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t ldpc_zone_reset_state=gtmv(m, 6);
        uint8_t ldpc_zone_clock_state=gtmv(m, 6);
        if(!err) ag_drv_ldpc_ldpc_bpcm_zone_active_get( &ldpc_zone_reset_state, &ldpc_zone_clock_state);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_bpcm_zone_active_get( %u %u)\n", ldpc_zone_reset_state, ldpc_zone_clock_state);
    }
    {
        uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_0_set( %u)\n", cfg_ldpc_aeth_prbs_bd_ham_pat_0);
        if(!err) ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_0_set(cfg_ldpc_aeth_prbs_bd_ham_pat_0);
        if(!err) ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_0_get( &cfg_ldpc_aeth_prbs_bd_ham_pat_0);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_0_get( %u)\n", cfg_ldpc_aeth_prbs_bd_ham_pat_0);
        if(err || cfg_ldpc_aeth_prbs_bd_ham_pat_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_1=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_1_set( %u)\n", cfg_ldpc_aeth_prbs_bd_ham_pat_1);
        if(!err) ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_1_set(cfg_ldpc_aeth_prbs_bd_ham_pat_1);
        if(!err) ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_1_get( &cfg_ldpc_aeth_prbs_bd_ham_pat_1);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_1_get( %u)\n", cfg_ldpc_aeth_prbs_bd_ham_pat_1);
        if(err || cfg_ldpc_aeth_prbs_bd_ham_pat_1!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_2=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_2_set( %u)\n", cfg_ldpc_aeth_prbs_bd_ham_pat_2);
        if(!err) ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_2_set(cfg_ldpc_aeth_prbs_bd_ham_pat_2);
        if(!err) ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_2_get( &cfg_ldpc_aeth_prbs_bd_ham_pat_2);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_2_get( %u)\n", cfg_ldpc_aeth_prbs_bd_ham_pat_2);
        if(err || cfg_ldpc_aeth_prbs_bd_ham_pat_2!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_3=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_3_set( %u)\n", cfg_ldpc_aeth_prbs_bd_ham_pat_3);
        if(!err) ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_3_set(cfg_ldpc_aeth_prbs_bd_ham_pat_3);
        if(!err) ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_3_get( &cfg_ldpc_aeth_prbs_bd_ham_pat_3);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_3_get( %u)\n", cfg_ldpc_aeth_prbs_bd_ham_pat_3);
        if(err || cfg_ldpc_aeth_prbs_bd_ham_pat_3!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_4=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_4_set( %u)\n", cfg_ldpc_aeth_prbs_bd_ham_pat_4);
        if(!err) ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_4_set(cfg_ldpc_aeth_prbs_bd_ham_pat_4);
        if(!err) ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_4_get( &cfg_ldpc_aeth_prbs_bd_ham_pat_4);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_4_get( %u)\n", cfg_ldpc_aeth_prbs_bd_ham_pat_4);
        if(err || cfg_ldpc_aeth_prbs_bd_ham_pat_4!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_5=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_5_set( %u)\n", cfg_ldpc_aeth_prbs_bd_ham_pat_5);
        if(!err) ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_5_set(cfg_ldpc_aeth_prbs_bd_ham_pat_5);
        if(!err) ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_5_get( &cfg_ldpc_aeth_prbs_bd_ham_pat_5);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_5_get( %u)\n", cfg_ldpc_aeth_prbs_bd_ham_pat_5);
        if(err || cfg_ldpc_aeth_prbs_bd_ham_pat_5!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_6=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_6_set( %u)\n", cfg_ldpc_aeth_prbs_bd_ham_pat_6);
        if(!err) ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_6_set(cfg_ldpc_aeth_prbs_bd_ham_pat_6);
        if(!err) ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_6_get( &cfg_ldpc_aeth_prbs_bd_ham_pat_6);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_aeth_prbs_self_test_ham_pat_6_get( %u)\n", cfg_ldpc_aeth_prbs_bd_ham_pat_6);
        if(err || cfg_ldpc_aeth_prbs_bd_ham_pat_6!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfg_ldpc_enc_prbs_gen_rate=gtmv(m, 10);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_aeth_prbs_self_test_gen_rate_set( %u)\n", cfg_ldpc_enc_prbs_gen_rate);
        if(!err) ag_drv_ldpc_ldpc_aeth_prbs_self_test_gen_rate_set(cfg_ldpc_enc_prbs_gen_rate);
        if(!err) ag_drv_ldpc_ldpc_aeth_prbs_self_test_gen_rate_get( &cfg_ldpc_enc_prbs_gen_rate);
        if(!err) bdmf_session_print(session, "ag_drv_ldpc_ldpc_aeth_prbs_self_test_gen_rate_get( %u)\n", cfg_ldpc_enc_prbs_gen_rate);
        if(err || cfg_ldpc_enc_prbs_gen_rate!=gtmv(m, 10))
            return err ? err : BDMF_ERR_IO;
    }
    return err;
}

static int bcm_ldpc_cli_address(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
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
    case bdmf_address_ldpc_soft_reset : reg = &RU_REG(LDPC, LDPC_SOFT_RESET); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_int : reg = &RU_REG(LDPC, LDPC_INT); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_int_mask : reg = &RU_REG(LDPC, LDPC_INT_MASK); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_cwb_ctrl_0 : reg = &RU_REG(LDPC, LDPC_CWB_CTRL_0); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_cwb_ctrl_1 : reg = &RU_REG(LDPC, LDPC_CWB_CTRL_1); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_cwb_ctrl_2 : reg = &RU_REG(LDPC, LDPC_CWB_CTRL_2); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_cwb_ctrl_3 : reg = &RU_REG(LDPC, LDPC_CWB_CTRL_3); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_cwb_fill_thresh_0 : reg = &RU_REG(LDPC, LDPC_CWB_FILL_THRESH_0); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_cwb_fill_thresh_1 : reg = &RU_REG(LDPC, LDPC_CWB_FILL_THRESH_1); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_cwb_fill_thresh_2 : reg = &RU_REG(LDPC, LDPC_CWB_FILL_THRESH_2); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_cwb_fill_thresh_3 : reg = &RU_REG(LDPC, LDPC_CWB_FILL_THRESH_3); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_arb_config : reg = &RU_REG(LDPC, LDPC_ARB_CONFIG); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_ctrl_0 : reg = &RU_REG(LDPC, LDPC_DEC_CTRL_0); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_scale_0 : reg = &RU_REG(LDPC, LDPC_DEC_SCALE_0); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_llr_max_0 : reg = &RU_REG(LDPC, LDPC_DEC_LLR_MAX_0); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_llr_scale_0 : reg = &RU_REG(LDPC, LDPC_DEC_LLR_SCALE_0); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_per_onu_iter_profiles_0 : reg = &RU_REG(LDPC, LDPC_DEC_PER_ONU_ITER_PROFILES_0); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_early_fail_det_0 : reg = &RU_REG(LDPC, LDPC_DEC_EARLY_FAIL_DET_0); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_dyn_scaling_0 : reg = &RU_REG(LDPC, LDPC_DEC_DYN_SCALING_0); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_dyn_scale_thresh_0_0 : reg = &RU_REG(LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_0); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_dyn_scale_thresh_1_0 : reg = &RU_REG(LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_0); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_load_det_0 : reg = &RU_REG(LDPC, LDPC_DEC_LOAD_DET_0); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_stat_cw_cnt_0 : reg = &RU_REG(LDPC, LDPC_DEC_STAT_CW_CNT_0); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_stat_cw_fail_cnt_0 : reg = &RU_REG(LDPC, LDPC_DEC_STAT_CW_FAIL_CNT_0); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_stat_biterr_01_cnt_0 : reg = &RU_REG(LDPC, LDPC_DEC_STAT_BITERR_01_CNT_0); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_stat_biterr_10_cnt_0 : reg = &RU_REG(LDPC, LDPC_DEC_STAT_BITERR_10_CNT_0); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_enc_itu_onu_tx_latency_cfg : reg = &RU_REG(LDPC, LDPC_ENC_ITU_ONU_TX_LATENCY_CFG); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_ctrl_1 : reg = &RU_REG(LDPC, LDPC_DEC_CTRL_1); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_scale_1 : reg = &RU_REG(LDPC, LDPC_DEC_SCALE_1); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_llr_max_1 : reg = &RU_REG(LDPC, LDPC_DEC_LLR_MAX_1); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_llr_scale_1 : reg = &RU_REG(LDPC, LDPC_DEC_LLR_SCALE_1); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_per_onu_iter_profiles_1 : reg = &RU_REG(LDPC, LDPC_DEC_PER_ONU_ITER_PROFILES_1); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_early_fail_det_1 : reg = &RU_REG(LDPC, LDPC_DEC_EARLY_FAIL_DET_1); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_dyn_scaling_1 : reg = &RU_REG(LDPC, LDPC_DEC_DYN_SCALING_1); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_dyn_scale_thresh_0_1 : reg = &RU_REG(LDPC, LDPC_DEC_DYN_SCALE_THRESH_0_1); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_dyn_scale_thresh_1_1 : reg = &RU_REG(LDPC, LDPC_DEC_DYN_SCALE_THRESH_1_1); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_load_det_1 : reg = &RU_REG(LDPC, LDPC_DEC_LOAD_DET_1); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_stat_cw_cnt_1 : reg = &RU_REG(LDPC, LDPC_DEC_STAT_CW_CNT_1); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_stat_cw_fail_cnt_1 : reg = &RU_REG(LDPC, LDPC_DEC_STAT_CW_FAIL_CNT_1); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_stat_biterr_01_cnt_1 : reg = &RU_REG(LDPC, LDPC_DEC_STAT_BITERR_01_CNT_1); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_stat_biterr_10_cnt_1 : reg = &RU_REG(LDPC, LDPC_DEC_STAT_BITERR_10_CNT_1); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_per_onu_iter_profile_map_0 : reg = &RU_REG(LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_0); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_per_onu_iter_profile_map_1 : reg = &RU_REG(LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_1); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_per_onu_iter_profile_map_2 : reg = &RU_REG(LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_2); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_per_onu_iter_profile_map_3 : reg = &RU_REG(LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_3); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_per_onu_iter_profile_map_4 : reg = &RU_REG(LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_4); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_per_onu_iter_profile_map_5 : reg = &RU_REG(LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_5); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_per_onu_iter_profile_map_6 : reg = &RU_REG(LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_6); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_per_onu_iter_profile_map_7 : reg = &RU_REG(LDPC, LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_7); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dp_command : reg = &RU_REG(LDPC, LDPC_DP_COMMAND); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dp_data0 : reg = &RU_REG(LDPC, LDPC_DP_DATA0); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dp_data1 : reg = &RU_REG(LDPC, LDPC_DP_DATA1); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dp_data2 : reg = &RU_REG(LDPC, LDPC_DP_DATA2); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dp_data3 : reg = &RU_REG(LDPC, LDPC_DP_DATA3); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dp_data4 : reg = &RU_REG(LDPC, LDPC_DP_DATA4); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dp_data5 : reg = &RU_REG(LDPC, LDPC_DP_DATA5); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dp_data6 : reg = &RU_REG(LDPC, LDPC_DP_DATA6); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dp_data7 : reg = &RU_REG(LDPC, LDPC_DP_DATA7); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_config_0 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_CONFIG_0); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_prbs_seed_0_0 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_0); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_prbs_seed_0_1 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_1); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_prbs_seed_0_2 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_2); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_prbs_seed_0_3 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_3); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_prbs_seed_0_4 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_4); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_prbs_seed_0_5 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_5); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_prbs_seed_0_6 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_6); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_prbs_seed_0_7 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_0_7); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_error_rate_0 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_ERROR_RATE_0); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_error_mask_0_0 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_0); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_error_mask_0_1 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_1); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_error_mask_0_2 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_2); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_error_mask_0_3 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_3); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_error_mask_0_4 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_4); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_error_mask_0_5 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_5); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_error_mask_0_6 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_6); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_error_mask_0_7 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_0_7); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_prbs_chk_status_0 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_0); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_prbs_chk_prbs_errors_0 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_0); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_config_1 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_CONFIG_1); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_prbs_seed_1_0 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_0); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_prbs_seed_1_1 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_1); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_prbs_seed_1_2 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_2); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_prbs_seed_1_3 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_3); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_prbs_seed_1_4 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_4); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_prbs_seed_1_5 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_5); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_prbs_seed_1_6 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_6); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_prbs_seed_1_7 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_PRBS_SEED_1_7); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_error_rate_1 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_ERROR_RATE_1); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_error_mask_1_0 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_0); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_error_mask_1_1 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_1); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_error_mask_1_2 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_2); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_error_mask_1_3 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_3); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_error_mask_1_4 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_4); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_error_mask_1_5 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_5); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_error_mask_1_6 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_6); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_error_mask_1_7 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_ERROR_MASK_1_7); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_prbs_chk_status_1 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_1); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_dec_self_test_prbs_chk_prbs_errors_1 : reg = &RU_REG(LDPC, LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_1); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_bpcm_zone_active : reg = &RU_REG(LDPC, LDPC_BPCM_ZONE_ACTIVE); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_aeth_prbs_self_test_ham_pat_0 : reg = &RU_REG(LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_0); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_aeth_prbs_self_test_ham_pat_1 : reg = &RU_REG(LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_1); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_aeth_prbs_self_test_ham_pat_2 : reg = &RU_REG(LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_2); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_aeth_prbs_self_test_ham_pat_3 : reg = &RU_REG(LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_3); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_aeth_prbs_self_test_ham_pat_4 : reg = &RU_REG(LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_4); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_aeth_prbs_self_test_ham_pat_5 : reg = &RU_REG(LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_5); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_aeth_prbs_self_test_ham_pat_6 : reg = &RU_REG(LDPC, LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_6); blk = &RU_BLK(LDPC); break;
    case bdmf_address_ldpc_aeth_prbs_self_test_gen_rate : reg = &RU_REG(LDPC, LDPC_AETH_PRBS_SELF_TEST_GEN_RATE); blk = &RU_BLK(LDPC); break;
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

bdmfmon_handle_t ag_drv_ldpc_cli_init(bdmfmon_handle_t driver_dir)
{
    bdmfmon_handle_t dir;

    if ((dir = bdmfmon_dir_find(driver_dir, "ldpc"))!=NULL)
        return dir;
    dir = bdmfmon_dir_add(driver_dir, "ldpc", "ldpc", NULL);

    {
        static bdmfmon_cmd_parm_t set_ldpc_soft_reset[]={
            BDMFMON_MAKE_PARM("ldpc_stats_rst_n", "ldpc_stats_rst_n", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("wanh_ldpc_enc_rst_n", "wanh_ldpc_enc_rst_n", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("wanh_ldpc_dec_rst_n", "wanh_ldpc_dec_rst_n", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("wanx_ldpc_enc_rst_n", "wanx_ldpc_enc_rst_n", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("wanx_ldpc_dec_rst_n", "wanx_ldpc_dec_rst_n", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("itu_ldpc_enc_rst_n", "itu_ldpc_enc_rst_n", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("itu_ldpc_dec_rst_n", "itu_ldpc_dec_rst_n", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("ieee_ldpc_enc_rst_n", "ieee_ldpc_enc_rst_n", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("ieee_ldpc_dec_rst_n", "ieee_ldpc_dec_rst_n", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("ldpc_cwb_rst_n", "ldpc_cwb_rst_n", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("ldpc_encoder_rst_n", "ldpc_encoder_rst_n", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("ldpc_decoder_rst_n", "ldpc_decoder_rst_n", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_int[]={
            BDMFMON_MAKE_PARM("int_ldpc_aeth_prbs_mode_sync_lost_0", "int_ldpc_aeth_prbs_mode_sync_lost_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("dev_err_intr", "dev_err_intr", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_ldpc_decoder_1", "int_ldpc_decoder_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_ldpc_decoder_0", "int_ldpc_decoder_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_cwb_buffer_ovrn_3", "int_cwb_buffer_ovrn_3", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_cwb_buffer_ovrn_2", "int_cwb_buffer_ovrn_2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_cwb_buffer_ovrn_1", "int_cwb_buffer_ovrn_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_cwb_buffer_ovrn_0", "int_cwb_buffer_ovrn_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_int_mask[]={
            BDMFMON_MAKE_PARM("int_ldpc_aeth_prbs_mode_sync_lost_0_mask", "int_ldpc_aeth_prbs_mode_sync_lost_0_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("dev_err_intr_mask", "dev_err_intr_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_ldpc_decoder_1_mask", "int_ldpc_decoder_1_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_ldpc_decoder_0_mask", "int_ldpc_decoder_0_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_cwb_buffer_ovrn_3_mask", "int_cwb_buffer_ovrn_3_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_cwb_buffer_ovrn_2_mask", "int_cwb_buffer_ovrn_2_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_cwb_buffer_ovrn_1_mask", "int_cwb_buffer_ovrn_1_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_cwb_buffer_ovrn_0_mask", "int_cwb_buffer_ovrn_0_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_cwb_ctrl_0[]={
            BDMFMON_MAKE_PARM("cfg_swap_ldpc_word_out_0", "cfg_swap_ldpc_word_out_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_swap_ldpc_word_in_0", "cfg_swap_ldpc_word_in_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_fec_bypass_0", "cfg_fec_bypass_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_num_fec_fails_0", "cfg_num_fec_fails_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_cwb_ctrl_1[]={
            BDMFMON_MAKE_PARM("cfg_swap_ldpc_word_out_1", "cfg_swap_ldpc_word_out_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_swap_ldpc_word_in_1", "cfg_swap_ldpc_word_in_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_fec_bypass_1", "cfg_fec_bypass_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_num_fec_fails_1", "cfg_num_fec_fails_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_cwb_ctrl_2[]={
            BDMFMON_MAKE_PARM("cfg_swap_ldpc_word_out_2", "cfg_swap_ldpc_word_out_2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_swap_ldpc_word_in_2", "cfg_swap_ldpc_word_in_2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_fec_bypass_2", "cfg_fec_bypass_2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_num_fec_fails_2", "cfg_num_fec_fails_2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_cwb_ctrl_3[]={
            BDMFMON_MAKE_PARM("cfg_swap_ldpc_word_out_3", "cfg_swap_ldpc_word_out_3", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_swap_ldpc_word_in_3", "cfg_swap_ldpc_word_in_3", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_fec_bypass_3", "cfg_fec_bypass_3", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_num_fec_fails_3", "cfg_num_fec_fails_3", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_cwb_fill_thresh_0[]={
            BDMFMON_MAKE_PARM("cfg_cwb_fill_thresh_hi_0", "cfg_cwb_fill_thresh_hi_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_cwb_fill_thresh_lo_0", "cfg_cwb_fill_thresh_lo_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_iter_cnt_hi_0", "cfg_ldpc_iter_cnt_hi_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_iter_cnt_lo_0", "cfg_ldpc_iter_cnt_lo_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_cwb_ldpc_iter_en_0", "cfg_cwb_ldpc_iter_en_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_cwb_fill_thresh_1[]={
            BDMFMON_MAKE_PARM("cfg_cwb_fill_thresh_hi_1", "cfg_cwb_fill_thresh_hi_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_cwb_fill_thresh_lo_1", "cfg_cwb_fill_thresh_lo_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_iter_cnt_hi_1", "cfg_ldpc_iter_cnt_hi_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_iter_cnt_lo_1", "cfg_ldpc_iter_cnt_lo_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_cwb_ldpc_iter_en_1", "cfg_cwb_ldpc_iter_en_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_cwb_fill_thresh_2[]={
            BDMFMON_MAKE_PARM("cfg_cwb_fill_thresh_hi_2", "cfg_cwb_fill_thresh_hi_2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_cwb_fill_thresh_lo_2", "cfg_cwb_fill_thresh_lo_2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_iter_cnt_hi_2", "cfg_ldpc_iter_cnt_hi_2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_iter_cnt_lo_2", "cfg_ldpc_iter_cnt_lo_2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_cwb_ldpc_iter_en_2", "cfg_cwb_ldpc_iter_en_2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_cwb_fill_thresh_3[]={
            BDMFMON_MAKE_PARM("cfg_cwb_fill_thresh_hi_3", "cfg_cwb_fill_thresh_hi_3", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_cwb_fill_thresh_lo_3", "cfg_cwb_fill_thresh_lo_3", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_iter_cnt_hi_3", "cfg_ldpc_iter_cnt_hi_3", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_iter_cnt_lo_3", "cfg_ldpc_iter_cnt_lo_3", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_cwb_ldpc_iter_en_3", "cfg_cwb_ldpc_iter_en_3", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_arb_config[]={
            BDMFMON_MAKE_PARM("cfg_cwb_arb_mode_1", "cfg_cwb_arb_mode_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_cwb_arb_mode_0", "cfg_cwb_arb_mode_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_ctrl_0[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_dec_softdata_en_0", "cfg_ldpc_dec_softdata_en_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_wan_onu_mode_0", "cfg_wan_onu_mode_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_hsp_high_margin_mode_en_0", "cfg_hsp_high_margin_mode_en_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_itu_hsp_puncturing_mode_0", "cfg_itu_hsp_puncturing_mode_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_itu_hsp_mode_0", "cfg_itu_hsp_mode_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_fwd_init_hd_if_cw_max_iter_0", "cfg_ldpc_fwd_init_hd_if_cw_max_iter_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_dec_internal_endian_swap_0", "cfg_xxv_ldpc_dec_internal_endian_swap_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_dec_layer_7_start_swap_0", "cfg_xxv_ldpc_dec_layer_7_start_swap_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_dec_max_iter_fail_0", "cfg_xxv_ldpc_dec_max_iter_fail_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_enc_bypass_full_itlvr_0", "cfg_xxv_ldpc_enc_bypass_full_itlvr_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_enc_bypass_user_ditlvr_0", "cfg_xxv_ldpc_enc_bypass_user_ditlvr_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_dec_bypass_itlvr_0", "cfg_xxv_ldpc_dec_bypass_itlvr_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_dec_bypass_ditlvr_0", "cfg_xxv_ldpc_dec_bypass_ditlvr_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_scale_0[]={
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_dec_scale_0", "cfg_xxv_ldpc_dec_scale_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_llr_max_0[]={
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_dec_llr_max_0", "cfg_xxv_ldpc_dec_llr_max_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_llr_scale_0[]={
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_dec_llr_offset_pos_0", "cfg_xxv_ldpc_dec_llr_offset_pos_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_dec_llr_max_offset_0", "cfg_xxv_ldpc_dec_llr_max_offset_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_dec_llr_scale_0", "cfg_xxv_ldpc_dec_llr_scale_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_per_onu_iter_profiles_0[]={
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_dec_max_iter_fail_prof_3_0", "cfg_xxv_ldpc_dec_max_iter_fail_prof_3_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_dec_max_iter_fail_prof_2_0", "cfg_xxv_ldpc_dec_max_iter_fail_prof_2_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_dec_max_iter_fail_prof_1_0", "cfg_xxv_ldpc_dec_max_iter_fail_prof_1_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_dec_max_iter_fail_prof_0_0", "cfg_xxv_ldpc_dec_max_iter_fail_prof_0_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_dec_max_iter_fail_prof_en_0", "cfg_xxv_ldpc_dec_max_iter_fail_prof_en_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_early_fail_det_0[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_early_cw_fail_par_cnt_thresh_0", "cfg_ldpc_early_cw_fail_par_cnt_thresh_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_early_cw_fail_det_iter_0", "cfg_ldpc_early_cw_fail_det_iter_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_early_cw_fail_det_en_0", "cfg_ldpc_early_cw_fail_det_en_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_dyn_scaling_0[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scaling_en_0", "cfg_ldpc_dynamic_c2v_scaling_en_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_dyn_scale_thresh_0_0[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_7_0", "cfg_ldpc_dynamic_c2v_scale_thresh_7_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_6_0", "cfg_ldpc_dynamic_c2v_scale_thresh_6_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_5_0", "cfg_ldpc_dynamic_c2v_scale_thresh_5_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_4_0", "cfg_ldpc_dynamic_c2v_scale_thresh_4_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_3_0", "cfg_ldpc_dynamic_c2v_scale_thresh_3_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_2_0", "cfg_ldpc_dynamic_c2v_scale_thresh_2_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_1_0", "cfg_ldpc_dynamic_c2v_scale_thresh_1_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_0_0", "cfg_ldpc_dynamic_c2v_scale_thresh_0_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_dyn_scale_thresh_1_0[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_15_0", "cfg_ldpc_dynamic_c2v_scale_thresh_15_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_14_0", "cfg_ldpc_dynamic_c2v_scale_thresh_14_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_13_0", "cfg_ldpc_dynamic_c2v_scale_thresh_13_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_12_0", "cfg_ldpc_dynamic_c2v_scale_thresh_12_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_11_0", "cfg_ldpc_dynamic_c2v_scale_thresh_11_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_10_0", "cfg_ldpc_dynamic_c2v_scale_thresh_10_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_9_0", "cfg_ldpc_dynamic_c2v_scale_thresh_9_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_8_0", "cfg_ldpc_dynamic_c2v_scale_thresh_8_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_load_det_0[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_0", "cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("ldpc_dec_rt_status_avg_iter_cnt_0", "ldpc_dec_rt_status_avg_iter_cnt_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_stat_cw_cnt_0[]={
            BDMFMON_MAKE_PARM("xxv_ldpc_dec_stat_cw_cnt_0", "xxv_ldpc_dec_stat_cw_cnt_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_stat_cw_fail_cnt_0[]={
            BDMFMON_MAKE_PARM("xxv_ldpc_dec_stat_cw_fail_cnt_0", "xxv_ldpc_dec_stat_cw_fail_cnt_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_stat_biterr_01_cnt_0[]={
            BDMFMON_MAKE_PARM("xxv_ldpc_dec_stat_biterr_01_cnt_0", "xxv_ldpc_dec_stat_biterr_01_cnt_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_stat_biterr_10_cnt_0[]={
            BDMFMON_MAKE_PARM("xxv_ldpc_dec_stat_biterr_10_cnt_0", "xxv_ldpc_dec_stat_biterr_10_cnt_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_enc_itu_onu_tx_latency_cfg[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_enc_itu_onu_tx_latency_threshold", "cfg_ldpc_enc_itu_onu_tx_latency_threshold", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_ctrl_1[]={
            BDMFMON_MAKE_PARM("cfg_itu_hsp_puncturing_mode_1", "cfg_itu_hsp_puncturing_mode_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_itu_hsp_mode_1", "cfg_itu_hsp_mode_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_fwd_init_hd_if_cw_max_iter_1", "cfg_ldpc_fwd_init_hd_if_cw_max_iter_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_dec_internal_endian_swap_1", "cfg_xxv_ldpc_dec_internal_endian_swap_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_dec_layer_7_start_swap_1", "cfg_xxv_ldpc_dec_layer_7_start_swap_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_dec_max_iter_fail_1", "cfg_xxv_ldpc_dec_max_iter_fail_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_enc_bypass_full_itlvr_1", "cfg_xxv_ldpc_enc_bypass_full_itlvr_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_enc_bypass_user_ditlvr_1", "cfg_xxv_ldpc_enc_bypass_user_ditlvr_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_dec_bypass_itlvr_1", "cfg_xxv_ldpc_dec_bypass_itlvr_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_dec_bypass_ditlvr_1", "cfg_xxv_ldpc_dec_bypass_ditlvr_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_scale_1[]={
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_dec_scale_1", "cfg_xxv_ldpc_dec_scale_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_llr_max_1[]={
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_dec_llr_max_1", "cfg_xxv_ldpc_dec_llr_max_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_llr_scale_1[]={
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_dec_llr_offset_pos_1", "cfg_xxv_ldpc_dec_llr_offset_pos_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_dec_llr_max_offset_1", "cfg_xxv_ldpc_dec_llr_max_offset_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_dec_llr_scale_1", "cfg_xxv_ldpc_dec_llr_scale_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_per_onu_iter_profiles_1[]={
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_dec_max_iter_fail_prof_3_1", "cfg_xxv_ldpc_dec_max_iter_fail_prof_3_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_dec_max_iter_fail_prof_2_1", "cfg_xxv_ldpc_dec_max_iter_fail_prof_2_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_dec_max_iter_fail_prof_1_1", "cfg_xxv_ldpc_dec_max_iter_fail_prof_1_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_dec_max_iter_fail_prof_0_1", "cfg_xxv_ldpc_dec_max_iter_fail_prof_0_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_dec_max_iter_fail_prof_en_1", "cfg_xxv_ldpc_dec_max_iter_fail_prof_en_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_early_fail_det_1[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_early_cw_fail_par_cnt_thresh_1", "cfg_ldpc_early_cw_fail_par_cnt_thresh_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_early_cw_fail_det_iter_1", "cfg_ldpc_early_cw_fail_det_iter_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_early_cw_fail_det_en_1", "cfg_ldpc_early_cw_fail_det_en_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_dyn_scaling_1[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scaling_en_1", "cfg_ldpc_dynamic_c2v_scaling_en_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_dyn_scale_thresh_0_1[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_7_1", "cfg_ldpc_dynamic_c2v_scale_thresh_7_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_6_1", "cfg_ldpc_dynamic_c2v_scale_thresh_6_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_5_1", "cfg_ldpc_dynamic_c2v_scale_thresh_5_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_4_1", "cfg_ldpc_dynamic_c2v_scale_thresh_4_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_3_1", "cfg_ldpc_dynamic_c2v_scale_thresh_3_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_2_1", "cfg_ldpc_dynamic_c2v_scale_thresh_2_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_1_1", "cfg_ldpc_dynamic_c2v_scale_thresh_1_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_0_1", "cfg_ldpc_dynamic_c2v_scale_thresh_0_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_dyn_scale_thresh_1_1[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_15_1", "cfg_ldpc_dynamic_c2v_scale_thresh_15_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_14_1", "cfg_ldpc_dynamic_c2v_scale_thresh_14_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_13_1", "cfg_ldpc_dynamic_c2v_scale_thresh_13_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_12_1", "cfg_ldpc_dynamic_c2v_scale_thresh_12_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_11_1", "cfg_ldpc_dynamic_c2v_scale_thresh_11_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_10_1", "cfg_ldpc_dynamic_c2v_scale_thresh_10_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_9_1", "cfg_ldpc_dynamic_c2v_scale_thresh_9_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_dynamic_c2v_scale_thresh_8_1", "cfg_ldpc_dynamic_c2v_scale_thresh_8_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_load_det_1[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_1", "cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("ldpc_dec_rt_status_avg_iter_cnt_1", "ldpc_dec_rt_status_avg_iter_cnt_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_stat_cw_cnt_1[]={
            BDMFMON_MAKE_PARM("xxv_ldpc_dec_stat_cw_cnt_1", "xxv_ldpc_dec_stat_cw_cnt_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_stat_cw_fail_cnt_1[]={
            BDMFMON_MAKE_PARM("xxv_ldpc_dec_stat_cw_fail_cnt_1", "xxv_ldpc_dec_stat_cw_fail_cnt_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_stat_biterr_01_cnt_1[]={
            BDMFMON_MAKE_PARM("xxv_ldpc_dec_stat_biterr_01_cnt_1", "xxv_ldpc_dec_stat_biterr_01_cnt_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_stat_biterr_10_cnt_1[]={
            BDMFMON_MAKE_PARM("xxv_ldpc_dec_stat_biterr_10_cnt_1", "xxv_ldpc_dec_stat_biterr_10_cnt_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_per_onu_iter_profile_map_0[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_dec_per_onu_profile_map_0", "cfg_ldpc_dec_per_onu_profile_map_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_per_onu_iter_profile_map_1[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_dec_per_onu_profile_map_1", "cfg_ldpc_dec_per_onu_profile_map_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_per_onu_iter_profile_map_2[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_dec_per_onu_profile_map_2", "cfg_ldpc_dec_per_onu_profile_map_2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_per_onu_iter_profile_map_3[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_dec_per_onu_profile_map_3", "cfg_ldpc_dec_per_onu_profile_map_3", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_per_onu_iter_profile_map_4[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_dec_per_onu_profile_map_4", "cfg_ldpc_dec_per_onu_profile_map_4", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_per_onu_iter_profile_map_5[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_dec_per_onu_profile_map_5", "cfg_ldpc_dec_per_onu_profile_map_5", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_per_onu_iter_profile_map_6[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_dec_per_onu_profile_map_6", "cfg_ldpc_dec_per_onu_profile_map_6", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_per_onu_iter_profile_map_7[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_dec_per_onu_profile_map_7", "cfg_ldpc_dec_per_onu_profile_map_7", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dp_command[]={
            BDMFMON_MAKE_PARM("dp_busy", "dp_busy", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("dp_error", "dp_error", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("dp_ramsel", "dp_ramsel", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("dp_command", "dp_command", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("dp_address", "dp_address", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dp_data0[]={
            BDMFMON_MAKE_PARM("dp_data0", "dp_data0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dp_data1[]={
            BDMFMON_MAKE_PARM("dp_data1", "dp_data1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dp_data2[]={
            BDMFMON_MAKE_PARM("dp_data2", "dp_data2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dp_data3[]={
            BDMFMON_MAKE_PARM("dp_data3", "dp_data3", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dp_data4[]={
            BDMFMON_MAKE_PARM("dp_data4", "dp_data4", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dp_data5[]={
            BDMFMON_MAKE_PARM("dp_data5", "dp_data5", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dp_data6[]={
            BDMFMON_MAKE_PARM("dp_data6", "dp_data6", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dp_data7[]={
            BDMFMON_MAKE_PARM("dp_data7", "dp_data7", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_config_0[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_aeth_prbs_mode_header_sync_tol_0", "cfg_ldpc_aeth_prbs_mode_header_sync_tol_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_aeth_prbs_bd_ham_dist_0", "cfg_ldpc_aeth_prbs_bd_ham_dist_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_dec_prbs_lock_cnt_tol_0", "cfg_ldpc_dec_prbs_lock_cnt_tol_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_prbs_seed_ld_0", "cfg_ldpc_selftest_prbs_seed_ld_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_prbs_sel_0", "cfg_ldpc_selftest_prbs_sel_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_aeth_prbs_mode_en_0", "cfg_ldpc_aeth_prbs_mode_en_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_en_0", "cfg_ldpc_selftest_en_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_prbs_seed_0_0[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_prbs_seed_0_0", "cfg_ldpc_selftest_prbs_seed_0_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_prbs_seed_0_1[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_prbs_seed_0_1", "cfg_ldpc_selftest_prbs_seed_0_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_prbs_seed_0_2[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_prbs_seed_0_2", "cfg_ldpc_selftest_prbs_seed_0_2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_prbs_seed_0_3[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_prbs_seed_0_3", "cfg_ldpc_selftest_prbs_seed_0_3", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_prbs_seed_0_4[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_prbs_seed_0_4", "cfg_ldpc_selftest_prbs_seed_0_4", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_prbs_seed_0_5[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_prbs_seed_0_5", "cfg_ldpc_selftest_prbs_seed_0_5", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_prbs_seed_0_6[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_prbs_seed_0_6", "cfg_ldpc_selftest_prbs_seed_0_6", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_prbs_seed_0_7[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_prbs_seed_0_7", "cfg_ldpc_selftest_prbs_seed_0_7", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_error_rate_0[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_enc_error_rate_0", "cfg_ldpc_selftest_enc_error_rate_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_error_mask_0_0[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_enc_error_mask_0_0", "cfg_ldpc_selftest_enc_error_mask_0_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_error_mask_0_1[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_enc_error_mask_0_1", "cfg_ldpc_selftest_enc_error_mask_0_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_error_mask_0_2[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_enc_error_mask_0_2", "cfg_ldpc_selftest_enc_error_mask_0_2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_error_mask_0_3[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_enc_error_mask_0_3", "cfg_ldpc_selftest_enc_error_mask_0_3", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_error_mask_0_4[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_enc_error_mask_0_4", "cfg_ldpc_selftest_enc_error_mask_0_4", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_error_mask_0_5[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_enc_error_mask_0_5", "cfg_ldpc_selftest_enc_error_mask_0_5", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_error_mask_0_6[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_enc_error_mask_0_6", "cfg_ldpc_selftest_enc_error_mask_0_6", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_error_mask_0_7[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_enc_error_mask_0_7", "cfg_ldpc_selftest_enc_error_mask_0_7", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_prbs_chk_prbs_errors_0[]={
            BDMFMON_MAKE_PARM("ldpc_dec_prbs_chk_error_cnt_0", "ldpc_dec_prbs_chk_error_cnt_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_config_1[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_aeth_prbs_mode_header_sync_tol_1", "cfg_ldpc_aeth_prbs_mode_header_sync_tol_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_aeth_prbs_bd_ham_dist_1", "cfg_ldpc_aeth_prbs_bd_ham_dist_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_dec_prbs_lock_cnt_tol_1", "cfg_ldpc_dec_prbs_lock_cnt_tol_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_prbs_seed_ld_1", "cfg_ldpc_selftest_prbs_seed_ld_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_prbs_sel_1", "cfg_ldpc_selftest_prbs_sel_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_aeth_prbs_mode_en_1", "cfg_ldpc_aeth_prbs_mode_en_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_en_1", "cfg_ldpc_selftest_en_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_prbs_seed_1_0[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_prbs_seed_1_0", "cfg_ldpc_selftest_prbs_seed_1_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_prbs_seed_1_1[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_prbs_seed_1_1", "cfg_ldpc_selftest_prbs_seed_1_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_prbs_seed_1_2[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_prbs_seed_1_2", "cfg_ldpc_selftest_prbs_seed_1_2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_prbs_seed_1_3[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_prbs_seed_1_3", "cfg_ldpc_selftest_prbs_seed_1_3", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_prbs_seed_1_4[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_prbs_seed_1_4", "cfg_ldpc_selftest_prbs_seed_1_4", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_prbs_seed_1_5[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_prbs_seed_1_5", "cfg_ldpc_selftest_prbs_seed_1_5", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_prbs_seed_1_6[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_prbs_seed_1_6", "cfg_ldpc_selftest_prbs_seed_1_6", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_prbs_seed_1_7[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_prbs_seed_1_7", "cfg_ldpc_selftest_prbs_seed_1_7", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_error_rate_1[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_enc_error_rate_1", "cfg_ldpc_selftest_enc_error_rate_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_error_mask_1_0[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_enc_error_mask_1_0", "cfg_ldpc_selftest_enc_error_mask_1_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_error_mask_1_1[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_enc_error_mask_1_1", "cfg_ldpc_selftest_enc_error_mask_1_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_error_mask_1_2[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_enc_error_mask_1_2", "cfg_ldpc_selftest_enc_error_mask_1_2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_error_mask_1_3[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_enc_error_mask_1_3", "cfg_ldpc_selftest_enc_error_mask_1_3", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_error_mask_1_4[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_enc_error_mask_1_4", "cfg_ldpc_selftest_enc_error_mask_1_4", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_error_mask_1_5[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_enc_error_mask_1_5", "cfg_ldpc_selftest_enc_error_mask_1_5", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_error_mask_1_6[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_enc_error_mask_1_6", "cfg_ldpc_selftest_enc_error_mask_1_6", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_error_mask_1_7[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_selftest_enc_error_mask_1_7", "cfg_ldpc_selftest_enc_error_mask_1_7", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_dec_self_test_prbs_chk_prbs_errors_1[]={
            BDMFMON_MAKE_PARM("ldpc_dec_prbs_chk_error_cnt_1", "ldpc_dec_prbs_chk_error_cnt_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_aeth_prbs_self_test_ham_pat_0[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_aeth_prbs_bd_ham_pat_0", "cfg_ldpc_aeth_prbs_bd_ham_pat_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_aeth_prbs_self_test_ham_pat_1[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_aeth_prbs_bd_ham_pat_1", "cfg_ldpc_aeth_prbs_bd_ham_pat_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_aeth_prbs_self_test_ham_pat_2[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_aeth_prbs_bd_ham_pat_2", "cfg_ldpc_aeth_prbs_bd_ham_pat_2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_aeth_prbs_self_test_ham_pat_3[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_aeth_prbs_bd_ham_pat_3", "cfg_ldpc_aeth_prbs_bd_ham_pat_3", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_aeth_prbs_self_test_ham_pat_4[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_aeth_prbs_bd_ham_pat_4", "cfg_ldpc_aeth_prbs_bd_ham_pat_4", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_aeth_prbs_self_test_ham_pat_5[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_aeth_prbs_bd_ham_pat_5", "cfg_ldpc_aeth_prbs_bd_ham_pat_5", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_aeth_prbs_self_test_ham_pat_6[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_aeth_prbs_bd_ham_pat_6", "cfg_ldpc_aeth_prbs_bd_ham_pat_6", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ldpc_aeth_prbs_self_test_gen_rate[]={
            BDMFMON_MAKE_PARM("cfg_ldpc_enc_prbs_gen_rate", "cfg_ldpc_enc_prbs_gen_rate", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="ldpc_soft_reset", .val=BDMF_ldpc_soft_reset, .parms=set_ldpc_soft_reset },
            { .name="ldpc_int", .val=BDMF_ldpc_int, .parms=set_ldpc_int },
            { .name="ldpc_int_mask", .val=BDMF_ldpc_int_mask, .parms=set_ldpc_int_mask },
            { .name="ldpc_cwb_ctrl_0", .val=BDMF_ldpc_cwb_ctrl_0, .parms=set_ldpc_cwb_ctrl_0 },
            { .name="ldpc_cwb_ctrl_1", .val=BDMF_ldpc_cwb_ctrl_1, .parms=set_ldpc_cwb_ctrl_1 },
            { .name="ldpc_cwb_ctrl_2", .val=BDMF_ldpc_cwb_ctrl_2, .parms=set_ldpc_cwb_ctrl_2 },
            { .name="ldpc_cwb_ctrl_3", .val=BDMF_ldpc_cwb_ctrl_3, .parms=set_ldpc_cwb_ctrl_3 },
            { .name="ldpc_cwb_fill_thresh_0", .val=BDMF_ldpc_cwb_fill_thresh_0, .parms=set_ldpc_cwb_fill_thresh_0 },
            { .name="ldpc_cwb_fill_thresh_1", .val=BDMF_ldpc_cwb_fill_thresh_1, .parms=set_ldpc_cwb_fill_thresh_1 },
            { .name="ldpc_cwb_fill_thresh_2", .val=BDMF_ldpc_cwb_fill_thresh_2, .parms=set_ldpc_cwb_fill_thresh_2 },
            { .name="ldpc_cwb_fill_thresh_3", .val=BDMF_ldpc_cwb_fill_thresh_3, .parms=set_ldpc_cwb_fill_thresh_3 },
            { .name="ldpc_arb_config", .val=BDMF_ldpc_arb_config, .parms=set_ldpc_arb_config },
            { .name="ldpc_dec_ctrl_0", .val=BDMF_ldpc_dec_ctrl_0, .parms=set_ldpc_dec_ctrl_0 },
            { .name="ldpc_dec_scale_0", .val=BDMF_ldpc_dec_scale_0, .parms=set_ldpc_dec_scale_0 },
            { .name="ldpc_dec_llr_max_0", .val=BDMF_ldpc_dec_llr_max_0, .parms=set_ldpc_dec_llr_max_0 },
            { .name="ldpc_dec_llr_scale_0", .val=BDMF_ldpc_dec_llr_scale_0, .parms=set_ldpc_dec_llr_scale_0 },
            { .name="ldpc_dec_per_onu_iter_profiles_0", .val=BDMF_ldpc_dec_per_onu_iter_profiles_0, .parms=set_ldpc_dec_per_onu_iter_profiles_0 },
            { .name="ldpc_dec_early_fail_det_0", .val=BDMF_ldpc_dec_early_fail_det_0, .parms=set_ldpc_dec_early_fail_det_0 },
            { .name="ldpc_dec_dyn_scaling_0", .val=BDMF_ldpc_dec_dyn_scaling_0, .parms=set_ldpc_dec_dyn_scaling_0 },
            { .name="ldpc_dec_dyn_scale_thresh_0_0", .val=BDMF_ldpc_dec_dyn_scale_thresh_0_0, .parms=set_ldpc_dec_dyn_scale_thresh_0_0 },
            { .name="ldpc_dec_dyn_scale_thresh_1_0", .val=BDMF_ldpc_dec_dyn_scale_thresh_1_0, .parms=set_ldpc_dec_dyn_scale_thresh_1_0 },
            { .name="ldpc_dec_load_det_0", .val=BDMF_ldpc_dec_load_det_0, .parms=set_ldpc_dec_load_det_0 },
            { .name="ldpc_dec_stat_cw_cnt_0", .val=BDMF_ldpc_dec_stat_cw_cnt_0, .parms=set_ldpc_dec_stat_cw_cnt_0 },
            { .name="ldpc_dec_stat_cw_fail_cnt_0", .val=BDMF_ldpc_dec_stat_cw_fail_cnt_0, .parms=set_ldpc_dec_stat_cw_fail_cnt_0 },
            { .name="ldpc_dec_stat_biterr_01_cnt_0", .val=BDMF_ldpc_dec_stat_biterr_01_cnt_0, .parms=set_ldpc_dec_stat_biterr_01_cnt_0 },
            { .name="ldpc_dec_stat_biterr_10_cnt_0", .val=BDMF_ldpc_dec_stat_biterr_10_cnt_0, .parms=set_ldpc_dec_stat_biterr_10_cnt_0 },
            { .name="ldpc_enc_itu_onu_tx_latency_cfg", .val=BDMF_ldpc_enc_itu_onu_tx_latency_cfg, .parms=set_ldpc_enc_itu_onu_tx_latency_cfg },
            { .name="ldpc_dec_ctrl_1", .val=BDMF_ldpc_dec_ctrl_1, .parms=set_ldpc_dec_ctrl_1 },
            { .name="ldpc_dec_scale_1", .val=BDMF_ldpc_dec_scale_1, .parms=set_ldpc_dec_scale_1 },
            { .name="ldpc_dec_llr_max_1", .val=BDMF_ldpc_dec_llr_max_1, .parms=set_ldpc_dec_llr_max_1 },
            { .name="ldpc_dec_llr_scale_1", .val=BDMF_ldpc_dec_llr_scale_1, .parms=set_ldpc_dec_llr_scale_1 },
            { .name="ldpc_dec_per_onu_iter_profiles_1", .val=BDMF_ldpc_dec_per_onu_iter_profiles_1, .parms=set_ldpc_dec_per_onu_iter_profiles_1 },
            { .name="ldpc_dec_early_fail_det_1", .val=BDMF_ldpc_dec_early_fail_det_1, .parms=set_ldpc_dec_early_fail_det_1 },
            { .name="ldpc_dec_dyn_scaling_1", .val=BDMF_ldpc_dec_dyn_scaling_1, .parms=set_ldpc_dec_dyn_scaling_1 },
            { .name="ldpc_dec_dyn_scale_thresh_0_1", .val=BDMF_ldpc_dec_dyn_scale_thresh_0_1, .parms=set_ldpc_dec_dyn_scale_thresh_0_1 },
            { .name="ldpc_dec_dyn_scale_thresh_1_1", .val=BDMF_ldpc_dec_dyn_scale_thresh_1_1, .parms=set_ldpc_dec_dyn_scale_thresh_1_1 },
            { .name="ldpc_dec_load_det_1", .val=BDMF_ldpc_dec_load_det_1, .parms=set_ldpc_dec_load_det_1 },
            { .name="ldpc_dec_stat_cw_cnt_1", .val=BDMF_ldpc_dec_stat_cw_cnt_1, .parms=set_ldpc_dec_stat_cw_cnt_1 },
            { .name="ldpc_dec_stat_cw_fail_cnt_1", .val=BDMF_ldpc_dec_stat_cw_fail_cnt_1, .parms=set_ldpc_dec_stat_cw_fail_cnt_1 },
            { .name="ldpc_dec_stat_biterr_01_cnt_1", .val=BDMF_ldpc_dec_stat_biterr_01_cnt_1, .parms=set_ldpc_dec_stat_biterr_01_cnt_1 },
            { .name="ldpc_dec_stat_biterr_10_cnt_1", .val=BDMF_ldpc_dec_stat_biterr_10_cnt_1, .parms=set_ldpc_dec_stat_biterr_10_cnt_1 },
            { .name="ldpc_dec_per_onu_iter_profile_map_0", .val=BDMF_ldpc_dec_per_onu_iter_profile_map_0, .parms=set_ldpc_dec_per_onu_iter_profile_map_0 },
            { .name="ldpc_dec_per_onu_iter_profile_map_1", .val=BDMF_ldpc_dec_per_onu_iter_profile_map_1, .parms=set_ldpc_dec_per_onu_iter_profile_map_1 },
            { .name="ldpc_dec_per_onu_iter_profile_map_2", .val=BDMF_ldpc_dec_per_onu_iter_profile_map_2, .parms=set_ldpc_dec_per_onu_iter_profile_map_2 },
            { .name="ldpc_dec_per_onu_iter_profile_map_3", .val=BDMF_ldpc_dec_per_onu_iter_profile_map_3, .parms=set_ldpc_dec_per_onu_iter_profile_map_3 },
            { .name="ldpc_dec_per_onu_iter_profile_map_4", .val=BDMF_ldpc_dec_per_onu_iter_profile_map_4, .parms=set_ldpc_dec_per_onu_iter_profile_map_4 },
            { .name="ldpc_dec_per_onu_iter_profile_map_5", .val=BDMF_ldpc_dec_per_onu_iter_profile_map_5, .parms=set_ldpc_dec_per_onu_iter_profile_map_5 },
            { .name="ldpc_dec_per_onu_iter_profile_map_6", .val=BDMF_ldpc_dec_per_onu_iter_profile_map_6, .parms=set_ldpc_dec_per_onu_iter_profile_map_6 },
            { .name="ldpc_dec_per_onu_iter_profile_map_7", .val=BDMF_ldpc_dec_per_onu_iter_profile_map_7, .parms=set_ldpc_dec_per_onu_iter_profile_map_7 },
            { .name="ldpc_dp_command", .val=BDMF_ldpc_dp_command, .parms=set_ldpc_dp_command },
            { .name="ldpc_dp_data0", .val=BDMF_ldpc_dp_data0, .parms=set_ldpc_dp_data0 },
            { .name="ldpc_dp_data1", .val=BDMF_ldpc_dp_data1, .parms=set_ldpc_dp_data1 },
            { .name="ldpc_dp_data2", .val=BDMF_ldpc_dp_data2, .parms=set_ldpc_dp_data2 },
            { .name="ldpc_dp_data3", .val=BDMF_ldpc_dp_data3, .parms=set_ldpc_dp_data3 },
            { .name="ldpc_dp_data4", .val=BDMF_ldpc_dp_data4, .parms=set_ldpc_dp_data4 },
            { .name="ldpc_dp_data5", .val=BDMF_ldpc_dp_data5, .parms=set_ldpc_dp_data5 },
            { .name="ldpc_dp_data6", .val=BDMF_ldpc_dp_data6, .parms=set_ldpc_dp_data6 },
            { .name="ldpc_dp_data7", .val=BDMF_ldpc_dp_data7, .parms=set_ldpc_dp_data7 },
            { .name="ldpc_dec_self_test_config_0", .val=BDMF_ldpc_dec_self_test_config_0, .parms=set_ldpc_dec_self_test_config_0 },
            { .name="ldpc_dec_self_test_prbs_seed_0_0", .val=BDMF_ldpc_dec_self_test_prbs_seed_0_0, .parms=set_ldpc_dec_self_test_prbs_seed_0_0 },
            { .name="ldpc_dec_self_test_prbs_seed_0_1", .val=BDMF_ldpc_dec_self_test_prbs_seed_0_1, .parms=set_ldpc_dec_self_test_prbs_seed_0_1 },
            { .name="ldpc_dec_self_test_prbs_seed_0_2", .val=BDMF_ldpc_dec_self_test_prbs_seed_0_2, .parms=set_ldpc_dec_self_test_prbs_seed_0_2 },
            { .name="ldpc_dec_self_test_prbs_seed_0_3", .val=BDMF_ldpc_dec_self_test_prbs_seed_0_3, .parms=set_ldpc_dec_self_test_prbs_seed_0_3 },
            { .name="ldpc_dec_self_test_prbs_seed_0_4", .val=BDMF_ldpc_dec_self_test_prbs_seed_0_4, .parms=set_ldpc_dec_self_test_prbs_seed_0_4 },
            { .name="ldpc_dec_self_test_prbs_seed_0_5", .val=BDMF_ldpc_dec_self_test_prbs_seed_0_5, .parms=set_ldpc_dec_self_test_prbs_seed_0_5 },
            { .name="ldpc_dec_self_test_prbs_seed_0_6", .val=BDMF_ldpc_dec_self_test_prbs_seed_0_6, .parms=set_ldpc_dec_self_test_prbs_seed_0_6 },
            { .name="ldpc_dec_self_test_prbs_seed_0_7", .val=BDMF_ldpc_dec_self_test_prbs_seed_0_7, .parms=set_ldpc_dec_self_test_prbs_seed_0_7 },
            { .name="ldpc_dec_self_test_error_rate_0", .val=BDMF_ldpc_dec_self_test_error_rate_0, .parms=set_ldpc_dec_self_test_error_rate_0 },
            { .name="ldpc_dec_self_test_error_mask_0_0", .val=BDMF_ldpc_dec_self_test_error_mask_0_0, .parms=set_ldpc_dec_self_test_error_mask_0_0 },
            { .name="ldpc_dec_self_test_error_mask_0_1", .val=BDMF_ldpc_dec_self_test_error_mask_0_1, .parms=set_ldpc_dec_self_test_error_mask_0_1 },
            { .name="ldpc_dec_self_test_error_mask_0_2", .val=BDMF_ldpc_dec_self_test_error_mask_0_2, .parms=set_ldpc_dec_self_test_error_mask_0_2 },
            { .name="ldpc_dec_self_test_error_mask_0_3", .val=BDMF_ldpc_dec_self_test_error_mask_0_3, .parms=set_ldpc_dec_self_test_error_mask_0_3 },
            { .name="ldpc_dec_self_test_error_mask_0_4", .val=BDMF_ldpc_dec_self_test_error_mask_0_4, .parms=set_ldpc_dec_self_test_error_mask_0_4 },
            { .name="ldpc_dec_self_test_error_mask_0_5", .val=BDMF_ldpc_dec_self_test_error_mask_0_5, .parms=set_ldpc_dec_self_test_error_mask_0_5 },
            { .name="ldpc_dec_self_test_error_mask_0_6", .val=BDMF_ldpc_dec_self_test_error_mask_0_6, .parms=set_ldpc_dec_self_test_error_mask_0_6 },
            { .name="ldpc_dec_self_test_error_mask_0_7", .val=BDMF_ldpc_dec_self_test_error_mask_0_7, .parms=set_ldpc_dec_self_test_error_mask_0_7 },
            { .name="ldpc_dec_self_test_prbs_chk_prbs_errors_0", .val=BDMF_ldpc_dec_self_test_prbs_chk_prbs_errors_0, .parms=set_ldpc_dec_self_test_prbs_chk_prbs_errors_0 },
            { .name="ldpc_dec_self_test_config_1", .val=BDMF_ldpc_dec_self_test_config_1, .parms=set_ldpc_dec_self_test_config_1 },
            { .name="ldpc_dec_self_test_prbs_seed_1_0", .val=BDMF_ldpc_dec_self_test_prbs_seed_1_0, .parms=set_ldpc_dec_self_test_prbs_seed_1_0 },
            { .name="ldpc_dec_self_test_prbs_seed_1_1", .val=BDMF_ldpc_dec_self_test_prbs_seed_1_1, .parms=set_ldpc_dec_self_test_prbs_seed_1_1 },
            { .name="ldpc_dec_self_test_prbs_seed_1_2", .val=BDMF_ldpc_dec_self_test_prbs_seed_1_2, .parms=set_ldpc_dec_self_test_prbs_seed_1_2 },
            { .name="ldpc_dec_self_test_prbs_seed_1_3", .val=BDMF_ldpc_dec_self_test_prbs_seed_1_3, .parms=set_ldpc_dec_self_test_prbs_seed_1_3 },
            { .name="ldpc_dec_self_test_prbs_seed_1_4", .val=BDMF_ldpc_dec_self_test_prbs_seed_1_4, .parms=set_ldpc_dec_self_test_prbs_seed_1_4 },
            { .name="ldpc_dec_self_test_prbs_seed_1_5", .val=BDMF_ldpc_dec_self_test_prbs_seed_1_5, .parms=set_ldpc_dec_self_test_prbs_seed_1_5 },
            { .name="ldpc_dec_self_test_prbs_seed_1_6", .val=BDMF_ldpc_dec_self_test_prbs_seed_1_6, .parms=set_ldpc_dec_self_test_prbs_seed_1_6 },
            { .name="ldpc_dec_self_test_prbs_seed_1_7", .val=BDMF_ldpc_dec_self_test_prbs_seed_1_7, .parms=set_ldpc_dec_self_test_prbs_seed_1_7 },
            { .name="ldpc_dec_self_test_error_rate_1", .val=BDMF_ldpc_dec_self_test_error_rate_1, .parms=set_ldpc_dec_self_test_error_rate_1 },
            { .name="ldpc_dec_self_test_error_mask_1_0", .val=BDMF_ldpc_dec_self_test_error_mask_1_0, .parms=set_ldpc_dec_self_test_error_mask_1_0 },
            { .name="ldpc_dec_self_test_error_mask_1_1", .val=BDMF_ldpc_dec_self_test_error_mask_1_1, .parms=set_ldpc_dec_self_test_error_mask_1_1 },
            { .name="ldpc_dec_self_test_error_mask_1_2", .val=BDMF_ldpc_dec_self_test_error_mask_1_2, .parms=set_ldpc_dec_self_test_error_mask_1_2 },
            { .name="ldpc_dec_self_test_error_mask_1_3", .val=BDMF_ldpc_dec_self_test_error_mask_1_3, .parms=set_ldpc_dec_self_test_error_mask_1_3 },
            { .name="ldpc_dec_self_test_error_mask_1_4", .val=BDMF_ldpc_dec_self_test_error_mask_1_4, .parms=set_ldpc_dec_self_test_error_mask_1_4 },
            { .name="ldpc_dec_self_test_error_mask_1_5", .val=BDMF_ldpc_dec_self_test_error_mask_1_5, .parms=set_ldpc_dec_self_test_error_mask_1_5 },
            { .name="ldpc_dec_self_test_error_mask_1_6", .val=BDMF_ldpc_dec_self_test_error_mask_1_6, .parms=set_ldpc_dec_self_test_error_mask_1_6 },
            { .name="ldpc_dec_self_test_error_mask_1_7", .val=BDMF_ldpc_dec_self_test_error_mask_1_7, .parms=set_ldpc_dec_self_test_error_mask_1_7 },
            { .name="ldpc_dec_self_test_prbs_chk_prbs_errors_1", .val=BDMF_ldpc_dec_self_test_prbs_chk_prbs_errors_1, .parms=set_ldpc_dec_self_test_prbs_chk_prbs_errors_1 },
            { .name="ldpc_aeth_prbs_self_test_ham_pat_0", .val=BDMF_ldpc_aeth_prbs_self_test_ham_pat_0, .parms=set_ldpc_aeth_prbs_self_test_ham_pat_0 },
            { .name="ldpc_aeth_prbs_self_test_ham_pat_1", .val=BDMF_ldpc_aeth_prbs_self_test_ham_pat_1, .parms=set_ldpc_aeth_prbs_self_test_ham_pat_1 },
            { .name="ldpc_aeth_prbs_self_test_ham_pat_2", .val=BDMF_ldpc_aeth_prbs_self_test_ham_pat_2, .parms=set_ldpc_aeth_prbs_self_test_ham_pat_2 },
            { .name="ldpc_aeth_prbs_self_test_ham_pat_3", .val=BDMF_ldpc_aeth_prbs_self_test_ham_pat_3, .parms=set_ldpc_aeth_prbs_self_test_ham_pat_3 },
            { .name="ldpc_aeth_prbs_self_test_ham_pat_4", .val=BDMF_ldpc_aeth_prbs_self_test_ham_pat_4, .parms=set_ldpc_aeth_prbs_self_test_ham_pat_4 },
            { .name="ldpc_aeth_prbs_self_test_ham_pat_5", .val=BDMF_ldpc_aeth_prbs_self_test_ham_pat_5, .parms=set_ldpc_aeth_prbs_self_test_ham_pat_5 },
            { .name="ldpc_aeth_prbs_self_test_ham_pat_6", .val=BDMF_ldpc_aeth_prbs_self_test_ham_pat_6, .parms=set_ldpc_aeth_prbs_self_test_ham_pat_6 },
            { .name="ldpc_aeth_prbs_self_test_gen_rate", .val=BDMF_ldpc_aeth_prbs_self_test_gen_rate, .parms=set_ldpc_aeth_prbs_self_test_gen_rate },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "set", "set", bcm_ldpc_cli_set,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_cmd_parm_t set_default[]={
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="ldpc_soft_reset", .val=BDMF_ldpc_soft_reset, .parms=set_default },
            { .name="ldpc_int", .val=BDMF_ldpc_int, .parms=set_default },
            { .name="ldpc_int_mask", .val=BDMF_ldpc_int_mask, .parms=set_default },
            { .name="ldpc_cwb_ctrl_0", .val=BDMF_ldpc_cwb_ctrl_0, .parms=set_default },
            { .name="ldpc_cwb_ctrl_1", .val=BDMF_ldpc_cwb_ctrl_1, .parms=set_default },
            { .name="ldpc_cwb_ctrl_2", .val=BDMF_ldpc_cwb_ctrl_2, .parms=set_default },
            { .name="ldpc_cwb_ctrl_3", .val=BDMF_ldpc_cwb_ctrl_3, .parms=set_default },
            { .name="ldpc_cwb_fill_thresh_0", .val=BDMF_ldpc_cwb_fill_thresh_0, .parms=set_default },
            { .name="ldpc_cwb_fill_thresh_1", .val=BDMF_ldpc_cwb_fill_thresh_1, .parms=set_default },
            { .name="ldpc_cwb_fill_thresh_2", .val=BDMF_ldpc_cwb_fill_thresh_2, .parms=set_default },
            { .name="ldpc_cwb_fill_thresh_3", .val=BDMF_ldpc_cwb_fill_thresh_3, .parms=set_default },
            { .name="ldpc_arb_config", .val=BDMF_ldpc_arb_config, .parms=set_default },
            { .name="ldpc_dec_ctrl_0", .val=BDMF_ldpc_dec_ctrl_0, .parms=set_default },
            { .name="ldpc_dec_scale_0", .val=BDMF_ldpc_dec_scale_0, .parms=set_default },
            { .name="ldpc_dec_llr_max_0", .val=BDMF_ldpc_dec_llr_max_0, .parms=set_default },
            { .name="ldpc_dec_llr_scale_0", .val=BDMF_ldpc_dec_llr_scale_0, .parms=set_default },
            { .name="ldpc_dec_per_onu_iter_profiles_0", .val=BDMF_ldpc_dec_per_onu_iter_profiles_0, .parms=set_default },
            { .name="ldpc_dec_early_fail_det_0", .val=BDMF_ldpc_dec_early_fail_det_0, .parms=set_default },
            { .name="ldpc_dec_dyn_scaling_0", .val=BDMF_ldpc_dec_dyn_scaling_0, .parms=set_default },
            { .name="ldpc_dec_dyn_scale_thresh_0_0", .val=BDMF_ldpc_dec_dyn_scale_thresh_0_0, .parms=set_default },
            { .name="ldpc_dec_dyn_scale_thresh_1_0", .val=BDMF_ldpc_dec_dyn_scale_thresh_1_0, .parms=set_default },
            { .name="ldpc_dec_load_det_0", .val=BDMF_ldpc_dec_load_det_0, .parms=set_default },
            { .name="ldpc_dec_stat_cw_cnt_0", .val=BDMF_ldpc_dec_stat_cw_cnt_0, .parms=set_default },
            { .name="ldpc_dec_stat_cw_fail_cnt_0", .val=BDMF_ldpc_dec_stat_cw_fail_cnt_0, .parms=set_default },
            { .name="ldpc_dec_stat_biterr_01_cnt_0", .val=BDMF_ldpc_dec_stat_biterr_01_cnt_0, .parms=set_default },
            { .name="ldpc_dec_stat_biterr_10_cnt_0", .val=BDMF_ldpc_dec_stat_biterr_10_cnt_0, .parms=set_default },
            { .name="ldpc_enc_itu_onu_tx_latency_cfg", .val=BDMF_ldpc_enc_itu_onu_tx_latency_cfg, .parms=set_default },
            { .name="ldpc_dec_ctrl_1", .val=BDMF_ldpc_dec_ctrl_1, .parms=set_default },
            { .name="ldpc_dec_scale_1", .val=BDMF_ldpc_dec_scale_1, .parms=set_default },
            { .name="ldpc_dec_llr_max_1", .val=BDMF_ldpc_dec_llr_max_1, .parms=set_default },
            { .name="ldpc_dec_llr_scale_1", .val=BDMF_ldpc_dec_llr_scale_1, .parms=set_default },
            { .name="ldpc_dec_per_onu_iter_profiles_1", .val=BDMF_ldpc_dec_per_onu_iter_profiles_1, .parms=set_default },
            { .name="ldpc_dec_early_fail_det_1", .val=BDMF_ldpc_dec_early_fail_det_1, .parms=set_default },
            { .name="ldpc_dec_dyn_scaling_1", .val=BDMF_ldpc_dec_dyn_scaling_1, .parms=set_default },
            { .name="ldpc_dec_dyn_scale_thresh_0_1", .val=BDMF_ldpc_dec_dyn_scale_thresh_0_1, .parms=set_default },
            { .name="ldpc_dec_dyn_scale_thresh_1_1", .val=BDMF_ldpc_dec_dyn_scale_thresh_1_1, .parms=set_default },
            { .name="ldpc_dec_load_det_1", .val=BDMF_ldpc_dec_load_det_1, .parms=set_default },
            { .name="ldpc_dec_stat_cw_cnt_1", .val=BDMF_ldpc_dec_stat_cw_cnt_1, .parms=set_default },
            { .name="ldpc_dec_stat_cw_fail_cnt_1", .val=BDMF_ldpc_dec_stat_cw_fail_cnt_1, .parms=set_default },
            { .name="ldpc_dec_stat_biterr_01_cnt_1", .val=BDMF_ldpc_dec_stat_biterr_01_cnt_1, .parms=set_default },
            { .name="ldpc_dec_stat_biterr_10_cnt_1", .val=BDMF_ldpc_dec_stat_biterr_10_cnt_1, .parms=set_default },
            { .name="ldpc_dec_per_onu_iter_profile_map_0", .val=BDMF_ldpc_dec_per_onu_iter_profile_map_0, .parms=set_default },
            { .name="ldpc_dec_per_onu_iter_profile_map_1", .val=BDMF_ldpc_dec_per_onu_iter_profile_map_1, .parms=set_default },
            { .name="ldpc_dec_per_onu_iter_profile_map_2", .val=BDMF_ldpc_dec_per_onu_iter_profile_map_2, .parms=set_default },
            { .name="ldpc_dec_per_onu_iter_profile_map_3", .val=BDMF_ldpc_dec_per_onu_iter_profile_map_3, .parms=set_default },
            { .name="ldpc_dec_per_onu_iter_profile_map_4", .val=BDMF_ldpc_dec_per_onu_iter_profile_map_4, .parms=set_default },
            { .name="ldpc_dec_per_onu_iter_profile_map_5", .val=BDMF_ldpc_dec_per_onu_iter_profile_map_5, .parms=set_default },
            { .name="ldpc_dec_per_onu_iter_profile_map_6", .val=BDMF_ldpc_dec_per_onu_iter_profile_map_6, .parms=set_default },
            { .name="ldpc_dec_per_onu_iter_profile_map_7", .val=BDMF_ldpc_dec_per_onu_iter_profile_map_7, .parms=set_default },
            { .name="ldpc_dp_command", .val=BDMF_ldpc_dp_command, .parms=set_default },
            { .name="ldpc_dp_data0", .val=BDMF_ldpc_dp_data0, .parms=set_default },
            { .name="ldpc_dp_data1", .val=BDMF_ldpc_dp_data1, .parms=set_default },
            { .name="ldpc_dp_data2", .val=BDMF_ldpc_dp_data2, .parms=set_default },
            { .name="ldpc_dp_data3", .val=BDMF_ldpc_dp_data3, .parms=set_default },
            { .name="ldpc_dp_data4", .val=BDMF_ldpc_dp_data4, .parms=set_default },
            { .name="ldpc_dp_data5", .val=BDMF_ldpc_dp_data5, .parms=set_default },
            { .name="ldpc_dp_data6", .val=BDMF_ldpc_dp_data6, .parms=set_default },
            { .name="ldpc_dp_data7", .val=BDMF_ldpc_dp_data7, .parms=set_default },
            { .name="ldpc_dec_self_test_config_0", .val=BDMF_ldpc_dec_self_test_config_0, .parms=set_default },
            { .name="ldpc_dec_self_test_prbs_seed_0_0", .val=BDMF_ldpc_dec_self_test_prbs_seed_0_0, .parms=set_default },
            { .name="ldpc_dec_self_test_prbs_seed_0_1", .val=BDMF_ldpc_dec_self_test_prbs_seed_0_1, .parms=set_default },
            { .name="ldpc_dec_self_test_prbs_seed_0_2", .val=BDMF_ldpc_dec_self_test_prbs_seed_0_2, .parms=set_default },
            { .name="ldpc_dec_self_test_prbs_seed_0_3", .val=BDMF_ldpc_dec_self_test_prbs_seed_0_3, .parms=set_default },
            { .name="ldpc_dec_self_test_prbs_seed_0_4", .val=BDMF_ldpc_dec_self_test_prbs_seed_0_4, .parms=set_default },
            { .name="ldpc_dec_self_test_prbs_seed_0_5", .val=BDMF_ldpc_dec_self_test_prbs_seed_0_5, .parms=set_default },
            { .name="ldpc_dec_self_test_prbs_seed_0_6", .val=BDMF_ldpc_dec_self_test_prbs_seed_0_6, .parms=set_default },
            { .name="ldpc_dec_self_test_prbs_seed_0_7", .val=BDMF_ldpc_dec_self_test_prbs_seed_0_7, .parms=set_default },
            { .name="ldpc_dec_self_test_error_rate_0", .val=BDMF_ldpc_dec_self_test_error_rate_0, .parms=set_default },
            { .name="ldpc_dec_self_test_error_mask_0_0", .val=BDMF_ldpc_dec_self_test_error_mask_0_0, .parms=set_default },
            { .name="ldpc_dec_self_test_error_mask_0_1", .val=BDMF_ldpc_dec_self_test_error_mask_0_1, .parms=set_default },
            { .name="ldpc_dec_self_test_error_mask_0_2", .val=BDMF_ldpc_dec_self_test_error_mask_0_2, .parms=set_default },
            { .name="ldpc_dec_self_test_error_mask_0_3", .val=BDMF_ldpc_dec_self_test_error_mask_0_3, .parms=set_default },
            { .name="ldpc_dec_self_test_error_mask_0_4", .val=BDMF_ldpc_dec_self_test_error_mask_0_4, .parms=set_default },
            { .name="ldpc_dec_self_test_error_mask_0_5", .val=BDMF_ldpc_dec_self_test_error_mask_0_5, .parms=set_default },
            { .name="ldpc_dec_self_test_error_mask_0_6", .val=BDMF_ldpc_dec_self_test_error_mask_0_6, .parms=set_default },
            { .name="ldpc_dec_self_test_error_mask_0_7", .val=BDMF_ldpc_dec_self_test_error_mask_0_7, .parms=set_default },
            { .name="ldpc_dec_self_test_prbs_chk_status_0", .val=BDMF_ldpc_dec_self_test_prbs_chk_status_0, .parms=set_default },
            { .name="ldpc_dec_self_test_prbs_chk_prbs_errors_0", .val=BDMF_ldpc_dec_self_test_prbs_chk_prbs_errors_0, .parms=set_default },
            { .name="ldpc_dec_self_test_config_1", .val=BDMF_ldpc_dec_self_test_config_1, .parms=set_default },
            { .name="ldpc_dec_self_test_prbs_seed_1_0", .val=BDMF_ldpc_dec_self_test_prbs_seed_1_0, .parms=set_default },
            { .name="ldpc_dec_self_test_prbs_seed_1_1", .val=BDMF_ldpc_dec_self_test_prbs_seed_1_1, .parms=set_default },
            { .name="ldpc_dec_self_test_prbs_seed_1_2", .val=BDMF_ldpc_dec_self_test_prbs_seed_1_2, .parms=set_default },
            { .name="ldpc_dec_self_test_prbs_seed_1_3", .val=BDMF_ldpc_dec_self_test_prbs_seed_1_3, .parms=set_default },
            { .name="ldpc_dec_self_test_prbs_seed_1_4", .val=BDMF_ldpc_dec_self_test_prbs_seed_1_4, .parms=set_default },
            { .name="ldpc_dec_self_test_prbs_seed_1_5", .val=BDMF_ldpc_dec_self_test_prbs_seed_1_5, .parms=set_default },
            { .name="ldpc_dec_self_test_prbs_seed_1_6", .val=BDMF_ldpc_dec_self_test_prbs_seed_1_6, .parms=set_default },
            { .name="ldpc_dec_self_test_prbs_seed_1_7", .val=BDMF_ldpc_dec_self_test_prbs_seed_1_7, .parms=set_default },
            { .name="ldpc_dec_self_test_error_rate_1", .val=BDMF_ldpc_dec_self_test_error_rate_1, .parms=set_default },
            { .name="ldpc_dec_self_test_error_mask_1_0", .val=BDMF_ldpc_dec_self_test_error_mask_1_0, .parms=set_default },
            { .name="ldpc_dec_self_test_error_mask_1_1", .val=BDMF_ldpc_dec_self_test_error_mask_1_1, .parms=set_default },
            { .name="ldpc_dec_self_test_error_mask_1_2", .val=BDMF_ldpc_dec_self_test_error_mask_1_2, .parms=set_default },
            { .name="ldpc_dec_self_test_error_mask_1_3", .val=BDMF_ldpc_dec_self_test_error_mask_1_3, .parms=set_default },
            { .name="ldpc_dec_self_test_error_mask_1_4", .val=BDMF_ldpc_dec_self_test_error_mask_1_4, .parms=set_default },
            { .name="ldpc_dec_self_test_error_mask_1_5", .val=BDMF_ldpc_dec_self_test_error_mask_1_5, .parms=set_default },
            { .name="ldpc_dec_self_test_error_mask_1_6", .val=BDMF_ldpc_dec_self_test_error_mask_1_6, .parms=set_default },
            { .name="ldpc_dec_self_test_error_mask_1_7", .val=BDMF_ldpc_dec_self_test_error_mask_1_7, .parms=set_default },
            { .name="ldpc_dec_self_test_prbs_chk_status_1", .val=BDMF_ldpc_dec_self_test_prbs_chk_status_1, .parms=set_default },
            { .name="ldpc_dec_self_test_prbs_chk_prbs_errors_1", .val=BDMF_ldpc_dec_self_test_prbs_chk_prbs_errors_1, .parms=set_default },
            { .name="ldpc_bpcm_zone_active", .val=BDMF_ldpc_bpcm_zone_active, .parms=set_default },
            { .name="ldpc_aeth_prbs_self_test_ham_pat_0", .val=BDMF_ldpc_aeth_prbs_self_test_ham_pat_0, .parms=set_default },
            { .name="ldpc_aeth_prbs_self_test_ham_pat_1", .val=BDMF_ldpc_aeth_prbs_self_test_ham_pat_1, .parms=set_default },
            { .name="ldpc_aeth_prbs_self_test_ham_pat_2", .val=BDMF_ldpc_aeth_prbs_self_test_ham_pat_2, .parms=set_default },
            { .name="ldpc_aeth_prbs_self_test_ham_pat_3", .val=BDMF_ldpc_aeth_prbs_self_test_ham_pat_3, .parms=set_default },
            { .name="ldpc_aeth_prbs_self_test_ham_pat_4", .val=BDMF_ldpc_aeth_prbs_self_test_ham_pat_4, .parms=set_default },
            { .name="ldpc_aeth_prbs_self_test_ham_pat_5", .val=BDMF_ldpc_aeth_prbs_self_test_ham_pat_5, .parms=set_default },
            { .name="ldpc_aeth_prbs_self_test_ham_pat_6", .val=BDMF_ldpc_aeth_prbs_self_test_ham_pat_6, .parms=set_default },
            { .name="ldpc_aeth_prbs_self_test_gen_rate", .val=BDMF_ldpc_aeth_prbs_self_test_gen_rate, .parms=set_default },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "get", "get", bcm_ldpc_cli_get,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_test_method[] = {
            { .name="low" , .val=bdmf_test_method_low },
            { .name="mid" , .val=bdmf_test_method_mid },
            { .name="high" , .val=bdmf_test_method_high },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "test", "test", bcm_ldpc_cli_test,
            BDMFMON_MAKE_PARM_ENUM("method", "low: 0000, mid: 1000, high: 1111", enum_table_test_method, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_address[] = {
            { .name="LDPC_SOFT_RESET" , .val=bdmf_address_ldpc_soft_reset },
            { .name="LDPC_INT" , .val=bdmf_address_ldpc_int },
            { .name="LDPC_INT_MASK" , .val=bdmf_address_ldpc_int_mask },
            { .name="LDPC_CWB_CTRL_0" , .val=bdmf_address_ldpc_cwb_ctrl_0 },
            { .name="LDPC_CWB_CTRL_1" , .val=bdmf_address_ldpc_cwb_ctrl_1 },
            { .name="LDPC_CWB_CTRL_2" , .val=bdmf_address_ldpc_cwb_ctrl_2 },
            { .name="LDPC_CWB_CTRL_3" , .val=bdmf_address_ldpc_cwb_ctrl_3 },
            { .name="LDPC_CWB_FILL_THRESH_0" , .val=bdmf_address_ldpc_cwb_fill_thresh_0 },
            { .name="LDPC_CWB_FILL_THRESH_1" , .val=bdmf_address_ldpc_cwb_fill_thresh_1 },
            { .name="LDPC_CWB_FILL_THRESH_2" , .val=bdmf_address_ldpc_cwb_fill_thresh_2 },
            { .name="LDPC_CWB_FILL_THRESH_3" , .val=bdmf_address_ldpc_cwb_fill_thresh_3 },
            { .name="LDPC_ARB_CONFIG" , .val=bdmf_address_ldpc_arb_config },
            { .name="LDPC_DEC_CTRL_0" , .val=bdmf_address_ldpc_dec_ctrl_0 },
            { .name="LDPC_DEC_SCALE_0" , .val=bdmf_address_ldpc_dec_scale_0 },
            { .name="LDPC_DEC_LLR_MAX_0" , .val=bdmf_address_ldpc_dec_llr_max_0 },
            { .name="LDPC_DEC_LLR_SCALE_0" , .val=bdmf_address_ldpc_dec_llr_scale_0 },
            { .name="LDPC_DEC_PER_ONU_ITER_PROFILES_0" , .val=bdmf_address_ldpc_dec_per_onu_iter_profiles_0 },
            { .name="LDPC_DEC_EARLY_FAIL_DET_0" , .val=bdmf_address_ldpc_dec_early_fail_det_0 },
            { .name="LDPC_DEC_DYN_SCALING_0" , .val=bdmf_address_ldpc_dec_dyn_scaling_0 },
            { .name="LDPC_DEC_DYN_SCALE_THRESH_0_0" , .val=bdmf_address_ldpc_dec_dyn_scale_thresh_0_0 },
            { .name="LDPC_DEC_DYN_SCALE_THRESH_1_0" , .val=bdmf_address_ldpc_dec_dyn_scale_thresh_1_0 },
            { .name="LDPC_DEC_LOAD_DET_0" , .val=bdmf_address_ldpc_dec_load_det_0 },
            { .name="LDPC_DEC_STAT_CW_CNT_0" , .val=bdmf_address_ldpc_dec_stat_cw_cnt_0 },
            { .name="LDPC_DEC_STAT_CW_FAIL_CNT_0" , .val=bdmf_address_ldpc_dec_stat_cw_fail_cnt_0 },
            { .name="LDPC_DEC_STAT_BITERR_01_CNT_0" , .val=bdmf_address_ldpc_dec_stat_biterr_01_cnt_0 },
            { .name="LDPC_DEC_STAT_BITERR_10_CNT_0" , .val=bdmf_address_ldpc_dec_stat_biterr_10_cnt_0 },
            { .name="LDPC_ENC_ITU_ONU_TX_LATENCY_CFG" , .val=bdmf_address_ldpc_enc_itu_onu_tx_latency_cfg },
            { .name="LDPC_DEC_CTRL_1" , .val=bdmf_address_ldpc_dec_ctrl_1 },
            { .name="LDPC_DEC_SCALE_1" , .val=bdmf_address_ldpc_dec_scale_1 },
            { .name="LDPC_DEC_LLR_MAX_1" , .val=bdmf_address_ldpc_dec_llr_max_1 },
            { .name="LDPC_DEC_LLR_SCALE_1" , .val=bdmf_address_ldpc_dec_llr_scale_1 },
            { .name="LDPC_DEC_PER_ONU_ITER_PROFILES_1" , .val=bdmf_address_ldpc_dec_per_onu_iter_profiles_1 },
            { .name="LDPC_DEC_EARLY_FAIL_DET_1" , .val=bdmf_address_ldpc_dec_early_fail_det_1 },
            { .name="LDPC_DEC_DYN_SCALING_1" , .val=bdmf_address_ldpc_dec_dyn_scaling_1 },
            { .name="LDPC_DEC_DYN_SCALE_THRESH_0_1" , .val=bdmf_address_ldpc_dec_dyn_scale_thresh_0_1 },
            { .name="LDPC_DEC_DYN_SCALE_THRESH_1_1" , .val=bdmf_address_ldpc_dec_dyn_scale_thresh_1_1 },
            { .name="LDPC_DEC_LOAD_DET_1" , .val=bdmf_address_ldpc_dec_load_det_1 },
            { .name="LDPC_DEC_STAT_CW_CNT_1" , .val=bdmf_address_ldpc_dec_stat_cw_cnt_1 },
            { .name="LDPC_DEC_STAT_CW_FAIL_CNT_1" , .val=bdmf_address_ldpc_dec_stat_cw_fail_cnt_1 },
            { .name="LDPC_DEC_STAT_BITERR_01_CNT_1" , .val=bdmf_address_ldpc_dec_stat_biterr_01_cnt_1 },
            { .name="LDPC_DEC_STAT_BITERR_10_CNT_1" , .val=bdmf_address_ldpc_dec_stat_biterr_10_cnt_1 },
            { .name="LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_0" , .val=bdmf_address_ldpc_dec_per_onu_iter_profile_map_0 },
            { .name="LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_1" , .val=bdmf_address_ldpc_dec_per_onu_iter_profile_map_1 },
            { .name="LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_2" , .val=bdmf_address_ldpc_dec_per_onu_iter_profile_map_2 },
            { .name="LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_3" , .val=bdmf_address_ldpc_dec_per_onu_iter_profile_map_3 },
            { .name="LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_4" , .val=bdmf_address_ldpc_dec_per_onu_iter_profile_map_4 },
            { .name="LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_5" , .val=bdmf_address_ldpc_dec_per_onu_iter_profile_map_5 },
            { .name="LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_6" , .val=bdmf_address_ldpc_dec_per_onu_iter_profile_map_6 },
            { .name="LDPC_DEC_PER_ONU_ITER_PROFILE_MAP_7" , .val=bdmf_address_ldpc_dec_per_onu_iter_profile_map_7 },
            { .name="LDPC_DP_COMMAND" , .val=bdmf_address_ldpc_dp_command },
            { .name="LDPC_DP_DATA0" , .val=bdmf_address_ldpc_dp_data0 },
            { .name="LDPC_DP_DATA1" , .val=bdmf_address_ldpc_dp_data1 },
            { .name="LDPC_DP_DATA2" , .val=bdmf_address_ldpc_dp_data2 },
            { .name="LDPC_DP_DATA3" , .val=bdmf_address_ldpc_dp_data3 },
            { .name="LDPC_DP_DATA4" , .val=bdmf_address_ldpc_dp_data4 },
            { .name="LDPC_DP_DATA5" , .val=bdmf_address_ldpc_dp_data5 },
            { .name="LDPC_DP_DATA6" , .val=bdmf_address_ldpc_dp_data6 },
            { .name="LDPC_DP_DATA7" , .val=bdmf_address_ldpc_dp_data7 },
            { .name="LDPC_DEC_SELF_TEST_CONFIG_0" , .val=bdmf_address_ldpc_dec_self_test_config_0 },
            { .name="LDPC_DEC_SELF_TEST_PRBS_SEED_0_0" , .val=bdmf_address_ldpc_dec_self_test_prbs_seed_0_0 },
            { .name="LDPC_DEC_SELF_TEST_PRBS_SEED_0_1" , .val=bdmf_address_ldpc_dec_self_test_prbs_seed_0_1 },
            { .name="LDPC_DEC_SELF_TEST_PRBS_SEED_0_2" , .val=bdmf_address_ldpc_dec_self_test_prbs_seed_0_2 },
            { .name="LDPC_DEC_SELF_TEST_PRBS_SEED_0_3" , .val=bdmf_address_ldpc_dec_self_test_prbs_seed_0_3 },
            { .name="LDPC_DEC_SELF_TEST_PRBS_SEED_0_4" , .val=bdmf_address_ldpc_dec_self_test_prbs_seed_0_4 },
            { .name="LDPC_DEC_SELF_TEST_PRBS_SEED_0_5" , .val=bdmf_address_ldpc_dec_self_test_prbs_seed_0_5 },
            { .name="LDPC_DEC_SELF_TEST_PRBS_SEED_0_6" , .val=bdmf_address_ldpc_dec_self_test_prbs_seed_0_6 },
            { .name="LDPC_DEC_SELF_TEST_PRBS_SEED_0_7" , .val=bdmf_address_ldpc_dec_self_test_prbs_seed_0_7 },
            { .name="LDPC_DEC_SELF_TEST_ERROR_RATE_0" , .val=bdmf_address_ldpc_dec_self_test_error_rate_0 },
            { .name="LDPC_DEC_SELF_TEST_ERROR_MASK_0_0" , .val=bdmf_address_ldpc_dec_self_test_error_mask_0_0 },
            { .name="LDPC_DEC_SELF_TEST_ERROR_MASK_0_1" , .val=bdmf_address_ldpc_dec_self_test_error_mask_0_1 },
            { .name="LDPC_DEC_SELF_TEST_ERROR_MASK_0_2" , .val=bdmf_address_ldpc_dec_self_test_error_mask_0_2 },
            { .name="LDPC_DEC_SELF_TEST_ERROR_MASK_0_3" , .val=bdmf_address_ldpc_dec_self_test_error_mask_0_3 },
            { .name="LDPC_DEC_SELF_TEST_ERROR_MASK_0_4" , .val=bdmf_address_ldpc_dec_self_test_error_mask_0_4 },
            { .name="LDPC_DEC_SELF_TEST_ERROR_MASK_0_5" , .val=bdmf_address_ldpc_dec_self_test_error_mask_0_5 },
            { .name="LDPC_DEC_SELF_TEST_ERROR_MASK_0_6" , .val=bdmf_address_ldpc_dec_self_test_error_mask_0_6 },
            { .name="LDPC_DEC_SELF_TEST_ERROR_MASK_0_7" , .val=bdmf_address_ldpc_dec_self_test_error_mask_0_7 },
            { .name="LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_0" , .val=bdmf_address_ldpc_dec_self_test_prbs_chk_status_0 },
            { .name="LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_0" , .val=bdmf_address_ldpc_dec_self_test_prbs_chk_prbs_errors_0 },
            { .name="LDPC_DEC_SELF_TEST_CONFIG_1" , .val=bdmf_address_ldpc_dec_self_test_config_1 },
            { .name="LDPC_DEC_SELF_TEST_PRBS_SEED_1_0" , .val=bdmf_address_ldpc_dec_self_test_prbs_seed_1_0 },
            { .name="LDPC_DEC_SELF_TEST_PRBS_SEED_1_1" , .val=bdmf_address_ldpc_dec_self_test_prbs_seed_1_1 },
            { .name="LDPC_DEC_SELF_TEST_PRBS_SEED_1_2" , .val=bdmf_address_ldpc_dec_self_test_prbs_seed_1_2 },
            { .name="LDPC_DEC_SELF_TEST_PRBS_SEED_1_3" , .val=bdmf_address_ldpc_dec_self_test_prbs_seed_1_3 },
            { .name="LDPC_DEC_SELF_TEST_PRBS_SEED_1_4" , .val=bdmf_address_ldpc_dec_self_test_prbs_seed_1_4 },
            { .name="LDPC_DEC_SELF_TEST_PRBS_SEED_1_5" , .val=bdmf_address_ldpc_dec_self_test_prbs_seed_1_5 },
            { .name="LDPC_DEC_SELF_TEST_PRBS_SEED_1_6" , .val=bdmf_address_ldpc_dec_self_test_prbs_seed_1_6 },
            { .name="LDPC_DEC_SELF_TEST_PRBS_SEED_1_7" , .val=bdmf_address_ldpc_dec_self_test_prbs_seed_1_7 },
            { .name="LDPC_DEC_SELF_TEST_ERROR_RATE_1" , .val=bdmf_address_ldpc_dec_self_test_error_rate_1 },
            { .name="LDPC_DEC_SELF_TEST_ERROR_MASK_1_0" , .val=bdmf_address_ldpc_dec_self_test_error_mask_1_0 },
            { .name="LDPC_DEC_SELF_TEST_ERROR_MASK_1_1" , .val=bdmf_address_ldpc_dec_self_test_error_mask_1_1 },
            { .name="LDPC_DEC_SELF_TEST_ERROR_MASK_1_2" , .val=bdmf_address_ldpc_dec_self_test_error_mask_1_2 },
            { .name="LDPC_DEC_SELF_TEST_ERROR_MASK_1_3" , .val=bdmf_address_ldpc_dec_self_test_error_mask_1_3 },
            { .name="LDPC_DEC_SELF_TEST_ERROR_MASK_1_4" , .val=bdmf_address_ldpc_dec_self_test_error_mask_1_4 },
            { .name="LDPC_DEC_SELF_TEST_ERROR_MASK_1_5" , .val=bdmf_address_ldpc_dec_self_test_error_mask_1_5 },
            { .name="LDPC_DEC_SELF_TEST_ERROR_MASK_1_6" , .val=bdmf_address_ldpc_dec_self_test_error_mask_1_6 },
            { .name="LDPC_DEC_SELF_TEST_ERROR_MASK_1_7" , .val=bdmf_address_ldpc_dec_self_test_error_mask_1_7 },
            { .name="LDPC_DEC_SELF_TEST_PRBS_CHK_STATUS_1" , .val=bdmf_address_ldpc_dec_self_test_prbs_chk_status_1 },
            { .name="LDPC_DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_1" , .val=bdmf_address_ldpc_dec_self_test_prbs_chk_prbs_errors_1 },
            { .name="LDPC_BPCM_ZONE_ACTIVE" , .val=bdmf_address_ldpc_bpcm_zone_active },
            { .name="LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_0" , .val=bdmf_address_ldpc_aeth_prbs_self_test_ham_pat_0 },
            { .name="LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_1" , .val=bdmf_address_ldpc_aeth_prbs_self_test_ham_pat_1 },
            { .name="LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_2" , .val=bdmf_address_ldpc_aeth_prbs_self_test_ham_pat_2 },
            { .name="LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_3" , .val=bdmf_address_ldpc_aeth_prbs_self_test_ham_pat_3 },
            { .name="LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_4" , .val=bdmf_address_ldpc_aeth_prbs_self_test_ham_pat_4 },
            { .name="LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_5" , .val=bdmf_address_ldpc_aeth_prbs_self_test_ham_pat_5 },
            { .name="LDPC_AETH_PRBS_SELF_TEST_HAM_PAT_6" , .val=bdmf_address_ldpc_aeth_prbs_self_test_ham_pat_6 },
            { .name="LDPC_AETH_PRBS_SELF_TEST_GEN_RATE" , .val=bdmf_address_ldpc_aeth_prbs_self_test_gen_rate },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "address", "address", bcm_ldpc_cli_address,
            BDMFMON_MAKE_PARM_ENUM("method", "method", enum_table_address, 0),
            BDMFMON_MAKE_PARM("index2", "onu_id/alloc_id/port_id/etc...", BDMFMON_PARM_NUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    }
    return dir;
}
#endif /* USE_BDMF_SHELL */

