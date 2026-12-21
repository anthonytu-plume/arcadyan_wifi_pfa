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
#include "hsp_rx_gen.h"

bdmf_error_t ag_drv_hsp_rx_gen_rcvrstat_get(bdmf_boolean *frame_sync_state, bdmf_boolean *xgem_sync_state, bdmf_boolean *ponid_consist_state, bdmf_boolean *fwi_state)
{
    uint32_t reg_rcvrstat;

#ifdef VALIDATE_PARMS
    if(!frame_sync_state || !xgem_sync_state || !ponid_consist_state || !fwi_state)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_GEN, RCVRSTAT, reg_rcvrstat);

    *frame_sync_state = RU_FIELD_GET(0, HSP_RX_GEN, RCVRSTAT, FRAME_SYNC_STATE, reg_rcvrstat);
    *xgem_sync_state = RU_FIELD_GET(0, HSP_RX_GEN, RCVRSTAT, XGEM_SYNC_STATE, reg_rcvrstat);
    *ponid_consist_state = RU_FIELD_GET(0, HSP_RX_GEN, RCVRSTAT, PONID_CONSIST_STATE, reg_rcvrstat);
    *fwi_state = RU_FIELD_GET(0, HSP_RX_GEN, RCVRSTAT, FWI_STATE, reg_rcvrstat);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_gen_rcvrcfg_set(const hsp_rx_gen_rcvrcfg *rcvrcfg)
{
    uint32_t reg_rcvrcfg=0;

#ifdef VALIDATE_PARMS
    if(!rcvrcfg)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((rcvrcfg->rx_enable >= _1BITS_MAX_VAL_) ||
       (rcvrcfg->desc_disable >= _1BITS_MAX_VAL_) ||
       (rcvrcfg->mac_mode >= _2BITS_MAX_VAL_) ||
       (rcvrcfg->loopback_enable >= _1BITS_MAX_VAL_) ||
       (rcvrcfg->tmf_enable >= _1BITS_MAX_VAL_) ||
       (rcvrcfg->rx_data_invert >= _1BITS_MAX_VAL_) ||
       (rcvrcfg->k_8b10b >= _1BITS_MAX_VAL_) ||
       (rcvrcfg->mac_mode_hsp >= _2BITS_MAX_VAL_) ||
       (rcvrcfg->ldpc_flex_fec_hsp >= _5BITS_MAX_VAL_) ||
       (rcvrcfg->ldpc_flex_fec_msa >= _5BITS_MAX_VAL_) ||
       (rcvrcfg->aes_ifc_len >= _2BITS_MAX_VAL_) ||
       (rcvrcfg->aes_ifc_len_sel >= _1BITS_MAX_VAL_) ||
       (rcvrcfg->hsprx_allow_enhancements >= _1BITS_MAX_VAL_) ||
       (rcvrcfg->hsprx_disable_ngpon2 >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_rcvrcfg = RU_FIELD_SET(0, HSP_RX_GEN, RCVRCFG, RX_ENABLE, reg_rcvrcfg, rcvrcfg->rx_enable);
    reg_rcvrcfg = RU_FIELD_SET(0, HSP_RX_GEN, RCVRCFG, DESC_DISABLE, reg_rcvrcfg, rcvrcfg->desc_disable);
    reg_rcvrcfg = RU_FIELD_SET(0, HSP_RX_GEN, RCVRCFG, MAC_MODE, reg_rcvrcfg, rcvrcfg->mac_mode);
    reg_rcvrcfg = RU_FIELD_SET(0, HSP_RX_GEN, RCVRCFG, LOOPBACK_ENABLE, reg_rcvrcfg, rcvrcfg->loopback_enable);
    reg_rcvrcfg = RU_FIELD_SET(0, HSP_RX_GEN, RCVRCFG, TMF_ENABLE, reg_rcvrcfg, rcvrcfg->tmf_enable);
    reg_rcvrcfg = RU_FIELD_SET(0, HSP_RX_GEN, RCVRCFG, RX_DATA_INVERT, reg_rcvrcfg, rcvrcfg->rx_data_invert);
    reg_rcvrcfg = RU_FIELD_SET(0, HSP_RX_GEN, RCVRCFG, K_8B10B, reg_rcvrcfg, rcvrcfg->k_8b10b);
    reg_rcvrcfg = RU_FIELD_SET(0, HSP_RX_GEN, RCVRCFG, MAC_MODE_HSP, reg_rcvrcfg, rcvrcfg->mac_mode_hsp);
    reg_rcvrcfg = RU_FIELD_SET(0, HSP_RX_GEN, RCVRCFG, LDPC_FLEX_FEC_HSP, reg_rcvrcfg, rcvrcfg->ldpc_flex_fec_hsp);
    reg_rcvrcfg = RU_FIELD_SET(0, HSP_RX_GEN, RCVRCFG, LDPC_FLEX_FEC_MSA, reg_rcvrcfg, rcvrcfg->ldpc_flex_fec_msa);
    reg_rcvrcfg = RU_FIELD_SET(0, HSP_RX_GEN, RCVRCFG, AES_IFC_LEN, reg_rcvrcfg, rcvrcfg->aes_ifc_len);
    reg_rcvrcfg = RU_FIELD_SET(0, HSP_RX_GEN, RCVRCFG, AES_IFC_LEN_SEL, reg_rcvrcfg, rcvrcfg->aes_ifc_len_sel);
    reg_rcvrcfg = RU_FIELD_SET(0, HSP_RX_GEN, RCVRCFG, HSPRX_ALLOW_ENHANCEMENTS, reg_rcvrcfg, rcvrcfg->hsprx_allow_enhancements);
    reg_rcvrcfg = RU_FIELD_SET(0, HSP_RX_GEN, RCVRCFG, HSPRX_DISABLE_NGPON2, reg_rcvrcfg, rcvrcfg->hsprx_disable_ngpon2);

    RU_REG_WRITE(0, HSP_RX_GEN, RCVRCFG, reg_rcvrcfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_gen_rcvrcfg_get(hsp_rx_gen_rcvrcfg *rcvrcfg)
{
    uint32_t reg_rcvrcfg;

#ifdef VALIDATE_PARMS
    if(!rcvrcfg)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_GEN, RCVRCFG, reg_rcvrcfg);

    rcvrcfg->rx_enable = RU_FIELD_GET(0, HSP_RX_GEN, RCVRCFG, RX_ENABLE, reg_rcvrcfg);
    rcvrcfg->desc_disable = RU_FIELD_GET(0, HSP_RX_GEN, RCVRCFG, DESC_DISABLE, reg_rcvrcfg);
    rcvrcfg->mac_mode = RU_FIELD_GET(0, HSP_RX_GEN, RCVRCFG, MAC_MODE, reg_rcvrcfg);
    rcvrcfg->loopback_enable = RU_FIELD_GET(0, HSP_RX_GEN, RCVRCFG, LOOPBACK_ENABLE, reg_rcvrcfg);
    rcvrcfg->tmf_enable = RU_FIELD_GET(0, HSP_RX_GEN, RCVRCFG, TMF_ENABLE, reg_rcvrcfg);
    rcvrcfg->rx_data_invert = RU_FIELD_GET(0, HSP_RX_GEN, RCVRCFG, RX_DATA_INVERT, reg_rcvrcfg);
    rcvrcfg->k_8b10b = RU_FIELD_GET(0, HSP_RX_GEN, RCVRCFG, K_8B10B, reg_rcvrcfg);
    rcvrcfg->mac_mode_hsp = RU_FIELD_GET(0, HSP_RX_GEN, RCVRCFG, MAC_MODE_HSP, reg_rcvrcfg);
    rcvrcfg->ldpc_flex_fec_hsp = RU_FIELD_GET(0, HSP_RX_GEN, RCVRCFG, LDPC_FLEX_FEC_HSP, reg_rcvrcfg);
    rcvrcfg->ldpc_flex_fec_msa = RU_FIELD_GET(0, HSP_RX_GEN, RCVRCFG, LDPC_FLEX_FEC_MSA, reg_rcvrcfg);
    rcvrcfg->aes_ifc_len = RU_FIELD_GET(0, HSP_RX_GEN, RCVRCFG, AES_IFC_LEN, reg_rcvrcfg);
    rcvrcfg->aes_ifc_len_sel = RU_FIELD_GET(0, HSP_RX_GEN, RCVRCFG, AES_IFC_LEN_SEL, reg_rcvrcfg);
    rcvrcfg->hsprx_allow_enhancements = RU_FIELD_GET(0, HSP_RX_GEN, RCVRCFG, HSPRX_ALLOW_ENHANCEMENTS, reg_rcvrcfg);
    rcvrcfg->hsprx_disable_ngpon2 = RU_FIELD_GET(0, HSP_RX_GEN, RCVRCFG, HSPRX_DISABLE_NGPON2, reg_rcvrcfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_gen_sync_cfg_set(uint8_t sync_loss_thr, uint8_t sync_acq_thr, uint8_t ponid_acq_thr, bdmf_boolean ext_sync_holdover)
{
    uint32_t reg_sync_cfg=0;

#ifdef VALIDATE_PARMS
    if((sync_loss_thr >= _4BITS_MAX_VAL_) ||
       (sync_acq_thr >= _4BITS_MAX_VAL_) ||
       (ponid_acq_thr >= _4BITS_MAX_VAL_) ||
       (ext_sync_holdover >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sync_cfg = RU_FIELD_SET(0, HSP_RX_GEN, SYNC_CFG, SYNC_LOSS_THR, reg_sync_cfg, sync_loss_thr);
    reg_sync_cfg = RU_FIELD_SET(0, HSP_RX_GEN, SYNC_CFG, SYNC_ACQ_THR, reg_sync_cfg, sync_acq_thr);
    reg_sync_cfg = RU_FIELD_SET(0, HSP_RX_GEN, SYNC_CFG, PONID_ACQ_THR, reg_sync_cfg, ponid_acq_thr);
    reg_sync_cfg = RU_FIELD_SET(0, HSP_RX_GEN, SYNC_CFG, EXT_SYNC_HOLDOVER, reg_sync_cfg, ext_sync_holdover);

    RU_REG_WRITE(0, HSP_RX_GEN, SYNC_CFG, reg_sync_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_gen_sync_cfg_get(uint8_t *sync_loss_thr, uint8_t *sync_acq_thr, uint8_t *ponid_acq_thr, bdmf_boolean *ext_sync_holdover)
{
    uint32_t reg_sync_cfg;

#ifdef VALIDATE_PARMS
    if(!sync_loss_thr || !sync_acq_thr || !ponid_acq_thr || !ext_sync_holdover)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_GEN, SYNC_CFG, reg_sync_cfg);

    *sync_loss_thr = RU_FIELD_GET(0, HSP_RX_GEN, SYNC_CFG, SYNC_LOSS_THR, reg_sync_cfg);
    *sync_acq_thr = RU_FIELD_GET(0, HSP_RX_GEN, SYNC_CFG, SYNC_ACQ_THR, reg_sync_cfg);
    *ponid_acq_thr = RU_FIELD_GET(0, HSP_RX_GEN, SYNC_CFG, PONID_ACQ_THR, reg_sync_cfg);
    *ext_sync_holdover = RU_FIELD_GET(0, HSP_RX_GEN, SYNC_CFG, EXT_SYNC_HOLDOVER, reg_sync_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_gen_sync_stat_get(uint8_t *sync_cur_align, uint8_t *sync_match_ctr, uint8_t *sync_mismatch_ctr)
{
    uint32_t reg_sync_stat;

#ifdef VALIDATE_PARMS
    if(!sync_cur_align || !sync_match_ctr || !sync_mismatch_ctr)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_GEN, SYNC_STAT, reg_sync_stat);

    *sync_cur_align = RU_FIELD_GET(0, HSP_RX_GEN, SYNC_STAT, SYNC_CUR_ALIGN, reg_sync_stat);
    *sync_match_ctr = RU_FIELD_GET(0, HSP_RX_GEN, SYNC_STAT, SYNC_MATCH_CTR, reg_sync_stat);
    *sync_mismatch_ctr = RU_FIELD_GET(0, HSP_RX_GEN, SYNC_STAT, SYNC_MISMATCH_CTR, reg_sync_stat);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_gen_sync_psync_value_ms_set(uint32_t value)
{
    uint32_t reg_sync_psync_value_ms=0;

#ifdef VALIDATE_PARMS
#endif

    reg_sync_psync_value_ms = RU_FIELD_SET(0, HSP_RX_GEN, SYNC_PSYNC_VALUE_MS, VALUE, reg_sync_psync_value_ms, value);

    RU_REG_WRITE(0, HSP_RX_GEN, SYNC_PSYNC_VALUE_MS, reg_sync_psync_value_ms);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_gen_sync_psync_value_ms_get(uint32_t *value)
{
    uint32_t reg_sync_psync_value_ms;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_GEN, SYNC_PSYNC_VALUE_MS, reg_sync_psync_value_ms);

    *value = RU_FIELD_GET(0, HSP_RX_GEN, SYNC_PSYNC_VALUE_MS, VALUE, reg_sync_psync_value_ms);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_gen_sync_psync_value_ls_set(uint32_t value)
{
    uint32_t reg_sync_psync_value_ls=0;

#ifdef VALIDATE_PARMS
#endif

    reg_sync_psync_value_ls = RU_FIELD_SET(0, HSP_RX_GEN, SYNC_PSYNC_VALUE_LS, VALUE, reg_sync_psync_value_ls, value);

    RU_REG_WRITE(0, HSP_RX_GEN, SYNC_PSYNC_VALUE_LS, reg_sync_psync_value_ls);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_gen_sync_psync_value_ls_get(uint32_t *value)
{
    uint32_t reg_sync_psync_value_ls;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_GEN, SYNC_PSYNC_VALUE_LS, reg_sync_psync_value_ls);

    *value = RU_FIELD_GET(0, HSP_RX_GEN, SYNC_PSYNC_VALUE_LS, VALUE, reg_sync_psync_value_ls);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_gen_sync_frame_length_set(uint32_t value)
{
    uint32_t reg_sync_frame_length=0;

#ifdef VALIDATE_PARMS
    if((value >= _18BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sync_frame_length = RU_FIELD_SET(0, HSP_RX_GEN, SYNC_FRAME_LENGTH, VALUE, reg_sync_frame_length, value);

    RU_REG_WRITE(0, HSP_RX_GEN, SYNC_FRAME_LENGTH, reg_sync_frame_length);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_gen_sync_frame_length_get(uint32_t *value)
{
    uint32_t reg_sync_frame_length;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_GEN, SYNC_FRAME_LENGTH, reg_sync_frame_length);

    *value = RU_FIELD_GET(0, HSP_RX_GEN, SYNC_FRAME_LENGTH, VALUE, reg_sync_frame_length);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_gen_random_seed_get(uint32_t *random_seed)
{
    uint32_t reg_random_seed;

#ifdef VALIDATE_PARMS
    if(!random_seed)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_GEN, RANDOM_SEED, reg_random_seed);

    *random_seed = RU_FIELD_GET(0, HSP_RX_GEN, RANDOM_SEED, RANDOM_SEED, reg_random_seed);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_gen_sync_ponid_ms_get(hsp_rx_gen_sync_ponid_ms  *sync_ponid_ms )
{
    uint32_t reg_sync_ponid_ms;

#ifdef VALIDATE_PARMS
    if(!sync_ponid_ms )
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_GEN, SYNC_PONID_MS, reg_sync_ponid_ms);

    sync_ponid_ms ->admin_label_msb = RU_FIELD_GET(0, HSP_RX_GEN, SYNC_PONID_MS, ADMIN_LABEL_MSB, reg_sync_ponid_ms);
    sync_ponid_ms ->pit_link_type = RU_FIELD_GET(0, HSP_RX_GEN, SYNC_PONID_MS, PIT_LINK_TYPE, reg_sync_ponid_ms);
    sync_ponid_ms ->pit_p_bit = RU_FIELD_GET(0, HSP_RX_GEN, SYNC_PONID_MS, PIT_P_BIT, reg_sync_ponid_ms);
    sync_ponid_ms ->pit_ds_fec = RU_FIELD_GET(0, HSP_RX_GEN, SYNC_PONID_MS, PIT_DS_FEC, reg_sync_ponid_ms);
    sync_ponid_ms ->pit_odn_class = RU_FIELD_GET(0, HSP_RX_GEN, SYNC_PONID_MS, PIT_ODN_CLASS, reg_sync_ponid_ms);
    sync_ponid_ms ->pit_re = RU_FIELD_GET(0, HSP_RX_GEN, SYNC_PONID_MS, PIT_RE, reg_sync_ponid_ms);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_gen_sync_ponid_ls_get(uint16_t *tol, uint8_t *dwlch_id, uint32_t *admin_label_lsb)
{
    uint32_t reg_sync_ponid_ls;

#ifdef VALIDATE_PARMS
    if(!tol || !dwlch_id || !admin_label_lsb)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_GEN, SYNC_PONID_LS, reg_sync_ponid_ls);

    *tol = RU_FIELD_GET(0, HSP_RX_GEN, SYNC_PONID_LS, TOL, reg_sync_ponid_ls);
    *dwlch_id = RU_FIELD_GET(0, HSP_RX_GEN, SYNC_PONID_LS, DWLCH_ID, reg_sync_ponid_ls);
    *admin_label_lsb = RU_FIELD_GET(0, HSP_RX_GEN, SYNC_PONID_LS, ADMIN_LABEL_LSB, reg_sync_ponid_ls);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_gen_sync_sfc_get(uint32_t *ms_value, bdmf_boolean *valid)
{
    uint32_t reg_sync_sfc;

#ifdef VALIDATE_PARMS
    if(!ms_value || !valid)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_GEN, SYNC_SFC, reg_sync_sfc);

    *ms_value = RU_FIELD_GET(0, HSP_RX_GEN, SYNC_SFC, MS_VALUE, reg_sync_sfc);
    *valid = RU_FIELD_GET(0, HSP_RX_GEN, SYNC_SFC, VALID, reg_sync_sfc);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_gen_sync_sfc_ls_get(uint32_t *value)
{
    uint32_t reg_sync_sfc_ls;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_GEN, SYNC_SFC_LS, reg_sync_sfc_ls);

    *value = RU_FIELD_GET(0, HSP_RX_GEN, SYNC_SFC_LS, VALUE, reg_sync_sfc_ls);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_gen_sync_sfc_ind_set(uint32_t ms_value, bdmf_boolean enable, bdmf_boolean holdover)
{
    uint32_t reg_sync_sfc_ind=0;

#ifdef VALIDATE_PARMS
    if((ms_value >= _19BITS_MAX_VAL_) ||
       (enable >= _1BITS_MAX_VAL_) ||
       (holdover >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sync_sfc_ind = RU_FIELD_SET(0, HSP_RX_GEN, SYNC_SFC_IND, MS_VALUE, reg_sync_sfc_ind, ms_value);
    reg_sync_sfc_ind = RU_FIELD_SET(0, HSP_RX_GEN, SYNC_SFC_IND, ENABLE, reg_sync_sfc_ind, enable);
    reg_sync_sfc_ind = RU_FIELD_SET(0, HSP_RX_GEN, SYNC_SFC_IND, HOLDOVER, reg_sync_sfc_ind, holdover);

    RU_REG_WRITE(0, HSP_RX_GEN, SYNC_SFC_IND, reg_sync_sfc_ind);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_gen_sync_sfc_ind_get(uint32_t *ms_value, bdmf_boolean *enable, bdmf_boolean *holdover)
{
    uint32_t reg_sync_sfc_ind;

#ifdef VALIDATE_PARMS
    if(!ms_value || !enable || !holdover)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_GEN, SYNC_SFC_IND, reg_sync_sfc_ind);

    *ms_value = RU_FIELD_GET(0, HSP_RX_GEN, SYNC_SFC_IND, MS_VALUE, reg_sync_sfc_ind);
    *enable = RU_FIELD_GET(0, HSP_RX_GEN, SYNC_SFC_IND, ENABLE, reg_sync_sfc_ind);
    *holdover = RU_FIELD_GET(0, HSP_RX_GEN, SYNC_SFC_IND, HOLDOVER, reg_sync_sfc_ind);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_gen_sync_sfc_ind_ls_set(uint32_t value)
{
    uint32_t reg_sync_sfc_ind_ls=0;

#ifdef VALIDATE_PARMS
#endif

    reg_sync_sfc_ind_ls = RU_FIELD_SET(0, HSP_RX_GEN, SYNC_SFC_IND_LS, VALUE, reg_sync_sfc_ind_ls, value);

    RU_REG_WRITE(0, HSP_RX_GEN, SYNC_SFC_IND_LS, reg_sync_sfc_ind_ls);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_gen_sync_sfc_ind_ls_get(uint32_t *value)
{
    uint32_t reg_sync_sfc_ind_ls;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_GEN, SYNC_SFC_IND_LS, reg_sync_sfc_ind_ls);

    *value = RU_FIELD_GET(0, HSP_RX_GEN, SYNC_SFC_IND_LS, VALUE, reg_sync_sfc_ind_ls);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_gen_xgem_data_len_set(uint32_t value)
{
    uint32_t reg_xgem_data_len=0;

#ifdef VALIDATE_PARMS
    if((value >= _18BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xgem_data_len = RU_FIELD_SET(0, HSP_RX_GEN, XGEM_DATA_LEN, VALUE, reg_xgem_data_len, value);

    RU_REG_WRITE(0, HSP_RX_GEN, XGEM_DATA_LEN, reg_xgem_data_len);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_gen_xgem_data_len_get(uint32_t *value)
{
    uint32_t reg_xgem_data_len;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_GEN, XGEM_DATA_LEN, reg_xgem_data_len);

    *value = RU_FIELD_GET(0, HSP_RX_GEN, XGEM_DATA_LEN, VALUE, reg_xgem_data_len);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_gen_fec_ldpc_cw_set(uint16_t value)
{
    uint32_t reg_fec_ldpc_cw=0;

#ifdef VALIDATE_PARMS
    if((value >= _9BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_fec_ldpc_cw = RU_FIELD_SET(0, HSP_RX_GEN, FEC_LDPC_CW, VALUE, reg_fec_ldpc_cw, value);

    RU_REG_WRITE(0, HSP_RX_GEN, FEC_LDPC_CW, reg_fec_ldpc_cw);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_gen_fec_ldpc_cw_get(uint16_t *value)
{
    uint32_t reg_fec_ldpc_cw;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_GEN, FEC_LDPC_CW, reg_fec_ldpc_cw);

    *value = RU_FIELD_GET(0, HSP_RX_GEN, FEC_LDPC_CW, VALUE, reg_fec_ldpc_cw);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_gen_version_get(uint8_t *lld_minor, uint8_t *lld_major, uint32_t *date)
{
    uint32_t reg_version;

#ifdef VALIDATE_PARMS
    if(!lld_minor || !lld_major || !date)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_GEN, VERSION, reg_version);

    *lld_minor = RU_FIELD_GET(0, HSP_RX_GEN, VERSION, LLD_MINOR, reg_version);
    *lld_major = RU_FIELD_GET(0, HSP_RX_GEN, VERSION, LLD_MAJOR, reg_version);
    *date = RU_FIELD_GET(0, HSP_RX_GEN, VERSION, DATE, reg_version);

    return BDMF_ERR_OK;
}

