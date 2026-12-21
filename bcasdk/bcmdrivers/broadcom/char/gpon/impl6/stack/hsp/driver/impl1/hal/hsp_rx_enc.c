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
#include "hsp_rx_enc.h"

bdmf_error_t ag_drv_hsp_rx_enc_key1_mcst_set(uint32_t key1_mcst_table, uint32_t value)
{
    uint32_t reg_key1_mcst=0;

#ifdef VALIDATE_PARMS
    if((key1_mcst_table >= 8))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_key1_mcst = RU_FIELD_SET(0, HSP_RX_ENC, KEY1_MCST, VALUE, reg_key1_mcst, value);

    RU_REG_RAM_WRITE(0, key1_mcst_table, HSP_RX_ENC, KEY1_MCST, reg_key1_mcst);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_key1_mcst_get(uint32_t key1_mcst_table, uint32_t *value)
{
    uint32_t reg_key1_mcst;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((key1_mcst_table >= 8))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, key1_mcst_table, HSP_RX_ENC, KEY1_MCST, reg_key1_mcst);

    *value = RU_FIELD_GET(0, HSP_RX_ENC, KEY1_MCST, VALUE, reg_key1_mcst);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_key2_mcst_set(uint32_t key2_mcst_table, uint32_t value)
{
    uint32_t reg_key2_mcst=0;

#ifdef VALIDATE_PARMS
    if((key2_mcst_table >= 8))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_key2_mcst = RU_FIELD_SET(0, HSP_RX_ENC, KEY2_MCST, VALUE, reg_key2_mcst, value);

    RU_REG_RAM_WRITE(0, key2_mcst_table, HSP_RX_ENC, KEY2_MCST, reg_key2_mcst);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_key2_mcst_get(uint32_t key2_mcst_table, uint32_t *value)
{
    uint32_t reg_key2_mcst;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((key2_mcst_table >= 8))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, key2_mcst_table, HSP_RX_ENC, KEY2_MCST, reg_key2_mcst);

    *value = RU_FIELD_GET(0, HSP_RX_ENC, KEY2_MCST, VALUE, reg_key2_mcst);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_key_valid_set(const hsp_rx_enc_key_valid *key_valid)
{
    uint32_t reg_key_valid=0;

#ifdef VALIDATE_PARMS
    if(!key_valid)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((key_valid->key1_onu1 >= _1BITS_MAX_VAL_) ||
       (key_valid->key2_onu1 >= _1BITS_MAX_VAL_) ||
       (key_valid->key1_onu2 >= _1BITS_MAX_VAL_) ||
       (key_valid->key2_onu2 >= _1BITS_MAX_VAL_) ||
       (key_valid->key1_mcst >= _1BITS_MAX_VAL_) ||
       (key_valid->key2_mcst >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_key_valid = RU_FIELD_SET(0, HSP_RX_ENC, KEY_VALID, KEY1_ONU1, reg_key_valid, key_valid->key1_onu1);
    reg_key_valid = RU_FIELD_SET(0, HSP_RX_ENC, KEY_VALID, KEY2_ONU1, reg_key_valid, key_valid->key2_onu1);
    reg_key_valid = RU_FIELD_SET(0, HSP_RX_ENC, KEY_VALID, KEY1_ONU2, reg_key_valid, key_valid->key1_onu2);
    reg_key_valid = RU_FIELD_SET(0, HSP_RX_ENC, KEY_VALID, KEY2_ONU2, reg_key_valid, key_valid->key2_onu2);
    reg_key_valid = RU_FIELD_SET(0, HSP_RX_ENC, KEY_VALID, KEY1_MCST, reg_key_valid, key_valid->key1_mcst);
    reg_key_valid = RU_FIELD_SET(0, HSP_RX_ENC, KEY_VALID, KEY2_MCST, reg_key_valid, key_valid->key2_mcst);

    RU_REG_WRITE(0, HSP_RX_ENC, KEY_VALID, reg_key_valid);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_key_valid_get(hsp_rx_enc_key_valid *key_valid)
{
    uint32_t reg_key_valid;

#ifdef VALIDATE_PARMS
    if(!key_valid)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_ENC, KEY_VALID, reg_key_valid);

    key_valid->key1_onu1 = RU_FIELD_GET(0, HSP_RX_ENC, KEY_VALID, KEY1_ONU1, reg_key_valid);
    key_valid->key2_onu1 = RU_FIELD_GET(0, HSP_RX_ENC, KEY_VALID, KEY2_ONU1, reg_key_valid);
    key_valid->key1_onu2 = RU_FIELD_GET(0, HSP_RX_ENC, KEY_VALID, KEY1_ONU2, reg_key_valid);
    key_valid->key2_onu2 = RU_FIELD_GET(0, HSP_RX_ENC, KEY_VALID, KEY2_ONU2, reg_key_valid);
    key_valid->key1_mcst = RU_FIELD_GET(0, HSP_RX_ENC, KEY_VALID, KEY1_MCST, reg_key_valid);
    key_valid->key2_mcst = RU_FIELD_GET(0, HSP_RX_ENC, KEY_VALID, KEY2_MCST, reg_key_valid);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_ploam_load_set(bdmf_boolean ploamik_onu1, bdmf_boolean ploamik_onu2, bdmf_boolean ploamik_bcst)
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

    reg_ploam_load = RU_FIELD_SET(0, HSP_RX_ENC, PLOAM_LOAD, PLOAMIK_ONU1, reg_ploam_load, ploamik_onu1);
    reg_ploam_load = RU_FIELD_SET(0, HSP_RX_ENC, PLOAM_LOAD, PLOAMIK_ONU2, reg_ploam_load, ploamik_onu2);
    reg_ploam_load = RU_FIELD_SET(0, HSP_RX_ENC, PLOAM_LOAD, PLOAMIK_BCST, reg_ploam_load, ploamik_bcst);

    RU_REG_WRITE(0, HSP_RX_ENC, PLOAM_LOAD, reg_ploam_load);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_ploam_load_get(bdmf_boolean *ploamik_onu1, bdmf_boolean *ploamik_onu2, bdmf_boolean *ploamik_bcst)
{
    uint32_t reg_ploam_load;

#ifdef VALIDATE_PARMS
    if(!ploamik_onu1 || !ploamik_onu2 || !ploamik_bcst)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_ENC, PLOAM_LOAD, reg_ploam_load);

    *ploamik_onu1 = RU_FIELD_GET(0, HSP_RX_ENC, PLOAM_LOAD, PLOAMIK_ONU1, reg_ploam_load);
    *ploamik_onu2 = RU_FIELD_GET(0, HSP_RX_ENC, PLOAM_LOAD, PLOAMIK_ONU2, reg_ploam_load);
    *ploamik_bcst = RU_FIELD_GET(0, HSP_RX_ENC, PLOAM_LOAD, PLOAMIK_BCST, reg_ploam_load);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_type_set(const hsp_rx_enc_type *type)
{
    uint32_t reg_type=0;

#ifdef VALIDATE_PARMS
    if(!type)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((type->unicast1_key1_type >= _3BITS_MAX_VAL_) ||
       (type->unicast1_key2_type >= _3BITS_MAX_VAL_) ||
       (type->unicast2_key1_type >= _3BITS_MAX_VAL_) ||
       (type->unicast2_key2_type >= _3BITS_MAX_VAL_) ||
       (type->multicast_key1_type >= _3BITS_MAX_VAL_) ||
       (type->multicast_key2_type >= _3BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_type = RU_FIELD_SET(0, HSP_RX_ENC, TYPE, UNICAST1_KEY1_TYPE, reg_type, type->unicast1_key1_type);
    reg_type = RU_FIELD_SET(0, HSP_RX_ENC, TYPE, UNICAST1_KEY2_TYPE, reg_type, type->unicast1_key2_type);
    reg_type = RU_FIELD_SET(0, HSP_RX_ENC, TYPE, UNICAST2_KEY1_TYPE, reg_type, type->unicast2_key1_type);
    reg_type = RU_FIELD_SET(0, HSP_RX_ENC, TYPE, UNICAST2_KEY2_TYPE, reg_type, type->unicast2_key2_type);
    reg_type = RU_FIELD_SET(0, HSP_RX_ENC, TYPE, MULTICAST_KEY1_TYPE, reg_type, type->multicast_key1_type);
    reg_type = RU_FIELD_SET(0, HSP_RX_ENC, TYPE, MULTICAST_KEY2_TYPE, reg_type, type->multicast_key2_type);

    RU_REG_WRITE(0, HSP_RX_ENC, TYPE, reg_type);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_type_get(hsp_rx_enc_type *type)
{
    uint32_t reg_type;

#ifdef VALIDATE_PARMS
    if(!type)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_ENC, TYPE, reg_type);

    type->unicast1_key1_type = RU_FIELD_GET(0, HSP_RX_ENC, TYPE, UNICAST1_KEY1_TYPE, reg_type);
    type->unicast1_key2_type = RU_FIELD_GET(0, HSP_RX_ENC, TYPE, UNICAST1_KEY2_TYPE, reg_type);
    type->unicast2_key1_type = RU_FIELD_GET(0, HSP_RX_ENC, TYPE, UNICAST2_KEY1_TYPE, reg_type);
    type->unicast2_key2_type = RU_FIELD_GET(0, HSP_RX_ENC, TYPE, UNICAST2_KEY2_TYPE, reg_type);
    type->multicast_key1_type = RU_FIELD_GET(0, HSP_RX_ENC, TYPE, MULTICAST_KEY1_TYPE, reg_type);
    type->multicast_key2_type = RU_FIELD_GET(0, HSP_RX_ENC, TYPE, MULTICAST_KEY2_TYPE, reg_type);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_ploamik_onu1_set(uint32_t ploamik_onu1_table, uint32_t value)
{
    uint32_t reg_ploamik_onu1=0;

#ifdef VALIDATE_PARMS
    if((ploamik_onu1_table >= 4))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ploamik_onu1 = RU_FIELD_SET(0, HSP_RX_ENC, PLOAMIK_ONU1, VALUE, reg_ploamik_onu1, value);

    RU_REG_RAM_WRITE(0, ploamik_onu1_table, HSP_RX_ENC, PLOAMIK_ONU1, reg_ploamik_onu1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_ploamik_onu1_get(uint32_t ploamik_onu1_table, uint32_t *value)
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

    RU_REG_RAM_READ(0, ploamik_onu1_table, HSP_RX_ENC, PLOAMIK_ONU1, reg_ploamik_onu1);

    *value = RU_FIELD_GET(0, HSP_RX_ENC, PLOAMIK_ONU1, VALUE, reg_ploamik_onu1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_ploamik_onu2_set(uint32_t ploamik_onu2_table, uint32_t value)
{
    uint32_t reg_ploamik_onu2=0;

#ifdef VALIDATE_PARMS
    if((ploamik_onu2_table >= 4))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ploamik_onu2 = RU_FIELD_SET(0, HSP_RX_ENC, PLOAMIK_ONU2, VALUE, reg_ploamik_onu2, value);

    RU_REG_RAM_WRITE(0, ploamik_onu2_table, HSP_RX_ENC, PLOAMIK_ONU2, reg_ploamik_onu2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_ploamik_onu2_get(uint32_t ploamik_onu2_table, uint32_t *value)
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

    RU_REG_RAM_READ(0, ploamik_onu2_table, HSP_RX_ENC, PLOAMIK_ONU2, reg_ploamik_onu2);

    *value = RU_FIELD_GET(0, HSP_RX_ENC, PLOAMIK_ONU2, VALUE, reg_ploamik_onu2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_ploamik_bcst_set(uint32_t ploamik_bcst_table, uint32_t value)
{
    uint32_t reg_ploamik_bcst=0;

#ifdef VALIDATE_PARMS
    if((ploamik_bcst_table >= 4))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ploamik_bcst = RU_FIELD_SET(0, HSP_RX_ENC, PLOAMIK_BCST, VALUE, reg_ploamik_bcst, value);

    RU_REG_RAM_WRITE(0, ploamik_bcst_table, HSP_RX_ENC, PLOAMIK_BCST, reg_ploamik_bcst);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_ploamik_bcst_get(uint32_t ploamik_bcst_table, uint32_t *value)
{
    uint32_t reg_ploamik_bcst;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ploamik_bcst_table >= 4))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, ploamik_bcst_table, HSP_RX_ENC, PLOAMIK_BCST, reg_ploamik_bcst);

    *value = RU_FIELD_GET(0, HSP_RX_ENC, PLOAMIK_BCST, VALUE, reg_ploamik_bcst);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu1_0_set(uint32_t value)
{
    uint32_t reg_cmack2_onu1_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_cmack2_onu1_0 = RU_FIELD_SET(0, HSP_RX_ENC, CMACK2_ONU1_0, VALUE, reg_cmack2_onu1_0, value);

    RU_REG_WRITE(0, HSP_RX_ENC, CMACK2_ONU1_0, reg_cmack2_onu1_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu1_0_get(uint32_t *value)
{
    uint32_t reg_cmack2_onu1_0;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_ENC, CMACK2_ONU1_0, reg_cmack2_onu1_0);

    *value = RU_FIELD_GET(0, HSP_RX_ENC, CMACK2_ONU1_0, VALUE, reg_cmack2_onu1_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu1_1_set(uint32_t value)
{
    uint32_t reg_cmack2_onu1_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_cmack2_onu1_1 = RU_FIELD_SET(0, HSP_RX_ENC, CMACK2_ONU1_1, VALUE, reg_cmack2_onu1_1, value);

    RU_REG_WRITE(0, HSP_RX_ENC, CMACK2_ONU1_1, reg_cmack2_onu1_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu1_1_get(uint32_t *value)
{
    uint32_t reg_cmack2_onu1_1;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_ENC, CMACK2_ONU1_1, reg_cmack2_onu1_1);

    *value = RU_FIELD_GET(0, HSP_RX_ENC, CMACK2_ONU1_1, VALUE, reg_cmack2_onu1_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu1_2_set(uint32_t value)
{
    uint32_t reg_cmack2_onu1_2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_cmack2_onu1_2 = RU_FIELD_SET(0, HSP_RX_ENC, CMACK2_ONU1_2, VALUE, reg_cmack2_onu1_2, value);

    RU_REG_WRITE(0, HSP_RX_ENC, CMACK2_ONU1_2, reg_cmack2_onu1_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu1_2_get(uint32_t *value)
{
    uint32_t reg_cmack2_onu1_2;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_ENC, CMACK2_ONU1_2, reg_cmack2_onu1_2);

    *value = RU_FIELD_GET(0, HSP_RX_ENC, CMACK2_ONU1_2, VALUE, reg_cmack2_onu1_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu1_3_set(uint32_t value)
{
    uint32_t reg_cmack2_onu1_3=0;

#ifdef VALIDATE_PARMS
#endif

    reg_cmack2_onu1_3 = RU_FIELD_SET(0, HSP_RX_ENC, CMACK2_ONU1_3, VALUE, reg_cmack2_onu1_3, value);

    RU_REG_WRITE(0, HSP_RX_ENC, CMACK2_ONU1_3, reg_cmack2_onu1_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu1_3_get(uint32_t *value)
{
    uint32_t reg_cmack2_onu1_3;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_ENC, CMACK2_ONU1_3, reg_cmack2_onu1_3);

    *value = RU_FIELD_GET(0, HSP_RX_ENC, CMACK2_ONU1_3, VALUE, reg_cmack2_onu1_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu2_0_set(uint32_t value)
{
    uint32_t reg_cmack2_onu2_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_cmack2_onu2_0 = RU_FIELD_SET(0, HSP_RX_ENC, CMACK2_ONU2_0, VALUE, reg_cmack2_onu2_0, value);

    RU_REG_WRITE(0, HSP_RX_ENC, CMACK2_ONU2_0, reg_cmack2_onu2_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu2_0_get(uint32_t *value)
{
    uint32_t reg_cmack2_onu2_0;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_ENC, CMACK2_ONU2_0, reg_cmack2_onu2_0);

    *value = RU_FIELD_GET(0, HSP_RX_ENC, CMACK2_ONU2_0, VALUE, reg_cmack2_onu2_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu2_1_set(uint32_t value)
{
    uint32_t reg_cmack2_onu2_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_cmack2_onu2_1 = RU_FIELD_SET(0, HSP_RX_ENC, CMACK2_ONU2_1, VALUE, reg_cmack2_onu2_1, value);

    RU_REG_WRITE(0, HSP_RX_ENC, CMACK2_ONU2_1, reg_cmack2_onu2_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu2_1_get(uint32_t *value)
{
    uint32_t reg_cmack2_onu2_1;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_ENC, CMACK2_ONU2_1, reg_cmack2_onu2_1);

    *value = RU_FIELD_GET(0, HSP_RX_ENC, CMACK2_ONU2_1, VALUE, reg_cmack2_onu2_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu2_2_set(uint32_t value)
{
    uint32_t reg_cmack2_onu2_2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_cmack2_onu2_2 = RU_FIELD_SET(0, HSP_RX_ENC, CMACK2_ONU2_2, VALUE, reg_cmack2_onu2_2, value);

    RU_REG_WRITE(0, HSP_RX_ENC, CMACK2_ONU2_2, reg_cmack2_onu2_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu2_2_get(uint32_t *value)
{
    uint32_t reg_cmack2_onu2_2;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_ENC, CMACK2_ONU2_2, reg_cmack2_onu2_2);

    *value = RU_FIELD_GET(0, HSP_RX_ENC, CMACK2_ONU2_2, VALUE, reg_cmack2_onu2_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu2_3_set(uint32_t value)
{
    uint32_t reg_cmack2_onu2_3=0;

#ifdef VALIDATE_PARMS
#endif

    reg_cmack2_onu2_3 = RU_FIELD_SET(0, HSP_RX_ENC, CMACK2_ONU2_3, VALUE, reg_cmack2_onu2_3, value);

    RU_REG_WRITE(0, HSP_RX_ENC, CMACK2_ONU2_3, reg_cmack2_onu2_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu2_3_get(uint32_t *value)
{
    uint32_t reg_cmack2_onu2_3;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_ENC, CMACK2_ONU2_3, reg_cmack2_onu2_3);

    *value = RU_FIELD_GET(0, HSP_RX_ENC, CMACK2_ONU2_3, VALUE, reg_cmack2_onu2_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_cmack2_bcst_0_set(uint32_t value)
{
    uint32_t reg_cmack2_bcst_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_cmack2_bcst_0 = RU_FIELD_SET(0, HSP_RX_ENC, CMACK2_BCST_0, VALUE, reg_cmack2_bcst_0, value);

    RU_REG_WRITE(0, HSP_RX_ENC, CMACK2_BCST_0, reg_cmack2_bcst_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_cmack2_bcst_0_get(uint32_t *value)
{
    uint32_t reg_cmack2_bcst_0;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_ENC, CMACK2_BCST_0, reg_cmack2_bcst_0);

    *value = RU_FIELD_GET(0, HSP_RX_ENC, CMACK2_BCST_0, VALUE, reg_cmack2_bcst_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_cmack2_bcst_1_set(uint32_t value)
{
    uint32_t reg_cmack2_bcst_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_cmack2_bcst_1 = RU_FIELD_SET(0, HSP_RX_ENC, CMACK2_BCST_1, VALUE, reg_cmack2_bcst_1, value);

    RU_REG_WRITE(0, HSP_RX_ENC, CMACK2_BCST_1, reg_cmack2_bcst_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_cmack2_bcst_1_get(uint32_t *value)
{
    uint32_t reg_cmack2_bcst_1;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_ENC, CMACK2_BCST_1, reg_cmack2_bcst_1);

    *value = RU_FIELD_GET(0, HSP_RX_ENC, CMACK2_BCST_1, VALUE, reg_cmack2_bcst_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_cmack2_bcst_2_set(uint32_t value)
{
    uint32_t reg_cmack2_bcst_2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_cmack2_bcst_2 = RU_FIELD_SET(0, HSP_RX_ENC, CMACK2_BCST_2, VALUE, reg_cmack2_bcst_2, value);

    RU_REG_WRITE(0, HSP_RX_ENC, CMACK2_BCST_2, reg_cmack2_bcst_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_cmack2_bcst_2_get(uint32_t *value)
{
    uint32_t reg_cmack2_bcst_2;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_ENC, CMACK2_BCST_2, reg_cmack2_bcst_2);

    *value = RU_FIELD_GET(0, HSP_RX_ENC, CMACK2_BCST_2, VALUE, reg_cmack2_bcst_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_cmack2_bcst_3_set(uint32_t value)
{
    uint32_t reg_cmack2_bcst_3=0;

#ifdef VALIDATE_PARMS
#endif

    reg_cmack2_bcst_3 = RU_FIELD_SET(0, HSP_RX_ENC, CMACK2_BCST_3, VALUE, reg_cmack2_bcst_3, value);

    RU_REG_WRITE(0, HSP_RX_ENC, CMACK2_BCST_3, reg_cmack2_bcst_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_cmack2_bcst_3_get(uint32_t *value)
{
    uint32_t reg_cmack2_bcst_3;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_ENC, CMACK2_BCST_3, reg_cmack2_bcst_3);

    *value = RU_FIELD_GET(0, HSP_RX_ENC, CMACK2_BCST_3, VALUE, reg_cmack2_bcst_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_key1_onu1_set(uint32_t key1_onu1_table, uint32_t value)
{
    uint32_t reg_key1_onu1=0;

#ifdef VALIDATE_PARMS
    if((key1_onu1_table >= 8))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_key1_onu1 = RU_FIELD_SET(0, HSP_RX_ENC, KEY1_ONU1, VALUE, reg_key1_onu1, value);

    RU_REG_RAM_WRITE(0, key1_onu1_table, HSP_RX_ENC, KEY1_ONU1, reg_key1_onu1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_key1_onu1_get(uint32_t key1_onu1_table, uint32_t *value)
{
    uint32_t reg_key1_onu1;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((key1_onu1_table >= 8))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, key1_onu1_table, HSP_RX_ENC, KEY1_ONU1, reg_key1_onu1);

    *value = RU_FIELD_GET(0, HSP_RX_ENC, KEY1_ONU1, VALUE, reg_key1_onu1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_key2_onu1_set(uint32_t key2_onu1_table, uint32_t value)
{
    uint32_t reg_key2_onu1=0;

#ifdef VALIDATE_PARMS
    if((key2_onu1_table >= 8))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_key2_onu1 = RU_FIELD_SET(0, HSP_RX_ENC, KEY2_ONU1, VALUE, reg_key2_onu1, value);

    RU_REG_RAM_WRITE(0, key2_onu1_table, HSP_RX_ENC, KEY2_ONU1, reg_key2_onu1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_key2_onu1_get(uint32_t key2_onu1_table, uint32_t *value)
{
    uint32_t reg_key2_onu1;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((key2_onu1_table >= 8))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, key2_onu1_table, HSP_RX_ENC, KEY2_ONU1, reg_key2_onu1);

    *value = RU_FIELD_GET(0, HSP_RX_ENC, KEY2_ONU1, VALUE, reg_key2_onu1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_key1_onu2_set(uint32_t key1_onu2_table, uint32_t value)
{
    uint32_t reg_key1_onu2=0;

#ifdef VALIDATE_PARMS
    if((key1_onu2_table >= 8))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_key1_onu2 = RU_FIELD_SET(0, HSP_RX_ENC, KEY1_ONU2, VALUE, reg_key1_onu2, value);

    RU_REG_RAM_WRITE(0, key1_onu2_table, HSP_RX_ENC, KEY1_ONU2, reg_key1_onu2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_key1_onu2_get(uint32_t key1_onu2_table, uint32_t *value)
{
    uint32_t reg_key1_onu2;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((key1_onu2_table >= 8))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, key1_onu2_table, HSP_RX_ENC, KEY1_ONU2, reg_key1_onu2);

    *value = RU_FIELD_GET(0, HSP_RX_ENC, KEY1_ONU2, VALUE, reg_key1_onu2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_key2_onu2_set(uint32_t key2_onu2_table, uint32_t value)
{
    uint32_t reg_key2_onu2=0;

#ifdef VALIDATE_PARMS
    if((key2_onu2_table >= 8))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_key2_onu2 = RU_FIELD_SET(0, HSP_RX_ENC, KEY2_ONU2, VALUE, reg_key2_onu2, value);

    RU_REG_RAM_WRITE(0, key2_onu2_table, HSP_RX_ENC, KEY2_ONU2, reg_key2_onu2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_key2_onu2_get(uint32_t key2_onu2_table, uint32_t *value)
{
    uint32_t reg_key2_onu2;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((key2_onu2_table >= 8))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, key2_onu2_table, HSP_RX_ENC, KEY2_ONU2, reg_key2_onu2);

    *value = RU_FIELD_GET(0, HSP_RX_ENC, KEY2_ONU2, VALUE, reg_key2_onu2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_ploamik_lookup_get(uint32_t ploamik_lookup_table, uint32_t *value)
{
    uint32_t reg_ploamik_lookup;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ploamik_lookup_table >= 12))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, ploamik_lookup_table, HSP_RX_ENC, PLOAMIK_LOOKUP, reg_ploamik_lookup);

    *value = RU_FIELD_GET(0, HSP_RX_ENC, PLOAMIK_LOOKUP, VALUE, reg_ploamik_lookup);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_enc_cmack2_lookup_get(uint32_t cmack2_lookup_table, uint32_t *value)
{
    uint32_t reg_cmack2_lookup;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((cmack2_lookup_table >= 12))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, cmack2_lookup_table, HSP_RX_ENC, CMACK2_LOOKUP, reg_cmack2_lookup);

    *value = RU_FIELD_GET(0, HSP_RX_ENC, CMACK2_LOOKUP, VALUE, reg_cmack2_lookup);

    return BDMF_ERR_OK;
}

#ifdef USE_BDMF_SHELL
typedef enum
{
    bdmf_address_key1_mcst,
    bdmf_address_key2_mcst,
    bdmf_address_key_valid,
    bdmf_address_ploam_load,
    bdmf_address_type,
    bdmf_address_ploamik_onu1,
    bdmf_address_ploamik_onu2,
    bdmf_address_ploamik_bcst,
    bdmf_address_cmack2_onu1_0,
    bdmf_address_cmack2_onu1_1,
    bdmf_address_cmack2_onu1_2,
    bdmf_address_cmack2_onu1_3,
    bdmf_address_cmack2_onu2_0,
    bdmf_address_cmack2_onu2_1,
    bdmf_address_cmack2_onu2_2,
    bdmf_address_cmack2_onu2_3,
    bdmf_address_cmack2_bcst_0,
    bdmf_address_cmack2_bcst_1,
    bdmf_address_cmack2_bcst_2,
    bdmf_address_cmack2_bcst_3,
    bdmf_address_key1_onu1,
    bdmf_address_key2_onu1,
    bdmf_address_key1_onu2,
    bdmf_address_key2_onu2,
    bdmf_address_ploamik_lookup,
    bdmf_address_cmack2_lookup,
}
bdmf_address;

static int bcm_hsp_rx_enc_cli_set(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err = BDMF_ERR_OK;

    switch(parm[0].value.unumber)
    {
    case cli_hsp_rx_enc_key1_mcst:
        err = ag_drv_hsp_rx_enc_key1_mcst_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_hsp_rx_enc_key2_mcst:
        err = ag_drv_hsp_rx_enc_key2_mcst_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_hsp_rx_enc_key_valid:
    {
        hsp_rx_enc_key_valid key_valid = { .key1_onu1=parm[1].value.unumber, .key2_onu1=parm[2].value.unumber, .key1_onu2=parm[3].value.unumber, .key2_onu2=parm[4].value.unumber, .key1_mcst=parm[5].value.unumber, .key2_mcst=parm[6].value.unumber};
        err = ag_drv_hsp_rx_enc_key_valid_set(&key_valid);
        break;
    }
    case cli_hsp_rx_enc_ploam_load:
        err = ag_drv_hsp_rx_enc_ploam_load_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_hsp_rx_enc_type:
    {
        hsp_rx_enc_type type = { .unicast1_key1_type=parm[1].value.unumber, .unicast1_key2_type=parm[2].value.unumber, .unicast2_key1_type=parm[3].value.unumber, .unicast2_key2_type=parm[4].value.unumber, .multicast_key1_type=parm[5].value.unumber, .multicast_key2_type=parm[6].value.unumber};
        err = ag_drv_hsp_rx_enc_type_set(&type);
        break;
    }
    case cli_hsp_rx_enc_ploamik_onu1:
        err = ag_drv_hsp_rx_enc_ploamik_onu1_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_hsp_rx_enc_ploamik_onu2:
        err = ag_drv_hsp_rx_enc_ploamik_onu2_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_hsp_rx_enc_ploamik_bcst:
        err = ag_drv_hsp_rx_enc_ploamik_bcst_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_hsp_rx_enc_cmack2_onu1_0:
        err = ag_drv_hsp_rx_enc_cmack2_onu1_0_set(parm[1].value.unumber);
        break;
    case cli_hsp_rx_enc_cmack2_onu1_1:
        err = ag_drv_hsp_rx_enc_cmack2_onu1_1_set(parm[1].value.unumber);
        break;
    case cli_hsp_rx_enc_cmack2_onu1_2:
        err = ag_drv_hsp_rx_enc_cmack2_onu1_2_set(parm[1].value.unumber);
        break;
    case cli_hsp_rx_enc_cmack2_onu1_3:
        err = ag_drv_hsp_rx_enc_cmack2_onu1_3_set(parm[1].value.unumber);
        break;
    case cli_hsp_rx_enc_cmack2_onu2_0:
        err = ag_drv_hsp_rx_enc_cmack2_onu2_0_set(parm[1].value.unumber);
        break;
    case cli_hsp_rx_enc_cmack2_onu2_1:
        err = ag_drv_hsp_rx_enc_cmack2_onu2_1_set(parm[1].value.unumber);
        break;
    case cli_hsp_rx_enc_cmack2_onu2_2:
        err = ag_drv_hsp_rx_enc_cmack2_onu2_2_set(parm[1].value.unumber);
        break;
    case cli_hsp_rx_enc_cmack2_onu2_3:
        err = ag_drv_hsp_rx_enc_cmack2_onu2_3_set(parm[1].value.unumber);
        break;
    case cli_hsp_rx_enc_cmack2_bcst_0:
        err = ag_drv_hsp_rx_enc_cmack2_bcst_0_set(parm[1].value.unumber);
        break;
    case cli_hsp_rx_enc_cmack2_bcst_1:
        err = ag_drv_hsp_rx_enc_cmack2_bcst_1_set(parm[1].value.unumber);
        break;
    case cli_hsp_rx_enc_cmack2_bcst_2:
        err = ag_drv_hsp_rx_enc_cmack2_bcst_2_set(parm[1].value.unumber);
        break;
    case cli_hsp_rx_enc_cmack2_bcst_3:
        err = ag_drv_hsp_rx_enc_cmack2_bcst_3_set(parm[1].value.unumber);
        break;
    case cli_hsp_rx_enc_key1_onu1:
        err = ag_drv_hsp_rx_enc_key1_onu1_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_hsp_rx_enc_key2_onu1:
        err = ag_drv_hsp_rx_enc_key2_onu1_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_hsp_rx_enc_key1_onu2:
        err = ag_drv_hsp_rx_enc_key1_onu2_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_hsp_rx_enc_key2_onu2:
        err = ag_drv_hsp_rx_enc_key2_onu2_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

int bcm_hsp_rx_enc_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err = BDMF_ERR_OK;

    switch(parm[0].value.unumber)
    {
    case cli_hsp_rx_enc_key1_mcst:
    {
        uint32_t value;
        err = ag_drv_hsp_rx_enc_key1_mcst_get(parm[1].value.unumber, &value);
        bdmf_session_print(session, "value = %u (0x%x)\n", value, value);
        break;
    }
    case cli_hsp_rx_enc_key2_mcst:
    {
        uint32_t value;
        err = ag_drv_hsp_rx_enc_key2_mcst_get(parm[1].value.unumber, &value);
        bdmf_session_print(session, "value = %u (0x%x)\n", value, value);
        break;
    }
    case cli_hsp_rx_enc_key_valid:
    {
        hsp_rx_enc_key_valid key_valid;
        err = ag_drv_hsp_rx_enc_key_valid_get(&key_valid);
        bdmf_session_print(session, "key1_onu1 = %u (0x%x)\n", key_valid.key1_onu1, key_valid.key1_onu1);
        bdmf_session_print(session, "key2_onu1 = %u (0x%x)\n", key_valid.key2_onu1, key_valid.key2_onu1);
        bdmf_session_print(session, "key1_onu2 = %u (0x%x)\n", key_valid.key1_onu2, key_valid.key1_onu2);
        bdmf_session_print(session, "key2_onu2 = %u (0x%x)\n", key_valid.key2_onu2, key_valid.key2_onu2);
        bdmf_session_print(session, "key1_mcst = %u (0x%x)\n", key_valid.key1_mcst, key_valid.key1_mcst);
        bdmf_session_print(session, "key2_mcst = %u (0x%x)\n", key_valid.key2_mcst, key_valid.key2_mcst);
        break;
    }
    case cli_hsp_rx_enc_ploam_load:
    {
        bdmf_boolean ploamik_onu1;
        bdmf_boolean ploamik_onu2;
        bdmf_boolean ploamik_bcst;
        err = ag_drv_hsp_rx_enc_ploam_load_get(&ploamik_onu1, &ploamik_onu2, &ploamik_bcst);
        bdmf_session_print(session, "ploamik_onu1 = %u (0x%x)\n", ploamik_onu1, ploamik_onu1);
        bdmf_session_print(session, "ploamik_onu2 = %u (0x%x)\n", ploamik_onu2, ploamik_onu2);
        bdmf_session_print(session, "ploamik_bcst = %u (0x%x)\n", ploamik_bcst, ploamik_bcst);
        break;
    }
    case cli_hsp_rx_enc_type:
    {
        hsp_rx_enc_type type;
        err = ag_drv_hsp_rx_enc_type_get(&type);
        bdmf_session_print(session, "unicast1_key1_type = %u (0x%x)\n", type.unicast1_key1_type, type.unicast1_key1_type);
        bdmf_session_print(session, "unicast1_key2_type = %u (0x%x)\n", type.unicast1_key2_type, type.unicast1_key2_type);
        bdmf_session_print(session, "unicast2_key1_type = %u (0x%x)\n", type.unicast2_key1_type, type.unicast2_key1_type);
        bdmf_session_print(session, "unicast2_key2_type = %u (0x%x)\n", type.unicast2_key2_type, type.unicast2_key2_type);
        bdmf_session_print(session, "multicast_key1_type = %u (0x%x)\n", type.multicast_key1_type, type.multicast_key1_type);
        bdmf_session_print(session, "multicast_key2_type = %u (0x%x)\n", type.multicast_key2_type, type.multicast_key2_type);
        break;
    }
    case cli_hsp_rx_enc_ploamik_onu1:
    {
        uint32_t value;
        err = ag_drv_hsp_rx_enc_ploamik_onu1_get(parm[1].value.unumber, &value);
        bdmf_session_print(session, "value = %u (0x%x)\n", value, value);
        break;
    }
    case cli_hsp_rx_enc_ploamik_onu2:
    {
        uint32_t value;
        err = ag_drv_hsp_rx_enc_ploamik_onu2_get(parm[1].value.unumber, &value);
        bdmf_session_print(session, "value = %u (0x%x)\n", value, value);
        break;
    }
    case cli_hsp_rx_enc_ploamik_bcst:
    {
        uint32_t value;
        err = ag_drv_hsp_rx_enc_ploamik_bcst_get(parm[1].value.unumber, &value);
        bdmf_session_print(session, "value = %u (0x%x)\n", value, value);
        break;
    }
    case cli_hsp_rx_enc_cmack2_onu1_0:
    {
        uint32_t value;
        err = ag_drv_hsp_rx_enc_cmack2_onu1_0_get(&value);
        bdmf_session_print(session, "value = %u (0x%x)\n", value, value);
        break;
    }
    case cli_hsp_rx_enc_cmack2_onu1_1:
    {
        uint32_t value;
        err = ag_drv_hsp_rx_enc_cmack2_onu1_1_get(&value);
        bdmf_session_print(session, "value = %u (0x%x)\n", value, value);
        break;
    }
    case cli_hsp_rx_enc_cmack2_onu1_2:
    {
        uint32_t value;
        err = ag_drv_hsp_rx_enc_cmack2_onu1_2_get(&value);
        bdmf_session_print(session, "value = %u (0x%x)\n", value, value);
        break;
    }
    case cli_hsp_rx_enc_cmack2_onu1_3:
    {
        uint32_t value;
        err = ag_drv_hsp_rx_enc_cmack2_onu1_3_get(&value);
        bdmf_session_print(session, "value = %u (0x%x)\n", value, value);
        break;
    }
    case cli_hsp_rx_enc_cmack2_onu2_0:
    {
        uint32_t value;
        err = ag_drv_hsp_rx_enc_cmack2_onu2_0_get(&value);
        bdmf_session_print(session, "value = %u (0x%x)\n", value, value);
        break;
    }
    case cli_hsp_rx_enc_cmack2_onu2_1:
    {
        uint32_t value;
        err = ag_drv_hsp_rx_enc_cmack2_onu2_1_get(&value);
        bdmf_session_print(session, "value = %u (0x%x)\n", value, value);
        break;
    }
    case cli_hsp_rx_enc_cmack2_onu2_2:
    {
        uint32_t value;
        err = ag_drv_hsp_rx_enc_cmack2_onu2_2_get(&value);
        bdmf_session_print(session, "value = %u (0x%x)\n", value, value);
        break;
    }
    case cli_hsp_rx_enc_cmack2_onu2_3:
    {
        uint32_t value;
        err = ag_drv_hsp_rx_enc_cmack2_onu2_3_get(&value);
        bdmf_session_print(session, "value = %u (0x%x)\n", value, value);
        break;
    }
    case cli_hsp_rx_enc_cmack2_bcst_0:
    {
        uint32_t value;
        err = ag_drv_hsp_rx_enc_cmack2_bcst_0_get(&value);
        bdmf_session_print(session, "value = %u (0x%x)\n", value, value);
        break;
    }
    case cli_hsp_rx_enc_cmack2_bcst_1:
    {
        uint32_t value;
        err = ag_drv_hsp_rx_enc_cmack2_bcst_1_get(&value);
        bdmf_session_print(session, "value = %u (0x%x)\n", value, value);
        break;
    }
    case cli_hsp_rx_enc_cmack2_bcst_2:
    {
        uint32_t value;
        err = ag_drv_hsp_rx_enc_cmack2_bcst_2_get(&value);
        bdmf_session_print(session, "value = %u (0x%x)\n", value, value);
        break;
    }
    case cli_hsp_rx_enc_cmack2_bcst_3:
    {
        uint32_t value;
        err = ag_drv_hsp_rx_enc_cmack2_bcst_3_get(&value);
        bdmf_session_print(session, "value = %u (0x%x)\n", value, value);
        break;
    }
    case cli_hsp_rx_enc_key1_onu1:
    {
        uint32_t value;
        err = ag_drv_hsp_rx_enc_key1_onu1_get(parm[1].value.unumber, &value);
        bdmf_session_print(session, "value = %u (0x%x)\n", value, value);
        break;
    }
    case cli_hsp_rx_enc_key2_onu1:
    {
        uint32_t value;
        err = ag_drv_hsp_rx_enc_key2_onu1_get(parm[1].value.unumber, &value);
        bdmf_session_print(session, "value = %u (0x%x)\n", value, value);
        break;
    }
    case cli_hsp_rx_enc_key1_onu2:
    {
        uint32_t value;
        err = ag_drv_hsp_rx_enc_key1_onu2_get(parm[1].value.unumber, &value);
        bdmf_session_print(session, "value = %u (0x%x)\n", value, value);
        break;
    }
    case cli_hsp_rx_enc_key2_onu2:
    {
        uint32_t value;
        err = ag_drv_hsp_rx_enc_key2_onu2_get(parm[1].value.unumber, &value);
        bdmf_session_print(session, "value = %u (0x%x)\n", value, value);
        break;
    }
    case cli_hsp_rx_enc_ploamik_lookup:
    {
        uint32_t value;
        err = ag_drv_hsp_rx_enc_ploamik_lookup_get(parm[1].value.unumber, &value);
        bdmf_session_print(session, "value = %u (0x%x)\n", value, value);
        break;
    }
    case cli_hsp_rx_enc_cmack2_lookup:
    {
        uint32_t value;
        err = ag_drv_hsp_rx_enc_cmack2_lookup_get(parm[1].value.unumber, &value);
        bdmf_session_print(session, "value = %u (0x%x)\n", value, value);
        break;
    }
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

static int bcm_hsp_rx_enc_cli_test(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_test_method m = parm[0].value.unumber;
    bdmf_error_t err = BDMF_ERR_OK;

    {
        uint32_t key1_mcst_table=gtmv(m, 3);
        uint32_t value=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_key1_mcst_set( %u %u)\n", key1_mcst_table, value);
        if(!err) ag_drv_hsp_rx_enc_key1_mcst_set(key1_mcst_table, value);
        if(!err) ag_drv_hsp_rx_enc_key1_mcst_get( key1_mcst_table, &value);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_key1_mcst_get( %u %u)\n", key1_mcst_table, value);
        if(err || value!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t key2_mcst_table=gtmv(m, 3);
        uint32_t value=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_key2_mcst_set( %u %u)\n", key2_mcst_table, value);
        if(!err) ag_drv_hsp_rx_enc_key2_mcst_set(key2_mcst_table, value);
        if(!err) ag_drv_hsp_rx_enc_key2_mcst_get( key2_mcst_table, &value);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_key2_mcst_get( %u %u)\n", key2_mcst_table, value);
        if(err || value!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        hsp_rx_enc_key_valid key_valid = {.key1_onu1=gtmv(m, 1), .key2_onu1=gtmv(m, 1), .key1_onu2=gtmv(m, 1), .key2_onu2=gtmv(m, 1), .key1_mcst=gtmv(m, 1), .key2_mcst=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_key_valid_set( %u %u %u %u %u %u)\n", key_valid.key1_onu1, key_valid.key2_onu1, key_valid.key1_onu2, key_valid.key2_onu2, key_valid.key1_mcst, key_valid.key2_mcst);
        if(!err) ag_drv_hsp_rx_enc_key_valid_set(&key_valid);
        if(!err) ag_drv_hsp_rx_enc_key_valid_get( &key_valid);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_key_valid_get( %u %u %u %u %u %u)\n", key_valid.key1_onu1, key_valid.key2_onu1, key_valid.key1_onu2, key_valid.key2_onu2, key_valid.key1_mcst, key_valid.key2_mcst);
        if(err || key_valid.key1_onu1!=gtmv(m, 1) || key_valid.key2_onu1!=gtmv(m, 1) || key_valid.key1_onu2!=gtmv(m, 1) || key_valid.key2_onu2!=gtmv(m, 1) || key_valid.key1_mcst!=gtmv(m, 1) || key_valid.key2_mcst!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean ploamik_onu1=gtmv(m, 1);
        bdmf_boolean ploamik_onu2=gtmv(m, 1);
        bdmf_boolean ploamik_bcst=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_ploam_load_set( %u %u %u)\n", ploamik_onu1, ploamik_onu2, ploamik_bcst);
        if(!err) ag_drv_hsp_rx_enc_ploam_load_set(ploamik_onu1, ploamik_onu2, ploamik_bcst);
        if(!err) ag_drv_hsp_rx_enc_ploam_load_get( &ploamik_onu1, &ploamik_onu2, &ploamik_bcst);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_ploam_load_get( %u %u %u)\n", ploamik_onu1, ploamik_onu2, ploamik_bcst);
        if(err || ploamik_onu1!=gtmv(m, 1) || ploamik_onu2!=gtmv(m, 1) || ploamik_bcst!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        hsp_rx_enc_type type = {.unicast1_key1_type=gtmv(m, 3), .unicast1_key2_type=gtmv(m, 3), .unicast2_key1_type=gtmv(m, 3), .unicast2_key2_type=gtmv(m, 3), .multicast_key1_type=gtmv(m, 3), .multicast_key2_type=gtmv(m, 3)};
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_type_set( %u %u %u %u %u %u)\n", type.unicast1_key1_type, type.unicast1_key2_type, type.unicast2_key1_type, type.unicast2_key2_type, type.multicast_key1_type, type.multicast_key2_type);
        if(!err) ag_drv_hsp_rx_enc_type_set(&type);
        if(!err) ag_drv_hsp_rx_enc_type_get( &type);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_type_get( %u %u %u %u %u %u)\n", type.unicast1_key1_type, type.unicast1_key2_type, type.unicast2_key1_type, type.unicast2_key2_type, type.multicast_key1_type, type.multicast_key2_type);
        if(err || type.unicast1_key1_type!=gtmv(m, 3) || type.unicast1_key2_type!=gtmv(m, 3) || type.unicast2_key1_type!=gtmv(m, 3) || type.unicast2_key2_type!=gtmv(m, 3) || type.multicast_key1_type!=gtmv(m, 3) || type.multicast_key2_type!=gtmv(m, 3))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t ploamik_onu1_table=gtmv(m, 2);
        uint32_t value=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_ploamik_onu1_set( %u %u)\n", ploamik_onu1_table, value);
        if(!err) ag_drv_hsp_rx_enc_ploamik_onu1_set(ploamik_onu1_table, value);
        if(!err) ag_drv_hsp_rx_enc_ploamik_onu1_get( ploamik_onu1_table, &value);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_ploamik_onu1_get( %u %u)\n", ploamik_onu1_table, value);
        if(err || value!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t ploamik_onu2_table=gtmv(m, 2);
        uint32_t value=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_ploamik_onu2_set( %u %u)\n", ploamik_onu2_table, value);
        if(!err) ag_drv_hsp_rx_enc_ploamik_onu2_set(ploamik_onu2_table, value);
        if(!err) ag_drv_hsp_rx_enc_ploamik_onu2_get( ploamik_onu2_table, &value);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_ploamik_onu2_get( %u %u)\n", ploamik_onu2_table, value);
        if(err || value!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t ploamik_bcst_table=gtmv(m, 2);
        uint32_t value=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_ploamik_bcst_set( %u %u)\n", ploamik_bcst_table, value);
        if(!err) ag_drv_hsp_rx_enc_ploamik_bcst_set(ploamik_bcst_table, value);
        if(!err) ag_drv_hsp_rx_enc_ploamik_bcst_get( ploamik_bcst_table, &value);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_ploamik_bcst_get( %u %u)\n", ploamik_bcst_table, value);
        if(err || value!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t value=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_cmack2_onu1_0_set( %u)\n", value);
        if(!err) ag_drv_hsp_rx_enc_cmack2_onu1_0_set(value);
        if(!err) ag_drv_hsp_rx_enc_cmack2_onu1_0_get( &value);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_cmack2_onu1_0_get( %u)\n", value);
        if(err || value!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t value=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_cmack2_onu1_1_set( %u)\n", value);
        if(!err) ag_drv_hsp_rx_enc_cmack2_onu1_1_set(value);
        if(!err) ag_drv_hsp_rx_enc_cmack2_onu1_1_get( &value);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_cmack2_onu1_1_get( %u)\n", value);
        if(err || value!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t value=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_cmack2_onu1_2_set( %u)\n", value);
        if(!err) ag_drv_hsp_rx_enc_cmack2_onu1_2_set(value);
        if(!err) ag_drv_hsp_rx_enc_cmack2_onu1_2_get( &value);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_cmack2_onu1_2_get( %u)\n", value);
        if(err || value!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t value=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_cmack2_onu1_3_set( %u)\n", value);
        if(!err) ag_drv_hsp_rx_enc_cmack2_onu1_3_set(value);
        if(!err) ag_drv_hsp_rx_enc_cmack2_onu1_3_get( &value);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_cmack2_onu1_3_get( %u)\n", value);
        if(err || value!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t value=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_cmack2_onu2_0_set( %u)\n", value);
        if(!err) ag_drv_hsp_rx_enc_cmack2_onu2_0_set(value);
        if(!err) ag_drv_hsp_rx_enc_cmack2_onu2_0_get( &value);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_cmack2_onu2_0_get( %u)\n", value);
        if(err || value!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t value=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_cmack2_onu2_1_set( %u)\n", value);
        if(!err) ag_drv_hsp_rx_enc_cmack2_onu2_1_set(value);
        if(!err) ag_drv_hsp_rx_enc_cmack2_onu2_1_get( &value);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_cmack2_onu2_1_get( %u)\n", value);
        if(err || value!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t value=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_cmack2_onu2_2_set( %u)\n", value);
        if(!err) ag_drv_hsp_rx_enc_cmack2_onu2_2_set(value);
        if(!err) ag_drv_hsp_rx_enc_cmack2_onu2_2_get( &value);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_cmack2_onu2_2_get( %u)\n", value);
        if(err || value!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t value=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_cmack2_onu2_3_set( %u)\n", value);
        if(!err) ag_drv_hsp_rx_enc_cmack2_onu2_3_set(value);
        if(!err) ag_drv_hsp_rx_enc_cmack2_onu2_3_get( &value);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_cmack2_onu2_3_get( %u)\n", value);
        if(err || value!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t value=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_cmack2_bcst_0_set( %u)\n", value);
        if(!err) ag_drv_hsp_rx_enc_cmack2_bcst_0_set(value);
        if(!err) ag_drv_hsp_rx_enc_cmack2_bcst_0_get( &value);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_cmack2_bcst_0_get( %u)\n", value);
        if(err || value!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t value=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_cmack2_bcst_1_set( %u)\n", value);
        if(!err) ag_drv_hsp_rx_enc_cmack2_bcst_1_set(value);
        if(!err) ag_drv_hsp_rx_enc_cmack2_bcst_1_get( &value);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_cmack2_bcst_1_get( %u)\n", value);
        if(err || value!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t value=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_cmack2_bcst_2_set( %u)\n", value);
        if(!err) ag_drv_hsp_rx_enc_cmack2_bcst_2_set(value);
        if(!err) ag_drv_hsp_rx_enc_cmack2_bcst_2_get( &value);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_cmack2_bcst_2_get( %u)\n", value);
        if(err || value!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t value=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_cmack2_bcst_3_set( %u)\n", value);
        if(!err) ag_drv_hsp_rx_enc_cmack2_bcst_3_set(value);
        if(!err) ag_drv_hsp_rx_enc_cmack2_bcst_3_get( &value);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_cmack2_bcst_3_get( %u)\n", value);
        if(err || value!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t key1_onu1_table=gtmv(m, 3);
        uint32_t value=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_key1_onu1_set( %u %u)\n", key1_onu1_table, value);
        if(!err) ag_drv_hsp_rx_enc_key1_onu1_set(key1_onu1_table, value);
        if(!err) ag_drv_hsp_rx_enc_key1_onu1_get( key1_onu1_table, &value);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_key1_onu1_get( %u %u)\n", key1_onu1_table, value);
        if(err || value!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t key2_onu1_table=gtmv(m, 3);
        uint32_t value=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_key2_onu1_set( %u %u)\n", key2_onu1_table, value);
        if(!err) ag_drv_hsp_rx_enc_key2_onu1_set(key2_onu1_table, value);
        if(!err) ag_drv_hsp_rx_enc_key2_onu1_get( key2_onu1_table, &value);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_key2_onu1_get( %u %u)\n", key2_onu1_table, value);
        if(err || value!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t key1_onu2_table=gtmv(m, 3);
        uint32_t value=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_key1_onu2_set( %u %u)\n", key1_onu2_table, value);
        if(!err) ag_drv_hsp_rx_enc_key1_onu2_set(key1_onu2_table, value);
        if(!err) ag_drv_hsp_rx_enc_key1_onu2_get( key1_onu2_table, &value);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_key1_onu2_get( %u %u)\n", key1_onu2_table, value);
        if(err || value!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t key2_onu2_table=gtmv(m, 3);
        uint32_t value=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_key2_onu2_set( %u %u)\n", key2_onu2_table, value);
        if(!err) ag_drv_hsp_rx_enc_key2_onu2_set(key2_onu2_table, value);
        if(!err) ag_drv_hsp_rx_enc_key2_onu2_get( key2_onu2_table, &value);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_key2_onu2_get( %u %u)\n", key2_onu2_table, value);
        if(err || value!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t ploamik_lookup_table=gtmv(m, 2);
        uint32_t value=gtmv(m, 32);
        if(!err) ag_drv_hsp_rx_enc_ploamik_lookup_get( ploamik_lookup_table, &value);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_ploamik_lookup_get( %u %u)\n", ploamik_lookup_table, value);
    }
    {
        uint32_t cmack2_lookup_table=gtmv(m, 2);
        uint32_t value=gtmv(m, 32);
        if(!err) ag_drv_hsp_rx_enc_cmack2_lookup_get( cmack2_lookup_table, &value);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_enc_cmack2_lookup_get( %u %u)\n", cmack2_lookup_table, value);
    }
    return err;
}

static int bcm_hsp_rx_enc_cli_address(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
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
    case bdmf_address_key1_mcst : reg = &RU_REG(HSP_RX_ENC, KEY1_MCST); blk = &RU_BLK(HSP_RX_ENC); break;
    case bdmf_address_key2_mcst : reg = &RU_REG(HSP_RX_ENC, KEY2_MCST); blk = &RU_BLK(HSP_RX_ENC); break;
    case bdmf_address_key_valid : reg = &RU_REG(HSP_RX_ENC, KEY_VALID); blk = &RU_BLK(HSP_RX_ENC); break;
    case bdmf_address_ploam_load : reg = &RU_REG(HSP_RX_ENC, PLOAM_LOAD); blk = &RU_BLK(HSP_RX_ENC); break;
    case bdmf_address_type : reg = &RU_REG(HSP_RX_ENC, TYPE); blk = &RU_BLK(HSP_RX_ENC); break;
    case bdmf_address_ploamik_onu1 : reg = &RU_REG(HSP_RX_ENC, PLOAMIK_ONU1); blk = &RU_BLK(HSP_RX_ENC); break;
    case bdmf_address_ploamik_onu2 : reg = &RU_REG(HSP_RX_ENC, PLOAMIK_ONU2); blk = &RU_BLK(HSP_RX_ENC); break;
    case bdmf_address_ploamik_bcst : reg = &RU_REG(HSP_RX_ENC, PLOAMIK_BCST); blk = &RU_BLK(HSP_RX_ENC); break;
    case bdmf_address_cmack2_onu1_0 : reg = &RU_REG(HSP_RX_ENC, CMACK2_ONU1_0); blk = &RU_BLK(HSP_RX_ENC); break;
    case bdmf_address_cmack2_onu1_1 : reg = &RU_REG(HSP_RX_ENC, CMACK2_ONU1_1); blk = &RU_BLK(HSP_RX_ENC); break;
    case bdmf_address_cmack2_onu1_2 : reg = &RU_REG(HSP_RX_ENC, CMACK2_ONU1_2); blk = &RU_BLK(HSP_RX_ENC); break;
    case bdmf_address_cmack2_onu1_3 : reg = &RU_REG(HSP_RX_ENC, CMACK2_ONU1_3); blk = &RU_BLK(HSP_RX_ENC); break;
    case bdmf_address_cmack2_onu2_0 : reg = &RU_REG(HSP_RX_ENC, CMACK2_ONU2_0); blk = &RU_BLK(HSP_RX_ENC); break;
    case bdmf_address_cmack2_onu2_1 : reg = &RU_REG(HSP_RX_ENC, CMACK2_ONU2_1); blk = &RU_BLK(HSP_RX_ENC); break;
    case bdmf_address_cmack2_onu2_2 : reg = &RU_REG(HSP_RX_ENC, CMACK2_ONU2_2); blk = &RU_BLK(HSP_RX_ENC); break;
    case bdmf_address_cmack2_onu2_3 : reg = &RU_REG(HSP_RX_ENC, CMACK2_ONU2_3); blk = &RU_BLK(HSP_RX_ENC); break;
    case bdmf_address_cmack2_bcst_0 : reg = &RU_REG(HSP_RX_ENC, CMACK2_BCST_0); blk = &RU_BLK(HSP_RX_ENC); break;
    case bdmf_address_cmack2_bcst_1 : reg = &RU_REG(HSP_RX_ENC, CMACK2_BCST_1); blk = &RU_BLK(HSP_RX_ENC); break;
    case bdmf_address_cmack2_bcst_2 : reg = &RU_REG(HSP_RX_ENC, CMACK2_BCST_2); blk = &RU_BLK(HSP_RX_ENC); break;
    case bdmf_address_cmack2_bcst_3 : reg = &RU_REG(HSP_RX_ENC, CMACK2_BCST_3); blk = &RU_BLK(HSP_RX_ENC); break;
    case bdmf_address_key1_onu1 : reg = &RU_REG(HSP_RX_ENC, KEY1_ONU1); blk = &RU_BLK(HSP_RX_ENC); break;
    case bdmf_address_key2_onu1 : reg = &RU_REG(HSP_RX_ENC, KEY2_ONU1); blk = &RU_BLK(HSP_RX_ENC); break;
    case bdmf_address_key1_onu2 : reg = &RU_REG(HSP_RX_ENC, KEY1_ONU2); blk = &RU_BLK(HSP_RX_ENC); break;
    case bdmf_address_key2_onu2 : reg = &RU_REG(HSP_RX_ENC, KEY2_ONU2); blk = &RU_BLK(HSP_RX_ENC); break;
    case bdmf_address_ploamik_lookup : reg = &RU_REG(HSP_RX_ENC, PLOAMIK_LOOKUP); blk = &RU_BLK(HSP_RX_ENC); break;
    case bdmf_address_cmack2_lookup : reg = &RU_REG(HSP_RX_ENC, CMACK2_LOOKUP); blk = &RU_BLK(HSP_RX_ENC); break;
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
                bdmf_session_print(session, 	 "(%5u) 0x%lX\n", j, (blk->addr[i] + reg->addr + j));
        }
    else
        for (i = index1_start; i < index1_stop; i++)
            bdmf_session_print(session, "(%3u) 0x%lX\n", i, blk->addr[i]+reg->addr);
    return 0;
}

bdmfmon_handle_t ag_drv_hsp_rx_enc_cli_init(bdmfmon_handle_t driver_dir)
{
    bdmfmon_handle_t dir;

    if ((dir = bdmfmon_dir_find(driver_dir, "hsp_rx_enc"))!=NULL)
        return dir;
    dir = bdmfmon_dir_add(driver_dir, "hsp_rx_enc", "hsp_rx_enc", NULL);

    {
        static bdmfmon_cmd_parm_t set_key1_mcst[]={
            BDMFMON_MAKE_PARM("key1_mcst_table", "key1_mcst_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("value", "value", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_key2_mcst[]={
            BDMFMON_MAKE_PARM("key2_mcst_table", "key2_mcst_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("value", "value", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_key_valid[]={
            BDMFMON_MAKE_PARM("key1_onu1", "key1_onu1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("key2_onu1", "key2_onu1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("key1_onu2", "key1_onu2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("key2_onu2", "key2_onu2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("key1_mcst", "key1_mcst", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("key2_mcst", "key2_mcst", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ploam_load[]={
            BDMFMON_MAKE_PARM("ploamik_onu1", "ploamik_onu1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("ploamik_onu2", "ploamik_onu2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("ploamik_bcst", "ploamik_bcst", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_type[]={
            BDMFMON_MAKE_PARM("unicast1_key1_type", "unicast1_key1_type", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("unicast1_key2_type", "unicast1_key2_type", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("unicast2_key1_type", "unicast2_key1_type", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("unicast2_key2_type", "unicast2_key2_type", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("multicast_key1_type", "multicast_key1_type", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("multicast_key2_type", "multicast_key2_type", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ploamik_onu1[]={
            BDMFMON_MAKE_PARM("ploamik_onu1_table", "ploamik_onu1_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("value", "value", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ploamik_onu2[]={
            BDMFMON_MAKE_PARM("ploamik_onu2_table", "ploamik_onu2_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("value", "value", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ploamik_bcst[]={
            BDMFMON_MAKE_PARM("ploamik_bcst_table", "ploamik_bcst_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("value", "value", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_cmack2_onu1_0[]={
            BDMFMON_MAKE_PARM("value", "value", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_cmack2_onu1_1[]={
            BDMFMON_MAKE_PARM("value", "value", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_cmack2_onu1_2[]={
            BDMFMON_MAKE_PARM("value", "value", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_cmack2_onu1_3[]={
            BDMFMON_MAKE_PARM("value", "value", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_cmack2_onu2_0[]={
            BDMFMON_MAKE_PARM("value", "value", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_cmack2_onu2_1[]={
            BDMFMON_MAKE_PARM("value", "value", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_cmack2_onu2_2[]={
            BDMFMON_MAKE_PARM("value", "value", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_cmack2_onu2_3[]={
            BDMFMON_MAKE_PARM("value", "value", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_cmack2_bcst_0[]={
            BDMFMON_MAKE_PARM("value", "value", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_cmack2_bcst_1[]={
            BDMFMON_MAKE_PARM("value", "value", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_cmack2_bcst_2[]={
            BDMFMON_MAKE_PARM("value", "value", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_cmack2_bcst_3[]={
            BDMFMON_MAKE_PARM("value", "value", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_key1_onu1[]={
            BDMFMON_MAKE_PARM("key1_onu1_table", "key1_onu1_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("value", "value", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_key2_onu1[]={
            BDMFMON_MAKE_PARM("key2_onu1_table", "key2_onu1_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("value", "value", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_key1_onu2[]={
            BDMFMON_MAKE_PARM("key1_onu2_table", "key1_onu2_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("value", "value", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_key2_onu2[]={
            BDMFMON_MAKE_PARM("key2_onu2_table", "key2_onu2_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("value", "value", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="key1_mcst", .val=cli_hsp_rx_enc_key1_mcst, .parms=set_key1_mcst },
            { .name="key2_mcst", .val=cli_hsp_rx_enc_key2_mcst, .parms=set_key2_mcst },
            { .name="key_valid", .val=cli_hsp_rx_enc_key_valid, .parms=set_key_valid },
            { .name="ploam_load", .val=cli_hsp_rx_enc_ploam_load, .parms=set_ploam_load },
            { .name="type", .val=cli_hsp_rx_enc_type, .parms=set_type },
            { .name="ploamik_onu1", .val=cli_hsp_rx_enc_ploamik_onu1, .parms=set_ploamik_onu1 },
            { .name="ploamik_onu2", .val=cli_hsp_rx_enc_ploamik_onu2, .parms=set_ploamik_onu2 },
            { .name="ploamik_bcst", .val=cli_hsp_rx_enc_ploamik_bcst, .parms=set_ploamik_bcst },
            { .name="cmack2_onu1_0", .val=cli_hsp_rx_enc_cmack2_onu1_0, .parms=set_cmack2_onu1_0 },
            { .name="cmack2_onu1_1", .val=cli_hsp_rx_enc_cmack2_onu1_1, .parms=set_cmack2_onu1_1 },
            { .name="cmack2_onu1_2", .val=cli_hsp_rx_enc_cmack2_onu1_2, .parms=set_cmack2_onu1_2 },
            { .name="cmack2_onu1_3", .val=cli_hsp_rx_enc_cmack2_onu1_3, .parms=set_cmack2_onu1_3 },
            { .name="cmack2_onu2_0", .val=cli_hsp_rx_enc_cmack2_onu2_0, .parms=set_cmack2_onu2_0 },
            { .name="cmack2_onu2_1", .val=cli_hsp_rx_enc_cmack2_onu2_1, .parms=set_cmack2_onu2_1 },
            { .name="cmack2_onu2_2", .val=cli_hsp_rx_enc_cmack2_onu2_2, .parms=set_cmack2_onu2_2 },
            { .name="cmack2_onu2_3", .val=cli_hsp_rx_enc_cmack2_onu2_3, .parms=set_cmack2_onu2_3 },
            { .name="cmack2_bcst_0", .val=cli_hsp_rx_enc_cmack2_bcst_0, .parms=set_cmack2_bcst_0 },
            { .name="cmack2_bcst_1", .val=cli_hsp_rx_enc_cmack2_bcst_1, .parms=set_cmack2_bcst_1 },
            { .name="cmack2_bcst_2", .val=cli_hsp_rx_enc_cmack2_bcst_2, .parms=set_cmack2_bcst_2 },
            { .name="cmack2_bcst_3", .val=cli_hsp_rx_enc_cmack2_bcst_3, .parms=set_cmack2_bcst_3 },
            { .name="key1_onu1", .val=cli_hsp_rx_enc_key1_onu1, .parms=set_key1_onu1 },
            { .name="key2_onu1", .val=cli_hsp_rx_enc_key2_onu1, .parms=set_key2_onu1 },
            { .name="key1_onu2", .val=cli_hsp_rx_enc_key1_onu2, .parms=set_key1_onu2 },
            { .name="key2_onu2", .val=cli_hsp_rx_enc_key2_onu2, .parms=set_key2_onu2 },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "set", "set", bcm_hsp_rx_enc_cli_set,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_cmd_parm_t set_default[]={
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_key1_mcst[]={
            BDMFMON_MAKE_PARM("key1_mcst_table", "key1_mcst_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_key2_mcst[]={
            BDMFMON_MAKE_PARM("key2_mcst_table", "key2_mcst_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ploamik_onu1[]={
            BDMFMON_MAKE_PARM("ploamik_onu1_table", "ploamik_onu1_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ploamik_onu2[]={
            BDMFMON_MAKE_PARM("ploamik_onu2_table", "ploamik_onu2_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ploamik_bcst[]={
            BDMFMON_MAKE_PARM("ploamik_bcst_table", "ploamik_bcst_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_key1_onu1[]={
            BDMFMON_MAKE_PARM("key1_onu1_table", "key1_onu1_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_key2_onu1[]={
            BDMFMON_MAKE_PARM("key2_onu1_table", "key2_onu1_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_key1_onu2[]={
            BDMFMON_MAKE_PARM("key1_onu2_table", "key1_onu2_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_key2_onu2[]={
            BDMFMON_MAKE_PARM("key2_onu2_table", "key2_onu2_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ploamik_lookup[]={
            BDMFMON_MAKE_PARM("ploamik_lookup_table", "ploamik_lookup_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_cmack2_lookup[]={
            BDMFMON_MAKE_PARM("cmack2_lookup_table", "cmack2_lookup_table", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="key1_mcst", .val=cli_hsp_rx_enc_key1_mcst, .parms=set_key1_mcst },
            { .name="key2_mcst", .val=cli_hsp_rx_enc_key2_mcst, .parms=set_key2_mcst },
            { .name="key_valid", .val=cli_hsp_rx_enc_key_valid, .parms=set_default },
            { .name="ploam_load", .val=cli_hsp_rx_enc_ploam_load, .parms=set_default },
            { .name="type", .val=cli_hsp_rx_enc_type, .parms=set_default },
            { .name="ploamik_onu1", .val=cli_hsp_rx_enc_ploamik_onu1, .parms=set_ploamik_onu1 },
            { .name="ploamik_onu2", .val=cli_hsp_rx_enc_ploamik_onu2, .parms=set_ploamik_onu2 },
            { .name="ploamik_bcst", .val=cli_hsp_rx_enc_ploamik_bcst, .parms=set_ploamik_bcst },
            { .name="cmack2_onu1_0", .val=cli_hsp_rx_enc_cmack2_onu1_0, .parms=set_default },
            { .name="cmack2_onu1_1", .val=cli_hsp_rx_enc_cmack2_onu1_1, .parms=set_default },
            { .name="cmack2_onu1_2", .val=cli_hsp_rx_enc_cmack2_onu1_2, .parms=set_default },
            { .name="cmack2_onu1_3", .val=cli_hsp_rx_enc_cmack2_onu1_3, .parms=set_default },
            { .name="cmack2_onu2_0", .val=cli_hsp_rx_enc_cmack2_onu2_0, .parms=set_default },
            { .name="cmack2_onu2_1", .val=cli_hsp_rx_enc_cmack2_onu2_1, .parms=set_default },
            { .name="cmack2_onu2_2", .val=cli_hsp_rx_enc_cmack2_onu2_2, .parms=set_default },
            { .name="cmack2_onu2_3", .val=cli_hsp_rx_enc_cmack2_onu2_3, .parms=set_default },
            { .name="cmack2_bcst_0", .val=cli_hsp_rx_enc_cmack2_bcst_0, .parms=set_default },
            { .name="cmack2_bcst_1", .val=cli_hsp_rx_enc_cmack2_bcst_1, .parms=set_default },
            { .name="cmack2_bcst_2", .val=cli_hsp_rx_enc_cmack2_bcst_2, .parms=set_default },
            { .name="cmack2_bcst_3", .val=cli_hsp_rx_enc_cmack2_bcst_3, .parms=set_default },
            { .name="key1_onu1", .val=cli_hsp_rx_enc_key1_onu1, .parms=set_key1_onu1 },
            { .name="key2_onu1", .val=cli_hsp_rx_enc_key2_onu1, .parms=set_key2_onu1 },
            { .name="key1_onu2", .val=cli_hsp_rx_enc_key1_onu2, .parms=set_key1_onu2 },
            { .name="key2_onu2", .val=cli_hsp_rx_enc_key2_onu2, .parms=set_key2_onu2 },
            { .name="ploamik_lookup", .val=cli_hsp_rx_enc_ploamik_lookup, .parms=set_ploamik_lookup },
            { .name="cmack2_lookup", .val=cli_hsp_rx_enc_cmack2_lookup, .parms=set_cmack2_lookup },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "get", "get", bcm_hsp_rx_enc_cli_get,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_test_method[] = {
            { .name="low" , .val=bdmf_test_method_low },
            { .name="mid" , .val=bdmf_test_method_mid },
            { .name="high" , .val=bdmf_test_method_high },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "test", "test", bcm_hsp_rx_enc_cli_test,
            BDMFMON_MAKE_PARM_ENUM("method", "low: 0000, mid: 1000, high: 1111", enum_table_test_method, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_address[] = {
            { .name="KEY1_MCST" , .val=bdmf_address_key1_mcst },
            { .name="KEY2_MCST" , .val=bdmf_address_key2_mcst },
            { .name="KEY_VALID" , .val=bdmf_address_key_valid },
            { .name="PLOAM_LOAD" , .val=bdmf_address_ploam_load },
            { .name="TYPE" , .val=bdmf_address_type },
            { .name="PLOAMIK_ONU1" , .val=bdmf_address_ploamik_onu1 },
            { .name="PLOAMIK_ONU2" , .val=bdmf_address_ploamik_onu2 },
            { .name="PLOAMIK_BCST" , .val=bdmf_address_ploamik_bcst },
            { .name="CMACK2_ONU1_0" , .val=bdmf_address_cmack2_onu1_0 },
            { .name="CMACK2_ONU1_1" , .val=bdmf_address_cmack2_onu1_1 },
            { .name="CMACK2_ONU1_2" , .val=bdmf_address_cmack2_onu1_2 },
            { .name="CMACK2_ONU1_3" , .val=bdmf_address_cmack2_onu1_3 },
            { .name="CMACK2_ONU2_0" , .val=bdmf_address_cmack2_onu2_0 },
            { .name="CMACK2_ONU2_1" , .val=bdmf_address_cmack2_onu2_1 },
            { .name="CMACK2_ONU2_2" , .val=bdmf_address_cmack2_onu2_2 },
            { .name="CMACK2_ONU2_3" , .val=bdmf_address_cmack2_onu2_3 },
            { .name="CMACK2_BCST_0" , .val=bdmf_address_cmack2_bcst_0 },
            { .name="CMACK2_BCST_1" , .val=bdmf_address_cmack2_bcst_1 },
            { .name="CMACK2_BCST_2" , .val=bdmf_address_cmack2_bcst_2 },
            { .name="CMACK2_BCST_3" , .val=bdmf_address_cmack2_bcst_3 },
            { .name="KEY1_ONU1" , .val=bdmf_address_key1_onu1 },
            { .name="KEY2_ONU1" , .val=bdmf_address_key2_onu1 },
            { .name="KEY1_ONU2" , .val=bdmf_address_key1_onu2 },
            { .name="KEY2_ONU2" , .val=bdmf_address_key2_onu2 },
            { .name="PLOAMIK_LOOKUP" , .val=bdmf_address_ploamik_lookup },
            { .name="CMACK2_LOOKUP" , .val=bdmf_address_cmack2_lookup },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "address", "address", bcm_hsp_rx_enc_cli_address,
            BDMFMON_MAKE_PARM_ENUM("method", "method", enum_table_address, 0),
            BDMFMON_MAKE_PARM("index2", "onu_id/alloc_id/port_id/etc...", BDMFMON_PARM_NUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    }
    return dir;
}
#endif /* USE_BDMF_SHELL */

