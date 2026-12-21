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

#include "ngpon_common.h"
#include "pfb_wan10_dbg.h"


#undef VALIDATE_PARMS

bdmf_error_t ag_drv_pfb_wan10_dbg_fifo_status_get(uint8_t *ing_full, uint8_t *ing_empty, uint8_t *egr_full, uint8_t *egr_empty)
{
    uint32_t reg_fifo_status;

#ifdef VALIDATE_PARMS
    if(!ing_full || !ing_empty || !egr_full || !egr_empty)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, PFB_WAN10_DBG, FIFO_STATUS, reg_fifo_status);

    *ing_full = RU_FIELD_GET(0, PFB_WAN10_DBG, FIFO_STATUS, ING_FULL, reg_fifo_status);
    *ing_empty = RU_FIELD_GET(0, PFB_WAN10_DBG, FIFO_STATUS, ING_EMPTY, reg_fifo_status);
    *egr_full = RU_FIELD_GET(0, PFB_WAN10_DBG, FIFO_STATUS, EGR_FULL, reg_fifo_status);
    *egr_empty = RU_FIELD_GET(0, PFB_WAN10_DBG, FIFO_STATUS, EGR_EMPTY, reg_fifo_status);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_pfb_wan10_dbg_ingress_used_words_get(uint32_t ingress_used_words_table, uint32_t *used_words)
{
    uint32_t reg_ingress_used_words;

#ifdef VALIDATE_PARMS
    if(!used_words)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ingress_used_words_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, ingress_used_words_table, PFB_WAN10_DBG, INGRESS_USED_WORDS, reg_ingress_used_words);

    *used_words = RU_FIELD_GET(0, PFB_WAN10_DBG, INGRESS_USED_WORDS, USED_WORDS, reg_ingress_used_words);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_pfb_wan10_dbg_egress_used_words_get(uint32_t egress_used_words_table, uint32_t *used_words)
{
    uint32_t reg_egress_used_words;

#ifdef VALIDATE_PARMS
    if(!used_words)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((egress_used_words_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, egress_used_words_table, PFB_WAN10_DBG, EGRESS_USED_WORDS, reg_egress_used_words);

    *used_words = RU_FIELD_GET(0, PFB_WAN10_DBG, EGRESS_USED_WORDS, USED_WORDS, reg_egress_used_words);

    return BDMF_ERR_OK;
}

__attribute__ ((unused)) bdmf_error_t ag_drv_pfb_wan10_dbg_ingress_bb_msg_get(uint32_t ingress_bb_msg_table, uint32_t *bb_msg_trans)
{
    uint32_t reg_ingress_bb_msg_trans;

#ifdef VALIDATE_PARMS
    if(!bb_msg_trans)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ingress_bb_msg_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, ingress_bb_msg_table, PFB_WAN10_DBG, INGRESS_BB_MSG_TRANS, reg_ingress_bb_msg_trans);

    *bb_msg_trans = RU_FIELD_GET(0, PFB_WAN10_DBG, INGRESS_BB_MSG_TRANS, BB_MSG_TRANS, reg_ingress_bb_msg_trans);

    return BDMF_ERR_OK;
}
__attribute__ ((unused)) bdmf_error_t ag_drv_pfb_wan10_dbg_msg_trans_get(uint32_t egress_bb_msg_table, uint32_t *bb_msg_trans)
{
    uint32_t reg_egress_bb_msg_trans;

#ifdef VALIDATE_PARMS
    if(!bb_msg_trans)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((egress_bb_msg_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, egress_bb_msg_table, PFB_WAN10_DBG, EGRESS_BB_MSG_TRANS, reg_egress_bb_msg_trans);

    *bb_msg_trans = RU_FIELD_GET(0, PFB_WAN10_DBG, EGRESS_BB_MSG_TRANS, BB_MSG_TRANS, reg_egress_bb_msg_trans);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_pfb_wan10_dbg_ingress_credit_cnt_get(uint32_t ingress_credit_cnt_table, uint32_t *ingress_credit_cnt)
{
    uint32_t reg_ingress_credit_cnt;

#ifdef VALIDATE_PARMS
    if(!ingress_credit_cnt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((ingress_credit_cnt_table >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, ingress_credit_cnt_table, PFB_WAN10_DBG, INGRESS_CREDIT_CNT, reg_ingress_credit_cnt);

    *ingress_credit_cnt = RU_FIELD_GET(0, PFB_WAN10_DBG, INGRESS_CREDIT_CNT, INGRESS_CREDIT_CNT, reg_ingress_credit_cnt);

    return BDMF_ERR_OK;
}

