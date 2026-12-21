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
#include "hsp_rx_pm.h"

bdmf_error_t ag_drv_hsp_rx_pm_sync_lof_get(uint16_t *cnt)
{
    uint32_t reg_sync_lof;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, SYNC_LOF, reg_sync_lof);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, SYNC_LOF, CNT, reg_sync_lof);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_bwmap_hec_err_get(uint16_t *cnt)
{
    uint32_t reg_bwmap_hec_err;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, BWMAP_HEC_ERR, reg_bwmap_hec_err);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, BWMAP_HEC_ERR, CNT, reg_bwmap_hec_err);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_bwmap_invalid_burst_series_get(uint16_t *cnt)
{
    uint32_t reg_bwmap_invalid_burst_series;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, BWMAP_INVALID_BURST_SERIES, reg_bwmap_invalid_burst_series);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, BWMAP_INVALID_BURST_SERIES, CNT, reg_bwmap_invalid_burst_series);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_hlend_hec_err_get(uint16_t *cnt)
{
    uint32_t reg_hlend_hec_err;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, HLEND_HEC_ERR, reg_hlend_hec_err);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, HLEND_HEC_ERR, CNT, reg_hlend_hec_err);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_del_lcdg_get(uint32_t *cnt)
{
    uint32_t reg_del_lcdg;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, DEL_LCDG, reg_del_lcdg);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, DEL_LCDG, CNT, reg_del_lcdg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_sync_ponid_hec_err_get(uint16_t *cnt)
{
    uint32_t reg_sync_ponid_hec_err;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, SYNC_PONID_HEC_ERR, reg_sync_ponid_hec_err);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, SYNC_PONID_HEC_ERR, CNT, reg_sync_ponid_hec_err);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_del_pass_pkt_get(uint32_t *cnt)
{
    uint32_t reg_del_pass_pkt;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, DEL_PASS_PKT, reg_del_pass_pkt);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, DEL_PASS_PKT, CNT, reg_del_pass_pkt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_bwmap_correct_get(uint32_t *cnt)
{
    uint32_t reg_bwmap_correct;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, BWMAP_CORRECT, reg_bwmap_correct);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, BWMAP_CORRECT, CNT, reg_bwmap_correct);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_bwmap_bursts_get(uint16_t *cnt)
{
    uint32_t reg_bwmap_bursts;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, BWMAP_BURSTS, reg_bwmap_bursts);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, BWMAP_BURSTS, CNT, reg_bwmap_bursts);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_xhp_pass_pkt_get(uint32_t *cnt)
{
    uint32_t reg_xhp_pass_pkt;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, XHP_PASS_PKT, reg_xhp_pass_pkt);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, XHP_PASS_PKT, CNT, reg_xhp_pass_pkt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_dec_cant_allocate_get(uint16_t *cnt)
{
    uint32_t reg_dec_cant_allocate;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, DEC_CANT_ALLOCATE, reg_dec_cant_allocate);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, DEC_CANT_ALLOCATE, CNT, reg_dec_cant_allocate);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_dec_invalid_key_idx_get(uint16_t *cnt)
{
    uint32_t reg_dec_invalid_key_idx;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, DEC_INVALID_KEY_IDX, reg_dec_invalid_key_idx);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, DEC_INVALID_KEY_IDX, CNT, reg_dec_invalid_key_idx);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_plp_valid_onuid_get(uint32_t plp_valid_onuid_table, uint16_t *cnt)
{
    uint32_t reg_plp_valid_onuid;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((plp_valid_onuid_table >= 2))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, plp_valid_onuid_table, HSP_RX_PM, PLP_VALID_ONUID, reg_plp_valid_onuid);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, PLP_VALID_ONUID, CNT, reg_plp_valid_onuid);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_plp_valid_bcst_get(uint16_t *cnt)
{
    uint32_t reg_plp_valid_bcst;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, PLP_VALID_BCST, reg_plp_valid_bcst);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, PLP_VALID_BCST, CNT, reg_plp_valid_bcst);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_plp_mic_err_get(uint16_t *cnt)
{
    uint32_t reg_plp_mic_err;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, PLP_MIC_ERR, reg_plp_mic_err);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, PLP_MIC_ERR, CNT, reg_plp_mic_err);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_bwmap_hec_fix_get(uint16_t *cnt)
{
    uint32_t reg_bwmap_hec_fix;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, BWMAP_HEC_FIX, reg_bwmap_hec_fix);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, BWMAP_HEC_FIX, CNT, reg_bwmap_hec_fix);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_hlend_hec_fix_get(uint16_t *cnt)
{
    uint32_t reg_hlend_hec_fix;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, HLEND_HEC_FIX, reg_hlend_hec_fix);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, HLEND_HEC_FIX, CNT, reg_hlend_hec_fix);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_xhp_hec_fix_get(uint16_t *cnt)
{
    uint32_t reg_xhp_hec_fix;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, XHP_HEC_FIX, reg_xhp_hec_fix);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, XHP_HEC_FIX, CNT, reg_xhp_hec_fix);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_sync_sfc_hec_fix_get(uint16_t *cnt)
{
    uint32_t reg_sync_sfc_hec_fix;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, SYNC_SFC_HEC_FIX, reg_sync_sfc_hec_fix);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, SYNC_SFC_HEC_FIX, CNT, reg_sync_sfc_hec_fix);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_sync_ponid_hec_fix_get(uint16_t *cnt)
{
    uint32_t reg_sync_ponid_hec_fix;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, SYNC_PONID_HEC_FIX, reg_sync_ponid_hec_fix);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, SYNC_PONID_HEC_FIX, CNT, reg_sync_ponid_hec_fix);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_xgem_overrun_get(uint16_t *cnt)
{
    uint32_t reg_xgem_overrun;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, XGEM_OVERRUN, reg_xgem_overrun);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, XGEM_OVERRUN, CNT, reg_xgem_overrun);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_bwmap_discard_dis_tx_get(uint16_t *cnt)
{
    uint32_t reg_bwmap_discard_dis_tx;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, BWMAP_DISCARD_DIS_TX, reg_bwmap_discard_dis_tx);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, BWMAP_DISCARD_DIS_TX, CNT, reg_bwmap_discard_dis_tx);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_fec_bit_err_get(uint32_t *cnt)
{
    uint32_t reg_fec_bit_err;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, FEC_BIT_ERR, reg_fec_bit_err);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, FEC_BIT_ERR, CNT, reg_fec_bit_err);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_fec_sym_err_get(uint32_t *cnt)
{
    uint32_t reg_fec_sym_err;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, FEC_SYM_ERR, reg_fec_sym_err);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, FEC_SYM_ERR, CNT, reg_fec_sym_err);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_fec_cw_err_get(uint32_t *cnt)
{
    uint32_t reg_fec_cw_err;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, FEC_CW_ERR, reg_fec_cw_err);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, FEC_CW_ERR, CNT, reg_fec_cw_err);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_fec_uc_cw_get(uint32_t *cnt)
{
    uint32_t reg_fec_uc_cw;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, FEC_UC_CW, reg_fec_uc_cw);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, FEC_UC_CW, CNT, reg_fec_uc_cw);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_bwmap_num_alloc_tcont_get(uint32_t bwmap_num_alloc_tcont_table, uint16_t *cnt)
{
    uint32_t reg_bwmap_num_alloc_tcont;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((bwmap_num_alloc_tcont_table >= 12))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, bwmap_num_alloc_tcont_table, HSP_RX_PM, BWMAP_NUM_ALLOC_TCONT, reg_bwmap_num_alloc_tcont);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, BWMAP_NUM_ALLOC_TCONT, CNT, reg_bwmap_num_alloc_tcont);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_bwmap_tot_bw_tcont_get(uint32_t bwmap_tot_bw_tcont_table, uint32_t *cnt)
{
    uint32_t reg_bwmap_tot_bw_tcont;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((bwmap_tot_bw_tcont_table >= 12))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, bwmap_tot_bw_tcont_table, HSP_RX_PM, BWMAP_TOT_BW_TCONT, reg_bwmap_tot_bw_tcont);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, BWMAP_TOT_BW_TCONT, CNT, reg_bwmap_tot_bw_tcont);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_fs_bip_err_get(uint16_t *cnt)
{
    uint32_t reg_fs_bip_err;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, FS_BIP_ERR, reg_fs_bip_err);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, FS_BIP_ERR, CNT, reg_fs_bip_err);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_xgem_valid_inc_get(uint16_t *cnt)
{
    uint32_t reg_xgem_valid_inc;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, XGEM_VALID_INC, reg_xgem_valid_inc);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, XGEM_VALID_INC, CNT, reg_xgem_valid_inc);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_xgem_cor_hec_inc_get(uint16_t *cnt)
{
    uint32_t reg_xgem_cor_hec_inc;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, XGEM_COR_HEC_INC, reg_xgem_cor_hec_inc);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, XGEM_COR_HEC_INC, CNT, reg_xgem_cor_hec_inc);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_xgem_loss_del_inc_get(uint16_t *cnt)
{
    uint32_t reg_xgem_loss_del_inc;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, XGEM_LOSS_DEL_INC, reg_xgem_loss_del_inc);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, XGEM_LOSS_DEL_INC, CNT, reg_xgem_loss_del_inc);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_xgem_err_pli_inc_get(uint16_t *cnt)
{
    uint32_t reg_xgem_err_pli_inc;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, XGEM_ERR_PLI_INC, reg_xgem_err_pli_inc);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, XGEM_ERR_PLI_INC, CNT, reg_xgem_err_pli_inc);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_xgem_key_err_t_inc_get(uint16_t *cnt)
{
    uint32_t reg_xgem_key_err_t_inc;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, XGEM_KEY_ERR_T_INC, reg_xgem_key_err_t_inc);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, XGEM_KEY_ERR_T_INC, CNT, reg_xgem_key_err_t_inc);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_xgem_loss_t_inc_get(uint16_t *cnt)
{
    uint32_t reg_xgem_loss_t_inc;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, XGEM_LOSS_T_INC, reg_xgem_loss_t_inc);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, XGEM_LOSS_T_INC, CNT, reg_xgem_loss_t_inc);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_xgem_idle_sum_get(uint32_t *cnt)
{
    uint32_t reg_xgem_idle_sum;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_PM, XGEM_IDLE_SUM, reg_xgem_idle_sum);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, XGEM_IDLE_SUM, CNT, reg_xgem_idle_sum);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_xhp_xgem_per_flow_get(uint32_t xhp_xgem_per_flow_table, uint32_t *cnt)
{
    uint32_t reg_xhp_xgem_per_flow;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xhp_xgem_per_flow_table >= 256))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, xhp_xgem_per_flow_table, HSP_RX_PM, XHP_XGEM_PER_FLOW, reg_xhp_xgem_per_flow);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, XHP_XGEM_PER_FLOW, CNT, reg_xhp_xgem_per_flow);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_pm_xhp_bytes_per_flow_get(uint32_t xhp_bytes_per_flow_table, uint32_t *cnt)
{
    uint32_t reg_xhp_bytes_per_flow;

#ifdef VALIDATE_PARMS
    if(!cnt)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xhp_bytes_per_flow_table >= 256))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, xhp_bytes_per_flow_table, HSP_RX_PM, XHP_BYTES_PER_FLOW, reg_xhp_bytes_per_flow);

    *cnt = RU_FIELD_GET(0, HSP_RX_PM, XHP_BYTES_PER_FLOW, CNT, reg_xhp_bytes_per_flow);

    return BDMF_ERR_OK;
}

