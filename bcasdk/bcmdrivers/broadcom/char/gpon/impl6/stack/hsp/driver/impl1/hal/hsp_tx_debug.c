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
#include "hsp_tx_debug.h"

bdmf_error_t ag_drv_hsp_tx_debug_misc_alloc_cfg_0_set(uint16_t grant_size, uint16_t start)
{
    uint32_t reg_misc_alloc_cfg_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_misc_alloc_cfg_0 = RU_FIELD_SET(0, HSP_TX_DEBUG, MISC_ALLOC_CFG_0, GRANT_SIZE, reg_misc_alloc_cfg_0, grant_size);
    reg_misc_alloc_cfg_0 = RU_FIELD_SET(0, HSP_TX_DEBUG, MISC_ALLOC_CFG_0, START, reg_misc_alloc_cfg_0, start);

    RU_REG_WRITE(0, HSP_TX_DEBUG, MISC_ALLOC_CFG_0, reg_misc_alloc_cfg_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_misc_alloc_cfg_0_get(uint16_t *grant_size, uint16_t *start)
{
    uint32_t reg_misc_alloc_cfg_0;

#ifdef VALIDATE_PARMS
    if(!grant_size || !start)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_DEBUG, MISC_ALLOC_CFG_0, reg_misc_alloc_cfg_0);

    *grant_size = RU_FIELD_GET(0, HSP_TX_DEBUG, MISC_ALLOC_CFG_0, GRANT_SIZE, reg_misc_alloc_cfg_0);
    *start = RU_FIELD_GET(0, HSP_TX_DEBUG, MISC_ALLOC_CFG_0, START, reg_misc_alloc_cfg_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_misc_alloc_cfg_1_set(const hsp_tx_debug_misc_alloc_cfg_1 *misc_alloc_cfg_1)
{
    uint32_t reg_misc_alloc_cfg_1=0;

#ifdef VALIDATE_PARMS
    if(!misc_alloc_cfg_1)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((misc_alloc_cfg_1->qu >= _6BITS_MAX_VAL_) ||
       (misc_alloc_cfg_1->ploamu >= _1BITS_MAX_VAL_) ||
       (misc_alloc_cfg_1->dbru >= _1BITS_MAX_VAL_) ||
       (misc_alloc_cfg_1->fwi >= _1BITS_MAX_VAL_) ||
       (misc_alloc_cfg_1->profile >= _2BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_misc_alloc_cfg_1 = RU_FIELD_SET(0, HSP_TX_DEBUG, MISC_ALLOC_CFG_1, QU, reg_misc_alloc_cfg_1, misc_alloc_cfg_1->qu);
    reg_misc_alloc_cfg_1 = RU_FIELD_SET(0, HSP_TX_DEBUG, MISC_ALLOC_CFG_1, PLOAMU, reg_misc_alloc_cfg_1, misc_alloc_cfg_1->ploamu);
    reg_misc_alloc_cfg_1 = RU_FIELD_SET(0, HSP_TX_DEBUG, MISC_ALLOC_CFG_1, DBRU, reg_misc_alloc_cfg_1, misc_alloc_cfg_1->dbru);
    reg_misc_alloc_cfg_1 = RU_FIELD_SET(0, HSP_TX_DEBUG, MISC_ALLOC_CFG_1, FWI, reg_misc_alloc_cfg_1, misc_alloc_cfg_1->fwi);
    reg_misc_alloc_cfg_1 = RU_FIELD_SET(0, HSP_TX_DEBUG, MISC_ALLOC_CFG_1, PROFILE, reg_misc_alloc_cfg_1, misc_alloc_cfg_1->profile);

    RU_REG_WRITE(0, HSP_TX_DEBUG, MISC_ALLOC_CFG_1, reg_misc_alloc_cfg_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_misc_alloc_cfg_1_get(hsp_tx_debug_misc_alloc_cfg_1 *misc_alloc_cfg_1)
{
    uint32_t reg_misc_alloc_cfg_1;

#ifdef VALIDATE_PARMS
    if(!misc_alloc_cfg_1)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_DEBUG, MISC_ALLOC_CFG_1, reg_misc_alloc_cfg_1);

    misc_alloc_cfg_1->qu = RU_FIELD_GET(0, HSP_TX_DEBUG, MISC_ALLOC_CFG_1, QU, reg_misc_alloc_cfg_1);
    misc_alloc_cfg_1->ploamu = RU_FIELD_GET(0, HSP_TX_DEBUG, MISC_ALLOC_CFG_1, PLOAMU, reg_misc_alloc_cfg_1);
    misc_alloc_cfg_1->dbru = RU_FIELD_GET(0, HSP_TX_DEBUG, MISC_ALLOC_CFG_1, DBRU, reg_misc_alloc_cfg_1);
    misc_alloc_cfg_1->fwi = RU_FIELD_GET(0, HSP_TX_DEBUG, MISC_ALLOC_CFG_1, FWI, reg_misc_alloc_cfg_1);
    misc_alloc_cfg_1->profile = RU_FIELD_GET(0, HSP_TX_DEBUG, MISC_ALLOC_CFG_1, PROFILE, reg_misc_alloc_cfg_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_misc_data_cfg_set(uint32_t value)
{
    uint32_t reg_misc_data_cfg=0;

#ifdef VALIDATE_PARMS
#endif

    reg_misc_data_cfg = RU_FIELD_SET(0, HSP_TX_DEBUG, MISC_DATA_CFG, VALUE, reg_misc_data_cfg, value);

    RU_REG_WRITE(0, HSP_TX_DEBUG, MISC_DATA_CFG, reg_misc_data_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_misc_data_cfg_get(uint32_t *value)
{
    uint32_t reg_misc_data_cfg;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_DEBUG, MISC_DATA_CFG, reg_misc_data_cfg);

    *value = RU_FIELD_GET(0, HSP_TX_DEBUG, MISC_DATA_CFG, VALUE, reg_misc_data_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_misc_pd_cfg_set(uint16_t packet_len, bdmf_boolean crc, bdmf_boolean enc, uint16_t pid)
{
    uint32_t reg_misc_pd_cfg=0;

#ifdef VALIDATE_PARMS
    if((packet_len >= _14BITS_MAX_VAL_) ||
       (crc >= _1BITS_MAX_VAL_) ||
       (enc >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_misc_pd_cfg = RU_FIELD_SET(0, HSP_TX_DEBUG, MISC_PD_CFG, PACKET_LEN, reg_misc_pd_cfg, packet_len);
    reg_misc_pd_cfg = RU_FIELD_SET(0, HSP_TX_DEBUG, MISC_PD_CFG, CRC, reg_misc_pd_cfg, crc);
    reg_misc_pd_cfg = RU_FIELD_SET(0, HSP_TX_DEBUG, MISC_PD_CFG, ENC, reg_misc_pd_cfg, enc);
    reg_misc_pd_cfg = RU_FIELD_SET(0, HSP_TX_DEBUG, MISC_PD_CFG, PID, reg_misc_pd_cfg, pid);

    RU_REG_WRITE(0, HSP_TX_DEBUG, MISC_PD_CFG, reg_misc_pd_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_misc_pd_cfg_get(uint16_t *packet_len, bdmf_boolean *crc, bdmf_boolean *enc, uint16_t *pid)
{
    uint32_t reg_misc_pd_cfg;

#ifdef VALIDATE_PARMS
    if(!packet_len || !crc || !enc || !pid)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_DEBUG, MISC_PD_CFG, reg_misc_pd_cfg);

    *packet_len = RU_FIELD_GET(0, HSP_TX_DEBUG, MISC_PD_CFG, PACKET_LEN, reg_misc_pd_cfg);
    *crc = RU_FIELD_GET(0, HSP_TX_DEBUG, MISC_PD_CFG, CRC, reg_misc_pd_cfg);
    *enc = RU_FIELD_GET(0, HSP_TX_DEBUG, MISC_PD_CFG, ENC, reg_misc_pd_cfg);
    *pid = RU_FIELD_GET(0, HSP_TX_DEBUG, MISC_PD_CFG, PID, reg_misc_pd_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_misc_frm_cnt_0_set(uint32_t value)
{
    uint32_t reg_misc_frm_cnt_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_misc_frm_cnt_0 = RU_FIELD_SET(0, HSP_TX_DEBUG, MISC_FRM_CNT_0, VALUE, reg_misc_frm_cnt_0, value);

    RU_REG_WRITE(0, HSP_TX_DEBUG, MISC_FRM_CNT_0, reg_misc_frm_cnt_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_misc_frm_cnt_0_get(uint32_t *value)
{
    uint32_t reg_misc_frm_cnt_0;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_DEBUG, MISC_FRM_CNT_0, reg_misc_frm_cnt_0);

    *value = RU_FIELD_GET(0, HSP_TX_DEBUG, MISC_FRM_CNT_0, VALUE, reg_misc_frm_cnt_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_misc_frm_cnt_1_set(uint32_t value)
{
    uint32_t reg_misc_frm_cnt_1=0;

#ifdef VALIDATE_PARMS
    if((value >= _19BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_misc_frm_cnt_1 = RU_FIELD_SET(0, HSP_TX_DEBUG, MISC_FRM_CNT_1, VALUE, reg_misc_frm_cnt_1, value);

    RU_REG_WRITE(0, HSP_TX_DEBUG, MISC_FRM_CNT_1, reg_misc_frm_cnt_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_misc_frm_cnt_1_get(uint32_t *value)
{
    uint32_t reg_misc_frm_cnt_1;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_DEBUG, MISC_FRM_CNT_1, reg_misc_frm_cnt_1);

    *value = RU_FIELD_GET(0, HSP_TX_DEBUG, MISC_FRM_CNT_1, VALUE, reg_misc_frm_cnt_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_bip_err_inj_cfg_set(uint16_t bipenum, bdmf_boolean bipev, bdmf_boolean bipef)
{
    uint32_t reg_bip_err_inj_cfg=0;

#ifdef VALIDATE_PARMS
    if((bipev >= _1BITS_MAX_VAL_) ||
       (bipef >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_bip_err_inj_cfg = RU_FIELD_SET(0, HSP_TX_DEBUG, BIP_ERR_INJ_CFG, BIPENUM, reg_bip_err_inj_cfg, bipenum);
    reg_bip_err_inj_cfg = RU_FIELD_SET(0, HSP_TX_DEBUG, BIP_ERR_INJ_CFG, BIPEV, reg_bip_err_inj_cfg, bipev);
    reg_bip_err_inj_cfg = RU_FIELD_SET(0, HSP_TX_DEBUG, BIP_ERR_INJ_CFG, BIPEF, reg_bip_err_inj_cfg, bipef);

    RU_REG_WRITE(0, HSP_TX_DEBUG, BIP_ERR_INJ_CFG, reg_bip_err_inj_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_bip_err_inj_cfg_get(uint16_t *bipenum, bdmf_boolean *bipev, bdmf_boolean *bipef)
{
    uint32_t reg_bip_err_inj_cfg;

#ifdef VALIDATE_PARMS
    if(!bipenum || !bipev || !bipef)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_DEBUG, BIP_ERR_INJ_CFG, reg_bip_err_inj_cfg);

    *bipenum = RU_FIELD_GET(0, HSP_TX_DEBUG, BIP_ERR_INJ_CFG, BIPENUM, reg_bip_err_inj_cfg);
    *bipev = RU_FIELD_GET(0, HSP_TX_DEBUG, BIP_ERR_INJ_CFG, BIPEV, reg_bip_err_inj_cfg);
    *bipef = RU_FIELD_GET(0, HSP_TX_DEBUG, BIP_ERR_INJ_CFG, BIPEF, reg_bip_err_inj_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_bip_err_inj_msk_set(uint32_t bipm)
{
    uint32_t reg_bip_err_inj_msk=0;

#ifdef VALIDATE_PARMS
#endif

    reg_bip_err_inj_msk = RU_FIELD_SET(0, HSP_TX_DEBUG, BIP_ERR_INJ_MSK, BIPM, reg_bip_err_inj_msk, bipm);

    RU_REG_WRITE(0, HSP_TX_DEBUG, BIP_ERR_INJ_MSK, reg_bip_err_inj_msk);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_bip_err_inj_msk_get(uint32_t *bipm)
{
    uint32_t reg_bip_err_inj_msk;

#ifdef VALIDATE_PARMS
    if(!bipm)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_DEBUG, BIP_ERR_INJ_MSK, reg_bip_err_inj_msk);

    *bipm = RU_FIELD_GET(0, HSP_TX_DEBUG, BIP_ERR_INJ_MSK, BIPM, reg_bip_err_inj_msk);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_plm0_rd_data_get(uint32_t plm0_rd_data_table, uint32_t *value)
{
    uint32_t reg_plm0_rd_data;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((plm0_rd_data_table >= 40))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, plm0_rd_data_table, HSP_TX_DEBUG, PLM0_RD_DATA, reg_plm0_rd_data);

    *value = RU_FIELD_GET(0, HSP_TX_DEBUG, PLM0_RD_DATA, VALUE, reg_plm0_rd_data);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_dbg_dv_ctrl_set(bdmf_boolean man_dv, bdmf_boolean dv)
{
    uint32_t reg_dbg_dv_ctrl=0;

#ifdef VALIDATE_PARMS
    if((man_dv >= _1BITS_MAX_VAL_) ||
       (dv >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dbg_dv_ctrl = RU_FIELD_SET(0, HSP_TX_DEBUG, DBG_DV_CTRL, MAN_DV, reg_dbg_dv_ctrl, man_dv);
    reg_dbg_dv_ctrl = RU_FIELD_SET(0, HSP_TX_DEBUG, DBG_DV_CTRL, DV, reg_dbg_dv_ctrl, dv);

    RU_REG_WRITE(0, HSP_TX_DEBUG, DBG_DV_CTRL, reg_dbg_dv_ctrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_dbg_dv_ctrl_get(bdmf_boolean *man_dv, bdmf_boolean *dv)
{
    uint32_t reg_dbg_dv_ctrl;

#ifdef VALIDATE_PARMS
    if(!man_dv || !dv)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_DEBUG, DBG_DV_CTRL, reg_dbg_dv_ctrl);

    *man_dv = RU_FIELD_GET(0, HSP_TX_DEBUG, DBG_DV_CTRL, MAN_DV, reg_dbg_dv_ctrl);
    *dv = RU_FIELD_GET(0, HSP_TX_DEBUG, DBG_DV_CTRL, DV, reg_dbg_dv_ctrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_lst_spr_frm_cnt_get(uint32_t *value)
{
    uint32_t reg_lst_spr_frm_cnt;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_DEBUG, LST_SPR_FRM_CNT, reg_lst_spr_frm_cnt);

    *value = RU_FIELD_GET(0, HSP_TX_DEBUG, LST_SPR_FRM_CNT, VALUE, reg_lst_spr_frm_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_onu_tx_rev_get(uint16_t *year, uint8_t *month, uint8_t *day)
{
    uint32_t reg_onu_tx_rev;

#ifdef VALIDATE_PARMS
    if(!year || !month || !day)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_DEBUG, ONU_TX_REV, reg_onu_tx_rev);

    *year = RU_FIELD_GET(0, HSP_TX_DEBUG, ONU_TX_REV, YEAR, reg_onu_tx_rev);
    *month = RU_FIELD_GET(0, HSP_TX_DEBUG, ONU_TX_REV, MONTH, reg_onu_tx_rev);
    *day = RU_FIELD_GET(0, HSP_TX_DEBUG, ONU_TX_REV, DAY, reg_onu_tx_rev);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_xgem_head_err_inj_set(const hsp_tx_debug_xgem_head_err_inj *xgem_head_err_inj)
{
    uint32_t reg_xgem_head_err_inj=0;

#ifdef VALIDATE_PARMS
    if(!xgem_head_err_inj)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xgem_head_err_inj->err_num >= _11BITS_MAX_VAL_) ||
       (xgem_head_err_inj->ef >= _1BITS_MAX_VAL_) ||
       (xgem_head_err_inj->ev >= _1BITS_MAX_VAL_) ||
       (xgem_head_err_inj->etype >= _3BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xgem_head_err_inj = RU_FIELD_SET(0, HSP_TX_DEBUG, XGEM_HEAD_ERR_INJ, ERR_NUM, reg_xgem_head_err_inj, xgem_head_err_inj->err_num);
    reg_xgem_head_err_inj = RU_FIELD_SET(0, HSP_TX_DEBUG, XGEM_HEAD_ERR_INJ, EF, reg_xgem_head_err_inj, xgem_head_err_inj->ef);
    reg_xgem_head_err_inj = RU_FIELD_SET(0, HSP_TX_DEBUG, XGEM_HEAD_ERR_INJ, EV, reg_xgem_head_err_inj, xgem_head_err_inj->ev);
    reg_xgem_head_err_inj = RU_FIELD_SET(0, HSP_TX_DEBUG, XGEM_HEAD_ERR_INJ, ETYPE, reg_xgem_head_err_inj, xgem_head_err_inj->etype);
    reg_xgem_head_err_inj = RU_FIELD_SET(0, HSP_TX_DEBUG, XGEM_HEAD_ERR_INJ, EMASK, reg_xgem_head_err_inj, xgem_head_err_inj->emask);

    RU_REG_WRITE(0, HSP_TX_DEBUG, XGEM_HEAD_ERR_INJ, reg_xgem_head_err_inj);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_xgem_head_err_inj_get(hsp_tx_debug_xgem_head_err_inj *xgem_head_err_inj)
{
    uint32_t reg_xgem_head_err_inj;

#ifdef VALIDATE_PARMS
    if(!xgem_head_err_inj)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_DEBUG, XGEM_HEAD_ERR_INJ, reg_xgem_head_err_inj);

    xgem_head_err_inj->err_num = RU_FIELD_GET(0, HSP_TX_DEBUG, XGEM_HEAD_ERR_INJ, ERR_NUM, reg_xgem_head_err_inj);
    xgem_head_err_inj->ef = RU_FIELD_GET(0, HSP_TX_DEBUG, XGEM_HEAD_ERR_INJ, EF, reg_xgem_head_err_inj);
    xgem_head_err_inj->ev = RU_FIELD_GET(0, HSP_TX_DEBUG, XGEM_HEAD_ERR_INJ, EV, reg_xgem_head_err_inj);
    xgem_head_err_inj->etype = RU_FIELD_GET(0, HSP_TX_DEBUG, XGEM_HEAD_ERR_INJ, ETYPE, reg_xgem_head_err_inj);
    xgem_head_err_inj->emask = RU_FIELD_GET(0, HSP_TX_DEBUG, XGEM_HEAD_ERR_INJ, EMASK, reg_xgem_head_err_inj);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_din_match_set(uint32_t value)
{
    uint32_t reg_din_match=0;

#ifdef VALIDATE_PARMS
#endif

    reg_din_match = RU_FIELD_SET(0, HSP_TX_DEBUG, DIN_MATCH, VALUE, reg_din_match, value);

    RU_REG_WRITE(0, HSP_TX_DEBUG, DIN_MATCH, reg_din_match);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_din_match_get(uint32_t *value)
{
    uint32_t reg_din_match;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_DEBUG, DIN_MATCH, reg_din_match);

    *value = RU_FIELD_GET(0, HSP_TX_DEBUG, DIN_MATCH, VALUE, reg_din_match);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_dout_match_set(uint32_t value)
{
    uint32_t reg_dout_match=0;

#ifdef VALIDATE_PARMS
#endif

    reg_dout_match = RU_FIELD_SET(0, HSP_TX_DEBUG, DOUT_MATCH, VALUE, reg_dout_match, value);

    RU_REG_WRITE(0, HSP_TX_DEBUG, DOUT_MATCH, reg_dout_match);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_dout_match_get(uint32_t *value)
{
    uint32_t reg_dout_match;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_DEBUG, DOUT_MATCH, reg_dout_match);

    *value = RU_FIELD_GET(0, HSP_TX_DEBUG, DOUT_MATCH, VALUE, reg_dout_match);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_dmatch_stat_set(bdmf_boolean dinm, bdmf_boolean doutm)
{
    uint32_t reg_dmatch_stat=0;

#ifdef VALIDATE_PARMS
    if((dinm >= _1BITS_MAX_VAL_) ||
       (doutm >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dmatch_stat = RU_FIELD_SET(0, HSP_TX_DEBUG, DMATCH_STAT, DINM, reg_dmatch_stat, dinm);
    reg_dmatch_stat = RU_FIELD_SET(0, HSP_TX_DEBUG, DMATCH_STAT, DOUTM, reg_dmatch_stat, doutm);

    RU_REG_WRITE(0, HSP_TX_DEBUG, DMATCH_STAT, reg_dmatch_stat);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_dmatch_stat_get(bdmf_boolean *dinm, bdmf_boolean *doutm)
{
    uint32_t reg_dmatch_stat;

#ifdef VALIDATE_PARMS
    if(!dinm || !doutm)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_DEBUG, DMATCH_STAT, reg_dmatch_stat);

    *dinm = RU_FIELD_GET(0, HSP_TX_DEBUG, DMATCH_STAT, DINM, reg_dmatch_stat);
    *doutm = RU_FIELD_GET(0, HSP_TX_DEBUG, DMATCH_STAT, DOUTM, reg_dmatch_stat);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_xgem_h0_err_mask_set(uint32_t val)
{
    uint32_t reg_xgem_h0_err_mask=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xgem_h0_err_mask = RU_FIELD_SET(0, HSP_TX_DEBUG, XGEM_H0_ERR_MASK, VAL, reg_xgem_h0_err_mask, val);

    RU_REG_WRITE(0, HSP_TX_DEBUG, XGEM_H0_ERR_MASK, reg_xgem_h0_err_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_xgem_h0_err_mask_get(uint32_t *val)
{
    uint32_t reg_xgem_h0_err_mask;

#ifdef VALIDATE_PARMS
    if(!val)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_DEBUG, XGEM_H0_ERR_MASK, reg_xgem_h0_err_mask);

    *val = RU_FIELD_GET(0, HSP_TX_DEBUG, XGEM_H0_ERR_MASK, VAL, reg_xgem_h0_err_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_xgem_h1_err_mask_set(uint32_t val)
{
    uint32_t reg_xgem_h1_err_mask=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xgem_h1_err_mask = RU_FIELD_SET(0, HSP_TX_DEBUG, XGEM_H1_ERR_MASK, VAL, reg_xgem_h1_err_mask, val);

    RU_REG_WRITE(0, HSP_TX_DEBUG, XGEM_H1_ERR_MASK, reg_xgem_h1_err_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_xgem_h1_err_mask_get(uint32_t *val)
{
    uint32_t reg_xgem_h1_err_mask;

#ifdef VALIDATE_PARMS
    if(!val)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_DEBUG, XGEM_H1_ERR_MASK, reg_xgem_h1_err_mask);

    *val = RU_FIELD_GET(0, HSP_TX_DEBUG, XGEM_H1_ERR_MASK, VAL, reg_xgem_h1_err_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_mic_crypto_diag_get(hsp_tx_debug_mic_crypto_diag *mic_crypto_diag)
{
    uint32_t reg_mic_crypto_diag;

#ifdef VALIDATE_PARMS
    if(!mic_crypto_diag)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_DEBUG, MIC_CRYPTO_DIAG, reg_mic_crypto_diag);

    mic_crypto_diag->sm4_oflw_latch = RU_FIELD_GET(0, HSP_TX_DEBUG, MIC_CRYPTO_DIAG, SM4_OFLW_LATCH, reg_mic_crypto_diag);
    mic_crypto_diag->cam_oflw_latch = RU_FIELD_GET(0, HSP_TX_DEBUG, MIC_CRYPTO_DIAG, CAM_OFLW_LATCH, reg_mic_crypto_diag);
    mic_crypto_diag->aes_oflw_latch = RU_FIELD_GET(0, HSP_TX_DEBUG, MIC_CRYPTO_DIAG, AES_OFLW_LATCH, reg_mic_crypto_diag);
    mic_crypto_diag->sm4_oflw = RU_FIELD_GET(0, HSP_TX_DEBUG, MIC_CRYPTO_DIAG, SM4_OFLW, reg_mic_crypto_diag);
    mic_crypto_diag->cam_oflw = RU_FIELD_GET(0, HSP_TX_DEBUG, MIC_CRYPTO_DIAG, CAM_OFLW, reg_mic_crypto_diag);
    mic_crypto_diag->aes_oflw = RU_FIELD_GET(0, HSP_TX_DEBUG, MIC_CRYPTO_DIAG, AES_OFLW, reg_mic_crypto_diag);
    mic_crypto_diag->aes_machine_rdy = RU_FIELD_GET(0, HSP_TX_DEBUG, MIC_CRYPTO_DIAG, AES_MACHINE_RDY, reg_mic_crypto_diag);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_crypto_diag_get(hsp_tx_debug_crypto_diag *crypto_diag)
{
    uint32_t reg_crypto_diag;

#ifdef VALIDATE_PARMS
    if(!crypto_diag)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_DEBUG, CRYPTO_DIAG, reg_crypto_diag);

    crypto_diag->sm4_oflw_latch = RU_FIELD_GET(0, HSP_TX_DEBUG, CRYPTO_DIAG, SM4_OFLW_LATCH, reg_crypto_diag);
    crypto_diag->cam_oflw_latch = RU_FIELD_GET(0, HSP_TX_DEBUG, CRYPTO_DIAG, CAM_OFLW_LATCH, reg_crypto_diag);
    crypto_diag->aes_oflw_latch = RU_FIELD_GET(0, HSP_TX_DEBUG, CRYPTO_DIAG, AES_OFLW_LATCH, reg_crypto_diag);
    crypto_diag->sm4_oflw = RU_FIELD_GET(0, HSP_TX_DEBUG, CRYPTO_DIAG, SM4_OFLW, reg_crypto_diag);
    crypto_diag->cam_oflw = RU_FIELD_GET(0, HSP_TX_DEBUG, CRYPTO_DIAG, CAM_OFLW, reg_crypto_diag);
    crypto_diag->aes_oflw = RU_FIELD_GET(0, HSP_TX_DEBUG, CRYPTO_DIAG, AES_OFLW, reg_crypto_diag);
    crypto_diag->aes_machine_rdy = RU_FIELD_GET(0, HSP_TX_DEBUG, CRYPTO_DIAG, AES_MACHINE_RDY, reg_crypto_diag);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_prbs_tx_cfg_set(const hsp_tx_debug_prbs_tx_cfg *prbs_tx_cfg)
{
    uint32_t reg_prbs_tx_cfg=0;

#ifdef VALIDATE_PARMS
    if(!prbs_tx_cfg)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((prbs_tx_cfg->tx_en >= _1BITS_MAX_VAL_) ||
       (prbs_tx_cfg->tx_bit_swap_en >= _1BITS_MAX_VAL_) ||
       (prbs_tx_cfg->tx_bit_inv_en >= _1BITS_MAX_VAL_) ||
       (prbs_tx_cfg->tx_fixed_pat_en >= _1BITS_MAX_VAL_) ||
       (prbs_tx_cfg->tx_err_inj_en >= _1BITS_MAX_VAL_) ||
       (prbs_tx_cfg->tx_err_inj_periodic_en >= _1BITS_MAX_VAL_) ||
       (prbs_tx_cfg->tx_err_mask1_mask2_interleaved_en >= _1BITS_MAX_VAL_) ||
       (prbs_tx_cfg->tx_err_inj_fixed_combined_en >= _1BITS_MAX_VAL_) ||
       (prbs_tx_cfg->tx_poly >= _3BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_prbs_tx_cfg = RU_FIELD_SET(0, HSP_TX_DEBUG, PRBS_TX_CFG, TX_EN, reg_prbs_tx_cfg, prbs_tx_cfg->tx_en);
    reg_prbs_tx_cfg = RU_FIELD_SET(0, HSP_TX_DEBUG, PRBS_TX_CFG, TX_BIT_SWAP_EN, reg_prbs_tx_cfg, prbs_tx_cfg->tx_bit_swap_en);
    reg_prbs_tx_cfg = RU_FIELD_SET(0, HSP_TX_DEBUG, PRBS_TX_CFG, TX_BIT_INV_EN, reg_prbs_tx_cfg, prbs_tx_cfg->tx_bit_inv_en);
    reg_prbs_tx_cfg = RU_FIELD_SET(0, HSP_TX_DEBUG, PRBS_TX_CFG, TX_FIXED_PAT_EN, reg_prbs_tx_cfg, prbs_tx_cfg->tx_fixed_pat_en);
    reg_prbs_tx_cfg = RU_FIELD_SET(0, HSP_TX_DEBUG, PRBS_TX_CFG, TX_ERR_INJ_EN, reg_prbs_tx_cfg, prbs_tx_cfg->tx_err_inj_en);
    reg_prbs_tx_cfg = RU_FIELD_SET(0, HSP_TX_DEBUG, PRBS_TX_CFG, TX_ERR_INJ_PERIODIC_EN, reg_prbs_tx_cfg, prbs_tx_cfg->tx_err_inj_periodic_en);
    reg_prbs_tx_cfg = RU_FIELD_SET(0, HSP_TX_DEBUG, PRBS_TX_CFG, TX_ERR_MASK1_MASK2_INTERLEAVED_EN, reg_prbs_tx_cfg, prbs_tx_cfg->tx_err_mask1_mask2_interleaved_en);
    reg_prbs_tx_cfg = RU_FIELD_SET(0, HSP_TX_DEBUG, PRBS_TX_CFG, TX_ERR_INJ_FIXED_COMBINED_EN, reg_prbs_tx_cfg, prbs_tx_cfg->tx_err_inj_fixed_combined_en);
    reg_prbs_tx_cfg = RU_FIELD_SET(0, HSP_TX_DEBUG, PRBS_TX_CFG, TX_POLY, reg_prbs_tx_cfg, prbs_tx_cfg->tx_poly);

    RU_REG_WRITE(0, HSP_TX_DEBUG, PRBS_TX_CFG, reg_prbs_tx_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_prbs_tx_cfg_get(hsp_tx_debug_prbs_tx_cfg *prbs_tx_cfg)
{
    uint32_t reg_prbs_tx_cfg;

#ifdef VALIDATE_PARMS
    if(!prbs_tx_cfg)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_DEBUG, PRBS_TX_CFG, reg_prbs_tx_cfg);

    prbs_tx_cfg->tx_en = RU_FIELD_GET(0, HSP_TX_DEBUG, PRBS_TX_CFG, TX_EN, reg_prbs_tx_cfg);
    prbs_tx_cfg->tx_bit_swap_en = RU_FIELD_GET(0, HSP_TX_DEBUG, PRBS_TX_CFG, TX_BIT_SWAP_EN, reg_prbs_tx_cfg);
    prbs_tx_cfg->tx_bit_inv_en = RU_FIELD_GET(0, HSP_TX_DEBUG, PRBS_TX_CFG, TX_BIT_INV_EN, reg_prbs_tx_cfg);
    prbs_tx_cfg->tx_fixed_pat_en = RU_FIELD_GET(0, HSP_TX_DEBUG, PRBS_TX_CFG, TX_FIXED_PAT_EN, reg_prbs_tx_cfg);
    prbs_tx_cfg->tx_err_inj_en = RU_FIELD_GET(0, HSP_TX_DEBUG, PRBS_TX_CFG, TX_ERR_INJ_EN, reg_prbs_tx_cfg);
    prbs_tx_cfg->tx_err_inj_periodic_en = RU_FIELD_GET(0, HSP_TX_DEBUG, PRBS_TX_CFG, TX_ERR_INJ_PERIODIC_EN, reg_prbs_tx_cfg);
    prbs_tx_cfg->tx_err_mask1_mask2_interleaved_en = RU_FIELD_GET(0, HSP_TX_DEBUG, PRBS_TX_CFG, TX_ERR_MASK1_MASK2_INTERLEAVED_EN, reg_prbs_tx_cfg);
    prbs_tx_cfg->tx_err_inj_fixed_combined_en = RU_FIELD_GET(0, HSP_TX_DEBUG, PRBS_TX_CFG, TX_ERR_INJ_FIXED_COMBINED_EN, reg_prbs_tx_cfg);
    prbs_tx_cfg->tx_poly = RU_FIELD_GET(0, HSP_TX_DEBUG, PRBS_TX_CFG, TX_POLY, reg_prbs_tx_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_prbs_tx_seed_set(uint32_t prbs_tx_seed_table, uint32_t seed)
{
    uint32_t reg_prbs_tx_seed=0;

#ifdef VALIDATE_PARMS
    if((prbs_tx_seed_table >= 2))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_prbs_tx_seed = RU_FIELD_SET(0, HSP_TX_DEBUG, PRBS_TX_SEED, SEED, reg_prbs_tx_seed, seed);

    RU_REG_RAM_WRITE(0, prbs_tx_seed_table, HSP_TX_DEBUG, PRBS_TX_SEED, reg_prbs_tx_seed);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_prbs_tx_seed_get(uint32_t prbs_tx_seed_table, uint32_t *seed)
{
    uint32_t reg_prbs_tx_seed;

#ifdef VALIDATE_PARMS
    if(!seed)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((prbs_tx_seed_table >= 2))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, prbs_tx_seed_table, HSP_TX_DEBUG, PRBS_TX_SEED, reg_prbs_tx_seed);

    *seed = RU_FIELD_GET(0, HSP_TX_DEBUG, PRBS_TX_SEED, SEED, reg_prbs_tx_seed);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_prbs_tx_fixed_pat_set(uint32_t prbs_tx_fixed_pat_table, uint32_t val)
{
    uint32_t reg_prbs_tx_fixed_pat=0;

#ifdef VALIDATE_PARMS
    if((prbs_tx_fixed_pat_table >= 4))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_prbs_tx_fixed_pat = RU_FIELD_SET(0, HSP_TX_DEBUG, PRBS_TX_FIXED_PAT, VAL, reg_prbs_tx_fixed_pat, val);

    RU_REG_RAM_WRITE(0, prbs_tx_fixed_pat_table, HSP_TX_DEBUG, PRBS_TX_FIXED_PAT, reg_prbs_tx_fixed_pat);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_prbs_tx_fixed_pat_get(uint32_t prbs_tx_fixed_pat_table, uint32_t *val)
{
    uint32_t reg_prbs_tx_fixed_pat;

#ifdef VALIDATE_PARMS
    if(!val)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((prbs_tx_fixed_pat_table >= 4))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, prbs_tx_fixed_pat_table, HSP_TX_DEBUG, PRBS_TX_FIXED_PAT, reg_prbs_tx_fixed_pat);

    *val = RU_FIELD_GET(0, HSP_TX_DEBUG, PRBS_TX_FIXED_PAT, VAL, reg_prbs_tx_fixed_pat);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_prbs_err_mask1_set(uint32_t prbs_tx_err_mask1_table, uint32_t val)
{
    uint32_t reg_prbs_tx_err_mask1=0;

#ifdef VALIDATE_PARMS
    if((prbs_tx_err_mask1_table >= 4))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_prbs_tx_err_mask1 = RU_FIELD_SET(0, HSP_TX_DEBUG, PRBS_TX_ERR_MASK1, VAL, reg_prbs_tx_err_mask1, val);

    RU_REG_RAM_WRITE(0, prbs_tx_err_mask1_table, HSP_TX_DEBUG, PRBS_TX_ERR_MASK1, reg_prbs_tx_err_mask1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_prbs_err_mask1_get(uint32_t prbs_tx_err_mask1_table, uint32_t *val)
{
    uint32_t reg_prbs_tx_err_mask1;

#ifdef VALIDATE_PARMS
    if(!val)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((prbs_tx_err_mask1_table >= 4))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, prbs_tx_err_mask1_table, HSP_TX_DEBUG, PRBS_TX_ERR_MASK1, reg_prbs_tx_err_mask1);

    *val = RU_FIELD_GET(0, HSP_TX_DEBUG, PRBS_TX_ERR_MASK1, VAL, reg_prbs_tx_err_mask1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_prbs_tx_err_mask2_set(uint32_t prbs_tx_err_mask2_table, uint32_t val)
{
    uint32_t reg_prbs_tx_err_mask2=0;

#ifdef VALIDATE_PARMS
    if((prbs_tx_err_mask2_table >= 4))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_prbs_tx_err_mask2 = RU_FIELD_SET(0, HSP_TX_DEBUG, PRBS_TX_ERR_MASK2, VAL, reg_prbs_tx_err_mask2, val);

    RU_REG_RAM_WRITE(0, prbs_tx_err_mask2_table, HSP_TX_DEBUG, PRBS_TX_ERR_MASK2, reg_prbs_tx_err_mask2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_prbs_tx_err_mask2_get(uint32_t prbs_tx_err_mask2_table, uint32_t *val)
{
    uint32_t reg_prbs_tx_err_mask2;

#ifdef VALIDATE_PARMS
    if(!val)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((prbs_tx_err_mask2_table >= 4))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, prbs_tx_err_mask2_table, HSP_TX_DEBUG, PRBS_TX_ERR_MASK2, reg_prbs_tx_err_mask2);

    *val = RU_FIELD_GET(0, HSP_TX_DEBUG, PRBS_TX_ERR_MASK2, VAL, reg_prbs_tx_err_mask2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_prbs_tx_err_mask1_num_words_set(uint32_t val)
{
    uint32_t reg_prbs_tx_err_mask1_num_words=0;

#ifdef VALIDATE_PARMS
#endif

    reg_prbs_tx_err_mask1_num_words = RU_FIELD_SET(0, HSP_TX_DEBUG, PRBS_TX_ERR_MASK1_NUM_WORDS, VAL, reg_prbs_tx_err_mask1_num_words, val);

    RU_REG_WRITE(0, HSP_TX_DEBUG, PRBS_TX_ERR_MASK1_NUM_WORDS, reg_prbs_tx_err_mask1_num_words);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_prbs_tx_err_mask1_num_words_get(uint32_t *val)
{
    uint32_t reg_prbs_tx_err_mask1_num_words;

#ifdef VALIDATE_PARMS
    if(!val)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_DEBUG, PRBS_TX_ERR_MASK1_NUM_WORDS, reg_prbs_tx_err_mask1_num_words);

    *val = RU_FIELD_GET(0, HSP_TX_DEBUG, PRBS_TX_ERR_MASK1_NUM_WORDS, VAL, reg_prbs_tx_err_mask1_num_words);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_prbs_tx_err_mask2_num_words_set(uint32_t val)
{
    uint32_t reg_prbs_tx_err_mask2_num_words=0;

#ifdef VALIDATE_PARMS
#endif

    reg_prbs_tx_err_mask2_num_words = RU_FIELD_SET(0, HSP_TX_DEBUG, PRBS_TX_ERR_MASK2_NUM_WORDS, VAL, reg_prbs_tx_err_mask2_num_words, val);

    RU_REG_WRITE(0, HSP_TX_DEBUG, PRBS_TX_ERR_MASK2_NUM_WORDS, reg_prbs_tx_err_mask2_num_words);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_prbs_tx_err_mask2_num_words_get(uint32_t *val)
{
    uint32_t reg_prbs_tx_err_mask2_num_words;

#ifdef VALIDATE_PARMS
    if(!val)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_DEBUG, PRBS_TX_ERR_MASK2_NUM_WORDS, reg_prbs_tx_err_mask2_num_words);

    *val = RU_FIELD_GET(0, HSP_TX_DEBUG, PRBS_TX_ERR_MASK2_NUM_WORDS, VAL, reg_prbs_tx_err_mask2_num_words);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_debug_prbs_tx_err_acc_get(uint32_t *val)
{
    uint32_t reg_prbs_tx_err_acc;

#ifdef VALIDATE_PARMS
    if(!val)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_DEBUG, PRBS_TX_ERR_ACC, reg_prbs_tx_err_acc);

    *val = RU_FIELD_GET(0, HSP_TX_DEBUG, PRBS_TX_ERR_ACC, VAL, reg_prbs_tx_err_acc);

    return BDMF_ERR_OK;
}

