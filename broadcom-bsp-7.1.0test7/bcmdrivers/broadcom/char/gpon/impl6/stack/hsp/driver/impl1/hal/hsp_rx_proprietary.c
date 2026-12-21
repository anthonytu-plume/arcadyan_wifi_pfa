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
#include "hsp_rx_proprietary.h"

bdmf_error_t ag_drv_hsp_rx_proprietary_sync_cfg_set(const hsp_rx_proprietary_sync_cfg *sync_cfg)
{
    uint32_t reg_sync_cfg=0;

#ifdef VALIDATE_PARMS
    if(!sync_cfg)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((sync_cfg->psync_tol_sync >= _3BITS_MAX_VAL_) ||
       (sync_cfg->psync_tol_other >= _3BITS_MAX_VAL_) ||
       (sync_cfg->sfc_msb_mask >= _1BITS_MAX_VAL_) ||
       (sync_cfg->xgd_disable_hunt >= _1BITS_MAX_VAL_) ||
       (sync_cfg->xgd_strict_idle_pli >= _1BITS_MAX_VAL_) ||
       (sync_cfg->sync_psync_src >= _2BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sync_cfg = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, SYNC_CFG, PSYNC_TOL_SYNC, reg_sync_cfg, sync_cfg->psync_tol_sync);
    reg_sync_cfg = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, SYNC_CFG, PSYNC_TOL_OTHER, reg_sync_cfg, sync_cfg->psync_tol_other);
    reg_sync_cfg = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, SYNC_CFG, SFC_MSB_MASK, reg_sync_cfg, sync_cfg->sfc_msb_mask);
    reg_sync_cfg = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, SYNC_CFG, XGD_DISABLE_HUNT, reg_sync_cfg, sync_cfg->xgd_disable_hunt);
    reg_sync_cfg = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, SYNC_CFG, XGD_STRICT_IDLE_PLI, reg_sync_cfg, sync_cfg->xgd_strict_idle_pli);
    reg_sync_cfg = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, SYNC_CFG, SYNC_PSYNC_SRC, reg_sync_cfg, sync_cfg->sync_psync_src);

    RU_REG_WRITE(0, HSP_RX_PROPRIETARY, SYNC_CFG, reg_sync_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_sync_cfg_get(hsp_rx_proprietary_sync_cfg *sync_cfg)
{
    uint32_t reg_sync_cfg;

#ifdef VALIDATE_PARMS
    if(!sync_cfg)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PROPRIETARY, SYNC_CFG, reg_sync_cfg);

    sync_cfg->psync_tol_sync = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, SYNC_CFG, PSYNC_TOL_SYNC, reg_sync_cfg);
    sync_cfg->psync_tol_other = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, SYNC_CFG, PSYNC_TOL_OTHER, reg_sync_cfg);
    sync_cfg->sfc_msb_mask = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, SYNC_CFG, SFC_MSB_MASK, reg_sync_cfg);
    sync_cfg->xgd_disable_hunt = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, SYNC_CFG, XGD_DISABLE_HUNT, reg_sync_cfg);
    sync_cfg->xgd_strict_idle_pli = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, SYNC_CFG, XGD_STRICT_IDLE_PLI, reg_sync_cfg);
    sync_cfg->sync_psync_src = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, SYNC_CFG, SYNC_PSYNC_SRC, reg_sync_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_fec_force_set(uint8_t state, uint8_t type, bdmf_boolean ignore)
{
    uint32_t reg_fec_force=0;

#ifdef VALIDATE_PARMS
    if((state >= _2BITS_MAX_VAL_) ||
       (type >= _2BITS_MAX_VAL_) ||
       (ignore >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_fec_force = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, FEC_FORCE, STATE, reg_fec_force, state);
    reg_fec_force = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, FEC_FORCE, TYPE, reg_fec_force, type);
    reg_fec_force = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, FEC_FORCE, IGNORE, reg_fec_force, ignore);

    RU_REG_WRITE(0, HSP_RX_PROPRIETARY, FEC_FORCE, reg_fec_force);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_fec_force_get(uint8_t *state, uint8_t *type, bdmf_boolean *ignore)
{
    uint32_t reg_fec_force;

#ifdef VALIDATE_PARMS
    if(!state || !type || !ignore)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PROPRIETARY, FEC_FORCE, reg_fec_force);

    *state = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, FEC_FORCE, STATE, reg_fec_force);
    *type = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, FEC_FORCE, TYPE, reg_fec_force);
    *ignore = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, FEC_FORCE, IGNORE, reg_fec_force);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_access_set(bdmf_boolean enable, bdmf_boolean record, bdmf_boolean force_bip, uint16_t allocid)
{
    uint32_t reg_access=0;

#ifdef VALIDATE_PARMS
    if((enable >= _1BITS_MAX_VAL_) ||
       (record >= _1BITS_MAX_VAL_) ||
       (force_bip >= _1BITS_MAX_VAL_) ||
       (allocid >= _14BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_access = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, ACCESS, ENABLE, reg_access, enable);
    reg_access = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, ACCESS, RECORD, reg_access, record);
    reg_access = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, ACCESS, FORCE_BIP, reg_access, force_bip);
    reg_access = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, ACCESS, ALLOCID, reg_access, allocid);

    RU_REG_WRITE(0, HSP_RX_PROPRIETARY, ACCESS, reg_access);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_access_get(bdmf_boolean *enable, bdmf_boolean *record, bdmf_boolean *force_bip, uint16_t *allocid)
{
    uint32_t reg_access;

#ifdef VALIDATE_PARMS
    if(!enable || !record || !force_bip || !allocid)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PROPRIETARY, ACCESS, reg_access);

    *enable = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, ACCESS, ENABLE, reg_access);
    *record = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, ACCESS, RECORD, reg_access);
    *force_bip = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, ACCESS, FORCE_BIP, reg_access);
    *allocid = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, ACCESS, ALLOCID, reg_access);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_dbg_vect_set(uint16_t select)
{
    uint32_t reg_dbg_vect=0;

#ifdef VALIDATE_PARMS
    if((select >= _10BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_dbg_vect = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, DBG_VECT, SELECT, reg_dbg_vect, select);

    RU_REG_WRITE(0, HSP_RX_PROPRIETARY, DBG_VECT, reg_dbg_vect);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_dbg_vect_get(uint16_t *select)
{
    uint32_t reg_dbg_vect;

#ifdef VALIDATE_PARMS
    if(!select)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PROPRIETARY, DBG_VECT, reg_dbg_vect);

    *select = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, DBG_VECT, SELECT, reg_dbg_vect);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_dbg_genstat_get(hsp_rx_proprietary_dbg_genstat *dbg_genstat)
{
    uint32_t reg_dbg_genstat;

#ifdef VALIDATE_PARMS
    if(!dbg_genstat)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PROPRIETARY, DBG_GENSTAT, reg_dbg_genstat);

    dbg_genstat->fec_type = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, DBG_GENSTAT, FEC_TYPE, reg_dbg_genstat);
    dbg_genstat->sync_state = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, DBG_GENSTAT, SYNC_STATE, reg_dbg_genstat);
    dbg_genstat->pipe_empty = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, DBG_GENSTAT, PIPE_EMPTY, reg_dbg_genstat);
    dbg_genstat->fec_ind_on_cnt = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, DBG_GENSTAT, FEC_IND_ON_CNT, reg_dbg_genstat);
    dbg_genstat->fec_ind_off_cnt = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, DBG_GENSTAT, FEC_IND_OFF_CNT, reg_dbg_genstat);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_plp_cfg_set(bdmf_boolean relaxed_ploams_per_frame)
{
    uint32_t reg_plp_cfg=0;

#ifdef VALIDATE_PARMS
    if((relaxed_ploams_per_frame >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_plp_cfg = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, PLP_CFG, RELAXED_PLOAMS_PER_FRAME, reg_plp_cfg, relaxed_ploams_per_frame);

    RU_REG_WRITE(0, HSP_RX_PROPRIETARY, PLP_CFG, reg_plp_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_plp_cfg_get(bdmf_boolean *relaxed_ploams_per_frame)
{
    uint32_t reg_plp_cfg;

#ifdef VALIDATE_PARMS
    if(!relaxed_ploams_per_frame)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PROPRIETARY, PLP_CFG, reg_plp_cfg);

    *relaxed_ploams_per_frame = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, PLP_CFG, RELAXED_PLOAMS_PER_FRAME, reg_plp_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_pm_bip_err_get(uint32_t *cnt)
{
    uint32_t reg_pm_bip_err;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PROPRIETARY, PM_BIP_ERR, reg_pm_bip_err);

    *cnt = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, PM_BIP_ERR, CNT, reg_pm_bip_err);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_chicken_set(const hsp_rx_proprietary_chicken *chicken)
{
    uint32_t reg_chicken=0;

#ifdef VALIDATE_PARMS
    if(!chicken)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((chicken->xgem_enc_style >= _1BITS_MAX_VAL_) ||
       (chicken->disable_hecfix_sync >= _1BITS_MAX_VAL_) ||
       (chicken->disable_hecfix_xgtch >= _1BITS_MAX_VAL_) ||
       (chicken->disable_hecfix_xgemh >= _1BITS_MAX_VAL_) ||
       (chicken->disable_hecdet_sync >= _1BITS_MAX_VAL_) ||
       (chicken->disable_hecdet_xgtch >= _1BITS_MAX_VAL_) ||
       (chicken->disable_hecdet_xgemh >= _1BITS_MAX_VAL_) ||
       (chicken->xgem_del_resync_proc >= _1BITS_MAX_VAL_) ||
       (chicken->bwmap_data_mask >= _1BITS_MAX_VAL_) ||
       (chicken->bwmap_14bit_mode >= _1BITS_MAX_VAL_) ||
       (chicken->hlend_bip_force >= _1BITS_MAX_VAL_) ||
       (chicken->hlend_bip_state >= _1BITS_MAX_VAL_) ||
       (chicken->bwmap_series_fwi_ignore >= _1BITS_MAX_VAL_) ||
       (chicken->hecmode_sync >= _1BITS_MAX_VAL_) ||
       (chicken->hecmode_xgtch >= _1BITS_MAX_VAL_) ||
       (chicken->hecmode_xgemh >= _1BITS_MAX_VAL_) ||
       (chicken->hlend_hsp_trailer_force >= _1BITS_MAX_VAL_) ||
       (chicken->disable_hsp_sync_msmt_cnt_clr >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_chicken = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, CHICKEN, XGEM_ENC_STYLE, reg_chicken, chicken->xgem_enc_style);
    reg_chicken = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, CHICKEN, DISABLE_HECFIX_SYNC, reg_chicken, chicken->disable_hecfix_sync);
    reg_chicken = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, CHICKEN, DISABLE_HECFIX_XGTCH, reg_chicken, chicken->disable_hecfix_xgtch);
    reg_chicken = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, CHICKEN, DISABLE_HECFIX_XGEMH, reg_chicken, chicken->disable_hecfix_xgemh);
    reg_chicken = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, CHICKEN, DISABLE_HECDET_SYNC, reg_chicken, chicken->disable_hecdet_sync);
    reg_chicken = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, CHICKEN, DISABLE_HECDET_XGTCH, reg_chicken, chicken->disable_hecdet_xgtch);
    reg_chicken = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, CHICKEN, DISABLE_HECDET_XGEMH, reg_chicken, chicken->disable_hecdet_xgemh);
    reg_chicken = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, CHICKEN, XGEM_DEL_RESYNC_PROC, reg_chicken, chicken->xgem_del_resync_proc);
    reg_chicken = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, CHICKEN, BWMAP_DATA_MASK, reg_chicken, chicken->bwmap_data_mask);
    reg_chicken = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, CHICKEN, BWMAP_14BIT_MODE, reg_chicken, chicken->bwmap_14bit_mode);
    reg_chicken = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, CHICKEN, HLEND_BIP_FORCE, reg_chicken, chicken->hlend_bip_force);
    reg_chicken = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, CHICKEN, HLEND_BIP_STATE, reg_chicken, chicken->hlend_bip_state);
    reg_chicken = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, CHICKEN, BWMAP_SERIES_FWI_IGNORE, reg_chicken, chicken->bwmap_series_fwi_ignore);
    reg_chicken = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, CHICKEN, HECMODE_SYNC, reg_chicken, chicken->hecmode_sync);
    reg_chicken = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, CHICKEN, HECMODE_XGTCH, reg_chicken, chicken->hecmode_xgtch);
    reg_chicken = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, CHICKEN, HECMODE_XGEMH, reg_chicken, chicken->hecmode_xgemh);
    reg_chicken = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, CHICKEN, HLEND_HSP_TRAILER_FORCE, reg_chicken, chicken->hlend_hsp_trailer_force);
    reg_chicken = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, CHICKEN, DISABLE_HSP_SYNC_MSMT_CNT_CLR, reg_chicken, chicken->disable_hsp_sync_msmt_cnt_clr);

    RU_REG_WRITE(0, HSP_RX_PROPRIETARY, CHICKEN, reg_chicken);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_chicken_get(hsp_rx_proprietary_chicken *chicken)
{
    uint32_t reg_chicken;

#ifdef VALIDATE_PARMS
    if(!chicken)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PROPRIETARY, CHICKEN, reg_chicken);

    chicken->xgem_enc_style = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, CHICKEN, XGEM_ENC_STYLE, reg_chicken);
    chicken->disable_hecfix_sync = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, CHICKEN, DISABLE_HECFIX_SYNC, reg_chicken);
    chicken->disable_hecfix_xgtch = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, CHICKEN, DISABLE_HECFIX_XGTCH, reg_chicken);
    chicken->disable_hecfix_xgemh = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, CHICKEN, DISABLE_HECFIX_XGEMH, reg_chicken);
    chicken->disable_hecdet_sync = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, CHICKEN, DISABLE_HECDET_SYNC, reg_chicken);
    chicken->disable_hecdet_xgtch = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, CHICKEN, DISABLE_HECDET_XGTCH, reg_chicken);
    chicken->disable_hecdet_xgemh = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, CHICKEN, DISABLE_HECDET_XGEMH, reg_chicken);
    chicken->xgem_del_resync_proc = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, CHICKEN, XGEM_DEL_RESYNC_PROC, reg_chicken);
    chicken->bwmap_data_mask = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, CHICKEN, BWMAP_DATA_MASK, reg_chicken);
    chicken->bwmap_14bit_mode = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, CHICKEN, BWMAP_14BIT_MODE, reg_chicken);
    chicken->hlend_bip_force = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, CHICKEN, HLEND_BIP_FORCE, reg_chicken);
    chicken->hlend_bip_state = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, CHICKEN, HLEND_BIP_STATE, reg_chicken);
    chicken->bwmap_series_fwi_ignore = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, CHICKEN, BWMAP_SERIES_FWI_IGNORE, reg_chicken);
    chicken->hecmode_sync = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, CHICKEN, HECMODE_SYNC, reg_chicken);
    chicken->hecmode_xgtch = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, CHICKEN, HECMODE_XGTCH, reg_chicken);
    chicken->hecmode_xgemh = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, CHICKEN, HECMODE_XGEMH, reg_chicken);
    chicken->hlend_hsp_trailer_force = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, CHICKEN, HLEND_HSP_TRAILER_FORCE, reg_chicken);
    chicken->disable_hsp_sync_msmt_cnt_clr = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, CHICKEN, DISABLE_HSP_SYNC_MSMT_CNT_CLR, reg_chicken);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_ponid_mask_msb_set(uint32_t mask)
{
    uint32_t reg_ponid_mask_msb=0;

#ifdef VALIDATE_PARMS
    if((mask >= _19BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ponid_mask_msb = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, PONID_MASK_MSB, MASK, reg_ponid_mask_msb, mask);

    RU_REG_WRITE(0, HSP_RX_PROPRIETARY, PONID_MASK_MSB, reg_ponid_mask_msb);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_ponid_mask_msb_get(uint32_t *mask)
{
    uint32_t reg_ponid_mask_msb;

#ifdef VALIDATE_PARMS
    if(!mask)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PROPRIETARY, PONID_MASK_MSB, reg_ponid_mask_msb);

    *mask = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, PONID_MASK_MSB, MASK, reg_ponid_mask_msb);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_ponid_mask_lsb_set(uint32_t mask)
{
    uint32_t reg_ponid_mask_lsb=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ponid_mask_lsb = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, PONID_MASK_LSB, MASK, reg_ponid_mask_lsb, mask);

    RU_REG_WRITE(0, HSP_RX_PROPRIETARY, PONID_MASK_LSB, reg_ponid_mask_lsb);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_ponid_mask_lsb_get(uint32_t *mask)
{
    uint32_t reg_ponid_mask_lsb;

#ifdef VALIDATE_PARMS
    if(!mask)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PROPRIETARY, PONID_MASK_LSB, reg_ponid_mask_lsb);

    *mask = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, PONID_MASK_LSB, MASK, reg_ponid_mask_lsb);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_idle_portid_set(uint16_t idle_portid)
{
    uint32_t reg_idle_portid=0;

#ifdef VALIDATE_PARMS
#endif

    reg_idle_portid = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, IDLE_PORTID, IDLE_PORTID, reg_idle_portid, idle_portid);

    RU_REG_WRITE(0, HSP_RX_PROPRIETARY, IDLE_PORTID, reg_idle_portid);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_idle_portid_get(uint16_t *idle_portid)
{
    uint32_t reg_idle_portid;

#ifdef VALIDATE_PARMS
    if(!idle_portid)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PROPRIETARY, IDLE_PORTID, reg_idle_portid);

    *idle_portid = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, IDLE_PORTID, IDLE_PORTID, reg_idle_portid);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_ngpon2_fec_params_set(const hsp_rx_proprietary_ngpon2_fec_params *ngpon2_fec_params)
{
    uint32_t reg_ngpon2_fec_params=0;

#ifdef VALIDATE_PARMS
    if(!ngpon2_fec_params)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ngpon2_fec_params->fec_bit_pos1 >= _6BITS_MAX_VAL_) ||
       (ngpon2_fec_params->fec_on_val1 >= _1BITS_MAX_VAL_) ||
       (ngpon2_fec_params->fec_comp_en1 >= _1BITS_MAX_VAL_) ||
       (ngpon2_fec_params->fec_bit_pos2 >= _6BITS_MAX_VAL_) ||
       (ngpon2_fec_params->fec_on_val2 >= _1BITS_MAX_VAL_) ||
       (ngpon2_fec_params->fec_comp_en2 >= _1BITS_MAX_VAL_) ||
       (ngpon2_fec_params->fectype_stability_thr >= _4BITS_MAX_VAL_) ||
       (ngpon2_fec_params->oc_source >= _1BITS_MAX_VAL_) ||
       (ngpon2_fec_params->allow_otf_change >= _1BITS_MAX_VAL_) ||
       (ngpon2_fec_params->fec_off_val1 >= _1BITS_MAX_VAL_) ||
       (ngpon2_fec_params->fec_off_val2 >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ngpon2_fec_params = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, NGPON2_FEC_PARAMS, FEC_BIT_POS1, reg_ngpon2_fec_params, ngpon2_fec_params->fec_bit_pos1);
    reg_ngpon2_fec_params = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, NGPON2_FEC_PARAMS, FEC_ON_VAL1, reg_ngpon2_fec_params, ngpon2_fec_params->fec_on_val1);
    reg_ngpon2_fec_params = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, NGPON2_FEC_PARAMS, FEC_COMP_EN1, reg_ngpon2_fec_params, ngpon2_fec_params->fec_comp_en1);
    reg_ngpon2_fec_params = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, NGPON2_FEC_PARAMS, FEC_BIT_POS2, reg_ngpon2_fec_params, ngpon2_fec_params->fec_bit_pos2);
    reg_ngpon2_fec_params = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, NGPON2_FEC_PARAMS, FEC_ON_VAL2, reg_ngpon2_fec_params, ngpon2_fec_params->fec_on_val2);
    reg_ngpon2_fec_params = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, NGPON2_FEC_PARAMS, FEC_COMP_EN2, reg_ngpon2_fec_params, ngpon2_fec_params->fec_comp_en2);
    reg_ngpon2_fec_params = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, NGPON2_FEC_PARAMS, FECTYPE_STABILITY_THR, reg_ngpon2_fec_params, ngpon2_fec_params->fectype_stability_thr);
    reg_ngpon2_fec_params = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, NGPON2_FEC_PARAMS, OC_SOURCE, reg_ngpon2_fec_params, ngpon2_fec_params->oc_source);
    reg_ngpon2_fec_params = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, NGPON2_FEC_PARAMS, ALLOW_OTF_CHANGE, reg_ngpon2_fec_params, ngpon2_fec_params->allow_otf_change);
    reg_ngpon2_fec_params = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, NGPON2_FEC_PARAMS, FEC_OFF_VAL1, reg_ngpon2_fec_params, ngpon2_fec_params->fec_off_val1);
    reg_ngpon2_fec_params = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, NGPON2_FEC_PARAMS, FEC_OFF_VAL2, reg_ngpon2_fec_params, ngpon2_fec_params->fec_off_val2);

    RU_REG_WRITE(0, HSP_RX_PROPRIETARY, NGPON2_FEC_PARAMS, reg_ngpon2_fec_params);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_ngpon2_fec_params_get(hsp_rx_proprietary_ngpon2_fec_params *ngpon2_fec_params)
{
    uint32_t reg_ngpon2_fec_params;

#ifdef VALIDATE_PARMS
    if(!ngpon2_fec_params)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PROPRIETARY, NGPON2_FEC_PARAMS, reg_ngpon2_fec_params);

    ngpon2_fec_params->fec_bit_pos1 = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, NGPON2_FEC_PARAMS, FEC_BIT_POS1, reg_ngpon2_fec_params);
    ngpon2_fec_params->fec_on_val1 = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, NGPON2_FEC_PARAMS, FEC_ON_VAL1, reg_ngpon2_fec_params);
    ngpon2_fec_params->fec_comp_en1 = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, NGPON2_FEC_PARAMS, FEC_COMP_EN1, reg_ngpon2_fec_params);
    ngpon2_fec_params->fec_bit_pos2 = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, NGPON2_FEC_PARAMS, FEC_BIT_POS2, reg_ngpon2_fec_params);
    ngpon2_fec_params->fec_on_val2 = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, NGPON2_FEC_PARAMS, FEC_ON_VAL2, reg_ngpon2_fec_params);
    ngpon2_fec_params->fec_comp_en2 = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, NGPON2_FEC_PARAMS, FEC_COMP_EN2, reg_ngpon2_fec_params);
    ngpon2_fec_params->fectype_stability_thr = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, NGPON2_FEC_PARAMS, FECTYPE_STABILITY_THR, reg_ngpon2_fec_params);
    ngpon2_fec_params->oc_source = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, NGPON2_FEC_PARAMS, OC_SOURCE, reg_ngpon2_fec_params);
    ngpon2_fec_params->allow_otf_change = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, NGPON2_FEC_PARAMS, ALLOW_OTF_CHANGE, reg_ngpon2_fec_params);
    ngpon2_fec_params->fec_off_val1 = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, NGPON2_FEC_PARAMS, FEC_OFF_VAL1, reg_ngpon2_fec_params);
    ngpon2_fec_params->fec_off_val2 = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, NGPON2_FEC_PARAMS, FEC_OFF_VAL2, reg_ngpon2_fec_params);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_amcc_grant_params_set(uint16_t starttime, uint16_t grantsize)
{
    uint32_t reg_amcc_grant_params=0;

#ifdef VALIDATE_PARMS
#endif

    reg_amcc_grant_params = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, AMCC_GRANT_PARAMS, STARTTIME, reg_amcc_grant_params, starttime);
    reg_amcc_grant_params = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, AMCC_GRANT_PARAMS, GRANTSIZE, reg_amcc_grant_params, grantsize);

    RU_REG_WRITE(0, HSP_RX_PROPRIETARY, AMCC_GRANT_PARAMS, reg_amcc_grant_params);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_amcc_grant_params_get(uint16_t *starttime, uint16_t *grantsize)
{
    uint32_t reg_amcc_grant_params;

#ifdef VALIDATE_PARMS
    if(!starttime || !grantsize)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PROPRIETARY, AMCC_GRANT_PARAMS, reg_amcc_grant_params);

    *starttime = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, AMCC_GRANT_PARAMS, STARTTIME, reg_amcc_grant_params);
    *grantsize = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, AMCC_GRANT_PARAMS, GRANTSIZE, reg_amcc_grant_params);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_amcc_grant_params2_set(const hsp_rx_proprietary_amcc_grant_params2 *amcc_grant_params2)
{
    uint32_t reg_amcc_grant_params2=0;

#ifdef VALIDATE_PARMS
    if(!amcc_grant_params2)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((amcc_grant_params2->proc_enable >= _1BITS_MAX_VAL_) ||
       (amcc_grant_params2->amcc_series_cond >= _1BITS_MAX_VAL_) ||
       (amcc_grant_params2->first_only >= _1BITS_MAX_VAL_) ||
       (amcc_grant_params2->flags >= _2BITS_MAX_VAL_) ||
       (amcc_grant_params2->comp_flags >= _2BITS_MAX_VAL_) ||
       (amcc_grant_params2->allocid >= _14BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_amcc_grant_params2 = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, AMCC_GRANT_PARAMS2, PROC_ENABLE, reg_amcc_grant_params2, amcc_grant_params2->proc_enable);
    reg_amcc_grant_params2 = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, AMCC_GRANT_PARAMS2, AMCC_SERIES_COND, reg_amcc_grant_params2, amcc_grant_params2->amcc_series_cond);
    reg_amcc_grant_params2 = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, AMCC_GRANT_PARAMS2, FIRST_ONLY, reg_amcc_grant_params2, amcc_grant_params2->first_only);
    reg_amcc_grant_params2 = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, AMCC_GRANT_PARAMS2, FLAGS, reg_amcc_grant_params2, amcc_grant_params2->flags);
    reg_amcc_grant_params2 = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, AMCC_GRANT_PARAMS2, COMP_FLAGS, reg_amcc_grant_params2, amcc_grant_params2->comp_flags);
    reg_amcc_grant_params2 = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, AMCC_GRANT_PARAMS2, ALLOCID, reg_amcc_grant_params2, amcc_grant_params2->allocid);

    RU_REG_WRITE(0, HSP_RX_PROPRIETARY, AMCC_GRANT_PARAMS2, reg_amcc_grant_params2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_amcc_grant_params2_get(hsp_rx_proprietary_amcc_grant_params2 *amcc_grant_params2)
{
    uint32_t reg_amcc_grant_params2;

#ifdef VALIDATE_PARMS
    if(!amcc_grant_params2)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PROPRIETARY, AMCC_GRANT_PARAMS2, reg_amcc_grant_params2);

    amcc_grant_params2->proc_enable = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, AMCC_GRANT_PARAMS2, PROC_ENABLE, reg_amcc_grant_params2);
    amcc_grant_params2->amcc_series_cond = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, AMCC_GRANT_PARAMS2, AMCC_SERIES_COND, reg_amcc_grant_params2);
    amcc_grant_params2->first_only = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, AMCC_GRANT_PARAMS2, FIRST_ONLY, reg_amcc_grant_params2);
    amcc_grant_params2->flags = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, AMCC_GRANT_PARAMS2, FLAGS, reg_amcc_grant_params2);
    amcc_grant_params2->comp_flags = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, AMCC_GRANT_PARAMS2, COMP_FLAGS, reg_amcc_grant_params2);
    amcc_grant_params2->allocid = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, AMCC_GRANT_PARAMS2, ALLOCID, reg_amcc_grant_params2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_k_table1_set(uint8_t d1, uint8_t k1, uint8_t d2, uint8_t k2)
{
    uint32_t reg_k_table1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_k_table1 = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, K_TABLE1, D1, reg_k_table1, d1);
    reg_k_table1 = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, K_TABLE1, K1, reg_k_table1, k1);
    reg_k_table1 = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, K_TABLE1, D2, reg_k_table1, d2);
    reg_k_table1 = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, K_TABLE1, K2, reg_k_table1, k2);

    RU_REG_WRITE(0, HSP_RX_PROPRIETARY, K_TABLE1, reg_k_table1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_k_table1_get(uint8_t *d1, uint8_t *k1, uint8_t *d2, uint8_t *k2)
{
    uint32_t reg_k_table1;

#ifdef VALIDATE_PARMS
    if(!d1 || !k1 || !d2 || !k2)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PROPRIETARY, K_TABLE1, reg_k_table1);

    *d1 = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, K_TABLE1, D1, reg_k_table1);
    *k1 = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, K_TABLE1, K1, reg_k_table1);
    *d2 = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, K_TABLE1, D2, reg_k_table1);
    *k2 = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, K_TABLE1, K2, reg_k_table1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_k_table2_set(uint8_t d1, uint8_t k1, uint8_t d2, uint8_t k2)
{
    uint32_t reg_k_table2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_k_table2 = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, K_TABLE2, D1, reg_k_table2, d1);
    reg_k_table2 = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, K_TABLE2, K1, reg_k_table2, k1);
    reg_k_table2 = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, K_TABLE2, D2, reg_k_table2, d2);
    reg_k_table2 = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, K_TABLE2, K2, reg_k_table2, k2);

    RU_REG_WRITE(0, HSP_RX_PROPRIETARY, K_TABLE2, reg_k_table2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_k_table2_get(uint8_t *d1, uint8_t *k1, uint8_t *d2, uint8_t *k2)
{
    uint32_t reg_k_table2;

#ifdef VALIDATE_PARMS
    if(!d1 || !k1 || !d2 || !k2)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PROPRIETARY, K_TABLE2, reg_k_table2);

    *d1 = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, K_TABLE2, D1, reg_k_table2);
    *k1 = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, K_TABLE2, K1, reg_k_table2);
    *d2 = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, K_TABLE2, D2, reg_k_table2);
    *k2 = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, K_TABLE2, K2, reg_k_table2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_unexpected_k_get(uint16_t *cnt)
{
    uint32_t reg_unexpected_k;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PROPRIETARY, UNEXPECTED_K, reg_unexpected_k);

    *cnt = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, UNEXPECTED_K, CNT, reg_unexpected_k);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_ploam_use_default_key_set(uint32_t key_select)
{
    uint32_t reg_ploam_use_default_key=0;

#ifdef VALIDATE_PARMS
#endif

    reg_ploam_use_default_key = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, PLOAM_USE_DEFAULT_KEY, KEY_SELECT, reg_ploam_use_default_key, key_select);

    RU_REG_WRITE(0, HSP_RX_PROPRIETARY, PLOAM_USE_DEFAULT_KEY, reg_ploam_use_default_key);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_ploam_use_default_key_get(uint32_t *key_select)
{
    uint32_t reg_ploam_use_default_key;

#ifdef VALIDATE_PARMS
    if(!key_select)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PROPRIETARY, PLOAM_USE_DEFAULT_KEY, reg_ploam_use_default_key);

    *key_select = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, PLOAM_USE_DEFAULT_KEY, KEY_SELECT, reg_ploam_use_default_key);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_tod_max_diff_secs_set(uint8_t value)
{
    uint32_t reg_tod_max_diff_secs=0;

#ifdef VALIDATE_PARMS
    if((value >= _3BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_tod_max_diff_secs = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, TOD_MAX_DIFF_SECS, VALUE, reg_tod_max_diff_secs, value);

    RU_REG_WRITE(0, HSP_RX_PROPRIETARY, TOD_MAX_DIFF_SECS, reg_tod_max_diff_secs);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_tod_max_diff_secs_get(uint8_t *value)
{
    uint32_t reg_tod_max_diff_secs;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PROPRIETARY, TOD_MAX_DIFF_SECS, reg_tod_max_diff_secs);

    *value = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, TOD_MAX_DIFF_SECS, VALUE, reg_tod_max_diff_secs);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_debug_bus_get(uint32_t *value)
{
    uint32_t reg_debug_bus;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PROPRIETARY, DEBUG_BUS, reg_debug_bus);

    *value = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, DEBUG_BUS, VALUE, reg_debug_bus);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_cap_width_set(uint8_t value)
{
    uint32_t reg_cap_width=0;

#ifdef VALIDATE_PARMS
    if((value >= _6BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_cap_width = RU_FIELD_SET(0, HSP_RX_PROPRIETARY, CAP_WIDTH, VALUE, reg_cap_width, value);

    RU_REG_WRITE(0, HSP_RX_PROPRIETARY, CAP_WIDTH, reg_cap_width);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_proprietary_cap_width_get(uint8_t *value)
{
    uint32_t reg_cap_width;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PROPRIETARY, CAP_WIDTH, reg_cap_width);

    *value = RU_FIELD_GET(0, HSP_RX_PROPRIETARY, CAP_WIDTH, VALUE, reg_cap_width);

    return BDMF_ERR_OK;
}

