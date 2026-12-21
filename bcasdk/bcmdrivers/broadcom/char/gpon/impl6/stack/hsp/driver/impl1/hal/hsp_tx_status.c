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
#include "hsp_tx_status.h"

bdmf_error_t ag_drv_hsp_tx_status_tcont_flsh_done_get(bdmf_boolean *value)
{
    uint32_t reg_tcont_flsh_done;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_STATUS, TCONT_FLSH_DONE, reg_tcont_flsh_done);

    *value = RU_FIELD_GET(0, HSP_TX_STATUS, TCONT_FLSH_DONE, VALUE, reg_tcont_flsh_done);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_status_tx_q_avail_get(uint32_t tx_q_avail_table, uint16_t *value)
{
    uint32_t reg_tx_q_avail;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((tx_q_avail_table >= 40))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, tx_q_avail_table, HSP_TX_STATUS, TX_Q_AVAIL, reg_tx_q_avail);

    *value = RU_FIELD_GET(0, HSP_TX_STATUS, TX_Q_AVAIL, VALUE, reg_tx_q_avail);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_status_tx_pd_avail_get(uint32_t tx_pd_avail_table, uint16_t *tqpdcntc)
{
    uint32_t reg_tx_pd_avail;

#ifdef VALIDATE_PARMS
    if(!tqpdcntc)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((tx_pd_avail_table >= 40))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, tx_pd_avail_table, HSP_TX_STATUS, TX_PD_AVAIL, reg_tx_pd_avail);

    *tqpdcntc = RU_FIELD_GET(0, HSP_TX_STATUS, TX_PD_AVAIL, TQPDCNTC, reg_tx_pd_avail);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_status_dbr_cnt_get(uint32_t dbr_cnt_table, uint32_t *value)
{
    uint32_t reg_dbr_cnt;

#ifdef VALIDATE_PARMS
    if(!value)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((dbr_cnt_table >= 40))
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, dbr_cnt_table, HSP_TX_STATUS, DBR_CNT, reg_dbr_cnt);

    *value = RU_FIELD_GET(0, HSP_TX_STATUS, DBR_CNT, VALUE, reg_dbr_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_status_dbr_cnt_39_32_get(uint8_t *value, bdmf_boolean *sign)
{
    uint32_t reg_dbr_cnt_39_32;

#ifdef VALIDATE_PARMS
    if(!value || !sign)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_STATUS, DBR_CNT_39_32, reg_dbr_cnt_39_32);

    *value = RU_FIELD_GET(0, HSP_TX_STATUS, DBR_CNT_39_32, VALUE, reg_dbr_cnt_39_32);
    *sign = RU_FIELD_GET(0, HSP_TX_STATUS, DBR_CNT_39_32, SIGN, reg_dbr_cnt_39_32);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_status_dat_q_31_0_overrun_get(hsp_tx_status_dat_q_31_0_overrun *dat_q_31_0_overrun)
{
    uint32_t reg_dat_q_31_0_overrun;

#ifdef VALIDATE_PARMS
    if(!dat_q_31_0_overrun)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, reg_dat_q_31_0_overrun);

    dat_q_31_0_overrun->q0_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q0_OVERRUN, reg_dat_q_31_0_overrun);
    dat_q_31_0_overrun->q1_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q1_OVERRUN, reg_dat_q_31_0_overrun);
    dat_q_31_0_overrun->q2_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q2_OVERRUN, reg_dat_q_31_0_overrun);
    dat_q_31_0_overrun->q3_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q3_OVERRUN, reg_dat_q_31_0_overrun);
    dat_q_31_0_overrun->q4_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q4_OVERRUN, reg_dat_q_31_0_overrun);
    dat_q_31_0_overrun->q5_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q5_OVERRUN, reg_dat_q_31_0_overrun);
    dat_q_31_0_overrun->q6_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q6_OVERRUN, reg_dat_q_31_0_overrun);
    dat_q_31_0_overrun->q7_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q7_OVERRUN, reg_dat_q_31_0_overrun);
    dat_q_31_0_overrun->q8_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q8_OVERRUN, reg_dat_q_31_0_overrun);
    dat_q_31_0_overrun->q9_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q9_OVERRUN, reg_dat_q_31_0_overrun);
    dat_q_31_0_overrun->q10_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q10_OVERRUN, reg_dat_q_31_0_overrun);
    dat_q_31_0_overrun->q11_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q11_OVERRUN, reg_dat_q_31_0_overrun);
    dat_q_31_0_overrun->q12_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q12_OVERRUN, reg_dat_q_31_0_overrun);
    dat_q_31_0_overrun->q13_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q13_OVERRUN, reg_dat_q_31_0_overrun);
    dat_q_31_0_overrun->q14_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q14_OVERRUN, reg_dat_q_31_0_overrun);
    dat_q_31_0_overrun->q15_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q15_OVERRUN, reg_dat_q_31_0_overrun);
    dat_q_31_0_overrun->q16_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q16_OVERRUN, reg_dat_q_31_0_overrun);
    dat_q_31_0_overrun->q17_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q17_OVERRUN, reg_dat_q_31_0_overrun);
    dat_q_31_0_overrun->q18_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q18_OVERRUN, reg_dat_q_31_0_overrun);
    dat_q_31_0_overrun->q19_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q19_OVERRUN, reg_dat_q_31_0_overrun);
    dat_q_31_0_overrun->q20_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q20_OVERRUN, reg_dat_q_31_0_overrun);
    dat_q_31_0_overrun->q21_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q21_OVERRUN, reg_dat_q_31_0_overrun);
    dat_q_31_0_overrun->q22_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q22_OVERRUN, reg_dat_q_31_0_overrun);
    dat_q_31_0_overrun->q23_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q23_OVERRUN, reg_dat_q_31_0_overrun);
    dat_q_31_0_overrun->q24_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q24_OVERRUN, reg_dat_q_31_0_overrun);
    dat_q_31_0_overrun->q25_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q25_OVERRUN, reg_dat_q_31_0_overrun);
    dat_q_31_0_overrun->q26_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q26_OVERRUN, reg_dat_q_31_0_overrun);
    dat_q_31_0_overrun->q27_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q27_OVERRUN, reg_dat_q_31_0_overrun);
    dat_q_31_0_overrun->q28_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q28_OVERRUN, reg_dat_q_31_0_overrun);
    dat_q_31_0_overrun->q29_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q29_OVERRUN, reg_dat_q_31_0_overrun);
    dat_q_31_0_overrun->q30_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q30_OVERRUN, reg_dat_q_31_0_overrun);
    dat_q_31_0_overrun->q31_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_31_0_OVERRUN, Q31_OVERRUN, reg_dat_q_31_0_overrun);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_status_dat_q_39_32_overrun_get(hsp_tx_status_dat_q_39_32_overrun *dat_q_39_32_overrun)
{
    uint32_t reg_dat_q_39_32_overrun;

#ifdef VALIDATE_PARMS
    if(!dat_q_39_32_overrun)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_STATUS, DAT_Q_39_32_OVERRUN, reg_dat_q_39_32_overrun);

    dat_q_39_32_overrun->q32_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_39_32_OVERRUN, Q32_OVERRUN, reg_dat_q_39_32_overrun);
    dat_q_39_32_overrun->q33_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_39_32_OVERRUN, Q33_OVERRUN, reg_dat_q_39_32_overrun);
    dat_q_39_32_overrun->q34_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_39_32_OVERRUN, Q34_OVERRUN, reg_dat_q_39_32_overrun);
    dat_q_39_32_overrun->q35_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_39_32_OVERRUN, Q35_OVERRUN, reg_dat_q_39_32_overrun);
    dat_q_39_32_overrun->q36_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_39_32_OVERRUN, Q36_OVERRUN, reg_dat_q_39_32_overrun);
    dat_q_39_32_overrun->q37_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_39_32_OVERRUN, Q37_OVERRUN, reg_dat_q_39_32_overrun);
    dat_q_39_32_overrun->q38_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_39_32_OVERRUN, Q38_OVERRUN, reg_dat_q_39_32_overrun);
    dat_q_39_32_overrun->q39_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, DAT_Q_39_32_OVERRUN, Q39_OVERRUN, reg_dat_q_39_32_overrun);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_status_pd_q_31_0_overrun_get(hsp_tx_status_pd_q_31_0_overrun *pd_q_31_0_overrun)
{
    uint32_t reg_pd_q_31_0_overrun;

#ifdef VALIDATE_PARMS
    if(!pd_q_31_0_overrun)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, reg_pd_q_31_0_overrun);

    pd_q_31_0_overrun->q0_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q0_OVERRUN, reg_pd_q_31_0_overrun);
    pd_q_31_0_overrun->q1_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q1_OVERRUN, reg_pd_q_31_0_overrun);
    pd_q_31_0_overrun->q2_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q2_OVERRUN, reg_pd_q_31_0_overrun);
    pd_q_31_0_overrun->q3_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q3_OVERRUN, reg_pd_q_31_0_overrun);
    pd_q_31_0_overrun->q4_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q4_OVERRUN, reg_pd_q_31_0_overrun);
    pd_q_31_0_overrun->q5_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q5_OVERRUN, reg_pd_q_31_0_overrun);
    pd_q_31_0_overrun->q6_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q6_OVERRUN, reg_pd_q_31_0_overrun);
    pd_q_31_0_overrun->q7_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q7_OVERRUN, reg_pd_q_31_0_overrun);
    pd_q_31_0_overrun->q8_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q8_OVERRUN, reg_pd_q_31_0_overrun);
    pd_q_31_0_overrun->q9_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q9_OVERRUN, reg_pd_q_31_0_overrun);
    pd_q_31_0_overrun->q10_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q10_OVERRUN, reg_pd_q_31_0_overrun);
    pd_q_31_0_overrun->q11_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q11_OVERRUN, reg_pd_q_31_0_overrun);
    pd_q_31_0_overrun->q12_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q12_OVERRUN, reg_pd_q_31_0_overrun);
    pd_q_31_0_overrun->q13_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q13_OVERRUN, reg_pd_q_31_0_overrun);
    pd_q_31_0_overrun->q14_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q14_OVERRUN, reg_pd_q_31_0_overrun);
    pd_q_31_0_overrun->q15_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q15_OVERRUN, reg_pd_q_31_0_overrun);
    pd_q_31_0_overrun->q16_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q16_OVERRUN, reg_pd_q_31_0_overrun);
    pd_q_31_0_overrun->q17_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q17_OVERRUN, reg_pd_q_31_0_overrun);
    pd_q_31_0_overrun->q18_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q18_OVERRUN, reg_pd_q_31_0_overrun);
    pd_q_31_0_overrun->q19_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q19_OVERRUN, reg_pd_q_31_0_overrun);
    pd_q_31_0_overrun->q20_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q20_OVERRUN, reg_pd_q_31_0_overrun);
    pd_q_31_0_overrun->q21_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q21_OVERRUN, reg_pd_q_31_0_overrun);
    pd_q_31_0_overrun->q22_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q22_OVERRUN, reg_pd_q_31_0_overrun);
    pd_q_31_0_overrun->q23_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q23_OVERRUN, reg_pd_q_31_0_overrun);
    pd_q_31_0_overrun->q24_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q24_OVERRUN, reg_pd_q_31_0_overrun);
    pd_q_31_0_overrun->q25_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q25_OVERRUN, reg_pd_q_31_0_overrun);
    pd_q_31_0_overrun->q26_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q26_OVERRUN, reg_pd_q_31_0_overrun);
    pd_q_31_0_overrun->q27_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q27_OVERRUN, reg_pd_q_31_0_overrun);
    pd_q_31_0_overrun->q28_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q28_OVERRUN, reg_pd_q_31_0_overrun);
    pd_q_31_0_overrun->q29_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q29_OVERRUN, reg_pd_q_31_0_overrun);
    pd_q_31_0_overrun->q30_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q30_OVERRUN, reg_pd_q_31_0_overrun);
    pd_q_31_0_overrun->q31_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_31_0_OVERRUN, Q31_OVERRUN, reg_pd_q_31_0_overrun);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_hsp_tx_status_pd_q_39_32_overrun_get(hsp_tx_status_pd_q_39_32_overrun *pd_q_39_32_overrun)
{
    uint32_t reg_pd_q_39_32_overrun;

#ifdef VALIDATE_PARMS
    if(!pd_q_39_32_overrun)
    {
        pr_err("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, HSP_TX_STATUS, PD_Q_39_32_OVERRUN, reg_pd_q_39_32_overrun);

    pd_q_39_32_overrun->q32_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_39_32_OVERRUN, Q32_OVERRUN, reg_pd_q_39_32_overrun);
    pd_q_39_32_overrun->q33_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_39_32_OVERRUN, Q33_OVERRUN, reg_pd_q_39_32_overrun);
    pd_q_39_32_overrun->q34_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_39_32_OVERRUN, Q34_OVERRUN, reg_pd_q_39_32_overrun);
    pd_q_39_32_overrun->q35_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_39_32_OVERRUN, Q35_OVERRUN, reg_pd_q_39_32_overrun);
    pd_q_39_32_overrun->q36_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_39_32_OVERRUN, Q36_OVERRUN, reg_pd_q_39_32_overrun);
    pd_q_39_32_overrun->q37_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_39_32_OVERRUN, Q37_OVERRUN, reg_pd_q_39_32_overrun);
    pd_q_39_32_overrun->q38_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_39_32_OVERRUN, Q38_OVERRUN, reg_pd_q_39_32_overrun);
    pd_q_39_32_overrun->q39_overrun = RU_FIELD_GET(0, HSP_TX_STATUS, PD_Q_39_32_OVERRUN, Q39_OVERRUN, reg_pd_q_39_32_overrun);

    return BDMF_ERR_OK;
}

