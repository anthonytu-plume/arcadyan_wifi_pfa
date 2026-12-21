/*
* <:copyright-BRCM:2025:proprietary:gpon
* 
*    Copyright (c) 2025 Broadcom 
*    All Rights Reserved
* 
*  This program is the proprietary software of Broadcom and/or its
*  licensors, and may only be used, duplicated, modified or distributed pursuant
*  to the terms and conditions of a separate, written license agreement executed
*  between you and Broadcom (an "Authorized License").  Except as set forth in
*  an Authorized License, Broadcom grants no license (express or implied), right
*  to use, or waiver of any kind with respect to the Software, and Broadcom
*  expressly reserves all rights in and to the Software and all intellectual
*  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
* 
*  Except as expressly set forth in the Authorized License,
* 
*  1. This program, including its structure, sequence and organization,
*     constitutes the valuable trade secrets of Broadcom, and you shall use
*     all reasonable efforts to protect the confidentiality thereof, and to
*     use this information only in connection with your use of Broadcom
*     integrated circuit products.
* 
*  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*     PERFORMANCE OF THE SOFTWARE.
* 
*  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*     LIMITED REMEDY.
* :>
*/

#include "hsp_common.h"
#include "ldpc.h"

bdmf_error_t ag_drv_ldpc_soft_reset_set(const ldpc_soft_reset *soft_reset)
{
    uint32_t reg_soft_reset=0;

#ifdef VALIDATE_PARMS
    if(!soft_reset)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((soft_reset->ldpc_stats_rst_n >= _1BITS_MAX_VAL_) ||
       (soft_reset->wanh_ldpc_enc_rst_n >= _1BITS_MAX_VAL_) ||
       (soft_reset->wanh_ldpc_dec_rst_n >= _1BITS_MAX_VAL_) ||
       (soft_reset->wanx_ldpc_enc_rst_n >= _1BITS_MAX_VAL_) ||
       (soft_reset->wanx_ldpc_dec_rst_n >= _1BITS_MAX_VAL_) ||
       (soft_reset->itu_ldpc_enc_rst_n >= _1BITS_MAX_VAL_) ||
       (soft_reset->itu_ldpc_dec_rst_n >= _1BITS_MAX_VAL_) ||
       (soft_reset->ieee_ldpc_enc_rst_n >= _1BITS_MAX_VAL_) ||
       (soft_reset->ieee_ldpc_dec_rst_n >= _1BITS_MAX_VAL_) ||
       (soft_reset->ldpc_cwb_rst_n >= _1BITS_MAX_VAL_) ||
       (soft_reset->ldpc_encoder_rst_n >= _1BITS_MAX_VAL_) ||
       (soft_reset->ldpc_decoder_rst_n >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_soft_reset = RU_FIELD_SET(0, LDPC, SOFT_RESET, LDPC_STATS_RST_N, reg_soft_reset, soft_reset->ldpc_stats_rst_n);
    reg_soft_reset = RU_FIELD_SET(0, LDPC, SOFT_RESET, WANH_LDPC_ENC_RST_N, reg_soft_reset, soft_reset->wanh_ldpc_enc_rst_n);
    reg_soft_reset = RU_FIELD_SET(0, LDPC, SOFT_RESET, WANH_LDPC_DEC_RST_N, reg_soft_reset, soft_reset->wanh_ldpc_dec_rst_n);
    reg_soft_reset = RU_FIELD_SET(0, LDPC, SOFT_RESET, WANX_LDPC_ENC_RST_N, reg_soft_reset, soft_reset->wanx_ldpc_enc_rst_n);
    reg_soft_reset = RU_FIELD_SET(0, LDPC, SOFT_RESET, WANX_LDPC_DEC_RST_N, reg_soft_reset, soft_reset->wanx_ldpc_dec_rst_n);
    reg_soft_reset = RU_FIELD_SET(0, LDPC, SOFT_RESET, ITU_LDPC_ENC_RST_N, reg_soft_reset, soft_reset->itu_ldpc_enc_rst_n);
    reg_soft_reset = RU_FIELD_SET(0, LDPC, SOFT_RESET, ITU_LDPC_DEC_RST_N, reg_soft_reset, soft_reset->itu_ldpc_dec_rst_n);
    reg_soft_reset = RU_FIELD_SET(0, LDPC, SOFT_RESET, IEEE_LDPC_ENC_RST_N, reg_soft_reset, soft_reset->ieee_ldpc_enc_rst_n);
    reg_soft_reset = RU_FIELD_SET(0, LDPC, SOFT_RESET, IEEE_LDPC_DEC_RST_N, reg_soft_reset, soft_reset->ieee_ldpc_dec_rst_n);
    reg_soft_reset = RU_FIELD_SET(0, LDPC, SOFT_RESET, LDPC_CWB_RST_N, reg_soft_reset, soft_reset->ldpc_cwb_rst_n);
    reg_soft_reset = RU_FIELD_SET(0, LDPC, SOFT_RESET, LDPC_ENCODER_RST_N, reg_soft_reset, soft_reset->ldpc_encoder_rst_n);
    reg_soft_reset = RU_FIELD_SET(0, LDPC, SOFT_RESET, LDPC_DECODER_RST_N, reg_soft_reset, soft_reset->ldpc_decoder_rst_n);

    RU_REG_WRITE(0, LDPC, SOFT_RESET, reg_soft_reset);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_soft_reset_get(ldpc_soft_reset *soft_reset)
{
    uint32_t reg_soft_reset;

#ifdef VALIDATE_PARMS
    if(!soft_reset)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, SOFT_RESET, reg_soft_reset);

    soft_reset->ldpc_stats_rst_n = RU_FIELD_GET(0, LDPC, SOFT_RESET, LDPC_STATS_RST_N, reg_soft_reset);
    soft_reset->wanh_ldpc_enc_rst_n = RU_FIELD_GET(0, LDPC, SOFT_RESET, WANH_LDPC_ENC_RST_N, reg_soft_reset);
    soft_reset->wanh_ldpc_dec_rst_n = RU_FIELD_GET(0, LDPC, SOFT_RESET, WANH_LDPC_DEC_RST_N, reg_soft_reset);
    soft_reset->wanx_ldpc_enc_rst_n = RU_FIELD_GET(0, LDPC, SOFT_RESET, WANX_LDPC_ENC_RST_N, reg_soft_reset);
    soft_reset->wanx_ldpc_dec_rst_n = RU_FIELD_GET(0, LDPC, SOFT_RESET, WANX_LDPC_DEC_RST_N, reg_soft_reset);
    soft_reset->itu_ldpc_enc_rst_n = RU_FIELD_GET(0, LDPC, SOFT_RESET, ITU_LDPC_ENC_RST_N, reg_soft_reset);
    soft_reset->itu_ldpc_dec_rst_n = RU_FIELD_GET(0, LDPC, SOFT_RESET, ITU_LDPC_DEC_RST_N, reg_soft_reset);
    soft_reset->ieee_ldpc_enc_rst_n = RU_FIELD_GET(0, LDPC, SOFT_RESET, IEEE_LDPC_ENC_RST_N, reg_soft_reset);
    soft_reset->ieee_ldpc_dec_rst_n = RU_FIELD_GET(0, LDPC, SOFT_RESET, IEEE_LDPC_DEC_RST_N, reg_soft_reset);
    soft_reset->ldpc_cwb_rst_n = RU_FIELD_GET(0, LDPC, SOFT_RESET, LDPC_CWB_RST_N, reg_soft_reset);
    soft_reset->ldpc_encoder_rst_n = RU_FIELD_GET(0, LDPC, SOFT_RESET, LDPC_ENCODER_RST_N, reg_soft_reset);
    soft_reset->ldpc_decoder_rst_n = RU_FIELD_GET(0, LDPC, SOFT_RESET, LDPC_DECODER_RST_N, reg_soft_reset);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_int_set(const ldpc_int *intr)
{
    uint32_t reg_int=0;

#ifdef VALIDATE_PARMS
    if(!intr)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((intr->int_ldpc_aeth_prbs_mode_sync_lost_0 >= _1BITS_MAX_VAL_) ||
       (intr->dev_err_intr >= _1BITS_MAX_VAL_) ||
       (intr->int_ldpc_decoder_1 >= _1BITS_MAX_VAL_) ||
       (intr->int_ldpc_decoder_0 >= _1BITS_MAX_VAL_) ||
       (intr->int_cwb_buffer_ovrn_3 >= _1BITS_MAX_VAL_) ||
       (intr->int_cwb_buffer_ovrn_2 >= _1BITS_MAX_VAL_) ||
       (intr->int_cwb_buffer_ovrn_1 >= _1BITS_MAX_VAL_) ||
       (intr->int_cwb_buffer_ovrn_0 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_int = RU_FIELD_SET(0, LDPC, INT, INT_LDPC_AETH_PRBS_MODE_SYNC_LOST_0, reg_int, intr->int_ldpc_aeth_prbs_mode_sync_lost_0);
    reg_int = RU_FIELD_SET(0, LDPC, INT, DEV_ERR_INTR, reg_int, intr->dev_err_intr);
    reg_int = RU_FIELD_SET(0, LDPC, INT, INT_LDPC_DECODER_1, reg_int, intr->int_ldpc_decoder_1);
    reg_int = RU_FIELD_SET(0, LDPC, INT, INT_LDPC_DECODER_0, reg_int, intr->int_ldpc_decoder_0);
    reg_int = RU_FIELD_SET(0, LDPC, INT, INT_CWB_BUFFER_OVRN_3, reg_int, intr->int_cwb_buffer_ovrn_3);
    reg_int = RU_FIELD_SET(0, LDPC, INT, INT_CWB_BUFFER_OVRN_2, reg_int, intr->int_cwb_buffer_ovrn_2);
    reg_int = RU_FIELD_SET(0, LDPC, INT, INT_CWB_BUFFER_OVRN_1, reg_int, intr->int_cwb_buffer_ovrn_1);
    reg_int = RU_FIELD_SET(0, LDPC, INT, INT_CWB_BUFFER_OVRN_0, reg_int, intr->int_cwb_buffer_ovrn_0);

    RU_REG_WRITE(0, LDPC, INT, reg_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_int_get(ldpc_int *intr)
{
    uint32_t reg_int;

#ifdef VALIDATE_PARMS
    if(!intr)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, INT, reg_int);

    intr->int_ldpc_aeth_prbs_mode_sync_lost_0 = RU_FIELD_GET(0, LDPC, INT, INT_LDPC_AETH_PRBS_MODE_SYNC_LOST_0, reg_int);
    intr->dev_err_intr = RU_FIELD_GET(0, LDPC, INT, DEV_ERR_INTR, reg_int);
    intr->int_ldpc_decoder_1 = RU_FIELD_GET(0, LDPC, INT, INT_LDPC_DECODER_1, reg_int);
    intr->int_ldpc_decoder_0 = RU_FIELD_GET(0, LDPC, INT, INT_LDPC_DECODER_0, reg_int);
    intr->int_cwb_buffer_ovrn_3 = RU_FIELD_GET(0, LDPC, INT, INT_CWB_BUFFER_OVRN_3, reg_int);
    intr->int_cwb_buffer_ovrn_2 = RU_FIELD_GET(0, LDPC, INT, INT_CWB_BUFFER_OVRN_2, reg_int);
    intr->int_cwb_buffer_ovrn_1 = RU_FIELD_GET(0, LDPC, INT, INT_CWB_BUFFER_OVRN_1, reg_int);
    intr->int_cwb_buffer_ovrn_0 = RU_FIELD_GET(0, LDPC, INT, INT_CWB_BUFFER_OVRN_0, reg_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_int_mask_set(const ldpc_int_mask *int_mask)
{
    uint32_t reg_int_mask=0;

#ifdef VALIDATE_PARMS
    if(!int_mask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((int_mask->int_ldpc_aeth_prbs_mode_sync_lost_0_mask >= _1BITS_MAX_VAL_) ||
       (int_mask->dev_err_intr_mask >= _1BITS_MAX_VAL_) ||
       (int_mask->int_ldpc_decoder_1_mask >= _1BITS_MAX_VAL_) ||
       (int_mask->int_ldpc_decoder_0_mask >= _1BITS_MAX_VAL_) ||
       (int_mask->int_cwb_buffer_ovrn_3_mask >= _1BITS_MAX_VAL_) ||
       (int_mask->int_cwb_buffer_ovrn_2_mask >= _1BITS_MAX_VAL_) ||
       (int_mask->int_cwb_buffer_ovrn_1_mask >= _1BITS_MAX_VAL_) ||
       (int_mask->int_cwb_buffer_ovrn_0_mask >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_int_mask = RU_FIELD_SET(0, LDPC, INT_MASK, INT_LDPC_AETH_PRBS_MODE_SYNC_LOST_0_MASK, reg_int_mask, int_mask->int_ldpc_aeth_prbs_mode_sync_lost_0_mask);
    reg_int_mask = RU_FIELD_SET(0, LDPC, INT_MASK, DEV_ERR_INTR_MASK, reg_int_mask, int_mask->dev_err_intr_mask);
    reg_int_mask = RU_FIELD_SET(0, LDPC, INT_MASK, INT_LDPC_DECODER_1_MASK, reg_int_mask, int_mask->int_ldpc_decoder_1_mask);
    reg_int_mask = RU_FIELD_SET(0, LDPC, INT_MASK, INT_LDPC_DECODER_0_MASK, reg_int_mask, int_mask->int_ldpc_decoder_0_mask);
    reg_int_mask = RU_FIELD_SET(0, LDPC, INT_MASK, INT_CWB_BUFFER_OVRN_3_MASK, reg_int_mask, int_mask->int_cwb_buffer_ovrn_3_mask);
    reg_int_mask = RU_FIELD_SET(0, LDPC, INT_MASK, INT_CWB_BUFFER_OVRN_2_MASK, reg_int_mask, int_mask->int_cwb_buffer_ovrn_2_mask);
    reg_int_mask = RU_FIELD_SET(0, LDPC, INT_MASK, INT_CWB_BUFFER_OVRN_1_MASK, reg_int_mask, int_mask->int_cwb_buffer_ovrn_1_mask);
    reg_int_mask = RU_FIELD_SET(0, LDPC, INT_MASK, INT_CWB_BUFFER_OVRN_0_MASK, reg_int_mask, int_mask->int_cwb_buffer_ovrn_0_mask);

    RU_REG_WRITE(0, LDPC, INT_MASK, reg_int_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_int_mask_get(ldpc_int_mask *int_mask)
{
    uint32_t reg_int_mask;

#ifdef VALIDATE_PARMS
    if(!int_mask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, INT_MASK, reg_int_mask);

    int_mask->int_ldpc_aeth_prbs_mode_sync_lost_0_mask = RU_FIELD_GET(0, LDPC, INT_MASK, INT_LDPC_AETH_PRBS_MODE_SYNC_LOST_0_MASK, reg_int_mask);
    int_mask->dev_err_intr_mask = RU_FIELD_GET(0, LDPC, INT_MASK, DEV_ERR_INTR_MASK, reg_int_mask);
    int_mask->int_ldpc_decoder_1_mask = RU_FIELD_GET(0, LDPC, INT_MASK, INT_LDPC_DECODER_1_MASK, reg_int_mask);
    int_mask->int_ldpc_decoder_0_mask = RU_FIELD_GET(0, LDPC, INT_MASK, INT_LDPC_DECODER_0_MASK, reg_int_mask);
    int_mask->int_cwb_buffer_ovrn_3_mask = RU_FIELD_GET(0, LDPC, INT_MASK, INT_CWB_BUFFER_OVRN_3_MASK, reg_int_mask);
    int_mask->int_cwb_buffer_ovrn_2_mask = RU_FIELD_GET(0, LDPC, INT_MASK, INT_CWB_BUFFER_OVRN_2_MASK, reg_int_mask);
    int_mask->int_cwb_buffer_ovrn_1_mask = RU_FIELD_GET(0, LDPC, INT_MASK, INT_CWB_BUFFER_OVRN_1_MASK, reg_int_mask);
    int_mask->int_cwb_buffer_ovrn_0_mask = RU_FIELD_GET(0, LDPC, INT_MASK, INT_CWB_BUFFER_OVRN_0_MASK, reg_int_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_cwb_ctrl_0_set(bdmf_boolean cfg_swap_ldpc_word_out_0, bdmf_boolean cfg_swap_ldpc_word_in_0, bdmf_boolean cfg_fec_bypass_0, uint8_t cfg_num_fec_fails_0)
{
    uint32_t reg_cwb_ctrl_0=0;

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

    reg_cwb_ctrl_0 = RU_FIELD_SET(0, LDPC, CWB_CTRL_0, CFG_SWAP_LDPC_WORD_OUT_0, reg_cwb_ctrl_0, cfg_swap_ldpc_word_out_0);
    reg_cwb_ctrl_0 = RU_FIELD_SET(0, LDPC, CWB_CTRL_0, CFG_SWAP_LDPC_WORD_IN_0, reg_cwb_ctrl_0, cfg_swap_ldpc_word_in_0);
    reg_cwb_ctrl_0 = RU_FIELD_SET(0, LDPC, CWB_CTRL_0, CFG_FEC_BYPASS_0, reg_cwb_ctrl_0, cfg_fec_bypass_0);
    reg_cwb_ctrl_0 = RU_FIELD_SET(0, LDPC, CWB_CTRL_0, CFG_NUM_FEC_FAILS_0, reg_cwb_ctrl_0, cfg_num_fec_fails_0);

    RU_REG_WRITE(0, LDPC, CWB_CTRL_0, reg_cwb_ctrl_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_cwb_ctrl_0_get(bdmf_boolean *cfg_swap_ldpc_word_out_0, bdmf_boolean *cfg_swap_ldpc_word_in_0, bdmf_boolean *cfg_fec_bypass_0, uint8_t *cfg_num_fec_fails_0)
{
    uint32_t reg_cwb_ctrl_0;

#ifdef VALIDATE_PARMS
    if(!cfg_swap_ldpc_word_out_0 || !cfg_swap_ldpc_word_in_0 || !cfg_fec_bypass_0 || !cfg_num_fec_fails_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, CWB_CTRL_0, reg_cwb_ctrl_0);

    *cfg_swap_ldpc_word_out_0 = RU_FIELD_GET(0, LDPC, CWB_CTRL_0, CFG_SWAP_LDPC_WORD_OUT_0, reg_cwb_ctrl_0);
    *cfg_swap_ldpc_word_in_0 = RU_FIELD_GET(0, LDPC, CWB_CTRL_0, CFG_SWAP_LDPC_WORD_IN_0, reg_cwb_ctrl_0);
    *cfg_fec_bypass_0 = RU_FIELD_GET(0, LDPC, CWB_CTRL_0, CFG_FEC_BYPASS_0, reg_cwb_ctrl_0);
    *cfg_num_fec_fails_0 = RU_FIELD_GET(0, LDPC, CWB_CTRL_0, CFG_NUM_FEC_FAILS_0, reg_cwb_ctrl_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_cwb_ctrl_1_set(bdmf_boolean cfg_swap_ldpc_word_out_1, bdmf_boolean cfg_swap_ldpc_word_in_1, bdmf_boolean cfg_fec_bypass_1, uint8_t cfg_num_fec_fails_1)
{
    uint32_t reg_cwb_ctrl_1=0;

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

    reg_cwb_ctrl_1 = RU_FIELD_SET(0, LDPC, CWB_CTRL_1, CFG_SWAP_LDPC_WORD_OUT_1, reg_cwb_ctrl_1, cfg_swap_ldpc_word_out_1);
    reg_cwb_ctrl_1 = RU_FIELD_SET(0, LDPC, CWB_CTRL_1, CFG_SWAP_LDPC_WORD_IN_1, reg_cwb_ctrl_1, cfg_swap_ldpc_word_in_1);
    reg_cwb_ctrl_1 = RU_FIELD_SET(0, LDPC, CWB_CTRL_1, CFG_FEC_BYPASS_1, reg_cwb_ctrl_1, cfg_fec_bypass_1);
    reg_cwb_ctrl_1 = RU_FIELD_SET(0, LDPC, CWB_CTRL_1, CFG_NUM_FEC_FAILS_1, reg_cwb_ctrl_1, cfg_num_fec_fails_1);

    RU_REG_WRITE(0, LDPC, CWB_CTRL_1, reg_cwb_ctrl_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_cwb_ctrl_1_get(bdmf_boolean *cfg_swap_ldpc_word_out_1, bdmf_boolean *cfg_swap_ldpc_word_in_1, bdmf_boolean *cfg_fec_bypass_1, uint8_t *cfg_num_fec_fails_1)
{
    uint32_t reg_cwb_ctrl_1;

#ifdef VALIDATE_PARMS
    if(!cfg_swap_ldpc_word_out_1 || !cfg_swap_ldpc_word_in_1 || !cfg_fec_bypass_1 || !cfg_num_fec_fails_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, CWB_CTRL_1, reg_cwb_ctrl_1);

    *cfg_swap_ldpc_word_out_1 = RU_FIELD_GET(0, LDPC, CWB_CTRL_1, CFG_SWAP_LDPC_WORD_OUT_1, reg_cwb_ctrl_1);
    *cfg_swap_ldpc_word_in_1 = RU_FIELD_GET(0, LDPC, CWB_CTRL_1, CFG_SWAP_LDPC_WORD_IN_1, reg_cwb_ctrl_1);
    *cfg_fec_bypass_1 = RU_FIELD_GET(0, LDPC, CWB_CTRL_1, CFG_FEC_BYPASS_1, reg_cwb_ctrl_1);
    *cfg_num_fec_fails_1 = RU_FIELD_GET(0, LDPC, CWB_CTRL_1, CFG_NUM_FEC_FAILS_1, reg_cwb_ctrl_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_cwb_ctrl_2_set(bdmf_boolean cfg_swap_ldpc_word_out_2, bdmf_boolean cfg_swap_ldpc_word_in_2, bdmf_boolean cfg_fec_bypass_2, uint8_t cfg_num_fec_fails_2)
{
    uint32_t reg_cwb_ctrl_2=0;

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

    reg_cwb_ctrl_2 = RU_FIELD_SET(0, LDPC, CWB_CTRL_2, CFG_SWAP_LDPC_WORD_OUT_2, reg_cwb_ctrl_2, cfg_swap_ldpc_word_out_2);
    reg_cwb_ctrl_2 = RU_FIELD_SET(0, LDPC, CWB_CTRL_2, CFG_SWAP_LDPC_WORD_IN_2, reg_cwb_ctrl_2, cfg_swap_ldpc_word_in_2);
    reg_cwb_ctrl_2 = RU_FIELD_SET(0, LDPC, CWB_CTRL_2, CFG_FEC_BYPASS_2, reg_cwb_ctrl_2, cfg_fec_bypass_2);
    reg_cwb_ctrl_2 = RU_FIELD_SET(0, LDPC, CWB_CTRL_2, CFG_NUM_FEC_FAILS_2, reg_cwb_ctrl_2, cfg_num_fec_fails_2);

    RU_REG_WRITE(0, LDPC, CWB_CTRL_2, reg_cwb_ctrl_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_cwb_ctrl_2_get(bdmf_boolean *cfg_swap_ldpc_word_out_2, bdmf_boolean *cfg_swap_ldpc_word_in_2, bdmf_boolean *cfg_fec_bypass_2, uint8_t *cfg_num_fec_fails_2)
{
    uint32_t reg_cwb_ctrl_2;

#ifdef VALIDATE_PARMS
    if(!cfg_swap_ldpc_word_out_2 || !cfg_swap_ldpc_word_in_2 || !cfg_fec_bypass_2 || !cfg_num_fec_fails_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, CWB_CTRL_2, reg_cwb_ctrl_2);

    *cfg_swap_ldpc_word_out_2 = RU_FIELD_GET(0, LDPC, CWB_CTRL_2, CFG_SWAP_LDPC_WORD_OUT_2, reg_cwb_ctrl_2);
    *cfg_swap_ldpc_word_in_2 = RU_FIELD_GET(0, LDPC, CWB_CTRL_2, CFG_SWAP_LDPC_WORD_IN_2, reg_cwb_ctrl_2);
    *cfg_fec_bypass_2 = RU_FIELD_GET(0, LDPC, CWB_CTRL_2, CFG_FEC_BYPASS_2, reg_cwb_ctrl_2);
    *cfg_num_fec_fails_2 = RU_FIELD_GET(0, LDPC, CWB_CTRL_2, CFG_NUM_FEC_FAILS_2, reg_cwb_ctrl_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_cwb_ctrl_3_set(bdmf_boolean cfg_swap_ldpc_word_out_3, bdmf_boolean cfg_swap_ldpc_word_in_3, bdmf_boolean cfg_fec_bypass_3, uint8_t cfg_num_fec_fails_3)
{
    uint32_t reg_cwb_ctrl_3=0;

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

    reg_cwb_ctrl_3 = RU_FIELD_SET(0, LDPC, CWB_CTRL_3, CFG_SWAP_LDPC_WORD_OUT_3, reg_cwb_ctrl_3, cfg_swap_ldpc_word_out_3);
    reg_cwb_ctrl_3 = RU_FIELD_SET(0, LDPC, CWB_CTRL_3, CFG_SWAP_LDPC_WORD_IN_3, reg_cwb_ctrl_3, cfg_swap_ldpc_word_in_3);
    reg_cwb_ctrl_3 = RU_FIELD_SET(0, LDPC, CWB_CTRL_3, CFG_FEC_BYPASS_3, reg_cwb_ctrl_3, cfg_fec_bypass_3);
    reg_cwb_ctrl_3 = RU_FIELD_SET(0, LDPC, CWB_CTRL_3, CFG_NUM_FEC_FAILS_3, reg_cwb_ctrl_3, cfg_num_fec_fails_3);

    RU_REG_WRITE(0, LDPC, CWB_CTRL_3, reg_cwb_ctrl_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_cwb_ctrl_3_get(bdmf_boolean *cfg_swap_ldpc_word_out_3, bdmf_boolean *cfg_swap_ldpc_word_in_3, bdmf_boolean *cfg_fec_bypass_3, uint8_t *cfg_num_fec_fails_3)
{
    uint32_t reg_cwb_ctrl_3;

#ifdef VALIDATE_PARMS
    if(!cfg_swap_ldpc_word_out_3 || !cfg_swap_ldpc_word_in_3 || !cfg_fec_bypass_3 || !cfg_num_fec_fails_3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, CWB_CTRL_3, reg_cwb_ctrl_3);

    *cfg_swap_ldpc_word_out_3 = RU_FIELD_GET(0, LDPC, CWB_CTRL_3, CFG_SWAP_LDPC_WORD_OUT_3, reg_cwb_ctrl_3);
    *cfg_swap_ldpc_word_in_3 = RU_FIELD_GET(0, LDPC, CWB_CTRL_3, CFG_SWAP_LDPC_WORD_IN_3, reg_cwb_ctrl_3);
    *cfg_fec_bypass_3 = RU_FIELD_GET(0, LDPC, CWB_CTRL_3, CFG_FEC_BYPASS_3, reg_cwb_ctrl_3);
    *cfg_num_fec_fails_3 = RU_FIELD_GET(0, LDPC, CWB_CTRL_3, CFG_NUM_FEC_FAILS_3, reg_cwb_ctrl_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_cwb_fill_thresh_0_set(const ldpc_cwb_fill_thresh_0 *cwb_fill_thresh_0)
{
    uint32_t reg_cwb_fill_thresh_0=0;

#ifdef VALIDATE_PARMS
    if(!cwb_fill_thresh_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((cwb_fill_thresh_0->cfg_cwb_fill_thresh_hi_0 >= _4BITS_MAX_VAL_) ||
       (cwb_fill_thresh_0->cfg_cwb_fill_thresh_lo_0 >= _4BITS_MAX_VAL_) ||
       (cwb_fill_thresh_0->cfg_ldpc_iter_cnt_hi_0 >= _4BITS_MAX_VAL_) ||
       (cwb_fill_thresh_0->cfg_ldpc_iter_cnt_lo_0 >= _4BITS_MAX_VAL_) ||
       (cwb_fill_thresh_0->cfg_cwb_ldpc_iter_en_0 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_cwb_fill_thresh_0 = RU_FIELD_SET(0, LDPC, CWB_FILL_THRESH_0, CFG_CWB_FILL_THRESH_HI_0, reg_cwb_fill_thresh_0, cwb_fill_thresh_0->cfg_cwb_fill_thresh_hi_0);
    reg_cwb_fill_thresh_0 = RU_FIELD_SET(0, LDPC, CWB_FILL_THRESH_0, CFG_CWB_FILL_THRESH_LO_0, reg_cwb_fill_thresh_0, cwb_fill_thresh_0->cfg_cwb_fill_thresh_lo_0);
    reg_cwb_fill_thresh_0 = RU_FIELD_SET(0, LDPC, CWB_FILL_THRESH_0, CFG_LDPC_ITER_CNT_HI_0, reg_cwb_fill_thresh_0, cwb_fill_thresh_0->cfg_ldpc_iter_cnt_hi_0);
    reg_cwb_fill_thresh_0 = RU_FIELD_SET(0, LDPC, CWB_FILL_THRESH_0, CFG_LDPC_ITER_CNT_LO_0, reg_cwb_fill_thresh_0, cwb_fill_thresh_0->cfg_ldpc_iter_cnt_lo_0);
    reg_cwb_fill_thresh_0 = RU_FIELD_SET(0, LDPC, CWB_FILL_THRESH_0, CFG_CWB_LDPC_ITER_EN_0, reg_cwb_fill_thresh_0, cwb_fill_thresh_0->cfg_cwb_ldpc_iter_en_0);

    RU_REG_WRITE(0, LDPC, CWB_FILL_THRESH_0, reg_cwb_fill_thresh_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_cwb_fill_thresh_0_get(ldpc_cwb_fill_thresh_0 *cwb_fill_thresh_0)
{
    uint32_t reg_cwb_fill_thresh_0;

#ifdef VALIDATE_PARMS
    if(!cwb_fill_thresh_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, CWB_FILL_THRESH_0, reg_cwb_fill_thresh_0);

    cwb_fill_thresh_0->cfg_cwb_fill_thresh_hi_0 = RU_FIELD_GET(0, LDPC, CWB_FILL_THRESH_0, CFG_CWB_FILL_THRESH_HI_0, reg_cwb_fill_thresh_0);
    cwb_fill_thresh_0->cfg_cwb_fill_thresh_lo_0 = RU_FIELD_GET(0, LDPC, CWB_FILL_THRESH_0, CFG_CWB_FILL_THRESH_LO_0, reg_cwb_fill_thresh_0);
    cwb_fill_thresh_0->cfg_ldpc_iter_cnt_hi_0 = RU_FIELD_GET(0, LDPC, CWB_FILL_THRESH_0, CFG_LDPC_ITER_CNT_HI_0, reg_cwb_fill_thresh_0);
    cwb_fill_thresh_0->cfg_ldpc_iter_cnt_lo_0 = RU_FIELD_GET(0, LDPC, CWB_FILL_THRESH_0, CFG_LDPC_ITER_CNT_LO_0, reg_cwb_fill_thresh_0);
    cwb_fill_thresh_0->cfg_cwb_ldpc_iter_en_0 = RU_FIELD_GET(0, LDPC, CWB_FILL_THRESH_0, CFG_CWB_LDPC_ITER_EN_0, reg_cwb_fill_thresh_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_cwb_fill_thresh_1_set(const ldpc_cwb_fill_thresh_1 *cwb_fill_thresh_1)
{
    uint32_t reg_cwb_fill_thresh_1=0;

#ifdef VALIDATE_PARMS
    if(!cwb_fill_thresh_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((cwb_fill_thresh_1->cfg_cwb_fill_thresh_hi_1 >= _4BITS_MAX_VAL_) ||
       (cwb_fill_thresh_1->cfg_cwb_fill_thresh_lo_1 >= _4BITS_MAX_VAL_) ||
       (cwb_fill_thresh_1->cfg_ldpc_iter_cnt_hi_1 >= _4BITS_MAX_VAL_) ||
       (cwb_fill_thresh_1->cfg_ldpc_iter_cnt_lo_1 >= _4BITS_MAX_VAL_) ||
       (cwb_fill_thresh_1->cfg_cwb_ldpc_iter_en_1 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_cwb_fill_thresh_1 = RU_FIELD_SET(0, LDPC, CWB_FILL_THRESH_1, CFG_CWB_FILL_THRESH_HI_1, reg_cwb_fill_thresh_1, cwb_fill_thresh_1->cfg_cwb_fill_thresh_hi_1);
    reg_cwb_fill_thresh_1 = RU_FIELD_SET(0, LDPC, CWB_FILL_THRESH_1, CFG_CWB_FILL_THRESH_LO_1, reg_cwb_fill_thresh_1, cwb_fill_thresh_1->cfg_cwb_fill_thresh_lo_1);
    reg_cwb_fill_thresh_1 = RU_FIELD_SET(0, LDPC, CWB_FILL_THRESH_1, CFG_LDPC_ITER_CNT_HI_1, reg_cwb_fill_thresh_1, cwb_fill_thresh_1->cfg_ldpc_iter_cnt_hi_1);
    reg_cwb_fill_thresh_1 = RU_FIELD_SET(0, LDPC, CWB_FILL_THRESH_1, CFG_LDPC_ITER_CNT_LO_1, reg_cwb_fill_thresh_1, cwb_fill_thresh_1->cfg_ldpc_iter_cnt_lo_1);
    reg_cwb_fill_thresh_1 = RU_FIELD_SET(0, LDPC, CWB_FILL_THRESH_1, CFG_CWB_LDPC_ITER_EN_1, reg_cwb_fill_thresh_1, cwb_fill_thresh_1->cfg_cwb_ldpc_iter_en_1);

    RU_REG_WRITE(0, LDPC, CWB_FILL_THRESH_1, reg_cwb_fill_thresh_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_cwb_fill_thresh_1_get(ldpc_cwb_fill_thresh_1 *cwb_fill_thresh_1)
{
    uint32_t reg_cwb_fill_thresh_1;

#ifdef VALIDATE_PARMS
    if(!cwb_fill_thresh_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, CWB_FILL_THRESH_1, reg_cwb_fill_thresh_1);

    cwb_fill_thresh_1->cfg_cwb_fill_thresh_hi_1 = RU_FIELD_GET(0, LDPC, CWB_FILL_THRESH_1, CFG_CWB_FILL_THRESH_HI_1, reg_cwb_fill_thresh_1);
    cwb_fill_thresh_1->cfg_cwb_fill_thresh_lo_1 = RU_FIELD_GET(0, LDPC, CWB_FILL_THRESH_1, CFG_CWB_FILL_THRESH_LO_1, reg_cwb_fill_thresh_1);
    cwb_fill_thresh_1->cfg_ldpc_iter_cnt_hi_1 = RU_FIELD_GET(0, LDPC, CWB_FILL_THRESH_1, CFG_LDPC_ITER_CNT_HI_1, reg_cwb_fill_thresh_1);
    cwb_fill_thresh_1->cfg_ldpc_iter_cnt_lo_1 = RU_FIELD_GET(0, LDPC, CWB_FILL_THRESH_1, CFG_LDPC_ITER_CNT_LO_1, reg_cwb_fill_thresh_1);
    cwb_fill_thresh_1->cfg_cwb_ldpc_iter_en_1 = RU_FIELD_GET(0, LDPC, CWB_FILL_THRESH_1, CFG_CWB_LDPC_ITER_EN_1, reg_cwb_fill_thresh_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_cwb_fill_thresh_2_set(const ldpc_cwb_fill_thresh_2 *cwb_fill_thresh_2)
{
    uint32_t reg_cwb_fill_thresh_2=0;

#ifdef VALIDATE_PARMS
    if(!cwb_fill_thresh_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((cwb_fill_thresh_2->cfg_cwb_fill_thresh_hi_2 >= _4BITS_MAX_VAL_) ||
       (cwb_fill_thresh_2->cfg_cwb_fill_thresh_lo_2 >= _4BITS_MAX_VAL_) ||
       (cwb_fill_thresh_2->cfg_ldpc_iter_cnt_hi_2 >= _4BITS_MAX_VAL_) ||
       (cwb_fill_thresh_2->cfg_ldpc_iter_cnt_lo_2 >= _4BITS_MAX_VAL_) ||
       (cwb_fill_thresh_2->cfg_cwb_ldpc_iter_en_2 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_cwb_fill_thresh_2 = RU_FIELD_SET(0, LDPC, CWB_FILL_THRESH_2, CFG_CWB_FILL_THRESH_HI_2, reg_cwb_fill_thresh_2, cwb_fill_thresh_2->cfg_cwb_fill_thresh_hi_2);
    reg_cwb_fill_thresh_2 = RU_FIELD_SET(0, LDPC, CWB_FILL_THRESH_2, CFG_CWB_FILL_THRESH_LO_2, reg_cwb_fill_thresh_2, cwb_fill_thresh_2->cfg_cwb_fill_thresh_lo_2);
    reg_cwb_fill_thresh_2 = RU_FIELD_SET(0, LDPC, CWB_FILL_THRESH_2, CFG_LDPC_ITER_CNT_HI_2, reg_cwb_fill_thresh_2, cwb_fill_thresh_2->cfg_ldpc_iter_cnt_hi_2);
    reg_cwb_fill_thresh_2 = RU_FIELD_SET(0, LDPC, CWB_FILL_THRESH_2, CFG_LDPC_ITER_CNT_LO_2, reg_cwb_fill_thresh_2, cwb_fill_thresh_2->cfg_ldpc_iter_cnt_lo_2);
    reg_cwb_fill_thresh_2 = RU_FIELD_SET(0, LDPC, CWB_FILL_THRESH_2, CFG_CWB_LDPC_ITER_EN_2, reg_cwb_fill_thresh_2, cwb_fill_thresh_2->cfg_cwb_ldpc_iter_en_2);

    RU_REG_WRITE(0, LDPC, CWB_FILL_THRESH_2, reg_cwb_fill_thresh_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_cwb_fill_thresh_2_get(ldpc_cwb_fill_thresh_2 *cwb_fill_thresh_2)
{
    uint32_t reg_cwb_fill_thresh_2;

#ifdef VALIDATE_PARMS
    if(!cwb_fill_thresh_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, CWB_FILL_THRESH_2, reg_cwb_fill_thresh_2);

    cwb_fill_thresh_2->cfg_cwb_fill_thresh_hi_2 = RU_FIELD_GET(0, LDPC, CWB_FILL_THRESH_2, CFG_CWB_FILL_THRESH_HI_2, reg_cwb_fill_thresh_2);
    cwb_fill_thresh_2->cfg_cwb_fill_thresh_lo_2 = RU_FIELD_GET(0, LDPC, CWB_FILL_THRESH_2, CFG_CWB_FILL_THRESH_LO_2, reg_cwb_fill_thresh_2);
    cwb_fill_thresh_2->cfg_ldpc_iter_cnt_hi_2 = RU_FIELD_GET(0, LDPC, CWB_FILL_THRESH_2, CFG_LDPC_ITER_CNT_HI_2, reg_cwb_fill_thresh_2);
    cwb_fill_thresh_2->cfg_ldpc_iter_cnt_lo_2 = RU_FIELD_GET(0, LDPC, CWB_FILL_THRESH_2, CFG_LDPC_ITER_CNT_LO_2, reg_cwb_fill_thresh_2);
    cwb_fill_thresh_2->cfg_cwb_ldpc_iter_en_2 = RU_FIELD_GET(0, LDPC, CWB_FILL_THRESH_2, CFG_CWB_LDPC_ITER_EN_2, reg_cwb_fill_thresh_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_cwb_fill_thresh_3_set(const ldpc_cwb_fill_thresh_3 *cwb_fill_thresh_3)
{
    uint32_t reg_cwb_fill_thresh_3=0;

#ifdef VALIDATE_PARMS
    if(!cwb_fill_thresh_3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((cwb_fill_thresh_3->cfg_cwb_fill_thresh_hi_3 >= _4BITS_MAX_VAL_) ||
       (cwb_fill_thresh_3->cfg_cwb_fill_thresh_lo_3 >= _4BITS_MAX_VAL_) ||
       (cwb_fill_thresh_3->cfg_ldpc_iter_cnt_hi_3 >= _4BITS_MAX_VAL_) ||
       (cwb_fill_thresh_3->cfg_ldpc_iter_cnt_lo_3 >= _4BITS_MAX_VAL_) ||
       (cwb_fill_thresh_3->cfg_cwb_ldpc_iter_en_3 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_cwb_fill_thresh_3 = RU_FIELD_SET(0, LDPC, CWB_FILL_THRESH_3, CFG_CWB_FILL_THRESH_HI_3, reg_cwb_fill_thresh_3, cwb_fill_thresh_3->cfg_cwb_fill_thresh_hi_3);
    reg_cwb_fill_thresh_3 = RU_FIELD_SET(0, LDPC, CWB_FILL_THRESH_3, CFG_CWB_FILL_THRESH_LO_3, reg_cwb_fill_thresh_3, cwb_fill_thresh_3->cfg_cwb_fill_thresh_lo_3);
    reg_cwb_fill_thresh_3 = RU_FIELD_SET(0, LDPC, CWB_FILL_THRESH_3, CFG_LDPC_ITER_CNT_HI_3, reg_cwb_fill_thresh_3, cwb_fill_thresh_3->cfg_ldpc_iter_cnt_hi_3);
    reg_cwb_fill_thresh_3 = RU_FIELD_SET(0, LDPC, CWB_FILL_THRESH_3, CFG_LDPC_ITER_CNT_LO_3, reg_cwb_fill_thresh_3, cwb_fill_thresh_3->cfg_ldpc_iter_cnt_lo_3);
    reg_cwb_fill_thresh_3 = RU_FIELD_SET(0, LDPC, CWB_FILL_THRESH_3, CFG_CWB_LDPC_ITER_EN_3, reg_cwb_fill_thresh_3, cwb_fill_thresh_3->cfg_cwb_ldpc_iter_en_3);

    RU_REG_WRITE(0, LDPC, CWB_FILL_THRESH_3, reg_cwb_fill_thresh_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_cwb_fill_thresh_3_get(ldpc_cwb_fill_thresh_3 *cwb_fill_thresh_3)
{
    uint32_t reg_cwb_fill_thresh_3;

#ifdef VALIDATE_PARMS
    if(!cwb_fill_thresh_3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, CWB_FILL_THRESH_3, reg_cwb_fill_thresh_3);

    cwb_fill_thresh_3->cfg_cwb_fill_thresh_hi_3 = RU_FIELD_GET(0, LDPC, CWB_FILL_THRESH_3, CFG_CWB_FILL_THRESH_HI_3, reg_cwb_fill_thresh_3);
    cwb_fill_thresh_3->cfg_cwb_fill_thresh_lo_3 = RU_FIELD_GET(0, LDPC, CWB_FILL_THRESH_3, CFG_CWB_FILL_THRESH_LO_3, reg_cwb_fill_thresh_3);
    cwb_fill_thresh_3->cfg_ldpc_iter_cnt_hi_3 = RU_FIELD_GET(0, LDPC, CWB_FILL_THRESH_3, CFG_LDPC_ITER_CNT_HI_3, reg_cwb_fill_thresh_3);
    cwb_fill_thresh_3->cfg_ldpc_iter_cnt_lo_3 = RU_FIELD_GET(0, LDPC, CWB_FILL_THRESH_3, CFG_LDPC_ITER_CNT_LO_3, reg_cwb_fill_thresh_3);
    cwb_fill_thresh_3->cfg_cwb_ldpc_iter_en_3 = RU_FIELD_GET(0, LDPC, CWB_FILL_THRESH_3, CFG_CWB_LDPC_ITER_EN_3, reg_cwb_fill_thresh_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_arb_config_set(uint8_t cfg_cwb_arb_mode_1, uint8_t cfg_cwb_arb_mode_0)
{
    uint32_t reg_arb_config=0;

#ifdef VALIDATE_PARMS
    if((cfg_cwb_arb_mode_1 >= _2BITS_MAX_VAL_) ||
       (cfg_cwb_arb_mode_0 >= _2BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_arb_config = RU_FIELD_SET(0, LDPC, ARB_CONFIG, CFG_CWB_ARB_MODE_1, reg_arb_config, cfg_cwb_arb_mode_1);
    reg_arb_config = RU_FIELD_SET(0, LDPC, ARB_CONFIG, CFG_CWB_ARB_MODE_0, reg_arb_config, cfg_cwb_arb_mode_0);

    RU_REG_WRITE(0, LDPC, ARB_CONFIG, reg_arb_config);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_arb_config_get(uint8_t *cfg_cwb_arb_mode_1, uint8_t *cfg_cwb_arb_mode_0)
{
    uint32_t reg_arb_config;

#ifdef VALIDATE_PARMS
    if(!cfg_cwb_arb_mode_1 || !cfg_cwb_arb_mode_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, ARB_CONFIG, reg_arb_config);

    *cfg_cwb_arb_mode_1 = RU_FIELD_GET(0, LDPC, ARB_CONFIG, CFG_CWB_ARB_MODE_1, reg_arb_config);
    *cfg_cwb_arb_mode_0 = RU_FIELD_GET(0, LDPC, ARB_CONFIG, CFG_CWB_ARB_MODE_0, reg_arb_config);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_ctrl_0_set(const ldpc_dec_ctrl_0 *dec_ctrl_0)
{
    uint32_t reg_dec_ctrl_0=0;

#ifdef VALIDATE_PARMS
    if(!dec_ctrl_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((dec_ctrl_0->cfg_ldpc_dec_softdata_en_0 >= _1BITS_MAX_VAL_) ||
       (dec_ctrl_0->cfg_wan_onu_mode_0 >= _1BITS_MAX_VAL_) ||
       (dec_ctrl_0->cfg_hsp_high_margin_mode_en_0 >= _2BITS_MAX_VAL_) ||
       (dec_ctrl_0->cfg_itu_hsp_puncturing_mode_0 >= _1BITS_MAX_VAL_) ||
       (dec_ctrl_0->cfg_itu_hsp_mode_0 >= _1BITS_MAX_VAL_) ||
       (dec_ctrl_0->cfg_ldpc_fwd_init_hd_if_cw_max_iter_0 >= _1BITS_MAX_VAL_) ||
       (dec_ctrl_0->cfg_xxv_ldpc_dec_internal_endian_swap_0 >= _1BITS_MAX_VAL_) ||
       (dec_ctrl_0->cfg_xxv_ldpc_dec_layer_7_start_swap_0 >= _1BITS_MAX_VAL_) ||
       (dec_ctrl_0->cfg_xxv_ldpc_dec_max_iter_fail_0 >= _4BITS_MAX_VAL_) ||
       (dec_ctrl_0->cfg_xxv_ldpc_enc_bypass_full_itlvr_0 >= _1BITS_MAX_VAL_) ||
       (dec_ctrl_0->cfg_xxv_ldpc_enc_bypass_user_ditlvr_0 >= _1BITS_MAX_VAL_) ||
       (dec_ctrl_0->cfg_xxv_ldpc_dec_bypass_itlvr_0 >= _1BITS_MAX_VAL_) ||
       (dec_ctrl_0->cfg_xxv_ldpc_dec_bypass_ditlvr_0 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dec_ctrl_0 = RU_FIELD_SET(0, LDPC, DEC_CTRL_0, CFG_LDPC_DEC_SOFTDATA_EN_0, reg_dec_ctrl_0, dec_ctrl_0->cfg_ldpc_dec_softdata_en_0);
    reg_dec_ctrl_0 = RU_FIELD_SET(0, LDPC, DEC_CTRL_0, CFG_WAN_ONU_MODE_0, reg_dec_ctrl_0, dec_ctrl_0->cfg_wan_onu_mode_0);
    reg_dec_ctrl_0 = RU_FIELD_SET(0, LDPC, DEC_CTRL_0, CFG_HSP_HIGH_MARGIN_MODE_EN_0, reg_dec_ctrl_0, dec_ctrl_0->cfg_hsp_high_margin_mode_en_0);
    reg_dec_ctrl_0 = RU_FIELD_SET(0, LDPC, DEC_CTRL_0, CFG_ITU_HSP_PUNCTURING_MODE_0, reg_dec_ctrl_0, dec_ctrl_0->cfg_itu_hsp_puncturing_mode_0);
    reg_dec_ctrl_0 = RU_FIELD_SET(0, LDPC, DEC_CTRL_0, CFG_ITU_HSP_MODE_0, reg_dec_ctrl_0, dec_ctrl_0->cfg_itu_hsp_mode_0);
    reg_dec_ctrl_0 = RU_FIELD_SET(0, LDPC, DEC_CTRL_0, CFG_LDPC_FWD_INIT_HD_IF_CW_MAX_ITER_0, reg_dec_ctrl_0, dec_ctrl_0->cfg_ldpc_fwd_init_hd_if_cw_max_iter_0);
    reg_dec_ctrl_0 = RU_FIELD_SET(0, LDPC, DEC_CTRL_0, CFG_XXV_LDPC_DEC_INTERNAL_ENDIAN_SWAP_0, reg_dec_ctrl_0, dec_ctrl_0->cfg_xxv_ldpc_dec_internal_endian_swap_0);
    reg_dec_ctrl_0 = RU_FIELD_SET(0, LDPC, DEC_CTRL_0, CFG_XXV_LDPC_DEC_LAYER_7_START_SWAP_0, reg_dec_ctrl_0, dec_ctrl_0->cfg_xxv_ldpc_dec_layer_7_start_swap_0);
    reg_dec_ctrl_0 = RU_FIELD_SET(0, LDPC, DEC_CTRL_0, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_0, reg_dec_ctrl_0, dec_ctrl_0->cfg_xxv_ldpc_dec_max_iter_fail_0);
    reg_dec_ctrl_0 = RU_FIELD_SET(0, LDPC, DEC_CTRL_0, CFG_XXV_LDPC_ENC_BYPASS_FULL_ITLVR_0, reg_dec_ctrl_0, dec_ctrl_0->cfg_xxv_ldpc_enc_bypass_full_itlvr_0);
    reg_dec_ctrl_0 = RU_FIELD_SET(0, LDPC, DEC_CTRL_0, CFG_XXV_LDPC_ENC_BYPASS_USER_DITLVR_0, reg_dec_ctrl_0, dec_ctrl_0->cfg_xxv_ldpc_enc_bypass_user_ditlvr_0);
    reg_dec_ctrl_0 = RU_FIELD_SET(0, LDPC, DEC_CTRL_0, CFG_XXV_LDPC_DEC_BYPASS_ITLVR_0, reg_dec_ctrl_0, dec_ctrl_0->cfg_xxv_ldpc_dec_bypass_itlvr_0);
    reg_dec_ctrl_0 = RU_FIELD_SET(0, LDPC, DEC_CTRL_0, CFG_XXV_LDPC_DEC_BYPASS_DITLVR_0, reg_dec_ctrl_0, dec_ctrl_0->cfg_xxv_ldpc_dec_bypass_ditlvr_0);

    RU_REG_WRITE(0, LDPC, DEC_CTRL_0, reg_dec_ctrl_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_ctrl_0_get(ldpc_dec_ctrl_0 *dec_ctrl_0)
{
    uint32_t reg_dec_ctrl_0;

#ifdef VALIDATE_PARMS
    if(!dec_ctrl_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_CTRL_0, reg_dec_ctrl_0);

    dec_ctrl_0->cfg_ldpc_dec_softdata_en_0 = RU_FIELD_GET(0, LDPC, DEC_CTRL_0, CFG_LDPC_DEC_SOFTDATA_EN_0, reg_dec_ctrl_0);
    dec_ctrl_0->cfg_wan_onu_mode_0 = RU_FIELD_GET(0, LDPC, DEC_CTRL_0, CFG_WAN_ONU_MODE_0, reg_dec_ctrl_0);
    dec_ctrl_0->cfg_hsp_high_margin_mode_en_0 = RU_FIELD_GET(0, LDPC, DEC_CTRL_0, CFG_HSP_HIGH_MARGIN_MODE_EN_0, reg_dec_ctrl_0);
    dec_ctrl_0->cfg_itu_hsp_puncturing_mode_0 = RU_FIELD_GET(0, LDPC, DEC_CTRL_0, CFG_ITU_HSP_PUNCTURING_MODE_0, reg_dec_ctrl_0);
    dec_ctrl_0->cfg_itu_hsp_mode_0 = RU_FIELD_GET(0, LDPC, DEC_CTRL_0, CFG_ITU_HSP_MODE_0, reg_dec_ctrl_0);
    dec_ctrl_0->cfg_ldpc_fwd_init_hd_if_cw_max_iter_0 = RU_FIELD_GET(0, LDPC, DEC_CTRL_0, CFG_LDPC_FWD_INIT_HD_IF_CW_MAX_ITER_0, reg_dec_ctrl_0);
    dec_ctrl_0->cfg_xxv_ldpc_dec_internal_endian_swap_0 = RU_FIELD_GET(0, LDPC, DEC_CTRL_0, CFG_XXV_LDPC_DEC_INTERNAL_ENDIAN_SWAP_0, reg_dec_ctrl_0);
    dec_ctrl_0->cfg_xxv_ldpc_dec_layer_7_start_swap_0 = RU_FIELD_GET(0, LDPC, DEC_CTRL_0, CFG_XXV_LDPC_DEC_LAYER_7_START_SWAP_0, reg_dec_ctrl_0);
    dec_ctrl_0->cfg_xxv_ldpc_dec_max_iter_fail_0 = RU_FIELD_GET(0, LDPC, DEC_CTRL_0, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_0, reg_dec_ctrl_0);
    dec_ctrl_0->cfg_xxv_ldpc_enc_bypass_full_itlvr_0 = RU_FIELD_GET(0, LDPC, DEC_CTRL_0, CFG_XXV_LDPC_ENC_BYPASS_FULL_ITLVR_0, reg_dec_ctrl_0);
    dec_ctrl_0->cfg_xxv_ldpc_enc_bypass_user_ditlvr_0 = RU_FIELD_GET(0, LDPC, DEC_CTRL_0, CFG_XXV_LDPC_ENC_BYPASS_USER_DITLVR_0, reg_dec_ctrl_0);
    dec_ctrl_0->cfg_xxv_ldpc_dec_bypass_itlvr_0 = RU_FIELD_GET(0, LDPC, DEC_CTRL_0, CFG_XXV_LDPC_DEC_BYPASS_ITLVR_0, reg_dec_ctrl_0);
    dec_ctrl_0->cfg_xxv_ldpc_dec_bypass_ditlvr_0 = RU_FIELD_GET(0, LDPC, DEC_CTRL_0, CFG_XXV_LDPC_DEC_BYPASS_DITLVR_0, reg_dec_ctrl_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_scale_0_set(uint8_t cfg_xxv_ldpc_dec_scale_0)
{
    uint32_t reg_dec_scale_0=0;

#ifdef VALIDATE_PARMS
    if((cfg_xxv_ldpc_dec_scale_0 >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dec_scale_0 = RU_FIELD_SET(0, LDPC, DEC_SCALE_0, CFG_XXV_LDPC_DEC_SCALE_0, reg_dec_scale_0, cfg_xxv_ldpc_dec_scale_0);

    RU_REG_WRITE(0, LDPC, DEC_SCALE_0, reg_dec_scale_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_scale_0_get(uint8_t *cfg_xxv_ldpc_dec_scale_0)
{
    uint32_t reg_dec_scale_0;

#ifdef VALIDATE_PARMS
    if(!cfg_xxv_ldpc_dec_scale_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SCALE_0, reg_dec_scale_0);

    *cfg_xxv_ldpc_dec_scale_0 = RU_FIELD_GET(0, LDPC, DEC_SCALE_0, CFG_XXV_LDPC_DEC_SCALE_0, reg_dec_scale_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_llr_max_0_set(uint8_t cfg_xxv_ldpc_dec_llr_max_0)
{
    uint32_t reg_dec_llr_max_0=0;

#ifdef VALIDATE_PARMS
    if((cfg_xxv_ldpc_dec_llr_max_0 >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dec_llr_max_0 = RU_FIELD_SET(0, LDPC, DEC_LLR_MAX_0, CFG_XXV_LDPC_DEC_LLR_MAX_0, reg_dec_llr_max_0, cfg_xxv_ldpc_dec_llr_max_0);

    RU_REG_WRITE(0, LDPC, DEC_LLR_MAX_0, reg_dec_llr_max_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_llr_max_0_get(uint8_t *cfg_xxv_ldpc_dec_llr_max_0)
{
    uint32_t reg_dec_llr_max_0;

#ifdef VALIDATE_PARMS
    if(!cfg_xxv_ldpc_dec_llr_max_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_LLR_MAX_0, reg_dec_llr_max_0);

    *cfg_xxv_ldpc_dec_llr_max_0 = RU_FIELD_GET(0, LDPC, DEC_LLR_MAX_0, CFG_XXV_LDPC_DEC_LLR_MAX_0, reg_dec_llr_max_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_llr_scale_0_set(uint8_t cfg_xxv_ldpc_dec_llr_offset_pos_0, uint8_t cfg_xxv_ldpc_dec_llr_max_offset_0, uint8_t cfg_xxv_ldpc_dec_llr_scale_0)
{
    uint32_t reg_dec_llr_scale_0=0;

#ifdef VALIDATE_PARMS
    if((cfg_xxv_ldpc_dec_llr_offset_pos_0 >= _6BITS_MAX_VAL_) ||
       (cfg_xxv_ldpc_dec_llr_max_offset_0 >= _4BITS_MAX_VAL_) ||
       (cfg_xxv_ldpc_dec_llr_scale_0 >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dec_llr_scale_0 = RU_FIELD_SET(0, LDPC, DEC_LLR_SCALE_0, CFG_XXV_LDPC_DEC_LLR_OFFSET_POS_0, reg_dec_llr_scale_0, cfg_xxv_ldpc_dec_llr_offset_pos_0);
    reg_dec_llr_scale_0 = RU_FIELD_SET(0, LDPC, DEC_LLR_SCALE_0, CFG_XXV_LDPC_DEC_LLR_MAX_OFFSET_0, reg_dec_llr_scale_0, cfg_xxv_ldpc_dec_llr_max_offset_0);
    reg_dec_llr_scale_0 = RU_FIELD_SET(0, LDPC, DEC_LLR_SCALE_0, CFG_XXV_LDPC_DEC_LLR_SCALE_0, reg_dec_llr_scale_0, cfg_xxv_ldpc_dec_llr_scale_0);

    RU_REG_WRITE(0, LDPC, DEC_LLR_SCALE_0, reg_dec_llr_scale_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_llr_scale_0_get(uint8_t *cfg_xxv_ldpc_dec_llr_offset_pos_0, uint8_t *cfg_xxv_ldpc_dec_llr_max_offset_0, uint8_t *cfg_xxv_ldpc_dec_llr_scale_0)
{
    uint32_t reg_dec_llr_scale_0;

#ifdef VALIDATE_PARMS
    if(!cfg_xxv_ldpc_dec_llr_offset_pos_0 || !cfg_xxv_ldpc_dec_llr_max_offset_0 || !cfg_xxv_ldpc_dec_llr_scale_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_LLR_SCALE_0, reg_dec_llr_scale_0);

    *cfg_xxv_ldpc_dec_llr_offset_pos_0 = RU_FIELD_GET(0, LDPC, DEC_LLR_SCALE_0, CFG_XXV_LDPC_DEC_LLR_OFFSET_POS_0, reg_dec_llr_scale_0);
    *cfg_xxv_ldpc_dec_llr_max_offset_0 = RU_FIELD_GET(0, LDPC, DEC_LLR_SCALE_0, CFG_XXV_LDPC_DEC_LLR_MAX_OFFSET_0, reg_dec_llr_scale_0);
    *cfg_xxv_ldpc_dec_llr_scale_0 = RU_FIELD_GET(0, LDPC, DEC_LLR_SCALE_0, CFG_XXV_LDPC_DEC_LLR_SCALE_0, reg_dec_llr_scale_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profiles_0_set(const ldpc_dec_per_onu_iter_profiles_0 *dec_per_onu_iter_profiles_0)
{
    uint32_t reg_dec_per_onu_iter_profiles_0=0;

#ifdef VALIDATE_PARMS
    if(!dec_per_onu_iter_profiles_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((dec_per_onu_iter_profiles_0->cfg_xxv_ldpc_dec_max_iter_fail_prof_3_0 >= _4BITS_MAX_VAL_) ||
       (dec_per_onu_iter_profiles_0->cfg_xxv_ldpc_dec_max_iter_fail_prof_2_0 >= _4BITS_MAX_VAL_) ||
       (dec_per_onu_iter_profiles_0->cfg_xxv_ldpc_dec_max_iter_fail_prof_1_0 >= _4BITS_MAX_VAL_) ||
       (dec_per_onu_iter_profiles_0->cfg_xxv_ldpc_dec_max_iter_fail_prof_0_0 >= _4BITS_MAX_VAL_) ||
       (dec_per_onu_iter_profiles_0->cfg_xxv_ldpc_dec_max_iter_fail_prof_en_0 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dec_per_onu_iter_profiles_0 = RU_FIELD_SET(0, LDPC, DEC_PER_ONU_ITER_PROFILES_0, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_3_0, reg_dec_per_onu_iter_profiles_0, dec_per_onu_iter_profiles_0->cfg_xxv_ldpc_dec_max_iter_fail_prof_3_0);
    reg_dec_per_onu_iter_profiles_0 = RU_FIELD_SET(0, LDPC, DEC_PER_ONU_ITER_PROFILES_0, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_2_0, reg_dec_per_onu_iter_profiles_0, dec_per_onu_iter_profiles_0->cfg_xxv_ldpc_dec_max_iter_fail_prof_2_0);
    reg_dec_per_onu_iter_profiles_0 = RU_FIELD_SET(0, LDPC, DEC_PER_ONU_ITER_PROFILES_0, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_1_0, reg_dec_per_onu_iter_profiles_0, dec_per_onu_iter_profiles_0->cfg_xxv_ldpc_dec_max_iter_fail_prof_1_0);
    reg_dec_per_onu_iter_profiles_0 = RU_FIELD_SET(0, LDPC, DEC_PER_ONU_ITER_PROFILES_0, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_0_0, reg_dec_per_onu_iter_profiles_0, dec_per_onu_iter_profiles_0->cfg_xxv_ldpc_dec_max_iter_fail_prof_0_0);
    reg_dec_per_onu_iter_profiles_0 = RU_FIELD_SET(0, LDPC, DEC_PER_ONU_ITER_PROFILES_0, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_EN_0, reg_dec_per_onu_iter_profiles_0, dec_per_onu_iter_profiles_0->cfg_xxv_ldpc_dec_max_iter_fail_prof_en_0);

    RU_REG_WRITE(0, LDPC, DEC_PER_ONU_ITER_PROFILES_0, reg_dec_per_onu_iter_profiles_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profiles_0_get(ldpc_dec_per_onu_iter_profiles_0 *dec_per_onu_iter_profiles_0)
{
    uint32_t reg_dec_per_onu_iter_profiles_0;

#ifdef VALIDATE_PARMS
    if(!dec_per_onu_iter_profiles_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_PER_ONU_ITER_PROFILES_0, reg_dec_per_onu_iter_profiles_0);

    dec_per_onu_iter_profiles_0->cfg_xxv_ldpc_dec_max_iter_fail_prof_3_0 = RU_FIELD_GET(0, LDPC, DEC_PER_ONU_ITER_PROFILES_0, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_3_0, reg_dec_per_onu_iter_profiles_0);
    dec_per_onu_iter_profiles_0->cfg_xxv_ldpc_dec_max_iter_fail_prof_2_0 = RU_FIELD_GET(0, LDPC, DEC_PER_ONU_ITER_PROFILES_0, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_2_0, reg_dec_per_onu_iter_profiles_0);
    dec_per_onu_iter_profiles_0->cfg_xxv_ldpc_dec_max_iter_fail_prof_1_0 = RU_FIELD_GET(0, LDPC, DEC_PER_ONU_ITER_PROFILES_0, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_1_0, reg_dec_per_onu_iter_profiles_0);
    dec_per_onu_iter_profiles_0->cfg_xxv_ldpc_dec_max_iter_fail_prof_0_0 = RU_FIELD_GET(0, LDPC, DEC_PER_ONU_ITER_PROFILES_0, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_0_0, reg_dec_per_onu_iter_profiles_0);
    dec_per_onu_iter_profiles_0->cfg_xxv_ldpc_dec_max_iter_fail_prof_en_0 = RU_FIELD_GET(0, LDPC, DEC_PER_ONU_ITER_PROFILES_0, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_EN_0, reg_dec_per_onu_iter_profiles_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_early_fail_det_0_set(uint16_t cfg_ldpc_early_cw_fail_par_cnt_thresh_0, uint8_t cfg_ldpc_early_cw_fail_det_iter_0, bdmf_boolean cfg_ldpc_early_cw_fail_det_en_0)
{
    uint32_t reg_dec_early_fail_det_0=0;

#ifdef VALIDATE_PARMS
    if((cfg_ldpc_early_cw_fail_par_cnt_thresh_0 >= _11BITS_MAX_VAL_) ||
       (cfg_ldpc_early_cw_fail_det_iter_0 >= _4BITS_MAX_VAL_) ||
       (cfg_ldpc_early_cw_fail_det_en_0 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dec_early_fail_det_0 = RU_FIELD_SET(0, LDPC, DEC_EARLY_FAIL_DET_0, CFG_LDPC_EARLY_CW_FAIL_PAR_CNT_THRESH_0, reg_dec_early_fail_det_0, cfg_ldpc_early_cw_fail_par_cnt_thresh_0);
    reg_dec_early_fail_det_0 = RU_FIELD_SET(0, LDPC, DEC_EARLY_FAIL_DET_0, CFG_LDPC_EARLY_CW_FAIL_DET_ITER_0, reg_dec_early_fail_det_0, cfg_ldpc_early_cw_fail_det_iter_0);
    reg_dec_early_fail_det_0 = RU_FIELD_SET(0, LDPC, DEC_EARLY_FAIL_DET_0, CFG_LDPC_EARLY_CW_FAIL_DET_EN_0, reg_dec_early_fail_det_0, cfg_ldpc_early_cw_fail_det_en_0);

    RU_REG_WRITE(0, LDPC, DEC_EARLY_FAIL_DET_0, reg_dec_early_fail_det_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_early_fail_det_0_get(uint16_t *cfg_ldpc_early_cw_fail_par_cnt_thresh_0, uint8_t *cfg_ldpc_early_cw_fail_det_iter_0, bdmf_boolean *cfg_ldpc_early_cw_fail_det_en_0)
{
    uint32_t reg_dec_early_fail_det_0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_early_cw_fail_par_cnt_thresh_0 || !cfg_ldpc_early_cw_fail_det_iter_0 || !cfg_ldpc_early_cw_fail_det_en_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_EARLY_FAIL_DET_0, reg_dec_early_fail_det_0);

    *cfg_ldpc_early_cw_fail_par_cnt_thresh_0 = RU_FIELD_GET(0, LDPC, DEC_EARLY_FAIL_DET_0, CFG_LDPC_EARLY_CW_FAIL_PAR_CNT_THRESH_0, reg_dec_early_fail_det_0);
    *cfg_ldpc_early_cw_fail_det_iter_0 = RU_FIELD_GET(0, LDPC, DEC_EARLY_FAIL_DET_0, CFG_LDPC_EARLY_CW_FAIL_DET_ITER_0, reg_dec_early_fail_det_0);
    *cfg_ldpc_early_cw_fail_det_en_0 = RU_FIELD_GET(0, LDPC, DEC_EARLY_FAIL_DET_0, CFG_LDPC_EARLY_CW_FAIL_DET_EN_0, reg_dec_early_fail_det_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_dyn_scaling_0_set(bdmf_boolean cfg_ldpc_dynamic_c2v_scaling_en_0)
{
    uint32_t reg_dec_dyn_scaling_0=0;

#ifdef VALIDATE_PARMS
    if((cfg_ldpc_dynamic_c2v_scaling_en_0 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dec_dyn_scaling_0 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALING_0, CFG_LDPC_DYNAMIC_C2V_SCALING_EN_0, reg_dec_dyn_scaling_0, cfg_ldpc_dynamic_c2v_scaling_en_0);

    RU_REG_WRITE(0, LDPC, DEC_DYN_SCALING_0, reg_dec_dyn_scaling_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_dyn_scaling_0_get(bdmf_boolean *cfg_ldpc_dynamic_c2v_scaling_en_0)
{
    uint32_t reg_dec_dyn_scaling_0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_dynamic_c2v_scaling_en_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_DYN_SCALING_0, reg_dec_dyn_scaling_0);

    *cfg_ldpc_dynamic_c2v_scaling_en_0 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALING_0, CFG_LDPC_DYNAMIC_C2V_SCALING_EN_0, reg_dec_dyn_scaling_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_dyn_scale_thresh_0_0_set(const ldpc_dec_dyn_scale_thresh_0_0 *dec_dyn_scale_thresh_0_0)
{
    uint32_t reg_dec_dyn_scale_thresh_0_0=0;

#ifdef VALIDATE_PARMS
    if(!dec_dyn_scale_thresh_0_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_7_0 >= _4BITS_MAX_VAL_) ||
       (dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_6_0 >= _4BITS_MAX_VAL_) ||
       (dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_5_0 >= _4BITS_MAX_VAL_) ||
       (dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_4_0 >= _4BITS_MAX_VAL_) ||
       (dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_3_0 >= _4BITS_MAX_VAL_) ||
       (dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_2_0 >= _4BITS_MAX_VAL_) ||
       (dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_1_0 >= _4BITS_MAX_VAL_) ||
       (dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_0_0 >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dec_dyn_scale_thresh_0_0 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_7_0, reg_dec_dyn_scale_thresh_0_0, dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_7_0);
    reg_dec_dyn_scale_thresh_0_0 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_6_0, reg_dec_dyn_scale_thresh_0_0, dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_6_0);
    reg_dec_dyn_scale_thresh_0_0 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_5_0, reg_dec_dyn_scale_thresh_0_0, dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_5_0);
    reg_dec_dyn_scale_thresh_0_0 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_4_0, reg_dec_dyn_scale_thresh_0_0, dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_4_0);
    reg_dec_dyn_scale_thresh_0_0 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_3_0, reg_dec_dyn_scale_thresh_0_0, dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_3_0);
    reg_dec_dyn_scale_thresh_0_0 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_2_0, reg_dec_dyn_scale_thresh_0_0, dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_2_0);
    reg_dec_dyn_scale_thresh_0_0 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_1_0, reg_dec_dyn_scale_thresh_0_0, dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_1_0);
    reg_dec_dyn_scale_thresh_0_0 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_0_0, reg_dec_dyn_scale_thresh_0_0, dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_0_0);

    RU_REG_WRITE(0, LDPC, DEC_DYN_SCALE_THRESH_0_0, reg_dec_dyn_scale_thresh_0_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_dyn_scale_thresh_0_0_get(ldpc_dec_dyn_scale_thresh_0_0 *dec_dyn_scale_thresh_0_0)
{
    uint32_t reg_dec_dyn_scale_thresh_0_0;

#ifdef VALIDATE_PARMS
    if(!dec_dyn_scale_thresh_0_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_DYN_SCALE_THRESH_0_0, reg_dec_dyn_scale_thresh_0_0);

    dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_7_0 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_7_0, reg_dec_dyn_scale_thresh_0_0);
    dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_6_0 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_6_0, reg_dec_dyn_scale_thresh_0_0);
    dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_5_0 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_5_0, reg_dec_dyn_scale_thresh_0_0);
    dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_4_0 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_4_0, reg_dec_dyn_scale_thresh_0_0);
    dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_3_0 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_3_0, reg_dec_dyn_scale_thresh_0_0);
    dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_2_0 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_2_0, reg_dec_dyn_scale_thresh_0_0);
    dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_1_0 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_1_0, reg_dec_dyn_scale_thresh_0_0);
    dec_dyn_scale_thresh_0_0->cfg_ldpc_dynamic_c2v_scale_thresh_0_0 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_0_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_0_0, reg_dec_dyn_scale_thresh_0_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_dyn_scale_thresh_1_0_set(const ldpc_dec_dyn_scale_thresh_1_0 *dec_dyn_scale_thresh_1_0)
{
    uint32_t reg_dec_dyn_scale_thresh_1_0=0;

#ifdef VALIDATE_PARMS
    if(!dec_dyn_scale_thresh_1_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_15_0 >= _4BITS_MAX_VAL_) ||
       (dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_14_0 >= _4BITS_MAX_VAL_) ||
       (dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_13_0 >= _4BITS_MAX_VAL_) ||
       (dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_12_0 >= _4BITS_MAX_VAL_) ||
       (dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_11_0 >= _4BITS_MAX_VAL_) ||
       (dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_10_0 >= _4BITS_MAX_VAL_) ||
       (dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_9_0 >= _4BITS_MAX_VAL_) ||
       (dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_8_0 >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dec_dyn_scale_thresh_1_0 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_15_0, reg_dec_dyn_scale_thresh_1_0, dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_15_0);
    reg_dec_dyn_scale_thresh_1_0 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_14_0, reg_dec_dyn_scale_thresh_1_0, dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_14_0);
    reg_dec_dyn_scale_thresh_1_0 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_13_0, reg_dec_dyn_scale_thresh_1_0, dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_13_0);
    reg_dec_dyn_scale_thresh_1_0 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_12_0, reg_dec_dyn_scale_thresh_1_0, dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_12_0);
    reg_dec_dyn_scale_thresh_1_0 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_11_0, reg_dec_dyn_scale_thresh_1_0, dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_11_0);
    reg_dec_dyn_scale_thresh_1_0 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_10_0, reg_dec_dyn_scale_thresh_1_0, dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_10_0);
    reg_dec_dyn_scale_thresh_1_0 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_9_0, reg_dec_dyn_scale_thresh_1_0, dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_9_0);
    reg_dec_dyn_scale_thresh_1_0 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_8_0, reg_dec_dyn_scale_thresh_1_0, dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_8_0);

    RU_REG_WRITE(0, LDPC, DEC_DYN_SCALE_THRESH_1_0, reg_dec_dyn_scale_thresh_1_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_dyn_scale_thresh_1_0_get(ldpc_dec_dyn_scale_thresh_1_0 *dec_dyn_scale_thresh_1_0)
{
    uint32_t reg_dec_dyn_scale_thresh_1_0;

#ifdef VALIDATE_PARMS
    if(!dec_dyn_scale_thresh_1_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_DYN_SCALE_THRESH_1_0, reg_dec_dyn_scale_thresh_1_0);

    dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_15_0 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_15_0, reg_dec_dyn_scale_thresh_1_0);
    dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_14_0 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_14_0, reg_dec_dyn_scale_thresh_1_0);
    dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_13_0 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_13_0, reg_dec_dyn_scale_thresh_1_0);
    dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_12_0 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_12_0, reg_dec_dyn_scale_thresh_1_0);
    dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_11_0 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_11_0, reg_dec_dyn_scale_thresh_1_0);
    dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_10_0 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_10_0, reg_dec_dyn_scale_thresh_1_0);
    dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_9_0 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_9_0, reg_dec_dyn_scale_thresh_1_0);
    dec_dyn_scale_thresh_1_0->cfg_ldpc_dynamic_c2v_scale_thresh_8_0 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_1_0, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_8_0, reg_dec_dyn_scale_thresh_1_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_load_det_0_set(bdmf_boolean cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_0, uint8_t ldpc_dec_rt_status_avg_iter_cnt_0)
{
    uint32_t reg_dec_load_det_0=0;

#ifdef VALIDATE_PARMS
    if((cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_0 >= _1BITS_MAX_VAL_) ||
       (ldpc_dec_rt_status_avg_iter_cnt_0 >= _5BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dec_load_det_0 = RU_FIELD_SET(0, LDPC, DEC_LOAD_DET_0, CFG_LDPC_DEC_CLR_RT_STATUS_AVG_ITER_CNT_0, reg_dec_load_det_0, cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_0);
    reg_dec_load_det_0 = RU_FIELD_SET(0, LDPC, DEC_LOAD_DET_0, LDPC_DEC_RT_STATUS_AVG_ITER_CNT_0, reg_dec_load_det_0, ldpc_dec_rt_status_avg_iter_cnt_0);

    RU_REG_WRITE(0, LDPC, DEC_LOAD_DET_0, reg_dec_load_det_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_load_det_0_get(bdmf_boolean *cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_0, uint8_t *ldpc_dec_rt_status_avg_iter_cnt_0)
{
    uint32_t reg_dec_load_det_0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_0 || !ldpc_dec_rt_status_avg_iter_cnt_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_LOAD_DET_0, reg_dec_load_det_0);

    *cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_0 = RU_FIELD_GET(0, LDPC, DEC_LOAD_DET_0, CFG_LDPC_DEC_CLR_RT_STATUS_AVG_ITER_CNT_0, reg_dec_load_det_0);
    *ldpc_dec_rt_status_avg_iter_cnt_0 = RU_FIELD_GET(0, LDPC, DEC_LOAD_DET_0, LDPC_DEC_RT_STATUS_AVG_ITER_CNT_0, reg_dec_load_det_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_stat_cw_cnt_0_set(uint32_t xxv_ldpc_dec_stat_cw_cnt_0)
{
    uint32_t reg_dec_stat_cw_cnt_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_stat_cw_cnt_0 = RU_FIELD_SET(0, LDPC, DEC_STAT_CW_CNT_0, XXV_LDPC_DEC_STAT_CW_CNT_0, reg_dec_stat_cw_cnt_0, xxv_ldpc_dec_stat_cw_cnt_0);

    RU_REG_WRITE(0, LDPC, DEC_STAT_CW_CNT_0, reg_dec_stat_cw_cnt_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_stat_cw_cnt_0_get(uint32_t *xxv_ldpc_dec_stat_cw_cnt_0)
{
    uint32_t reg_dec_stat_cw_cnt_0;

#ifdef VALIDATE_PARMS
    if(!xxv_ldpc_dec_stat_cw_cnt_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_STAT_CW_CNT_0, reg_dec_stat_cw_cnt_0);

    *xxv_ldpc_dec_stat_cw_cnt_0 = RU_FIELD_GET(0, LDPC, DEC_STAT_CW_CNT_0, XXV_LDPC_DEC_STAT_CW_CNT_0, reg_dec_stat_cw_cnt_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_stat_cw_fail_cnt_0_set(uint32_t xxv_ldpc_dec_stat_cw_fail_cnt_0)
{
    uint32_t reg_dec_stat_cw_fail_cnt_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_stat_cw_fail_cnt_0 = RU_FIELD_SET(0, LDPC, DEC_STAT_CW_FAIL_CNT_0, XXV_LDPC_DEC_STAT_CW_FAIL_CNT_0, reg_dec_stat_cw_fail_cnt_0, xxv_ldpc_dec_stat_cw_fail_cnt_0);

    RU_REG_WRITE(0, LDPC, DEC_STAT_CW_FAIL_CNT_0, reg_dec_stat_cw_fail_cnt_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_stat_cw_fail_cnt_0_get(uint32_t *xxv_ldpc_dec_stat_cw_fail_cnt_0)
{
    uint32_t reg_dec_stat_cw_fail_cnt_0;

#ifdef VALIDATE_PARMS
    if(!xxv_ldpc_dec_stat_cw_fail_cnt_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_STAT_CW_FAIL_CNT_0, reg_dec_stat_cw_fail_cnt_0);

    *xxv_ldpc_dec_stat_cw_fail_cnt_0 = RU_FIELD_GET(0, LDPC, DEC_STAT_CW_FAIL_CNT_0, XXV_LDPC_DEC_STAT_CW_FAIL_CNT_0, reg_dec_stat_cw_fail_cnt_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_stat_biterr_01_cnt_0_set(uint32_t xxv_ldpc_dec_stat_biterr_01_cnt_0)
{
    uint32_t reg_dec_stat_biterr_01_cnt_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_stat_biterr_01_cnt_0 = RU_FIELD_SET(0, LDPC, DEC_STAT_BITERR_01_CNT_0, XXV_LDPC_DEC_STAT_BITERR_01_CNT_0, reg_dec_stat_biterr_01_cnt_0, xxv_ldpc_dec_stat_biterr_01_cnt_0);

    RU_REG_WRITE(0, LDPC, DEC_STAT_BITERR_01_CNT_0, reg_dec_stat_biterr_01_cnt_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_stat_biterr_01_cnt_0_get(uint32_t *xxv_ldpc_dec_stat_biterr_01_cnt_0)
{
    uint32_t reg_dec_stat_biterr_01_cnt_0;

#ifdef VALIDATE_PARMS
    if(!xxv_ldpc_dec_stat_biterr_01_cnt_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_STAT_BITERR_01_CNT_0, reg_dec_stat_biterr_01_cnt_0);

    *xxv_ldpc_dec_stat_biterr_01_cnt_0 = RU_FIELD_GET(0, LDPC, DEC_STAT_BITERR_01_CNT_0, XXV_LDPC_DEC_STAT_BITERR_01_CNT_0, reg_dec_stat_biterr_01_cnt_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_stat_biterr_10_cnt_0_set(uint32_t xxv_ldpc_dec_stat_biterr_10_cnt_0)
{
    uint32_t reg_dec_stat_biterr_10_cnt_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_stat_biterr_10_cnt_0 = RU_FIELD_SET(0, LDPC, DEC_STAT_BITERR_10_CNT_0, XXV_LDPC_DEC_STAT_BITERR_10_CNT_0, reg_dec_stat_biterr_10_cnt_0, xxv_ldpc_dec_stat_biterr_10_cnt_0);

    RU_REG_WRITE(0, LDPC, DEC_STAT_BITERR_10_CNT_0, reg_dec_stat_biterr_10_cnt_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_stat_biterr_10_cnt_0_get(uint32_t *xxv_ldpc_dec_stat_biterr_10_cnt_0)
{
    uint32_t reg_dec_stat_biterr_10_cnt_0;

#ifdef VALIDATE_PARMS
    if(!xxv_ldpc_dec_stat_biterr_10_cnt_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_STAT_BITERR_10_CNT_0, reg_dec_stat_biterr_10_cnt_0);

    *xxv_ldpc_dec_stat_biterr_10_cnt_0 = RU_FIELD_GET(0, LDPC, DEC_STAT_BITERR_10_CNT_0, XXV_LDPC_DEC_STAT_BITERR_10_CNT_0, reg_dec_stat_biterr_10_cnt_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_enc_itu_onu_tx_latency_cfg_set(uint16_t cfg_ldpc_enc_itu_onu_tx_latency_threshold)
{
    uint32_t reg_enc_itu_onu_tx_latency_cfg=0;

#ifdef VALIDATE_PARMS
    if((cfg_ldpc_enc_itu_onu_tx_latency_threshold >= _9BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_enc_itu_onu_tx_latency_cfg = RU_FIELD_SET(0, LDPC, ENC_ITU_ONU_TX_LATENCY_CFG, CFG_LDPC_ENC_ITU_ONU_TX_LATENCY_THRESHOLD, reg_enc_itu_onu_tx_latency_cfg, cfg_ldpc_enc_itu_onu_tx_latency_threshold);

    RU_REG_WRITE(0, LDPC, ENC_ITU_ONU_TX_LATENCY_CFG, reg_enc_itu_onu_tx_latency_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_enc_itu_onu_tx_latency_cfg_get(uint16_t *cfg_ldpc_enc_itu_onu_tx_latency_threshold)
{
    uint32_t reg_enc_itu_onu_tx_latency_cfg;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_enc_itu_onu_tx_latency_threshold)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, ENC_ITU_ONU_TX_LATENCY_CFG, reg_enc_itu_onu_tx_latency_cfg);

    *cfg_ldpc_enc_itu_onu_tx_latency_threshold = RU_FIELD_GET(0, LDPC, ENC_ITU_ONU_TX_LATENCY_CFG, CFG_LDPC_ENC_ITU_ONU_TX_LATENCY_THRESHOLD, reg_enc_itu_onu_tx_latency_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_ctrl_1_set(const ldpc_dec_ctrl_1 *dec_ctrl_1)
{
    uint32_t reg_dec_ctrl_1=0;

#ifdef VALIDATE_PARMS
    if(!dec_ctrl_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((dec_ctrl_1->cfg_itu_hsp_puncturing_mode_1 >= _1BITS_MAX_VAL_) ||
       (dec_ctrl_1->cfg_itu_hsp_mode_1 >= _1BITS_MAX_VAL_) ||
       (dec_ctrl_1->cfg_ldpc_fwd_init_hd_if_cw_max_iter_1 >= _1BITS_MAX_VAL_) ||
       (dec_ctrl_1->cfg_xxv_ldpc_dec_internal_endian_swap_1 >= _1BITS_MAX_VAL_) ||
       (dec_ctrl_1->cfg_xxv_ldpc_dec_layer_7_start_swap_1 >= _1BITS_MAX_VAL_) ||
       (dec_ctrl_1->cfg_xxv_ldpc_dec_max_iter_fail_1 >= _4BITS_MAX_VAL_) ||
       (dec_ctrl_1->cfg_xxv_ldpc_enc_bypass_full_itlvr_1 >= _1BITS_MAX_VAL_) ||
       (dec_ctrl_1->cfg_xxv_ldpc_enc_bypass_user_ditlvr_1 >= _1BITS_MAX_VAL_) ||
       (dec_ctrl_1->cfg_xxv_ldpc_dec_bypass_itlvr_1 >= _1BITS_MAX_VAL_) ||
       (dec_ctrl_1->cfg_xxv_ldpc_dec_bypass_ditlvr_1 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dec_ctrl_1 = RU_FIELD_SET(0, LDPC, DEC_CTRL_1, CFG_ITU_HSP_PUNCTURING_MODE_1, reg_dec_ctrl_1, dec_ctrl_1->cfg_itu_hsp_puncturing_mode_1);
    reg_dec_ctrl_1 = RU_FIELD_SET(0, LDPC, DEC_CTRL_1, CFG_ITU_HSP_MODE_1, reg_dec_ctrl_1, dec_ctrl_1->cfg_itu_hsp_mode_1);
    reg_dec_ctrl_1 = RU_FIELD_SET(0, LDPC, DEC_CTRL_1, CFG_LDPC_FWD_INIT_HD_IF_CW_MAX_ITER_1, reg_dec_ctrl_1, dec_ctrl_1->cfg_ldpc_fwd_init_hd_if_cw_max_iter_1);
    reg_dec_ctrl_1 = RU_FIELD_SET(0, LDPC, DEC_CTRL_1, CFG_XXV_LDPC_DEC_INTERNAL_ENDIAN_SWAP_1, reg_dec_ctrl_1, dec_ctrl_1->cfg_xxv_ldpc_dec_internal_endian_swap_1);
    reg_dec_ctrl_1 = RU_FIELD_SET(0, LDPC, DEC_CTRL_1, CFG_XXV_LDPC_DEC_LAYER_7_START_SWAP_1, reg_dec_ctrl_1, dec_ctrl_1->cfg_xxv_ldpc_dec_layer_7_start_swap_1);
    reg_dec_ctrl_1 = RU_FIELD_SET(0, LDPC, DEC_CTRL_1, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_1, reg_dec_ctrl_1, dec_ctrl_1->cfg_xxv_ldpc_dec_max_iter_fail_1);
    reg_dec_ctrl_1 = RU_FIELD_SET(0, LDPC, DEC_CTRL_1, CFG_XXV_LDPC_ENC_BYPASS_FULL_ITLVR_1, reg_dec_ctrl_1, dec_ctrl_1->cfg_xxv_ldpc_enc_bypass_full_itlvr_1);
    reg_dec_ctrl_1 = RU_FIELD_SET(0, LDPC, DEC_CTRL_1, CFG_XXV_LDPC_ENC_BYPASS_USER_DITLVR_1, reg_dec_ctrl_1, dec_ctrl_1->cfg_xxv_ldpc_enc_bypass_user_ditlvr_1);
    reg_dec_ctrl_1 = RU_FIELD_SET(0, LDPC, DEC_CTRL_1, CFG_XXV_LDPC_DEC_BYPASS_ITLVR_1, reg_dec_ctrl_1, dec_ctrl_1->cfg_xxv_ldpc_dec_bypass_itlvr_1);
    reg_dec_ctrl_1 = RU_FIELD_SET(0, LDPC, DEC_CTRL_1, CFG_XXV_LDPC_DEC_BYPASS_DITLVR_1, reg_dec_ctrl_1, dec_ctrl_1->cfg_xxv_ldpc_dec_bypass_ditlvr_1);

    RU_REG_WRITE(0, LDPC, DEC_CTRL_1, reg_dec_ctrl_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_ctrl_1_get(ldpc_dec_ctrl_1 *dec_ctrl_1)
{
    uint32_t reg_dec_ctrl_1;

#ifdef VALIDATE_PARMS
    if(!dec_ctrl_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_CTRL_1, reg_dec_ctrl_1);

    dec_ctrl_1->cfg_itu_hsp_puncturing_mode_1 = RU_FIELD_GET(0, LDPC, DEC_CTRL_1, CFG_ITU_HSP_PUNCTURING_MODE_1, reg_dec_ctrl_1);
    dec_ctrl_1->cfg_itu_hsp_mode_1 = RU_FIELD_GET(0, LDPC, DEC_CTRL_1, CFG_ITU_HSP_MODE_1, reg_dec_ctrl_1);
    dec_ctrl_1->cfg_ldpc_fwd_init_hd_if_cw_max_iter_1 = RU_FIELD_GET(0, LDPC, DEC_CTRL_1, CFG_LDPC_FWD_INIT_HD_IF_CW_MAX_ITER_1, reg_dec_ctrl_1);
    dec_ctrl_1->cfg_xxv_ldpc_dec_internal_endian_swap_1 = RU_FIELD_GET(0, LDPC, DEC_CTRL_1, CFG_XXV_LDPC_DEC_INTERNAL_ENDIAN_SWAP_1, reg_dec_ctrl_1);
    dec_ctrl_1->cfg_xxv_ldpc_dec_layer_7_start_swap_1 = RU_FIELD_GET(0, LDPC, DEC_CTRL_1, CFG_XXV_LDPC_DEC_LAYER_7_START_SWAP_1, reg_dec_ctrl_1);
    dec_ctrl_1->cfg_xxv_ldpc_dec_max_iter_fail_1 = RU_FIELD_GET(0, LDPC, DEC_CTRL_1, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_1, reg_dec_ctrl_1);
    dec_ctrl_1->cfg_xxv_ldpc_enc_bypass_full_itlvr_1 = RU_FIELD_GET(0, LDPC, DEC_CTRL_1, CFG_XXV_LDPC_ENC_BYPASS_FULL_ITLVR_1, reg_dec_ctrl_1);
    dec_ctrl_1->cfg_xxv_ldpc_enc_bypass_user_ditlvr_1 = RU_FIELD_GET(0, LDPC, DEC_CTRL_1, CFG_XXV_LDPC_ENC_BYPASS_USER_DITLVR_1, reg_dec_ctrl_1);
    dec_ctrl_1->cfg_xxv_ldpc_dec_bypass_itlvr_1 = RU_FIELD_GET(0, LDPC, DEC_CTRL_1, CFG_XXV_LDPC_DEC_BYPASS_ITLVR_1, reg_dec_ctrl_1);
    dec_ctrl_1->cfg_xxv_ldpc_dec_bypass_ditlvr_1 = RU_FIELD_GET(0, LDPC, DEC_CTRL_1, CFG_XXV_LDPC_DEC_BYPASS_DITLVR_1, reg_dec_ctrl_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_scale_1_set(uint8_t cfg_xxv_ldpc_dec_scale_1)
{
    uint32_t reg_dec_scale_1=0;

#ifdef VALIDATE_PARMS
    if((cfg_xxv_ldpc_dec_scale_1 >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dec_scale_1 = RU_FIELD_SET(0, LDPC, DEC_SCALE_1, CFG_XXV_LDPC_DEC_SCALE_1, reg_dec_scale_1, cfg_xxv_ldpc_dec_scale_1);

    RU_REG_WRITE(0, LDPC, DEC_SCALE_1, reg_dec_scale_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_scale_1_get(uint8_t *cfg_xxv_ldpc_dec_scale_1)
{
    uint32_t reg_dec_scale_1;

#ifdef VALIDATE_PARMS
    if(!cfg_xxv_ldpc_dec_scale_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SCALE_1, reg_dec_scale_1);

    *cfg_xxv_ldpc_dec_scale_1 = RU_FIELD_GET(0, LDPC, DEC_SCALE_1, CFG_XXV_LDPC_DEC_SCALE_1, reg_dec_scale_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_llr_max_1_set(uint8_t cfg_xxv_ldpc_dec_llr_max_1)
{
    uint32_t reg_dec_llr_max_1=0;

#ifdef VALIDATE_PARMS
    if((cfg_xxv_ldpc_dec_llr_max_1 >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dec_llr_max_1 = RU_FIELD_SET(0, LDPC, DEC_LLR_MAX_1, CFG_XXV_LDPC_DEC_LLR_MAX_1, reg_dec_llr_max_1, cfg_xxv_ldpc_dec_llr_max_1);

    RU_REG_WRITE(0, LDPC, DEC_LLR_MAX_1, reg_dec_llr_max_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_llr_max_1_get(uint8_t *cfg_xxv_ldpc_dec_llr_max_1)
{
    uint32_t reg_dec_llr_max_1;

#ifdef VALIDATE_PARMS
    if(!cfg_xxv_ldpc_dec_llr_max_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_LLR_MAX_1, reg_dec_llr_max_1);

    *cfg_xxv_ldpc_dec_llr_max_1 = RU_FIELD_GET(0, LDPC, DEC_LLR_MAX_1, CFG_XXV_LDPC_DEC_LLR_MAX_1, reg_dec_llr_max_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_llr_scale_1_set(uint8_t cfg_xxv_ldpc_dec_llr_offset_pos_1, uint8_t cfg_xxv_ldpc_dec_llr_max_offset_1, uint8_t cfg_xxv_ldpc_dec_llr_scale_1)
{
    uint32_t reg_dec_llr_scale_1=0;

#ifdef VALIDATE_PARMS
    if((cfg_xxv_ldpc_dec_llr_offset_pos_1 >= _6BITS_MAX_VAL_) ||
       (cfg_xxv_ldpc_dec_llr_max_offset_1 >= _4BITS_MAX_VAL_) ||
       (cfg_xxv_ldpc_dec_llr_scale_1 >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dec_llr_scale_1 = RU_FIELD_SET(0, LDPC, DEC_LLR_SCALE_1, CFG_XXV_LDPC_DEC_LLR_OFFSET_POS_1, reg_dec_llr_scale_1, cfg_xxv_ldpc_dec_llr_offset_pos_1);
    reg_dec_llr_scale_1 = RU_FIELD_SET(0, LDPC, DEC_LLR_SCALE_1, CFG_XXV_LDPC_DEC_LLR_MAX_OFFSET_1, reg_dec_llr_scale_1, cfg_xxv_ldpc_dec_llr_max_offset_1);
    reg_dec_llr_scale_1 = RU_FIELD_SET(0, LDPC, DEC_LLR_SCALE_1, CFG_XXV_LDPC_DEC_LLR_SCALE_1, reg_dec_llr_scale_1, cfg_xxv_ldpc_dec_llr_scale_1);

    RU_REG_WRITE(0, LDPC, DEC_LLR_SCALE_1, reg_dec_llr_scale_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_llr_scale_1_get(uint8_t *cfg_xxv_ldpc_dec_llr_offset_pos_1, uint8_t *cfg_xxv_ldpc_dec_llr_max_offset_1, uint8_t *cfg_xxv_ldpc_dec_llr_scale_1)
{
    uint32_t reg_dec_llr_scale_1;

#ifdef VALIDATE_PARMS
    if(!cfg_xxv_ldpc_dec_llr_offset_pos_1 || !cfg_xxv_ldpc_dec_llr_max_offset_1 || !cfg_xxv_ldpc_dec_llr_scale_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_LLR_SCALE_1, reg_dec_llr_scale_1);

    *cfg_xxv_ldpc_dec_llr_offset_pos_1 = RU_FIELD_GET(0, LDPC, DEC_LLR_SCALE_1, CFG_XXV_LDPC_DEC_LLR_OFFSET_POS_1, reg_dec_llr_scale_1);
    *cfg_xxv_ldpc_dec_llr_max_offset_1 = RU_FIELD_GET(0, LDPC, DEC_LLR_SCALE_1, CFG_XXV_LDPC_DEC_LLR_MAX_OFFSET_1, reg_dec_llr_scale_1);
    *cfg_xxv_ldpc_dec_llr_scale_1 = RU_FIELD_GET(0, LDPC, DEC_LLR_SCALE_1, CFG_XXV_LDPC_DEC_LLR_SCALE_1, reg_dec_llr_scale_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profiles_1_set(const ldpc_dec_per_onu_iter_profiles_1 *dec_per_onu_iter_profiles_1)
{
    uint32_t reg_dec_per_onu_iter_profiles_1=0;

#ifdef VALIDATE_PARMS
    if(!dec_per_onu_iter_profiles_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((dec_per_onu_iter_profiles_1->cfg_xxv_ldpc_dec_max_iter_fail_prof_3_1 >= _4BITS_MAX_VAL_) ||
       (dec_per_onu_iter_profiles_1->cfg_xxv_ldpc_dec_max_iter_fail_prof_2_1 >= _4BITS_MAX_VAL_) ||
       (dec_per_onu_iter_profiles_1->cfg_xxv_ldpc_dec_max_iter_fail_prof_1_1 >= _4BITS_MAX_VAL_) ||
       (dec_per_onu_iter_profiles_1->cfg_xxv_ldpc_dec_max_iter_fail_prof_0_1 >= _4BITS_MAX_VAL_) ||
       (dec_per_onu_iter_profiles_1->cfg_xxv_ldpc_dec_max_iter_fail_prof_en_1 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dec_per_onu_iter_profiles_1 = RU_FIELD_SET(0, LDPC, DEC_PER_ONU_ITER_PROFILES_1, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_3_1, reg_dec_per_onu_iter_profiles_1, dec_per_onu_iter_profiles_1->cfg_xxv_ldpc_dec_max_iter_fail_prof_3_1);
    reg_dec_per_onu_iter_profiles_1 = RU_FIELD_SET(0, LDPC, DEC_PER_ONU_ITER_PROFILES_1, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_2_1, reg_dec_per_onu_iter_profiles_1, dec_per_onu_iter_profiles_1->cfg_xxv_ldpc_dec_max_iter_fail_prof_2_1);
    reg_dec_per_onu_iter_profiles_1 = RU_FIELD_SET(0, LDPC, DEC_PER_ONU_ITER_PROFILES_1, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_1_1, reg_dec_per_onu_iter_profiles_1, dec_per_onu_iter_profiles_1->cfg_xxv_ldpc_dec_max_iter_fail_prof_1_1);
    reg_dec_per_onu_iter_profiles_1 = RU_FIELD_SET(0, LDPC, DEC_PER_ONU_ITER_PROFILES_1, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_0_1, reg_dec_per_onu_iter_profiles_1, dec_per_onu_iter_profiles_1->cfg_xxv_ldpc_dec_max_iter_fail_prof_0_1);
    reg_dec_per_onu_iter_profiles_1 = RU_FIELD_SET(0, LDPC, DEC_PER_ONU_ITER_PROFILES_1, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_EN_1, reg_dec_per_onu_iter_profiles_1, dec_per_onu_iter_profiles_1->cfg_xxv_ldpc_dec_max_iter_fail_prof_en_1);

    RU_REG_WRITE(0, LDPC, DEC_PER_ONU_ITER_PROFILES_1, reg_dec_per_onu_iter_profiles_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profiles_1_get(ldpc_dec_per_onu_iter_profiles_1 *dec_per_onu_iter_profiles_1)
{
    uint32_t reg_dec_per_onu_iter_profiles_1;

#ifdef VALIDATE_PARMS
    if(!dec_per_onu_iter_profiles_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_PER_ONU_ITER_PROFILES_1, reg_dec_per_onu_iter_profiles_1);

    dec_per_onu_iter_profiles_1->cfg_xxv_ldpc_dec_max_iter_fail_prof_3_1 = RU_FIELD_GET(0, LDPC, DEC_PER_ONU_ITER_PROFILES_1, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_3_1, reg_dec_per_onu_iter_profiles_1);
    dec_per_onu_iter_profiles_1->cfg_xxv_ldpc_dec_max_iter_fail_prof_2_1 = RU_FIELD_GET(0, LDPC, DEC_PER_ONU_ITER_PROFILES_1, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_2_1, reg_dec_per_onu_iter_profiles_1);
    dec_per_onu_iter_profiles_1->cfg_xxv_ldpc_dec_max_iter_fail_prof_1_1 = RU_FIELD_GET(0, LDPC, DEC_PER_ONU_ITER_PROFILES_1, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_1_1, reg_dec_per_onu_iter_profiles_1);
    dec_per_onu_iter_profiles_1->cfg_xxv_ldpc_dec_max_iter_fail_prof_0_1 = RU_FIELD_GET(0, LDPC, DEC_PER_ONU_ITER_PROFILES_1, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_0_1, reg_dec_per_onu_iter_profiles_1);
    dec_per_onu_iter_profiles_1->cfg_xxv_ldpc_dec_max_iter_fail_prof_en_1 = RU_FIELD_GET(0, LDPC, DEC_PER_ONU_ITER_PROFILES_1, CFG_XXV_LDPC_DEC_MAX_ITER_FAIL_PROF_EN_1, reg_dec_per_onu_iter_profiles_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_early_fail_det_1_set(uint16_t cfg_ldpc_early_cw_fail_par_cnt_thresh_1, uint8_t cfg_ldpc_early_cw_fail_det_iter_1, bdmf_boolean cfg_ldpc_early_cw_fail_det_en_1)
{
    uint32_t reg_dec_early_fail_det_1=0;

#ifdef VALIDATE_PARMS
    if((cfg_ldpc_early_cw_fail_par_cnt_thresh_1 >= _11BITS_MAX_VAL_) ||
       (cfg_ldpc_early_cw_fail_det_iter_1 >= _4BITS_MAX_VAL_) ||
       (cfg_ldpc_early_cw_fail_det_en_1 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dec_early_fail_det_1 = RU_FIELD_SET(0, LDPC, DEC_EARLY_FAIL_DET_1, CFG_LDPC_EARLY_CW_FAIL_PAR_CNT_THRESH_1, reg_dec_early_fail_det_1, cfg_ldpc_early_cw_fail_par_cnt_thresh_1);
    reg_dec_early_fail_det_1 = RU_FIELD_SET(0, LDPC, DEC_EARLY_FAIL_DET_1, CFG_LDPC_EARLY_CW_FAIL_DET_ITER_1, reg_dec_early_fail_det_1, cfg_ldpc_early_cw_fail_det_iter_1);
    reg_dec_early_fail_det_1 = RU_FIELD_SET(0, LDPC, DEC_EARLY_FAIL_DET_1, CFG_LDPC_EARLY_CW_FAIL_DET_EN_1, reg_dec_early_fail_det_1, cfg_ldpc_early_cw_fail_det_en_1);

    RU_REG_WRITE(0, LDPC, DEC_EARLY_FAIL_DET_1, reg_dec_early_fail_det_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_early_fail_det_1_get(uint16_t *cfg_ldpc_early_cw_fail_par_cnt_thresh_1, uint8_t *cfg_ldpc_early_cw_fail_det_iter_1, bdmf_boolean *cfg_ldpc_early_cw_fail_det_en_1)
{
    uint32_t reg_dec_early_fail_det_1;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_early_cw_fail_par_cnt_thresh_1 || !cfg_ldpc_early_cw_fail_det_iter_1 || !cfg_ldpc_early_cw_fail_det_en_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_EARLY_FAIL_DET_1, reg_dec_early_fail_det_1);

    *cfg_ldpc_early_cw_fail_par_cnt_thresh_1 = RU_FIELD_GET(0, LDPC, DEC_EARLY_FAIL_DET_1, CFG_LDPC_EARLY_CW_FAIL_PAR_CNT_THRESH_1, reg_dec_early_fail_det_1);
    *cfg_ldpc_early_cw_fail_det_iter_1 = RU_FIELD_GET(0, LDPC, DEC_EARLY_FAIL_DET_1, CFG_LDPC_EARLY_CW_FAIL_DET_ITER_1, reg_dec_early_fail_det_1);
    *cfg_ldpc_early_cw_fail_det_en_1 = RU_FIELD_GET(0, LDPC, DEC_EARLY_FAIL_DET_1, CFG_LDPC_EARLY_CW_FAIL_DET_EN_1, reg_dec_early_fail_det_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_dyn_scaling_1_set(bdmf_boolean cfg_ldpc_dynamic_c2v_scaling_en_1)
{
    uint32_t reg_dec_dyn_scaling_1=0;

#ifdef VALIDATE_PARMS
    if((cfg_ldpc_dynamic_c2v_scaling_en_1 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dec_dyn_scaling_1 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALING_1, CFG_LDPC_DYNAMIC_C2V_SCALING_EN_1, reg_dec_dyn_scaling_1, cfg_ldpc_dynamic_c2v_scaling_en_1);

    RU_REG_WRITE(0, LDPC, DEC_DYN_SCALING_1, reg_dec_dyn_scaling_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_dyn_scaling_1_get(bdmf_boolean *cfg_ldpc_dynamic_c2v_scaling_en_1)
{
    uint32_t reg_dec_dyn_scaling_1;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_dynamic_c2v_scaling_en_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_DYN_SCALING_1, reg_dec_dyn_scaling_1);

    *cfg_ldpc_dynamic_c2v_scaling_en_1 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALING_1, CFG_LDPC_DYNAMIC_C2V_SCALING_EN_1, reg_dec_dyn_scaling_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_dyn_scale_thresh_0_1_set(const ldpc_dec_dyn_scale_thresh_0_1 *dec_dyn_scale_thresh_0_1)
{
    uint32_t reg_dec_dyn_scale_thresh_0_1=0;

#ifdef VALIDATE_PARMS
    if(!dec_dyn_scale_thresh_0_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_7_1 >= _4BITS_MAX_VAL_) ||
       (dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_6_1 >= _4BITS_MAX_VAL_) ||
       (dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_5_1 >= _4BITS_MAX_VAL_) ||
       (dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_4_1 >= _4BITS_MAX_VAL_) ||
       (dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_3_1 >= _4BITS_MAX_VAL_) ||
       (dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_2_1 >= _4BITS_MAX_VAL_) ||
       (dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_1_1 >= _4BITS_MAX_VAL_) ||
       (dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_0_1 >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dec_dyn_scale_thresh_0_1 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_7_1, reg_dec_dyn_scale_thresh_0_1, dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_7_1);
    reg_dec_dyn_scale_thresh_0_1 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_6_1, reg_dec_dyn_scale_thresh_0_1, dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_6_1);
    reg_dec_dyn_scale_thresh_0_1 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_5_1, reg_dec_dyn_scale_thresh_0_1, dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_5_1);
    reg_dec_dyn_scale_thresh_0_1 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_4_1, reg_dec_dyn_scale_thresh_0_1, dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_4_1);
    reg_dec_dyn_scale_thresh_0_1 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_3_1, reg_dec_dyn_scale_thresh_0_1, dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_3_1);
    reg_dec_dyn_scale_thresh_0_1 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_2_1, reg_dec_dyn_scale_thresh_0_1, dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_2_1);
    reg_dec_dyn_scale_thresh_0_1 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_1_1, reg_dec_dyn_scale_thresh_0_1, dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_1_1);
    reg_dec_dyn_scale_thresh_0_1 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_0_1, reg_dec_dyn_scale_thresh_0_1, dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_0_1);

    RU_REG_WRITE(0, LDPC, DEC_DYN_SCALE_THRESH_0_1, reg_dec_dyn_scale_thresh_0_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_dyn_scale_thresh_0_1_get(ldpc_dec_dyn_scale_thresh_0_1 *dec_dyn_scale_thresh_0_1)
{
    uint32_t reg_dec_dyn_scale_thresh_0_1;

#ifdef VALIDATE_PARMS
    if(!dec_dyn_scale_thresh_0_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_DYN_SCALE_THRESH_0_1, reg_dec_dyn_scale_thresh_0_1);

    dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_7_1 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_7_1, reg_dec_dyn_scale_thresh_0_1);
    dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_6_1 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_6_1, reg_dec_dyn_scale_thresh_0_1);
    dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_5_1 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_5_1, reg_dec_dyn_scale_thresh_0_1);
    dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_4_1 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_4_1, reg_dec_dyn_scale_thresh_0_1);
    dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_3_1 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_3_1, reg_dec_dyn_scale_thresh_0_1);
    dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_2_1 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_2_1, reg_dec_dyn_scale_thresh_0_1);
    dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_1_1 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_1_1, reg_dec_dyn_scale_thresh_0_1);
    dec_dyn_scale_thresh_0_1->cfg_ldpc_dynamic_c2v_scale_thresh_0_1 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_0_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_0_1, reg_dec_dyn_scale_thresh_0_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_dyn_scale_thresh_1_1_set(const ldpc_dec_dyn_scale_thresh_1_1 *dec_dyn_scale_thresh_1_1)
{
    uint32_t reg_dec_dyn_scale_thresh_1_1=0;

#ifdef VALIDATE_PARMS
    if(!dec_dyn_scale_thresh_1_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_15_1 >= _4BITS_MAX_VAL_) ||
       (dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_14_1 >= _4BITS_MAX_VAL_) ||
       (dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_13_1 >= _4BITS_MAX_VAL_) ||
       (dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_12_1 >= _4BITS_MAX_VAL_) ||
       (dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_11_1 >= _4BITS_MAX_VAL_) ||
       (dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_10_1 >= _4BITS_MAX_VAL_) ||
       (dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_9_1 >= _4BITS_MAX_VAL_) ||
       (dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_8_1 >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dec_dyn_scale_thresh_1_1 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_15_1, reg_dec_dyn_scale_thresh_1_1, dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_15_1);
    reg_dec_dyn_scale_thresh_1_1 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_14_1, reg_dec_dyn_scale_thresh_1_1, dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_14_1);
    reg_dec_dyn_scale_thresh_1_1 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_13_1, reg_dec_dyn_scale_thresh_1_1, dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_13_1);
    reg_dec_dyn_scale_thresh_1_1 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_12_1, reg_dec_dyn_scale_thresh_1_1, dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_12_1);
    reg_dec_dyn_scale_thresh_1_1 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_11_1, reg_dec_dyn_scale_thresh_1_1, dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_11_1);
    reg_dec_dyn_scale_thresh_1_1 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_10_1, reg_dec_dyn_scale_thresh_1_1, dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_10_1);
    reg_dec_dyn_scale_thresh_1_1 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_9_1, reg_dec_dyn_scale_thresh_1_1, dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_9_1);
    reg_dec_dyn_scale_thresh_1_1 = RU_FIELD_SET(0, LDPC, DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_8_1, reg_dec_dyn_scale_thresh_1_1, dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_8_1);

    RU_REG_WRITE(0, LDPC, DEC_DYN_SCALE_THRESH_1_1, reg_dec_dyn_scale_thresh_1_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_dyn_scale_thresh_1_1_get(ldpc_dec_dyn_scale_thresh_1_1 *dec_dyn_scale_thresh_1_1)
{
    uint32_t reg_dec_dyn_scale_thresh_1_1;

#ifdef VALIDATE_PARMS
    if(!dec_dyn_scale_thresh_1_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_DYN_SCALE_THRESH_1_1, reg_dec_dyn_scale_thresh_1_1);

    dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_15_1 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_15_1, reg_dec_dyn_scale_thresh_1_1);
    dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_14_1 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_14_1, reg_dec_dyn_scale_thresh_1_1);
    dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_13_1 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_13_1, reg_dec_dyn_scale_thresh_1_1);
    dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_12_1 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_12_1, reg_dec_dyn_scale_thresh_1_1);
    dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_11_1 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_11_1, reg_dec_dyn_scale_thresh_1_1);
    dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_10_1 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_10_1, reg_dec_dyn_scale_thresh_1_1);
    dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_9_1 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_9_1, reg_dec_dyn_scale_thresh_1_1);
    dec_dyn_scale_thresh_1_1->cfg_ldpc_dynamic_c2v_scale_thresh_8_1 = RU_FIELD_GET(0, LDPC, DEC_DYN_SCALE_THRESH_1_1, CFG_LDPC_DYNAMIC_C2V_SCALE_THRESH_8_1, reg_dec_dyn_scale_thresh_1_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_load_det_1_set(bdmf_boolean cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_1, uint8_t ldpc_dec_rt_status_avg_iter_cnt_1)
{
    uint32_t reg_dec_load_det_1=0;

#ifdef VALIDATE_PARMS
    if((cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_1 >= _1BITS_MAX_VAL_) ||
       (ldpc_dec_rt_status_avg_iter_cnt_1 >= _5BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dec_load_det_1 = RU_FIELD_SET(0, LDPC, DEC_LOAD_DET_1, CFG_LDPC_DEC_CLR_RT_STATUS_AVG_ITER_CNT_1, reg_dec_load_det_1, cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_1);
    reg_dec_load_det_1 = RU_FIELD_SET(0, LDPC, DEC_LOAD_DET_1, LDPC_DEC_RT_STATUS_AVG_ITER_CNT_1, reg_dec_load_det_1, ldpc_dec_rt_status_avg_iter_cnt_1);

    RU_REG_WRITE(0, LDPC, DEC_LOAD_DET_1, reg_dec_load_det_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_load_det_1_get(bdmf_boolean *cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_1, uint8_t *ldpc_dec_rt_status_avg_iter_cnt_1)
{
    uint32_t reg_dec_load_det_1;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_1 || !ldpc_dec_rt_status_avg_iter_cnt_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_LOAD_DET_1, reg_dec_load_det_1);

    *cfg_ldpc_dec_clr_rt_status_avg_iter_cnt_1 = RU_FIELD_GET(0, LDPC, DEC_LOAD_DET_1, CFG_LDPC_DEC_CLR_RT_STATUS_AVG_ITER_CNT_1, reg_dec_load_det_1);
    *ldpc_dec_rt_status_avg_iter_cnt_1 = RU_FIELD_GET(0, LDPC, DEC_LOAD_DET_1, LDPC_DEC_RT_STATUS_AVG_ITER_CNT_1, reg_dec_load_det_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_stat_cw_cnt_1_set(uint32_t xxv_ldpc_dec_stat_cw_cnt_1)
{
    uint32_t reg_dec_stat_cw_cnt_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_stat_cw_cnt_1 = RU_FIELD_SET(0, LDPC, DEC_STAT_CW_CNT_1, XXV_LDPC_DEC_STAT_CW_CNT_1, reg_dec_stat_cw_cnt_1, xxv_ldpc_dec_stat_cw_cnt_1);

    RU_REG_WRITE(0, LDPC, DEC_STAT_CW_CNT_1, reg_dec_stat_cw_cnt_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_stat_cw_cnt_1_get(uint32_t *xxv_ldpc_dec_stat_cw_cnt_1)
{
    uint32_t reg_dec_stat_cw_cnt_1;

#ifdef VALIDATE_PARMS
    if(!xxv_ldpc_dec_stat_cw_cnt_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_STAT_CW_CNT_1, reg_dec_stat_cw_cnt_1);

    *xxv_ldpc_dec_stat_cw_cnt_1 = RU_FIELD_GET(0, LDPC, DEC_STAT_CW_CNT_1, XXV_LDPC_DEC_STAT_CW_CNT_1, reg_dec_stat_cw_cnt_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_stat_cw_fail_cnt_1_set(uint32_t xxv_ldpc_dec_stat_cw_fail_cnt_1)
{
    uint32_t reg_dec_stat_cw_fail_cnt_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_stat_cw_fail_cnt_1 = RU_FIELD_SET(0, LDPC, DEC_STAT_CW_FAIL_CNT_1, XXV_LDPC_DEC_STAT_CW_FAIL_CNT_1, reg_dec_stat_cw_fail_cnt_1, xxv_ldpc_dec_stat_cw_fail_cnt_1);

    RU_REG_WRITE(0, LDPC, DEC_STAT_CW_FAIL_CNT_1, reg_dec_stat_cw_fail_cnt_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_stat_cw_fail_cnt_1_get(uint32_t *xxv_ldpc_dec_stat_cw_fail_cnt_1)
{
    uint32_t reg_dec_stat_cw_fail_cnt_1;

#ifdef VALIDATE_PARMS
    if(!xxv_ldpc_dec_stat_cw_fail_cnt_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_STAT_CW_FAIL_CNT_1, reg_dec_stat_cw_fail_cnt_1);

    *xxv_ldpc_dec_stat_cw_fail_cnt_1 = RU_FIELD_GET(0, LDPC, DEC_STAT_CW_FAIL_CNT_1, XXV_LDPC_DEC_STAT_CW_FAIL_CNT_1, reg_dec_stat_cw_fail_cnt_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_stat_biterr_01_cnt_1_set(uint32_t xxv_ldpc_dec_stat_biterr_01_cnt_1)
{
    uint32_t reg_dec_stat_biterr_01_cnt_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_stat_biterr_01_cnt_1 = RU_FIELD_SET(0, LDPC, DEC_STAT_BITERR_01_CNT_1, XXV_LDPC_DEC_STAT_BITERR_01_CNT_1, reg_dec_stat_biterr_01_cnt_1, xxv_ldpc_dec_stat_biterr_01_cnt_1);

    RU_REG_WRITE(0, LDPC, DEC_STAT_BITERR_01_CNT_1, reg_dec_stat_biterr_01_cnt_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_stat_biterr_01_cnt_1_get(uint32_t *xxv_ldpc_dec_stat_biterr_01_cnt_1)
{
    uint32_t reg_dec_stat_biterr_01_cnt_1;

#ifdef VALIDATE_PARMS
    if(!xxv_ldpc_dec_stat_biterr_01_cnt_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_STAT_BITERR_01_CNT_1, reg_dec_stat_biterr_01_cnt_1);

    *xxv_ldpc_dec_stat_biterr_01_cnt_1 = RU_FIELD_GET(0, LDPC, DEC_STAT_BITERR_01_CNT_1, XXV_LDPC_DEC_STAT_BITERR_01_CNT_1, reg_dec_stat_biterr_01_cnt_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_stat_biterr_10_cnt_1_set(uint32_t xxv_ldpc_dec_stat_biterr_10_cnt_1)
{
    uint32_t reg_dec_stat_biterr_10_cnt_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_stat_biterr_10_cnt_1 = RU_FIELD_SET(0, LDPC, DEC_STAT_BITERR_10_CNT_1, XXV_LDPC_DEC_STAT_BITERR_10_CNT_1, reg_dec_stat_biterr_10_cnt_1, xxv_ldpc_dec_stat_biterr_10_cnt_1);

    RU_REG_WRITE(0, LDPC, DEC_STAT_BITERR_10_CNT_1, reg_dec_stat_biterr_10_cnt_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_stat_biterr_10_cnt_1_get(uint32_t *xxv_ldpc_dec_stat_biterr_10_cnt_1)
{
    uint32_t reg_dec_stat_biterr_10_cnt_1;

#ifdef VALIDATE_PARMS
    if(!xxv_ldpc_dec_stat_biterr_10_cnt_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_STAT_BITERR_10_CNT_1, reg_dec_stat_biterr_10_cnt_1);

    *xxv_ldpc_dec_stat_biterr_10_cnt_1 = RU_FIELD_GET(0, LDPC, DEC_STAT_BITERR_10_CNT_1, XXV_LDPC_DEC_STAT_BITERR_10_CNT_1, reg_dec_stat_biterr_10_cnt_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_0_set(uint32_t cfg_ldpc_dec_per_onu_profile_map_0)
{
    uint32_t reg_dec_per_onu_iter_profile_map_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_per_onu_iter_profile_map_0 = RU_FIELD_SET(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_0, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_0, reg_dec_per_onu_iter_profile_map_0, cfg_ldpc_dec_per_onu_profile_map_0);

    RU_REG_WRITE(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_0, reg_dec_per_onu_iter_profile_map_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_0_get(uint32_t *cfg_ldpc_dec_per_onu_profile_map_0)
{
    uint32_t reg_dec_per_onu_iter_profile_map_0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_dec_per_onu_profile_map_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_0, reg_dec_per_onu_iter_profile_map_0);

    *cfg_ldpc_dec_per_onu_profile_map_0 = RU_FIELD_GET(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_0, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_0, reg_dec_per_onu_iter_profile_map_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_1_set(uint32_t cfg_ldpc_dec_per_onu_profile_map_1)
{
    uint32_t reg_dec_per_onu_iter_profile_map_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_per_onu_iter_profile_map_1 = RU_FIELD_SET(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_1, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_1, reg_dec_per_onu_iter_profile_map_1, cfg_ldpc_dec_per_onu_profile_map_1);

    RU_REG_WRITE(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_1, reg_dec_per_onu_iter_profile_map_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_1_get(uint32_t *cfg_ldpc_dec_per_onu_profile_map_1)
{
    uint32_t reg_dec_per_onu_iter_profile_map_1;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_dec_per_onu_profile_map_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_1, reg_dec_per_onu_iter_profile_map_1);

    *cfg_ldpc_dec_per_onu_profile_map_1 = RU_FIELD_GET(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_1, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_1, reg_dec_per_onu_iter_profile_map_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_2_set(uint32_t cfg_ldpc_dec_per_onu_profile_map_2)
{
    uint32_t reg_dec_per_onu_iter_profile_map_2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_per_onu_iter_profile_map_2 = RU_FIELD_SET(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_2, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_2, reg_dec_per_onu_iter_profile_map_2, cfg_ldpc_dec_per_onu_profile_map_2);

    RU_REG_WRITE(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_2, reg_dec_per_onu_iter_profile_map_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_2_get(uint32_t *cfg_ldpc_dec_per_onu_profile_map_2)
{
    uint32_t reg_dec_per_onu_iter_profile_map_2;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_dec_per_onu_profile_map_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_2, reg_dec_per_onu_iter_profile_map_2);

    *cfg_ldpc_dec_per_onu_profile_map_2 = RU_FIELD_GET(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_2, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_2, reg_dec_per_onu_iter_profile_map_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_3_set(uint32_t cfg_ldpc_dec_per_onu_profile_map_3)
{
    uint32_t reg_dec_per_onu_iter_profile_map_3=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_per_onu_iter_profile_map_3 = RU_FIELD_SET(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_3, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_3, reg_dec_per_onu_iter_profile_map_3, cfg_ldpc_dec_per_onu_profile_map_3);

    RU_REG_WRITE(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_3, reg_dec_per_onu_iter_profile_map_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_3_get(uint32_t *cfg_ldpc_dec_per_onu_profile_map_3)
{
    uint32_t reg_dec_per_onu_iter_profile_map_3;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_dec_per_onu_profile_map_3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_3, reg_dec_per_onu_iter_profile_map_3);

    *cfg_ldpc_dec_per_onu_profile_map_3 = RU_FIELD_GET(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_3, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_3, reg_dec_per_onu_iter_profile_map_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_4_set(uint32_t cfg_ldpc_dec_per_onu_profile_map_4)
{
    uint32_t reg_dec_per_onu_iter_profile_map_4=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_per_onu_iter_profile_map_4 = RU_FIELD_SET(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_4, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_4, reg_dec_per_onu_iter_profile_map_4, cfg_ldpc_dec_per_onu_profile_map_4);

    RU_REG_WRITE(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_4, reg_dec_per_onu_iter_profile_map_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_4_get(uint32_t *cfg_ldpc_dec_per_onu_profile_map_4)
{
    uint32_t reg_dec_per_onu_iter_profile_map_4;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_dec_per_onu_profile_map_4)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_4, reg_dec_per_onu_iter_profile_map_4);

    *cfg_ldpc_dec_per_onu_profile_map_4 = RU_FIELD_GET(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_4, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_4, reg_dec_per_onu_iter_profile_map_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_5_set(uint32_t cfg_ldpc_dec_per_onu_profile_map_5)
{
    uint32_t reg_dec_per_onu_iter_profile_map_5=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_per_onu_iter_profile_map_5 = RU_FIELD_SET(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_5, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_5, reg_dec_per_onu_iter_profile_map_5, cfg_ldpc_dec_per_onu_profile_map_5);

    RU_REG_WRITE(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_5, reg_dec_per_onu_iter_profile_map_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_5_get(uint32_t *cfg_ldpc_dec_per_onu_profile_map_5)
{
    uint32_t reg_dec_per_onu_iter_profile_map_5;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_dec_per_onu_profile_map_5)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_5, reg_dec_per_onu_iter_profile_map_5);

    *cfg_ldpc_dec_per_onu_profile_map_5 = RU_FIELD_GET(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_5, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_5, reg_dec_per_onu_iter_profile_map_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_6_set(uint32_t cfg_ldpc_dec_per_onu_profile_map_6)
{
    uint32_t reg_dec_per_onu_iter_profile_map_6=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_per_onu_iter_profile_map_6 = RU_FIELD_SET(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_6, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_6, reg_dec_per_onu_iter_profile_map_6, cfg_ldpc_dec_per_onu_profile_map_6);

    RU_REG_WRITE(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_6, reg_dec_per_onu_iter_profile_map_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_6_get(uint32_t *cfg_ldpc_dec_per_onu_profile_map_6)
{
    uint32_t reg_dec_per_onu_iter_profile_map_6;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_dec_per_onu_profile_map_6)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_6, reg_dec_per_onu_iter_profile_map_6);

    *cfg_ldpc_dec_per_onu_profile_map_6 = RU_FIELD_GET(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_6, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_6, reg_dec_per_onu_iter_profile_map_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_7_set(uint32_t cfg_ldpc_dec_per_onu_profile_map_7)
{
    uint32_t reg_dec_per_onu_iter_profile_map_7=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_per_onu_iter_profile_map_7 = RU_FIELD_SET(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_7, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_7, reg_dec_per_onu_iter_profile_map_7, cfg_ldpc_dec_per_onu_profile_map_7);

    RU_REG_WRITE(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_7, reg_dec_per_onu_iter_profile_map_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_per_onu_iter_profile_map_7_get(uint32_t *cfg_ldpc_dec_per_onu_profile_map_7)
{
    uint32_t reg_dec_per_onu_iter_profile_map_7;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_dec_per_onu_profile_map_7)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_7, reg_dec_per_onu_iter_profile_map_7);

    *cfg_ldpc_dec_per_onu_profile_map_7 = RU_FIELD_GET(0, LDPC, DEC_PER_ONU_ITER_PROFILE_MAP_7, CFG_LDPC_DEC_PER_ONU_PROFILE_MAP_7, reg_dec_per_onu_iter_profile_map_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dp_command_set(const ldpc_dp_command *dp_command)
{
    uint32_t reg_dp_command=0;

#ifdef VALIDATE_PARMS
    if(!dp_command)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((dp_command->dp_busy >= _1BITS_MAX_VAL_) ||
       (dp_command->dp_error >= _1BITS_MAX_VAL_) ||
       (dp_command->dp_ramsel >= _6BITS_MAX_VAL_) ||
       (dp_command->dp_command >= _3BITS_MAX_VAL_) ||
       (dp_command->dp_address >= _13BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dp_command = RU_FIELD_SET(0, LDPC, DP_COMMAND, DP_BUSY, reg_dp_command, dp_command->dp_busy);
    reg_dp_command = RU_FIELD_SET(0, LDPC, DP_COMMAND, DP_ERROR, reg_dp_command, dp_command->dp_error);
    reg_dp_command = RU_FIELD_SET(0, LDPC, DP_COMMAND, DP_RAMSEL, reg_dp_command, dp_command->dp_ramsel);
    reg_dp_command = RU_FIELD_SET(0, LDPC, DP_COMMAND, DP_COMMAND, reg_dp_command, dp_command->dp_command);
    reg_dp_command = RU_FIELD_SET(0, LDPC, DP_COMMAND, DP_ADDRESS, reg_dp_command, dp_command->dp_address);

    RU_REG_WRITE(0, LDPC, DP_COMMAND, reg_dp_command);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dp_command_get(ldpc_dp_command *dp_command)
{
    uint32_t reg_dp_command;

#ifdef VALIDATE_PARMS
    if(!dp_command)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DP_COMMAND, reg_dp_command);

    dp_command->dp_busy = RU_FIELD_GET(0, LDPC, DP_COMMAND, DP_BUSY, reg_dp_command);
    dp_command->dp_error = RU_FIELD_GET(0, LDPC, DP_COMMAND, DP_ERROR, reg_dp_command);
    dp_command->dp_ramsel = RU_FIELD_GET(0, LDPC, DP_COMMAND, DP_RAMSEL, reg_dp_command);
    dp_command->dp_command = RU_FIELD_GET(0, LDPC, DP_COMMAND, DP_COMMAND, reg_dp_command);
    dp_command->dp_address = RU_FIELD_GET(0, LDPC, DP_COMMAND, DP_ADDRESS, reg_dp_command);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dp_data0_set(uint32_t dp_data0)
{
    uint32_t reg_dp_data0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dp_data0 = RU_FIELD_SET(0, LDPC, DP_DATA0, DP_DATA0, reg_dp_data0, dp_data0);

    RU_REG_WRITE(0, LDPC, DP_DATA0, reg_dp_data0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dp_data0_get(uint32_t *dp_data0)
{
    uint32_t reg_dp_data0;

#ifdef VALIDATE_PARMS
    if(!dp_data0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DP_DATA0, reg_dp_data0);

    *dp_data0 = RU_FIELD_GET(0, LDPC, DP_DATA0, DP_DATA0, reg_dp_data0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dp_data1_set(uint32_t dp_data1)
{
    uint32_t reg_dp_data1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dp_data1 = RU_FIELD_SET(0, LDPC, DP_DATA1, DP_DATA1, reg_dp_data1, dp_data1);

    RU_REG_WRITE(0, LDPC, DP_DATA1, reg_dp_data1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dp_data1_get(uint32_t *dp_data1)
{
    uint32_t reg_dp_data1;

#ifdef VALIDATE_PARMS
    if(!dp_data1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DP_DATA1, reg_dp_data1);

    *dp_data1 = RU_FIELD_GET(0, LDPC, DP_DATA1, DP_DATA1, reg_dp_data1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dp_data2_set(uint32_t dp_data2)
{
    uint32_t reg_dp_data2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dp_data2 = RU_FIELD_SET(0, LDPC, DP_DATA2, DP_DATA2, reg_dp_data2, dp_data2);

    RU_REG_WRITE(0, LDPC, DP_DATA2, reg_dp_data2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dp_data2_get(uint32_t *dp_data2)
{
    uint32_t reg_dp_data2;

#ifdef VALIDATE_PARMS
    if(!dp_data2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DP_DATA2, reg_dp_data2);

    *dp_data2 = RU_FIELD_GET(0, LDPC, DP_DATA2, DP_DATA2, reg_dp_data2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dp_data3_set(uint32_t dp_data3)
{
    uint32_t reg_dp_data3=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dp_data3 = RU_FIELD_SET(0, LDPC, DP_DATA3, DP_DATA3, reg_dp_data3, dp_data3);

    RU_REG_WRITE(0, LDPC, DP_DATA3, reg_dp_data3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dp_data3_get(uint32_t *dp_data3)
{
    uint32_t reg_dp_data3;

#ifdef VALIDATE_PARMS
    if(!dp_data3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DP_DATA3, reg_dp_data3);

    *dp_data3 = RU_FIELD_GET(0, LDPC, DP_DATA3, DP_DATA3, reg_dp_data3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dp_data4_set(uint32_t dp_data4)
{
    uint32_t reg_dp_data4=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dp_data4 = RU_FIELD_SET(0, LDPC, DP_DATA4, DP_DATA4, reg_dp_data4, dp_data4);

    RU_REG_WRITE(0, LDPC, DP_DATA4, reg_dp_data4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dp_data4_get(uint32_t *dp_data4)
{
    uint32_t reg_dp_data4;

#ifdef VALIDATE_PARMS
    if(!dp_data4)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DP_DATA4, reg_dp_data4);

    *dp_data4 = RU_FIELD_GET(0, LDPC, DP_DATA4, DP_DATA4, reg_dp_data4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dp_data5_set(uint32_t dp_data5)
{
    uint32_t reg_dp_data5=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dp_data5 = RU_FIELD_SET(0, LDPC, DP_DATA5, DP_DATA5, reg_dp_data5, dp_data5);

    RU_REG_WRITE(0, LDPC, DP_DATA5, reg_dp_data5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dp_data5_get(uint32_t *dp_data5)
{
    uint32_t reg_dp_data5;

#ifdef VALIDATE_PARMS
    if(!dp_data5)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DP_DATA5, reg_dp_data5);

    *dp_data5 = RU_FIELD_GET(0, LDPC, DP_DATA5, DP_DATA5, reg_dp_data5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dp_data6_set(uint32_t dp_data6)
{
    uint32_t reg_dp_data6=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dp_data6 = RU_FIELD_SET(0, LDPC, DP_DATA6, DP_DATA6, reg_dp_data6, dp_data6);

    RU_REG_WRITE(0, LDPC, DP_DATA6, reg_dp_data6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dp_data6_get(uint32_t *dp_data6)
{
    uint32_t reg_dp_data6;

#ifdef VALIDATE_PARMS
    if(!dp_data6)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DP_DATA6, reg_dp_data6);

    *dp_data6 = RU_FIELD_GET(0, LDPC, DP_DATA6, DP_DATA6, reg_dp_data6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dp_data7_set(uint32_t dp_data7)
{
    uint32_t reg_dp_data7=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dp_data7 = RU_FIELD_SET(0, LDPC, DP_DATA7, DP_DATA7, reg_dp_data7, dp_data7);

    RU_REG_WRITE(0, LDPC, DP_DATA7, reg_dp_data7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dp_data7_get(uint32_t *dp_data7)
{
    uint32_t reg_dp_data7;

#ifdef VALIDATE_PARMS
    if(!dp_data7)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DP_DATA7, reg_dp_data7);

    *dp_data7 = RU_FIELD_GET(0, LDPC, DP_DATA7, DP_DATA7, reg_dp_data7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_config_0_set(const ldpc_dec_self_test_config_0 *dec_self_test_config_0)
{
    uint32_t reg_dec_self_test_config_0=0;

#ifdef VALIDATE_PARMS
    if(!dec_self_test_config_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((dec_self_test_config_0->cfg_ldpc_dec_prbs_lock_cnt_tol_0 >= _3BITS_MAX_VAL_) ||
       (dec_self_test_config_0->cfg_ldpc_selftest_prbs_seed_ld_0 >= _1BITS_MAX_VAL_) ||
       (dec_self_test_config_0->cfg_ldpc_selftest_prbs_sel_0 >= _1BITS_MAX_VAL_) ||
       (dec_self_test_config_0->cfg_ldpc_aeth_prbs_mode_en_0 >= _1BITS_MAX_VAL_) ||
       (dec_self_test_config_0->cfg_ldpc_selftest_en_0 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dec_self_test_config_0 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_CONFIG_0, CFG_LDPC_AETH_PRBS_MODE_HEADER_SYNC_TOL_0, reg_dec_self_test_config_0, dec_self_test_config_0->cfg_ldpc_aeth_prbs_mode_header_sync_tol_0);
    reg_dec_self_test_config_0 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_CONFIG_0, CFG_LDPC_AETH_PRBS_BD_HAM_DIST_0, reg_dec_self_test_config_0, dec_self_test_config_0->cfg_ldpc_aeth_prbs_bd_ham_dist_0);
    reg_dec_self_test_config_0 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_CONFIG_0, CFG_LDPC_DEC_PRBS_LOCK_CNT_TOL_0, reg_dec_self_test_config_0, dec_self_test_config_0->cfg_ldpc_dec_prbs_lock_cnt_tol_0);
    reg_dec_self_test_config_0 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_CONFIG_0, CFG_LDPC_SELFTEST_PRBS_SEED_LD_0, reg_dec_self_test_config_0, dec_self_test_config_0->cfg_ldpc_selftest_prbs_seed_ld_0);
    reg_dec_self_test_config_0 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_CONFIG_0, CFG_LDPC_SELFTEST_PRBS_SEL_0, reg_dec_self_test_config_0, dec_self_test_config_0->cfg_ldpc_selftest_prbs_sel_0);
    reg_dec_self_test_config_0 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_CONFIG_0, CFG_LDPC_AETH_PRBS_MODE_EN_0, reg_dec_self_test_config_0, dec_self_test_config_0->cfg_ldpc_aeth_prbs_mode_en_0);
    reg_dec_self_test_config_0 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_CONFIG_0, CFG_LDPC_SELFTEST_EN_0, reg_dec_self_test_config_0, dec_self_test_config_0->cfg_ldpc_selftest_en_0);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_CONFIG_0, reg_dec_self_test_config_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_config_0_get(ldpc_dec_self_test_config_0 *dec_self_test_config_0)
{
    uint32_t reg_dec_self_test_config_0;

#ifdef VALIDATE_PARMS
    if(!dec_self_test_config_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_CONFIG_0, reg_dec_self_test_config_0);

    dec_self_test_config_0->cfg_ldpc_aeth_prbs_mode_header_sync_tol_0 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_CONFIG_0, CFG_LDPC_AETH_PRBS_MODE_HEADER_SYNC_TOL_0, reg_dec_self_test_config_0);
    dec_self_test_config_0->cfg_ldpc_aeth_prbs_bd_ham_dist_0 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_CONFIG_0, CFG_LDPC_AETH_PRBS_BD_HAM_DIST_0, reg_dec_self_test_config_0);
    dec_self_test_config_0->cfg_ldpc_dec_prbs_lock_cnt_tol_0 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_CONFIG_0, CFG_LDPC_DEC_PRBS_LOCK_CNT_TOL_0, reg_dec_self_test_config_0);
    dec_self_test_config_0->cfg_ldpc_selftest_prbs_seed_ld_0 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_CONFIG_0, CFG_LDPC_SELFTEST_PRBS_SEED_LD_0, reg_dec_self_test_config_0);
    dec_self_test_config_0->cfg_ldpc_selftest_prbs_sel_0 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_CONFIG_0, CFG_LDPC_SELFTEST_PRBS_SEL_0, reg_dec_self_test_config_0);
    dec_self_test_config_0->cfg_ldpc_aeth_prbs_mode_en_0 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_CONFIG_0, CFG_LDPC_AETH_PRBS_MODE_EN_0, reg_dec_self_test_config_0);
    dec_self_test_config_0->cfg_ldpc_selftest_en_0 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_CONFIG_0, CFG_LDPC_SELFTEST_EN_0, reg_dec_self_test_config_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_0_set(uint32_t cfg_ldpc_selftest_prbs_seed_0_0)
{
    uint32_t reg_dec_self_test_prbs_seed_0_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_prbs_seed_0_0 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_0, CFG_LDPC_SELFTEST_PRBS_SEED_0_0, reg_dec_self_test_prbs_seed_0_0, cfg_ldpc_selftest_prbs_seed_0_0);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_0, reg_dec_self_test_prbs_seed_0_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_0_get(uint32_t *cfg_ldpc_selftest_prbs_seed_0_0)
{
    uint32_t reg_dec_self_test_prbs_seed_0_0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_0_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_0, reg_dec_self_test_prbs_seed_0_0);

    *cfg_ldpc_selftest_prbs_seed_0_0 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_0, CFG_LDPC_SELFTEST_PRBS_SEED_0_0, reg_dec_self_test_prbs_seed_0_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_1_set(uint32_t cfg_ldpc_selftest_prbs_seed_0_1)
{
    uint32_t reg_dec_self_test_prbs_seed_0_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_prbs_seed_0_1 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_1, CFG_LDPC_SELFTEST_PRBS_SEED_0_1, reg_dec_self_test_prbs_seed_0_1, cfg_ldpc_selftest_prbs_seed_0_1);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_1, reg_dec_self_test_prbs_seed_0_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_1_get(uint32_t *cfg_ldpc_selftest_prbs_seed_0_1)
{
    uint32_t reg_dec_self_test_prbs_seed_0_1;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_0_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_1, reg_dec_self_test_prbs_seed_0_1);

    *cfg_ldpc_selftest_prbs_seed_0_1 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_1, CFG_LDPC_SELFTEST_PRBS_SEED_0_1, reg_dec_self_test_prbs_seed_0_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_2_set(uint32_t cfg_ldpc_selftest_prbs_seed_0_2)
{
    uint32_t reg_dec_self_test_prbs_seed_0_2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_prbs_seed_0_2 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_2, CFG_LDPC_SELFTEST_PRBS_SEED_0_2, reg_dec_self_test_prbs_seed_0_2, cfg_ldpc_selftest_prbs_seed_0_2);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_2, reg_dec_self_test_prbs_seed_0_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_2_get(uint32_t *cfg_ldpc_selftest_prbs_seed_0_2)
{
    uint32_t reg_dec_self_test_prbs_seed_0_2;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_0_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_2, reg_dec_self_test_prbs_seed_0_2);

    *cfg_ldpc_selftest_prbs_seed_0_2 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_2, CFG_LDPC_SELFTEST_PRBS_SEED_0_2, reg_dec_self_test_prbs_seed_0_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_3_set(uint32_t cfg_ldpc_selftest_prbs_seed_0_3)
{
    uint32_t reg_dec_self_test_prbs_seed_0_3=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_prbs_seed_0_3 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_3, CFG_LDPC_SELFTEST_PRBS_SEED_0_3, reg_dec_self_test_prbs_seed_0_3, cfg_ldpc_selftest_prbs_seed_0_3);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_3, reg_dec_self_test_prbs_seed_0_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_3_get(uint32_t *cfg_ldpc_selftest_prbs_seed_0_3)
{
    uint32_t reg_dec_self_test_prbs_seed_0_3;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_0_3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_3, reg_dec_self_test_prbs_seed_0_3);

    *cfg_ldpc_selftest_prbs_seed_0_3 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_3, CFG_LDPC_SELFTEST_PRBS_SEED_0_3, reg_dec_self_test_prbs_seed_0_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_4_set(uint32_t cfg_ldpc_selftest_prbs_seed_0_4)
{
    uint32_t reg_dec_self_test_prbs_seed_0_4=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_prbs_seed_0_4 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_4, CFG_LDPC_SELFTEST_PRBS_SEED_0_4, reg_dec_self_test_prbs_seed_0_4, cfg_ldpc_selftest_prbs_seed_0_4);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_4, reg_dec_self_test_prbs_seed_0_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_4_get(uint32_t *cfg_ldpc_selftest_prbs_seed_0_4)
{
    uint32_t reg_dec_self_test_prbs_seed_0_4;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_0_4)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_4, reg_dec_self_test_prbs_seed_0_4);

    *cfg_ldpc_selftest_prbs_seed_0_4 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_4, CFG_LDPC_SELFTEST_PRBS_SEED_0_4, reg_dec_self_test_prbs_seed_0_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_5_set(uint32_t cfg_ldpc_selftest_prbs_seed_0_5)
{
    uint32_t reg_dec_self_test_prbs_seed_0_5=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_prbs_seed_0_5 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_5, CFG_LDPC_SELFTEST_PRBS_SEED_0_5, reg_dec_self_test_prbs_seed_0_5, cfg_ldpc_selftest_prbs_seed_0_5);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_5, reg_dec_self_test_prbs_seed_0_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_5_get(uint32_t *cfg_ldpc_selftest_prbs_seed_0_5)
{
    uint32_t reg_dec_self_test_prbs_seed_0_5;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_0_5)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_5, reg_dec_self_test_prbs_seed_0_5);

    *cfg_ldpc_selftest_prbs_seed_0_5 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_5, CFG_LDPC_SELFTEST_PRBS_SEED_0_5, reg_dec_self_test_prbs_seed_0_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_6_set(uint32_t cfg_ldpc_selftest_prbs_seed_0_6)
{
    uint32_t reg_dec_self_test_prbs_seed_0_6=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_prbs_seed_0_6 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_6, CFG_LDPC_SELFTEST_PRBS_SEED_0_6, reg_dec_self_test_prbs_seed_0_6, cfg_ldpc_selftest_prbs_seed_0_6);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_6, reg_dec_self_test_prbs_seed_0_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_6_get(uint32_t *cfg_ldpc_selftest_prbs_seed_0_6)
{
    uint32_t reg_dec_self_test_prbs_seed_0_6;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_0_6)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_6, reg_dec_self_test_prbs_seed_0_6);

    *cfg_ldpc_selftest_prbs_seed_0_6 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_6, CFG_LDPC_SELFTEST_PRBS_SEED_0_6, reg_dec_self_test_prbs_seed_0_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_7_set(uint32_t cfg_ldpc_selftest_prbs_seed_0_7)
{
    uint32_t reg_dec_self_test_prbs_seed_0_7=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_prbs_seed_0_7 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_7, CFG_LDPC_SELFTEST_PRBS_SEED_0_7, reg_dec_self_test_prbs_seed_0_7, cfg_ldpc_selftest_prbs_seed_0_7);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_7, reg_dec_self_test_prbs_seed_0_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_0_7_get(uint32_t *cfg_ldpc_selftest_prbs_seed_0_7)
{
    uint32_t reg_dec_self_test_prbs_seed_0_7;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_0_7)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_7, reg_dec_self_test_prbs_seed_0_7);

    *cfg_ldpc_selftest_prbs_seed_0_7 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_0_7, CFG_LDPC_SELFTEST_PRBS_SEED_0_7, reg_dec_self_test_prbs_seed_0_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_rate_0_set(uint32_t cfg_ldpc_selftest_enc_error_rate_0)
{
    uint32_t reg_dec_self_test_error_rate_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_error_rate_0 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_ERROR_RATE_0, CFG_LDPC_SELFTEST_ENC_ERROR_RATE_0, reg_dec_self_test_error_rate_0, cfg_ldpc_selftest_enc_error_rate_0);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_ERROR_RATE_0, reg_dec_self_test_error_rate_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_rate_0_get(uint32_t *cfg_ldpc_selftest_enc_error_rate_0)
{
    uint32_t reg_dec_self_test_error_rate_0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_rate_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_ERROR_RATE_0, reg_dec_self_test_error_rate_0);

    *cfg_ldpc_selftest_enc_error_rate_0 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_ERROR_RATE_0, CFG_LDPC_SELFTEST_ENC_ERROR_RATE_0, reg_dec_self_test_error_rate_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_0_set(uint32_t cfg_ldpc_selftest_enc_error_mask_0_0)
{
    uint32_t reg_dec_self_test_error_mask_0_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_error_mask_0_0 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_0, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_0, reg_dec_self_test_error_mask_0_0, cfg_ldpc_selftest_enc_error_mask_0_0);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_0, reg_dec_self_test_error_mask_0_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_0_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_0_0)
{
    uint32_t reg_dec_self_test_error_mask_0_0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_0_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_0, reg_dec_self_test_error_mask_0_0);

    *cfg_ldpc_selftest_enc_error_mask_0_0 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_0, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_0, reg_dec_self_test_error_mask_0_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_1_set(uint32_t cfg_ldpc_selftest_enc_error_mask_0_1)
{
    uint32_t reg_dec_self_test_error_mask_0_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_error_mask_0_1 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_1, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_1, reg_dec_self_test_error_mask_0_1, cfg_ldpc_selftest_enc_error_mask_0_1);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_1, reg_dec_self_test_error_mask_0_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_1_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_0_1)
{
    uint32_t reg_dec_self_test_error_mask_0_1;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_0_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_1, reg_dec_self_test_error_mask_0_1);

    *cfg_ldpc_selftest_enc_error_mask_0_1 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_1, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_1, reg_dec_self_test_error_mask_0_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_2_set(uint32_t cfg_ldpc_selftest_enc_error_mask_0_2)
{
    uint32_t reg_dec_self_test_error_mask_0_2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_error_mask_0_2 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_2, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_2, reg_dec_self_test_error_mask_0_2, cfg_ldpc_selftest_enc_error_mask_0_2);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_2, reg_dec_self_test_error_mask_0_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_2_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_0_2)
{
    uint32_t reg_dec_self_test_error_mask_0_2;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_0_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_2, reg_dec_self_test_error_mask_0_2);

    *cfg_ldpc_selftest_enc_error_mask_0_2 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_2, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_2, reg_dec_self_test_error_mask_0_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_3_set(uint32_t cfg_ldpc_selftest_enc_error_mask_0_3)
{
    uint32_t reg_dec_self_test_error_mask_0_3=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_error_mask_0_3 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_3, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_3, reg_dec_self_test_error_mask_0_3, cfg_ldpc_selftest_enc_error_mask_0_3);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_3, reg_dec_self_test_error_mask_0_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_3_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_0_3)
{
    uint32_t reg_dec_self_test_error_mask_0_3;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_0_3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_3, reg_dec_self_test_error_mask_0_3);

    *cfg_ldpc_selftest_enc_error_mask_0_3 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_3, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_3, reg_dec_self_test_error_mask_0_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_4_set(uint32_t cfg_ldpc_selftest_enc_error_mask_0_4)
{
    uint32_t reg_dec_self_test_error_mask_0_4=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_error_mask_0_4 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_4, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_4, reg_dec_self_test_error_mask_0_4, cfg_ldpc_selftest_enc_error_mask_0_4);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_4, reg_dec_self_test_error_mask_0_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_4_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_0_4)
{
    uint32_t reg_dec_self_test_error_mask_0_4;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_0_4)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_4, reg_dec_self_test_error_mask_0_4);

    *cfg_ldpc_selftest_enc_error_mask_0_4 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_4, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_4, reg_dec_self_test_error_mask_0_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_5_set(uint32_t cfg_ldpc_selftest_enc_error_mask_0_5)
{
    uint32_t reg_dec_self_test_error_mask_0_5=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_error_mask_0_5 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_5, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_5, reg_dec_self_test_error_mask_0_5, cfg_ldpc_selftest_enc_error_mask_0_5);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_5, reg_dec_self_test_error_mask_0_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_5_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_0_5)
{
    uint32_t reg_dec_self_test_error_mask_0_5;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_0_5)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_5, reg_dec_self_test_error_mask_0_5);

    *cfg_ldpc_selftest_enc_error_mask_0_5 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_5, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_5, reg_dec_self_test_error_mask_0_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_6_set(uint32_t cfg_ldpc_selftest_enc_error_mask_0_6)
{
    uint32_t reg_dec_self_test_error_mask_0_6=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_error_mask_0_6 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_6, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_6, reg_dec_self_test_error_mask_0_6, cfg_ldpc_selftest_enc_error_mask_0_6);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_6, reg_dec_self_test_error_mask_0_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_6_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_0_6)
{
    uint32_t reg_dec_self_test_error_mask_0_6;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_0_6)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_6, reg_dec_self_test_error_mask_0_6);

    *cfg_ldpc_selftest_enc_error_mask_0_6 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_6, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_6, reg_dec_self_test_error_mask_0_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_7_set(uint32_t cfg_ldpc_selftest_enc_error_mask_0_7)
{
    uint32_t reg_dec_self_test_error_mask_0_7=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_error_mask_0_7 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_7, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_7, reg_dec_self_test_error_mask_0_7, cfg_ldpc_selftest_enc_error_mask_0_7);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_7, reg_dec_self_test_error_mask_0_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_0_7_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_0_7)
{
    uint32_t reg_dec_self_test_error_mask_0_7;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_0_7)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_7, reg_dec_self_test_error_mask_0_7);

    *cfg_ldpc_selftest_enc_error_mask_0_7 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_0_7, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_0_7, reg_dec_self_test_error_mask_0_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_chk_status_0_get(bdmf_boolean *ldpc_dec_prbs_chk_lock_0)
{
    uint32_t reg_dec_self_test_prbs_chk_status_0;

#ifdef VALIDATE_PARMS
    if(!ldpc_dec_prbs_chk_lock_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_PRBS_CHK_STATUS_0, reg_dec_self_test_prbs_chk_status_0);

    *ldpc_dec_prbs_chk_lock_0 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_PRBS_CHK_STATUS_0, LDPC_DEC_PRBS_CHK_LOCK_0, reg_dec_self_test_prbs_chk_status_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_chk_prbs_errors_0_set(uint32_t ldpc_dec_prbs_chk_error_cnt_0)
{
    uint32_t reg_dec_self_test_prbs_chk_prbs_errors_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_prbs_chk_prbs_errors_0 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_0, LDPC_DEC_PRBS_CHK_ERROR_CNT_0, reg_dec_self_test_prbs_chk_prbs_errors_0, ldpc_dec_prbs_chk_error_cnt_0);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_0, reg_dec_self_test_prbs_chk_prbs_errors_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_chk_prbs_errors_0_get(uint32_t *ldpc_dec_prbs_chk_error_cnt_0)
{
    uint32_t reg_dec_self_test_prbs_chk_prbs_errors_0;

#ifdef VALIDATE_PARMS
    if(!ldpc_dec_prbs_chk_error_cnt_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_0, reg_dec_self_test_prbs_chk_prbs_errors_0);

    *ldpc_dec_prbs_chk_error_cnt_0 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_0, LDPC_DEC_PRBS_CHK_ERROR_CNT_0, reg_dec_self_test_prbs_chk_prbs_errors_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_config_1_set(const ldpc_dec_self_test_config_1 *dec_self_test_config_1)
{
    uint32_t reg_dec_self_test_config_1=0;

#ifdef VALIDATE_PARMS
    if(!dec_self_test_config_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((dec_self_test_config_1->cfg_ldpc_dec_prbs_lock_cnt_tol_1 >= _3BITS_MAX_VAL_) ||
       (dec_self_test_config_1->cfg_ldpc_selftest_prbs_seed_ld_1 >= _1BITS_MAX_VAL_) ||
       (dec_self_test_config_1->cfg_ldpc_selftest_prbs_sel_1 >= _1BITS_MAX_VAL_) ||
       (dec_self_test_config_1->cfg_ldpc_aeth_prbs_mode_en_1 >= _1BITS_MAX_VAL_) ||
       (dec_self_test_config_1->cfg_ldpc_selftest_en_1 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dec_self_test_config_1 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_CONFIG_1, CFG_LDPC_AETH_PRBS_MODE_HEADER_SYNC_TOL_1, reg_dec_self_test_config_1, dec_self_test_config_1->cfg_ldpc_aeth_prbs_mode_header_sync_tol_1);
    reg_dec_self_test_config_1 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_CONFIG_1, CFG_LDPC_AETH_PRBS_BD_HAM_DIST_1, reg_dec_self_test_config_1, dec_self_test_config_1->cfg_ldpc_aeth_prbs_bd_ham_dist_1);
    reg_dec_self_test_config_1 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_CONFIG_1, CFG_LDPC_DEC_PRBS_LOCK_CNT_TOL_1, reg_dec_self_test_config_1, dec_self_test_config_1->cfg_ldpc_dec_prbs_lock_cnt_tol_1);
    reg_dec_self_test_config_1 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_CONFIG_1, CFG_LDPC_SELFTEST_PRBS_SEED_LD_1, reg_dec_self_test_config_1, dec_self_test_config_1->cfg_ldpc_selftest_prbs_seed_ld_1);
    reg_dec_self_test_config_1 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_CONFIG_1, CFG_LDPC_SELFTEST_PRBS_SEL_1, reg_dec_self_test_config_1, dec_self_test_config_1->cfg_ldpc_selftest_prbs_sel_1);
    reg_dec_self_test_config_1 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_CONFIG_1, CFG_LDPC_AETH_PRBS_MODE_EN_1, reg_dec_self_test_config_1, dec_self_test_config_1->cfg_ldpc_aeth_prbs_mode_en_1);
    reg_dec_self_test_config_1 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_CONFIG_1, CFG_LDPC_SELFTEST_EN_1, reg_dec_self_test_config_1, dec_self_test_config_1->cfg_ldpc_selftest_en_1);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_CONFIG_1, reg_dec_self_test_config_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_config_1_get(ldpc_dec_self_test_config_1 *dec_self_test_config_1)
{
    uint32_t reg_dec_self_test_config_1;

#ifdef VALIDATE_PARMS
    if(!dec_self_test_config_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_CONFIG_1, reg_dec_self_test_config_1);

    dec_self_test_config_1->cfg_ldpc_aeth_prbs_mode_header_sync_tol_1 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_CONFIG_1, CFG_LDPC_AETH_PRBS_MODE_HEADER_SYNC_TOL_1, reg_dec_self_test_config_1);
    dec_self_test_config_1->cfg_ldpc_aeth_prbs_bd_ham_dist_1 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_CONFIG_1, CFG_LDPC_AETH_PRBS_BD_HAM_DIST_1, reg_dec_self_test_config_1);
    dec_self_test_config_1->cfg_ldpc_dec_prbs_lock_cnt_tol_1 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_CONFIG_1, CFG_LDPC_DEC_PRBS_LOCK_CNT_TOL_1, reg_dec_self_test_config_1);
    dec_self_test_config_1->cfg_ldpc_selftest_prbs_seed_ld_1 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_CONFIG_1, CFG_LDPC_SELFTEST_PRBS_SEED_LD_1, reg_dec_self_test_config_1);
    dec_self_test_config_1->cfg_ldpc_selftest_prbs_sel_1 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_CONFIG_1, CFG_LDPC_SELFTEST_PRBS_SEL_1, reg_dec_self_test_config_1);
    dec_self_test_config_1->cfg_ldpc_aeth_prbs_mode_en_1 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_CONFIG_1, CFG_LDPC_AETH_PRBS_MODE_EN_1, reg_dec_self_test_config_1);
    dec_self_test_config_1->cfg_ldpc_selftest_en_1 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_CONFIG_1, CFG_LDPC_SELFTEST_EN_1, reg_dec_self_test_config_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_0_set(uint32_t cfg_ldpc_selftest_prbs_seed_1_0)
{
    uint32_t reg_dec_self_test_prbs_seed_1_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_prbs_seed_1_0 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_0, CFG_LDPC_SELFTEST_PRBS_SEED_1_0, reg_dec_self_test_prbs_seed_1_0, cfg_ldpc_selftest_prbs_seed_1_0);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_0, reg_dec_self_test_prbs_seed_1_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_0_get(uint32_t *cfg_ldpc_selftest_prbs_seed_1_0)
{
    uint32_t reg_dec_self_test_prbs_seed_1_0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_1_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_0, reg_dec_self_test_prbs_seed_1_0);

    *cfg_ldpc_selftest_prbs_seed_1_0 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_0, CFG_LDPC_SELFTEST_PRBS_SEED_1_0, reg_dec_self_test_prbs_seed_1_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_1_set(uint32_t cfg_ldpc_selftest_prbs_seed_1_1)
{
    uint32_t reg_dec_self_test_prbs_seed_1_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_prbs_seed_1_1 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_1, CFG_LDPC_SELFTEST_PRBS_SEED_1_1, reg_dec_self_test_prbs_seed_1_1, cfg_ldpc_selftest_prbs_seed_1_1);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_1, reg_dec_self_test_prbs_seed_1_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_1_get(uint32_t *cfg_ldpc_selftest_prbs_seed_1_1)
{
    uint32_t reg_dec_self_test_prbs_seed_1_1;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_1_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_1, reg_dec_self_test_prbs_seed_1_1);

    *cfg_ldpc_selftest_prbs_seed_1_1 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_1, CFG_LDPC_SELFTEST_PRBS_SEED_1_1, reg_dec_self_test_prbs_seed_1_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_2_set(uint32_t cfg_ldpc_selftest_prbs_seed_1_2)
{
    uint32_t reg_dec_self_test_prbs_seed_1_2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_prbs_seed_1_2 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_2, CFG_LDPC_SELFTEST_PRBS_SEED_1_2, reg_dec_self_test_prbs_seed_1_2, cfg_ldpc_selftest_prbs_seed_1_2);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_2, reg_dec_self_test_prbs_seed_1_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_2_get(uint32_t *cfg_ldpc_selftest_prbs_seed_1_2)
{
    uint32_t reg_dec_self_test_prbs_seed_1_2;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_1_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_2, reg_dec_self_test_prbs_seed_1_2);

    *cfg_ldpc_selftest_prbs_seed_1_2 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_2, CFG_LDPC_SELFTEST_PRBS_SEED_1_2, reg_dec_self_test_prbs_seed_1_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_3_set(uint32_t cfg_ldpc_selftest_prbs_seed_1_3)
{
    uint32_t reg_dec_self_test_prbs_seed_1_3=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_prbs_seed_1_3 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_3, CFG_LDPC_SELFTEST_PRBS_SEED_1_3, reg_dec_self_test_prbs_seed_1_3, cfg_ldpc_selftest_prbs_seed_1_3);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_3, reg_dec_self_test_prbs_seed_1_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_3_get(uint32_t *cfg_ldpc_selftest_prbs_seed_1_3)
{
    uint32_t reg_dec_self_test_prbs_seed_1_3;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_1_3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_3, reg_dec_self_test_prbs_seed_1_3);

    *cfg_ldpc_selftest_prbs_seed_1_3 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_3, CFG_LDPC_SELFTEST_PRBS_SEED_1_3, reg_dec_self_test_prbs_seed_1_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_4_set(uint32_t cfg_ldpc_selftest_prbs_seed_1_4)
{
    uint32_t reg_dec_self_test_prbs_seed_1_4=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_prbs_seed_1_4 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_4, CFG_LDPC_SELFTEST_PRBS_SEED_1_4, reg_dec_self_test_prbs_seed_1_4, cfg_ldpc_selftest_prbs_seed_1_4);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_4, reg_dec_self_test_prbs_seed_1_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_4_get(uint32_t *cfg_ldpc_selftest_prbs_seed_1_4)
{
    uint32_t reg_dec_self_test_prbs_seed_1_4;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_1_4)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_4, reg_dec_self_test_prbs_seed_1_4);

    *cfg_ldpc_selftest_prbs_seed_1_4 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_4, CFG_LDPC_SELFTEST_PRBS_SEED_1_4, reg_dec_self_test_prbs_seed_1_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_5_set(uint32_t cfg_ldpc_selftest_prbs_seed_1_5)
{
    uint32_t reg_dec_self_test_prbs_seed_1_5=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_prbs_seed_1_5 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_5, CFG_LDPC_SELFTEST_PRBS_SEED_1_5, reg_dec_self_test_prbs_seed_1_5, cfg_ldpc_selftest_prbs_seed_1_5);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_5, reg_dec_self_test_prbs_seed_1_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_5_get(uint32_t *cfg_ldpc_selftest_prbs_seed_1_5)
{
    uint32_t reg_dec_self_test_prbs_seed_1_5;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_1_5)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_5, reg_dec_self_test_prbs_seed_1_5);

    *cfg_ldpc_selftest_prbs_seed_1_5 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_5, CFG_LDPC_SELFTEST_PRBS_SEED_1_5, reg_dec_self_test_prbs_seed_1_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_6_set(uint32_t cfg_ldpc_selftest_prbs_seed_1_6)
{
    uint32_t reg_dec_self_test_prbs_seed_1_6=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_prbs_seed_1_6 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_6, CFG_LDPC_SELFTEST_PRBS_SEED_1_6, reg_dec_self_test_prbs_seed_1_6, cfg_ldpc_selftest_prbs_seed_1_6);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_6, reg_dec_self_test_prbs_seed_1_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_6_get(uint32_t *cfg_ldpc_selftest_prbs_seed_1_6)
{
    uint32_t reg_dec_self_test_prbs_seed_1_6;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_1_6)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_6, reg_dec_self_test_prbs_seed_1_6);

    *cfg_ldpc_selftest_prbs_seed_1_6 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_6, CFG_LDPC_SELFTEST_PRBS_SEED_1_6, reg_dec_self_test_prbs_seed_1_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_7_set(uint32_t cfg_ldpc_selftest_prbs_seed_1_7)
{
    uint32_t reg_dec_self_test_prbs_seed_1_7=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_prbs_seed_1_7 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_7, CFG_LDPC_SELFTEST_PRBS_SEED_1_7, reg_dec_self_test_prbs_seed_1_7, cfg_ldpc_selftest_prbs_seed_1_7);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_7, reg_dec_self_test_prbs_seed_1_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_seed_1_7_get(uint32_t *cfg_ldpc_selftest_prbs_seed_1_7)
{
    uint32_t reg_dec_self_test_prbs_seed_1_7;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_prbs_seed_1_7)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_7, reg_dec_self_test_prbs_seed_1_7);

    *cfg_ldpc_selftest_prbs_seed_1_7 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_PRBS_SEED_1_7, CFG_LDPC_SELFTEST_PRBS_SEED_1_7, reg_dec_self_test_prbs_seed_1_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_rate_1_set(uint32_t cfg_ldpc_selftest_enc_error_rate_1)
{
    uint32_t reg_dec_self_test_error_rate_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_error_rate_1 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_ERROR_RATE_1, CFG_LDPC_SELFTEST_ENC_ERROR_RATE_1, reg_dec_self_test_error_rate_1, cfg_ldpc_selftest_enc_error_rate_1);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_ERROR_RATE_1, reg_dec_self_test_error_rate_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_rate_1_get(uint32_t *cfg_ldpc_selftest_enc_error_rate_1)
{
    uint32_t reg_dec_self_test_error_rate_1;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_rate_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_ERROR_RATE_1, reg_dec_self_test_error_rate_1);

    *cfg_ldpc_selftest_enc_error_rate_1 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_ERROR_RATE_1, CFG_LDPC_SELFTEST_ENC_ERROR_RATE_1, reg_dec_self_test_error_rate_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_0_set(uint32_t cfg_ldpc_selftest_enc_error_mask_1_0)
{
    uint32_t reg_dec_self_test_error_mask_1_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_error_mask_1_0 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_0, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_0, reg_dec_self_test_error_mask_1_0, cfg_ldpc_selftest_enc_error_mask_1_0);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_0, reg_dec_self_test_error_mask_1_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_0_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_1_0)
{
    uint32_t reg_dec_self_test_error_mask_1_0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_1_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_0, reg_dec_self_test_error_mask_1_0);

    *cfg_ldpc_selftest_enc_error_mask_1_0 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_0, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_0, reg_dec_self_test_error_mask_1_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_1_set(uint32_t cfg_ldpc_selftest_enc_error_mask_1_1)
{
    uint32_t reg_dec_self_test_error_mask_1_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_error_mask_1_1 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_1, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_1, reg_dec_self_test_error_mask_1_1, cfg_ldpc_selftest_enc_error_mask_1_1);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_1, reg_dec_self_test_error_mask_1_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_1_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_1_1)
{
    uint32_t reg_dec_self_test_error_mask_1_1;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_1_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_1, reg_dec_self_test_error_mask_1_1);

    *cfg_ldpc_selftest_enc_error_mask_1_1 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_1, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_1, reg_dec_self_test_error_mask_1_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_2_set(uint32_t cfg_ldpc_selftest_enc_error_mask_1_2)
{
    uint32_t reg_dec_self_test_error_mask_1_2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_error_mask_1_2 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_2, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_2, reg_dec_self_test_error_mask_1_2, cfg_ldpc_selftest_enc_error_mask_1_2);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_2, reg_dec_self_test_error_mask_1_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_2_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_1_2)
{
    uint32_t reg_dec_self_test_error_mask_1_2;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_1_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_2, reg_dec_self_test_error_mask_1_2);

    *cfg_ldpc_selftest_enc_error_mask_1_2 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_2, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_2, reg_dec_self_test_error_mask_1_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_3_set(uint32_t cfg_ldpc_selftest_enc_error_mask_1_3)
{
    uint32_t reg_dec_self_test_error_mask_1_3=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_error_mask_1_3 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_3, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_3, reg_dec_self_test_error_mask_1_3, cfg_ldpc_selftest_enc_error_mask_1_3);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_3, reg_dec_self_test_error_mask_1_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_3_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_1_3)
{
    uint32_t reg_dec_self_test_error_mask_1_3;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_1_3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_3, reg_dec_self_test_error_mask_1_3);

    *cfg_ldpc_selftest_enc_error_mask_1_3 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_3, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_3, reg_dec_self_test_error_mask_1_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_4_set(uint32_t cfg_ldpc_selftest_enc_error_mask_1_4)
{
    uint32_t reg_dec_self_test_error_mask_1_4=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_error_mask_1_4 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_4, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_4, reg_dec_self_test_error_mask_1_4, cfg_ldpc_selftest_enc_error_mask_1_4);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_4, reg_dec_self_test_error_mask_1_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_4_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_1_4)
{
    uint32_t reg_dec_self_test_error_mask_1_4;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_1_4)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_4, reg_dec_self_test_error_mask_1_4);

    *cfg_ldpc_selftest_enc_error_mask_1_4 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_4, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_4, reg_dec_self_test_error_mask_1_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_5_set(uint32_t cfg_ldpc_selftest_enc_error_mask_1_5)
{
    uint32_t reg_dec_self_test_error_mask_1_5=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_error_mask_1_5 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_5, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_5, reg_dec_self_test_error_mask_1_5, cfg_ldpc_selftest_enc_error_mask_1_5);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_5, reg_dec_self_test_error_mask_1_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_5_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_1_5)
{
    uint32_t reg_dec_self_test_error_mask_1_5;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_1_5)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_5, reg_dec_self_test_error_mask_1_5);

    *cfg_ldpc_selftest_enc_error_mask_1_5 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_5, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_5, reg_dec_self_test_error_mask_1_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_6_set(uint32_t cfg_ldpc_selftest_enc_error_mask_1_6)
{
    uint32_t reg_dec_self_test_error_mask_1_6=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_error_mask_1_6 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_6, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_6, reg_dec_self_test_error_mask_1_6, cfg_ldpc_selftest_enc_error_mask_1_6);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_6, reg_dec_self_test_error_mask_1_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_6_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_1_6)
{
    uint32_t reg_dec_self_test_error_mask_1_6;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_1_6)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_6, reg_dec_self_test_error_mask_1_6);

    *cfg_ldpc_selftest_enc_error_mask_1_6 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_6, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_6, reg_dec_self_test_error_mask_1_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_7_set(uint32_t cfg_ldpc_selftest_enc_error_mask_1_7)
{
    uint32_t reg_dec_self_test_error_mask_1_7=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_error_mask_1_7 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_7, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_7, reg_dec_self_test_error_mask_1_7, cfg_ldpc_selftest_enc_error_mask_1_7);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_7, reg_dec_self_test_error_mask_1_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_error_mask_1_7_get(uint32_t *cfg_ldpc_selftest_enc_error_mask_1_7)
{
    uint32_t reg_dec_self_test_error_mask_1_7;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_selftest_enc_error_mask_1_7)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_7, reg_dec_self_test_error_mask_1_7);

    *cfg_ldpc_selftest_enc_error_mask_1_7 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_ERROR_MASK_1_7, CFG_LDPC_SELFTEST_ENC_ERROR_MASK_1_7, reg_dec_self_test_error_mask_1_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_chk_status_1_get(bdmf_boolean *ldpc_dec_prbs_chk_lock_1)
{
    uint32_t reg_dec_self_test_prbs_chk_status_1;

#ifdef VALIDATE_PARMS
    if(!ldpc_dec_prbs_chk_lock_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_PRBS_CHK_STATUS_1, reg_dec_self_test_prbs_chk_status_1);

    *ldpc_dec_prbs_chk_lock_1 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_PRBS_CHK_STATUS_1, LDPC_DEC_PRBS_CHK_LOCK_1, reg_dec_self_test_prbs_chk_status_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_chk_prbs_errors_1_set(uint32_t ldpc_dec_prbs_chk_error_cnt_1)
{
    uint32_t reg_dec_self_test_prbs_chk_prbs_errors_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dec_self_test_prbs_chk_prbs_errors_1 = RU_FIELD_SET(0, LDPC, DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_1, LDPC_DEC_PRBS_CHK_ERROR_CNT_1, reg_dec_self_test_prbs_chk_prbs_errors_1, ldpc_dec_prbs_chk_error_cnt_1);

    RU_REG_WRITE(0, LDPC, DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_1, reg_dec_self_test_prbs_chk_prbs_errors_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_dec_self_test_prbs_chk_prbs_errors_1_get(uint32_t *ldpc_dec_prbs_chk_error_cnt_1)
{
    uint32_t reg_dec_self_test_prbs_chk_prbs_errors_1;

#ifdef VALIDATE_PARMS
    if(!ldpc_dec_prbs_chk_error_cnt_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_1, reg_dec_self_test_prbs_chk_prbs_errors_1);

    *ldpc_dec_prbs_chk_error_cnt_1 = RU_FIELD_GET(0, LDPC, DEC_SELF_TEST_PRBS_CHK_PRBS_ERRORS_1, LDPC_DEC_PRBS_CHK_ERROR_CNT_1, reg_dec_self_test_prbs_chk_prbs_errors_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_bpcm_zone_active_get(uint8_t *ldpc_zone_reset_state, uint8_t *ldpc_zone_clock_state)
{
    uint32_t reg_bpcm_zone_active;

#ifdef VALIDATE_PARMS
    if(!ldpc_zone_reset_state || !ldpc_zone_clock_state)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, BPCM_ZONE_ACTIVE, reg_bpcm_zone_active);

    *ldpc_zone_reset_state = RU_FIELD_GET(0, LDPC, BPCM_ZONE_ACTIVE, LDPC_ZONE_RESET_STATE, reg_bpcm_zone_active);
    *ldpc_zone_clock_state = RU_FIELD_GET(0, LDPC, BPCM_ZONE_ACTIVE, LDPC_ZONE_CLOCK_STATE, reg_bpcm_zone_active);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_ham_pat_0_set(uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_0)
{
    uint32_t reg_aeth_prbs_self_test_ham_pat_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_aeth_prbs_self_test_ham_pat_0 = RU_FIELD_SET(0, LDPC, AETH_PRBS_SELF_TEST_HAM_PAT_0, CFG_LDPC_AETH_PRBS_BD_HAM_PAT_0, reg_aeth_prbs_self_test_ham_pat_0, cfg_ldpc_aeth_prbs_bd_ham_pat_0);

    RU_REG_WRITE(0, LDPC, AETH_PRBS_SELF_TEST_HAM_PAT_0, reg_aeth_prbs_self_test_ham_pat_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_ham_pat_0_get(uint32_t *cfg_ldpc_aeth_prbs_bd_ham_pat_0)
{
    uint32_t reg_aeth_prbs_self_test_ham_pat_0;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_aeth_prbs_bd_ham_pat_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, AETH_PRBS_SELF_TEST_HAM_PAT_0, reg_aeth_prbs_self_test_ham_pat_0);

    *cfg_ldpc_aeth_prbs_bd_ham_pat_0 = RU_FIELD_GET(0, LDPC, AETH_PRBS_SELF_TEST_HAM_PAT_0, CFG_LDPC_AETH_PRBS_BD_HAM_PAT_0, reg_aeth_prbs_self_test_ham_pat_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_ham_pat_1_set(uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_1)
{
    uint32_t reg_aeth_prbs_self_test_ham_pat_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_aeth_prbs_self_test_ham_pat_1 = RU_FIELD_SET(0, LDPC, AETH_PRBS_SELF_TEST_HAM_PAT_1, CFG_LDPC_AETH_PRBS_BD_HAM_PAT_1, reg_aeth_prbs_self_test_ham_pat_1, cfg_ldpc_aeth_prbs_bd_ham_pat_1);

    RU_REG_WRITE(0, LDPC, AETH_PRBS_SELF_TEST_HAM_PAT_1, reg_aeth_prbs_self_test_ham_pat_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_ham_pat_1_get(uint32_t *cfg_ldpc_aeth_prbs_bd_ham_pat_1)
{
    uint32_t reg_aeth_prbs_self_test_ham_pat_1;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_aeth_prbs_bd_ham_pat_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, AETH_PRBS_SELF_TEST_HAM_PAT_1, reg_aeth_prbs_self_test_ham_pat_1);

    *cfg_ldpc_aeth_prbs_bd_ham_pat_1 = RU_FIELD_GET(0, LDPC, AETH_PRBS_SELF_TEST_HAM_PAT_1, CFG_LDPC_AETH_PRBS_BD_HAM_PAT_1, reg_aeth_prbs_self_test_ham_pat_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_ham_pat_2_set(uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_2)
{
    uint32_t reg_aeth_prbs_self_test_ham_pat_2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_aeth_prbs_self_test_ham_pat_2 = RU_FIELD_SET(0, LDPC, AETH_PRBS_SELF_TEST_HAM_PAT_2, CFG_LDPC_AETH_PRBS_BD_HAM_PAT_2, reg_aeth_prbs_self_test_ham_pat_2, cfg_ldpc_aeth_prbs_bd_ham_pat_2);

    RU_REG_WRITE(0, LDPC, AETH_PRBS_SELF_TEST_HAM_PAT_2, reg_aeth_prbs_self_test_ham_pat_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_ham_pat_2_get(uint32_t *cfg_ldpc_aeth_prbs_bd_ham_pat_2)
{
    uint32_t reg_aeth_prbs_self_test_ham_pat_2;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_aeth_prbs_bd_ham_pat_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, AETH_PRBS_SELF_TEST_HAM_PAT_2, reg_aeth_prbs_self_test_ham_pat_2);

    *cfg_ldpc_aeth_prbs_bd_ham_pat_2 = RU_FIELD_GET(0, LDPC, AETH_PRBS_SELF_TEST_HAM_PAT_2, CFG_LDPC_AETH_PRBS_BD_HAM_PAT_2, reg_aeth_prbs_self_test_ham_pat_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_ham_pat_3_set(uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_3)
{
    uint32_t reg_aeth_prbs_self_test_ham_pat_3=0;

#ifdef VALIDATE_PARMS
#endif

    reg_aeth_prbs_self_test_ham_pat_3 = RU_FIELD_SET(0, LDPC, AETH_PRBS_SELF_TEST_HAM_PAT_3, CFG_LDPC_AETH_PRBS_BD_HAM_PAT_3, reg_aeth_prbs_self_test_ham_pat_3, cfg_ldpc_aeth_prbs_bd_ham_pat_3);

    RU_REG_WRITE(0, LDPC, AETH_PRBS_SELF_TEST_HAM_PAT_3, reg_aeth_prbs_self_test_ham_pat_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_ham_pat_3_get(uint32_t *cfg_ldpc_aeth_prbs_bd_ham_pat_3)
{
    uint32_t reg_aeth_prbs_self_test_ham_pat_3;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_aeth_prbs_bd_ham_pat_3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, AETH_PRBS_SELF_TEST_HAM_PAT_3, reg_aeth_prbs_self_test_ham_pat_3);

    *cfg_ldpc_aeth_prbs_bd_ham_pat_3 = RU_FIELD_GET(0, LDPC, AETH_PRBS_SELF_TEST_HAM_PAT_3, CFG_LDPC_AETH_PRBS_BD_HAM_PAT_3, reg_aeth_prbs_self_test_ham_pat_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_ham_pat_4_set(uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_4)
{
    uint32_t reg_aeth_prbs_self_test_ham_pat_4=0;

#ifdef VALIDATE_PARMS
#endif

    reg_aeth_prbs_self_test_ham_pat_4 = RU_FIELD_SET(0, LDPC, AETH_PRBS_SELF_TEST_HAM_PAT_4, CFG_LDPC_AETH_PRBS_BD_HAM_PAT_4, reg_aeth_prbs_self_test_ham_pat_4, cfg_ldpc_aeth_prbs_bd_ham_pat_4);

    RU_REG_WRITE(0, LDPC, AETH_PRBS_SELF_TEST_HAM_PAT_4, reg_aeth_prbs_self_test_ham_pat_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_ham_pat_4_get(uint32_t *cfg_ldpc_aeth_prbs_bd_ham_pat_4)
{
    uint32_t reg_aeth_prbs_self_test_ham_pat_4;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_aeth_prbs_bd_ham_pat_4)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, AETH_PRBS_SELF_TEST_HAM_PAT_4, reg_aeth_prbs_self_test_ham_pat_4);

    *cfg_ldpc_aeth_prbs_bd_ham_pat_4 = RU_FIELD_GET(0, LDPC, AETH_PRBS_SELF_TEST_HAM_PAT_4, CFG_LDPC_AETH_PRBS_BD_HAM_PAT_4, reg_aeth_prbs_self_test_ham_pat_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_ham_pat_5_set(uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_5)
{
    uint32_t reg_aeth_prbs_self_test_ham_pat_5=0;

#ifdef VALIDATE_PARMS
#endif

    reg_aeth_prbs_self_test_ham_pat_5 = RU_FIELD_SET(0, LDPC, AETH_PRBS_SELF_TEST_HAM_PAT_5, CFG_LDPC_AETH_PRBS_BD_HAM_PAT_5, reg_aeth_prbs_self_test_ham_pat_5, cfg_ldpc_aeth_prbs_bd_ham_pat_5);

    RU_REG_WRITE(0, LDPC, AETH_PRBS_SELF_TEST_HAM_PAT_5, reg_aeth_prbs_self_test_ham_pat_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_ham_pat_5_get(uint32_t *cfg_ldpc_aeth_prbs_bd_ham_pat_5)
{
    uint32_t reg_aeth_prbs_self_test_ham_pat_5;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_aeth_prbs_bd_ham_pat_5)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, AETH_PRBS_SELF_TEST_HAM_PAT_5, reg_aeth_prbs_self_test_ham_pat_5);

    *cfg_ldpc_aeth_prbs_bd_ham_pat_5 = RU_FIELD_GET(0, LDPC, AETH_PRBS_SELF_TEST_HAM_PAT_5, CFG_LDPC_AETH_PRBS_BD_HAM_PAT_5, reg_aeth_prbs_self_test_ham_pat_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_ham_pat_6_set(uint32_t cfg_ldpc_aeth_prbs_bd_ham_pat_6)
{
    uint32_t reg_aeth_prbs_self_test_ham_pat_6=0;

#ifdef VALIDATE_PARMS
#endif

    reg_aeth_prbs_self_test_ham_pat_6 = RU_FIELD_SET(0, LDPC, AETH_PRBS_SELF_TEST_HAM_PAT_6, CFG_LDPC_AETH_PRBS_BD_HAM_PAT_6, reg_aeth_prbs_self_test_ham_pat_6, cfg_ldpc_aeth_prbs_bd_ham_pat_6);

    RU_REG_WRITE(0, LDPC, AETH_PRBS_SELF_TEST_HAM_PAT_6, reg_aeth_prbs_self_test_ham_pat_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_ham_pat_6_get(uint32_t *cfg_ldpc_aeth_prbs_bd_ham_pat_6)
{
    uint32_t reg_aeth_prbs_self_test_ham_pat_6;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_aeth_prbs_bd_ham_pat_6)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, AETH_PRBS_SELF_TEST_HAM_PAT_6, reg_aeth_prbs_self_test_ham_pat_6);

    *cfg_ldpc_aeth_prbs_bd_ham_pat_6 = RU_FIELD_GET(0, LDPC, AETH_PRBS_SELF_TEST_HAM_PAT_6, CFG_LDPC_AETH_PRBS_BD_HAM_PAT_6, reg_aeth_prbs_self_test_ham_pat_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_gen_rate_set(uint16_t cfg_ldpc_enc_prbs_gen_rate)
{
    uint32_t reg_aeth_prbs_self_test_gen_rate=0;

#ifdef VALIDATE_PARMS
    if((cfg_ldpc_enc_prbs_gen_rate >= _10BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_aeth_prbs_self_test_gen_rate = RU_FIELD_SET(0, LDPC, AETH_PRBS_SELF_TEST_GEN_RATE, CFG_LDPC_ENC_PRBS_GEN_RATE, reg_aeth_prbs_self_test_gen_rate, cfg_ldpc_enc_prbs_gen_rate);

    RU_REG_WRITE(0, LDPC, AETH_PRBS_SELF_TEST_GEN_RATE, reg_aeth_prbs_self_test_gen_rate);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_ldpc_aeth_prbs_self_test_gen_rate_get(uint16_t *cfg_ldpc_enc_prbs_gen_rate)
{
    uint32_t reg_aeth_prbs_self_test_gen_rate;

#ifdef VALIDATE_PARMS
    if(!cfg_ldpc_enc_prbs_gen_rate)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, LDPC, AETH_PRBS_SELF_TEST_GEN_RATE, reg_aeth_prbs_self_test_gen_rate);

    *cfg_ldpc_enc_prbs_gen_rate = RU_FIELD_GET(0, LDPC, AETH_PRBS_SELF_TEST_GEN_RATE, CFG_LDPC_ENC_PRBS_GEN_RATE, reg_aeth_prbs_self_test_gen_rate);

    return BDMF_ERR_OK;
}

