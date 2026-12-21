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
#include "hsp_tx_enc.h"

bdmf_error_t ag_drv_hsp_tx_enc_key_cfg_onu1_set(const hsp_tx_enc_key_cfg_onu1 *key_cfg_onu1)
{
    uint32_t reg_key_cfg_onu1=0;

#ifdef VALIDATE_PARMS
    if(!key_cfg_onu1)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((key_cfg_onu1->key_1_valid >= _1BITS_MAX_VAL_) ||
       (key_cfg_onu1->key_2_valid >= _1BITS_MAX_VAL_) ||
       (key_cfg_onu1->key_sel >= _1BITS_MAX_VAL_) ||
       (key_cfg_onu1->key_1_type >= _3BITS_MAX_VAL_) ||
       (key_cfg_onu1->key_2_type >= _3BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_key_cfg_onu1 = RU_FIELD_SET(0, HSP_TX_ENC, KEY_CFG_ONU1, KEY_1_VALID, reg_key_cfg_onu1, key_cfg_onu1->key_1_valid);
    reg_key_cfg_onu1 = RU_FIELD_SET(0, HSP_TX_ENC, KEY_CFG_ONU1, KEY_2_VALID, reg_key_cfg_onu1, key_cfg_onu1->key_2_valid);
    reg_key_cfg_onu1 = RU_FIELD_SET(0, HSP_TX_ENC, KEY_CFG_ONU1, KEY_SEL, reg_key_cfg_onu1, key_cfg_onu1->key_sel);
    reg_key_cfg_onu1 = RU_FIELD_SET(0, HSP_TX_ENC, KEY_CFG_ONU1, KEY_1_TYPE, reg_key_cfg_onu1, key_cfg_onu1->key_1_type);
    reg_key_cfg_onu1 = RU_FIELD_SET(0, HSP_TX_ENC, KEY_CFG_ONU1, KEY_2_TYPE, reg_key_cfg_onu1, key_cfg_onu1->key_2_type);

    RU_REG_WRITE(0, HSP_TX_ENC, KEY_CFG_ONU1, reg_key_cfg_onu1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_key_cfg_onu1_get(hsp_tx_enc_key_cfg_onu1 *key_cfg_onu1)
{
    uint32_t reg_key_cfg_onu1;

#ifdef VALIDATE_PARMS
    if(!key_cfg_onu1)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_ENC, KEY_CFG_ONU1, reg_key_cfg_onu1);

    key_cfg_onu1->key_1_valid = RU_FIELD_GET(0, HSP_TX_ENC, KEY_CFG_ONU1, KEY_1_VALID, reg_key_cfg_onu1);
    key_cfg_onu1->key_2_valid = RU_FIELD_GET(0, HSP_TX_ENC, KEY_CFG_ONU1, KEY_2_VALID, reg_key_cfg_onu1);
    key_cfg_onu1->key_sel = RU_FIELD_GET(0, HSP_TX_ENC, KEY_CFG_ONU1, KEY_SEL, reg_key_cfg_onu1);
    key_cfg_onu1->key_1_type = RU_FIELD_GET(0, HSP_TX_ENC, KEY_CFG_ONU1, KEY_1_TYPE, reg_key_cfg_onu1);
    key_cfg_onu1->key_2_type = RU_FIELD_GET(0, HSP_TX_ENC, KEY_CFG_ONU1, KEY_2_TYPE, reg_key_cfg_onu1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_key_cfg_onu2_set(const hsp_tx_enc_key_cfg_onu2 *key_cfg_onu2)
{
    uint32_t reg_key_cfg_onu2=0;

#ifdef VALIDATE_PARMS
    if(!key_cfg_onu2)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((key_cfg_onu2->key_1_valid >= _1BITS_MAX_VAL_) ||
       (key_cfg_onu2->key_2_valid >= _1BITS_MAX_VAL_) ||
       (key_cfg_onu2->key_sel >= _1BITS_MAX_VAL_) ||
       (key_cfg_onu2->key_1_type >= _3BITS_MAX_VAL_) ||
       (key_cfg_onu2->key_2_type >= _3BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_key_cfg_onu2 = RU_FIELD_SET(0, HSP_TX_ENC, KEY_CFG_ONU2, KEY_1_VALID, reg_key_cfg_onu2, key_cfg_onu2->key_1_valid);
    reg_key_cfg_onu2 = RU_FIELD_SET(0, HSP_TX_ENC, KEY_CFG_ONU2, KEY_2_VALID, reg_key_cfg_onu2, key_cfg_onu2->key_2_valid);
    reg_key_cfg_onu2 = RU_FIELD_SET(0, HSP_TX_ENC, KEY_CFG_ONU2, KEY_SEL, reg_key_cfg_onu2, key_cfg_onu2->key_sel);
    reg_key_cfg_onu2 = RU_FIELD_SET(0, HSP_TX_ENC, KEY_CFG_ONU2, KEY_1_TYPE, reg_key_cfg_onu2, key_cfg_onu2->key_1_type);
    reg_key_cfg_onu2 = RU_FIELD_SET(0, HSP_TX_ENC, KEY_CFG_ONU2, KEY_2_TYPE, reg_key_cfg_onu2, key_cfg_onu2->key_2_type);

    RU_REG_WRITE(0, HSP_TX_ENC, KEY_CFG_ONU2, reg_key_cfg_onu2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_key_cfg_onu2_get(hsp_tx_enc_key_cfg_onu2 *key_cfg_onu2)
{
    uint32_t reg_key_cfg_onu2;

#ifdef VALIDATE_PARMS
    if(!key_cfg_onu2)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_ENC, KEY_CFG_ONU2, reg_key_cfg_onu2);

    key_cfg_onu2->key_1_valid = RU_FIELD_GET(0, HSP_TX_ENC, KEY_CFG_ONU2, KEY_1_VALID, reg_key_cfg_onu2);
    key_cfg_onu2->key_2_valid = RU_FIELD_GET(0, HSP_TX_ENC, KEY_CFG_ONU2, KEY_2_VALID, reg_key_cfg_onu2);
    key_cfg_onu2->key_sel = RU_FIELD_GET(0, HSP_TX_ENC, KEY_CFG_ONU2, KEY_SEL, reg_key_cfg_onu2);
    key_cfg_onu2->key_1_type = RU_FIELD_GET(0, HSP_TX_ENC, KEY_CFG_ONU2, KEY_1_TYPE, reg_key_cfg_onu2);
    key_cfg_onu2->key_2_type = RU_FIELD_GET(0, HSP_TX_ENC, KEY_CFG_ONU2, KEY_2_TYPE, reg_key_cfg_onu2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_ploam_load_set(bdmf_boolean ploamik_onu1, bdmf_boolean ploamik_onu2, bdmf_boolean ploamik_bcst)
{
    uint32_t reg_ploam_load=0;

#ifdef VALIDATE_PARMS
    if((ploamik_onu1 >= _1BITS_MAX_VAL_) ||
       (ploamik_onu2 >= _1BITS_MAX_VAL_) ||
       (ploamik_bcst >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ploam_load = RU_FIELD_SET(0, HSP_TX_ENC, PLOAM_LOAD, PLOAMIK_ONU1, reg_ploam_load, ploamik_onu1);
    reg_ploam_load = RU_FIELD_SET(0, HSP_TX_ENC, PLOAM_LOAD, PLOAMIK_ONU2, reg_ploam_load, ploamik_onu2);
    reg_ploam_load = RU_FIELD_SET(0, HSP_TX_ENC, PLOAM_LOAD, PLOAMIK_BCST, reg_ploam_load, ploamik_bcst);

    RU_REG_WRITE(0, HSP_TX_ENC, PLOAM_LOAD, reg_ploam_load);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_ploam_load_get(bdmf_boolean *ploamik_onu1, bdmf_boolean *ploamik_onu2, bdmf_boolean *ploamik_bcst)
{
    uint32_t reg_ploam_load;

#ifdef VALIDATE_PARMS
    if(!ploamik_onu1 || !ploamik_onu2 || !ploamik_bcst)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_ENC, PLOAM_LOAD, reg_ploam_load);

    *ploamik_onu1 = RU_FIELD_GET(0, HSP_TX_ENC, PLOAM_LOAD, PLOAMIK_ONU1, reg_ploam_load);
    *ploamik_onu2 = RU_FIELD_GET(0, HSP_TX_ENC, PLOAM_LOAD, PLOAMIK_ONU2, reg_ploam_load);
    *ploamik_bcst = RU_FIELD_GET(0, HSP_TX_ENC, PLOAM_LOAD, PLOAMIK_BCST, reg_ploam_load);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_crypto_cnt_inc_cfg_set(bdmf_boolean op)
{
    uint32_t reg_crypto_cnt_inc_cfg=0;

#ifdef VALIDATE_PARMS
    if((op >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_crypto_cnt_inc_cfg = RU_FIELD_SET(0, HSP_TX_ENC, CRYPTO_CNT_INC_CFG, OP, reg_crypto_cnt_inc_cfg, op);

    RU_REG_WRITE(0, HSP_TX_ENC, CRYPTO_CNT_INC_CFG, reg_crypto_cnt_inc_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_crypto_cnt_inc_cfg_get(bdmf_boolean *op)
{
    uint32_t reg_crypto_cnt_inc_cfg;

#ifdef VALIDATE_PARMS
    if(!op)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_ENC, CRYPTO_CNT_INC_CFG, reg_crypto_cnt_inc_cfg);

    *op = RU_FIELD_GET(0, HSP_TX_ENC, CRYPTO_CNT_INC_CFG, OP, reg_crypto_cnt_inc_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_pyld_enc_key1_onu1_set(uint32_t pyld_enc_key1_onu1_table, uint32_t value)
{
    uint32_t reg_pyld_enc_key1_onu1=0;

#ifdef VALIDATE_PARMS
    if((pyld_enc_key1_onu1_table >= 8))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_pyld_enc_key1_onu1 = RU_FIELD_SET(0, HSP_TX_ENC, PYLD_ENC_KEY1_ONU1, VALUE, reg_pyld_enc_key1_onu1, value);

    RU_REG_RAM_WRITE(0, pyld_enc_key1_onu1_table, HSP_TX_ENC, PYLD_ENC_KEY1_ONU1, reg_pyld_enc_key1_onu1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_pyld_enc_key1_onu1_get(uint32_t pyld_enc_key1_onu1_table, uint32_t *value)
{
    uint32_t reg_pyld_enc_key1_onu1;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((pyld_enc_key1_onu1_table >= 8))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, pyld_enc_key1_onu1_table, HSP_TX_ENC, PYLD_ENC_KEY1_ONU1, reg_pyld_enc_key1_onu1);

    *value = RU_FIELD_GET(0, HSP_TX_ENC, PYLD_ENC_KEY1_ONU1, VALUE, reg_pyld_enc_key1_onu1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_pyld_enc_key2_onu1_set(uint32_t pyld_enc_key2_onu1_table, uint32_t value)
{
    uint32_t reg_pyld_enc_key2_onu1=0;

#ifdef VALIDATE_PARMS
    if((pyld_enc_key2_onu1_table >= 8))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_pyld_enc_key2_onu1 = RU_FIELD_SET(0, HSP_TX_ENC, PYLD_ENC_KEY2_ONU1, VALUE, reg_pyld_enc_key2_onu1, value);

    RU_REG_RAM_WRITE(0, pyld_enc_key2_onu1_table, HSP_TX_ENC, PYLD_ENC_KEY2_ONU1, reg_pyld_enc_key2_onu1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_pyld_enc_key2_onu1_get(uint32_t pyld_enc_key2_onu1_table, uint32_t *value)
{
    uint32_t reg_pyld_enc_key2_onu1;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((pyld_enc_key2_onu1_table >= 8))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, pyld_enc_key2_onu1_table, HSP_TX_ENC, PYLD_ENC_KEY2_ONU1, reg_pyld_enc_key2_onu1);

    *value = RU_FIELD_GET(0, HSP_TX_ENC, PYLD_ENC_KEY2_ONU1, VALUE, reg_pyld_enc_key2_onu1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_pyld_enc_key1_onu2_set(uint32_t pyld_enc_key1_onu2_table, uint32_t value)
{
    uint32_t reg_pyld_enc_key1_onu2=0;

#ifdef VALIDATE_PARMS
    if((pyld_enc_key1_onu2_table >= 8))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_pyld_enc_key1_onu2 = RU_FIELD_SET(0, HSP_TX_ENC, PYLD_ENC_KEY1_ONU2, VALUE, reg_pyld_enc_key1_onu2, value);

    RU_REG_RAM_WRITE(0, pyld_enc_key1_onu2_table, HSP_TX_ENC, PYLD_ENC_KEY1_ONU2, reg_pyld_enc_key1_onu2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_pyld_enc_key1_onu2_get(uint32_t pyld_enc_key1_onu2_table, uint32_t *value)
{
    uint32_t reg_pyld_enc_key1_onu2;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((pyld_enc_key1_onu2_table >= 8))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, pyld_enc_key1_onu2_table, HSP_TX_ENC, PYLD_ENC_KEY1_ONU2, reg_pyld_enc_key1_onu2);

    *value = RU_FIELD_GET(0, HSP_TX_ENC, PYLD_ENC_KEY1_ONU2, VALUE, reg_pyld_enc_key1_onu2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_pyld_enc_key2_onu2_set(uint32_t pyld_enc_key2_onu2_table, uint32_t value)
{
    uint32_t reg_pyld_enc_key2_onu2=0;

#ifdef VALIDATE_PARMS
    if((pyld_enc_key2_onu2_table >= 8))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_pyld_enc_key2_onu2 = RU_FIELD_SET(0, HSP_TX_ENC, PYLD_ENC_KEY2_ONU2, VALUE, reg_pyld_enc_key2_onu2, value);

    RU_REG_RAM_WRITE(0, pyld_enc_key2_onu2_table, HSP_TX_ENC, PYLD_ENC_KEY2_ONU2, reg_pyld_enc_key2_onu2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_pyld_enc_key2_onu2_get(uint32_t pyld_enc_key2_onu2_table, uint32_t *value)
{
    uint32_t reg_pyld_enc_key2_onu2;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((pyld_enc_key2_onu2_table >= 8))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, pyld_enc_key2_onu2_table, HSP_TX_ENC, PYLD_ENC_KEY2_ONU2, reg_pyld_enc_key2_onu2);

    *value = RU_FIELD_GET(0, HSP_TX_ENC, PYLD_ENC_KEY2_ONU2, VALUE, reg_pyld_enc_key2_onu2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_ploamik_onu1_set(uint32_t ploamik_onu1_table, uint32_t value)
{
    uint32_t reg_ploamik_onu1=0;

#ifdef VALIDATE_PARMS
    if((ploamik_onu1_table >= 4))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ploamik_onu1 = RU_FIELD_SET(0, HSP_TX_ENC, PLOAMIK_ONU1, VALUE, reg_ploamik_onu1, value);

    RU_REG_RAM_WRITE(0, ploamik_onu1_table, HSP_TX_ENC, PLOAMIK_ONU1, reg_ploamik_onu1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_ploamik_onu1_get(uint32_t ploamik_onu1_table, uint32_t *value)
{
    uint32_t reg_ploamik_onu1;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ploamik_onu1_table >= 4))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, ploamik_onu1_table, HSP_TX_ENC, PLOAMIK_ONU1, reg_ploamik_onu1);

    *value = RU_FIELD_GET(0, HSP_TX_ENC, PLOAMIK_ONU1, VALUE, reg_ploamik_onu1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_ploamik_onu2_set(uint32_t ploamik_onu2_table, uint32_t value)
{
    uint32_t reg_ploamik_onu2=0;

#ifdef VALIDATE_PARMS
    if((ploamik_onu2_table >= 4))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ploamik_onu2 = RU_FIELD_SET(0, HSP_TX_ENC, PLOAMIK_ONU2, VALUE, reg_ploamik_onu2, value);

    RU_REG_RAM_WRITE(0, ploamik_onu2_table, HSP_TX_ENC, PLOAMIK_ONU2, reg_ploamik_onu2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_ploamik_onu2_get(uint32_t ploamik_onu2_table, uint32_t *value)
{
    uint32_t reg_ploamik_onu2;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ploamik_onu2_table >= 4))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, ploamik_onu2_table, HSP_TX_ENC, PLOAMIK_ONU2, reg_ploamik_onu2);

    *value = RU_FIELD_GET(0, HSP_TX_ENC, PLOAMIK_ONU2, VALUE, reg_ploamik_onu2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_ploamik_dflt_set(uint32_t ploamik_dflt_table, uint32_t value)
{
    uint32_t reg_ploamik_dflt=0;

#ifdef VALIDATE_PARMS
    if((ploamik_dflt_table >= 4))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ploamik_dflt = RU_FIELD_SET(0, HSP_TX_ENC, PLOAMIK_DFLT, VALUE, reg_ploamik_dflt, value);

    RU_REG_RAM_WRITE(0, ploamik_dflt_table, HSP_TX_ENC, PLOAMIK_DFLT, reg_ploamik_dflt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_ploamik_dflt_get(uint32_t ploamik_dflt_table, uint32_t *value)
{
    uint32_t reg_ploamik_dflt;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ploamik_dflt_table >= 4))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, ploamik_dflt_table, HSP_TX_ENC, PLOAMIK_DFLT, reg_ploamik_dflt);

    *value = RU_FIELD_GET(0, HSP_TX_ENC, PLOAMIK_DFLT, VALUE, reg_ploamik_dflt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu1_0_set(uint32_t value)
{
    uint32_t reg_cmac_k2_onu1_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_cmac_k2_onu1_0 = RU_FIELD_SET(0, HSP_TX_ENC, CMAC_K2_ONU1_0, VALUE, reg_cmac_k2_onu1_0, value);

    RU_REG_WRITE(0, HSP_TX_ENC, CMAC_K2_ONU1_0, reg_cmac_k2_onu1_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu1_0_get(uint32_t *value)
{
    uint32_t reg_cmac_k2_onu1_0;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_ENC, CMAC_K2_ONU1_0, reg_cmac_k2_onu1_0);

    *value = RU_FIELD_GET(0, HSP_TX_ENC, CMAC_K2_ONU1_0, VALUE, reg_cmac_k2_onu1_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu1_1_set(uint32_t value)
{
    uint32_t reg_cmac_k2_onu1_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_cmac_k2_onu1_1 = RU_FIELD_SET(0, HSP_TX_ENC, CMAC_K2_ONU1_1, VALUE, reg_cmac_k2_onu1_1, value);

    RU_REG_WRITE(0, HSP_TX_ENC, CMAC_K2_ONU1_1, reg_cmac_k2_onu1_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu1_1_get(uint32_t *value)
{
    uint32_t reg_cmac_k2_onu1_1;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_ENC, CMAC_K2_ONU1_1, reg_cmac_k2_onu1_1);

    *value = RU_FIELD_GET(0, HSP_TX_ENC, CMAC_K2_ONU1_1, VALUE, reg_cmac_k2_onu1_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu1_2_set(uint32_t value)
{
    uint32_t reg_cmac_k2_onu1_2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_cmac_k2_onu1_2 = RU_FIELD_SET(0, HSP_TX_ENC, CMAC_K2_ONU1_2, VALUE, reg_cmac_k2_onu1_2, value);

    RU_REG_WRITE(0, HSP_TX_ENC, CMAC_K2_ONU1_2, reg_cmac_k2_onu1_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu1_2_get(uint32_t *value)
{
    uint32_t reg_cmac_k2_onu1_2;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_ENC, CMAC_K2_ONU1_2, reg_cmac_k2_onu1_2);

    *value = RU_FIELD_GET(0, HSP_TX_ENC, CMAC_K2_ONU1_2, VALUE, reg_cmac_k2_onu1_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu1_3_set(uint32_t value)
{
    uint32_t reg_cmac_k2_onu1_3=0;

#ifdef VALIDATE_PARMS
#endif

    reg_cmac_k2_onu1_3 = RU_FIELD_SET(0, HSP_TX_ENC, CMAC_K2_ONU1_3, VALUE, reg_cmac_k2_onu1_3, value);

    RU_REG_WRITE(0, HSP_TX_ENC, CMAC_K2_ONU1_3, reg_cmac_k2_onu1_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu1_3_get(uint32_t *value)
{
    uint32_t reg_cmac_k2_onu1_3;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_ENC, CMAC_K2_ONU1_3, reg_cmac_k2_onu1_3);

    *value = RU_FIELD_GET(0, HSP_TX_ENC, CMAC_K2_ONU1_3, VALUE, reg_cmac_k2_onu1_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu2_0_set(uint32_t value)
{
    uint32_t reg_cmac_k2_onu2_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_cmac_k2_onu2_0 = RU_FIELD_SET(0, HSP_TX_ENC, CMAC_K2_ONU2_0, VALUE, reg_cmac_k2_onu2_0, value);

    RU_REG_WRITE(0, HSP_TX_ENC, CMAC_K2_ONU2_0, reg_cmac_k2_onu2_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu2_0_get(uint32_t *value)
{
    uint32_t reg_cmac_k2_onu2_0;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_ENC, CMAC_K2_ONU2_0, reg_cmac_k2_onu2_0);

    *value = RU_FIELD_GET(0, HSP_TX_ENC, CMAC_K2_ONU2_0, VALUE, reg_cmac_k2_onu2_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu2_1_set(uint32_t value)
{
    uint32_t reg_cmac_k2_onu2_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_cmac_k2_onu2_1 = RU_FIELD_SET(0, HSP_TX_ENC, CMAC_K2_ONU2_1, VALUE, reg_cmac_k2_onu2_1, value);

    RU_REG_WRITE(0, HSP_TX_ENC, CMAC_K2_ONU2_1, reg_cmac_k2_onu2_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu2_1_get(uint32_t *value)
{
    uint32_t reg_cmac_k2_onu2_1;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_ENC, CMAC_K2_ONU2_1, reg_cmac_k2_onu2_1);

    *value = RU_FIELD_GET(0, HSP_TX_ENC, CMAC_K2_ONU2_1, VALUE, reg_cmac_k2_onu2_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu2_2_set(uint32_t value)
{
    uint32_t reg_cmac_k2_onu2_2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_cmac_k2_onu2_2 = RU_FIELD_SET(0, HSP_TX_ENC, CMAC_K2_ONU2_2, VALUE, reg_cmac_k2_onu2_2, value);

    RU_REG_WRITE(0, HSP_TX_ENC, CMAC_K2_ONU2_2, reg_cmac_k2_onu2_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu2_2_get(uint32_t *value)
{
    uint32_t reg_cmac_k2_onu2_2;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_ENC, CMAC_K2_ONU2_2, reg_cmac_k2_onu2_2);

    *value = RU_FIELD_GET(0, HSP_TX_ENC, CMAC_K2_ONU2_2, VALUE, reg_cmac_k2_onu2_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu2_3_set(uint32_t value)
{
    uint32_t reg_cmac_k2_onu2_3=0;

#ifdef VALIDATE_PARMS
#endif

    reg_cmac_k2_onu2_3 = RU_FIELD_SET(0, HSP_TX_ENC, CMAC_K2_ONU2_3, VALUE, reg_cmac_k2_onu2_3, value);

    RU_REG_WRITE(0, HSP_TX_ENC, CMAC_K2_ONU2_3, reg_cmac_k2_onu2_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_onu2_3_get(uint32_t *value)
{
    uint32_t reg_cmac_k2_onu2_3;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_ENC, CMAC_K2_ONU2_3, reg_cmac_k2_onu2_3);

    *value = RU_FIELD_GET(0, HSP_TX_ENC, CMAC_K2_ONU2_3, VALUE, reg_cmac_k2_onu2_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_dflt_0_set(uint32_t value)
{
    uint32_t reg_cmac_k2_dflt_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_cmac_k2_dflt_0 = RU_FIELD_SET(0, HSP_TX_ENC, CMAC_K2_DFLT_0, VALUE, reg_cmac_k2_dflt_0, value);

    RU_REG_WRITE(0, HSP_TX_ENC, CMAC_K2_DFLT_0, reg_cmac_k2_dflt_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_dflt_0_get(uint32_t *value)
{
    uint32_t reg_cmac_k2_dflt_0;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_ENC, CMAC_K2_DFLT_0, reg_cmac_k2_dflt_0);

    *value = RU_FIELD_GET(0, HSP_TX_ENC, CMAC_K2_DFLT_0, VALUE, reg_cmac_k2_dflt_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_dflt_1_set(uint32_t value)
{
    uint32_t reg_cmac_k2_dflt_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_cmac_k2_dflt_1 = RU_FIELD_SET(0, HSP_TX_ENC, CMAC_K2_DFLT_1, VALUE, reg_cmac_k2_dflt_1, value);

    RU_REG_WRITE(0, HSP_TX_ENC, CMAC_K2_DFLT_1, reg_cmac_k2_dflt_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_dflt_1_get(uint32_t *value)
{
    uint32_t reg_cmac_k2_dflt_1;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_ENC, CMAC_K2_DFLT_1, reg_cmac_k2_dflt_1);

    *value = RU_FIELD_GET(0, HSP_TX_ENC, CMAC_K2_DFLT_1, VALUE, reg_cmac_k2_dflt_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_dflt_2_set(uint32_t value)
{
    uint32_t reg_cmac_k2_dflt_2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_cmac_k2_dflt_2 = RU_FIELD_SET(0, HSP_TX_ENC, CMAC_K2_DFLT_2, VALUE, reg_cmac_k2_dflt_2, value);

    RU_REG_WRITE(0, HSP_TX_ENC, CMAC_K2_DFLT_2, reg_cmac_k2_dflt_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_dflt_2_get(uint32_t *value)
{
    uint32_t reg_cmac_k2_dflt_2;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_ENC, CMAC_K2_DFLT_2, reg_cmac_k2_dflt_2);

    *value = RU_FIELD_GET(0, HSP_TX_ENC, CMAC_K2_DFLT_2, VALUE, reg_cmac_k2_dflt_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_dflt_3_set(uint32_t value)
{
    uint32_t reg_cmac_k2_dflt_3=0;

#ifdef VALIDATE_PARMS
#endif

    reg_cmac_k2_dflt_3 = RU_FIELD_SET(0, HSP_TX_ENC, CMAC_K2_DFLT_3, VALUE, reg_cmac_k2_dflt_3, value);

    RU_REG_WRITE(0, HSP_TX_ENC, CMAC_K2_DFLT_3, reg_cmac_k2_dflt_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_enc_cmac_k2_dflt_3_get(uint32_t *value)
{
    uint32_t reg_cmac_k2_dflt_3;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_ENC, CMAC_K2_DFLT_3, reg_cmac_k2_dflt_3);

    *value = RU_FIELD_GET(0, HSP_TX_ENC, CMAC_K2_DFLT_3, VALUE, reg_cmac_k2_dflt_3);

    return BDMF_ERR_OK;
}

