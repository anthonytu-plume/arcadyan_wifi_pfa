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
#include "hsp_rx_recording.h"

bdmf_error_t ag_drv_hsp_rx_recording_trig_set(uint8_t first_trig, uint8_t next_trig, uint16_t trig_delay)
{
    uint32_t reg_trig=0;

#ifdef VALIDATE_PARMS
    if((first_trig >= _2BITS_MAX_VAL_) ||
       (next_trig >= _2BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_trig = RU_FIELD_SET(0, HSP_RX_RECORDING, TRIG, FIRST_TRIG, reg_trig, first_trig);
    reg_trig = RU_FIELD_SET(0, HSP_RX_RECORDING, TRIG, NEXT_TRIG, reg_trig, next_trig);
    reg_trig = RU_FIELD_SET(0, HSP_RX_RECORDING, TRIG, TRIG_DELAY, reg_trig, trig_delay);

    RU_REG_WRITE(0, HSP_RX_RECORDING, TRIG, reg_trig);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_recording_trig_get(uint8_t *first_trig, uint8_t *next_trig, uint16_t *trig_delay)
{
    uint32_t reg_trig;

#ifdef VALIDATE_PARMS
    if(!first_trig || !next_trig || !trig_delay)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_RECORDING, TRIG, reg_trig);

    *first_trig = RU_FIELD_GET(0, HSP_RX_RECORDING, TRIG, FIRST_TRIG, reg_trig);
    *next_trig = RU_FIELD_GET(0, HSP_RX_RECORDING, TRIG, NEXT_TRIG, reg_trig);
    *trig_delay = RU_FIELD_GET(0, HSP_RX_RECORDING, TRIG, TRIG_DELAY, reg_trig);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_recording_mem_data_get(uint32_t mem_data_table, uint32_t *data)
{
    uint32_t reg_mem_data;

#ifdef VALIDATE_PARMS
    if(!data)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((mem_data_table >= 256))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, mem_data_table, HSP_RX_RECORDING, MEM_DATA, reg_mem_data);

    *data = RU_FIELD_GET(0, HSP_RX_RECORDING, MEM_DATA, DATA, reg_mem_data);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_recording_cfg_set(bdmf_boolean stop, uint8_t filt, uint16_t spec)
{
    uint32_t reg_cfg=0;

#ifdef VALIDATE_PARMS
    if((stop >= _1BITS_MAX_VAL_) ||
       (filt >= _2BITS_MAX_VAL_) ||
       (spec >= _14BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_cfg = RU_FIELD_SET(0, HSP_RX_RECORDING, CFG, STOP, reg_cfg, stop);
    reg_cfg = RU_FIELD_SET(0, HSP_RX_RECORDING, CFG, FILT, reg_cfg, filt);
    reg_cfg = RU_FIELD_SET(0, HSP_RX_RECORDING, CFG, SPEC, reg_cfg, spec);

    RU_REG_WRITE(0, HSP_RX_RECORDING, CFG, reg_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_recording_cfg_get(bdmf_boolean *stop, uint8_t *filt, uint16_t *spec)
{
    uint32_t reg_cfg;

#ifdef VALIDATE_PARMS
    if(!stop || !filt || !spec)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_RECORDING, CFG, reg_cfg);

    *stop = RU_FIELD_GET(0, HSP_RX_RECORDING, CFG, STOP, reg_cfg);
    *filt = RU_FIELD_GET(0, HSP_RX_RECORDING, CFG, FILT, reg_cfg);
    *spec = RU_FIELD_GET(0, HSP_RX_RECORDING, CFG, SPEC, reg_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_recording_en_set(bdmf_boolean en, bdmf_boolean bwest_en, bdmf_boolean hlend_en, bdmf_boolean clr_status)
{
    uint32_t reg_en=0;

#ifdef VALIDATE_PARMS
    if((en >= _1BITS_MAX_VAL_) ||
       (bwest_en >= _1BITS_MAX_VAL_) ||
       (hlend_en >= _1BITS_MAX_VAL_) ||
       (clr_status >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_en = RU_FIELD_SET(0, HSP_RX_RECORDING, EN, EN, reg_en, en);
    reg_en = RU_FIELD_SET(0, HSP_RX_RECORDING, EN, BWEST_EN, reg_en, bwest_en);
    reg_en = RU_FIELD_SET(0, HSP_RX_RECORDING, EN, HLEND_EN, reg_en, hlend_en);
    reg_en = RU_FIELD_SET(0, HSP_RX_RECORDING, EN, CLR_STATUS, reg_en, clr_status);

    RU_REG_WRITE(0, HSP_RX_RECORDING, EN, reg_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_recording_en_get(bdmf_boolean *en, bdmf_boolean *bwest_en, bdmf_boolean *hlend_en, bdmf_boolean *clr_status)
{
    uint32_t reg_en;

#ifdef VALIDATE_PARMS
    if(!en || !bwest_en || !hlend_en || !clr_status)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_RECORDING, EN, reg_en);

    *en = RU_FIELD_GET(0, HSP_RX_RECORDING, EN, EN, reg_en);
    *bwest_en = RU_FIELD_GET(0, HSP_RX_RECORDING, EN, BWEST_EN, reg_en);
    *hlend_en = RU_FIELD_GET(0, HSP_RX_RECORDING, EN, HLEND_EN, reg_en);
    *clr_status = RU_FIELD_GET(0, HSP_RX_RECORDING, EN, CLR_STATUS, reg_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_recording_status_get(hsp_rx_recording_status *status)
{
    uint32_t reg_status;

#ifdef VALIDATE_PARMS
    if(!status)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_RECORDING, STATUS, reg_status);

    status->done = RU_FIELD_GET(0, HSP_RX_RECORDING, STATUS, DONE, reg_status);
    status->oom = RU_FIELD_GET(0, HSP_RX_RECORDING, STATUS, OOM, reg_status);
    status->empty = RU_FIELD_GET(0, HSP_RX_RECORDING, STATUS, EMPTY, reg_status);
    status->last_ptr = RU_FIELD_GET(0, HSP_RX_RECORDING, STATUS, LAST_PTR, reg_status);
    status->bwest_done = RU_FIELD_GET(0, HSP_RX_RECORDING, STATUS, BWEST_DONE, reg_status);
    status->bwest_gov = RU_FIELD_GET(0, HSP_RX_RECORDING, STATUS, BWEST_GOV, reg_status);
    status->hlend_done = RU_FIELD_GET(0, HSP_RX_RECORDING, STATUS, HLEND_DONE, reg_status);
    status->hlend_last_ptr = RU_FIELD_GET(0, HSP_RX_RECORDING, STATUS, HLEND_LAST_PTR, reg_status);
    status->hlend_empty = RU_FIELD_GET(0, HSP_RX_RECORDING, STATUS, HLEND_EMPTY, reg_status);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_recording_bwest_cfg_set(uint8_t filt, uint16_t spec, uint8_t nfrm)
{
    uint32_t reg_bwest_cfg=0;

#ifdef VALIDATE_PARMS
    if((filt >= _2BITS_MAX_VAL_) ||
       (spec >= _14BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_bwest_cfg = RU_FIELD_SET(0, HSP_RX_RECORDING, BWEST_CFG, FILT, reg_bwest_cfg, filt);
    reg_bwest_cfg = RU_FIELD_SET(0, HSP_RX_RECORDING, BWEST_CFG, SPEC, reg_bwest_cfg, spec);
    reg_bwest_cfg = RU_FIELD_SET(0, HSP_RX_RECORDING, BWEST_CFG, NFRM, reg_bwest_cfg, nfrm);

    RU_REG_WRITE(0, HSP_RX_RECORDING, BWEST_CFG, reg_bwest_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_recording_bwest_cfg_get(uint8_t *filt, uint16_t *spec, uint8_t *nfrm)
{
    uint32_t reg_bwest_cfg;

#ifdef VALIDATE_PARMS
    if(!filt || !spec || !nfrm)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_RECORDING, BWEST_CFG, reg_bwest_cfg);

    *filt = RU_FIELD_GET(0, HSP_RX_RECORDING, BWEST_CFG, FILT, reg_bwest_cfg);
    *spec = RU_FIELD_GET(0, HSP_RX_RECORDING, BWEST_CFG, SPEC, reg_bwest_cfg);
    *nfrm = RU_FIELD_GET(0, HSP_RX_RECORDING, BWEST_CFG, NFRM, reg_bwest_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_recording_bwest_grantsize_acc_get(uint32_t *value)
{
    uint32_t reg_bwest_grantsize_acc;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_RECORDING, BWEST_GRANTSIZE_ACC, reg_bwest_grantsize_acc);

    *value = RU_FIELD_GET(0, HSP_RX_RECORDING, BWEST_GRANTSIZE_ACC, VALUE, reg_bwest_grantsize_acc);

    return BDMF_ERR_OK;
}

