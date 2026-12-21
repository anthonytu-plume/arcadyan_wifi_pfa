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
#include "hsp_rx_int.h"

bdmf_error_t ag_drv_hsp_rx_int_isr_set(const hsp_rx_int_isr *isr)
{
    uint32_t reg_isr=0;

#ifdef VALIDATE_PARMS
    if(!isr)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((isr->tm_fifo_ovf >= _1BITS_MAX_VAL_) ||
       (isr->bw_fifo_ovf >= _1BITS_MAX_VAL_) ||
       (isr->aes_fail >= _1BITS_MAX_VAL_) ||
       (isr->fwi_state_change >= _1BITS_MAX_VAL_) ||
       (isr->lof_state_change >= _1BITS_MAX_VAL_) ||
       (isr->lcdg_state_change >= _1BITS_MAX_VAL_) ||
       (isr->error_crypto_oflw >= _1BITS_MAX_VAL_) ||
       (isr->tod_update >= _1BITS_MAX_VAL_) ||
       (isr->bw_dis_tx >= _1BITS_MAX_VAL_) ||
       (isr->inv_key >= _1BITS_MAX_VAL_) ||
       (isr->bwmap_rec_done >= _1BITS_MAX_VAL_) ||
       (isr->ponid_inconsist >= _1BITS_MAX_VAL_) ||
       (isr->inv_portid_change >= _1BITS_MAX_VAL_) ||
       (isr->fec_fatal_error >= _1BITS_MAX_VAL_) ||
       (isr->sfc_indication >= _1BITS_MAX_VAL_) ||
       (isr->amcc_grant >= _1BITS_MAX_VAL_) ||
       (isr->dwba >= _4BITS_MAX_VAL_) ||
       (isr->plp_sfifo_not_empty >= _1BITS_MAX_VAL_) ||
       (isr->llrcd_done >= _1BITS_MAX_VAL_) ||
       (isr->plp_start_ovf >= _1BITS_MAX_VAL_) ||
       (isr->plp_sfifo_full >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_isr = RU_FIELD_SET(0, HSP_RX_INT, ISR, TM_FIFO_OVF, reg_isr, isr->tm_fifo_ovf);
    reg_isr = RU_FIELD_SET(0, HSP_RX_INT, ISR, BW_FIFO_OVF, reg_isr, isr->bw_fifo_ovf);
    reg_isr = RU_FIELD_SET(0, HSP_RX_INT, ISR, AES_FAIL, reg_isr, isr->aes_fail);
    reg_isr = RU_FIELD_SET(0, HSP_RX_INT, ISR, FWI_STATE_CHANGE, reg_isr, isr->fwi_state_change);
    reg_isr = RU_FIELD_SET(0, HSP_RX_INT, ISR, LOF_STATE_CHANGE, reg_isr, isr->lof_state_change);
    reg_isr = RU_FIELD_SET(0, HSP_RX_INT, ISR, LCDG_STATE_CHANGE, reg_isr, isr->lcdg_state_change);
    reg_isr = RU_FIELD_SET(0, HSP_RX_INT, ISR, ERROR_CRYPTO_OFLW, reg_isr, isr->error_crypto_oflw);
    reg_isr = RU_FIELD_SET(0, HSP_RX_INT, ISR, TOD_UPDATE, reg_isr, isr->tod_update);
    reg_isr = RU_FIELD_SET(0, HSP_RX_INT, ISR, BW_DIS_TX, reg_isr, isr->bw_dis_tx);
    reg_isr = RU_FIELD_SET(0, HSP_RX_INT, ISR, INV_KEY, reg_isr, isr->inv_key);
    reg_isr = RU_FIELD_SET(0, HSP_RX_INT, ISR, BWMAP_REC_DONE, reg_isr, isr->bwmap_rec_done);
    reg_isr = RU_FIELD_SET(0, HSP_RX_INT, ISR, PONID_INCONSIST, reg_isr, isr->ponid_inconsist);
    reg_isr = RU_FIELD_SET(0, HSP_RX_INT, ISR, INV_PORTID_CHANGE, reg_isr, isr->inv_portid_change);
    reg_isr = RU_FIELD_SET(0, HSP_RX_INT, ISR, FEC_FATAL_ERROR, reg_isr, isr->fec_fatal_error);
    reg_isr = RU_FIELD_SET(0, HSP_RX_INT, ISR, SFC_INDICATION, reg_isr, isr->sfc_indication);
    reg_isr = RU_FIELD_SET(0, HSP_RX_INT, ISR, AMCC_GRANT, reg_isr, isr->amcc_grant);
    reg_isr = RU_FIELD_SET(0, HSP_RX_INT, ISR, DWBA, reg_isr, isr->dwba);
    reg_isr = RU_FIELD_SET(0, HSP_RX_INT, ISR, PLP_SFIFO_NOT_EMPTY, reg_isr, isr->plp_sfifo_not_empty);
    reg_isr = RU_FIELD_SET(0, HSP_RX_INT, ISR, LLRCD_DONE, reg_isr, isr->llrcd_done);
    reg_isr = RU_FIELD_SET(0, HSP_RX_INT, ISR, PLP_START_OVF, reg_isr, isr->plp_start_ovf);
    reg_isr = RU_FIELD_SET(0, HSP_RX_INT, ISR, PLP_SFIFO_FULL, reg_isr, isr->plp_sfifo_full);

    RU_REG_WRITE(0, HSP_RX_INT, ISR, reg_isr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_int_isr_get(hsp_rx_int_isr *isr)
{
    uint32_t reg_isr;

#ifdef VALIDATE_PARMS
    if(!isr)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_INT, ISR, reg_isr);

    isr->tm_fifo_ovf = RU_FIELD_GET(0, HSP_RX_INT, ISR, TM_FIFO_OVF, reg_isr);
    isr->bw_fifo_ovf = RU_FIELD_GET(0, HSP_RX_INT, ISR, BW_FIFO_OVF, reg_isr);
    isr->aes_fail = RU_FIELD_GET(0, HSP_RX_INT, ISR, AES_FAIL, reg_isr);
    isr->fwi_state_change = RU_FIELD_GET(0, HSP_RX_INT, ISR, FWI_STATE_CHANGE, reg_isr);
    isr->lof_state_change = RU_FIELD_GET(0, HSP_RX_INT, ISR, LOF_STATE_CHANGE, reg_isr);
    isr->lcdg_state_change = RU_FIELD_GET(0, HSP_RX_INT, ISR, LCDG_STATE_CHANGE, reg_isr);
    isr->error_crypto_oflw = RU_FIELD_GET(0, HSP_RX_INT, ISR, ERROR_CRYPTO_OFLW, reg_isr);
    isr->tod_update = RU_FIELD_GET(0, HSP_RX_INT, ISR, TOD_UPDATE, reg_isr);
    isr->bw_dis_tx = RU_FIELD_GET(0, HSP_RX_INT, ISR, BW_DIS_TX, reg_isr);
    isr->inv_key = RU_FIELD_GET(0, HSP_RX_INT, ISR, INV_KEY, reg_isr);
    isr->bwmap_rec_done = RU_FIELD_GET(0, HSP_RX_INT, ISR, BWMAP_REC_DONE, reg_isr);
    isr->ponid_inconsist = RU_FIELD_GET(0, HSP_RX_INT, ISR, PONID_INCONSIST, reg_isr);
    isr->inv_portid_change = RU_FIELD_GET(0, HSP_RX_INT, ISR, INV_PORTID_CHANGE, reg_isr);
    isr->fec_fatal_error = RU_FIELD_GET(0, HSP_RX_INT, ISR, FEC_FATAL_ERROR, reg_isr);
    isr->sfc_indication = RU_FIELD_GET(0, HSP_RX_INT, ISR, SFC_INDICATION, reg_isr);
    isr->amcc_grant = RU_FIELD_GET(0, HSP_RX_INT, ISR, AMCC_GRANT, reg_isr);
    isr->dwba = RU_FIELD_GET(0, HSP_RX_INT, ISR, DWBA, reg_isr);
    isr->plp_sfifo_not_empty = RU_FIELD_GET(0, HSP_RX_INT, ISR, PLP_SFIFO_NOT_EMPTY, reg_isr);
    isr->llrcd_done = RU_FIELD_GET(0, HSP_RX_INT, ISR, LLRCD_DONE, reg_isr);
    isr->plp_start_ovf = RU_FIELD_GET(0, HSP_RX_INT, ISR, PLP_START_OVF, reg_isr);
    isr->plp_sfifo_full = RU_FIELD_GET(0, HSP_RX_INT, ISR, PLP_SFIFO_FULL, reg_isr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_int_ism_get(hsp_rx_int_ism *ism)
{
    uint32_t reg_ism;

#ifdef VALIDATE_PARMS
    if(!ism)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_INT, ISM, reg_ism);

    ism->tm_fifo_ovf = RU_FIELD_GET(0, HSP_RX_INT, ISM, TM_FIFO_OVF, reg_ism);
    ism->bw_fifo_ovf = RU_FIELD_GET(0, HSP_RX_INT, ISM, BW_FIFO_OVF, reg_ism);
    ism->aes_fail = RU_FIELD_GET(0, HSP_RX_INT, ISM, AES_FAIL, reg_ism);
    ism->fwi_state_change = RU_FIELD_GET(0, HSP_RX_INT, ISM, FWI_STATE_CHANGE, reg_ism);
    ism->lof_state_change = RU_FIELD_GET(0, HSP_RX_INT, ISM, LOF_STATE_CHANGE, reg_ism);
    ism->lcdg_state_change = RU_FIELD_GET(0, HSP_RX_INT, ISM, LCDG_STATE_CHANGE, reg_ism);
    ism->error_crypto_oflw = RU_FIELD_GET(0, HSP_RX_INT, ISM, ERROR_CRYPTO_OFLW, reg_ism);
    ism->tod_update = RU_FIELD_GET(0, HSP_RX_INT, ISM, TOD_UPDATE, reg_ism);
    ism->bw_dis_tx = RU_FIELD_GET(0, HSP_RX_INT, ISM, BW_DIS_TX, reg_ism);
    ism->inv_key = RU_FIELD_GET(0, HSP_RX_INT, ISM, INV_KEY, reg_ism);
    ism->bwmap_rec_done = RU_FIELD_GET(0, HSP_RX_INT, ISM, BWMAP_REC_DONE, reg_ism);
    ism->ponid_inconsist = RU_FIELD_GET(0, HSP_RX_INT, ISM, PONID_INCONSIST, reg_ism);
    ism->inv_portid_change = RU_FIELD_GET(0, HSP_RX_INT, ISM, INV_PORTID_CHANGE, reg_ism);
    ism->fec_fatal_error = RU_FIELD_GET(0, HSP_RX_INT, ISM, FEC_FATAL_ERROR, reg_ism);
    ism->sfc_indication = RU_FIELD_GET(0, HSP_RX_INT, ISM, SFC_INDICATION, reg_ism);
    ism->amcc_grant = RU_FIELD_GET(0, HSP_RX_INT, ISM, AMCC_GRANT, reg_ism);
    ism->dwba = RU_FIELD_GET(0, HSP_RX_INT, ISM, DWBA, reg_ism);
    ism->plp_sfifo_not_empty = RU_FIELD_GET(0, HSP_RX_INT, ISM, PLP_SFIFO_NOT_EMPTY, reg_ism);
    ism->llrcd_done = RU_FIELD_GET(0, HSP_RX_INT, ISM, LLRCD_DONE, reg_ism);
    ism->plp_start_ovf = RU_FIELD_GET(0, HSP_RX_INT, ISM, PLP_START_OVF, reg_ism);
    ism->plp_sfifo_full = RU_FIELD_GET(0, HSP_RX_INT, ISM, PLP_SFIFO_FULL, reg_ism);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_int_ier_set(const hsp_rx_int_ier *ier)
{
    uint32_t reg_ier=0;

#ifdef VALIDATE_PARMS
    if(!ier)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ier->tm_fifo_ovf_mask >= _1BITS_MAX_VAL_) ||
       (ier->bw_fifo_ovf_mask >= _1BITS_MAX_VAL_) ||
       (ier->aes_fail_mask >= _1BITS_MAX_VAL_) ||
       (ier->fwi_state_change_mask >= _1BITS_MAX_VAL_) ||
       (ier->lof_state_change_mask >= _1BITS_MAX_VAL_) ||
       (ier->lcdg_state_change_mask >= _1BITS_MAX_VAL_) ||
       (ier->error_crypto_oflw_mask >= _1BITS_MAX_VAL_) ||
       (ier->tod_update_mask >= _1BITS_MAX_VAL_) ||
       (ier->bw_dis_tx_mask >= _1BITS_MAX_VAL_) ||
       (ier->inv_key_mask >= _1BITS_MAX_VAL_) ||
       (ier->bwmap_rec_done_mask >= _1BITS_MAX_VAL_) ||
       (ier->ponid_inconsist_mask >= _1BITS_MAX_VAL_) ||
       (ier->inv_portid_change_mask >= _1BITS_MAX_VAL_) ||
       (ier->fec_fatal_error_mask >= _1BITS_MAX_VAL_) ||
       (ier->sfc_indication_mask >= _1BITS_MAX_VAL_) ||
       (ier->amcc_grant_mask >= _1BITS_MAX_VAL_) ||
       (ier->dwba_mask >= _4BITS_MAX_VAL_) ||
       (ier->plp_sfifo_not_empty >= _1BITS_MAX_VAL_) ||
       (ier->llrcd_done >= _1BITS_MAX_VAL_) ||
       (ier->plp_start_ovf >= _1BITS_MAX_VAL_) ||
       (ier->plp_sfifo_full >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ier = RU_FIELD_SET(0, HSP_RX_INT, IER, TM_FIFO_OVF_MASK, reg_ier, ier->tm_fifo_ovf_mask);
    reg_ier = RU_FIELD_SET(0, HSP_RX_INT, IER, BW_FIFO_OVF_MASK, reg_ier, ier->bw_fifo_ovf_mask);
    reg_ier = RU_FIELD_SET(0, HSP_RX_INT, IER, AES_FAIL_MASK, reg_ier, ier->aes_fail_mask);
    reg_ier = RU_FIELD_SET(0, HSP_RX_INT, IER, FWI_STATE_CHANGE_MASK, reg_ier, ier->fwi_state_change_mask);
    reg_ier = RU_FIELD_SET(0, HSP_RX_INT, IER, LOF_STATE_CHANGE_MASK, reg_ier, ier->lof_state_change_mask);
    reg_ier = RU_FIELD_SET(0, HSP_RX_INT, IER, LCDG_STATE_CHANGE_MASK, reg_ier, ier->lcdg_state_change_mask);
    reg_ier = RU_FIELD_SET(0, HSP_RX_INT, IER, ERROR_CRYPTO_OFLW_MASK, reg_ier, ier->error_crypto_oflw_mask);
    reg_ier = RU_FIELD_SET(0, HSP_RX_INT, IER, TOD_UPDATE_MASK, reg_ier, ier->tod_update_mask);
    reg_ier = RU_FIELD_SET(0, HSP_RX_INT, IER, BW_DIS_TX_MASK, reg_ier, ier->bw_dis_tx_mask);
    reg_ier = RU_FIELD_SET(0, HSP_RX_INT, IER, INV_KEY_MASK, reg_ier, ier->inv_key_mask);
    reg_ier = RU_FIELD_SET(0, HSP_RX_INT, IER, BWMAP_REC_DONE_MASK, reg_ier, ier->bwmap_rec_done_mask);
    reg_ier = RU_FIELD_SET(0, HSP_RX_INT, IER, PONID_INCONSIST_MASK, reg_ier, ier->ponid_inconsist_mask);
    reg_ier = RU_FIELD_SET(0, HSP_RX_INT, IER, INV_PORTID_CHANGE_MASK, reg_ier, ier->inv_portid_change_mask);
    reg_ier = RU_FIELD_SET(0, HSP_RX_INT, IER, FEC_FATAL_ERROR_MASK, reg_ier, ier->fec_fatal_error_mask);
    reg_ier = RU_FIELD_SET(0, HSP_RX_INT, IER, SFC_INDICATION_MASK, reg_ier, ier->sfc_indication_mask);
    reg_ier = RU_FIELD_SET(0, HSP_RX_INT, IER, AMCC_GRANT_MASK, reg_ier, ier->amcc_grant_mask);
    reg_ier = RU_FIELD_SET(0, HSP_RX_INT, IER, DWBA_MASK, reg_ier, ier->dwba_mask);
    reg_ier = RU_FIELD_SET(0, HSP_RX_INT, IER, PLP_SFIFO_NOT_EMPTY, reg_ier, ier->plp_sfifo_not_empty);
    reg_ier = RU_FIELD_SET(0, HSP_RX_INT, IER, LLRCD_DONE, reg_ier, ier->llrcd_done);
    reg_ier = RU_FIELD_SET(0, HSP_RX_INT, IER, PLP_START_OVF, reg_ier, ier->plp_start_ovf);
    reg_ier = RU_FIELD_SET(0, HSP_RX_INT, IER, PLP_SFIFO_FULL, reg_ier, ier->plp_sfifo_full);

    RU_REG_WRITE(0, HSP_RX_INT, IER, reg_ier);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_int_ier_get(hsp_rx_int_ier *ier)
{
    uint32_t reg_ier;

#ifdef VALIDATE_PARMS
    if(!ier)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_INT, IER, reg_ier);

    ier->tm_fifo_ovf_mask = RU_FIELD_GET(0, HSP_RX_INT, IER, TM_FIFO_OVF_MASK, reg_ier);
    ier->bw_fifo_ovf_mask = RU_FIELD_GET(0, HSP_RX_INT, IER, BW_FIFO_OVF_MASK, reg_ier);
    ier->aes_fail_mask = RU_FIELD_GET(0, HSP_RX_INT, IER, AES_FAIL_MASK, reg_ier);
    ier->fwi_state_change_mask = RU_FIELD_GET(0, HSP_RX_INT, IER, FWI_STATE_CHANGE_MASK, reg_ier);
    ier->lof_state_change_mask = RU_FIELD_GET(0, HSP_RX_INT, IER, LOF_STATE_CHANGE_MASK, reg_ier);
    ier->lcdg_state_change_mask = RU_FIELD_GET(0, HSP_RX_INT, IER, LCDG_STATE_CHANGE_MASK, reg_ier);
    ier->error_crypto_oflw_mask = RU_FIELD_GET(0, HSP_RX_INT, IER, ERROR_CRYPTO_OFLW_MASK, reg_ier);
    ier->tod_update_mask = RU_FIELD_GET(0, HSP_RX_INT, IER, TOD_UPDATE_MASK, reg_ier);
    ier->bw_dis_tx_mask = RU_FIELD_GET(0, HSP_RX_INT, IER, BW_DIS_TX_MASK, reg_ier);
    ier->inv_key_mask = RU_FIELD_GET(0, HSP_RX_INT, IER, INV_KEY_MASK, reg_ier);
    ier->bwmap_rec_done_mask = RU_FIELD_GET(0, HSP_RX_INT, IER, BWMAP_REC_DONE_MASK, reg_ier);
    ier->ponid_inconsist_mask = RU_FIELD_GET(0, HSP_RX_INT, IER, PONID_INCONSIST_MASK, reg_ier);
    ier->inv_portid_change_mask = RU_FIELD_GET(0, HSP_RX_INT, IER, INV_PORTID_CHANGE_MASK, reg_ier);
    ier->fec_fatal_error_mask = RU_FIELD_GET(0, HSP_RX_INT, IER, FEC_FATAL_ERROR_MASK, reg_ier);
    ier->sfc_indication_mask = RU_FIELD_GET(0, HSP_RX_INT, IER, SFC_INDICATION_MASK, reg_ier);
    ier->amcc_grant_mask = RU_FIELD_GET(0, HSP_RX_INT, IER, AMCC_GRANT_MASK, reg_ier);
    ier->dwba_mask = RU_FIELD_GET(0, HSP_RX_INT, IER, DWBA_MASK, reg_ier);
    ier->plp_sfifo_not_empty = RU_FIELD_GET(0, HSP_RX_INT, IER, PLP_SFIFO_NOT_EMPTY, reg_ier);
    ier->llrcd_done = RU_FIELD_GET(0, HSP_RX_INT, IER, LLRCD_DONE, reg_ier);
    ier->plp_start_ovf = RU_FIELD_GET(0, HSP_RX_INT, IER, PLP_START_OVF, reg_ier);
    ier->plp_sfifo_full = RU_FIELD_GET(0, HSP_RX_INT, IER, PLP_SFIFO_FULL, reg_ier);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_int_itr_set(const hsp_rx_int_itr *itr)
{
    uint32_t reg_itr=0;

#ifdef VALIDATE_PARMS
    if(!itr)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((itr->tm_fifo_ovf_test >= _1BITS_MAX_VAL_) ||
       (itr->bw_fifo_ovf_test >= _1BITS_MAX_VAL_) ||
       (itr->aes_fail_test >= _1BITS_MAX_VAL_) ||
       (itr->fwi_state_change_test >= _1BITS_MAX_VAL_) ||
       (itr->lof_state_change_test >= _1BITS_MAX_VAL_) ||
       (itr->lcdg_state_change_test >= _1BITS_MAX_VAL_) ||
       (itr->error_crypto_oflw_test >= _1BITS_MAX_VAL_) ||
       (itr->tod_update_test >= _1BITS_MAX_VAL_) ||
       (itr->bw_dis_tx_test >= _1BITS_MAX_VAL_) ||
       (itr->inv_key_test >= _1BITS_MAX_VAL_) ||
       (itr->bwmap_rec_done_test >= _1BITS_MAX_VAL_) ||
       (itr->ponid_inconsist_test >= _1BITS_MAX_VAL_) ||
       (itr->inv_portid_change_test >= _1BITS_MAX_VAL_) ||
       (itr->fec_fatal_error_test >= _1BITS_MAX_VAL_) ||
       (itr->sfc_indication_test >= _1BITS_MAX_VAL_) ||
       (itr->amcc_grant_test >= _1BITS_MAX_VAL_) ||
       (itr->dwba_test >= _4BITS_MAX_VAL_) ||
       (itr->plp_sfifo_not_empty >= _1BITS_MAX_VAL_) ||
       (itr->llrcd_done >= _1BITS_MAX_VAL_) ||
       (itr->plp_start_ovf >= _1BITS_MAX_VAL_) ||
       (itr->plp_sfifo_full >= _1BITS_MAX_VAL_))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_itr = RU_FIELD_SET(0, HSP_RX_INT, ITR, TM_FIFO_OVF_TEST, reg_itr, itr->tm_fifo_ovf_test);
    reg_itr = RU_FIELD_SET(0, HSP_RX_INT, ITR, BW_FIFO_OVF_TEST, reg_itr, itr->bw_fifo_ovf_test);
    reg_itr = RU_FIELD_SET(0, HSP_RX_INT, ITR, AES_FAIL_TEST, reg_itr, itr->aes_fail_test);
    reg_itr = RU_FIELD_SET(0, HSP_RX_INT, ITR, FWI_STATE_CHANGE_TEST, reg_itr, itr->fwi_state_change_test);
    reg_itr = RU_FIELD_SET(0, HSP_RX_INT, ITR, LOF_STATE_CHANGE_TEST, reg_itr, itr->lof_state_change_test);
    reg_itr = RU_FIELD_SET(0, HSP_RX_INT, ITR, LCDG_STATE_CHANGE_TEST, reg_itr, itr->lcdg_state_change_test);
    reg_itr = RU_FIELD_SET(0, HSP_RX_INT, ITR, ERROR_CRYPTO_OFLW_TEST, reg_itr, itr->error_crypto_oflw_test);
    reg_itr = RU_FIELD_SET(0, HSP_RX_INT, ITR, TOD_UPDATE_TEST, reg_itr, itr->tod_update_test);
    reg_itr = RU_FIELD_SET(0, HSP_RX_INT, ITR, BW_DIS_TX_TEST, reg_itr, itr->bw_dis_tx_test);
    reg_itr = RU_FIELD_SET(0, HSP_RX_INT, ITR, INV_KEY_TEST, reg_itr, itr->inv_key_test);
    reg_itr = RU_FIELD_SET(0, HSP_RX_INT, ITR, BWMAP_REC_DONE_TEST, reg_itr, itr->bwmap_rec_done_test);
    reg_itr = RU_FIELD_SET(0, HSP_RX_INT, ITR, PONID_INCONSIST_TEST, reg_itr, itr->ponid_inconsist_test);
    reg_itr = RU_FIELD_SET(0, HSP_RX_INT, ITR, INV_PORTID_CHANGE_TEST, reg_itr, itr->inv_portid_change_test);
    reg_itr = RU_FIELD_SET(0, HSP_RX_INT, ITR, FEC_FATAL_ERROR_TEST, reg_itr, itr->fec_fatal_error_test);
    reg_itr = RU_FIELD_SET(0, HSP_RX_INT, ITR, SFC_INDICATION_TEST, reg_itr, itr->sfc_indication_test);
    reg_itr = RU_FIELD_SET(0, HSP_RX_INT, ITR, AMCC_GRANT_TEST, reg_itr, itr->amcc_grant_test);
    reg_itr = RU_FIELD_SET(0, HSP_RX_INT, ITR, DWBA_TEST, reg_itr, itr->dwba_test);
    reg_itr = RU_FIELD_SET(0, HSP_RX_INT, ITR, PLP_SFIFO_NOT_EMPTY, reg_itr, itr->plp_sfifo_not_empty);
    reg_itr = RU_FIELD_SET(0, HSP_RX_INT, ITR, LLRCD_DONE, reg_itr, itr->llrcd_done);
    reg_itr = RU_FIELD_SET(0, HSP_RX_INT, ITR, PLP_START_OVF, reg_itr, itr->plp_start_ovf);
    reg_itr = RU_FIELD_SET(0, HSP_RX_INT, ITR, PLP_SFIFO_FULL, reg_itr, itr->plp_sfifo_full);

    RU_REG_WRITE(0, HSP_RX_INT, ITR, reg_itr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_rx_int_itr_get(hsp_rx_int_itr *itr)
{
    uint32_t reg_itr;

#ifdef VALIDATE_PARMS
    if(!itr)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_RX_INT, ITR, reg_itr);

    itr->tm_fifo_ovf_test = RU_FIELD_GET(0, HSP_RX_INT, ITR, TM_FIFO_OVF_TEST, reg_itr);
    itr->bw_fifo_ovf_test = RU_FIELD_GET(0, HSP_RX_INT, ITR, BW_FIFO_OVF_TEST, reg_itr);
    itr->aes_fail_test = RU_FIELD_GET(0, HSP_RX_INT, ITR, AES_FAIL_TEST, reg_itr);
    itr->fwi_state_change_test = RU_FIELD_GET(0, HSP_RX_INT, ITR, FWI_STATE_CHANGE_TEST, reg_itr);
    itr->lof_state_change_test = RU_FIELD_GET(0, HSP_RX_INT, ITR, LOF_STATE_CHANGE_TEST, reg_itr);
    itr->lcdg_state_change_test = RU_FIELD_GET(0, HSP_RX_INT, ITR, LCDG_STATE_CHANGE_TEST, reg_itr);
    itr->error_crypto_oflw_test = RU_FIELD_GET(0, HSP_RX_INT, ITR, ERROR_CRYPTO_OFLW_TEST, reg_itr);
    itr->tod_update_test = RU_FIELD_GET(0, HSP_RX_INT, ITR, TOD_UPDATE_TEST, reg_itr);
    itr->bw_dis_tx_test = RU_FIELD_GET(0, HSP_RX_INT, ITR, BW_DIS_TX_TEST, reg_itr);
    itr->inv_key_test = RU_FIELD_GET(0, HSP_RX_INT, ITR, INV_KEY_TEST, reg_itr);
    itr->bwmap_rec_done_test = RU_FIELD_GET(0, HSP_RX_INT, ITR, BWMAP_REC_DONE_TEST, reg_itr);
    itr->ponid_inconsist_test = RU_FIELD_GET(0, HSP_RX_INT, ITR, PONID_INCONSIST_TEST, reg_itr);
    itr->inv_portid_change_test = RU_FIELD_GET(0, HSP_RX_INT, ITR, INV_PORTID_CHANGE_TEST, reg_itr);
    itr->fec_fatal_error_test = RU_FIELD_GET(0, HSP_RX_INT, ITR, FEC_FATAL_ERROR_TEST, reg_itr);
    itr->sfc_indication_test = RU_FIELD_GET(0, HSP_RX_INT, ITR, SFC_INDICATION_TEST, reg_itr);
    itr->amcc_grant_test = RU_FIELD_GET(0, HSP_RX_INT, ITR, AMCC_GRANT_TEST, reg_itr);
    itr->dwba_test = RU_FIELD_GET(0, HSP_RX_INT, ITR, DWBA_TEST, reg_itr);
    itr->plp_sfifo_not_empty = RU_FIELD_GET(0, HSP_RX_INT, ITR, PLP_SFIFO_NOT_EMPTY, reg_itr);
    itr->llrcd_done = RU_FIELD_GET(0, HSP_RX_INT, ITR, LLRCD_DONE, reg_itr);
    itr->plp_start_ovf = RU_FIELD_GET(0, HSP_RX_INT, ITR, PLP_START_OVF, reg_itr);
    itr->plp_sfifo_full = RU_FIELD_GET(0, HSP_RX_INT, ITR, PLP_SFIFO_FULL, reg_itr);

    return BDMF_ERR_OK;
}

#ifdef USE_BDMF_SHELL
typedef enum
{
    bdmf_address_isr,
    bdmf_address_ism,
    bdmf_address_ier,
    bdmf_address_itr,
}
bdmf_address;

static int bcm_hsp_rx_int_cli_set(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err = BDMF_ERR_OK;

    switch(parm[0].value.unumber)
    {
    case cli_hsp_rx_int_isr:
    {
        hsp_rx_int_isr isr = { .tm_fifo_ovf=parm[1].value.unumber, .bw_fifo_ovf=parm[2].value.unumber, .aes_fail=parm[3].value.unumber, .fwi_state_change=parm[4].value.unumber, .lof_state_change=parm[5].value.unumber, .lcdg_state_change=parm[6].value.unumber, .error_crypto_oflw=parm[7].value.unumber, .tod_update=parm[8].value.unumber, .bw_dis_tx=parm[9].value.unumber, .inv_key=parm[10].value.unumber, .bwmap_rec_done=parm[11].value.unumber, .ponid_inconsist=parm[12].value.unumber, .inv_portid_change=parm[13].value.unumber, .fec_fatal_error=parm[14].value.unumber, .sfc_indication=parm[15].value.unumber, .amcc_grant=parm[16].value.unumber, .dwba=parm[17].value.unumber, .plp_sfifo_not_empty=parm[18].value.unumber, .llrcd_done=parm[19].value.unumber, .plp_start_ovf=parm[20].value.unumber, .plp_sfifo_full=parm[21].value.unumber};
        err = ag_drv_hsp_rx_int_isr_set(&isr);
        break;
    }
    case cli_hsp_rx_int_ier:
    {
        hsp_rx_int_ier ier = { .tm_fifo_ovf_mask=parm[1].value.unumber, .bw_fifo_ovf_mask=parm[2].value.unumber, .aes_fail_mask=parm[3].value.unumber, .fwi_state_change_mask=parm[4].value.unumber, .lof_state_change_mask=parm[5].value.unumber, .lcdg_state_change_mask=parm[6].value.unumber, .error_crypto_oflw_mask=parm[7].value.unumber, .tod_update_mask=parm[8].value.unumber, .bw_dis_tx_mask=parm[9].value.unumber, .inv_key_mask=parm[10].value.unumber, .bwmap_rec_done_mask=parm[11].value.unumber, .ponid_inconsist_mask=parm[12].value.unumber, .inv_portid_change_mask=parm[13].value.unumber, .fec_fatal_error_mask=parm[14].value.unumber, .sfc_indication_mask=parm[15].value.unumber, .amcc_grant_mask=parm[16].value.unumber, .dwba_mask=parm[17].value.unumber, .plp_sfifo_not_empty=parm[18].value.unumber, .llrcd_done=parm[19].value.unumber, .plp_start_ovf=parm[20].value.unumber, .plp_sfifo_full=parm[21].value.unumber};
        err = ag_drv_hsp_rx_int_ier_set(&ier);
        break;
    }
    case cli_hsp_rx_int_itr:
    {
        hsp_rx_int_itr itr = { .tm_fifo_ovf_test=parm[1].value.unumber, .bw_fifo_ovf_test=parm[2].value.unumber, .aes_fail_test=parm[3].value.unumber, .fwi_state_change_test=parm[4].value.unumber, .lof_state_change_test=parm[5].value.unumber, .lcdg_state_change_test=parm[6].value.unumber, .error_crypto_oflw_test=parm[7].value.unumber, .tod_update_test=parm[8].value.unumber, .bw_dis_tx_test=parm[9].value.unumber, .inv_key_test=parm[10].value.unumber, .bwmap_rec_done_test=parm[11].value.unumber, .ponid_inconsist_test=parm[12].value.unumber, .inv_portid_change_test=parm[13].value.unumber, .fec_fatal_error_test=parm[14].value.unumber, .sfc_indication_test=parm[15].value.unumber, .amcc_grant_test=parm[16].value.unumber, .dwba_test=parm[17].value.unumber, .plp_sfifo_not_empty=parm[18].value.unumber, .llrcd_done=parm[19].value.unumber, .plp_start_ovf=parm[20].value.unumber, .plp_sfifo_full=parm[21].value.unumber};
        err = ag_drv_hsp_rx_int_itr_set(&itr);
        break;
    }
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

int bcm_hsp_rx_int_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err = BDMF_ERR_OK;

    switch(parm[0].value.unumber)
    {
    case cli_hsp_rx_int_isr:
    {
        hsp_rx_int_isr isr;
        err = ag_drv_hsp_rx_int_isr_get(&isr);
        bdmf_session_print(session, "tm_fifo_ovf = %u (0x%x)\n", isr.tm_fifo_ovf, isr.tm_fifo_ovf);
        bdmf_session_print(session, "bw_fifo_ovf = %u (0x%x)\n", isr.bw_fifo_ovf, isr.bw_fifo_ovf);
        bdmf_session_print(session, "aes_fail = %u (0x%x)\n", isr.aes_fail, isr.aes_fail);
        bdmf_session_print(session, "fwi_state_change = %u (0x%x)\n", isr.fwi_state_change, isr.fwi_state_change);
        bdmf_session_print(session, "lof_state_change = %u (0x%x)\n", isr.lof_state_change, isr.lof_state_change);
        bdmf_session_print(session, "lcdg_state_change = %u (0x%x)\n", isr.lcdg_state_change, isr.lcdg_state_change);
        bdmf_session_print(session, "error_crypto_oflw = %u (0x%x)\n", isr.error_crypto_oflw, isr.error_crypto_oflw);
        bdmf_session_print(session, "tod_update = %u (0x%x)\n", isr.tod_update, isr.tod_update);
        bdmf_session_print(session, "bw_dis_tx = %u (0x%x)\n", isr.bw_dis_tx, isr.bw_dis_tx);
        bdmf_session_print(session, "inv_key = %u (0x%x)\n", isr.inv_key, isr.inv_key);
        bdmf_session_print(session, "bwmap_rec_done = %u (0x%x)\n", isr.bwmap_rec_done, isr.bwmap_rec_done);
        bdmf_session_print(session, "ponid_inconsist = %u (0x%x)\n", isr.ponid_inconsist, isr.ponid_inconsist);
        bdmf_session_print(session, "inv_portid_change = %u (0x%x)\n", isr.inv_portid_change, isr.inv_portid_change);
        bdmf_session_print(session, "fec_fatal_error = %u (0x%x)\n", isr.fec_fatal_error, isr.fec_fatal_error);
        bdmf_session_print(session, "sfc_indication = %u (0x%x)\n", isr.sfc_indication, isr.sfc_indication);
        bdmf_session_print(session, "amcc_grant = %u (0x%x)\n", isr.amcc_grant, isr.amcc_grant);
        bdmf_session_print(session, "dwba = %u (0x%x)\n", isr.dwba, isr.dwba);
        bdmf_session_print(session, "plp_sfifo_not_empty = %u (0x%x)\n", isr.plp_sfifo_not_empty, isr.plp_sfifo_not_empty);
        bdmf_session_print(session, "llrcd_done = %u (0x%x)\n", isr.llrcd_done, isr.llrcd_done);
        bdmf_session_print(session, "plp_start_ovf = %u (0x%x)\n", isr.plp_start_ovf, isr.plp_start_ovf);
        bdmf_session_print(session, "plp_sfifo_full = %u (0x%x)\n", isr.plp_sfifo_full, isr.plp_sfifo_full);
        break;
    }
    case cli_hsp_rx_int_ism:
    {
        hsp_rx_int_ism ism;
        err = ag_drv_hsp_rx_int_ism_get(&ism);
        bdmf_session_print(session, "tm_fifo_ovf = %u (0x%x)\n", ism.tm_fifo_ovf, ism.tm_fifo_ovf);
        bdmf_session_print(session, "bw_fifo_ovf = %u (0x%x)\n", ism.bw_fifo_ovf, ism.bw_fifo_ovf);
        bdmf_session_print(session, "aes_fail = %u (0x%x)\n", ism.aes_fail, ism.aes_fail);
        bdmf_session_print(session, "fwi_state_change = %u (0x%x)\n", ism.fwi_state_change, ism.fwi_state_change);
        bdmf_session_print(session, "lof_state_change = %u (0x%x)\n", ism.lof_state_change, ism.lof_state_change);
        bdmf_session_print(session, "lcdg_state_change = %u (0x%x)\n", ism.lcdg_state_change, ism.lcdg_state_change);
        bdmf_session_print(session, "error_crypto_oflw = %u (0x%x)\n", ism.error_crypto_oflw, ism.error_crypto_oflw);
        bdmf_session_print(session, "tod_update = %u (0x%x)\n", ism.tod_update, ism.tod_update);
        bdmf_session_print(session, "bw_dis_tx = %u (0x%x)\n", ism.bw_dis_tx, ism.bw_dis_tx);
        bdmf_session_print(session, "inv_key = %u (0x%x)\n", ism.inv_key, ism.inv_key);
        bdmf_session_print(session, "bwmap_rec_done = %u (0x%x)\n", ism.bwmap_rec_done, ism.bwmap_rec_done);
        bdmf_session_print(session, "ponid_inconsist = %u (0x%x)\n", ism.ponid_inconsist, ism.ponid_inconsist);
        bdmf_session_print(session, "inv_portid_change = %u (0x%x)\n", ism.inv_portid_change, ism.inv_portid_change);
        bdmf_session_print(session, "fec_fatal_error = %u (0x%x)\n", ism.fec_fatal_error, ism.fec_fatal_error);
        bdmf_session_print(session, "sfc_indication = %u (0x%x)\n", ism.sfc_indication, ism.sfc_indication);
        bdmf_session_print(session, "amcc_grant = %u (0x%x)\n", ism.amcc_grant, ism.amcc_grant);
        bdmf_session_print(session, "dwba = %u (0x%x)\n", ism.dwba, ism.dwba);
        bdmf_session_print(session, "plp_sfifo_not_empty = %u (0x%x)\n", ism.plp_sfifo_not_empty, ism.plp_sfifo_not_empty);
        bdmf_session_print(session, "llrcd_done = %u (0x%x)\n", ism.llrcd_done, ism.llrcd_done);
        bdmf_session_print(session, "plp_start_ovf = %u (0x%x)\n", ism.plp_start_ovf, ism.plp_start_ovf);
        bdmf_session_print(session, "plp_sfifo_full = %u (0x%x)\n", ism.plp_sfifo_full, ism.plp_sfifo_full);
        break;
    }
    case cli_hsp_rx_int_ier:
    {
        hsp_rx_int_ier ier;
        err = ag_drv_hsp_rx_int_ier_get(&ier);
        bdmf_session_print(session, "tm_fifo_ovf_mask = %u (0x%x)\n", ier.tm_fifo_ovf_mask, ier.tm_fifo_ovf_mask);
        bdmf_session_print(session, "bw_fifo_ovf_mask = %u (0x%x)\n", ier.bw_fifo_ovf_mask, ier.bw_fifo_ovf_mask);
        bdmf_session_print(session, "aes_fail_mask = %u (0x%x)\n", ier.aes_fail_mask, ier.aes_fail_mask);
        bdmf_session_print(session, "fwi_state_change_mask = %u (0x%x)\n", ier.fwi_state_change_mask, ier.fwi_state_change_mask);
        bdmf_session_print(session, "lof_state_change_mask = %u (0x%x)\n", ier.lof_state_change_mask, ier.lof_state_change_mask);
        bdmf_session_print(session, "lcdg_state_change_mask = %u (0x%x)\n", ier.lcdg_state_change_mask, ier.lcdg_state_change_mask);
        bdmf_session_print(session, "error_crypto_oflw_mask = %u (0x%x)\n", ier.error_crypto_oflw_mask, ier.error_crypto_oflw_mask);
        bdmf_session_print(session, "tod_update_mask = %u (0x%x)\n", ier.tod_update_mask, ier.tod_update_mask);
        bdmf_session_print(session, "bw_dis_tx_mask = %u (0x%x)\n", ier.bw_dis_tx_mask, ier.bw_dis_tx_mask);
        bdmf_session_print(session, "inv_key_mask = %u (0x%x)\n", ier.inv_key_mask, ier.inv_key_mask);
        bdmf_session_print(session, "bwmap_rec_done_mask = %u (0x%x)\n", ier.bwmap_rec_done_mask, ier.bwmap_rec_done_mask);
        bdmf_session_print(session, "ponid_inconsist_mask = %u (0x%x)\n", ier.ponid_inconsist_mask, ier.ponid_inconsist_mask);
        bdmf_session_print(session, "inv_portid_change_mask = %u (0x%x)\n", ier.inv_portid_change_mask, ier.inv_portid_change_mask);
        bdmf_session_print(session, "fec_fatal_error_mask = %u (0x%x)\n", ier.fec_fatal_error_mask, ier.fec_fatal_error_mask);
        bdmf_session_print(session, "sfc_indication_mask = %u (0x%x)\n", ier.sfc_indication_mask, ier.sfc_indication_mask);
        bdmf_session_print(session, "amcc_grant_mask = %u (0x%x)\n", ier.amcc_grant_mask, ier.amcc_grant_mask);
        bdmf_session_print(session, "dwba_mask = %u (0x%x)\n", ier.dwba_mask, ier.dwba_mask);
        bdmf_session_print(session, "plp_sfifo_not_empty = %u (0x%x)\n", ier.plp_sfifo_not_empty, ier.plp_sfifo_not_empty);
        bdmf_session_print(session, "llrcd_done = %u (0x%x)\n", ier.llrcd_done, ier.llrcd_done);
        bdmf_session_print(session, "plp_start_ovf = %u (0x%x)\n", ier.plp_start_ovf, ier.plp_start_ovf);
        bdmf_session_print(session, "plp_sfifo_full = %u (0x%x)\n", ier.plp_sfifo_full, ier.plp_sfifo_full);
        break;
    }
    case cli_hsp_rx_int_itr:
    {
        hsp_rx_int_itr itr;
        err = ag_drv_hsp_rx_int_itr_get(&itr);
        bdmf_session_print(session, "tm_fifo_ovf_test = %u (0x%x)\n", itr.tm_fifo_ovf_test, itr.tm_fifo_ovf_test);
        bdmf_session_print(session, "bw_fifo_ovf_test = %u (0x%x)\n", itr.bw_fifo_ovf_test, itr.bw_fifo_ovf_test);
        bdmf_session_print(session, "aes_fail_test = %u (0x%x)\n", itr.aes_fail_test, itr.aes_fail_test);
        bdmf_session_print(session, "fwi_state_change_test = %u (0x%x)\n", itr.fwi_state_change_test, itr.fwi_state_change_test);
        bdmf_session_print(session, "lof_state_change_test = %u (0x%x)\n", itr.lof_state_change_test, itr.lof_state_change_test);
        bdmf_session_print(session, "lcdg_state_change_test = %u (0x%x)\n", itr.lcdg_state_change_test, itr.lcdg_state_change_test);
        bdmf_session_print(session, "error_crypto_oflw_test = %u (0x%x)\n", itr.error_crypto_oflw_test, itr.error_crypto_oflw_test);
        bdmf_session_print(session, "tod_update_test = %u (0x%x)\n", itr.tod_update_test, itr.tod_update_test);
        bdmf_session_print(session, "bw_dis_tx_test = %u (0x%x)\n", itr.bw_dis_tx_test, itr.bw_dis_tx_test);
        bdmf_session_print(session, "inv_key_test = %u (0x%x)\n", itr.inv_key_test, itr.inv_key_test);
        bdmf_session_print(session, "bwmap_rec_done_test = %u (0x%x)\n", itr.bwmap_rec_done_test, itr.bwmap_rec_done_test);
        bdmf_session_print(session, "ponid_inconsist_test = %u (0x%x)\n", itr.ponid_inconsist_test, itr.ponid_inconsist_test);
        bdmf_session_print(session, "inv_portid_change_test = %u (0x%x)\n", itr.inv_portid_change_test, itr.inv_portid_change_test);
        bdmf_session_print(session, "fec_fatal_error_test = %u (0x%x)\n", itr.fec_fatal_error_test, itr.fec_fatal_error_test);
        bdmf_session_print(session, "sfc_indication_test = %u (0x%x)\n", itr.sfc_indication_test, itr.sfc_indication_test);
        bdmf_session_print(session, "amcc_grant_test = %u (0x%x)\n", itr.amcc_grant_test, itr.amcc_grant_test);
        bdmf_session_print(session, "dwba_test = %u (0x%x)\n", itr.dwba_test, itr.dwba_test);
        bdmf_session_print(session, "plp_sfifo_not_empty = %u (0x%x)\n", itr.plp_sfifo_not_empty, itr.plp_sfifo_not_empty);
        bdmf_session_print(session, "llrcd_done = %u (0x%x)\n", itr.llrcd_done, itr.llrcd_done);
        bdmf_session_print(session, "plp_start_ovf = %u (0x%x)\n", itr.plp_start_ovf, itr.plp_start_ovf);
        bdmf_session_print(session, "plp_sfifo_full = %u (0x%x)\n", itr.plp_sfifo_full, itr.plp_sfifo_full);
        break;
    }
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

static int bcm_hsp_rx_int_cli_test(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_test_method m = parm[0].value.unumber;
    bdmf_error_t err = BDMF_ERR_OK;

    {
        hsp_rx_int_isr isr = {.tm_fifo_ovf=gtmv(m, 1), .bw_fifo_ovf=gtmv(m, 1), .aes_fail=gtmv(m, 1), .fwi_state_change=gtmv(m, 1), .lof_state_change=gtmv(m, 1), .lcdg_state_change=gtmv(m, 1), .error_crypto_oflw=gtmv(m, 1), .tod_update=gtmv(m, 1), .bw_dis_tx=gtmv(m, 1), .inv_key=gtmv(m, 1), .bwmap_rec_done=gtmv(m, 1), .ponid_inconsist=gtmv(m, 1), .inv_portid_change=gtmv(m, 1), .fec_fatal_error=gtmv(m, 1), .sfc_indication=gtmv(m, 1), .amcc_grant=gtmv(m, 1), .dwba=gtmv(m, 4), .plp_sfifo_not_empty=gtmv(m, 1), .llrcd_done=gtmv(m, 1), .plp_start_ovf=gtmv(m, 1), .plp_sfifo_full=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_int_isr_set( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", isr.tm_fifo_ovf, isr.bw_fifo_ovf, isr.aes_fail, isr.fwi_state_change, isr.lof_state_change, isr.lcdg_state_change, isr.error_crypto_oflw, isr.tod_update, isr.bw_dis_tx, isr.inv_key, isr.bwmap_rec_done, isr.ponid_inconsist, isr.inv_portid_change, isr.fec_fatal_error, isr.sfc_indication, isr.amcc_grant, isr.dwba, isr.plp_sfifo_not_empty, isr.llrcd_done, isr.plp_start_ovf, isr.plp_sfifo_full);
        if(!err) ag_drv_hsp_rx_int_isr_set(&isr);
        if(!err) ag_drv_hsp_rx_int_isr_get( &isr);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_int_isr_get( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", isr.tm_fifo_ovf, isr.bw_fifo_ovf, isr.aes_fail, isr.fwi_state_change, isr.lof_state_change, isr.lcdg_state_change, isr.error_crypto_oflw, isr.tod_update, isr.bw_dis_tx, isr.inv_key, isr.bwmap_rec_done, isr.ponid_inconsist, isr.inv_portid_change, isr.fec_fatal_error, isr.sfc_indication, isr.amcc_grant, isr.dwba, isr.plp_sfifo_not_empty, isr.llrcd_done, isr.plp_start_ovf, isr.plp_sfifo_full);
        if(err || isr.tm_fifo_ovf!=gtmv(m, 1) || isr.bw_fifo_ovf!=gtmv(m, 1) || isr.aes_fail!=gtmv(m, 1) || isr.fwi_state_change!=gtmv(m, 1) || isr.lof_state_change!=gtmv(m, 1) || isr.lcdg_state_change!=gtmv(m, 1) || isr.error_crypto_oflw!=gtmv(m, 1) || isr.tod_update!=gtmv(m, 1) || isr.bw_dis_tx!=gtmv(m, 1) || isr.inv_key!=gtmv(m, 1) || isr.bwmap_rec_done!=gtmv(m, 1) || isr.ponid_inconsist!=gtmv(m, 1) || isr.inv_portid_change!=gtmv(m, 1) || isr.fec_fatal_error!=gtmv(m, 1) || isr.sfc_indication!=gtmv(m, 1) || isr.amcc_grant!=gtmv(m, 1) || isr.dwba!=gtmv(m, 4) || isr.plp_sfifo_not_empty!=gtmv(m, 1) || isr.llrcd_done!=gtmv(m, 1) || isr.plp_start_ovf!=gtmv(m, 1) || isr.plp_sfifo_full!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        hsp_rx_int_ism ism = {.tm_fifo_ovf=gtmv(m, 1), .bw_fifo_ovf=gtmv(m, 1), .aes_fail=gtmv(m, 1), .fwi_state_change=gtmv(m, 1), .lof_state_change=gtmv(m, 1), .lcdg_state_change=gtmv(m, 1), .error_crypto_oflw=gtmv(m, 1), .tod_update=gtmv(m, 1), .bw_dis_tx=gtmv(m, 1), .inv_key=gtmv(m, 1), .bwmap_rec_done=gtmv(m, 1), .ponid_inconsist=gtmv(m, 1), .inv_portid_change=gtmv(m, 1), .fec_fatal_error=gtmv(m, 1), .sfc_indication=gtmv(m, 1), .amcc_grant=gtmv(m, 1), .dwba=gtmv(m, 4), .plp_sfifo_not_empty=gtmv(m, 1), .llrcd_done=gtmv(m, 1), .plp_start_ovf=gtmv(m, 1), .plp_sfifo_full=gtmv(m, 1)};
        if(!err) ag_drv_hsp_rx_int_ism_get( &ism);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_int_ism_get( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", ism.tm_fifo_ovf, ism.bw_fifo_ovf, ism.aes_fail, ism.fwi_state_change, ism.lof_state_change, ism.lcdg_state_change, ism.error_crypto_oflw, ism.tod_update, ism.bw_dis_tx, ism.inv_key, ism.bwmap_rec_done, ism.ponid_inconsist, ism.inv_portid_change, ism.fec_fatal_error, ism.sfc_indication, ism.amcc_grant, ism.dwba, ism.plp_sfifo_not_empty, ism.llrcd_done, ism.plp_start_ovf, ism.plp_sfifo_full);
    }
    {
        hsp_rx_int_ier ier = {.tm_fifo_ovf_mask=gtmv(m, 1), .bw_fifo_ovf_mask=gtmv(m, 1), .aes_fail_mask=gtmv(m, 1), .fwi_state_change_mask=gtmv(m, 1), .lof_state_change_mask=gtmv(m, 1), .lcdg_state_change_mask=gtmv(m, 1), .error_crypto_oflw_mask=gtmv(m, 1), .tod_update_mask=gtmv(m, 1), .bw_dis_tx_mask=gtmv(m, 1), .inv_key_mask=gtmv(m, 1), .bwmap_rec_done_mask=gtmv(m, 1), .ponid_inconsist_mask=gtmv(m, 1), .inv_portid_change_mask=gtmv(m, 1), .fec_fatal_error_mask=gtmv(m, 1), .sfc_indication_mask=gtmv(m, 1), .amcc_grant_mask=gtmv(m, 1), .dwba_mask=gtmv(m, 4), .plp_sfifo_not_empty=gtmv(m, 1), .llrcd_done=gtmv(m, 1), .plp_start_ovf=gtmv(m, 1), .plp_sfifo_full=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_int_ier_set( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", ier.tm_fifo_ovf_mask, ier.bw_fifo_ovf_mask, ier.aes_fail_mask, ier.fwi_state_change_mask, ier.lof_state_change_mask, ier.lcdg_state_change_mask, ier.error_crypto_oflw_mask, ier.tod_update_mask, ier.bw_dis_tx_mask, ier.inv_key_mask, ier.bwmap_rec_done_mask, ier.ponid_inconsist_mask, ier.inv_portid_change_mask, ier.fec_fatal_error_mask, ier.sfc_indication_mask, ier.amcc_grant_mask, ier.dwba_mask, ier.plp_sfifo_not_empty, ier.llrcd_done, ier.plp_start_ovf, ier.plp_sfifo_full);
        if(!err) ag_drv_hsp_rx_int_ier_set(&ier);
        if(!err) ag_drv_hsp_rx_int_ier_get( &ier);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_int_ier_get( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", ier.tm_fifo_ovf_mask, ier.bw_fifo_ovf_mask, ier.aes_fail_mask, ier.fwi_state_change_mask, ier.lof_state_change_mask, ier.lcdg_state_change_mask, ier.error_crypto_oflw_mask, ier.tod_update_mask, ier.bw_dis_tx_mask, ier.inv_key_mask, ier.bwmap_rec_done_mask, ier.ponid_inconsist_mask, ier.inv_portid_change_mask, ier.fec_fatal_error_mask, ier.sfc_indication_mask, ier.amcc_grant_mask, ier.dwba_mask, ier.plp_sfifo_not_empty, ier.llrcd_done, ier.plp_start_ovf, ier.plp_sfifo_full);
        if(err || ier.tm_fifo_ovf_mask!=gtmv(m, 1) || ier.bw_fifo_ovf_mask!=gtmv(m, 1) || ier.aes_fail_mask!=gtmv(m, 1) || ier.fwi_state_change_mask!=gtmv(m, 1) || ier.lof_state_change_mask!=gtmv(m, 1) || ier.lcdg_state_change_mask!=gtmv(m, 1) || ier.error_crypto_oflw_mask!=gtmv(m, 1) || ier.tod_update_mask!=gtmv(m, 1) || ier.bw_dis_tx_mask!=gtmv(m, 1) || ier.inv_key_mask!=gtmv(m, 1) || ier.bwmap_rec_done_mask!=gtmv(m, 1) || ier.ponid_inconsist_mask!=gtmv(m, 1) || ier.inv_portid_change_mask!=gtmv(m, 1) || ier.fec_fatal_error_mask!=gtmv(m, 1) || ier.sfc_indication_mask!=gtmv(m, 1) || ier.amcc_grant_mask!=gtmv(m, 1) || ier.dwba_mask!=gtmv(m, 4) || ier.plp_sfifo_not_empty!=gtmv(m, 1) || ier.llrcd_done!=gtmv(m, 1) || ier.plp_start_ovf!=gtmv(m, 1) || ier.plp_sfifo_full!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        hsp_rx_int_itr itr = {.tm_fifo_ovf_test=gtmv(m, 1), .bw_fifo_ovf_test=gtmv(m, 1), .aes_fail_test=gtmv(m, 1), .fwi_state_change_test=gtmv(m, 1), .lof_state_change_test=gtmv(m, 1), .lcdg_state_change_test=gtmv(m, 1), .error_crypto_oflw_test=gtmv(m, 1), .tod_update_test=gtmv(m, 1), .bw_dis_tx_test=gtmv(m, 1), .inv_key_test=gtmv(m, 1), .bwmap_rec_done_test=gtmv(m, 1), .ponid_inconsist_test=gtmv(m, 1), .inv_portid_change_test=gtmv(m, 1), .fec_fatal_error_test=gtmv(m, 1), .sfc_indication_test=gtmv(m, 1), .amcc_grant_test=gtmv(m, 1), .dwba_test=gtmv(m, 4), .plp_sfifo_not_empty=gtmv(m, 1), .llrcd_done=gtmv(m, 1), .plp_start_ovf=gtmv(m, 1), .plp_sfifo_full=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_int_itr_set( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", itr.tm_fifo_ovf_test, itr.bw_fifo_ovf_test, itr.aes_fail_test, itr.fwi_state_change_test, itr.lof_state_change_test, itr.lcdg_state_change_test, itr.error_crypto_oflw_test, itr.tod_update_test, itr.bw_dis_tx_test, itr.inv_key_test, itr.bwmap_rec_done_test, itr.ponid_inconsist_test, itr.inv_portid_change_test, itr.fec_fatal_error_test, itr.sfc_indication_test, itr.amcc_grant_test, itr.dwba_test, itr.plp_sfifo_not_empty, itr.llrcd_done, itr.plp_start_ovf, itr.plp_sfifo_full);
        if(!err) ag_drv_hsp_rx_int_itr_set(&itr);
        if(!err) ag_drv_hsp_rx_int_itr_get( &itr);
        if(!err) bdmf_session_print(session, "ag_drv_hsp_rx_int_itr_get( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", itr.tm_fifo_ovf_test, itr.bw_fifo_ovf_test, itr.aes_fail_test, itr.fwi_state_change_test, itr.lof_state_change_test, itr.lcdg_state_change_test, itr.error_crypto_oflw_test, itr.tod_update_test, itr.bw_dis_tx_test, itr.inv_key_test, itr.bwmap_rec_done_test, itr.ponid_inconsist_test, itr.inv_portid_change_test, itr.fec_fatal_error_test, itr.sfc_indication_test, itr.amcc_grant_test, itr.dwba_test, itr.plp_sfifo_not_empty, itr.llrcd_done, itr.plp_start_ovf, itr.plp_sfifo_full);
        if(err || itr.tm_fifo_ovf_test!=gtmv(m, 1) || itr.bw_fifo_ovf_test!=gtmv(m, 1) || itr.aes_fail_test!=gtmv(m, 1) || itr.fwi_state_change_test!=gtmv(m, 1) || itr.lof_state_change_test!=gtmv(m, 1) || itr.lcdg_state_change_test!=gtmv(m, 1) || itr.error_crypto_oflw_test!=gtmv(m, 1) || itr.tod_update_test!=gtmv(m, 1) || itr.bw_dis_tx_test!=gtmv(m, 1) || itr.inv_key_test!=gtmv(m, 1) || itr.bwmap_rec_done_test!=gtmv(m, 1) || itr.ponid_inconsist_test!=gtmv(m, 1) || itr.inv_portid_change_test!=gtmv(m, 1) || itr.fec_fatal_error_test!=gtmv(m, 1) || itr.sfc_indication_test!=gtmv(m, 1) || itr.amcc_grant_test!=gtmv(m, 1) || itr.dwba_test!=gtmv(m, 4) || itr.plp_sfifo_not_empty!=gtmv(m, 1) || itr.llrcd_done!=gtmv(m, 1) || itr.plp_start_ovf!=gtmv(m, 1) || itr.plp_sfifo_full!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    return err;
}

static int bcm_hsp_rx_int_cli_address(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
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
    case bdmf_address_isr : reg = &RU_REG(HSP_RX_INT, ISR); blk = &RU_BLK(HSP_RX_INT); break;
    case bdmf_address_ism : reg = &RU_REG(HSP_RX_INT, ISM); blk = &RU_BLK(HSP_RX_INT); break;
    case bdmf_address_ier : reg = &RU_REG(HSP_RX_INT, IER); blk = &RU_BLK(HSP_RX_INT); break;
    case bdmf_address_itr : reg = &RU_REG(HSP_RX_INT, ITR); blk = &RU_BLK(HSP_RX_INT); break;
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

bdmfmon_handle_t ag_drv_hsp_rx_int_cli_init(bdmfmon_handle_t driver_dir)
{
    bdmfmon_handle_t dir;

    if ((dir = bdmfmon_dir_find(driver_dir, "hsp_rx_int"))!=NULL)
        return dir;
    dir = bdmfmon_dir_add(driver_dir, "hsp_rx_int", "hsp_rx_int", NULL);

    {
        static bdmfmon_cmd_parm_t set_isr[]={
            BDMFMON_MAKE_PARM("tm_fifo_ovf", "tm_fifo_ovf", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("bw_fifo_ovf", "bw_fifo_ovf", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("aes_fail", "aes_fail", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("fwi_state_change", "fwi_state_change", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("lof_state_change", "lof_state_change", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("lcdg_state_change", "lcdg_state_change", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("error_crypto_oflw", "error_crypto_oflw", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("tod_update", "tod_update", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("bw_dis_tx", "bw_dis_tx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("inv_key", "inv_key", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("bwmap_rec_done", "bwmap_rec_done", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("ponid_inconsist", "ponid_inconsist", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("inv_portid_change", "inv_portid_change", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("fec_fatal_error", "fec_fatal_error", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sfc_indication", "sfc_indication", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("amcc_grant", "amcc_grant", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("dwba", "dwba", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("plp_sfifo_not_empty", "plp_sfifo_not_empty", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("llrcd_done", "llrcd_done", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("plp_start_ovf", "plp_start_ovf", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("plp_sfifo_full", "plp_sfifo_full", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ier[]={
            BDMFMON_MAKE_PARM("tm_fifo_ovf_mask", "tm_fifo_ovf_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("bw_fifo_ovf_mask", "bw_fifo_ovf_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("aes_fail_mask", "aes_fail_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("fwi_state_change_mask", "fwi_state_change_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("lof_state_change_mask", "lof_state_change_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("lcdg_state_change_mask", "lcdg_state_change_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("error_crypto_oflw_mask", "error_crypto_oflw_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("tod_update_mask", "tod_update_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("bw_dis_tx_mask", "bw_dis_tx_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("inv_key_mask", "inv_key_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("bwmap_rec_done_mask", "bwmap_rec_done_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("ponid_inconsist_mask", "ponid_inconsist_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("inv_portid_change_mask", "inv_portid_change_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("fec_fatal_error_mask", "fec_fatal_error_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sfc_indication_mask", "sfc_indication_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("amcc_grant_mask", "amcc_grant_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("dwba_mask", "dwba_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("plp_sfifo_not_empty", "plp_sfifo_not_empty", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("llrcd_done", "llrcd_done", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("plp_start_ovf", "plp_start_ovf", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("plp_sfifo_full", "plp_sfifo_full", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_itr[]={
            BDMFMON_MAKE_PARM("tm_fifo_ovf_test", "tm_fifo_ovf_test", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("bw_fifo_ovf_test", "bw_fifo_ovf_test", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("aes_fail_test", "aes_fail_test", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("fwi_state_change_test", "fwi_state_change_test", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("lof_state_change_test", "lof_state_change_test", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("lcdg_state_change_test", "lcdg_state_change_test", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("error_crypto_oflw_test", "error_crypto_oflw_test", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("tod_update_test", "tod_update_test", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("bw_dis_tx_test", "bw_dis_tx_test", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("inv_key_test", "inv_key_test", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("bwmap_rec_done_test", "bwmap_rec_done_test", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("ponid_inconsist_test", "ponid_inconsist_test", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("inv_portid_change_test", "inv_portid_change_test", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("fec_fatal_error_test", "fec_fatal_error_test", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("sfc_indication_test", "sfc_indication_test", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("amcc_grant_test", "amcc_grant_test", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("dwba_test", "dwba_test", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("plp_sfifo_not_empty", "plp_sfifo_not_empty", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("llrcd_done", "llrcd_done", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("plp_start_ovf", "plp_start_ovf", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("plp_sfifo_full", "plp_sfifo_full", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="isr", .val=cli_hsp_rx_int_isr, .parms=set_isr },
            { .name="ier", .val=cli_hsp_rx_int_ier, .parms=set_ier },
            { .name="itr", .val=cli_hsp_rx_int_itr, .parms=set_itr },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "set", "set", bcm_hsp_rx_int_cli_set,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_cmd_parm_t set_default[]={
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="isr", .val=cli_hsp_rx_int_isr, .parms=set_default },
            { .name="ism", .val=cli_hsp_rx_int_ism, .parms=set_default },
            { .name="ier", .val=cli_hsp_rx_int_ier, .parms=set_default },
            { .name="itr", .val=cli_hsp_rx_int_itr, .parms=set_default },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "get", "get", bcm_hsp_rx_int_cli_get,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_test_method[] = {
            { .name="low" , .val=bdmf_test_method_low },
            { .name="mid" , .val=bdmf_test_method_mid },
            { .name="high" , .val=bdmf_test_method_high },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "test", "test", bcm_hsp_rx_int_cli_test,
            BDMFMON_MAKE_PARM_ENUM("method", "low: 0000, mid: 1000, high: 1111", enum_table_test_method, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_address[] = {
            { .name="ISR" , .val=bdmf_address_isr },
            { .name="ISM" , .val=bdmf_address_ism },
            { .name="IER" , .val=bdmf_address_ier },
            { .name="ITR" , .val=bdmf_address_itr },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "address", "address", bcm_hsp_rx_int_cli_address,
            BDMFMON_MAKE_PARM_ENUM("method", "method", enum_table_address, 0),
            BDMFMON_MAKE_PARM("index2", "onu_id/alloc_id/port_id/etc...", BDMFMON_PARM_NUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    }
    return dir;
}
#endif /* USE_BDMF_SHELL */

