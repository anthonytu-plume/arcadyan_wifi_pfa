/*
   Copyright (c) 2026 Broadcom Corporation
   All Rights Reserved

    <:label-BRCM:2026:DUAL/GPL:standard

    Unless you and Broadcom execute a separate written software license
    agreement governing use of this software, this software is licensed
    to you under the terms of the GNU General Public License version 2
    (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
    with the following added to such license:

       As a special exception, the copyright holders of this software give
       you permission to link this software with independent modules, and
       to copy and distribute the resulting executable under terms of your
       choice, provided that you also meet, for each linked independent
       module, the terms and conditions of the license of that module.
       An independent module is a module which is not derived from this
       software.  The special exception does not apply to any modifications
       of the software.

    Not withstanding the above, under no circumstances may you combine
    this software in any way with any other Broadcom software provided
    under a license other than the GPL, without Broadcom's express prior
    written consent.

:>
*/

#include "drivers_xxv_onu_ag.h"
#include "drv_xxv_onu_xxv_epn_ag.h"
bdmf_error_t ag_drv_xxv_epn_xxv_epn_spare_set(uint32_t cfg_xxv_epn_spare_regs)
{
    uint32_t reg_xxv_epn_spare=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_spare = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_SPARE, CFG_XXV_EPN_SPARE_REGS, reg_xxv_epn_spare, cfg_xxv_epn_spare_regs);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_SPARE, reg_xxv_epn_spare);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_spare_get(uint32_t *cfg_xxv_epn_spare_regs)
{
    uint32_t reg_xxv_epn_spare=0;

#ifdef VALIDATE_PARMS
    if(!cfg_xxv_epn_spare_regs)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_SPARE, reg_xxv_epn_spare);

    *cfg_xxv_epn_spare_regs = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_SPARE, CFG_XXV_EPN_SPARE_REGS, reg_xxv_epn_spare);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_block_int_set(const xxv_epn_xxv_epn_block_int *xxv_epn_block_int)
{
    uint32_t reg_xxv_epn_block_int=0;

#ifdef VALIDATE_PARMS
    if(!xxv_epn_block_int)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xxv_epn_block_int->int_bbh_req_ready_err >= _1BITS_MAX_VAL_) ||
       (xxv_epn_block_int->int_bad_bbh_tx_llid >= _1BITS_MAX_VAL_) ||
       (xxv_epn_block_int->int_bbh_tx_ram_full >= _1BITS_MAX_VAL_) ||
       (xxv_epn_block_int->int_bad_bbh_tx_data_seq >= _1BITS_MAX_VAL_) ||
       (xxv_epn_block_int->dns_iwf_over_flow >= _1BITS_MAX_VAL_) ||
       (xxv_epn_block_int->intdportrdy >= _1BITS_MAX_VAL_) ||
       (xxv_epn_block_int->intl2sfifooverrun >= _1BITS_MAX_VAL_) ||
       (xxv_epn_block_int->int_new_sync_pattern_hash >= _1BITS_MAX_VAL_) ||
       (xxv_epn_block_int->int_upstream_paused >= _1BITS_MAX_VAL_) ||
       (xxv_epn_block_int->int_plid_gate_processed >= _1BITS_MAX_VAL_) ||
       (xxv_epn_block_int->int_mpcp_time_offset_alarm >= _1BITS_MAX_VAL_) ||
       (xxv_epn_block_int->int_xif_dns_undefined_transfer >= _1BITS_MAX_VAL_) ||
       (xxv_epn_block_int->int_xif_dns_abort_transfer >= _1BITS_MAX_VAL_) ||
       (xxv_epn_block_int->int_cgf_ram_sec_flag >= _1BITS_MAX_VAL_) ||
       (xxv_epn_block_int->drx_time_stamp_in_sync >= _1BITS_MAX_VAL_) ||
       (xxv_epn_block_int->drx_time_stamp_out_of_sync >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_block_int = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT, INT_BBH_REQ_READY_ERR, reg_xxv_epn_block_int, xxv_epn_block_int->int_bbh_req_ready_err);
    reg_xxv_epn_block_int = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT, INT_BAD_BBH_TX_LLID, reg_xxv_epn_block_int, xxv_epn_block_int->int_bad_bbh_tx_llid);
    reg_xxv_epn_block_int = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT, INT_BBH_TX_RAM_FULL, reg_xxv_epn_block_int, xxv_epn_block_int->int_bbh_tx_ram_full);
    reg_xxv_epn_block_int = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT, INT_BAD_BBH_TX_DATA_SEQ, reg_xxv_epn_block_int, xxv_epn_block_int->int_bad_bbh_tx_data_seq);
    reg_xxv_epn_block_int = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT, DNS_IWF_OVER_FLOW, reg_xxv_epn_block_int, xxv_epn_block_int->dns_iwf_over_flow);
    reg_xxv_epn_block_int = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT, INTDPORTRDY, reg_xxv_epn_block_int, xxv_epn_block_int->intdportrdy);
    reg_xxv_epn_block_int = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT, INTL2SFIFOOVERRUN, reg_xxv_epn_block_int, xxv_epn_block_int->intl2sfifooverrun);
    reg_xxv_epn_block_int = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT, INT_NEW_SYNC_PATTERN_HASH, reg_xxv_epn_block_int, xxv_epn_block_int->int_new_sync_pattern_hash);
    reg_xxv_epn_block_int = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT, INT_UPSTREAM_PAUSED, reg_xxv_epn_block_int, xxv_epn_block_int->int_upstream_paused);
    reg_xxv_epn_block_int = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT, INT_PLID_GATE_PROCESSED, reg_xxv_epn_block_int, xxv_epn_block_int->int_plid_gate_processed);
    reg_xxv_epn_block_int = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT, INT_MPCP_TIME_OFFSET_ALARM, reg_xxv_epn_block_int, xxv_epn_block_int->int_mpcp_time_offset_alarm);
    reg_xxv_epn_block_int = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT, INT_XIF_DNS_UNDEFINED_TRANSFER, reg_xxv_epn_block_int, xxv_epn_block_int->int_xif_dns_undefined_transfer);
    reg_xxv_epn_block_int = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT, INT_XIF_DNS_ABORT_TRANSFER, reg_xxv_epn_block_int, xxv_epn_block_int->int_xif_dns_abort_transfer);
    reg_xxv_epn_block_int = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT, INT_CGF_RAM_SEC_FLAG, reg_xxv_epn_block_int, xxv_epn_block_int->int_cgf_ram_sec_flag);
    reg_xxv_epn_block_int = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT, DRX_TIME_STAMP_IN_SYNC, reg_xxv_epn_block_int, xxv_epn_block_int->drx_time_stamp_in_sync);
    reg_xxv_epn_block_int = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT, DRX_TIME_STAMP_OUT_OF_SYNC, reg_xxv_epn_block_int, xxv_epn_block_int->drx_time_stamp_out_of_sync);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_BLOCK_INT, reg_xxv_epn_block_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_block_int_get(xxv_epn_xxv_epn_block_int *xxv_epn_block_int)
{
    uint32_t reg_xxv_epn_block_int=0;

#ifdef VALIDATE_PARMS
    if(!xxv_epn_block_int)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_BLOCK_INT, reg_xxv_epn_block_int);

    xxv_epn_block_int->int_bbh_req_ready_err = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT, INT_BBH_REQ_READY_ERR, reg_xxv_epn_block_int);
    xxv_epn_block_int->int_bad_bbh_tx_llid = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT, INT_BAD_BBH_TX_LLID, reg_xxv_epn_block_int);
    xxv_epn_block_int->int_bbh_tx_ram_full = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT, INT_BBH_TX_RAM_FULL, reg_xxv_epn_block_int);
    xxv_epn_block_int->int_bad_bbh_tx_data_seq = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT, INT_BAD_BBH_TX_DATA_SEQ, reg_xxv_epn_block_int);
    xxv_epn_block_int->dns_iwf_over_flow = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT, DNS_IWF_OVER_FLOW, reg_xxv_epn_block_int);
    xxv_epn_block_int->intdportrdy = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT, INTDPORTRDY, reg_xxv_epn_block_int);
    xxv_epn_block_int->intl2sfifooverrun = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT, INTL2SFIFOOVERRUN, reg_xxv_epn_block_int);
    xxv_epn_block_int->int_new_sync_pattern_hash = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT, INT_NEW_SYNC_PATTERN_HASH, reg_xxv_epn_block_int);
    xxv_epn_block_int->int_upstream_paused = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT, INT_UPSTREAM_PAUSED, reg_xxv_epn_block_int);
    xxv_epn_block_int->int_plid_gate_processed = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT, INT_PLID_GATE_PROCESSED, reg_xxv_epn_block_int);
    xxv_epn_block_int->int_mpcp_time_offset_alarm = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT, INT_MPCP_TIME_OFFSET_ALARM, reg_xxv_epn_block_int);
    xxv_epn_block_int->int_xif_dns_undefined_transfer = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT, INT_XIF_DNS_UNDEFINED_TRANSFER, reg_xxv_epn_block_int);
    xxv_epn_block_int->int_xif_dns_abort_transfer = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT, INT_XIF_DNS_ABORT_TRANSFER, reg_xxv_epn_block_int);
    xxv_epn_block_int->int_cgf_ram_sec_flag = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT, INT_CGF_RAM_SEC_FLAG, reg_xxv_epn_block_int);
    xxv_epn_block_int->drx_time_stamp_in_sync = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT, DRX_TIME_STAMP_IN_SYNC, reg_xxv_epn_block_int);
    xxv_epn_block_int->drx_time_stamp_out_of_sync = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT, DRX_TIME_STAMP_OUT_OF_SYNC, reg_xxv_epn_block_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_block_int_mask_set(const xxv_epn_xxv_epn_block_int_mask *xxv_epn_block_int_mask)
{
    uint32_t reg_xxv_epn_block_int_mask=0;

#ifdef VALIDATE_PARMS
    if(!xxv_epn_block_int_mask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xxv_epn_block_int_mask->int_bbh_req_ready_err_mask >= _1BITS_MAX_VAL_) ||
       (xxv_epn_block_int_mask->int_bad_bbh_tx_llid_mask >= _1BITS_MAX_VAL_) ||
       (xxv_epn_block_int_mask->int_bbh_tx_ram_full_mask >= _1BITS_MAX_VAL_) ||
       (xxv_epn_block_int_mask->int_bad_bbh_tx_data_seq_mask >= _1BITS_MAX_VAL_) ||
       (xxv_epn_block_int_mask->dns_iwf_over_flow_mask >= _1BITS_MAX_VAL_) ||
       (xxv_epn_block_int_mask->intdportrdymask >= _1BITS_MAX_VAL_) ||
       (xxv_epn_block_int_mask->intl2sfifooverrunmask >= _1BITS_MAX_VAL_) ||
       (xxv_epn_block_int_mask->int_new_sync_pattern_hash_int_mask >= _1BITS_MAX_VAL_) ||
       (xxv_epn_block_int_mask->int_upstream_paused_int_mask >= _1BITS_MAX_VAL_) ||
       (xxv_epn_block_int_mask->int_plid_gate_processed_int_mask >= _1BITS_MAX_VAL_) ||
       (xxv_epn_block_int_mask->int_mpcp_time_offset_alarm_int_mask >= _1BITS_MAX_VAL_) ||
       (xxv_epn_block_int_mask->int_xif_dns_undefined_transfer_int_mask >= _1BITS_MAX_VAL_) ||
       (xxv_epn_block_int_mask->int_xif_dns_abort_transfer_int_mask >= _1BITS_MAX_VAL_) ||
       (xxv_epn_block_int_mask->int_cgf_ram_sec_flag_int_mask >= _1BITS_MAX_VAL_) ||
       (xxv_epn_block_int_mask->drx_time_stamp_in_sync_mask >= _1BITS_MAX_VAL_) ||
       (xxv_epn_block_int_mask->drx_time_stamp_out_of_sync_mask >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_block_int_mask = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, INT_BBH_REQ_READY_ERR_MASK, reg_xxv_epn_block_int_mask, xxv_epn_block_int_mask->int_bbh_req_ready_err_mask);
    reg_xxv_epn_block_int_mask = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, INT_BAD_BBH_TX_LLID_MASK, reg_xxv_epn_block_int_mask, xxv_epn_block_int_mask->int_bad_bbh_tx_llid_mask);
    reg_xxv_epn_block_int_mask = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, INT_BBH_TX_RAM_FULL_MASK, reg_xxv_epn_block_int_mask, xxv_epn_block_int_mask->int_bbh_tx_ram_full_mask);
    reg_xxv_epn_block_int_mask = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, INT_BAD_BBH_TX_DATA_SEQ_MASK, reg_xxv_epn_block_int_mask, xxv_epn_block_int_mask->int_bad_bbh_tx_data_seq_mask);
    reg_xxv_epn_block_int_mask = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, DNS_IWF_OVER_FLOW_MASK, reg_xxv_epn_block_int_mask, xxv_epn_block_int_mask->dns_iwf_over_flow_mask);
    reg_xxv_epn_block_int_mask = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, INTDPORTRDYMASK, reg_xxv_epn_block_int_mask, xxv_epn_block_int_mask->intdportrdymask);
    reg_xxv_epn_block_int_mask = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, INTL2SFIFOOVERRUNMASK, reg_xxv_epn_block_int_mask, xxv_epn_block_int_mask->intl2sfifooverrunmask);
    reg_xxv_epn_block_int_mask = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, INT_NEW_SYNC_PATTERN_HASH_INT_MASK, reg_xxv_epn_block_int_mask, xxv_epn_block_int_mask->int_new_sync_pattern_hash_int_mask);
    reg_xxv_epn_block_int_mask = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, INT_UPSTREAM_PAUSED_INT_MASK, reg_xxv_epn_block_int_mask, xxv_epn_block_int_mask->int_upstream_paused_int_mask);
    reg_xxv_epn_block_int_mask = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, INT_PLID_GATE_PROCESSED_INT_MASK, reg_xxv_epn_block_int_mask, xxv_epn_block_int_mask->int_plid_gate_processed_int_mask);
    reg_xxv_epn_block_int_mask = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, INT_MPCP_TIME_OFFSET_ALARM_INT_MASK, reg_xxv_epn_block_int_mask, xxv_epn_block_int_mask->int_mpcp_time_offset_alarm_int_mask);
    reg_xxv_epn_block_int_mask = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, INT_XIF_DNS_UNDEFINED_TRANSFER_INT_MASK, reg_xxv_epn_block_int_mask, xxv_epn_block_int_mask->int_xif_dns_undefined_transfer_int_mask);
    reg_xxv_epn_block_int_mask = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, INT_XIF_DNS_ABORT_TRANSFER_INT_MASK, reg_xxv_epn_block_int_mask, xxv_epn_block_int_mask->int_xif_dns_abort_transfer_int_mask);
    reg_xxv_epn_block_int_mask = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, INT_CGF_RAM_SEC_FLAG_INT_MASK, reg_xxv_epn_block_int_mask, xxv_epn_block_int_mask->int_cgf_ram_sec_flag_int_mask);
    reg_xxv_epn_block_int_mask = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, DRX_TIME_STAMP_IN_SYNC_MASK, reg_xxv_epn_block_int_mask, xxv_epn_block_int_mask->drx_time_stamp_in_sync_mask);
    reg_xxv_epn_block_int_mask = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, DRX_TIME_STAMP_OUT_OF_SYNC_MASK, reg_xxv_epn_block_int_mask, xxv_epn_block_int_mask->drx_time_stamp_out_of_sync_mask);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, reg_xxv_epn_block_int_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_block_int_mask_get(xxv_epn_xxv_epn_block_int_mask *xxv_epn_block_int_mask)
{
    uint32_t reg_xxv_epn_block_int_mask=0;

#ifdef VALIDATE_PARMS
    if(!xxv_epn_block_int_mask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, reg_xxv_epn_block_int_mask);

    xxv_epn_block_int_mask->int_bbh_req_ready_err_mask = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, INT_BBH_REQ_READY_ERR_MASK, reg_xxv_epn_block_int_mask);
    xxv_epn_block_int_mask->int_bad_bbh_tx_llid_mask = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, INT_BAD_BBH_TX_LLID_MASK, reg_xxv_epn_block_int_mask);
    xxv_epn_block_int_mask->int_bbh_tx_ram_full_mask = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, INT_BBH_TX_RAM_FULL_MASK, reg_xxv_epn_block_int_mask);
    xxv_epn_block_int_mask->int_bad_bbh_tx_data_seq_mask = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, INT_BAD_BBH_TX_DATA_SEQ_MASK, reg_xxv_epn_block_int_mask);
    xxv_epn_block_int_mask->dns_iwf_over_flow_mask = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, DNS_IWF_OVER_FLOW_MASK, reg_xxv_epn_block_int_mask);
    xxv_epn_block_int_mask->intdportrdymask = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, INTDPORTRDYMASK, reg_xxv_epn_block_int_mask);
    xxv_epn_block_int_mask->intl2sfifooverrunmask = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, INTL2SFIFOOVERRUNMASK, reg_xxv_epn_block_int_mask);
    xxv_epn_block_int_mask->int_new_sync_pattern_hash_int_mask = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, INT_NEW_SYNC_PATTERN_HASH_INT_MASK, reg_xxv_epn_block_int_mask);
    xxv_epn_block_int_mask->int_upstream_paused_int_mask = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, INT_UPSTREAM_PAUSED_INT_MASK, reg_xxv_epn_block_int_mask);
    xxv_epn_block_int_mask->int_plid_gate_processed_int_mask = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, INT_PLID_GATE_PROCESSED_INT_MASK, reg_xxv_epn_block_int_mask);
    xxv_epn_block_int_mask->int_mpcp_time_offset_alarm_int_mask = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, INT_MPCP_TIME_OFFSET_ALARM_INT_MASK, reg_xxv_epn_block_int_mask);
    xxv_epn_block_int_mask->int_xif_dns_undefined_transfer_int_mask = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, INT_XIF_DNS_UNDEFINED_TRANSFER_INT_MASK, reg_xxv_epn_block_int_mask);
    xxv_epn_block_int_mask->int_xif_dns_abort_transfer_int_mask = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, INT_XIF_DNS_ABORT_TRANSFER_INT_MASK, reg_xxv_epn_block_int_mask);
    xxv_epn_block_int_mask->int_cgf_ram_sec_flag_int_mask = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, INT_CGF_RAM_SEC_FLAG_INT_MASK, reg_xxv_epn_block_int_mask);
    xxv_epn_block_int_mask->drx_time_stamp_in_sync_mask = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, DRX_TIME_STAMP_IN_SYNC_MASK, reg_xxv_epn_block_int_mask);
    xxv_epn_block_int_mask->drx_time_stamp_out_of_sync_mask = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BLOCK_INT_MASK, DRX_TIME_STAMP_OUT_OF_SYNC_MASK, reg_xxv_epn_block_int_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ram_ecc_int_set(uint32_t epn_ram_ecc_int)
{
    uint32_t reg_xxv_epn_ram_ecc_int=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_ram_ecc_int = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_RAM_ECC_INT, EPN_RAM_ECC_INT, reg_xxv_epn_ram_ecc_int, epn_ram_ecc_int);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_RAM_ECC_INT, reg_xxv_epn_ram_ecc_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ram_ecc_int_get(uint32_t *epn_ram_ecc_int)
{
    uint32_t reg_xxv_epn_ram_ecc_int=0;

#ifdef VALIDATE_PARMS
    if(!epn_ram_ecc_int)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_RAM_ECC_INT, reg_xxv_epn_ram_ecc_int);

    *epn_ram_ecc_int = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_RAM_ECC_INT, EPN_RAM_ECC_INT, reg_xxv_epn_ram_ecc_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ram_ecc_int_mask_set(uint8_t epn_ram_ecc_int_mask)
{
    uint32_t reg_xxv_epn_ram_ecc_int_mask=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_ram_ecc_int_mask = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_RAM_ECC_INT_MASK, EPN_RAM_ECC_INT_MASK, reg_xxv_epn_ram_ecc_int_mask, epn_ram_ecc_int_mask);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_RAM_ECC_INT_MASK, reg_xxv_epn_ram_ecc_int_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ram_ecc_int_mask_get(uint8_t *epn_ram_ecc_int_mask)
{
    uint32_t reg_xxv_epn_ram_ecc_int_mask=0;

#ifdef VALIDATE_PARMS
    if(!epn_ram_ecc_int_mask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_RAM_ECC_INT_MASK, reg_xxv_epn_ram_ecc_int_mask);

    *epn_ram_ecc_int_mask = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_RAM_ECC_INT_MASK, EPN_RAM_ECC_INT_MASK, reg_xxv_epn_ram_ecc_int_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_config_set(const xxv_epn_xxv_epn_config *xxv_epn_config)
{
    uint32_t reg_xxv_epn_config=0;

#ifdef VALIDATE_PARMS
    if(!xxv_epn_config)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xxv_epn_config->cfgengntscale >= _1BITS_MAX_VAL_) ||
       (xxv_epn_config->cfggntreduction >= _5BITS_MAX_VAL_) ||
       (xxv_epn_config->cfgengt7querpt >= _1BITS_MAX_VAL_) ||
       (xxv_epn_config->cfgenaqmsup >= _1BITS_MAX_VAL_) ||
       (xxv_epn_config->modipgpreamblebytes >= _5BITS_MAX_VAL_) ||
       (xxv_epn_config->cfgutxen >= _1BITS_MAX_VAL_) ||
       (xxv_epn_config->cfg_dns_iwf_en >= _1BITS_MAX_VAL_) ||
       (xxv_epn_config->cfg_dns_iwf_promiscuous_en >= _1BITS_MAX_VAL_) ||
       (xxv_epn_config->cfg_en_tx_fcs_append >= _1BITS_MAX_VAL_) ||
       (xxv_epn_config->cfg_coex_class_gen >= _1BITS_MAX_VAL_) ||
       (xxv_epn_config->cfg_coex_class_xen >= _1BITS_MAX_VAL_) ||
       (xxv_epn_config->cfg_match_sync_pattern_en >= _1BITS_MAX_VAL_) ||
       (xxv_epn_config->cfg_upstream_min_packet_fragmentation_en >= _1BITS_MAX_VAL_) ||
       (xxv_epn_config->cfg_upstream_fragmentation_off >= _1BITS_MAX_VAL_) ||
       (xxv_epn_config->cfg_dv_discovery_mode_en >= _1BITS_MAX_VAL_) ||
       (xxv_epn_config->cfg_disable_local_mpcp_time_check >= _1BITS_MAX_VAL_) ||
       (xxv_epn_config->cfg_discovery_25g_ups_en >= _1BITS_MAX_VAL_) ||
       (xxv_epn_config->cfg_discovery_10g_ups_en >= _1BITS_MAX_VAL_) ||
       (xxv_epn_config->cfg_en_1588_ts >= _1BITS_MAX_VAL_) ||
       (xxv_epn_config->cfg_epn_point_to_point_enable >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_config = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CONFIG, CFGENGNTSCALE, reg_xxv_epn_config, xxv_epn_config->cfgengntscale);
    reg_xxv_epn_config = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CONFIG, CFGGNTREDUCTION, reg_xxv_epn_config, xxv_epn_config->cfggntreduction);
    reg_xxv_epn_config = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CONFIG, CFGENGT7QUERPT, reg_xxv_epn_config, xxv_epn_config->cfgengt7querpt);
    reg_xxv_epn_config = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CONFIG, CFGENAQMSUP, reg_xxv_epn_config, xxv_epn_config->cfgenaqmsup);
    reg_xxv_epn_config = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CONFIG, MODIPGPREAMBLEBYTES, reg_xxv_epn_config, xxv_epn_config->modipgpreamblebytes);
    reg_xxv_epn_config = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CONFIG, CFGUTXEN, reg_xxv_epn_config, xxv_epn_config->cfgutxen);
    reg_xxv_epn_config = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CONFIG, CFG_DNS_IWF_EN, reg_xxv_epn_config, xxv_epn_config->cfg_dns_iwf_en);
    reg_xxv_epn_config = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CONFIG, CFG_DNS_IWF_PROMISCUOUS_EN, reg_xxv_epn_config, xxv_epn_config->cfg_dns_iwf_promiscuous_en);
    reg_xxv_epn_config = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CONFIG, CFG_EN_TX_FCS_APPEND, reg_xxv_epn_config, xxv_epn_config->cfg_en_tx_fcs_append);
    reg_xxv_epn_config = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CONFIG, CFG_COEX_CLASS_GEN, reg_xxv_epn_config, xxv_epn_config->cfg_coex_class_gen);
    reg_xxv_epn_config = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CONFIG, CFG_COEX_CLASS_XEN, reg_xxv_epn_config, xxv_epn_config->cfg_coex_class_xen);
    reg_xxv_epn_config = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CONFIG, CFG_MATCH_SYNC_PATTERN_EN, reg_xxv_epn_config, xxv_epn_config->cfg_match_sync_pattern_en);
    reg_xxv_epn_config = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CONFIG, CFG_UPSTREAM_MIN_PACKET_FRAGMENTATION_EN, reg_xxv_epn_config, xxv_epn_config->cfg_upstream_min_packet_fragmentation_en);
    reg_xxv_epn_config = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CONFIG, CFG_UPSTREAM_FRAGMENTATION_OFF, reg_xxv_epn_config, xxv_epn_config->cfg_upstream_fragmentation_off);
    reg_xxv_epn_config = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CONFIG, CFG_DV_DISCOVERY_MODE_EN, reg_xxv_epn_config, xxv_epn_config->cfg_dv_discovery_mode_en);
    reg_xxv_epn_config = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CONFIG, CFG_DISABLE_LOCAL_MPCP_TIME_CHECK, reg_xxv_epn_config, xxv_epn_config->cfg_disable_local_mpcp_time_check);
    reg_xxv_epn_config = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CONFIG, CFG_DISCOVERY_25G_UPS_EN, reg_xxv_epn_config, xxv_epn_config->cfg_discovery_25g_ups_en);
    reg_xxv_epn_config = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CONFIG, CFG_DISCOVERY_10G_UPS_EN, reg_xxv_epn_config, xxv_epn_config->cfg_discovery_10g_ups_en);
    reg_xxv_epn_config = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CONFIG, CFG_EN_1588_TS, reg_xxv_epn_config, xxv_epn_config->cfg_en_1588_ts);
    reg_xxv_epn_config = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CONFIG, CFG_EPN_POINT_TO_POINT_ENABLE, reg_xxv_epn_config, xxv_epn_config->cfg_epn_point_to_point_enable);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CONFIG, reg_xxv_epn_config);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_config_get(xxv_epn_xxv_epn_config *xxv_epn_config)
{
    uint32_t reg_xxv_epn_config=0;

#ifdef VALIDATE_PARMS
    if(!xxv_epn_config)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CONFIG, reg_xxv_epn_config);

    xxv_epn_config->cfgengntscale = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CONFIG, CFGENGNTSCALE, reg_xxv_epn_config);
    xxv_epn_config->cfggntreduction = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CONFIG, CFGGNTREDUCTION, reg_xxv_epn_config);
    xxv_epn_config->cfgengt7querpt = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CONFIG, CFGENGT7QUERPT, reg_xxv_epn_config);
    xxv_epn_config->cfgenaqmsup = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CONFIG, CFGENAQMSUP, reg_xxv_epn_config);
    xxv_epn_config->modipgpreamblebytes = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CONFIG, MODIPGPREAMBLEBYTES, reg_xxv_epn_config);
    xxv_epn_config->cfgutxen = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CONFIG, CFGUTXEN, reg_xxv_epn_config);
    xxv_epn_config->cfg_dns_iwf_en = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CONFIG, CFG_DNS_IWF_EN, reg_xxv_epn_config);
    xxv_epn_config->cfg_dns_iwf_promiscuous_en = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CONFIG, CFG_DNS_IWF_PROMISCUOUS_EN, reg_xxv_epn_config);
    xxv_epn_config->cfg_en_tx_fcs_append = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CONFIG, CFG_EN_TX_FCS_APPEND, reg_xxv_epn_config);
    xxv_epn_config->cfg_coex_class_gen = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CONFIG, CFG_COEX_CLASS_GEN, reg_xxv_epn_config);
    xxv_epn_config->cfg_coex_class_xen = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CONFIG, CFG_COEX_CLASS_XEN, reg_xxv_epn_config);
    xxv_epn_config->cfg_match_sync_pattern_en = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CONFIG, CFG_MATCH_SYNC_PATTERN_EN, reg_xxv_epn_config);
    xxv_epn_config->cfg_upstream_min_packet_fragmentation_en = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CONFIG, CFG_UPSTREAM_MIN_PACKET_FRAGMENTATION_EN, reg_xxv_epn_config);
    xxv_epn_config->cfg_upstream_fragmentation_off = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CONFIG, CFG_UPSTREAM_FRAGMENTATION_OFF, reg_xxv_epn_config);
    xxv_epn_config->cfg_dv_discovery_mode_en = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CONFIG, CFG_DV_DISCOVERY_MODE_EN, reg_xxv_epn_config);
    xxv_epn_config->cfg_disable_local_mpcp_time_check = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CONFIG, CFG_DISABLE_LOCAL_MPCP_TIME_CHECK, reg_xxv_epn_config);
    xxv_epn_config->cfg_discovery_25g_ups_en = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CONFIG, CFG_DISCOVERY_25G_UPS_EN, reg_xxv_epn_config);
    xxv_epn_config->cfg_discovery_10g_ups_en = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CONFIG, CFG_DISCOVERY_10G_UPS_EN, reg_xxv_epn_config);
    xxv_epn_config->cfg_en_1588_ts = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CONFIG, CFG_EN_1588_TS, reg_xxv_epn_config);
    xxv_epn_config->cfg_epn_point_to_point_enable = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CONFIG, CFG_EPN_POINT_TO_POINT_ENABLE, reg_xxv_epn_config);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_config_set(bdmf_boolean cfg_dns_chrono_grant_fifo_en, bdmf_boolean cfg_dns_drop_unmapped_llid, bdmf_boolean cfg_dns_drop_scb, bdmf_boolean cfg_dns_disable)
{
    uint32_t reg_xxv_epn_dns_config=0;

#ifdef VALIDATE_PARMS
    if((cfg_dns_chrono_grant_fifo_en >= _1BITS_MAX_VAL_) ||
       (cfg_dns_drop_unmapped_llid >= _1BITS_MAX_VAL_) ||
       (cfg_dns_drop_scb >= _1BITS_MAX_VAL_) ||
       (cfg_dns_disable >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_dns_config = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DNS_CONFIG, CFG_DNS_CHRONO_GRANT_FIFO_EN, reg_xxv_epn_dns_config, cfg_dns_chrono_grant_fifo_en);
    reg_xxv_epn_dns_config = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DNS_CONFIG, CFG_DNS_DROP_UNMAPPED_LLID, reg_xxv_epn_dns_config, cfg_dns_drop_unmapped_llid);
    reg_xxv_epn_dns_config = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DNS_CONFIG, CFG_DNS_DROP_SCB, reg_xxv_epn_dns_config, cfg_dns_drop_scb);
    reg_xxv_epn_dns_config = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DNS_CONFIG, CFG_DNS_DISABLE, reg_xxv_epn_dns_config, cfg_dns_disable);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_DNS_CONFIG, reg_xxv_epn_dns_config);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_config_get(bdmf_boolean *cfg_dns_chrono_grant_fifo_en, bdmf_boolean *cfg_dns_drop_unmapped_llid, bdmf_boolean *cfg_dns_drop_scb, bdmf_boolean *cfg_dns_disable)
{
    uint32_t reg_xxv_epn_dns_config=0;

#ifdef VALIDATE_PARMS
    if(!cfg_dns_chrono_grant_fifo_en || !cfg_dns_drop_unmapped_llid || !cfg_dns_drop_scb || !cfg_dns_disable)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_DNS_CONFIG, reg_xxv_epn_dns_config);

    *cfg_dns_chrono_grant_fifo_en = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DNS_CONFIG, CFG_DNS_CHRONO_GRANT_FIFO_EN, reg_xxv_epn_dns_config);
    *cfg_dns_drop_unmapped_llid = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DNS_CONFIG, CFG_DNS_DROP_UNMAPPED_LLID, reg_xxv_epn_dns_config);
    *cfg_dns_drop_scb = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DNS_CONFIG, CFG_DNS_DROP_SCB, reg_xxv_epn_dns_config);
    *cfg_dns_disable = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DNS_CONFIG, CFG_DNS_DISABLE, reg_xxv_epn_dns_config);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_mpcp_time_out_set(uint32_t cfg_dns_mpcp_time_out)
{
    uint32_t reg_xxv_epn_dns_mpcp_time_out=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_dns_mpcp_time_out = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DNS_MPCP_TIME_OUT, CFG_DNS_MPCP_TIME_OUT, reg_xxv_epn_dns_mpcp_time_out, cfg_dns_mpcp_time_out);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_DNS_MPCP_TIME_OUT, reg_xxv_epn_dns_mpcp_time_out);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_mpcp_time_out_get(uint32_t *cfg_dns_mpcp_time_out)
{
    uint32_t reg_xxv_epn_dns_mpcp_time_out=0;

#ifdef VALIDATE_PARMS
    if(!cfg_dns_mpcp_time_out)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_DNS_MPCP_TIME_OUT, reg_xxv_epn_dns_mpcp_time_out);

    *cfg_dns_mpcp_time_out = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DNS_MPCP_TIME_OUT, CFG_DNS_MPCP_TIME_OUT, reg_xxv_epn_dns_mpcp_time_out);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_plid_value_set(bdmf_boolean cfg_ups_plid_mpcp_update_en, uint16_t cfg_ups_plid_value)
{
    uint32_t reg_xxv_epn_ups_plid_value=0;

#ifdef VALIDATE_PARMS
    if((cfg_ups_plid_mpcp_update_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_ups_plid_value = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_PLID_VALUE, CFG_UPS_PLID_MPCP_UPDATE_EN, reg_xxv_epn_ups_plid_value, cfg_ups_plid_mpcp_update_en);
    reg_xxv_epn_ups_plid_value = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_PLID_VALUE, CFG_UPS_PLID_VALUE, reg_xxv_epn_ups_plid_value, cfg_ups_plid_value);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_UPS_PLID_VALUE, reg_xxv_epn_ups_plid_value);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_plid_value_get(bdmf_boolean *cfg_ups_plid_mpcp_update_en, uint16_t *cfg_ups_plid_value)
{
    uint32_t reg_xxv_epn_ups_plid_value=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ups_plid_mpcp_update_en || !cfg_ups_plid_value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_UPS_PLID_VALUE, reg_xxv_epn_ups_plid_value);

    *cfg_ups_plid_mpcp_update_en = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_PLID_VALUE, CFG_UPS_PLID_MPCP_UPDATE_EN, reg_xxv_epn_ups_plid_value);
    *cfg_ups_plid_value = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_PLID_VALUE, CFG_UPS_PLID_VALUE, reg_xxv_epn_ups_plid_value);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_mlid_value_set(bdmf_boolean cfg_ups_mlid_mpcp_update_en, uint16_t cfg_ups_mlid_value)
{
    uint32_t reg_xxv_epn_ups_mlid_value=0;

#ifdef VALIDATE_PARMS
    if((cfg_ups_mlid_mpcp_update_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_ups_mlid_value = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_MLID_VALUE, CFG_UPS_MLID_MPCP_UPDATE_EN, reg_xxv_epn_ups_mlid_value, cfg_ups_mlid_mpcp_update_en);
    reg_xxv_epn_ups_mlid_value = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_MLID_VALUE, CFG_UPS_MLID_VALUE, reg_xxv_epn_ups_mlid_value, cfg_ups_mlid_value);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_UPS_MLID_VALUE, reg_xxv_epn_ups_mlid_value);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_mlid_value_get(bdmf_boolean *cfg_ups_mlid_mpcp_update_en, uint16_t *cfg_ups_mlid_value)
{
    uint32_t reg_xxv_epn_ups_mlid_value=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ups_mlid_mpcp_update_en || !cfg_ups_mlid_value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_UPS_MLID_VALUE, reg_xxv_epn_ups_mlid_value);

    *cfg_ups_mlid_mpcp_update_en = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_MLID_VALUE, CFG_UPS_MLID_MPCP_UPDATE_EN, reg_xxv_epn_ups_mlid_value);
    *cfg_ups_mlid_value = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_MLID_VALUE, CFG_UPS_MLID_VALUE, reg_xxv_epn_ups_mlid_value);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_broadcast_llid_value_set(bdmf_boolean cfg_broadcast_llid_mpcp_update_en, uint16_t cfg_broadcast_llid_value)
{
    uint32_t reg_xxv_epn_broadcast_llid_value=0;

#ifdef VALIDATE_PARMS
    if((cfg_broadcast_llid_mpcp_update_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_broadcast_llid_value = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BROADCAST_LLID_VALUE, CFG_BROADCAST_LLID_MPCP_UPDATE_EN, reg_xxv_epn_broadcast_llid_value, cfg_broadcast_llid_mpcp_update_en);
    reg_xxv_epn_broadcast_llid_value = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BROADCAST_LLID_VALUE, CFG_BROADCAST_LLID_VALUE, reg_xxv_epn_broadcast_llid_value, cfg_broadcast_llid_value);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_BROADCAST_LLID_VALUE, reg_xxv_epn_broadcast_llid_value);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_broadcast_llid_value_get(bdmf_boolean *cfg_broadcast_llid_mpcp_update_en, uint16_t *cfg_broadcast_llid_value)
{
    uint32_t reg_xxv_epn_broadcast_llid_value=0;

#ifdef VALIDATE_PARMS
    if(!cfg_broadcast_llid_mpcp_update_en || !cfg_broadcast_llid_value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_BROADCAST_LLID_VALUE, reg_xxv_epn_broadcast_llid_value);

    *cfg_broadcast_llid_mpcp_update_en = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BROADCAST_LLID_VALUE, CFG_BROADCAST_LLID_MPCP_UPDATE_EN, reg_xxv_epn_broadcast_llid_value);
    *cfg_broadcast_llid_value = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BROADCAST_LLID_VALUE, CFG_BROADCAST_LLID_VALUE, reg_xxv_epn_broadcast_llid_value);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_broadcast_mlid_value_set(bdmf_boolean cfg_broadcast_mlid_mpcp_update_en, uint16_t cfg_broadcast_mlid_value)
{
    uint32_t reg_xxv_epn_broadcast_mlid_value=0;

#ifdef VALIDATE_PARMS
    if((cfg_broadcast_mlid_mpcp_update_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_broadcast_mlid_value = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BROADCAST_MLID_VALUE, CFG_BROADCAST_MLID_MPCP_UPDATE_EN, reg_xxv_epn_broadcast_mlid_value, cfg_broadcast_mlid_mpcp_update_en);
    reg_xxv_epn_broadcast_mlid_value = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BROADCAST_MLID_VALUE, CFG_BROADCAST_MLID_VALUE, reg_xxv_epn_broadcast_mlid_value, cfg_broadcast_mlid_value);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_BROADCAST_MLID_VALUE, reg_xxv_epn_broadcast_mlid_value);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_broadcast_mlid_value_get(bdmf_boolean *cfg_broadcast_mlid_mpcp_update_en, uint16_t *cfg_broadcast_mlid_value)
{
    uint32_t reg_xxv_epn_broadcast_mlid_value=0;

#ifdef VALIDATE_PARMS
    if(!cfg_broadcast_mlid_mpcp_update_en || !cfg_broadcast_mlid_value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_BROADCAST_MLID_VALUE, reg_xxv_epn_broadcast_mlid_value);

    *cfg_broadcast_mlid_mpcp_update_en = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BROADCAST_MLID_VALUE, CFG_BROADCAST_MLID_MPCP_UPDATE_EN, reg_xxv_epn_broadcast_mlid_value);
    *cfg_broadcast_mlid_value = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BROADCAST_MLID_VALUE, CFG_BROADCAST_MLID_VALUE, reg_xxv_epn_broadcast_mlid_value);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_broadcast_plid_value_set(bdmf_boolean cfg_broadcast_plid_mpcp_update_en, uint16_t cfg_broadcast_plid_value)
{
    uint32_t reg_xxv_epn_broadcast_plid_value=0;

#ifdef VALIDATE_PARMS
    if((cfg_broadcast_plid_mpcp_update_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_broadcast_plid_value = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BROADCAST_PLID_VALUE, CFG_BROADCAST_PLID_MPCP_UPDATE_EN, reg_xxv_epn_broadcast_plid_value, cfg_broadcast_plid_mpcp_update_en);
    reg_xxv_epn_broadcast_plid_value = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_BROADCAST_PLID_VALUE, CFG_BROADCAST_PLID_VALUE, reg_xxv_epn_broadcast_plid_value, cfg_broadcast_plid_value);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_BROADCAST_PLID_VALUE, reg_xxv_epn_broadcast_plid_value);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_broadcast_plid_value_get(bdmf_boolean *cfg_broadcast_plid_mpcp_update_en, uint16_t *cfg_broadcast_plid_value)
{
    uint32_t reg_xxv_epn_broadcast_plid_value=0;

#ifdef VALIDATE_PARMS
    if(!cfg_broadcast_plid_mpcp_update_en || !cfg_broadcast_plid_value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_BROADCAST_PLID_VALUE, reg_xxv_epn_broadcast_plid_value);

    *cfg_broadcast_plid_mpcp_update_en = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BROADCAST_PLID_VALUE, CFG_BROADCAST_PLID_MPCP_UPDATE_EN, reg_xxv_epn_broadcast_plid_value);
    *cfg_broadcast_plid_value = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BROADCAST_PLID_VALUE, CFG_BROADCAST_PLID_VALUE, reg_xxv_epn_broadcast_plid_value);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_report_time_out_set(uint32_t cfg_ups_report_time_out)
{
    uint32_t reg_xxv_epn_ups_report_time_out=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_ups_report_time_out = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_REPORT_TIME_OUT, CFG_UPS_REPORT_TIME_OUT, reg_xxv_epn_ups_report_time_out, cfg_ups_report_time_out);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_UPS_REPORT_TIME_OUT, reg_xxv_epn_ups_report_time_out);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_report_time_out_get(uint32_t *cfg_ups_report_time_out)
{
    uint32_t reg_xxv_epn_ups_report_time_out=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ups_report_time_out)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_UPS_REPORT_TIME_OUT, reg_xxv_epn_ups_report_time_out);

    *cfg_ups_report_time_out = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_REPORT_TIME_OUT, CFG_UPS_REPORT_TIME_OUT, reg_xxv_epn_ups_report_time_out);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_gnt_start_margin_set(uint16_t cfg_gnt_gnt_start_margin_2, uint16_t cfg_gnt_gnt_start_margin)
{
    uint32_t reg_xxv_epn_gnt_start_margin=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_gnt_start_margin = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_GNT_START_MARGIN, CFG_GNT_GNT_START_MARGIN_2, reg_xxv_epn_gnt_start_margin, cfg_gnt_gnt_start_margin_2);
    reg_xxv_epn_gnt_start_margin = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_GNT_START_MARGIN, CFG_GNT_GNT_START_MARGIN, reg_xxv_epn_gnt_start_margin, cfg_gnt_gnt_start_margin);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_GNT_START_MARGIN, reg_xxv_epn_gnt_start_margin);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_gnt_start_margin_get(uint16_t *cfg_gnt_gnt_start_margin_2, uint16_t *cfg_gnt_gnt_start_margin)
{
    uint32_t reg_xxv_epn_gnt_start_margin=0;

#ifdef VALIDATE_PARMS
    if(!cfg_gnt_gnt_start_margin_2 || !cfg_gnt_gnt_start_margin)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_GNT_START_MARGIN, reg_xxv_epn_gnt_start_margin);

    *cfg_gnt_gnt_start_margin_2 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_GNT_START_MARGIN, CFG_GNT_GNT_START_MARGIN_2, reg_xxv_epn_gnt_start_margin);
    *cfg_gnt_gnt_start_margin = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_GNT_START_MARGIN, CFG_GNT_GNT_START_MARGIN, reg_xxv_epn_gnt_start_margin);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_min_gnt_start_margin_set(uint16_t cfg_gnt_min_gnt_start_margin)
{
    uint32_t reg_xxv_epn_min_gnt_start_margin=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_min_gnt_start_margin = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_MIN_GNT_START_MARGIN, CFG_GNT_MIN_GNT_START_MARGIN, reg_xxv_epn_min_gnt_start_margin, cfg_gnt_min_gnt_start_margin);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_MIN_GNT_START_MARGIN, reg_xxv_epn_min_gnt_start_margin);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_min_gnt_start_margin_get(uint16_t *cfg_gnt_min_gnt_start_margin)
{
    uint32_t reg_xxv_epn_min_gnt_start_margin=0;

#ifdef VALIDATE_PARMS
    if(!cfg_gnt_min_gnt_start_margin)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_MIN_GNT_START_MARGIN, reg_xxv_epn_min_gnt_start_margin);

    *cfg_gnt_min_gnt_start_margin = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_MIN_GNT_START_MARGIN, CFG_GNT_MIN_GNT_START_MARGIN, reg_xxv_epn_min_gnt_start_margin);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_discovery_offset_set(uint32_t cfg_discovery_grant_offset)
{
    uint32_t reg_xxv_epn_discovery_offset=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_discovery_offset = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DISCOVERY_OFFSET, CFG_DISCOVERY_GRANT_OFFSET, reg_xxv_epn_discovery_offset, cfg_discovery_grant_offset);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_DISCOVERY_OFFSET, reg_xxv_epn_discovery_offset);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_discovery_offset_get(uint32_t *cfg_discovery_grant_offset)
{
    uint32_t reg_xxv_epn_discovery_offset=0;

#ifdef VALIDATE_PARMS
    if(!cfg_discovery_grant_offset)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_DISCOVERY_OFFSET, reg_xxv_epn_discovery_offset);

    *cfg_discovery_grant_offset = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DISCOVERY_OFFSET, CFG_DISCOVERY_GRANT_OFFSET, reg_xxv_epn_discovery_offset);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_discovery_queue_set(uint8_t cfg_discovery_queue)
{
    uint32_t reg_xxv_epn_discovery_queue=0;

#ifdef VALIDATE_PARMS
    if((cfg_discovery_queue >= _3BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_discovery_queue = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DISCOVERY_QUEUE, CFG_DISCOVERY_QUEUE, reg_xxv_epn_discovery_queue, cfg_discovery_queue);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_DISCOVERY_QUEUE, reg_xxv_epn_discovery_queue);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_discovery_queue_get(uint8_t *cfg_discovery_queue)
{
    uint32_t reg_xxv_epn_discovery_queue=0;

#ifdef VALIDATE_PARMS
    if(!cfg_discovery_queue)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_DISCOVERY_QUEUE, reg_xxv_epn_discovery_queue);

    *cfg_discovery_queue = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DISCOVERY_QUEUE, CFG_DISCOVERY_QUEUE, reg_xxv_epn_discovery_queue);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_discovery_size_set(uint8_t cfg_discovery_grant_size)
{
    uint32_t reg_xxv_epn_discovery_size=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_discovery_size = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DISCOVERY_SIZE, CFG_DISCOVERY_GRANT_SIZE, reg_xxv_epn_discovery_size, cfg_discovery_grant_size);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_DISCOVERY_SIZE, reg_xxv_epn_discovery_size);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_discovery_size_get(uint8_t *cfg_discovery_grant_size)
{
    uint32_t reg_xxv_epn_discovery_size=0;

#ifdef VALIDATE_PARMS
    if(!cfg_discovery_grant_size)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_DISCOVERY_SIZE, reg_xxv_epn_discovery_size);

    *cfg_discovery_grant_size = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DISCOVERY_SIZE, CFG_DISCOVERY_GRANT_SIZE, reg_xxv_epn_discovery_size);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_discovery_rssi_value_set(uint16_t cfg_discovery_rssi_value)
{
    uint32_t reg_xxv_epn_discovery_rssi_value=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_discovery_rssi_value = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DISCOVERY_RSSI_VALUE, CFG_DISCOVERY_RSSI_VALUE, reg_xxv_epn_discovery_rssi_value, cfg_discovery_rssi_value);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_DISCOVERY_RSSI_VALUE, reg_xxv_epn_discovery_rssi_value);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_discovery_rssi_value_get(uint16_t *cfg_discovery_rssi_value)
{
    uint32_t reg_xxv_epn_discovery_rssi_value=0;

#ifdef VALIDATE_PARMS
    if(!cfg_discovery_rssi_value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_DISCOVERY_RSSI_VALUE, reg_xxv_epn_discovery_rssi_value);

    *cfg_discovery_rssi_value = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DISCOVERY_RSSI_VALUE, CFG_DISCOVERY_RSSI_VALUE, reg_xxv_epn_discovery_rssi_value);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_plid_gate_mpcp_rx_time_set(uint32_t drx_plid_gate_mpcp_rx_time)
{
    uint32_t reg_xxv_epn_plid_gate_mpcp_rx_time=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_plid_gate_mpcp_rx_time = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_PLID_GATE_MPCP_RX_TIME, DRX_PLID_GATE_MPCP_RX_TIME, reg_xxv_epn_plid_gate_mpcp_rx_time, drx_plid_gate_mpcp_rx_time);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_PLID_GATE_MPCP_RX_TIME, reg_xxv_epn_plid_gate_mpcp_rx_time);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_plid_gate_mpcp_rx_time_get(uint32_t *drx_plid_gate_mpcp_rx_time)
{
    uint32_t reg_xxv_epn_plid_gate_mpcp_rx_time=0;

#ifdef VALIDATE_PARMS
    if(!drx_plid_gate_mpcp_rx_time)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_PLID_GATE_MPCP_RX_TIME, reg_xxv_epn_plid_gate_mpcp_rx_time);

    *drx_plid_gate_mpcp_rx_time = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_PLID_GATE_MPCP_RX_TIME, DRX_PLID_GATE_MPCP_RX_TIME, reg_xxv_epn_plid_gate_mpcp_rx_time);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_plid_gate_mpcp_correction_set(uint32_t drx_plid_gate_mpcp_correction)
{
    uint32_t reg_xxv_epn_plid_gate_mpcp_correction=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_plid_gate_mpcp_correction = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_PLID_GATE_MPCP_CORRECTION, DRX_PLID_GATE_MPCP_CORRECTION, reg_xxv_epn_plid_gate_mpcp_correction, drx_plid_gate_mpcp_correction);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_PLID_GATE_MPCP_CORRECTION, reg_xxv_epn_plid_gate_mpcp_correction);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_plid_gate_mpcp_correction_get(uint32_t *drx_plid_gate_mpcp_correction)
{
    uint32_t reg_xxv_epn_plid_gate_mpcp_correction=0;

#ifdef VALIDATE_PARMS
    if(!drx_plid_gate_mpcp_correction)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_PLID_GATE_MPCP_CORRECTION, reg_xxv_epn_plid_gate_mpcp_correction);

    *drx_plid_gate_mpcp_correction = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_PLID_GATE_MPCP_CORRECTION, DRX_PLID_GATE_MPCP_CORRECTION, reg_xxv_epn_plid_gate_mpcp_correction);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_plid_gate_mpcp_time_set(uint32_t drx_plid_gate_mpcp_time)
{
    uint32_t reg_xxv_epn_plid_gate_mpcp_time=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_plid_gate_mpcp_time = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_PLID_GATE_MPCP_TIME, DRX_PLID_GATE_MPCP_TIME, reg_xxv_epn_plid_gate_mpcp_time, drx_plid_gate_mpcp_time);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_PLID_GATE_MPCP_TIME, reg_xxv_epn_plid_gate_mpcp_time);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_plid_gate_mpcp_time_get(uint32_t *drx_plid_gate_mpcp_time)
{
    uint32_t reg_xxv_epn_plid_gate_mpcp_time=0;

#ifdef VALIDATE_PARMS
    if(!drx_plid_gate_mpcp_time)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_PLID_GATE_MPCP_TIME, reg_xxv_epn_plid_gate_mpcp_time);

    *drx_plid_gate_mpcp_time = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_PLID_GATE_MPCP_TIME, DRX_PLID_GATE_MPCP_TIME, reg_xxv_epn_plid_gate_mpcp_time);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dn_ts_offset_lo_set(uint32_t cfg_down_ts_offset_lo)
{
    uint32_t reg_xxv_epn_dn_ts_offset_lo=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_dn_ts_offset_lo = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DN_TS_OFFSET_LO, CFG_DOWN_TS_OFFSET_LO, reg_xxv_epn_dn_ts_offset_lo, cfg_down_ts_offset_lo);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_DN_TS_OFFSET_LO, reg_xxv_epn_dn_ts_offset_lo);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dn_ts_offset_lo_get(uint32_t *cfg_down_ts_offset_lo)
{
    uint32_t reg_xxv_epn_dn_ts_offset_lo=0;

#ifdef VALIDATE_PARMS
    if(!cfg_down_ts_offset_lo)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_DN_TS_OFFSET_LO, reg_xxv_epn_dn_ts_offset_lo);

    *cfg_down_ts_offset_lo = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DN_TS_OFFSET_LO, CFG_DOWN_TS_OFFSET_LO, reg_xxv_epn_dn_ts_offset_lo);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dn_ts_offset_hi_set(uint16_t cfg_down_ts_offset_hi)
{
    uint32_t reg_xxv_epn_dn_ts_offset_hi=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_dn_ts_offset_hi = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DN_TS_OFFSET_HI, CFG_DOWN_TS_OFFSET_HI, reg_xxv_epn_dn_ts_offset_hi, cfg_down_ts_offset_hi);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_DN_TS_OFFSET_HI, reg_xxv_epn_dn_ts_offset_hi);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dn_ts_offset_hi_get(uint16_t *cfg_down_ts_offset_hi)
{
    uint32_t reg_xxv_epn_dn_ts_offset_hi=0;

#ifdef VALIDATE_PARMS
    if(!cfg_down_ts_offset_hi)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_DN_TS_OFFSET_HI, reg_xxv_epn_dn_ts_offset_hi);

    *cfg_down_ts_offset_hi = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DN_TS_OFFSET_HI, CFG_DOWN_TS_OFFSET_HI, reg_xxv_epn_dn_ts_offset_hi);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dn_1588_timestamp_lo_get(uint32_t *dn_1588_ts_lo)
{
    uint32_t reg_xxv_epn_dn_1588_timestamp_lo=0;

#ifdef VALIDATE_PARMS
    if(!dn_1588_ts_lo)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_DN_1588_TIMESTAMP_LO, reg_xxv_epn_dn_1588_timestamp_lo);

    *dn_1588_ts_lo = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DN_1588_TIMESTAMP_LO, DN_1588_TS_LO, reg_xxv_epn_dn_1588_timestamp_lo);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dn_1588_timestamp_hi_get(uint16_t *dn_1588_ts_hi)
{
    uint32_t reg_xxv_epn_dn_1588_timestamp_hi=0;

#ifdef VALIDATE_PARMS
    if(!dn_1588_ts_hi)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_DN_1588_TIMESTAMP_HI, reg_xxv_epn_dn_1588_timestamp_hi);

    *dn_1588_ts_hi = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DN_1588_TIMESTAMP_HI, DN_1588_TS_HI, reg_xxv_epn_dn_1588_timestamp_hi);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_rpt_da_lo_set(uint32_t cfg_epn_rpt_da_lo)
{
    uint32_t reg_xxv_epn_rpt_da_lo=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_rpt_da_lo = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_RPT_DA_LO, CFG_EPN_RPT_DA_LO, reg_xxv_epn_rpt_da_lo, cfg_epn_rpt_da_lo);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_RPT_DA_LO, reg_xxv_epn_rpt_da_lo);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_rpt_da_lo_get(uint32_t *cfg_epn_rpt_da_lo)
{
    uint32_t reg_xxv_epn_rpt_da_lo=0;

#ifdef VALIDATE_PARMS
    if(!cfg_epn_rpt_da_lo)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_RPT_DA_LO, reg_xxv_epn_rpt_da_lo);

    *cfg_epn_rpt_da_lo = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_RPT_DA_LO, CFG_EPN_RPT_DA_LO, reg_xxv_epn_rpt_da_lo);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_rpt_da_hi_set(uint16_t cfg_epn_rpt_da_hi)
{
    uint32_t reg_xxv_epn_rpt_da_hi=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_rpt_da_hi = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_RPT_DA_HI, CFG_EPN_RPT_DA_HI, reg_xxv_epn_rpt_da_hi, cfg_epn_rpt_da_hi);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_RPT_DA_HI, reg_xxv_epn_rpt_da_hi);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_rpt_da_hi_get(uint16_t *cfg_epn_rpt_da_hi)
{
    uint32_t reg_xxv_epn_rpt_da_hi=0;

#ifdef VALIDATE_PARMS
    if(!cfg_epn_rpt_da_hi)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_RPT_DA_HI, reg_xxv_epn_rpt_da_hi);

    *cfg_epn_rpt_da_hi = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_RPT_DA_HI, CFG_EPN_RPT_DA_HI, reg_xxv_epn_rpt_da_hi);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_rpt_sa_lo_set(uint32_t cfg_epn_rpt_sa_lo)
{
    uint32_t reg_xxv_epn_rpt_sa_lo=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_rpt_sa_lo = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_RPT_SA_LO, CFG_EPN_RPT_SA_LO, reg_xxv_epn_rpt_sa_lo, cfg_epn_rpt_sa_lo);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_RPT_SA_LO, reg_xxv_epn_rpt_sa_lo);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_rpt_sa_lo_get(uint32_t *cfg_epn_rpt_sa_lo)
{
    uint32_t reg_xxv_epn_rpt_sa_lo=0;

#ifdef VALIDATE_PARMS
    if(!cfg_epn_rpt_sa_lo)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_RPT_SA_LO, reg_xxv_epn_rpt_sa_lo);

    *cfg_epn_rpt_sa_lo = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_RPT_SA_LO, CFG_EPN_RPT_SA_LO, reg_xxv_epn_rpt_sa_lo);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_rpt_sa_hi_set(uint16_t cfg_epn_rpt_sa_hi)
{
    uint32_t reg_xxv_epn_rpt_sa_hi=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_rpt_sa_hi = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_RPT_SA_HI, CFG_EPN_RPT_SA_HI, reg_xxv_epn_rpt_sa_hi, cfg_epn_rpt_sa_hi);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_RPT_SA_HI, reg_xxv_epn_rpt_sa_hi);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_rpt_sa_hi_get(uint16_t *cfg_epn_rpt_sa_hi)
{
    uint32_t reg_xxv_epn_rpt_sa_hi=0;

#ifdef VALIDATE_PARMS
    if(!cfg_epn_rpt_sa_hi)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_RPT_SA_HI, reg_xxv_epn_rpt_sa_hi);

    *cfg_epn_rpt_sa_hi = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_RPT_SA_HI, CFG_EPN_RPT_SA_HI, reg_xxv_epn_rpt_sa_hi);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_discovery_gates_processed_set(uint32_t cnt_epn_discovery_gates_processed)
{
    uint32_t reg_xxv_epn_cnt_discovery_gates_processed=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_cnt_discovery_gates_processed = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CNT_DISCOVERY_GATES_PROCESSED, CNT_EPN_DISCOVERY_GATES_PROCESSED, reg_xxv_epn_cnt_discovery_gates_processed, cnt_epn_discovery_gates_processed);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CNT_DISCOVERY_GATES_PROCESSED, reg_xxv_epn_cnt_discovery_gates_processed);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_discovery_gates_processed_get(uint32_t *cnt_epn_discovery_gates_processed)
{
    uint32_t reg_xxv_epn_cnt_discovery_gates_processed=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_discovery_gates_processed)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CNT_DISCOVERY_GATES_PROCESSED, reg_xxv_epn_cnt_discovery_gates_processed);

    *cnt_epn_discovery_gates_processed = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CNT_DISCOVERY_GATES_PROCESSED, CNT_EPN_DISCOVERY_GATES_PROCESSED, reg_xxv_epn_cnt_discovery_gates_processed);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_bytes_lower_set(uint32_t cnt_epn_dns_unmapped_bytes_lo)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_bytes_lower=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_cnt_dns_unmapped_bytes_lower = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_BYTES_LOWER, CNT_EPN_DNS_UNMAPPED_BYTES_LO, reg_xxv_epn_cnt_dns_unmapped_bytes_lower, cnt_epn_dns_unmapped_bytes_lo);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_BYTES_LOWER, reg_xxv_epn_cnt_dns_unmapped_bytes_lower);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_bytes_lower_get(uint32_t *cnt_epn_dns_unmapped_bytes_lo)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_bytes_lower=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_unmapped_bytes_lo)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_BYTES_LOWER, reg_xxv_epn_cnt_dns_unmapped_bytes_lower);

    *cnt_epn_dns_unmapped_bytes_lo = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_BYTES_LOWER, CNT_EPN_DNS_UNMAPPED_BYTES_LO, reg_xxv_epn_cnt_dns_unmapped_bytes_lower);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_bytes_shadow_set(uint16_t cnt_epn_dns_unmapped_bytes_shadow)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_bytes_shadow=0;

#ifdef VALIDATE_PARMS
    if((cnt_epn_dns_unmapped_bytes_shadow >= _10BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_cnt_dns_unmapped_bytes_shadow = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_BYTES_SHADOW, CNT_EPN_DNS_UNMAPPED_BYTES_SHADOW, reg_xxv_epn_cnt_dns_unmapped_bytes_shadow, cnt_epn_dns_unmapped_bytes_shadow);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_BYTES_SHADOW, reg_xxv_epn_cnt_dns_unmapped_bytes_shadow);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_bytes_shadow_get(uint16_t *cnt_epn_dns_unmapped_bytes_shadow)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_bytes_shadow=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_unmapped_bytes_shadow)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_BYTES_SHADOW, reg_xxv_epn_cnt_dns_unmapped_bytes_shadow);

    *cnt_epn_dns_unmapped_bytes_shadow = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_BYTES_SHADOW, CNT_EPN_DNS_UNMAPPED_BYTES_SHADOW, reg_xxv_epn_cnt_dns_unmapped_bytes_shadow);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_bytes_upper_get(uint16_t *cnt_epn_dns_unmapped_bytes_hi)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_bytes_upper=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_unmapped_bytes_hi)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_BYTES_UPPER, reg_xxv_epn_cnt_dns_unmapped_bytes_upper);

    *cnt_epn_dns_unmapped_bytes_hi = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_BYTES_UPPER, CNT_EPN_DNS_UNMAPPED_BYTES_HI, reg_xxv_epn_cnt_dns_unmapped_bytes_upper);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_packets_set(uint32_t cnt_epn_dns_unmapped_packets)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_packets=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_cnt_dns_unmapped_packets = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_PACKETS, CNT_EPN_DNS_UNMAPPED_PACKETS, reg_xxv_epn_cnt_dns_unmapped_packets, cnt_epn_dns_unmapped_packets);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_PACKETS, reg_xxv_epn_cnt_dns_unmapped_packets);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_packets_get(uint32_t *cnt_epn_dns_unmapped_packets)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_packets=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_unmapped_packets)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_PACKETS, reg_xxv_epn_cnt_dns_unmapped_packets);

    *cnt_epn_dns_unmapped_packets = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_PACKETS, CNT_EPN_DNS_UNMAPPED_PACKETS, reg_xxv_epn_cnt_dns_unmapped_packets);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_fcs_errors_set(uint32_t cnt_epn_dns_unmapped_fcs_errors)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_fcs_errors=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_cnt_dns_unmapped_fcs_errors = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_FCS_ERRORS, CNT_EPN_DNS_UNMAPPED_FCS_ERRORS, reg_xxv_epn_cnt_dns_unmapped_fcs_errors, cnt_epn_dns_unmapped_fcs_errors);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_FCS_ERRORS, reg_xxv_epn_cnt_dns_unmapped_fcs_errors);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_fcs_errors_get(uint32_t *cnt_epn_dns_unmapped_fcs_errors)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_fcs_errors=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_unmapped_fcs_errors)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_FCS_ERRORS, reg_xxv_epn_cnt_dns_unmapped_fcs_errors);

    *cnt_epn_dns_unmapped_fcs_errors = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_FCS_ERRORS, CNT_EPN_DNS_UNMAPPED_FCS_ERRORS, reg_xxv_epn_cnt_dns_unmapped_fcs_errors);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_gates_set(uint32_t cnt_epn_dns_unmapped_gates)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_gates=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_cnt_dns_unmapped_gates = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_GATES, CNT_EPN_DNS_UNMAPPED_GATES, reg_xxv_epn_cnt_dns_unmapped_gates, cnt_epn_dns_unmapped_gates);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_GATES, reg_xxv_epn_cnt_dns_unmapped_gates);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_gates_get(uint32_t *cnt_epn_dns_unmapped_gates)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_gates=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_unmapped_gates)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_GATES, reg_xxv_epn_cnt_dns_unmapped_gates);

    *cnt_epn_dns_unmapped_gates = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_GATES, CNT_EPN_DNS_UNMAPPED_GATES, reg_xxv_epn_cnt_dns_unmapped_gates);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_oversize_set(uint32_t cnt_epn_dns_unmapped_oversize)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_oversize=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_cnt_dns_unmapped_oversize = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_OVERSIZE, CNT_EPN_DNS_UNMAPPED_OVERSIZE, reg_xxv_epn_cnt_dns_unmapped_oversize, cnt_epn_dns_unmapped_oversize);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_OVERSIZE, reg_xxv_epn_cnt_dns_unmapped_oversize);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_oversize_get(uint32_t *cnt_epn_dns_unmapped_oversize)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_oversize=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_unmapped_oversize)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_OVERSIZE, reg_xxv_epn_cnt_dns_unmapped_oversize);

    *cnt_epn_dns_unmapped_oversize = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_OVERSIZE, CNT_EPN_DNS_UNMAPPED_OVERSIZE, reg_xxv_epn_cnt_dns_unmapped_oversize);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_runts_set(uint32_t cnt_epn_dns_unmapped_runts)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_runts=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_cnt_dns_unmapped_runts = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_RUNTS, CNT_EPN_DNS_UNMAPPED_RUNTS, reg_xxv_epn_cnt_dns_unmapped_runts, cnt_epn_dns_unmapped_runts);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_RUNTS, reg_xxv_epn_cnt_dns_unmapped_runts);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_runts_get(uint32_t *cnt_epn_dns_unmapped_runts)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_runts=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_unmapped_runts)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_RUNTS, reg_xxv_epn_cnt_dns_unmapped_runts);

    *cnt_epn_dns_unmapped_runts = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_RUNTS, CNT_EPN_DNS_UNMAPPED_RUNTS, reg_xxv_epn_cnt_dns_unmapped_runts);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_oam_set(uint32_t cnt_epn_dns_unmapped_oam)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_oam=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_cnt_dns_unmapped_oam = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_OAM, CNT_EPN_DNS_UNMAPPED_OAM, reg_xxv_epn_cnt_dns_unmapped_oam, cnt_epn_dns_unmapped_oam);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_OAM, reg_xxv_epn_cnt_dns_unmapped_oam);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_oam_get(uint32_t *cnt_epn_dns_unmapped_oam)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_oam=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_unmapped_oam)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_OAM, reg_xxv_epn_cnt_dns_unmapped_oam);

    *cnt_epn_dns_unmapped_oam = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_OAM, CNT_EPN_DNS_UNMAPPED_OAM, reg_xxv_epn_cnt_dns_unmapped_oam);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_64_set(uint32_t cnt_epn_dns_unmapped_64)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_64=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_cnt_dns_unmapped_64 = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_64, CNT_EPN_DNS_UNMAPPED_64, reg_xxv_epn_cnt_dns_unmapped_64, cnt_epn_dns_unmapped_64);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_64, reg_xxv_epn_cnt_dns_unmapped_64);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_64_get(uint32_t *cnt_epn_dns_unmapped_64)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_64=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_unmapped_64)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_64, reg_xxv_epn_cnt_dns_unmapped_64);

    *cnt_epn_dns_unmapped_64 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_64, CNT_EPN_DNS_UNMAPPED_64, reg_xxv_epn_cnt_dns_unmapped_64);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_65_127_set(uint32_t cnt_epn_dns_unmapped_65_127)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_65_127=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_cnt_dns_unmapped_65_127 = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_65_127, CNT_EPN_DNS_UNMAPPED_65_127, reg_xxv_epn_cnt_dns_unmapped_65_127, cnt_epn_dns_unmapped_65_127);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_65_127, reg_xxv_epn_cnt_dns_unmapped_65_127);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_65_127_get(uint32_t *cnt_epn_dns_unmapped_65_127)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_65_127=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_unmapped_65_127)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_65_127, reg_xxv_epn_cnt_dns_unmapped_65_127);

    *cnt_epn_dns_unmapped_65_127 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_65_127, CNT_EPN_DNS_UNMAPPED_65_127, reg_xxv_epn_cnt_dns_unmapped_65_127);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_128_255_set(uint32_t cnt_epn_dns_unmapped_128_255)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_128_255=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_cnt_dns_unmapped_128_255 = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_128_255, CNT_EPN_DNS_UNMAPPED_128_255, reg_xxv_epn_cnt_dns_unmapped_128_255, cnt_epn_dns_unmapped_128_255);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_128_255, reg_xxv_epn_cnt_dns_unmapped_128_255);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_128_255_get(uint32_t *cnt_epn_dns_unmapped_128_255)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_128_255=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_unmapped_128_255)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_128_255, reg_xxv_epn_cnt_dns_unmapped_128_255);

    *cnt_epn_dns_unmapped_128_255 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_128_255, CNT_EPN_DNS_UNMAPPED_128_255, reg_xxv_epn_cnt_dns_unmapped_128_255);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_256_511_set(uint32_t cnt_epn_dns_unmapped_256_511)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_256_511=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_cnt_dns_unmapped_256_511 = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_256_511, CNT_EPN_DNS_UNMAPPED_256_511, reg_xxv_epn_cnt_dns_unmapped_256_511, cnt_epn_dns_unmapped_256_511);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_256_511, reg_xxv_epn_cnt_dns_unmapped_256_511);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_256_511_get(uint32_t *cnt_epn_dns_unmapped_256_511)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_256_511=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_unmapped_256_511)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_256_511, reg_xxv_epn_cnt_dns_unmapped_256_511);

    *cnt_epn_dns_unmapped_256_511 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_256_511, CNT_EPN_DNS_UNMAPPED_256_511, reg_xxv_epn_cnt_dns_unmapped_256_511);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_512_1023_set(uint32_t cnt_epn_dns_unmapped_512_1023)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_512_1023=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_cnt_dns_unmapped_512_1023 = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_512_1023, CNT_EPN_DNS_UNMAPPED_512_1023, reg_xxv_epn_cnt_dns_unmapped_512_1023, cnt_epn_dns_unmapped_512_1023);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_512_1023, reg_xxv_epn_cnt_dns_unmapped_512_1023);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_512_1023_get(uint32_t *cnt_epn_dns_unmapped_512_1023)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_512_1023=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_unmapped_512_1023)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_512_1023, reg_xxv_epn_cnt_dns_unmapped_512_1023);

    *cnt_epn_dns_unmapped_512_1023 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_512_1023, CNT_EPN_DNS_UNMAPPED_512_1023, reg_xxv_epn_cnt_dns_unmapped_512_1023);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_1024_2047_set(uint32_t cnt_epn_dns_unmapped_1024_2047)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_1024_2047=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_cnt_dns_unmapped_1024_2047 = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_1024_2047, CNT_EPN_DNS_UNMAPPED_1024_2047, reg_xxv_epn_cnt_dns_unmapped_1024_2047, cnt_epn_dns_unmapped_1024_2047);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_1024_2047, reg_xxv_epn_cnt_dns_unmapped_1024_2047);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_1024_2047_get(uint32_t *cnt_epn_dns_unmapped_1024_2047)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_1024_2047=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_unmapped_1024_2047)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_1024_2047, reg_xxv_epn_cnt_dns_unmapped_1024_2047);

    *cnt_epn_dns_unmapped_1024_2047 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_1024_2047, CNT_EPN_DNS_UNMAPPED_1024_2047, reg_xxv_epn_cnt_dns_unmapped_1024_2047);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_2048_4095_set(uint32_t cnt_epn_dns_unmapped_2048_4095)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_2048_4095=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_cnt_dns_unmapped_2048_4095 = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_2048_4095, CNT_EPN_DNS_UNMAPPED_2048_4095, reg_xxv_epn_cnt_dns_unmapped_2048_4095, cnt_epn_dns_unmapped_2048_4095);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_2048_4095, reg_xxv_epn_cnt_dns_unmapped_2048_4095);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_2048_4095_get(uint32_t *cnt_epn_dns_unmapped_2048_4095)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_2048_4095=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_unmapped_2048_4095)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_2048_4095, reg_xxv_epn_cnt_dns_unmapped_2048_4095);

    *cnt_epn_dns_unmapped_2048_4095 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_2048_4095, CNT_EPN_DNS_UNMAPPED_2048_4095, reg_xxv_epn_cnt_dns_unmapped_2048_4095);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_4096_8191_set(uint32_t cnt_epn_dns_unmapped_4096_8191)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_4096_8191=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_cnt_dns_unmapped_4096_8191 = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_4096_8191, CNT_EPN_DNS_UNMAPPED_4096_8191, reg_xxv_epn_cnt_dns_unmapped_4096_8191, cnt_epn_dns_unmapped_4096_8191);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_4096_8191, reg_xxv_epn_cnt_dns_unmapped_4096_8191);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_4096_8191_get(uint32_t *cnt_epn_dns_unmapped_4096_8191)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_4096_8191=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_unmapped_4096_8191)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_4096_8191, reg_xxv_epn_cnt_dns_unmapped_4096_8191);

    *cnt_epn_dns_unmapped_4096_8191 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_4096_8191, CNT_EPN_DNS_UNMAPPED_4096_8191, reg_xxv_epn_cnt_dns_unmapped_4096_8191);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_above_8191_set(uint32_t cnt_epn_dns_unmapped_above_8191)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_above_8191=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_cnt_dns_unmapped_above_8191 = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_ABOVE_8191, CNT_EPN_DNS_UNMAPPED_ABOVE_8191, reg_xxv_epn_cnt_dns_unmapped_above_8191, cnt_epn_dns_unmapped_above_8191);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_ABOVE_8191, reg_xxv_epn_cnt_dns_unmapped_above_8191);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_above_8191_get(uint32_t *cnt_epn_dns_unmapped_above_8191)
{
    uint32_t reg_xxv_epn_cnt_dns_unmapped_above_8191=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_unmapped_above_8191)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_ABOVE_8191, reg_xxv_epn_cnt_dns_unmapped_above_8191);

    *cnt_epn_dns_unmapped_above_8191 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_ABOVE_8191, CNT_EPN_DNS_UNMAPPED_ABOVE_8191, reg_xxv_epn_cnt_dns_unmapped_above_8191);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_ups_bursts_set(uint32_t cnt_epn_ups_bursts)
{
    uint32_t reg_xxv_epn_cnt_ups_bursts=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_cnt_ups_bursts = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CNT_UPS_BURSTS, CNT_EPN_UPS_BURSTS, reg_xxv_epn_cnt_ups_bursts, cnt_epn_ups_bursts);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CNT_UPS_BURSTS, reg_xxv_epn_cnt_ups_bursts);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_ups_bursts_get(uint32_t *cnt_epn_ups_bursts)
{
    uint32_t reg_xxv_epn_cnt_ups_bursts=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_ups_bursts)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CNT_UPS_BURSTS, reg_xxv_epn_cnt_ups_bursts);

    *cnt_epn_ups_bursts = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CNT_UPS_BURSTS, CNT_EPN_UPS_BURSTS, reg_xxv_epn_cnt_ups_bursts);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_ups_reports_set(uint32_t cnt_epn_ups_reports)
{
    uint32_t reg_xxv_epn_cnt_ups_reports=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_cnt_ups_reports = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CNT_UPS_REPORTS, CNT_EPN_UPS_REPORTS, reg_xxv_epn_cnt_ups_reports, cnt_epn_ups_reports);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CNT_UPS_REPORTS, reg_xxv_epn_cnt_ups_reports);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_ups_reports_get(uint32_t *cnt_epn_ups_reports)
{
    uint32_t reg_xxv_epn_cnt_ups_reports=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_ups_reports)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CNT_UPS_REPORTS, reg_xxv_epn_cnt_ups_reports);

    *cnt_epn_ups_reports = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CNT_UPS_REPORTS, CNT_EPN_UPS_REPORTS, reg_xxv_epn_cnt_ups_reports);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_ups_oam_set(uint32_t cnt_epn_ups_oam)
{
    uint32_t reg_xxv_epn_cnt_ups_oam=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_cnt_ups_oam = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CNT_UPS_OAM, CNT_EPN_UPS_OAM, reg_xxv_epn_cnt_ups_oam, cnt_epn_ups_oam);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CNT_UPS_OAM, reg_xxv_epn_cnt_ups_oam);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cnt_ups_oam_get(uint32_t *cnt_epn_ups_oam)
{
    uint32_t reg_xxv_epn_cnt_ups_oam=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_ups_oam)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CNT_UPS_OAM, reg_xxv_epn_cnt_ups_oam);

    *cnt_epn_ups_oam = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CNT_UPS_OAM, CNT_EPN_UPS_OAM, reg_xxv_epn_cnt_ups_oam);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_xxvif_events_int_set(uint32_t epn_xxvif_events)
{
    uint32_t reg_xxv_epn_xxvif_events_int=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_xxvif_events_int = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_XXVIF_EVENTS_INT, EPN_XXVIF_EVENTS, reg_xxv_epn_xxvif_events_int, epn_xxvif_events);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_XXVIF_EVENTS_INT, reg_xxv_epn_xxvif_events_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_xxvif_events_int_get(uint32_t *epn_xxvif_events)
{
    uint32_t reg_xxv_epn_xxvif_events_int=0;

#ifdef VALIDATE_PARMS
    if(!epn_xxvif_events)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_XXVIF_EVENTS_INT, reg_xxv_epn_xxvif_events_int);

    *epn_xxvif_events = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_XXVIF_EVENTS_INT, EPN_XXVIF_EVENTS, reg_xxv_epn_xxvif_events_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_xxvif_events_int_mask_set(uint32_t epn_xxvif_events_int_mask)
{
    uint32_t reg_xxv_epn_xxvif_events_int_mask=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_xxvif_events_int_mask = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_XXVIF_EVENTS_INT_MASK, EPN_XXVIF_EVENTS_INT_MASK, reg_xxv_epn_xxvif_events_int_mask, epn_xxvif_events_int_mask);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_XXVIF_EVENTS_INT_MASK, reg_xxv_epn_xxvif_events_int_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_xxvif_events_int_mask_get(uint32_t *epn_xxvif_events_int_mask)
{
    uint32_t reg_xxv_epn_xxvif_events_int_mask=0;

#ifdef VALIDATE_PARMS
    if(!epn_xxvif_events_int_mask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_XXVIF_EVENTS_INT_MASK, reg_xxv_epn_xxvif_events_int_mask);

    *epn_xxvif_events_int_mask = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_XXVIF_EVENTS_INT_MASK, EPN_XXVIF_EVENTS_INT_MASK, reg_xxv_epn_xxvif_events_int_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_xxvif_epn_events_int_set(uint32_t xxvif_epn_events)
{
    uint32_t reg_xxv_xxvif_epn_events_int=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_xxvif_epn_events_int = RU_FIELD_SET(0, XXV_EPN, XXV_XXVIF_EPN_EVENTS_INT, XXVIF_EPN_EVENTS, reg_xxv_xxvif_epn_events_int, xxvif_epn_events);

    RU_REG_WRITE(0, XXV_EPN, XXV_XXVIF_EPN_EVENTS_INT, reg_xxv_xxvif_epn_events_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_xxvif_epn_events_int_get(uint32_t *xxvif_epn_events)
{
    uint32_t reg_xxv_xxvif_epn_events_int=0;

#ifdef VALIDATE_PARMS
    if(!xxvif_epn_events)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_XXVIF_EPN_EVENTS_INT, reg_xxv_xxvif_epn_events_int);

    *xxvif_epn_events = RU_FIELD_GET(0, XXV_EPN, XXV_XXVIF_EPN_EVENTS_INT, XXVIF_EPN_EVENTS, reg_xxv_xxvif_epn_events_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_xxvif_epn_events_int_mask_set(uint32_t xxvif_epn_events_int_mask)
{
    uint32_t reg_xxv_xxvif_epn_events_int_mask=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_xxvif_epn_events_int_mask = RU_FIELD_SET(0, XXV_EPN, XXV_XXVIF_EPN_EVENTS_INT_MASK, XXVIF_EPN_EVENTS_INT_MASK, reg_xxv_xxvif_epn_events_int_mask, xxvif_epn_events_int_mask);

    RU_REG_WRITE(0, XXV_EPN, XXV_XXVIF_EPN_EVENTS_INT_MASK, reg_xxv_xxvif_epn_events_int_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_xxvif_epn_events_int_mask_get(uint32_t *xxvif_epn_events_int_mask)
{
    uint32_t reg_xxv_xxvif_epn_events_int_mask=0;

#ifdef VALIDATE_PARMS
    if(!xxvif_epn_events_int_mask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_XXVIF_EPN_EVENTS_INT_MASK, reg_xxv_xxvif_epn_events_int_mask);

    *xxvif_epn_events_int_mask = RU_FIELD_GET(0, XXV_EPN, XXV_XXVIF_EPN_EVENTS_INT_MASK, XXVIF_EPN_EVENTS_INT_MASK, reg_xxv_xxvif_epn_events_int_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_drx_gnt_states_int_set(uint8_t drx_gnt_states)
{
    uint32_t reg_xxv_drx_gnt_states_int=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_drx_gnt_states_int = RU_FIELD_SET(0, XXV_EPN, XXV_DRX_GNT_STATES_INT, DRX_GNT_STATES, reg_xxv_drx_gnt_states_int, drx_gnt_states);

    RU_REG_WRITE(0, XXV_EPN, XXV_DRX_GNT_STATES_INT, reg_xxv_drx_gnt_states_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_drx_gnt_states_int_get(uint8_t *drx_gnt_states)
{
    uint32_t reg_xxv_drx_gnt_states_int=0;

#ifdef VALIDATE_PARMS
    if(!drx_gnt_states)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_DRX_GNT_STATES_INT, reg_xxv_drx_gnt_states_int);

    *drx_gnt_states = RU_FIELD_GET(0, XXV_EPN, XXV_DRX_GNT_STATES_INT, DRX_GNT_STATES, reg_xxv_drx_gnt_states_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_drx_gnt_states_int_mask_set(uint8_t drx_gnt_states_int_mask)
{
    uint32_t reg_xxv_drx_gnt_states_int_mask=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_drx_gnt_states_int_mask = RU_FIELD_SET(0, XXV_EPN, XXV_DRX_GNT_STATES_INT_MASK, DRX_GNT_STATES_INT_MASK, reg_xxv_drx_gnt_states_int_mask, drx_gnt_states_int_mask);

    RU_REG_WRITE(0, XXV_EPN, XXV_DRX_GNT_STATES_INT_MASK, reg_xxv_drx_gnt_states_int_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_drx_gnt_states_int_mask_get(uint8_t *drx_gnt_states_int_mask)
{
    uint32_t reg_xxv_drx_gnt_states_int_mask=0;

#ifdef VALIDATE_PARMS
    if(!drx_gnt_states_int_mask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_DRX_GNT_STATES_INT_MASK, reg_xxv_drx_gnt_states_int_mask);

    *drx_gnt_states_int_mask = RU_FIELD_GET(0, XXV_EPN, XXV_DRX_GNT_STATES_INT_MASK, DRX_GNT_STATES_INT_MASK, reg_xxv_drx_gnt_states_int_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_drx_states_int_set(uint16_t drx_states)
{
    uint32_t reg_xxv_drx_states_int=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_drx_states_int = RU_FIELD_SET(0, XXV_EPN, XXV_DRX_STATES_INT, DRX_STATES, reg_xxv_drx_states_int, drx_states);

    RU_REG_WRITE(0, XXV_EPN, XXV_DRX_STATES_INT, reg_xxv_drx_states_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_drx_states_int_get(uint16_t *drx_states)
{
    uint32_t reg_xxv_drx_states_int=0;

#ifdef VALIDATE_PARMS
    if(!drx_states)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_DRX_STATES_INT, reg_xxv_drx_states_int);

    *drx_states = RU_FIELD_GET(0, XXV_EPN, XXV_DRX_STATES_INT, DRX_STATES, reg_xxv_drx_states_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_drx_states_int_mask_set(uint16_t drx_states_int_mask)
{
    uint32_t reg_xxv_drx_states_int_mask=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_drx_states_int_mask = RU_FIELD_SET(0, XXV_EPN, XXV_DRX_STATES_INT_MASK, DRX_STATES_INT_MASK, reg_xxv_drx_states_int_mask, drx_states_int_mask);

    RU_REG_WRITE(0, XXV_EPN, XXV_DRX_STATES_INT_MASK, reg_xxv_drx_states_int_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_drx_states_int_mask_get(uint16_t *drx_states_int_mask)
{
    uint32_t reg_xxv_drx_states_int_mask=0;

#ifdef VALIDATE_PARMS
    if(!drx_states_int_mask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_DRX_STATES_INT_MASK, reg_xxv_drx_states_int_mask);

    *drx_states_int_mask = RU_FIELD_GET(0, XXV_EPN, XXV_DRX_STATES_INT_MASK, DRX_STATES_INT_MASK, reg_xxv_drx_states_int_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_utx_states_int_set(uint32_t utx_states)
{
    uint32_t reg_xxv_utx_states_int=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_utx_states_int = RU_FIELD_SET(0, XXV_EPN, XXV_UTX_STATES_INT, UTX_STATES, reg_xxv_utx_states_int, utx_states);

    RU_REG_WRITE(0, XXV_EPN, XXV_UTX_STATES_INT, reg_xxv_utx_states_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_utx_states_int_get(uint32_t *utx_states)
{
    uint32_t reg_xxv_utx_states_int=0;

#ifdef VALIDATE_PARMS
    if(!utx_states)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_UTX_STATES_INT, reg_xxv_utx_states_int);

    *utx_states = RU_FIELD_GET(0, XXV_EPN, XXV_UTX_STATES_INT, UTX_STATES, reg_xxv_utx_states_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_utx_states_int_mask_set(uint32_t utx_states_int_mask)
{
    uint32_t reg_xxv_utx_states_int_mask=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_utx_states_int_mask = RU_FIELD_SET(0, XXV_EPN, XXV_UTX_STATES_INT_MASK, UTX_STATES_INT_MASK, reg_xxv_utx_states_int_mask, utx_states_int_mask);

    RU_REG_WRITE(0, XXV_EPN, XXV_UTX_STATES_INT_MASK, reg_xxv_utx_states_int_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_utx_states_int_mask_get(uint32_t *utx_states_int_mask)
{
    uint32_t reg_xxv_utx_states_int_mask=0;

#ifdef VALIDATE_PARMS
    if(!utx_states_int_mask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_UTX_STATES_INT_MASK, reg_xxv_utx_states_int_mask);

    *utx_states_int_mask = RU_FIELD_GET(0, XXV_EPN, XXV_UTX_STATES_INT_MASK, UTX_STATES_INT_MASK, reg_xxv_utx_states_int_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cfg_mpcp_time_stamp_corrections_set(bdmf_boolean cfg_ts_corr_disable, bdmf_boolean cfg_inc_ts_corr_disable, uint16_t cfg_max_time_stamp_delta)
{
    uint32_t reg_xxv_epn_cfg_mpcp_time_stamp_corrections=0;

#ifdef VALIDATE_PARMS
    if((cfg_ts_corr_disable >= _1BITS_MAX_VAL_) ||
       (cfg_inc_ts_corr_disable >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_cfg_mpcp_time_stamp_corrections = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS, CFG_TS_CORR_DISABLE, reg_xxv_epn_cfg_mpcp_time_stamp_corrections, cfg_ts_corr_disable);
    reg_xxv_epn_cfg_mpcp_time_stamp_corrections = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS, CFG_INC_TS_CORR_DISABLE, reg_xxv_epn_cfg_mpcp_time_stamp_corrections, cfg_inc_ts_corr_disable);
    reg_xxv_epn_cfg_mpcp_time_stamp_corrections = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS, CFG_MAX_TIME_STAMP_DELTA, reg_xxv_epn_cfg_mpcp_time_stamp_corrections, cfg_max_time_stamp_delta);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS, reg_xxv_epn_cfg_mpcp_time_stamp_corrections);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cfg_mpcp_time_stamp_corrections_get(bdmf_boolean *cfg_ts_corr_disable, bdmf_boolean *cfg_inc_ts_corr_disable, uint16_t *cfg_max_time_stamp_delta)
{
    uint32_t reg_xxv_epn_cfg_mpcp_time_stamp_corrections=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ts_corr_disable || !cfg_inc_ts_corr_disable || !cfg_max_time_stamp_delta)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS, reg_xxv_epn_cfg_mpcp_time_stamp_corrections);

    *cfg_ts_corr_disable = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS, CFG_TS_CORR_DISABLE, reg_xxv_epn_cfg_mpcp_time_stamp_corrections);
    *cfg_inc_ts_corr_disable = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS, CFG_INC_TS_CORR_DISABLE, reg_xxv_epn_cfg_mpcp_time_stamp_corrections);
    *cfg_max_time_stamp_delta = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS, CFG_MAX_TIME_STAMP_DELTA, reg_xxv_epn_cfg_mpcp_time_stamp_corrections);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cfg_mpcp_time_offset_alarm_threshold_set(uint16_t cfg_time_stamp_offset_alarm_threshold)
{
    uint32_t reg_xxv_epn_cfg_mpcp_time_offset_alarm_threshold=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_cfg_mpcp_time_offset_alarm_threshold = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CFG_MPCP_TIME_OFFSET_ALARM_THRESHOLD, CFG_TIME_STAMP_OFFSET_ALARM_THRESHOLD, reg_xxv_epn_cfg_mpcp_time_offset_alarm_threshold, cfg_time_stamp_offset_alarm_threshold);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CFG_MPCP_TIME_OFFSET_ALARM_THRESHOLD, reg_xxv_epn_cfg_mpcp_time_offset_alarm_threshold);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cfg_mpcp_time_offset_alarm_threshold_get(uint16_t *cfg_time_stamp_offset_alarm_threshold)
{
    uint32_t reg_xxv_epn_cfg_mpcp_time_offset_alarm_threshold=0;

#ifdef VALIDATE_PARMS
    if(!cfg_time_stamp_offset_alarm_threshold)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CFG_MPCP_TIME_OFFSET_ALARM_THRESHOLD, reg_xxv_epn_cfg_mpcp_time_offset_alarm_threshold);

    *cfg_time_stamp_offset_alarm_threshold = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CFG_MPCP_TIME_OFFSET_ALARM_THRESHOLD, CFG_TIME_STAMP_OFFSET_ALARM_THRESHOLD, reg_xxv_epn_cfg_mpcp_time_offset_alarm_threshold);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cfg_upstream_per_packet_overhead_set(uint8_t cfg_upstream_per_packet_overhead)
{
    uint32_t reg_xxv_epn_cfg_upstream_per_packet_overhead=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_cfg_upstream_per_packet_overhead = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CFG_UPSTREAM_PER_PACKET_OVERHEAD, CFG_UPSTREAM_PER_PACKET_OVERHEAD, reg_xxv_epn_cfg_upstream_per_packet_overhead, cfg_upstream_per_packet_overhead);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CFG_UPSTREAM_PER_PACKET_OVERHEAD, reg_xxv_epn_cfg_upstream_per_packet_overhead);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cfg_upstream_per_packet_overhead_get(uint8_t *cfg_upstream_per_packet_overhead)
{
    uint32_t reg_xxv_epn_cfg_upstream_per_packet_overhead=0;

#ifdef VALIDATE_PARMS
    if(!cfg_upstream_per_packet_overhead)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CFG_UPSTREAM_PER_PACKET_OVERHEAD, reg_xxv_epn_cfg_upstream_per_packet_overhead);

    *cfg_upstream_per_packet_overhead = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CFG_UPSTREAM_PER_PACKET_OVERHEAD, CFG_UPSTREAM_PER_PACKET_OVERHEAD, reg_xxv_epn_cfg_upstream_per_packet_overhead);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cfg_pause_frame_processing_set(const xxv_epn_xxv_epn_cfg_pause_frame_processing *xxv_epn_cfg_pause_frame_processing)
{
    uint32_t reg_xxv_epn_cfg_pause_frame_processing=0;

#ifdef VALIDATE_PARMS
    if(!xxv_epn_cfg_pause_frame_processing)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xxv_epn_cfg_pause_frame_processing->cfg_tx_pause_force_on >= _1BITS_MAX_VAL_) ||
       (xxv_epn_cfg_pause_frame_processing->cfg_tx_pause_refresh_en >= _1BITS_MAX_VAL_) ||
       (xxv_epn_cfg_pause_frame_processing->cfg_rx_pass_pause_en >= _1BITS_MAX_VAL_) ||
       (xxv_epn_cfg_pause_frame_processing->cfg_rx_pause_en >= _1BITS_MAX_VAL_) ||
       (xxv_epn_cfg_pause_frame_processing->cfg_tx_pause_en_ext >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_cfg_pause_frame_processing = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CFG_PAUSE_FRAME_PROCESSING, CFG_TX_PAUSE_FORCE_ON, reg_xxv_epn_cfg_pause_frame_processing, xxv_epn_cfg_pause_frame_processing->cfg_tx_pause_force_on);
    reg_xxv_epn_cfg_pause_frame_processing = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CFG_PAUSE_FRAME_PROCESSING, CFG_TX_PAUSE_REFRESH_EN, reg_xxv_epn_cfg_pause_frame_processing, xxv_epn_cfg_pause_frame_processing->cfg_tx_pause_refresh_en);
    reg_xxv_epn_cfg_pause_frame_processing = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CFG_PAUSE_FRAME_PROCESSING, CFG_RX_PASS_PAUSE_EN, reg_xxv_epn_cfg_pause_frame_processing, xxv_epn_cfg_pause_frame_processing->cfg_rx_pass_pause_en);
    reg_xxv_epn_cfg_pause_frame_processing = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CFG_PAUSE_FRAME_PROCESSING, CFG_RX_PAUSE_EN, reg_xxv_epn_cfg_pause_frame_processing, xxv_epn_cfg_pause_frame_processing->cfg_rx_pause_en);
    reg_xxv_epn_cfg_pause_frame_processing = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CFG_PAUSE_FRAME_PROCESSING, CFG_TX_PAUSE_EN_EXT, reg_xxv_epn_cfg_pause_frame_processing, xxv_epn_cfg_pause_frame_processing->cfg_tx_pause_en_ext);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CFG_PAUSE_FRAME_PROCESSING, reg_xxv_epn_cfg_pause_frame_processing);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cfg_pause_frame_processing_get(xxv_epn_xxv_epn_cfg_pause_frame_processing *xxv_epn_cfg_pause_frame_processing)
{
    uint32_t reg_xxv_epn_cfg_pause_frame_processing=0;

#ifdef VALIDATE_PARMS
    if(!xxv_epn_cfg_pause_frame_processing)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CFG_PAUSE_FRAME_PROCESSING, reg_xxv_epn_cfg_pause_frame_processing);

    xxv_epn_cfg_pause_frame_processing->cfg_tx_pause_force_on = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CFG_PAUSE_FRAME_PROCESSING, CFG_TX_PAUSE_FORCE_ON, reg_xxv_epn_cfg_pause_frame_processing);
    xxv_epn_cfg_pause_frame_processing->cfg_tx_pause_refresh_en = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CFG_PAUSE_FRAME_PROCESSING, CFG_TX_PAUSE_REFRESH_EN, reg_xxv_epn_cfg_pause_frame_processing);
    xxv_epn_cfg_pause_frame_processing->cfg_rx_pass_pause_en = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CFG_PAUSE_FRAME_PROCESSING, CFG_RX_PASS_PAUSE_EN, reg_xxv_epn_cfg_pause_frame_processing);
    xxv_epn_cfg_pause_frame_processing->cfg_rx_pause_en = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CFG_PAUSE_FRAME_PROCESSING, CFG_RX_PAUSE_EN, reg_xxv_epn_cfg_pause_frame_processing);
    xxv_epn_cfg_pause_frame_processing->cfg_tx_pause_en_ext = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CFG_PAUSE_FRAME_PROCESSING, CFG_TX_PAUSE_EN_EXT, reg_xxv_epn_cfg_pause_frame_processing);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cfg_tx_pause_time_set(uint16_t cfg_tx_pause_time)
{
    uint32_t reg_xxv_epn_cfg_tx_pause_time=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_cfg_tx_pause_time = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CFG_TX_PAUSE_TIME, CFG_TX_PAUSE_TIME, reg_xxv_epn_cfg_tx_pause_time, cfg_tx_pause_time);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CFG_TX_PAUSE_TIME, reg_xxv_epn_cfg_tx_pause_time);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cfg_tx_pause_time_get(uint16_t *cfg_tx_pause_time)
{
    uint32_t reg_xxv_epn_cfg_tx_pause_time=0;

#ifdef VALIDATE_PARMS
    if(!cfg_tx_pause_time)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CFG_TX_PAUSE_TIME, reg_xxv_epn_cfg_tx_pause_time);

    *cfg_tx_pause_time = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CFG_TX_PAUSE_TIME, CFG_TX_PAUSE_TIME, reg_xxv_epn_cfg_tx_pause_time);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cfg_tx_pause_refresh_time_set(uint32_t cfg_tx_pause_refresh_time)
{
    uint32_t reg_xxv_epn_cfg_tx_pause_refresh_time=0;

#ifdef VALIDATE_PARMS
    if((cfg_tx_pause_refresh_time >= _24BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_cfg_tx_pause_refresh_time = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CFG_TX_PAUSE_REFRESH_TIME, CFG_TX_PAUSE_REFRESH_TIME, reg_xxv_epn_cfg_tx_pause_refresh_time, cfg_tx_pause_refresh_time);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CFG_TX_PAUSE_REFRESH_TIME, reg_xxv_epn_cfg_tx_pause_refresh_time);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cfg_tx_pause_refresh_time_get(uint32_t *cfg_tx_pause_refresh_time)
{
    uint32_t reg_xxv_epn_cfg_tx_pause_refresh_time=0;

#ifdef VALIDATE_PARMS
    if(!cfg_tx_pause_refresh_time)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CFG_TX_PAUSE_REFRESH_TIME, reg_xxv_epn_cfg_tx_pause_refresh_time);

    *cfg_tx_pause_refresh_time = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CFG_TX_PAUSE_REFRESH_TIME, CFG_TX_PAUSE_REFRESH_TIME, reg_xxv_epn_cfg_tx_pause_refresh_time);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cfg_pfc_frame_processing_set(const xxv_epn_xxv_epn_cfg_pfc_frame_processing *xxv_epn_cfg_pfc_frame_processing)
{
    uint32_t reg_xxv_epn_cfg_pfc_frame_processing=0;

#ifdef VALIDATE_PARMS
    if(!xxv_epn_cfg_pfc_frame_processing)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xxv_epn_cfg_pfc_frame_processing->cfg_rx_pfc_force_xon >= _1BITS_MAX_VAL_) ||
       (xxv_epn_cfg_pfc_frame_processing->cfg_tx_pfc_refresh_en >= _1BITS_MAX_VAL_) ||
       (xxv_epn_cfg_pfc_frame_processing->cfg_rx_pass_pfc_en >= _1BITS_MAX_VAL_) ||
       (xxv_epn_cfg_pfc_frame_processing->cfg_rx_pfc_en >= _1BITS_MAX_VAL_) ||
       (xxv_epn_cfg_pfc_frame_processing->cfg_tx_pfc_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_cfg_pfc_frame_processing = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CFG_PFC_FRAME_PROCESSING, CFG_RX_PFC_FORCE_XON, reg_xxv_epn_cfg_pfc_frame_processing, xxv_epn_cfg_pfc_frame_processing->cfg_rx_pfc_force_xon);
    reg_xxv_epn_cfg_pfc_frame_processing = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CFG_PFC_FRAME_PROCESSING, CFG_TX_PFC_REFRESH_EN, reg_xxv_epn_cfg_pfc_frame_processing, xxv_epn_cfg_pfc_frame_processing->cfg_tx_pfc_refresh_en);
    reg_xxv_epn_cfg_pfc_frame_processing = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CFG_PFC_FRAME_PROCESSING, CFG_RX_PASS_PFC_EN, reg_xxv_epn_cfg_pfc_frame_processing, xxv_epn_cfg_pfc_frame_processing->cfg_rx_pass_pfc_en);
    reg_xxv_epn_cfg_pfc_frame_processing = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CFG_PFC_FRAME_PROCESSING, CFG_RX_PFC_EN, reg_xxv_epn_cfg_pfc_frame_processing, xxv_epn_cfg_pfc_frame_processing->cfg_rx_pfc_en);
    reg_xxv_epn_cfg_pfc_frame_processing = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CFG_PFC_FRAME_PROCESSING, CFG_TX_PFC_EN, reg_xxv_epn_cfg_pfc_frame_processing, xxv_epn_cfg_pfc_frame_processing->cfg_tx_pfc_en);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CFG_PFC_FRAME_PROCESSING, reg_xxv_epn_cfg_pfc_frame_processing);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cfg_pfc_frame_processing_get(xxv_epn_xxv_epn_cfg_pfc_frame_processing *xxv_epn_cfg_pfc_frame_processing)
{
    uint32_t reg_xxv_epn_cfg_pfc_frame_processing=0;

#ifdef VALIDATE_PARMS
    if(!xxv_epn_cfg_pfc_frame_processing)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CFG_PFC_FRAME_PROCESSING, reg_xxv_epn_cfg_pfc_frame_processing);

    xxv_epn_cfg_pfc_frame_processing->cfg_rx_pfc_force_xon = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CFG_PFC_FRAME_PROCESSING, CFG_RX_PFC_FORCE_XON, reg_xxv_epn_cfg_pfc_frame_processing);
    xxv_epn_cfg_pfc_frame_processing->cfg_tx_pfc_refresh_en = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CFG_PFC_FRAME_PROCESSING, CFG_TX_PFC_REFRESH_EN, reg_xxv_epn_cfg_pfc_frame_processing);
    xxv_epn_cfg_pfc_frame_processing->cfg_rx_pass_pfc_en = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CFG_PFC_FRAME_PROCESSING, CFG_RX_PASS_PFC_EN, reg_xxv_epn_cfg_pfc_frame_processing);
    xxv_epn_cfg_pfc_frame_processing->cfg_rx_pfc_en = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CFG_PFC_FRAME_PROCESSING, CFG_RX_PFC_EN, reg_xxv_epn_cfg_pfc_frame_processing);
    xxv_epn_cfg_pfc_frame_processing->cfg_tx_pfc_en = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CFG_PFC_FRAME_PROCESSING, CFG_TX_PFC_EN, reg_xxv_epn_cfg_pfc_frame_processing);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cfg_tx_pfc_xoff_time_set(uint16_t cfg_tx_pfc_xoff_time)
{
    uint32_t reg_xxv_epn_cfg_tx_pfc_xoff_time=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_cfg_tx_pfc_xoff_time = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CFG_TX_PFC_XOFF_TIME, CFG_TX_PFC_XOFF_TIME, reg_xxv_epn_cfg_tx_pfc_xoff_time, cfg_tx_pfc_xoff_time);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CFG_TX_PFC_XOFF_TIME, reg_xxv_epn_cfg_tx_pfc_xoff_time);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cfg_tx_pfc_xoff_time_get(uint16_t *cfg_tx_pfc_xoff_time)
{
    uint32_t reg_xxv_epn_cfg_tx_pfc_xoff_time=0;

#ifdef VALIDATE_PARMS
    if(!cfg_tx_pfc_xoff_time)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CFG_TX_PFC_XOFF_TIME, reg_xxv_epn_cfg_tx_pfc_xoff_time);

    *cfg_tx_pfc_xoff_time = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CFG_TX_PFC_XOFF_TIME, CFG_TX_PFC_XOFF_TIME, reg_xxv_epn_cfg_tx_pfc_xoff_time);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cfg_tx_pfc_refresh_time_set(uint32_t cfg_tx_pfc_refresh_time)
{
    uint32_t reg_xxv_epn_cfg_tx_pfc_refresh_time=0;

#ifdef VALIDATE_PARMS
    if((cfg_tx_pfc_refresh_time >= _24BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_cfg_tx_pfc_refresh_time = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CFG_TX_PFC_REFRESH_TIME, CFG_TX_PFC_REFRESH_TIME, reg_xxv_epn_cfg_tx_pfc_refresh_time, cfg_tx_pfc_refresh_time);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CFG_TX_PFC_REFRESH_TIME, reg_xxv_epn_cfg_tx_pfc_refresh_time);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_cfg_tx_pfc_refresh_time_get(uint32_t *cfg_tx_pfc_refresh_time)
{
    uint32_t reg_xxv_epn_cfg_tx_pfc_refresh_time=0;

#ifdef VALIDATE_PARMS
    if(!cfg_tx_pfc_refresh_time)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CFG_TX_PFC_REFRESH_TIME, reg_xxv_epn_cfg_tx_pfc_refresh_time);

    *cfg_tx_pfc_refresh_time = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CFG_TX_PFC_REFRESH_TIME, CFG_TX_PFC_REFRESH_TIME, reg_xxv_epn_cfg_tx_pfc_refresh_time);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_rx_mac_ctl_sa_lo_set(uint32_t cfg_rx_mac_ctl_sa_lo)
{
    uint32_t reg_xxv_epn_rx_mac_ctl_sa_lo=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_rx_mac_ctl_sa_lo = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_RX_MAC_CTL_SA_LO, CFG_RX_MAC_CTL_SA_LO, reg_xxv_epn_rx_mac_ctl_sa_lo, cfg_rx_mac_ctl_sa_lo);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_RX_MAC_CTL_SA_LO, reg_xxv_epn_rx_mac_ctl_sa_lo);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_rx_mac_ctl_sa_lo_get(uint32_t *cfg_rx_mac_ctl_sa_lo)
{
    uint32_t reg_xxv_epn_rx_mac_ctl_sa_lo=0;

#ifdef VALIDATE_PARMS
    if(!cfg_rx_mac_ctl_sa_lo)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_RX_MAC_CTL_SA_LO, reg_xxv_epn_rx_mac_ctl_sa_lo);

    *cfg_rx_mac_ctl_sa_lo = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_RX_MAC_CTL_SA_LO, CFG_RX_MAC_CTL_SA_LO, reg_xxv_epn_rx_mac_ctl_sa_lo);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_rx_mac_ctl_sa_hi_set(uint16_t cfg_rx_mac_ctl_sa_hi)
{
    uint32_t reg_xxv_epn_rx_mac_ctl_sa_hi=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_rx_mac_ctl_sa_hi = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_RX_MAC_CTL_SA_HI, CFG_RX_MAC_CTL_SA_HI, reg_xxv_epn_rx_mac_ctl_sa_hi, cfg_rx_mac_ctl_sa_hi);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_RX_MAC_CTL_SA_HI, reg_xxv_epn_rx_mac_ctl_sa_hi);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_rx_mac_ctl_sa_hi_get(uint16_t *cfg_rx_mac_ctl_sa_hi)
{
    uint32_t reg_xxv_epn_rx_mac_ctl_sa_hi=0;

#ifdef VALIDATE_PARMS
    if(!cfg_rx_mac_ctl_sa_hi)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_RX_MAC_CTL_SA_HI, reg_xxv_epn_rx_mac_ctl_sa_hi);

    *cfg_rx_mac_ctl_sa_hi = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_RX_MAC_CTL_SA_HI, CFG_RX_MAC_CTL_SA_HI, reg_xxv_epn_rx_mac_ctl_sa_hi);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_pfc_xoff_int_set(uint8_t epn_pfc_xoff_int)
{
    uint32_t reg_xxv_epn_pfc_xoff_int=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_pfc_xoff_int = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_PFC_XOFF_INT, EPN_PFC_XOFF_INT, reg_xxv_epn_pfc_xoff_int, epn_pfc_xoff_int);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_PFC_XOFF_INT, reg_xxv_epn_pfc_xoff_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_pfc_xoff_int_get(uint8_t *epn_pfc_xoff_int)
{
    uint32_t reg_xxv_epn_pfc_xoff_int=0;

#ifdef VALIDATE_PARMS
    if(!epn_pfc_xoff_int)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_PFC_XOFF_INT, reg_xxv_epn_pfc_xoff_int);

    *epn_pfc_xoff_int = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_PFC_XOFF_INT, EPN_PFC_XOFF_INT, reg_xxv_epn_pfc_xoff_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_pfc_xoff__mask_set(uint8_t epn_pfc_xoff_int_mask)
{
    uint32_t reg_xxv_epn_pfc_xoff__mask=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_pfc_xoff__mask = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_PFC_XOFF__MASK, EPN_PFC_XOFF_INT_MASK, reg_xxv_epn_pfc_xoff__mask, epn_pfc_xoff_int_mask);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_PFC_XOFF__MASK, reg_xxv_epn_pfc_xoff__mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_pfc_xoff__mask_get(uint8_t *epn_pfc_xoff_int_mask)
{
    uint32_t reg_xxv_epn_pfc_xoff__mask=0;

#ifdef VALIDATE_PARMS
    if(!epn_pfc_xoff_int_mask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_PFC_XOFF__MASK, reg_xxv_epn_pfc_xoff__mask);

    *epn_pfc_xoff_int_mask = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_PFC_XOFF__MASK, EPN_PFC_XOFF_INT_MASK, reg_xxv_epn_pfc_xoff__mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_frag_min_pkt_len_set(uint16_t cfg_frag_min_pkt_len)
{
    uint32_t reg_xxv_epn_frag_min_pkt_len=0;

#ifdef VALIDATE_PARMS
    if((cfg_frag_min_pkt_len >= _14BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_frag_min_pkt_len = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_FRAG_MIN_PKT_LEN, CFG_FRAG_MIN_PKT_LEN, reg_xxv_epn_frag_min_pkt_len, cfg_frag_min_pkt_len);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_FRAG_MIN_PKT_LEN, reg_xxv_epn_frag_min_pkt_len);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_frag_min_pkt_len_get(uint16_t *cfg_frag_min_pkt_len)
{
    uint32_t reg_xxv_epn_frag_min_pkt_len=0;

#ifdef VALIDATE_PARMS
    if(!cfg_frag_min_pkt_len)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_FRAG_MIN_PKT_LEN, reg_xxv_epn_frag_min_pkt_len);

    *cfg_frag_min_pkt_len = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_FRAG_MIN_PKT_LEN, CFG_FRAG_MIN_PKT_LEN, reg_xxv_epn_frag_min_pkt_len);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_glid_que_en_0_set(uint32_t cfg_glid_que_en_0)
{
    uint32_t reg_xxv_epn_glid_que_en_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_glid_que_en_0 = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_GLID_QUE_EN_0, CFG_GLID_QUE_EN_0, reg_xxv_epn_glid_que_en_0, cfg_glid_que_en_0);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_GLID_QUE_EN_0, reg_xxv_epn_glid_que_en_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_glid_que_en_0_get(uint32_t *cfg_glid_que_en_0)
{
    uint32_t reg_xxv_epn_glid_que_en_0=0;

#ifdef VALIDATE_PARMS
    if(!cfg_glid_que_en_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_GLID_QUE_EN_0, reg_xxv_epn_glid_que_en_0);

    *cfg_glid_que_en_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_GLID_QUE_EN_0, CFG_GLID_QUE_EN_0, reg_xxv_epn_glid_que_en_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_glid_que_en_1_set(uint32_t cfg_glid_que_en_1)
{
    uint32_t reg_xxv_epn_glid_que_en_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_glid_que_en_1 = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_GLID_QUE_EN_1, CFG_GLID_QUE_EN_1, reg_xxv_epn_glid_que_en_1, cfg_glid_que_en_1);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_GLID_QUE_EN_1, reg_xxv_epn_glid_que_en_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_glid_que_en_1_get(uint32_t *cfg_glid_que_en_1)
{
    uint32_t reg_xxv_epn_glid_que_en_1=0;

#ifdef VALIDATE_PARMS
    if(!cfg_glid_que_en_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_GLID_QUE_EN_1, reg_xxv_epn_glid_que_en_1);

    *cfg_glid_que_en_1 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_GLID_QUE_EN_1, CFG_GLID_QUE_EN_1, reg_xxv_epn_glid_que_en_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_glid_link_id_0_set(uint16_t cfg_glid_link_id_0)
{
    uint32_t reg_xxv_epn_glid_link_id_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_glid_link_id_0 = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_GLID_LINK_ID_0, CFG_GLID_LINK_ID_0, reg_xxv_epn_glid_link_id_0, cfg_glid_link_id_0);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_GLID_LINK_ID_0, reg_xxv_epn_glid_link_id_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_glid_link_id_0_get(uint16_t *cfg_glid_link_id_0)
{
    uint32_t reg_xxv_epn_glid_link_id_0=0;

#ifdef VALIDATE_PARMS
    if(!cfg_glid_link_id_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_GLID_LINK_ID_0, reg_xxv_epn_glid_link_id_0);

    *cfg_glid_link_id_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_GLID_LINK_ID_0, CFG_GLID_LINK_ID_0, reg_xxv_epn_glid_link_id_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_glid_link_id_1_set(uint16_t cfg_glid_link_id_1)
{
    uint32_t reg_xxv_epn_glid_link_id_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_glid_link_id_1 = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_GLID_LINK_ID_1, CFG_GLID_LINK_ID_1, reg_xxv_epn_glid_link_id_1, cfg_glid_link_id_1);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_GLID_LINK_ID_1, reg_xxv_epn_glid_link_id_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_glid_link_id_1_get(uint16_t *cfg_glid_link_id_1)
{
    uint32_t reg_xxv_epn_glid_link_id_1=0;

#ifdef VALIDATE_PARMS
    if(!cfg_glid_link_id_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_GLID_LINK_ID_1, reg_xxv_epn_glid_link_id_1);

    *cfg_glid_link_id_1 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_GLID_LINK_ID_1, CFG_GLID_LINK_ID_1, reg_xxv_epn_glid_link_id_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_utx_states_hi_int_set(uint32_t utx_states_hi)
{
    uint32_t reg_xxv_utx_states_hi_int=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_utx_states_hi_int = RU_FIELD_SET(0, XXV_EPN, XXV_UTX_STATES_HI_INT, UTX_STATES_HI, reg_xxv_utx_states_hi_int, utx_states_hi);

    RU_REG_WRITE(0, XXV_EPN, XXV_UTX_STATES_HI_INT, reg_xxv_utx_states_hi_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_utx_states_hi_int_get(uint32_t *utx_states_hi)
{
    uint32_t reg_xxv_utx_states_hi_int=0;

#ifdef VALIDATE_PARMS
    if(!utx_states_hi)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_UTX_STATES_HI_INT, reg_xxv_utx_states_hi_int);

    *utx_states_hi = RU_FIELD_GET(0, XXV_EPN, XXV_UTX_STATES_HI_INT, UTX_STATES_HI, reg_xxv_utx_states_hi_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_utx_states_int_hi_mask_set(uint32_t utx_states_hi_int_mask)
{
    uint32_t reg_xxv_utx_states_int_hi_mask=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_utx_states_int_hi_mask = RU_FIELD_SET(0, XXV_EPN, XXV_UTX_STATES_INT_HI_MASK, UTX_STATES_HI_INT_MASK, reg_xxv_utx_states_int_hi_mask, utx_states_hi_int_mask);

    RU_REG_WRITE(0, XXV_EPN, XXV_UTX_STATES_INT_HI_MASK, reg_xxv_utx_states_int_hi_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_utx_states_int_hi_mask_get(uint32_t *utx_states_hi_int_mask)
{
    uint32_t reg_xxv_utx_states_int_hi_mask=0;

#ifdef VALIDATE_PARMS
    if(!utx_states_hi_int_mask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_UTX_STATES_INT_HI_MASK, reg_xxv_utx_states_int_hi_mask);

    *utx_states_hi_int_mask = RU_FIELD_GET(0, XXV_EPN, XXV_UTX_STATES_INT_HI_MASK, UTX_STATES_HI_INT_MASK, reg_xxv_utx_states_int_hi_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_calculated_sync_pattern_hash_set(uint32_t drx_calc_sync_pattern_hash)
{
    uint32_t reg_xxv_epn_calculated_sync_pattern_hash=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_calculated_sync_pattern_hash = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_CALCULATED_SYNC_PATTERN_HASH, DRX_CALC_SYNC_PATTERN_HASH, reg_xxv_epn_calculated_sync_pattern_hash, drx_calc_sync_pattern_hash);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_CALCULATED_SYNC_PATTERN_HASH, reg_xxv_epn_calculated_sync_pattern_hash);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_calculated_sync_pattern_hash_get(uint32_t *drx_calc_sync_pattern_hash)
{
    uint32_t reg_xxv_epn_calculated_sync_pattern_hash=0;

#ifdef VALIDATE_PARMS
    if(!drx_calc_sync_pattern_hash)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_CALCULATED_SYNC_PATTERN_HASH, reg_xxv_epn_calculated_sync_pattern_hash);

    *drx_calc_sync_pattern_hash = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_CALCULATED_SYNC_PATTERN_HASH, DRX_CALC_SYNC_PATTERN_HASH, reg_xxv_epn_calculated_sync_pattern_hash);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_sync_pattern_hash_set(uint32_t cfg_sync_pattern_hash)
{
    uint32_t reg_xxv_epn_sync_pattern_hash=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_sync_pattern_hash = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_SYNC_PATTERN_HASH, CFG_SYNC_PATTERN_HASH, reg_xxv_epn_sync_pattern_hash, cfg_sync_pattern_hash);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_SYNC_PATTERN_HASH, reg_xxv_epn_sync_pattern_hash);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_sync_pattern_hash_get(uint32_t *cfg_sync_pattern_hash)
{
    uint32_t reg_xxv_epn_sync_pattern_hash=0;

#ifdef VALIDATE_PARMS
    if(!cfg_sync_pattern_hash)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_SYNC_PATTERN_HASH, reg_xxv_epn_sync_pattern_hash);

    *cfg_sync_pattern_hash = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_SYNC_PATTERN_HASH, CFG_SYNC_PATTERN_HASH, reg_xxv_epn_sync_pattern_hash);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_drx_channel_map_set(uint8_t cfg_channel_map)
{
    uint32_t reg_xxv_epn_drx_channel_map=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_drx_channel_map = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DRX_CHANNEL_MAP, CFG_CHANNEL_MAP, reg_xxv_epn_drx_channel_map, cfg_channel_map);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_DRX_CHANNEL_MAP, reg_xxv_epn_drx_channel_map);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_drx_channel_map_get(uint8_t *cfg_channel_map)
{
    uint32_t reg_xxv_epn_drx_channel_map=0;

#ifdef VALIDATE_PARMS
    if(!cfg_channel_map)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_DRX_CHANNEL_MAP, reg_xxv_epn_drx_channel_map);

    *cfg_channel_map = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DRX_CHANNEL_MAP, CFG_CHANNEL_MAP, reg_xxv_epn_drx_channel_map);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_tx_l2s_que_empty_get(uint32_t *l2squeempty)
{
    uint32_t reg_xxv_epn_tx_l2s_que_empty=0;

#ifdef VALIDATE_PARMS
    if(!l2squeempty)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_TX_L2S_QUE_EMPTY, reg_xxv_epn_tx_l2s_que_empty);

    *l2squeempty = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_TX_L2S_QUE_EMPTY, L2SQUEEMPTY, reg_xxv_epn_tx_l2s_que_empty);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_tx_l2s_que_full_get(uint32_t *l2squefull)
{
    uint32_t reg_xxv_epn_tx_l2s_que_full=0;

#ifdef VALIDATE_PARMS
    if(!l2squefull)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_TX_L2S_QUE_FULL, reg_xxv_epn_tx_l2s_que_full);

    *l2squefull = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_TX_L2S_QUE_FULL, L2SQUEFULL, reg_xxv_epn_tx_l2s_que_full);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_l1_sva_overflow_get(uint32_t *l1ssvaoverflow)
{
    uint32_t reg_xxv_epn_l1_sva_overflow=0;

#ifdef VALIDATE_PARMS
    if(!l1ssvaoverflow)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_L1_SVA_OVERFLOW, reg_xxv_epn_l1_sva_overflow);

    *l1ssvaoverflow = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_L1_SVA_OVERFLOW, L1SSVAOVERFLOW, reg_xxv_epn_l1_sva_overflow);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_l1_uva_overflow_get(uint32_t *l1suvaoverflow)
{
    uint32_t reg_xxv_epn_l1_uva_overflow=0;

#ifdef VALIDATE_PARMS
    if(!l1suvaoverflow)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_L1_UVA_OVERFLOW, reg_xxv_epn_l1_uva_overflow);

    *l1suvaoverflow = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_L1_UVA_OVERFLOW, L1SUVAOVERFLOW, reg_xxv_epn_l1_uva_overflow);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_l1_sva_bytes_get(uint32_t *l1ssvasize)
{
    uint32_t reg_xxv_epn_l1_sva_bytes=0;

#ifdef VALIDATE_PARMS
    if(!l1ssvasize)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_L1_SVA_BYTES, reg_xxv_epn_l1_sva_bytes);

    *l1ssvasize = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_L1_SVA_BYTES, L1SSVASIZE, reg_xxv_epn_l1_sva_bytes);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_l1_uva_bytes_get(uint32_t *l1suvasize)
{
    uint32_t reg_xxv_epn_l1_uva_bytes=0;

#ifdef VALIDATE_PARMS
    if(!l1suvasize)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_L1_UVA_BYTES, reg_xxv_epn_l1_uva_bytes);

    *l1suvasize = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_L1_UVA_BYTES, L1SUVASIZE, reg_xxv_epn_l1_uva_bytes);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_tx_l1s_shp_dqu_empty_get(uint32_t *l1sdququeempty)
{
    uint32_t reg_xxv_epn_tx_l1s_shp_dqu_empty=0;

#ifdef VALIDATE_PARMS
    if(!l1sdququeempty)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_TX_L1S_SHP_DQU_EMPTY, reg_xxv_epn_tx_l1s_shp_dqu_empty);

    *l1sdququeempty = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_TX_L1S_SHP_DQU_EMPTY, L1SDQUQUEEMPTY, reg_xxv_epn_tx_l1s_shp_dqu_empty);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_tx_l1s_unshaped_empty_get(uint32_t *l1sunshapedqueempty)
{
    uint32_t reg_xxv_epn_tx_l1s_unshaped_empty=0;

#ifdef VALIDATE_PARMS
    if(!l1sunshapedqueempty)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_TX_L1S_UNSHAPED_EMPTY, reg_xxv_epn_tx_l1s_unshaped_empty);

    *l1sunshapedqueempty = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_TX_L1S_UNSHAPED_EMPTY, L1SUNSHAPEDQUEEMPTY, reg_xxv_epn_tx_l1s_unshaped_empty);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_tx_l2s_que_stopped_get(uint32_t *l2sstoppedqueues)
{
    uint32_t reg_xxv_epn_tx_l2s_que_stopped=0;

#ifdef VALIDATE_PARMS
    if(!l2sstoppedqueues)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_TX_L2S_QUE_STOPPED, reg_xxv_epn_tx_l2s_que_stopped);

    *l2sstoppedqueues = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_TX_L2S_QUE_STOPPED, L2SSTOPPEDQUEUES, reg_xxv_epn_tx_l2s_que_stopped);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_debug_l2s_ptr_sel_set(uint8_t cfgl2sdebugptrsel, uint16_t l2sdebugptrstate)
{
    uint32_t reg_xxv_epn_debug_l2s_ptr_sel=0;

#ifdef VALIDATE_PARMS
    if((cfgl2sdebugptrsel >= _3BITS_MAX_VAL_) ||
       (l2sdebugptrstate >= _15BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_debug_l2s_ptr_sel = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DEBUG_L2S_PTR_SEL, CFGL2SDEBUGPTRSEL, reg_xxv_epn_debug_l2s_ptr_sel, cfgl2sdebugptrsel);
    reg_xxv_epn_debug_l2s_ptr_sel = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DEBUG_L2S_PTR_SEL, L2SDEBUGPTRSTATE, reg_xxv_epn_debug_l2s_ptr_sel, l2sdebugptrstate);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_DEBUG_L2S_PTR_SEL, reg_xxv_epn_debug_l2s_ptr_sel);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_debug_l2s_ptr_sel_get(uint8_t *cfgl2sdebugptrsel, uint16_t *l2sdebugptrstate)
{
    uint32_t reg_xxv_epn_debug_l2s_ptr_sel=0;

#ifdef VALIDATE_PARMS
    if(!cfgl2sdebugptrsel || !l2sdebugptrstate)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_DEBUG_L2S_PTR_SEL, reg_xxv_epn_debug_l2s_ptr_sel);

    *cfgl2sdebugptrsel = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DEBUG_L2S_PTR_SEL, CFGL2SDEBUGPTRSEL, reg_xxv_epn_debug_l2s_ptr_sel);
    *l2sdebugptrstate = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DEBUG_L2S_PTR_SEL, L2SDEBUGPTRSTATE, reg_xxv_epn_debug_l2s_ptr_sel);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_bbh_status_fifo_overflow_get(uint32_t *utxbbhstatusfifooverflow)
{
    uint32_t reg_xxv_epn_bbh_status_fifo_overflow=0;

#ifdef VALIDATE_PARMS
    if(!utxbbhstatusfifooverflow)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_BBH_STATUS_FIFO_OVERFLOW, reg_xxv_epn_bbh_status_fifo_overflow);

    *utxbbhstatusfifooverflow = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_BBH_STATUS_FIFO_OVERFLOW, UTXBBHSTATUSFIFOOVERFLOW, reg_xxv_epn_bbh_status_fifo_overflow);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_reset_l1_accumulator_set(uint32_t cfgl1sclracum)
{
    uint32_t reg_xxv_epn_reset_l1_accumulator=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_reset_l1_accumulator = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_RESET_L1_ACCUMULATOR, CFGL1SCLRACUM, reg_xxv_epn_reset_l1_accumulator, cfgl1sclracum);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_RESET_L1_ACCUMULATOR, reg_xxv_epn_reset_l1_accumulator);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_reset_l1_accumulator_get(uint32_t *cfgl1sclracum)
{
    uint32_t reg_xxv_epn_reset_l1_accumulator=0;

#ifdef VALIDATE_PARMS
    if(!cfgl1sclracum)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_RESET_L1_ACCUMULATOR, reg_xxv_epn_reset_l1_accumulator);

    *cfgl1sclracum = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_RESET_L1_ACCUMULATOR, CFGL1SCLRACUM, reg_xxv_epn_reset_l1_accumulator);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_l1_accumulator_sel_set(uint8_t cfgl1suvasizesel, uint8_t cfgl1ssvasizesel)
{
    uint32_t reg_xxv_epn_l1_accumulator_sel=0;

#ifdef VALIDATE_PARMS
    if((cfgl1suvasizesel >= _5BITS_MAX_VAL_) ||
       (cfgl1ssvasizesel >= _5BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_l1_accumulator_sel = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_L1_ACCUMULATOR_SEL, CFGL1SUVASIZESEL, reg_xxv_epn_l1_accumulator_sel, cfgl1suvasizesel);
    reg_xxv_epn_l1_accumulator_sel = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_L1_ACCUMULATOR_SEL, CFGL1SSVASIZESEL, reg_xxv_epn_l1_accumulator_sel, cfgl1ssvasizesel);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_L1_ACCUMULATOR_SEL, reg_xxv_epn_l1_accumulator_sel);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_l1_accumulator_sel_get(uint8_t *cfgl1suvasizesel, uint8_t *cfgl1ssvasizesel)
{
    uint32_t reg_xxv_epn_l1_accumulator_sel=0;

#ifdef VALIDATE_PARMS
    if(!cfgl1suvasizesel || !cfgl1ssvasizesel)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_L1_ACCUMULATOR_SEL, reg_xxv_epn_l1_accumulator_sel);

    *cfgl1suvasizesel = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_L1_ACCUMULATOR_SEL, CFGL1SUVASIZESEL, reg_xxv_epn_l1_accumulator_sel);
    *cfgl1ssvasizesel = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_L1_ACCUMULATOR_SEL, CFGL1SSVASIZESEL, reg_xxv_epn_l1_accumulator_sel);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_l2s_flush_config_set(bdmf_boolean cfgflushl2sen, bdmf_boolean flushl2sdone, uint8_t cfgflushl2ssel)
{
    uint32_t reg_xxv_epn_l2s_flush_config=0;

#ifdef VALIDATE_PARMS
    if((cfgflushl2sen >= _1BITS_MAX_VAL_) ||
       (flushl2sdone >= _1BITS_MAX_VAL_) ||
       (cfgflushl2ssel >= _5BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_l2s_flush_config = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_L2S_FLUSH_CONFIG, CFGFLUSHL2SEN, reg_xxv_epn_l2s_flush_config, cfgflushl2sen);
    reg_xxv_epn_l2s_flush_config = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_L2S_FLUSH_CONFIG, FLUSHL2SDONE, reg_xxv_epn_l2s_flush_config, flushl2sdone);
    reg_xxv_epn_l2s_flush_config = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_L2S_FLUSH_CONFIG, CFGFLUSHL2SSEL, reg_xxv_epn_l2s_flush_config, cfgflushl2ssel);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_L2S_FLUSH_CONFIG, reg_xxv_epn_l2s_flush_config);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_l2s_flush_config_get(bdmf_boolean *cfgflushl2sen, bdmf_boolean *flushl2sdone, uint8_t *cfgflushl2ssel)
{
    uint32_t reg_xxv_epn_l2s_flush_config=0;

#ifdef VALIDATE_PARMS
    if(!cfgflushl2sen || !flushl2sdone || !cfgflushl2ssel)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_L2S_FLUSH_CONFIG, reg_xxv_epn_l2s_flush_config);

    *cfgflushl2sen = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_L2S_FLUSH_CONFIG, CFGFLUSHL2SEN, reg_xxv_epn_l2s_flush_config);
    *flushl2sdone = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_L2S_FLUSH_CONFIG, FLUSHL2SDONE, reg_xxv_epn_l2s_flush_config);
    *cfgflushl2ssel = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_L2S_FLUSH_CONFIG, CFGFLUSHL2SSEL, reg_xxv_epn_l2s_flush_config);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_reset_l2_rpt_fifo_set(uint32_t cfgl2sclrque)
{
    uint32_t reg_xxv_epn_reset_l2_rpt_fifo=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_reset_l2_rpt_fifo = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_RESET_L2_RPT_FIFO, CFGL2SCLRQUE, reg_xxv_epn_reset_l2_rpt_fifo, cfgl2sclrque);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_RESET_L2_RPT_FIFO, reg_xxv_epn_reset_l2_rpt_fifo);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_reset_l2_rpt_fifo_get(uint32_t *cfgl2sclrque)
{
    uint32_t reg_xxv_epn_reset_l2_rpt_fifo=0;

#ifdef VALIDATE_PARMS
    if(!cfgl2sclrque)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_RESET_L2_RPT_FIFO, reg_xxv_epn_reset_l2_rpt_fifo);

    *cfgl2sclrque = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_RESET_L2_RPT_FIFO, CFGL2SCLRQUE, reg_xxv_epn_reset_l2_rpt_fifo);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_data_port_command_set(bdmf_boolean dportbusy, uint8_t dportselect, bdmf_boolean dportcontrol)
{
    uint32_t reg_xxv_epn_data_port_command=0;

#ifdef VALIDATE_PARMS
    if((dportbusy >= _1BITS_MAX_VAL_) ||
       (dportselect >= _5BITS_MAX_VAL_) ||
       (dportcontrol >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_data_port_command = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DATA_PORT_COMMAND, DPORTBUSY, reg_xxv_epn_data_port_command, dportbusy);
    reg_xxv_epn_data_port_command = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DATA_PORT_COMMAND, DPORTSELECT, reg_xxv_epn_data_port_command, dportselect);
    reg_xxv_epn_data_port_command = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DATA_PORT_COMMAND, DPORTCONTROL, reg_xxv_epn_data_port_command, dportcontrol);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_DATA_PORT_COMMAND, reg_xxv_epn_data_port_command);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_data_port_command_get(bdmf_boolean *dportbusy, uint8_t *dportselect, bdmf_boolean *dportcontrol)
{
    uint32_t reg_xxv_epn_data_port_command=0;

#ifdef VALIDATE_PARMS
    if(!dportbusy || !dportselect || !dportcontrol)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_DATA_PORT_COMMAND, reg_xxv_epn_data_port_command);

    *dportbusy = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DATA_PORT_COMMAND, DPORTBUSY, reg_xxv_epn_data_port_command);
    *dportselect = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DATA_PORT_COMMAND, DPORTSELECT, reg_xxv_epn_data_port_command);
    *dportcontrol = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DATA_PORT_COMMAND, DPORTCONTROL, reg_xxv_epn_data_port_command);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_data_port_address_set(uint16_t dportaddr)
{
    uint32_t reg_xxv_epn_data_port_address=0;

#ifdef VALIDATE_PARMS
    if((dportaddr >= _14BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_data_port_address = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DATA_PORT_ADDRESS, DPORTADDR, reg_xxv_epn_data_port_address, dportaddr);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_DATA_PORT_ADDRESS, reg_xxv_epn_data_port_address);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_data_port_address_get(uint16_t *dportaddr)
{
    uint32_t reg_xxv_epn_data_port_address=0;

#ifdef VALIDATE_PARMS
    if(!dportaddr)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_DATA_PORT_ADDRESS, reg_xxv_epn_data_port_address);

    *dportaddr = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DATA_PORT_ADDRESS, DPORTADDR, reg_xxv_epn_data_port_address);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_data_port_data_0_set(uint32_t dportdata0)
{
    uint32_t reg_xxv_epn_data_port_data_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_data_port_data_0 = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DATA_PORT_DATA_0, DPORTDATA0, reg_xxv_epn_data_port_data_0, dportdata0);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_DATA_PORT_DATA_0, reg_xxv_epn_data_port_data_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_data_port_data_0_get(uint32_t *dportdata0)
{
    uint32_t reg_xxv_epn_data_port_data_0=0;

#ifdef VALIDATE_PARMS
    if(!dportdata0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_DATA_PORT_DATA_0, reg_xxv_epn_data_port_data_0);

    *dportdata0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DATA_PORT_DATA_0, DPORTDATA0, reg_xxv_epn_data_port_data_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_pass_gates_set(uint32_t cfgpassmpcp)
{
    uint32_t reg_xxv_epn_pass_gates=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_epn_pass_gates = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_PASS_GATES, CFGPASSMPCP, reg_xxv_epn_pass_gates, cfgpassmpcp);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_PASS_GATES, reg_xxv_epn_pass_gates);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_pass_gates_get(uint32_t *cfgpassmpcp)
{
    uint32_t reg_xxv_epn_pass_gates=0;

#ifdef VALIDATE_PARMS
    if(!cfgpassmpcp)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_PASS_GATES, reg_xxv_epn_pass_gates);

    *cfgpassmpcp = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_PASS_GATES, CFGPASSMPCP, reg_xxv_epn_pass_gates);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_frag_resisual_sync_set(bdmf_boolean cfgenfragresidualsync, uint16_t cfgfragresidualsynctime)
{
    uint32_t reg_xxv_epn_frag_resisual_sync=0;

#ifdef VALIDATE_PARMS
    if((cfgenfragresidualsync >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_frag_resisual_sync = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_FRAG_RESISUAL_SYNC, CFGENFRAGRESIDUALSYNC, reg_xxv_epn_frag_resisual_sync, cfgenfragresidualsync);
    reg_xxv_epn_frag_resisual_sync = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_FRAG_RESISUAL_SYNC, CFGFRAGRESIDUALSYNCTIME, reg_xxv_epn_frag_resisual_sync, cfgfragresidualsynctime);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_FRAG_RESISUAL_SYNC, reg_xxv_epn_frag_resisual_sync);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_frag_resisual_sync_get(bdmf_boolean *cfgenfragresidualsync, uint16_t *cfgfragresidualsynctime)
{
    uint32_t reg_xxv_epn_frag_resisual_sync=0;

#ifdef VALIDATE_PARMS
    if(!cfgenfragresidualsync || !cfgfragresidualsynctime)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_FRAG_RESISUAL_SYNC, reg_xxv_epn_frag_resisual_sync);

    *cfgenfragresidualsync = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_FRAG_RESISUAL_SYNC, CFGENFRAGRESIDUALSYNC, reg_xxv_epn_frag_resisual_sync);
    *cfgfragresidualsynctime = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_FRAG_RESISUAL_SYNC, CFGFRAGRESIDUALSYNCTIME, reg_xxv_epn_frag_resisual_sync);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_snf_max_size_set(uint16_t cfgsnfmaxsize)
{
    uint32_t reg_xxv_epn_snf_max_size=0;

#ifdef VALIDATE_PARMS
    if((cfgsnfmaxsize >= _14BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_snf_max_size = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_SNF_MAX_SIZE, CFGSNFMAXSIZE, reg_xxv_epn_snf_max_size, cfgsnfmaxsize);

    RU_REG_WRITE(0, XXV_EPN, XXV_EPN_SNF_MAX_SIZE, reg_xxv_epn_snf_max_size);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_snf_max_size_get(uint16_t *cfgsnfmaxsize)
{
    uint32_t reg_xxv_epn_snf_max_size=0;

#ifdef VALIDATE_PARMS
    if(!cfgsnfmaxsize)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_EPN, XXV_EPN_SNF_MAX_SIZE, reg_xxv_epn_snf_max_size);

    *cfgsnfmaxsize = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_SNF_MAX_SIZE, CFGSNFMAXSIZE, reg_xxv_epn_snf_max_size);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_config_llid_set(uint8_t llid_idx, bdmf_boolean cfg_dns_grant_en_0, bdmf_boolean cfg_dns_fcs_check_disable_0)
{
    uint32_t reg_xxv_epn_dns_config_llid=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32) ||
       (cfg_dns_grant_en_0 >= _1BITS_MAX_VAL_) ||
       (cfg_dns_fcs_check_disable_0 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_dns_config_llid = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DNS_CONFIG_LLID, CFG_DNS_GRANT_EN_0, reg_xxv_epn_dns_config_llid, cfg_dns_grant_en_0);
    reg_xxv_epn_dns_config_llid = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DNS_CONFIG_LLID, CFG_DNS_FCS_CHECK_DISABLE_0, reg_xxv_epn_dns_config_llid, cfg_dns_fcs_check_disable_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_DNS_CONFIG_LLID, reg_xxv_epn_dns_config_llid);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_config_llid_get(uint8_t llid_idx, bdmf_boolean *cfg_dns_grant_en_0, bdmf_boolean *cfg_dns_fcs_check_disable_0)
{
    uint32_t reg_xxv_epn_dns_config_llid=0;

#ifdef VALIDATE_PARMS
    if(!cfg_dns_grant_en_0 || !cfg_dns_fcs_check_disable_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_DNS_CONFIG_LLID, reg_xxv_epn_dns_config_llid);

    *cfg_dns_grant_en_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DNS_CONFIG_LLID, CFG_DNS_GRANT_EN_0, reg_xxv_epn_dns_config_llid);
    *cfg_dns_fcs_check_disable_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DNS_CONFIG_LLID, CFG_DNS_FCS_CHECK_DISABLE_0, reg_xxv_epn_dns_config_llid);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_llid_value_set(uint8_t llid_idx, uint16_t cfg_dns_llid_value_0)
{
    uint32_t reg_xxv_epn_dns_llid_value=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_dns_llid_value = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DNS_LLID_VALUE, CFG_DNS_LLID_VALUE_0, reg_xxv_epn_dns_llid_value, cfg_dns_llid_value_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_DNS_LLID_VALUE, reg_xxv_epn_dns_llid_value);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_llid_value_get(uint8_t llid_idx, uint16_t *cfg_dns_llid_value_0)
{
    uint32_t reg_xxv_epn_dns_llid_value=0;

#ifdef VALIDATE_PARMS
    if(!cfg_dns_llid_value_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_DNS_LLID_VALUE, reg_xxv_epn_dns_llid_value);

    *cfg_dns_llid_value_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DNS_LLID_VALUE, CFG_DNS_LLID_VALUE_0, reg_xxv_epn_dns_llid_value);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_config_llid_set(uint8_t llid_idx, bdmf_boolean cfg_ups_aes_mode_0, bdmf_boolean cfg_ups_aes_en_0, bdmf_boolean cfg_ups_icf_en_0)
{
    uint32_t reg_xxv_epn_ups_config_llid=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32) ||
       (cfg_ups_aes_mode_0 >= _1BITS_MAX_VAL_) ||
       (cfg_ups_aes_en_0 >= _1BITS_MAX_VAL_) ||
       (cfg_ups_icf_en_0 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_ups_config_llid = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_CONFIG_LLID, CFG_UPS_AES_MODE_0, reg_xxv_epn_ups_config_llid, cfg_ups_aes_mode_0);
    reg_xxv_epn_ups_config_llid = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_CONFIG_LLID, CFG_UPS_AES_EN_0, reg_xxv_epn_ups_config_llid, cfg_ups_aes_en_0);
    reg_xxv_epn_ups_config_llid = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_CONFIG_LLID, CFG_UPS_ICF_EN_0, reg_xxv_epn_ups_config_llid, cfg_ups_icf_en_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_UPS_CONFIG_LLID, reg_xxv_epn_ups_config_llid);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_config_llid_get(uint8_t llid_idx, bdmf_boolean *cfg_ups_aes_mode_0, bdmf_boolean *cfg_ups_aes_en_0, bdmf_boolean *cfg_ups_icf_en_0)
{
    uint32_t reg_xxv_epn_ups_config_llid=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ups_aes_mode_0 || !cfg_ups_aes_en_0 || !cfg_ups_icf_en_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_UPS_CONFIG_LLID, reg_xxv_epn_ups_config_llid);

    *cfg_ups_aes_mode_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_CONFIG_LLID, CFG_UPS_AES_MODE_0, reg_xxv_epn_ups_config_llid);
    *cfg_ups_aes_en_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_CONFIG_LLID, CFG_UPS_AES_EN_0, reg_xxv_epn_ups_config_llid);
    *cfg_ups_icf_en_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_CONFIG_LLID, CFG_UPS_ICF_EN_0, reg_xxv_epn_ups_config_llid);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_interrupt_set(uint8_t llid_idx, const xxv_epn_xxv_epn_ups_interrupt *xxv_epn_ups_interrupt)
{
    uint32_t reg_xxv_epn_ups_interrupt=0;

#ifdef VALIDATE_PARMS
    if(!xxv_epn_ups_interrupt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32) ||
       (xxv_epn_ups_interrupt->ups_snf_queue_not_empty_0 >= _1BITS_MAX_VAL_) ||
       (xxv_epn_ups_interrupt->ups_snf_queue_empty_0 >= _1BITS_MAX_VAL_) ||
       (xxv_epn_ups_interrupt->chrono_gnt_out_of_order_0 >= _1BITS_MAX_VAL_) ||
       (xxv_epn_ups_interrupt->chrono_gnt_too_far_abort_0 >= _1BITS_MAX_VAL_) ||
       (xxv_epn_ups_interrupt->chrono_gnt_time_out_0 >= _1BITS_MAX_VAL_) ||
       (xxv_epn_ups_interrupt->chrono_gnt_full_abort_0 >= _1BITS_MAX_VAL_) ||
       (xxv_epn_ups_interrupt->gnt_missed_slot_0 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_ups_interrupt = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_INTERRUPT, UPS_SNF_QUEUE_NOT_EMPTY_0, reg_xxv_epn_ups_interrupt, xxv_epn_ups_interrupt->ups_snf_queue_not_empty_0);
    reg_xxv_epn_ups_interrupt = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_INTERRUPT, UPS_SNF_QUEUE_EMPTY_0, reg_xxv_epn_ups_interrupt, xxv_epn_ups_interrupt->ups_snf_queue_empty_0);
    reg_xxv_epn_ups_interrupt = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_INTERRUPT, CHRONO_GNT_OUT_OF_ORDER_0, reg_xxv_epn_ups_interrupt, xxv_epn_ups_interrupt->chrono_gnt_out_of_order_0);
    reg_xxv_epn_ups_interrupt = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_INTERRUPT, CHRONO_GNT_TOO_FAR_ABORT_0, reg_xxv_epn_ups_interrupt, xxv_epn_ups_interrupt->chrono_gnt_too_far_abort_0);
    reg_xxv_epn_ups_interrupt = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_INTERRUPT, CHRONO_GNT_TIME_OUT_0, reg_xxv_epn_ups_interrupt, xxv_epn_ups_interrupt->chrono_gnt_time_out_0);
    reg_xxv_epn_ups_interrupt = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_INTERRUPT, CHRONO_GNT_FULL_ABORT_0, reg_xxv_epn_ups_interrupt, xxv_epn_ups_interrupt->chrono_gnt_full_abort_0);
    reg_xxv_epn_ups_interrupt = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_INTERRUPT, GNT_MISSED_SLOT_0, reg_xxv_epn_ups_interrupt, xxv_epn_ups_interrupt->gnt_missed_slot_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_UPS_INTERRUPT, reg_xxv_epn_ups_interrupt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_interrupt_get(uint8_t llid_idx, xxv_epn_xxv_epn_ups_interrupt *xxv_epn_ups_interrupt)
{
    uint32_t reg_xxv_epn_ups_interrupt=0;

#ifdef VALIDATE_PARMS
    if(!xxv_epn_ups_interrupt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_UPS_INTERRUPT, reg_xxv_epn_ups_interrupt);

    xxv_epn_ups_interrupt->ups_snf_queue_not_empty_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_INTERRUPT, UPS_SNF_QUEUE_NOT_EMPTY_0, reg_xxv_epn_ups_interrupt);
    xxv_epn_ups_interrupt->ups_snf_queue_empty_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_INTERRUPT, UPS_SNF_QUEUE_EMPTY_0, reg_xxv_epn_ups_interrupt);
    xxv_epn_ups_interrupt->chrono_gnt_out_of_order_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_INTERRUPT, CHRONO_GNT_OUT_OF_ORDER_0, reg_xxv_epn_ups_interrupt);
    xxv_epn_ups_interrupt->chrono_gnt_too_far_abort_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_INTERRUPT, CHRONO_GNT_TOO_FAR_ABORT_0, reg_xxv_epn_ups_interrupt);
    xxv_epn_ups_interrupt->chrono_gnt_time_out_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_INTERRUPT, CHRONO_GNT_TIME_OUT_0, reg_xxv_epn_ups_interrupt);
    xxv_epn_ups_interrupt->chrono_gnt_full_abort_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_INTERRUPT, CHRONO_GNT_FULL_ABORT_0, reg_xxv_epn_ups_interrupt);
    xxv_epn_ups_interrupt->gnt_missed_slot_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_INTERRUPT, GNT_MISSED_SLOT_0, reg_xxv_epn_ups_interrupt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_interrupt_mask_set(uint8_t llid_idx, const xxv_epn_xxv_epn_ups_interrupt_mask *xxv_epn_ups_interrupt_mask)
{
    uint32_t reg_xxv_epn_ups_interrupt_mask=0;

#ifdef VALIDATE_PARMS
    if(!xxv_epn_ups_interrupt_mask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32) ||
       (xxv_epn_ups_interrupt_mask->ups_snf_queue_not_empty_mask_0 >= _1BITS_MAX_VAL_) ||
       (xxv_epn_ups_interrupt_mask->ups_snf_queue_empty_mask_0 >= _1BITS_MAX_VAL_) ||
       (xxv_epn_ups_interrupt_mask->chrono_gnt_out_of_order_int_mask_0 >= _1BITS_MAX_VAL_) ||
       (xxv_epn_ups_interrupt_mask->chrono_gnt_too_far_abort_int_mask_0 >= _1BITS_MAX_VAL_) ||
       (xxv_epn_ups_interrupt_mask->chrono_gnt_time_out_int_mask_0 >= _1BITS_MAX_VAL_) ||
       (xxv_epn_ups_interrupt_mask->chrono_gnt_full_abort_int_mask_0 >= _1BITS_MAX_VAL_) ||
       (xxv_epn_ups_interrupt_mask->gnt_missed_slot_int_mask_0 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_ups_interrupt_mask = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_INTERRUPT_MASK, UPS_SNF_QUEUE_NOT_EMPTY_MASK_0, reg_xxv_epn_ups_interrupt_mask, xxv_epn_ups_interrupt_mask->ups_snf_queue_not_empty_mask_0);
    reg_xxv_epn_ups_interrupt_mask = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_INTERRUPT_MASK, UPS_SNF_QUEUE_EMPTY_MASK_0, reg_xxv_epn_ups_interrupt_mask, xxv_epn_ups_interrupt_mask->ups_snf_queue_empty_mask_0);
    reg_xxv_epn_ups_interrupt_mask = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_INTERRUPT_MASK, CHRONO_GNT_OUT_OF_ORDER_INT_MASK_0, reg_xxv_epn_ups_interrupt_mask, xxv_epn_ups_interrupt_mask->chrono_gnt_out_of_order_int_mask_0);
    reg_xxv_epn_ups_interrupt_mask = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_INTERRUPT_MASK, CHRONO_GNT_TOO_FAR_ABORT_INT_MASK_0, reg_xxv_epn_ups_interrupt_mask, xxv_epn_ups_interrupt_mask->chrono_gnt_too_far_abort_int_mask_0);
    reg_xxv_epn_ups_interrupt_mask = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_INTERRUPT_MASK, CHRONO_GNT_TIME_OUT_INT_MASK_0, reg_xxv_epn_ups_interrupt_mask, xxv_epn_ups_interrupt_mask->chrono_gnt_time_out_int_mask_0);
    reg_xxv_epn_ups_interrupt_mask = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_INTERRUPT_MASK, CHRONO_GNT_FULL_ABORT_INT_MASK_0, reg_xxv_epn_ups_interrupt_mask, xxv_epn_ups_interrupt_mask->chrono_gnt_full_abort_int_mask_0);
    reg_xxv_epn_ups_interrupt_mask = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_INTERRUPT_MASK, GNT_MISSED_SLOT_INT_MASK_0, reg_xxv_epn_ups_interrupt_mask, xxv_epn_ups_interrupt_mask->gnt_missed_slot_int_mask_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_UPS_INTERRUPT_MASK, reg_xxv_epn_ups_interrupt_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_interrupt_mask_get(uint8_t llid_idx, xxv_epn_xxv_epn_ups_interrupt_mask *xxv_epn_ups_interrupt_mask)
{
    uint32_t reg_xxv_epn_ups_interrupt_mask=0;

#ifdef VALIDATE_PARMS
    if(!xxv_epn_ups_interrupt_mask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_UPS_INTERRUPT_MASK, reg_xxv_epn_ups_interrupt_mask);

    xxv_epn_ups_interrupt_mask->ups_snf_queue_not_empty_mask_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_INTERRUPT_MASK, UPS_SNF_QUEUE_NOT_EMPTY_MASK_0, reg_xxv_epn_ups_interrupt_mask);
    xxv_epn_ups_interrupt_mask->ups_snf_queue_empty_mask_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_INTERRUPT_MASK, UPS_SNF_QUEUE_EMPTY_MASK_0, reg_xxv_epn_ups_interrupt_mask);
    xxv_epn_ups_interrupt_mask->chrono_gnt_out_of_order_int_mask_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_INTERRUPT_MASK, CHRONO_GNT_OUT_OF_ORDER_INT_MASK_0, reg_xxv_epn_ups_interrupt_mask);
    xxv_epn_ups_interrupt_mask->chrono_gnt_too_far_abort_int_mask_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_INTERRUPT_MASK, CHRONO_GNT_TOO_FAR_ABORT_INT_MASK_0, reg_xxv_epn_ups_interrupt_mask);
    xxv_epn_ups_interrupt_mask->chrono_gnt_time_out_int_mask_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_INTERRUPT_MASK, CHRONO_GNT_TIME_OUT_INT_MASK_0, reg_xxv_epn_ups_interrupt_mask);
    xxv_epn_ups_interrupt_mask->chrono_gnt_full_abort_int_mask_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_INTERRUPT_MASK, CHRONO_GNT_FULL_ABORT_INT_MASK_0, reg_xxv_epn_ups_interrupt_mask);
    xxv_epn_ups_interrupt_mask->gnt_missed_slot_int_mask_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_INTERRUPT_MASK, GNT_MISSED_SLOT_INT_MASK_0, reg_xxv_epn_ups_interrupt_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_frame_rx_index_set(uint8_t llid_idx, uint32_t cnt_epn_dns_frame_rx_index_0)
{
    uint32_t reg_xxv_epn_dns_frame_rx_index=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_dns_frame_rx_index = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DNS_FRAME_RX_INDEX, CNT_EPN_DNS_FRAME_RX_INDEX_0, reg_xxv_epn_dns_frame_rx_index, cnt_epn_dns_frame_rx_index_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_DNS_FRAME_RX_INDEX, reg_xxv_epn_dns_frame_rx_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_frame_rx_index_get(uint8_t llid_idx, uint32_t *cnt_epn_dns_frame_rx_index_0)
{
    uint32_t reg_xxv_epn_dns_frame_rx_index=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_frame_rx_index_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_DNS_FRAME_RX_INDEX, reg_xxv_epn_dns_frame_rx_index);

    *cnt_epn_dns_frame_rx_index_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DNS_FRAME_RX_INDEX, CNT_EPN_DNS_FRAME_RX_INDEX_0, reg_xxv_epn_dns_frame_rx_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_fcs_error_index_set(uint8_t llid_idx, uint32_t cnt_epn_dns_fcs_errors_index_0)
{
    uint32_t reg_xxv_epn_dns_fcs_error_index=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_dns_fcs_error_index = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DNS_FCS_ERROR_INDEX, CNT_EPN_DNS_FCS_ERRORS_INDEX_0, reg_xxv_epn_dns_fcs_error_index, cnt_epn_dns_fcs_errors_index_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_DNS_FCS_ERROR_INDEX, reg_xxv_epn_dns_fcs_error_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_fcs_error_index_get(uint8_t llid_idx, uint32_t *cnt_epn_dns_fcs_errors_index_0)
{
    uint32_t reg_xxv_epn_dns_fcs_error_index=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_fcs_errors_index_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_DNS_FCS_ERROR_INDEX, reg_xxv_epn_dns_fcs_error_index);

    *cnt_epn_dns_fcs_errors_index_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DNS_FCS_ERROR_INDEX, CNT_EPN_DNS_FCS_ERRORS_INDEX_0, reg_xxv_epn_dns_fcs_error_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_gates_index_set(uint8_t llid_idx, uint32_t cnt_epn_dns_gates_index_0)
{
    uint32_t reg_xxv_epn_dns_gates_index=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_dns_gates_index = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DNS_GATES_INDEX, CNT_EPN_DNS_GATES_INDEX_0, reg_xxv_epn_dns_gates_index, cnt_epn_dns_gates_index_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_DNS_GATES_INDEX, reg_xxv_epn_dns_gates_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_gates_index_get(uint8_t llid_idx, uint32_t *cnt_epn_dns_gates_index_0)
{
    uint32_t reg_xxv_epn_dns_gates_index=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_gates_index_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_DNS_GATES_INDEX, reg_xxv_epn_dns_gates_index);

    *cnt_epn_dns_gates_index_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DNS_GATES_INDEX, CNT_EPN_DNS_GATES_INDEX_0, reg_xxv_epn_dns_gates_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_oversize_index_set(uint8_t llid_idx, uint32_t cnt_epn_dns_oversize_index_0)
{
    uint32_t reg_xxv_epn_dns_oversize_index=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_dns_oversize_index = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DNS_OVERSIZE_INDEX, CNT_EPN_DNS_OVERSIZE_INDEX_0, reg_xxv_epn_dns_oversize_index, cnt_epn_dns_oversize_index_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_DNS_OVERSIZE_INDEX, reg_xxv_epn_dns_oversize_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_oversize_index_get(uint8_t llid_idx, uint32_t *cnt_epn_dns_oversize_index_0)
{
    uint32_t reg_xxv_epn_dns_oversize_index=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_oversize_index_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_DNS_OVERSIZE_INDEX, reg_xxv_epn_dns_oversize_index);

    *cnt_epn_dns_oversize_index_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DNS_OVERSIZE_INDEX, CNT_EPN_DNS_OVERSIZE_INDEX_0, reg_xxv_epn_dns_oversize_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_oam_index_set(uint8_t llid_idx, uint32_t cnt_epn_dns_oam_index_0)
{
    uint32_t reg_xxv_epn_dns_oam_index=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_dns_oam_index = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DNS_OAM_INDEX, CNT_EPN_DNS_OAM_INDEX_0, reg_xxv_epn_dns_oam_index, cnt_epn_dns_oam_index_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_DNS_OAM_INDEX, reg_xxv_epn_dns_oam_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_oam_index_get(uint8_t llid_idx, uint32_t *cnt_epn_dns_oam_index_0)
{
    uint32_t reg_xxv_epn_dns_oam_index=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_oam_index_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_DNS_OAM_INDEX, reg_xxv_epn_dns_oam_index);

    *cnt_epn_dns_oam_index_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DNS_OAM_INDEX, CNT_EPN_DNS_OAM_INDEX_0, reg_xxv_epn_dns_oam_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_runts_index_set(uint8_t llid_idx, uint32_t cnt_epn_dns_runts_index_0)
{
    uint32_t reg_xxv_epn_dns_runts_index=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_dns_runts_index = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DNS_RUNTS_INDEX, CNT_EPN_DNS_RUNTS_INDEX_0, reg_xxv_epn_dns_runts_index, cnt_epn_dns_runts_index_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_DNS_RUNTS_INDEX, reg_xxv_epn_dns_runts_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_runts_index_get(uint8_t llid_idx, uint32_t *cnt_epn_dns_runts_index_0)
{
    uint32_t reg_xxv_epn_dns_runts_index=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_runts_index_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_DNS_RUNTS_INDEX, reg_xxv_epn_dns_runts_index);

    *cnt_epn_dns_runts_index_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DNS_RUNTS_INDEX, CNT_EPN_DNS_RUNTS_INDEX_0, reg_xxv_epn_dns_runts_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_pkt_64_index_set(uint8_t llid_idx, uint32_t cnt_epn_dns_pkt_64_index_0)
{
    uint32_t reg_xxv_epn_dns_pkt_64_index=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_dns_pkt_64_index = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DNS_PKT_64_INDEX, CNT_EPN_DNS_PKT_64_INDEX_0, reg_xxv_epn_dns_pkt_64_index, cnt_epn_dns_pkt_64_index_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_DNS_PKT_64_INDEX, reg_xxv_epn_dns_pkt_64_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_pkt_64_index_get(uint8_t llid_idx, uint32_t *cnt_epn_dns_pkt_64_index_0)
{
    uint32_t reg_xxv_epn_dns_pkt_64_index=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_pkt_64_index_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_DNS_PKT_64_INDEX, reg_xxv_epn_dns_pkt_64_index);

    *cnt_epn_dns_pkt_64_index_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DNS_PKT_64_INDEX, CNT_EPN_DNS_PKT_64_INDEX_0, reg_xxv_epn_dns_pkt_64_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_pkt_65_127_index_set(uint8_t llid_idx, uint32_t cnt_epn_dns_pkt_65_127_index_0)
{
    uint32_t reg_xxv_epn_dns_pkt_65_127_index=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_dns_pkt_65_127_index = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DNS_PKT_65_127_INDEX, CNT_EPN_DNS_PKT_65_127_INDEX_0, reg_xxv_epn_dns_pkt_65_127_index, cnt_epn_dns_pkt_65_127_index_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_DNS_PKT_65_127_INDEX, reg_xxv_epn_dns_pkt_65_127_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_pkt_65_127_index_get(uint8_t llid_idx, uint32_t *cnt_epn_dns_pkt_65_127_index_0)
{
    uint32_t reg_xxv_epn_dns_pkt_65_127_index=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_pkt_65_127_index_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_DNS_PKT_65_127_INDEX, reg_xxv_epn_dns_pkt_65_127_index);

    *cnt_epn_dns_pkt_65_127_index_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DNS_PKT_65_127_INDEX, CNT_EPN_DNS_PKT_65_127_INDEX_0, reg_xxv_epn_dns_pkt_65_127_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_pkt_256_511_index_set(uint8_t llid_idx, uint32_t cnt_epn_dns_pkt_256_511_index_0)
{
    uint32_t reg_xxv_epn_dns_pkt_256_511_index=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_dns_pkt_256_511_index = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DNS_PKT_256_511_INDEX, CNT_EPN_DNS_PKT_256_511_INDEX_0, reg_xxv_epn_dns_pkt_256_511_index, cnt_epn_dns_pkt_256_511_index_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_DNS_PKT_256_511_INDEX, reg_xxv_epn_dns_pkt_256_511_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_pkt_256_511_index_get(uint8_t llid_idx, uint32_t *cnt_epn_dns_pkt_256_511_index_0)
{
    uint32_t reg_xxv_epn_dns_pkt_256_511_index=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_pkt_256_511_index_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_DNS_PKT_256_511_INDEX, reg_xxv_epn_dns_pkt_256_511_index);

    *cnt_epn_dns_pkt_256_511_index_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DNS_PKT_256_511_INDEX, CNT_EPN_DNS_PKT_256_511_INDEX_0, reg_xxv_epn_dns_pkt_256_511_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_pkt_512_1023_index_set(uint8_t llid_idx, uint32_t cnt_epn_dns_pkt_512_1023_index_0)
{
    uint32_t reg_xxv_epn_dns_pkt_512_1023_index=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_dns_pkt_512_1023_index = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DNS_PKT_512_1023_INDEX, CNT_EPN_DNS_PKT_512_1023_INDEX_0, reg_xxv_epn_dns_pkt_512_1023_index, cnt_epn_dns_pkt_512_1023_index_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_DNS_PKT_512_1023_INDEX, reg_xxv_epn_dns_pkt_512_1023_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_pkt_512_1023_index_get(uint8_t llid_idx, uint32_t *cnt_epn_dns_pkt_512_1023_index_0)
{
    uint32_t reg_xxv_epn_dns_pkt_512_1023_index=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_pkt_512_1023_index_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_DNS_PKT_512_1023_INDEX, reg_xxv_epn_dns_pkt_512_1023_index);

    *cnt_epn_dns_pkt_512_1023_index_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DNS_PKT_512_1023_INDEX, CNT_EPN_DNS_PKT_512_1023_INDEX_0, reg_xxv_epn_dns_pkt_512_1023_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_pkt_1024_2047_index_set(uint8_t llid_idx, uint32_t cnt_epn_dns_pkt_1024_2047_index_0)
{
    uint32_t reg_xxv_epn_dns_pkt_1024_2047_index=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_dns_pkt_1024_2047_index = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DNS_PKT_1024_2047_INDEX, CNT_EPN_DNS_PKT_1024_2047_INDEX_0, reg_xxv_epn_dns_pkt_1024_2047_index, cnt_epn_dns_pkt_1024_2047_index_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_DNS_PKT_1024_2047_INDEX, reg_xxv_epn_dns_pkt_1024_2047_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_pkt_1024_2047_index_get(uint8_t llid_idx, uint32_t *cnt_epn_dns_pkt_1024_2047_index_0)
{
    uint32_t reg_xxv_epn_dns_pkt_1024_2047_index=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_pkt_1024_2047_index_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_DNS_PKT_1024_2047_INDEX, reg_xxv_epn_dns_pkt_1024_2047_index);

    *cnt_epn_dns_pkt_1024_2047_index_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DNS_PKT_1024_2047_INDEX, CNT_EPN_DNS_PKT_1024_2047_INDEX_0, reg_xxv_epn_dns_pkt_1024_2047_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_pkt_2048_4095_index_set(uint8_t llid_idx, uint32_t cnt_epn_dns_pkt_2048_4095_index_0)
{
    uint32_t reg_xxv_epn_dns_pkt_2048_4095_index=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_dns_pkt_2048_4095_index = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DNS_PKT_2048_4095_INDEX, CNT_EPN_DNS_PKT_2048_4095_INDEX_0, reg_xxv_epn_dns_pkt_2048_4095_index, cnt_epn_dns_pkt_2048_4095_index_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_DNS_PKT_2048_4095_INDEX, reg_xxv_epn_dns_pkt_2048_4095_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_pkt_2048_4095_index_get(uint8_t llid_idx, uint32_t *cnt_epn_dns_pkt_2048_4095_index_0)
{
    uint32_t reg_xxv_epn_dns_pkt_2048_4095_index=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_pkt_2048_4095_index_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_DNS_PKT_2048_4095_INDEX, reg_xxv_epn_dns_pkt_2048_4095_index);

    *cnt_epn_dns_pkt_2048_4095_index_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DNS_PKT_2048_4095_INDEX, CNT_EPN_DNS_PKT_2048_4095_INDEX_0, reg_xxv_epn_dns_pkt_2048_4095_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_pkt_4096_8191_index_set(uint8_t llid_idx, uint32_t cnt_epn_dns_pkt_4096_8191_index_0)
{
    uint32_t reg_xxv_epn_dns_pkt_4096_8191_index=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_dns_pkt_4096_8191_index = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DNS_PKT_4096_8191_INDEX, CNT_EPN_DNS_PKT_4096_8191_INDEX_0, reg_xxv_epn_dns_pkt_4096_8191_index, cnt_epn_dns_pkt_4096_8191_index_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_DNS_PKT_4096_8191_INDEX, reg_xxv_epn_dns_pkt_4096_8191_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_pkt_4096_8191_index_get(uint8_t llid_idx, uint32_t *cnt_epn_dns_pkt_4096_8191_index_0)
{
    uint32_t reg_xxv_epn_dns_pkt_4096_8191_index=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_pkt_4096_8191_index_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_DNS_PKT_4096_8191_INDEX, reg_xxv_epn_dns_pkt_4096_8191_index);

    *cnt_epn_dns_pkt_4096_8191_index_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DNS_PKT_4096_8191_INDEX, CNT_EPN_DNS_PKT_4096_8191_INDEX_0, reg_xxv_epn_dns_pkt_4096_8191_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_pkt_above_8191_index_set(uint8_t llid_idx, uint32_t cnt_epn_dns_pkt_above_8191_index_0)
{
    uint32_t reg_xxv_epn_dns_pkt_above_8191_index=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_dns_pkt_above_8191_index = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_DNS_PKT_ABOVE_8191_INDEX, CNT_EPN_DNS_PKT_ABOVE_8191_INDEX_0, reg_xxv_epn_dns_pkt_above_8191_index, cnt_epn_dns_pkt_above_8191_index_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_DNS_PKT_ABOVE_8191_INDEX, reg_xxv_epn_dns_pkt_above_8191_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_dns_pkt_above_8191_index_get(uint8_t llid_idx, uint32_t *cnt_epn_dns_pkt_above_8191_index_0)
{
    uint32_t reg_xxv_epn_dns_pkt_above_8191_index=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_dns_pkt_above_8191_index_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_DNS_PKT_ABOVE_8191_INDEX, reg_xxv_epn_dns_pkt_above_8191_index);

    *cnt_epn_dns_pkt_above_8191_index_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_DNS_PKT_ABOVE_8191_INDEX, CNT_EPN_DNS_PKT_ABOVE_8191_INDEX_0, reg_xxv_epn_dns_pkt_above_8191_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_broadcast_index_set(uint8_t llid_idx, uint32_t cnt_epn_ups_broadcast_index_0)
{
    uint32_t reg_xxv_epn_ups_broadcast_index=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_ups_broadcast_index = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_BROADCAST_INDEX, CNT_EPN_UPS_BROADCAST_INDEX_0, reg_xxv_epn_ups_broadcast_index, cnt_epn_ups_broadcast_index_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_UPS_BROADCAST_INDEX, reg_xxv_epn_ups_broadcast_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_broadcast_index_get(uint8_t llid_idx, uint32_t *cnt_epn_ups_broadcast_index_0)
{
    uint32_t reg_xxv_epn_ups_broadcast_index=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_ups_broadcast_index_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_UPS_BROADCAST_INDEX, reg_xxv_epn_ups_broadcast_index);

    *cnt_epn_ups_broadcast_index_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_BROADCAST_INDEX, CNT_EPN_UPS_BROADCAST_INDEX_0, reg_xxv_epn_ups_broadcast_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_multicast_index_set(uint8_t llid_idx, uint32_t cnt_epn_ups_multicast_index_0)
{
    uint32_t reg_xxv_epn_ups_multicast_index=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_ups_multicast_index = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_MULTICAST_INDEX, CNT_EPN_UPS_MULTICAST_INDEX_0, reg_xxv_epn_ups_multicast_index, cnt_epn_ups_multicast_index_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_UPS_MULTICAST_INDEX, reg_xxv_epn_ups_multicast_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_multicast_index_get(uint8_t llid_idx, uint32_t *cnt_epn_ups_multicast_index_0)
{
    uint32_t reg_xxv_epn_ups_multicast_index=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_ups_multicast_index_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_UPS_MULTICAST_INDEX, reg_xxv_epn_ups_multicast_index);

    *cnt_epn_ups_multicast_index_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_MULTICAST_INDEX, CNT_EPN_UPS_MULTICAST_INDEX_0, reg_xxv_epn_ups_multicast_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_envelope_index_set(uint8_t llid_idx, uint32_t cnt_epn_ups_envelopes_index_0)
{
    uint32_t reg_xxv_epn_ups_envelope_index=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_ups_envelope_index = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_ENVELOPE_INDEX, CNT_EPN_UPS_ENVELOPES_INDEX_0, reg_xxv_epn_ups_envelope_index, cnt_epn_ups_envelopes_index_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_UPS_ENVELOPE_INDEX, reg_xxv_epn_ups_envelope_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_envelope_index_get(uint8_t llid_idx, uint32_t *cnt_epn_ups_envelopes_index_0)
{
    uint32_t reg_xxv_epn_ups_envelope_index=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_ups_envelopes_index_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_UPS_ENVELOPE_INDEX, reg_xxv_epn_ups_envelope_index);

    *cnt_epn_ups_envelopes_index_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_ENVELOPE_INDEX, CNT_EPN_UPS_ENVELOPES_INDEX_0, reg_xxv_epn_ups_envelope_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_packets_index_set(uint8_t llid_idx, uint32_t cnt_epn_ups_packets_index_0)
{
    uint32_t reg_xxv_epn_ups_packets_index=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_ups_packets_index = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_PACKETS_INDEX, CNT_EPN_UPS_PACKETS_INDEX_0, reg_xxv_epn_ups_packets_index, cnt_epn_ups_packets_index_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_UPS_PACKETS_INDEX, reg_xxv_epn_ups_packets_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_packets_index_get(uint8_t llid_idx, uint32_t *cnt_epn_ups_packets_index_0)
{
    uint32_t reg_xxv_epn_ups_packets_index=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_ups_packets_index_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_UPS_PACKETS_INDEX, reg_xxv_epn_ups_packets_index);

    *cnt_epn_ups_packets_index_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_PACKETS_INDEX, CNT_EPN_UPS_PACKETS_INDEX_0, reg_xxv_epn_ups_packets_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_pkt_64_index_set(uint8_t llid_idx, uint32_t cnt_epn_ups_pkt_64_index_0)
{
    uint32_t reg_xxv_epn_ups_pkt_64_index=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_ups_pkt_64_index = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_PKT_64_INDEX, CNT_EPN_UPS_PKT_64_INDEX_0, reg_xxv_epn_ups_pkt_64_index, cnt_epn_ups_pkt_64_index_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_UPS_PKT_64_INDEX, reg_xxv_epn_ups_pkt_64_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_pkt_64_index_get(uint8_t llid_idx, uint32_t *cnt_epn_ups_pkt_64_index_0)
{
    uint32_t reg_xxv_epn_ups_pkt_64_index=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_ups_pkt_64_index_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_UPS_PKT_64_INDEX, reg_xxv_epn_ups_pkt_64_index);

    *cnt_epn_ups_pkt_64_index_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_PKT_64_INDEX, CNT_EPN_UPS_PKT_64_INDEX_0, reg_xxv_epn_ups_pkt_64_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_pkt_65_127_index_set(uint8_t llid_idx, uint32_t cnt_epn_ups_pkt_65_127_index_0)
{
    uint32_t reg_xxv_epn_ups_pkt_65_127_index=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_ups_pkt_65_127_index = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_PKT_65_127_INDEX, CNT_EPN_UPS_PKT_65_127_INDEX_0, reg_xxv_epn_ups_pkt_65_127_index, cnt_epn_ups_pkt_65_127_index_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_UPS_PKT_65_127_INDEX, reg_xxv_epn_ups_pkt_65_127_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_pkt_65_127_index_get(uint8_t llid_idx, uint32_t *cnt_epn_ups_pkt_65_127_index_0)
{
    uint32_t reg_xxv_epn_ups_pkt_65_127_index=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_ups_pkt_65_127_index_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_UPS_PKT_65_127_INDEX, reg_xxv_epn_ups_pkt_65_127_index);

    *cnt_epn_ups_pkt_65_127_index_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_PKT_65_127_INDEX, CNT_EPN_UPS_PKT_65_127_INDEX_0, reg_xxv_epn_ups_pkt_65_127_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_pkt_128_255_index_set(uint8_t llid_idx, uint32_t cnt_epn_ups_pkt_128_255_index_0)
{
    uint32_t reg_xxv_epn_ups_pkt_128_255_index=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_ups_pkt_128_255_index = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_PKT_128_255_INDEX, CNT_EPN_UPS_PKT_128_255_INDEX_0, reg_xxv_epn_ups_pkt_128_255_index, cnt_epn_ups_pkt_128_255_index_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_UPS_PKT_128_255_INDEX, reg_xxv_epn_ups_pkt_128_255_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_pkt_128_255_index_get(uint8_t llid_idx, uint32_t *cnt_epn_ups_pkt_128_255_index_0)
{
    uint32_t reg_xxv_epn_ups_pkt_128_255_index=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_ups_pkt_128_255_index_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_UPS_PKT_128_255_INDEX, reg_xxv_epn_ups_pkt_128_255_index);

    *cnt_epn_ups_pkt_128_255_index_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_PKT_128_255_INDEX, CNT_EPN_UPS_PKT_128_255_INDEX_0, reg_xxv_epn_ups_pkt_128_255_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_pkt_256_511_index_set(uint8_t llid_idx, uint32_t cnt_epn_ups_pkt_256_511_index_0)
{
    uint32_t reg_xxv_epn_ups_pkt_256_511_index=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_ups_pkt_256_511_index = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_PKT_256_511_INDEX, CNT_EPN_UPS_PKT_256_511_INDEX_0, reg_xxv_epn_ups_pkt_256_511_index, cnt_epn_ups_pkt_256_511_index_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_UPS_PKT_256_511_INDEX, reg_xxv_epn_ups_pkt_256_511_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_pkt_256_511_index_get(uint8_t llid_idx, uint32_t *cnt_epn_ups_pkt_256_511_index_0)
{
    uint32_t reg_xxv_epn_ups_pkt_256_511_index=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_ups_pkt_256_511_index_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_UPS_PKT_256_511_INDEX, reg_xxv_epn_ups_pkt_256_511_index);

    *cnt_epn_ups_pkt_256_511_index_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_PKT_256_511_INDEX, CNT_EPN_UPS_PKT_256_511_INDEX_0, reg_xxv_epn_ups_pkt_256_511_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_pkt_512_1023_index_set(uint8_t llid_idx, uint32_t cnt_epn_ups_pkt_512_1023_index_0)
{
    uint32_t reg_xxv_epn_ups_pkt_512_1023_index=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_ups_pkt_512_1023_index = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_PKT_512_1023_INDEX, CNT_EPN_UPS_PKT_512_1023_INDEX_0, reg_xxv_epn_ups_pkt_512_1023_index, cnt_epn_ups_pkt_512_1023_index_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_UPS_PKT_512_1023_INDEX, reg_xxv_epn_ups_pkt_512_1023_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_pkt_512_1023_index_get(uint8_t llid_idx, uint32_t *cnt_epn_ups_pkt_512_1023_index_0)
{
    uint32_t reg_xxv_epn_ups_pkt_512_1023_index=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_ups_pkt_512_1023_index_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_UPS_PKT_512_1023_INDEX, reg_xxv_epn_ups_pkt_512_1023_index);

    *cnt_epn_ups_pkt_512_1023_index_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_PKT_512_1023_INDEX, CNT_EPN_UPS_PKT_512_1023_INDEX_0, reg_xxv_epn_ups_pkt_512_1023_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_pkt_1024_2047_index_set(uint8_t llid_idx, uint32_t cnt_epn_ups_pkt_1024_2047_index_0)
{
    uint32_t reg_xxv_epn_ups_pkt_1024_2047_index=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_ups_pkt_1024_2047_index = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_PKT_1024_2047_INDEX, CNT_EPN_UPS_PKT_1024_2047_INDEX_0, reg_xxv_epn_ups_pkt_1024_2047_index, cnt_epn_ups_pkt_1024_2047_index_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_UPS_PKT_1024_2047_INDEX, reg_xxv_epn_ups_pkt_1024_2047_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_pkt_1024_2047_index_get(uint8_t llid_idx, uint32_t *cnt_epn_ups_pkt_1024_2047_index_0)
{
    uint32_t reg_xxv_epn_ups_pkt_1024_2047_index=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_ups_pkt_1024_2047_index_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_UPS_PKT_1024_2047_INDEX, reg_xxv_epn_ups_pkt_1024_2047_index);

    *cnt_epn_ups_pkt_1024_2047_index_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_PKT_1024_2047_INDEX, CNT_EPN_UPS_PKT_1024_2047_INDEX_0, reg_xxv_epn_ups_pkt_1024_2047_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_pkt_2048_4095_index_set(uint8_t llid_idx, uint32_t cnt_epn_ups_pkt_2048_4095_index_0)
{
    uint32_t reg_xxv_epn_ups_pkt_2048_4095_index=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_ups_pkt_2048_4095_index = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_PKT_2048_4095_INDEX, CNT_EPN_UPS_PKT_2048_4095_INDEX_0, reg_xxv_epn_ups_pkt_2048_4095_index, cnt_epn_ups_pkt_2048_4095_index_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_UPS_PKT_2048_4095_INDEX, reg_xxv_epn_ups_pkt_2048_4095_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_pkt_2048_4095_index_get(uint8_t llid_idx, uint32_t *cnt_epn_ups_pkt_2048_4095_index_0)
{
    uint32_t reg_xxv_epn_ups_pkt_2048_4095_index=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_ups_pkt_2048_4095_index_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_UPS_PKT_2048_4095_INDEX, reg_xxv_epn_ups_pkt_2048_4095_index);

    *cnt_epn_ups_pkt_2048_4095_index_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_PKT_2048_4095_INDEX, CNT_EPN_UPS_PKT_2048_4095_INDEX_0, reg_xxv_epn_ups_pkt_2048_4095_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_pkt_4096_8191_index_set(uint8_t llid_idx, uint32_t cnt_epn_ups_pkt_4096_8191_index_0)
{
    uint32_t reg_xxv_epn_ups_pkt_4096_8191_index=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_ups_pkt_4096_8191_index = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_PKT_4096_8191_INDEX, CNT_EPN_UPS_PKT_4096_8191_INDEX_0, reg_xxv_epn_ups_pkt_4096_8191_index, cnt_epn_ups_pkt_4096_8191_index_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_UPS_PKT_4096_8191_INDEX, reg_xxv_epn_ups_pkt_4096_8191_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_pkt_4096_8191_index_get(uint8_t llid_idx, uint32_t *cnt_epn_ups_pkt_4096_8191_index_0)
{
    uint32_t reg_xxv_epn_ups_pkt_4096_8191_index=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_ups_pkt_4096_8191_index_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_UPS_PKT_4096_8191_INDEX, reg_xxv_epn_ups_pkt_4096_8191_index);

    *cnt_epn_ups_pkt_4096_8191_index_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_PKT_4096_8191_INDEX, CNT_EPN_UPS_PKT_4096_8191_INDEX_0, reg_xxv_epn_ups_pkt_4096_8191_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_pkt_above_8191_index_set(uint8_t llid_idx, uint32_t cnt_epn_ups_pkt_above_8191_index_0)
{
    uint32_t reg_xxv_epn_ups_pkt_above_8191_index=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_ups_pkt_above_8191_index = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_PKT_ABOVE_8191_INDEX, CNT_EPN_UPS_PKT_ABOVE_8191_INDEX_0, reg_xxv_epn_ups_pkt_above_8191_index, cnt_epn_ups_pkt_above_8191_index_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_UPS_PKT_ABOVE_8191_INDEX, reg_xxv_epn_ups_pkt_above_8191_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_pkt_above_8191_index_get(uint8_t llid_idx, uint32_t *cnt_epn_ups_pkt_above_8191_index_0)
{
    uint32_t reg_xxv_epn_ups_pkt_above_8191_index=0;

#ifdef VALIDATE_PARMS
    if(!cnt_epn_ups_pkt_above_8191_index_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_UPS_PKT_ABOVE_8191_INDEX, reg_xxv_epn_ups_pkt_above_8191_index);

    *cnt_epn_ups_pkt_above_8191_index_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_PKT_ABOVE_8191_INDEX, CNT_EPN_UPS_PKT_ABOVE_8191_INDEX_0, reg_xxv_epn_ups_pkt_above_8191_index);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_glid_burst_limit_set(uint8_t llid_idx, uint32_t cfg_glid_burst_limit_0)
{
    uint32_t reg_xxv_epn_ups_glid_burst_limit=0;

#ifdef VALIDATE_PARMS
    if((llid_idx >= 32) ||
       (cfg_glid_burst_limit_0 >= _18BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_ups_glid_burst_limit = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_GLID_BURST_LIMIT, CFG_GLID_BURST_LIMIT_0, reg_xxv_epn_ups_glid_burst_limit, cfg_glid_burst_limit_0);

    RU_REG_RAM_WRITE(0, llid_idx, XXV_EPN, XXV_EPN_UPS_GLID_BURST_LIMIT, reg_xxv_epn_ups_glid_burst_limit);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_glid_burst_limit_get(uint8_t llid_idx, uint32_t *cfg_glid_burst_limit_0)
{
    uint32_t reg_xxv_epn_ups_glid_burst_limit=0;

#ifdef VALIDATE_PARMS
    if(!cfg_glid_burst_limit_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((llid_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, llid_idx, XXV_EPN, XXV_EPN_UPS_GLID_BURST_LIMIT, reg_xxv_epn_ups_glid_burst_limit);

    *cfg_glid_burst_limit_0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_GLID_BURST_LIMIT, CFG_GLID_BURST_LIMIT_0, reg_xxv_epn_ups_glid_burst_limit);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_config_set(uint8_t shaper_idx, uint32_t cfgshprate0, uint8_t cfgshpbstsize0)
{
    uint32_t reg_xxv_epn_ups_l1s_shp_config=0;

#ifdef VALIDATE_PARMS
    if((shaper_idx >= 32) ||
       (cfgshprate0 >= _23BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_ups_l1s_shp_config = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_L1S_SHP_CONFIG, CFGSHPRATE0, reg_xxv_epn_ups_l1s_shp_config, cfgshprate0);
    reg_xxv_epn_ups_l1s_shp_config = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_L1S_SHP_CONFIG, CFGSHPBSTSIZE0, reg_xxv_epn_ups_l1s_shp_config, cfgshpbstsize0);

    RU_REG_RAM_WRITE(0, shaper_idx, XXV_EPN, XXV_EPN_UPS_L1S_SHP_CONFIG, reg_xxv_epn_ups_l1s_shp_config);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_config_get(uint8_t shaper_idx, uint32_t *cfgshprate0, uint8_t *cfgshpbstsize0)
{
    uint32_t reg_xxv_epn_ups_l1s_shp_config=0;

#ifdef VALIDATE_PARMS
    if(!cfgshprate0 || !cfgshpbstsize0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((shaper_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, shaper_idx, XXV_EPN, XXV_EPN_UPS_L1S_SHP_CONFIG, reg_xxv_epn_ups_l1s_shp_config);

    *cfgshprate0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_L1S_SHP_CONFIG, CFGSHPRATE0, reg_xxv_epn_ups_l1s_shp_config);
    *cfgshpbstsize0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_L1S_SHP_CONFIG, CFGSHPBSTSIZE0, reg_xxv_epn_ups_l1s_shp_config);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_que_en_set(uint8_t shaper_idx, uint32_t cfgshpen0)
{
    uint32_t reg_xxv_epn_ups_l1s_shp_que_en=0;

#ifdef VALIDATE_PARMS
    if((shaper_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_ups_l1s_shp_que_en = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_L1S_SHP_QUE_EN, CFGSHPEN0, reg_xxv_epn_ups_l1s_shp_que_en, cfgshpen0);

    RU_REG_RAM_WRITE(0, shaper_idx, XXV_EPN, XXV_EPN_UPS_L1S_SHP_QUE_EN, reg_xxv_epn_ups_l1s_shp_que_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_que_en_get(uint8_t shaper_idx, uint32_t *cfgshpen0)
{
    uint32_t reg_xxv_epn_ups_l1s_shp_que_en=0;

#ifdef VALIDATE_PARMS
    if(!cfgshpen0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((shaper_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, shaper_idx, XXV_EPN, XXV_EPN_UPS_L1S_SHP_QUE_EN, reg_xxv_epn_ups_l1s_shp_que_en);

    *cfgshpen0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_L1S_SHP_QUE_EN, CFGSHPEN0, reg_xxv_epn_ups_l1s_shp_que_en);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_que_mask_set(uint8_t shaper_idx, uint32_t cfgshpmask0)
{
    uint32_t reg_xxv_epn_ups_l1s_shp_que_mask=0;

#ifdef VALIDATE_PARMS
    if((shaper_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_ups_l1s_shp_que_mask = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_L1S_SHP_QUE_MASK, CFGSHPMASK0, reg_xxv_epn_ups_l1s_shp_que_mask, cfgshpmask0);

    RU_REG_RAM_WRITE(0, shaper_idx, XXV_EPN, XXV_EPN_UPS_L1S_SHP_QUE_MASK, reg_xxv_epn_ups_l1s_shp_que_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_que_mask_get(uint8_t shaper_idx, uint32_t *cfgshpmask0)
{
    uint32_t reg_xxv_epn_ups_l1s_shp_que_mask=0;

#ifdef VALIDATE_PARMS
    if(!cfgshpmask0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((shaper_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, shaper_idx, XXV_EPN, XXV_EPN_UPS_L1S_SHP_QUE_MASK, reg_xxv_epn_ups_l1s_shp_que_mask);

    *cfgshpmask0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_L1S_SHP_QUE_MASK, CFGSHPMASK0, reg_xxv_epn_ups_l1s_shp_que_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_l2s_que_config_set(uint8_t queue_idx, uint16_t cfgl2squeend0, uint16_t cfgl2squestart0)
{
    uint32_t reg_xxv_epn_ups_l2s_que_config=0;

#ifdef VALIDATE_PARMS
    if((queue_idx >= 32) ||
       (cfgl2squeend0 >= _12BITS_MAX_VAL_) ||
       (cfgl2squestart0 >= _12BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_ups_l2s_que_config = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_L2S_QUE_CONFIG, CFGL2SQUEEND0, reg_xxv_epn_ups_l2s_que_config, cfgl2squeend0);
    reg_xxv_epn_ups_l2s_que_config = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_UPS_L2S_QUE_CONFIG, CFGL2SQUESTART0, reg_xxv_epn_ups_l2s_que_config, cfgl2squestart0);

    RU_REG_RAM_WRITE(0, queue_idx, XXV_EPN, XXV_EPN_UPS_L2S_QUE_CONFIG, reg_xxv_epn_ups_l2s_que_config);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_ups_l2s_que_config_get(uint8_t queue_idx, uint16_t *cfgl2squeend0, uint16_t *cfgl2squestart0)
{
    uint32_t reg_xxv_epn_ups_l2s_que_config=0;

#ifdef VALIDATE_PARMS
    if(!cfgl2squeend0 || !cfgl2squestart0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((queue_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, queue_idx, XXV_EPN, XXV_EPN_UPS_L2S_QUE_CONFIG, reg_xxv_epn_ups_l2s_que_config);

    *cfgl2squeend0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_L2S_QUE_CONFIG, CFGL2SQUEEND0, reg_xxv_epn_ups_l2s_que_config);
    *cfgl2squestart0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_UPS_L2S_QUE_CONFIG, CFGL2SQUESTART0, reg_xxv_epn_ups_l2s_que_config);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_queue_llid_map_set(uint8_t queue_idx, uint8_t cfgquellidmap0)
{
    uint32_t reg_xxv_epn_queue_llid_map=0;

#ifdef VALIDATE_PARMS
    if((queue_idx >= 32) ||
       (cfgquellidmap0 >= _5BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_epn_queue_llid_map = RU_FIELD_SET(0, XXV_EPN, XXV_EPN_QUEUE_LLID_MAP, CFGQUELLIDMAP0, reg_xxv_epn_queue_llid_map, cfgquellidmap0);

    RU_REG_RAM_WRITE(0, queue_idx, XXV_EPN, XXV_EPN_QUEUE_LLID_MAP, reg_xxv_epn_queue_llid_map);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_epn_xxv_epn_queue_llid_map_get(uint8_t queue_idx, uint8_t *cfgquellidmap0)
{
    uint32_t reg_xxv_epn_queue_llid_map=0;

#ifdef VALIDATE_PARMS
    if(!cfgquellidmap0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((queue_idx >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ(0, queue_idx, XXV_EPN, XXV_EPN_QUEUE_LLID_MAP, reg_xxv_epn_queue_llid_map);

    *cfgquellidmap0 = RU_FIELD_GET(0, XXV_EPN, XXV_EPN_QUEUE_LLID_MAP, CFGQUELLIDMAP0, reg_xxv_epn_queue_llid_map);

    return BDMF_ERR_OK;
}

#ifdef USE_BDMF_SHELL
enum
{
    BDMF_xxv_epn_spare,
    BDMF_xxv_epn_block_int,
    BDMF_xxv_epn_block_int_mask,
    BDMF_xxv_epn_ram_ecc_int,
    BDMF_xxv_epn_ram_ecc_int_mask,
    BDMF_xxv_epn_config,
    BDMF_xxv_epn_dns_config,
    BDMF_xxv_epn_dns_mpcp_time_out,
    BDMF_xxv_epn_ups_plid_value,
    BDMF_xxv_epn_ups_mlid_value,
    BDMF_xxv_epn_broadcast_llid_value,
    BDMF_xxv_epn_broadcast_mlid_value,
    BDMF_xxv_epn_broadcast_plid_value,
    BDMF_xxv_epn_ups_report_time_out,
    BDMF_xxv_epn_gnt_start_margin,
    BDMF_xxv_epn_min_gnt_start_margin,
    BDMF_xxv_epn_discovery_offset,
    BDMF_xxv_epn_discovery_queue,
    BDMF_xxv_epn_discovery_size,
    BDMF_xxv_epn_discovery_rssi_value,
    BDMF_xxv_epn_plid_gate_mpcp_rx_time,
    BDMF_xxv_epn_plid_gate_mpcp_correction,
    BDMF_xxv_epn_plid_gate_mpcp_time,
    BDMF_xxv_epn_dn_ts_offset_lo,
    BDMF_xxv_epn_dn_ts_offset_hi,
    BDMF_xxv_epn_dn_1588_timestamp_lo,
    BDMF_xxv_epn_dn_1588_timestamp_hi,
    BDMF_xxv_epn_rpt_da_lo,
    BDMF_xxv_epn_rpt_da_hi,
    BDMF_xxv_epn_rpt_sa_lo,
    BDMF_xxv_epn_rpt_sa_hi,
    BDMF_xxv_epn_cnt_discovery_gates_processed,
    BDMF_xxv_epn_cnt_dns_unmapped_bytes_lower,
    BDMF_xxv_epn_cnt_dns_unmapped_bytes_shadow,
    BDMF_xxv_epn_cnt_dns_unmapped_bytes_upper,
    BDMF_xxv_epn_cnt_dns_unmapped_packets,
    BDMF_xxv_epn_cnt_dns_unmapped_fcs_errors,
    BDMF_xxv_epn_cnt_dns_unmapped_gates,
    BDMF_xxv_epn_cnt_dns_unmapped_oversize,
    BDMF_xxv_epn_cnt_dns_unmapped_runts,
    BDMF_xxv_epn_cnt_dns_unmapped_oam,
    BDMF_xxv_epn_cnt_dns_unmapped_64,
    BDMF_xxv_epn_cnt_dns_unmapped_65_127,
    BDMF_xxv_epn_cnt_dns_unmapped_128_255,
    BDMF_xxv_epn_cnt_dns_unmapped_256_511,
    BDMF_xxv_epn_cnt_dns_unmapped_512_1023,
    BDMF_xxv_epn_cnt_dns_unmapped_1024_2047,
    BDMF_xxv_epn_cnt_dns_unmapped_2048_4095,
    BDMF_xxv_epn_cnt_dns_unmapped_4096_8191,
    BDMF_xxv_epn_cnt_dns_unmapped_above_8191,
    BDMF_xxv_epn_cnt_ups_bursts,
    BDMF_xxv_epn_cnt_ups_reports,
    BDMF_xxv_epn_cnt_ups_oam,
    BDMF_xxv_epn_xxvif_events_int,
    BDMF_xxv_epn_xxvif_events_int_mask,
    BDMF_xxv_xxvif_epn_events_int,
    BDMF_xxv_xxvif_epn_events_int_mask,
    BDMF_xxv_drx_gnt_states_int,
    BDMF_xxv_drx_gnt_states_int_mask,
    BDMF_xxv_drx_states_int,
    BDMF_xxv_drx_states_int_mask,
    BDMF_xxv_utx_states_int,
    BDMF_xxv_utx_states_int_mask,
    BDMF_xxv_epn_cfg_mpcp_time_stamp_corrections,
    BDMF_xxv_epn_cfg_mpcp_time_offset_alarm_threshold,
    BDMF_xxv_epn_cfg_upstream_per_packet_overhead,
    BDMF_xxv_epn_cfg_pause_frame_processing,
    BDMF_xxv_epn_cfg_tx_pause_time,
    BDMF_xxv_epn_cfg_tx_pause_refresh_time,
    BDMF_xxv_epn_cfg_pfc_frame_processing,
    BDMF_xxv_epn_cfg_tx_pfc_xoff_time,
    BDMF_xxv_epn_cfg_tx_pfc_refresh_time,
    BDMF_xxv_epn_rx_mac_ctl_sa_lo,
    BDMF_xxv_epn_rx_mac_ctl_sa_hi,
    BDMF_xxv_epn_pfc_xoff_int,
    BDMF_xxv_epn_pfc_xoff__mask,
    BDMF_xxv_epn_frag_min_pkt_len,
    BDMF_xxv_epn_glid_que_en_0,
    BDMF_xxv_epn_glid_que_en_1,
    BDMF_xxv_epn_glid_link_id_0,
    BDMF_xxv_epn_glid_link_id_1,
    BDMF_xxv_utx_states_hi_int,
    BDMF_xxv_utx_states_int_hi_mask,
    BDMF_xxv_epn_calculated_sync_pattern_hash,
    BDMF_xxv_epn_sync_pattern_hash,
    BDMF_xxv_epn_drx_channel_map,
    BDMF_xxv_epn_tx_l2s_que_empty,
    BDMF_xxv_epn_tx_l2s_que_full,
    BDMF_xxv_epn_l1_sva_overflow,
    BDMF_xxv_epn_l1_uva_overflow,
    BDMF_xxv_epn_l1_sva_bytes,
    BDMF_xxv_epn_l1_uva_bytes,
    BDMF_xxv_epn_tx_l1s_shp_dqu_empty,
    BDMF_xxv_epn_tx_l1s_unshaped_empty,
    BDMF_xxv_epn_tx_l2s_que_stopped,
    BDMF_xxv_epn_debug_l2s_ptr_sel,
    BDMF_xxv_epn_bbh_status_fifo_overflow,
    BDMF_xxv_epn_reset_l1_accumulator,
    BDMF_xxv_epn_l1_accumulator_sel,
    BDMF_xxv_epn_l2s_flush_config,
    BDMF_xxv_epn_reset_l2_rpt_fifo,
    BDMF_xxv_epn_data_port_command,
    BDMF_xxv_epn_data_port_address,
    BDMF_xxv_epn_data_port_data_0,
    BDMF_xxv_epn_pass_gates,
    BDMF_xxv_epn_frag_resisual_sync,
    BDMF_xxv_epn_snf_max_size,
    BDMF_xxv_epn_dns_config_llid,
    BDMF_xxv_epn_dns_llid_value,
    BDMF_xxv_epn_ups_config_llid,
    BDMF_xxv_epn_ups_interrupt,
    BDMF_xxv_epn_ups_interrupt_mask,
    BDMF_xxv_epn_dns_frame_rx_index,
    BDMF_xxv_epn_dns_fcs_error_index,
    BDMF_xxv_epn_dns_gates_index,
    BDMF_xxv_epn_dns_oversize_index,
    BDMF_xxv_epn_dns_oam_index,
    BDMF_xxv_epn_dns_runts_index,
    BDMF_xxv_epn_dns_pkt_64_index,
    BDMF_xxv_epn_dns_pkt_65_127_index,
    BDMF_xxv_epn_dns_pkt_256_511_index,
    BDMF_xxv_epn_dns_pkt_512_1023_index,
    BDMF_xxv_epn_dns_pkt_1024_2047_index,
    BDMF_xxv_epn_dns_pkt_2048_4095_index,
    BDMF_xxv_epn_dns_pkt_4096_8191_index,
    BDMF_xxv_epn_dns_pkt_above_8191_index,
    BDMF_xxv_epn_ups_broadcast_index,
    BDMF_xxv_epn_ups_multicast_index,
    BDMF_xxv_epn_ups_envelope_index,
    BDMF_xxv_epn_ups_packets_index,
    BDMF_xxv_epn_ups_pkt_64_index,
    BDMF_xxv_epn_ups_pkt_65_127_index,
    BDMF_xxv_epn_ups_pkt_128_255_index,
    BDMF_xxv_epn_ups_pkt_256_511_index,
    BDMF_xxv_epn_ups_pkt_512_1023_index,
    BDMF_xxv_epn_ups_pkt_1024_2047_index,
    BDMF_xxv_epn_ups_pkt_2048_4095_index,
    BDMF_xxv_epn_ups_pkt_4096_8191_index,
    BDMF_xxv_epn_ups_pkt_above_8191_index,
    BDMF_xxv_epn_ups_glid_burst_limit,
    BDMF_xxv_epn_ups_l1s_shp_config,
    BDMF_xxv_epn_ups_l1s_shp_que_en,
    BDMF_xxv_epn_ups_l1s_shp_que_mask,
    BDMF_xxv_epn_ups_l2s_que_config,
    BDMF_xxv_epn_queue_llid_map,
};

typedef enum
{
    bdmf_address_xxv_epn_spare,
    bdmf_address_xxv_epn_block_int,
    bdmf_address_xxv_epn_block_int_mask,
    bdmf_address_xxv_epn_ram_ecc_int,
    bdmf_address_xxv_epn_ram_ecc_int_mask,
    bdmf_address_xxv_epn_config,
    bdmf_address_xxv_epn_dns_config,
    bdmf_address_xxv_epn_dns_mpcp_time_out,
    bdmf_address_xxv_epn_ups_plid_value,
    bdmf_address_xxv_epn_ups_mlid_value,
    bdmf_address_xxv_epn_broadcast_llid_value,
    bdmf_address_xxv_epn_broadcast_mlid_value,
    bdmf_address_xxv_epn_broadcast_plid_value,
    bdmf_address_xxv_epn_ups_report_time_out,
    bdmf_address_xxv_epn_gnt_start_margin,
    bdmf_address_xxv_epn_min_gnt_start_margin,
    bdmf_address_xxv_epn_discovery_offset,
    bdmf_address_xxv_epn_discovery_queue,
    bdmf_address_xxv_epn_discovery_size,
    bdmf_address_xxv_epn_discovery_rssi_value,
    bdmf_address_xxv_epn_plid_gate_mpcp_rx_time,
    bdmf_address_xxv_epn_plid_gate_mpcp_correction,
    bdmf_address_xxv_epn_plid_gate_mpcp_time,
    bdmf_address_xxv_epn_dn_ts_offset_lo,
    bdmf_address_xxv_epn_dn_ts_offset_hi,
    bdmf_address_xxv_epn_dn_1588_timestamp_lo,
    bdmf_address_xxv_epn_dn_1588_timestamp_hi,
    bdmf_address_xxv_epn_rpt_da_lo,
    bdmf_address_xxv_epn_rpt_da_hi,
    bdmf_address_xxv_epn_rpt_sa_lo,
    bdmf_address_xxv_epn_rpt_sa_hi,
    bdmf_address_xxv_epn_cnt_discovery_gates_processed,
    bdmf_address_xxv_epn_cnt_dns_unmapped_bytes_lower,
    bdmf_address_xxv_epn_cnt_dns_unmapped_bytes_shadow,
    bdmf_address_xxv_epn_cnt_dns_unmapped_bytes_upper,
    bdmf_address_xxv_epn_cnt_dns_unmapped_packets,
    bdmf_address_xxv_epn_cnt_dns_unmapped_fcs_errors,
    bdmf_address_xxv_epn_cnt_dns_unmapped_gates,
    bdmf_address_xxv_epn_cnt_dns_unmapped_oversize,
    bdmf_address_xxv_epn_cnt_dns_unmapped_runts,
    bdmf_address_xxv_epn_cnt_dns_unmapped_oam,
    bdmf_address_xxv_epn_cnt_dns_unmapped_64,
    bdmf_address_xxv_epn_cnt_dns_unmapped_65_127,
    bdmf_address_xxv_epn_cnt_dns_unmapped_128_255,
    bdmf_address_xxv_epn_cnt_dns_unmapped_256_511,
    bdmf_address_xxv_epn_cnt_dns_unmapped_512_1023,
    bdmf_address_xxv_epn_cnt_dns_unmapped_1024_2047,
    bdmf_address_xxv_epn_cnt_dns_unmapped_2048_4095,
    bdmf_address_xxv_epn_cnt_dns_unmapped_4096_8191,
    bdmf_address_xxv_epn_cnt_dns_unmapped_above_8191,
    bdmf_address_xxv_epn_cnt_ups_bursts,
    bdmf_address_xxv_epn_cnt_ups_reports,
    bdmf_address_xxv_epn_cnt_ups_oam,
    bdmf_address_xxv_epn_xxvif_events_int,
    bdmf_address_xxv_epn_xxvif_events_int_mask,
    bdmf_address_xxv_xxvif_epn_events_int,
    bdmf_address_xxv_xxvif_epn_events_int_mask,
    bdmf_address_xxv_drx_gnt_states_int,
    bdmf_address_xxv_drx_gnt_states_int_mask,
    bdmf_address_xxv_drx_states_int,
    bdmf_address_xxv_drx_states_int_mask,
    bdmf_address_xxv_utx_states_int,
    bdmf_address_xxv_utx_states_int_mask,
    bdmf_address_xxv_epn_cfg_mpcp_time_stamp_corrections,
    bdmf_address_xxv_epn_cfg_mpcp_time_offset_alarm_threshold,
    bdmf_address_xxv_epn_cfg_upstream_per_packet_overhead,
    bdmf_address_xxv_epn_cfg_pause_frame_processing,
    bdmf_address_xxv_epn_cfg_tx_pause_time,
    bdmf_address_xxv_epn_cfg_tx_pause_refresh_time,
    bdmf_address_xxv_epn_cfg_pfc_frame_processing,
    bdmf_address_xxv_epn_cfg_tx_pfc_xoff_time,
    bdmf_address_xxv_epn_cfg_tx_pfc_refresh_time,
    bdmf_address_xxv_epn_rx_mac_ctl_sa_lo,
    bdmf_address_xxv_epn_rx_mac_ctl_sa_hi,
    bdmf_address_xxv_epn_pfc_xoff_int,
    bdmf_address_xxv_epn_pfc_xoff__mask,
    bdmf_address_xxv_epn_frag_min_pkt_len,
    bdmf_address_xxv_epn_glid_que_en_0,
    bdmf_address_xxv_epn_glid_que_en_1,
    bdmf_address_xxv_epn_glid_link_id_0,
    bdmf_address_xxv_epn_glid_link_id_1,
    bdmf_address_xxv_utx_states_hi_int,
    bdmf_address_xxv_utx_states_int_hi_mask,
    bdmf_address_xxv_epn_calculated_sync_pattern_hash,
    bdmf_address_xxv_epn_sync_pattern_hash,
    bdmf_address_xxv_epn_drx_channel_map,
    bdmf_address_xxv_epn_tx_l2s_que_empty,
    bdmf_address_xxv_epn_tx_l2s_que_full,
    bdmf_address_xxv_epn_l1_sva_overflow,
    bdmf_address_xxv_epn_l1_uva_overflow,
    bdmf_address_xxv_epn_l1_sva_bytes,
    bdmf_address_xxv_epn_l1_uva_bytes,
    bdmf_address_xxv_epn_tx_l1s_shp_dqu_empty,
    bdmf_address_xxv_epn_tx_l1s_unshaped_empty,
    bdmf_address_xxv_epn_tx_l2s_que_stopped,
    bdmf_address_xxv_epn_debug_l2s_ptr_sel,
    bdmf_address_xxv_epn_bbh_status_fifo_overflow,
    bdmf_address_xxv_epn_reset_l1_accumulator,
    bdmf_address_xxv_epn_l1_accumulator_sel,
    bdmf_address_xxv_epn_l2s_flush_config,
    bdmf_address_xxv_epn_reset_l2_rpt_fifo,
    bdmf_address_xxv_epn_data_port_command,
    bdmf_address_xxv_epn_data_port_address,
    bdmf_address_xxv_epn_data_port_data_0,
    bdmf_address_xxv_epn_pass_gates,
    bdmf_address_xxv_epn_frag_resisual_sync,
    bdmf_address_xxv_epn_snf_max_size,
    bdmf_address_xxv_epn_dns_config_llid,
    bdmf_address_xxv_epn_dns_llid_value,
    bdmf_address_xxv_epn_ups_config_llid,
    bdmf_address_xxv_epn_ups_interrupt,
    bdmf_address_xxv_epn_ups_interrupt_mask,
    bdmf_address_xxv_epn_dns_frame_rx_index,
    bdmf_address_xxv_epn_dns_fcs_error_index,
    bdmf_address_xxv_epn_dns_gates_index,
    bdmf_address_xxv_epn_dns_oversize_index,
    bdmf_address_xxv_epn_dns_oam_index,
    bdmf_address_xxv_epn_dns_runts_index,
    bdmf_address_xxv_epn_dns_pkt_64_index,
    bdmf_address_xxv_epn_dns_pkt_65_127_index,
    bdmf_address_xxv_epn_dns_pkt_256_511_index,
    bdmf_address_xxv_epn_dns_pkt_512_1023_index,
    bdmf_address_xxv_epn_dns_pkt_1024_2047_index,
    bdmf_address_xxv_epn_dns_pkt_2048_4095_index,
    bdmf_address_xxv_epn_dns_pkt_4096_8191_index,
    bdmf_address_xxv_epn_dns_pkt_above_8191_index,
    bdmf_address_xxv_epn_ups_broadcast_index,
    bdmf_address_xxv_epn_ups_multicast_index,
    bdmf_address_xxv_epn_ups_envelope_index,
    bdmf_address_xxv_epn_ups_packets_index,
    bdmf_address_xxv_epn_ups_pkt_64_index,
    bdmf_address_xxv_epn_ups_pkt_65_127_index,
    bdmf_address_xxv_epn_ups_pkt_128_255_index,
    bdmf_address_xxv_epn_ups_pkt_256_511_index,
    bdmf_address_xxv_epn_ups_pkt_512_1023_index,
    bdmf_address_xxv_epn_ups_pkt_1024_2047_index,
    bdmf_address_xxv_epn_ups_pkt_2048_4095_index,
    bdmf_address_xxv_epn_ups_pkt_4096_8191_index,
    bdmf_address_xxv_epn_ups_pkt_above_8191_index,
    bdmf_address_xxv_epn_ups_glid_burst_limit,
    bdmf_address_xxv_epn_ups_l1s_shp_config,
    bdmf_address_xxv_epn_ups_l1s_shp_que_en,
    bdmf_address_xxv_epn_ups_l1s_shp_que_mask,
    bdmf_address_xxv_epn_ups_l2s_que_config,
    bdmf_address_xxv_epn_queue_llid_map,
}
bdmf_address;

static int bcm_xxv_epn_cli_set(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err;

    switch(parm[0].value.unumber)
    {
    case BDMF_xxv_epn_spare:
        err = ag_drv_xxv_epn_xxv_epn_spare_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_block_int:
    {
        xxv_epn_xxv_epn_block_int xxv_epn_block_int = { .int_bbh_req_ready_err=parm[1].value.unumber, .int_bad_bbh_tx_llid=parm[2].value.unumber, .int_bbh_tx_ram_full=parm[3].value.unumber, .int_bad_bbh_tx_data_seq=parm[4].value.unumber, .dns_iwf_over_flow=parm[5].value.unumber, .intdportrdy=parm[6].value.unumber, .intl2sfifooverrun=parm[7].value.unumber, .int_new_sync_pattern_hash=parm[8].value.unumber, .int_upstream_paused=parm[9].value.unumber, .int_plid_gate_processed=parm[10].value.unumber, .int_mpcp_time_offset_alarm=parm[11].value.unumber, .int_xif_dns_undefined_transfer=parm[12].value.unumber, .int_xif_dns_abort_transfer=parm[13].value.unumber, .int_cgf_ram_sec_flag=parm[14].value.unumber, .drx_time_stamp_in_sync=parm[15].value.unumber, .drx_time_stamp_out_of_sync=parm[16].value.unumber};
        err = ag_drv_xxv_epn_xxv_epn_block_int_set(&xxv_epn_block_int);
        break;
    }
    case BDMF_xxv_epn_block_int_mask:
    {
        xxv_epn_xxv_epn_block_int_mask xxv_epn_block_int_mask = { .int_bbh_req_ready_err_mask=parm[1].value.unumber, .int_bad_bbh_tx_llid_mask=parm[2].value.unumber, .int_bbh_tx_ram_full_mask=parm[3].value.unumber, .int_bad_bbh_tx_data_seq_mask=parm[4].value.unumber, .dns_iwf_over_flow_mask=parm[5].value.unumber, .intdportrdymask=parm[6].value.unumber, .intl2sfifooverrunmask=parm[7].value.unumber, .int_new_sync_pattern_hash_int_mask=parm[8].value.unumber, .int_upstream_paused_int_mask=parm[9].value.unumber, .int_plid_gate_processed_int_mask=parm[10].value.unumber, .int_mpcp_time_offset_alarm_int_mask=parm[11].value.unumber, .int_xif_dns_undefined_transfer_int_mask=parm[12].value.unumber, .int_xif_dns_abort_transfer_int_mask=parm[13].value.unumber, .int_cgf_ram_sec_flag_int_mask=parm[14].value.unumber, .drx_time_stamp_in_sync_mask=parm[15].value.unumber, .drx_time_stamp_out_of_sync_mask=parm[16].value.unumber};
        err = ag_drv_xxv_epn_xxv_epn_block_int_mask_set(&xxv_epn_block_int_mask);
        break;
    }
    case BDMF_xxv_epn_ram_ecc_int:
        err = ag_drv_xxv_epn_xxv_epn_ram_ecc_int_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_ram_ecc_int_mask:
        err = ag_drv_xxv_epn_xxv_epn_ram_ecc_int_mask_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_config:
    {
        xxv_epn_xxv_epn_config xxv_epn_config = { .cfgengntscale=parm[1].value.unumber, .cfggntreduction=parm[2].value.unumber, .cfgengt7querpt=parm[3].value.unumber, .cfgenaqmsup=parm[4].value.unumber, .modipgpreamblebytes=parm[5].value.unumber, .cfgutxen=parm[6].value.unumber, .cfg_dns_iwf_en=parm[7].value.unumber, .cfg_dns_iwf_promiscuous_en=parm[8].value.unumber, .cfg_en_tx_fcs_append=parm[9].value.unumber, .cfg_coex_class_gen=parm[10].value.unumber, .cfg_coex_class_xen=parm[11].value.unumber, .cfg_match_sync_pattern_en=parm[12].value.unumber, .cfg_upstream_min_packet_fragmentation_en=parm[13].value.unumber, .cfg_upstream_fragmentation_off=parm[14].value.unumber, .cfg_dv_discovery_mode_en=parm[15].value.unumber, .cfg_disable_local_mpcp_time_check=parm[16].value.unumber, .cfg_discovery_25g_ups_en=parm[17].value.unumber, .cfg_discovery_10g_ups_en=parm[18].value.unumber, .cfg_en_1588_ts=parm[19].value.unumber, .cfg_epn_point_to_point_enable=parm[20].value.unumber};
        err = ag_drv_xxv_epn_xxv_epn_config_set(&xxv_epn_config);
        break;
    }
    case BDMF_xxv_epn_dns_config:
        err = ag_drv_xxv_epn_xxv_epn_dns_config_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case BDMF_xxv_epn_dns_mpcp_time_out:
        err = ag_drv_xxv_epn_xxv_epn_dns_mpcp_time_out_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_ups_plid_value:
        err = ag_drv_xxv_epn_xxv_epn_ups_plid_value_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_ups_mlid_value:
        err = ag_drv_xxv_epn_xxv_epn_ups_mlid_value_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_broadcast_llid_value:
        err = ag_drv_xxv_epn_xxv_epn_broadcast_llid_value_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_broadcast_mlid_value:
        err = ag_drv_xxv_epn_xxv_epn_broadcast_mlid_value_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_broadcast_plid_value:
        err = ag_drv_xxv_epn_xxv_epn_broadcast_plid_value_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_ups_report_time_out:
        err = ag_drv_xxv_epn_xxv_epn_ups_report_time_out_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_gnt_start_margin:
        err = ag_drv_xxv_epn_xxv_epn_gnt_start_margin_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_min_gnt_start_margin:
        err = ag_drv_xxv_epn_xxv_epn_min_gnt_start_margin_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_discovery_offset:
        err = ag_drv_xxv_epn_xxv_epn_discovery_offset_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_discovery_queue:
        err = ag_drv_xxv_epn_xxv_epn_discovery_queue_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_discovery_size:
        err = ag_drv_xxv_epn_xxv_epn_discovery_size_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_discovery_rssi_value:
        err = ag_drv_xxv_epn_xxv_epn_discovery_rssi_value_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_plid_gate_mpcp_rx_time:
        err = ag_drv_xxv_epn_xxv_epn_plid_gate_mpcp_rx_time_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_plid_gate_mpcp_correction:
        err = ag_drv_xxv_epn_xxv_epn_plid_gate_mpcp_correction_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_plid_gate_mpcp_time:
        err = ag_drv_xxv_epn_xxv_epn_plid_gate_mpcp_time_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_dn_ts_offset_lo:
        err = ag_drv_xxv_epn_xxv_epn_dn_ts_offset_lo_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_dn_ts_offset_hi:
        err = ag_drv_xxv_epn_xxv_epn_dn_ts_offset_hi_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_rpt_da_lo:
        err = ag_drv_xxv_epn_xxv_epn_rpt_da_lo_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_rpt_da_hi:
        err = ag_drv_xxv_epn_xxv_epn_rpt_da_hi_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_rpt_sa_lo:
        err = ag_drv_xxv_epn_xxv_epn_rpt_sa_lo_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_rpt_sa_hi:
        err = ag_drv_xxv_epn_xxv_epn_rpt_sa_hi_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_cnt_discovery_gates_processed:
        err = ag_drv_xxv_epn_xxv_epn_cnt_discovery_gates_processed_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_cnt_dns_unmapped_bytes_lower:
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_bytes_lower_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_cnt_dns_unmapped_bytes_shadow:
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_bytes_shadow_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_cnt_dns_unmapped_packets:
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_packets_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_cnt_dns_unmapped_fcs_errors:
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_fcs_errors_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_cnt_dns_unmapped_gates:
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_gates_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_cnt_dns_unmapped_oversize:
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_oversize_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_cnt_dns_unmapped_runts:
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_runts_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_cnt_dns_unmapped_oam:
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_oam_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_cnt_dns_unmapped_64:
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_64_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_cnt_dns_unmapped_65_127:
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_65_127_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_cnt_dns_unmapped_128_255:
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_128_255_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_cnt_dns_unmapped_256_511:
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_256_511_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_cnt_dns_unmapped_512_1023:
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_512_1023_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_cnt_dns_unmapped_1024_2047:
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_1024_2047_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_cnt_dns_unmapped_2048_4095:
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_2048_4095_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_cnt_dns_unmapped_4096_8191:
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_4096_8191_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_cnt_dns_unmapped_above_8191:
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_above_8191_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_cnt_ups_bursts:
        err = ag_drv_xxv_epn_xxv_epn_cnt_ups_bursts_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_cnt_ups_reports:
        err = ag_drv_xxv_epn_xxv_epn_cnt_ups_reports_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_cnt_ups_oam:
        err = ag_drv_xxv_epn_xxv_epn_cnt_ups_oam_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_xxvif_events_int:
        err = ag_drv_xxv_epn_xxv_epn_xxvif_events_int_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_xxvif_events_int_mask:
        err = ag_drv_xxv_epn_xxv_epn_xxvif_events_int_mask_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_xxvif_epn_events_int:
        err = ag_drv_xxv_epn_xxv_xxvif_epn_events_int_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_xxvif_epn_events_int_mask:
        err = ag_drv_xxv_epn_xxv_xxvif_epn_events_int_mask_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_drx_gnt_states_int:
        err = ag_drv_xxv_epn_xxv_drx_gnt_states_int_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_drx_gnt_states_int_mask:
        err = ag_drv_xxv_epn_xxv_drx_gnt_states_int_mask_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_drx_states_int:
        err = ag_drv_xxv_epn_xxv_drx_states_int_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_drx_states_int_mask:
        err = ag_drv_xxv_epn_xxv_drx_states_int_mask_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_utx_states_int:
        err = ag_drv_xxv_epn_xxv_utx_states_int_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_utx_states_int_mask:
        err = ag_drv_xxv_epn_xxv_utx_states_int_mask_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_cfg_mpcp_time_stamp_corrections:
        err = ag_drv_xxv_epn_xxv_epn_cfg_mpcp_time_stamp_corrections_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case BDMF_xxv_epn_cfg_mpcp_time_offset_alarm_threshold:
        err = ag_drv_xxv_epn_xxv_epn_cfg_mpcp_time_offset_alarm_threshold_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_cfg_upstream_per_packet_overhead:
        err = ag_drv_xxv_epn_xxv_epn_cfg_upstream_per_packet_overhead_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_cfg_pause_frame_processing:
    {
        xxv_epn_xxv_epn_cfg_pause_frame_processing xxv_epn_cfg_pause_frame_processing = { .cfg_tx_pause_force_on=parm[1].value.unumber, .cfg_tx_pause_refresh_en=parm[2].value.unumber, .cfg_rx_pass_pause_en=parm[3].value.unumber, .cfg_rx_pause_en=parm[4].value.unumber, .cfg_tx_pause_en_ext=parm[5].value.unumber};
        err = ag_drv_xxv_epn_xxv_epn_cfg_pause_frame_processing_set(&xxv_epn_cfg_pause_frame_processing);
        break;
    }
    case BDMF_xxv_epn_cfg_tx_pause_time:
        err = ag_drv_xxv_epn_xxv_epn_cfg_tx_pause_time_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_cfg_tx_pause_refresh_time:
        err = ag_drv_xxv_epn_xxv_epn_cfg_tx_pause_refresh_time_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_cfg_pfc_frame_processing:
    {
        xxv_epn_xxv_epn_cfg_pfc_frame_processing xxv_epn_cfg_pfc_frame_processing = { .cfg_rx_pfc_force_xon=parm[1].value.unumber, .cfg_tx_pfc_refresh_en=parm[2].value.unumber, .cfg_rx_pass_pfc_en=parm[3].value.unumber, .cfg_rx_pfc_en=parm[4].value.unumber, .cfg_tx_pfc_en=parm[5].value.unumber};
        err = ag_drv_xxv_epn_xxv_epn_cfg_pfc_frame_processing_set(&xxv_epn_cfg_pfc_frame_processing);
        break;
    }
    case BDMF_xxv_epn_cfg_tx_pfc_xoff_time:
        err = ag_drv_xxv_epn_xxv_epn_cfg_tx_pfc_xoff_time_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_cfg_tx_pfc_refresh_time:
        err = ag_drv_xxv_epn_xxv_epn_cfg_tx_pfc_refresh_time_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_rx_mac_ctl_sa_lo:
        err = ag_drv_xxv_epn_xxv_epn_rx_mac_ctl_sa_lo_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_rx_mac_ctl_sa_hi:
        err = ag_drv_xxv_epn_xxv_epn_rx_mac_ctl_sa_hi_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_pfc_xoff_int:
        err = ag_drv_xxv_epn_xxv_epn_pfc_xoff_int_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_pfc_xoff__mask:
        err = ag_drv_xxv_epn_xxv_epn_pfc_xoff__mask_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_frag_min_pkt_len:
        err = ag_drv_xxv_epn_xxv_epn_frag_min_pkt_len_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_glid_que_en_0:
        err = ag_drv_xxv_epn_xxv_epn_glid_que_en_0_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_glid_que_en_1:
        err = ag_drv_xxv_epn_xxv_epn_glid_que_en_1_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_glid_link_id_0:
        err = ag_drv_xxv_epn_xxv_epn_glid_link_id_0_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_glid_link_id_1:
        err = ag_drv_xxv_epn_xxv_epn_glid_link_id_1_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_utx_states_hi_int:
        err = ag_drv_xxv_epn_xxv_utx_states_hi_int_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_utx_states_int_hi_mask:
        err = ag_drv_xxv_epn_xxv_utx_states_int_hi_mask_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_calculated_sync_pattern_hash:
        err = ag_drv_xxv_epn_xxv_epn_calculated_sync_pattern_hash_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_sync_pattern_hash:
        err = ag_drv_xxv_epn_xxv_epn_sync_pattern_hash_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_drx_channel_map:
        err = ag_drv_xxv_epn_xxv_epn_drx_channel_map_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_debug_l2s_ptr_sel:
        err = ag_drv_xxv_epn_xxv_epn_debug_l2s_ptr_sel_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_reset_l1_accumulator:
        err = ag_drv_xxv_epn_xxv_epn_reset_l1_accumulator_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_l1_accumulator_sel:
        err = ag_drv_xxv_epn_xxv_epn_l1_accumulator_sel_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_l2s_flush_config:
        err = ag_drv_xxv_epn_xxv_epn_l2s_flush_config_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case BDMF_xxv_epn_reset_l2_rpt_fifo:
        err = ag_drv_xxv_epn_xxv_epn_reset_l2_rpt_fifo_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_data_port_command:
        err = ag_drv_xxv_epn_xxv_epn_data_port_command_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case BDMF_xxv_epn_data_port_address:
        err = ag_drv_xxv_epn_xxv_epn_data_port_address_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_data_port_data_0:
        err = ag_drv_xxv_epn_xxv_epn_data_port_data_0_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_pass_gates:
        err = ag_drv_xxv_epn_xxv_epn_pass_gates_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_frag_resisual_sync:
        err = ag_drv_xxv_epn_xxv_epn_frag_resisual_sync_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_snf_max_size:
        err = ag_drv_xxv_epn_xxv_epn_snf_max_size_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_epn_dns_config_llid:
        err = ag_drv_xxv_epn_xxv_epn_dns_config_llid_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case BDMF_xxv_epn_dns_llid_value:
        err = ag_drv_xxv_epn_xxv_epn_dns_llid_value_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_ups_config_llid:
        err = ag_drv_xxv_epn_xxv_epn_ups_config_llid_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case BDMF_xxv_epn_ups_interrupt:
    {
        xxv_epn_xxv_epn_ups_interrupt xxv_epn_ups_interrupt = { .ups_snf_queue_not_empty_0=parm[2].value.unumber, .ups_snf_queue_empty_0=parm[3].value.unumber, .chrono_gnt_out_of_order_0=parm[4].value.unumber, .chrono_gnt_too_far_abort_0=parm[5].value.unumber, .chrono_gnt_time_out_0=parm[6].value.unumber, .chrono_gnt_full_abort_0=parm[7].value.unumber, .gnt_missed_slot_0=parm[8].value.unumber};
        err = ag_drv_xxv_epn_xxv_epn_ups_interrupt_set(parm[1].value.unumber, &xxv_epn_ups_interrupt);
        break;
    }
    case BDMF_xxv_epn_ups_interrupt_mask:
    {
        xxv_epn_xxv_epn_ups_interrupt_mask xxv_epn_ups_interrupt_mask = { .ups_snf_queue_not_empty_mask_0=parm[2].value.unumber, .ups_snf_queue_empty_mask_0=parm[3].value.unumber, .chrono_gnt_out_of_order_int_mask_0=parm[4].value.unumber, .chrono_gnt_too_far_abort_int_mask_0=parm[5].value.unumber, .chrono_gnt_time_out_int_mask_0=parm[6].value.unumber, .chrono_gnt_full_abort_int_mask_0=parm[7].value.unumber, .gnt_missed_slot_int_mask_0=parm[8].value.unumber};
        err = ag_drv_xxv_epn_xxv_epn_ups_interrupt_mask_set(parm[1].value.unumber, &xxv_epn_ups_interrupt_mask);
        break;
    }
    case BDMF_xxv_epn_dns_frame_rx_index:
        err = ag_drv_xxv_epn_xxv_epn_dns_frame_rx_index_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_dns_fcs_error_index:
        err = ag_drv_xxv_epn_xxv_epn_dns_fcs_error_index_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_dns_gates_index:
        err = ag_drv_xxv_epn_xxv_epn_dns_gates_index_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_dns_oversize_index:
        err = ag_drv_xxv_epn_xxv_epn_dns_oversize_index_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_dns_oam_index:
        err = ag_drv_xxv_epn_xxv_epn_dns_oam_index_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_dns_runts_index:
        err = ag_drv_xxv_epn_xxv_epn_dns_runts_index_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_dns_pkt_64_index:
        err = ag_drv_xxv_epn_xxv_epn_dns_pkt_64_index_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_dns_pkt_65_127_index:
        err = ag_drv_xxv_epn_xxv_epn_dns_pkt_65_127_index_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_dns_pkt_256_511_index:
        err = ag_drv_xxv_epn_xxv_epn_dns_pkt_256_511_index_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_dns_pkt_512_1023_index:
        err = ag_drv_xxv_epn_xxv_epn_dns_pkt_512_1023_index_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_dns_pkt_1024_2047_index:
        err = ag_drv_xxv_epn_xxv_epn_dns_pkt_1024_2047_index_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_dns_pkt_2048_4095_index:
        err = ag_drv_xxv_epn_xxv_epn_dns_pkt_2048_4095_index_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_dns_pkt_4096_8191_index:
        err = ag_drv_xxv_epn_xxv_epn_dns_pkt_4096_8191_index_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_dns_pkt_above_8191_index:
        err = ag_drv_xxv_epn_xxv_epn_dns_pkt_above_8191_index_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_ups_broadcast_index:
        err = ag_drv_xxv_epn_xxv_epn_ups_broadcast_index_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_ups_multicast_index:
        err = ag_drv_xxv_epn_xxv_epn_ups_multicast_index_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_ups_envelope_index:
        err = ag_drv_xxv_epn_xxv_epn_ups_envelope_index_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_ups_packets_index:
        err = ag_drv_xxv_epn_xxv_epn_ups_packets_index_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_ups_pkt_64_index:
        err = ag_drv_xxv_epn_xxv_epn_ups_pkt_64_index_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_ups_pkt_65_127_index:
        err = ag_drv_xxv_epn_xxv_epn_ups_pkt_65_127_index_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_ups_pkt_128_255_index:
        err = ag_drv_xxv_epn_xxv_epn_ups_pkt_128_255_index_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_ups_pkt_256_511_index:
        err = ag_drv_xxv_epn_xxv_epn_ups_pkt_256_511_index_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_ups_pkt_512_1023_index:
        err = ag_drv_xxv_epn_xxv_epn_ups_pkt_512_1023_index_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_ups_pkt_1024_2047_index:
        err = ag_drv_xxv_epn_xxv_epn_ups_pkt_1024_2047_index_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_ups_pkt_2048_4095_index:
        err = ag_drv_xxv_epn_xxv_epn_ups_pkt_2048_4095_index_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_ups_pkt_4096_8191_index:
        err = ag_drv_xxv_epn_xxv_epn_ups_pkt_4096_8191_index_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_ups_pkt_above_8191_index:
        err = ag_drv_xxv_epn_xxv_epn_ups_pkt_above_8191_index_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_ups_glid_burst_limit:
        err = ag_drv_xxv_epn_xxv_epn_ups_glid_burst_limit_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_ups_l1s_shp_config:
        err = ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_config_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case BDMF_xxv_epn_ups_l1s_shp_que_en:
        err = ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_que_en_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_ups_l1s_shp_que_mask:
        err = ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_que_mask_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_epn_ups_l2s_que_config:
        err = ag_drv_xxv_epn_xxv_epn_ups_l2s_que_config_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case BDMF_xxv_epn_queue_llid_map:
        err = ag_drv_xxv_epn_xxv_epn_queue_llid_map_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

static int bcm_xxv_epn_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err;

    switch(parm[0].value.unumber)
    {
    case BDMF_xxv_epn_spare:
    {
        uint32_t cfg_xxv_epn_spare_regs;
        err = ag_drv_xxv_epn_xxv_epn_spare_get(&cfg_xxv_epn_spare_regs);
        bdmf_session_print(session, "cfg_xxv_epn_spare_regs = %u = 0x%x\n", cfg_xxv_epn_spare_regs, cfg_xxv_epn_spare_regs);
        break;
    }
    case BDMF_xxv_epn_block_int:
    {
        xxv_epn_xxv_epn_block_int xxv_epn_block_int;
        err = ag_drv_xxv_epn_xxv_epn_block_int_get(&xxv_epn_block_int);
        bdmf_session_print(session, "int_bbh_req_ready_err = %u = 0x%x\n", xxv_epn_block_int.int_bbh_req_ready_err, xxv_epn_block_int.int_bbh_req_ready_err);
        bdmf_session_print(session, "int_bad_bbh_tx_llid = %u = 0x%x\n", xxv_epn_block_int.int_bad_bbh_tx_llid, xxv_epn_block_int.int_bad_bbh_tx_llid);
        bdmf_session_print(session, "int_bbh_tx_ram_full = %u = 0x%x\n", xxv_epn_block_int.int_bbh_tx_ram_full, xxv_epn_block_int.int_bbh_tx_ram_full);
        bdmf_session_print(session, "int_bad_bbh_tx_data_seq = %u = 0x%x\n", xxv_epn_block_int.int_bad_bbh_tx_data_seq, xxv_epn_block_int.int_bad_bbh_tx_data_seq);
        bdmf_session_print(session, "dns_iwf_over_flow = %u = 0x%x\n", xxv_epn_block_int.dns_iwf_over_flow, xxv_epn_block_int.dns_iwf_over_flow);
        bdmf_session_print(session, "intdportrdy = %u = 0x%x\n", xxv_epn_block_int.intdportrdy, xxv_epn_block_int.intdportrdy);
        bdmf_session_print(session, "intl2sfifooverrun = %u = 0x%x\n", xxv_epn_block_int.intl2sfifooverrun, xxv_epn_block_int.intl2sfifooverrun);
        bdmf_session_print(session, "int_new_sync_pattern_hash = %u = 0x%x\n", xxv_epn_block_int.int_new_sync_pattern_hash, xxv_epn_block_int.int_new_sync_pattern_hash);
        bdmf_session_print(session, "int_upstream_paused = %u = 0x%x\n", xxv_epn_block_int.int_upstream_paused, xxv_epn_block_int.int_upstream_paused);
        bdmf_session_print(session, "int_plid_gate_processed = %u = 0x%x\n", xxv_epn_block_int.int_plid_gate_processed, xxv_epn_block_int.int_plid_gate_processed);
        bdmf_session_print(session, "int_mpcp_time_offset_alarm = %u = 0x%x\n", xxv_epn_block_int.int_mpcp_time_offset_alarm, xxv_epn_block_int.int_mpcp_time_offset_alarm);
        bdmf_session_print(session, "int_xif_dns_undefined_transfer = %u = 0x%x\n", xxv_epn_block_int.int_xif_dns_undefined_transfer, xxv_epn_block_int.int_xif_dns_undefined_transfer);
        bdmf_session_print(session, "int_xif_dns_abort_transfer = %u = 0x%x\n", xxv_epn_block_int.int_xif_dns_abort_transfer, xxv_epn_block_int.int_xif_dns_abort_transfer);
        bdmf_session_print(session, "int_cgf_ram_sec_flag = %u = 0x%x\n", xxv_epn_block_int.int_cgf_ram_sec_flag, xxv_epn_block_int.int_cgf_ram_sec_flag);
        bdmf_session_print(session, "drx_time_stamp_in_sync = %u = 0x%x\n", xxv_epn_block_int.drx_time_stamp_in_sync, xxv_epn_block_int.drx_time_stamp_in_sync);
        bdmf_session_print(session, "drx_time_stamp_out_of_sync = %u = 0x%x\n", xxv_epn_block_int.drx_time_stamp_out_of_sync, xxv_epn_block_int.drx_time_stamp_out_of_sync);
        break;
    }
    case BDMF_xxv_epn_block_int_mask:
    {
        xxv_epn_xxv_epn_block_int_mask xxv_epn_block_int_mask;
        err = ag_drv_xxv_epn_xxv_epn_block_int_mask_get(&xxv_epn_block_int_mask);
        bdmf_session_print(session, "int_bbh_req_ready_err_mask = %u = 0x%x\n", xxv_epn_block_int_mask.int_bbh_req_ready_err_mask, xxv_epn_block_int_mask.int_bbh_req_ready_err_mask);
        bdmf_session_print(session, "int_bad_bbh_tx_llid_mask = %u = 0x%x\n", xxv_epn_block_int_mask.int_bad_bbh_tx_llid_mask, xxv_epn_block_int_mask.int_bad_bbh_tx_llid_mask);
        bdmf_session_print(session, "int_bbh_tx_ram_full_mask = %u = 0x%x\n", xxv_epn_block_int_mask.int_bbh_tx_ram_full_mask, xxv_epn_block_int_mask.int_bbh_tx_ram_full_mask);
        bdmf_session_print(session, "int_bad_bbh_tx_data_seq_mask = %u = 0x%x\n", xxv_epn_block_int_mask.int_bad_bbh_tx_data_seq_mask, xxv_epn_block_int_mask.int_bad_bbh_tx_data_seq_mask);
        bdmf_session_print(session, "dns_iwf_over_flow_mask = %u = 0x%x\n", xxv_epn_block_int_mask.dns_iwf_over_flow_mask, xxv_epn_block_int_mask.dns_iwf_over_flow_mask);
        bdmf_session_print(session, "intdportrdymask = %u = 0x%x\n", xxv_epn_block_int_mask.intdportrdymask, xxv_epn_block_int_mask.intdportrdymask);
        bdmf_session_print(session, "intl2sfifooverrunmask = %u = 0x%x\n", xxv_epn_block_int_mask.intl2sfifooverrunmask, xxv_epn_block_int_mask.intl2sfifooverrunmask);
        bdmf_session_print(session, "int_new_sync_pattern_hash_int_mask = %u = 0x%x\n", xxv_epn_block_int_mask.int_new_sync_pattern_hash_int_mask, xxv_epn_block_int_mask.int_new_sync_pattern_hash_int_mask);
        bdmf_session_print(session, "int_upstream_paused_int_mask = %u = 0x%x\n", xxv_epn_block_int_mask.int_upstream_paused_int_mask, xxv_epn_block_int_mask.int_upstream_paused_int_mask);
        bdmf_session_print(session, "int_plid_gate_processed_int_mask = %u = 0x%x\n", xxv_epn_block_int_mask.int_plid_gate_processed_int_mask, xxv_epn_block_int_mask.int_plid_gate_processed_int_mask);
        bdmf_session_print(session, "int_mpcp_time_offset_alarm_int_mask = %u = 0x%x\n", xxv_epn_block_int_mask.int_mpcp_time_offset_alarm_int_mask, xxv_epn_block_int_mask.int_mpcp_time_offset_alarm_int_mask);
        bdmf_session_print(session, "int_xif_dns_undefined_transfer_int_mask = %u = 0x%x\n", xxv_epn_block_int_mask.int_xif_dns_undefined_transfer_int_mask, xxv_epn_block_int_mask.int_xif_dns_undefined_transfer_int_mask);
        bdmf_session_print(session, "int_xif_dns_abort_transfer_int_mask = %u = 0x%x\n", xxv_epn_block_int_mask.int_xif_dns_abort_transfer_int_mask, xxv_epn_block_int_mask.int_xif_dns_abort_transfer_int_mask);
        bdmf_session_print(session, "int_cgf_ram_sec_flag_int_mask = %u = 0x%x\n", xxv_epn_block_int_mask.int_cgf_ram_sec_flag_int_mask, xxv_epn_block_int_mask.int_cgf_ram_sec_flag_int_mask);
        bdmf_session_print(session, "drx_time_stamp_in_sync_mask = %u = 0x%x\n", xxv_epn_block_int_mask.drx_time_stamp_in_sync_mask, xxv_epn_block_int_mask.drx_time_stamp_in_sync_mask);
        bdmf_session_print(session, "drx_time_stamp_out_of_sync_mask = %u = 0x%x\n", xxv_epn_block_int_mask.drx_time_stamp_out_of_sync_mask, xxv_epn_block_int_mask.drx_time_stamp_out_of_sync_mask);
        break;
    }
    case BDMF_xxv_epn_ram_ecc_int:
    {
        uint32_t epn_ram_ecc_int;
        err = ag_drv_xxv_epn_xxv_epn_ram_ecc_int_get(&epn_ram_ecc_int);
        bdmf_session_print(session, "epn_ram_ecc_int = %u = 0x%x\n", epn_ram_ecc_int, epn_ram_ecc_int);
        break;
    }
    case BDMF_xxv_epn_ram_ecc_int_mask:
    {
        uint8_t epn_ram_ecc_int_mask;
        err = ag_drv_xxv_epn_xxv_epn_ram_ecc_int_mask_get(&epn_ram_ecc_int_mask);
        bdmf_session_print(session, "epn_ram_ecc_int_mask = %u = 0x%x\n", epn_ram_ecc_int_mask, epn_ram_ecc_int_mask);
        break;
    }
    case BDMF_xxv_epn_config:
    {
        xxv_epn_xxv_epn_config xxv_epn_config;
        err = ag_drv_xxv_epn_xxv_epn_config_get(&xxv_epn_config);
        bdmf_session_print(session, "cfgengntscale = %u = 0x%x\n", xxv_epn_config.cfgengntscale, xxv_epn_config.cfgengntscale);
        bdmf_session_print(session, "cfggntreduction = %u = 0x%x\n", xxv_epn_config.cfggntreduction, xxv_epn_config.cfggntreduction);
        bdmf_session_print(session, "cfgengt7querpt = %u = 0x%x\n", xxv_epn_config.cfgengt7querpt, xxv_epn_config.cfgengt7querpt);
        bdmf_session_print(session, "cfgenaqmsup = %u = 0x%x\n", xxv_epn_config.cfgenaqmsup, xxv_epn_config.cfgenaqmsup);
        bdmf_session_print(session, "modipgpreamblebytes = %u = 0x%x\n", xxv_epn_config.modipgpreamblebytes, xxv_epn_config.modipgpreamblebytes);
        bdmf_session_print(session, "cfgutxen = %u = 0x%x\n", xxv_epn_config.cfgutxen, xxv_epn_config.cfgutxen);
        bdmf_session_print(session, "cfg_dns_iwf_en = %u = 0x%x\n", xxv_epn_config.cfg_dns_iwf_en, xxv_epn_config.cfg_dns_iwf_en);
        bdmf_session_print(session, "cfg_dns_iwf_promiscuous_en = %u = 0x%x\n", xxv_epn_config.cfg_dns_iwf_promiscuous_en, xxv_epn_config.cfg_dns_iwf_promiscuous_en);
        bdmf_session_print(session, "cfg_en_tx_fcs_append = %u = 0x%x\n", xxv_epn_config.cfg_en_tx_fcs_append, xxv_epn_config.cfg_en_tx_fcs_append);
        bdmf_session_print(session, "cfg_coex_class_gen = %u = 0x%x\n", xxv_epn_config.cfg_coex_class_gen, xxv_epn_config.cfg_coex_class_gen);
        bdmf_session_print(session, "cfg_coex_class_xen = %u = 0x%x\n", xxv_epn_config.cfg_coex_class_xen, xxv_epn_config.cfg_coex_class_xen);
        bdmf_session_print(session, "cfg_match_sync_pattern_en = %u = 0x%x\n", xxv_epn_config.cfg_match_sync_pattern_en, xxv_epn_config.cfg_match_sync_pattern_en);
        bdmf_session_print(session, "cfg_upstream_min_packet_fragmentation_en = %u = 0x%x\n", xxv_epn_config.cfg_upstream_min_packet_fragmentation_en, xxv_epn_config.cfg_upstream_min_packet_fragmentation_en);
        bdmf_session_print(session, "cfg_upstream_fragmentation_off = %u = 0x%x\n", xxv_epn_config.cfg_upstream_fragmentation_off, xxv_epn_config.cfg_upstream_fragmentation_off);
        bdmf_session_print(session, "cfg_dv_discovery_mode_en = %u = 0x%x\n", xxv_epn_config.cfg_dv_discovery_mode_en, xxv_epn_config.cfg_dv_discovery_mode_en);
        bdmf_session_print(session, "cfg_disable_local_mpcp_time_check = %u = 0x%x\n", xxv_epn_config.cfg_disable_local_mpcp_time_check, xxv_epn_config.cfg_disable_local_mpcp_time_check);
        bdmf_session_print(session, "cfg_discovery_25g_ups_en = %u = 0x%x\n", xxv_epn_config.cfg_discovery_25g_ups_en, xxv_epn_config.cfg_discovery_25g_ups_en);
        bdmf_session_print(session, "cfg_discovery_10g_ups_en = %u = 0x%x\n", xxv_epn_config.cfg_discovery_10g_ups_en, xxv_epn_config.cfg_discovery_10g_ups_en);
        bdmf_session_print(session, "cfg_en_1588_ts = %u = 0x%x\n", xxv_epn_config.cfg_en_1588_ts, xxv_epn_config.cfg_en_1588_ts);
        bdmf_session_print(session, "cfg_epn_point_to_point_enable = %u = 0x%x\n", xxv_epn_config.cfg_epn_point_to_point_enable, xxv_epn_config.cfg_epn_point_to_point_enable);
        break;
    }
    case BDMF_xxv_epn_dns_config:
    {
        bdmf_boolean cfg_dns_chrono_grant_fifo_en;
        bdmf_boolean cfg_dns_drop_unmapped_llid;
        bdmf_boolean cfg_dns_drop_scb;
        bdmf_boolean cfg_dns_disable;
        err = ag_drv_xxv_epn_xxv_epn_dns_config_get(&cfg_dns_chrono_grant_fifo_en, &cfg_dns_drop_unmapped_llid, &cfg_dns_drop_scb, &cfg_dns_disable);
        bdmf_session_print(session, "cfg_dns_chrono_grant_fifo_en = %u = 0x%x\n", cfg_dns_chrono_grant_fifo_en, cfg_dns_chrono_grant_fifo_en);
        bdmf_session_print(session, "cfg_dns_drop_unmapped_llid = %u = 0x%x\n", cfg_dns_drop_unmapped_llid, cfg_dns_drop_unmapped_llid);
        bdmf_session_print(session, "cfg_dns_drop_scb = %u = 0x%x\n", cfg_dns_drop_scb, cfg_dns_drop_scb);
        bdmf_session_print(session, "cfg_dns_disable = %u = 0x%x\n", cfg_dns_disable, cfg_dns_disable);
        break;
    }
    case BDMF_xxv_epn_dns_mpcp_time_out:
    {
        uint32_t cfg_dns_mpcp_time_out;
        err = ag_drv_xxv_epn_xxv_epn_dns_mpcp_time_out_get(&cfg_dns_mpcp_time_out);
        bdmf_session_print(session, "cfg_dns_mpcp_time_out = %u = 0x%x\n", cfg_dns_mpcp_time_out, cfg_dns_mpcp_time_out);
        break;
    }
    case BDMF_xxv_epn_ups_plid_value:
    {
        bdmf_boolean cfg_ups_plid_mpcp_update_en;
        uint16_t cfg_ups_plid_value;
        err = ag_drv_xxv_epn_xxv_epn_ups_plid_value_get(&cfg_ups_plid_mpcp_update_en, &cfg_ups_plid_value);
        bdmf_session_print(session, "cfg_ups_plid_mpcp_update_en = %u = 0x%x\n", cfg_ups_plid_mpcp_update_en, cfg_ups_plid_mpcp_update_en);
        bdmf_session_print(session, "cfg_ups_plid_value = %u = 0x%x\n", cfg_ups_plid_value, cfg_ups_plid_value);
        break;
    }
    case BDMF_xxv_epn_ups_mlid_value:
    {
        bdmf_boolean cfg_ups_mlid_mpcp_update_en;
        uint16_t cfg_ups_mlid_value;
        err = ag_drv_xxv_epn_xxv_epn_ups_mlid_value_get(&cfg_ups_mlid_mpcp_update_en, &cfg_ups_mlid_value);
        bdmf_session_print(session, "cfg_ups_mlid_mpcp_update_en = %u = 0x%x\n", cfg_ups_mlid_mpcp_update_en, cfg_ups_mlid_mpcp_update_en);
        bdmf_session_print(session, "cfg_ups_mlid_value = %u = 0x%x\n", cfg_ups_mlid_value, cfg_ups_mlid_value);
        break;
    }
    case BDMF_xxv_epn_broadcast_llid_value:
    {
        bdmf_boolean cfg_broadcast_llid_mpcp_update_en;
        uint16_t cfg_broadcast_llid_value;
        err = ag_drv_xxv_epn_xxv_epn_broadcast_llid_value_get(&cfg_broadcast_llid_mpcp_update_en, &cfg_broadcast_llid_value);
        bdmf_session_print(session, "cfg_broadcast_llid_mpcp_update_en = %u = 0x%x\n", cfg_broadcast_llid_mpcp_update_en, cfg_broadcast_llid_mpcp_update_en);
        bdmf_session_print(session, "cfg_broadcast_llid_value = %u = 0x%x\n", cfg_broadcast_llid_value, cfg_broadcast_llid_value);
        break;
    }
    case BDMF_xxv_epn_broadcast_mlid_value:
    {
        bdmf_boolean cfg_broadcast_mlid_mpcp_update_en;
        uint16_t cfg_broadcast_mlid_value;
        err = ag_drv_xxv_epn_xxv_epn_broadcast_mlid_value_get(&cfg_broadcast_mlid_mpcp_update_en, &cfg_broadcast_mlid_value);
        bdmf_session_print(session, "cfg_broadcast_mlid_mpcp_update_en = %u = 0x%x\n", cfg_broadcast_mlid_mpcp_update_en, cfg_broadcast_mlid_mpcp_update_en);
        bdmf_session_print(session, "cfg_broadcast_mlid_value = %u = 0x%x\n", cfg_broadcast_mlid_value, cfg_broadcast_mlid_value);
        break;
    }
    case BDMF_xxv_epn_broadcast_plid_value:
    {
        bdmf_boolean cfg_broadcast_plid_mpcp_update_en;
        uint16_t cfg_broadcast_plid_value;
        err = ag_drv_xxv_epn_xxv_epn_broadcast_plid_value_get(&cfg_broadcast_plid_mpcp_update_en, &cfg_broadcast_plid_value);
        bdmf_session_print(session, "cfg_broadcast_plid_mpcp_update_en = %u = 0x%x\n", cfg_broadcast_plid_mpcp_update_en, cfg_broadcast_plid_mpcp_update_en);
        bdmf_session_print(session, "cfg_broadcast_plid_value = %u = 0x%x\n", cfg_broadcast_plid_value, cfg_broadcast_plid_value);
        break;
    }
    case BDMF_xxv_epn_ups_report_time_out:
    {
        uint32_t cfg_ups_report_time_out;
        err = ag_drv_xxv_epn_xxv_epn_ups_report_time_out_get(&cfg_ups_report_time_out);
        bdmf_session_print(session, "cfg_ups_report_time_out = %u = 0x%x\n", cfg_ups_report_time_out, cfg_ups_report_time_out);
        break;
    }
    case BDMF_xxv_epn_gnt_start_margin:
    {
        uint16_t cfg_gnt_gnt_start_margin_2;
        uint16_t cfg_gnt_gnt_start_margin;
        err = ag_drv_xxv_epn_xxv_epn_gnt_start_margin_get(&cfg_gnt_gnt_start_margin_2, &cfg_gnt_gnt_start_margin);
        bdmf_session_print(session, "cfg_gnt_gnt_start_margin_2 = %u = 0x%x\n", cfg_gnt_gnt_start_margin_2, cfg_gnt_gnt_start_margin_2);
        bdmf_session_print(session, "cfg_gnt_gnt_start_margin = %u = 0x%x\n", cfg_gnt_gnt_start_margin, cfg_gnt_gnt_start_margin);
        break;
    }
    case BDMF_xxv_epn_min_gnt_start_margin:
    {
        uint16_t cfg_gnt_min_gnt_start_margin;
        err = ag_drv_xxv_epn_xxv_epn_min_gnt_start_margin_get(&cfg_gnt_min_gnt_start_margin);
        bdmf_session_print(session, "cfg_gnt_min_gnt_start_margin = %u = 0x%x\n", cfg_gnt_min_gnt_start_margin, cfg_gnt_min_gnt_start_margin);
        break;
    }
    case BDMF_xxv_epn_discovery_offset:
    {
        uint32_t cfg_discovery_grant_offset;
        err = ag_drv_xxv_epn_xxv_epn_discovery_offset_get(&cfg_discovery_grant_offset);
        bdmf_session_print(session, "cfg_discovery_grant_offset = %u = 0x%x\n", cfg_discovery_grant_offset, cfg_discovery_grant_offset);
        break;
    }
    case BDMF_xxv_epn_discovery_queue:
    {
        uint8_t cfg_discovery_queue;
        err = ag_drv_xxv_epn_xxv_epn_discovery_queue_get(&cfg_discovery_queue);
        bdmf_session_print(session, "cfg_discovery_queue = %u = 0x%x\n", cfg_discovery_queue, cfg_discovery_queue);
        break;
    }
    case BDMF_xxv_epn_discovery_size:
    {
        uint8_t cfg_discovery_grant_size;
        err = ag_drv_xxv_epn_xxv_epn_discovery_size_get(&cfg_discovery_grant_size);
        bdmf_session_print(session, "cfg_discovery_grant_size = %u = 0x%x\n", cfg_discovery_grant_size, cfg_discovery_grant_size);
        break;
    }
    case BDMF_xxv_epn_discovery_rssi_value:
    {
        uint16_t cfg_discovery_rssi_value;
        err = ag_drv_xxv_epn_xxv_epn_discovery_rssi_value_get(&cfg_discovery_rssi_value);
        bdmf_session_print(session, "cfg_discovery_rssi_value = %u = 0x%x\n", cfg_discovery_rssi_value, cfg_discovery_rssi_value);
        break;
    }
    case BDMF_xxv_epn_plid_gate_mpcp_rx_time:
    {
        uint32_t drx_plid_gate_mpcp_rx_time;
        err = ag_drv_xxv_epn_xxv_epn_plid_gate_mpcp_rx_time_get(&drx_plid_gate_mpcp_rx_time);
        bdmf_session_print(session, "drx_plid_gate_mpcp_rx_time = %u = 0x%x\n", drx_plid_gate_mpcp_rx_time, drx_plid_gate_mpcp_rx_time);
        break;
    }
    case BDMF_xxv_epn_plid_gate_mpcp_correction:
    {
        uint32_t drx_plid_gate_mpcp_correction;
        err = ag_drv_xxv_epn_xxv_epn_plid_gate_mpcp_correction_get(&drx_plid_gate_mpcp_correction);
        bdmf_session_print(session, "drx_plid_gate_mpcp_correction = %u = 0x%x\n", drx_plid_gate_mpcp_correction, drx_plid_gate_mpcp_correction);
        break;
    }
    case BDMF_xxv_epn_plid_gate_mpcp_time:
    {
        uint32_t drx_plid_gate_mpcp_time;
        err = ag_drv_xxv_epn_xxv_epn_plid_gate_mpcp_time_get(&drx_plid_gate_mpcp_time);
        bdmf_session_print(session, "drx_plid_gate_mpcp_time = %u = 0x%x\n", drx_plid_gate_mpcp_time, drx_plid_gate_mpcp_time);
        break;
    }
    case BDMF_xxv_epn_dn_ts_offset_lo:
    {
        uint32_t cfg_down_ts_offset_lo;
        err = ag_drv_xxv_epn_xxv_epn_dn_ts_offset_lo_get(&cfg_down_ts_offset_lo);
        bdmf_session_print(session, "cfg_down_ts_offset_lo = %u = 0x%x\n", cfg_down_ts_offset_lo, cfg_down_ts_offset_lo);
        break;
    }
    case BDMF_xxv_epn_dn_ts_offset_hi:
    {
        uint16_t cfg_down_ts_offset_hi;
        err = ag_drv_xxv_epn_xxv_epn_dn_ts_offset_hi_get(&cfg_down_ts_offset_hi);
        bdmf_session_print(session, "cfg_down_ts_offset_hi = %u = 0x%x\n", cfg_down_ts_offset_hi, cfg_down_ts_offset_hi);
        break;
    }
    case BDMF_xxv_epn_dn_1588_timestamp_lo:
    {
        uint32_t dn_1588_ts_lo;
        err = ag_drv_xxv_epn_xxv_epn_dn_1588_timestamp_lo_get(&dn_1588_ts_lo);
        bdmf_session_print(session, "dn_1588_ts_lo = %u = 0x%x\n", dn_1588_ts_lo, dn_1588_ts_lo);
        break;
    }
    case BDMF_xxv_epn_dn_1588_timestamp_hi:
    {
        uint16_t dn_1588_ts_hi;
        err = ag_drv_xxv_epn_xxv_epn_dn_1588_timestamp_hi_get(&dn_1588_ts_hi);
        bdmf_session_print(session, "dn_1588_ts_hi = %u = 0x%x\n", dn_1588_ts_hi, dn_1588_ts_hi);
        break;
    }
    case BDMF_xxv_epn_rpt_da_lo:
    {
        uint32_t cfg_epn_rpt_da_lo;
        err = ag_drv_xxv_epn_xxv_epn_rpt_da_lo_get(&cfg_epn_rpt_da_lo);
        bdmf_session_print(session, "cfg_epn_rpt_da_lo = %u = 0x%x\n", cfg_epn_rpt_da_lo, cfg_epn_rpt_da_lo);
        break;
    }
    case BDMF_xxv_epn_rpt_da_hi:
    {
        uint16_t cfg_epn_rpt_da_hi;
        err = ag_drv_xxv_epn_xxv_epn_rpt_da_hi_get(&cfg_epn_rpt_da_hi);
        bdmf_session_print(session, "cfg_epn_rpt_da_hi = %u = 0x%x\n", cfg_epn_rpt_da_hi, cfg_epn_rpt_da_hi);
        break;
    }
    case BDMF_xxv_epn_rpt_sa_lo:
    {
        uint32_t cfg_epn_rpt_sa_lo;
        err = ag_drv_xxv_epn_xxv_epn_rpt_sa_lo_get(&cfg_epn_rpt_sa_lo);
        bdmf_session_print(session, "cfg_epn_rpt_sa_lo = %u = 0x%x\n", cfg_epn_rpt_sa_lo, cfg_epn_rpt_sa_lo);
        break;
    }
    case BDMF_xxv_epn_rpt_sa_hi:
    {
        uint16_t cfg_epn_rpt_sa_hi;
        err = ag_drv_xxv_epn_xxv_epn_rpt_sa_hi_get(&cfg_epn_rpt_sa_hi);
        bdmf_session_print(session, "cfg_epn_rpt_sa_hi = %u = 0x%x\n", cfg_epn_rpt_sa_hi, cfg_epn_rpt_sa_hi);
        break;
    }
    case BDMF_xxv_epn_cnt_discovery_gates_processed:
    {
        uint32_t cnt_epn_discovery_gates_processed;
        err = ag_drv_xxv_epn_xxv_epn_cnt_discovery_gates_processed_get(&cnt_epn_discovery_gates_processed);
        bdmf_session_print(session, "cnt_epn_discovery_gates_processed = %u = 0x%x\n", cnt_epn_discovery_gates_processed, cnt_epn_discovery_gates_processed);
        break;
    }
    case BDMF_xxv_epn_cnt_dns_unmapped_bytes_lower:
    {
        uint32_t cnt_epn_dns_unmapped_bytes_lo;
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_bytes_lower_get(&cnt_epn_dns_unmapped_bytes_lo);
        bdmf_session_print(session, "cnt_epn_dns_unmapped_bytes_lo = %u = 0x%x\n", cnt_epn_dns_unmapped_bytes_lo, cnt_epn_dns_unmapped_bytes_lo);
        break;
    }
    case BDMF_xxv_epn_cnt_dns_unmapped_bytes_shadow:
    {
        uint16_t cnt_epn_dns_unmapped_bytes_shadow;
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_bytes_shadow_get(&cnt_epn_dns_unmapped_bytes_shadow);
        bdmf_session_print(session, "cnt_epn_dns_unmapped_bytes_shadow = %u = 0x%x\n", cnt_epn_dns_unmapped_bytes_shadow, cnt_epn_dns_unmapped_bytes_shadow);
        break;
    }
    case BDMF_xxv_epn_cnt_dns_unmapped_bytes_upper:
    {
        uint16_t cnt_epn_dns_unmapped_bytes_hi;
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_bytes_upper_get(&cnt_epn_dns_unmapped_bytes_hi);
        bdmf_session_print(session, "cnt_epn_dns_unmapped_bytes_hi = %u = 0x%x\n", cnt_epn_dns_unmapped_bytes_hi, cnt_epn_dns_unmapped_bytes_hi);
        break;
    }
    case BDMF_xxv_epn_cnt_dns_unmapped_packets:
    {
        uint32_t cnt_epn_dns_unmapped_packets;
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_packets_get(&cnt_epn_dns_unmapped_packets);
        bdmf_session_print(session, "cnt_epn_dns_unmapped_packets = %u = 0x%x\n", cnt_epn_dns_unmapped_packets, cnt_epn_dns_unmapped_packets);
        break;
    }
    case BDMF_xxv_epn_cnt_dns_unmapped_fcs_errors:
    {
        uint32_t cnt_epn_dns_unmapped_fcs_errors;
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_fcs_errors_get(&cnt_epn_dns_unmapped_fcs_errors);
        bdmf_session_print(session, "cnt_epn_dns_unmapped_fcs_errors = %u = 0x%x\n", cnt_epn_dns_unmapped_fcs_errors, cnt_epn_dns_unmapped_fcs_errors);
        break;
    }
    case BDMF_xxv_epn_cnt_dns_unmapped_gates:
    {
        uint32_t cnt_epn_dns_unmapped_gates;
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_gates_get(&cnt_epn_dns_unmapped_gates);
        bdmf_session_print(session, "cnt_epn_dns_unmapped_gates = %u = 0x%x\n", cnt_epn_dns_unmapped_gates, cnt_epn_dns_unmapped_gates);
        break;
    }
    case BDMF_xxv_epn_cnt_dns_unmapped_oversize:
    {
        uint32_t cnt_epn_dns_unmapped_oversize;
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_oversize_get(&cnt_epn_dns_unmapped_oversize);
        bdmf_session_print(session, "cnt_epn_dns_unmapped_oversize = %u = 0x%x\n", cnt_epn_dns_unmapped_oversize, cnt_epn_dns_unmapped_oversize);
        break;
    }
    case BDMF_xxv_epn_cnt_dns_unmapped_runts:
    {
        uint32_t cnt_epn_dns_unmapped_runts;
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_runts_get(&cnt_epn_dns_unmapped_runts);
        bdmf_session_print(session, "cnt_epn_dns_unmapped_runts = %u = 0x%x\n", cnt_epn_dns_unmapped_runts, cnt_epn_dns_unmapped_runts);
        break;
    }
    case BDMF_xxv_epn_cnt_dns_unmapped_oam:
    {
        uint32_t cnt_epn_dns_unmapped_oam;
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_oam_get(&cnt_epn_dns_unmapped_oam);
        bdmf_session_print(session, "cnt_epn_dns_unmapped_oam = %u = 0x%x\n", cnt_epn_dns_unmapped_oam, cnt_epn_dns_unmapped_oam);
        break;
    }
    case BDMF_xxv_epn_cnt_dns_unmapped_64:
    {
        uint32_t cnt_epn_dns_unmapped_64;
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_64_get(&cnt_epn_dns_unmapped_64);
        bdmf_session_print(session, "cnt_epn_dns_unmapped_64 = %u = 0x%x\n", cnt_epn_dns_unmapped_64, cnt_epn_dns_unmapped_64);
        break;
    }
    case BDMF_xxv_epn_cnt_dns_unmapped_65_127:
    {
        uint32_t cnt_epn_dns_unmapped_65_127;
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_65_127_get(&cnt_epn_dns_unmapped_65_127);
        bdmf_session_print(session, "cnt_epn_dns_unmapped_65_127 = %u = 0x%x\n", cnt_epn_dns_unmapped_65_127, cnt_epn_dns_unmapped_65_127);
        break;
    }
    case BDMF_xxv_epn_cnt_dns_unmapped_128_255:
    {
        uint32_t cnt_epn_dns_unmapped_128_255;
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_128_255_get(&cnt_epn_dns_unmapped_128_255);
        bdmf_session_print(session, "cnt_epn_dns_unmapped_128_255 = %u = 0x%x\n", cnt_epn_dns_unmapped_128_255, cnt_epn_dns_unmapped_128_255);
        break;
    }
    case BDMF_xxv_epn_cnt_dns_unmapped_256_511:
    {
        uint32_t cnt_epn_dns_unmapped_256_511;
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_256_511_get(&cnt_epn_dns_unmapped_256_511);
        bdmf_session_print(session, "cnt_epn_dns_unmapped_256_511 = %u = 0x%x\n", cnt_epn_dns_unmapped_256_511, cnt_epn_dns_unmapped_256_511);
        break;
    }
    case BDMF_xxv_epn_cnt_dns_unmapped_512_1023:
    {
        uint32_t cnt_epn_dns_unmapped_512_1023;
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_512_1023_get(&cnt_epn_dns_unmapped_512_1023);
        bdmf_session_print(session, "cnt_epn_dns_unmapped_512_1023 = %u = 0x%x\n", cnt_epn_dns_unmapped_512_1023, cnt_epn_dns_unmapped_512_1023);
        break;
    }
    case BDMF_xxv_epn_cnt_dns_unmapped_1024_2047:
    {
        uint32_t cnt_epn_dns_unmapped_1024_2047;
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_1024_2047_get(&cnt_epn_dns_unmapped_1024_2047);
        bdmf_session_print(session, "cnt_epn_dns_unmapped_1024_2047 = %u = 0x%x\n", cnt_epn_dns_unmapped_1024_2047, cnt_epn_dns_unmapped_1024_2047);
        break;
    }
    case BDMF_xxv_epn_cnt_dns_unmapped_2048_4095:
    {
        uint32_t cnt_epn_dns_unmapped_2048_4095;
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_2048_4095_get(&cnt_epn_dns_unmapped_2048_4095);
        bdmf_session_print(session, "cnt_epn_dns_unmapped_2048_4095 = %u = 0x%x\n", cnt_epn_dns_unmapped_2048_4095, cnt_epn_dns_unmapped_2048_4095);
        break;
    }
    case BDMF_xxv_epn_cnt_dns_unmapped_4096_8191:
    {
        uint32_t cnt_epn_dns_unmapped_4096_8191;
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_4096_8191_get(&cnt_epn_dns_unmapped_4096_8191);
        bdmf_session_print(session, "cnt_epn_dns_unmapped_4096_8191 = %u = 0x%x\n", cnt_epn_dns_unmapped_4096_8191, cnt_epn_dns_unmapped_4096_8191);
        break;
    }
    case BDMF_xxv_epn_cnt_dns_unmapped_above_8191:
    {
        uint32_t cnt_epn_dns_unmapped_above_8191;
        err = ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_above_8191_get(&cnt_epn_dns_unmapped_above_8191);
        bdmf_session_print(session, "cnt_epn_dns_unmapped_above_8191 = %u = 0x%x\n", cnt_epn_dns_unmapped_above_8191, cnt_epn_dns_unmapped_above_8191);
        break;
    }
    case BDMF_xxv_epn_cnt_ups_bursts:
    {
        uint32_t cnt_epn_ups_bursts;
        err = ag_drv_xxv_epn_xxv_epn_cnt_ups_bursts_get(&cnt_epn_ups_bursts);
        bdmf_session_print(session, "cnt_epn_ups_bursts = %u = 0x%x\n", cnt_epn_ups_bursts, cnt_epn_ups_bursts);
        break;
    }
    case BDMF_xxv_epn_cnt_ups_reports:
    {
        uint32_t cnt_epn_ups_reports;
        err = ag_drv_xxv_epn_xxv_epn_cnt_ups_reports_get(&cnt_epn_ups_reports);
        bdmf_session_print(session, "cnt_epn_ups_reports = %u = 0x%x\n", cnt_epn_ups_reports, cnt_epn_ups_reports);
        break;
    }
    case BDMF_xxv_epn_cnt_ups_oam:
    {
        uint32_t cnt_epn_ups_oam;
        err = ag_drv_xxv_epn_xxv_epn_cnt_ups_oam_get(&cnt_epn_ups_oam);
        bdmf_session_print(session, "cnt_epn_ups_oam = %u = 0x%x\n", cnt_epn_ups_oam, cnt_epn_ups_oam);
        break;
    }
    case BDMF_xxv_epn_xxvif_events_int:
    {
        uint32_t epn_xxvif_events;
        err = ag_drv_xxv_epn_xxv_epn_xxvif_events_int_get(&epn_xxvif_events);
        bdmf_session_print(session, "epn_xxvif_events = %u = 0x%x\n", epn_xxvif_events, epn_xxvif_events);
        break;
    }
    case BDMF_xxv_epn_xxvif_events_int_mask:
    {
        uint32_t epn_xxvif_events_int_mask;
        err = ag_drv_xxv_epn_xxv_epn_xxvif_events_int_mask_get(&epn_xxvif_events_int_mask);
        bdmf_session_print(session, "epn_xxvif_events_int_mask = %u = 0x%x\n", epn_xxvif_events_int_mask, epn_xxvif_events_int_mask);
        break;
    }
    case BDMF_xxv_xxvif_epn_events_int:
    {
        uint32_t xxvif_epn_events;
        err = ag_drv_xxv_epn_xxv_xxvif_epn_events_int_get(&xxvif_epn_events);
        bdmf_session_print(session, "xxvif_epn_events = %u = 0x%x\n", xxvif_epn_events, xxvif_epn_events);
        break;
    }
    case BDMF_xxv_xxvif_epn_events_int_mask:
    {
        uint32_t xxvif_epn_events_int_mask;
        err = ag_drv_xxv_epn_xxv_xxvif_epn_events_int_mask_get(&xxvif_epn_events_int_mask);
        bdmf_session_print(session, "xxvif_epn_events_int_mask = %u = 0x%x\n", xxvif_epn_events_int_mask, xxvif_epn_events_int_mask);
        break;
    }
    case BDMF_xxv_drx_gnt_states_int:
    {
        uint8_t drx_gnt_states;
        err = ag_drv_xxv_epn_xxv_drx_gnt_states_int_get(&drx_gnt_states);
        bdmf_session_print(session, "drx_gnt_states = %u = 0x%x\n", drx_gnt_states, drx_gnt_states);
        break;
    }
    case BDMF_xxv_drx_gnt_states_int_mask:
    {
        uint8_t drx_gnt_states_int_mask;
        err = ag_drv_xxv_epn_xxv_drx_gnt_states_int_mask_get(&drx_gnt_states_int_mask);
        bdmf_session_print(session, "drx_gnt_states_int_mask = %u = 0x%x\n", drx_gnt_states_int_mask, drx_gnt_states_int_mask);
        break;
    }
    case BDMF_xxv_drx_states_int:
    {
        uint16_t drx_states;
        err = ag_drv_xxv_epn_xxv_drx_states_int_get(&drx_states);
        bdmf_session_print(session, "drx_states = %u = 0x%x\n", drx_states, drx_states);
        break;
    }
    case BDMF_xxv_drx_states_int_mask:
    {
        uint16_t drx_states_int_mask;
        err = ag_drv_xxv_epn_xxv_drx_states_int_mask_get(&drx_states_int_mask);
        bdmf_session_print(session, "drx_states_int_mask = %u = 0x%x\n", drx_states_int_mask, drx_states_int_mask);
        break;
    }
    case BDMF_xxv_utx_states_int:
    {
        uint32_t utx_states;
        err = ag_drv_xxv_epn_xxv_utx_states_int_get(&utx_states);
        bdmf_session_print(session, "utx_states = %u = 0x%x\n", utx_states, utx_states);
        break;
    }
    case BDMF_xxv_utx_states_int_mask:
    {
        uint32_t utx_states_int_mask;
        err = ag_drv_xxv_epn_xxv_utx_states_int_mask_get(&utx_states_int_mask);
        bdmf_session_print(session, "utx_states_int_mask = %u = 0x%x\n", utx_states_int_mask, utx_states_int_mask);
        break;
    }
    case BDMF_xxv_epn_cfg_mpcp_time_stamp_corrections:
    {
        bdmf_boolean cfg_ts_corr_disable;
        bdmf_boolean cfg_inc_ts_corr_disable;
        uint16_t cfg_max_time_stamp_delta;
        err = ag_drv_xxv_epn_xxv_epn_cfg_mpcp_time_stamp_corrections_get(&cfg_ts_corr_disable, &cfg_inc_ts_corr_disable, &cfg_max_time_stamp_delta);
        bdmf_session_print(session, "cfg_ts_corr_disable = %u = 0x%x\n", cfg_ts_corr_disable, cfg_ts_corr_disable);
        bdmf_session_print(session, "cfg_inc_ts_corr_disable = %u = 0x%x\n", cfg_inc_ts_corr_disable, cfg_inc_ts_corr_disable);
        bdmf_session_print(session, "cfg_max_time_stamp_delta = %u = 0x%x\n", cfg_max_time_stamp_delta, cfg_max_time_stamp_delta);
        break;
    }
    case BDMF_xxv_epn_cfg_mpcp_time_offset_alarm_threshold:
    {
        uint16_t cfg_time_stamp_offset_alarm_threshold;
        err = ag_drv_xxv_epn_xxv_epn_cfg_mpcp_time_offset_alarm_threshold_get(&cfg_time_stamp_offset_alarm_threshold);
        bdmf_session_print(session, "cfg_time_stamp_offset_alarm_threshold = %u = 0x%x\n", cfg_time_stamp_offset_alarm_threshold, cfg_time_stamp_offset_alarm_threshold);
        break;
    }
    case BDMF_xxv_epn_cfg_upstream_per_packet_overhead:
    {
        uint8_t cfg_upstream_per_packet_overhead;
        err = ag_drv_xxv_epn_xxv_epn_cfg_upstream_per_packet_overhead_get(&cfg_upstream_per_packet_overhead);
        bdmf_session_print(session, "cfg_upstream_per_packet_overhead = %u = 0x%x\n", cfg_upstream_per_packet_overhead, cfg_upstream_per_packet_overhead);
        break;
    }
    case BDMF_xxv_epn_cfg_pause_frame_processing:
    {
        xxv_epn_xxv_epn_cfg_pause_frame_processing xxv_epn_cfg_pause_frame_processing;
        err = ag_drv_xxv_epn_xxv_epn_cfg_pause_frame_processing_get(&xxv_epn_cfg_pause_frame_processing);
        bdmf_session_print(session, "cfg_tx_pause_force_on = %u = 0x%x\n", xxv_epn_cfg_pause_frame_processing.cfg_tx_pause_force_on, xxv_epn_cfg_pause_frame_processing.cfg_tx_pause_force_on);
        bdmf_session_print(session, "cfg_tx_pause_refresh_en = %u = 0x%x\n", xxv_epn_cfg_pause_frame_processing.cfg_tx_pause_refresh_en, xxv_epn_cfg_pause_frame_processing.cfg_tx_pause_refresh_en);
        bdmf_session_print(session, "cfg_rx_pass_pause_en = %u = 0x%x\n", xxv_epn_cfg_pause_frame_processing.cfg_rx_pass_pause_en, xxv_epn_cfg_pause_frame_processing.cfg_rx_pass_pause_en);
        bdmf_session_print(session, "cfg_rx_pause_en = %u = 0x%x\n", xxv_epn_cfg_pause_frame_processing.cfg_rx_pause_en, xxv_epn_cfg_pause_frame_processing.cfg_rx_pause_en);
        bdmf_session_print(session, "cfg_tx_pause_en_ext = %u = 0x%x\n", xxv_epn_cfg_pause_frame_processing.cfg_tx_pause_en_ext, xxv_epn_cfg_pause_frame_processing.cfg_tx_pause_en_ext);
        break;
    }
    case BDMF_xxv_epn_cfg_tx_pause_time:
    {
        uint16_t cfg_tx_pause_time;
        err = ag_drv_xxv_epn_xxv_epn_cfg_tx_pause_time_get(&cfg_tx_pause_time);
        bdmf_session_print(session, "cfg_tx_pause_time = %u = 0x%x\n", cfg_tx_pause_time, cfg_tx_pause_time);
        break;
    }
    case BDMF_xxv_epn_cfg_tx_pause_refresh_time:
    {
        uint32_t cfg_tx_pause_refresh_time;
        err = ag_drv_xxv_epn_xxv_epn_cfg_tx_pause_refresh_time_get(&cfg_tx_pause_refresh_time);
        bdmf_session_print(session, "cfg_tx_pause_refresh_time = %u = 0x%x\n", cfg_tx_pause_refresh_time, cfg_tx_pause_refresh_time);
        break;
    }
    case BDMF_xxv_epn_cfg_pfc_frame_processing:
    {
        xxv_epn_xxv_epn_cfg_pfc_frame_processing xxv_epn_cfg_pfc_frame_processing;
        err = ag_drv_xxv_epn_xxv_epn_cfg_pfc_frame_processing_get(&xxv_epn_cfg_pfc_frame_processing);
        bdmf_session_print(session, "cfg_rx_pfc_force_xon = %u = 0x%x\n", xxv_epn_cfg_pfc_frame_processing.cfg_rx_pfc_force_xon, xxv_epn_cfg_pfc_frame_processing.cfg_rx_pfc_force_xon);
        bdmf_session_print(session, "cfg_tx_pfc_refresh_en = %u = 0x%x\n", xxv_epn_cfg_pfc_frame_processing.cfg_tx_pfc_refresh_en, xxv_epn_cfg_pfc_frame_processing.cfg_tx_pfc_refresh_en);
        bdmf_session_print(session, "cfg_rx_pass_pfc_en = %u = 0x%x\n", xxv_epn_cfg_pfc_frame_processing.cfg_rx_pass_pfc_en, xxv_epn_cfg_pfc_frame_processing.cfg_rx_pass_pfc_en);
        bdmf_session_print(session, "cfg_rx_pfc_en = %u = 0x%x\n", xxv_epn_cfg_pfc_frame_processing.cfg_rx_pfc_en, xxv_epn_cfg_pfc_frame_processing.cfg_rx_pfc_en);
        bdmf_session_print(session, "cfg_tx_pfc_en = %u = 0x%x\n", xxv_epn_cfg_pfc_frame_processing.cfg_tx_pfc_en, xxv_epn_cfg_pfc_frame_processing.cfg_tx_pfc_en);
        break;
    }
    case BDMF_xxv_epn_cfg_tx_pfc_xoff_time:
    {
        uint16_t cfg_tx_pfc_xoff_time;
        err = ag_drv_xxv_epn_xxv_epn_cfg_tx_pfc_xoff_time_get(&cfg_tx_pfc_xoff_time);
        bdmf_session_print(session, "cfg_tx_pfc_xoff_time = %u = 0x%x\n", cfg_tx_pfc_xoff_time, cfg_tx_pfc_xoff_time);
        break;
    }
    case BDMF_xxv_epn_cfg_tx_pfc_refresh_time:
    {
        uint32_t cfg_tx_pfc_refresh_time;
        err = ag_drv_xxv_epn_xxv_epn_cfg_tx_pfc_refresh_time_get(&cfg_tx_pfc_refresh_time);
        bdmf_session_print(session, "cfg_tx_pfc_refresh_time = %u = 0x%x\n", cfg_tx_pfc_refresh_time, cfg_tx_pfc_refresh_time);
        break;
    }
    case BDMF_xxv_epn_rx_mac_ctl_sa_lo:
    {
        uint32_t cfg_rx_mac_ctl_sa_lo;
        err = ag_drv_xxv_epn_xxv_epn_rx_mac_ctl_sa_lo_get(&cfg_rx_mac_ctl_sa_lo);
        bdmf_session_print(session, "cfg_rx_mac_ctl_sa_lo = %u = 0x%x\n", cfg_rx_mac_ctl_sa_lo, cfg_rx_mac_ctl_sa_lo);
        break;
    }
    case BDMF_xxv_epn_rx_mac_ctl_sa_hi:
    {
        uint16_t cfg_rx_mac_ctl_sa_hi;
        err = ag_drv_xxv_epn_xxv_epn_rx_mac_ctl_sa_hi_get(&cfg_rx_mac_ctl_sa_hi);
        bdmf_session_print(session, "cfg_rx_mac_ctl_sa_hi = %u = 0x%x\n", cfg_rx_mac_ctl_sa_hi, cfg_rx_mac_ctl_sa_hi);
        break;
    }
    case BDMF_xxv_epn_pfc_xoff_int:
    {
        uint8_t epn_pfc_xoff_int;
        err = ag_drv_xxv_epn_xxv_epn_pfc_xoff_int_get(&epn_pfc_xoff_int);
        bdmf_session_print(session, "epn_pfc_xoff_int = %u = 0x%x\n", epn_pfc_xoff_int, epn_pfc_xoff_int);
        break;
    }
    case BDMF_xxv_epn_pfc_xoff__mask:
    {
        uint8_t epn_pfc_xoff_int_mask;
        err = ag_drv_xxv_epn_xxv_epn_pfc_xoff__mask_get(&epn_pfc_xoff_int_mask);
        bdmf_session_print(session, "epn_pfc_xoff_int_mask = %u = 0x%x\n", epn_pfc_xoff_int_mask, epn_pfc_xoff_int_mask);
        break;
    }
    case BDMF_xxv_epn_frag_min_pkt_len:
    {
        uint16_t cfg_frag_min_pkt_len;
        err = ag_drv_xxv_epn_xxv_epn_frag_min_pkt_len_get(&cfg_frag_min_pkt_len);
        bdmf_session_print(session, "cfg_frag_min_pkt_len = %u = 0x%x\n", cfg_frag_min_pkt_len, cfg_frag_min_pkt_len);
        break;
    }
    case BDMF_xxv_epn_glid_que_en_0:
    {
        uint32_t cfg_glid_que_en_0;
        err = ag_drv_xxv_epn_xxv_epn_glid_que_en_0_get(&cfg_glid_que_en_0);
        bdmf_session_print(session, "cfg_glid_que_en_0 = %u = 0x%x\n", cfg_glid_que_en_0, cfg_glid_que_en_0);
        break;
    }
    case BDMF_xxv_epn_glid_que_en_1:
    {
        uint32_t cfg_glid_que_en_1;
        err = ag_drv_xxv_epn_xxv_epn_glid_que_en_1_get(&cfg_glid_que_en_1);
        bdmf_session_print(session, "cfg_glid_que_en_1 = %u = 0x%x\n", cfg_glid_que_en_1, cfg_glid_que_en_1);
        break;
    }
    case BDMF_xxv_epn_glid_link_id_0:
    {
        uint16_t cfg_glid_link_id_0;
        err = ag_drv_xxv_epn_xxv_epn_glid_link_id_0_get(&cfg_glid_link_id_0);
        bdmf_session_print(session, "cfg_glid_link_id_0 = %u = 0x%x\n", cfg_glid_link_id_0, cfg_glid_link_id_0);
        break;
    }
    case BDMF_xxv_epn_glid_link_id_1:
    {
        uint16_t cfg_glid_link_id_1;
        err = ag_drv_xxv_epn_xxv_epn_glid_link_id_1_get(&cfg_glid_link_id_1);
        bdmf_session_print(session, "cfg_glid_link_id_1 = %u = 0x%x\n", cfg_glid_link_id_1, cfg_glid_link_id_1);
        break;
    }
    case BDMF_xxv_utx_states_hi_int:
    {
        uint32_t utx_states_hi;
        err = ag_drv_xxv_epn_xxv_utx_states_hi_int_get(&utx_states_hi);
        bdmf_session_print(session, "utx_states_hi = %u = 0x%x\n", utx_states_hi, utx_states_hi);
        break;
    }
    case BDMF_xxv_utx_states_int_hi_mask:
    {
        uint32_t utx_states_hi_int_mask;
        err = ag_drv_xxv_epn_xxv_utx_states_int_hi_mask_get(&utx_states_hi_int_mask);
        bdmf_session_print(session, "utx_states_hi_int_mask = %u = 0x%x\n", utx_states_hi_int_mask, utx_states_hi_int_mask);
        break;
    }
    case BDMF_xxv_epn_calculated_sync_pattern_hash:
    {
        uint32_t drx_calc_sync_pattern_hash;
        err = ag_drv_xxv_epn_xxv_epn_calculated_sync_pattern_hash_get(&drx_calc_sync_pattern_hash);
        bdmf_session_print(session, "drx_calc_sync_pattern_hash = %u = 0x%x\n", drx_calc_sync_pattern_hash, drx_calc_sync_pattern_hash);
        break;
    }
    case BDMF_xxv_epn_sync_pattern_hash:
    {
        uint32_t cfg_sync_pattern_hash;
        err = ag_drv_xxv_epn_xxv_epn_sync_pattern_hash_get(&cfg_sync_pattern_hash);
        bdmf_session_print(session, "cfg_sync_pattern_hash = %u = 0x%x\n", cfg_sync_pattern_hash, cfg_sync_pattern_hash);
        break;
    }
    case BDMF_xxv_epn_drx_channel_map:
    {
        uint8_t cfg_channel_map;
        err = ag_drv_xxv_epn_xxv_epn_drx_channel_map_get(&cfg_channel_map);
        bdmf_session_print(session, "cfg_channel_map = %u = 0x%x\n", cfg_channel_map, cfg_channel_map);
        break;
    }
    case BDMF_xxv_epn_tx_l2s_que_empty:
    {
        uint32_t l2squeempty;
        err = ag_drv_xxv_epn_xxv_epn_tx_l2s_que_empty_get(&l2squeempty);
        bdmf_session_print(session, "l2squeempty = %u = 0x%x\n", l2squeempty, l2squeempty);
        break;
    }
    case BDMF_xxv_epn_tx_l2s_que_full:
    {
        uint32_t l2squefull;
        err = ag_drv_xxv_epn_xxv_epn_tx_l2s_que_full_get(&l2squefull);
        bdmf_session_print(session, "l2squefull = %u = 0x%x\n", l2squefull, l2squefull);
        break;
    }
    case BDMF_xxv_epn_l1_sva_overflow:
    {
        uint32_t l1ssvaoverflow;
        err = ag_drv_xxv_epn_xxv_epn_l1_sva_overflow_get(&l1ssvaoverflow);
        bdmf_session_print(session, "l1ssvaoverflow = %u = 0x%x\n", l1ssvaoverflow, l1ssvaoverflow);
        break;
    }
    case BDMF_xxv_epn_l1_uva_overflow:
    {
        uint32_t l1suvaoverflow;
        err = ag_drv_xxv_epn_xxv_epn_l1_uva_overflow_get(&l1suvaoverflow);
        bdmf_session_print(session, "l1suvaoverflow = %u = 0x%x\n", l1suvaoverflow, l1suvaoverflow);
        break;
    }
    case BDMF_xxv_epn_l1_sva_bytes:
    {
        uint32_t l1ssvasize;
        err = ag_drv_xxv_epn_xxv_epn_l1_sva_bytes_get(&l1ssvasize);
        bdmf_session_print(session, "l1ssvasize = %u = 0x%x\n", l1ssvasize, l1ssvasize);
        break;
    }
    case BDMF_xxv_epn_l1_uva_bytes:
    {
        uint32_t l1suvasize;
        err = ag_drv_xxv_epn_xxv_epn_l1_uva_bytes_get(&l1suvasize);
        bdmf_session_print(session, "l1suvasize = %u = 0x%x\n", l1suvasize, l1suvasize);
        break;
    }
    case BDMF_xxv_epn_tx_l1s_shp_dqu_empty:
    {
        uint32_t l1sdququeempty;
        err = ag_drv_xxv_epn_xxv_epn_tx_l1s_shp_dqu_empty_get(&l1sdququeempty);
        bdmf_session_print(session, "l1sdququeempty = %u = 0x%x\n", l1sdququeempty, l1sdququeempty);
        break;
    }
    case BDMF_xxv_epn_tx_l1s_unshaped_empty:
    {
        uint32_t l1sunshapedqueempty;
        err = ag_drv_xxv_epn_xxv_epn_tx_l1s_unshaped_empty_get(&l1sunshapedqueempty);
        bdmf_session_print(session, "l1sunshapedqueempty = %u = 0x%x\n", l1sunshapedqueempty, l1sunshapedqueempty);
        break;
    }
    case BDMF_xxv_epn_tx_l2s_que_stopped:
    {
        uint32_t l2sstoppedqueues;
        err = ag_drv_xxv_epn_xxv_epn_tx_l2s_que_stopped_get(&l2sstoppedqueues);
        bdmf_session_print(session, "l2sstoppedqueues = %u = 0x%x\n", l2sstoppedqueues, l2sstoppedqueues);
        break;
    }
    case BDMF_xxv_epn_debug_l2s_ptr_sel:
    {
        uint8_t cfgl2sdebugptrsel;
        uint16_t l2sdebugptrstate;
        err = ag_drv_xxv_epn_xxv_epn_debug_l2s_ptr_sel_get(&cfgl2sdebugptrsel, &l2sdebugptrstate);
        bdmf_session_print(session, "cfgl2sdebugptrsel = %u = 0x%x\n", cfgl2sdebugptrsel, cfgl2sdebugptrsel);
        bdmf_session_print(session, "l2sdebugptrstate = %u = 0x%x\n", l2sdebugptrstate, l2sdebugptrstate);
        break;
    }
    case BDMF_xxv_epn_bbh_status_fifo_overflow:
    {
        uint32_t utxbbhstatusfifooverflow;
        err = ag_drv_xxv_epn_xxv_epn_bbh_status_fifo_overflow_get(&utxbbhstatusfifooverflow);
        bdmf_session_print(session, "utxbbhstatusfifooverflow = %u = 0x%x\n", utxbbhstatusfifooverflow, utxbbhstatusfifooverflow);
        break;
    }
    case BDMF_xxv_epn_reset_l1_accumulator:
    {
        uint32_t cfgl1sclracum;
        err = ag_drv_xxv_epn_xxv_epn_reset_l1_accumulator_get(&cfgl1sclracum);
        bdmf_session_print(session, "cfgl1sclracum = %u = 0x%x\n", cfgl1sclracum, cfgl1sclracum);
        break;
    }
    case BDMF_xxv_epn_l1_accumulator_sel:
    {
        uint8_t cfgl1suvasizesel;
        uint8_t cfgl1ssvasizesel;
        err = ag_drv_xxv_epn_xxv_epn_l1_accumulator_sel_get(&cfgl1suvasizesel, &cfgl1ssvasizesel);
        bdmf_session_print(session, "cfgl1suvasizesel = %u = 0x%x\n", cfgl1suvasizesel, cfgl1suvasizesel);
        bdmf_session_print(session, "cfgl1ssvasizesel = %u = 0x%x\n", cfgl1ssvasizesel, cfgl1ssvasizesel);
        break;
    }
    case BDMF_xxv_epn_l2s_flush_config:
    {
        bdmf_boolean cfgflushl2sen;
        bdmf_boolean flushl2sdone;
        uint8_t cfgflushl2ssel;
        err = ag_drv_xxv_epn_xxv_epn_l2s_flush_config_get(&cfgflushl2sen, &flushl2sdone, &cfgflushl2ssel);
        bdmf_session_print(session, "cfgflushl2sen = %u = 0x%x\n", cfgflushl2sen, cfgflushl2sen);
        bdmf_session_print(session, "flushl2sdone = %u = 0x%x\n", flushl2sdone, flushl2sdone);
        bdmf_session_print(session, "cfgflushl2ssel = %u = 0x%x\n", cfgflushl2ssel, cfgflushl2ssel);
        break;
    }
    case BDMF_xxv_epn_reset_l2_rpt_fifo:
    {
        uint32_t cfgl2sclrque;
        err = ag_drv_xxv_epn_xxv_epn_reset_l2_rpt_fifo_get(&cfgl2sclrque);
        bdmf_session_print(session, "cfgl2sclrque = %u = 0x%x\n", cfgl2sclrque, cfgl2sclrque);
        break;
    }
    case BDMF_xxv_epn_data_port_command:
    {
        bdmf_boolean dportbusy;
        uint8_t dportselect;
        bdmf_boolean dportcontrol;
        err = ag_drv_xxv_epn_xxv_epn_data_port_command_get(&dportbusy, &dportselect, &dportcontrol);
        bdmf_session_print(session, "dportbusy = %u = 0x%x\n", dportbusy, dportbusy);
        bdmf_session_print(session, "dportselect = %u = 0x%x\n", dportselect, dportselect);
        bdmf_session_print(session, "dportcontrol = %u = 0x%x\n", dportcontrol, dportcontrol);
        break;
    }
    case BDMF_xxv_epn_data_port_address:
    {
        uint16_t dportaddr;
        err = ag_drv_xxv_epn_xxv_epn_data_port_address_get(&dportaddr);
        bdmf_session_print(session, "dportaddr = %u = 0x%x\n", dportaddr, dportaddr);
        break;
    }
    case BDMF_xxv_epn_data_port_data_0:
    {
        uint32_t dportdata0;
        err = ag_drv_xxv_epn_xxv_epn_data_port_data_0_get(&dportdata0);
        bdmf_session_print(session, "dportdata0 = %u = 0x%x\n", dportdata0, dportdata0);
        break;
    }
    case BDMF_xxv_epn_pass_gates:
    {
        uint32_t cfgpassmpcp;
        err = ag_drv_xxv_epn_xxv_epn_pass_gates_get(&cfgpassmpcp);
        bdmf_session_print(session, "cfgpassmpcp = %u = 0x%x\n", cfgpassmpcp, cfgpassmpcp);
        break;
    }
    case BDMF_xxv_epn_frag_resisual_sync:
    {
        bdmf_boolean cfgenfragresidualsync;
        uint16_t cfgfragresidualsynctime;
        err = ag_drv_xxv_epn_xxv_epn_frag_resisual_sync_get(&cfgenfragresidualsync, &cfgfragresidualsynctime);
        bdmf_session_print(session, "cfgenfragresidualsync = %u = 0x%x\n", cfgenfragresidualsync, cfgenfragresidualsync);
        bdmf_session_print(session, "cfgfragresidualsynctime = %u = 0x%x\n", cfgfragresidualsynctime, cfgfragresidualsynctime);
        break;
    }
    case BDMF_xxv_epn_snf_max_size:
    {
        uint16_t cfgsnfmaxsize;
        err = ag_drv_xxv_epn_xxv_epn_snf_max_size_get(&cfgsnfmaxsize);
        bdmf_session_print(session, "cfgsnfmaxsize = %u = 0x%x\n", cfgsnfmaxsize, cfgsnfmaxsize);
        break;
    }
    case BDMF_xxv_epn_dns_config_llid:
    {
        bdmf_boolean cfg_dns_grant_en_0;
        bdmf_boolean cfg_dns_fcs_check_disable_0;
        err = ag_drv_xxv_epn_xxv_epn_dns_config_llid_get(parm[1].value.unumber, &cfg_dns_grant_en_0, &cfg_dns_fcs_check_disable_0);
        bdmf_session_print(session, "cfg_dns_grant_en_0 = %u = 0x%x\n", cfg_dns_grant_en_0, cfg_dns_grant_en_0);
        bdmf_session_print(session, "cfg_dns_fcs_check_disable_0 = %u = 0x%x\n", cfg_dns_fcs_check_disable_0, cfg_dns_fcs_check_disable_0);
        break;
    }
    case BDMF_xxv_epn_dns_llid_value:
    {
        uint16_t cfg_dns_llid_value_0;
        err = ag_drv_xxv_epn_xxv_epn_dns_llid_value_get(parm[1].value.unumber, &cfg_dns_llid_value_0);
        bdmf_session_print(session, "cfg_dns_llid_value_0 = %u = 0x%x\n", cfg_dns_llid_value_0, cfg_dns_llid_value_0);
        break;
    }
    case BDMF_xxv_epn_ups_config_llid:
    {
        bdmf_boolean cfg_ups_aes_mode_0;
        bdmf_boolean cfg_ups_aes_en_0;
        bdmf_boolean cfg_ups_icf_en_0;
        err = ag_drv_xxv_epn_xxv_epn_ups_config_llid_get(parm[1].value.unumber, &cfg_ups_aes_mode_0, &cfg_ups_aes_en_0, &cfg_ups_icf_en_0);
        bdmf_session_print(session, "cfg_ups_aes_mode_0 = %u = 0x%x\n", cfg_ups_aes_mode_0, cfg_ups_aes_mode_0);
        bdmf_session_print(session, "cfg_ups_aes_en_0 = %u = 0x%x\n", cfg_ups_aes_en_0, cfg_ups_aes_en_0);
        bdmf_session_print(session, "cfg_ups_icf_en_0 = %u = 0x%x\n", cfg_ups_icf_en_0, cfg_ups_icf_en_0);
        break;
    }
    case BDMF_xxv_epn_ups_interrupt:
    {
        xxv_epn_xxv_epn_ups_interrupt xxv_epn_ups_interrupt;
        err = ag_drv_xxv_epn_xxv_epn_ups_interrupt_get(parm[1].value.unumber, &xxv_epn_ups_interrupt);
        bdmf_session_print(session, "ups_snf_queue_not_empty_0 = %u = 0x%x\n", xxv_epn_ups_interrupt.ups_snf_queue_not_empty_0, xxv_epn_ups_interrupt.ups_snf_queue_not_empty_0);
        bdmf_session_print(session, "ups_snf_queue_empty_0 = %u = 0x%x\n", xxv_epn_ups_interrupt.ups_snf_queue_empty_0, xxv_epn_ups_interrupt.ups_snf_queue_empty_0);
        bdmf_session_print(session, "chrono_gnt_out_of_order_0 = %u = 0x%x\n", xxv_epn_ups_interrupt.chrono_gnt_out_of_order_0, xxv_epn_ups_interrupt.chrono_gnt_out_of_order_0);
        bdmf_session_print(session, "chrono_gnt_too_far_abort_0 = %u = 0x%x\n", xxv_epn_ups_interrupt.chrono_gnt_too_far_abort_0, xxv_epn_ups_interrupt.chrono_gnt_too_far_abort_0);
        bdmf_session_print(session, "chrono_gnt_time_out_0 = %u = 0x%x\n", xxv_epn_ups_interrupt.chrono_gnt_time_out_0, xxv_epn_ups_interrupt.chrono_gnt_time_out_0);
        bdmf_session_print(session, "chrono_gnt_full_abort_0 = %u = 0x%x\n", xxv_epn_ups_interrupt.chrono_gnt_full_abort_0, xxv_epn_ups_interrupt.chrono_gnt_full_abort_0);
        bdmf_session_print(session, "gnt_missed_slot_0 = %u = 0x%x\n", xxv_epn_ups_interrupt.gnt_missed_slot_0, xxv_epn_ups_interrupt.gnt_missed_slot_0);
        break;
    }
    case BDMF_xxv_epn_ups_interrupt_mask:
    {
        xxv_epn_xxv_epn_ups_interrupt_mask xxv_epn_ups_interrupt_mask;
        err = ag_drv_xxv_epn_xxv_epn_ups_interrupt_mask_get(parm[1].value.unumber, &xxv_epn_ups_interrupt_mask);
        bdmf_session_print(session, "ups_snf_queue_not_empty_mask_0 = %u = 0x%x\n", xxv_epn_ups_interrupt_mask.ups_snf_queue_not_empty_mask_0, xxv_epn_ups_interrupt_mask.ups_snf_queue_not_empty_mask_0);
        bdmf_session_print(session, "ups_snf_queue_empty_mask_0 = %u = 0x%x\n", xxv_epn_ups_interrupt_mask.ups_snf_queue_empty_mask_0, xxv_epn_ups_interrupt_mask.ups_snf_queue_empty_mask_0);
        bdmf_session_print(session, "chrono_gnt_out_of_order_int_mask_0 = %u = 0x%x\n", xxv_epn_ups_interrupt_mask.chrono_gnt_out_of_order_int_mask_0, xxv_epn_ups_interrupt_mask.chrono_gnt_out_of_order_int_mask_0);
        bdmf_session_print(session, "chrono_gnt_too_far_abort_int_mask_0 = %u = 0x%x\n", xxv_epn_ups_interrupt_mask.chrono_gnt_too_far_abort_int_mask_0, xxv_epn_ups_interrupt_mask.chrono_gnt_too_far_abort_int_mask_0);
        bdmf_session_print(session, "chrono_gnt_time_out_int_mask_0 = %u = 0x%x\n", xxv_epn_ups_interrupt_mask.chrono_gnt_time_out_int_mask_0, xxv_epn_ups_interrupt_mask.chrono_gnt_time_out_int_mask_0);
        bdmf_session_print(session, "chrono_gnt_full_abort_int_mask_0 = %u = 0x%x\n", xxv_epn_ups_interrupt_mask.chrono_gnt_full_abort_int_mask_0, xxv_epn_ups_interrupt_mask.chrono_gnt_full_abort_int_mask_0);
        bdmf_session_print(session, "gnt_missed_slot_int_mask_0 = %u = 0x%x\n", xxv_epn_ups_interrupt_mask.gnt_missed_slot_int_mask_0, xxv_epn_ups_interrupt_mask.gnt_missed_slot_int_mask_0);
        break;
    }
    case BDMF_xxv_epn_dns_frame_rx_index:
    {
        uint32_t cnt_epn_dns_frame_rx_index_0;
        err = ag_drv_xxv_epn_xxv_epn_dns_frame_rx_index_get(parm[1].value.unumber, &cnt_epn_dns_frame_rx_index_0);
        bdmf_session_print(session, "cnt_epn_dns_frame_rx_index_0 = %u = 0x%x\n", cnt_epn_dns_frame_rx_index_0, cnt_epn_dns_frame_rx_index_0);
        break;
    }
    case BDMF_xxv_epn_dns_fcs_error_index:
    {
        uint32_t cnt_epn_dns_fcs_errors_index_0;
        err = ag_drv_xxv_epn_xxv_epn_dns_fcs_error_index_get(parm[1].value.unumber, &cnt_epn_dns_fcs_errors_index_0);
        bdmf_session_print(session, "cnt_epn_dns_fcs_errors_index_0 = %u = 0x%x\n", cnt_epn_dns_fcs_errors_index_0, cnt_epn_dns_fcs_errors_index_0);
        break;
    }
    case BDMF_xxv_epn_dns_gates_index:
    {
        uint32_t cnt_epn_dns_gates_index_0;
        err = ag_drv_xxv_epn_xxv_epn_dns_gates_index_get(parm[1].value.unumber, &cnt_epn_dns_gates_index_0);
        bdmf_session_print(session, "cnt_epn_dns_gates_index_0 = %u = 0x%x\n", cnt_epn_dns_gates_index_0, cnt_epn_dns_gates_index_0);
        break;
    }
    case BDMF_xxv_epn_dns_oversize_index:
    {
        uint32_t cnt_epn_dns_oversize_index_0;
        err = ag_drv_xxv_epn_xxv_epn_dns_oversize_index_get(parm[1].value.unumber, &cnt_epn_dns_oversize_index_0);
        bdmf_session_print(session, "cnt_epn_dns_oversize_index_0 = %u = 0x%x\n", cnt_epn_dns_oversize_index_0, cnt_epn_dns_oversize_index_0);
        break;
    }
    case BDMF_xxv_epn_dns_oam_index:
    {
        uint32_t cnt_epn_dns_oam_index_0;
        err = ag_drv_xxv_epn_xxv_epn_dns_oam_index_get(parm[1].value.unumber, &cnt_epn_dns_oam_index_0);
        bdmf_session_print(session, "cnt_epn_dns_oam_index_0 = %u = 0x%x\n", cnt_epn_dns_oam_index_0, cnt_epn_dns_oam_index_0);
        break;
    }
    case BDMF_xxv_epn_dns_runts_index:
    {
        uint32_t cnt_epn_dns_runts_index_0;
        err = ag_drv_xxv_epn_xxv_epn_dns_runts_index_get(parm[1].value.unumber, &cnt_epn_dns_runts_index_0);
        bdmf_session_print(session, "cnt_epn_dns_runts_index_0 = %u = 0x%x\n", cnt_epn_dns_runts_index_0, cnt_epn_dns_runts_index_0);
        break;
    }
    case BDMF_xxv_epn_dns_pkt_64_index:
    {
        uint32_t cnt_epn_dns_pkt_64_index_0;
        err = ag_drv_xxv_epn_xxv_epn_dns_pkt_64_index_get(parm[1].value.unumber, &cnt_epn_dns_pkt_64_index_0);
        bdmf_session_print(session, "cnt_epn_dns_pkt_64_index_0 = %u = 0x%x\n", cnt_epn_dns_pkt_64_index_0, cnt_epn_dns_pkt_64_index_0);
        break;
    }
    case BDMF_xxv_epn_dns_pkt_65_127_index:
    {
        uint32_t cnt_epn_dns_pkt_65_127_index_0;
        err = ag_drv_xxv_epn_xxv_epn_dns_pkt_65_127_index_get(parm[1].value.unumber, &cnt_epn_dns_pkt_65_127_index_0);
        bdmf_session_print(session, "cnt_epn_dns_pkt_65_127_index_0 = %u = 0x%x\n", cnt_epn_dns_pkt_65_127_index_0, cnt_epn_dns_pkt_65_127_index_0);
        break;
    }
    case BDMF_xxv_epn_dns_pkt_256_511_index:
    {
        uint32_t cnt_epn_dns_pkt_256_511_index_0;
        err = ag_drv_xxv_epn_xxv_epn_dns_pkt_256_511_index_get(parm[1].value.unumber, &cnt_epn_dns_pkt_256_511_index_0);
        bdmf_session_print(session, "cnt_epn_dns_pkt_256_511_index_0 = %u = 0x%x\n", cnt_epn_dns_pkt_256_511_index_0, cnt_epn_dns_pkt_256_511_index_0);
        break;
    }
    case BDMF_xxv_epn_dns_pkt_512_1023_index:
    {
        uint32_t cnt_epn_dns_pkt_512_1023_index_0;
        err = ag_drv_xxv_epn_xxv_epn_dns_pkt_512_1023_index_get(parm[1].value.unumber, &cnt_epn_dns_pkt_512_1023_index_0);
        bdmf_session_print(session, "cnt_epn_dns_pkt_512_1023_index_0 = %u = 0x%x\n", cnt_epn_dns_pkt_512_1023_index_0, cnt_epn_dns_pkt_512_1023_index_0);
        break;
    }
    case BDMF_xxv_epn_dns_pkt_1024_2047_index:
    {
        uint32_t cnt_epn_dns_pkt_1024_2047_index_0;
        err = ag_drv_xxv_epn_xxv_epn_dns_pkt_1024_2047_index_get(parm[1].value.unumber, &cnt_epn_dns_pkt_1024_2047_index_0);
        bdmf_session_print(session, "cnt_epn_dns_pkt_1024_2047_index_0 = %u = 0x%x\n", cnt_epn_dns_pkt_1024_2047_index_0, cnt_epn_dns_pkt_1024_2047_index_0);
        break;
    }
    case BDMF_xxv_epn_dns_pkt_2048_4095_index:
    {
        uint32_t cnt_epn_dns_pkt_2048_4095_index_0;
        err = ag_drv_xxv_epn_xxv_epn_dns_pkt_2048_4095_index_get(parm[1].value.unumber, &cnt_epn_dns_pkt_2048_4095_index_0);
        bdmf_session_print(session, "cnt_epn_dns_pkt_2048_4095_index_0 = %u = 0x%x\n", cnt_epn_dns_pkt_2048_4095_index_0, cnt_epn_dns_pkt_2048_4095_index_0);
        break;
    }
    case BDMF_xxv_epn_dns_pkt_4096_8191_index:
    {
        uint32_t cnt_epn_dns_pkt_4096_8191_index_0;
        err = ag_drv_xxv_epn_xxv_epn_dns_pkt_4096_8191_index_get(parm[1].value.unumber, &cnt_epn_dns_pkt_4096_8191_index_0);
        bdmf_session_print(session, "cnt_epn_dns_pkt_4096_8191_index_0 = %u = 0x%x\n", cnt_epn_dns_pkt_4096_8191_index_0, cnt_epn_dns_pkt_4096_8191_index_0);
        break;
    }
    case BDMF_xxv_epn_dns_pkt_above_8191_index:
    {
        uint32_t cnt_epn_dns_pkt_above_8191_index_0;
        err = ag_drv_xxv_epn_xxv_epn_dns_pkt_above_8191_index_get(parm[1].value.unumber, &cnt_epn_dns_pkt_above_8191_index_0);
        bdmf_session_print(session, "cnt_epn_dns_pkt_above_8191_index_0 = %u = 0x%x\n", cnt_epn_dns_pkt_above_8191_index_0, cnt_epn_dns_pkt_above_8191_index_0);
        break;
    }
    case BDMF_xxv_epn_ups_broadcast_index:
    {
        uint32_t cnt_epn_ups_broadcast_index_0;
        err = ag_drv_xxv_epn_xxv_epn_ups_broadcast_index_get(parm[1].value.unumber, &cnt_epn_ups_broadcast_index_0);
        bdmf_session_print(session, "cnt_epn_ups_broadcast_index_0 = %u = 0x%x\n", cnt_epn_ups_broadcast_index_0, cnt_epn_ups_broadcast_index_0);
        break;
    }
    case BDMF_xxv_epn_ups_multicast_index:
    {
        uint32_t cnt_epn_ups_multicast_index_0;
        err = ag_drv_xxv_epn_xxv_epn_ups_multicast_index_get(parm[1].value.unumber, &cnt_epn_ups_multicast_index_0);
        bdmf_session_print(session, "cnt_epn_ups_multicast_index_0 = %u = 0x%x\n", cnt_epn_ups_multicast_index_0, cnt_epn_ups_multicast_index_0);
        break;
    }
    case BDMF_xxv_epn_ups_envelope_index:
    {
        uint32_t cnt_epn_ups_envelopes_index_0;
        err = ag_drv_xxv_epn_xxv_epn_ups_envelope_index_get(parm[1].value.unumber, &cnt_epn_ups_envelopes_index_0);
        bdmf_session_print(session, "cnt_epn_ups_envelopes_index_0 = %u = 0x%x\n", cnt_epn_ups_envelopes_index_0, cnt_epn_ups_envelopes_index_0);
        break;
    }
    case BDMF_xxv_epn_ups_packets_index:
    {
        uint32_t cnt_epn_ups_packets_index_0;
        err = ag_drv_xxv_epn_xxv_epn_ups_packets_index_get(parm[1].value.unumber, &cnt_epn_ups_packets_index_0);
        bdmf_session_print(session, "cnt_epn_ups_packets_index_0 = %u = 0x%x\n", cnt_epn_ups_packets_index_0, cnt_epn_ups_packets_index_0);
        break;
    }
    case BDMF_xxv_epn_ups_pkt_64_index:
    {
        uint32_t cnt_epn_ups_pkt_64_index_0;
        err = ag_drv_xxv_epn_xxv_epn_ups_pkt_64_index_get(parm[1].value.unumber, &cnt_epn_ups_pkt_64_index_0);
        bdmf_session_print(session, "cnt_epn_ups_pkt_64_index_0 = %u = 0x%x\n", cnt_epn_ups_pkt_64_index_0, cnt_epn_ups_pkt_64_index_0);
        break;
    }
    case BDMF_xxv_epn_ups_pkt_65_127_index:
    {
        uint32_t cnt_epn_ups_pkt_65_127_index_0;
        err = ag_drv_xxv_epn_xxv_epn_ups_pkt_65_127_index_get(parm[1].value.unumber, &cnt_epn_ups_pkt_65_127_index_0);
        bdmf_session_print(session, "cnt_epn_ups_pkt_65_127_index_0 = %u = 0x%x\n", cnt_epn_ups_pkt_65_127_index_0, cnt_epn_ups_pkt_65_127_index_0);
        break;
    }
    case BDMF_xxv_epn_ups_pkt_128_255_index:
    {
        uint32_t cnt_epn_ups_pkt_128_255_index_0;
        err = ag_drv_xxv_epn_xxv_epn_ups_pkt_128_255_index_get(parm[1].value.unumber, &cnt_epn_ups_pkt_128_255_index_0);
        bdmf_session_print(session, "cnt_epn_ups_pkt_128_255_index_0 = %u = 0x%x\n", cnt_epn_ups_pkt_128_255_index_0, cnt_epn_ups_pkt_128_255_index_0);
        break;
    }
    case BDMF_xxv_epn_ups_pkt_256_511_index:
    {
        uint32_t cnt_epn_ups_pkt_256_511_index_0;
        err = ag_drv_xxv_epn_xxv_epn_ups_pkt_256_511_index_get(parm[1].value.unumber, &cnt_epn_ups_pkt_256_511_index_0);
        bdmf_session_print(session, "cnt_epn_ups_pkt_256_511_index_0 = %u = 0x%x\n", cnt_epn_ups_pkt_256_511_index_0, cnt_epn_ups_pkt_256_511_index_0);
        break;
    }
    case BDMF_xxv_epn_ups_pkt_512_1023_index:
    {
        uint32_t cnt_epn_ups_pkt_512_1023_index_0;
        err = ag_drv_xxv_epn_xxv_epn_ups_pkt_512_1023_index_get(parm[1].value.unumber, &cnt_epn_ups_pkt_512_1023_index_0);
        bdmf_session_print(session, "cnt_epn_ups_pkt_512_1023_index_0 = %u = 0x%x\n", cnt_epn_ups_pkt_512_1023_index_0, cnt_epn_ups_pkt_512_1023_index_0);
        break;
    }
    case BDMF_xxv_epn_ups_pkt_1024_2047_index:
    {
        uint32_t cnt_epn_ups_pkt_1024_2047_index_0;
        err = ag_drv_xxv_epn_xxv_epn_ups_pkt_1024_2047_index_get(parm[1].value.unumber, &cnt_epn_ups_pkt_1024_2047_index_0);
        bdmf_session_print(session, "cnt_epn_ups_pkt_1024_2047_index_0 = %u = 0x%x\n", cnt_epn_ups_pkt_1024_2047_index_0, cnt_epn_ups_pkt_1024_2047_index_0);
        break;
    }
    case BDMF_xxv_epn_ups_pkt_2048_4095_index:
    {
        uint32_t cnt_epn_ups_pkt_2048_4095_index_0;
        err = ag_drv_xxv_epn_xxv_epn_ups_pkt_2048_4095_index_get(parm[1].value.unumber, &cnt_epn_ups_pkt_2048_4095_index_0);
        bdmf_session_print(session, "cnt_epn_ups_pkt_2048_4095_index_0 = %u = 0x%x\n", cnt_epn_ups_pkt_2048_4095_index_0, cnt_epn_ups_pkt_2048_4095_index_0);
        break;
    }
    case BDMF_xxv_epn_ups_pkt_4096_8191_index:
    {
        uint32_t cnt_epn_ups_pkt_4096_8191_index_0;
        err = ag_drv_xxv_epn_xxv_epn_ups_pkt_4096_8191_index_get(parm[1].value.unumber, &cnt_epn_ups_pkt_4096_8191_index_0);
        bdmf_session_print(session, "cnt_epn_ups_pkt_4096_8191_index_0 = %u = 0x%x\n", cnt_epn_ups_pkt_4096_8191_index_0, cnt_epn_ups_pkt_4096_8191_index_0);
        break;
    }
    case BDMF_xxv_epn_ups_pkt_above_8191_index:
    {
        uint32_t cnt_epn_ups_pkt_above_8191_index_0;
        err = ag_drv_xxv_epn_xxv_epn_ups_pkt_above_8191_index_get(parm[1].value.unumber, &cnt_epn_ups_pkt_above_8191_index_0);
        bdmf_session_print(session, "cnt_epn_ups_pkt_above_8191_index_0 = %u = 0x%x\n", cnt_epn_ups_pkt_above_8191_index_0, cnt_epn_ups_pkt_above_8191_index_0);
        break;
    }
    case BDMF_xxv_epn_ups_glid_burst_limit:
    {
        uint32_t cfg_glid_burst_limit_0;
        err = ag_drv_xxv_epn_xxv_epn_ups_glid_burst_limit_get(parm[1].value.unumber, &cfg_glid_burst_limit_0);
        bdmf_session_print(session, "cfg_glid_burst_limit_0 = %u = 0x%x\n", cfg_glid_burst_limit_0, cfg_glid_burst_limit_0);
        break;
    }
    case BDMF_xxv_epn_ups_l1s_shp_config:
    {
        uint32_t cfgshprate0;
        uint8_t cfgshpbstsize0;
        err = ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_config_get(parm[1].value.unumber, &cfgshprate0, &cfgshpbstsize0);
        bdmf_session_print(session, "cfgshprate0 = %u = 0x%x\n", cfgshprate0, cfgshprate0);
        bdmf_session_print(session, "cfgshpbstsize0 = %u = 0x%x\n", cfgshpbstsize0, cfgshpbstsize0);
        break;
    }
    case BDMF_xxv_epn_ups_l1s_shp_que_en:
    {
        uint32_t cfgshpen0;
        err = ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_que_en_get(parm[1].value.unumber, &cfgshpen0);
        bdmf_session_print(session, "cfgshpen0 = %u = 0x%x\n", cfgshpen0, cfgshpen0);
        break;
    }
    case BDMF_xxv_epn_ups_l1s_shp_que_mask:
    {
        uint32_t cfgshpmask0;
        err = ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_que_mask_get(parm[1].value.unumber, &cfgshpmask0);
        bdmf_session_print(session, "cfgshpmask0 = %u = 0x%x\n", cfgshpmask0, cfgshpmask0);
        break;
    }
    case BDMF_xxv_epn_ups_l2s_que_config:
    {
        uint16_t cfgl2squeend0;
        uint16_t cfgl2squestart0;
        err = ag_drv_xxv_epn_xxv_epn_ups_l2s_que_config_get(parm[1].value.unumber, &cfgl2squeend0, &cfgl2squestart0);
        bdmf_session_print(session, "cfgl2squeend0 = %u = 0x%x\n", cfgl2squeend0, cfgl2squeend0);
        bdmf_session_print(session, "cfgl2squestart0 = %u = 0x%x\n", cfgl2squestart0, cfgl2squestart0);
        break;
    }
    case BDMF_xxv_epn_queue_llid_map:
    {
        uint8_t cfgquellidmap0;
        err = ag_drv_xxv_epn_xxv_epn_queue_llid_map_get(parm[1].value.unumber, &cfgquellidmap0);
        bdmf_session_print(session, "cfgquellidmap0 = %u = 0x%x\n", cfgquellidmap0, cfgquellidmap0);
        break;
    }
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

static int bcm_xxv_epn_cli_test(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_test_method m = parm[0].value.unumber;
    bdmf_error_t err = BDMF_ERR_OK;

    {
        uint32_t cfg_xxv_epn_spare_regs=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_spare_set( %u)\n", cfg_xxv_epn_spare_regs);
        if(!err) ag_drv_xxv_epn_xxv_epn_spare_set(cfg_xxv_epn_spare_regs);
        if(!err) ag_drv_xxv_epn_xxv_epn_spare_get( &cfg_xxv_epn_spare_regs);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_spare_get( %u)\n", cfg_xxv_epn_spare_regs);
        if(err || cfg_xxv_epn_spare_regs!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        xxv_epn_xxv_epn_block_int xxv_epn_block_int = {.int_bbh_req_ready_err=gtmv(m, 1), .int_bad_bbh_tx_llid=gtmv(m, 1), .int_bbh_tx_ram_full=gtmv(m, 1), .int_bad_bbh_tx_data_seq=gtmv(m, 1), .dns_iwf_over_flow=gtmv(m, 1), .intdportrdy=gtmv(m, 1), .intl2sfifooverrun=gtmv(m, 1), .int_new_sync_pattern_hash=gtmv(m, 1), .int_upstream_paused=gtmv(m, 1), .int_plid_gate_processed=gtmv(m, 1), .int_mpcp_time_offset_alarm=gtmv(m, 1), .int_xif_dns_undefined_transfer=gtmv(m, 1), .int_xif_dns_abort_transfer=gtmv(m, 1), .int_cgf_ram_sec_flag=gtmv(m, 1), .drx_time_stamp_in_sync=gtmv(m, 1), .drx_time_stamp_out_of_sync=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_block_int_set( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", xxv_epn_block_int.int_bbh_req_ready_err, xxv_epn_block_int.int_bad_bbh_tx_llid, xxv_epn_block_int.int_bbh_tx_ram_full, xxv_epn_block_int.int_bad_bbh_tx_data_seq, xxv_epn_block_int.dns_iwf_over_flow, xxv_epn_block_int.intdportrdy, xxv_epn_block_int.intl2sfifooverrun, xxv_epn_block_int.int_new_sync_pattern_hash, xxv_epn_block_int.int_upstream_paused, xxv_epn_block_int.int_plid_gate_processed, xxv_epn_block_int.int_mpcp_time_offset_alarm, xxv_epn_block_int.int_xif_dns_undefined_transfer, xxv_epn_block_int.int_xif_dns_abort_transfer, xxv_epn_block_int.int_cgf_ram_sec_flag, xxv_epn_block_int.drx_time_stamp_in_sync, xxv_epn_block_int.drx_time_stamp_out_of_sync);
        if(!err) ag_drv_xxv_epn_xxv_epn_block_int_set(&xxv_epn_block_int);
        if(!err) ag_drv_xxv_epn_xxv_epn_block_int_get( &xxv_epn_block_int);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_block_int_get( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", xxv_epn_block_int.int_bbh_req_ready_err, xxv_epn_block_int.int_bad_bbh_tx_llid, xxv_epn_block_int.int_bbh_tx_ram_full, xxv_epn_block_int.int_bad_bbh_tx_data_seq, xxv_epn_block_int.dns_iwf_over_flow, xxv_epn_block_int.intdportrdy, xxv_epn_block_int.intl2sfifooverrun, xxv_epn_block_int.int_new_sync_pattern_hash, xxv_epn_block_int.int_upstream_paused, xxv_epn_block_int.int_plid_gate_processed, xxv_epn_block_int.int_mpcp_time_offset_alarm, xxv_epn_block_int.int_xif_dns_undefined_transfer, xxv_epn_block_int.int_xif_dns_abort_transfer, xxv_epn_block_int.int_cgf_ram_sec_flag, xxv_epn_block_int.drx_time_stamp_in_sync, xxv_epn_block_int.drx_time_stamp_out_of_sync);
        if(err || xxv_epn_block_int.int_bbh_req_ready_err!=gtmv(m, 1) || xxv_epn_block_int.int_bad_bbh_tx_llid!=gtmv(m, 1) || xxv_epn_block_int.int_bbh_tx_ram_full!=gtmv(m, 1) || xxv_epn_block_int.int_bad_bbh_tx_data_seq!=gtmv(m, 1) || xxv_epn_block_int.dns_iwf_over_flow!=gtmv(m, 1) || xxv_epn_block_int.intdportrdy!=gtmv(m, 1) || xxv_epn_block_int.intl2sfifooverrun!=gtmv(m, 1) || xxv_epn_block_int.int_new_sync_pattern_hash!=gtmv(m, 1) || xxv_epn_block_int.int_upstream_paused!=gtmv(m, 1) || xxv_epn_block_int.int_plid_gate_processed!=gtmv(m, 1) || xxv_epn_block_int.int_mpcp_time_offset_alarm!=gtmv(m, 1) || xxv_epn_block_int.int_xif_dns_undefined_transfer!=gtmv(m, 1) || xxv_epn_block_int.int_xif_dns_abort_transfer!=gtmv(m, 1) || xxv_epn_block_int.int_cgf_ram_sec_flag!=gtmv(m, 1) || xxv_epn_block_int.drx_time_stamp_in_sync!=gtmv(m, 1) || xxv_epn_block_int.drx_time_stamp_out_of_sync!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        xxv_epn_xxv_epn_block_int_mask xxv_epn_block_int_mask = {.int_bbh_req_ready_err_mask=gtmv(m, 1), .int_bad_bbh_tx_llid_mask=gtmv(m, 1), .int_bbh_tx_ram_full_mask=gtmv(m, 1), .int_bad_bbh_tx_data_seq_mask=gtmv(m, 1), .dns_iwf_over_flow_mask=gtmv(m, 1), .intdportrdymask=gtmv(m, 1), .intl2sfifooverrunmask=gtmv(m, 1), .int_new_sync_pattern_hash_int_mask=gtmv(m, 1), .int_upstream_paused_int_mask=gtmv(m, 1), .int_plid_gate_processed_int_mask=gtmv(m, 1), .int_mpcp_time_offset_alarm_int_mask=gtmv(m, 1), .int_xif_dns_undefined_transfer_int_mask=gtmv(m, 1), .int_xif_dns_abort_transfer_int_mask=gtmv(m, 1), .int_cgf_ram_sec_flag_int_mask=gtmv(m, 1), .drx_time_stamp_in_sync_mask=gtmv(m, 1), .drx_time_stamp_out_of_sync_mask=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_block_int_mask_set( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", xxv_epn_block_int_mask.int_bbh_req_ready_err_mask, xxv_epn_block_int_mask.int_bad_bbh_tx_llid_mask, xxv_epn_block_int_mask.int_bbh_tx_ram_full_mask, xxv_epn_block_int_mask.int_bad_bbh_tx_data_seq_mask, xxv_epn_block_int_mask.dns_iwf_over_flow_mask, xxv_epn_block_int_mask.intdportrdymask, xxv_epn_block_int_mask.intl2sfifooverrunmask, xxv_epn_block_int_mask.int_new_sync_pattern_hash_int_mask, xxv_epn_block_int_mask.int_upstream_paused_int_mask, xxv_epn_block_int_mask.int_plid_gate_processed_int_mask, xxv_epn_block_int_mask.int_mpcp_time_offset_alarm_int_mask, xxv_epn_block_int_mask.int_xif_dns_undefined_transfer_int_mask, xxv_epn_block_int_mask.int_xif_dns_abort_transfer_int_mask, xxv_epn_block_int_mask.int_cgf_ram_sec_flag_int_mask, xxv_epn_block_int_mask.drx_time_stamp_in_sync_mask, xxv_epn_block_int_mask.drx_time_stamp_out_of_sync_mask);
        if(!err) ag_drv_xxv_epn_xxv_epn_block_int_mask_set(&xxv_epn_block_int_mask);
        if(!err) ag_drv_xxv_epn_xxv_epn_block_int_mask_get( &xxv_epn_block_int_mask);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_block_int_mask_get( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", xxv_epn_block_int_mask.int_bbh_req_ready_err_mask, xxv_epn_block_int_mask.int_bad_bbh_tx_llid_mask, xxv_epn_block_int_mask.int_bbh_tx_ram_full_mask, xxv_epn_block_int_mask.int_bad_bbh_tx_data_seq_mask, xxv_epn_block_int_mask.dns_iwf_over_flow_mask, xxv_epn_block_int_mask.intdportrdymask, xxv_epn_block_int_mask.intl2sfifooverrunmask, xxv_epn_block_int_mask.int_new_sync_pattern_hash_int_mask, xxv_epn_block_int_mask.int_upstream_paused_int_mask, xxv_epn_block_int_mask.int_plid_gate_processed_int_mask, xxv_epn_block_int_mask.int_mpcp_time_offset_alarm_int_mask, xxv_epn_block_int_mask.int_xif_dns_undefined_transfer_int_mask, xxv_epn_block_int_mask.int_xif_dns_abort_transfer_int_mask, xxv_epn_block_int_mask.int_cgf_ram_sec_flag_int_mask, xxv_epn_block_int_mask.drx_time_stamp_in_sync_mask, xxv_epn_block_int_mask.drx_time_stamp_out_of_sync_mask);
        if(err || xxv_epn_block_int_mask.int_bbh_req_ready_err_mask!=gtmv(m, 1) || xxv_epn_block_int_mask.int_bad_bbh_tx_llid_mask!=gtmv(m, 1) || xxv_epn_block_int_mask.int_bbh_tx_ram_full_mask!=gtmv(m, 1) || xxv_epn_block_int_mask.int_bad_bbh_tx_data_seq_mask!=gtmv(m, 1) || xxv_epn_block_int_mask.dns_iwf_over_flow_mask!=gtmv(m, 1) || xxv_epn_block_int_mask.intdportrdymask!=gtmv(m, 1) || xxv_epn_block_int_mask.intl2sfifooverrunmask!=gtmv(m, 1) || xxv_epn_block_int_mask.int_new_sync_pattern_hash_int_mask!=gtmv(m, 1) || xxv_epn_block_int_mask.int_upstream_paused_int_mask!=gtmv(m, 1) || xxv_epn_block_int_mask.int_plid_gate_processed_int_mask!=gtmv(m, 1) || xxv_epn_block_int_mask.int_mpcp_time_offset_alarm_int_mask!=gtmv(m, 1) || xxv_epn_block_int_mask.int_xif_dns_undefined_transfer_int_mask!=gtmv(m, 1) || xxv_epn_block_int_mask.int_xif_dns_abort_transfer_int_mask!=gtmv(m, 1) || xxv_epn_block_int_mask.int_cgf_ram_sec_flag_int_mask!=gtmv(m, 1) || xxv_epn_block_int_mask.drx_time_stamp_in_sync_mask!=gtmv(m, 1) || xxv_epn_block_int_mask.drx_time_stamp_out_of_sync_mask!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t epn_ram_ecc_int=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ram_ecc_int_set( %u)\n", epn_ram_ecc_int);
        if(!err) ag_drv_xxv_epn_xxv_epn_ram_ecc_int_set(epn_ram_ecc_int);
        if(!err) ag_drv_xxv_epn_xxv_epn_ram_ecc_int_get( &epn_ram_ecc_int);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ram_ecc_int_get( %u)\n", epn_ram_ecc_int);
        if(err || epn_ram_ecc_int!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t epn_ram_ecc_int_mask=gtmv(m, 8);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ram_ecc_int_mask_set( %u)\n", epn_ram_ecc_int_mask);
        if(!err) ag_drv_xxv_epn_xxv_epn_ram_ecc_int_mask_set(epn_ram_ecc_int_mask);
        if(!err) ag_drv_xxv_epn_xxv_epn_ram_ecc_int_mask_get( &epn_ram_ecc_int_mask);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ram_ecc_int_mask_get( %u)\n", epn_ram_ecc_int_mask);
        if(err || epn_ram_ecc_int_mask!=gtmv(m, 8))
            return err ? err : BDMF_ERR_IO;
    }
    {
        xxv_epn_xxv_epn_config xxv_epn_config = {.cfgengntscale=gtmv(m, 1), .cfggntreduction=gtmv(m, 5), .cfgengt7querpt=gtmv(m, 1), .cfgenaqmsup=gtmv(m, 1), .modipgpreamblebytes=gtmv(m, 5), .cfgutxen=gtmv(m, 1), .cfg_dns_iwf_en=gtmv(m, 1), .cfg_dns_iwf_promiscuous_en=gtmv(m, 1), .cfg_en_tx_fcs_append=gtmv(m, 1), .cfg_coex_class_gen=gtmv(m, 1), .cfg_coex_class_xen=gtmv(m, 1), .cfg_match_sync_pattern_en=gtmv(m, 1), .cfg_upstream_min_packet_fragmentation_en=gtmv(m, 1), .cfg_upstream_fragmentation_off=gtmv(m, 1), .cfg_dv_discovery_mode_en=gtmv(m, 1), .cfg_disable_local_mpcp_time_check=gtmv(m, 1), .cfg_discovery_25g_ups_en=gtmv(m, 1), .cfg_discovery_10g_ups_en=gtmv(m, 1), .cfg_en_1588_ts=gtmv(m, 1), .cfg_epn_point_to_point_enable=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_config_set( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", xxv_epn_config.cfgengntscale, xxv_epn_config.cfggntreduction, xxv_epn_config.cfgengt7querpt, xxv_epn_config.cfgenaqmsup, xxv_epn_config.modipgpreamblebytes, xxv_epn_config.cfgutxen, xxv_epn_config.cfg_dns_iwf_en, xxv_epn_config.cfg_dns_iwf_promiscuous_en, xxv_epn_config.cfg_en_tx_fcs_append, xxv_epn_config.cfg_coex_class_gen, xxv_epn_config.cfg_coex_class_xen, xxv_epn_config.cfg_match_sync_pattern_en, xxv_epn_config.cfg_upstream_min_packet_fragmentation_en, xxv_epn_config.cfg_upstream_fragmentation_off, xxv_epn_config.cfg_dv_discovery_mode_en, xxv_epn_config.cfg_disable_local_mpcp_time_check, xxv_epn_config.cfg_discovery_25g_ups_en, xxv_epn_config.cfg_discovery_10g_ups_en, xxv_epn_config.cfg_en_1588_ts, xxv_epn_config.cfg_epn_point_to_point_enable);
        if(!err) ag_drv_xxv_epn_xxv_epn_config_set(&xxv_epn_config);
        if(!err) ag_drv_xxv_epn_xxv_epn_config_get( &xxv_epn_config);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_config_get( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", xxv_epn_config.cfgengntscale, xxv_epn_config.cfggntreduction, xxv_epn_config.cfgengt7querpt, xxv_epn_config.cfgenaqmsup, xxv_epn_config.modipgpreamblebytes, xxv_epn_config.cfgutxen, xxv_epn_config.cfg_dns_iwf_en, xxv_epn_config.cfg_dns_iwf_promiscuous_en, xxv_epn_config.cfg_en_tx_fcs_append, xxv_epn_config.cfg_coex_class_gen, xxv_epn_config.cfg_coex_class_xen, xxv_epn_config.cfg_match_sync_pattern_en, xxv_epn_config.cfg_upstream_min_packet_fragmentation_en, xxv_epn_config.cfg_upstream_fragmentation_off, xxv_epn_config.cfg_dv_discovery_mode_en, xxv_epn_config.cfg_disable_local_mpcp_time_check, xxv_epn_config.cfg_discovery_25g_ups_en, xxv_epn_config.cfg_discovery_10g_ups_en, xxv_epn_config.cfg_en_1588_ts, xxv_epn_config.cfg_epn_point_to_point_enable);
        if(err || xxv_epn_config.cfgengntscale!=gtmv(m, 1) || xxv_epn_config.cfggntreduction!=gtmv(m, 5) || xxv_epn_config.cfgengt7querpt!=gtmv(m, 1) || xxv_epn_config.cfgenaqmsup!=gtmv(m, 1) || xxv_epn_config.modipgpreamblebytes!=gtmv(m, 5) || xxv_epn_config.cfgutxen!=gtmv(m, 1) || xxv_epn_config.cfg_dns_iwf_en!=gtmv(m, 1) || xxv_epn_config.cfg_dns_iwf_promiscuous_en!=gtmv(m, 1) || xxv_epn_config.cfg_en_tx_fcs_append!=gtmv(m, 1) || xxv_epn_config.cfg_coex_class_gen!=gtmv(m, 1) || xxv_epn_config.cfg_coex_class_xen!=gtmv(m, 1) || xxv_epn_config.cfg_match_sync_pattern_en!=gtmv(m, 1) || xxv_epn_config.cfg_upstream_min_packet_fragmentation_en!=gtmv(m, 1) || xxv_epn_config.cfg_upstream_fragmentation_off!=gtmv(m, 1) || xxv_epn_config.cfg_dv_discovery_mode_en!=gtmv(m, 1) || xxv_epn_config.cfg_disable_local_mpcp_time_check!=gtmv(m, 1) || xxv_epn_config.cfg_discovery_25g_ups_en!=gtmv(m, 1) || xxv_epn_config.cfg_discovery_10g_ups_en!=gtmv(m, 1) || xxv_epn_config.cfg_en_1588_ts!=gtmv(m, 1) || xxv_epn_config.cfg_epn_point_to_point_enable!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_dns_chrono_grant_fifo_en=gtmv(m, 1);
        bdmf_boolean cfg_dns_drop_unmapped_llid=gtmv(m, 1);
        bdmf_boolean cfg_dns_drop_scb=gtmv(m, 1);
        bdmf_boolean cfg_dns_disable=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_config_set( %u %u %u %u)\n", cfg_dns_chrono_grant_fifo_en, cfg_dns_drop_unmapped_llid, cfg_dns_drop_scb, cfg_dns_disable);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_config_set(cfg_dns_chrono_grant_fifo_en, cfg_dns_drop_unmapped_llid, cfg_dns_drop_scb, cfg_dns_disable);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_config_get( &cfg_dns_chrono_grant_fifo_en, &cfg_dns_drop_unmapped_llid, &cfg_dns_drop_scb, &cfg_dns_disable);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_config_get( %u %u %u %u)\n", cfg_dns_chrono_grant_fifo_en, cfg_dns_drop_unmapped_llid, cfg_dns_drop_scb, cfg_dns_disable);
        if(err || cfg_dns_chrono_grant_fifo_en!=gtmv(m, 1) || cfg_dns_drop_unmapped_llid!=gtmv(m, 1) || cfg_dns_drop_scb!=gtmv(m, 1) || cfg_dns_disable!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_dns_mpcp_time_out=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_mpcp_time_out_set( %u)\n", cfg_dns_mpcp_time_out);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_mpcp_time_out_set(cfg_dns_mpcp_time_out);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_mpcp_time_out_get( &cfg_dns_mpcp_time_out);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_mpcp_time_out_get( %u)\n", cfg_dns_mpcp_time_out);
        if(err || cfg_dns_mpcp_time_out!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_ups_plid_mpcp_update_en=gtmv(m, 1);
        uint16_t cfg_ups_plid_value=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_plid_value_set( %u %u)\n", cfg_ups_plid_mpcp_update_en, cfg_ups_plid_value);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_plid_value_set(cfg_ups_plid_mpcp_update_en, cfg_ups_plid_value);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_plid_value_get( &cfg_ups_plid_mpcp_update_en, &cfg_ups_plid_value);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_plid_value_get( %u %u)\n", cfg_ups_plid_mpcp_update_en, cfg_ups_plid_value);
        if(err || cfg_ups_plid_mpcp_update_en!=gtmv(m, 1) || cfg_ups_plid_value!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_ups_mlid_mpcp_update_en=gtmv(m, 1);
        uint16_t cfg_ups_mlid_value=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_mlid_value_set( %u %u)\n", cfg_ups_mlid_mpcp_update_en, cfg_ups_mlid_value);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_mlid_value_set(cfg_ups_mlid_mpcp_update_en, cfg_ups_mlid_value);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_mlid_value_get( &cfg_ups_mlid_mpcp_update_en, &cfg_ups_mlid_value);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_mlid_value_get( %u %u)\n", cfg_ups_mlid_mpcp_update_en, cfg_ups_mlid_value);
        if(err || cfg_ups_mlid_mpcp_update_en!=gtmv(m, 1) || cfg_ups_mlid_value!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_broadcast_llid_mpcp_update_en=gtmv(m, 1);
        uint16_t cfg_broadcast_llid_value=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_broadcast_llid_value_set( %u %u)\n", cfg_broadcast_llid_mpcp_update_en, cfg_broadcast_llid_value);
        if(!err) ag_drv_xxv_epn_xxv_epn_broadcast_llid_value_set(cfg_broadcast_llid_mpcp_update_en, cfg_broadcast_llid_value);
        if(!err) ag_drv_xxv_epn_xxv_epn_broadcast_llid_value_get( &cfg_broadcast_llid_mpcp_update_en, &cfg_broadcast_llid_value);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_broadcast_llid_value_get( %u %u)\n", cfg_broadcast_llid_mpcp_update_en, cfg_broadcast_llid_value);
        if(err || cfg_broadcast_llid_mpcp_update_en!=gtmv(m, 1) || cfg_broadcast_llid_value!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_broadcast_mlid_mpcp_update_en=gtmv(m, 1);
        uint16_t cfg_broadcast_mlid_value=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_broadcast_mlid_value_set( %u %u)\n", cfg_broadcast_mlid_mpcp_update_en, cfg_broadcast_mlid_value);
        if(!err) ag_drv_xxv_epn_xxv_epn_broadcast_mlid_value_set(cfg_broadcast_mlid_mpcp_update_en, cfg_broadcast_mlid_value);
        if(!err) ag_drv_xxv_epn_xxv_epn_broadcast_mlid_value_get( &cfg_broadcast_mlid_mpcp_update_en, &cfg_broadcast_mlid_value);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_broadcast_mlid_value_get( %u %u)\n", cfg_broadcast_mlid_mpcp_update_en, cfg_broadcast_mlid_value);
        if(err || cfg_broadcast_mlid_mpcp_update_en!=gtmv(m, 1) || cfg_broadcast_mlid_value!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_broadcast_plid_mpcp_update_en=gtmv(m, 1);
        uint16_t cfg_broadcast_plid_value=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_broadcast_plid_value_set( %u %u)\n", cfg_broadcast_plid_mpcp_update_en, cfg_broadcast_plid_value);
        if(!err) ag_drv_xxv_epn_xxv_epn_broadcast_plid_value_set(cfg_broadcast_plid_mpcp_update_en, cfg_broadcast_plid_value);
        if(!err) ag_drv_xxv_epn_xxv_epn_broadcast_plid_value_get( &cfg_broadcast_plid_mpcp_update_en, &cfg_broadcast_plid_value);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_broadcast_plid_value_get( %u %u)\n", cfg_broadcast_plid_mpcp_update_en, cfg_broadcast_plid_value);
        if(err || cfg_broadcast_plid_mpcp_update_en!=gtmv(m, 1) || cfg_broadcast_plid_value!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_ups_report_time_out=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_report_time_out_set( %u)\n", cfg_ups_report_time_out);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_report_time_out_set(cfg_ups_report_time_out);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_report_time_out_get( &cfg_ups_report_time_out);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_report_time_out_get( %u)\n", cfg_ups_report_time_out);
        if(err || cfg_ups_report_time_out!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfg_gnt_gnt_start_margin_2=gtmv(m, 16);
        uint16_t cfg_gnt_gnt_start_margin=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_gnt_start_margin_set( %u %u)\n", cfg_gnt_gnt_start_margin_2, cfg_gnt_gnt_start_margin);
        if(!err) ag_drv_xxv_epn_xxv_epn_gnt_start_margin_set(cfg_gnt_gnt_start_margin_2, cfg_gnt_gnt_start_margin);
        if(!err) ag_drv_xxv_epn_xxv_epn_gnt_start_margin_get( &cfg_gnt_gnt_start_margin_2, &cfg_gnt_gnt_start_margin);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_gnt_start_margin_get( %u %u)\n", cfg_gnt_gnt_start_margin_2, cfg_gnt_gnt_start_margin);
        if(err || cfg_gnt_gnt_start_margin_2!=gtmv(m, 16) || cfg_gnt_gnt_start_margin!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfg_gnt_min_gnt_start_margin=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_min_gnt_start_margin_set( %u)\n", cfg_gnt_min_gnt_start_margin);
        if(!err) ag_drv_xxv_epn_xxv_epn_min_gnt_start_margin_set(cfg_gnt_min_gnt_start_margin);
        if(!err) ag_drv_xxv_epn_xxv_epn_min_gnt_start_margin_get( &cfg_gnt_min_gnt_start_margin);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_min_gnt_start_margin_get( %u)\n", cfg_gnt_min_gnt_start_margin);
        if(err || cfg_gnt_min_gnt_start_margin!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_discovery_grant_offset=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_discovery_offset_set( %u)\n", cfg_discovery_grant_offset);
        if(!err) ag_drv_xxv_epn_xxv_epn_discovery_offset_set(cfg_discovery_grant_offset);
        if(!err) ag_drv_xxv_epn_xxv_epn_discovery_offset_get( &cfg_discovery_grant_offset);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_discovery_offset_get( %u)\n", cfg_discovery_grant_offset);
        if(err || cfg_discovery_grant_offset!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cfg_discovery_queue=gtmv(m, 3);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_discovery_queue_set( %u)\n", cfg_discovery_queue);
        if(!err) ag_drv_xxv_epn_xxv_epn_discovery_queue_set(cfg_discovery_queue);
        if(!err) ag_drv_xxv_epn_xxv_epn_discovery_queue_get( &cfg_discovery_queue);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_discovery_queue_get( %u)\n", cfg_discovery_queue);
        if(err || cfg_discovery_queue!=gtmv(m, 3))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cfg_discovery_grant_size=gtmv(m, 8);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_discovery_size_set( %u)\n", cfg_discovery_grant_size);
        if(!err) ag_drv_xxv_epn_xxv_epn_discovery_size_set(cfg_discovery_grant_size);
        if(!err) ag_drv_xxv_epn_xxv_epn_discovery_size_get( &cfg_discovery_grant_size);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_discovery_size_get( %u)\n", cfg_discovery_grant_size);
        if(err || cfg_discovery_grant_size!=gtmv(m, 8))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfg_discovery_rssi_value=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_discovery_rssi_value_set( %u)\n", cfg_discovery_rssi_value);
        if(!err) ag_drv_xxv_epn_xxv_epn_discovery_rssi_value_set(cfg_discovery_rssi_value);
        if(!err) ag_drv_xxv_epn_xxv_epn_discovery_rssi_value_get( &cfg_discovery_rssi_value);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_discovery_rssi_value_get( %u)\n", cfg_discovery_rssi_value);
        if(err || cfg_discovery_rssi_value!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t drx_plid_gate_mpcp_rx_time=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_plid_gate_mpcp_rx_time_set( %u)\n", drx_plid_gate_mpcp_rx_time);
        if(!err) ag_drv_xxv_epn_xxv_epn_plid_gate_mpcp_rx_time_set(drx_plid_gate_mpcp_rx_time);
        if(!err) ag_drv_xxv_epn_xxv_epn_plid_gate_mpcp_rx_time_get( &drx_plid_gate_mpcp_rx_time);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_plid_gate_mpcp_rx_time_get( %u)\n", drx_plid_gate_mpcp_rx_time);
        if(err || drx_plid_gate_mpcp_rx_time!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t drx_plid_gate_mpcp_correction=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_plid_gate_mpcp_correction_set( %u)\n", drx_plid_gate_mpcp_correction);
        if(!err) ag_drv_xxv_epn_xxv_epn_plid_gate_mpcp_correction_set(drx_plid_gate_mpcp_correction);
        if(!err) ag_drv_xxv_epn_xxv_epn_plid_gate_mpcp_correction_get( &drx_plid_gate_mpcp_correction);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_plid_gate_mpcp_correction_get( %u)\n", drx_plid_gate_mpcp_correction);
        if(err || drx_plid_gate_mpcp_correction!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t drx_plid_gate_mpcp_time=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_plid_gate_mpcp_time_set( %u)\n", drx_plid_gate_mpcp_time);
        if(!err) ag_drv_xxv_epn_xxv_epn_plid_gate_mpcp_time_set(drx_plid_gate_mpcp_time);
        if(!err) ag_drv_xxv_epn_xxv_epn_plid_gate_mpcp_time_get( &drx_plid_gate_mpcp_time);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_plid_gate_mpcp_time_get( %u)\n", drx_plid_gate_mpcp_time);
        if(err || drx_plid_gate_mpcp_time!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_down_ts_offset_lo=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dn_ts_offset_lo_set( %u)\n", cfg_down_ts_offset_lo);
        if(!err) ag_drv_xxv_epn_xxv_epn_dn_ts_offset_lo_set(cfg_down_ts_offset_lo);
        if(!err) ag_drv_xxv_epn_xxv_epn_dn_ts_offset_lo_get( &cfg_down_ts_offset_lo);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dn_ts_offset_lo_get( %u)\n", cfg_down_ts_offset_lo);
        if(err || cfg_down_ts_offset_lo!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfg_down_ts_offset_hi=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dn_ts_offset_hi_set( %u)\n", cfg_down_ts_offset_hi);
        if(!err) ag_drv_xxv_epn_xxv_epn_dn_ts_offset_hi_set(cfg_down_ts_offset_hi);
        if(!err) ag_drv_xxv_epn_xxv_epn_dn_ts_offset_hi_get( &cfg_down_ts_offset_hi);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dn_ts_offset_hi_get( %u)\n", cfg_down_ts_offset_hi);
        if(err || cfg_down_ts_offset_hi!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t dn_1588_ts_lo=gtmv(m, 32);
        if(!err) ag_drv_xxv_epn_xxv_epn_dn_1588_timestamp_lo_get( &dn_1588_ts_lo);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dn_1588_timestamp_lo_get( %u)\n", dn_1588_ts_lo);
    }
    {
        uint16_t dn_1588_ts_hi=gtmv(m, 16);
        if(!err) ag_drv_xxv_epn_xxv_epn_dn_1588_timestamp_hi_get( &dn_1588_ts_hi);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dn_1588_timestamp_hi_get( %u)\n", dn_1588_ts_hi);
    }
    {
        uint32_t cfg_epn_rpt_da_lo=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_rpt_da_lo_set( %u)\n", cfg_epn_rpt_da_lo);
        if(!err) ag_drv_xxv_epn_xxv_epn_rpt_da_lo_set(cfg_epn_rpt_da_lo);
        if(!err) ag_drv_xxv_epn_xxv_epn_rpt_da_lo_get( &cfg_epn_rpt_da_lo);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_rpt_da_lo_get( %u)\n", cfg_epn_rpt_da_lo);
        if(err || cfg_epn_rpt_da_lo!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfg_epn_rpt_da_hi=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_rpt_da_hi_set( %u)\n", cfg_epn_rpt_da_hi);
        if(!err) ag_drv_xxv_epn_xxv_epn_rpt_da_hi_set(cfg_epn_rpt_da_hi);
        if(!err) ag_drv_xxv_epn_xxv_epn_rpt_da_hi_get( &cfg_epn_rpt_da_hi);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_rpt_da_hi_get( %u)\n", cfg_epn_rpt_da_hi);
        if(err || cfg_epn_rpt_da_hi!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_epn_rpt_sa_lo=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_rpt_sa_lo_set( %u)\n", cfg_epn_rpt_sa_lo);
        if(!err) ag_drv_xxv_epn_xxv_epn_rpt_sa_lo_set(cfg_epn_rpt_sa_lo);
        if(!err) ag_drv_xxv_epn_xxv_epn_rpt_sa_lo_get( &cfg_epn_rpt_sa_lo);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_rpt_sa_lo_get( %u)\n", cfg_epn_rpt_sa_lo);
        if(err || cfg_epn_rpt_sa_lo!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfg_epn_rpt_sa_hi=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_rpt_sa_hi_set( %u)\n", cfg_epn_rpt_sa_hi);
        if(!err) ag_drv_xxv_epn_xxv_epn_rpt_sa_hi_set(cfg_epn_rpt_sa_hi);
        if(!err) ag_drv_xxv_epn_xxv_epn_rpt_sa_hi_get( &cfg_epn_rpt_sa_hi);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_rpt_sa_hi_get( %u)\n", cfg_epn_rpt_sa_hi);
        if(err || cfg_epn_rpt_sa_hi!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cnt_epn_discovery_gates_processed=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_discovery_gates_processed_set( %u)\n", cnt_epn_discovery_gates_processed);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_discovery_gates_processed_set(cnt_epn_discovery_gates_processed);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_discovery_gates_processed_get( &cnt_epn_discovery_gates_processed);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_discovery_gates_processed_get( %u)\n", cnt_epn_discovery_gates_processed);
        if(err || cnt_epn_discovery_gates_processed!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cnt_epn_dns_unmapped_bytes_lo=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_bytes_lower_set( %u)\n", cnt_epn_dns_unmapped_bytes_lo);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_bytes_lower_set(cnt_epn_dns_unmapped_bytes_lo);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_bytes_lower_get( &cnt_epn_dns_unmapped_bytes_lo);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_bytes_lower_get( %u)\n", cnt_epn_dns_unmapped_bytes_lo);
        if(err || cnt_epn_dns_unmapped_bytes_lo!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cnt_epn_dns_unmapped_bytes_shadow=gtmv(m, 10);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_bytes_shadow_set( %u)\n", cnt_epn_dns_unmapped_bytes_shadow);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_bytes_shadow_set(cnt_epn_dns_unmapped_bytes_shadow);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_bytes_shadow_get( &cnt_epn_dns_unmapped_bytes_shadow);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_bytes_shadow_get( %u)\n", cnt_epn_dns_unmapped_bytes_shadow);
        if(err || cnt_epn_dns_unmapped_bytes_shadow!=gtmv(m, 10))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cnt_epn_dns_unmapped_bytes_hi=gtmv(m, 10);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_bytes_upper_get( &cnt_epn_dns_unmapped_bytes_hi);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_bytes_upper_get( %u)\n", cnt_epn_dns_unmapped_bytes_hi);
    }
    {
        uint32_t cnt_epn_dns_unmapped_packets=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_packets_set( %u)\n", cnt_epn_dns_unmapped_packets);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_packets_set(cnt_epn_dns_unmapped_packets);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_packets_get( &cnt_epn_dns_unmapped_packets);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_packets_get( %u)\n", cnt_epn_dns_unmapped_packets);
        if(err || cnt_epn_dns_unmapped_packets!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cnt_epn_dns_unmapped_fcs_errors=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_fcs_errors_set( %u)\n", cnt_epn_dns_unmapped_fcs_errors);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_fcs_errors_set(cnt_epn_dns_unmapped_fcs_errors);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_fcs_errors_get( &cnt_epn_dns_unmapped_fcs_errors);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_fcs_errors_get( %u)\n", cnt_epn_dns_unmapped_fcs_errors);
        if(err || cnt_epn_dns_unmapped_fcs_errors!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cnt_epn_dns_unmapped_gates=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_gates_set( %u)\n", cnt_epn_dns_unmapped_gates);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_gates_set(cnt_epn_dns_unmapped_gates);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_gates_get( &cnt_epn_dns_unmapped_gates);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_gates_get( %u)\n", cnt_epn_dns_unmapped_gates);
        if(err || cnt_epn_dns_unmapped_gates!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cnt_epn_dns_unmapped_oversize=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_oversize_set( %u)\n", cnt_epn_dns_unmapped_oversize);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_oversize_set(cnt_epn_dns_unmapped_oversize);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_oversize_get( &cnt_epn_dns_unmapped_oversize);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_oversize_get( %u)\n", cnt_epn_dns_unmapped_oversize);
        if(err || cnt_epn_dns_unmapped_oversize!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cnt_epn_dns_unmapped_runts=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_runts_set( %u)\n", cnt_epn_dns_unmapped_runts);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_runts_set(cnt_epn_dns_unmapped_runts);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_runts_get( &cnt_epn_dns_unmapped_runts);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_runts_get( %u)\n", cnt_epn_dns_unmapped_runts);
        if(err || cnt_epn_dns_unmapped_runts!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cnt_epn_dns_unmapped_oam=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_oam_set( %u)\n", cnt_epn_dns_unmapped_oam);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_oam_set(cnt_epn_dns_unmapped_oam);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_oam_get( &cnt_epn_dns_unmapped_oam);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_oam_get( %u)\n", cnt_epn_dns_unmapped_oam);
        if(err || cnt_epn_dns_unmapped_oam!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cnt_epn_dns_unmapped_64=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_64_set( %u)\n", cnt_epn_dns_unmapped_64);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_64_set(cnt_epn_dns_unmapped_64);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_64_get( &cnt_epn_dns_unmapped_64);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_64_get( %u)\n", cnt_epn_dns_unmapped_64);
        if(err || cnt_epn_dns_unmapped_64!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cnt_epn_dns_unmapped_65_127=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_65_127_set( %u)\n", cnt_epn_dns_unmapped_65_127);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_65_127_set(cnt_epn_dns_unmapped_65_127);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_65_127_get( &cnt_epn_dns_unmapped_65_127);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_65_127_get( %u)\n", cnt_epn_dns_unmapped_65_127);
        if(err || cnt_epn_dns_unmapped_65_127!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cnt_epn_dns_unmapped_128_255=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_128_255_set( %u)\n", cnt_epn_dns_unmapped_128_255);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_128_255_set(cnt_epn_dns_unmapped_128_255);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_128_255_get( &cnt_epn_dns_unmapped_128_255);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_128_255_get( %u)\n", cnt_epn_dns_unmapped_128_255);
        if(err || cnt_epn_dns_unmapped_128_255!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cnt_epn_dns_unmapped_256_511=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_256_511_set( %u)\n", cnt_epn_dns_unmapped_256_511);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_256_511_set(cnt_epn_dns_unmapped_256_511);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_256_511_get( &cnt_epn_dns_unmapped_256_511);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_256_511_get( %u)\n", cnt_epn_dns_unmapped_256_511);
        if(err || cnt_epn_dns_unmapped_256_511!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cnt_epn_dns_unmapped_512_1023=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_512_1023_set( %u)\n", cnt_epn_dns_unmapped_512_1023);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_512_1023_set(cnt_epn_dns_unmapped_512_1023);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_512_1023_get( &cnt_epn_dns_unmapped_512_1023);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_512_1023_get( %u)\n", cnt_epn_dns_unmapped_512_1023);
        if(err || cnt_epn_dns_unmapped_512_1023!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cnt_epn_dns_unmapped_1024_2047=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_1024_2047_set( %u)\n", cnt_epn_dns_unmapped_1024_2047);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_1024_2047_set(cnt_epn_dns_unmapped_1024_2047);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_1024_2047_get( &cnt_epn_dns_unmapped_1024_2047);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_1024_2047_get( %u)\n", cnt_epn_dns_unmapped_1024_2047);
        if(err || cnt_epn_dns_unmapped_1024_2047!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cnt_epn_dns_unmapped_2048_4095=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_2048_4095_set( %u)\n", cnt_epn_dns_unmapped_2048_4095);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_2048_4095_set(cnt_epn_dns_unmapped_2048_4095);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_2048_4095_get( &cnt_epn_dns_unmapped_2048_4095);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_2048_4095_get( %u)\n", cnt_epn_dns_unmapped_2048_4095);
        if(err || cnt_epn_dns_unmapped_2048_4095!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cnt_epn_dns_unmapped_4096_8191=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_4096_8191_set( %u)\n", cnt_epn_dns_unmapped_4096_8191);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_4096_8191_set(cnt_epn_dns_unmapped_4096_8191);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_4096_8191_get( &cnt_epn_dns_unmapped_4096_8191);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_4096_8191_get( %u)\n", cnt_epn_dns_unmapped_4096_8191);
        if(err || cnt_epn_dns_unmapped_4096_8191!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cnt_epn_dns_unmapped_above_8191=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_above_8191_set( %u)\n", cnt_epn_dns_unmapped_above_8191);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_above_8191_set(cnt_epn_dns_unmapped_above_8191);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_above_8191_get( &cnt_epn_dns_unmapped_above_8191);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_dns_unmapped_above_8191_get( %u)\n", cnt_epn_dns_unmapped_above_8191);
        if(err || cnt_epn_dns_unmapped_above_8191!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cnt_epn_ups_bursts=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_ups_bursts_set( %u)\n", cnt_epn_ups_bursts);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_ups_bursts_set(cnt_epn_ups_bursts);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_ups_bursts_get( &cnt_epn_ups_bursts);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_ups_bursts_get( %u)\n", cnt_epn_ups_bursts);
        if(err || cnt_epn_ups_bursts!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cnt_epn_ups_reports=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_ups_reports_set( %u)\n", cnt_epn_ups_reports);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_ups_reports_set(cnt_epn_ups_reports);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_ups_reports_get( &cnt_epn_ups_reports);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_ups_reports_get( %u)\n", cnt_epn_ups_reports);
        if(err || cnt_epn_ups_reports!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cnt_epn_ups_oam=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_ups_oam_set( %u)\n", cnt_epn_ups_oam);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_ups_oam_set(cnt_epn_ups_oam);
        if(!err) ag_drv_xxv_epn_xxv_epn_cnt_ups_oam_get( &cnt_epn_ups_oam);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cnt_ups_oam_get( %u)\n", cnt_epn_ups_oam);
        if(err || cnt_epn_ups_oam!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t epn_xxvif_events=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_xxvif_events_int_set( %u)\n", epn_xxvif_events);
        if(!err) ag_drv_xxv_epn_xxv_epn_xxvif_events_int_set(epn_xxvif_events);
        if(!err) ag_drv_xxv_epn_xxv_epn_xxvif_events_int_get( &epn_xxvif_events);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_xxvif_events_int_get( %u)\n", epn_xxvif_events);
        if(err || epn_xxvif_events!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t epn_xxvif_events_int_mask=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_xxvif_events_int_mask_set( %u)\n", epn_xxvif_events_int_mask);
        if(!err) ag_drv_xxv_epn_xxv_epn_xxvif_events_int_mask_set(epn_xxvif_events_int_mask);
        if(!err) ag_drv_xxv_epn_xxv_epn_xxvif_events_int_mask_get( &epn_xxvif_events_int_mask);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_xxvif_events_int_mask_get( %u)\n", epn_xxvif_events_int_mask);
        if(err || epn_xxvif_events_int_mask!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t xxvif_epn_events=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_xxvif_epn_events_int_set( %u)\n", xxvif_epn_events);
        if(!err) ag_drv_xxv_epn_xxv_xxvif_epn_events_int_set(xxvif_epn_events);
        if(!err) ag_drv_xxv_epn_xxv_xxvif_epn_events_int_get( &xxvif_epn_events);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_xxvif_epn_events_int_get( %u)\n", xxvif_epn_events);
        if(err || xxvif_epn_events!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t xxvif_epn_events_int_mask=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_xxvif_epn_events_int_mask_set( %u)\n", xxvif_epn_events_int_mask);
        if(!err) ag_drv_xxv_epn_xxv_xxvif_epn_events_int_mask_set(xxvif_epn_events_int_mask);
        if(!err) ag_drv_xxv_epn_xxv_xxvif_epn_events_int_mask_get( &xxvif_epn_events_int_mask);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_xxvif_epn_events_int_mask_get( %u)\n", xxvif_epn_events_int_mask);
        if(err || xxvif_epn_events_int_mask!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t drx_gnt_states=gtmv(m, 8);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_drx_gnt_states_int_set( %u)\n", drx_gnt_states);
        if(!err) ag_drv_xxv_epn_xxv_drx_gnt_states_int_set(drx_gnt_states);
        if(!err) ag_drv_xxv_epn_xxv_drx_gnt_states_int_get( &drx_gnt_states);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_drx_gnt_states_int_get( %u)\n", drx_gnt_states);
        if(err || drx_gnt_states!=gtmv(m, 8))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t drx_gnt_states_int_mask=gtmv(m, 8);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_drx_gnt_states_int_mask_set( %u)\n", drx_gnt_states_int_mask);
        if(!err) ag_drv_xxv_epn_xxv_drx_gnt_states_int_mask_set(drx_gnt_states_int_mask);
        if(!err) ag_drv_xxv_epn_xxv_drx_gnt_states_int_mask_get( &drx_gnt_states_int_mask);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_drx_gnt_states_int_mask_get( %u)\n", drx_gnt_states_int_mask);
        if(err || drx_gnt_states_int_mask!=gtmv(m, 8))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t drx_states=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_drx_states_int_set( %u)\n", drx_states);
        if(!err) ag_drv_xxv_epn_xxv_drx_states_int_set(drx_states);
        if(!err) ag_drv_xxv_epn_xxv_drx_states_int_get( &drx_states);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_drx_states_int_get( %u)\n", drx_states);
        if(err || drx_states!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t drx_states_int_mask=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_drx_states_int_mask_set( %u)\n", drx_states_int_mask);
        if(!err) ag_drv_xxv_epn_xxv_drx_states_int_mask_set(drx_states_int_mask);
        if(!err) ag_drv_xxv_epn_xxv_drx_states_int_mask_get( &drx_states_int_mask);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_drx_states_int_mask_get( %u)\n", drx_states_int_mask);
        if(err || drx_states_int_mask!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t utx_states=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_utx_states_int_set( %u)\n", utx_states);
        if(!err) ag_drv_xxv_epn_xxv_utx_states_int_set(utx_states);
        if(!err) ag_drv_xxv_epn_xxv_utx_states_int_get( &utx_states);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_utx_states_int_get( %u)\n", utx_states);
        if(err || utx_states!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t utx_states_int_mask=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_utx_states_int_mask_set( %u)\n", utx_states_int_mask);
        if(!err) ag_drv_xxv_epn_xxv_utx_states_int_mask_set(utx_states_int_mask);
        if(!err) ag_drv_xxv_epn_xxv_utx_states_int_mask_get( &utx_states_int_mask);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_utx_states_int_mask_get( %u)\n", utx_states_int_mask);
        if(err || utx_states_int_mask!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_ts_corr_disable=gtmv(m, 1);
        bdmf_boolean cfg_inc_ts_corr_disable=gtmv(m, 1);
        uint16_t cfg_max_time_stamp_delta=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cfg_mpcp_time_stamp_corrections_set( %u %u %u)\n", cfg_ts_corr_disable, cfg_inc_ts_corr_disable, cfg_max_time_stamp_delta);
        if(!err) ag_drv_xxv_epn_xxv_epn_cfg_mpcp_time_stamp_corrections_set(cfg_ts_corr_disable, cfg_inc_ts_corr_disable, cfg_max_time_stamp_delta);
        if(!err) ag_drv_xxv_epn_xxv_epn_cfg_mpcp_time_stamp_corrections_get( &cfg_ts_corr_disable, &cfg_inc_ts_corr_disable, &cfg_max_time_stamp_delta);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cfg_mpcp_time_stamp_corrections_get( %u %u %u)\n", cfg_ts_corr_disable, cfg_inc_ts_corr_disable, cfg_max_time_stamp_delta);
        if(err || cfg_ts_corr_disable!=gtmv(m, 1) || cfg_inc_ts_corr_disable!=gtmv(m, 1) || cfg_max_time_stamp_delta!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfg_time_stamp_offset_alarm_threshold=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cfg_mpcp_time_offset_alarm_threshold_set( %u)\n", cfg_time_stamp_offset_alarm_threshold);
        if(!err) ag_drv_xxv_epn_xxv_epn_cfg_mpcp_time_offset_alarm_threshold_set(cfg_time_stamp_offset_alarm_threshold);
        if(!err) ag_drv_xxv_epn_xxv_epn_cfg_mpcp_time_offset_alarm_threshold_get( &cfg_time_stamp_offset_alarm_threshold);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cfg_mpcp_time_offset_alarm_threshold_get( %u)\n", cfg_time_stamp_offset_alarm_threshold);
        if(err || cfg_time_stamp_offset_alarm_threshold!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cfg_upstream_per_packet_overhead=gtmv(m, 8);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cfg_upstream_per_packet_overhead_set( %u)\n", cfg_upstream_per_packet_overhead);
        if(!err) ag_drv_xxv_epn_xxv_epn_cfg_upstream_per_packet_overhead_set(cfg_upstream_per_packet_overhead);
        if(!err) ag_drv_xxv_epn_xxv_epn_cfg_upstream_per_packet_overhead_get( &cfg_upstream_per_packet_overhead);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cfg_upstream_per_packet_overhead_get( %u)\n", cfg_upstream_per_packet_overhead);
        if(err || cfg_upstream_per_packet_overhead!=gtmv(m, 8))
            return err ? err : BDMF_ERR_IO;
    }
    {
        xxv_epn_xxv_epn_cfg_pause_frame_processing xxv_epn_cfg_pause_frame_processing = {.cfg_tx_pause_force_on=gtmv(m, 1), .cfg_tx_pause_refresh_en=gtmv(m, 1), .cfg_rx_pass_pause_en=gtmv(m, 1), .cfg_rx_pause_en=gtmv(m, 1), .cfg_tx_pause_en_ext=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cfg_pause_frame_processing_set( %u %u %u %u %u)\n", xxv_epn_cfg_pause_frame_processing.cfg_tx_pause_force_on, xxv_epn_cfg_pause_frame_processing.cfg_tx_pause_refresh_en, xxv_epn_cfg_pause_frame_processing.cfg_rx_pass_pause_en, xxv_epn_cfg_pause_frame_processing.cfg_rx_pause_en, xxv_epn_cfg_pause_frame_processing.cfg_tx_pause_en_ext);
        if(!err) ag_drv_xxv_epn_xxv_epn_cfg_pause_frame_processing_set(&xxv_epn_cfg_pause_frame_processing);
        if(!err) ag_drv_xxv_epn_xxv_epn_cfg_pause_frame_processing_get( &xxv_epn_cfg_pause_frame_processing);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cfg_pause_frame_processing_get( %u %u %u %u %u)\n", xxv_epn_cfg_pause_frame_processing.cfg_tx_pause_force_on, xxv_epn_cfg_pause_frame_processing.cfg_tx_pause_refresh_en, xxv_epn_cfg_pause_frame_processing.cfg_rx_pass_pause_en, xxv_epn_cfg_pause_frame_processing.cfg_rx_pause_en, xxv_epn_cfg_pause_frame_processing.cfg_tx_pause_en_ext);
        if(err || xxv_epn_cfg_pause_frame_processing.cfg_tx_pause_force_on!=gtmv(m, 1) || xxv_epn_cfg_pause_frame_processing.cfg_tx_pause_refresh_en!=gtmv(m, 1) || xxv_epn_cfg_pause_frame_processing.cfg_rx_pass_pause_en!=gtmv(m, 1) || xxv_epn_cfg_pause_frame_processing.cfg_rx_pause_en!=gtmv(m, 1) || xxv_epn_cfg_pause_frame_processing.cfg_tx_pause_en_ext!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfg_tx_pause_time=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cfg_tx_pause_time_set( %u)\n", cfg_tx_pause_time);
        if(!err) ag_drv_xxv_epn_xxv_epn_cfg_tx_pause_time_set(cfg_tx_pause_time);
        if(!err) ag_drv_xxv_epn_xxv_epn_cfg_tx_pause_time_get( &cfg_tx_pause_time);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cfg_tx_pause_time_get( %u)\n", cfg_tx_pause_time);
        if(err || cfg_tx_pause_time!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_tx_pause_refresh_time=gtmv(m, 24);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cfg_tx_pause_refresh_time_set( %u)\n", cfg_tx_pause_refresh_time);
        if(!err) ag_drv_xxv_epn_xxv_epn_cfg_tx_pause_refresh_time_set(cfg_tx_pause_refresh_time);
        if(!err) ag_drv_xxv_epn_xxv_epn_cfg_tx_pause_refresh_time_get( &cfg_tx_pause_refresh_time);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cfg_tx_pause_refresh_time_get( %u)\n", cfg_tx_pause_refresh_time);
        if(err || cfg_tx_pause_refresh_time!=gtmv(m, 24))
            return err ? err : BDMF_ERR_IO;
    }
    {
        xxv_epn_xxv_epn_cfg_pfc_frame_processing xxv_epn_cfg_pfc_frame_processing = {.cfg_rx_pfc_force_xon=gtmv(m, 1), .cfg_tx_pfc_refresh_en=gtmv(m, 1), .cfg_rx_pass_pfc_en=gtmv(m, 1), .cfg_rx_pfc_en=gtmv(m, 1), .cfg_tx_pfc_en=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cfg_pfc_frame_processing_set( %u %u %u %u %u)\n", xxv_epn_cfg_pfc_frame_processing.cfg_rx_pfc_force_xon, xxv_epn_cfg_pfc_frame_processing.cfg_tx_pfc_refresh_en, xxv_epn_cfg_pfc_frame_processing.cfg_rx_pass_pfc_en, xxv_epn_cfg_pfc_frame_processing.cfg_rx_pfc_en, xxv_epn_cfg_pfc_frame_processing.cfg_tx_pfc_en);
        if(!err) ag_drv_xxv_epn_xxv_epn_cfg_pfc_frame_processing_set(&xxv_epn_cfg_pfc_frame_processing);
        if(!err) ag_drv_xxv_epn_xxv_epn_cfg_pfc_frame_processing_get( &xxv_epn_cfg_pfc_frame_processing);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cfg_pfc_frame_processing_get( %u %u %u %u %u)\n", xxv_epn_cfg_pfc_frame_processing.cfg_rx_pfc_force_xon, xxv_epn_cfg_pfc_frame_processing.cfg_tx_pfc_refresh_en, xxv_epn_cfg_pfc_frame_processing.cfg_rx_pass_pfc_en, xxv_epn_cfg_pfc_frame_processing.cfg_rx_pfc_en, xxv_epn_cfg_pfc_frame_processing.cfg_tx_pfc_en);
        if(err || xxv_epn_cfg_pfc_frame_processing.cfg_rx_pfc_force_xon!=gtmv(m, 1) || xxv_epn_cfg_pfc_frame_processing.cfg_tx_pfc_refresh_en!=gtmv(m, 1) || xxv_epn_cfg_pfc_frame_processing.cfg_rx_pass_pfc_en!=gtmv(m, 1) || xxv_epn_cfg_pfc_frame_processing.cfg_rx_pfc_en!=gtmv(m, 1) || xxv_epn_cfg_pfc_frame_processing.cfg_tx_pfc_en!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfg_tx_pfc_xoff_time=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cfg_tx_pfc_xoff_time_set( %u)\n", cfg_tx_pfc_xoff_time);
        if(!err) ag_drv_xxv_epn_xxv_epn_cfg_tx_pfc_xoff_time_set(cfg_tx_pfc_xoff_time);
        if(!err) ag_drv_xxv_epn_xxv_epn_cfg_tx_pfc_xoff_time_get( &cfg_tx_pfc_xoff_time);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cfg_tx_pfc_xoff_time_get( %u)\n", cfg_tx_pfc_xoff_time);
        if(err || cfg_tx_pfc_xoff_time!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_tx_pfc_refresh_time=gtmv(m, 24);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cfg_tx_pfc_refresh_time_set( %u)\n", cfg_tx_pfc_refresh_time);
        if(!err) ag_drv_xxv_epn_xxv_epn_cfg_tx_pfc_refresh_time_set(cfg_tx_pfc_refresh_time);
        if(!err) ag_drv_xxv_epn_xxv_epn_cfg_tx_pfc_refresh_time_get( &cfg_tx_pfc_refresh_time);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_cfg_tx_pfc_refresh_time_get( %u)\n", cfg_tx_pfc_refresh_time);
        if(err || cfg_tx_pfc_refresh_time!=gtmv(m, 24))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_rx_mac_ctl_sa_lo=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_rx_mac_ctl_sa_lo_set( %u)\n", cfg_rx_mac_ctl_sa_lo);
        if(!err) ag_drv_xxv_epn_xxv_epn_rx_mac_ctl_sa_lo_set(cfg_rx_mac_ctl_sa_lo);
        if(!err) ag_drv_xxv_epn_xxv_epn_rx_mac_ctl_sa_lo_get( &cfg_rx_mac_ctl_sa_lo);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_rx_mac_ctl_sa_lo_get( %u)\n", cfg_rx_mac_ctl_sa_lo);
        if(err || cfg_rx_mac_ctl_sa_lo!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfg_rx_mac_ctl_sa_hi=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_rx_mac_ctl_sa_hi_set( %u)\n", cfg_rx_mac_ctl_sa_hi);
        if(!err) ag_drv_xxv_epn_xxv_epn_rx_mac_ctl_sa_hi_set(cfg_rx_mac_ctl_sa_hi);
        if(!err) ag_drv_xxv_epn_xxv_epn_rx_mac_ctl_sa_hi_get( &cfg_rx_mac_ctl_sa_hi);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_rx_mac_ctl_sa_hi_get( %u)\n", cfg_rx_mac_ctl_sa_hi);
        if(err || cfg_rx_mac_ctl_sa_hi!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t epn_pfc_xoff_int=gtmv(m, 8);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_pfc_xoff_int_set( %u)\n", epn_pfc_xoff_int);
        if(!err) ag_drv_xxv_epn_xxv_epn_pfc_xoff_int_set(epn_pfc_xoff_int);
        if(!err) ag_drv_xxv_epn_xxv_epn_pfc_xoff_int_get( &epn_pfc_xoff_int);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_pfc_xoff_int_get( %u)\n", epn_pfc_xoff_int);
        if(err || epn_pfc_xoff_int!=gtmv(m, 8))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t epn_pfc_xoff_int_mask=gtmv(m, 8);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_pfc_xoff__mask_set( %u)\n", epn_pfc_xoff_int_mask);
        if(!err) ag_drv_xxv_epn_xxv_epn_pfc_xoff__mask_set(epn_pfc_xoff_int_mask);
        if(!err) ag_drv_xxv_epn_xxv_epn_pfc_xoff__mask_get( &epn_pfc_xoff_int_mask);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_pfc_xoff__mask_get( %u)\n", epn_pfc_xoff_int_mask);
        if(err || epn_pfc_xoff_int_mask!=gtmv(m, 8))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfg_frag_min_pkt_len=gtmv(m, 14);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_frag_min_pkt_len_set( %u)\n", cfg_frag_min_pkt_len);
        if(!err) ag_drv_xxv_epn_xxv_epn_frag_min_pkt_len_set(cfg_frag_min_pkt_len);
        if(!err) ag_drv_xxv_epn_xxv_epn_frag_min_pkt_len_get( &cfg_frag_min_pkt_len);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_frag_min_pkt_len_get( %u)\n", cfg_frag_min_pkt_len);
        if(err || cfg_frag_min_pkt_len!=gtmv(m, 14))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_glid_que_en_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_glid_que_en_0_set( %u)\n", cfg_glid_que_en_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_glid_que_en_0_set(cfg_glid_que_en_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_glid_que_en_0_get( &cfg_glid_que_en_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_glid_que_en_0_get( %u)\n", cfg_glid_que_en_0);
        if(err || cfg_glid_que_en_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_glid_que_en_1=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_glid_que_en_1_set( %u)\n", cfg_glid_que_en_1);
        if(!err) ag_drv_xxv_epn_xxv_epn_glid_que_en_1_set(cfg_glid_que_en_1);
        if(!err) ag_drv_xxv_epn_xxv_epn_glid_que_en_1_get( &cfg_glid_que_en_1);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_glid_que_en_1_get( %u)\n", cfg_glid_que_en_1);
        if(err || cfg_glid_que_en_1!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfg_glid_link_id_0=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_glid_link_id_0_set( %u)\n", cfg_glid_link_id_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_glid_link_id_0_set(cfg_glid_link_id_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_glid_link_id_0_get( &cfg_glid_link_id_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_glid_link_id_0_get( %u)\n", cfg_glid_link_id_0);
        if(err || cfg_glid_link_id_0!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfg_glid_link_id_1=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_glid_link_id_1_set( %u)\n", cfg_glid_link_id_1);
        if(!err) ag_drv_xxv_epn_xxv_epn_glid_link_id_1_set(cfg_glid_link_id_1);
        if(!err) ag_drv_xxv_epn_xxv_epn_glid_link_id_1_get( &cfg_glid_link_id_1);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_glid_link_id_1_get( %u)\n", cfg_glid_link_id_1);
        if(err || cfg_glid_link_id_1!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t utx_states_hi=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_utx_states_hi_int_set( %u)\n", utx_states_hi);
        if(!err) ag_drv_xxv_epn_xxv_utx_states_hi_int_set(utx_states_hi);
        if(!err) ag_drv_xxv_epn_xxv_utx_states_hi_int_get( &utx_states_hi);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_utx_states_hi_int_get( %u)\n", utx_states_hi);
        if(err || utx_states_hi!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t utx_states_hi_int_mask=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_utx_states_int_hi_mask_set( %u)\n", utx_states_hi_int_mask);
        if(!err) ag_drv_xxv_epn_xxv_utx_states_int_hi_mask_set(utx_states_hi_int_mask);
        if(!err) ag_drv_xxv_epn_xxv_utx_states_int_hi_mask_get( &utx_states_hi_int_mask);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_utx_states_int_hi_mask_get( %u)\n", utx_states_hi_int_mask);
        if(err || utx_states_hi_int_mask!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t drx_calc_sync_pattern_hash=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_calculated_sync_pattern_hash_set( %u)\n", drx_calc_sync_pattern_hash);
        if(!err) ag_drv_xxv_epn_xxv_epn_calculated_sync_pattern_hash_set(drx_calc_sync_pattern_hash);
        if(!err) ag_drv_xxv_epn_xxv_epn_calculated_sync_pattern_hash_get( &drx_calc_sync_pattern_hash);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_calculated_sync_pattern_hash_get( %u)\n", drx_calc_sync_pattern_hash);
        if(err || drx_calc_sync_pattern_hash!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_sync_pattern_hash=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_sync_pattern_hash_set( %u)\n", cfg_sync_pattern_hash);
        if(!err) ag_drv_xxv_epn_xxv_epn_sync_pattern_hash_set(cfg_sync_pattern_hash);
        if(!err) ag_drv_xxv_epn_xxv_epn_sync_pattern_hash_get( &cfg_sync_pattern_hash);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_sync_pattern_hash_get( %u)\n", cfg_sync_pattern_hash);
        if(err || cfg_sync_pattern_hash!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cfg_channel_map=gtmv(m, 8);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_drx_channel_map_set( %u)\n", cfg_channel_map);
        if(!err) ag_drv_xxv_epn_xxv_epn_drx_channel_map_set(cfg_channel_map);
        if(!err) ag_drv_xxv_epn_xxv_epn_drx_channel_map_get( &cfg_channel_map);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_drx_channel_map_get( %u)\n", cfg_channel_map);
        if(err || cfg_channel_map!=gtmv(m, 8))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t l2squeempty=gtmv(m, 32);
        if(!err) ag_drv_xxv_epn_xxv_epn_tx_l2s_que_empty_get( &l2squeempty);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_tx_l2s_que_empty_get( %u)\n", l2squeempty);
    }
    {
        uint32_t l2squefull=gtmv(m, 32);
        if(!err) ag_drv_xxv_epn_xxv_epn_tx_l2s_que_full_get( &l2squefull);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_tx_l2s_que_full_get( %u)\n", l2squefull);
    }
    {
        uint32_t l1ssvaoverflow=gtmv(m, 32);
        if(!err) ag_drv_xxv_epn_xxv_epn_l1_sva_overflow_get( &l1ssvaoverflow);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_l1_sva_overflow_get( %u)\n", l1ssvaoverflow);
    }
    {
        uint32_t l1suvaoverflow=gtmv(m, 32);
        if(!err) ag_drv_xxv_epn_xxv_epn_l1_uva_overflow_get( &l1suvaoverflow);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_l1_uva_overflow_get( %u)\n", l1suvaoverflow);
    }
    {
        uint32_t l1ssvasize=gtmv(m, 31);
        if(!err) ag_drv_xxv_epn_xxv_epn_l1_sva_bytes_get( &l1ssvasize);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_l1_sva_bytes_get( %u)\n", l1ssvasize);
    }
    {
        uint32_t l1suvasize=gtmv(m, 31);
        if(!err) ag_drv_xxv_epn_xxv_epn_l1_uva_bytes_get( &l1suvasize);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_l1_uva_bytes_get( %u)\n", l1suvasize);
    }
    {
        uint32_t l1sdququeempty=gtmv(m, 32);
        if(!err) ag_drv_xxv_epn_xxv_epn_tx_l1s_shp_dqu_empty_get( &l1sdququeempty);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_tx_l1s_shp_dqu_empty_get( %u)\n", l1sdququeempty);
    }
    {
        uint32_t l1sunshapedqueempty=gtmv(m, 32);
        if(!err) ag_drv_xxv_epn_xxv_epn_tx_l1s_unshaped_empty_get( &l1sunshapedqueempty);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_tx_l1s_unshaped_empty_get( %u)\n", l1sunshapedqueempty);
    }
    {
        uint32_t l2sstoppedqueues=gtmv(m, 32);
        if(!err) ag_drv_xxv_epn_xxv_epn_tx_l2s_que_stopped_get( &l2sstoppedqueues);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_tx_l2s_que_stopped_get( %u)\n", l2sstoppedqueues);
    }
    {
        uint8_t cfgl2sdebugptrsel=gtmv(m, 3);
        uint16_t l2sdebugptrstate=gtmv(m, 15);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_debug_l2s_ptr_sel_set( %u %u)\n", cfgl2sdebugptrsel, l2sdebugptrstate);
        if(!err) ag_drv_xxv_epn_xxv_epn_debug_l2s_ptr_sel_set(cfgl2sdebugptrsel, l2sdebugptrstate);
        if(!err) ag_drv_xxv_epn_xxv_epn_debug_l2s_ptr_sel_get( &cfgl2sdebugptrsel, &l2sdebugptrstate);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_debug_l2s_ptr_sel_get( %u %u)\n", cfgl2sdebugptrsel, l2sdebugptrstate);
        if(err || cfgl2sdebugptrsel!=gtmv(m, 3) || l2sdebugptrstate!=gtmv(m, 15))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t utxbbhstatusfifooverflow=gtmv(m, 32);
        if(!err) ag_drv_xxv_epn_xxv_epn_bbh_status_fifo_overflow_get( &utxbbhstatusfifooverflow);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_bbh_status_fifo_overflow_get( %u)\n", utxbbhstatusfifooverflow);
    }
    {
        uint32_t cfgl1sclracum=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_reset_l1_accumulator_set( %u)\n", cfgl1sclracum);
        if(!err) ag_drv_xxv_epn_xxv_epn_reset_l1_accumulator_set(cfgl1sclracum);
        if(!err) ag_drv_xxv_epn_xxv_epn_reset_l1_accumulator_get( &cfgl1sclracum);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_reset_l1_accumulator_get( %u)\n", cfgl1sclracum);
        if(err || cfgl1sclracum!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cfgl1suvasizesel=gtmv(m, 5);
        uint8_t cfgl1ssvasizesel=gtmv(m, 5);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_l1_accumulator_sel_set( %u %u)\n", cfgl1suvasizesel, cfgl1ssvasizesel);
        if(!err) ag_drv_xxv_epn_xxv_epn_l1_accumulator_sel_set(cfgl1suvasizesel, cfgl1ssvasizesel);
        if(!err) ag_drv_xxv_epn_xxv_epn_l1_accumulator_sel_get( &cfgl1suvasizesel, &cfgl1ssvasizesel);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_l1_accumulator_sel_get( %u %u)\n", cfgl1suvasizesel, cfgl1ssvasizesel);
        if(err || cfgl1suvasizesel!=gtmv(m, 5) || cfgl1ssvasizesel!=gtmv(m, 5))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfgflushl2sen=gtmv(m, 1);
        bdmf_boolean flushl2sdone=gtmv(m, 1);
        uint8_t cfgflushl2ssel=gtmv(m, 5);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_l2s_flush_config_set( %u %u %u)\n", cfgflushl2sen, flushl2sdone, cfgflushl2ssel);
        if(!err) ag_drv_xxv_epn_xxv_epn_l2s_flush_config_set(cfgflushl2sen, flushl2sdone, cfgflushl2ssel);
        if(!err) ag_drv_xxv_epn_xxv_epn_l2s_flush_config_get( &cfgflushl2sen, &flushl2sdone, &cfgflushl2ssel);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_l2s_flush_config_get( %u %u %u)\n", cfgflushl2sen, flushl2sdone, cfgflushl2ssel);
        if(err || cfgflushl2sen!=gtmv(m, 1) || flushl2sdone!=gtmv(m, 1) || cfgflushl2ssel!=gtmv(m, 5))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgl2sclrque=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_reset_l2_rpt_fifo_set( %u)\n", cfgl2sclrque);
        if(!err) ag_drv_xxv_epn_xxv_epn_reset_l2_rpt_fifo_set(cfgl2sclrque);
        if(!err) ag_drv_xxv_epn_xxv_epn_reset_l2_rpt_fifo_get( &cfgl2sclrque);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_reset_l2_rpt_fifo_get( %u)\n", cfgl2sclrque);
        if(err || cfgl2sclrque!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean dportbusy=gtmv(m, 1);
        uint8_t dportselect=gtmv(m, 5);
        bdmf_boolean dportcontrol=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_data_port_command_set( %u %u %u)\n", dportbusy, dportselect, dportcontrol);
        if(!err) ag_drv_xxv_epn_xxv_epn_data_port_command_set(dportbusy, dportselect, dportcontrol);
        if(!err) ag_drv_xxv_epn_xxv_epn_data_port_command_get( &dportbusy, &dportselect, &dportcontrol);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_data_port_command_get( %u %u %u)\n", dportbusy, dportselect, dportcontrol);
        if(err || dportbusy!=gtmv(m, 1) || dportselect!=gtmv(m, 5) || dportcontrol!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t dportaddr=gtmv(m, 14);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_data_port_address_set( %u)\n", dportaddr);
        if(!err) ag_drv_xxv_epn_xxv_epn_data_port_address_set(dportaddr);
        if(!err) ag_drv_xxv_epn_xxv_epn_data_port_address_get( &dportaddr);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_data_port_address_get( %u)\n", dportaddr);
        if(err || dportaddr!=gtmv(m, 14))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t dportdata0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_data_port_data_0_set( %u)\n", dportdata0);
        if(!err) ag_drv_xxv_epn_xxv_epn_data_port_data_0_set(dportdata0);
        if(!err) ag_drv_xxv_epn_xxv_epn_data_port_data_0_get( &dportdata0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_data_port_data_0_get( %u)\n", dportdata0);
        if(err || dportdata0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgpassmpcp=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_pass_gates_set( %u)\n", cfgpassmpcp);
        if(!err) ag_drv_xxv_epn_xxv_epn_pass_gates_set(cfgpassmpcp);
        if(!err) ag_drv_xxv_epn_xxv_epn_pass_gates_get( &cfgpassmpcp);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_pass_gates_get( %u)\n", cfgpassmpcp);
        if(err || cfgpassmpcp!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfgenfragresidualsync=gtmv(m, 1);
        uint16_t cfgfragresidualsynctime=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_frag_resisual_sync_set( %u %u)\n", cfgenfragresidualsync, cfgfragresidualsynctime);
        if(!err) ag_drv_xxv_epn_xxv_epn_frag_resisual_sync_set(cfgenfragresidualsync, cfgfragresidualsynctime);
        if(!err) ag_drv_xxv_epn_xxv_epn_frag_resisual_sync_get( &cfgenfragresidualsync, &cfgfragresidualsynctime);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_frag_resisual_sync_get( %u %u)\n", cfgenfragresidualsync, cfgfragresidualsynctime);
        if(err || cfgenfragresidualsync!=gtmv(m, 1) || cfgfragresidualsynctime!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfgsnfmaxsize=gtmv(m, 14);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_snf_max_size_set( %u)\n", cfgsnfmaxsize);
        if(!err) ag_drv_xxv_epn_xxv_epn_snf_max_size_set(cfgsnfmaxsize);
        if(!err) ag_drv_xxv_epn_xxv_epn_snf_max_size_get( &cfgsnfmaxsize);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_snf_max_size_get( %u)\n", cfgsnfmaxsize);
        if(err || cfgsnfmaxsize!=gtmv(m, 14))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        bdmf_boolean cfg_dns_grant_en_0=gtmv(m, 1);
        bdmf_boolean cfg_dns_fcs_check_disable_0=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_config_llid_set( %u %u %u)\n", llid_idx, cfg_dns_grant_en_0, cfg_dns_fcs_check_disable_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_config_llid_set(llid_idx, cfg_dns_grant_en_0, cfg_dns_fcs_check_disable_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_config_llid_get( llid_idx, &cfg_dns_grant_en_0, &cfg_dns_fcs_check_disable_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_config_llid_get( %u %u %u)\n", llid_idx, cfg_dns_grant_en_0, cfg_dns_fcs_check_disable_0);
        if(err || cfg_dns_grant_en_0!=gtmv(m, 1) || cfg_dns_fcs_check_disable_0!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        uint16_t cfg_dns_llid_value_0=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_llid_value_set( %u %u)\n", llid_idx, cfg_dns_llid_value_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_llid_value_set(llid_idx, cfg_dns_llid_value_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_llid_value_get( llid_idx, &cfg_dns_llid_value_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_llid_value_get( %u %u)\n", llid_idx, cfg_dns_llid_value_0);
        if(err || cfg_dns_llid_value_0!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        bdmf_boolean cfg_ups_aes_mode_0=gtmv(m, 1);
        bdmf_boolean cfg_ups_aes_en_0=gtmv(m, 1);
        bdmf_boolean cfg_ups_icf_en_0=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_config_llid_set( %u %u %u %u)\n", llid_idx, cfg_ups_aes_mode_0, cfg_ups_aes_en_0, cfg_ups_icf_en_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_config_llid_set(llid_idx, cfg_ups_aes_mode_0, cfg_ups_aes_en_0, cfg_ups_icf_en_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_config_llid_get( llid_idx, &cfg_ups_aes_mode_0, &cfg_ups_aes_en_0, &cfg_ups_icf_en_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_config_llid_get( %u %u %u %u)\n", llid_idx, cfg_ups_aes_mode_0, cfg_ups_aes_en_0, cfg_ups_icf_en_0);
        if(err || cfg_ups_aes_mode_0!=gtmv(m, 1) || cfg_ups_aes_en_0!=gtmv(m, 1) || cfg_ups_icf_en_0!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        xxv_epn_xxv_epn_ups_interrupt xxv_epn_ups_interrupt = {.ups_snf_queue_not_empty_0=gtmv(m, 1), .ups_snf_queue_empty_0=gtmv(m, 1), .chrono_gnt_out_of_order_0=gtmv(m, 1), .chrono_gnt_too_far_abort_0=gtmv(m, 1), .chrono_gnt_time_out_0=gtmv(m, 1), .chrono_gnt_full_abort_0=gtmv(m, 1), .gnt_missed_slot_0=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_interrupt_set( %u %u %u %u %u %u %u %u)\n", llid_idx, xxv_epn_ups_interrupt.ups_snf_queue_not_empty_0, xxv_epn_ups_interrupt.ups_snf_queue_empty_0, xxv_epn_ups_interrupt.chrono_gnt_out_of_order_0, xxv_epn_ups_interrupt.chrono_gnt_too_far_abort_0, xxv_epn_ups_interrupt.chrono_gnt_time_out_0, xxv_epn_ups_interrupt.chrono_gnt_full_abort_0, xxv_epn_ups_interrupt.gnt_missed_slot_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_interrupt_set(llid_idx, &xxv_epn_ups_interrupt);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_interrupt_get( llid_idx, &xxv_epn_ups_interrupt);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_interrupt_get( %u %u %u %u %u %u %u %u)\n", llid_idx, xxv_epn_ups_interrupt.ups_snf_queue_not_empty_0, xxv_epn_ups_interrupt.ups_snf_queue_empty_0, xxv_epn_ups_interrupt.chrono_gnt_out_of_order_0, xxv_epn_ups_interrupt.chrono_gnt_too_far_abort_0, xxv_epn_ups_interrupt.chrono_gnt_time_out_0, xxv_epn_ups_interrupt.chrono_gnt_full_abort_0, xxv_epn_ups_interrupt.gnt_missed_slot_0);
        if(err || xxv_epn_ups_interrupt.ups_snf_queue_not_empty_0!=gtmv(m, 1) || xxv_epn_ups_interrupt.ups_snf_queue_empty_0!=gtmv(m, 1) || xxv_epn_ups_interrupt.chrono_gnt_out_of_order_0!=gtmv(m, 1) || xxv_epn_ups_interrupt.chrono_gnt_too_far_abort_0!=gtmv(m, 1) || xxv_epn_ups_interrupt.chrono_gnt_time_out_0!=gtmv(m, 1) || xxv_epn_ups_interrupt.chrono_gnt_full_abort_0!=gtmv(m, 1) || xxv_epn_ups_interrupt.gnt_missed_slot_0!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        xxv_epn_xxv_epn_ups_interrupt_mask xxv_epn_ups_interrupt_mask = {.ups_snf_queue_not_empty_mask_0=gtmv(m, 1), .ups_snf_queue_empty_mask_0=gtmv(m, 1), .chrono_gnt_out_of_order_int_mask_0=gtmv(m, 1), .chrono_gnt_too_far_abort_int_mask_0=gtmv(m, 1), .chrono_gnt_time_out_int_mask_0=gtmv(m, 1), .chrono_gnt_full_abort_int_mask_0=gtmv(m, 1), .gnt_missed_slot_int_mask_0=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_interrupt_mask_set( %u %u %u %u %u %u %u %u)\n", llid_idx, xxv_epn_ups_interrupt_mask.ups_snf_queue_not_empty_mask_0, xxv_epn_ups_interrupt_mask.ups_snf_queue_empty_mask_0, xxv_epn_ups_interrupt_mask.chrono_gnt_out_of_order_int_mask_0, xxv_epn_ups_interrupt_mask.chrono_gnt_too_far_abort_int_mask_0, xxv_epn_ups_interrupt_mask.chrono_gnt_time_out_int_mask_0, xxv_epn_ups_interrupt_mask.chrono_gnt_full_abort_int_mask_0, xxv_epn_ups_interrupt_mask.gnt_missed_slot_int_mask_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_interrupt_mask_set(llid_idx, &xxv_epn_ups_interrupt_mask);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_interrupt_mask_get( llid_idx, &xxv_epn_ups_interrupt_mask);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_interrupt_mask_get( %u %u %u %u %u %u %u %u)\n", llid_idx, xxv_epn_ups_interrupt_mask.ups_snf_queue_not_empty_mask_0, xxv_epn_ups_interrupt_mask.ups_snf_queue_empty_mask_0, xxv_epn_ups_interrupt_mask.chrono_gnt_out_of_order_int_mask_0, xxv_epn_ups_interrupt_mask.chrono_gnt_too_far_abort_int_mask_0, xxv_epn_ups_interrupt_mask.chrono_gnt_time_out_int_mask_0, xxv_epn_ups_interrupt_mask.chrono_gnt_full_abort_int_mask_0, xxv_epn_ups_interrupt_mask.gnt_missed_slot_int_mask_0);
        if(err || xxv_epn_ups_interrupt_mask.ups_snf_queue_not_empty_mask_0!=gtmv(m, 1) || xxv_epn_ups_interrupt_mask.ups_snf_queue_empty_mask_0!=gtmv(m, 1) || xxv_epn_ups_interrupt_mask.chrono_gnt_out_of_order_int_mask_0!=gtmv(m, 1) || xxv_epn_ups_interrupt_mask.chrono_gnt_too_far_abort_int_mask_0!=gtmv(m, 1) || xxv_epn_ups_interrupt_mask.chrono_gnt_time_out_int_mask_0!=gtmv(m, 1) || xxv_epn_ups_interrupt_mask.chrono_gnt_full_abort_int_mask_0!=gtmv(m, 1) || xxv_epn_ups_interrupt_mask.gnt_missed_slot_int_mask_0!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        uint32_t cnt_epn_dns_frame_rx_index_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_frame_rx_index_set( %u %u)\n", llid_idx, cnt_epn_dns_frame_rx_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_frame_rx_index_set(llid_idx, cnt_epn_dns_frame_rx_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_frame_rx_index_get( llid_idx, &cnt_epn_dns_frame_rx_index_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_frame_rx_index_get( %u %u)\n", llid_idx, cnt_epn_dns_frame_rx_index_0);
        if(err || cnt_epn_dns_frame_rx_index_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        uint32_t cnt_epn_dns_fcs_errors_index_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_fcs_error_index_set( %u %u)\n", llid_idx, cnt_epn_dns_fcs_errors_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_fcs_error_index_set(llid_idx, cnt_epn_dns_fcs_errors_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_fcs_error_index_get( llid_idx, &cnt_epn_dns_fcs_errors_index_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_fcs_error_index_get( %u %u)\n", llid_idx, cnt_epn_dns_fcs_errors_index_0);
        if(err || cnt_epn_dns_fcs_errors_index_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        uint32_t cnt_epn_dns_gates_index_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_gates_index_set( %u %u)\n", llid_idx, cnt_epn_dns_gates_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_gates_index_set(llid_idx, cnt_epn_dns_gates_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_gates_index_get( llid_idx, &cnt_epn_dns_gates_index_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_gates_index_get( %u %u)\n", llid_idx, cnt_epn_dns_gates_index_0);
        if(err || cnt_epn_dns_gates_index_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        uint32_t cnt_epn_dns_oversize_index_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_oversize_index_set( %u %u)\n", llid_idx, cnt_epn_dns_oversize_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_oversize_index_set(llid_idx, cnt_epn_dns_oversize_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_oversize_index_get( llid_idx, &cnt_epn_dns_oversize_index_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_oversize_index_get( %u %u)\n", llid_idx, cnt_epn_dns_oversize_index_0);
        if(err || cnt_epn_dns_oversize_index_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        uint32_t cnt_epn_dns_oam_index_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_oam_index_set( %u %u)\n", llid_idx, cnt_epn_dns_oam_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_oam_index_set(llid_idx, cnt_epn_dns_oam_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_oam_index_get( llid_idx, &cnt_epn_dns_oam_index_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_oam_index_get( %u %u)\n", llid_idx, cnt_epn_dns_oam_index_0);
        if(err || cnt_epn_dns_oam_index_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        uint32_t cnt_epn_dns_runts_index_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_runts_index_set( %u %u)\n", llid_idx, cnt_epn_dns_runts_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_runts_index_set(llid_idx, cnt_epn_dns_runts_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_runts_index_get( llid_idx, &cnt_epn_dns_runts_index_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_runts_index_get( %u %u)\n", llid_idx, cnt_epn_dns_runts_index_0);
        if(err || cnt_epn_dns_runts_index_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        uint32_t cnt_epn_dns_pkt_64_index_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_pkt_64_index_set( %u %u)\n", llid_idx, cnt_epn_dns_pkt_64_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_pkt_64_index_set(llid_idx, cnt_epn_dns_pkt_64_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_pkt_64_index_get( llid_idx, &cnt_epn_dns_pkt_64_index_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_pkt_64_index_get( %u %u)\n", llid_idx, cnt_epn_dns_pkt_64_index_0);
        if(err || cnt_epn_dns_pkt_64_index_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        uint32_t cnt_epn_dns_pkt_65_127_index_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_pkt_65_127_index_set( %u %u)\n", llid_idx, cnt_epn_dns_pkt_65_127_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_pkt_65_127_index_set(llid_idx, cnt_epn_dns_pkt_65_127_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_pkt_65_127_index_get( llid_idx, &cnt_epn_dns_pkt_65_127_index_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_pkt_65_127_index_get( %u %u)\n", llid_idx, cnt_epn_dns_pkt_65_127_index_0);
        if(err || cnt_epn_dns_pkt_65_127_index_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        uint32_t cnt_epn_dns_pkt_256_511_index_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_pkt_256_511_index_set( %u %u)\n", llid_idx, cnt_epn_dns_pkt_256_511_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_pkt_256_511_index_set(llid_idx, cnt_epn_dns_pkt_256_511_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_pkt_256_511_index_get( llid_idx, &cnt_epn_dns_pkt_256_511_index_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_pkt_256_511_index_get( %u %u)\n", llid_idx, cnt_epn_dns_pkt_256_511_index_0);
        if(err || cnt_epn_dns_pkt_256_511_index_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        uint32_t cnt_epn_dns_pkt_512_1023_index_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_pkt_512_1023_index_set( %u %u)\n", llid_idx, cnt_epn_dns_pkt_512_1023_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_pkt_512_1023_index_set(llid_idx, cnt_epn_dns_pkt_512_1023_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_pkt_512_1023_index_get( llid_idx, &cnt_epn_dns_pkt_512_1023_index_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_pkt_512_1023_index_get( %u %u)\n", llid_idx, cnt_epn_dns_pkt_512_1023_index_0);
        if(err || cnt_epn_dns_pkt_512_1023_index_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        uint32_t cnt_epn_dns_pkt_1024_2047_index_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_pkt_1024_2047_index_set( %u %u)\n", llid_idx, cnt_epn_dns_pkt_1024_2047_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_pkt_1024_2047_index_set(llid_idx, cnt_epn_dns_pkt_1024_2047_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_pkt_1024_2047_index_get( llid_idx, &cnt_epn_dns_pkt_1024_2047_index_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_pkt_1024_2047_index_get( %u %u)\n", llid_idx, cnt_epn_dns_pkt_1024_2047_index_0);
        if(err || cnt_epn_dns_pkt_1024_2047_index_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        uint32_t cnt_epn_dns_pkt_2048_4095_index_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_pkt_2048_4095_index_set( %u %u)\n", llid_idx, cnt_epn_dns_pkt_2048_4095_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_pkt_2048_4095_index_set(llid_idx, cnt_epn_dns_pkt_2048_4095_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_pkt_2048_4095_index_get( llid_idx, &cnt_epn_dns_pkt_2048_4095_index_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_pkt_2048_4095_index_get( %u %u)\n", llid_idx, cnt_epn_dns_pkt_2048_4095_index_0);
        if(err || cnt_epn_dns_pkt_2048_4095_index_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        uint32_t cnt_epn_dns_pkt_4096_8191_index_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_pkt_4096_8191_index_set( %u %u)\n", llid_idx, cnt_epn_dns_pkt_4096_8191_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_pkt_4096_8191_index_set(llid_idx, cnt_epn_dns_pkt_4096_8191_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_pkt_4096_8191_index_get( llid_idx, &cnt_epn_dns_pkt_4096_8191_index_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_pkt_4096_8191_index_get( %u %u)\n", llid_idx, cnt_epn_dns_pkt_4096_8191_index_0);
        if(err || cnt_epn_dns_pkt_4096_8191_index_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        uint32_t cnt_epn_dns_pkt_above_8191_index_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_pkt_above_8191_index_set( %u %u)\n", llid_idx, cnt_epn_dns_pkt_above_8191_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_pkt_above_8191_index_set(llid_idx, cnt_epn_dns_pkt_above_8191_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_dns_pkt_above_8191_index_get( llid_idx, &cnt_epn_dns_pkt_above_8191_index_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_dns_pkt_above_8191_index_get( %u %u)\n", llid_idx, cnt_epn_dns_pkt_above_8191_index_0);
        if(err || cnt_epn_dns_pkt_above_8191_index_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        uint32_t cnt_epn_ups_broadcast_index_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_broadcast_index_set( %u %u)\n", llid_idx, cnt_epn_ups_broadcast_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_broadcast_index_set(llid_idx, cnt_epn_ups_broadcast_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_broadcast_index_get( llid_idx, &cnt_epn_ups_broadcast_index_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_broadcast_index_get( %u %u)\n", llid_idx, cnt_epn_ups_broadcast_index_0);
        if(err || cnt_epn_ups_broadcast_index_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        uint32_t cnt_epn_ups_multicast_index_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_multicast_index_set( %u %u)\n", llid_idx, cnt_epn_ups_multicast_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_multicast_index_set(llid_idx, cnt_epn_ups_multicast_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_multicast_index_get( llid_idx, &cnt_epn_ups_multicast_index_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_multicast_index_get( %u %u)\n", llid_idx, cnt_epn_ups_multicast_index_0);
        if(err || cnt_epn_ups_multicast_index_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        uint32_t cnt_epn_ups_envelopes_index_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_envelope_index_set( %u %u)\n", llid_idx, cnt_epn_ups_envelopes_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_envelope_index_set(llid_idx, cnt_epn_ups_envelopes_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_envelope_index_get( llid_idx, &cnt_epn_ups_envelopes_index_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_envelope_index_get( %u %u)\n", llid_idx, cnt_epn_ups_envelopes_index_0);
        if(err || cnt_epn_ups_envelopes_index_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        uint32_t cnt_epn_ups_packets_index_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_packets_index_set( %u %u)\n", llid_idx, cnt_epn_ups_packets_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_packets_index_set(llid_idx, cnt_epn_ups_packets_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_packets_index_get( llid_idx, &cnt_epn_ups_packets_index_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_packets_index_get( %u %u)\n", llid_idx, cnt_epn_ups_packets_index_0);
        if(err || cnt_epn_ups_packets_index_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        uint32_t cnt_epn_ups_pkt_64_index_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_pkt_64_index_set( %u %u)\n", llid_idx, cnt_epn_ups_pkt_64_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_pkt_64_index_set(llid_idx, cnt_epn_ups_pkt_64_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_pkt_64_index_get( llid_idx, &cnt_epn_ups_pkt_64_index_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_pkt_64_index_get( %u %u)\n", llid_idx, cnt_epn_ups_pkt_64_index_0);
        if(err || cnt_epn_ups_pkt_64_index_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        uint32_t cnt_epn_ups_pkt_65_127_index_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_pkt_65_127_index_set( %u %u)\n", llid_idx, cnt_epn_ups_pkt_65_127_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_pkt_65_127_index_set(llid_idx, cnt_epn_ups_pkt_65_127_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_pkt_65_127_index_get( llid_idx, &cnt_epn_ups_pkt_65_127_index_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_pkt_65_127_index_get( %u %u)\n", llid_idx, cnt_epn_ups_pkt_65_127_index_0);
        if(err || cnt_epn_ups_pkt_65_127_index_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        uint32_t cnt_epn_ups_pkt_128_255_index_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_pkt_128_255_index_set( %u %u)\n", llid_idx, cnt_epn_ups_pkt_128_255_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_pkt_128_255_index_set(llid_idx, cnt_epn_ups_pkt_128_255_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_pkt_128_255_index_get( llid_idx, &cnt_epn_ups_pkt_128_255_index_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_pkt_128_255_index_get( %u %u)\n", llid_idx, cnt_epn_ups_pkt_128_255_index_0);
        if(err || cnt_epn_ups_pkt_128_255_index_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        uint32_t cnt_epn_ups_pkt_256_511_index_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_pkt_256_511_index_set( %u %u)\n", llid_idx, cnt_epn_ups_pkt_256_511_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_pkt_256_511_index_set(llid_idx, cnt_epn_ups_pkt_256_511_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_pkt_256_511_index_get( llid_idx, &cnt_epn_ups_pkt_256_511_index_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_pkt_256_511_index_get( %u %u)\n", llid_idx, cnt_epn_ups_pkt_256_511_index_0);
        if(err || cnt_epn_ups_pkt_256_511_index_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        uint32_t cnt_epn_ups_pkt_512_1023_index_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_pkt_512_1023_index_set( %u %u)\n", llid_idx, cnt_epn_ups_pkt_512_1023_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_pkt_512_1023_index_set(llid_idx, cnt_epn_ups_pkt_512_1023_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_pkt_512_1023_index_get( llid_idx, &cnt_epn_ups_pkt_512_1023_index_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_pkt_512_1023_index_get( %u %u)\n", llid_idx, cnt_epn_ups_pkt_512_1023_index_0);
        if(err || cnt_epn_ups_pkt_512_1023_index_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        uint32_t cnt_epn_ups_pkt_1024_2047_index_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_pkt_1024_2047_index_set( %u %u)\n", llid_idx, cnt_epn_ups_pkt_1024_2047_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_pkt_1024_2047_index_set(llid_idx, cnt_epn_ups_pkt_1024_2047_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_pkt_1024_2047_index_get( llid_idx, &cnt_epn_ups_pkt_1024_2047_index_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_pkt_1024_2047_index_get( %u %u)\n", llid_idx, cnt_epn_ups_pkt_1024_2047_index_0);
        if(err || cnt_epn_ups_pkt_1024_2047_index_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        uint32_t cnt_epn_ups_pkt_2048_4095_index_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_pkt_2048_4095_index_set( %u %u)\n", llid_idx, cnt_epn_ups_pkt_2048_4095_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_pkt_2048_4095_index_set(llid_idx, cnt_epn_ups_pkt_2048_4095_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_pkt_2048_4095_index_get( llid_idx, &cnt_epn_ups_pkt_2048_4095_index_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_pkt_2048_4095_index_get( %u %u)\n", llid_idx, cnt_epn_ups_pkt_2048_4095_index_0);
        if(err || cnt_epn_ups_pkt_2048_4095_index_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        uint32_t cnt_epn_ups_pkt_4096_8191_index_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_pkt_4096_8191_index_set( %u %u)\n", llid_idx, cnt_epn_ups_pkt_4096_8191_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_pkt_4096_8191_index_set(llid_idx, cnt_epn_ups_pkt_4096_8191_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_pkt_4096_8191_index_get( llid_idx, &cnt_epn_ups_pkt_4096_8191_index_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_pkt_4096_8191_index_get( %u %u)\n", llid_idx, cnt_epn_ups_pkt_4096_8191_index_0);
        if(err || cnt_epn_ups_pkt_4096_8191_index_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        uint32_t cnt_epn_ups_pkt_above_8191_index_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_pkt_above_8191_index_set( %u %u)\n", llid_idx, cnt_epn_ups_pkt_above_8191_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_pkt_above_8191_index_set(llid_idx, cnt_epn_ups_pkt_above_8191_index_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_pkt_above_8191_index_get( llid_idx, &cnt_epn_ups_pkt_above_8191_index_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_pkt_above_8191_index_get( %u %u)\n", llid_idx, cnt_epn_ups_pkt_above_8191_index_0);
        if(err || cnt_epn_ups_pkt_above_8191_index_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t llid_idx=gtmv(m, 5);
        uint32_t cfg_glid_burst_limit_0=gtmv(m, 18);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_glid_burst_limit_set( %u %u)\n", llid_idx, cfg_glid_burst_limit_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_glid_burst_limit_set(llid_idx, cfg_glid_burst_limit_0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_glid_burst_limit_get( llid_idx, &cfg_glid_burst_limit_0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_glid_burst_limit_get( %u %u)\n", llid_idx, cfg_glid_burst_limit_0);
        if(err || cfg_glid_burst_limit_0!=gtmv(m, 18))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t shaper_idx=gtmv(m, 5);
        uint32_t cfgshprate0=gtmv(m, 23);
        uint8_t cfgshpbstsize0=gtmv(m, 8);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_config_set( %u %u %u)\n", shaper_idx, cfgshprate0, cfgshpbstsize0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_config_set(shaper_idx, cfgshprate0, cfgshpbstsize0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_config_get( shaper_idx, &cfgshprate0, &cfgshpbstsize0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_config_get( %u %u %u)\n", shaper_idx, cfgshprate0, cfgshpbstsize0);
        if(err || cfgshprate0!=gtmv(m, 23) || cfgshpbstsize0!=gtmv(m, 8))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t shaper_idx=gtmv(m, 5);
        uint32_t cfgshpen0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_que_en_set( %u %u)\n", shaper_idx, cfgshpen0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_que_en_set(shaper_idx, cfgshpen0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_que_en_get( shaper_idx, &cfgshpen0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_que_en_get( %u %u)\n", shaper_idx, cfgshpen0);
        if(err || cfgshpen0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t shaper_idx=gtmv(m, 5);
        uint32_t cfgshpmask0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_que_mask_set( %u %u)\n", shaper_idx, cfgshpmask0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_que_mask_set(shaper_idx, cfgshpmask0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_que_mask_get( shaper_idx, &cfgshpmask0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_l1s_shp_que_mask_get( %u %u)\n", shaper_idx, cfgshpmask0);
        if(err || cfgshpmask0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t queue_idx=gtmv(m, 5);
        uint16_t cfgl2squeend0=gtmv(m, 12);
        uint16_t cfgl2squestart0=gtmv(m, 12);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_l2s_que_config_set( %u %u %u)\n", queue_idx, cfgl2squeend0, cfgl2squestart0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_l2s_que_config_set(queue_idx, cfgl2squeend0, cfgl2squestart0);
        if(!err) ag_drv_xxv_epn_xxv_epn_ups_l2s_que_config_get( queue_idx, &cfgl2squeend0, &cfgl2squestart0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_ups_l2s_que_config_get( %u %u %u)\n", queue_idx, cfgl2squeend0, cfgl2squestart0);
        if(err || cfgl2squeend0!=gtmv(m, 12) || cfgl2squestart0!=gtmv(m, 12))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t queue_idx=gtmv(m, 5);
        uint8_t cfgquellidmap0=gtmv(m, 5);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_queue_llid_map_set( %u %u)\n", queue_idx, cfgquellidmap0);
        if(!err) ag_drv_xxv_epn_xxv_epn_queue_llid_map_set(queue_idx, cfgquellidmap0);
        if(!err) ag_drv_xxv_epn_xxv_epn_queue_llid_map_get( queue_idx, &cfgquellidmap0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_epn_xxv_epn_queue_llid_map_get( %u %u)\n", queue_idx, cfgquellidmap0);
        if(err || cfgquellidmap0!=gtmv(m, 5))
            return err ? err : BDMF_ERR_IO;
    }
    return err;
}

static int bcm_xxv_epn_cli_address(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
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
    case bdmf_address_xxv_epn_spare : reg = &RU_REG(XXV_EPN, XXV_EPN_SPARE); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_block_int : reg = &RU_REG(XXV_EPN, XXV_EPN_BLOCK_INT); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_block_int_mask : reg = &RU_REG(XXV_EPN, XXV_EPN_BLOCK_INT_MASK); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_ram_ecc_int : reg = &RU_REG(XXV_EPN, XXV_EPN_RAM_ECC_INT); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_ram_ecc_int_mask : reg = &RU_REG(XXV_EPN, XXV_EPN_RAM_ECC_INT_MASK); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_config : reg = &RU_REG(XXV_EPN, XXV_EPN_CONFIG); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_dns_config : reg = &RU_REG(XXV_EPN, XXV_EPN_DNS_CONFIG); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_dns_mpcp_time_out : reg = &RU_REG(XXV_EPN, XXV_EPN_DNS_MPCP_TIME_OUT); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_ups_plid_value : reg = &RU_REG(XXV_EPN, XXV_EPN_UPS_PLID_VALUE); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_ups_mlid_value : reg = &RU_REG(XXV_EPN, XXV_EPN_UPS_MLID_VALUE); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_broadcast_llid_value : reg = &RU_REG(XXV_EPN, XXV_EPN_BROADCAST_LLID_VALUE); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_broadcast_mlid_value : reg = &RU_REG(XXV_EPN, XXV_EPN_BROADCAST_MLID_VALUE); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_broadcast_plid_value : reg = &RU_REG(XXV_EPN, XXV_EPN_BROADCAST_PLID_VALUE); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_ups_report_time_out : reg = &RU_REG(XXV_EPN, XXV_EPN_UPS_REPORT_TIME_OUT); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_gnt_start_margin : reg = &RU_REG(XXV_EPN, XXV_EPN_GNT_START_MARGIN); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_min_gnt_start_margin : reg = &RU_REG(XXV_EPN, XXV_EPN_MIN_GNT_START_MARGIN); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_discovery_offset : reg = &RU_REG(XXV_EPN, XXV_EPN_DISCOVERY_OFFSET); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_discovery_queue : reg = &RU_REG(XXV_EPN, XXV_EPN_DISCOVERY_QUEUE); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_discovery_size : reg = &RU_REG(XXV_EPN, XXV_EPN_DISCOVERY_SIZE); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_discovery_rssi_value : reg = &RU_REG(XXV_EPN, XXV_EPN_DISCOVERY_RSSI_VALUE); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_plid_gate_mpcp_rx_time : reg = &RU_REG(XXV_EPN, XXV_EPN_PLID_GATE_MPCP_RX_TIME); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_plid_gate_mpcp_correction : reg = &RU_REG(XXV_EPN, XXV_EPN_PLID_GATE_MPCP_CORRECTION); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_plid_gate_mpcp_time : reg = &RU_REG(XXV_EPN, XXV_EPN_PLID_GATE_MPCP_TIME); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_dn_ts_offset_lo : reg = &RU_REG(XXV_EPN, XXV_EPN_DN_TS_OFFSET_LO); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_dn_ts_offset_hi : reg = &RU_REG(XXV_EPN, XXV_EPN_DN_TS_OFFSET_HI); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_dn_1588_timestamp_lo : reg = &RU_REG(XXV_EPN, XXV_EPN_DN_1588_TIMESTAMP_LO); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_dn_1588_timestamp_hi : reg = &RU_REG(XXV_EPN, XXV_EPN_DN_1588_TIMESTAMP_HI); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_rpt_da_lo : reg = &RU_REG(XXV_EPN, XXV_EPN_RPT_DA_LO); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_rpt_da_hi : reg = &RU_REG(XXV_EPN, XXV_EPN_RPT_DA_HI); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_rpt_sa_lo : reg = &RU_REG(XXV_EPN, XXV_EPN_RPT_SA_LO); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_rpt_sa_hi : reg = &RU_REG(XXV_EPN, XXV_EPN_RPT_SA_HI); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_cnt_discovery_gates_processed : reg = &RU_REG(XXV_EPN, XXV_EPN_CNT_DISCOVERY_GATES_PROCESSED); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_cnt_dns_unmapped_bytes_lower : reg = &RU_REG(XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_BYTES_LOWER); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_cnt_dns_unmapped_bytes_shadow : reg = &RU_REG(XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_BYTES_SHADOW); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_cnt_dns_unmapped_bytes_upper : reg = &RU_REG(XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_BYTES_UPPER); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_cnt_dns_unmapped_packets : reg = &RU_REG(XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_PACKETS); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_cnt_dns_unmapped_fcs_errors : reg = &RU_REG(XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_FCS_ERRORS); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_cnt_dns_unmapped_gates : reg = &RU_REG(XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_GATES); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_cnt_dns_unmapped_oversize : reg = &RU_REG(XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_OVERSIZE); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_cnt_dns_unmapped_runts : reg = &RU_REG(XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_RUNTS); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_cnt_dns_unmapped_oam : reg = &RU_REG(XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_OAM); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_cnt_dns_unmapped_64 : reg = &RU_REG(XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_64); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_cnt_dns_unmapped_65_127 : reg = &RU_REG(XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_65_127); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_cnt_dns_unmapped_128_255 : reg = &RU_REG(XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_128_255); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_cnt_dns_unmapped_256_511 : reg = &RU_REG(XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_256_511); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_cnt_dns_unmapped_512_1023 : reg = &RU_REG(XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_512_1023); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_cnt_dns_unmapped_1024_2047 : reg = &RU_REG(XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_1024_2047); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_cnt_dns_unmapped_2048_4095 : reg = &RU_REG(XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_2048_4095); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_cnt_dns_unmapped_4096_8191 : reg = &RU_REG(XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_4096_8191); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_cnt_dns_unmapped_above_8191 : reg = &RU_REG(XXV_EPN, XXV_EPN_CNT_DNS_UNMAPPED_ABOVE_8191); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_cnt_ups_bursts : reg = &RU_REG(XXV_EPN, XXV_EPN_CNT_UPS_BURSTS); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_cnt_ups_reports : reg = &RU_REG(XXV_EPN, XXV_EPN_CNT_UPS_REPORTS); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_cnt_ups_oam : reg = &RU_REG(XXV_EPN, XXV_EPN_CNT_UPS_OAM); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_xxvif_events_int : reg = &RU_REG(XXV_EPN, XXV_EPN_XXVIF_EVENTS_INT); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_xxvif_events_int_mask : reg = &RU_REG(XXV_EPN, XXV_EPN_XXVIF_EVENTS_INT_MASK); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_xxvif_epn_events_int : reg = &RU_REG(XXV_EPN, XXV_XXVIF_EPN_EVENTS_INT); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_xxvif_epn_events_int_mask : reg = &RU_REG(XXV_EPN, XXV_XXVIF_EPN_EVENTS_INT_MASK); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_drx_gnt_states_int : reg = &RU_REG(XXV_EPN, XXV_DRX_GNT_STATES_INT); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_drx_gnt_states_int_mask : reg = &RU_REG(XXV_EPN, XXV_DRX_GNT_STATES_INT_MASK); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_drx_states_int : reg = &RU_REG(XXV_EPN, XXV_DRX_STATES_INT); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_drx_states_int_mask : reg = &RU_REG(XXV_EPN, XXV_DRX_STATES_INT_MASK); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_utx_states_int : reg = &RU_REG(XXV_EPN, XXV_UTX_STATES_INT); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_utx_states_int_mask : reg = &RU_REG(XXV_EPN, XXV_UTX_STATES_INT_MASK); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_cfg_mpcp_time_stamp_corrections : reg = &RU_REG(XXV_EPN, XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_cfg_mpcp_time_offset_alarm_threshold : reg = &RU_REG(XXV_EPN, XXV_EPN_CFG_MPCP_TIME_OFFSET_ALARM_THRESHOLD); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_cfg_upstream_per_packet_overhead : reg = &RU_REG(XXV_EPN, XXV_EPN_CFG_UPSTREAM_PER_PACKET_OVERHEAD); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_cfg_pause_frame_processing : reg = &RU_REG(XXV_EPN, XXV_EPN_CFG_PAUSE_FRAME_PROCESSING); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_cfg_tx_pause_time : reg = &RU_REG(XXV_EPN, XXV_EPN_CFG_TX_PAUSE_TIME); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_cfg_tx_pause_refresh_time : reg = &RU_REG(XXV_EPN, XXV_EPN_CFG_TX_PAUSE_REFRESH_TIME); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_cfg_pfc_frame_processing : reg = &RU_REG(XXV_EPN, XXV_EPN_CFG_PFC_FRAME_PROCESSING); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_cfg_tx_pfc_xoff_time : reg = &RU_REG(XXV_EPN, XXV_EPN_CFG_TX_PFC_XOFF_TIME); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_cfg_tx_pfc_refresh_time : reg = &RU_REG(XXV_EPN, XXV_EPN_CFG_TX_PFC_REFRESH_TIME); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_rx_mac_ctl_sa_lo : reg = &RU_REG(XXV_EPN, XXV_EPN_RX_MAC_CTL_SA_LO); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_rx_mac_ctl_sa_hi : reg = &RU_REG(XXV_EPN, XXV_EPN_RX_MAC_CTL_SA_HI); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_pfc_xoff_int : reg = &RU_REG(XXV_EPN, XXV_EPN_PFC_XOFF_INT); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_pfc_xoff__mask : reg = &RU_REG(XXV_EPN, XXV_EPN_PFC_XOFF__MASK); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_frag_min_pkt_len : reg = &RU_REG(XXV_EPN, XXV_EPN_FRAG_MIN_PKT_LEN); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_glid_que_en_0 : reg = &RU_REG(XXV_EPN, XXV_EPN_GLID_QUE_EN_0); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_glid_que_en_1 : reg = &RU_REG(XXV_EPN, XXV_EPN_GLID_QUE_EN_1); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_glid_link_id_0 : reg = &RU_REG(XXV_EPN, XXV_EPN_GLID_LINK_ID_0); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_glid_link_id_1 : reg = &RU_REG(XXV_EPN, XXV_EPN_GLID_LINK_ID_1); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_utx_states_hi_int : reg = &RU_REG(XXV_EPN, XXV_UTX_STATES_HI_INT); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_utx_states_int_hi_mask : reg = &RU_REG(XXV_EPN, XXV_UTX_STATES_INT_HI_MASK); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_calculated_sync_pattern_hash : reg = &RU_REG(XXV_EPN, XXV_EPN_CALCULATED_SYNC_PATTERN_HASH); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_sync_pattern_hash : reg = &RU_REG(XXV_EPN, XXV_EPN_SYNC_PATTERN_HASH); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_drx_channel_map : reg = &RU_REG(XXV_EPN, XXV_EPN_DRX_CHANNEL_MAP); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_tx_l2s_que_empty : reg = &RU_REG(XXV_EPN, XXV_EPN_TX_L2S_QUE_EMPTY); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_tx_l2s_que_full : reg = &RU_REG(XXV_EPN, XXV_EPN_TX_L2S_QUE_FULL); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_l1_sva_overflow : reg = &RU_REG(XXV_EPN, XXV_EPN_L1_SVA_OVERFLOW); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_l1_uva_overflow : reg = &RU_REG(XXV_EPN, XXV_EPN_L1_UVA_OVERFLOW); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_l1_sva_bytes : reg = &RU_REG(XXV_EPN, XXV_EPN_L1_SVA_BYTES); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_l1_uva_bytes : reg = &RU_REG(XXV_EPN, XXV_EPN_L1_UVA_BYTES); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_tx_l1s_shp_dqu_empty : reg = &RU_REG(XXV_EPN, XXV_EPN_TX_L1S_SHP_DQU_EMPTY); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_tx_l1s_unshaped_empty : reg = &RU_REG(XXV_EPN, XXV_EPN_TX_L1S_UNSHAPED_EMPTY); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_tx_l2s_que_stopped : reg = &RU_REG(XXV_EPN, XXV_EPN_TX_L2S_QUE_STOPPED); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_debug_l2s_ptr_sel : reg = &RU_REG(XXV_EPN, XXV_EPN_DEBUG_L2S_PTR_SEL); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_bbh_status_fifo_overflow : reg = &RU_REG(XXV_EPN, XXV_EPN_BBH_STATUS_FIFO_OVERFLOW); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_reset_l1_accumulator : reg = &RU_REG(XXV_EPN, XXV_EPN_RESET_L1_ACCUMULATOR); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_l1_accumulator_sel : reg = &RU_REG(XXV_EPN, XXV_EPN_L1_ACCUMULATOR_SEL); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_l2s_flush_config : reg = &RU_REG(XXV_EPN, XXV_EPN_L2S_FLUSH_CONFIG); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_reset_l2_rpt_fifo : reg = &RU_REG(XXV_EPN, XXV_EPN_RESET_L2_RPT_FIFO); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_data_port_command : reg = &RU_REG(XXV_EPN, XXV_EPN_DATA_PORT_COMMAND); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_data_port_address : reg = &RU_REG(XXV_EPN, XXV_EPN_DATA_PORT_ADDRESS); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_data_port_data_0 : reg = &RU_REG(XXV_EPN, XXV_EPN_DATA_PORT_DATA_0); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_pass_gates : reg = &RU_REG(XXV_EPN, XXV_EPN_PASS_GATES); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_frag_resisual_sync : reg = &RU_REG(XXV_EPN, XXV_EPN_FRAG_RESISUAL_SYNC); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_snf_max_size : reg = &RU_REG(XXV_EPN, XXV_EPN_SNF_MAX_SIZE); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_dns_config_llid : reg = &RU_REG(XXV_EPN, XXV_EPN_DNS_CONFIG_LLID); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_dns_llid_value : reg = &RU_REG(XXV_EPN, XXV_EPN_DNS_LLID_VALUE); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_ups_config_llid : reg = &RU_REG(XXV_EPN, XXV_EPN_UPS_CONFIG_LLID); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_ups_interrupt : reg = &RU_REG(XXV_EPN, XXV_EPN_UPS_INTERRUPT); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_ups_interrupt_mask : reg = &RU_REG(XXV_EPN, XXV_EPN_UPS_INTERRUPT_MASK); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_dns_frame_rx_index : reg = &RU_REG(XXV_EPN, XXV_EPN_DNS_FRAME_RX_INDEX); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_dns_fcs_error_index : reg = &RU_REG(XXV_EPN, XXV_EPN_DNS_FCS_ERROR_INDEX); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_dns_gates_index : reg = &RU_REG(XXV_EPN, XXV_EPN_DNS_GATES_INDEX); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_dns_oversize_index : reg = &RU_REG(XXV_EPN, XXV_EPN_DNS_OVERSIZE_INDEX); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_dns_oam_index : reg = &RU_REG(XXV_EPN, XXV_EPN_DNS_OAM_INDEX); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_dns_runts_index : reg = &RU_REG(XXV_EPN, XXV_EPN_DNS_RUNTS_INDEX); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_dns_pkt_64_index : reg = &RU_REG(XXV_EPN, XXV_EPN_DNS_PKT_64_INDEX); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_dns_pkt_65_127_index : reg = &RU_REG(XXV_EPN, XXV_EPN_DNS_PKT_65_127_INDEX); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_dns_pkt_256_511_index : reg = &RU_REG(XXV_EPN, XXV_EPN_DNS_PKT_256_511_INDEX); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_dns_pkt_512_1023_index : reg = &RU_REG(XXV_EPN, XXV_EPN_DNS_PKT_512_1023_INDEX); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_dns_pkt_1024_2047_index : reg = &RU_REG(XXV_EPN, XXV_EPN_DNS_PKT_1024_2047_INDEX); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_dns_pkt_2048_4095_index : reg = &RU_REG(XXV_EPN, XXV_EPN_DNS_PKT_2048_4095_INDEX); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_dns_pkt_4096_8191_index : reg = &RU_REG(XXV_EPN, XXV_EPN_DNS_PKT_4096_8191_INDEX); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_dns_pkt_above_8191_index : reg = &RU_REG(XXV_EPN, XXV_EPN_DNS_PKT_ABOVE_8191_INDEX); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_ups_broadcast_index : reg = &RU_REG(XXV_EPN, XXV_EPN_UPS_BROADCAST_INDEX); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_ups_multicast_index : reg = &RU_REG(XXV_EPN, XXV_EPN_UPS_MULTICAST_INDEX); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_ups_envelope_index : reg = &RU_REG(XXV_EPN, XXV_EPN_UPS_ENVELOPE_INDEX); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_ups_packets_index : reg = &RU_REG(XXV_EPN, XXV_EPN_UPS_PACKETS_INDEX); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_ups_pkt_64_index : reg = &RU_REG(XXV_EPN, XXV_EPN_UPS_PKT_64_INDEX); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_ups_pkt_65_127_index : reg = &RU_REG(XXV_EPN, XXV_EPN_UPS_PKT_65_127_INDEX); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_ups_pkt_128_255_index : reg = &RU_REG(XXV_EPN, XXV_EPN_UPS_PKT_128_255_INDEX); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_ups_pkt_256_511_index : reg = &RU_REG(XXV_EPN, XXV_EPN_UPS_PKT_256_511_INDEX); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_ups_pkt_512_1023_index : reg = &RU_REG(XXV_EPN, XXV_EPN_UPS_PKT_512_1023_INDEX); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_ups_pkt_1024_2047_index : reg = &RU_REG(XXV_EPN, XXV_EPN_UPS_PKT_1024_2047_INDEX); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_ups_pkt_2048_4095_index : reg = &RU_REG(XXV_EPN, XXV_EPN_UPS_PKT_2048_4095_INDEX); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_ups_pkt_4096_8191_index : reg = &RU_REG(XXV_EPN, XXV_EPN_UPS_PKT_4096_8191_INDEX); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_ups_pkt_above_8191_index : reg = &RU_REG(XXV_EPN, XXV_EPN_UPS_PKT_ABOVE_8191_INDEX); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_ups_glid_burst_limit : reg = &RU_REG(XXV_EPN, XXV_EPN_UPS_GLID_BURST_LIMIT); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_ups_l1s_shp_config : reg = &RU_REG(XXV_EPN, XXV_EPN_UPS_L1S_SHP_CONFIG); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_ups_l1s_shp_que_en : reg = &RU_REG(XXV_EPN, XXV_EPN_UPS_L1S_SHP_QUE_EN); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_ups_l1s_shp_que_mask : reg = &RU_REG(XXV_EPN, XXV_EPN_UPS_L1S_SHP_QUE_MASK); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_ups_l2s_que_config : reg = &RU_REG(XXV_EPN, XXV_EPN_UPS_L2S_QUE_CONFIG); blk = &RU_BLK(XXV_EPN); break;
    case bdmf_address_xxv_epn_queue_llid_map : reg = &RU_REG(XXV_EPN, XXV_EPN_QUEUE_LLID_MAP); blk = &RU_BLK(XXV_EPN); break;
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
                bdmf_session_print(session, 	 "(%5u) 0x%08X\n", j, (uint32_t)((uint32_t*)(blk->addr[i] + reg->addr) + j));
        }
    else
        for (i = index1_start; i < index1_stop; i++)
            bdmf_session_print(session, "(%3u) 0x%08X\n", i, (uint32_t)((uint32_t*)(blk->addr[i] + reg->addr)));
    return 0;
}

bdmfmon_handle_t ag_drv_xxv_epn_cli_init(bdmfmon_handle_t driver_dir)
{
    bdmfmon_handle_t dir;

    if ((dir = bdmfmon_dir_find(driver_dir, "xxv_epn"))!=NULL)
        return dir;
    dir = bdmfmon_dir_add(driver_dir, "xxv_epn", "xxv_epn", NULL);

    {
        static bdmfmon_cmd_parm_t set_xxv_epn_spare[]={
            BDMFMON_MAKE_PARM("cfg_xxv_epn_spare_regs", "cfg_xxv_epn_spare_regs", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_block_int[]={
            BDMFMON_MAKE_PARM("int_bbh_req_ready_err", "int_bbh_req_ready_err", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_bad_bbh_tx_llid", "int_bad_bbh_tx_llid", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_bbh_tx_ram_full", "int_bbh_tx_ram_full", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_bad_bbh_tx_data_seq", "int_bad_bbh_tx_data_seq", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("dns_iwf_over_flow", "dns_iwf_over_flow", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intdportrdy", "intdportrdy", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intl2sfifooverrun", "intl2sfifooverrun", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_new_sync_pattern_hash", "int_new_sync_pattern_hash", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_upstream_paused", "int_upstream_paused", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_plid_gate_processed", "int_plid_gate_processed", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_mpcp_time_offset_alarm", "int_mpcp_time_offset_alarm", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_xif_dns_undefined_transfer", "int_xif_dns_undefined_transfer", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_xif_dns_abort_transfer", "int_xif_dns_abort_transfer", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_cgf_ram_sec_flag", "int_cgf_ram_sec_flag", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("drx_time_stamp_in_sync", "drx_time_stamp_in_sync", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("drx_time_stamp_out_of_sync", "drx_time_stamp_out_of_sync", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_block_int_mask[]={
            BDMFMON_MAKE_PARM("int_bbh_req_ready_err_mask", "int_bbh_req_ready_err_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_bad_bbh_tx_llid_mask", "int_bad_bbh_tx_llid_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_bbh_tx_ram_full_mask", "int_bbh_tx_ram_full_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_bad_bbh_tx_data_seq_mask", "int_bad_bbh_tx_data_seq_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("dns_iwf_over_flow_mask", "dns_iwf_over_flow_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intdportrdymask", "intdportrdymask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intl2sfifooverrunmask", "intl2sfifooverrunmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_new_sync_pattern_hash_int_mask", "int_new_sync_pattern_hash_int_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_upstream_paused_int_mask", "int_upstream_paused_int_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_plid_gate_processed_int_mask", "int_plid_gate_processed_int_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_mpcp_time_offset_alarm_int_mask", "int_mpcp_time_offset_alarm_int_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_xif_dns_undefined_transfer_int_mask", "int_xif_dns_undefined_transfer_int_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_xif_dns_abort_transfer_int_mask", "int_xif_dns_abort_transfer_int_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_cgf_ram_sec_flag_int_mask", "int_cgf_ram_sec_flag_int_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("drx_time_stamp_in_sync_mask", "drx_time_stamp_in_sync_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("drx_time_stamp_out_of_sync_mask", "drx_time_stamp_out_of_sync_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ram_ecc_int[]={
            BDMFMON_MAKE_PARM("epn_ram_ecc_int", "epn_ram_ecc_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ram_ecc_int_mask[]={
            BDMFMON_MAKE_PARM("epn_ram_ecc_int_mask", "epn_ram_ecc_int_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_config[]={
            BDMFMON_MAKE_PARM("cfgengntscale", "cfgengntscale", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfggntreduction", "cfggntreduction", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgengt7querpt", "cfgengt7querpt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgenaqmsup", "cfgenaqmsup", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("modipgpreamblebytes", "modipgpreamblebytes", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgutxen", "cfgutxen", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_dns_iwf_en", "cfg_dns_iwf_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_dns_iwf_promiscuous_en", "cfg_dns_iwf_promiscuous_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_en_tx_fcs_append", "cfg_en_tx_fcs_append", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_coex_class_gen", "cfg_coex_class_gen", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_coex_class_xen", "cfg_coex_class_xen", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_match_sync_pattern_en", "cfg_match_sync_pattern_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_upstream_min_packet_fragmentation_en", "cfg_upstream_min_packet_fragmentation_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_upstream_fragmentation_off", "cfg_upstream_fragmentation_off", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_dv_discovery_mode_en", "cfg_dv_discovery_mode_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_disable_local_mpcp_time_check", "cfg_disable_local_mpcp_time_check", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_discovery_25g_ups_en", "cfg_discovery_25g_ups_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_discovery_10g_ups_en", "cfg_discovery_10g_ups_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_en_1588_ts", "cfg_en_1588_ts", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_epn_point_to_point_enable", "cfg_epn_point_to_point_enable", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_config[]={
            BDMFMON_MAKE_PARM("cfg_dns_chrono_grant_fifo_en", "cfg_dns_chrono_grant_fifo_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_dns_drop_unmapped_llid", "cfg_dns_drop_unmapped_llid", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_dns_drop_scb", "cfg_dns_drop_scb", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_dns_disable", "cfg_dns_disable", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_mpcp_time_out[]={
            BDMFMON_MAKE_PARM("cfg_dns_mpcp_time_out", "cfg_dns_mpcp_time_out", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_plid_value[]={
            BDMFMON_MAKE_PARM("cfg_ups_plid_mpcp_update_en", "cfg_ups_plid_mpcp_update_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ups_plid_value", "cfg_ups_plid_value", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_mlid_value[]={
            BDMFMON_MAKE_PARM("cfg_ups_mlid_mpcp_update_en", "cfg_ups_mlid_mpcp_update_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ups_mlid_value", "cfg_ups_mlid_value", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_broadcast_llid_value[]={
            BDMFMON_MAKE_PARM("cfg_broadcast_llid_mpcp_update_en", "cfg_broadcast_llid_mpcp_update_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_broadcast_llid_value", "cfg_broadcast_llid_value", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_broadcast_mlid_value[]={
            BDMFMON_MAKE_PARM("cfg_broadcast_mlid_mpcp_update_en", "cfg_broadcast_mlid_mpcp_update_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_broadcast_mlid_value", "cfg_broadcast_mlid_value", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_broadcast_plid_value[]={
            BDMFMON_MAKE_PARM("cfg_broadcast_plid_mpcp_update_en", "cfg_broadcast_plid_mpcp_update_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_broadcast_plid_value", "cfg_broadcast_plid_value", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_report_time_out[]={
            BDMFMON_MAKE_PARM("cfg_ups_report_time_out", "cfg_ups_report_time_out", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_gnt_start_margin[]={
            BDMFMON_MAKE_PARM("cfg_gnt_gnt_start_margin_2", "cfg_gnt_gnt_start_margin_2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_gnt_gnt_start_margin", "cfg_gnt_gnt_start_margin", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_min_gnt_start_margin[]={
            BDMFMON_MAKE_PARM("cfg_gnt_min_gnt_start_margin", "cfg_gnt_min_gnt_start_margin", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_discovery_offset[]={
            BDMFMON_MAKE_PARM("cfg_discovery_grant_offset", "cfg_discovery_grant_offset", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_discovery_queue[]={
            BDMFMON_MAKE_PARM("cfg_discovery_queue", "cfg_discovery_queue", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_discovery_size[]={
            BDMFMON_MAKE_PARM("cfg_discovery_grant_size", "cfg_discovery_grant_size", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_discovery_rssi_value[]={
            BDMFMON_MAKE_PARM("cfg_discovery_rssi_value", "cfg_discovery_rssi_value", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_plid_gate_mpcp_rx_time[]={
            BDMFMON_MAKE_PARM("drx_plid_gate_mpcp_rx_time", "drx_plid_gate_mpcp_rx_time", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_plid_gate_mpcp_correction[]={
            BDMFMON_MAKE_PARM("drx_plid_gate_mpcp_correction", "drx_plid_gate_mpcp_correction", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_plid_gate_mpcp_time[]={
            BDMFMON_MAKE_PARM("drx_plid_gate_mpcp_time", "drx_plid_gate_mpcp_time", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dn_ts_offset_lo[]={
            BDMFMON_MAKE_PARM("cfg_down_ts_offset_lo", "cfg_down_ts_offset_lo", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dn_ts_offset_hi[]={
            BDMFMON_MAKE_PARM("cfg_down_ts_offset_hi", "cfg_down_ts_offset_hi", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_rpt_da_lo[]={
            BDMFMON_MAKE_PARM("cfg_epn_rpt_da_lo", "cfg_epn_rpt_da_lo", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_rpt_da_hi[]={
            BDMFMON_MAKE_PARM("cfg_epn_rpt_da_hi", "cfg_epn_rpt_da_hi", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_rpt_sa_lo[]={
            BDMFMON_MAKE_PARM("cfg_epn_rpt_sa_lo", "cfg_epn_rpt_sa_lo", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_rpt_sa_hi[]={
            BDMFMON_MAKE_PARM("cfg_epn_rpt_sa_hi", "cfg_epn_rpt_sa_hi", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_cnt_discovery_gates_processed[]={
            BDMFMON_MAKE_PARM("cnt_epn_discovery_gates_processed", "cnt_epn_discovery_gates_processed", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_cnt_dns_unmapped_bytes_lower[]={
            BDMFMON_MAKE_PARM("cnt_epn_dns_unmapped_bytes_lo", "cnt_epn_dns_unmapped_bytes_lo", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_cnt_dns_unmapped_bytes_shadow[]={
            BDMFMON_MAKE_PARM("cnt_epn_dns_unmapped_bytes_shadow", "cnt_epn_dns_unmapped_bytes_shadow", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_cnt_dns_unmapped_packets[]={
            BDMFMON_MAKE_PARM("cnt_epn_dns_unmapped_packets", "cnt_epn_dns_unmapped_packets", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_cnt_dns_unmapped_fcs_errors[]={
            BDMFMON_MAKE_PARM("cnt_epn_dns_unmapped_fcs_errors", "cnt_epn_dns_unmapped_fcs_errors", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_cnt_dns_unmapped_gates[]={
            BDMFMON_MAKE_PARM("cnt_epn_dns_unmapped_gates", "cnt_epn_dns_unmapped_gates", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_cnt_dns_unmapped_oversize[]={
            BDMFMON_MAKE_PARM("cnt_epn_dns_unmapped_oversize", "cnt_epn_dns_unmapped_oversize", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_cnt_dns_unmapped_runts[]={
            BDMFMON_MAKE_PARM("cnt_epn_dns_unmapped_runts", "cnt_epn_dns_unmapped_runts", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_cnt_dns_unmapped_oam[]={
            BDMFMON_MAKE_PARM("cnt_epn_dns_unmapped_oam", "cnt_epn_dns_unmapped_oam", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_cnt_dns_unmapped_64[]={
            BDMFMON_MAKE_PARM("cnt_epn_dns_unmapped_64", "cnt_epn_dns_unmapped_64", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_cnt_dns_unmapped_65_127[]={
            BDMFMON_MAKE_PARM("cnt_epn_dns_unmapped_65_127", "cnt_epn_dns_unmapped_65_127", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_cnt_dns_unmapped_128_255[]={
            BDMFMON_MAKE_PARM("cnt_epn_dns_unmapped_128_255", "cnt_epn_dns_unmapped_128_255", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_cnt_dns_unmapped_256_511[]={
            BDMFMON_MAKE_PARM("cnt_epn_dns_unmapped_256_511", "cnt_epn_dns_unmapped_256_511", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_cnt_dns_unmapped_512_1023[]={
            BDMFMON_MAKE_PARM("cnt_epn_dns_unmapped_512_1023", "cnt_epn_dns_unmapped_512_1023", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_cnt_dns_unmapped_1024_2047[]={
            BDMFMON_MAKE_PARM("cnt_epn_dns_unmapped_1024_2047", "cnt_epn_dns_unmapped_1024_2047", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_cnt_dns_unmapped_2048_4095[]={
            BDMFMON_MAKE_PARM("cnt_epn_dns_unmapped_2048_4095", "cnt_epn_dns_unmapped_2048_4095", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_cnt_dns_unmapped_4096_8191[]={
            BDMFMON_MAKE_PARM("cnt_epn_dns_unmapped_4096_8191", "cnt_epn_dns_unmapped_4096_8191", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_cnt_dns_unmapped_above_8191[]={
            BDMFMON_MAKE_PARM("cnt_epn_dns_unmapped_above_8191", "cnt_epn_dns_unmapped_above_8191", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_cnt_ups_bursts[]={
            BDMFMON_MAKE_PARM("cnt_epn_ups_bursts", "cnt_epn_ups_bursts", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_cnt_ups_reports[]={
            BDMFMON_MAKE_PARM("cnt_epn_ups_reports", "cnt_epn_ups_reports", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_cnt_ups_oam[]={
            BDMFMON_MAKE_PARM("cnt_epn_ups_oam", "cnt_epn_ups_oam", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_xxvif_events_int[]={
            BDMFMON_MAKE_PARM("epn_xxvif_events", "epn_xxvif_events", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_xxvif_events_int_mask[]={
            BDMFMON_MAKE_PARM("epn_xxvif_events_int_mask", "epn_xxvif_events_int_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_xxvif_epn_events_int[]={
            BDMFMON_MAKE_PARM("xxvif_epn_events", "xxvif_epn_events", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_xxvif_epn_events_int_mask[]={
            BDMFMON_MAKE_PARM("xxvif_epn_events_int_mask", "xxvif_epn_events_int_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_drx_gnt_states_int[]={
            BDMFMON_MAKE_PARM("drx_gnt_states", "drx_gnt_states", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_drx_gnt_states_int_mask[]={
            BDMFMON_MAKE_PARM("drx_gnt_states_int_mask", "drx_gnt_states_int_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_drx_states_int[]={
            BDMFMON_MAKE_PARM("drx_states", "drx_states", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_drx_states_int_mask[]={
            BDMFMON_MAKE_PARM("drx_states_int_mask", "drx_states_int_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_utx_states_int[]={
            BDMFMON_MAKE_PARM("utx_states", "utx_states", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_utx_states_int_mask[]={
            BDMFMON_MAKE_PARM("utx_states_int_mask", "utx_states_int_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_cfg_mpcp_time_stamp_corrections[]={
            BDMFMON_MAKE_PARM("cfg_ts_corr_disable", "cfg_ts_corr_disable", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_inc_ts_corr_disable", "cfg_inc_ts_corr_disable", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_max_time_stamp_delta", "cfg_max_time_stamp_delta", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_cfg_mpcp_time_offset_alarm_threshold[]={
            BDMFMON_MAKE_PARM("cfg_time_stamp_offset_alarm_threshold", "cfg_time_stamp_offset_alarm_threshold", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_cfg_upstream_per_packet_overhead[]={
            BDMFMON_MAKE_PARM("cfg_upstream_per_packet_overhead", "cfg_upstream_per_packet_overhead", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_cfg_pause_frame_processing[]={
            BDMFMON_MAKE_PARM("cfg_tx_pause_force_on", "cfg_tx_pause_force_on", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_tx_pause_refresh_en", "cfg_tx_pause_refresh_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_rx_pass_pause_en", "cfg_rx_pass_pause_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_rx_pause_en", "cfg_rx_pause_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_tx_pause_en_ext", "cfg_tx_pause_en_ext", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_cfg_tx_pause_time[]={
            BDMFMON_MAKE_PARM("cfg_tx_pause_time", "cfg_tx_pause_time", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_cfg_tx_pause_refresh_time[]={
            BDMFMON_MAKE_PARM("cfg_tx_pause_refresh_time", "cfg_tx_pause_refresh_time", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_cfg_pfc_frame_processing[]={
            BDMFMON_MAKE_PARM("cfg_rx_pfc_force_xon", "cfg_rx_pfc_force_xon", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_tx_pfc_refresh_en", "cfg_tx_pfc_refresh_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_rx_pass_pfc_en", "cfg_rx_pass_pfc_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_rx_pfc_en", "cfg_rx_pfc_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_tx_pfc_en", "cfg_tx_pfc_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_cfg_tx_pfc_xoff_time[]={
            BDMFMON_MAKE_PARM("cfg_tx_pfc_xoff_time", "cfg_tx_pfc_xoff_time", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_cfg_tx_pfc_refresh_time[]={
            BDMFMON_MAKE_PARM("cfg_tx_pfc_refresh_time", "cfg_tx_pfc_refresh_time", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_rx_mac_ctl_sa_lo[]={
            BDMFMON_MAKE_PARM("cfg_rx_mac_ctl_sa_lo", "cfg_rx_mac_ctl_sa_lo", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_rx_mac_ctl_sa_hi[]={
            BDMFMON_MAKE_PARM("cfg_rx_mac_ctl_sa_hi", "cfg_rx_mac_ctl_sa_hi", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_pfc_xoff_int[]={
            BDMFMON_MAKE_PARM("epn_pfc_xoff_int", "epn_pfc_xoff_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_pfc_xoff__mask[]={
            BDMFMON_MAKE_PARM("epn_pfc_xoff_int_mask", "epn_pfc_xoff_int_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_frag_min_pkt_len[]={
            BDMFMON_MAKE_PARM("cfg_frag_min_pkt_len", "cfg_frag_min_pkt_len", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_glid_que_en_0[]={
            BDMFMON_MAKE_PARM("cfg_glid_que_en_0", "cfg_glid_que_en_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_glid_que_en_1[]={
            BDMFMON_MAKE_PARM("cfg_glid_que_en_1", "cfg_glid_que_en_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_glid_link_id_0[]={
            BDMFMON_MAKE_PARM("cfg_glid_link_id_0", "cfg_glid_link_id_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_glid_link_id_1[]={
            BDMFMON_MAKE_PARM("cfg_glid_link_id_1", "cfg_glid_link_id_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_utx_states_hi_int[]={
            BDMFMON_MAKE_PARM("utx_states_hi", "utx_states_hi", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_utx_states_int_hi_mask[]={
            BDMFMON_MAKE_PARM("utx_states_hi_int_mask", "utx_states_hi_int_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_calculated_sync_pattern_hash[]={
            BDMFMON_MAKE_PARM("drx_calc_sync_pattern_hash", "drx_calc_sync_pattern_hash", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_sync_pattern_hash[]={
            BDMFMON_MAKE_PARM("cfg_sync_pattern_hash", "cfg_sync_pattern_hash", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_drx_channel_map[]={
            BDMFMON_MAKE_PARM("cfg_channel_map", "cfg_channel_map", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_debug_l2s_ptr_sel[]={
            BDMFMON_MAKE_PARM("cfgl2sdebugptrsel", "cfgl2sdebugptrsel", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("l2sdebugptrstate", "l2sdebugptrstate", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_reset_l1_accumulator[]={
            BDMFMON_MAKE_PARM("cfgl1sclracum", "cfgl1sclracum", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_l1_accumulator_sel[]={
            BDMFMON_MAKE_PARM("cfgl1suvasizesel", "cfgl1suvasizesel", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgl1ssvasizesel", "cfgl1ssvasizesel", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_l2s_flush_config[]={
            BDMFMON_MAKE_PARM("cfgflushl2sen", "cfgflushl2sen", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("flushl2sdone", "flushl2sdone", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgflushl2ssel", "cfgflushl2ssel", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_reset_l2_rpt_fifo[]={
            BDMFMON_MAKE_PARM("cfgl2sclrque", "cfgl2sclrque", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_data_port_command[]={
            BDMFMON_MAKE_PARM("dportbusy", "dportbusy", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("dportselect", "dportselect", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("dportcontrol", "dportcontrol", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_data_port_address[]={
            BDMFMON_MAKE_PARM("dportaddr", "dportaddr", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_data_port_data_0[]={
            BDMFMON_MAKE_PARM("dportdata0", "dportdata0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_pass_gates[]={
            BDMFMON_MAKE_PARM("cfgpassmpcp", "cfgpassmpcp", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_frag_resisual_sync[]={
            BDMFMON_MAKE_PARM("cfgenfragresidualsync", "cfgenfragresidualsync", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgfragresidualsynctime", "cfgfragresidualsynctime", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_snf_max_size[]={
            BDMFMON_MAKE_PARM("cfgsnfmaxsize", "cfgsnfmaxsize", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_config_llid[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_dns_grant_en_0", "cfg_dns_grant_en_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_dns_fcs_check_disable_0", "cfg_dns_fcs_check_disable_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_llid_value[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_dns_llid_value_0", "cfg_dns_llid_value_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_config_llid[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ups_aes_mode_0", "cfg_ups_aes_mode_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ups_aes_en_0", "cfg_ups_aes_en_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ups_icf_en_0", "cfg_ups_icf_en_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_interrupt[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("ups_snf_queue_not_empty_0", "ups_snf_queue_not_empty_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("ups_snf_queue_empty_0", "ups_snf_queue_empty_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("chrono_gnt_out_of_order_0", "chrono_gnt_out_of_order_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("chrono_gnt_too_far_abort_0", "chrono_gnt_too_far_abort_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("chrono_gnt_time_out_0", "chrono_gnt_time_out_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("chrono_gnt_full_abort_0", "chrono_gnt_full_abort_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("gnt_missed_slot_0", "gnt_missed_slot_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_interrupt_mask[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("ups_snf_queue_not_empty_mask_0", "ups_snf_queue_not_empty_mask_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("ups_snf_queue_empty_mask_0", "ups_snf_queue_empty_mask_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("chrono_gnt_out_of_order_int_mask_0", "chrono_gnt_out_of_order_int_mask_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("chrono_gnt_too_far_abort_int_mask_0", "chrono_gnt_too_far_abort_int_mask_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("chrono_gnt_time_out_int_mask_0", "chrono_gnt_time_out_int_mask_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("chrono_gnt_full_abort_int_mask_0", "chrono_gnt_full_abort_int_mask_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("gnt_missed_slot_int_mask_0", "gnt_missed_slot_int_mask_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_frame_rx_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cnt_epn_dns_frame_rx_index_0", "cnt_epn_dns_frame_rx_index_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_fcs_error_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cnt_epn_dns_fcs_errors_index_0", "cnt_epn_dns_fcs_errors_index_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_gates_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cnt_epn_dns_gates_index_0", "cnt_epn_dns_gates_index_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_oversize_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cnt_epn_dns_oversize_index_0", "cnt_epn_dns_oversize_index_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_oam_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cnt_epn_dns_oam_index_0", "cnt_epn_dns_oam_index_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_runts_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cnt_epn_dns_runts_index_0", "cnt_epn_dns_runts_index_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_pkt_64_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cnt_epn_dns_pkt_64_index_0", "cnt_epn_dns_pkt_64_index_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_pkt_65_127_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cnt_epn_dns_pkt_65_127_index_0", "cnt_epn_dns_pkt_65_127_index_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_pkt_256_511_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cnt_epn_dns_pkt_256_511_index_0", "cnt_epn_dns_pkt_256_511_index_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_pkt_512_1023_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cnt_epn_dns_pkt_512_1023_index_0", "cnt_epn_dns_pkt_512_1023_index_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_pkt_1024_2047_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cnt_epn_dns_pkt_1024_2047_index_0", "cnt_epn_dns_pkt_1024_2047_index_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_pkt_2048_4095_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cnt_epn_dns_pkt_2048_4095_index_0", "cnt_epn_dns_pkt_2048_4095_index_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_pkt_4096_8191_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cnt_epn_dns_pkt_4096_8191_index_0", "cnt_epn_dns_pkt_4096_8191_index_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_pkt_above_8191_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cnt_epn_dns_pkt_above_8191_index_0", "cnt_epn_dns_pkt_above_8191_index_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_broadcast_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cnt_epn_ups_broadcast_index_0", "cnt_epn_ups_broadcast_index_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_multicast_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cnt_epn_ups_multicast_index_0", "cnt_epn_ups_multicast_index_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_envelope_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cnt_epn_ups_envelopes_index_0", "cnt_epn_ups_envelopes_index_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_packets_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cnt_epn_ups_packets_index_0", "cnt_epn_ups_packets_index_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_pkt_64_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cnt_epn_ups_pkt_64_index_0", "cnt_epn_ups_pkt_64_index_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_pkt_65_127_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cnt_epn_ups_pkt_65_127_index_0", "cnt_epn_ups_pkt_65_127_index_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_pkt_128_255_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cnt_epn_ups_pkt_128_255_index_0", "cnt_epn_ups_pkt_128_255_index_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_pkt_256_511_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cnt_epn_ups_pkt_256_511_index_0", "cnt_epn_ups_pkt_256_511_index_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_pkt_512_1023_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cnt_epn_ups_pkt_512_1023_index_0", "cnt_epn_ups_pkt_512_1023_index_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_pkt_1024_2047_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cnt_epn_ups_pkt_1024_2047_index_0", "cnt_epn_ups_pkt_1024_2047_index_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_pkt_2048_4095_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cnt_epn_ups_pkt_2048_4095_index_0", "cnt_epn_ups_pkt_2048_4095_index_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_pkt_4096_8191_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cnt_epn_ups_pkt_4096_8191_index_0", "cnt_epn_ups_pkt_4096_8191_index_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_pkt_above_8191_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cnt_epn_ups_pkt_above_8191_index_0", "cnt_epn_ups_pkt_above_8191_index_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_glid_burst_limit[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_glid_burst_limit_0", "cfg_glid_burst_limit_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_l1s_shp_config[]={
            BDMFMON_MAKE_PARM("shaper_idx", "shaper_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgshprate0", "cfgshprate0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgshpbstsize0", "cfgshpbstsize0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_l1s_shp_que_en[]={
            BDMFMON_MAKE_PARM("shaper_idx", "shaper_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgshpen0", "cfgshpen0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_l1s_shp_que_mask[]={
            BDMFMON_MAKE_PARM("shaper_idx", "shaper_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgshpmask0", "cfgshpmask0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_l2s_que_config[]={
            BDMFMON_MAKE_PARM("queue_idx", "queue_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgl2squeend0", "cfgl2squeend0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgl2squestart0", "cfgl2squestart0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_queue_llid_map[]={
            BDMFMON_MAKE_PARM("queue_idx", "queue_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgquellidmap0", "cfgquellidmap0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="xxv_epn_spare", .val=BDMF_xxv_epn_spare, .parms=set_xxv_epn_spare },
            { .name="xxv_epn_block_int", .val=BDMF_xxv_epn_block_int, .parms=set_xxv_epn_block_int },
            { .name="xxv_epn_block_int_mask", .val=BDMF_xxv_epn_block_int_mask, .parms=set_xxv_epn_block_int_mask },
            { .name="xxv_epn_ram_ecc_int", .val=BDMF_xxv_epn_ram_ecc_int, .parms=set_xxv_epn_ram_ecc_int },
            { .name="xxv_epn_ram_ecc_int_mask", .val=BDMF_xxv_epn_ram_ecc_int_mask, .parms=set_xxv_epn_ram_ecc_int_mask },
            { .name="xxv_epn_config", .val=BDMF_xxv_epn_config, .parms=set_xxv_epn_config },
            { .name="xxv_epn_dns_config", .val=BDMF_xxv_epn_dns_config, .parms=set_xxv_epn_dns_config },
            { .name="xxv_epn_dns_mpcp_time_out", .val=BDMF_xxv_epn_dns_mpcp_time_out, .parms=set_xxv_epn_dns_mpcp_time_out },
            { .name="xxv_epn_ups_plid_value", .val=BDMF_xxv_epn_ups_plid_value, .parms=set_xxv_epn_ups_plid_value },
            { .name="xxv_epn_ups_mlid_value", .val=BDMF_xxv_epn_ups_mlid_value, .parms=set_xxv_epn_ups_mlid_value },
            { .name="xxv_epn_broadcast_llid_value", .val=BDMF_xxv_epn_broadcast_llid_value, .parms=set_xxv_epn_broadcast_llid_value },
            { .name="xxv_epn_broadcast_mlid_value", .val=BDMF_xxv_epn_broadcast_mlid_value, .parms=set_xxv_epn_broadcast_mlid_value },
            { .name="xxv_epn_broadcast_plid_value", .val=BDMF_xxv_epn_broadcast_plid_value, .parms=set_xxv_epn_broadcast_plid_value },
            { .name="xxv_epn_ups_report_time_out", .val=BDMF_xxv_epn_ups_report_time_out, .parms=set_xxv_epn_ups_report_time_out },
            { .name="xxv_epn_gnt_start_margin", .val=BDMF_xxv_epn_gnt_start_margin, .parms=set_xxv_epn_gnt_start_margin },
            { .name="xxv_epn_min_gnt_start_margin", .val=BDMF_xxv_epn_min_gnt_start_margin, .parms=set_xxv_epn_min_gnt_start_margin },
            { .name="xxv_epn_discovery_offset", .val=BDMF_xxv_epn_discovery_offset, .parms=set_xxv_epn_discovery_offset },
            { .name="xxv_epn_discovery_queue", .val=BDMF_xxv_epn_discovery_queue, .parms=set_xxv_epn_discovery_queue },
            { .name="xxv_epn_discovery_size", .val=BDMF_xxv_epn_discovery_size, .parms=set_xxv_epn_discovery_size },
            { .name="xxv_epn_discovery_rssi_value", .val=BDMF_xxv_epn_discovery_rssi_value, .parms=set_xxv_epn_discovery_rssi_value },
            { .name="xxv_epn_plid_gate_mpcp_rx_time", .val=BDMF_xxv_epn_plid_gate_mpcp_rx_time, .parms=set_xxv_epn_plid_gate_mpcp_rx_time },
            { .name="xxv_epn_plid_gate_mpcp_correction", .val=BDMF_xxv_epn_plid_gate_mpcp_correction, .parms=set_xxv_epn_plid_gate_mpcp_correction },
            { .name="xxv_epn_plid_gate_mpcp_time", .val=BDMF_xxv_epn_plid_gate_mpcp_time, .parms=set_xxv_epn_plid_gate_mpcp_time },
            { .name="xxv_epn_dn_ts_offset_lo", .val=BDMF_xxv_epn_dn_ts_offset_lo, .parms=set_xxv_epn_dn_ts_offset_lo },
            { .name="xxv_epn_dn_ts_offset_hi", .val=BDMF_xxv_epn_dn_ts_offset_hi, .parms=set_xxv_epn_dn_ts_offset_hi },
            { .name="xxv_epn_rpt_da_lo", .val=BDMF_xxv_epn_rpt_da_lo, .parms=set_xxv_epn_rpt_da_lo },
            { .name="xxv_epn_rpt_da_hi", .val=BDMF_xxv_epn_rpt_da_hi, .parms=set_xxv_epn_rpt_da_hi },
            { .name="xxv_epn_rpt_sa_lo", .val=BDMF_xxv_epn_rpt_sa_lo, .parms=set_xxv_epn_rpt_sa_lo },
            { .name="xxv_epn_rpt_sa_hi", .val=BDMF_xxv_epn_rpt_sa_hi, .parms=set_xxv_epn_rpt_sa_hi },
            { .name="xxv_epn_cnt_discovery_gates_processed", .val=BDMF_xxv_epn_cnt_discovery_gates_processed, .parms=set_xxv_epn_cnt_discovery_gates_processed },
            { .name="xxv_epn_cnt_dns_unmapped_bytes_lower", .val=BDMF_xxv_epn_cnt_dns_unmapped_bytes_lower, .parms=set_xxv_epn_cnt_dns_unmapped_bytes_lower },
            { .name="xxv_epn_cnt_dns_unmapped_bytes_shadow", .val=BDMF_xxv_epn_cnt_dns_unmapped_bytes_shadow, .parms=set_xxv_epn_cnt_dns_unmapped_bytes_shadow },
            { .name="xxv_epn_cnt_dns_unmapped_packets", .val=BDMF_xxv_epn_cnt_dns_unmapped_packets, .parms=set_xxv_epn_cnt_dns_unmapped_packets },
            { .name="xxv_epn_cnt_dns_unmapped_fcs_errors", .val=BDMF_xxv_epn_cnt_dns_unmapped_fcs_errors, .parms=set_xxv_epn_cnt_dns_unmapped_fcs_errors },
            { .name="xxv_epn_cnt_dns_unmapped_gates", .val=BDMF_xxv_epn_cnt_dns_unmapped_gates, .parms=set_xxv_epn_cnt_dns_unmapped_gates },
            { .name="xxv_epn_cnt_dns_unmapped_oversize", .val=BDMF_xxv_epn_cnt_dns_unmapped_oversize, .parms=set_xxv_epn_cnt_dns_unmapped_oversize },
            { .name="xxv_epn_cnt_dns_unmapped_runts", .val=BDMF_xxv_epn_cnt_dns_unmapped_runts, .parms=set_xxv_epn_cnt_dns_unmapped_runts },
            { .name="xxv_epn_cnt_dns_unmapped_oam", .val=BDMF_xxv_epn_cnt_dns_unmapped_oam, .parms=set_xxv_epn_cnt_dns_unmapped_oam },
            { .name="xxv_epn_cnt_dns_unmapped_64", .val=BDMF_xxv_epn_cnt_dns_unmapped_64, .parms=set_xxv_epn_cnt_dns_unmapped_64 },
            { .name="xxv_epn_cnt_dns_unmapped_65_127", .val=BDMF_xxv_epn_cnt_dns_unmapped_65_127, .parms=set_xxv_epn_cnt_dns_unmapped_65_127 },
            { .name="xxv_epn_cnt_dns_unmapped_128_255", .val=BDMF_xxv_epn_cnt_dns_unmapped_128_255, .parms=set_xxv_epn_cnt_dns_unmapped_128_255 },
            { .name="xxv_epn_cnt_dns_unmapped_256_511", .val=BDMF_xxv_epn_cnt_dns_unmapped_256_511, .parms=set_xxv_epn_cnt_dns_unmapped_256_511 },
            { .name="xxv_epn_cnt_dns_unmapped_512_1023", .val=BDMF_xxv_epn_cnt_dns_unmapped_512_1023, .parms=set_xxv_epn_cnt_dns_unmapped_512_1023 },
            { .name="xxv_epn_cnt_dns_unmapped_1024_2047", .val=BDMF_xxv_epn_cnt_dns_unmapped_1024_2047, .parms=set_xxv_epn_cnt_dns_unmapped_1024_2047 },
            { .name="xxv_epn_cnt_dns_unmapped_2048_4095", .val=BDMF_xxv_epn_cnt_dns_unmapped_2048_4095, .parms=set_xxv_epn_cnt_dns_unmapped_2048_4095 },
            { .name="xxv_epn_cnt_dns_unmapped_4096_8191", .val=BDMF_xxv_epn_cnt_dns_unmapped_4096_8191, .parms=set_xxv_epn_cnt_dns_unmapped_4096_8191 },
            { .name="xxv_epn_cnt_dns_unmapped_above_8191", .val=BDMF_xxv_epn_cnt_dns_unmapped_above_8191, .parms=set_xxv_epn_cnt_dns_unmapped_above_8191 },
            { .name="xxv_epn_cnt_ups_bursts", .val=BDMF_xxv_epn_cnt_ups_bursts, .parms=set_xxv_epn_cnt_ups_bursts },
            { .name="xxv_epn_cnt_ups_reports", .val=BDMF_xxv_epn_cnt_ups_reports, .parms=set_xxv_epn_cnt_ups_reports },
            { .name="xxv_epn_cnt_ups_oam", .val=BDMF_xxv_epn_cnt_ups_oam, .parms=set_xxv_epn_cnt_ups_oam },
            { .name="xxv_epn_xxvif_events_int", .val=BDMF_xxv_epn_xxvif_events_int, .parms=set_xxv_epn_xxvif_events_int },
            { .name="xxv_epn_xxvif_events_int_mask", .val=BDMF_xxv_epn_xxvif_events_int_mask, .parms=set_xxv_epn_xxvif_events_int_mask },
            { .name="xxv_xxvif_epn_events_int", .val=BDMF_xxv_xxvif_epn_events_int, .parms=set_xxv_xxvif_epn_events_int },
            { .name="xxv_xxvif_epn_events_int_mask", .val=BDMF_xxv_xxvif_epn_events_int_mask, .parms=set_xxv_xxvif_epn_events_int_mask },
            { .name="xxv_drx_gnt_states_int", .val=BDMF_xxv_drx_gnt_states_int, .parms=set_xxv_drx_gnt_states_int },
            { .name="xxv_drx_gnt_states_int_mask", .val=BDMF_xxv_drx_gnt_states_int_mask, .parms=set_xxv_drx_gnt_states_int_mask },
            { .name="xxv_drx_states_int", .val=BDMF_xxv_drx_states_int, .parms=set_xxv_drx_states_int },
            { .name="xxv_drx_states_int_mask", .val=BDMF_xxv_drx_states_int_mask, .parms=set_xxv_drx_states_int_mask },
            { .name="xxv_utx_states_int", .val=BDMF_xxv_utx_states_int, .parms=set_xxv_utx_states_int },
            { .name="xxv_utx_states_int_mask", .val=BDMF_xxv_utx_states_int_mask, .parms=set_xxv_utx_states_int_mask },
            { .name="xxv_epn_cfg_mpcp_time_stamp_corrections", .val=BDMF_xxv_epn_cfg_mpcp_time_stamp_corrections, .parms=set_xxv_epn_cfg_mpcp_time_stamp_corrections },
            { .name="xxv_epn_cfg_mpcp_time_offset_alarm_threshold", .val=BDMF_xxv_epn_cfg_mpcp_time_offset_alarm_threshold, .parms=set_xxv_epn_cfg_mpcp_time_offset_alarm_threshold },
            { .name="xxv_epn_cfg_upstream_per_packet_overhead", .val=BDMF_xxv_epn_cfg_upstream_per_packet_overhead, .parms=set_xxv_epn_cfg_upstream_per_packet_overhead },
            { .name="xxv_epn_cfg_pause_frame_processing", .val=BDMF_xxv_epn_cfg_pause_frame_processing, .parms=set_xxv_epn_cfg_pause_frame_processing },
            { .name="xxv_epn_cfg_tx_pause_time", .val=BDMF_xxv_epn_cfg_tx_pause_time, .parms=set_xxv_epn_cfg_tx_pause_time },
            { .name="xxv_epn_cfg_tx_pause_refresh_time", .val=BDMF_xxv_epn_cfg_tx_pause_refresh_time, .parms=set_xxv_epn_cfg_tx_pause_refresh_time },
            { .name="xxv_epn_cfg_pfc_frame_processing", .val=BDMF_xxv_epn_cfg_pfc_frame_processing, .parms=set_xxv_epn_cfg_pfc_frame_processing },
            { .name="xxv_epn_cfg_tx_pfc_xoff_time", .val=BDMF_xxv_epn_cfg_tx_pfc_xoff_time, .parms=set_xxv_epn_cfg_tx_pfc_xoff_time },
            { .name="xxv_epn_cfg_tx_pfc_refresh_time", .val=BDMF_xxv_epn_cfg_tx_pfc_refresh_time, .parms=set_xxv_epn_cfg_tx_pfc_refresh_time },
            { .name="xxv_epn_rx_mac_ctl_sa_lo", .val=BDMF_xxv_epn_rx_mac_ctl_sa_lo, .parms=set_xxv_epn_rx_mac_ctl_sa_lo },
            { .name="xxv_epn_rx_mac_ctl_sa_hi", .val=BDMF_xxv_epn_rx_mac_ctl_sa_hi, .parms=set_xxv_epn_rx_mac_ctl_sa_hi },
            { .name="xxv_epn_pfc_xoff_int", .val=BDMF_xxv_epn_pfc_xoff_int, .parms=set_xxv_epn_pfc_xoff_int },
            { .name="xxv_epn_pfc_xoff__mask", .val=BDMF_xxv_epn_pfc_xoff__mask, .parms=set_xxv_epn_pfc_xoff__mask },
            { .name="xxv_epn_frag_min_pkt_len", .val=BDMF_xxv_epn_frag_min_pkt_len, .parms=set_xxv_epn_frag_min_pkt_len },
            { .name="xxv_epn_glid_que_en_0", .val=BDMF_xxv_epn_glid_que_en_0, .parms=set_xxv_epn_glid_que_en_0 },
            { .name="xxv_epn_glid_que_en_1", .val=BDMF_xxv_epn_glid_que_en_1, .parms=set_xxv_epn_glid_que_en_1 },
            { .name="xxv_epn_glid_link_id_0", .val=BDMF_xxv_epn_glid_link_id_0, .parms=set_xxv_epn_glid_link_id_0 },
            { .name="xxv_epn_glid_link_id_1", .val=BDMF_xxv_epn_glid_link_id_1, .parms=set_xxv_epn_glid_link_id_1 },
            { .name="xxv_utx_states_hi_int", .val=BDMF_xxv_utx_states_hi_int, .parms=set_xxv_utx_states_hi_int },
            { .name="xxv_utx_states_int_hi_mask", .val=BDMF_xxv_utx_states_int_hi_mask, .parms=set_xxv_utx_states_int_hi_mask },
            { .name="xxv_epn_calculated_sync_pattern_hash", .val=BDMF_xxv_epn_calculated_sync_pattern_hash, .parms=set_xxv_epn_calculated_sync_pattern_hash },
            { .name="xxv_epn_sync_pattern_hash", .val=BDMF_xxv_epn_sync_pattern_hash, .parms=set_xxv_epn_sync_pattern_hash },
            { .name="xxv_epn_drx_channel_map", .val=BDMF_xxv_epn_drx_channel_map, .parms=set_xxv_epn_drx_channel_map },
            { .name="xxv_epn_debug_l2s_ptr_sel", .val=BDMF_xxv_epn_debug_l2s_ptr_sel, .parms=set_xxv_epn_debug_l2s_ptr_sel },
            { .name="xxv_epn_reset_l1_accumulator", .val=BDMF_xxv_epn_reset_l1_accumulator, .parms=set_xxv_epn_reset_l1_accumulator },
            { .name="xxv_epn_l1_accumulator_sel", .val=BDMF_xxv_epn_l1_accumulator_sel, .parms=set_xxv_epn_l1_accumulator_sel },
            { .name="xxv_epn_l2s_flush_config", .val=BDMF_xxv_epn_l2s_flush_config, .parms=set_xxv_epn_l2s_flush_config },
            { .name="xxv_epn_reset_l2_rpt_fifo", .val=BDMF_xxv_epn_reset_l2_rpt_fifo, .parms=set_xxv_epn_reset_l2_rpt_fifo },
            { .name="xxv_epn_data_port_command", .val=BDMF_xxv_epn_data_port_command, .parms=set_xxv_epn_data_port_command },
            { .name="xxv_epn_data_port_address", .val=BDMF_xxv_epn_data_port_address, .parms=set_xxv_epn_data_port_address },
            { .name="xxv_epn_data_port_data_0", .val=BDMF_xxv_epn_data_port_data_0, .parms=set_xxv_epn_data_port_data_0 },
            { .name="xxv_epn_pass_gates", .val=BDMF_xxv_epn_pass_gates, .parms=set_xxv_epn_pass_gates },
            { .name="xxv_epn_frag_resisual_sync", .val=BDMF_xxv_epn_frag_resisual_sync, .parms=set_xxv_epn_frag_resisual_sync },
            { .name="xxv_epn_snf_max_size", .val=BDMF_xxv_epn_snf_max_size, .parms=set_xxv_epn_snf_max_size },
            { .name="xxv_epn_dns_config_llid", .val=BDMF_xxv_epn_dns_config_llid, .parms=set_xxv_epn_dns_config_llid },
            { .name="xxv_epn_dns_llid_value", .val=BDMF_xxv_epn_dns_llid_value, .parms=set_xxv_epn_dns_llid_value },
            { .name="xxv_epn_ups_config_llid", .val=BDMF_xxv_epn_ups_config_llid, .parms=set_xxv_epn_ups_config_llid },
            { .name="xxv_epn_ups_interrupt", .val=BDMF_xxv_epn_ups_interrupt, .parms=set_xxv_epn_ups_interrupt },
            { .name="xxv_epn_ups_interrupt_mask", .val=BDMF_xxv_epn_ups_interrupt_mask, .parms=set_xxv_epn_ups_interrupt_mask },
            { .name="xxv_epn_dns_frame_rx_index", .val=BDMF_xxv_epn_dns_frame_rx_index, .parms=set_xxv_epn_dns_frame_rx_index },
            { .name="xxv_epn_dns_fcs_error_index", .val=BDMF_xxv_epn_dns_fcs_error_index, .parms=set_xxv_epn_dns_fcs_error_index },
            { .name="xxv_epn_dns_gates_index", .val=BDMF_xxv_epn_dns_gates_index, .parms=set_xxv_epn_dns_gates_index },
            { .name="xxv_epn_dns_oversize_index", .val=BDMF_xxv_epn_dns_oversize_index, .parms=set_xxv_epn_dns_oversize_index },
            { .name="xxv_epn_dns_oam_index", .val=BDMF_xxv_epn_dns_oam_index, .parms=set_xxv_epn_dns_oam_index },
            { .name="xxv_epn_dns_runts_index", .val=BDMF_xxv_epn_dns_runts_index, .parms=set_xxv_epn_dns_runts_index },
            { .name="xxv_epn_dns_pkt_64_index", .val=BDMF_xxv_epn_dns_pkt_64_index, .parms=set_xxv_epn_dns_pkt_64_index },
            { .name="xxv_epn_dns_pkt_65_127_index", .val=BDMF_xxv_epn_dns_pkt_65_127_index, .parms=set_xxv_epn_dns_pkt_65_127_index },
            { .name="xxv_epn_dns_pkt_256_511_index", .val=BDMF_xxv_epn_dns_pkt_256_511_index, .parms=set_xxv_epn_dns_pkt_256_511_index },
            { .name="xxv_epn_dns_pkt_512_1023_index", .val=BDMF_xxv_epn_dns_pkt_512_1023_index, .parms=set_xxv_epn_dns_pkt_512_1023_index },
            { .name="xxv_epn_dns_pkt_1024_2047_index", .val=BDMF_xxv_epn_dns_pkt_1024_2047_index, .parms=set_xxv_epn_dns_pkt_1024_2047_index },
            { .name="xxv_epn_dns_pkt_2048_4095_index", .val=BDMF_xxv_epn_dns_pkt_2048_4095_index, .parms=set_xxv_epn_dns_pkt_2048_4095_index },
            { .name="xxv_epn_dns_pkt_4096_8191_index", .val=BDMF_xxv_epn_dns_pkt_4096_8191_index, .parms=set_xxv_epn_dns_pkt_4096_8191_index },
            { .name="xxv_epn_dns_pkt_above_8191_index", .val=BDMF_xxv_epn_dns_pkt_above_8191_index, .parms=set_xxv_epn_dns_pkt_above_8191_index },
            { .name="xxv_epn_ups_broadcast_index", .val=BDMF_xxv_epn_ups_broadcast_index, .parms=set_xxv_epn_ups_broadcast_index },
            { .name="xxv_epn_ups_multicast_index", .val=BDMF_xxv_epn_ups_multicast_index, .parms=set_xxv_epn_ups_multicast_index },
            { .name="xxv_epn_ups_envelope_index", .val=BDMF_xxv_epn_ups_envelope_index, .parms=set_xxv_epn_ups_envelope_index },
            { .name="xxv_epn_ups_packets_index", .val=BDMF_xxv_epn_ups_packets_index, .parms=set_xxv_epn_ups_packets_index },
            { .name="xxv_epn_ups_pkt_64_index", .val=BDMF_xxv_epn_ups_pkt_64_index, .parms=set_xxv_epn_ups_pkt_64_index },
            { .name="xxv_epn_ups_pkt_65_127_index", .val=BDMF_xxv_epn_ups_pkt_65_127_index, .parms=set_xxv_epn_ups_pkt_65_127_index },
            { .name="xxv_epn_ups_pkt_128_255_index", .val=BDMF_xxv_epn_ups_pkt_128_255_index, .parms=set_xxv_epn_ups_pkt_128_255_index },
            { .name="xxv_epn_ups_pkt_256_511_index", .val=BDMF_xxv_epn_ups_pkt_256_511_index, .parms=set_xxv_epn_ups_pkt_256_511_index },
            { .name="xxv_epn_ups_pkt_512_1023_index", .val=BDMF_xxv_epn_ups_pkt_512_1023_index, .parms=set_xxv_epn_ups_pkt_512_1023_index },
            { .name="xxv_epn_ups_pkt_1024_2047_index", .val=BDMF_xxv_epn_ups_pkt_1024_2047_index, .parms=set_xxv_epn_ups_pkt_1024_2047_index },
            { .name="xxv_epn_ups_pkt_2048_4095_index", .val=BDMF_xxv_epn_ups_pkt_2048_4095_index, .parms=set_xxv_epn_ups_pkt_2048_4095_index },
            { .name="xxv_epn_ups_pkt_4096_8191_index", .val=BDMF_xxv_epn_ups_pkt_4096_8191_index, .parms=set_xxv_epn_ups_pkt_4096_8191_index },
            { .name="xxv_epn_ups_pkt_above_8191_index", .val=BDMF_xxv_epn_ups_pkt_above_8191_index, .parms=set_xxv_epn_ups_pkt_above_8191_index },
            { .name="xxv_epn_ups_glid_burst_limit", .val=BDMF_xxv_epn_ups_glid_burst_limit, .parms=set_xxv_epn_ups_glid_burst_limit },
            { .name="xxv_epn_ups_l1s_shp_config", .val=BDMF_xxv_epn_ups_l1s_shp_config, .parms=set_xxv_epn_ups_l1s_shp_config },
            { .name="xxv_epn_ups_l1s_shp_que_en", .val=BDMF_xxv_epn_ups_l1s_shp_que_en, .parms=set_xxv_epn_ups_l1s_shp_que_en },
            { .name="xxv_epn_ups_l1s_shp_que_mask", .val=BDMF_xxv_epn_ups_l1s_shp_que_mask, .parms=set_xxv_epn_ups_l1s_shp_que_mask },
            { .name="xxv_epn_ups_l2s_que_config", .val=BDMF_xxv_epn_ups_l2s_que_config, .parms=set_xxv_epn_ups_l2s_que_config },
            { .name="xxv_epn_queue_llid_map", .val=BDMF_xxv_epn_queue_llid_map, .parms=set_xxv_epn_queue_llid_map },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "set", "set", bcm_xxv_epn_cli_set,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_cmd_parm_t set_default[]={
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_config_llid[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_llid_value[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_config_llid[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_interrupt[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_interrupt_mask[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_frame_rx_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_fcs_error_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_gates_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_oversize_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_oam_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_runts_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_pkt_64_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_pkt_65_127_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_pkt_256_511_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_pkt_512_1023_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_pkt_1024_2047_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_pkt_2048_4095_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_pkt_4096_8191_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_dns_pkt_above_8191_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_broadcast_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_multicast_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_envelope_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_packets_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_pkt_64_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_pkt_65_127_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_pkt_128_255_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_pkt_256_511_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_pkt_512_1023_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_pkt_1024_2047_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_pkt_2048_4095_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_pkt_4096_8191_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_pkt_above_8191_index[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_glid_burst_limit[]={
            BDMFMON_MAKE_PARM("llid_idx", "llid_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_l1s_shp_config[]={
            BDMFMON_MAKE_PARM("shaper_idx", "shaper_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_l1s_shp_que_en[]={
            BDMFMON_MAKE_PARM("shaper_idx", "shaper_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_l1s_shp_que_mask[]={
            BDMFMON_MAKE_PARM("shaper_idx", "shaper_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_ups_l2s_que_config[]={
            BDMFMON_MAKE_PARM("queue_idx", "queue_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_epn_queue_llid_map[]={
            BDMFMON_MAKE_PARM("queue_idx", "queue_idx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="xxv_epn_spare", .val=BDMF_xxv_epn_spare, .parms=set_default },
            { .name="xxv_epn_block_int", .val=BDMF_xxv_epn_block_int, .parms=set_default },
            { .name="xxv_epn_block_int_mask", .val=BDMF_xxv_epn_block_int_mask, .parms=set_default },
            { .name="xxv_epn_ram_ecc_int", .val=BDMF_xxv_epn_ram_ecc_int, .parms=set_default },
            { .name="xxv_epn_ram_ecc_int_mask", .val=BDMF_xxv_epn_ram_ecc_int_mask, .parms=set_default },
            { .name="xxv_epn_config", .val=BDMF_xxv_epn_config, .parms=set_default },
            { .name="xxv_epn_dns_config", .val=BDMF_xxv_epn_dns_config, .parms=set_default },
            { .name="xxv_epn_dns_mpcp_time_out", .val=BDMF_xxv_epn_dns_mpcp_time_out, .parms=set_default },
            { .name="xxv_epn_ups_plid_value", .val=BDMF_xxv_epn_ups_plid_value, .parms=set_default },
            { .name="xxv_epn_ups_mlid_value", .val=BDMF_xxv_epn_ups_mlid_value, .parms=set_default },
            { .name="xxv_epn_broadcast_llid_value", .val=BDMF_xxv_epn_broadcast_llid_value, .parms=set_default },
            { .name="xxv_epn_broadcast_mlid_value", .val=BDMF_xxv_epn_broadcast_mlid_value, .parms=set_default },
            { .name="xxv_epn_broadcast_plid_value", .val=BDMF_xxv_epn_broadcast_plid_value, .parms=set_default },
            { .name="xxv_epn_ups_report_time_out", .val=BDMF_xxv_epn_ups_report_time_out, .parms=set_default },
            { .name="xxv_epn_gnt_start_margin", .val=BDMF_xxv_epn_gnt_start_margin, .parms=set_default },
            { .name="xxv_epn_min_gnt_start_margin", .val=BDMF_xxv_epn_min_gnt_start_margin, .parms=set_default },
            { .name="xxv_epn_discovery_offset", .val=BDMF_xxv_epn_discovery_offset, .parms=set_default },
            { .name="xxv_epn_discovery_queue", .val=BDMF_xxv_epn_discovery_queue, .parms=set_default },
            { .name="xxv_epn_discovery_size", .val=BDMF_xxv_epn_discovery_size, .parms=set_default },
            { .name="xxv_epn_discovery_rssi_value", .val=BDMF_xxv_epn_discovery_rssi_value, .parms=set_default },
            { .name="xxv_epn_plid_gate_mpcp_rx_time", .val=BDMF_xxv_epn_plid_gate_mpcp_rx_time, .parms=set_default },
            { .name="xxv_epn_plid_gate_mpcp_correction", .val=BDMF_xxv_epn_plid_gate_mpcp_correction, .parms=set_default },
            { .name="xxv_epn_plid_gate_mpcp_time", .val=BDMF_xxv_epn_plid_gate_mpcp_time, .parms=set_default },
            { .name="xxv_epn_dn_ts_offset_lo", .val=BDMF_xxv_epn_dn_ts_offset_lo, .parms=set_default },
            { .name="xxv_epn_dn_ts_offset_hi", .val=BDMF_xxv_epn_dn_ts_offset_hi, .parms=set_default },
            { .name="xxv_epn_dn_1588_timestamp_lo", .val=BDMF_xxv_epn_dn_1588_timestamp_lo, .parms=set_default },
            { .name="xxv_epn_dn_1588_timestamp_hi", .val=BDMF_xxv_epn_dn_1588_timestamp_hi, .parms=set_default },
            { .name="xxv_epn_rpt_da_lo", .val=BDMF_xxv_epn_rpt_da_lo, .parms=set_default },
            { .name="xxv_epn_rpt_da_hi", .val=BDMF_xxv_epn_rpt_da_hi, .parms=set_default },
            { .name="xxv_epn_rpt_sa_lo", .val=BDMF_xxv_epn_rpt_sa_lo, .parms=set_default },
            { .name="xxv_epn_rpt_sa_hi", .val=BDMF_xxv_epn_rpt_sa_hi, .parms=set_default },
            { .name="xxv_epn_cnt_discovery_gates_processed", .val=BDMF_xxv_epn_cnt_discovery_gates_processed, .parms=set_default },
            { .name="xxv_epn_cnt_dns_unmapped_bytes_lower", .val=BDMF_xxv_epn_cnt_dns_unmapped_bytes_lower, .parms=set_default },
            { .name="xxv_epn_cnt_dns_unmapped_bytes_shadow", .val=BDMF_xxv_epn_cnt_dns_unmapped_bytes_shadow, .parms=set_default },
            { .name="xxv_epn_cnt_dns_unmapped_bytes_upper", .val=BDMF_xxv_epn_cnt_dns_unmapped_bytes_upper, .parms=set_default },
            { .name="xxv_epn_cnt_dns_unmapped_packets", .val=BDMF_xxv_epn_cnt_dns_unmapped_packets, .parms=set_default },
            { .name="xxv_epn_cnt_dns_unmapped_fcs_errors", .val=BDMF_xxv_epn_cnt_dns_unmapped_fcs_errors, .parms=set_default },
            { .name="xxv_epn_cnt_dns_unmapped_gates", .val=BDMF_xxv_epn_cnt_dns_unmapped_gates, .parms=set_default },
            { .name="xxv_epn_cnt_dns_unmapped_oversize", .val=BDMF_xxv_epn_cnt_dns_unmapped_oversize, .parms=set_default },
            { .name="xxv_epn_cnt_dns_unmapped_runts", .val=BDMF_xxv_epn_cnt_dns_unmapped_runts, .parms=set_default },
            { .name="xxv_epn_cnt_dns_unmapped_oam", .val=BDMF_xxv_epn_cnt_dns_unmapped_oam, .parms=set_default },
            { .name="xxv_epn_cnt_dns_unmapped_64", .val=BDMF_xxv_epn_cnt_dns_unmapped_64, .parms=set_default },
            { .name="xxv_epn_cnt_dns_unmapped_65_127", .val=BDMF_xxv_epn_cnt_dns_unmapped_65_127, .parms=set_default },
            { .name="xxv_epn_cnt_dns_unmapped_128_255", .val=BDMF_xxv_epn_cnt_dns_unmapped_128_255, .parms=set_default },
            { .name="xxv_epn_cnt_dns_unmapped_256_511", .val=BDMF_xxv_epn_cnt_dns_unmapped_256_511, .parms=set_default },
            { .name="xxv_epn_cnt_dns_unmapped_512_1023", .val=BDMF_xxv_epn_cnt_dns_unmapped_512_1023, .parms=set_default },
            { .name="xxv_epn_cnt_dns_unmapped_1024_2047", .val=BDMF_xxv_epn_cnt_dns_unmapped_1024_2047, .parms=set_default },
            { .name="xxv_epn_cnt_dns_unmapped_2048_4095", .val=BDMF_xxv_epn_cnt_dns_unmapped_2048_4095, .parms=set_default },
            { .name="xxv_epn_cnt_dns_unmapped_4096_8191", .val=BDMF_xxv_epn_cnt_dns_unmapped_4096_8191, .parms=set_default },
            { .name="xxv_epn_cnt_dns_unmapped_above_8191", .val=BDMF_xxv_epn_cnt_dns_unmapped_above_8191, .parms=set_default },
            { .name="xxv_epn_cnt_ups_bursts", .val=BDMF_xxv_epn_cnt_ups_bursts, .parms=set_default },
            { .name="xxv_epn_cnt_ups_reports", .val=BDMF_xxv_epn_cnt_ups_reports, .parms=set_default },
            { .name="xxv_epn_cnt_ups_oam", .val=BDMF_xxv_epn_cnt_ups_oam, .parms=set_default },
            { .name="xxv_epn_xxvif_events_int", .val=BDMF_xxv_epn_xxvif_events_int, .parms=set_default },
            { .name="xxv_epn_xxvif_events_int_mask", .val=BDMF_xxv_epn_xxvif_events_int_mask, .parms=set_default },
            { .name="xxv_xxvif_epn_events_int", .val=BDMF_xxv_xxvif_epn_events_int, .parms=set_default },
            { .name="xxv_xxvif_epn_events_int_mask", .val=BDMF_xxv_xxvif_epn_events_int_mask, .parms=set_default },
            { .name="xxv_drx_gnt_states_int", .val=BDMF_xxv_drx_gnt_states_int, .parms=set_default },
            { .name="xxv_drx_gnt_states_int_mask", .val=BDMF_xxv_drx_gnt_states_int_mask, .parms=set_default },
            { .name="xxv_drx_states_int", .val=BDMF_xxv_drx_states_int, .parms=set_default },
            { .name="xxv_drx_states_int_mask", .val=BDMF_xxv_drx_states_int_mask, .parms=set_default },
            { .name="xxv_utx_states_int", .val=BDMF_xxv_utx_states_int, .parms=set_default },
            { .name="xxv_utx_states_int_mask", .val=BDMF_xxv_utx_states_int_mask, .parms=set_default },
            { .name="xxv_epn_cfg_mpcp_time_stamp_corrections", .val=BDMF_xxv_epn_cfg_mpcp_time_stamp_corrections, .parms=set_default },
            { .name="xxv_epn_cfg_mpcp_time_offset_alarm_threshold", .val=BDMF_xxv_epn_cfg_mpcp_time_offset_alarm_threshold, .parms=set_default },
            { .name="xxv_epn_cfg_upstream_per_packet_overhead", .val=BDMF_xxv_epn_cfg_upstream_per_packet_overhead, .parms=set_default },
            { .name="xxv_epn_cfg_pause_frame_processing", .val=BDMF_xxv_epn_cfg_pause_frame_processing, .parms=set_default },
            { .name="xxv_epn_cfg_tx_pause_time", .val=BDMF_xxv_epn_cfg_tx_pause_time, .parms=set_default },
            { .name="xxv_epn_cfg_tx_pause_refresh_time", .val=BDMF_xxv_epn_cfg_tx_pause_refresh_time, .parms=set_default },
            { .name="xxv_epn_cfg_pfc_frame_processing", .val=BDMF_xxv_epn_cfg_pfc_frame_processing, .parms=set_default },
            { .name="xxv_epn_cfg_tx_pfc_xoff_time", .val=BDMF_xxv_epn_cfg_tx_pfc_xoff_time, .parms=set_default },
            { .name="xxv_epn_cfg_tx_pfc_refresh_time", .val=BDMF_xxv_epn_cfg_tx_pfc_refresh_time, .parms=set_default },
            { .name="xxv_epn_rx_mac_ctl_sa_lo", .val=BDMF_xxv_epn_rx_mac_ctl_sa_lo, .parms=set_default },
            { .name="xxv_epn_rx_mac_ctl_sa_hi", .val=BDMF_xxv_epn_rx_mac_ctl_sa_hi, .parms=set_default },
            { .name="xxv_epn_pfc_xoff_int", .val=BDMF_xxv_epn_pfc_xoff_int, .parms=set_default },
            { .name="xxv_epn_pfc_xoff__mask", .val=BDMF_xxv_epn_pfc_xoff__mask, .parms=set_default },
            { .name="xxv_epn_frag_min_pkt_len", .val=BDMF_xxv_epn_frag_min_pkt_len, .parms=set_default },
            { .name="xxv_epn_glid_que_en_0", .val=BDMF_xxv_epn_glid_que_en_0, .parms=set_default },
            { .name="xxv_epn_glid_que_en_1", .val=BDMF_xxv_epn_glid_que_en_1, .parms=set_default },
            { .name="xxv_epn_glid_link_id_0", .val=BDMF_xxv_epn_glid_link_id_0, .parms=set_default },
            { .name="xxv_epn_glid_link_id_1", .val=BDMF_xxv_epn_glid_link_id_1, .parms=set_default },
            { .name="xxv_utx_states_hi_int", .val=BDMF_xxv_utx_states_hi_int, .parms=set_default },
            { .name="xxv_utx_states_int_hi_mask", .val=BDMF_xxv_utx_states_int_hi_mask, .parms=set_default },
            { .name="xxv_epn_calculated_sync_pattern_hash", .val=BDMF_xxv_epn_calculated_sync_pattern_hash, .parms=set_default },
            { .name="xxv_epn_sync_pattern_hash", .val=BDMF_xxv_epn_sync_pattern_hash, .parms=set_default },
            { .name="xxv_epn_drx_channel_map", .val=BDMF_xxv_epn_drx_channel_map, .parms=set_default },
            { .name="xxv_epn_tx_l2s_que_empty", .val=BDMF_xxv_epn_tx_l2s_que_empty, .parms=set_default },
            { .name="xxv_epn_tx_l2s_que_full", .val=BDMF_xxv_epn_tx_l2s_que_full, .parms=set_default },
            { .name="xxv_epn_l1_sva_overflow", .val=BDMF_xxv_epn_l1_sva_overflow, .parms=set_default },
            { .name="xxv_epn_l1_uva_overflow", .val=BDMF_xxv_epn_l1_uva_overflow, .parms=set_default },
            { .name="xxv_epn_l1_sva_bytes", .val=BDMF_xxv_epn_l1_sva_bytes, .parms=set_default },
            { .name="xxv_epn_l1_uva_bytes", .val=BDMF_xxv_epn_l1_uva_bytes, .parms=set_default },
            { .name="xxv_epn_tx_l1s_shp_dqu_empty", .val=BDMF_xxv_epn_tx_l1s_shp_dqu_empty, .parms=set_default },
            { .name="xxv_epn_tx_l1s_unshaped_empty", .val=BDMF_xxv_epn_tx_l1s_unshaped_empty, .parms=set_default },
            { .name="xxv_epn_tx_l2s_que_stopped", .val=BDMF_xxv_epn_tx_l2s_que_stopped, .parms=set_default },
            { .name="xxv_epn_debug_l2s_ptr_sel", .val=BDMF_xxv_epn_debug_l2s_ptr_sel, .parms=set_default },
            { .name="xxv_epn_bbh_status_fifo_overflow", .val=BDMF_xxv_epn_bbh_status_fifo_overflow, .parms=set_default },
            { .name="xxv_epn_reset_l1_accumulator", .val=BDMF_xxv_epn_reset_l1_accumulator, .parms=set_default },
            { .name="xxv_epn_l1_accumulator_sel", .val=BDMF_xxv_epn_l1_accumulator_sel, .parms=set_default },
            { .name="xxv_epn_l2s_flush_config", .val=BDMF_xxv_epn_l2s_flush_config, .parms=set_default },
            { .name="xxv_epn_reset_l2_rpt_fifo", .val=BDMF_xxv_epn_reset_l2_rpt_fifo, .parms=set_default },
            { .name="xxv_epn_data_port_command", .val=BDMF_xxv_epn_data_port_command, .parms=set_default },
            { .name="xxv_epn_data_port_address", .val=BDMF_xxv_epn_data_port_address, .parms=set_default },
            { .name="xxv_epn_data_port_data_0", .val=BDMF_xxv_epn_data_port_data_0, .parms=set_default },
            { .name="xxv_epn_pass_gates", .val=BDMF_xxv_epn_pass_gates, .parms=set_default },
            { .name="xxv_epn_frag_resisual_sync", .val=BDMF_xxv_epn_frag_resisual_sync, .parms=set_default },
            { .name="xxv_epn_snf_max_size", .val=BDMF_xxv_epn_snf_max_size, .parms=set_default },
            { .name="xxv_epn_dns_config_llid", .val=BDMF_xxv_epn_dns_config_llid, .parms=set_xxv_epn_dns_config_llid },
            { .name="xxv_epn_dns_llid_value", .val=BDMF_xxv_epn_dns_llid_value, .parms=set_xxv_epn_dns_llid_value },
            { .name="xxv_epn_ups_config_llid", .val=BDMF_xxv_epn_ups_config_llid, .parms=set_xxv_epn_ups_config_llid },
            { .name="xxv_epn_ups_interrupt", .val=BDMF_xxv_epn_ups_interrupt, .parms=set_xxv_epn_ups_interrupt },
            { .name="xxv_epn_ups_interrupt_mask", .val=BDMF_xxv_epn_ups_interrupt_mask, .parms=set_xxv_epn_ups_interrupt_mask },
            { .name="xxv_epn_dns_frame_rx_index", .val=BDMF_xxv_epn_dns_frame_rx_index, .parms=set_xxv_epn_dns_frame_rx_index },
            { .name="xxv_epn_dns_fcs_error_index", .val=BDMF_xxv_epn_dns_fcs_error_index, .parms=set_xxv_epn_dns_fcs_error_index },
            { .name="xxv_epn_dns_gates_index", .val=BDMF_xxv_epn_dns_gates_index, .parms=set_xxv_epn_dns_gates_index },
            { .name="xxv_epn_dns_oversize_index", .val=BDMF_xxv_epn_dns_oversize_index, .parms=set_xxv_epn_dns_oversize_index },
            { .name="xxv_epn_dns_oam_index", .val=BDMF_xxv_epn_dns_oam_index, .parms=set_xxv_epn_dns_oam_index },
            { .name="xxv_epn_dns_runts_index", .val=BDMF_xxv_epn_dns_runts_index, .parms=set_xxv_epn_dns_runts_index },
            { .name="xxv_epn_dns_pkt_64_index", .val=BDMF_xxv_epn_dns_pkt_64_index, .parms=set_xxv_epn_dns_pkt_64_index },
            { .name="xxv_epn_dns_pkt_65_127_index", .val=BDMF_xxv_epn_dns_pkt_65_127_index, .parms=set_xxv_epn_dns_pkt_65_127_index },
            { .name="xxv_epn_dns_pkt_256_511_index", .val=BDMF_xxv_epn_dns_pkt_256_511_index, .parms=set_xxv_epn_dns_pkt_256_511_index },
            { .name="xxv_epn_dns_pkt_512_1023_index", .val=BDMF_xxv_epn_dns_pkt_512_1023_index, .parms=set_xxv_epn_dns_pkt_512_1023_index },
            { .name="xxv_epn_dns_pkt_1024_2047_index", .val=BDMF_xxv_epn_dns_pkt_1024_2047_index, .parms=set_xxv_epn_dns_pkt_1024_2047_index },
            { .name="xxv_epn_dns_pkt_2048_4095_index", .val=BDMF_xxv_epn_dns_pkt_2048_4095_index, .parms=set_xxv_epn_dns_pkt_2048_4095_index },
            { .name="xxv_epn_dns_pkt_4096_8191_index", .val=BDMF_xxv_epn_dns_pkt_4096_8191_index, .parms=set_xxv_epn_dns_pkt_4096_8191_index },
            { .name="xxv_epn_dns_pkt_above_8191_index", .val=BDMF_xxv_epn_dns_pkt_above_8191_index, .parms=set_xxv_epn_dns_pkt_above_8191_index },
            { .name="xxv_epn_ups_broadcast_index", .val=BDMF_xxv_epn_ups_broadcast_index, .parms=set_xxv_epn_ups_broadcast_index },
            { .name="xxv_epn_ups_multicast_index", .val=BDMF_xxv_epn_ups_multicast_index, .parms=set_xxv_epn_ups_multicast_index },
            { .name="xxv_epn_ups_envelope_index", .val=BDMF_xxv_epn_ups_envelope_index, .parms=set_xxv_epn_ups_envelope_index },
            { .name="xxv_epn_ups_packets_index", .val=BDMF_xxv_epn_ups_packets_index, .parms=set_xxv_epn_ups_packets_index },
            { .name="xxv_epn_ups_pkt_64_index", .val=BDMF_xxv_epn_ups_pkt_64_index, .parms=set_xxv_epn_ups_pkt_64_index },
            { .name="xxv_epn_ups_pkt_65_127_index", .val=BDMF_xxv_epn_ups_pkt_65_127_index, .parms=set_xxv_epn_ups_pkt_65_127_index },
            { .name="xxv_epn_ups_pkt_128_255_index", .val=BDMF_xxv_epn_ups_pkt_128_255_index, .parms=set_xxv_epn_ups_pkt_128_255_index },
            { .name="xxv_epn_ups_pkt_256_511_index", .val=BDMF_xxv_epn_ups_pkt_256_511_index, .parms=set_xxv_epn_ups_pkt_256_511_index },
            { .name="xxv_epn_ups_pkt_512_1023_index", .val=BDMF_xxv_epn_ups_pkt_512_1023_index, .parms=set_xxv_epn_ups_pkt_512_1023_index },
            { .name="xxv_epn_ups_pkt_1024_2047_index", .val=BDMF_xxv_epn_ups_pkt_1024_2047_index, .parms=set_xxv_epn_ups_pkt_1024_2047_index },
            { .name="xxv_epn_ups_pkt_2048_4095_index", .val=BDMF_xxv_epn_ups_pkt_2048_4095_index, .parms=set_xxv_epn_ups_pkt_2048_4095_index },
            { .name="xxv_epn_ups_pkt_4096_8191_index", .val=BDMF_xxv_epn_ups_pkt_4096_8191_index, .parms=set_xxv_epn_ups_pkt_4096_8191_index },
            { .name="xxv_epn_ups_pkt_above_8191_index", .val=BDMF_xxv_epn_ups_pkt_above_8191_index, .parms=set_xxv_epn_ups_pkt_above_8191_index },
            { .name="xxv_epn_ups_glid_burst_limit", .val=BDMF_xxv_epn_ups_glid_burst_limit, .parms=set_xxv_epn_ups_glid_burst_limit },
            { .name="xxv_epn_ups_l1s_shp_config", .val=BDMF_xxv_epn_ups_l1s_shp_config, .parms=set_xxv_epn_ups_l1s_shp_config },
            { .name="xxv_epn_ups_l1s_shp_que_en", .val=BDMF_xxv_epn_ups_l1s_shp_que_en, .parms=set_xxv_epn_ups_l1s_shp_que_en },
            { .name="xxv_epn_ups_l1s_shp_que_mask", .val=BDMF_xxv_epn_ups_l1s_shp_que_mask, .parms=set_xxv_epn_ups_l1s_shp_que_mask },
            { .name="xxv_epn_ups_l2s_que_config", .val=BDMF_xxv_epn_ups_l2s_que_config, .parms=set_xxv_epn_ups_l2s_que_config },
            { .name="xxv_epn_queue_llid_map", .val=BDMF_xxv_epn_queue_llid_map, .parms=set_xxv_epn_queue_llid_map },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "get", "get", bcm_xxv_epn_cli_get,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_test_method[] = {
            { .name="low" , .val=bdmf_test_method_low },
            { .name="mid" , .val=bdmf_test_method_mid },
            { .name="high" , .val=bdmf_test_method_high },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "test", "test", bcm_xxv_epn_cli_test,
            BDMFMON_MAKE_PARM_ENUM("method", "low: 0000, mid: 1000, high: 1111", enum_table_test_method, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_address[] = {
            { .name="XXV_EPN_SPARE" , .val=bdmf_address_xxv_epn_spare },
            { .name="XXV_EPN_BLOCK_INT" , .val=bdmf_address_xxv_epn_block_int },
            { .name="XXV_EPN_BLOCK_INT_MASK" , .val=bdmf_address_xxv_epn_block_int_mask },
            { .name="XXV_EPN_RAM_ECC_INT" , .val=bdmf_address_xxv_epn_ram_ecc_int },
            { .name="XXV_EPN_RAM_ECC_INT_MASK" , .val=bdmf_address_xxv_epn_ram_ecc_int_mask },
            { .name="XXV_EPN_CONFIG" , .val=bdmf_address_xxv_epn_config },
            { .name="XXV_EPN_DNS_CONFIG" , .val=bdmf_address_xxv_epn_dns_config },
            { .name="XXV_EPN_DNS_MPCP_TIME_OUT" , .val=bdmf_address_xxv_epn_dns_mpcp_time_out },
            { .name="XXV_EPN_UPS_PLID_VALUE" , .val=bdmf_address_xxv_epn_ups_plid_value },
            { .name="XXV_EPN_UPS_MLID_VALUE" , .val=bdmf_address_xxv_epn_ups_mlid_value },
            { .name="XXV_EPN_BROADCAST_LLID_VALUE" , .val=bdmf_address_xxv_epn_broadcast_llid_value },
            { .name="XXV_EPN_BROADCAST_MLID_VALUE" , .val=bdmf_address_xxv_epn_broadcast_mlid_value },
            { .name="XXV_EPN_BROADCAST_PLID_VALUE" , .val=bdmf_address_xxv_epn_broadcast_plid_value },
            { .name="XXV_EPN_UPS_REPORT_TIME_OUT" , .val=bdmf_address_xxv_epn_ups_report_time_out },
            { .name="XXV_EPN_GNT_START_MARGIN" , .val=bdmf_address_xxv_epn_gnt_start_margin },
            { .name="XXV_EPN_MIN_GNT_START_MARGIN" , .val=bdmf_address_xxv_epn_min_gnt_start_margin },
            { .name="XXV_EPN_DISCOVERY_OFFSET" , .val=bdmf_address_xxv_epn_discovery_offset },
            { .name="XXV_EPN_DISCOVERY_QUEUE" , .val=bdmf_address_xxv_epn_discovery_queue },
            { .name="XXV_EPN_DISCOVERY_SIZE" , .val=bdmf_address_xxv_epn_discovery_size },
            { .name="XXV_EPN_DISCOVERY_RSSI_VALUE" , .val=bdmf_address_xxv_epn_discovery_rssi_value },
            { .name="XXV_EPN_PLID_GATE_MPCP_RX_TIME" , .val=bdmf_address_xxv_epn_plid_gate_mpcp_rx_time },
            { .name="XXV_EPN_PLID_GATE_MPCP_CORRECTION" , .val=bdmf_address_xxv_epn_plid_gate_mpcp_correction },
            { .name="XXV_EPN_PLID_GATE_MPCP_TIME" , .val=bdmf_address_xxv_epn_plid_gate_mpcp_time },
            { .name="XXV_EPN_DN_TS_OFFSET_LO" , .val=bdmf_address_xxv_epn_dn_ts_offset_lo },
            { .name="XXV_EPN_DN_TS_OFFSET_HI" , .val=bdmf_address_xxv_epn_dn_ts_offset_hi },
            { .name="XXV_EPN_DN_1588_TIMESTAMP_LO" , .val=bdmf_address_xxv_epn_dn_1588_timestamp_lo },
            { .name="XXV_EPN_DN_1588_TIMESTAMP_HI" , .val=bdmf_address_xxv_epn_dn_1588_timestamp_hi },
            { .name="XXV_EPN_RPT_DA_LO" , .val=bdmf_address_xxv_epn_rpt_da_lo },
            { .name="XXV_EPN_RPT_DA_HI" , .val=bdmf_address_xxv_epn_rpt_da_hi },
            { .name="XXV_EPN_RPT_SA_LO" , .val=bdmf_address_xxv_epn_rpt_sa_lo },
            { .name="XXV_EPN_RPT_SA_HI" , .val=bdmf_address_xxv_epn_rpt_sa_hi },
            { .name="XXV_EPN_CNT_DISCOVERY_GATES_PROCESSED" , .val=bdmf_address_xxv_epn_cnt_discovery_gates_processed },
            { .name="XXV_EPN_CNT_DNS_UNMAPPED_BYTES_LOWER" , .val=bdmf_address_xxv_epn_cnt_dns_unmapped_bytes_lower },
            { .name="XXV_EPN_CNT_DNS_UNMAPPED_BYTES_SHADOW" , .val=bdmf_address_xxv_epn_cnt_dns_unmapped_bytes_shadow },
            { .name="XXV_EPN_CNT_DNS_UNMAPPED_BYTES_UPPER" , .val=bdmf_address_xxv_epn_cnt_dns_unmapped_bytes_upper },
            { .name="XXV_EPN_CNT_DNS_UNMAPPED_PACKETS" , .val=bdmf_address_xxv_epn_cnt_dns_unmapped_packets },
            { .name="XXV_EPN_CNT_DNS_UNMAPPED_FCS_ERRORS" , .val=bdmf_address_xxv_epn_cnt_dns_unmapped_fcs_errors },
            { .name="XXV_EPN_CNT_DNS_UNMAPPED_GATES" , .val=bdmf_address_xxv_epn_cnt_dns_unmapped_gates },
            { .name="XXV_EPN_CNT_DNS_UNMAPPED_OVERSIZE" , .val=bdmf_address_xxv_epn_cnt_dns_unmapped_oversize },
            { .name="XXV_EPN_CNT_DNS_UNMAPPED_RUNTS" , .val=bdmf_address_xxv_epn_cnt_dns_unmapped_runts },
            { .name="XXV_EPN_CNT_DNS_UNMAPPED_OAM" , .val=bdmf_address_xxv_epn_cnt_dns_unmapped_oam },
            { .name="XXV_EPN_CNT_DNS_UNMAPPED_64" , .val=bdmf_address_xxv_epn_cnt_dns_unmapped_64 },
            { .name="XXV_EPN_CNT_DNS_UNMAPPED_65_127" , .val=bdmf_address_xxv_epn_cnt_dns_unmapped_65_127 },
            { .name="XXV_EPN_CNT_DNS_UNMAPPED_128_255" , .val=bdmf_address_xxv_epn_cnt_dns_unmapped_128_255 },
            { .name="XXV_EPN_CNT_DNS_UNMAPPED_256_511" , .val=bdmf_address_xxv_epn_cnt_dns_unmapped_256_511 },
            { .name="XXV_EPN_CNT_DNS_UNMAPPED_512_1023" , .val=bdmf_address_xxv_epn_cnt_dns_unmapped_512_1023 },
            { .name="XXV_EPN_CNT_DNS_UNMAPPED_1024_2047" , .val=bdmf_address_xxv_epn_cnt_dns_unmapped_1024_2047 },
            { .name="XXV_EPN_CNT_DNS_UNMAPPED_2048_4095" , .val=bdmf_address_xxv_epn_cnt_dns_unmapped_2048_4095 },
            { .name="XXV_EPN_CNT_DNS_UNMAPPED_4096_8191" , .val=bdmf_address_xxv_epn_cnt_dns_unmapped_4096_8191 },
            { .name="XXV_EPN_CNT_DNS_UNMAPPED_ABOVE_8191" , .val=bdmf_address_xxv_epn_cnt_dns_unmapped_above_8191 },
            { .name="XXV_EPN_CNT_UPS_BURSTS" , .val=bdmf_address_xxv_epn_cnt_ups_bursts },
            { .name="XXV_EPN_CNT_UPS_REPORTS" , .val=bdmf_address_xxv_epn_cnt_ups_reports },
            { .name="XXV_EPN_CNT_UPS_OAM" , .val=bdmf_address_xxv_epn_cnt_ups_oam },
            { .name="XXV_EPN_XXVIF_EVENTS_INT" , .val=bdmf_address_xxv_epn_xxvif_events_int },
            { .name="XXV_EPN_XXVIF_EVENTS_INT_MASK" , .val=bdmf_address_xxv_epn_xxvif_events_int_mask },
            { .name="XXV_XXVIF_EPN_EVENTS_INT" , .val=bdmf_address_xxv_xxvif_epn_events_int },
            { .name="XXV_XXVIF_EPN_EVENTS_INT_MASK" , .val=bdmf_address_xxv_xxvif_epn_events_int_mask },
            { .name="XXV_DRX_GNT_STATES_INT" , .val=bdmf_address_xxv_drx_gnt_states_int },
            { .name="XXV_DRX_GNT_STATES_INT_MASK" , .val=bdmf_address_xxv_drx_gnt_states_int_mask },
            { .name="XXV_DRX_STATES_INT" , .val=bdmf_address_xxv_drx_states_int },
            { .name="XXV_DRX_STATES_INT_MASK" , .val=bdmf_address_xxv_drx_states_int_mask },
            { .name="XXV_UTX_STATES_INT" , .val=bdmf_address_xxv_utx_states_int },
            { .name="XXV_UTX_STATES_INT_MASK" , .val=bdmf_address_xxv_utx_states_int_mask },
            { .name="XXV_EPN_CFG_MPCP_TIME_STAMP_CORRECTIONS" , .val=bdmf_address_xxv_epn_cfg_mpcp_time_stamp_corrections },
            { .name="XXV_EPN_CFG_MPCP_TIME_OFFSET_ALARM_THRESHOLD" , .val=bdmf_address_xxv_epn_cfg_mpcp_time_offset_alarm_threshold },
            { .name="XXV_EPN_CFG_UPSTREAM_PER_PACKET_OVERHEAD" , .val=bdmf_address_xxv_epn_cfg_upstream_per_packet_overhead },
            { .name="XXV_EPN_CFG_PAUSE_FRAME_PROCESSING" , .val=bdmf_address_xxv_epn_cfg_pause_frame_processing },
            { .name="XXV_EPN_CFG_TX_PAUSE_TIME" , .val=bdmf_address_xxv_epn_cfg_tx_pause_time },
            { .name="XXV_EPN_CFG_TX_PAUSE_REFRESH_TIME" , .val=bdmf_address_xxv_epn_cfg_tx_pause_refresh_time },
            { .name="XXV_EPN_CFG_PFC_FRAME_PROCESSING" , .val=bdmf_address_xxv_epn_cfg_pfc_frame_processing },
            { .name="XXV_EPN_CFG_TX_PFC_XOFF_TIME" , .val=bdmf_address_xxv_epn_cfg_tx_pfc_xoff_time },
            { .name="XXV_EPN_CFG_TX_PFC_REFRESH_TIME" , .val=bdmf_address_xxv_epn_cfg_tx_pfc_refresh_time },
            { .name="XXV_EPN_RX_MAC_CTL_SA_LO" , .val=bdmf_address_xxv_epn_rx_mac_ctl_sa_lo },
            { .name="XXV_EPN_RX_MAC_CTL_SA_HI" , .val=bdmf_address_xxv_epn_rx_mac_ctl_sa_hi },
            { .name="XXV_EPN_PFC_XOFF_INT" , .val=bdmf_address_xxv_epn_pfc_xoff_int },
            { .name="XXV_EPN_PFC_XOFF__MASK" , .val=bdmf_address_xxv_epn_pfc_xoff__mask },
            { .name="XXV_EPN_FRAG_MIN_PKT_LEN" , .val=bdmf_address_xxv_epn_frag_min_pkt_len },
            { .name="XXV_EPN_GLID_QUE_EN_0" , .val=bdmf_address_xxv_epn_glid_que_en_0 },
            { .name="XXV_EPN_GLID_QUE_EN_1" , .val=bdmf_address_xxv_epn_glid_que_en_1 },
            { .name="XXV_EPN_GLID_LINK_ID_0" , .val=bdmf_address_xxv_epn_glid_link_id_0 },
            { .name="XXV_EPN_GLID_LINK_ID_1" , .val=bdmf_address_xxv_epn_glid_link_id_1 },
            { .name="XXV_UTX_STATES_HI_INT" , .val=bdmf_address_xxv_utx_states_hi_int },
            { .name="XXV_UTX_STATES_INT_HI_MASK" , .val=bdmf_address_xxv_utx_states_int_hi_mask },
            { .name="XXV_EPN_CALCULATED_SYNC_PATTERN_HASH" , .val=bdmf_address_xxv_epn_calculated_sync_pattern_hash },
            { .name="XXV_EPN_SYNC_PATTERN_HASH" , .val=bdmf_address_xxv_epn_sync_pattern_hash },
            { .name="XXV_EPN_DRX_CHANNEL_MAP" , .val=bdmf_address_xxv_epn_drx_channel_map },
            { .name="XXV_EPN_TX_L2S_QUE_EMPTY" , .val=bdmf_address_xxv_epn_tx_l2s_que_empty },
            { .name="XXV_EPN_TX_L2S_QUE_FULL" , .val=bdmf_address_xxv_epn_tx_l2s_que_full },
            { .name="XXV_EPN_L1_SVA_OVERFLOW" , .val=bdmf_address_xxv_epn_l1_sva_overflow },
            { .name="XXV_EPN_L1_UVA_OVERFLOW" , .val=bdmf_address_xxv_epn_l1_uva_overflow },
            { .name="XXV_EPN_L1_SVA_BYTES" , .val=bdmf_address_xxv_epn_l1_sva_bytes },
            { .name="XXV_EPN_L1_UVA_BYTES" , .val=bdmf_address_xxv_epn_l1_uva_bytes },
            { .name="XXV_EPN_TX_L1S_SHP_DQU_EMPTY" , .val=bdmf_address_xxv_epn_tx_l1s_shp_dqu_empty },
            { .name="XXV_EPN_TX_L1S_UNSHAPED_EMPTY" , .val=bdmf_address_xxv_epn_tx_l1s_unshaped_empty },
            { .name="XXV_EPN_TX_L2S_QUE_STOPPED" , .val=bdmf_address_xxv_epn_tx_l2s_que_stopped },
            { .name="XXV_EPN_DEBUG_L2S_PTR_SEL" , .val=bdmf_address_xxv_epn_debug_l2s_ptr_sel },
            { .name="XXV_EPN_BBH_STATUS_FIFO_OVERFLOW" , .val=bdmf_address_xxv_epn_bbh_status_fifo_overflow },
            { .name="XXV_EPN_RESET_L1_ACCUMULATOR" , .val=bdmf_address_xxv_epn_reset_l1_accumulator },
            { .name="XXV_EPN_L1_ACCUMULATOR_SEL" , .val=bdmf_address_xxv_epn_l1_accumulator_sel },
            { .name="XXV_EPN_L2S_FLUSH_CONFIG" , .val=bdmf_address_xxv_epn_l2s_flush_config },
            { .name="XXV_EPN_RESET_L2_RPT_FIFO" , .val=bdmf_address_xxv_epn_reset_l2_rpt_fifo },
            { .name="XXV_EPN_DATA_PORT_COMMAND" , .val=bdmf_address_xxv_epn_data_port_command },
            { .name="XXV_EPN_DATA_PORT_ADDRESS" , .val=bdmf_address_xxv_epn_data_port_address },
            { .name="XXV_EPN_DATA_PORT_DATA_0" , .val=bdmf_address_xxv_epn_data_port_data_0 },
            { .name="XXV_EPN_PASS_GATES" , .val=bdmf_address_xxv_epn_pass_gates },
            { .name="XXV_EPN_FRAG_RESISUAL_SYNC" , .val=bdmf_address_xxv_epn_frag_resisual_sync },
            { .name="XXV_EPN_SNF_MAX_SIZE" , .val=bdmf_address_xxv_epn_snf_max_size },
            { .name="XXV_EPN_DNS_CONFIG_LLID" , .val=bdmf_address_xxv_epn_dns_config_llid },
            { .name="XXV_EPN_DNS_LLID_VALUE" , .val=bdmf_address_xxv_epn_dns_llid_value },
            { .name="XXV_EPN_UPS_CONFIG_LLID" , .val=bdmf_address_xxv_epn_ups_config_llid },
            { .name="XXV_EPN_UPS_INTERRUPT" , .val=bdmf_address_xxv_epn_ups_interrupt },
            { .name="XXV_EPN_UPS_INTERRUPT_MASK" , .val=bdmf_address_xxv_epn_ups_interrupt_mask },
            { .name="XXV_EPN_DNS_FRAME_RX_INDEX" , .val=bdmf_address_xxv_epn_dns_frame_rx_index },
            { .name="XXV_EPN_DNS_FCS_ERROR_INDEX" , .val=bdmf_address_xxv_epn_dns_fcs_error_index },
            { .name="XXV_EPN_DNS_GATES_INDEX" , .val=bdmf_address_xxv_epn_dns_gates_index },
            { .name="XXV_EPN_DNS_OVERSIZE_INDEX" , .val=bdmf_address_xxv_epn_dns_oversize_index },
            { .name="XXV_EPN_DNS_OAM_INDEX" , .val=bdmf_address_xxv_epn_dns_oam_index },
            { .name="XXV_EPN_DNS_RUNTS_INDEX" , .val=bdmf_address_xxv_epn_dns_runts_index },
            { .name="XXV_EPN_DNS_PKT_64_INDEX" , .val=bdmf_address_xxv_epn_dns_pkt_64_index },
            { .name="XXV_EPN_DNS_PKT_65_127_INDEX" , .val=bdmf_address_xxv_epn_dns_pkt_65_127_index },
            { .name="XXV_EPN_DNS_PKT_256_511_INDEX" , .val=bdmf_address_xxv_epn_dns_pkt_256_511_index },
            { .name="XXV_EPN_DNS_PKT_512_1023_INDEX" , .val=bdmf_address_xxv_epn_dns_pkt_512_1023_index },
            { .name="XXV_EPN_DNS_PKT_1024_2047_INDEX" , .val=bdmf_address_xxv_epn_dns_pkt_1024_2047_index },
            { .name="XXV_EPN_DNS_PKT_2048_4095_INDEX" , .val=bdmf_address_xxv_epn_dns_pkt_2048_4095_index },
            { .name="XXV_EPN_DNS_PKT_4096_8191_INDEX" , .val=bdmf_address_xxv_epn_dns_pkt_4096_8191_index },
            { .name="XXV_EPN_DNS_PKT_ABOVE_8191_INDEX" , .val=bdmf_address_xxv_epn_dns_pkt_above_8191_index },
            { .name="XXV_EPN_UPS_BROADCAST_INDEX" , .val=bdmf_address_xxv_epn_ups_broadcast_index },
            { .name="XXV_EPN_UPS_MULTICAST_INDEX" , .val=bdmf_address_xxv_epn_ups_multicast_index },
            { .name="XXV_EPN_UPS_ENVELOPE_INDEX" , .val=bdmf_address_xxv_epn_ups_envelope_index },
            { .name="XXV_EPN_UPS_PACKETS_INDEX" , .val=bdmf_address_xxv_epn_ups_packets_index },
            { .name="XXV_EPN_UPS_PKT_64_INDEX" , .val=bdmf_address_xxv_epn_ups_pkt_64_index },
            { .name="XXV_EPN_UPS_PKT_65_127_INDEX" , .val=bdmf_address_xxv_epn_ups_pkt_65_127_index },
            { .name="XXV_EPN_UPS_PKT_128_255_INDEX" , .val=bdmf_address_xxv_epn_ups_pkt_128_255_index },
            { .name="XXV_EPN_UPS_PKT_256_511_INDEX" , .val=bdmf_address_xxv_epn_ups_pkt_256_511_index },
            { .name="XXV_EPN_UPS_PKT_512_1023_INDEX" , .val=bdmf_address_xxv_epn_ups_pkt_512_1023_index },
            { .name="XXV_EPN_UPS_PKT_1024_2047_INDEX" , .val=bdmf_address_xxv_epn_ups_pkt_1024_2047_index },
            { .name="XXV_EPN_UPS_PKT_2048_4095_INDEX" , .val=bdmf_address_xxv_epn_ups_pkt_2048_4095_index },
            { .name="XXV_EPN_UPS_PKT_4096_8191_INDEX" , .val=bdmf_address_xxv_epn_ups_pkt_4096_8191_index },
            { .name="XXV_EPN_UPS_PKT_ABOVE_8191_INDEX" , .val=bdmf_address_xxv_epn_ups_pkt_above_8191_index },
            { .name="XXV_EPN_UPS_GLID_BURST_LIMIT" , .val=bdmf_address_xxv_epn_ups_glid_burst_limit },
            { .name="XXV_EPN_UPS_L1S_SHP_CONFIG" , .val=bdmf_address_xxv_epn_ups_l1s_shp_config },
            { .name="XXV_EPN_UPS_L1S_SHP_QUE_EN" , .val=bdmf_address_xxv_epn_ups_l1s_shp_que_en },
            { .name="XXV_EPN_UPS_L1S_SHP_QUE_MASK" , .val=bdmf_address_xxv_epn_ups_l1s_shp_que_mask },
            { .name="XXV_EPN_UPS_L2S_QUE_CONFIG" , .val=bdmf_address_xxv_epn_ups_l2s_que_config },
            { .name="XXV_EPN_QUEUE_LLID_MAP" , .val=bdmf_address_xxv_epn_queue_llid_map },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "address", "address", bcm_xxv_epn_cli_address,
            BDMFMON_MAKE_PARM_ENUM("method", "method", enum_table_address, 0),
            BDMFMON_MAKE_PARM("index2", "onu_id/alloc_id/port_id/etc...", BDMFMON_PARM_NUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    }
    return dir;
}
#endif /* USE_BDMF_SHELL */

