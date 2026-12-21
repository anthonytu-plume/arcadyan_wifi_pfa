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
#include "hsp_tx_cfg.h"

bdmf_error_t ag_drv_hsp_tx_cfg_onu_tx_en_set(bdmf_boolean transmitter_enable, uint8_t standard, uint8_t speed)
{
    uint32_t reg_onu_tx_en=0;

#ifdef VALIDATE_PARMS
    if((transmitter_enable >= _1BITS_MAX_VAL_) ||
       (standard >= _2BITS_MAX_VAL_) ||
       (speed >= _2BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_onu_tx_en = RU_FIELD_SET(0, HSP_TX_CFG, ONU_TX_EN, TRANSMITTER_ENABLE, reg_onu_tx_en, transmitter_enable);
    reg_onu_tx_en = RU_FIELD_SET(0, HSP_TX_CFG, ONU_TX_EN, STANDARD, reg_onu_tx_en, standard);
    reg_onu_tx_en = RU_FIELD_SET(0, HSP_TX_CFG, ONU_TX_EN, SPEED, reg_onu_tx_en, speed);

    RU_REG_WRITE(0, HSP_TX_CFG, ONU_TX_EN, reg_onu_tx_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_onu_tx_en_get(bdmf_boolean *transmitter_enable, uint8_t *standard, uint8_t *speed)
{
    uint32_t reg_onu_tx_en;

#ifdef VALIDATE_PARMS
    if(!transmitter_enable || !standard || !speed)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, ONU_TX_EN, reg_onu_tx_en);

    *transmitter_enable = RU_FIELD_GET(0, HSP_TX_CFG, ONU_TX_EN, TRANSMITTER_ENABLE, reg_onu_tx_en);
    *standard = RU_FIELD_GET(0, HSP_TX_CFG, ONU_TX_EN, STANDARD, reg_onu_tx_en);
    *speed = RU_FIELD_GET(0, HSP_TX_CFG, ONU_TX_EN, SPEED, reg_onu_tx_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_func_en_set(const hsp_tx_cfg_func_en *func_en)
{
    uint32_t reg_func_en=0;

#ifdef VALIDATE_PARMS
    if(!func_en)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((func_en->scrmblr_en >= _1BITS_MAX_VAL_) ||
       (func_en->bip_en >= _1BITS_MAX_VAL_) ||
       (func_en->fec_en >= _1BITS_MAX_VAL_) ||
       (func_en->misc_trans_en >= _1BITS_MAX_VAL_) ||
       (func_en->misc_data_en >= _1BITS_MAX_VAL_) ||
       (func_en->enc_en >= _1BITS_MAX_VAL_) ||
       (func_en->upto_15 >= _1BITS_MAX_VAL_) ||
       (func_en->use_gnt_smaller_then_min_pyld_len >= _1BITS_MAX_VAL_) ||
       (func_en->prbs_gen >= _1BITS_MAX_VAL_) ||
       (func_en->rate_qual_en >= _1BITS_MAX_VAL_) ||
       (func_en->rate_div_fact >= _2BITS_MAX_VAL_) ||
       (func_en->chng_to50g >= _1BITS_MAX_VAL_) ||
       (func_en->s >= _18BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_func_en = RU_FIELD_SET(0, HSP_TX_CFG, FUNC_EN, SCRMBLR_EN, reg_func_en, func_en->scrmblr_en);
    reg_func_en = RU_FIELD_SET(0, HSP_TX_CFG, FUNC_EN, BIP_EN, reg_func_en, func_en->bip_en);
    reg_func_en = RU_FIELD_SET(0, HSP_TX_CFG, FUNC_EN, FEC_EN, reg_func_en, func_en->fec_en);
    reg_func_en = RU_FIELD_SET(0, HSP_TX_CFG, FUNC_EN, MISC_TRANS_EN, reg_func_en, func_en->misc_trans_en);
    reg_func_en = RU_FIELD_SET(0, HSP_TX_CFG, FUNC_EN, MISC_DATA_EN, reg_func_en, func_en->misc_data_en);
    reg_func_en = RU_FIELD_SET(0, HSP_TX_CFG, FUNC_EN, ENC_EN, reg_func_en, func_en->enc_en);
    reg_func_en = RU_FIELD_SET(0, HSP_TX_CFG, FUNC_EN, UPTO_15, reg_func_en, func_en->upto_15);
    reg_func_en = RU_FIELD_SET(0, HSP_TX_CFG, FUNC_EN, USE_GNT_SMALLER_THEN_MIN_PYLD_LEN, reg_func_en, func_en->use_gnt_smaller_then_min_pyld_len);
    reg_func_en = RU_FIELD_SET(0, HSP_TX_CFG, FUNC_EN, PRBS_GEN, reg_func_en, func_en->prbs_gen);
    reg_func_en = RU_FIELD_SET(0, HSP_TX_CFG, FUNC_EN, RATE_QUAL_EN, reg_func_en, func_en->rate_qual_en);
    reg_func_en = RU_FIELD_SET(0, HSP_TX_CFG, FUNC_EN, RATE_DIV_FACT, reg_func_en, func_en->rate_div_fact);
    reg_func_en = RU_FIELD_SET(0, HSP_TX_CFG, FUNC_EN, CHNG_TO50G, reg_func_en, func_en->chng_to50g);
    reg_func_en = RU_FIELD_SET(0, HSP_TX_CFG, FUNC_EN, S, reg_func_en, func_en->s);

    RU_REG_WRITE(0, HSP_TX_CFG, FUNC_EN, reg_func_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_func_en_get(hsp_tx_cfg_func_en *func_en)
{
    uint32_t reg_func_en;

#ifdef VALIDATE_PARMS
    if(!func_en)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, FUNC_EN, reg_func_en);

    func_en->scrmblr_en = RU_FIELD_GET(0, HSP_TX_CFG, FUNC_EN, SCRMBLR_EN, reg_func_en);
    func_en->bip_en = RU_FIELD_GET(0, HSP_TX_CFG, FUNC_EN, BIP_EN, reg_func_en);
    func_en->fec_en = RU_FIELD_GET(0, HSP_TX_CFG, FUNC_EN, FEC_EN, reg_func_en);
    func_en->misc_trans_en = RU_FIELD_GET(0, HSP_TX_CFG, FUNC_EN, MISC_TRANS_EN, reg_func_en);
    func_en->misc_data_en = RU_FIELD_GET(0, HSP_TX_CFG, FUNC_EN, MISC_DATA_EN, reg_func_en);
    func_en->enc_en = RU_FIELD_GET(0, HSP_TX_CFG, FUNC_EN, ENC_EN, reg_func_en);
    func_en->upto_15 = RU_FIELD_GET(0, HSP_TX_CFG, FUNC_EN, UPTO_15, reg_func_en);
    func_en->use_gnt_smaller_then_min_pyld_len = RU_FIELD_GET(0, HSP_TX_CFG, FUNC_EN, USE_GNT_SMALLER_THEN_MIN_PYLD_LEN, reg_func_en);
    func_en->prbs_gen = RU_FIELD_GET(0, HSP_TX_CFG, FUNC_EN, PRBS_GEN, reg_func_en);
    func_en->rate_qual_en = RU_FIELD_GET(0, HSP_TX_CFG, FUNC_EN, RATE_QUAL_EN, reg_func_en);
    func_en->rate_div_fact = RU_FIELD_GET(0, HSP_TX_CFG, FUNC_EN, RATE_DIV_FACT, reg_func_en);
    func_en->chng_to50g = RU_FIELD_GET(0, HSP_TX_CFG, FUNC_EN, CHNG_TO50G, reg_func_en);
    func_en->s = RU_FIELD_GET(0, HSP_TX_CFG, FUNC_EN, S, reg_func_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_dat_pol_set(bdmf_boolean tx_data_out_polarity)
{
    uint32_t reg_dat_pol=0;

#ifdef VALIDATE_PARMS
    if((tx_data_out_polarity >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dat_pol = RU_FIELD_SET(0, HSP_TX_CFG, DAT_POL, TX_DATA_OUT_POLARITY, reg_dat_pol, tx_data_out_polarity);

    RU_REG_WRITE(0, HSP_TX_CFG, DAT_POL, reg_dat_pol);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_dat_pol_get(bdmf_boolean *tx_data_out_polarity)
{
    uint32_t reg_dat_pol;

#ifdef VALIDATE_PARMS
    if(!tx_data_out_polarity)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, DAT_POL, reg_dat_pol);

    *tx_data_out_polarity = RU_FIELD_GET(0, HSP_TX_CFG, DAT_POL, TX_DATA_OUT_POLARITY, reg_dat_pol);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_tx_rng_dly_set(uint32_t tx_word_delay, uint8_t tx_frame_delay, uint8_t tx_bit_delay)
{
    uint32_t reg_tx_rng_dly=0;

#ifdef VALIDATE_PARMS
    if((tx_word_delay >= _18BITS_MAX_VAL_) ||
       (tx_frame_delay >= _4BITS_MAX_VAL_) ||
       (tx_bit_delay >= _5BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_tx_rng_dly = RU_FIELD_SET(0, HSP_TX_CFG, TX_RNG_DLY, TX_WORD_DELAY, reg_tx_rng_dly, tx_word_delay);
    reg_tx_rng_dly = RU_FIELD_SET(0, HSP_TX_CFG, TX_RNG_DLY, TX_FRAME_DELAY, reg_tx_rng_dly, tx_frame_delay);
    reg_tx_rng_dly = RU_FIELD_SET(0, HSP_TX_CFG, TX_RNG_DLY, TX_BIT_DELAY, reg_tx_rng_dly, tx_bit_delay);

    RU_REG_WRITE(0, HSP_TX_CFG, TX_RNG_DLY, reg_tx_rng_dly);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_tx_rng_dly_get(uint32_t *tx_word_delay, uint8_t *tx_frame_delay, uint8_t *tx_bit_delay)
{
    uint32_t reg_tx_rng_dly;

#ifdef VALIDATE_PARMS
    if(!tx_word_delay || !tx_frame_delay || !tx_bit_delay)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, TX_RNG_DLY, reg_tx_rng_dly);

    *tx_word_delay = RU_FIELD_GET(0, HSP_TX_CFG, TX_RNG_DLY, TX_WORD_DELAY, reg_tx_rng_dly);
    *tx_frame_delay = RU_FIELD_GET(0, HSP_TX_CFG, TX_RNG_DLY, TX_FRAME_DELAY, reg_tx_rng_dly);
    *tx_bit_delay = RU_FIELD_GET(0, HSP_TX_CFG, TX_RNG_DLY, TX_BIT_DELAY, reg_tx_rng_dly);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_dv_cfg_set(const hsp_tx_cfg_dv_cfg *dv_cfg)
{
    uint32_t reg_dv_cfg=0;

#ifdef VALIDATE_PARMS
    if(!dv_cfg)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((dv_cfg->dv_pol >= _1BITS_MAX_VAL_) ||
       (dv_cfg->dv_const >= _1BITS_MAX_VAL_) ||
       (dv_cfg->dv_setup_len >= _3BITS_MAX_VAL_) ||
       (dv_cfg->dv_hold_len >= _3BITS_MAX_VAL_) ||
       (dv_cfg->dv_setup_pat_src >= _1BITS_MAX_VAL_) ||
       (dv_cfg->dv_hold_pat_src >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dv_cfg = RU_FIELD_SET(0, HSP_TX_CFG, DV_CFG, DV_POL, reg_dv_cfg, dv_cfg->dv_pol);
    reg_dv_cfg = RU_FIELD_SET(0, HSP_TX_CFG, DV_CFG, DV_CONST, reg_dv_cfg, dv_cfg->dv_const);
    reg_dv_cfg = RU_FIELD_SET(0, HSP_TX_CFG, DV_CFG, DV_SETUP_LEN, reg_dv_cfg, dv_cfg->dv_setup_len);
    reg_dv_cfg = RU_FIELD_SET(0, HSP_TX_CFG, DV_CFG, DV_HOLD_LEN, reg_dv_cfg, dv_cfg->dv_hold_len);
    reg_dv_cfg = RU_FIELD_SET(0, HSP_TX_CFG, DV_CFG, DV_SETUP_PAT_SRC, reg_dv_cfg, dv_cfg->dv_setup_pat_src);
    reg_dv_cfg = RU_FIELD_SET(0, HSP_TX_CFG, DV_CFG, DV_HOLD_PAT_SRC, reg_dv_cfg, dv_cfg->dv_hold_pat_src);

    RU_REG_WRITE(0, HSP_TX_CFG, DV_CFG, reg_dv_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_dv_cfg_get(hsp_tx_cfg_dv_cfg *dv_cfg)
{
    uint32_t reg_dv_cfg;

#ifdef VALIDATE_PARMS
    if(!dv_cfg)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, DV_CFG, reg_dv_cfg);

    dv_cfg->dv_pol = RU_FIELD_GET(0, HSP_TX_CFG, DV_CFG, DV_POL, reg_dv_cfg);
    dv_cfg->dv_const = RU_FIELD_GET(0, HSP_TX_CFG, DV_CFG, DV_CONST, reg_dv_cfg);
    dv_cfg->dv_setup_len = RU_FIELD_GET(0, HSP_TX_CFG, DV_CFG, DV_SETUP_LEN, reg_dv_cfg);
    dv_cfg->dv_hold_len = RU_FIELD_GET(0, HSP_TX_CFG, DV_CFG, DV_HOLD_LEN, reg_dv_cfg);
    dv_cfg->dv_setup_pat_src = RU_FIELD_GET(0, HSP_TX_CFG, DV_CFG, DV_SETUP_PAT_SRC, reg_dv_cfg);
    dv_cfg->dv_hold_pat_src = RU_FIELD_GET(0, HSP_TX_CFG, DV_CFG, DV_HOLD_PAT_SRC, reg_dv_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_dv_setup_pat_set(uint32_t value)
{
    uint32_t reg_dv_setup_pat=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dv_setup_pat = RU_FIELD_SET(0, HSP_TX_CFG, DV_SETUP_PAT, VALUE, reg_dv_setup_pat, value);

    RU_REG_WRITE(0, HSP_TX_CFG, DV_SETUP_PAT, reg_dv_setup_pat);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_dv_setup_pat_get(uint32_t *value)
{
    uint32_t reg_dv_setup_pat;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, DV_SETUP_PAT, reg_dv_setup_pat);

    *value = RU_FIELD_GET(0, HSP_TX_CFG, DV_SETUP_PAT, VALUE, reg_dv_setup_pat);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_dv_hold_pat_set(uint32_t value)
{
    uint32_t reg_dv_hold_pat=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dv_hold_pat = RU_FIELD_SET(0, HSP_TX_CFG, DV_HOLD_PAT, VALUE, reg_dv_hold_pat, value);

    RU_REG_WRITE(0, HSP_TX_CFG, DV_HOLD_PAT, reg_dv_hold_pat);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_dv_hold_pat_get(uint32_t *value)
{
    uint32_t reg_dv_hold_pat;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, DV_HOLD_PAT, reg_dv_hold_pat);

    *value = RU_FIELD_GET(0, HSP_TX_CFG, DV_HOLD_PAT, VALUE, reg_dv_hold_pat);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_dat_pat_cfg_set(bdmf_boolean dv_off_dat_pat_type, bdmf_boolean idl_xgm_dat_pat_type, uint8_t setup_len, uint8_t hold_len)
{
    uint32_t reg_dat_pat_cfg=0;

#ifdef VALIDATE_PARMS
    if((dv_off_dat_pat_type >= _1BITS_MAX_VAL_) ||
       (idl_xgm_dat_pat_type >= _1BITS_MAX_VAL_) ||
       (setup_len >= _3BITS_MAX_VAL_) ||
       (hold_len >= _3BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dat_pat_cfg = RU_FIELD_SET(0, HSP_TX_CFG, DAT_PAT_CFG, DV_OFF_DAT_PAT_TYPE, reg_dat_pat_cfg, dv_off_dat_pat_type);
    reg_dat_pat_cfg = RU_FIELD_SET(0, HSP_TX_CFG, DAT_PAT_CFG, IDL_XGM_DAT_PAT_TYPE, reg_dat_pat_cfg, idl_xgm_dat_pat_type);
    reg_dat_pat_cfg = RU_FIELD_SET(0, HSP_TX_CFG, DAT_PAT_CFG, SETUP_LEN, reg_dat_pat_cfg, setup_len);
    reg_dat_pat_cfg = RU_FIELD_SET(0, HSP_TX_CFG, DAT_PAT_CFG, HOLD_LEN, reg_dat_pat_cfg, hold_len);

    RU_REG_WRITE(0, HSP_TX_CFG, DAT_PAT_CFG, reg_dat_pat_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_dat_pat_cfg_get(bdmf_boolean *dv_off_dat_pat_type, bdmf_boolean *idl_xgm_dat_pat_type, uint8_t *setup_len, uint8_t *hold_len)
{
    uint32_t reg_dat_pat_cfg;

#ifdef VALIDATE_PARMS
    if(!dv_off_dat_pat_type || !idl_xgm_dat_pat_type || !setup_len || !hold_len)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, DAT_PAT_CFG, reg_dat_pat_cfg);

    *dv_off_dat_pat_type = RU_FIELD_GET(0, HSP_TX_CFG, DAT_PAT_CFG, DV_OFF_DAT_PAT_TYPE, reg_dat_pat_cfg);
    *idl_xgm_dat_pat_type = RU_FIELD_GET(0, HSP_TX_CFG, DAT_PAT_CFG, IDL_XGM_DAT_PAT_TYPE, reg_dat_pat_cfg);
    *setup_len = RU_FIELD_GET(0, HSP_TX_CFG, DAT_PAT_CFG, SETUP_LEN, reg_dat_pat_cfg);
    *hold_len = RU_FIELD_GET(0, HSP_TX_CFG, DAT_PAT_CFG, HOLD_LEN, reg_dat_pat_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_dat_pat_set(uint32_t value)
{
    uint32_t reg_dat_pat=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dat_pat = RU_FIELD_SET(0, HSP_TX_CFG, DAT_PAT, VALUE, reg_dat_pat, value);

    RU_REG_WRITE(0, HSP_TX_CFG, DAT_PAT, reg_dat_pat);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_dat_pat_get(uint32_t *value)
{
    uint32_t reg_dat_pat;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, DAT_PAT, reg_dat_pat);

    *value = RU_FIELD_GET(0, HSP_TX_CFG, DAT_PAT, VALUE, reg_dat_pat);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_dat_setup_pat_set(uint32_t dat_setup_pat_table, uint32_t value)
{
    uint32_t reg_dat_setup_pat=0;

#ifdef VALIDATE_PARMS
    if((dat_setup_pat_table >= 4))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dat_setup_pat = RU_FIELD_SET(0, HSP_TX_CFG, DAT_SETUP_PAT, VALUE, reg_dat_setup_pat, value);

    RU_REG_RAM_WRITE(0, dat_setup_pat_table, HSP_TX_CFG, DAT_SETUP_PAT, reg_dat_setup_pat);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_dat_setup_pat_get(uint32_t dat_setup_pat_table, uint32_t *value)
{
    uint32_t reg_dat_setup_pat;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((dat_setup_pat_table >= 4))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, dat_setup_pat_table, HSP_TX_CFG, DAT_SETUP_PAT, reg_dat_setup_pat);

    *value = RU_FIELD_GET(0, HSP_TX_CFG, DAT_SETUP_PAT, VALUE, reg_dat_setup_pat);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_dat_hold_pat_set(uint32_t dat_hold_pat_table, uint32_t value)
{
    uint32_t reg_dat_hold_pat=0;

#ifdef VALIDATE_PARMS
    if((dat_hold_pat_table >= 4))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dat_hold_pat = RU_FIELD_SET(0, HSP_TX_CFG, DAT_HOLD_PAT, VALUE, reg_dat_hold_pat, value);

    RU_REG_RAM_WRITE(0, dat_hold_pat_table, HSP_TX_CFG, DAT_HOLD_PAT, reg_dat_hold_pat);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_dat_hold_pat_get(uint32_t dat_hold_pat_table, uint32_t *value)
{
    uint32_t reg_dat_hold_pat;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((dat_hold_pat_table >= 4))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, dat_hold_pat_table, HSP_TX_CFG, DAT_HOLD_PAT, reg_dat_hold_pat);

    *value = RU_FIELD_GET(0, HSP_TX_CFG, DAT_HOLD_PAT, VALUE, reg_dat_hold_pat);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_tcont_to_onu_id_map_set(uint32_t tcont_to_onu_id_map_table, uint8_t onu_id)
{
    uint32_t reg_tcont_to_onu_id_map=0;

#ifdef VALIDATE_PARMS
    if((tcont_to_onu_id_map_table >= 44) ||
       (onu_id >= _2BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_tcont_to_onu_id_map = RU_FIELD_SET(0, HSP_TX_CFG, TCONT_TO_ONU_ID_MAP, ONU_ID, reg_tcont_to_onu_id_map, onu_id);

    RU_REG_RAM_WRITE(0, tcont_to_onu_id_map_table, HSP_TX_CFG, TCONT_TO_ONU_ID_MAP, reg_tcont_to_onu_id_map);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_tcont_to_onu_id_map_get(uint32_t tcont_to_onu_id_map_table, uint8_t *onu_id)
{
    uint32_t reg_tcont_to_onu_id_map;

#ifdef VALIDATE_PARMS
    if(!onu_id)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((tcont_to_onu_id_map_table >= 44))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, tcont_to_onu_id_map_table, HSP_TX_CFG, TCONT_TO_ONU_ID_MAP, reg_tcont_to_onu_id_map);

    *onu_id = RU_FIELD_GET(0, HSP_TX_CFG, TCONT_TO_ONU_ID_MAP, ONU_ID, reg_tcont_to_onu_id_map);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_tcont_flush_set(uint8_t flsh_q, bdmf_boolean flsh_en, bdmf_boolean flsh_imm)
{
    uint32_t reg_tcont_flush=0;

#ifdef VALIDATE_PARMS
    if((flsh_q >= _6BITS_MAX_VAL_) ||
       (flsh_en >= _1BITS_MAX_VAL_) ||
       (flsh_imm >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_tcont_flush = RU_FIELD_SET(0, HSP_TX_CFG, TCONT_FLUSH, FLSH_Q, reg_tcont_flush, flsh_q);
    reg_tcont_flush = RU_FIELD_SET(0, HSP_TX_CFG, TCONT_FLUSH, FLSH_EN, reg_tcont_flush, flsh_en);
    reg_tcont_flush = RU_FIELD_SET(0, HSP_TX_CFG, TCONT_FLUSH, FLSH_IMM, reg_tcont_flush, flsh_imm);

    RU_REG_WRITE(0, HSP_TX_CFG, TCONT_FLUSH, reg_tcont_flush);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_tcont_flush_get(uint8_t *flsh_q, bdmf_boolean *flsh_en, bdmf_boolean *flsh_imm)
{
    uint32_t reg_tcont_flush;

#ifdef VALIDATE_PARMS
    if(!flsh_q || !flsh_en || !flsh_imm)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, TCONT_FLUSH, reg_tcont_flush);

    *flsh_q = RU_FIELD_GET(0, HSP_TX_CFG, TCONT_FLUSH, FLSH_Q, reg_tcont_flush);
    *flsh_en = RU_FIELD_GET(0, HSP_TX_CFG, TCONT_FLUSH, FLSH_EN, reg_tcont_flush);
    *flsh_imm = RU_FIELD_GET(0, HSP_TX_CFG, TCONT_FLUSH, FLSH_IMM, reg_tcont_flush);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_onu_id_to_plm_map_set(uint32_t onu_id_to_plm_map_table, uint16_t onu_id, uint8_t plm_num, uint8_t flbk_plm_num)
{
    uint32_t reg_onu_id_to_plm_map=0;

#ifdef VALIDATE_PARMS
    if((onu_id_to_plm_map_table >= 3) ||
       (onu_id >= _10BITS_MAX_VAL_) ||
       (plm_num >= _2BITS_MAX_VAL_) ||
       (flbk_plm_num >= _2BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_onu_id_to_plm_map = RU_FIELD_SET(0, HSP_TX_CFG, ONU_ID_TO_PLM_MAP, ONU_ID, reg_onu_id_to_plm_map, onu_id);
    reg_onu_id_to_plm_map = RU_FIELD_SET(0, HSP_TX_CFG, ONU_ID_TO_PLM_MAP, PLM_NUM, reg_onu_id_to_plm_map, plm_num);
    reg_onu_id_to_plm_map = RU_FIELD_SET(0, HSP_TX_CFG, ONU_ID_TO_PLM_MAP, FLBK_PLM_NUM, reg_onu_id_to_plm_map, flbk_plm_num);

    RU_REG_RAM_WRITE(0, onu_id_to_plm_map_table, HSP_TX_CFG, ONU_ID_TO_PLM_MAP, reg_onu_id_to_plm_map);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_onu_id_to_plm_map_get(uint32_t onu_id_to_plm_map_table, uint16_t *onu_id, uint8_t *plm_num, uint8_t *flbk_plm_num)
{
    uint32_t reg_onu_id_to_plm_map;

#ifdef VALIDATE_PARMS
    if(!onu_id || !plm_num || !flbk_plm_num)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((onu_id_to_plm_map_table >= 3))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, onu_id_to_plm_map_table, HSP_TX_CFG, ONU_ID_TO_PLM_MAP, reg_onu_id_to_plm_map);

    *onu_id = RU_FIELD_GET(0, HSP_TX_CFG, ONU_ID_TO_PLM_MAP, ONU_ID, reg_onu_id_to_plm_map);
    *plm_num = RU_FIELD_GET(0, HSP_TX_CFG, ONU_ID_TO_PLM_MAP, PLM_NUM, reg_onu_id_to_plm_map);
    *flbk_plm_num = RU_FIELD_GET(0, HSP_TX_CFG, ONU_ID_TO_PLM_MAP, FLBK_PLM_NUM, reg_onu_id_to_plm_map);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_tx_fifo_grp_cfg_set(uint32_t tx_fifo_grp_cfg_table, uint16_t base, uint16_t size)
{
    uint32_t reg_tx_fifo_grp_cfg=0;

#ifdef VALIDATE_PARMS
    if((tx_fifo_grp_cfg_table >= 4) ||
       (base >= _13BITS_MAX_VAL_) ||
       (size >= _13BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_tx_fifo_grp_cfg = RU_FIELD_SET(0, HSP_TX_CFG, TX_FIFO_GRP_CFG, BASE, reg_tx_fifo_grp_cfg, base);
    reg_tx_fifo_grp_cfg = RU_FIELD_SET(0, HSP_TX_CFG, TX_FIFO_GRP_CFG, SIZE, reg_tx_fifo_grp_cfg, size);

    RU_REG_RAM_WRITE(0, tx_fifo_grp_cfg_table, HSP_TX_CFG, TX_FIFO_GRP_CFG, reg_tx_fifo_grp_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_tx_fifo_grp_cfg_get(uint32_t tx_fifo_grp_cfg_table, uint16_t *base, uint16_t *size)
{
    uint32_t reg_tx_fifo_grp_cfg;

#ifdef VALIDATE_PARMS
    if(!base || !size)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((tx_fifo_grp_cfg_table >= 4))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, tx_fifo_grp_cfg_table, HSP_TX_CFG, TX_FIFO_GRP_CFG, reg_tx_fifo_grp_cfg);

    *base = RU_FIELD_GET(0, HSP_TX_CFG, TX_FIFO_GRP_CFG, BASE, reg_tx_fifo_grp_cfg);
    *size = RU_FIELD_GET(0, HSP_TX_CFG, TX_FIFO_GRP_CFG, SIZE, reg_tx_fifo_grp_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_tx_fifo_q_cfg_set(uint32_t tx_fifo_q_cfg_table, uint16_t base, uint16_t size)
{
    uint32_t reg_tx_fifo_q_cfg=0;

#ifdef VALIDATE_PARMS
    if((tx_fifo_q_cfg_table >= 8) ||
       (base >= _13BITS_MAX_VAL_) ||
       (size >= _13BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_tx_fifo_q_cfg = RU_FIELD_SET(0, HSP_TX_CFG, TX_FIFO_Q_CFG, BASE, reg_tx_fifo_q_cfg, base);
    reg_tx_fifo_q_cfg = RU_FIELD_SET(0, HSP_TX_CFG, TX_FIFO_Q_CFG, SIZE, reg_tx_fifo_q_cfg, size);

    RU_REG_RAM_WRITE(0, tx_fifo_q_cfg_table, HSP_TX_CFG, TX_FIFO_Q_CFG, reg_tx_fifo_q_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_tx_fifo_q_cfg_get(uint32_t tx_fifo_q_cfg_table, uint16_t *base, uint16_t *size)
{
    uint32_t reg_tx_fifo_q_cfg;

#ifdef VALIDATE_PARMS
    if(!base || !size)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((tx_fifo_q_cfg_table >= 8))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, tx_fifo_q_cfg_table, HSP_TX_CFG, TX_FIFO_Q_CFG, reg_tx_fifo_q_cfg);

    *base = RU_FIELD_GET(0, HSP_TX_CFG, TX_FIFO_Q_CFG, BASE, reg_tx_fifo_q_cfg);
    *size = RU_FIELD_GET(0, HSP_TX_CFG, TX_FIFO_Q_CFG, SIZE, reg_tx_fifo_q_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_pd_q_cfg_set(uint32_t pd_q_cfg_table, uint16_t base, uint16_t size)
{
    uint32_t reg_pd_q_cfg=0;

#ifdef VALIDATE_PARMS
    if((pd_q_cfg_table >= 8) ||
       (base >= _13BITS_MAX_VAL_) ||
       (size >= _13BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_pd_q_cfg = RU_FIELD_SET(0, HSP_TX_CFG, PD_Q_CFG, BASE, reg_pd_q_cfg, base);
    reg_pd_q_cfg = RU_FIELD_SET(0, HSP_TX_CFG, PD_Q_CFG, SIZE, reg_pd_q_cfg, size);

    RU_REG_RAM_WRITE(0, pd_q_cfg_table, HSP_TX_CFG, PD_Q_CFG, reg_pd_q_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_pd_q_cfg_get(uint32_t pd_q_cfg_table, uint16_t *base, uint16_t *size)
{
    uint32_t reg_pd_q_cfg;

#ifdef VALIDATE_PARMS
    if(!base || !size)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((pd_q_cfg_table >= 8))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, pd_q_cfg_table, HSP_TX_CFG, PD_Q_CFG, reg_pd_q_cfg);

    *base = RU_FIELD_GET(0, HSP_TX_CFG, PD_Q_CFG, BASE, reg_pd_q_cfg);
    *size = RU_FIELD_GET(0, HSP_TX_CFG, PD_Q_CFG, SIZE, reg_pd_q_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_pd_grp_cfg_set(uint32_t pd_grp_cfg_table, uint16_t base)
{
    uint32_t reg_pd_grp_cfg=0;

#ifdef VALIDATE_PARMS
    if((pd_grp_cfg_table >= 4) ||
       (base >= _13BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_pd_grp_cfg = RU_FIELD_SET(0, HSP_TX_CFG, PD_GRP_CFG, BASE, reg_pd_grp_cfg, base);

    RU_REG_RAM_WRITE(0, pd_grp_cfg_table, HSP_TX_CFG, PD_GRP_CFG, reg_pd_grp_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_pd_grp_cfg_get(uint32_t pd_grp_cfg_table, uint16_t *base)
{
    uint32_t reg_pd_grp_cfg;

#ifdef VALIDATE_PARMS
    if(!base)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((pd_grp_cfg_table >= 4))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, pd_grp_cfg_table, HSP_TX_CFG, PD_GRP_CFG, reg_pd_grp_cfg);

    *base = RU_FIELD_GET(0, HSP_TX_CFG, PD_GRP_CFG, BASE, reg_pd_grp_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_dbr_cfg_set(bdmf_boolean dbr_src)
{
    uint32_t reg_dbr_cfg=0;

#ifdef VALIDATE_PARMS
    if((dbr_src >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dbr_cfg = RU_FIELD_SET(0, HSP_TX_CFG, DBR_CFG, DBR_SRC, reg_dbr_cfg, dbr_src);

    RU_REG_WRITE(0, HSP_TX_CFG, DBR_CFG, reg_dbr_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_dbr_cfg_get(bdmf_boolean *dbr_src)
{
    uint32_t reg_dbr_cfg;

#ifdef VALIDATE_PARMS
    if(!dbr_src)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, DBR_CFG, reg_dbr_cfg);

    *dbr_src = RU_FIELD_GET(0, HSP_TX_CFG, DBR_CFG, DBR_SRC, reg_dbr_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_dbr_set(uint32_t dbr_table, uint32_t bufocc)
{
    uint32_t reg_dbr=0;

#ifdef VALIDATE_PARMS
    if((dbr_table >= 40) ||
       (bufocc >= _24BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dbr = RU_FIELD_SET(0, HSP_TX_CFG, DBR, BUFOCC, reg_dbr, bufocc);

    RU_REG_RAM_WRITE(0, dbr_table, HSP_TX_CFG, DBR, reg_dbr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_dbr_get(uint32_t dbr_table, uint32_t *bufocc)
{
    uint32_t reg_dbr;

#ifdef VALIDATE_PARMS
    if(!bufocc)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((dbr_table >= 40))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, dbr_table, HSP_TX_CFG, DBR, reg_dbr);

    *bufocc = RU_FIELD_GET(0, HSP_TX_CFG, DBR, BUFOCC, reg_dbr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_xgem_pyld_min_len_set(uint16_t value)
{
    uint32_t reg_xgem_pyld_min_len=0;

#ifdef VALIDATE_PARMS
    if((value >= _14BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xgem_pyld_min_len = RU_FIELD_SET(0, HSP_TX_CFG, XGEM_PYLD_MIN_LEN, VALUE, reg_xgem_pyld_min_len, value);

    RU_REG_WRITE(0, HSP_TX_CFG, XGEM_PYLD_MIN_LEN, reg_xgem_pyld_min_len);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_xgem_pyld_min_len_get(uint16_t *value)
{
    uint32_t reg_xgem_pyld_min_len;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, XGEM_PYLD_MIN_LEN, reg_xgem_pyld_min_len);

    *value = RU_FIELD_GET(0, HSP_TX_CFG, XGEM_PYLD_MIN_LEN, VALUE, reg_xgem_pyld_min_len);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_tcont_to_cnt_grp_map_set(uint8_t grp_0_q_num, uint8_t grp_1_q_num, uint8_t grp_2_q_num, uint8_t grp_3_q_num)
{
    uint32_t reg_tcont_to_cnt_grp_map=0;

#ifdef VALIDATE_PARMS
    if((grp_0_q_num >= _6BITS_MAX_VAL_) ||
       (grp_1_q_num >= _6BITS_MAX_VAL_) ||
       (grp_2_q_num >= _6BITS_MAX_VAL_) ||
       (grp_3_q_num >= _6BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_tcont_to_cnt_grp_map = RU_FIELD_SET(0, HSP_TX_CFG, TCONT_TO_CNT_GRP_MAP, GRP_0_Q_NUM, reg_tcont_to_cnt_grp_map, grp_0_q_num);
    reg_tcont_to_cnt_grp_map = RU_FIELD_SET(0, HSP_TX_CFG, TCONT_TO_CNT_GRP_MAP, GRP_1_Q_NUM, reg_tcont_to_cnt_grp_map, grp_1_q_num);
    reg_tcont_to_cnt_grp_map = RU_FIELD_SET(0, HSP_TX_CFG, TCONT_TO_CNT_GRP_MAP, GRP_2_Q_NUM, reg_tcont_to_cnt_grp_map, grp_2_q_num);
    reg_tcont_to_cnt_grp_map = RU_FIELD_SET(0, HSP_TX_CFG, TCONT_TO_CNT_GRP_MAP, GRP_3_Q_NUM, reg_tcont_to_cnt_grp_map, grp_3_q_num);

    RU_REG_WRITE(0, HSP_TX_CFG, TCONT_TO_CNT_GRP_MAP, reg_tcont_to_cnt_grp_map);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_tcont_to_cnt_grp_map_get(uint8_t *grp_0_q_num, uint8_t *grp_1_q_num, uint8_t *grp_2_q_num, uint8_t *grp_3_q_num)
{
    uint32_t reg_tcont_to_cnt_grp_map;

#ifdef VALIDATE_PARMS
    if(!grp_0_q_num || !grp_1_q_num || !grp_2_q_num || !grp_3_q_num)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, TCONT_TO_CNT_GRP_MAP, reg_tcont_to_cnt_grp_map);

    *grp_0_q_num = RU_FIELD_GET(0, HSP_TX_CFG, TCONT_TO_CNT_GRP_MAP, GRP_0_Q_NUM, reg_tcont_to_cnt_grp_map);
    *grp_1_q_num = RU_FIELD_GET(0, HSP_TX_CFG, TCONT_TO_CNT_GRP_MAP, GRP_1_Q_NUM, reg_tcont_to_cnt_grp_map);
    *grp_2_q_num = RU_FIELD_GET(0, HSP_TX_CFG, TCONT_TO_CNT_GRP_MAP, GRP_2_Q_NUM, reg_tcont_to_cnt_grp_map);
    *grp_3_q_num = RU_FIELD_GET(0, HSP_TX_CFG, TCONT_TO_CNT_GRP_MAP, GRP_3_Q_NUM, reg_tcont_to_cnt_grp_map);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_plm_cfg_set(uint32_t plm_cfg_table, bdmf_boolean prsstnt, bdmf_boolean valid, bdmf_boolean sw_en, bdmf_boolean use_def)
{
    uint32_t reg_plm_cfg=0;

#ifdef VALIDATE_PARMS
    if((plm_cfg_table >= 3) ||
       (prsstnt >= _1BITS_MAX_VAL_) ||
       (valid >= _1BITS_MAX_VAL_) ||
       (sw_en >= _1BITS_MAX_VAL_) ||
       (use_def >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_plm_cfg = RU_FIELD_SET(0, HSP_TX_CFG, PLM_CFG, PRSSTNT, reg_plm_cfg, prsstnt);
    reg_plm_cfg = RU_FIELD_SET(0, HSP_TX_CFG, PLM_CFG, VALID, reg_plm_cfg, valid);
    reg_plm_cfg = RU_FIELD_SET(0, HSP_TX_CFG, PLM_CFG, SW_EN, reg_plm_cfg, sw_en);
    reg_plm_cfg = RU_FIELD_SET(0, HSP_TX_CFG, PLM_CFG, USE_DEF, reg_plm_cfg, use_def);

    RU_REG_RAM_WRITE(0, plm_cfg_table, HSP_TX_CFG, PLM_CFG, reg_plm_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_plm_cfg_get(uint32_t plm_cfg_table, bdmf_boolean *prsstnt, bdmf_boolean *valid, bdmf_boolean *sw_en, bdmf_boolean *use_def)
{
    uint32_t reg_plm_cfg;

#ifdef VALIDATE_PARMS
    if(!prsstnt || !valid || !sw_en || !use_def)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((plm_cfg_table >= 3))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, plm_cfg_table, HSP_TX_CFG, PLM_CFG, reg_plm_cfg);

    *prsstnt = RU_FIELD_GET(0, HSP_TX_CFG, PLM_CFG, PRSSTNT, reg_plm_cfg);
    *valid = RU_FIELD_GET(0, HSP_TX_CFG, PLM_CFG, VALID, reg_plm_cfg);
    *sw_en = RU_FIELD_GET(0, HSP_TX_CFG, PLM_CFG, SW_EN, reg_plm_cfg);
    *use_def = RU_FIELD_GET(0, HSP_TX_CFG, PLM_CFG, USE_DEF, reg_plm_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_rogue_onu_ctrl_set(bdmf_boolean rogue_level_clr, bdmf_boolean rogue_diff_clr, bdmf_boolean rogue_dv_sel)
{
    uint32_t reg_rogue_onu_ctrl=0;

#ifdef VALIDATE_PARMS
    if((rogue_level_clr >= _1BITS_MAX_VAL_) ||
       (rogue_diff_clr >= _1BITS_MAX_VAL_) ||
       (rogue_dv_sel >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_rogue_onu_ctrl = RU_FIELD_SET(0, HSP_TX_CFG, ROGUE_ONU_CTRL, ROGUE_LEVEL_CLR, reg_rogue_onu_ctrl, rogue_level_clr);
    reg_rogue_onu_ctrl = RU_FIELD_SET(0, HSP_TX_CFG, ROGUE_ONU_CTRL, ROGUE_DIFF_CLR, reg_rogue_onu_ctrl, rogue_diff_clr);
    reg_rogue_onu_ctrl = RU_FIELD_SET(0, HSP_TX_CFG, ROGUE_ONU_CTRL, ROGUE_DV_SEL, reg_rogue_onu_ctrl, rogue_dv_sel);

    RU_REG_WRITE(0, HSP_TX_CFG, ROGUE_ONU_CTRL, reg_rogue_onu_ctrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_rogue_onu_ctrl_get(bdmf_boolean *rogue_level_clr, bdmf_boolean *rogue_diff_clr, bdmf_boolean *rogue_dv_sel)
{
    uint32_t reg_rogue_onu_ctrl;

#ifdef VALIDATE_PARMS
    if(!rogue_level_clr || !rogue_diff_clr || !rogue_dv_sel)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, ROGUE_ONU_CTRL, reg_rogue_onu_ctrl);

    *rogue_level_clr = RU_FIELD_GET(0, HSP_TX_CFG, ROGUE_ONU_CTRL, ROGUE_LEVEL_CLR, reg_rogue_onu_ctrl);
    *rogue_diff_clr = RU_FIELD_GET(0, HSP_TX_CFG, ROGUE_ONU_CTRL, ROGUE_DIFF_CLR, reg_rogue_onu_ctrl);
    *rogue_dv_sel = RU_FIELD_GET(0, HSP_TX_CFG, ROGUE_ONU_CTRL, ROGUE_DV_SEL, reg_rogue_onu_ctrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_rogue_level_time_set(uint32_t window_size)
{
    uint32_t reg_rogue_level_time=0;

#ifdef VALIDATE_PARMS
#endif

    reg_rogue_level_time = RU_FIELD_SET(0, HSP_TX_CFG, ROGUE_LEVEL_TIME, WINDOW_SIZE, reg_rogue_level_time, window_size);

    RU_REG_WRITE(0, HSP_TX_CFG, ROGUE_LEVEL_TIME, reg_rogue_level_time);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_rogue_level_time_get(uint32_t *window_size)
{
    uint32_t reg_rogue_level_time;

#ifdef VALIDATE_PARMS
    if(!window_size)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, ROGUE_LEVEL_TIME, reg_rogue_level_time);

    *window_size = RU_FIELD_GET(0, HSP_TX_CFG, ROGUE_LEVEL_TIME, WINDOW_SIZE, reg_rogue_level_time);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_rogue_diff_time_set(uint16_t window_size)
{
    uint32_t reg_rogue_diff_time=0;

#ifdef VALIDATE_PARMS
    if((window_size >= _10BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_rogue_diff_time = RU_FIELD_SET(0, HSP_TX_CFG, ROGUE_DIFF_TIME, WINDOW_SIZE, reg_rogue_diff_time, window_size);

    RU_REG_WRITE(0, HSP_TX_CFG, ROGUE_DIFF_TIME, reg_rogue_diff_time);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_rogue_diff_time_get(uint16_t *window_size)
{
    uint32_t reg_rogue_diff_time;

#ifdef VALIDATE_PARMS
    if(!window_size)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, ROGUE_DIFF_TIME, reg_rogue_diff_time);

    *window_size = RU_FIELD_GET(0, HSP_TX_CFG, ROGUE_DIFF_TIME, WINDOW_SIZE, reg_rogue_diff_time);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_xgem_hdr_opt_set(uint32_t value)
{
    uint32_t reg_xgem_hdr_opt=0;

#ifdef VALIDATE_PARMS
    if((value >= _18BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xgem_hdr_opt = RU_FIELD_SET(0, HSP_TX_CFG, XGEM_HDR_OPT, VALUE, reg_xgem_hdr_opt, value);

    RU_REG_WRITE(0, HSP_TX_CFG, XGEM_HDR_OPT, reg_xgem_hdr_opt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_xgem_hdr_opt_get(uint32_t *value)
{
    uint32_t reg_xgem_hdr_opt;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, XGEM_HDR_OPT, reg_xgem_hdr_opt);

    *value = RU_FIELD_GET(0, HSP_TX_CFG, XGEM_HDR_OPT, VALUE, reg_xgem_hdr_opt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_plm_0_stat_get(hsp_tx_cfg_plm_0_stat *plm_0_stat)
{
    uint32_t reg_plm_0_stat;

#ifdef VALIDATE_PARMS
    if(!plm_0_stat)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, PLM_0_STAT, reg_plm_0_stat);

    plm_0_stat->occupy = RU_FIELD_GET(0, HSP_TX_CFG, PLM_0_STAT, OCCUPY, reg_plm_0_stat);
    plm_0_stat->rd_adr = RU_FIELD_GET(0, HSP_TX_CFG, PLM_0_STAT, RD_ADR, reg_plm_0_stat);
    plm_0_stat->wr_adr = RU_FIELD_GET(0, HSP_TX_CFG, PLM_0_STAT, WR_ADR, reg_plm_0_stat);
    plm_0_stat->af = RU_FIELD_GET(0, HSP_TX_CFG, PLM_0_STAT, AF, reg_plm_0_stat);
    plm_0_stat->f = RU_FIELD_GET(0, HSP_TX_CFG, PLM_0_STAT, F, reg_plm_0_stat);
    plm_0_stat->ae = RU_FIELD_GET(0, HSP_TX_CFG, PLM_0_STAT, AE, reg_plm_0_stat);
    plm_0_stat->e = RU_FIELD_GET(0, HSP_TX_CFG, PLM_0_STAT, E, reg_plm_0_stat);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_line_rate_set(uint8_t value)
{
    uint32_t reg_line_rate=0;

#ifdef VALIDATE_PARMS
    if((value >= _2BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_line_rate = RU_FIELD_SET(0, HSP_TX_CFG, LINE_RATE, VALUE, reg_line_rate, value);

    RU_REG_WRITE(0, HSP_TX_CFG, LINE_RATE, reg_line_rate);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_line_rate_get(uint8_t *value)
{
    uint32_t reg_line_rate;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, LINE_RATE, reg_line_rate);

    *value = RU_FIELD_GET(0, HSP_TX_CFG, LINE_RATE, VALUE, reg_line_rate);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_start_offset_set(uint16_t value)
{
    uint32_t reg_start_offset=0;

#ifdef VALIDATE_PARMS
#endif

    reg_start_offset = RU_FIELD_SET(0, HSP_TX_CFG, START_OFFSET, VALUE, reg_start_offset, value);

    RU_REG_WRITE(0, HSP_TX_CFG, START_OFFSET, reg_start_offset);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_start_offset_get(uint16_t *value)
{
    uint32_t reg_start_offset;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, START_OFFSET, reg_start_offset);

    *value = RU_FIELD_GET(0, HSP_TX_CFG, START_OFFSET, VALUE, reg_start_offset);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_frame_length_minus_1_set(uint32_t value)
{
    uint32_t reg_frame_length_minus_1=0;

#ifdef VALIDATE_PARMS
    if((value >= _18BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_frame_length_minus_1 = RU_FIELD_SET(0, HSP_TX_CFG, FRAME_LENGTH_MINUS_1, VALUE, reg_frame_length_minus_1, value);

    RU_REG_WRITE(0, HSP_TX_CFG, FRAME_LENGTH_MINUS_1, reg_frame_length_minus_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_frame_length_minus_1_get(uint32_t *value)
{
    uint32_t reg_frame_length_minus_1;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, FRAME_LENGTH_MINUS_1, reg_frame_length_minus_1);

    *value = RU_FIELD_GET(0, HSP_TX_CFG, FRAME_LENGTH_MINUS_1, VALUE, reg_frame_length_minus_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_idle_xgem_pyld_len_set(uint16_t value)
{
    uint32_t reg_idle_xgem_pyld_len=0;

#ifdef VALIDATE_PARMS
    if((value >= _12BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_idle_xgem_pyld_len = RU_FIELD_SET(0, HSP_TX_CFG, IDLE_XGEM_PYLD_LEN, VALUE, reg_idle_xgem_pyld_len, value);

    RU_REG_WRITE(0, HSP_TX_CFG, IDLE_XGEM_PYLD_LEN, reg_idle_xgem_pyld_len);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_idle_xgem_pyld_len_get(uint16_t *value)
{
    uint32_t reg_idle_xgem_pyld_len;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, IDLE_XGEM_PYLD_LEN, reg_idle_xgem_pyld_len);

    *value = RU_FIELD_GET(0, HSP_TX_CFG, IDLE_XGEM_PYLD_LEN, VALUE, reg_idle_xgem_pyld_len);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_af_err_filt_set(const hsp_tx_cfg_af_err_filt *af_err_filt)
{
    uint32_t reg_af_err_filt=0;

#ifdef VALIDATE_PARMS
    if(!af_err_filt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((af_err_filt->big_brst_filt_en >= _1BITS_MAX_VAL_) ||
       (af_err_filt->big_grnt_filt_en >= _1BITS_MAX_VAL_) ||
       (af_err_filt->too_many_accs_filt_en >= _1BITS_MAX_VAL_) ||
       (af_err_filt->not_first_accs_plm_filt_en >= _1BITS_MAX_VAL_) ||
       (af_err_filt->late_accs_filt_en >= _1BITS_MAX_VAL_) ||
       (af_err_filt->wrng_gnt_size_filt_en >= _1BITS_MAX_VAL_) ||
       (af_err_filt->prof_filt_en >= _1BITS_MAX_VAL_) ||
       (af_err_filt->trim_too_big_grnt_en >= _1BITS_MAX_VAL_) ||
       (af_err_filt->start_time_filt_en >= _1BITS_MAX_VAL_) ||
       (af_err_filt->hsp_acc_gt_1p5frame_flt_en >= _1BITS_MAX_VAL_) ||
       (af_err_filt->too_many_frm_accs_filt_en >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_af_err_filt = RU_FIELD_SET(0, HSP_TX_CFG, AF_ERR_FILT, BIG_BRST_FILT_EN, reg_af_err_filt, af_err_filt->big_brst_filt_en);
    reg_af_err_filt = RU_FIELD_SET(0, HSP_TX_CFG, AF_ERR_FILT, BIG_GRNT_FILT_EN, reg_af_err_filt, af_err_filt->big_grnt_filt_en);
    reg_af_err_filt = RU_FIELD_SET(0, HSP_TX_CFG, AF_ERR_FILT, TOO_MANY_ACCS_FILT_EN, reg_af_err_filt, af_err_filt->too_many_accs_filt_en);
    reg_af_err_filt = RU_FIELD_SET(0, HSP_TX_CFG, AF_ERR_FILT, NOT_FIRST_ACCS_PLM_FILT_EN, reg_af_err_filt, af_err_filt->not_first_accs_plm_filt_en);
    reg_af_err_filt = RU_FIELD_SET(0, HSP_TX_CFG, AF_ERR_FILT, LATE_ACCS_FILT_EN, reg_af_err_filt, af_err_filt->late_accs_filt_en);
    reg_af_err_filt = RU_FIELD_SET(0, HSP_TX_CFG, AF_ERR_FILT, WRNG_GNT_SIZE_FILT_EN, reg_af_err_filt, af_err_filt->wrng_gnt_size_filt_en);
    reg_af_err_filt = RU_FIELD_SET(0, HSP_TX_CFG, AF_ERR_FILT, PROF_FILT_EN, reg_af_err_filt, af_err_filt->prof_filt_en);
    reg_af_err_filt = RU_FIELD_SET(0, HSP_TX_CFG, AF_ERR_FILT, TRIM_TOO_BIG_GRNT_EN, reg_af_err_filt, af_err_filt->trim_too_big_grnt_en);
    reg_af_err_filt = RU_FIELD_SET(0, HSP_TX_CFG, AF_ERR_FILT, START_TIME_FILT_EN, reg_af_err_filt, af_err_filt->start_time_filt_en);
    reg_af_err_filt = RU_FIELD_SET(0, HSP_TX_CFG, AF_ERR_FILT, HSP_ACC_GT_1P5FRAME_FLT_EN, reg_af_err_filt, af_err_filt->hsp_acc_gt_1p5frame_flt_en);
    reg_af_err_filt = RU_FIELD_SET(0, HSP_TX_CFG, AF_ERR_FILT, TOO_MANY_FRM_ACCS_FILT_EN, reg_af_err_filt, af_err_filt->too_many_frm_accs_filt_en);

    RU_REG_WRITE(0, HSP_TX_CFG, AF_ERR_FILT, reg_af_err_filt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_af_err_filt_get(hsp_tx_cfg_af_err_filt *af_err_filt)
{
    uint32_t reg_af_err_filt;

#ifdef VALIDATE_PARMS
    if(!af_err_filt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, AF_ERR_FILT, reg_af_err_filt);

    af_err_filt->big_brst_filt_en = RU_FIELD_GET(0, HSP_TX_CFG, AF_ERR_FILT, BIG_BRST_FILT_EN, reg_af_err_filt);
    af_err_filt->big_grnt_filt_en = RU_FIELD_GET(0, HSP_TX_CFG, AF_ERR_FILT, BIG_GRNT_FILT_EN, reg_af_err_filt);
    af_err_filt->too_many_accs_filt_en = RU_FIELD_GET(0, HSP_TX_CFG, AF_ERR_FILT, TOO_MANY_ACCS_FILT_EN, reg_af_err_filt);
    af_err_filt->not_first_accs_plm_filt_en = RU_FIELD_GET(0, HSP_TX_CFG, AF_ERR_FILT, NOT_FIRST_ACCS_PLM_FILT_EN, reg_af_err_filt);
    af_err_filt->late_accs_filt_en = RU_FIELD_GET(0, HSP_TX_CFG, AF_ERR_FILT, LATE_ACCS_FILT_EN, reg_af_err_filt);
    af_err_filt->wrng_gnt_size_filt_en = RU_FIELD_GET(0, HSP_TX_CFG, AF_ERR_FILT, WRNG_GNT_SIZE_FILT_EN, reg_af_err_filt);
    af_err_filt->prof_filt_en = RU_FIELD_GET(0, HSP_TX_CFG, AF_ERR_FILT, PROF_FILT_EN, reg_af_err_filt);
    af_err_filt->trim_too_big_grnt_en = RU_FIELD_GET(0, HSP_TX_CFG, AF_ERR_FILT, TRIM_TOO_BIG_GRNT_EN, reg_af_err_filt);
    af_err_filt->start_time_filt_en = RU_FIELD_GET(0, HSP_TX_CFG, AF_ERR_FILT, START_TIME_FILT_EN, reg_af_err_filt);
    af_err_filt->hsp_acc_gt_1p5frame_flt_en = RU_FIELD_GET(0, HSP_TX_CFG, AF_ERR_FILT, HSP_ACC_GT_1P5FRAME_FLT_EN, reg_af_err_filt);
    af_err_filt->too_many_frm_accs_filt_en = RU_FIELD_GET(0, HSP_TX_CFG, AF_ERR_FILT, TOO_MANY_FRM_ACCS_FILT_EN, reg_af_err_filt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_dying_gasp_set(bdmf_boolean dg)
{
    uint32_t reg_dying_gasp=0;

#ifdef VALIDATE_PARMS
    if((dg >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dying_gasp = RU_FIELD_SET(0, HSP_TX_CFG, DYING_GASP, DG, reg_dying_gasp, dg);

    RU_REG_WRITE(0, HSP_TX_CFG, DYING_GASP, reg_dying_gasp);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_dying_gasp_get(bdmf_boolean *dg)
{
    uint32_t reg_dying_gasp;

#ifdef VALIDATE_PARMS
    if(!dg)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, DYING_GASP, reg_dying_gasp);

    *dg = RU_FIELD_GET(0, HSP_TX_CFG, DYING_GASP, DG, reg_dying_gasp);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_fragmentation_disable_set(bdmf_boolean frgment_dis)
{
    uint32_t reg_fragmentation_disable=0;

#ifdef VALIDATE_PARMS
    if((frgment_dis >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_fragmentation_disable = RU_FIELD_SET(0, HSP_TX_CFG, FRAGMENTATION_DISABLE, FRGMENT_DIS, reg_fragmentation_disable, frgment_dis);

    RU_REG_WRITE(0, HSP_TX_CFG, FRAGMENTATION_DISABLE, reg_fragmentation_disable);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_fragmentation_disable_get(bdmf_boolean *frgment_dis)
{
    uint32_t reg_fragmentation_disable;

#ifdef VALIDATE_PARMS
    if(!frgment_dis)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, FRAGMENTATION_DISABLE, reg_fragmentation_disable);

    *frgment_dis = RU_FIELD_GET(0, HSP_TX_CFG, FRAGMENTATION_DISABLE, FRGMENT_DIS, reg_fragmentation_disable);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_xgtc_header_ind_7_2_set(bdmf_boolean cross_alloc_id, uint8_t bits_7_2)
{
    uint32_t reg_xgtc_header_ind_7_2=0;

#ifdef VALIDATE_PARMS
    if((cross_alloc_id >= _1BITS_MAX_VAL_) ||
       (bits_7_2 >= _6BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xgtc_header_ind_7_2 = RU_FIELD_SET(0, HSP_TX_CFG, XGTC_HEADER_IND_7_2, CROSS_ALLOC_ID, reg_xgtc_header_ind_7_2, cross_alloc_id);
    reg_xgtc_header_ind_7_2 = RU_FIELD_SET(0, HSP_TX_CFG, XGTC_HEADER_IND_7_2, BITS_7_2, reg_xgtc_header_ind_7_2, bits_7_2);

    RU_REG_WRITE(0, HSP_TX_CFG, XGTC_HEADER_IND_7_2, reg_xgtc_header_ind_7_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_xgtc_header_ind_7_2_get(bdmf_boolean *cross_alloc_id, uint8_t *bits_7_2)
{
    uint32_t reg_xgtc_header_ind_7_2;

#ifdef VALIDATE_PARMS
    if(!cross_alloc_id || !bits_7_2)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, XGTC_HEADER_IND_7_2, reg_xgtc_header_ind_7_2);

    *cross_alloc_id = RU_FIELD_GET(0, HSP_TX_CFG, XGTC_HEADER_IND_7_2, CROSS_ALLOC_ID, reg_xgtc_header_ind_7_2);
    *bits_7_2 = RU_FIELD_GET(0, HSP_TX_CFG, XGTC_HEADER_IND_7_2, BITS_7_2, reg_xgtc_header_ind_7_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_dbr_flsh_31_0_set(const hsp_tx_cfg_dbr_flsh_31_0 *dbr_flsh_31_0)
{
    uint32_t reg_dbr_flsh_31_0=0;

#ifdef VALIDATE_PARMS
    if(!dbr_flsh_31_0)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((dbr_flsh_31_0->tcont_0_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_31_0->tcont_1_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_31_0->tcont_2_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_31_0->tcont_3_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_31_0->tcont_4_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_31_0->tcont_5_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_31_0->tcont_6_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_31_0->tcont_7_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_31_0->tcont_8_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_31_0->tcont_9_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_31_0->tcont_10_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_31_0->tcont_11_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_31_0->tcont_12_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_31_0->tcont_13_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_31_0->tcont_14_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_31_0->tcont_15_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_31_0->tcont_16_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_31_0->tcont_17_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_31_0->tcont_18_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_31_0->tcont_19_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_31_0->tcont_20_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_31_0->tcont_21_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_31_0->tcont_22_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_31_0->tcont_23_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_31_0->tcont_24_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_31_0->tcont_25_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_31_0->tcont_26_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_31_0->tcont_27_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_31_0->tcont_28_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_31_0->tcont_29_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_31_0->tcont_30_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_31_0->tcont_31_dbr_cnt_flush >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_0_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_0_dbr_cnt_flush);
    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_1_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_1_dbr_cnt_flush);
    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_2_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_2_dbr_cnt_flush);
    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_3_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_3_dbr_cnt_flush);
    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_4_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_4_dbr_cnt_flush);
    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_5_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_5_dbr_cnt_flush);
    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_6_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_6_dbr_cnt_flush);
    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_7_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_7_dbr_cnt_flush);
    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_8_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_8_dbr_cnt_flush);
    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_9_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_9_dbr_cnt_flush);
    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_10_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_10_dbr_cnt_flush);
    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_11_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_11_dbr_cnt_flush);
    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_12_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_12_dbr_cnt_flush);
    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_13_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_13_dbr_cnt_flush);
    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_14_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_14_dbr_cnt_flush);
    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_15_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_15_dbr_cnt_flush);
    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_16_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_16_dbr_cnt_flush);
    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_17_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_17_dbr_cnt_flush);
    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_18_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_18_dbr_cnt_flush);
    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_19_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_19_dbr_cnt_flush);
    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_20_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_20_dbr_cnt_flush);
    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_21_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_21_dbr_cnt_flush);
    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_22_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_22_dbr_cnt_flush);
    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_23_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_23_dbr_cnt_flush);
    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_24_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_24_dbr_cnt_flush);
    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_25_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_25_dbr_cnt_flush);
    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_26_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_26_dbr_cnt_flush);
    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_27_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_27_dbr_cnt_flush);
    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_28_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_28_dbr_cnt_flush);
    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_29_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_29_dbr_cnt_flush);
    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_30_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_30_dbr_cnt_flush);
    reg_dbr_flsh_31_0 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_31_DBR_CNT_FLUSH, reg_dbr_flsh_31_0, dbr_flsh_31_0->tcont_31_dbr_cnt_flush);

    RU_REG_WRITE(0, HSP_TX_CFG, DBR_FLSH_31_0, reg_dbr_flsh_31_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_dbr_flsh_31_0_get(hsp_tx_cfg_dbr_flsh_31_0 *dbr_flsh_31_0)
{
    uint32_t reg_dbr_flsh_31_0;

#ifdef VALIDATE_PARMS
    if(!dbr_flsh_31_0)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, DBR_FLSH_31_0, reg_dbr_flsh_31_0);

    dbr_flsh_31_0->tcont_0_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_0_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);
    dbr_flsh_31_0->tcont_1_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_1_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);
    dbr_flsh_31_0->tcont_2_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_2_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);
    dbr_flsh_31_0->tcont_3_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_3_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);
    dbr_flsh_31_0->tcont_4_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_4_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);
    dbr_flsh_31_0->tcont_5_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_5_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);
    dbr_flsh_31_0->tcont_6_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_6_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);
    dbr_flsh_31_0->tcont_7_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_7_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);
    dbr_flsh_31_0->tcont_8_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_8_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);
    dbr_flsh_31_0->tcont_9_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_9_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);
    dbr_flsh_31_0->tcont_10_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_10_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);
    dbr_flsh_31_0->tcont_11_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_11_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);
    dbr_flsh_31_0->tcont_12_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_12_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);
    dbr_flsh_31_0->tcont_13_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_13_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);
    dbr_flsh_31_0->tcont_14_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_14_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);
    dbr_flsh_31_0->tcont_15_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_15_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);
    dbr_flsh_31_0->tcont_16_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_16_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);
    dbr_flsh_31_0->tcont_17_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_17_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);
    dbr_flsh_31_0->tcont_18_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_18_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);
    dbr_flsh_31_0->tcont_19_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_19_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);
    dbr_flsh_31_0->tcont_20_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_20_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);
    dbr_flsh_31_0->tcont_21_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_21_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);
    dbr_flsh_31_0->tcont_22_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_22_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);
    dbr_flsh_31_0->tcont_23_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_23_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);
    dbr_flsh_31_0->tcont_24_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_24_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);
    dbr_flsh_31_0->tcont_25_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_25_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);
    dbr_flsh_31_0->tcont_26_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_26_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);
    dbr_flsh_31_0->tcont_27_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_27_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);
    dbr_flsh_31_0->tcont_28_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_28_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);
    dbr_flsh_31_0->tcont_29_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_29_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);
    dbr_flsh_31_0->tcont_30_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_30_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);
    dbr_flsh_31_0->tcont_31_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_31_0, TCONT_31_DBR_CNT_FLUSH, reg_dbr_flsh_31_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_dbr_flsh_39_32_set(const hsp_tx_cfg_dbr_flsh_39_32 *dbr_flsh_39_32)
{
    uint32_t reg_dbr_flsh_39_32=0;

#ifdef VALIDATE_PARMS
    if(!dbr_flsh_39_32)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((dbr_flsh_39_32->tcont_32_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_39_32->tcont_33_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_39_32->tcont_34_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_39_32->tcont_35_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_39_32->tcont_36_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_39_32->tcont_37_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_39_32->tcont_38_dbr_cnt_flush >= _1BITS_MAX_VAL_) ||
       (dbr_flsh_39_32->tcont_39_dbr_cnt_flush >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dbr_flsh_39_32 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_39_32, TCONT_32_DBR_CNT_FLUSH, reg_dbr_flsh_39_32, dbr_flsh_39_32->tcont_32_dbr_cnt_flush);
    reg_dbr_flsh_39_32 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_39_32, TCONT_33_DBR_CNT_FLUSH, reg_dbr_flsh_39_32, dbr_flsh_39_32->tcont_33_dbr_cnt_flush);
    reg_dbr_flsh_39_32 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_39_32, TCONT_34_DBR_CNT_FLUSH, reg_dbr_flsh_39_32, dbr_flsh_39_32->tcont_34_dbr_cnt_flush);
    reg_dbr_flsh_39_32 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_39_32, TCONT_35_DBR_CNT_FLUSH, reg_dbr_flsh_39_32, dbr_flsh_39_32->tcont_35_dbr_cnt_flush);
    reg_dbr_flsh_39_32 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_39_32, TCONT_36_DBR_CNT_FLUSH, reg_dbr_flsh_39_32, dbr_flsh_39_32->tcont_36_dbr_cnt_flush);
    reg_dbr_flsh_39_32 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_39_32, TCONT_37_DBR_CNT_FLUSH, reg_dbr_flsh_39_32, dbr_flsh_39_32->tcont_37_dbr_cnt_flush);
    reg_dbr_flsh_39_32 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_39_32, TCONT_38_DBR_CNT_FLUSH, reg_dbr_flsh_39_32, dbr_flsh_39_32->tcont_38_dbr_cnt_flush);
    reg_dbr_flsh_39_32 = RU_FIELD_SET(0, HSP_TX_CFG, DBR_FLSH_39_32, TCONT_39_DBR_CNT_FLUSH, reg_dbr_flsh_39_32, dbr_flsh_39_32->tcont_39_dbr_cnt_flush);

    RU_REG_WRITE(0, HSP_TX_CFG, DBR_FLSH_39_32, reg_dbr_flsh_39_32);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_dbr_flsh_39_32_get(hsp_tx_cfg_dbr_flsh_39_32 *dbr_flsh_39_32)
{
    uint32_t reg_dbr_flsh_39_32;

#ifdef VALIDATE_PARMS
    if(!dbr_flsh_39_32)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, DBR_FLSH_39_32, reg_dbr_flsh_39_32);

    dbr_flsh_39_32->tcont_32_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_39_32, TCONT_32_DBR_CNT_FLUSH, reg_dbr_flsh_39_32);
    dbr_flsh_39_32->tcont_33_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_39_32, TCONT_33_DBR_CNT_FLUSH, reg_dbr_flsh_39_32);
    dbr_flsh_39_32->tcont_34_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_39_32, TCONT_34_DBR_CNT_FLUSH, reg_dbr_flsh_39_32);
    dbr_flsh_39_32->tcont_35_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_39_32, TCONT_35_DBR_CNT_FLUSH, reg_dbr_flsh_39_32);
    dbr_flsh_39_32->tcont_36_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_39_32, TCONT_36_DBR_CNT_FLUSH, reg_dbr_flsh_39_32);
    dbr_flsh_39_32->tcont_37_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_39_32, TCONT_37_DBR_CNT_FLUSH, reg_dbr_flsh_39_32);
    dbr_flsh_39_32->tcont_38_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_39_32, TCONT_38_DBR_CNT_FLUSH, reg_dbr_flsh_39_32);
    dbr_flsh_39_32->tcont_39_dbr_cnt_flush = RU_FIELD_GET(0, HSP_TX_CFG, DBR_FLSH_39_32, TCONT_39_DBR_CNT_FLUSH, reg_dbr_flsh_39_32);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_nxt_hsp_fec_set(uint16_t sfc, uint8_t nxt_fec_type)
{
    uint32_t reg_nxt_hsp_fec=0;

#ifdef VALIDATE_PARMS
    if((nxt_fec_type >= _5BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_nxt_hsp_fec = RU_FIELD_SET(0, HSP_TX_CFG, NXT_HSP_FEC, SFC, reg_nxt_hsp_fec, sfc);
    reg_nxt_hsp_fec = RU_FIELD_SET(0, HSP_TX_CFG, NXT_HSP_FEC, NXT_FEC_TYPE, reg_nxt_hsp_fec, nxt_fec_type);

    RU_REG_WRITE(0, HSP_TX_CFG, NXT_HSP_FEC, reg_nxt_hsp_fec);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_nxt_hsp_fec_get(uint16_t *sfc, uint8_t *nxt_fec_type)
{
    uint32_t reg_nxt_hsp_fec;

#ifdef VALIDATE_PARMS
    if(!sfc || !nxt_fec_type)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, NXT_HSP_FEC, reg_nxt_hsp_fec);

    *sfc = RU_FIELD_GET(0, HSP_TX_CFG, NXT_HSP_FEC, SFC, reg_nxt_hsp_fec);
    *nxt_fec_type = RU_FIELD_GET(0, HSP_TX_CFG, NXT_HSP_FEC, NXT_FEC_TYPE, reg_nxt_hsp_fec);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_cur_hsp_fec_set(uint8_t fec_type)
{
    uint32_t reg_cur_hsp_fec=0;

#ifdef VALIDATE_PARMS
    if((fec_type >= _5BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_cur_hsp_fec = RU_FIELD_SET(0, HSP_TX_CFG, CUR_HSP_FEC, FEC_TYPE, reg_cur_hsp_fec, fec_type);

    RU_REG_WRITE(0, HSP_TX_CFG, CUR_HSP_FEC, reg_cur_hsp_fec);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_cur_hsp_fec_get(uint8_t *fec_type)
{
    uint32_t reg_cur_hsp_fec;

#ifdef VALIDATE_PARMS
    if(!fec_type)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, CUR_HSP_FEC, reg_cur_hsp_fec);

    *fec_type = RU_FIELD_GET(0, HSP_TX_CFG, CUR_HSP_FEC, FEC_TYPE, reg_cur_hsp_fec);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_bw_map_11_set(uint32_t value)
{
    uint32_t reg_bw_map_11=0;

#ifdef VALIDATE_PARMS
    if((value >= _18BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_bw_map_11 = RU_FIELD_SET(0, HSP_TX_CFG, BW_MAP_11, VALUE, reg_bw_map_11, value);

    RU_REG_WRITE(0, HSP_TX_CFG, BW_MAP_11, reg_bw_map_11);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_bw_map_11_get(uint32_t *value)
{
    uint32_t reg_bw_map_11;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, BW_MAP_11, reg_bw_map_11);

    *value = RU_FIELD_GET(0, HSP_TX_CFG, BW_MAP_11, VALUE, reg_bw_map_11);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_tcont_25g_set(uint8_t first_25g_tcont, uint8_t second_25g_tcont)
{
    uint32_t reg_tcont_25g=0;

#ifdef VALIDATE_PARMS
    if((first_25g_tcont >= _6BITS_MAX_VAL_) ||
       (second_25g_tcont >= _6BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_tcont_25g = RU_FIELD_SET(0, HSP_TX_CFG, TCONT_25G, FIRST_25G_TCONT, reg_tcont_25g, first_25g_tcont);
    reg_tcont_25g = RU_FIELD_SET(0, HSP_TX_CFG, TCONT_25G, SECOND_25G_TCONT, reg_tcont_25g, second_25g_tcont);

    RU_REG_WRITE(0, HSP_TX_CFG, TCONT_25G, reg_tcont_25g);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_cfg_tcont_25g_get(uint8_t *first_25g_tcont, uint8_t *second_25g_tcont)
{
    uint32_t reg_tcont_25g;

#ifdef VALIDATE_PARMS
    if(!first_25g_tcont || !second_25g_tcont)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_CFG, TCONT_25G, reg_tcont_25g);

    *first_25g_tcont = RU_FIELD_GET(0, HSP_TX_CFG, TCONT_25G, FIRST_25G_TCONT, reg_tcont_25g);
    *second_25g_tcont = RU_FIELD_GET(0, HSP_TX_CFG, TCONT_25G, SECOND_25G_TCONT, reg_tcont_25g);

    return BDMF_ERR_OK;
}

