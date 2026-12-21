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
#include "drv_xxv_onu_wan_pcs0_ag.h"
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_soft_reset_set(bdmf_boolean xxv_pcs_rx_common_rst_n, bdmf_boolean xxv_pcs_tx_rst_n, bdmf_boolean xxv_pcs_rx_ae_rst_n, bdmf_boolean xxv_pcs_rx_rst_n)
{
    uint32_t reg_xxv_pcs_soft_reset=0;

#ifdef VALIDATE_PARMS
    if((xxv_pcs_rx_common_rst_n >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_rst_n >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_rst_n >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_rst_n >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_soft_reset = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_SOFT_RESET, XXV_PCS_RX_COMMON_RST_N, reg_xxv_pcs_soft_reset, xxv_pcs_rx_common_rst_n);
    reg_xxv_pcs_soft_reset = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_SOFT_RESET, XXV_PCS_TX_RST_N, reg_xxv_pcs_soft_reset, xxv_pcs_tx_rst_n);
    reg_xxv_pcs_soft_reset = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_SOFT_RESET, XXV_PCS_RX_AE_RST_N, reg_xxv_pcs_soft_reset, xxv_pcs_rx_ae_rst_n);
    reg_xxv_pcs_soft_reset = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_SOFT_RESET, XXV_PCS_RX_RST_N, reg_xxv_pcs_soft_reset, xxv_pcs_rx_rst_n);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_SOFT_RESET, reg_xxv_pcs_soft_reset);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_soft_reset_get(bdmf_boolean *xxv_pcs_rx_common_rst_n, bdmf_boolean *xxv_pcs_tx_rst_n, bdmf_boolean *xxv_pcs_rx_ae_rst_n, bdmf_boolean *xxv_pcs_rx_rst_n)
{
    uint32_t reg_xxv_pcs_soft_reset=0;

#ifdef VALIDATE_PARMS
    if(!xxv_pcs_rx_common_rst_n || !xxv_pcs_tx_rst_n || !xxv_pcs_rx_ae_rst_n || !xxv_pcs_rx_rst_n)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_SOFT_RESET, reg_xxv_pcs_soft_reset);

    *xxv_pcs_rx_common_rst_n = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_SOFT_RESET, XXV_PCS_RX_COMMON_RST_N, reg_xxv_pcs_soft_reset);
    *xxv_pcs_tx_rst_n = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_SOFT_RESET, XXV_PCS_TX_RST_N, reg_xxv_pcs_soft_reset);
    *xxv_pcs_rx_ae_rst_n = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_SOFT_RESET, XXV_PCS_RX_AE_RST_N, reg_xxv_pcs_soft_reset);
    *xxv_pcs_rx_rst_n = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_SOFT_RESET, XXV_PCS_RX_RST_N, reg_xxv_pcs_soft_reset);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_int_set(const wan_pcs0_xxv_pcs_rx_int *xxv_pcs_rx_int)
{
    uint32_t reg_xxv_pcs_rx_int=0;

#ifdef VALIDATE_PARMS
    if(!xxv_pcs_rx_int)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xxv_pcs_rx_int->int_no_sbd_in_gnt_window >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_int->int_no_ebd_after_sbd_in_window >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_int->intxxvpcsrxtestpsudoerr >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_int->intxxvpcsrxtestpsudolock >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_int->int_onu_index_detect >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_int->int_unassign_detect >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_int->int_max_time_expired >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_int->int_cwb_input_ovrn >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_int->int_cwb_ts_fifo_ovrn >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_int->int_frmr_ts_fifo_ovrn >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_int->int_frmr_inbuf_ovrn >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_int->int_frmr_lock_cm >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_int->int_frmr_lock_bm >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_rx_int = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_INT, INT_NO_SBD_IN_GNT_WINDOW, reg_xxv_pcs_rx_int, xxv_pcs_rx_int->int_no_sbd_in_gnt_window);
    reg_xxv_pcs_rx_int = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_INT, INT_NO_EBD_AFTER_SBD_IN_WINDOW, reg_xxv_pcs_rx_int, xxv_pcs_rx_int->int_no_ebd_after_sbd_in_window);
    reg_xxv_pcs_rx_int = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_INT, INTXXVPCSRXTESTPSUDOERR, reg_xxv_pcs_rx_int, xxv_pcs_rx_int->intxxvpcsrxtestpsudoerr);
    reg_xxv_pcs_rx_int = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_INT, INTXXVPCSRXTESTPSUDOLOCK, reg_xxv_pcs_rx_int, xxv_pcs_rx_int->intxxvpcsrxtestpsudolock);
    reg_xxv_pcs_rx_int = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_INT, INT_ONU_INDEX_DETECT, reg_xxv_pcs_rx_int, xxv_pcs_rx_int->int_onu_index_detect);
    reg_xxv_pcs_rx_int = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_INT, INT_UNASSIGN_DETECT, reg_xxv_pcs_rx_int, xxv_pcs_rx_int->int_unassign_detect);
    reg_xxv_pcs_rx_int = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_INT, INT_MAX_TIME_EXPIRED, reg_xxv_pcs_rx_int, xxv_pcs_rx_int->int_max_time_expired);
    reg_xxv_pcs_rx_int = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_INT, INT_CWB_INPUT_OVRN, reg_xxv_pcs_rx_int, xxv_pcs_rx_int->int_cwb_input_ovrn);
    reg_xxv_pcs_rx_int = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_INT, INT_CWB_TS_FIFO_OVRN, reg_xxv_pcs_rx_int, xxv_pcs_rx_int->int_cwb_ts_fifo_ovrn);
    reg_xxv_pcs_rx_int = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_INT, INT_FRMR_TS_FIFO_OVRN, reg_xxv_pcs_rx_int, xxv_pcs_rx_int->int_frmr_ts_fifo_ovrn);
    reg_xxv_pcs_rx_int = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_INT, INT_FRMR_INBUF_OVRN, reg_xxv_pcs_rx_int, xxv_pcs_rx_int->int_frmr_inbuf_ovrn);
    reg_xxv_pcs_rx_int = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_INT, INT_FRMR_LOCK_CM, reg_xxv_pcs_rx_int, xxv_pcs_rx_int->int_frmr_lock_cm);
    reg_xxv_pcs_rx_int = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_INT, INT_FRMR_LOCK_BM, reg_xxv_pcs_rx_int, xxv_pcs_rx_int->int_frmr_lock_bm);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_INT, reg_xxv_pcs_rx_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_int_get(wan_pcs0_xxv_pcs_rx_int *xxv_pcs_rx_int)
{
    uint32_t reg_xxv_pcs_rx_int=0;

#ifdef VALIDATE_PARMS
    if(!xxv_pcs_rx_int)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_INT, reg_xxv_pcs_rx_int);

    xxv_pcs_rx_int->int_no_sbd_in_gnt_window = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_INT, INT_NO_SBD_IN_GNT_WINDOW, reg_xxv_pcs_rx_int);
    xxv_pcs_rx_int->int_no_ebd_after_sbd_in_window = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_INT, INT_NO_EBD_AFTER_SBD_IN_WINDOW, reg_xxv_pcs_rx_int);
    xxv_pcs_rx_int->intxxvpcsrxtestpsudoerr = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_INT, INTXXVPCSRXTESTPSUDOERR, reg_xxv_pcs_rx_int);
    xxv_pcs_rx_int->intxxvpcsrxtestpsudolock = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_INT, INTXXVPCSRXTESTPSUDOLOCK, reg_xxv_pcs_rx_int);
    xxv_pcs_rx_int->int_onu_index_detect = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_INT, INT_ONU_INDEX_DETECT, reg_xxv_pcs_rx_int);
    xxv_pcs_rx_int->int_unassign_detect = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_INT, INT_UNASSIGN_DETECT, reg_xxv_pcs_rx_int);
    xxv_pcs_rx_int->int_max_time_expired = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_INT, INT_MAX_TIME_EXPIRED, reg_xxv_pcs_rx_int);
    xxv_pcs_rx_int->int_cwb_input_ovrn = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_INT, INT_CWB_INPUT_OVRN, reg_xxv_pcs_rx_int);
    xxv_pcs_rx_int->int_cwb_ts_fifo_ovrn = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_INT, INT_CWB_TS_FIFO_OVRN, reg_xxv_pcs_rx_int);
    xxv_pcs_rx_int->int_frmr_ts_fifo_ovrn = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_INT, INT_FRMR_TS_FIFO_OVRN, reg_xxv_pcs_rx_int);
    xxv_pcs_rx_int->int_frmr_inbuf_ovrn = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_INT, INT_FRMR_INBUF_OVRN, reg_xxv_pcs_rx_int);
    xxv_pcs_rx_int->int_frmr_lock_cm = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_INT, INT_FRMR_LOCK_CM, reg_xxv_pcs_rx_int);
    xxv_pcs_rx_int->int_frmr_lock_bm = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_INT, INT_FRMR_LOCK_BM, reg_xxv_pcs_rx_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_int_mask_set(const wan_pcs0_xxv_pcs_rx_int_mask *xxv_pcs_rx_int_mask)
{
    uint32_t reg_xxv_pcs_rx_int_mask=0;

#ifdef VALIDATE_PARMS
    if(!xxv_pcs_rx_int_mask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xxv_pcs_rx_int_mask->int_no_sbd_in_gnt_window_mask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_int_mask->int_no_ebd_after_sbd_in_window_mask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_int_mask->intxxvpcsrxtestpsudoerrmask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_int_mask->intxxvpcsrxtestpsudolockmask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_int_mask->int_onu_index_detect_mask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_int_mask->int_unassign_detect_mask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_int_mask->int_max_time_expired_mask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_int_mask->int_cwb_input_ovrn_mask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_int_mask->int_cwb_ts_fifo_ovrn_mask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_int_mask->int_frmr_ts_fifo_ovrn_mask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_int_mask->int_frmr_inbuf_ovrn_mask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_int_mask->int_frmr_lock_cm_mask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_int_mask->int_frmr_lock_bm_mask >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_rx_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_INT_MASK, INT_NO_SBD_IN_GNT_WINDOW_MASK, reg_xxv_pcs_rx_int_mask, xxv_pcs_rx_int_mask->int_no_sbd_in_gnt_window_mask);
    reg_xxv_pcs_rx_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_INT_MASK, INT_NO_EBD_AFTER_SBD_IN_WINDOW_MASK, reg_xxv_pcs_rx_int_mask, xxv_pcs_rx_int_mask->int_no_ebd_after_sbd_in_window_mask);
    reg_xxv_pcs_rx_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_INT_MASK, INTXXVPCSRXTESTPSUDOERRMASK, reg_xxv_pcs_rx_int_mask, xxv_pcs_rx_int_mask->intxxvpcsrxtestpsudoerrmask);
    reg_xxv_pcs_rx_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_INT_MASK, INTXXVPCSRXTESTPSUDOLOCKMASK, reg_xxv_pcs_rx_int_mask, xxv_pcs_rx_int_mask->intxxvpcsrxtestpsudolockmask);
    reg_xxv_pcs_rx_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_INT_MASK, INT_ONU_INDEX_DETECT_MASK, reg_xxv_pcs_rx_int_mask, xxv_pcs_rx_int_mask->int_onu_index_detect_mask);
    reg_xxv_pcs_rx_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_INT_MASK, INT_UNASSIGN_DETECT_MASK, reg_xxv_pcs_rx_int_mask, xxv_pcs_rx_int_mask->int_unassign_detect_mask);
    reg_xxv_pcs_rx_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_INT_MASK, INT_MAX_TIME_EXPIRED_MASK, reg_xxv_pcs_rx_int_mask, xxv_pcs_rx_int_mask->int_max_time_expired_mask);
    reg_xxv_pcs_rx_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_INT_MASK, INT_CWB_INPUT_OVRN_MASK, reg_xxv_pcs_rx_int_mask, xxv_pcs_rx_int_mask->int_cwb_input_ovrn_mask);
    reg_xxv_pcs_rx_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_INT_MASK, INT_CWB_TS_FIFO_OVRN_MASK, reg_xxv_pcs_rx_int_mask, xxv_pcs_rx_int_mask->int_cwb_ts_fifo_ovrn_mask);
    reg_xxv_pcs_rx_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_INT_MASK, INT_FRMR_TS_FIFO_OVRN_MASK, reg_xxv_pcs_rx_int_mask, xxv_pcs_rx_int_mask->int_frmr_ts_fifo_ovrn_mask);
    reg_xxv_pcs_rx_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_INT_MASK, INT_FRMR_INBUF_OVRN_MASK, reg_xxv_pcs_rx_int_mask, xxv_pcs_rx_int_mask->int_frmr_inbuf_ovrn_mask);
    reg_xxv_pcs_rx_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_INT_MASK, INT_FRMR_LOCK_CM_MASK, reg_xxv_pcs_rx_int_mask, xxv_pcs_rx_int_mask->int_frmr_lock_cm_mask);
    reg_xxv_pcs_rx_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_INT_MASK, INT_FRMR_LOCK_BM_MASK, reg_xxv_pcs_rx_int_mask, xxv_pcs_rx_int_mask->int_frmr_lock_bm_mask);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_INT_MASK, reg_xxv_pcs_rx_int_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_int_mask_get(wan_pcs0_xxv_pcs_rx_int_mask *xxv_pcs_rx_int_mask)
{
    uint32_t reg_xxv_pcs_rx_int_mask=0;

#ifdef VALIDATE_PARMS
    if(!xxv_pcs_rx_int_mask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_INT_MASK, reg_xxv_pcs_rx_int_mask);

    xxv_pcs_rx_int_mask->int_no_sbd_in_gnt_window_mask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_INT_MASK, INT_NO_SBD_IN_GNT_WINDOW_MASK, reg_xxv_pcs_rx_int_mask);
    xxv_pcs_rx_int_mask->int_no_ebd_after_sbd_in_window_mask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_INT_MASK, INT_NO_EBD_AFTER_SBD_IN_WINDOW_MASK, reg_xxv_pcs_rx_int_mask);
    xxv_pcs_rx_int_mask->intxxvpcsrxtestpsudoerrmask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_INT_MASK, INTXXVPCSRXTESTPSUDOERRMASK, reg_xxv_pcs_rx_int_mask);
    xxv_pcs_rx_int_mask->intxxvpcsrxtestpsudolockmask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_INT_MASK, INTXXVPCSRXTESTPSUDOLOCKMASK, reg_xxv_pcs_rx_int_mask);
    xxv_pcs_rx_int_mask->int_onu_index_detect_mask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_INT_MASK, INT_ONU_INDEX_DETECT_MASK, reg_xxv_pcs_rx_int_mask);
    xxv_pcs_rx_int_mask->int_unassign_detect_mask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_INT_MASK, INT_UNASSIGN_DETECT_MASK, reg_xxv_pcs_rx_int_mask);
    xxv_pcs_rx_int_mask->int_max_time_expired_mask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_INT_MASK, INT_MAX_TIME_EXPIRED_MASK, reg_xxv_pcs_rx_int_mask);
    xxv_pcs_rx_int_mask->int_cwb_input_ovrn_mask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_INT_MASK, INT_CWB_INPUT_OVRN_MASK, reg_xxv_pcs_rx_int_mask);
    xxv_pcs_rx_int_mask->int_cwb_ts_fifo_ovrn_mask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_INT_MASK, INT_CWB_TS_FIFO_OVRN_MASK, reg_xxv_pcs_rx_int_mask);
    xxv_pcs_rx_int_mask->int_frmr_ts_fifo_ovrn_mask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_INT_MASK, INT_FRMR_TS_FIFO_OVRN_MASK, reg_xxv_pcs_rx_int_mask);
    xxv_pcs_rx_int_mask->int_frmr_inbuf_ovrn_mask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_INT_MASK, INT_FRMR_INBUF_OVRN_MASK, reg_xxv_pcs_rx_int_mask);
    xxv_pcs_rx_int_mask->int_frmr_lock_cm_mask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_INT_MASK, INT_FRMR_LOCK_CM_MASK, reg_xxv_pcs_rx_int_mask);
    xxv_pcs_rx_int_mask->int_frmr_lock_bm_mask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_INT_MASK, INT_FRMR_LOCK_BM_MASK, reg_xxv_pcs_rx_int_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_common_frmr_ctrl_set(bdmf_boolean cfg_cm_persist_fail_dis, bdmf_boolean cfg_rx_10g_loopback_mode, bdmf_boolean cfg_rx_use_cm_framer, bdmf_boolean cfg_rx_diff_dec)
{
    uint32_t reg_xxv_pcs_rx_common_frmr_ctrl=0;

#ifdef VALIDATE_PARMS
    if((cfg_cm_persist_fail_dis >= _1BITS_MAX_VAL_) ||
       (cfg_rx_10g_loopback_mode >= _1BITS_MAX_VAL_) ||
       (cfg_rx_use_cm_framer >= _1BITS_MAX_VAL_) ||
       (cfg_rx_diff_dec >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_rx_common_frmr_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_COMMON_FRMR_CTRL, CFG_CM_PERSIST_FAIL_DIS, reg_xxv_pcs_rx_common_frmr_ctrl, cfg_cm_persist_fail_dis);
    reg_xxv_pcs_rx_common_frmr_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_COMMON_FRMR_CTRL, CFG_RX_10G_LOOPBACK_MODE, reg_xxv_pcs_rx_common_frmr_ctrl, cfg_rx_10g_loopback_mode);
    reg_xxv_pcs_rx_common_frmr_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_COMMON_FRMR_CTRL, CFG_RX_USE_CM_FRAMER, reg_xxv_pcs_rx_common_frmr_ctrl, cfg_rx_use_cm_framer);
    reg_xxv_pcs_rx_common_frmr_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_COMMON_FRMR_CTRL, CFG_RX_DIFF_DEC, reg_xxv_pcs_rx_common_frmr_ctrl, cfg_rx_diff_dec);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_COMMON_FRMR_CTRL, reg_xxv_pcs_rx_common_frmr_ctrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_common_frmr_ctrl_get(bdmf_boolean *cfg_cm_persist_fail_dis, bdmf_boolean *cfg_rx_10g_loopback_mode, bdmf_boolean *cfg_rx_use_cm_framer, bdmf_boolean *cfg_rx_diff_dec)
{
    uint32_t reg_xxv_pcs_rx_common_frmr_ctrl=0;

#ifdef VALIDATE_PARMS
    if(!cfg_cm_persist_fail_dis || !cfg_rx_10g_loopback_mode || !cfg_rx_use_cm_framer || !cfg_rx_diff_dec)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_COMMON_FRMR_CTRL, reg_xxv_pcs_rx_common_frmr_ctrl);

    *cfg_cm_persist_fail_dis = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_COMMON_FRMR_CTRL, CFG_CM_PERSIST_FAIL_DIS, reg_xxv_pcs_rx_common_frmr_ctrl);
    *cfg_rx_10g_loopback_mode = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_COMMON_FRMR_CTRL, CFG_RX_10G_LOOPBACK_MODE, reg_xxv_pcs_rx_common_frmr_ctrl);
    *cfg_rx_use_cm_framer = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_COMMON_FRMR_CTRL, CFG_RX_USE_CM_FRAMER, reg_xxv_pcs_rx_common_frmr_ctrl);
    *cfg_rx_diff_dec = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_COMMON_FRMR_CTRL, CFG_RX_DIFF_DEC, reg_xxv_pcs_rx_common_frmr_ctrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_bm_frmr_ctrl_set(const wan_pcs0_xxv_pcs_rx_bm_frmr_ctrl *xxv_pcs_rx_bm_frmr_ctrl)
{
    uint32_t reg_xxv_pcs_rx_bm_frmr_ctrl=0;

#ifdef VALIDATE_PARMS
    if(!xxv_pcs_rx_bm_frmr_ctrl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xxv_pcs_rx_bm_frmr_ctrl->cfg_bm_sbd_codeword_window >= _7BITS_MAX_VAL_) ||
       (xxv_pcs_rx_bm_frmr_ctrl->cfg_bm_sbd_codeword_window_en >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_bm_frmr_ctrl->cfg_bm_force_lock >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_bm_frmr_ctrl->cfg_bm_force_unlock >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_bm_frmr_ctrl->cfg_bm_ebd_hamming_dist >= _5BITS_MAX_VAL_) ||
       (xxv_pcs_rx_bm_frmr_ctrl->cfg_bm_sbd_hamming_dist >= _7BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_rx_bm_frmr_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_CTRL, CFG_BM_SBD_CODEWORD_WINDOW, reg_xxv_pcs_rx_bm_frmr_ctrl, xxv_pcs_rx_bm_frmr_ctrl->cfg_bm_sbd_codeword_window);
    reg_xxv_pcs_rx_bm_frmr_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_CTRL, CFG_BM_SBD_CODEWORD_WINDOW_EN, reg_xxv_pcs_rx_bm_frmr_ctrl, xxv_pcs_rx_bm_frmr_ctrl->cfg_bm_sbd_codeword_window_en);
    reg_xxv_pcs_rx_bm_frmr_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_CTRL, CFG_BM_FORCE_LOCK, reg_xxv_pcs_rx_bm_frmr_ctrl, xxv_pcs_rx_bm_frmr_ctrl->cfg_bm_force_lock);
    reg_xxv_pcs_rx_bm_frmr_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_CTRL, CFG_BM_FORCE_UNLOCK, reg_xxv_pcs_rx_bm_frmr_ctrl, xxv_pcs_rx_bm_frmr_ctrl->cfg_bm_force_unlock);
    reg_xxv_pcs_rx_bm_frmr_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_CTRL, CFG_BM_EBD_HAMMING_DIST, reg_xxv_pcs_rx_bm_frmr_ctrl, xxv_pcs_rx_bm_frmr_ctrl->cfg_bm_ebd_hamming_dist);
    reg_xxv_pcs_rx_bm_frmr_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_CTRL, CFG_BM_SBD_HAMMING_DIST, reg_xxv_pcs_rx_bm_frmr_ctrl, xxv_pcs_rx_bm_frmr_ctrl->cfg_bm_sbd_hamming_dist);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_CTRL, reg_xxv_pcs_rx_bm_frmr_ctrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_bm_frmr_ctrl_get(wan_pcs0_xxv_pcs_rx_bm_frmr_ctrl *xxv_pcs_rx_bm_frmr_ctrl)
{
    uint32_t reg_xxv_pcs_rx_bm_frmr_ctrl=0;

#ifdef VALIDATE_PARMS
    if(!xxv_pcs_rx_bm_frmr_ctrl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_CTRL, reg_xxv_pcs_rx_bm_frmr_ctrl);

    xxv_pcs_rx_bm_frmr_ctrl->cfg_bm_sbd_codeword_window = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_CTRL, CFG_BM_SBD_CODEWORD_WINDOW, reg_xxv_pcs_rx_bm_frmr_ctrl);
    xxv_pcs_rx_bm_frmr_ctrl->cfg_bm_sbd_codeword_window_en = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_CTRL, CFG_BM_SBD_CODEWORD_WINDOW_EN, reg_xxv_pcs_rx_bm_frmr_ctrl);
    xxv_pcs_rx_bm_frmr_ctrl->cfg_bm_force_lock = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_CTRL, CFG_BM_FORCE_LOCK, reg_xxv_pcs_rx_bm_frmr_ctrl);
    xxv_pcs_rx_bm_frmr_ctrl->cfg_bm_force_unlock = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_CTRL, CFG_BM_FORCE_UNLOCK, reg_xxv_pcs_rx_bm_frmr_ctrl);
    xxv_pcs_rx_bm_frmr_ctrl->cfg_bm_ebd_hamming_dist = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_CTRL, CFG_BM_EBD_HAMMING_DIST, reg_xxv_pcs_rx_bm_frmr_ctrl);
    xxv_pcs_rx_bm_frmr_ctrl->cfg_bm_sbd_hamming_dist = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_CTRL, CFG_BM_SBD_HAMMING_DIST, reg_xxv_pcs_rx_bm_frmr_ctrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_bm_frmr_burst_timers_set(const wan_pcs0_xxv_pcs_rx_bm_frmr_burst_timers *xxv_pcs_rx_bm_frmr_burst_timers)
{
    uint32_t reg_xxv_pcs_rx_bm_frmr_burst_timers=0;

#ifdef VALIDATE_PARMS
    if(!xxv_pcs_rx_bm_frmr_burst_timers)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xxv_pcs_rx_bm_frmr_burst_timers->cfg_bm_lock_once_per_burst >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_bm_frmr_burst_timers->cfg_bm_sob_hunt_be_dis >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_bm_frmr_burst_timers->cfg_bm_sob_hunt_win_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_rx_bm_frmr_burst_timers = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_BURST_TIMERS, CFG_BM_EBD_HUNT_CNT, reg_xxv_pcs_rx_bm_frmr_burst_timers, xxv_pcs_rx_bm_frmr_burst_timers->cfg_bm_ebd_hunt_cnt);
    reg_xxv_pcs_rx_bm_frmr_burst_timers = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_BURST_TIMERS, CFG_BM_LOCK_ONCE_PER_BURST, reg_xxv_pcs_rx_bm_frmr_burst_timers, xxv_pcs_rx_bm_frmr_burst_timers->cfg_bm_lock_once_per_burst);
    reg_xxv_pcs_rx_bm_frmr_burst_timers = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_BURST_TIMERS, CFG_BM_SOB_HUNT_BE_DIS, reg_xxv_pcs_rx_bm_frmr_burst_timers, xxv_pcs_rx_bm_frmr_burst_timers->cfg_bm_sob_hunt_be_dis);
    reg_xxv_pcs_rx_bm_frmr_burst_timers = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_BURST_TIMERS, CFG_BM_SOB_HUNT_WIN_EN, reg_xxv_pcs_rx_bm_frmr_burst_timers, xxv_pcs_rx_bm_frmr_burst_timers->cfg_bm_sob_hunt_win_en);
    reg_xxv_pcs_rx_bm_frmr_burst_timers = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_BURST_TIMERS, CFG_BM_SOB_HUNT_MAX, reg_xxv_pcs_rx_bm_frmr_burst_timers, xxv_pcs_rx_bm_frmr_burst_timers->cfg_bm_sob_hunt_max);
    reg_xxv_pcs_rx_bm_frmr_burst_timers = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_BURST_TIMERS, CFG_BM_SOB_HUNT_MIN, reg_xxv_pcs_rx_bm_frmr_burst_timers, xxv_pcs_rx_bm_frmr_burst_timers->cfg_bm_sob_hunt_min);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_BURST_TIMERS, reg_xxv_pcs_rx_bm_frmr_burst_timers);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_bm_frmr_burst_timers_get(wan_pcs0_xxv_pcs_rx_bm_frmr_burst_timers *xxv_pcs_rx_bm_frmr_burst_timers)
{
    uint32_t reg_xxv_pcs_rx_bm_frmr_burst_timers=0;

#ifdef VALIDATE_PARMS
    if(!xxv_pcs_rx_bm_frmr_burst_timers)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_BURST_TIMERS, reg_xxv_pcs_rx_bm_frmr_burst_timers);

    xxv_pcs_rx_bm_frmr_burst_timers->cfg_bm_ebd_hunt_cnt = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_BURST_TIMERS, CFG_BM_EBD_HUNT_CNT, reg_xxv_pcs_rx_bm_frmr_burst_timers);
    xxv_pcs_rx_bm_frmr_burst_timers->cfg_bm_lock_once_per_burst = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_BURST_TIMERS, CFG_BM_LOCK_ONCE_PER_BURST, reg_xxv_pcs_rx_bm_frmr_burst_timers);
    xxv_pcs_rx_bm_frmr_burst_timers->cfg_bm_sob_hunt_be_dis = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_BURST_TIMERS, CFG_BM_SOB_HUNT_BE_DIS, reg_xxv_pcs_rx_bm_frmr_burst_timers);
    xxv_pcs_rx_bm_frmr_burst_timers->cfg_bm_sob_hunt_win_en = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_BURST_TIMERS, CFG_BM_SOB_HUNT_WIN_EN, reg_xxv_pcs_rx_bm_frmr_burst_timers);
    xxv_pcs_rx_bm_frmr_burst_timers->cfg_bm_sob_hunt_max = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_BURST_TIMERS, CFG_BM_SOB_HUNT_MAX, reg_xxv_pcs_rx_bm_frmr_burst_timers);
    xxv_pcs_rx_bm_frmr_burst_timers->cfg_bm_sob_hunt_min = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_BURST_TIMERS, CFG_BM_SOB_HUNT_MIN, reg_xxv_pcs_rx_bm_frmr_burst_timers);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_cm_frmr_ctrl_set(bdmf_boolean cfg_cm_force_unlock, uint16_t cfg_cm_sync_pattern, uint8_t cfg_cm_hamming_dist, uint8_t cfg_cm_match_target)
{
    uint32_t reg_xxv_pcs_rx_cm_frmr_ctrl=0;

#ifdef VALIDATE_PARMS
    if((cfg_cm_force_unlock >= _1BITS_MAX_VAL_) ||
       (cfg_cm_sync_pattern >= _10BITS_MAX_VAL_) ||
       (cfg_cm_hamming_dist >= _2BITS_MAX_VAL_) ||
       (cfg_cm_match_target >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_rx_cm_frmr_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_CM_FRMR_CTRL, CFG_CM_FORCE_UNLOCK, reg_xxv_pcs_rx_cm_frmr_ctrl, cfg_cm_force_unlock);
    reg_xxv_pcs_rx_cm_frmr_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_CM_FRMR_CTRL, CFG_CM_SYNC_PATTERN, reg_xxv_pcs_rx_cm_frmr_ctrl, cfg_cm_sync_pattern);
    reg_xxv_pcs_rx_cm_frmr_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_CM_FRMR_CTRL, CFG_CM_HAMMING_DIST, reg_xxv_pcs_rx_cm_frmr_ctrl, cfg_cm_hamming_dist);
    reg_xxv_pcs_rx_cm_frmr_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_CM_FRMR_CTRL, CFG_CM_MATCH_TARGET, reg_xxv_pcs_rx_cm_frmr_ctrl, cfg_cm_match_target);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_CM_FRMR_CTRL, reg_xxv_pcs_rx_cm_frmr_ctrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_cm_frmr_ctrl_get(bdmf_boolean *cfg_cm_force_unlock, uint16_t *cfg_cm_sync_pattern, uint8_t *cfg_cm_hamming_dist, uint8_t *cfg_cm_match_target)
{
    uint32_t reg_xxv_pcs_rx_cm_frmr_ctrl=0;

#ifdef VALIDATE_PARMS
    if(!cfg_cm_force_unlock || !cfg_cm_sync_pattern || !cfg_cm_hamming_dist || !cfg_cm_match_target)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_CM_FRMR_CTRL, reg_xxv_pcs_rx_cm_frmr_ctrl);

    *cfg_cm_force_unlock = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_CM_FRMR_CTRL, CFG_CM_FORCE_UNLOCK, reg_xxv_pcs_rx_cm_frmr_ctrl);
    *cfg_cm_sync_pattern = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_CM_FRMR_CTRL, CFG_CM_SYNC_PATTERN, reg_xxv_pcs_rx_cm_frmr_ctrl);
    *cfg_cm_hamming_dist = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_CM_FRMR_CTRL, CFG_CM_HAMMING_DIST, reg_xxv_pcs_rx_cm_frmr_ctrl);
    *cfg_cm_match_target = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_CM_FRMR_CTRL, CFG_CM_MATCH_TARGET, reg_xxv_pcs_rx_cm_frmr_ctrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_cwb_ctrl_set(uint16_t cfg_max_ldpc_latency)
{
    uint32_t reg_xxv_pcs_rx_cwb_ctrl=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_rx_cwb_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_CWB_CTRL, CFG_MAX_LDPC_LATENCY, reg_xxv_pcs_rx_cwb_ctrl, cfg_max_ldpc_latency);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_CWB_CTRL, reg_xxv_pcs_rx_cwb_ctrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_cwb_ctrl_get(uint16_t *cfg_max_ldpc_latency)
{
    uint32_t reg_xxv_pcs_rx_cwb_ctrl=0;

#ifdef VALIDATE_PARMS
    if(!cfg_max_ldpc_latency)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_CWB_CTRL, reg_xxv_pcs_rx_cwb_ctrl);

    *cfg_max_ldpc_latency = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_CWB_CTRL, CFG_MAX_LDPC_LATENCY, reg_xxv_pcs_rx_cwb_ctrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_dscram_ctl_set(bdmf_boolean cfgcl49ordersetdis, bdmf_boolean cfgcl49poncodedis)
{
    uint32_t reg_xxv_pcs_rx_dscram_ctl=0;

#ifdef VALIDATE_PARMS
    if((cfgcl49ordersetdis >= _1BITS_MAX_VAL_) ||
       (cfgcl49poncodedis >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_rx_dscram_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_DSCRAM_CTL, CFGCL49ORDERSETDIS, reg_xxv_pcs_rx_dscram_ctl, cfgcl49ordersetdis);
    reg_xxv_pcs_rx_dscram_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_DSCRAM_CTL, CFGCL49PONCODEDIS, reg_xxv_pcs_rx_dscram_ctl, cfgcl49poncodedis);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_DSCRAM_CTL, reg_xxv_pcs_rx_dscram_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_dscram_ctl_get(bdmf_boolean *cfgcl49ordersetdis, bdmf_boolean *cfgcl49poncodedis)
{
    uint32_t reg_xxv_pcs_rx_dscram_ctl=0;

#ifdef VALIDATE_PARMS
    if(!cfgcl49ordersetdis || !cfgcl49poncodedis)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_DSCRAM_CTL, reg_xxv_pcs_rx_dscram_ctl);

    *cfgcl49ordersetdis = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_DSCRAM_CTL, CFGCL49ORDERSETDIS, reg_xxv_pcs_rx_dscram_ctl);
    *cfgcl49poncodedis = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_DSCRAM_CTL, CFGCL49PONCODEDIS, reg_xxv_pcs_rx_dscram_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_dscram_seed_0_set(uint32_t cfgscrburstseed_0)
{
    uint32_t reg_xxv_pcs_rx_dscram_seed_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_rx_dscram_seed_0 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_DSCRAM_SEED_0, CFGSCRBURSTSEED_0, reg_xxv_pcs_rx_dscram_seed_0, cfgscrburstseed_0);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_DSCRAM_SEED_0, reg_xxv_pcs_rx_dscram_seed_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_dscram_seed_0_get(uint32_t *cfgscrburstseed_0)
{
    uint32_t reg_xxv_pcs_rx_dscram_seed_0=0;

#ifdef VALIDATE_PARMS
    if(!cfgscrburstseed_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_DSCRAM_SEED_0, reg_xxv_pcs_rx_dscram_seed_0);

    *cfgscrburstseed_0 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_DSCRAM_SEED_0, CFGSCRBURSTSEED_0, reg_xxv_pcs_rx_dscram_seed_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_dscram_seed_1_set(uint32_t cfgscrburstseed_1)
{
    uint32_t reg_xxv_pcs_rx_dscram_seed_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_rx_dscram_seed_1 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_DSCRAM_SEED_1, CFGSCRBURSTSEED_1, reg_xxv_pcs_rx_dscram_seed_1, cfgscrburstseed_1);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_DSCRAM_SEED_1, reg_xxv_pcs_rx_dscram_seed_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_dscram_seed_1_get(uint32_t *cfgscrburstseed_1)
{
    uint32_t reg_xxv_pcs_rx_dscram_seed_1=0;

#ifdef VALIDATE_PARMS
    if(!cfgscrburstseed_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_DSCRAM_SEED_1, reg_xxv_pcs_rx_dscram_seed_1);

    *cfgscrburstseed_1 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_DSCRAM_SEED_1, CFGSCRBURSTSEED_1, reg_xxv_pcs_rx_dscram_seed_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_xcode_ctrl_set(bdmf_boolean cfg_rx_xcode_dis_scr_sh_btf)
{
    uint32_t reg_xxv_pcs_rx_xcode_ctrl=0;

#ifdef VALIDATE_PARMS
    if((cfg_rx_xcode_dis_scr_sh_btf >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_rx_xcode_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_XCODE_CTRL, CFG_RX_XCODE_DIS_SCR_SH_BTF, reg_xxv_pcs_rx_xcode_ctrl, cfg_rx_xcode_dis_scr_sh_btf);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_XCODE_CTRL, reg_xxv_pcs_rx_xcode_ctrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_xcode_ctrl_get(bdmf_boolean *cfg_rx_xcode_dis_scr_sh_btf)
{
    uint32_t reg_xxv_pcs_rx_xcode_ctrl=0;

#ifdef VALIDATE_PARMS
    if(!cfg_rx_xcode_dis_scr_sh_btf)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_XCODE_CTRL, reg_xxv_pcs_rx_xcode_ctrl);

    *cfg_rx_xcode_dis_scr_sh_btf = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_XCODE_CTRL, CFG_RX_XCODE_DIS_SCR_SH_BTF, reg_xxv_pcs_rx_xcode_ctrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_64b66b_start_cnt_set(uint32_t xxvpcsrx64b66bdecstartcnt)
{
    uint32_t reg_xxv_pcs_rx_64b66b_start_cnt=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_rx_64b66b_start_cnt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_64B66B_START_CNT, XXVPCSRX64B66BDECSTARTCNT, reg_xxv_pcs_rx_64b66b_start_cnt, xxvpcsrx64b66bdecstartcnt);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_64B66B_START_CNT, reg_xxv_pcs_rx_64b66b_start_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_64b66b_start_cnt_get(uint32_t *xxvpcsrx64b66bdecstartcnt)
{
    uint32_t reg_xxv_pcs_rx_64b66b_start_cnt=0;

#ifdef VALIDATE_PARMS
    if(!xxvpcsrx64b66bdecstartcnt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_64B66B_START_CNT, reg_xxv_pcs_rx_64b66b_start_cnt);

    *xxvpcsrx64b66bdecstartcnt = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_64B66B_START_CNT, XXVPCSRX64B66BDECSTARTCNT, reg_xxv_pcs_rx_64b66b_start_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_64b66b_dec_err_cnt_set(uint32_t xxvpcsrx64b66bdecerrcnt)
{
    uint32_t reg_xxv_pcs_rx_64b66b_dec_err_cnt=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_rx_64b66b_dec_err_cnt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_64B66B_DEC_ERR_CNT, XXVPCSRX64B66BDECERRCNT, reg_xxv_pcs_rx_64b66b_dec_err_cnt, xxvpcsrx64b66bdecerrcnt);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_64B66B_DEC_ERR_CNT, reg_xxv_pcs_rx_64b66b_dec_err_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_64b66b_dec_err_cnt_get(uint32_t *xxvpcsrx64b66bdecerrcnt)
{
    uint32_t reg_xxv_pcs_rx_64b66b_dec_err_cnt=0;

#ifdef VALIDATE_PARMS
    if(!xxvpcsrx64b66bdecerrcnt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_64B66B_DEC_ERR_CNT, reg_xxv_pcs_rx_64b66b_dec_err_cnt);

    *xxvpcsrx64b66bdecerrcnt = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_64B66B_DEC_ERR_CNT, XXVPCSRX64B66BDECERRCNT, reg_xxv_pcs_rx_64b66b_dec_err_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_64b66b_stop_cnt_set(uint32_t xxvpcsrx64b66bdecstopcnt)
{
    uint32_t reg_xxv_pcs_rx_64b66b_stop_cnt=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_rx_64b66b_stop_cnt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_64B66B_STOP_CNT, XXVPCSRX64B66BDECSTOPCNT, reg_xxv_pcs_rx_64b66b_stop_cnt, xxvpcsrx64b66bdecstopcnt);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_64B66B_STOP_CNT, reg_xxv_pcs_rx_64b66b_stop_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_64b66b_stop_cnt_get(uint32_t *xxvpcsrx64b66bdecstopcnt)
{
    uint32_t reg_xxv_pcs_rx_64b66b_stop_cnt=0;

#ifdef VALIDATE_PARMS
    if(!xxvpcsrx64b66bdecstopcnt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_64B66B_STOP_CNT, reg_xxv_pcs_rx_64b66b_stop_cnt);

    *xxvpcsrx64b66bdecstopcnt = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_64B66B_STOP_CNT, XXVPCSRX64B66BDECSTOPCNT, reg_xxv_pcs_rx_64b66b_stop_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_pcs_ctl_set(const wan_pcs0_xxv_pcs_rx_ae_pcs_ctl *xxv_pcs_rx_ae_pcs_ctl)
{
    uint32_t reg_xxv_pcs_rx_ae_pcs_ctl=0;

#ifdef VALIDATE_PARMS
    if(!xxv_pcs_rx_ae_pcs_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xxv_pcs_rx_ae_pcs_ctl->cfgminipg4 >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_pcs_ctl->cfg3badcwdisable >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_pcs_ctl->cfgdiffdecode >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_pcs_ctl->cfgrxpcsmode >= _2BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_pcs_ctl->cfgpcsrx64b66bdecbypas >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_pcs_ctl->cfgpcsrxdscrambypas >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_pcs_ctl->cfgrs528decodedisable >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_pcs_ctl->cfgtxrxloopback >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_pcs_ctl->cfglinebitswap >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_pcs_ctl->cfgbitswap >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_rx_ae_pcs_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_PCS_CTL, CFGMINIPG4, reg_xxv_pcs_rx_ae_pcs_ctl, xxv_pcs_rx_ae_pcs_ctl->cfgminipg4);
    reg_xxv_pcs_rx_ae_pcs_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_PCS_CTL, CFG3BADCWDISABLE, reg_xxv_pcs_rx_ae_pcs_ctl, xxv_pcs_rx_ae_pcs_ctl->cfg3badcwdisable);
    reg_xxv_pcs_rx_ae_pcs_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_PCS_CTL, CFGDIFFDECODE, reg_xxv_pcs_rx_ae_pcs_ctl, xxv_pcs_rx_ae_pcs_ctl->cfgdiffdecode);
    reg_xxv_pcs_rx_ae_pcs_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_PCS_CTL, CFGRXPCSMODE, reg_xxv_pcs_rx_ae_pcs_ctl, xxv_pcs_rx_ae_pcs_ctl->cfgrxpcsmode);
    reg_xxv_pcs_rx_ae_pcs_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_PCS_CTL, CFGPCSRX64B66BDECBYPAS, reg_xxv_pcs_rx_ae_pcs_ctl, xxv_pcs_rx_ae_pcs_ctl->cfgpcsrx64b66bdecbypas);
    reg_xxv_pcs_rx_ae_pcs_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_PCS_CTL, CFGPCSRXDSCRAMBYPAS, reg_xxv_pcs_rx_ae_pcs_ctl, xxv_pcs_rx_ae_pcs_ctl->cfgpcsrxdscrambypas);
    reg_xxv_pcs_rx_ae_pcs_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_PCS_CTL, CFGRS528DECODEDISABLE, reg_xxv_pcs_rx_ae_pcs_ctl, xxv_pcs_rx_ae_pcs_ctl->cfgrs528decodedisable);
    reg_xxv_pcs_rx_ae_pcs_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_PCS_CTL, CFGTXRXLOOPBACK, reg_xxv_pcs_rx_ae_pcs_ctl, xxv_pcs_rx_ae_pcs_ctl->cfgtxrxloopback);
    reg_xxv_pcs_rx_ae_pcs_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_PCS_CTL, CFGLINEBITSWAP, reg_xxv_pcs_rx_ae_pcs_ctl, xxv_pcs_rx_ae_pcs_ctl->cfglinebitswap);
    reg_xxv_pcs_rx_ae_pcs_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_PCS_CTL, CFGBITSWAP, reg_xxv_pcs_rx_ae_pcs_ctl, xxv_pcs_rx_ae_pcs_ctl->cfgbitswap);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_AE_PCS_CTL, reg_xxv_pcs_rx_ae_pcs_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_pcs_ctl_get(wan_pcs0_xxv_pcs_rx_ae_pcs_ctl *xxv_pcs_rx_ae_pcs_ctl)
{
    uint32_t reg_xxv_pcs_rx_ae_pcs_ctl=0;

#ifdef VALIDATE_PARMS
    if(!xxv_pcs_rx_ae_pcs_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_AE_PCS_CTL, reg_xxv_pcs_rx_ae_pcs_ctl);

    xxv_pcs_rx_ae_pcs_ctl->cfgminipg4 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_PCS_CTL, CFGMINIPG4, reg_xxv_pcs_rx_ae_pcs_ctl);
    xxv_pcs_rx_ae_pcs_ctl->cfg3badcwdisable = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_PCS_CTL, CFG3BADCWDISABLE, reg_xxv_pcs_rx_ae_pcs_ctl);
    xxv_pcs_rx_ae_pcs_ctl->cfgdiffdecode = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_PCS_CTL, CFGDIFFDECODE, reg_xxv_pcs_rx_ae_pcs_ctl);
    xxv_pcs_rx_ae_pcs_ctl->cfgrxpcsmode = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_PCS_CTL, CFGRXPCSMODE, reg_xxv_pcs_rx_ae_pcs_ctl);
    xxv_pcs_rx_ae_pcs_ctl->cfgpcsrx64b66bdecbypas = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_PCS_CTL, CFGPCSRX64B66BDECBYPAS, reg_xxv_pcs_rx_ae_pcs_ctl);
    xxv_pcs_rx_ae_pcs_ctl->cfgpcsrxdscrambypas = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_PCS_CTL, CFGPCSRXDSCRAMBYPAS, reg_xxv_pcs_rx_ae_pcs_ctl);
    xxv_pcs_rx_ae_pcs_ctl->cfgrs528decodedisable = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_PCS_CTL, CFGRS528DECODEDISABLE, reg_xxv_pcs_rx_ae_pcs_ctl);
    xxv_pcs_rx_ae_pcs_ctl->cfgtxrxloopback = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_PCS_CTL, CFGTXRXLOOPBACK, reg_xxv_pcs_rx_ae_pcs_ctl);
    xxv_pcs_rx_ae_pcs_ctl->cfglinebitswap = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_PCS_CTL, CFGLINEBITSWAP, reg_xxv_pcs_rx_ae_pcs_ctl);
    xxv_pcs_rx_ae_pcs_ctl->cfgbitswap = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_PCS_CTL, CFGBITSWAP, reg_xxv_pcs_rx_ae_pcs_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_sync_ctl_set(const wan_pcs0_xxv_pcs_rx_ae_sync_ctl *xxv_pcs_rx_ae_sync_ctl)
{
    uint32_t reg_xxv_pcs_rx_ae_sync_ctl=0;

#ifdef VALIDATE_PARMS
    if(!xxv_pcs_rx_ae_sync_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xxv_pcs_rx_ae_sync_ctl->cfgforcesyncpos >= _9BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_sync_ctl->cfgfastlock >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_sync_ctl->cfgrapidlock >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_sync_ctl->cfgforceresync >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_sync_ctl->cfgforcesync >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_rx_ae_sync_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_SYNC_CTL, CFGSYNCOUTCNT, reg_xxv_pcs_rx_ae_sync_ctl, xxv_pcs_rx_ae_sync_ctl->cfgsyncoutcnt);
    reg_xxv_pcs_rx_ae_sync_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_SYNC_CTL, CFGSYNCINCNT, reg_xxv_pcs_rx_ae_sync_ctl, xxv_pcs_rx_ae_sync_ctl->cfgsyncincnt);
    reg_xxv_pcs_rx_ae_sync_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_SYNC_CTL, CFGFORCESYNCPOS, reg_xxv_pcs_rx_ae_sync_ctl, xxv_pcs_rx_ae_sync_ctl->cfgforcesyncpos);
    reg_xxv_pcs_rx_ae_sync_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_SYNC_CTL, CFGFASTLOCK, reg_xxv_pcs_rx_ae_sync_ctl, xxv_pcs_rx_ae_sync_ctl->cfgfastlock);
    reg_xxv_pcs_rx_ae_sync_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_SYNC_CTL, CFGRAPIDLOCK, reg_xxv_pcs_rx_ae_sync_ctl, xxv_pcs_rx_ae_sync_ctl->cfgrapidlock);
    reg_xxv_pcs_rx_ae_sync_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_SYNC_CTL, CFGFORCERESYNC, reg_xxv_pcs_rx_ae_sync_ctl, xxv_pcs_rx_ae_sync_ctl->cfgforceresync);
    reg_xxv_pcs_rx_ae_sync_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_SYNC_CTL, CFGFORCESYNC, reg_xxv_pcs_rx_ae_sync_ctl, xxv_pcs_rx_ae_sync_ctl->cfgforcesync);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_AE_SYNC_CTL, reg_xxv_pcs_rx_ae_sync_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_sync_ctl_get(wan_pcs0_xxv_pcs_rx_ae_sync_ctl *xxv_pcs_rx_ae_sync_ctl)
{
    uint32_t reg_xxv_pcs_rx_ae_sync_ctl=0;

#ifdef VALIDATE_PARMS
    if(!xxv_pcs_rx_ae_sync_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_AE_SYNC_CTL, reg_xxv_pcs_rx_ae_sync_ctl);

    xxv_pcs_rx_ae_sync_ctl->cfgsyncoutcnt = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_SYNC_CTL, CFGSYNCOUTCNT, reg_xxv_pcs_rx_ae_sync_ctl);
    xxv_pcs_rx_ae_sync_ctl->cfgsyncincnt = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_SYNC_CTL, CFGSYNCINCNT, reg_xxv_pcs_rx_ae_sync_ctl);
    xxv_pcs_rx_ae_sync_ctl->cfgforcesyncpos = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_SYNC_CTL, CFGFORCESYNCPOS, reg_xxv_pcs_rx_ae_sync_ctl);
    xxv_pcs_rx_ae_sync_ctl->cfgfastlock = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_SYNC_CTL, CFGFASTLOCK, reg_xxv_pcs_rx_ae_sync_ctl);
    xxv_pcs_rx_ae_sync_ctl->cfgrapidlock = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_SYNC_CTL, CFGRAPIDLOCK, reg_xxv_pcs_rx_ae_sync_ctl);
    xxv_pcs_rx_ae_sync_ctl->cfgforceresync = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_SYNC_CTL, CFGFORCERESYNC, reg_xxv_pcs_rx_ae_sync_ctl);
    xxv_pcs_rx_ae_sync_ctl->cfgforcesync = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_SYNC_CTL, CFGFORCESYNC, reg_xxv_pcs_rx_ae_sync_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_sync_status_get(uint8_t *frmr66aligment, uint16_t *frmrrsaligment)
{
    uint32_t reg_xxv_pcs_rx_ae_sync_status=0;

#ifdef VALIDATE_PARMS
    if(!frmr66aligment || !frmrrsaligment)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_AE_SYNC_STATUS, reg_xxv_pcs_rx_ae_sync_status);

    *frmr66aligment = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_SYNC_STATUS, FRMR66ALIGMENT, reg_xxv_pcs_rx_ae_sync_status);
    *frmrrsaligment = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_SYNC_STATUS, FRMRRSALIGMENT, reg_xxv_pcs_rx_ae_sync_status);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_sym_alarm_set(bdmf_boolean cfgsermask, uint32_t cfgserthresh)
{
    uint32_t reg_xxv_pcs_rx_ae_fec_sym_alarm=0;

#ifdef VALIDATE_PARMS
    if((cfgsermask >= _1BITS_MAX_VAL_) ||
       (cfgserthresh >= _18BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_rx_ae_fec_sym_alarm = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_FEC_SYM_ALARM, CFGSERMASK, reg_xxv_pcs_rx_ae_fec_sym_alarm, cfgsermask);
    reg_xxv_pcs_rx_ae_fec_sym_alarm = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_FEC_SYM_ALARM, CFGSERTHRESH, reg_xxv_pcs_rx_ae_fec_sym_alarm, cfgserthresh);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_AE_FEC_SYM_ALARM, reg_xxv_pcs_rx_ae_fec_sym_alarm);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_sym_alarm_get(bdmf_boolean *cfgsermask, uint32_t *cfgserthresh)
{
    uint32_t reg_xxv_pcs_rx_ae_fec_sym_alarm=0;

#ifdef VALIDATE_PARMS
    if(!cfgsermask || !cfgserthresh)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_AE_FEC_SYM_ALARM, reg_xxv_pcs_rx_ae_fec_sym_alarm);

    *cfgsermask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_FEC_SYM_ALARM, CFGSERMASK, reg_xxv_pcs_rx_ae_fec_sym_alarm);
    *cfgserthresh = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_FEC_SYM_ALARM, CFGSERTHRESH, reg_xxv_pcs_rx_ae_fec_sym_alarm);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_sym_err_set(uint32_t fec_dec_sym_err_cnt)
{
    uint32_t reg_xxv_pcs_rx_ae_fec_sym_err=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_rx_ae_fec_sym_err = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_FEC_SYM_ERR, FEC_DEC_SYM_ERR_CNT, reg_xxv_pcs_rx_ae_fec_sym_err, fec_dec_sym_err_cnt);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_AE_FEC_SYM_ERR, reg_xxv_pcs_rx_ae_fec_sym_err);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_sym_err_get(uint32_t *fec_dec_sym_err_cnt)
{
    uint32_t reg_xxv_pcs_rx_ae_fec_sym_err=0;

#ifdef VALIDATE_PARMS
    if(!fec_dec_sym_err_cnt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_AE_FEC_SYM_ERR, reg_xxv_pcs_rx_ae_fec_sym_err);

    *fec_dec_sym_err_cnt = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_FEC_SYM_ERR, FEC_DEC_SYM_ERR_CNT, reg_xxv_pcs_rx_ae_fec_sym_err);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_bit_err_set(uint32_t fec_dec_bit_err_cnt)
{
    uint32_t reg_xxv_pcs_rx_ae_fec_bit_err=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_rx_ae_fec_bit_err = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_FEC_BIT_ERR, FEC_DEC_BIT_ERR_CNT, reg_xxv_pcs_rx_ae_fec_bit_err, fec_dec_bit_err_cnt);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_AE_FEC_BIT_ERR, reg_xxv_pcs_rx_ae_fec_bit_err);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_bit_err_get(uint32_t *fec_dec_bit_err_cnt)
{
    uint32_t reg_xxv_pcs_rx_ae_fec_bit_err=0;

#ifdef VALIDATE_PARMS
    if(!fec_dec_bit_err_cnt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_AE_FEC_BIT_ERR, reg_xxv_pcs_rx_ae_fec_bit_err);

    *fec_dec_bit_err_cnt = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_FEC_BIT_ERR, FEC_DEC_BIT_ERR_CNT, reg_xxv_pcs_rx_ae_fec_bit_err);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_unc_err_set(uint32_t fec_dec_unc_cw)
{
    uint32_t reg_xxv_pcs_rx_ae_fec_unc_err=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_rx_ae_fec_unc_err = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_FEC_UNC_ERR, FEC_DEC_UNC_CW, reg_xxv_pcs_rx_ae_fec_unc_err, fec_dec_unc_cw);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_AE_FEC_UNC_ERR, reg_xxv_pcs_rx_ae_fec_unc_err);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_unc_err_get(uint32_t *fec_dec_unc_cw)
{
    uint32_t reg_xxv_pcs_rx_ae_fec_unc_err=0;

#ifdef VALIDATE_PARMS
    if(!fec_dec_unc_cw)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_AE_FEC_UNC_ERR, reg_xxv_pcs_rx_ae_fec_unc_err);

    *fec_dec_unc_cw = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_FEC_UNC_ERR, FEC_DEC_UNC_CW, reg_xxv_pcs_rx_ae_fec_unc_err);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_cor_err_set(uint32_t fec_dec_cor_cw)
{
    uint32_t reg_xxv_pcs_rx_ae_fec_cor_err=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_rx_ae_fec_cor_err = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_FEC_COR_ERR, FEC_DEC_COR_CW, reg_xxv_pcs_rx_ae_fec_cor_err, fec_dec_cor_cw);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_AE_FEC_COR_ERR, reg_xxv_pcs_rx_ae_fec_cor_err);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_cor_err_get(uint32_t *fec_dec_cor_cw)
{
    uint32_t reg_xxv_pcs_rx_ae_fec_cor_err=0;

#ifdef VALIDATE_PARMS
    if(!fec_dec_cor_cw)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_AE_FEC_COR_ERR, reg_xxv_pcs_rx_ae_fec_cor_err);

    *fec_dec_cor_cw = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_FEC_COR_ERR, FEC_DEC_COR_CW, reg_xxv_pcs_rx_ae_fec_cor_err);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_decode_chk_set(const wan_pcs0_xxv_pcs_rx_ae_decode_chk *xxv_pcs_rx_ae_decode_chk)
{
    uint32_t reg_xxv_pcs_rx_ae_decode_chk=0;

#ifdef VALIDATE_PARMS
    if(!xxv_pcs_rx_ae_decode_chk)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xxv_pcs_rx_ae_decode_chk->cfgpcsrx64b66btdlay >= _2BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_decode_chk->cfgpcsrx64b66bsmask1 >= _2BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_decode_chk->cfgpcsrx64b66bsmask0 >= _2BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_rx_ae_decode_chk = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_DECODE_CHK, CFGPCSRX64B66BTDLAY, reg_xxv_pcs_rx_ae_decode_chk, xxv_pcs_rx_ae_decode_chk->cfgpcsrx64b66btdlay);
    reg_xxv_pcs_rx_ae_decode_chk = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_DECODE_CHK, CFGPCSRX64B66BTMASK1, reg_xxv_pcs_rx_ae_decode_chk, xxv_pcs_rx_ae_decode_chk->cfgpcsrx64b66btmask1);
    reg_xxv_pcs_rx_ae_decode_chk = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_DECODE_CHK, CFGPCSRX64B66BTMASK0, reg_xxv_pcs_rx_ae_decode_chk, xxv_pcs_rx_ae_decode_chk->cfgpcsrx64b66btmask0);
    reg_xxv_pcs_rx_ae_decode_chk = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_DECODE_CHK, CFGPCSRX64B66BSMASK1, reg_xxv_pcs_rx_ae_decode_chk, xxv_pcs_rx_ae_decode_chk->cfgpcsrx64b66bsmask1);
    reg_xxv_pcs_rx_ae_decode_chk = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_DECODE_CHK, CFGPCSRX64B66BSMASK0, reg_xxv_pcs_rx_ae_decode_chk, xxv_pcs_rx_ae_decode_chk->cfgpcsrx64b66bsmask0);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_AE_DECODE_CHK, reg_xxv_pcs_rx_ae_decode_chk);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_decode_chk_get(wan_pcs0_xxv_pcs_rx_ae_decode_chk *xxv_pcs_rx_ae_decode_chk)
{
    uint32_t reg_xxv_pcs_rx_ae_decode_chk=0;

#ifdef VALIDATE_PARMS
    if(!xxv_pcs_rx_ae_decode_chk)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_AE_DECODE_CHK, reg_xxv_pcs_rx_ae_decode_chk);

    xxv_pcs_rx_ae_decode_chk->cfgpcsrx64b66btdlay = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_DECODE_CHK, CFGPCSRX64B66BTDLAY, reg_xxv_pcs_rx_ae_decode_chk);
    xxv_pcs_rx_ae_decode_chk->cfgpcsrx64b66btmask1 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_DECODE_CHK, CFGPCSRX64B66BTMASK1, reg_xxv_pcs_rx_ae_decode_chk);
    xxv_pcs_rx_ae_decode_chk->cfgpcsrx64b66btmask0 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_DECODE_CHK, CFGPCSRX64B66BTMASK0, reg_xxv_pcs_rx_ae_decode_chk);
    xxv_pcs_rx_ae_decode_chk->cfgpcsrx64b66bsmask1 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_DECODE_CHK, CFGPCSRX64B66BSMASK1, reg_xxv_pcs_rx_ae_decode_chk);
    xxv_pcs_rx_ae_decode_chk->cfgpcsrx64b66bsmask0 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_DECODE_CHK, CFGPCSRX64B66BSMASK0, reg_xxv_pcs_rx_ae_decode_chk);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_interupt_set(const wan_pcs0_xxv_pcs_rx_ae_interupt *xxv_pcs_rx_ae_interupt)
{
    uint32_t reg_xxv_pcs_rx_ae_interupt=0;

#ifdef VALIDATE_PARMS
    if(!xxv_pcs_rx_ae_interupt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xxv_pcs_rx_ae_interupt->llssramsecflag >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_interupt->llsrxmsgoverflow >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_interupt->llsrxmsgnotempty >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_interupt->lowber >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_interupt->highber >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_interupt->intrsoutunderflow >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_interupt->intrsoutoverflow >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_interupt->intrsfrmrunderflow >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_interupt->intrsfrmroverflow >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_interupt->xxvpcsrx64b66bdeccwlk >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_interupt->xxvpcsrxtwostop >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_interupt->xxvpcsrxtwostart >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_interupt->xxvpcsrx64b66bipgdet >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_interupt->xxvpcsrx64b66bdecerr >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_interupt->ecc_err_ram >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_interupt->fec_error >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_interupt->frmr66unlocked >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_interupt->frmr66unlockededge >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_interupt->frmr66locked >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_interupt->frmr66lockededge >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_interupt->frmrrsoutunlock >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_interupt->frmrrsoutunlockedge >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_interupt->frmrrsoutlock >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_interupt->frmrrsoutlockedge >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_interupt->frmrrsinunlock >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_interupt->frmrrsinunlockedge >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_interupt->frmrrsinlock >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_interupt->frmrrsinlockedge >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_rx_ae_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, LLSSRAMSECFLAG, reg_xxv_pcs_rx_ae_interupt, xxv_pcs_rx_ae_interupt->llssramsecflag);
    reg_xxv_pcs_rx_ae_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, LLSRXMSGOVERFLOW, reg_xxv_pcs_rx_ae_interupt, xxv_pcs_rx_ae_interupt->llsrxmsgoverflow);
    reg_xxv_pcs_rx_ae_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, LLSRXMSGNOTEMPTY, reg_xxv_pcs_rx_ae_interupt, xxv_pcs_rx_ae_interupt->llsrxmsgnotempty);
    reg_xxv_pcs_rx_ae_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, LOWBER, reg_xxv_pcs_rx_ae_interupt, xxv_pcs_rx_ae_interupt->lowber);
    reg_xxv_pcs_rx_ae_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, HIGHBER, reg_xxv_pcs_rx_ae_interupt, xxv_pcs_rx_ae_interupt->highber);
    reg_xxv_pcs_rx_ae_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, INTRSOUTUNDERFLOW, reg_xxv_pcs_rx_ae_interupt, xxv_pcs_rx_ae_interupt->intrsoutunderflow);
    reg_xxv_pcs_rx_ae_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, INTRSOUTOVERFLOW, reg_xxv_pcs_rx_ae_interupt, xxv_pcs_rx_ae_interupt->intrsoutoverflow);
    reg_xxv_pcs_rx_ae_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, INTRSFRMRUNDERFLOW, reg_xxv_pcs_rx_ae_interupt, xxv_pcs_rx_ae_interupt->intrsfrmrunderflow);
    reg_xxv_pcs_rx_ae_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, INTRSFRMROVERFLOW, reg_xxv_pcs_rx_ae_interupt, xxv_pcs_rx_ae_interupt->intrsfrmroverflow);
    reg_xxv_pcs_rx_ae_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, XXVPCSRX64B66BDECCWLK, reg_xxv_pcs_rx_ae_interupt, xxv_pcs_rx_ae_interupt->xxvpcsrx64b66bdeccwlk);
    reg_xxv_pcs_rx_ae_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, XXVPCSRXTWOSTOP, reg_xxv_pcs_rx_ae_interupt, xxv_pcs_rx_ae_interupt->xxvpcsrxtwostop);
    reg_xxv_pcs_rx_ae_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, XXVPCSRXTWOSTART, reg_xxv_pcs_rx_ae_interupt, xxv_pcs_rx_ae_interupt->xxvpcsrxtwostart);
    reg_xxv_pcs_rx_ae_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, XXVPCSRX64B66BIPGDET, reg_xxv_pcs_rx_ae_interupt, xxv_pcs_rx_ae_interupt->xxvpcsrx64b66bipgdet);
    reg_xxv_pcs_rx_ae_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, XXVPCSRX64B66BDECERR, reg_xxv_pcs_rx_ae_interupt, xxv_pcs_rx_ae_interupt->xxvpcsrx64b66bdecerr);
    reg_xxv_pcs_rx_ae_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, ECC_ERR_RAM, reg_xxv_pcs_rx_ae_interupt, xxv_pcs_rx_ae_interupt->ecc_err_ram);
    reg_xxv_pcs_rx_ae_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, FEC_ERROR, reg_xxv_pcs_rx_ae_interupt, xxv_pcs_rx_ae_interupt->fec_error);
    reg_xxv_pcs_rx_ae_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, FRMR66UNLOCKED, reg_xxv_pcs_rx_ae_interupt, xxv_pcs_rx_ae_interupt->frmr66unlocked);
    reg_xxv_pcs_rx_ae_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, FRMR66UNLOCKEDEDGE, reg_xxv_pcs_rx_ae_interupt, xxv_pcs_rx_ae_interupt->frmr66unlockededge);
    reg_xxv_pcs_rx_ae_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, FRMR66LOCKED, reg_xxv_pcs_rx_ae_interupt, xxv_pcs_rx_ae_interupt->frmr66locked);
    reg_xxv_pcs_rx_ae_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, FRMR66LOCKEDEDGE, reg_xxv_pcs_rx_ae_interupt, xxv_pcs_rx_ae_interupt->frmr66lockededge);
    reg_xxv_pcs_rx_ae_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, FRMRRSOUTUNLOCK, reg_xxv_pcs_rx_ae_interupt, xxv_pcs_rx_ae_interupt->frmrrsoutunlock);
    reg_xxv_pcs_rx_ae_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, FRMRRSOUTUNLOCKEDGE, reg_xxv_pcs_rx_ae_interupt, xxv_pcs_rx_ae_interupt->frmrrsoutunlockedge);
    reg_xxv_pcs_rx_ae_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, FRMRRSOUTLOCK, reg_xxv_pcs_rx_ae_interupt, xxv_pcs_rx_ae_interupt->frmrrsoutlock);
    reg_xxv_pcs_rx_ae_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, FRMRRSOUTLOCKEDGE, reg_xxv_pcs_rx_ae_interupt, xxv_pcs_rx_ae_interupt->frmrrsoutlockedge);
    reg_xxv_pcs_rx_ae_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, FRMRRSINUNLOCK, reg_xxv_pcs_rx_ae_interupt, xxv_pcs_rx_ae_interupt->frmrrsinunlock);
    reg_xxv_pcs_rx_ae_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, FRMRRSINUNLOCKEDGE, reg_xxv_pcs_rx_ae_interupt, xxv_pcs_rx_ae_interupt->frmrrsinunlockedge);
    reg_xxv_pcs_rx_ae_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, FRMRRSINLOCK, reg_xxv_pcs_rx_ae_interupt, xxv_pcs_rx_ae_interupt->frmrrsinlock);
    reg_xxv_pcs_rx_ae_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, FRMRRSINLOCKEDGE, reg_xxv_pcs_rx_ae_interupt, xxv_pcs_rx_ae_interupt->frmrrsinlockedge);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, reg_xxv_pcs_rx_ae_interupt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_interupt_get(wan_pcs0_xxv_pcs_rx_ae_interupt *xxv_pcs_rx_ae_interupt)
{
    uint32_t reg_xxv_pcs_rx_ae_interupt=0;

#ifdef VALIDATE_PARMS
    if(!xxv_pcs_rx_ae_interupt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, reg_xxv_pcs_rx_ae_interupt);

    xxv_pcs_rx_ae_interupt->llssramsecflag = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, LLSSRAMSECFLAG, reg_xxv_pcs_rx_ae_interupt);
    xxv_pcs_rx_ae_interupt->llsrxmsgoverflow = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, LLSRXMSGOVERFLOW, reg_xxv_pcs_rx_ae_interupt);
    xxv_pcs_rx_ae_interupt->llsrxmsgnotempty = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, LLSRXMSGNOTEMPTY, reg_xxv_pcs_rx_ae_interupt);
    xxv_pcs_rx_ae_interupt->lowber = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, LOWBER, reg_xxv_pcs_rx_ae_interupt);
    xxv_pcs_rx_ae_interupt->highber = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, HIGHBER, reg_xxv_pcs_rx_ae_interupt);
    xxv_pcs_rx_ae_interupt->intrsoutunderflow = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, INTRSOUTUNDERFLOW, reg_xxv_pcs_rx_ae_interupt);
    xxv_pcs_rx_ae_interupt->intrsoutoverflow = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, INTRSOUTOVERFLOW, reg_xxv_pcs_rx_ae_interupt);
    xxv_pcs_rx_ae_interupt->intrsfrmrunderflow = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, INTRSFRMRUNDERFLOW, reg_xxv_pcs_rx_ae_interupt);
    xxv_pcs_rx_ae_interupt->intrsfrmroverflow = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, INTRSFRMROVERFLOW, reg_xxv_pcs_rx_ae_interupt);
    xxv_pcs_rx_ae_interupt->xxvpcsrx64b66bdeccwlk = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, XXVPCSRX64B66BDECCWLK, reg_xxv_pcs_rx_ae_interupt);
    xxv_pcs_rx_ae_interupt->xxvpcsrxtwostop = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, XXVPCSRXTWOSTOP, reg_xxv_pcs_rx_ae_interupt);
    xxv_pcs_rx_ae_interupt->xxvpcsrxtwostart = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, XXVPCSRXTWOSTART, reg_xxv_pcs_rx_ae_interupt);
    xxv_pcs_rx_ae_interupt->xxvpcsrx64b66bipgdet = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, XXVPCSRX64B66BIPGDET, reg_xxv_pcs_rx_ae_interupt);
    xxv_pcs_rx_ae_interupt->xxvpcsrx64b66bdecerr = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, XXVPCSRX64B66BDECERR, reg_xxv_pcs_rx_ae_interupt);
    xxv_pcs_rx_ae_interupt->ecc_err_ram = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, ECC_ERR_RAM, reg_xxv_pcs_rx_ae_interupt);
    xxv_pcs_rx_ae_interupt->fec_error = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, FEC_ERROR, reg_xxv_pcs_rx_ae_interupt);
    xxv_pcs_rx_ae_interupt->frmr66unlocked = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, FRMR66UNLOCKED, reg_xxv_pcs_rx_ae_interupt);
    xxv_pcs_rx_ae_interupt->frmr66unlockededge = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, FRMR66UNLOCKEDEDGE, reg_xxv_pcs_rx_ae_interupt);
    xxv_pcs_rx_ae_interupt->frmr66locked = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, FRMR66LOCKED, reg_xxv_pcs_rx_ae_interupt);
    xxv_pcs_rx_ae_interupt->frmr66lockededge = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, FRMR66LOCKEDEDGE, reg_xxv_pcs_rx_ae_interupt);
    xxv_pcs_rx_ae_interupt->frmrrsoutunlock = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, FRMRRSOUTUNLOCK, reg_xxv_pcs_rx_ae_interupt);
    xxv_pcs_rx_ae_interupt->frmrrsoutunlockedge = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, FRMRRSOUTUNLOCKEDGE, reg_xxv_pcs_rx_ae_interupt);
    xxv_pcs_rx_ae_interupt->frmrrsoutlock = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, FRMRRSOUTLOCK, reg_xxv_pcs_rx_ae_interupt);
    xxv_pcs_rx_ae_interupt->frmrrsoutlockedge = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, FRMRRSOUTLOCKEDGE, reg_xxv_pcs_rx_ae_interupt);
    xxv_pcs_rx_ae_interupt->frmrrsinunlock = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, FRMRRSINUNLOCK, reg_xxv_pcs_rx_ae_interupt);
    xxv_pcs_rx_ae_interupt->frmrrsinunlockedge = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, FRMRRSINUNLOCKEDGE, reg_xxv_pcs_rx_ae_interupt);
    xxv_pcs_rx_ae_interupt->frmrrsinlock = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, FRMRRSINLOCK, reg_xxv_pcs_rx_ae_interupt);
    xxv_pcs_rx_ae_interupt->frmrrsinlockedge = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INTERUPT, FRMRRSINLOCKEDGE, reg_xxv_pcs_rx_ae_interupt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_int_mask_set(const wan_pcs0_xxv_pcs_rx_ae_int_mask *xxv_pcs_rx_ae_int_mask)
{
    uint32_t reg_xxv_pcs_rx_ae_int_mask=0;

#ifdef VALIDATE_PARMS
    if(!xxv_pcs_rx_ae_int_mask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xxv_pcs_rx_ae_int_mask->llssramsecflagmask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_int_mask->llsrxmsgoverflowmask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_int_mask->llsrxmsgnotemptymask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_int_mask->lowbermask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_int_mask->highbermask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_int_mask->intrsoutunderflowmask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_int_mask->intrsoutoverflowmask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_int_mask->intrsfrmrunderflowmask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_int_mask->intrsfrmroverflowmask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_int_mask->xxvpcsrx64b66bdeccwlkmask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_int_mask->xxvpcsrxtwostopmask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_int_mask->xxvpcsrxtwostartmask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_int_mask->xxvpcsrx64b66bipgdetmask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_int_mask->xxvpcsrx64b66bdecerrmask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_int_mask->ecc_err_rammask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_int_mask->fec_errormask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_int_mask->frmr66unlockedmask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_int_mask->frmr66unlockededgemask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_int_mask->frmr66lockedmask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_int_mask->frmr66lockededgemask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_int_mask->frmrrsoutunlockmask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_int_mask->frmrrsoutunlockedgemask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_int_mask->frmrrsoutlockmask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_int_mask->frmrrsoutlockedgemask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_int_mask->frmrrsinunlockmask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_int_mask->frmrrsinunlockedgemask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_int_mask->frmrrsinlockmask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_ae_int_mask->frmrrsinlockedgemask >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_rx_ae_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, LLSSRAMSECFLAGMASK, reg_xxv_pcs_rx_ae_int_mask, xxv_pcs_rx_ae_int_mask->llssramsecflagmask);
    reg_xxv_pcs_rx_ae_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, LLSRXMSGOVERFLOWMASK, reg_xxv_pcs_rx_ae_int_mask, xxv_pcs_rx_ae_int_mask->llsrxmsgoverflowmask);
    reg_xxv_pcs_rx_ae_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, LLSRXMSGNOTEMPTYMASK, reg_xxv_pcs_rx_ae_int_mask, xxv_pcs_rx_ae_int_mask->llsrxmsgnotemptymask);
    reg_xxv_pcs_rx_ae_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, LOWBERMASK, reg_xxv_pcs_rx_ae_int_mask, xxv_pcs_rx_ae_int_mask->lowbermask);
    reg_xxv_pcs_rx_ae_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, HIGHBERMASK, reg_xxv_pcs_rx_ae_int_mask, xxv_pcs_rx_ae_int_mask->highbermask);
    reg_xxv_pcs_rx_ae_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, INTRSOUTUNDERFLOWMASK, reg_xxv_pcs_rx_ae_int_mask, xxv_pcs_rx_ae_int_mask->intrsoutunderflowmask);
    reg_xxv_pcs_rx_ae_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, INTRSOUTOVERFLOWMASK, reg_xxv_pcs_rx_ae_int_mask, xxv_pcs_rx_ae_int_mask->intrsoutoverflowmask);
    reg_xxv_pcs_rx_ae_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, INTRSFRMRUNDERFLOWMASK, reg_xxv_pcs_rx_ae_int_mask, xxv_pcs_rx_ae_int_mask->intrsfrmrunderflowmask);
    reg_xxv_pcs_rx_ae_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, INTRSFRMROVERFLOWMASK, reg_xxv_pcs_rx_ae_int_mask, xxv_pcs_rx_ae_int_mask->intrsfrmroverflowmask);
    reg_xxv_pcs_rx_ae_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, XXVPCSRX64B66BDECCWLKMASK, reg_xxv_pcs_rx_ae_int_mask, xxv_pcs_rx_ae_int_mask->xxvpcsrx64b66bdeccwlkmask);
    reg_xxv_pcs_rx_ae_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, XXVPCSRXTWOSTOPMASK, reg_xxv_pcs_rx_ae_int_mask, xxv_pcs_rx_ae_int_mask->xxvpcsrxtwostopmask);
    reg_xxv_pcs_rx_ae_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, XXVPCSRXTWOSTARTMASK, reg_xxv_pcs_rx_ae_int_mask, xxv_pcs_rx_ae_int_mask->xxvpcsrxtwostartmask);
    reg_xxv_pcs_rx_ae_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, XXVPCSRX64B66BIPGDETMASK, reg_xxv_pcs_rx_ae_int_mask, xxv_pcs_rx_ae_int_mask->xxvpcsrx64b66bipgdetmask);
    reg_xxv_pcs_rx_ae_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, XXVPCSRX64B66BDECERRMASK, reg_xxv_pcs_rx_ae_int_mask, xxv_pcs_rx_ae_int_mask->xxvpcsrx64b66bdecerrmask);
    reg_xxv_pcs_rx_ae_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, ECC_ERR_RAMMASK, reg_xxv_pcs_rx_ae_int_mask, xxv_pcs_rx_ae_int_mask->ecc_err_rammask);
    reg_xxv_pcs_rx_ae_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, FEC_ERRORMASK, reg_xxv_pcs_rx_ae_int_mask, xxv_pcs_rx_ae_int_mask->fec_errormask);
    reg_xxv_pcs_rx_ae_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, FRMR66UNLOCKEDMASK, reg_xxv_pcs_rx_ae_int_mask, xxv_pcs_rx_ae_int_mask->frmr66unlockedmask);
    reg_xxv_pcs_rx_ae_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, FRMR66UNLOCKEDEDGEMASK, reg_xxv_pcs_rx_ae_int_mask, xxv_pcs_rx_ae_int_mask->frmr66unlockededgemask);
    reg_xxv_pcs_rx_ae_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, FRMR66LOCKEDMASK, reg_xxv_pcs_rx_ae_int_mask, xxv_pcs_rx_ae_int_mask->frmr66lockedmask);
    reg_xxv_pcs_rx_ae_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, FRMR66LOCKEDEDGEMASK, reg_xxv_pcs_rx_ae_int_mask, xxv_pcs_rx_ae_int_mask->frmr66lockededgemask);
    reg_xxv_pcs_rx_ae_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, FRMRRSOUTUNLOCKMASK, reg_xxv_pcs_rx_ae_int_mask, xxv_pcs_rx_ae_int_mask->frmrrsoutunlockmask);
    reg_xxv_pcs_rx_ae_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, FRMRRSOUTUNLOCKEDGEMASK, reg_xxv_pcs_rx_ae_int_mask, xxv_pcs_rx_ae_int_mask->frmrrsoutunlockedgemask);
    reg_xxv_pcs_rx_ae_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, FRMRRSOUTLOCKMASK, reg_xxv_pcs_rx_ae_int_mask, xxv_pcs_rx_ae_int_mask->frmrrsoutlockmask);
    reg_xxv_pcs_rx_ae_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, FRMRRSOUTLOCKEDGEMASK, reg_xxv_pcs_rx_ae_int_mask, xxv_pcs_rx_ae_int_mask->frmrrsoutlockedgemask);
    reg_xxv_pcs_rx_ae_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, FRMRRSINUNLOCKMASK, reg_xxv_pcs_rx_ae_int_mask, xxv_pcs_rx_ae_int_mask->frmrrsinunlockmask);
    reg_xxv_pcs_rx_ae_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, FRMRRSINUNLOCKEDGEMASK, reg_xxv_pcs_rx_ae_int_mask, xxv_pcs_rx_ae_int_mask->frmrrsinunlockedgemask);
    reg_xxv_pcs_rx_ae_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, FRMRRSINLOCKMASK, reg_xxv_pcs_rx_ae_int_mask, xxv_pcs_rx_ae_int_mask->frmrrsinlockmask);
    reg_xxv_pcs_rx_ae_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, FRMRRSINLOCKEDGEMASK, reg_xxv_pcs_rx_ae_int_mask, xxv_pcs_rx_ae_int_mask->frmrrsinlockedgemask);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, reg_xxv_pcs_rx_ae_int_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_int_mask_get(wan_pcs0_xxv_pcs_rx_ae_int_mask *xxv_pcs_rx_ae_int_mask)
{
    uint32_t reg_xxv_pcs_rx_ae_int_mask=0;

#ifdef VALIDATE_PARMS
    if(!xxv_pcs_rx_ae_int_mask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, reg_xxv_pcs_rx_ae_int_mask);

    xxv_pcs_rx_ae_int_mask->llssramsecflagmask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, LLSSRAMSECFLAGMASK, reg_xxv_pcs_rx_ae_int_mask);
    xxv_pcs_rx_ae_int_mask->llsrxmsgoverflowmask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, LLSRXMSGOVERFLOWMASK, reg_xxv_pcs_rx_ae_int_mask);
    xxv_pcs_rx_ae_int_mask->llsrxmsgnotemptymask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, LLSRXMSGNOTEMPTYMASK, reg_xxv_pcs_rx_ae_int_mask);
    xxv_pcs_rx_ae_int_mask->lowbermask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, LOWBERMASK, reg_xxv_pcs_rx_ae_int_mask);
    xxv_pcs_rx_ae_int_mask->highbermask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, HIGHBERMASK, reg_xxv_pcs_rx_ae_int_mask);
    xxv_pcs_rx_ae_int_mask->intrsoutunderflowmask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, INTRSOUTUNDERFLOWMASK, reg_xxv_pcs_rx_ae_int_mask);
    xxv_pcs_rx_ae_int_mask->intrsoutoverflowmask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, INTRSOUTOVERFLOWMASK, reg_xxv_pcs_rx_ae_int_mask);
    xxv_pcs_rx_ae_int_mask->intrsfrmrunderflowmask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, INTRSFRMRUNDERFLOWMASK, reg_xxv_pcs_rx_ae_int_mask);
    xxv_pcs_rx_ae_int_mask->intrsfrmroverflowmask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, INTRSFRMROVERFLOWMASK, reg_xxv_pcs_rx_ae_int_mask);
    xxv_pcs_rx_ae_int_mask->xxvpcsrx64b66bdeccwlkmask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, XXVPCSRX64B66BDECCWLKMASK, reg_xxv_pcs_rx_ae_int_mask);
    xxv_pcs_rx_ae_int_mask->xxvpcsrxtwostopmask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, XXVPCSRXTWOSTOPMASK, reg_xxv_pcs_rx_ae_int_mask);
    xxv_pcs_rx_ae_int_mask->xxvpcsrxtwostartmask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, XXVPCSRXTWOSTARTMASK, reg_xxv_pcs_rx_ae_int_mask);
    xxv_pcs_rx_ae_int_mask->xxvpcsrx64b66bipgdetmask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, XXVPCSRX64B66BIPGDETMASK, reg_xxv_pcs_rx_ae_int_mask);
    xxv_pcs_rx_ae_int_mask->xxvpcsrx64b66bdecerrmask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, XXVPCSRX64B66BDECERRMASK, reg_xxv_pcs_rx_ae_int_mask);
    xxv_pcs_rx_ae_int_mask->ecc_err_rammask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, ECC_ERR_RAMMASK, reg_xxv_pcs_rx_ae_int_mask);
    xxv_pcs_rx_ae_int_mask->fec_errormask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, FEC_ERRORMASK, reg_xxv_pcs_rx_ae_int_mask);
    xxv_pcs_rx_ae_int_mask->frmr66unlockedmask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, FRMR66UNLOCKEDMASK, reg_xxv_pcs_rx_ae_int_mask);
    xxv_pcs_rx_ae_int_mask->frmr66unlockededgemask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, FRMR66UNLOCKEDEDGEMASK, reg_xxv_pcs_rx_ae_int_mask);
    xxv_pcs_rx_ae_int_mask->frmr66lockedmask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, FRMR66LOCKEDMASK, reg_xxv_pcs_rx_ae_int_mask);
    xxv_pcs_rx_ae_int_mask->frmr66lockededgemask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, FRMR66LOCKEDEDGEMASK, reg_xxv_pcs_rx_ae_int_mask);
    xxv_pcs_rx_ae_int_mask->frmrrsoutunlockmask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, FRMRRSOUTUNLOCKMASK, reg_xxv_pcs_rx_ae_int_mask);
    xxv_pcs_rx_ae_int_mask->frmrrsoutunlockedgemask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, FRMRRSOUTUNLOCKEDGEMASK, reg_xxv_pcs_rx_ae_int_mask);
    xxv_pcs_rx_ae_int_mask->frmrrsoutlockmask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, FRMRRSOUTLOCKMASK, reg_xxv_pcs_rx_ae_int_mask);
    xxv_pcs_rx_ae_int_mask->frmrrsoutlockedgemask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, FRMRRSOUTLOCKEDGEMASK, reg_xxv_pcs_rx_ae_int_mask);
    xxv_pcs_rx_ae_int_mask->frmrrsinunlockmask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, FRMRRSINUNLOCKMASK, reg_xxv_pcs_rx_ae_int_mask);
    xxv_pcs_rx_ae_int_mask->frmrrsinunlockedgemask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, FRMRRSINUNLOCKEDGEMASK, reg_xxv_pcs_rx_ae_int_mask);
    xxv_pcs_rx_ae_int_mask->frmrrsinlockmask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, FRMRRSINLOCKMASK, reg_xxv_pcs_rx_ae_int_mask);
    xxv_pcs_rx_ae_int_mask->frmrrsinlockedgemask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_AE_INT_MASK, FRMRRSINLOCKEDGEMASK, reg_xxv_pcs_rx_ae_int_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_interupt_set(const wan_pcs0_xxv_pcs_tx_interupt *xxv_pcs_tx_interupt)
{
    uint32_t reg_xxv_pcs_tx_interupt=0;

#ifdef VALIDATE_PARMS
    if(!xxv_pcs_tx_interupt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xxv_pcs_tx_interupt->int_ldpc_encoder >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_interupt->intparitymissalign >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_interupt->intdapagbunderflow >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_interupt->intdapagboverflow >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_interupt->intfecgbunderflow >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_interupt->intfecgboverflow >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_interupt->intoutlbgbunderflow >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_interupt->intoutlbgboverflow >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_interupt->intoutgbunderflow >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_interupt->intoutgboverflow >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_interupt->link_fault >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_interupt->int_xcode_4x66_1x257_invld_sh >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_interupt->laseroutdis >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_interupt->laseroutdisedge >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_interupt->laserouten >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_interupt->laseroutenedge >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_tx_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, INT_LDPC_ENCODER, reg_xxv_pcs_tx_interupt, xxv_pcs_tx_interupt->int_ldpc_encoder);
    reg_xxv_pcs_tx_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, INTPARITYMISSALIGN, reg_xxv_pcs_tx_interupt, xxv_pcs_tx_interupt->intparitymissalign);
    reg_xxv_pcs_tx_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, INTDAPAGBUNDERFLOW, reg_xxv_pcs_tx_interupt, xxv_pcs_tx_interupt->intdapagbunderflow);
    reg_xxv_pcs_tx_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, INTDAPAGBOVERFLOW, reg_xxv_pcs_tx_interupt, xxv_pcs_tx_interupt->intdapagboverflow);
    reg_xxv_pcs_tx_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, INTFECGBUNDERFLOW, reg_xxv_pcs_tx_interupt, xxv_pcs_tx_interupt->intfecgbunderflow);
    reg_xxv_pcs_tx_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, INTFECGBOVERFLOW, reg_xxv_pcs_tx_interupt, xxv_pcs_tx_interupt->intfecgboverflow);
    reg_xxv_pcs_tx_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, INTOUTLBGBUNDERFLOW, reg_xxv_pcs_tx_interupt, xxv_pcs_tx_interupt->intoutlbgbunderflow);
    reg_xxv_pcs_tx_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, INTOUTLBGBOVERFLOW, reg_xxv_pcs_tx_interupt, xxv_pcs_tx_interupt->intoutlbgboverflow);
    reg_xxv_pcs_tx_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, INTOUTGBUNDERFLOW, reg_xxv_pcs_tx_interupt, xxv_pcs_tx_interupt->intoutgbunderflow);
    reg_xxv_pcs_tx_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, INTOUTGBOVERFLOW, reg_xxv_pcs_tx_interupt, xxv_pcs_tx_interupt->intoutgboverflow);
    reg_xxv_pcs_tx_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, LINK_FAULT, reg_xxv_pcs_tx_interupt, xxv_pcs_tx_interupt->link_fault);
    reg_xxv_pcs_tx_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, INT_XCODE_4X66_1X257_INVLD_SH, reg_xxv_pcs_tx_interupt, xxv_pcs_tx_interupt->int_xcode_4x66_1x257_invld_sh);
    reg_xxv_pcs_tx_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, LASEROUTDIS, reg_xxv_pcs_tx_interupt, xxv_pcs_tx_interupt->laseroutdis);
    reg_xxv_pcs_tx_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, LASEROUTDISEDGE, reg_xxv_pcs_tx_interupt, xxv_pcs_tx_interupt->laseroutdisedge);
    reg_xxv_pcs_tx_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, LASEROUTEN, reg_xxv_pcs_tx_interupt, xxv_pcs_tx_interupt->laserouten);
    reg_xxv_pcs_tx_interupt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, LASEROUTENEDGE, reg_xxv_pcs_tx_interupt, xxv_pcs_tx_interupt->laseroutenedge);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, reg_xxv_pcs_tx_interupt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_interupt_get(wan_pcs0_xxv_pcs_tx_interupt *xxv_pcs_tx_interupt)
{
    uint32_t reg_xxv_pcs_tx_interupt=0;

#ifdef VALIDATE_PARMS
    if(!xxv_pcs_tx_interupt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, reg_xxv_pcs_tx_interupt);

    xxv_pcs_tx_interupt->int_ldpc_encoder = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, INT_LDPC_ENCODER, reg_xxv_pcs_tx_interupt);
    xxv_pcs_tx_interupt->intparitymissalign = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, INTPARITYMISSALIGN, reg_xxv_pcs_tx_interupt);
    xxv_pcs_tx_interupt->intdapagbunderflow = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, INTDAPAGBUNDERFLOW, reg_xxv_pcs_tx_interupt);
    xxv_pcs_tx_interupt->intdapagboverflow = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, INTDAPAGBOVERFLOW, reg_xxv_pcs_tx_interupt);
    xxv_pcs_tx_interupt->intfecgbunderflow = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, INTFECGBUNDERFLOW, reg_xxv_pcs_tx_interupt);
    xxv_pcs_tx_interupt->intfecgboverflow = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, INTFECGBOVERFLOW, reg_xxv_pcs_tx_interupt);
    xxv_pcs_tx_interupt->intoutlbgbunderflow = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, INTOUTLBGBUNDERFLOW, reg_xxv_pcs_tx_interupt);
    xxv_pcs_tx_interupt->intoutlbgboverflow = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, INTOUTLBGBOVERFLOW, reg_xxv_pcs_tx_interupt);
    xxv_pcs_tx_interupt->intoutgbunderflow = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, INTOUTGBUNDERFLOW, reg_xxv_pcs_tx_interupt);
    xxv_pcs_tx_interupt->intoutgboverflow = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, INTOUTGBOVERFLOW, reg_xxv_pcs_tx_interupt);
    xxv_pcs_tx_interupt->link_fault = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, LINK_FAULT, reg_xxv_pcs_tx_interupt);
    xxv_pcs_tx_interupt->int_xcode_4x66_1x257_invld_sh = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, INT_XCODE_4X66_1X257_INVLD_SH, reg_xxv_pcs_tx_interupt);
    xxv_pcs_tx_interupt->laseroutdis = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, LASEROUTDIS, reg_xxv_pcs_tx_interupt);
    xxv_pcs_tx_interupt->laseroutdisedge = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, LASEROUTDISEDGE, reg_xxv_pcs_tx_interupt);
    xxv_pcs_tx_interupt->laserouten = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, LASEROUTEN, reg_xxv_pcs_tx_interupt);
    xxv_pcs_tx_interupt->laseroutenedge = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INTERUPT, LASEROUTENEDGE, reg_xxv_pcs_tx_interupt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_int_mask_set(const wan_pcs0_xxv_pcs_tx_int_mask *xxv_pcs_tx_int_mask)
{
    uint32_t reg_xxv_pcs_tx_int_mask=0;

#ifdef VALIDATE_PARMS
    if(!xxv_pcs_tx_int_mask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xxv_pcs_tx_int_mask->int_ldpc_encoder_mask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_int_mask->intparitymissalignmask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_int_mask->intdapagbunderflowmask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_int_mask->intdapagboverflowmask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_int_mask->intfecgbunderflowmask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_int_mask->intfecgboverflowmask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_int_mask->intoutlbgbunderflowmask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_int_mask->intoutlbgboverflowmask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_int_mask->intoutgbunderflowmask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_int_mask->intoutgboverflowmask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_int_mask->link_faultmask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_int_mask->int_xcode_4x66_1x257_invld_shmask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_int_mask->laseroutdismask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_int_mask->laseroutdisedgemask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_int_mask->laseroutenmask >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_int_mask->laseroutenedgemask >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_tx_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, INT_LDPC_ENCODER_MASK, reg_xxv_pcs_tx_int_mask, xxv_pcs_tx_int_mask->int_ldpc_encoder_mask);
    reg_xxv_pcs_tx_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, INTPARITYMISSALIGNMASK, reg_xxv_pcs_tx_int_mask, xxv_pcs_tx_int_mask->intparitymissalignmask);
    reg_xxv_pcs_tx_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, INTDAPAGBUNDERFLOWMASK, reg_xxv_pcs_tx_int_mask, xxv_pcs_tx_int_mask->intdapagbunderflowmask);
    reg_xxv_pcs_tx_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, INTDAPAGBOVERFLOWMASK, reg_xxv_pcs_tx_int_mask, xxv_pcs_tx_int_mask->intdapagboverflowmask);
    reg_xxv_pcs_tx_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, INTFECGBUNDERFLOWMASK, reg_xxv_pcs_tx_int_mask, xxv_pcs_tx_int_mask->intfecgbunderflowmask);
    reg_xxv_pcs_tx_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, INTFECGBOVERFLOWMASK, reg_xxv_pcs_tx_int_mask, xxv_pcs_tx_int_mask->intfecgboverflowmask);
    reg_xxv_pcs_tx_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, INTOUTLBGBUNDERFLOWMASK, reg_xxv_pcs_tx_int_mask, xxv_pcs_tx_int_mask->intoutlbgbunderflowmask);
    reg_xxv_pcs_tx_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, INTOUTLBGBOVERFLOWMASK, reg_xxv_pcs_tx_int_mask, xxv_pcs_tx_int_mask->intoutlbgboverflowmask);
    reg_xxv_pcs_tx_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, INTOUTGBUNDERFLOWMASK, reg_xxv_pcs_tx_int_mask, xxv_pcs_tx_int_mask->intoutgbunderflowmask);
    reg_xxv_pcs_tx_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, INTOUTGBOVERFLOWMASK, reg_xxv_pcs_tx_int_mask, xxv_pcs_tx_int_mask->intoutgboverflowmask);
    reg_xxv_pcs_tx_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, LINK_FAULTMASK, reg_xxv_pcs_tx_int_mask, xxv_pcs_tx_int_mask->link_faultmask);
    reg_xxv_pcs_tx_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, INT_XCODE_4X66_1X257_INVLD_SHMASK, reg_xxv_pcs_tx_int_mask, xxv_pcs_tx_int_mask->int_xcode_4x66_1x257_invld_shmask);
    reg_xxv_pcs_tx_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, LASEROUTDISMASK, reg_xxv_pcs_tx_int_mask, xxv_pcs_tx_int_mask->laseroutdismask);
    reg_xxv_pcs_tx_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, LASEROUTDISEDGEMASK, reg_xxv_pcs_tx_int_mask, xxv_pcs_tx_int_mask->laseroutdisedgemask);
    reg_xxv_pcs_tx_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, LASEROUTENMASK, reg_xxv_pcs_tx_int_mask, xxv_pcs_tx_int_mask->laseroutenmask);
    reg_xxv_pcs_tx_int_mask = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, LASEROUTENEDGEMASK, reg_xxv_pcs_tx_int_mask, xxv_pcs_tx_int_mask->laseroutenedgemask);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, reg_xxv_pcs_tx_int_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_int_mask_get(wan_pcs0_xxv_pcs_tx_int_mask *xxv_pcs_tx_int_mask)
{
    uint32_t reg_xxv_pcs_tx_int_mask=0;

#ifdef VALIDATE_PARMS
    if(!xxv_pcs_tx_int_mask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, reg_xxv_pcs_tx_int_mask);

    xxv_pcs_tx_int_mask->int_ldpc_encoder_mask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, INT_LDPC_ENCODER_MASK, reg_xxv_pcs_tx_int_mask);
    xxv_pcs_tx_int_mask->intparitymissalignmask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, INTPARITYMISSALIGNMASK, reg_xxv_pcs_tx_int_mask);
    xxv_pcs_tx_int_mask->intdapagbunderflowmask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, INTDAPAGBUNDERFLOWMASK, reg_xxv_pcs_tx_int_mask);
    xxv_pcs_tx_int_mask->intdapagboverflowmask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, INTDAPAGBOVERFLOWMASK, reg_xxv_pcs_tx_int_mask);
    xxv_pcs_tx_int_mask->intfecgbunderflowmask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, INTFECGBUNDERFLOWMASK, reg_xxv_pcs_tx_int_mask);
    xxv_pcs_tx_int_mask->intfecgboverflowmask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, INTFECGBOVERFLOWMASK, reg_xxv_pcs_tx_int_mask);
    xxv_pcs_tx_int_mask->intoutlbgbunderflowmask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, INTOUTLBGBUNDERFLOWMASK, reg_xxv_pcs_tx_int_mask);
    xxv_pcs_tx_int_mask->intoutlbgboverflowmask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, INTOUTLBGBOVERFLOWMASK, reg_xxv_pcs_tx_int_mask);
    xxv_pcs_tx_int_mask->intoutgbunderflowmask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, INTOUTGBUNDERFLOWMASK, reg_xxv_pcs_tx_int_mask);
    xxv_pcs_tx_int_mask->intoutgboverflowmask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, INTOUTGBOVERFLOWMASK, reg_xxv_pcs_tx_int_mask);
    xxv_pcs_tx_int_mask->link_faultmask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, LINK_FAULTMASK, reg_xxv_pcs_tx_int_mask);
    xxv_pcs_tx_int_mask->int_xcode_4x66_1x257_invld_shmask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, INT_XCODE_4X66_1X257_INVLD_SHMASK, reg_xxv_pcs_tx_int_mask);
    xxv_pcs_tx_int_mask->laseroutdismask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, LASEROUTDISMASK, reg_xxv_pcs_tx_int_mask);
    xxv_pcs_tx_int_mask->laseroutdisedgemask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, LASEROUTDISEDGEMASK, reg_xxv_pcs_tx_int_mask);
    xxv_pcs_tx_int_mask->laseroutenmask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, LASEROUTENMASK, reg_xxv_pcs_tx_int_mask);
    xxv_pcs_tx_int_mask->laseroutenedgemask = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_INT_MASK, LASEROUTENEDGEMASK, reg_xxv_pcs_tx_int_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ctl_set(const wan_pcs0_xxv_pcs_tx_ctl *xxv_pcs_tx_ctl)
{
    uint32_t reg_xxv_pcs_tx_ctl=0;

#ifdef VALIDATE_PARMS
    if(!xxv_pcs_tx_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xxv_pcs_tx_ctl->cfgcl49orderdis >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_ctl->cfgldpcoutendianflip >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_ctl->cfgldpcinendianflip >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_ctl->cfgdiffencode >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_ctl->pcssm >= _5BITS_MAX_VAL_) ||
       (xxv_pcs_tx_ctl->cfgfullldpccw >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_ctl->cfgshortlaseron >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_ctl->cfgtxpcsmode >= _2BITS_MAX_VAL_) ||
       (xxv_pcs_tx_ctl->cfgenrmtfaultdet >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_ctl->cfglaseroff >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_ctl->cfglaseron >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_ctl->cfgrxtx64bloopback >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_ctl->cfgscrdisable >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_ctl->cfg10gup >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_ctl->cfgolt >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_tx_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_CTL, CFGBITALIGNOUT, reg_xxv_pcs_tx_ctl, xxv_pcs_tx_ctl->cfgbitalignout);
    reg_xxv_pcs_tx_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_CTL, CFGCL49ORDERDIS, reg_xxv_pcs_tx_ctl, xxv_pcs_tx_ctl->cfgcl49orderdis);
    reg_xxv_pcs_tx_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_CTL, CFGLDPCOUTENDIANFLIP, reg_xxv_pcs_tx_ctl, xxv_pcs_tx_ctl->cfgldpcoutendianflip);
    reg_xxv_pcs_tx_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_CTL, CFGLDPCINENDIANFLIP, reg_xxv_pcs_tx_ctl, xxv_pcs_tx_ctl->cfgldpcinendianflip);
    reg_xxv_pcs_tx_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_CTL, CFGDIFFENCODE, reg_xxv_pcs_tx_ctl, xxv_pcs_tx_ctl->cfgdiffencode);
    reg_xxv_pcs_tx_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_CTL, PCSSM, reg_xxv_pcs_tx_ctl, xxv_pcs_tx_ctl->pcssm);
    reg_xxv_pcs_tx_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_CTL, CFGFULLLDPCCW, reg_xxv_pcs_tx_ctl, xxv_pcs_tx_ctl->cfgfullldpccw);
    reg_xxv_pcs_tx_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_CTL, CFGSHORTLASERON, reg_xxv_pcs_tx_ctl, xxv_pcs_tx_ctl->cfgshortlaseron);
    reg_xxv_pcs_tx_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_CTL, CFGTXPCSMODE, reg_xxv_pcs_tx_ctl, xxv_pcs_tx_ctl->cfgtxpcsmode);
    reg_xxv_pcs_tx_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_CTL, CFGENRMTFAULTDET, reg_xxv_pcs_tx_ctl, xxv_pcs_tx_ctl->cfgenrmtfaultdet);
    reg_xxv_pcs_tx_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_CTL, CFGLASEROFF, reg_xxv_pcs_tx_ctl, xxv_pcs_tx_ctl->cfglaseroff);
    reg_xxv_pcs_tx_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_CTL, CFGLASERON, reg_xxv_pcs_tx_ctl, xxv_pcs_tx_ctl->cfglaseron);
    reg_xxv_pcs_tx_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_CTL, CFGRXTX64BLOOPBACK, reg_xxv_pcs_tx_ctl, xxv_pcs_tx_ctl->cfgrxtx64bloopback);
    reg_xxv_pcs_tx_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_CTL, CFGSCRDISABLE, reg_xxv_pcs_tx_ctl, xxv_pcs_tx_ctl->cfgscrdisable);
    reg_xxv_pcs_tx_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_CTL, CFG10GUP, reg_xxv_pcs_tx_ctl, xxv_pcs_tx_ctl->cfg10gup);
    reg_xxv_pcs_tx_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_CTL, CFGOLT, reg_xxv_pcs_tx_ctl, xxv_pcs_tx_ctl->cfgolt);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_CTL, reg_xxv_pcs_tx_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ctl_get(wan_pcs0_xxv_pcs_tx_ctl *xxv_pcs_tx_ctl)
{
    uint32_t reg_xxv_pcs_tx_ctl=0;

#ifdef VALIDATE_PARMS
    if(!xxv_pcs_tx_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_CTL, reg_xxv_pcs_tx_ctl);

    xxv_pcs_tx_ctl->cfgbitalignout = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_CTL, CFGBITALIGNOUT, reg_xxv_pcs_tx_ctl);
    xxv_pcs_tx_ctl->cfgcl49orderdis = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_CTL, CFGCL49ORDERDIS, reg_xxv_pcs_tx_ctl);
    xxv_pcs_tx_ctl->cfgldpcoutendianflip = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_CTL, CFGLDPCOUTENDIANFLIP, reg_xxv_pcs_tx_ctl);
    xxv_pcs_tx_ctl->cfgldpcinendianflip = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_CTL, CFGLDPCINENDIANFLIP, reg_xxv_pcs_tx_ctl);
    xxv_pcs_tx_ctl->cfgdiffencode = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_CTL, CFGDIFFENCODE, reg_xxv_pcs_tx_ctl);
    xxv_pcs_tx_ctl->pcssm = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_CTL, PCSSM, reg_xxv_pcs_tx_ctl);
    xxv_pcs_tx_ctl->cfgfullldpccw = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_CTL, CFGFULLLDPCCW, reg_xxv_pcs_tx_ctl);
    xxv_pcs_tx_ctl->cfgshortlaseron = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_CTL, CFGSHORTLASERON, reg_xxv_pcs_tx_ctl);
    xxv_pcs_tx_ctl->cfgtxpcsmode = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_CTL, CFGTXPCSMODE, reg_xxv_pcs_tx_ctl);
    xxv_pcs_tx_ctl->cfgenrmtfaultdet = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_CTL, CFGENRMTFAULTDET, reg_xxv_pcs_tx_ctl);
    xxv_pcs_tx_ctl->cfglaseroff = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_CTL, CFGLASEROFF, reg_xxv_pcs_tx_ctl);
    xxv_pcs_tx_ctl->cfglaseron = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_CTL, CFGLASERON, reg_xxv_pcs_tx_ctl);
    xxv_pcs_tx_ctl->cfgrxtx64bloopback = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_CTL, CFGRXTX64BLOOPBACK, reg_xxv_pcs_tx_ctl);
    xxv_pcs_tx_ctl->cfgscrdisable = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_CTL, CFGSCRDISABLE, reg_xxv_pcs_tx_ctl);
    xxv_pcs_tx_ctl->cfg10gup = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_CTL, CFG10GUP, reg_xxv_pcs_tx_ctl);
    xxv_pcs_tx_ctl->cfgolt = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_CTL, CFGOLT, reg_xxv_pcs_tx_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ctl_2_set(bdmf_boolean cfglegacysob, uint16_t cfgoutlatency, uint16_t cfginlatency)
{
    uint32_t reg_xxv_pcs_tx_ctl_2=0;

#ifdef VALIDATE_PARMS
    if((cfglegacysob >= _1BITS_MAX_VAL_) ||
       (cfgoutlatency >= _10BITS_MAX_VAL_) ||
       (cfginlatency >= _10BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_tx_ctl_2 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_CTL_2, CFGLEGACYSOB, reg_xxv_pcs_tx_ctl_2, cfglegacysob);
    reg_xxv_pcs_tx_ctl_2 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_CTL_2, CFGOUTLATENCY, reg_xxv_pcs_tx_ctl_2, cfgoutlatency);
    reg_xxv_pcs_tx_ctl_2 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_CTL_2, CFGINLATENCY, reg_xxv_pcs_tx_ctl_2, cfginlatency);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_CTL_2, reg_xxv_pcs_tx_ctl_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ctl_2_get(bdmf_boolean *cfglegacysob, uint16_t *cfgoutlatency, uint16_t *cfginlatency)
{
    uint32_t reg_xxv_pcs_tx_ctl_2=0;

#ifdef VALIDATE_PARMS
    if(!cfglegacysob || !cfgoutlatency || !cfginlatency)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_CTL_2, reg_xxv_pcs_tx_ctl_2);

    *cfglegacysob = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_CTL_2, CFGLEGACYSOB, reg_xxv_pcs_tx_ctl_2);
    *cfgoutlatency = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_CTL_2, CFGOUTLATENCY, reg_xxv_pcs_tx_ctl_2);
    *cfginlatency = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_CTL_2, CFGINLATENCY, reg_xxv_pcs_tx_ctl_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_frame_set(bdmf_boolean cfgldpcfrmhdrinv, uint16_t cfgldpcfrmhdr)
{
    uint32_t reg_xxv_pcs_tx_frame=0;

#ifdef VALIDATE_PARMS
    if((cfgldpcfrmhdrinv >= _1BITS_MAX_VAL_) ||
       (cfgldpcfrmhdr >= _10BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_tx_frame = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_FRAME, CFGLDPCFRMHDRINV, reg_xxv_pcs_tx_frame, cfgldpcfrmhdrinv);
    reg_xxv_pcs_tx_frame = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_FRAME, CFGLDPCFRMHDR, reg_xxv_pcs_tx_frame, cfgldpcfrmhdr);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_FRAME, reg_xxv_pcs_tx_frame);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_frame_get(bdmf_boolean *cfgldpcfrmhdrinv, uint16_t *cfgldpcfrmhdr)
{
    uint32_t reg_xxv_pcs_tx_frame=0;

#ifdef VALIDATE_PARMS
    if(!cfgldpcfrmhdrinv || !cfgldpcfrmhdr)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_FRAME, reg_xxv_pcs_tx_frame);

    *cfgldpcfrmhdrinv = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_FRAME, CFGLDPCFRMHDRINV, reg_xxv_pcs_tx_frame);
    *cfgldpcfrmhdr = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_FRAME, CFGLDPCFRMHDR, reg_xxv_pcs_tx_frame);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_laser_delay_set(uint16_t cfglaseroffdly, uint16_t cfglaserondly)
{
    uint32_t reg_xxv_pcs_tx_laser_delay=0;

#ifdef VALIDATE_PARMS
    if((cfglaseroffdly >= _11BITS_MAX_VAL_) ||
       (cfglaserondly >= _11BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_tx_laser_delay = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_LASER_DELAY, CFGLASEROFFDLY, reg_xxv_pcs_tx_laser_delay, cfglaseroffdly);
    reg_xxv_pcs_tx_laser_delay = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_LASER_DELAY, CFGLASERONDLY, reg_xxv_pcs_tx_laser_delay, cfglaserondly);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_LASER_DELAY, reg_xxv_pcs_tx_laser_delay);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_laser_delay_get(uint16_t *cfglaseroffdly, uint16_t *cfglaserondly)
{
    uint32_t reg_xxv_pcs_tx_laser_delay=0;

#ifdef VALIDATE_PARMS
    if(!cfglaseroffdly || !cfglaserondly)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_LASER_DELAY, reg_xxv_pcs_tx_laser_delay);

    *cfglaseroffdly = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_LASER_DELAY, CFGLASEROFFDLY, reg_xxv_pcs_tx_laser_delay);
    *cfglaserondly = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_LASER_DELAY, CFGLASERONDLY, reg_xxv_pcs_tx_laser_delay);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_1_set(uint32_t cfgtxbiterrormask_1)
{
    uint32_t reg_xxv_pcs_tx_ber_inject_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_ber_inject_1 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_BER_INJECT_1, CFGTXBITERRORMASK_1, reg_xxv_pcs_tx_ber_inject_1, cfgtxbiterrormask_1);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_BER_INJECT_1, reg_xxv_pcs_tx_ber_inject_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_1_get(uint32_t *cfgtxbiterrormask_1)
{
    uint32_t reg_xxv_pcs_tx_ber_inject_1=0;

#ifdef VALIDATE_PARMS
    if(!cfgtxbiterrormask_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_BER_INJECT_1, reg_xxv_pcs_tx_ber_inject_1);

    *cfgtxbiterrormask_1 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_BER_INJECT_1, CFGTXBITERRORMASK_1, reg_xxv_pcs_tx_ber_inject_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_2_set(uint32_t cfgtxbiterrormask_2)
{
    uint32_t reg_xxv_pcs_tx_ber_inject_2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_ber_inject_2 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_BER_INJECT_2, CFGTXBITERRORMASK_2, reg_xxv_pcs_tx_ber_inject_2, cfgtxbiterrormask_2);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_BER_INJECT_2, reg_xxv_pcs_tx_ber_inject_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_2_get(uint32_t *cfgtxbiterrormask_2)
{
    uint32_t reg_xxv_pcs_tx_ber_inject_2=0;

#ifdef VALIDATE_PARMS
    if(!cfgtxbiterrormask_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_BER_INJECT_2, reg_xxv_pcs_tx_ber_inject_2);

    *cfgtxbiterrormask_2 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_BER_INJECT_2, CFGTXBITERRORMASK_2, reg_xxv_pcs_tx_ber_inject_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_3_set(uint16_t cfgtxbiterroroffset, uint8_t cfgtxbiterrormask_3)
{
    uint32_t reg_xxv_pcs_tx_ber_inject_3=0;

#ifdef VALIDATE_PARMS
    if((cfgtxbiterroroffset >= _12BITS_MAX_VAL_) ||
       (cfgtxbiterrormask_3 >= _2BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_tx_ber_inject_3 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_BER_INJECT_3, CFGTXBITERROROFFSET, reg_xxv_pcs_tx_ber_inject_3, cfgtxbiterroroffset);
    reg_xxv_pcs_tx_ber_inject_3 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_BER_INJECT_3, CFGTXBITERRORMASK_3, reg_xxv_pcs_tx_ber_inject_3, cfgtxbiterrormask_3);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_BER_INJECT_3, reg_xxv_pcs_tx_ber_inject_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_3_get(uint16_t *cfgtxbiterroroffset, uint8_t *cfgtxbiterrormask_3)
{
    uint32_t reg_xxv_pcs_tx_ber_inject_3=0;

#ifdef VALIDATE_PARMS
    if(!cfgtxbiterroroffset || !cfgtxbiterrormask_3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_BER_INJECT_3, reg_xxv_pcs_tx_ber_inject_3);

    *cfgtxbiterroroffset = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_BER_INJECT_3, CFGTXBITERROROFFSET, reg_xxv_pcs_tx_ber_inject_3);
    *cfgtxbiterrormask_3 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_BER_INJECT_3, CFGTXBITERRORMASK_3, reg_xxv_pcs_tx_ber_inject_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_4_set(uint32_t cfgtxbiterrorrate)
{
    uint32_t reg_xxv_pcs_tx_ber_inject_4=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_ber_inject_4 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_BER_INJECT_4, CFGTXBITERRORRATE, reg_xxv_pcs_tx_ber_inject_4, cfgtxbiterrorrate);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_BER_INJECT_4, reg_xxv_pcs_tx_ber_inject_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_4_get(uint32_t *cfgtxbiterrorrate)
{
    uint32_t reg_xxv_pcs_tx_ber_inject_4=0;

#ifdef VALIDATE_PARMS
    if(!cfgtxbiterrorrate)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_BER_INJECT_4, reg_xxv_pcs_tx_ber_inject_4);

    *cfgtxbiterrorrate = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_BER_INJECT_4, CFGTXBITERRORRATE, reg_xxv_pcs_tx_ber_inject_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sync_cnt_set(uint16_t cfgsp2cnt, uint16_t cfgsp1cnt)
{
    uint32_t reg_xxv_pcs_tx_sync_cnt=0;

#ifdef VALIDATE_PARMS
    if((cfgsp2cnt >= _14BITS_MAX_VAL_) ||
       (cfgsp1cnt >= _14BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_tx_sync_cnt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_SYNC_CNT, CFGSP2CNT, reg_xxv_pcs_tx_sync_cnt, cfgsp2cnt);
    reg_xxv_pcs_tx_sync_cnt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_SYNC_CNT, CFGSP1CNT, reg_xxv_pcs_tx_sync_cnt, cfgsp1cnt);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_SYNC_CNT, reg_xxv_pcs_tx_sync_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sync_cnt_get(uint16_t *cfgsp2cnt, uint16_t *cfgsp1cnt)
{
    uint32_t reg_xxv_pcs_tx_sync_cnt=0;

#ifdef VALIDATE_PARMS
    if(!cfgsp2cnt || !cfgsp1cnt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_SYNC_CNT, reg_xxv_pcs_tx_sync_cnt);

    *cfgsp2cnt = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_SYNC_CNT, CFGSP2CNT, reg_xxv_pcs_tx_sync_cnt);
    *cfgsp1cnt = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_SYNC_CNT, CFGSP1CNT, reg_xxv_pcs_tx_sync_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_cnt_set(uint16_t cfgebdcnt, uint16_t cfgsp3cnt)
{
    uint32_t reg_xxv_pcs_tx_bd_cnt=0;

#ifdef VALIDATE_PARMS
    if((cfgebdcnt >= _14BITS_MAX_VAL_) ||
       (cfgsp3cnt >= _14BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_tx_bd_cnt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_BD_CNT, CFGEBDCNT, reg_xxv_pcs_tx_bd_cnt, cfgebdcnt);
    reg_xxv_pcs_tx_bd_cnt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_BD_CNT, CFGSP3CNT, reg_xxv_pcs_tx_bd_cnt, cfgsp3cnt);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_BD_CNT, reg_xxv_pcs_tx_bd_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_cnt_get(uint16_t *cfgebdcnt, uint16_t *cfgsp3cnt)
{
    uint32_t reg_xxv_pcs_tx_bd_cnt=0;

#ifdef VALIDATE_PARMS
    if(!cfgebdcnt || !cfgsp3cnt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_BD_CNT, reg_xxv_pcs_tx_bd_cnt);

    *cfgebdcnt = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_BD_CNT, CFGEBDCNT, reg_xxv_pcs_tx_bd_cnt);
    *cfgsp3cnt = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_BD_CNT, CFGSP3CNT, reg_xxv_pcs_tx_bd_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_1_set(uint32_t cfgsp1_1)
{
    uint32_t reg_xxv_pcs_tx_sp1_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_sp1_1 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_SP1_1, CFGSP1_1, reg_xxv_pcs_tx_sp1_1, cfgsp1_1);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_SP1_1, reg_xxv_pcs_tx_sp1_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_1_get(uint32_t *cfgsp1_1)
{
    uint32_t reg_xxv_pcs_tx_sp1_1=0;

#ifdef VALIDATE_PARMS
    if(!cfgsp1_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_SP1_1, reg_xxv_pcs_tx_sp1_1);

    *cfgsp1_1 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_SP1_1, CFGSP1_1, reg_xxv_pcs_tx_sp1_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_2_set(uint32_t cfgsp1_2)
{
    uint32_t reg_xxv_pcs_tx_sp1_2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_sp1_2 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_SP1_2, CFGSP1_2, reg_xxv_pcs_tx_sp1_2, cfgsp1_2);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_SP1_2, reg_xxv_pcs_tx_sp1_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_2_get(uint32_t *cfgsp1_2)
{
    uint32_t reg_xxv_pcs_tx_sp1_2=0;

#ifdef VALIDATE_PARMS
    if(!cfgsp1_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_SP1_2, reg_xxv_pcs_tx_sp1_2);

    *cfgsp1_2 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_SP1_2, CFGSP1_2, reg_xxv_pcs_tx_sp1_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_3_set(uint32_t cfgsp1_3)
{
    uint32_t reg_xxv_pcs_tx_sp1_3=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_sp1_3 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_SP1_3, CFGSP1_3, reg_xxv_pcs_tx_sp1_3, cfgsp1_3);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_SP1_3, reg_xxv_pcs_tx_sp1_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_3_get(uint32_t *cfgsp1_3)
{
    uint32_t reg_xxv_pcs_tx_sp1_3=0;

#ifdef VALIDATE_PARMS
    if(!cfgsp1_3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_SP1_3, reg_xxv_pcs_tx_sp1_3);

    *cfgsp1_3 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_SP1_3, CFGSP1_3, reg_xxv_pcs_tx_sp1_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_4_set(uint32_t cfgsp1_4)
{
    uint32_t reg_xxv_pcs_tx_sp1_4=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_sp1_4 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_SP1_4, CFGSP1_4, reg_xxv_pcs_tx_sp1_4, cfgsp1_4);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_SP1_4, reg_xxv_pcs_tx_sp1_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_4_get(uint32_t *cfgsp1_4)
{
    uint32_t reg_xxv_pcs_tx_sp1_4=0;

#ifdef VALIDATE_PARMS
    if(!cfgsp1_4)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_SP1_4, reg_xxv_pcs_tx_sp1_4);

    *cfgsp1_4 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_SP1_4, CFGSP1_4, reg_xxv_pcs_tx_sp1_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_5_set(uint32_t cfgsp1_5)
{
    uint32_t reg_xxv_pcs_tx_sp1_5=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_sp1_5 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_SP1_5, CFGSP1_5, reg_xxv_pcs_tx_sp1_5, cfgsp1_5);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_SP1_5, reg_xxv_pcs_tx_sp1_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_5_get(uint32_t *cfgsp1_5)
{
    uint32_t reg_xxv_pcs_tx_sp1_5=0;

#ifdef VALIDATE_PARMS
    if(!cfgsp1_5)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_SP1_5, reg_xxv_pcs_tx_sp1_5);

    *cfgsp1_5 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_SP1_5, CFGSP1_5, reg_xxv_pcs_tx_sp1_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_6_set(uint32_t cfgsp1_6)
{
    uint32_t reg_xxv_pcs_tx_sp1_6=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_sp1_6 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_SP1_6, CFGSP1_6, reg_xxv_pcs_tx_sp1_6, cfgsp1_6);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_SP1_6, reg_xxv_pcs_tx_sp1_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_6_get(uint32_t *cfgsp1_6)
{
    uint32_t reg_xxv_pcs_tx_sp1_6=0;

#ifdef VALIDATE_PARMS
    if(!cfgsp1_6)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_SP1_6, reg_xxv_pcs_tx_sp1_6);

    *cfgsp1_6 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_SP1_6, CFGSP1_6, reg_xxv_pcs_tx_sp1_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_7_set(uint32_t cfgsp1_7)
{
    uint32_t reg_xxv_pcs_tx_sp1_7=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_sp1_7 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_SP1_7, CFGSP1_7, reg_xxv_pcs_tx_sp1_7, cfgsp1_7);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_SP1_7, reg_xxv_pcs_tx_sp1_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_7_get(uint32_t *cfgsp1_7)
{
    uint32_t reg_xxv_pcs_tx_sp1_7=0;

#ifdef VALIDATE_PARMS
    if(!cfgsp1_7)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_SP1_7, reg_xxv_pcs_tx_sp1_7);

    *cfgsp1_7 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_SP1_7, CFGSP1_7, reg_xxv_pcs_tx_sp1_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_8_set(uint32_t cfgsp1_8)
{
    uint32_t reg_xxv_pcs_tx_sp1_8=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_sp1_8 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_SP1_8, CFGSP1_8, reg_xxv_pcs_tx_sp1_8, cfgsp1_8);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_SP1_8, reg_xxv_pcs_tx_sp1_8);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_8_get(uint32_t *cfgsp1_8)
{
    uint32_t reg_xxv_pcs_tx_sp1_8=0;

#ifdef VALIDATE_PARMS
    if(!cfgsp1_8)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_SP1_8, reg_xxv_pcs_tx_sp1_8);

    *cfgsp1_8 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_SP1_8, CFGSP1_8, reg_xxv_pcs_tx_sp1_8);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_9_set(bdmf_boolean cfgsp1_inv, bdmf_boolean cfgsp1_9)
{
    uint32_t reg_xxv_pcs_tx_sp1_9=0;

#ifdef VALIDATE_PARMS
    if((cfgsp1_inv >= _1BITS_MAX_VAL_) ||
       (cfgsp1_9 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_tx_sp1_9 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_SP1_9, CFGSP1_INV, reg_xxv_pcs_tx_sp1_9, cfgsp1_inv);
    reg_xxv_pcs_tx_sp1_9 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_SP1_9, CFGSP1_9, reg_xxv_pcs_tx_sp1_9, cfgsp1_9);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_SP1_9, reg_xxv_pcs_tx_sp1_9);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_9_get(bdmf_boolean *cfgsp1_inv, bdmf_boolean *cfgsp1_9)
{
    uint32_t reg_xxv_pcs_tx_sp1_9=0;

#ifdef VALIDATE_PARMS
    if(!cfgsp1_inv || !cfgsp1_9)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_SP1_9, reg_xxv_pcs_tx_sp1_9);

    *cfgsp1_inv = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_SP1_9, CFGSP1_INV, reg_xxv_pcs_tx_sp1_9);
    *cfgsp1_9 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_SP1_9, CFGSP1_9, reg_xxv_pcs_tx_sp1_9);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_1_set(uint32_t cfgsp2_1)
{
    uint32_t reg_xxv_pcs_tx_sp2_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_sp2_1 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_SP2_1, CFGSP2_1, reg_xxv_pcs_tx_sp2_1, cfgsp2_1);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_SP2_1, reg_xxv_pcs_tx_sp2_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_1_get(uint32_t *cfgsp2_1)
{
    uint32_t reg_xxv_pcs_tx_sp2_1=0;

#ifdef VALIDATE_PARMS
    if(!cfgsp2_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_SP2_1, reg_xxv_pcs_tx_sp2_1);

    *cfgsp2_1 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_SP2_1, CFGSP2_1, reg_xxv_pcs_tx_sp2_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_2_set(uint32_t cfgsp2_2)
{
    uint32_t reg_xxv_pcs_tx_sp2_2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_sp2_2 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_SP2_2, CFGSP2_2, reg_xxv_pcs_tx_sp2_2, cfgsp2_2);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_SP2_2, reg_xxv_pcs_tx_sp2_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_2_get(uint32_t *cfgsp2_2)
{
    uint32_t reg_xxv_pcs_tx_sp2_2=0;

#ifdef VALIDATE_PARMS
    if(!cfgsp2_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_SP2_2, reg_xxv_pcs_tx_sp2_2);

    *cfgsp2_2 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_SP2_2, CFGSP2_2, reg_xxv_pcs_tx_sp2_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_3_set(uint32_t cfgsp2_3)
{
    uint32_t reg_xxv_pcs_tx_sp2_3=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_sp2_3 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_SP2_3, CFGSP2_3, reg_xxv_pcs_tx_sp2_3, cfgsp2_3);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_SP2_3, reg_xxv_pcs_tx_sp2_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_3_get(uint32_t *cfgsp2_3)
{
    uint32_t reg_xxv_pcs_tx_sp2_3=0;

#ifdef VALIDATE_PARMS
    if(!cfgsp2_3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_SP2_3, reg_xxv_pcs_tx_sp2_3);

    *cfgsp2_3 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_SP2_3, CFGSP2_3, reg_xxv_pcs_tx_sp2_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_4_set(uint32_t cfgsp2_4)
{
    uint32_t reg_xxv_pcs_tx_sp2_4=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_sp2_4 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_SP2_4, CFGSP2_4, reg_xxv_pcs_tx_sp2_4, cfgsp2_4);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_SP2_4, reg_xxv_pcs_tx_sp2_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_4_get(uint32_t *cfgsp2_4)
{
    uint32_t reg_xxv_pcs_tx_sp2_4=0;

#ifdef VALIDATE_PARMS
    if(!cfgsp2_4)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_SP2_4, reg_xxv_pcs_tx_sp2_4);

    *cfgsp2_4 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_SP2_4, CFGSP2_4, reg_xxv_pcs_tx_sp2_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_5_set(uint32_t cfgsp2_5)
{
    uint32_t reg_xxv_pcs_tx_sp2_5=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_sp2_5 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_SP2_5, CFGSP2_5, reg_xxv_pcs_tx_sp2_5, cfgsp2_5);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_SP2_5, reg_xxv_pcs_tx_sp2_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_5_get(uint32_t *cfgsp2_5)
{
    uint32_t reg_xxv_pcs_tx_sp2_5=0;

#ifdef VALIDATE_PARMS
    if(!cfgsp2_5)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_SP2_5, reg_xxv_pcs_tx_sp2_5);

    *cfgsp2_5 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_SP2_5, CFGSP2_5, reg_xxv_pcs_tx_sp2_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_6_set(uint32_t cfgsp2_6)
{
    uint32_t reg_xxv_pcs_tx_sp2_6=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_sp2_6 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_SP2_6, CFGSP2_6, reg_xxv_pcs_tx_sp2_6, cfgsp2_6);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_SP2_6, reg_xxv_pcs_tx_sp2_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_6_get(uint32_t *cfgsp2_6)
{
    uint32_t reg_xxv_pcs_tx_sp2_6=0;

#ifdef VALIDATE_PARMS
    if(!cfgsp2_6)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_SP2_6, reg_xxv_pcs_tx_sp2_6);

    *cfgsp2_6 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_SP2_6, CFGSP2_6, reg_xxv_pcs_tx_sp2_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_7_set(uint32_t cfgsp2_7)
{
    uint32_t reg_xxv_pcs_tx_sp2_7=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_sp2_7 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_SP2_7, CFGSP2_7, reg_xxv_pcs_tx_sp2_7, cfgsp2_7);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_SP2_7, reg_xxv_pcs_tx_sp2_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_7_get(uint32_t *cfgsp2_7)
{
    uint32_t reg_xxv_pcs_tx_sp2_7=0;

#ifdef VALIDATE_PARMS
    if(!cfgsp2_7)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_SP2_7, reg_xxv_pcs_tx_sp2_7);

    *cfgsp2_7 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_SP2_7, CFGSP2_7, reg_xxv_pcs_tx_sp2_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_8_set(uint32_t cfgsp2_8)
{
    uint32_t reg_xxv_pcs_tx_sp2_8=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_sp2_8 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_SP2_8, CFGSP2_8, reg_xxv_pcs_tx_sp2_8, cfgsp2_8);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_SP2_8, reg_xxv_pcs_tx_sp2_8);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_8_get(uint32_t *cfgsp2_8)
{
    uint32_t reg_xxv_pcs_tx_sp2_8=0;

#ifdef VALIDATE_PARMS
    if(!cfgsp2_8)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_SP2_8, reg_xxv_pcs_tx_sp2_8);

    *cfgsp2_8 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_SP2_8, CFGSP2_8, reg_xxv_pcs_tx_sp2_8);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_9_set(bdmf_boolean cfgsp2_inv, bdmf_boolean cfgsp2_9)
{
    uint32_t reg_xxv_pcs_tx_sp2_9=0;

#ifdef VALIDATE_PARMS
    if((cfgsp2_inv >= _1BITS_MAX_VAL_) ||
       (cfgsp2_9 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_tx_sp2_9 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_SP2_9, CFGSP2_INV, reg_xxv_pcs_tx_sp2_9, cfgsp2_inv);
    reg_xxv_pcs_tx_sp2_9 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_SP2_9, CFGSP2_9, reg_xxv_pcs_tx_sp2_9, cfgsp2_9);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_SP2_9, reg_xxv_pcs_tx_sp2_9);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_9_get(bdmf_boolean *cfgsp2_inv, bdmf_boolean *cfgsp2_9)
{
    uint32_t reg_xxv_pcs_tx_sp2_9=0;

#ifdef VALIDATE_PARMS
    if(!cfgsp2_inv || !cfgsp2_9)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_SP2_9, reg_xxv_pcs_tx_sp2_9);

    *cfgsp2_inv = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_SP2_9, CFGSP2_INV, reg_xxv_pcs_tx_sp2_9);
    *cfgsp2_9 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_SP2_9, CFGSP2_9, reg_xxv_pcs_tx_sp2_9);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_1_set(uint32_t cfgbd_1)
{
    uint32_t reg_xxv_pcs_tx_bd_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_bd_1 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_BD_1, CFGBD_1, reg_xxv_pcs_tx_bd_1, cfgbd_1);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_BD_1, reg_xxv_pcs_tx_bd_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_1_get(uint32_t *cfgbd_1)
{
    uint32_t reg_xxv_pcs_tx_bd_1=0;

#ifdef VALIDATE_PARMS
    if(!cfgbd_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_BD_1, reg_xxv_pcs_tx_bd_1);

    *cfgbd_1 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_BD_1, CFGBD_1, reg_xxv_pcs_tx_bd_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_2_set(uint32_t cfgbd_2)
{
    uint32_t reg_xxv_pcs_tx_bd_2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_bd_2 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_BD_2, CFGBD_2, reg_xxv_pcs_tx_bd_2, cfgbd_2);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_BD_2, reg_xxv_pcs_tx_bd_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_2_get(uint32_t *cfgbd_2)
{
    uint32_t reg_xxv_pcs_tx_bd_2=0;

#ifdef VALIDATE_PARMS
    if(!cfgbd_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_BD_2, reg_xxv_pcs_tx_bd_2);

    *cfgbd_2 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_BD_2, CFGBD_2, reg_xxv_pcs_tx_bd_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_3_set(uint32_t cfgbd_3)
{
    uint32_t reg_xxv_pcs_tx_bd_3=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_bd_3 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_BD_3, CFGBD_3, reg_xxv_pcs_tx_bd_3, cfgbd_3);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_BD_3, reg_xxv_pcs_tx_bd_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_3_get(uint32_t *cfgbd_3)
{
    uint32_t reg_xxv_pcs_tx_bd_3=0;

#ifdef VALIDATE_PARMS
    if(!cfgbd_3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_BD_3, reg_xxv_pcs_tx_bd_3);

    *cfgbd_3 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_BD_3, CFGBD_3, reg_xxv_pcs_tx_bd_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_4_set(uint32_t cfgbd_4)
{
    uint32_t reg_xxv_pcs_tx_bd_4=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_bd_4 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_BD_4, CFGBD_4, reg_xxv_pcs_tx_bd_4, cfgbd_4);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_BD_4, reg_xxv_pcs_tx_bd_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_4_get(uint32_t *cfgbd_4)
{
    uint32_t reg_xxv_pcs_tx_bd_4=0;

#ifdef VALIDATE_PARMS
    if(!cfgbd_4)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_BD_4, reg_xxv_pcs_tx_bd_4);

    *cfgbd_4 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_BD_4, CFGBD_4, reg_xxv_pcs_tx_bd_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_5_set(uint32_t cfgbd_5)
{
    uint32_t reg_xxv_pcs_tx_bd_5=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_bd_5 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_BD_5, CFGBD_5, reg_xxv_pcs_tx_bd_5, cfgbd_5);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_BD_5, reg_xxv_pcs_tx_bd_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_5_get(uint32_t *cfgbd_5)
{
    uint32_t reg_xxv_pcs_tx_bd_5=0;

#ifdef VALIDATE_PARMS
    if(!cfgbd_5)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_BD_5, reg_xxv_pcs_tx_bd_5);

    *cfgbd_5 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_BD_5, CFGBD_5, reg_xxv_pcs_tx_bd_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_6_set(uint32_t cfgbd_6)
{
    uint32_t reg_xxv_pcs_tx_bd_6=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_bd_6 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_BD_6, CFGBD_6, reg_xxv_pcs_tx_bd_6, cfgbd_6);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_BD_6, reg_xxv_pcs_tx_bd_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_6_get(uint32_t *cfgbd_6)
{
    uint32_t reg_xxv_pcs_tx_bd_6=0;

#ifdef VALIDATE_PARMS
    if(!cfgbd_6)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_BD_6, reg_xxv_pcs_tx_bd_6);

    *cfgbd_6 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_BD_6, CFGBD_6, reg_xxv_pcs_tx_bd_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_7_set(uint32_t cfgbd_7)
{
    uint32_t reg_xxv_pcs_tx_bd_7=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_bd_7 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_BD_7, CFGBD_7, reg_xxv_pcs_tx_bd_7, cfgbd_7);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_BD_7, reg_xxv_pcs_tx_bd_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_7_get(uint32_t *cfgbd_7)
{
    uint32_t reg_xxv_pcs_tx_bd_7=0;

#ifdef VALIDATE_PARMS
    if(!cfgbd_7)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_BD_7, reg_xxv_pcs_tx_bd_7);

    *cfgbd_7 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_BD_7, CFGBD_7, reg_xxv_pcs_tx_bd_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_8_set(uint32_t cfgbd_8)
{
    uint32_t reg_xxv_pcs_tx_bd_8=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_bd_8 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_BD_8, CFGBD_8, reg_xxv_pcs_tx_bd_8, cfgbd_8);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_BD_8, reg_xxv_pcs_tx_bd_8);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_8_get(uint32_t *cfgbd_8)
{
    uint32_t reg_xxv_pcs_tx_bd_8=0;

#ifdef VALIDATE_PARMS
    if(!cfgbd_8)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_BD_8, reg_xxv_pcs_tx_bd_8);

    *cfgbd_8 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_BD_8, CFGBD_8, reg_xxv_pcs_tx_bd_8);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_9_set(bdmf_boolean cfgbd_inv, bdmf_boolean cfgbd_9)
{
    uint32_t reg_xxv_pcs_tx_bd_9=0;

#ifdef VALIDATE_PARMS
    if((cfgbd_inv >= _1BITS_MAX_VAL_) ||
       (cfgbd_9 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_tx_bd_9 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_BD_9, CFGBD_INV, reg_xxv_pcs_tx_bd_9, cfgbd_inv);
    reg_xxv_pcs_tx_bd_9 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_BD_9, CFGBD_9, reg_xxv_pcs_tx_bd_9, cfgbd_9);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_BD_9, reg_xxv_pcs_tx_bd_9);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_9_get(bdmf_boolean *cfgbd_inv, bdmf_boolean *cfgbd_9)
{
    uint32_t reg_xxv_pcs_tx_bd_9=0;

#ifdef VALIDATE_PARMS
    if(!cfgbd_inv || !cfgbd_9)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_BD_9, reg_xxv_pcs_tx_bd_9);

    *cfgbd_inv = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_BD_9, CFGBD_INV, reg_xxv_pcs_tx_bd_9);
    *cfgbd_9 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_BD_9, CFGBD_9, reg_xxv_pcs_tx_bd_9);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_1_set(uint32_t cfgebd_1)
{
    uint32_t reg_xxv_pcs_tx_ebd_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_ebd_1 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_EBD_1, CFGEBD_1, reg_xxv_pcs_tx_ebd_1, cfgebd_1);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_EBD_1, reg_xxv_pcs_tx_ebd_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_1_get(uint32_t *cfgebd_1)
{
    uint32_t reg_xxv_pcs_tx_ebd_1=0;

#ifdef VALIDATE_PARMS
    if(!cfgebd_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_EBD_1, reg_xxv_pcs_tx_ebd_1);

    *cfgebd_1 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_EBD_1, CFGEBD_1, reg_xxv_pcs_tx_ebd_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_2_set(uint32_t cfgebd_2)
{
    uint32_t reg_xxv_pcs_tx_ebd_2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_ebd_2 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_EBD_2, CFGEBD_2, reg_xxv_pcs_tx_ebd_2, cfgebd_2);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_EBD_2, reg_xxv_pcs_tx_ebd_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_2_get(uint32_t *cfgebd_2)
{
    uint32_t reg_xxv_pcs_tx_ebd_2=0;

#ifdef VALIDATE_PARMS
    if(!cfgebd_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_EBD_2, reg_xxv_pcs_tx_ebd_2);

    *cfgebd_2 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_EBD_2, CFGEBD_2, reg_xxv_pcs_tx_ebd_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_3_set(uint32_t cfgebd_3)
{
    uint32_t reg_xxv_pcs_tx_ebd_3=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_ebd_3 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_EBD_3, CFGEBD_3, reg_xxv_pcs_tx_ebd_3, cfgebd_3);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_EBD_3, reg_xxv_pcs_tx_ebd_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_3_get(uint32_t *cfgebd_3)
{
    uint32_t reg_xxv_pcs_tx_ebd_3=0;

#ifdef VALIDATE_PARMS
    if(!cfgebd_3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_EBD_3, reg_xxv_pcs_tx_ebd_3);

    *cfgebd_3 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_EBD_3, CFGEBD_3, reg_xxv_pcs_tx_ebd_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_4_set(uint32_t cfgebd_4)
{
    uint32_t reg_xxv_pcs_tx_ebd_4=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_ebd_4 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_EBD_4, CFGEBD_4, reg_xxv_pcs_tx_ebd_4, cfgebd_4);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_EBD_4, reg_xxv_pcs_tx_ebd_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_4_get(uint32_t *cfgebd_4)
{
    uint32_t reg_xxv_pcs_tx_ebd_4=0;

#ifdef VALIDATE_PARMS
    if(!cfgebd_4)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_EBD_4, reg_xxv_pcs_tx_ebd_4);

    *cfgebd_4 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_EBD_4, CFGEBD_4, reg_xxv_pcs_tx_ebd_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_5_set(uint32_t cfgebd_5)
{
    uint32_t reg_xxv_pcs_tx_ebd_5=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_ebd_5 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_EBD_5, CFGEBD_5, reg_xxv_pcs_tx_ebd_5, cfgebd_5);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_EBD_5, reg_xxv_pcs_tx_ebd_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_5_get(uint32_t *cfgebd_5)
{
    uint32_t reg_xxv_pcs_tx_ebd_5=0;

#ifdef VALIDATE_PARMS
    if(!cfgebd_5)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_EBD_5, reg_xxv_pcs_tx_ebd_5);

    *cfgebd_5 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_EBD_5, CFGEBD_5, reg_xxv_pcs_tx_ebd_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_6_set(uint32_t cfgebd_6)
{
    uint32_t reg_xxv_pcs_tx_ebd_6=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_ebd_6 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_EBD_6, CFGEBD_6, reg_xxv_pcs_tx_ebd_6, cfgebd_6);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_EBD_6, reg_xxv_pcs_tx_ebd_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_6_get(uint32_t *cfgebd_6)
{
    uint32_t reg_xxv_pcs_tx_ebd_6=0;

#ifdef VALIDATE_PARMS
    if(!cfgebd_6)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_EBD_6, reg_xxv_pcs_tx_ebd_6);

    *cfgebd_6 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_EBD_6, CFGEBD_6, reg_xxv_pcs_tx_ebd_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_7_set(uint32_t cfgebd_7)
{
    uint32_t reg_xxv_pcs_tx_ebd_7=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_ebd_7 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_EBD_7, CFGEBD_7, reg_xxv_pcs_tx_ebd_7, cfgebd_7);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_EBD_7, reg_xxv_pcs_tx_ebd_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_7_get(uint32_t *cfgebd_7)
{
    uint32_t reg_xxv_pcs_tx_ebd_7=0;

#ifdef VALIDATE_PARMS
    if(!cfgebd_7)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_EBD_7, reg_xxv_pcs_tx_ebd_7);

    *cfgebd_7 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_EBD_7, CFGEBD_7, reg_xxv_pcs_tx_ebd_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_8_set(uint32_t cfgebd_8)
{
    uint32_t reg_xxv_pcs_tx_ebd_8=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_ebd_8 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_EBD_8, CFGEBD_8, reg_xxv_pcs_tx_ebd_8, cfgebd_8);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_EBD_8, reg_xxv_pcs_tx_ebd_8);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_8_get(uint32_t *cfgebd_8)
{
    uint32_t reg_xxv_pcs_tx_ebd_8=0;

#ifdef VALIDATE_PARMS
    if(!cfgebd_8)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_EBD_8, reg_xxv_pcs_tx_ebd_8);

    *cfgebd_8 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_EBD_8, CFGEBD_8, reg_xxv_pcs_tx_ebd_8);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_9_set(bdmf_boolean cfgebd_inv, bdmf_boolean cfgebd_9)
{
    uint32_t reg_xxv_pcs_tx_ebd_9=0;

#ifdef VALIDATE_PARMS
    if((cfgebd_inv >= _1BITS_MAX_VAL_) ||
       (cfgebd_9 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_tx_ebd_9 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_EBD_9, CFGEBD_INV, reg_xxv_pcs_tx_ebd_9, cfgebd_inv);
    reg_xxv_pcs_tx_ebd_9 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_EBD_9, CFGEBD_9, reg_xxv_pcs_tx_ebd_9, cfgebd_9);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_EBD_9, reg_xxv_pcs_tx_ebd_9);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_9_get(bdmf_boolean *cfgebd_inv, bdmf_boolean *cfgebd_9)
{
    uint32_t reg_xxv_pcs_tx_ebd_9=0;

#ifdef VALIDATE_PARMS
    if(!cfgebd_inv || !cfgebd_9)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_EBD_9, reg_xxv_pcs_tx_ebd_9);

    *cfgebd_inv = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_EBD_9, CFGEBD_INV, reg_xxv_pcs_tx_ebd_9);
    *cfgebd_9 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_EBD_9, CFGEBD_9, reg_xxv_pcs_tx_ebd_9);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_1_set(uint32_t cfgibi_1)
{
    uint32_t reg_xxv_pcs_tx_ibi_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_ibi_1 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_IBI_1, CFGIBI_1, reg_xxv_pcs_tx_ibi_1, cfgibi_1);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_IBI_1, reg_xxv_pcs_tx_ibi_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_1_get(uint32_t *cfgibi_1)
{
    uint32_t reg_xxv_pcs_tx_ibi_1=0;

#ifdef VALIDATE_PARMS
    if(!cfgibi_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_IBI_1, reg_xxv_pcs_tx_ibi_1);

    *cfgibi_1 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_IBI_1, CFGIBI_1, reg_xxv_pcs_tx_ibi_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_2_set(uint32_t cfgibi_2)
{
    uint32_t reg_xxv_pcs_tx_ibi_2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_ibi_2 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_IBI_2, CFGIBI_2, reg_xxv_pcs_tx_ibi_2, cfgibi_2);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_IBI_2, reg_xxv_pcs_tx_ibi_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_2_get(uint32_t *cfgibi_2)
{
    uint32_t reg_xxv_pcs_tx_ibi_2=0;

#ifdef VALIDATE_PARMS
    if(!cfgibi_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_IBI_2, reg_xxv_pcs_tx_ibi_2);

    *cfgibi_2 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_IBI_2, CFGIBI_2, reg_xxv_pcs_tx_ibi_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_3_set(uint32_t cfgibi_3)
{
    uint32_t reg_xxv_pcs_tx_ibi_3=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_ibi_3 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_IBI_3, CFGIBI_3, reg_xxv_pcs_tx_ibi_3, cfgibi_3);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_IBI_3, reg_xxv_pcs_tx_ibi_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_3_get(uint32_t *cfgibi_3)
{
    uint32_t reg_xxv_pcs_tx_ibi_3=0;

#ifdef VALIDATE_PARMS
    if(!cfgibi_3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_IBI_3, reg_xxv_pcs_tx_ibi_3);

    *cfgibi_3 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_IBI_3, CFGIBI_3, reg_xxv_pcs_tx_ibi_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_4_set(uint32_t cfgibi_4)
{
    uint32_t reg_xxv_pcs_tx_ibi_4=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_ibi_4 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_IBI_4, CFGIBI_4, reg_xxv_pcs_tx_ibi_4, cfgibi_4);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_IBI_4, reg_xxv_pcs_tx_ibi_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_4_get(uint32_t *cfgibi_4)
{
    uint32_t reg_xxv_pcs_tx_ibi_4=0;

#ifdef VALIDATE_PARMS
    if(!cfgibi_4)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_IBI_4, reg_xxv_pcs_tx_ibi_4);

    *cfgibi_4 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_IBI_4, CFGIBI_4, reg_xxv_pcs_tx_ibi_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_5_set(uint32_t cfgibi_5)
{
    uint32_t reg_xxv_pcs_tx_ibi_5=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_ibi_5 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_IBI_5, CFGIBI_5, reg_xxv_pcs_tx_ibi_5, cfgibi_5);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_IBI_5, reg_xxv_pcs_tx_ibi_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_5_get(uint32_t *cfgibi_5)
{
    uint32_t reg_xxv_pcs_tx_ibi_5=0;

#ifdef VALIDATE_PARMS
    if(!cfgibi_5)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_IBI_5, reg_xxv_pcs_tx_ibi_5);

    *cfgibi_5 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_IBI_5, CFGIBI_5, reg_xxv_pcs_tx_ibi_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_6_set(uint32_t cfgibi_6)
{
    uint32_t reg_xxv_pcs_tx_ibi_6=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_ibi_6 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_IBI_6, CFGIBI_6, reg_xxv_pcs_tx_ibi_6, cfgibi_6);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_IBI_6, reg_xxv_pcs_tx_ibi_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_6_get(uint32_t *cfgibi_6)
{
    uint32_t reg_xxv_pcs_tx_ibi_6=0;

#ifdef VALIDATE_PARMS
    if(!cfgibi_6)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_IBI_6, reg_xxv_pcs_tx_ibi_6);

    *cfgibi_6 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_IBI_6, CFGIBI_6, reg_xxv_pcs_tx_ibi_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_7_set(uint32_t cfgibi_7)
{
    uint32_t reg_xxv_pcs_tx_ibi_7=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_ibi_7 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_IBI_7, CFGIBI_7, reg_xxv_pcs_tx_ibi_7, cfgibi_7);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_IBI_7, reg_xxv_pcs_tx_ibi_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_7_get(uint32_t *cfgibi_7)
{
    uint32_t reg_xxv_pcs_tx_ibi_7=0;

#ifdef VALIDATE_PARMS
    if(!cfgibi_7)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_IBI_7, reg_xxv_pcs_tx_ibi_7);

    *cfgibi_7 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_IBI_7, CFGIBI_7, reg_xxv_pcs_tx_ibi_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_8_set(uint32_t cfgibi_8)
{
    uint32_t reg_xxv_pcs_tx_ibi_8=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_ibi_8 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_IBI_8, CFGIBI_8, reg_xxv_pcs_tx_ibi_8, cfgibi_8);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_IBI_8, reg_xxv_pcs_tx_ibi_8);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_8_get(uint32_t *cfgibi_8)
{
    uint32_t reg_xxv_pcs_tx_ibi_8=0;

#ifdef VALIDATE_PARMS
    if(!cfgibi_8)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_IBI_8, reg_xxv_pcs_tx_ibi_8);

    *cfgibi_8 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_IBI_8, CFGIBI_8, reg_xxv_pcs_tx_ibi_8);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_9_set(bdmf_boolean cfgibi_inv, bdmf_boolean cfgibi_9)
{
    uint32_t reg_xxv_pcs_tx_ibi_9=0;

#ifdef VALIDATE_PARMS
    if((cfgibi_inv >= _1BITS_MAX_VAL_) ||
       (cfgibi_9 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_tx_ibi_9 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_IBI_9, CFGIBI_INV, reg_xxv_pcs_tx_ibi_9, cfgibi_inv);
    reg_xxv_pcs_tx_ibi_9 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_IBI_9, CFGIBI_9, reg_xxv_pcs_tx_ibi_9, cfgibi_9);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_IBI_9, reg_xxv_pcs_tx_ibi_9);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_9_get(bdmf_boolean *cfgibi_inv, bdmf_boolean *cfgibi_9)
{
    uint32_t reg_xxv_pcs_tx_ibi_9=0;

#ifdef VALIDATE_PARMS
    if(!cfgibi_inv || !cfgibi_9)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_IBI_9, reg_xxv_pcs_tx_ibi_9);

    *cfgibi_inv = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_IBI_9, CFGIBI_INV, reg_xxv_pcs_tx_ibi_9);
    *cfgibi_9 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_IBI_9, CFGIBI_9, reg_xxv_pcs_tx_ibi_9);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_1_set(uint32_t cfgmarker_1)
{
    uint32_t reg_xxv_pcs_tx_marker_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_marker_1 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_MARKER_1, CFGMARKER_1, reg_xxv_pcs_tx_marker_1, cfgmarker_1);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_MARKER_1, reg_xxv_pcs_tx_marker_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_1_get(uint32_t *cfgmarker_1)
{
    uint32_t reg_xxv_pcs_tx_marker_1=0;

#ifdef VALIDATE_PARMS
    if(!cfgmarker_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_MARKER_1, reg_xxv_pcs_tx_marker_1);

    *cfgmarker_1 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_MARKER_1, CFGMARKER_1, reg_xxv_pcs_tx_marker_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_2_set(uint32_t cfgmarker_2)
{
    uint32_t reg_xxv_pcs_tx_marker_2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_marker_2 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_MARKER_2, CFGMARKER_2, reg_xxv_pcs_tx_marker_2, cfgmarker_2);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_MARKER_2, reg_xxv_pcs_tx_marker_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_2_get(uint32_t *cfgmarker_2)
{
    uint32_t reg_xxv_pcs_tx_marker_2=0;

#ifdef VALIDATE_PARMS
    if(!cfgmarker_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_MARKER_2, reg_xxv_pcs_tx_marker_2);

    *cfgmarker_2 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_MARKER_2, CFGMARKER_2, reg_xxv_pcs_tx_marker_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_3_set(uint32_t cfgmarker_3)
{
    uint32_t reg_xxv_pcs_tx_marker_3=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_marker_3 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_MARKER_3, CFGMARKER_3, reg_xxv_pcs_tx_marker_3, cfgmarker_3);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_MARKER_3, reg_xxv_pcs_tx_marker_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_3_get(uint32_t *cfgmarker_3)
{
    uint32_t reg_xxv_pcs_tx_marker_3=0;

#ifdef VALIDATE_PARMS
    if(!cfgmarker_3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_MARKER_3, reg_xxv_pcs_tx_marker_3);

    *cfgmarker_3 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_MARKER_3, CFGMARKER_3, reg_xxv_pcs_tx_marker_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_4_set(uint32_t cfgmarker_4)
{
    uint32_t reg_xxv_pcs_tx_marker_4=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_marker_4 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_MARKER_4, CFGMARKER_4, reg_xxv_pcs_tx_marker_4, cfgmarker_4);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_MARKER_4, reg_xxv_pcs_tx_marker_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_4_get(uint32_t *cfgmarker_4)
{
    uint32_t reg_xxv_pcs_tx_marker_4=0;

#ifdef VALIDATE_PARMS
    if(!cfgmarker_4)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_MARKER_4, reg_xxv_pcs_tx_marker_4);

    *cfgmarker_4 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_MARKER_4, CFGMARKER_4, reg_xxv_pcs_tx_marker_4);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_5_set(uint32_t cfgmarker_5)
{
    uint32_t reg_xxv_pcs_tx_marker_5=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_marker_5 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_MARKER_5, CFGMARKER_5, reg_xxv_pcs_tx_marker_5, cfgmarker_5);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_MARKER_5, reg_xxv_pcs_tx_marker_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_5_get(uint32_t *cfgmarker_5)
{
    uint32_t reg_xxv_pcs_tx_marker_5=0;

#ifdef VALIDATE_PARMS
    if(!cfgmarker_5)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_MARKER_5, reg_xxv_pcs_tx_marker_5);

    *cfgmarker_5 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_MARKER_5, CFGMARKER_5, reg_xxv_pcs_tx_marker_5);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_6_set(uint32_t cfgmarker_6)
{
    uint32_t reg_xxv_pcs_tx_marker_6=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_marker_6 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_MARKER_6, CFGMARKER_6, reg_xxv_pcs_tx_marker_6, cfgmarker_6);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_MARKER_6, reg_xxv_pcs_tx_marker_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_6_get(uint32_t *cfgmarker_6)
{
    uint32_t reg_xxv_pcs_tx_marker_6=0;

#ifdef VALIDATE_PARMS
    if(!cfgmarker_6)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_MARKER_6, reg_xxv_pcs_tx_marker_6);

    *cfgmarker_6 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_MARKER_6, CFGMARKER_6, reg_xxv_pcs_tx_marker_6);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_7_set(uint32_t cfgmarker_7)
{
    uint32_t reg_xxv_pcs_tx_marker_7=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_marker_7 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_MARKER_7, CFGMARKER_7, reg_xxv_pcs_tx_marker_7, cfgmarker_7);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_MARKER_7, reg_xxv_pcs_tx_marker_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_7_get(uint32_t *cfgmarker_7)
{
    uint32_t reg_xxv_pcs_tx_marker_7=0;

#ifdef VALIDATE_PARMS
    if(!cfgmarker_7)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_MARKER_7, reg_xxv_pcs_tx_marker_7);

    *cfgmarker_7 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_MARKER_7, CFGMARKER_7, reg_xxv_pcs_tx_marker_7);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_8_set(uint32_t cfgmarker_8)
{
    uint32_t reg_xxv_pcs_tx_marker_8=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_marker_8 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_MARKER_8, CFGMARKER_8, reg_xxv_pcs_tx_marker_8, cfgmarker_8);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_MARKER_8, reg_xxv_pcs_tx_marker_8);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_8_get(uint32_t *cfgmarker_8)
{
    uint32_t reg_xxv_pcs_tx_marker_8=0;

#ifdef VALIDATE_PARMS
    if(!cfgmarker_8)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_MARKER_8, reg_xxv_pcs_tx_marker_8);

    *cfgmarker_8 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_MARKER_8, CFGMARKER_8, reg_xxv_pcs_tx_marker_8);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_9_set(bdmf_boolean cfgmarker_9)
{
    uint32_t reg_xxv_pcs_tx_marker_9=0;

#ifdef VALIDATE_PARMS
    if((cfgmarker_9 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_tx_marker_9 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_MARKER_9, CFGMARKER_9, reg_xxv_pcs_tx_marker_9, cfgmarker_9);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_MARKER_9, reg_xxv_pcs_tx_marker_9);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_9_get(bdmf_boolean *cfgmarker_9)
{
    uint32_t reg_xxv_pcs_tx_marker_9=0;

#ifdef VALIDATE_PARMS
    if(!cfgmarker_9)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_MARKER_9, reg_xxv_pcs_tx_marker_9);

    *cfgmarker_9 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_MARKER_9, CFGMARKER_9, reg_xxv_pcs_tx_marker_9);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_ldpc_ctl_set(bdmf_boolean cfg_xxv_ldpc_enc_bypass_full_itlvr, bdmf_boolean cfg_xxv_ldpc_enc_bypass_user_ditlvr)
{
    uint32_t reg_xxv_ldpc_ctl=0;

#ifdef VALIDATE_PARMS
    if((cfg_xxv_ldpc_enc_bypass_full_itlvr >= _1BITS_MAX_VAL_) ||
       (cfg_xxv_ldpc_enc_bypass_user_ditlvr >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_ldpc_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_LDPC_CTL, CFG_XXV_LDPC_ENC_BYPASS_FULL_ITLVR, reg_xxv_ldpc_ctl, cfg_xxv_ldpc_enc_bypass_full_itlvr);
    reg_xxv_ldpc_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_LDPC_CTL, CFG_XXV_LDPC_ENC_BYPASS_USER_DITLVR, reg_xxv_ldpc_ctl, cfg_xxv_ldpc_enc_bypass_user_ditlvr);

    RU_REG_WRITE(0, WAN_PCS0, XXV_LDPC_CTL, reg_xxv_ldpc_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_ldpc_ctl_get(bdmf_boolean *cfg_xxv_ldpc_enc_bypass_full_itlvr, bdmf_boolean *cfg_xxv_ldpc_enc_bypass_user_ditlvr)
{
    uint32_t reg_xxv_ldpc_ctl=0;

#ifdef VALIDATE_PARMS
    if(!cfg_xxv_ldpc_enc_bypass_full_itlvr || !cfg_xxv_ldpc_enc_bypass_user_ditlvr)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_LDPC_CTL, reg_xxv_ldpc_ctl);

    *cfg_xxv_ldpc_enc_bypass_full_itlvr = RU_FIELD_GET(0, WAN_PCS0, XXV_LDPC_CTL, CFG_XXV_LDPC_ENC_BYPASS_FULL_ITLVR, reg_xxv_ldpc_ctl);
    *cfg_xxv_ldpc_enc_bypass_user_ditlvr = RU_FIELD_GET(0, WAN_PCS0, XXV_LDPC_CTL, CFG_XXV_LDPC_ENC_BYPASS_USER_DITLVR, reg_xxv_ldpc_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_spare_0_set(uint32_t cfg_xxv_pcs_spare_regs_0)
{
    uint32_t reg_xxv_pcs_spare_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_spare_0 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_SPARE_0, CFG_XXV_PCS_SPARE_REGS_0, reg_xxv_pcs_spare_0, cfg_xxv_pcs_spare_regs_0);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_SPARE_0, reg_xxv_pcs_spare_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_spare_0_get(uint32_t *cfg_xxv_pcs_spare_regs_0)
{
    uint32_t reg_xxv_pcs_spare_0=0;

#ifdef VALIDATE_PARMS
    if(!cfg_xxv_pcs_spare_regs_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_SPARE_0, reg_xxv_pcs_spare_0);

    *cfg_xxv_pcs_spare_regs_0 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_SPARE_0, CFG_XXV_PCS_SPARE_REGS_0, reg_xxv_pcs_spare_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_spare_1_set(uint32_t cfg_xxv_pcs_spare_regs_1)
{
    uint32_t reg_xxv_pcs_spare_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_spare_1 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_SPARE_1, CFG_XXV_PCS_SPARE_REGS_1, reg_xxv_pcs_spare_1, cfg_xxv_pcs_spare_regs_1);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_SPARE_1, reg_xxv_pcs_spare_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_spare_1_get(uint32_t *cfg_xxv_pcs_spare_regs_1)
{
    uint32_t reg_xxv_pcs_spare_1=0;

#ifdef VALIDATE_PARMS
    if(!cfg_xxv_pcs_spare_regs_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_SPARE_1, reg_xxv_pcs_spare_1);

    *cfg_xxv_pcs_spare_regs_1 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_SPARE_1, CFG_XXV_PCS_SPARE_REGS_1, reg_xxv_pcs_spare_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_frmr_status_get(uint8_t *rx_frmr_alignment)
{
    uint32_t reg_xxv_pcs_rx_frmr_status=0;

#ifdef VALIDATE_PARMS
    if(!rx_frmr_alignment)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_FRMR_STATUS, reg_xxv_pcs_rx_frmr_status);

    *rx_frmr_alignment = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_FRMR_STATUS, RX_FRMR_ALIGNMENT, reg_xxv_pcs_rx_frmr_status);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_sdb_cnt_set(uint32_t sbd_found_cnt)
{
    uint32_t reg_xxv_pcs_rx_sdb_cnt=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_rx_sdb_cnt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_SDB_CNT, SBD_FOUND_CNT, reg_xxv_pcs_rx_sdb_cnt, sbd_found_cnt);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_SDB_CNT, reg_xxv_pcs_rx_sdb_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_sdb_cnt_get(uint32_t *sbd_found_cnt)
{
    uint32_t reg_xxv_pcs_rx_sdb_cnt=0;

#ifdef VALIDATE_PARMS
    if(!sbd_found_cnt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_SDB_CNT, reg_xxv_pcs_rx_sdb_cnt);

    *sbd_found_cnt = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_SDB_CNT, SBD_FOUND_CNT, reg_xxv_pcs_rx_sdb_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_edb_cnt_set(uint32_t ebd_found_cnt)
{
    uint32_t reg_xxv_pcs_rx_edb_cnt=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_rx_edb_cnt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_EDB_CNT, EBD_FOUND_CNT, reg_xxv_pcs_rx_edb_cnt, ebd_found_cnt);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_EDB_CNT, reg_xxv_pcs_rx_edb_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_edb_cnt_get(uint32_t *ebd_found_cnt)
{
    uint32_t reg_xxv_pcs_rx_edb_cnt=0;

#ifdef VALIDATE_PARMS
    if(!ebd_found_cnt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_EDB_CNT, reg_xxv_pcs_rx_edb_cnt);

    *ebd_found_cnt = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_EDB_CNT, EBD_FOUND_CNT, reg_xxv_pcs_rx_edb_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_frmr_cnt_set(uint16_t ldpc_persist_decode_fail_cnt, uint16_t be_term_cnt)
{
    uint32_t reg_xxv_pcs_rx_frmr_cnt=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_rx_frmr_cnt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_FRMR_CNT, LDPC_PERSIST_DECODE_FAIL_CNT, reg_xxv_pcs_rx_frmr_cnt, ldpc_persist_decode_fail_cnt);
    reg_xxv_pcs_rx_frmr_cnt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_FRMR_CNT, BE_TERM_CNT, reg_xxv_pcs_rx_frmr_cnt, be_term_cnt);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_FRMR_CNT, reg_xxv_pcs_rx_frmr_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_frmr_cnt_get(uint16_t *ldpc_persist_decode_fail_cnt, uint16_t *be_term_cnt)
{
    uint32_t reg_xxv_pcs_rx_frmr_cnt=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_persist_decode_fail_cnt || !be_term_cnt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_FRMR_CNT, reg_xxv_pcs_rx_frmr_cnt);

    *ldpc_persist_decode_fail_cnt = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_FRMR_CNT, LDPC_PERSIST_DECODE_FAIL_CNT, reg_xxv_pcs_rx_frmr_cnt);
    *be_term_cnt = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_FRMR_CNT, BE_TERM_CNT, reg_xxv_pcs_rx_frmr_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_fec_cnt_set(uint16_t ldpc_fail_cnt, uint16_t ldpc_pass_cnt)
{
    uint32_t reg_xxv_pcs_rx_fec_cnt=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_rx_fec_cnt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_FEC_CNT, LDPC_FAIL_CNT, reg_xxv_pcs_rx_fec_cnt, ldpc_fail_cnt);
    reg_xxv_pcs_rx_fec_cnt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_FEC_CNT, LDPC_PASS_CNT, reg_xxv_pcs_rx_fec_cnt, ldpc_pass_cnt);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_FEC_CNT, reg_xxv_pcs_rx_fec_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_fec_cnt_get(uint16_t *ldpc_fail_cnt, uint16_t *ldpc_pass_cnt)
{
    uint32_t reg_xxv_pcs_rx_fec_cnt=0;

#ifdef VALIDATE_PARMS
    if(!ldpc_fail_cnt || !ldpc_pass_cnt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_FEC_CNT, reg_xxv_pcs_rx_fec_cnt);

    *ldpc_fail_cnt = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_FEC_CNT, LDPC_FAIL_CNT, reg_xxv_pcs_rx_fec_cnt);
    *ldpc_pass_cnt = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_FEC_CNT, LDPC_PASS_CNT, reg_xxv_pcs_rx_fec_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_ctrl_set(const wan_pcs0_xxv_pcs_tx_lls_ctrl *xxv_pcs_tx_lls_ctrl)
{
    uint32_t reg_xxv_pcs_tx_lls_ctrl=0;

#ifdef VALIDATE_PARMS
    if(!xxv_pcs_tx_lls_ctrl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xxv_pcs_tx_lls_ctrl->llstxdone >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_lls_ctrl->cfgllstxrpt >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_lls_ctrl->cfgllssubtractoffset >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_lls_ctrl->cfgllsusets64 >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_lls_ctrl->cfgllsusets48 >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_lls_ctrl->cfgllsppsen >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_lls_ctrl->cfgllstsupdate >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_lls_ctrl->cfgllsctcidlehdr >= _3BITS_MAX_VAL_) ||
       (xxv_pcs_tx_lls_ctrl->cfgllsctcidletshdr >= _3BITS_MAX_VAL_) ||
       (xxv_pcs_tx_lls_ctrl->cfgllsctcprehdr >= _3BITS_MAX_VAL_) ||
       (xxv_pcs_tx_lls_ctrl->cfgllsctcpretshdr >= _3BITS_MAX_VAL_) ||
       (xxv_pcs_tx_lls_ctrl->cfgllsorderedsettx >= _2BITS_MAX_VAL_) ||
       (xxv_pcs_tx_lls_ctrl->cfgllsamcctx >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_lls_ctrl->cfgllstimestamptx >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_lls_ctrl->cfgllstxpre >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_lls_ctrl->cfgllstxpreodd >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_lls_ctrl->cfgllstxidle >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_tx_lls_ctrl->cfgllstxalways >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_tx_lls_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, LLSTXDONE, reg_xxv_pcs_tx_lls_ctrl, xxv_pcs_tx_lls_ctrl->llstxdone);
    reg_xxv_pcs_tx_lls_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSTXRPT, reg_xxv_pcs_tx_lls_ctrl, xxv_pcs_tx_lls_ctrl->cfgllstxrpt);
    reg_xxv_pcs_tx_lls_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSSUBTRACTOFFSET, reg_xxv_pcs_tx_lls_ctrl, xxv_pcs_tx_lls_ctrl->cfgllssubtractoffset);
    reg_xxv_pcs_tx_lls_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSUSETS64, reg_xxv_pcs_tx_lls_ctrl, xxv_pcs_tx_lls_ctrl->cfgllsusets64);
    reg_xxv_pcs_tx_lls_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSUSETS48, reg_xxv_pcs_tx_lls_ctrl, xxv_pcs_tx_lls_ctrl->cfgllsusets48);
    reg_xxv_pcs_tx_lls_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSPPSEN, reg_xxv_pcs_tx_lls_ctrl, xxv_pcs_tx_lls_ctrl->cfgllsppsen);
    reg_xxv_pcs_tx_lls_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSTSUPDATE, reg_xxv_pcs_tx_lls_ctrl, xxv_pcs_tx_lls_ctrl->cfgllstsupdate);
    reg_xxv_pcs_tx_lls_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSCTCIDLEHDR, reg_xxv_pcs_tx_lls_ctrl, xxv_pcs_tx_lls_ctrl->cfgllsctcidlehdr);
    reg_xxv_pcs_tx_lls_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSCTCIDLETSHDR, reg_xxv_pcs_tx_lls_ctrl, xxv_pcs_tx_lls_ctrl->cfgllsctcidletshdr);
    reg_xxv_pcs_tx_lls_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSCTCPREHDR, reg_xxv_pcs_tx_lls_ctrl, xxv_pcs_tx_lls_ctrl->cfgllsctcprehdr);
    reg_xxv_pcs_tx_lls_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSCTCPRETSHDR, reg_xxv_pcs_tx_lls_ctrl, xxv_pcs_tx_lls_ctrl->cfgllsctcpretshdr);
    reg_xxv_pcs_tx_lls_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSORDEREDSETTX, reg_xxv_pcs_tx_lls_ctrl, xxv_pcs_tx_lls_ctrl->cfgllsorderedsettx);
    reg_xxv_pcs_tx_lls_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSAMCCTX, reg_xxv_pcs_tx_lls_ctrl, xxv_pcs_tx_lls_ctrl->cfgllsamcctx);
    reg_xxv_pcs_tx_lls_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSTIMESTAMPTX, reg_xxv_pcs_tx_lls_ctrl, xxv_pcs_tx_lls_ctrl->cfgllstimestamptx);
    reg_xxv_pcs_tx_lls_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSTXPRE, reg_xxv_pcs_tx_lls_ctrl, xxv_pcs_tx_lls_ctrl->cfgllstxpre);
    reg_xxv_pcs_tx_lls_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSTXPREODD, reg_xxv_pcs_tx_lls_ctrl, xxv_pcs_tx_lls_ctrl->cfgllstxpreodd);
    reg_xxv_pcs_tx_lls_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSTXIDLE, reg_xxv_pcs_tx_lls_ctrl, xxv_pcs_tx_lls_ctrl->cfgllstxidle);
    reg_xxv_pcs_tx_lls_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSTXALWAYS, reg_xxv_pcs_tx_lls_ctrl, xxv_pcs_tx_lls_ctrl->cfgllstxalways);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, reg_xxv_pcs_tx_lls_ctrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_ctrl_get(wan_pcs0_xxv_pcs_tx_lls_ctrl *xxv_pcs_tx_lls_ctrl)
{
    uint32_t reg_xxv_pcs_tx_lls_ctrl=0;

#ifdef VALIDATE_PARMS
    if(!xxv_pcs_tx_lls_ctrl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, reg_xxv_pcs_tx_lls_ctrl);

    xxv_pcs_tx_lls_ctrl->llstxdone = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, LLSTXDONE, reg_xxv_pcs_tx_lls_ctrl);
    xxv_pcs_tx_lls_ctrl->cfgllstxrpt = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSTXRPT, reg_xxv_pcs_tx_lls_ctrl);
    xxv_pcs_tx_lls_ctrl->cfgllssubtractoffset = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSSUBTRACTOFFSET, reg_xxv_pcs_tx_lls_ctrl);
    xxv_pcs_tx_lls_ctrl->cfgllsusets64 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSUSETS64, reg_xxv_pcs_tx_lls_ctrl);
    xxv_pcs_tx_lls_ctrl->cfgllsusets48 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSUSETS48, reg_xxv_pcs_tx_lls_ctrl);
    xxv_pcs_tx_lls_ctrl->cfgllsppsen = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSPPSEN, reg_xxv_pcs_tx_lls_ctrl);
    xxv_pcs_tx_lls_ctrl->cfgllstsupdate = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSTSUPDATE, reg_xxv_pcs_tx_lls_ctrl);
    xxv_pcs_tx_lls_ctrl->cfgllsctcidlehdr = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSCTCIDLEHDR, reg_xxv_pcs_tx_lls_ctrl);
    xxv_pcs_tx_lls_ctrl->cfgllsctcidletshdr = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSCTCIDLETSHDR, reg_xxv_pcs_tx_lls_ctrl);
    xxv_pcs_tx_lls_ctrl->cfgllsctcprehdr = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSCTCPREHDR, reg_xxv_pcs_tx_lls_ctrl);
    xxv_pcs_tx_lls_ctrl->cfgllsctcpretshdr = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSCTCPRETSHDR, reg_xxv_pcs_tx_lls_ctrl);
    xxv_pcs_tx_lls_ctrl->cfgllsorderedsettx = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSORDEREDSETTX, reg_xxv_pcs_tx_lls_ctrl);
    xxv_pcs_tx_lls_ctrl->cfgllsamcctx = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSAMCCTX, reg_xxv_pcs_tx_lls_ctrl);
    xxv_pcs_tx_lls_ctrl->cfgllstimestamptx = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSTIMESTAMPTX, reg_xxv_pcs_tx_lls_ctrl);
    xxv_pcs_tx_lls_ctrl->cfgllstxpre = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSTXPRE, reg_xxv_pcs_tx_lls_ctrl);
    xxv_pcs_tx_lls_ctrl->cfgllstxpreodd = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSTXPREODD, reg_xxv_pcs_tx_lls_ctrl);
    xxv_pcs_tx_lls_ctrl->cfgllstxidle = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSTXIDLE, reg_xxv_pcs_tx_lls_ctrl);
    xxv_pcs_tx_lls_ctrl->cfgllstxalways = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_LLS_CTRL, CFGLLSTXALWAYS, reg_xxv_pcs_tx_lls_ctrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_data0_set(uint32_t cfgllsmsgdata0)
{
    uint32_t reg_xxv_pcs_tx_lls_data0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_lls_data0 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_LLS_DATA0, CFGLLSMSGDATA0, reg_xxv_pcs_tx_lls_data0, cfgllsmsgdata0);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_LLS_DATA0, reg_xxv_pcs_tx_lls_data0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_data0_get(uint32_t *cfgllsmsgdata0)
{
    uint32_t reg_xxv_pcs_tx_lls_data0=0;

#ifdef VALIDATE_PARMS
    if(!cfgllsmsgdata0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_LLS_DATA0, reg_xxv_pcs_tx_lls_data0);

    *cfgllsmsgdata0 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_LLS_DATA0, CFGLLSMSGDATA0, reg_xxv_pcs_tx_lls_data0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_data1_set(uint32_t cfgllsmsgdata1)
{
    uint32_t reg_xxv_pcs_tx_lls_data1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_lls_data1 = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_LLS_DATA1, CFGLLSMSGDATA1, reg_xxv_pcs_tx_lls_data1, cfgllsmsgdata1);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_LLS_DATA1, reg_xxv_pcs_tx_lls_data1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_data1_get(uint32_t *cfgllsmsgdata1)
{
    uint32_t reg_xxv_pcs_tx_lls_data1=0;

#ifdef VALIDATE_PARMS
    if(!cfgllsmsgdata1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_LLS_DATA1, reg_xxv_pcs_tx_lls_data1);

    *cfgllsmsgdata1 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_LLS_DATA1, CFGLLSMSGDATA1, reg_xxv_pcs_tx_lls_data1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_rate_set(uint16_t cfgllsmsgrate)
{
    uint32_t reg_xxv_pcs_tx_lls_rate=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_lls_rate = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_LLS_RATE, CFGLLSMSGRATE, reg_xxv_pcs_tx_lls_rate, cfgllsmsgrate);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_LLS_RATE, reg_xxv_pcs_tx_lls_rate);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_rate_get(uint16_t *cfgllsmsgrate)
{
    uint32_t reg_xxv_pcs_tx_lls_rate=0;

#ifdef VALIDATE_PARMS
    if(!cfgllsmsgrate)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_LLS_RATE, reg_xxv_pcs_tx_lls_rate);

    *cfgllsmsgrate = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_LLS_RATE, CFGLLSMSGRATE, reg_xxv_pcs_tx_lls_rate);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_offset_low_set(uint32_t cfgllsoffset_low)
{
    uint32_t reg_xxv_pcs_tx_lls_offset_low=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_lls_offset_low = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_LLS_OFFSET_LOW, CFGLLSOFFSET_LOW, reg_xxv_pcs_tx_lls_offset_low, cfgllsoffset_low);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_LLS_OFFSET_LOW, reg_xxv_pcs_tx_lls_offset_low);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_offset_low_get(uint32_t *cfgllsoffset_low)
{
    uint32_t reg_xxv_pcs_tx_lls_offset_low=0;

#ifdef VALIDATE_PARMS
    if(!cfgllsoffset_low)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_LLS_OFFSET_LOW, reg_xxv_pcs_tx_lls_offset_low);

    *cfgllsoffset_low = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_LLS_OFFSET_LOW, CFGLLSOFFSET_LOW, reg_xxv_pcs_tx_lls_offset_low);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_offset_high_set(uint32_t cfgllsoffset_high)
{
    uint32_t reg_xxv_pcs_tx_lls_offset_high=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_lls_offset_high = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_LLS_OFFSET_HIGH, CFGLLSOFFSET_HIGH, reg_xxv_pcs_tx_lls_offset_high, cfgllsoffset_high);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_LLS_OFFSET_HIGH, reg_xxv_pcs_tx_lls_offset_high);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_offset_high_get(uint32_t *cfgllsoffset_high)
{
    uint32_t reg_xxv_pcs_tx_lls_offset_high=0;

#ifdef VALIDATE_PARMS
    if(!cfgllsoffset_high)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_LLS_OFFSET_HIGH, reg_xxv_pcs_tx_lls_offset_high);

    *cfgllsoffset_high = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_LLS_OFFSET_HIGH, CFGLLSOFFSET_HIGH, reg_xxv_pcs_tx_lls_offset_high);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_timestamp_get(uint16_t *timestamptx, uint16_t *timestamprx)
{
    uint32_t reg_xxv_pcs_tx_lls_timestamp=0;

#ifdef VALIDATE_PARMS
    if(!timestamptx || !timestamprx)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_LLS_TIMESTAMP, reg_xxv_pcs_tx_lls_timestamp);

    *timestamptx = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_LLS_TIMESTAMP, TIMESTAMPTX, reg_xxv_pcs_tx_lls_timestamp);
    *timestamprx = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_LLS_TIMESTAMP, TIMESTAMPRX, reg_xxv_pcs_tx_lls_timestamp);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_tx_ts64_low_get(uint32_t *timestamptxts_l)
{
    uint32_t reg_xxv_pcs_tx_lls_tx_ts64_low=0;

#ifdef VALIDATE_PARMS
    if(!timestamptxts_l)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_LLS_TX_TS64_LOW, reg_xxv_pcs_tx_lls_tx_ts64_low);

    *timestamptxts_l = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_LLS_TX_TS64_LOW, TIMESTAMPTXTS_L, reg_xxv_pcs_tx_lls_tx_ts64_low);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_tx_ts64_high_get(uint32_t *timestamptxts_h)
{
    uint32_t reg_xxv_pcs_tx_lls_tx_ts64_high=0;

#ifdef VALIDATE_PARMS
    if(!timestamptxts_h)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_LLS_TX_TS64_HIGH, reg_xxv_pcs_tx_lls_tx_ts64_high);

    *timestamptxts_h = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_LLS_TX_TS64_HIGH, TIMESTAMPTXTS_H, reg_xxv_pcs_tx_lls_tx_ts64_high);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_rx_ts64_low_get(uint32_t *timestamprxts_l)
{
    uint32_t reg_xxv_pcs_tx_lls_rx_ts64_low=0;

#ifdef VALIDATE_PARMS
    if(!timestamprxts_l)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_LLS_RX_TS64_LOW, reg_xxv_pcs_tx_lls_rx_ts64_low);

    *timestamprxts_l = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_LLS_RX_TS64_LOW, TIMESTAMPRXTS_L, reg_xxv_pcs_tx_lls_rx_ts64_low);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_rx_ts64_high_get(uint32_t *timestamprxts_h)
{
    uint32_t reg_xxv_pcs_tx_lls_rx_ts64_high=0;

#ifdef VALIDATE_PARMS
    if(!timestamprxts_h)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_LLS_RX_TS64_HIGH, reg_xxv_pcs_tx_lls_rx_ts64_high);

    *timestamprxts_h = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_LLS_RX_TS64_HIGH, TIMESTAMPRXTS_H, reg_xxv_pcs_tx_lls_rx_ts64_high);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_lls_ctrl_set(const wan_pcs0_xxv_pcs_rx_lls_ctrl *xxv_pcs_rx_lls_ctrl)
{
    uint32_t reg_xxv_pcs_rx_lls_ctrl=0;

#ifdef VALIDATE_PARMS
    if(!xxv_pcs_rx_lls_ctrl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xxv_pcs_rx_lls_ctrl->llsmsgrxdatavld >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_lls_ctrl->llsmsgrxtsvld >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_lls_ctrl->llsrxmsgempty >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_lls_ctrl->llsrxmsgfull >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_lls_ctrl->cfgllsorderedsetrx >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_lls_ctrl->cfgllsamccrx >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_lls_ctrl->cfgllstimestampenrx >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_lls_ctrl->cfgllsmsgack >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_rx_lls_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_LLS_CTRL, LLSMSGRXDATAVLD, reg_xxv_pcs_rx_lls_ctrl, xxv_pcs_rx_lls_ctrl->llsmsgrxdatavld);
    reg_xxv_pcs_rx_lls_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_LLS_CTRL, LLSMSGRXTSVLD, reg_xxv_pcs_rx_lls_ctrl, xxv_pcs_rx_lls_ctrl->llsmsgrxtsvld);
    reg_xxv_pcs_rx_lls_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_LLS_CTRL, LLSRXMSGEMPTY, reg_xxv_pcs_rx_lls_ctrl, xxv_pcs_rx_lls_ctrl->llsrxmsgempty);
    reg_xxv_pcs_rx_lls_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_LLS_CTRL, LLSRXMSGFULL, reg_xxv_pcs_rx_lls_ctrl, xxv_pcs_rx_lls_ctrl->llsrxmsgfull);
    reg_xxv_pcs_rx_lls_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_LLS_CTRL, CFGLLSORDEREDSETRX, reg_xxv_pcs_rx_lls_ctrl, xxv_pcs_rx_lls_ctrl->cfgllsorderedsetrx);
    reg_xxv_pcs_rx_lls_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_LLS_CTRL, CFGLLSAMCCRX, reg_xxv_pcs_rx_lls_ctrl, xxv_pcs_rx_lls_ctrl->cfgllsamccrx);
    reg_xxv_pcs_rx_lls_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_LLS_CTRL, CFGLLSTIMESTAMPENRX, reg_xxv_pcs_rx_lls_ctrl, xxv_pcs_rx_lls_ctrl->cfgllstimestampenrx);
    reg_xxv_pcs_rx_lls_ctrl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_LLS_CTRL, CFGLLSMSGACK, reg_xxv_pcs_rx_lls_ctrl, xxv_pcs_rx_lls_ctrl->cfgllsmsgack);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_LLS_CTRL, reg_xxv_pcs_rx_lls_ctrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_lls_ctrl_get(wan_pcs0_xxv_pcs_rx_lls_ctrl *xxv_pcs_rx_lls_ctrl)
{
    uint32_t reg_xxv_pcs_rx_lls_ctrl=0;

#ifdef VALIDATE_PARMS
    if(!xxv_pcs_rx_lls_ctrl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_LLS_CTRL, reg_xxv_pcs_rx_lls_ctrl);

    xxv_pcs_rx_lls_ctrl->llsmsgrxdatavld = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_LLS_CTRL, LLSMSGRXDATAVLD, reg_xxv_pcs_rx_lls_ctrl);
    xxv_pcs_rx_lls_ctrl->llsmsgrxtsvld = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_LLS_CTRL, LLSMSGRXTSVLD, reg_xxv_pcs_rx_lls_ctrl);
    xxv_pcs_rx_lls_ctrl->llsrxmsgempty = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_LLS_CTRL, LLSRXMSGEMPTY, reg_xxv_pcs_rx_lls_ctrl);
    xxv_pcs_rx_lls_ctrl->llsrxmsgfull = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_LLS_CTRL, LLSRXMSGFULL, reg_xxv_pcs_rx_lls_ctrl);
    xxv_pcs_rx_lls_ctrl->cfgllsorderedsetrx = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_LLS_CTRL, CFGLLSORDEREDSETRX, reg_xxv_pcs_rx_lls_ctrl);
    xxv_pcs_rx_lls_ctrl->cfgllsamccrx = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_LLS_CTRL, CFGLLSAMCCRX, reg_xxv_pcs_rx_lls_ctrl);
    xxv_pcs_rx_lls_ctrl->cfgllstimestampenrx = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_LLS_CTRL, CFGLLSTIMESTAMPENRX, reg_xxv_pcs_rx_lls_ctrl);
    xxv_pcs_rx_lls_ctrl->cfgllsmsgack = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_LLS_CTRL, CFGLLSMSGACK, reg_xxv_pcs_rx_lls_ctrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_lls_data0_get(uint32_t *llsmsgrxdata0)
{
    uint32_t reg_xxv_pcs_rx_lls_data0=0;

#ifdef VALIDATE_PARMS
    if(!llsmsgrxdata0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_LLS_DATA0, reg_xxv_pcs_rx_lls_data0);

    *llsmsgrxdata0 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_LLS_DATA0, LLSMSGRXDATA0, reg_xxv_pcs_rx_lls_data0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_lls_data1_get(uint32_t *llsmsgrxdata1)
{
    uint32_t reg_xxv_pcs_rx_lls_data1=0;

#ifdef VALIDATE_PARMS
    if(!llsmsgrxdata1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_LLS_DATA1, reg_xxv_pcs_rx_lls_data1);

    *llsmsgrxdata1 = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_LLS_DATA1, LLSMSGRXDATA1, reg_xxv_pcs_rx_lls_data1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_ctl_set(bdmf_boolean cfgxxvpcstxtestgenvlddis, bdmf_boolean cfgxxvpcstxtestgenen)
{
    uint32_t reg_xxv_pcs_tx_test_gen_ctl=0;

#ifdef VALIDATE_PARMS
    if((cfgxxvpcstxtestgenvlddis >= _1BITS_MAX_VAL_) ||
       (cfgxxvpcstxtestgenen >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_tx_test_gen_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_TEST_GEN_CTL, CFGXXVPCSTXTESTGENVLDDIS, reg_xxv_pcs_tx_test_gen_ctl, cfgxxvpcstxtestgenvlddis);
    reg_xxv_pcs_tx_test_gen_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_TEST_GEN_CTL, CFGXXVPCSTXTESTGENEN, reg_xxv_pcs_tx_test_gen_ctl, cfgxxvpcstxtestgenen);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_TEST_GEN_CTL, reg_xxv_pcs_tx_test_gen_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_ctl_get(bdmf_boolean *cfgxxvpcstxtestgenvlddis, bdmf_boolean *cfgxxvpcstxtestgenen)
{
    uint32_t reg_xxv_pcs_tx_test_gen_ctl=0;

#ifdef VALIDATE_PARMS
    if(!cfgxxvpcstxtestgenvlddis || !cfgxxvpcstxtestgenen)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_TEST_GEN_CTL, reg_xxv_pcs_tx_test_gen_ctl);

    *cfgxxvpcstxtestgenvlddis = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_TEST_GEN_CTL, CFGXXVPCSTXTESTGENVLDDIS, reg_xxv_pcs_tx_test_gen_ctl);
    *cfgxxvpcstxtestgenen = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_TEST_GEN_CTL, CFGXXVPCSTXTESTGENEN, reg_xxv_pcs_tx_test_gen_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_sh_set(uint8_t cfgxxvpcstxtestgensh)
{
    uint32_t reg_xxv_pcs_tx_test_gen_sh=0;

#ifdef VALIDATE_PARMS
    if((cfgxxvpcstxtestgensh >= _2BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_tx_test_gen_sh = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_TEST_GEN_SH, CFGXXVPCSTXTESTGENSH, reg_xxv_pcs_tx_test_gen_sh, cfgxxvpcstxtestgensh);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_TEST_GEN_SH, reg_xxv_pcs_tx_test_gen_sh);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_sh_get(uint8_t *cfgxxvpcstxtestgensh)
{
    uint32_t reg_xxv_pcs_tx_test_gen_sh=0;

#ifdef VALIDATE_PARMS
    if(!cfgxxvpcstxtestgensh)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_TEST_GEN_SH, reg_xxv_pcs_tx_test_gen_sh);

    *cfgxxvpcstxtestgensh = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_TEST_GEN_SH, CFGXXVPCSTXTESTGENSH, reg_xxv_pcs_tx_test_gen_sh);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_seed_low_set(uint32_t cfgxxvpcstxtestgenseedlow)
{
    uint32_t reg_xxv_pcs_tx_test_gen_seed_low=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_test_gen_seed_low = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_TEST_GEN_SEED_LOW, CFGXXVPCSTXTESTGENSEEDLOW, reg_xxv_pcs_tx_test_gen_seed_low, cfgxxvpcstxtestgenseedlow);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_TEST_GEN_SEED_LOW, reg_xxv_pcs_tx_test_gen_seed_low);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_seed_low_get(uint32_t *cfgxxvpcstxtestgenseedlow)
{
    uint32_t reg_xxv_pcs_tx_test_gen_seed_low=0;

#ifdef VALIDATE_PARMS
    if(!cfgxxvpcstxtestgenseedlow)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_TEST_GEN_SEED_LOW, reg_xxv_pcs_tx_test_gen_seed_low);

    *cfgxxvpcstxtestgenseedlow = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_TEST_GEN_SEED_LOW, CFGXXVPCSTXTESTGENSEEDLOW, reg_xxv_pcs_tx_test_gen_seed_low);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_seed_high_set(uint32_t cfgxxvpcstxtestgenseedhigh)
{
    uint32_t reg_xxv_pcs_tx_test_gen_seed_high=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_test_gen_seed_high = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_TEST_GEN_SEED_HIGH, CFGXXVPCSTXTESTGENSEEDHIGH, reg_xxv_pcs_tx_test_gen_seed_high, cfgxxvpcstxtestgenseedhigh);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_TEST_GEN_SEED_HIGH, reg_xxv_pcs_tx_test_gen_seed_high);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_seed_high_get(uint32_t *cfgxxvpcstxtestgenseedhigh)
{
    uint32_t reg_xxv_pcs_tx_test_gen_seed_high=0;

#ifdef VALIDATE_PARMS
    if(!cfgxxvpcstxtestgenseedhigh)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_TEST_GEN_SEED_HIGH, reg_xxv_pcs_tx_test_gen_seed_high);

    *cfgxxvpcstxtestgenseedhigh = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_TEST_GEN_SEED_HIGH, CFGXXVPCSTXTESTGENSEEDHIGH, reg_xxv_pcs_tx_test_gen_seed_high);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_data_low_set(uint32_t cfgxxvpcstxtestgendatalow)
{
    uint32_t reg_xxv_pcs_tx_test_gen_data_low=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_test_gen_data_low = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_TEST_GEN_DATA_LOW, CFGXXVPCSTXTESTGENDATALOW, reg_xxv_pcs_tx_test_gen_data_low, cfgxxvpcstxtestgendatalow);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_TEST_GEN_DATA_LOW, reg_xxv_pcs_tx_test_gen_data_low);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_data_low_get(uint32_t *cfgxxvpcstxtestgendatalow)
{
    uint32_t reg_xxv_pcs_tx_test_gen_data_low=0;

#ifdef VALIDATE_PARMS
    if(!cfgxxvpcstxtestgendatalow)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_TEST_GEN_DATA_LOW, reg_xxv_pcs_tx_test_gen_data_low);

    *cfgxxvpcstxtestgendatalow = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_TEST_GEN_DATA_LOW, CFGXXVPCSTXTESTGENDATALOW, reg_xxv_pcs_tx_test_gen_data_low);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_data_high_set(uint32_t cfgxxvpcstxtestgendatahigh)
{
    uint32_t reg_xxv_pcs_tx_test_gen_data_high=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_tx_test_gen_data_high = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_TX_TEST_GEN_DATA_HIGH, CFGXXVPCSTXTESTGENDATAHIGH, reg_xxv_pcs_tx_test_gen_data_high, cfgxxvpcstxtestgendatahigh);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_TX_TEST_GEN_DATA_HIGH, reg_xxv_pcs_tx_test_gen_data_high);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_data_high_get(uint32_t *cfgxxvpcstxtestgendatahigh)
{
    uint32_t reg_xxv_pcs_tx_test_gen_data_high=0;

#ifdef VALIDATE_PARMS
    if(!cfgxxvpcstxtestgendatahigh)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_TX_TEST_GEN_DATA_HIGH, reg_xxv_pcs_tx_test_gen_data_high);

    *cfgxxvpcstxtestgendatahigh = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_TX_TEST_GEN_DATA_HIGH, CFGXXVPCSTXTESTGENDATAHIGH, reg_xxv_pcs_tx_test_gen_data_high);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_test_ctl_set(bdmf_boolean cfgxxvpcsrxtestpsudodeten)
{
    uint32_t reg_xxv_pcs_rx_test_ctl=0;

#ifdef VALIDATE_PARMS
    if((cfgxxvpcsrxtestpsudodeten >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_rx_test_ctl = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_TEST_CTL, CFGXXVPCSRXTESTPSUDODETEN, reg_xxv_pcs_rx_test_ctl, cfgxxvpcsrxtestpsudodeten);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_TEST_CTL, reg_xxv_pcs_rx_test_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_test_ctl_get(bdmf_boolean *cfgxxvpcsrxtestpsudodeten)
{
    uint32_t reg_xxv_pcs_rx_test_ctl=0;

#ifdef VALIDATE_PARMS
    if(!cfgxxvpcsrxtestpsudodeten)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_TEST_CTL, reg_xxv_pcs_rx_test_ctl);

    *cfgxxvpcsrxtestpsudodeten = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_TEST_CTL, CFGXXVPCSRXTESTPSUDODETEN, reg_xxv_pcs_rx_test_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_psudo_stat_get(bdmf_boolean *xxvrxxtestpsudotype, bdmf_boolean *xxvrxxtestpsudolock)
{
    uint32_t reg_xxv_pcs_rx_psudo_stat=0;

#ifdef VALIDATE_PARMS
    if(!xxvrxxtestpsudotype || !xxvrxxtestpsudolock)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_PSUDO_STAT, reg_xxv_pcs_rx_psudo_stat);

    *xxvrxxtestpsudotype = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_PSUDO_STAT, XXVRXXTESTPSUDOTYPE, reg_xxv_pcs_rx_psudo_stat);
    *xxvrxxtestpsudolock = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_PSUDO_STAT, XXVRXXTESTPSUDOLOCK, reg_xxv_pcs_rx_psudo_stat);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_psudo_err_cnt_set(uint32_t xxvrxxtestpsudoerrcnt)
{
    uint32_t reg_xxv_pcs_rx_psudo_err_cnt=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_rx_psudo_err_cnt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_PSUDO_ERR_CNT, XXVRXXTESTPSUDOERRCNT, reg_xxv_pcs_rx_psudo_err_cnt, xxvrxxtestpsudoerrcnt);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_PSUDO_ERR_CNT, reg_xxv_pcs_rx_psudo_err_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_psudo_err_cnt_get(uint32_t *xxvrxxtestpsudoerrcnt)
{
    uint32_t reg_xxv_pcs_rx_psudo_err_cnt=0;

#ifdef VALIDATE_PARMS
    if(!xxvrxxtestpsudoerrcnt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_PSUDO_ERR_CNT, reg_xxv_pcs_rx_psudo_err_cnt);

    *xxvrxxtestpsudoerrcnt = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_PSUDO_ERR_CNT, XXVRXXTESTPSUDOERRCNT, reg_xxv_pcs_rx_psudo_err_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat_sh_set(uint8_t cfgxxvpcsrxtestpsudodetpatsh)
{
    uint32_t reg_xxv_pcs_rx_test_psudo_pat_sh=0;

#ifdef VALIDATE_PARMS
    if((cfgxxvpcsrxtestpsudodetpatsh >= _2BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_rx_test_psudo_pat_sh = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_TEST_PSUDO_PAT_SH, CFGXXVPCSRXTESTPSUDODETPATSH, reg_xxv_pcs_rx_test_psudo_pat_sh, cfgxxvpcsrxtestpsudodetpatsh);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_TEST_PSUDO_PAT_SH, reg_xxv_pcs_rx_test_psudo_pat_sh);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat_sh_get(uint8_t *cfgxxvpcsrxtestpsudodetpatsh)
{
    uint32_t reg_xxv_pcs_rx_test_psudo_pat_sh=0;

#ifdef VALIDATE_PARMS
    if(!cfgxxvpcsrxtestpsudodetpatsh)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_TEST_PSUDO_PAT_SH, reg_xxv_pcs_rx_test_psudo_pat_sh);

    *cfgxxvpcsrxtestpsudodetpatsh = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_TEST_PSUDO_PAT_SH, CFGXXVPCSRXTESTPSUDODETPATSH, reg_xxv_pcs_rx_test_psudo_pat_sh);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat1_low_set(uint32_t cfgxxvpcsrxtestpsudodetpat1low)
{
    uint32_t reg_xxv_pcs_rx_test_psudo_pat1_low=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_rx_test_psudo_pat1_low = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_TEST_PSUDO_PAT1_LOW, CFGXXVPCSRXTESTPSUDODETPAT1LOW, reg_xxv_pcs_rx_test_psudo_pat1_low, cfgxxvpcsrxtestpsudodetpat1low);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_TEST_PSUDO_PAT1_LOW, reg_xxv_pcs_rx_test_psudo_pat1_low);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat1_low_get(uint32_t *cfgxxvpcsrxtestpsudodetpat1low)
{
    uint32_t reg_xxv_pcs_rx_test_psudo_pat1_low=0;

#ifdef VALIDATE_PARMS
    if(!cfgxxvpcsrxtestpsudodetpat1low)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_TEST_PSUDO_PAT1_LOW, reg_xxv_pcs_rx_test_psudo_pat1_low);

    *cfgxxvpcsrxtestpsudodetpat1low = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_TEST_PSUDO_PAT1_LOW, CFGXXVPCSRXTESTPSUDODETPAT1LOW, reg_xxv_pcs_rx_test_psudo_pat1_low);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat1_high_set(uint32_t cfgxxvpcsrxtestpsudodetpat1high)
{
    uint32_t reg_xxv_pcs_rx_test_psudo_pat1_high=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_rx_test_psudo_pat1_high = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_TEST_PSUDO_PAT1_HIGH, CFGXXVPCSRXTESTPSUDODETPAT1HIGH, reg_xxv_pcs_rx_test_psudo_pat1_high, cfgxxvpcsrxtestpsudodetpat1high);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_TEST_PSUDO_PAT1_HIGH, reg_xxv_pcs_rx_test_psudo_pat1_high);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat1_high_get(uint32_t *cfgxxvpcsrxtestpsudodetpat1high)
{
    uint32_t reg_xxv_pcs_rx_test_psudo_pat1_high=0;

#ifdef VALIDATE_PARMS
    if(!cfgxxvpcsrxtestpsudodetpat1high)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_TEST_PSUDO_PAT1_HIGH, reg_xxv_pcs_rx_test_psudo_pat1_high);

    *cfgxxvpcsrxtestpsudodetpat1high = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_TEST_PSUDO_PAT1_HIGH, CFGXXVPCSRXTESTPSUDODETPAT1HIGH, reg_xxv_pcs_rx_test_psudo_pat1_high);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat2_low_set(uint32_t cfgxxvpcsrxtestpsudodetpat2low)
{
    uint32_t reg_xxv_pcs_rx_test_psudo_pat2_low=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_rx_test_psudo_pat2_low = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_TEST_PSUDO_PAT2_LOW, CFGXXVPCSRXTESTPSUDODETPAT2LOW, reg_xxv_pcs_rx_test_psudo_pat2_low, cfgxxvpcsrxtestpsudodetpat2low);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_TEST_PSUDO_PAT2_LOW, reg_xxv_pcs_rx_test_psudo_pat2_low);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat2_low_get(uint32_t *cfgxxvpcsrxtestpsudodetpat2low)
{
    uint32_t reg_xxv_pcs_rx_test_psudo_pat2_low=0;

#ifdef VALIDATE_PARMS
    if(!cfgxxvpcsrxtestpsudodetpat2low)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_TEST_PSUDO_PAT2_LOW, reg_xxv_pcs_rx_test_psudo_pat2_low);

    *cfgxxvpcsrxtestpsudodetpat2low = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_TEST_PSUDO_PAT2_LOW, CFGXXVPCSRXTESTPSUDODETPAT2LOW, reg_xxv_pcs_rx_test_psudo_pat2_low);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat2_high_set(uint32_t cfgxxvpcsrxtestpsudodetpat2high)
{
    uint32_t reg_xxv_pcs_rx_test_psudo_pat2_high=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_rx_test_psudo_pat2_high = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_TEST_PSUDO_PAT2_HIGH, CFGXXVPCSRXTESTPSUDODETPAT2HIGH, reg_xxv_pcs_rx_test_psudo_pat2_high, cfgxxvpcsrxtestpsudodetpat2high);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_TEST_PSUDO_PAT2_HIGH, reg_xxv_pcs_rx_test_psudo_pat2_high);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat2_high_get(uint32_t *cfgxxvpcsrxtestpsudodetpat2high)
{
    uint32_t reg_xxv_pcs_rx_test_psudo_pat2_high=0;

#ifdef VALIDATE_PARMS
    if(!cfgxxvpcsrxtestpsudodetpat2high)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_TEST_PSUDO_PAT2_HIGH, reg_xxv_pcs_rx_test_psudo_pat2_high);

    *cfgxxvpcsrxtestpsudodetpat2high = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_TEST_PSUDO_PAT2_HIGH, CFGXXVPCSRXTESTPSUDODETPAT2HIGH, reg_xxv_pcs_rx_test_psudo_pat2_high);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_err0_inject_cnt_set(uint32_t xxvpcserr0injectcnt)
{
    uint32_t reg_xxv_pcs_err0_inject_cnt=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_err0_inject_cnt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_ERR0_INJECT_CNT, XXVPCSERR0INJECTCNT, reg_xxv_pcs_err0_inject_cnt, xxvpcserr0injectcnt);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_ERR0_INJECT_CNT, reg_xxv_pcs_err0_inject_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_err0_inject_cnt_get(uint32_t *xxvpcserr0injectcnt)
{
    uint32_t reg_xxv_pcs_err0_inject_cnt=0;

#ifdef VALIDATE_PARMS
    if(!xxvpcserr0injectcnt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_ERR0_INJECT_CNT, reg_xxv_pcs_err0_inject_cnt);

    *xxvpcserr0injectcnt = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_ERR0_INJECT_CNT, XXVPCSERR0INJECTCNT, reg_xxv_pcs_err0_inject_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_err1_inject_cnt_set(uint32_t xxvpcserr1injectcnt)
{
    uint32_t reg_xxv_pcs_err1_inject_cnt=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_pcs_err1_inject_cnt = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_ERR1_INJECT_CNT, XXVPCSERR1INJECTCNT, reg_xxv_pcs_err1_inject_cnt, xxvpcserr1injectcnt);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_ERR1_INJECT_CNT, reg_xxv_pcs_err1_inject_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_err1_inject_cnt_get(uint32_t *xxvpcserr1injectcnt)
{
    uint32_t reg_xxv_pcs_err1_inject_cnt=0;

#ifdef VALIDATE_PARMS
    if(!xxvpcserr1injectcnt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_ERR1_INJECT_CNT, reg_xxv_pcs_err1_inject_cnt);

    *xxvpcserr1injectcnt = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_ERR1_INJECT_CNT, XXVPCSERR1INJECTCNT, reg_xxv_pcs_err1_inject_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_bm_frmr_rogue_onu_detect_set(const wan_pcs0_xxv_pcs_rx_bm_frmr_rogue_onu_detect *xxv_pcs_rx_bm_frmr_rogue_onu_detect)
{
    uint32_t reg_xxv_pcs_rx_bm_frmr_rogue_onu_detect=0;

#ifdef VALIDATE_PARMS
    if(!xxv_pcs_rx_bm_frmr_rogue_onu_detect)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xxv_pcs_rx_bm_frmr_rogue_onu_detect->cfg_rogue_onu_hamming >= _7BITS_MAX_VAL_) ||
       (xxv_pcs_rx_bm_frmr_rogue_onu_detect->cfg_rogue_onu_pattern >= _2BITS_MAX_VAL_) ||
       (xxv_pcs_rx_bm_frmr_rogue_onu_detect->cfg_rogue_onu_index_slot_en >= _1BITS_MAX_VAL_) ||
       (xxv_pcs_rx_bm_frmr_rogue_onu_detect->cfg_rogue_onu_unassigned_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_pcs_rx_bm_frmr_rogue_onu_detect = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT, CFG_ROGUE_ONU_INDEX, reg_xxv_pcs_rx_bm_frmr_rogue_onu_detect, xxv_pcs_rx_bm_frmr_rogue_onu_detect->cfg_rogue_onu_index);
    reg_xxv_pcs_rx_bm_frmr_rogue_onu_detect = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT, CFG_ROGUE_ONU_HAMMING, reg_xxv_pcs_rx_bm_frmr_rogue_onu_detect, xxv_pcs_rx_bm_frmr_rogue_onu_detect->cfg_rogue_onu_hamming);
    reg_xxv_pcs_rx_bm_frmr_rogue_onu_detect = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT, CFG_ROGUE_ONU_PATTERN, reg_xxv_pcs_rx_bm_frmr_rogue_onu_detect, xxv_pcs_rx_bm_frmr_rogue_onu_detect->cfg_rogue_onu_pattern);
    reg_xxv_pcs_rx_bm_frmr_rogue_onu_detect = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT, CFG_ROGUE_ONU_INDEX_SLOT_EN, reg_xxv_pcs_rx_bm_frmr_rogue_onu_detect, xxv_pcs_rx_bm_frmr_rogue_onu_detect->cfg_rogue_onu_index_slot_en);
    reg_xxv_pcs_rx_bm_frmr_rogue_onu_detect = RU_FIELD_SET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT, CFG_ROGUE_ONU_UNASSIGNED_EN, reg_xxv_pcs_rx_bm_frmr_rogue_onu_detect, xxv_pcs_rx_bm_frmr_rogue_onu_detect->cfg_rogue_onu_unassigned_en);

    RU_REG_WRITE(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT, reg_xxv_pcs_rx_bm_frmr_rogue_onu_detect);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_bm_frmr_rogue_onu_detect_get(wan_pcs0_xxv_pcs_rx_bm_frmr_rogue_onu_detect *xxv_pcs_rx_bm_frmr_rogue_onu_detect)
{
    uint32_t reg_xxv_pcs_rx_bm_frmr_rogue_onu_detect=0;

#ifdef VALIDATE_PARMS
    if(!xxv_pcs_rx_bm_frmr_rogue_onu_detect)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT, reg_xxv_pcs_rx_bm_frmr_rogue_onu_detect);

    xxv_pcs_rx_bm_frmr_rogue_onu_detect->cfg_rogue_onu_index = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT, CFG_ROGUE_ONU_INDEX, reg_xxv_pcs_rx_bm_frmr_rogue_onu_detect);
    xxv_pcs_rx_bm_frmr_rogue_onu_detect->cfg_rogue_onu_hamming = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT, CFG_ROGUE_ONU_HAMMING, reg_xxv_pcs_rx_bm_frmr_rogue_onu_detect);
    xxv_pcs_rx_bm_frmr_rogue_onu_detect->cfg_rogue_onu_pattern = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT, CFG_ROGUE_ONU_PATTERN, reg_xxv_pcs_rx_bm_frmr_rogue_onu_detect);
    xxv_pcs_rx_bm_frmr_rogue_onu_detect->cfg_rogue_onu_index_slot_en = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT, CFG_ROGUE_ONU_INDEX_SLOT_EN, reg_xxv_pcs_rx_bm_frmr_rogue_onu_detect);
    xxv_pcs_rx_bm_frmr_rogue_onu_detect->cfg_rogue_onu_unassigned_en = RU_FIELD_GET(0, WAN_PCS0, XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT, CFG_ROGUE_ONU_UNASSIGNED_EN, reg_xxv_pcs_rx_bm_frmr_rogue_onu_detect);

    return BDMF_ERR_OK;
}

#ifdef USE_BDMF_SHELL
enum
{
    BDMF_xxv_pcs_soft_reset,
    BDMF_xxv_pcs_rx_int,
    BDMF_xxv_pcs_rx_int_mask,
    BDMF_xxv_pcs_rx_common_frmr_ctrl,
    BDMF_xxv_pcs_rx_bm_frmr_ctrl,
    BDMF_xxv_pcs_rx_bm_frmr_burst_timers,
    BDMF_xxv_pcs_rx_cm_frmr_ctrl,
    BDMF_xxv_pcs_rx_cwb_ctrl,
    BDMF_xxv_pcs_rx_dscram_ctl,
    BDMF_xxv_pcs_rx_dscram_seed_0,
    BDMF_xxv_pcs_rx_dscram_seed_1,
    BDMF_xxv_pcs_rx_xcode_ctrl,
    BDMF_xxv_pcs_rx_64b66b_start_cnt,
    BDMF_xxv_pcs_rx_64b66b_dec_err_cnt,
    BDMF_xxv_pcs_rx_64b66b_stop_cnt,
    BDMF_xxv_pcs_rx_ae_pcs_ctl,
    BDMF_xxv_pcs_rx_ae_sync_ctl,
    BDMF_xxv_pcs_rx_ae_sync_status,
    BDMF_xxv_pcs_rx_ae_fec_sym_alarm,
    BDMF_xxv_pcs_rx_ae_fec_sym_err,
    BDMF_xxv_pcs_rx_ae_fec_bit_err,
    BDMF_xxv_pcs_rx_ae_fec_unc_err,
    BDMF_xxv_pcs_rx_ae_fec_cor_err,
    BDMF_xxv_pcs_rx_ae_decode_chk,
    BDMF_xxv_pcs_rx_ae_interupt,
    BDMF_xxv_pcs_rx_ae_int_mask,
    BDMF_xxv_pcs_tx_interupt,
    BDMF_xxv_pcs_tx_int_mask,
    BDMF_xxv_pcs_tx_ctl,
    BDMF_xxv_pcs_tx_ctl_2,
    BDMF_xxv_pcs_tx_frame,
    BDMF_xxv_pcs_tx_laser_delay,
    BDMF_xxv_pcs_tx_ber_inject_1,
    BDMF_xxv_pcs_tx_ber_inject_2,
    BDMF_xxv_pcs_tx_ber_inject_3,
    BDMF_xxv_pcs_tx_ber_inject_4,
    BDMF_xxv_pcs_tx_sync_cnt,
    BDMF_xxv_pcs_tx_bd_cnt,
    BDMF_xxv_pcs_tx_sp1_1,
    BDMF_xxv_pcs_tx_sp1_2,
    BDMF_xxv_pcs_tx_sp1_3,
    BDMF_xxv_pcs_tx_sp1_4,
    BDMF_xxv_pcs_tx_sp1_5,
    BDMF_xxv_pcs_tx_sp1_6,
    BDMF_xxv_pcs_tx_sp1_7,
    BDMF_xxv_pcs_tx_sp1_8,
    BDMF_xxv_pcs_tx_sp1_9,
    BDMF_xxv_pcs_tx_sp2_1,
    BDMF_xxv_pcs_tx_sp2_2,
    BDMF_xxv_pcs_tx_sp2_3,
    BDMF_xxv_pcs_tx_sp2_4,
    BDMF_xxv_pcs_tx_sp2_5,
    BDMF_xxv_pcs_tx_sp2_6,
    BDMF_xxv_pcs_tx_sp2_7,
    BDMF_xxv_pcs_tx_sp2_8,
    BDMF_xxv_pcs_tx_sp2_9,
    BDMF_xxv_pcs_tx_bd_1,
    BDMF_xxv_pcs_tx_bd_2,
    BDMF_xxv_pcs_tx_bd_3,
    BDMF_xxv_pcs_tx_bd_4,
    BDMF_xxv_pcs_tx_bd_5,
    BDMF_xxv_pcs_tx_bd_6,
    BDMF_xxv_pcs_tx_bd_7,
    BDMF_xxv_pcs_tx_bd_8,
    BDMF_xxv_pcs_tx_bd_9,
    BDMF_xxv_pcs_tx_ebd_1,
    BDMF_xxv_pcs_tx_ebd_2,
    BDMF_xxv_pcs_tx_ebd_3,
    BDMF_xxv_pcs_tx_ebd_4,
    BDMF_xxv_pcs_tx_ebd_5,
    BDMF_xxv_pcs_tx_ebd_6,
    BDMF_xxv_pcs_tx_ebd_7,
    BDMF_xxv_pcs_tx_ebd_8,
    BDMF_xxv_pcs_tx_ebd_9,
    BDMF_xxv_pcs_tx_ibi_1,
    BDMF_xxv_pcs_tx_ibi_2,
    BDMF_xxv_pcs_tx_ibi_3,
    BDMF_xxv_pcs_tx_ibi_4,
    BDMF_xxv_pcs_tx_ibi_5,
    BDMF_xxv_pcs_tx_ibi_6,
    BDMF_xxv_pcs_tx_ibi_7,
    BDMF_xxv_pcs_tx_ibi_8,
    BDMF_xxv_pcs_tx_ibi_9,
    BDMF_xxv_pcs_tx_marker_1,
    BDMF_xxv_pcs_tx_marker_2,
    BDMF_xxv_pcs_tx_marker_3,
    BDMF_xxv_pcs_tx_marker_4,
    BDMF_xxv_pcs_tx_marker_5,
    BDMF_xxv_pcs_tx_marker_6,
    BDMF_xxv_pcs_tx_marker_7,
    BDMF_xxv_pcs_tx_marker_8,
    BDMF_xxv_pcs_tx_marker_9,
    BDMF_xxv_ldpc_ctl,
    BDMF_xxv_pcs_spare_0,
    BDMF_xxv_pcs_spare_1,
    BDMF_xxv_pcs_rx_frmr_status,
    BDMF_xxv_pcs_rx_sdb_cnt,
    BDMF_xxv_pcs_rx_edb_cnt,
    BDMF_xxv_pcs_rx_frmr_cnt,
    BDMF_xxv_pcs_rx_fec_cnt,
    BDMF_xxv_pcs_tx_lls_ctrl,
    BDMF_xxv_pcs_tx_lls_data0,
    BDMF_xxv_pcs_tx_lls_data1,
    BDMF_xxv_pcs_tx_lls_rate,
    BDMF_xxv_pcs_tx_lls_offset_low,
    BDMF_xxv_pcs_tx_lls_offset_high,
    BDMF_xxv_pcs_tx_lls_timestamp,
    BDMF_xxv_pcs_tx_lls_tx_ts64_low,
    BDMF_xxv_pcs_tx_lls_tx_ts64_high,
    BDMF_xxv_pcs_tx_lls_rx_ts64_low,
    BDMF_xxv_pcs_tx_lls_rx_ts64_high,
    BDMF_xxv_pcs_rx_lls_ctrl,
    BDMF_xxv_pcs_rx_lls_data0,
    BDMF_xxv_pcs_rx_lls_data1,
    BDMF_xxv_pcs_tx_test_gen_ctl,
    BDMF_xxv_pcs_tx_test_gen_sh,
    BDMF_xxv_pcs_tx_test_gen_seed_low,
    BDMF_xxv_pcs_tx_test_gen_seed_high,
    BDMF_xxv_pcs_tx_test_gen_data_low,
    BDMF_xxv_pcs_tx_test_gen_data_high,
    BDMF_xxv_pcs_rx_test_ctl,
    BDMF_xxv_pcs_rx_psudo_stat,
    BDMF_xxv_pcs_rx_psudo_err_cnt,
    BDMF_xxv_pcs_rx_test_psudo_pat_sh,
    BDMF_xxv_pcs_rx_test_psudo_pat1_low,
    BDMF_xxv_pcs_rx_test_psudo_pat1_high,
    BDMF_xxv_pcs_rx_test_psudo_pat2_low,
    BDMF_xxv_pcs_rx_test_psudo_pat2_high,
    BDMF_xxv_pcs_err0_inject_cnt,
    BDMF_xxv_pcs_err1_inject_cnt,
    BDMF_xxv_pcs_rx_bm_frmr_rogue_onu_detect,
};

typedef enum
{
    bdmf_address_xxv_pcs_soft_reset,
    bdmf_address_xxv_pcs_rx_int,
    bdmf_address_xxv_pcs_rx_int_mask,
    bdmf_address_xxv_pcs_rx_common_frmr_ctrl,
    bdmf_address_xxv_pcs_rx_bm_frmr_ctrl,
    bdmf_address_xxv_pcs_rx_bm_frmr_burst_timers,
    bdmf_address_xxv_pcs_rx_cm_frmr_ctrl,
    bdmf_address_xxv_pcs_rx_cwb_ctrl,
    bdmf_address_xxv_pcs_rx_dscram_ctl,
    bdmf_address_xxv_pcs_rx_dscram_seed_0,
    bdmf_address_xxv_pcs_rx_dscram_seed_1,
    bdmf_address_xxv_pcs_rx_xcode_ctrl,
    bdmf_address_xxv_pcs_rx_64b66b_start_cnt,
    bdmf_address_xxv_pcs_rx_64b66b_dec_err_cnt,
    bdmf_address_xxv_pcs_rx_64b66b_stop_cnt,
    bdmf_address_xxv_pcs_rx_ae_pcs_ctl,
    bdmf_address_xxv_pcs_rx_ae_sync_ctl,
    bdmf_address_xxv_pcs_rx_ae_sync_status,
    bdmf_address_xxv_pcs_rx_ae_fec_sym_alarm,
    bdmf_address_xxv_pcs_rx_ae_fec_sym_err,
    bdmf_address_xxv_pcs_rx_ae_fec_bit_err,
    bdmf_address_xxv_pcs_rx_ae_fec_unc_err,
    bdmf_address_xxv_pcs_rx_ae_fec_cor_err,
    bdmf_address_xxv_pcs_rx_ae_decode_chk,
    bdmf_address_xxv_pcs_rx_ae_interupt,
    bdmf_address_xxv_pcs_rx_ae_int_mask,
    bdmf_address_xxv_pcs_tx_interupt,
    bdmf_address_xxv_pcs_tx_int_mask,
    bdmf_address_xxv_pcs_tx_ctl,
    bdmf_address_xxv_pcs_tx_ctl_2,
    bdmf_address_xxv_pcs_tx_frame,
    bdmf_address_xxv_pcs_tx_laser_delay,
    bdmf_address_xxv_pcs_tx_ber_inject_1,
    bdmf_address_xxv_pcs_tx_ber_inject_2,
    bdmf_address_xxv_pcs_tx_ber_inject_3,
    bdmf_address_xxv_pcs_tx_ber_inject_4,
    bdmf_address_xxv_pcs_tx_sync_cnt,
    bdmf_address_xxv_pcs_tx_bd_cnt,
    bdmf_address_xxv_pcs_tx_sp1_1,
    bdmf_address_xxv_pcs_tx_sp1_2,
    bdmf_address_xxv_pcs_tx_sp1_3,
    bdmf_address_xxv_pcs_tx_sp1_4,
    bdmf_address_xxv_pcs_tx_sp1_5,
    bdmf_address_xxv_pcs_tx_sp1_6,
    bdmf_address_xxv_pcs_tx_sp1_7,
    bdmf_address_xxv_pcs_tx_sp1_8,
    bdmf_address_xxv_pcs_tx_sp1_9,
    bdmf_address_xxv_pcs_tx_sp2_1,
    bdmf_address_xxv_pcs_tx_sp2_2,
    bdmf_address_xxv_pcs_tx_sp2_3,
    bdmf_address_xxv_pcs_tx_sp2_4,
    bdmf_address_xxv_pcs_tx_sp2_5,
    bdmf_address_xxv_pcs_tx_sp2_6,
    bdmf_address_xxv_pcs_tx_sp2_7,
    bdmf_address_xxv_pcs_tx_sp2_8,
    bdmf_address_xxv_pcs_tx_sp2_9,
    bdmf_address_xxv_pcs_tx_bd_1,
    bdmf_address_xxv_pcs_tx_bd_2,
    bdmf_address_xxv_pcs_tx_bd_3,
    bdmf_address_xxv_pcs_tx_bd_4,
    bdmf_address_xxv_pcs_tx_bd_5,
    bdmf_address_xxv_pcs_tx_bd_6,
    bdmf_address_xxv_pcs_tx_bd_7,
    bdmf_address_xxv_pcs_tx_bd_8,
    bdmf_address_xxv_pcs_tx_bd_9,
    bdmf_address_xxv_pcs_tx_ebd_1,
    bdmf_address_xxv_pcs_tx_ebd_2,
    bdmf_address_xxv_pcs_tx_ebd_3,
    bdmf_address_xxv_pcs_tx_ebd_4,
    bdmf_address_xxv_pcs_tx_ebd_5,
    bdmf_address_xxv_pcs_tx_ebd_6,
    bdmf_address_xxv_pcs_tx_ebd_7,
    bdmf_address_xxv_pcs_tx_ebd_8,
    bdmf_address_xxv_pcs_tx_ebd_9,
    bdmf_address_xxv_pcs_tx_ibi_1,
    bdmf_address_xxv_pcs_tx_ibi_2,
    bdmf_address_xxv_pcs_tx_ibi_3,
    bdmf_address_xxv_pcs_tx_ibi_4,
    bdmf_address_xxv_pcs_tx_ibi_5,
    bdmf_address_xxv_pcs_tx_ibi_6,
    bdmf_address_xxv_pcs_tx_ibi_7,
    bdmf_address_xxv_pcs_tx_ibi_8,
    bdmf_address_xxv_pcs_tx_ibi_9,
    bdmf_address_xxv_pcs_tx_marker_1,
    bdmf_address_xxv_pcs_tx_marker_2,
    bdmf_address_xxv_pcs_tx_marker_3,
    bdmf_address_xxv_pcs_tx_marker_4,
    bdmf_address_xxv_pcs_tx_marker_5,
    bdmf_address_xxv_pcs_tx_marker_6,
    bdmf_address_xxv_pcs_tx_marker_7,
    bdmf_address_xxv_pcs_tx_marker_8,
    bdmf_address_xxv_pcs_tx_marker_9,
    bdmf_address_xxv_ldpc_ctl,
    bdmf_address_xxv_pcs_spare_0,
    bdmf_address_xxv_pcs_spare_1,
    bdmf_address_xxv_pcs_rx_frmr_status,
    bdmf_address_xxv_pcs_rx_sdb_cnt,
    bdmf_address_xxv_pcs_rx_edb_cnt,
    bdmf_address_xxv_pcs_rx_frmr_cnt,
    bdmf_address_xxv_pcs_rx_fec_cnt,
    bdmf_address_xxv_pcs_tx_lls_ctrl,
    bdmf_address_xxv_pcs_tx_lls_data0,
    bdmf_address_xxv_pcs_tx_lls_data1,
    bdmf_address_xxv_pcs_tx_lls_rate,
    bdmf_address_xxv_pcs_tx_lls_offset_low,
    bdmf_address_xxv_pcs_tx_lls_offset_high,
    bdmf_address_xxv_pcs_tx_lls_timestamp,
    bdmf_address_xxv_pcs_tx_lls_tx_ts64_low,
    bdmf_address_xxv_pcs_tx_lls_tx_ts64_high,
    bdmf_address_xxv_pcs_tx_lls_rx_ts64_low,
    bdmf_address_xxv_pcs_tx_lls_rx_ts64_high,
    bdmf_address_xxv_pcs_rx_lls_ctrl,
    bdmf_address_xxv_pcs_rx_lls_data0,
    bdmf_address_xxv_pcs_rx_lls_data1,
    bdmf_address_xxv_pcs_tx_test_gen_ctl,
    bdmf_address_xxv_pcs_tx_test_gen_sh,
    bdmf_address_xxv_pcs_tx_test_gen_seed_low,
    bdmf_address_xxv_pcs_tx_test_gen_seed_high,
    bdmf_address_xxv_pcs_tx_test_gen_data_low,
    bdmf_address_xxv_pcs_tx_test_gen_data_high,
    bdmf_address_xxv_pcs_rx_test_ctl,
    bdmf_address_xxv_pcs_rx_psudo_stat,
    bdmf_address_xxv_pcs_rx_psudo_err_cnt,
    bdmf_address_xxv_pcs_rx_test_psudo_pat_sh,
    bdmf_address_xxv_pcs_rx_test_psudo_pat1_low,
    bdmf_address_xxv_pcs_rx_test_psudo_pat1_high,
    bdmf_address_xxv_pcs_rx_test_psudo_pat2_low,
    bdmf_address_xxv_pcs_rx_test_psudo_pat2_high,
    bdmf_address_xxv_pcs_err0_inject_cnt,
    bdmf_address_xxv_pcs_err1_inject_cnt,
    bdmf_address_xxv_pcs_rx_bm_frmr_rogue_onu_detect,
}
bdmf_address;

static int bcm_wan_pcs0_cli_set(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err;

    switch(parm[0].value.unumber)
    {
    case BDMF_xxv_pcs_soft_reset:
        err = ag_drv_wan_pcs0_xxv_pcs_soft_reset_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case BDMF_xxv_pcs_rx_int:
    {
        wan_pcs0_xxv_pcs_rx_int xxv_pcs_rx_int = { .int_no_sbd_in_gnt_window=parm[1].value.unumber, .int_no_ebd_after_sbd_in_window=parm[2].value.unumber, .intxxvpcsrxtestpsudoerr=parm[3].value.unumber, .intxxvpcsrxtestpsudolock=parm[4].value.unumber, .int_onu_index_detect=parm[5].value.unumber, .int_unassign_detect=parm[6].value.unumber, .int_max_time_expired=parm[7].value.unumber, .int_cwb_input_ovrn=parm[8].value.unumber, .int_cwb_ts_fifo_ovrn=parm[9].value.unumber, .int_frmr_ts_fifo_ovrn=parm[10].value.unumber, .int_frmr_inbuf_ovrn=parm[11].value.unumber, .int_frmr_lock_cm=parm[12].value.unumber, .int_frmr_lock_bm=parm[13].value.unumber};
        err = ag_drv_wan_pcs0_xxv_pcs_rx_int_set(&xxv_pcs_rx_int);
        break;
    }
    case BDMF_xxv_pcs_rx_int_mask:
    {
        wan_pcs0_xxv_pcs_rx_int_mask xxv_pcs_rx_int_mask = { .int_no_sbd_in_gnt_window_mask=parm[1].value.unumber, .int_no_ebd_after_sbd_in_window_mask=parm[2].value.unumber, .intxxvpcsrxtestpsudoerrmask=parm[3].value.unumber, .intxxvpcsrxtestpsudolockmask=parm[4].value.unumber, .int_onu_index_detect_mask=parm[5].value.unumber, .int_unassign_detect_mask=parm[6].value.unumber, .int_max_time_expired_mask=parm[7].value.unumber, .int_cwb_input_ovrn_mask=parm[8].value.unumber, .int_cwb_ts_fifo_ovrn_mask=parm[9].value.unumber, .int_frmr_ts_fifo_ovrn_mask=parm[10].value.unumber, .int_frmr_inbuf_ovrn_mask=parm[11].value.unumber, .int_frmr_lock_cm_mask=parm[12].value.unumber, .int_frmr_lock_bm_mask=parm[13].value.unumber};
        err = ag_drv_wan_pcs0_xxv_pcs_rx_int_mask_set(&xxv_pcs_rx_int_mask);
        break;
    }
    case BDMF_xxv_pcs_rx_common_frmr_ctrl:
        err = ag_drv_wan_pcs0_xxv_pcs_rx_common_frmr_ctrl_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case BDMF_xxv_pcs_rx_bm_frmr_ctrl:
    {
        wan_pcs0_xxv_pcs_rx_bm_frmr_ctrl xxv_pcs_rx_bm_frmr_ctrl = { .cfg_bm_sbd_codeword_window=parm[1].value.unumber, .cfg_bm_sbd_codeword_window_en=parm[2].value.unumber, .cfg_bm_force_lock=parm[3].value.unumber, .cfg_bm_force_unlock=parm[4].value.unumber, .cfg_bm_ebd_hamming_dist=parm[5].value.unumber, .cfg_bm_sbd_hamming_dist=parm[6].value.unumber};
        err = ag_drv_wan_pcs0_xxv_pcs_rx_bm_frmr_ctrl_set(&xxv_pcs_rx_bm_frmr_ctrl);
        break;
    }
    case BDMF_xxv_pcs_rx_bm_frmr_burst_timers:
    {
        wan_pcs0_xxv_pcs_rx_bm_frmr_burst_timers xxv_pcs_rx_bm_frmr_burst_timers = { .cfg_bm_ebd_hunt_cnt=parm[1].value.unumber, .cfg_bm_lock_once_per_burst=parm[2].value.unumber, .cfg_bm_sob_hunt_be_dis=parm[3].value.unumber, .cfg_bm_sob_hunt_win_en=parm[4].value.unumber, .cfg_bm_sob_hunt_max=parm[5].value.unumber, .cfg_bm_sob_hunt_min=parm[6].value.unumber};
        err = ag_drv_wan_pcs0_xxv_pcs_rx_bm_frmr_burst_timers_set(&xxv_pcs_rx_bm_frmr_burst_timers);
        break;
    }
    case BDMF_xxv_pcs_rx_cm_frmr_ctrl:
        err = ag_drv_wan_pcs0_xxv_pcs_rx_cm_frmr_ctrl_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case BDMF_xxv_pcs_rx_cwb_ctrl:
        err = ag_drv_wan_pcs0_xxv_pcs_rx_cwb_ctrl_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_rx_dscram_ctl:
        err = ag_drv_wan_pcs0_xxv_pcs_rx_dscram_ctl_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_pcs_rx_dscram_seed_0:
        err = ag_drv_wan_pcs0_xxv_pcs_rx_dscram_seed_0_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_rx_dscram_seed_1:
        err = ag_drv_wan_pcs0_xxv_pcs_rx_dscram_seed_1_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_rx_xcode_ctrl:
        err = ag_drv_wan_pcs0_xxv_pcs_rx_xcode_ctrl_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_rx_64b66b_start_cnt:
        err = ag_drv_wan_pcs0_xxv_pcs_rx_64b66b_start_cnt_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_rx_64b66b_dec_err_cnt:
        err = ag_drv_wan_pcs0_xxv_pcs_rx_64b66b_dec_err_cnt_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_rx_64b66b_stop_cnt:
        err = ag_drv_wan_pcs0_xxv_pcs_rx_64b66b_stop_cnt_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_rx_ae_pcs_ctl:
    {
        wan_pcs0_xxv_pcs_rx_ae_pcs_ctl xxv_pcs_rx_ae_pcs_ctl = { .cfgminipg4=parm[1].value.unumber, .cfg3badcwdisable=parm[2].value.unumber, .cfgdiffdecode=parm[3].value.unumber, .cfgrxpcsmode=parm[4].value.unumber, .cfgpcsrx64b66bdecbypas=parm[5].value.unumber, .cfgpcsrxdscrambypas=parm[6].value.unumber, .cfgrs528decodedisable=parm[7].value.unumber, .cfgtxrxloopback=parm[8].value.unumber, .cfglinebitswap=parm[9].value.unumber, .cfgbitswap=parm[10].value.unumber};
        err = ag_drv_wan_pcs0_xxv_pcs_rx_ae_pcs_ctl_set(&xxv_pcs_rx_ae_pcs_ctl);
        break;
    }
    case BDMF_xxv_pcs_rx_ae_sync_ctl:
    {
        wan_pcs0_xxv_pcs_rx_ae_sync_ctl xxv_pcs_rx_ae_sync_ctl = { .cfgsyncoutcnt=parm[1].value.unumber, .cfgsyncincnt=parm[2].value.unumber, .cfgforcesyncpos=parm[3].value.unumber, .cfgfastlock=parm[4].value.unumber, .cfgrapidlock=parm[5].value.unumber, .cfgforceresync=parm[6].value.unumber, .cfgforcesync=parm[7].value.unumber};
        err = ag_drv_wan_pcs0_xxv_pcs_rx_ae_sync_ctl_set(&xxv_pcs_rx_ae_sync_ctl);
        break;
    }
    case BDMF_xxv_pcs_rx_ae_fec_sym_alarm:
        err = ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_sym_alarm_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_pcs_rx_ae_fec_sym_err:
        err = ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_sym_err_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_rx_ae_fec_bit_err:
        err = ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_bit_err_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_rx_ae_fec_unc_err:
        err = ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_unc_err_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_rx_ae_fec_cor_err:
        err = ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_cor_err_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_rx_ae_decode_chk:
    {
        wan_pcs0_xxv_pcs_rx_ae_decode_chk xxv_pcs_rx_ae_decode_chk = { .cfgpcsrx64b66btdlay=parm[1].value.unumber, .cfgpcsrx64b66btmask1=parm[2].value.unumber, .cfgpcsrx64b66btmask0=parm[3].value.unumber, .cfgpcsrx64b66bsmask1=parm[4].value.unumber, .cfgpcsrx64b66bsmask0=parm[5].value.unumber};
        err = ag_drv_wan_pcs0_xxv_pcs_rx_ae_decode_chk_set(&xxv_pcs_rx_ae_decode_chk);
        break;
    }
    case BDMF_xxv_pcs_rx_ae_interupt:
    {
        wan_pcs0_xxv_pcs_rx_ae_interupt xxv_pcs_rx_ae_interupt = { .llssramsecflag=parm[1].value.unumber, .llsrxmsgoverflow=parm[2].value.unumber, .llsrxmsgnotempty=parm[3].value.unumber, .lowber=parm[4].value.unumber, .highber=parm[5].value.unumber, .intrsoutunderflow=parm[6].value.unumber, .intrsoutoverflow=parm[7].value.unumber, .intrsfrmrunderflow=parm[8].value.unumber, .intrsfrmroverflow=parm[9].value.unumber, .xxvpcsrx64b66bdeccwlk=parm[10].value.unumber, .xxvpcsrxtwostop=parm[11].value.unumber, .xxvpcsrxtwostart=parm[12].value.unumber, .xxvpcsrx64b66bipgdet=parm[13].value.unumber, .xxvpcsrx64b66bdecerr=parm[14].value.unumber, .ecc_err_ram=parm[15].value.unumber, .fec_error=parm[16].value.unumber, .frmr66unlocked=parm[17].value.unumber, .frmr66unlockededge=parm[18].value.unumber, .frmr66locked=parm[19].value.unumber, .frmr66lockededge=parm[20].value.unumber, .frmrrsoutunlock=parm[21].value.unumber, .frmrrsoutunlockedge=parm[22].value.unumber, .frmrrsoutlock=parm[23].value.unumber, .frmrrsoutlockedge=parm[24].value.unumber, .frmrrsinunlock=parm[25].value.unumber, .frmrrsinunlockedge=parm[26].value.unumber, .frmrrsinlock=parm[27].value.unumber, .frmrrsinlockedge=parm[28].value.unumber};
        err = ag_drv_wan_pcs0_xxv_pcs_rx_ae_interupt_set(&xxv_pcs_rx_ae_interupt);
        break;
    }
    case BDMF_xxv_pcs_rx_ae_int_mask:
    {
        wan_pcs0_xxv_pcs_rx_ae_int_mask xxv_pcs_rx_ae_int_mask = { .llssramsecflagmask=parm[1].value.unumber, .llsrxmsgoverflowmask=parm[2].value.unumber, .llsrxmsgnotemptymask=parm[3].value.unumber, .lowbermask=parm[4].value.unumber, .highbermask=parm[5].value.unumber, .intrsoutunderflowmask=parm[6].value.unumber, .intrsoutoverflowmask=parm[7].value.unumber, .intrsfrmrunderflowmask=parm[8].value.unumber, .intrsfrmroverflowmask=parm[9].value.unumber, .xxvpcsrx64b66bdeccwlkmask=parm[10].value.unumber, .xxvpcsrxtwostopmask=parm[11].value.unumber, .xxvpcsrxtwostartmask=parm[12].value.unumber, .xxvpcsrx64b66bipgdetmask=parm[13].value.unumber, .xxvpcsrx64b66bdecerrmask=parm[14].value.unumber, .ecc_err_rammask=parm[15].value.unumber, .fec_errormask=parm[16].value.unumber, .frmr66unlockedmask=parm[17].value.unumber, .frmr66unlockededgemask=parm[18].value.unumber, .frmr66lockedmask=parm[19].value.unumber, .frmr66lockededgemask=parm[20].value.unumber, .frmrrsoutunlockmask=parm[21].value.unumber, .frmrrsoutunlockedgemask=parm[22].value.unumber, .frmrrsoutlockmask=parm[23].value.unumber, .frmrrsoutlockedgemask=parm[24].value.unumber, .frmrrsinunlockmask=parm[25].value.unumber, .frmrrsinunlockedgemask=parm[26].value.unumber, .frmrrsinlockmask=parm[27].value.unumber, .frmrrsinlockedgemask=parm[28].value.unumber};
        err = ag_drv_wan_pcs0_xxv_pcs_rx_ae_int_mask_set(&xxv_pcs_rx_ae_int_mask);
        break;
    }
    case BDMF_xxv_pcs_tx_interupt:
    {
        wan_pcs0_xxv_pcs_tx_interupt xxv_pcs_tx_interupt = { .int_ldpc_encoder=parm[1].value.unumber, .intparitymissalign=parm[2].value.unumber, .intdapagbunderflow=parm[3].value.unumber, .intdapagboverflow=parm[4].value.unumber, .intfecgbunderflow=parm[5].value.unumber, .intfecgboverflow=parm[6].value.unumber, .intoutlbgbunderflow=parm[7].value.unumber, .intoutlbgboverflow=parm[8].value.unumber, .intoutgbunderflow=parm[9].value.unumber, .intoutgboverflow=parm[10].value.unumber, .link_fault=parm[11].value.unumber, .int_xcode_4x66_1x257_invld_sh=parm[12].value.unumber, .laseroutdis=parm[13].value.unumber, .laseroutdisedge=parm[14].value.unumber, .laserouten=parm[15].value.unumber, .laseroutenedge=parm[16].value.unumber};
        err = ag_drv_wan_pcs0_xxv_pcs_tx_interupt_set(&xxv_pcs_tx_interupt);
        break;
    }
    case BDMF_xxv_pcs_tx_int_mask:
    {
        wan_pcs0_xxv_pcs_tx_int_mask xxv_pcs_tx_int_mask = { .int_ldpc_encoder_mask=parm[1].value.unumber, .intparitymissalignmask=parm[2].value.unumber, .intdapagbunderflowmask=parm[3].value.unumber, .intdapagboverflowmask=parm[4].value.unumber, .intfecgbunderflowmask=parm[5].value.unumber, .intfecgboverflowmask=parm[6].value.unumber, .intoutlbgbunderflowmask=parm[7].value.unumber, .intoutlbgboverflowmask=parm[8].value.unumber, .intoutgbunderflowmask=parm[9].value.unumber, .intoutgboverflowmask=parm[10].value.unumber, .link_faultmask=parm[11].value.unumber, .int_xcode_4x66_1x257_invld_shmask=parm[12].value.unumber, .laseroutdismask=parm[13].value.unumber, .laseroutdisedgemask=parm[14].value.unumber, .laseroutenmask=parm[15].value.unumber, .laseroutenedgemask=parm[16].value.unumber};
        err = ag_drv_wan_pcs0_xxv_pcs_tx_int_mask_set(&xxv_pcs_tx_int_mask);
        break;
    }
    case BDMF_xxv_pcs_tx_ctl:
    {
        wan_pcs0_xxv_pcs_tx_ctl xxv_pcs_tx_ctl = { .cfgbitalignout=parm[1].value.unumber, .cfgcl49orderdis=parm[2].value.unumber, .cfgldpcoutendianflip=parm[3].value.unumber, .cfgldpcinendianflip=parm[4].value.unumber, .cfgdiffencode=parm[5].value.unumber, .pcssm=parm[6].value.unumber, .cfgfullldpccw=parm[7].value.unumber, .cfgshortlaseron=parm[8].value.unumber, .cfgtxpcsmode=parm[9].value.unumber, .cfgenrmtfaultdet=parm[10].value.unumber, .cfglaseroff=parm[11].value.unumber, .cfglaseron=parm[12].value.unumber, .cfgrxtx64bloopback=parm[13].value.unumber, .cfgscrdisable=parm[14].value.unumber, .cfg10gup=parm[15].value.unumber, .cfgolt=parm[16].value.unumber};
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ctl_set(&xxv_pcs_tx_ctl);
        break;
    }
    case BDMF_xxv_pcs_tx_ctl_2:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ctl_2_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_frame:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_frame_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_laser_delay:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_laser_delay_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_ber_inject_1:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_1_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_ber_inject_2:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_2_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_ber_inject_3:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_3_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_ber_inject_4:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_4_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_sync_cnt:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sync_cnt_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_bd_cnt:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_bd_cnt_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_sp1_1:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp1_1_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_sp1_2:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp1_2_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_sp1_3:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp1_3_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_sp1_4:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp1_4_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_sp1_5:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp1_5_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_sp1_6:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp1_6_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_sp1_7:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp1_7_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_sp1_8:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp1_8_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_sp1_9:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp1_9_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_sp2_1:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp2_1_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_sp2_2:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp2_2_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_sp2_3:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp2_3_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_sp2_4:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp2_4_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_sp2_5:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp2_5_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_sp2_6:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp2_6_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_sp2_7:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp2_7_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_sp2_8:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp2_8_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_sp2_9:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp2_9_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_bd_1:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_bd_1_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_bd_2:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_bd_2_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_bd_3:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_bd_3_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_bd_4:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_bd_4_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_bd_5:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_bd_5_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_bd_6:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_bd_6_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_bd_7:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_bd_7_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_bd_8:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_bd_8_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_bd_9:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_bd_9_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_ebd_1:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ebd_1_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_ebd_2:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ebd_2_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_ebd_3:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ebd_3_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_ebd_4:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ebd_4_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_ebd_5:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ebd_5_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_ebd_6:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ebd_6_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_ebd_7:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ebd_7_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_ebd_8:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ebd_8_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_ebd_9:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ebd_9_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_ibi_1:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ibi_1_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_ibi_2:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ibi_2_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_ibi_3:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ibi_3_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_ibi_4:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ibi_4_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_ibi_5:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ibi_5_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_ibi_6:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ibi_6_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_ibi_7:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ibi_7_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_ibi_8:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ibi_8_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_ibi_9:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ibi_9_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_marker_1:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_marker_1_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_marker_2:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_marker_2_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_marker_3:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_marker_3_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_marker_4:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_marker_4_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_marker_5:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_marker_5_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_marker_6:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_marker_6_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_marker_7:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_marker_7_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_marker_8:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_marker_8_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_marker_9:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_marker_9_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_ldpc_ctl:
        err = ag_drv_wan_pcs0_xxv_ldpc_ctl_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_pcs_spare_0:
        err = ag_drv_wan_pcs0_xxv_pcs_spare_0_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_spare_1:
        err = ag_drv_wan_pcs0_xxv_pcs_spare_1_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_rx_sdb_cnt:
        err = ag_drv_wan_pcs0_xxv_pcs_rx_sdb_cnt_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_rx_edb_cnt:
        err = ag_drv_wan_pcs0_xxv_pcs_rx_edb_cnt_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_rx_frmr_cnt:
        err = ag_drv_wan_pcs0_xxv_pcs_rx_frmr_cnt_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_pcs_rx_fec_cnt:
        err = ag_drv_wan_pcs0_xxv_pcs_rx_fec_cnt_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_lls_ctrl:
    {
        wan_pcs0_xxv_pcs_tx_lls_ctrl xxv_pcs_tx_lls_ctrl = { .llstxdone=parm[1].value.unumber, .cfgllstxrpt=parm[2].value.unumber, .cfgllssubtractoffset=parm[3].value.unumber, .cfgllsusets64=parm[4].value.unumber, .cfgllsusets48=parm[5].value.unumber, .cfgllsppsen=parm[6].value.unumber, .cfgllstsupdate=parm[7].value.unumber, .cfgllsctcidlehdr=parm[8].value.unumber, .cfgllsctcidletshdr=parm[9].value.unumber, .cfgllsctcprehdr=parm[10].value.unumber, .cfgllsctcpretshdr=parm[11].value.unumber, .cfgllsorderedsettx=parm[12].value.unumber, .cfgllsamcctx=parm[13].value.unumber, .cfgllstimestamptx=parm[14].value.unumber, .cfgllstxpre=parm[15].value.unumber, .cfgllstxpreodd=parm[16].value.unumber, .cfgllstxidle=parm[17].value.unumber, .cfgllstxalways=parm[18].value.unumber};
        err = ag_drv_wan_pcs0_xxv_pcs_tx_lls_ctrl_set(&xxv_pcs_tx_lls_ctrl);
        break;
    }
    case BDMF_xxv_pcs_tx_lls_data0:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_lls_data0_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_lls_data1:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_lls_data1_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_lls_rate:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_lls_rate_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_lls_offset_low:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_lls_offset_low_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_lls_offset_high:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_lls_offset_high_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_rx_lls_ctrl:
    {
        wan_pcs0_xxv_pcs_rx_lls_ctrl xxv_pcs_rx_lls_ctrl = { .llsmsgrxdatavld=parm[1].value.unumber, .llsmsgrxtsvld=parm[2].value.unumber, .llsrxmsgempty=parm[3].value.unumber, .llsrxmsgfull=parm[4].value.unumber, .cfgllsorderedsetrx=parm[5].value.unumber, .cfgllsamccrx=parm[6].value.unumber, .cfgllstimestampenrx=parm[7].value.unumber, .cfgllsmsgack=parm[8].value.unumber};
        err = ag_drv_wan_pcs0_xxv_pcs_rx_lls_ctrl_set(&xxv_pcs_rx_lls_ctrl);
        break;
    }
    case BDMF_xxv_pcs_tx_test_gen_ctl:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_ctl_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_test_gen_sh:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_sh_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_test_gen_seed_low:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_seed_low_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_test_gen_seed_high:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_seed_high_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_test_gen_data_low:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_data_low_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_tx_test_gen_data_high:
        err = ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_data_high_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_rx_test_ctl:
        err = ag_drv_wan_pcs0_xxv_pcs_rx_test_ctl_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_rx_psudo_err_cnt:
        err = ag_drv_wan_pcs0_xxv_pcs_rx_psudo_err_cnt_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_rx_test_psudo_pat_sh:
        err = ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat_sh_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_rx_test_psudo_pat1_low:
        err = ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat1_low_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_rx_test_psudo_pat1_high:
        err = ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat1_high_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_rx_test_psudo_pat2_low:
        err = ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat2_low_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_rx_test_psudo_pat2_high:
        err = ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat2_high_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_err0_inject_cnt:
        err = ag_drv_wan_pcs0_xxv_pcs_err0_inject_cnt_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_err1_inject_cnt:
        err = ag_drv_wan_pcs0_xxv_pcs_err1_inject_cnt_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_pcs_rx_bm_frmr_rogue_onu_detect:
    {
        wan_pcs0_xxv_pcs_rx_bm_frmr_rogue_onu_detect xxv_pcs_rx_bm_frmr_rogue_onu_detect = { .cfg_rogue_onu_index=parm[1].value.unumber, .cfg_rogue_onu_hamming=parm[2].value.unumber, .cfg_rogue_onu_pattern=parm[3].value.unumber, .cfg_rogue_onu_index_slot_en=parm[4].value.unumber, .cfg_rogue_onu_unassigned_en=parm[5].value.unumber};
        err = ag_drv_wan_pcs0_xxv_pcs_rx_bm_frmr_rogue_onu_detect_set(&xxv_pcs_rx_bm_frmr_rogue_onu_detect);
        break;
    }
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

static int bcm_wan_pcs0_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err;

    switch(parm[0].value.unumber)
    {
    case BDMF_xxv_pcs_soft_reset:
    {
        bdmf_boolean xxv_pcs_rx_common_rst_n;
        bdmf_boolean xxv_pcs_tx_rst_n;
        bdmf_boolean xxv_pcs_rx_ae_rst_n;
        bdmf_boolean xxv_pcs_rx_rst_n;
        err = ag_drv_wan_pcs0_xxv_pcs_soft_reset_get(&xxv_pcs_rx_common_rst_n, &xxv_pcs_tx_rst_n, &xxv_pcs_rx_ae_rst_n, &xxv_pcs_rx_rst_n);
        bdmf_session_print(session, "xxv_pcs_rx_common_rst_n = %u = 0x%x\n", xxv_pcs_rx_common_rst_n, xxv_pcs_rx_common_rst_n);
        bdmf_session_print(session, "xxv_pcs_tx_rst_n = %u = 0x%x\n", xxv_pcs_tx_rst_n, xxv_pcs_tx_rst_n);
        bdmf_session_print(session, "xxv_pcs_rx_ae_rst_n = %u = 0x%x\n", xxv_pcs_rx_ae_rst_n, xxv_pcs_rx_ae_rst_n);
        bdmf_session_print(session, "xxv_pcs_rx_rst_n = %u = 0x%x\n", xxv_pcs_rx_rst_n, xxv_pcs_rx_rst_n);
        break;
    }
    case BDMF_xxv_pcs_rx_int:
    {
        wan_pcs0_xxv_pcs_rx_int xxv_pcs_rx_int;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_int_get(&xxv_pcs_rx_int);
        bdmf_session_print(session, "int_no_sbd_in_gnt_window = %u = 0x%x\n", xxv_pcs_rx_int.int_no_sbd_in_gnt_window, xxv_pcs_rx_int.int_no_sbd_in_gnt_window);
        bdmf_session_print(session, "int_no_ebd_after_sbd_in_window = %u = 0x%x\n", xxv_pcs_rx_int.int_no_ebd_after_sbd_in_window, xxv_pcs_rx_int.int_no_ebd_after_sbd_in_window);
        bdmf_session_print(session, "intxxvpcsrxtestpsudoerr = %u = 0x%x\n", xxv_pcs_rx_int.intxxvpcsrxtestpsudoerr, xxv_pcs_rx_int.intxxvpcsrxtestpsudoerr);
        bdmf_session_print(session, "intxxvpcsrxtestpsudolock = %u = 0x%x\n", xxv_pcs_rx_int.intxxvpcsrxtestpsudolock, xxv_pcs_rx_int.intxxvpcsrxtestpsudolock);
        bdmf_session_print(session, "int_onu_index_detect = %u = 0x%x\n", xxv_pcs_rx_int.int_onu_index_detect, xxv_pcs_rx_int.int_onu_index_detect);
        bdmf_session_print(session, "int_unassign_detect = %u = 0x%x\n", xxv_pcs_rx_int.int_unassign_detect, xxv_pcs_rx_int.int_unassign_detect);
        bdmf_session_print(session, "int_max_time_expired = %u = 0x%x\n", xxv_pcs_rx_int.int_max_time_expired, xxv_pcs_rx_int.int_max_time_expired);
        bdmf_session_print(session, "int_cwb_input_ovrn = %u = 0x%x\n", xxv_pcs_rx_int.int_cwb_input_ovrn, xxv_pcs_rx_int.int_cwb_input_ovrn);
        bdmf_session_print(session, "int_cwb_ts_fifo_ovrn = %u = 0x%x\n", xxv_pcs_rx_int.int_cwb_ts_fifo_ovrn, xxv_pcs_rx_int.int_cwb_ts_fifo_ovrn);
        bdmf_session_print(session, "int_frmr_ts_fifo_ovrn = %u = 0x%x\n", xxv_pcs_rx_int.int_frmr_ts_fifo_ovrn, xxv_pcs_rx_int.int_frmr_ts_fifo_ovrn);
        bdmf_session_print(session, "int_frmr_inbuf_ovrn = %u = 0x%x\n", xxv_pcs_rx_int.int_frmr_inbuf_ovrn, xxv_pcs_rx_int.int_frmr_inbuf_ovrn);
        bdmf_session_print(session, "int_frmr_lock_cm = %u = 0x%x\n", xxv_pcs_rx_int.int_frmr_lock_cm, xxv_pcs_rx_int.int_frmr_lock_cm);
        bdmf_session_print(session, "int_frmr_lock_bm = %u = 0x%x\n", xxv_pcs_rx_int.int_frmr_lock_bm, xxv_pcs_rx_int.int_frmr_lock_bm);
        break;
    }
    case BDMF_xxv_pcs_rx_int_mask:
    {
        wan_pcs0_xxv_pcs_rx_int_mask xxv_pcs_rx_int_mask;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_int_mask_get(&xxv_pcs_rx_int_mask);
        bdmf_session_print(session, "int_no_sbd_in_gnt_window_mask = %u = 0x%x\n", xxv_pcs_rx_int_mask.int_no_sbd_in_gnt_window_mask, xxv_pcs_rx_int_mask.int_no_sbd_in_gnt_window_mask);
        bdmf_session_print(session, "int_no_ebd_after_sbd_in_window_mask = %u = 0x%x\n", xxv_pcs_rx_int_mask.int_no_ebd_after_sbd_in_window_mask, xxv_pcs_rx_int_mask.int_no_ebd_after_sbd_in_window_mask);
        bdmf_session_print(session, "intxxvpcsrxtestpsudoerrmask = %u = 0x%x\n", xxv_pcs_rx_int_mask.intxxvpcsrxtestpsudoerrmask, xxv_pcs_rx_int_mask.intxxvpcsrxtestpsudoerrmask);
        bdmf_session_print(session, "intxxvpcsrxtestpsudolockmask = %u = 0x%x\n", xxv_pcs_rx_int_mask.intxxvpcsrxtestpsudolockmask, xxv_pcs_rx_int_mask.intxxvpcsrxtestpsudolockmask);
        bdmf_session_print(session, "int_onu_index_detect_mask = %u = 0x%x\n", xxv_pcs_rx_int_mask.int_onu_index_detect_mask, xxv_pcs_rx_int_mask.int_onu_index_detect_mask);
        bdmf_session_print(session, "int_unassign_detect_mask = %u = 0x%x\n", xxv_pcs_rx_int_mask.int_unassign_detect_mask, xxv_pcs_rx_int_mask.int_unassign_detect_mask);
        bdmf_session_print(session, "int_max_time_expired_mask = %u = 0x%x\n", xxv_pcs_rx_int_mask.int_max_time_expired_mask, xxv_pcs_rx_int_mask.int_max_time_expired_mask);
        bdmf_session_print(session, "int_cwb_input_ovrn_mask = %u = 0x%x\n", xxv_pcs_rx_int_mask.int_cwb_input_ovrn_mask, xxv_pcs_rx_int_mask.int_cwb_input_ovrn_mask);
        bdmf_session_print(session, "int_cwb_ts_fifo_ovrn_mask = %u = 0x%x\n", xxv_pcs_rx_int_mask.int_cwb_ts_fifo_ovrn_mask, xxv_pcs_rx_int_mask.int_cwb_ts_fifo_ovrn_mask);
        bdmf_session_print(session, "int_frmr_ts_fifo_ovrn_mask = %u = 0x%x\n", xxv_pcs_rx_int_mask.int_frmr_ts_fifo_ovrn_mask, xxv_pcs_rx_int_mask.int_frmr_ts_fifo_ovrn_mask);
        bdmf_session_print(session, "int_frmr_inbuf_ovrn_mask = %u = 0x%x\n", xxv_pcs_rx_int_mask.int_frmr_inbuf_ovrn_mask, xxv_pcs_rx_int_mask.int_frmr_inbuf_ovrn_mask);
        bdmf_session_print(session, "int_frmr_lock_cm_mask = %u = 0x%x\n", xxv_pcs_rx_int_mask.int_frmr_lock_cm_mask, xxv_pcs_rx_int_mask.int_frmr_lock_cm_mask);
        bdmf_session_print(session, "int_frmr_lock_bm_mask = %u = 0x%x\n", xxv_pcs_rx_int_mask.int_frmr_lock_bm_mask, xxv_pcs_rx_int_mask.int_frmr_lock_bm_mask);
        break;
    }
    case BDMF_xxv_pcs_rx_common_frmr_ctrl:
    {
        bdmf_boolean cfg_cm_persist_fail_dis;
        bdmf_boolean cfg_rx_10g_loopback_mode;
        bdmf_boolean cfg_rx_use_cm_framer;
        bdmf_boolean cfg_rx_diff_dec;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_common_frmr_ctrl_get(&cfg_cm_persist_fail_dis, &cfg_rx_10g_loopback_mode, &cfg_rx_use_cm_framer, &cfg_rx_diff_dec);
        bdmf_session_print(session, "cfg_cm_persist_fail_dis = %u = 0x%x\n", cfg_cm_persist_fail_dis, cfg_cm_persist_fail_dis);
        bdmf_session_print(session, "cfg_rx_10g_loopback_mode = %u = 0x%x\n", cfg_rx_10g_loopback_mode, cfg_rx_10g_loopback_mode);
        bdmf_session_print(session, "cfg_rx_use_cm_framer = %u = 0x%x\n", cfg_rx_use_cm_framer, cfg_rx_use_cm_framer);
        bdmf_session_print(session, "cfg_rx_diff_dec = %u = 0x%x\n", cfg_rx_diff_dec, cfg_rx_diff_dec);
        break;
    }
    case BDMF_xxv_pcs_rx_bm_frmr_ctrl:
    {
        wan_pcs0_xxv_pcs_rx_bm_frmr_ctrl xxv_pcs_rx_bm_frmr_ctrl;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_bm_frmr_ctrl_get(&xxv_pcs_rx_bm_frmr_ctrl);
        bdmf_session_print(session, "cfg_bm_sbd_codeword_window = %u = 0x%x\n", xxv_pcs_rx_bm_frmr_ctrl.cfg_bm_sbd_codeword_window, xxv_pcs_rx_bm_frmr_ctrl.cfg_bm_sbd_codeword_window);
        bdmf_session_print(session, "cfg_bm_sbd_codeword_window_en = %u = 0x%x\n", xxv_pcs_rx_bm_frmr_ctrl.cfg_bm_sbd_codeword_window_en, xxv_pcs_rx_bm_frmr_ctrl.cfg_bm_sbd_codeword_window_en);
        bdmf_session_print(session, "cfg_bm_force_lock = %u = 0x%x\n", xxv_pcs_rx_bm_frmr_ctrl.cfg_bm_force_lock, xxv_pcs_rx_bm_frmr_ctrl.cfg_bm_force_lock);
        bdmf_session_print(session, "cfg_bm_force_unlock = %u = 0x%x\n", xxv_pcs_rx_bm_frmr_ctrl.cfg_bm_force_unlock, xxv_pcs_rx_bm_frmr_ctrl.cfg_bm_force_unlock);
        bdmf_session_print(session, "cfg_bm_ebd_hamming_dist = %u = 0x%x\n", xxv_pcs_rx_bm_frmr_ctrl.cfg_bm_ebd_hamming_dist, xxv_pcs_rx_bm_frmr_ctrl.cfg_bm_ebd_hamming_dist);
        bdmf_session_print(session, "cfg_bm_sbd_hamming_dist = %u = 0x%x\n", xxv_pcs_rx_bm_frmr_ctrl.cfg_bm_sbd_hamming_dist, xxv_pcs_rx_bm_frmr_ctrl.cfg_bm_sbd_hamming_dist);
        break;
    }
    case BDMF_xxv_pcs_rx_bm_frmr_burst_timers:
    {
        wan_pcs0_xxv_pcs_rx_bm_frmr_burst_timers xxv_pcs_rx_bm_frmr_burst_timers;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_bm_frmr_burst_timers_get(&xxv_pcs_rx_bm_frmr_burst_timers);
        bdmf_session_print(session, "cfg_bm_ebd_hunt_cnt = %u = 0x%x\n", xxv_pcs_rx_bm_frmr_burst_timers.cfg_bm_ebd_hunt_cnt, xxv_pcs_rx_bm_frmr_burst_timers.cfg_bm_ebd_hunt_cnt);
        bdmf_session_print(session, "cfg_bm_lock_once_per_burst = %u = 0x%x\n", xxv_pcs_rx_bm_frmr_burst_timers.cfg_bm_lock_once_per_burst, xxv_pcs_rx_bm_frmr_burst_timers.cfg_bm_lock_once_per_burst);
        bdmf_session_print(session, "cfg_bm_sob_hunt_be_dis = %u = 0x%x\n", xxv_pcs_rx_bm_frmr_burst_timers.cfg_bm_sob_hunt_be_dis, xxv_pcs_rx_bm_frmr_burst_timers.cfg_bm_sob_hunt_be_dis);
        bdmf_session_print(session, "cfg_bm_sob_hunt_win_en = %u = 0x%x\n", xxv_pcs_rx_bm_frmr_burst_timers.cfg_bm_sob_hunt_win_en, xxv_pcs_rx_bm_frmr_burst_timers.cfg_bm_sob_hunt_win_en);
        bdmf_session_print(session, "cfg_bm_sob_hunt_max = %u = 0x%x\n", xxv_pcs_rx_bm_frmr_burst_timers.cfg_bm_sob_hunt_max, xxv_pcs_rx_bm_frmr_burst_timers.cfg_bm_sob_hunt_max);
        bdmf_session_print(session, "cfg_bm_sob_hunt_min = %u = 0x%x\n", xxv_pcs_rx_bm_frmr_burst_timers.cfg_bm_sob_hunt_min, xxv_pcs_rx_bm_frmr_burst_timers.cfg_bm_sob_hunt_min);
        break;
    }
    case BDMF_xxv_pcs_rx_cm_frmr_ctrl:
    {
        bdmf_boolean cfg_cm_force_unlock;
        uint16_t cfg_cm_sync_pattern;
        uint8_t cfg_cm_hamming_dist;
        uint8_t cfg_cm_match_target;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_cm_frmr_ctrl_get(&cfg_cm_force_unlock, &cfg_cm_sync_pattern, &cfg_cm_hamming_dist, &cfg_cm_match_target);
        bdmf_session_print(session, "cfg_cm_force_unlock = %u = 0x%x\n", cfg_cm_force_unlock, cfg_cm_force_unlock);
        bdmf_session_print(session, "cfg_cm_sync_pattern = %u = 0x%x\n", cfg_cm_sync_pattern, cfg_cm_sync_pattern);
        bdmf_session_print(session, "cfg_cm_hamming_dist = %u = 0x%x\n", cfg_cm_hamming_dist, cfg_cm_hamming_dist);
        bdmf_session_print(session, "cfg_cm_match_target = %u = 0x%x\n", cfg_cm_match_target, cfg_cm_match_target);
        break;
    }
    case BDMF_xxv_pcs_rx_cwb_ctrl:
    {
        uint16_t cfg_max_ldpc_latency;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_cwb_ctrl_get(&cfg_max_ldpc_latency);
        bdmf_session_print(session, "cfg_max_ldpc_latency = %u = 0x%x\n", cfg_max_ldpc_latency, cfg_max_ldpc_latency);
        break;
    }
    case BDMF_xxv_pcs_rx_dscram_ctl:
    {
        bdmf_boolean cfgcl49ordersetdis;
        bdmf_boolean cfgcl49poncodedis;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_dscram_ctl_get(&cfgcl49ordersetdis, &cfgcl49poncodedis);
        bdmf_session_print(session, "cfgcl49ordersetdis = %u = 0x%x\n", cfgcl49ordersetdis, cfgcl49ordersetdis);
        bdmf_session_print(session, "cfgcl49poncodedis = %u = 0x%x\n", cfgcl49poncodedis, cfgcl49poncodedis);
        break;
    }
    case BDMF_xxv_pcs_rx_dscram_seed_0:
    {
        uint32_t cfgscrburstseed_0;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_dscram_seed_0_get(&cfgscrburstseed_0);
        bdmf_session_print(session, "cfgscrburstseed_0 = %u = 0x%x\n", cfgscrburstseed_0, cfgscrburstseed_0);
        break;
    }
    case BDMF_xxv_pcs_rx_dscram_seed_1:
    {
        uint32_t cfgscrburstseed_1;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_dscram_seed_1_get(&cfgscrburstseed_1);
        bdmf_session_print(session, "cfgscrburstseed_1 = %u = 0x%x\n", cfgscrburstseed_1, cfgscrburstseed_1);
        break;
    }
    case BDMF_xxv_pcs_rx_xcode_ctrl:
    {
        bdmf_boolean cfg_rx_xcode_dis_scr_sh_btf;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_xcode_ctrl_get(&cfg_rx_xcode_dis_scr_sh_btf);
        bdmf_session_print(session, "cfg_rx_xcode_dis_scr_sh_btf = %u = 0x%x\n", cfg_rx_xcode_dis_scr_sh_btf, cfg_rx_xcode_dis_scr_sh_btf);
        break;
    }
    case BDMF_xxv_pcs_rx_64b66b_start_cnt:
    {
        uint32_t xxvpcsrx64b66bdecstartcnt;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_64b66b_start_cnt_get(&xxvpcsrx64b66bdecstartcnt);
        bdmf_session_print(session, "xxvpcsrx64b66bdecstartcnt = %u = 0x%x\n", xxvpcsrx64b66bdecstartcnt, xxvpcsrx64b66bdecstartcnt);
        break;
    }
    case BDMF_xxv_pcs_rx_64b66b_dec_err_cnt:
    {
        uint32_t xxvpcsrx64b66bdecerrcnt;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_64b66b_dec_err_cnt_get(&xxvpcsrx64b66bdecerrcnt);
        bdmf_session_print(session, "xxvpcsrx64b66bdecerrcnt = %u = 0x%x\n", xxvpcsrx64b66bdecerrcnt, xxvpcsrx64b66bdecerrcnt);
        break;
    }
    case BDMF_xxv_pcs_rx_64b66b_stop_cnt:
    {
        uint32_t xxvpcsrx64b66bdecstopcnt;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_64b66b_stop_cnt_get(&xxvpcsrx64b66bdecstopcnt);
        bdmf_session_print(session, "xxvpcsrx64b66bdecstopcnt = %u = 0x%x\n", xxvpcsrx64b66bdecstopcnt, xxvpcsrx64b66bdecstopcnt);
        break;
    }
    case BDMF_xxv_pcs_rx_ae_pcs_ctl:
    {
        wan_pcs0_xxv_pcs_rx_ae_pcs_ctl xxv_pcs_rx_ae_pcs_ctl;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_ae_pcs_ctl_get(&xxv_pcs_rx_ae_pcs_ctl);
        bdmf_session_print(session, "cfgminipg4 = %u = 0x%x\n", xxv_pcs_rx_ae_pcs_ctl.cfgminipg4, xxv_pcs_rx_ae_pcs_ctl.cfgminipg4);
        bdmf_session_print(session, "cfg3badcwdisable = %u = 0x%x\n", xxv_pcs_rx_ae_pcs_ctl.cfg3badcwdisable, xxv_pcs_rx_ae_pcs_ctl.cfg3badcwdisable);
        bdmf_session_print(session, "cfgdiffdecode = %u = 0x%x\n", xxv_pcs_rx_ae_pcs_ctl.cfgdiffdecode, xxv_pcs_rx_ae_pcs_ctl.cfgdiffdecode);
        bdmf_session_print(session, "cfgrxpcsmode = %u = 0x%x\n", xxv_pcs_rx_ae_pcs_ctl.cfgrxpcsmode, xxv_pcs_rx_ae_pcs_ctl.cfgrxpcsmode);
        bdmf_session_print(session, "cfgpcsrx64b66bdecbypas = %u = 0x%x\n", xxv_pcs_rx_ae_pcs_ctl.cfgpcsrx64b66bdecbypas, xxv_pcs_rx_ae_pcs_ctl.cfgpcsrx64b66bdecbypas);
        bdmf_session_print(session, "cfgpcsrxdscrambypas = %u = 0x%x\n", xxv_pcs_rx_ae_pcs_ctl.cfgpcsrxdscrambypas, xxv_pcs_rx_ae_pcs_ctl.cfgpcsrxdscrambypas);
        bdmf_session_print(session, "cfgrs528decodedisable = %u = 0x%x\n", xxv_pcs_rx_ae_pcs_ctl.cfgrs528decodedisable, xxv_pcs_rx_ae_pcs_ctl.cfgrs528decodedisable);
        bdmf_session_print(session, "cfgtxrxloopback = %u = 0x%x\n", xxv_pcs_rx_ae_pcs_ctl.cfgtxrxloopback, xxv_pcs_rx_ae_pcs_ctl.cfgtxrxloopback);
        bdmf_session_print(session, "cfglinebitswap = %u = 0x%x\n", xxv_pcs_rx_ae_pcs_ctl.cfglinebitswap, xxv_pcs_rx_ae_pcs_ctl.cfglinebitswap);
        bdmf_session_print(session, "cfgbitswap = %u = 0x%x\n", xxv_pcs_rx_ae_pcs_ctl.cfgbitswap, xxv_pcs_rx_ae_pcs_ctl.cfgbitswap);
        break;
    }
    case BDMF_xxv_pcs_rx_ae_sync_ctl:
    {
        wan_pcs0_xxv_pcs_rx_ae_sync_ctl xxv_pcs_rx_ae_sync_ctl;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_ae_sync_ctl_get(&xxv_pcs_rx_ae_sync_ctl);
        bdmf_session_print(session, "cfgsyncoutcnt = %u = 0x%x\n", xxv_pcs_rx_ae_sync_ctl.cfgsyncoutcnt, xxv_pcs_rx_ae_sync_ctl.cfgsyncoutcnt);
        bdmf_session_print(session, "cfgsyncincnt = %u = 0x%x\n", xxv_pcs_rx_ae_sync_ctl.cfgsyncincnt, xxv_pcs_rx_ae_sync_ctl.cfgsyncincnt);
        bdmf_session_print(session, "cfgforcesyncpos = %u = 0x%x\n", xxv_pcs_rx_ae_sync_ctl.cfgforcesyncpos, xxv_pcs_rx_ae_sync_ctl.cfgforcesyncpos);
        bdmf_session_print(session, "cfgfastlock = %u = 0x%x\n", xxv_pcs_rx_ae_sync_ctl.cfgfastlock, xxv_pcs_rx_ae_sync_ctl.cfgfastlock);
        bdmf_session_print(session, "cfgrapidlock = %u = 0x%x\n", xxv_pcs_rx_ae_sync_ctl.cfgrapidlock, xxv_pcs_rx_ae_sync_ctl.cfgrapidlock);
        bdmf_session_print(session, "cfgforceresync = %u = 0x%x\n", xxv_pcs_rx_ae_sync_ctl.cfgforceresync, xxv_pcs_rx_ae_sync_ctl.cfgforceresync);
        bdmf_session_print(session, "cfgforcesync = %u = 0x%x\n", xxv_pcs_rx_ae_sync_ctl.cfgforcesync, xxv_pcs_rx_ae_sync_ctl.cfgforcesync);
        break;
    }
    case BDMF_xxv_pcs_rx_ae_sync_status:
    {
        uint8_t frmr66aligment;
        uint16_t frmrrsaligment;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_ae_sync_status_get(&frmr66aligment, &frmrrsaligment);
        bdmf_session_print(session, "frmr66aligment = %u = 0x%x\n", frmr66aligment, frmr66aligment);
        bdmf_session_print(session, "frmrrsaligment = %u = 0x%x\n", frmrrsaligment, frmrrsaligment);
        break;
    }
    case BDMF_xxv_pcs_rx_ae_fec_sym_alarm:
    {
        bdmf_boolean cfgsermask;
        uint32_t cfgserthresh;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_sym_alarm_get(&cfgsermask, &cfgserthresh);
        bdmf_session_print(session, "cfgsermask = %u = 0x%x\n", cfgsermask, cfgsermask);
        bdmf_session_print(session, "cfgserthresh = %u = 0x%x\n", cfgserthresh, cfgserthresh);
        break;
    }
    case BDMF_xxv_pcs_rx_ae_fec_sym_err:
    {
        uint32_t fec_dec_sym_err_cnt;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_sym_err_get(&fec_dec_sym_err_cnt);
        bdmf_session_print(session, "fec_dec_sym_err_cnt = %u = 0x%x\n", fec_dec_sym_err_cnt, fec_dec_sym_err_cnt);
        break;
    }
    case BDMF_xxv_pcs_rx_ae_fec_bit_err:
    {
        uint32_t fec_dec_bit_err_cnt;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_bit_err_get(&fec_dec_bit_err_cnt);
        bdmf_session_print(session, "fec_dec_bit_err_cnt = %u = 0x%x\n", fec_dec_bit_err_cnt, fec_dec_bit_err_cnt);
        break;
    }
    case BDMF_xxv_pcs_rx_ae_fec_unc_err:
    {
        uint32_t fec_dec_unc_cw;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_unc_err_get(&fec_dec_unc_cw);
        bdmf_session_print(session, "fec_dec_unc_cw = %u = 0x%x\n", fec_dec_unc_cw, fec_dec_unc_cw);
        break;
    }
    case BDMF_xxv_pcs_rx_ae_fec_cor_err:
    {
        uint32_t fec_dec_cor_cw;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_cor_err_get(&fec_dec_cor_cw);
        bdmf_session_print(session, "fec_dec_cor_cw = %u = 0x%x\n", fec_dec_cor_cw, fec_dec_cor_cw);
        break;
    }
    case BDMF_xxv_pcs_rx_ae_decode_chk:
    {
        wan_pcs0_xxv_pcs_rx_ae_decode_chk xxv_pcs_rx_ae_decode_chk;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_ae_decode_chk_get(&xxv_pcs_rx_ae_decode_chk);
        bdmf_session_print(session, "cfgpcsrx64b66btdlay = %u = 0x%x\n", xxv_pcs_rx_ae_decode_chk.cfgpcsrx64b66btdlay, xxv_pcs_rx_ae_decode_chk.cfgpcsrx64b66btdlay);
        bdmf_session_print(session, "cfgpcsrx64b66btmask1 = %u = 0x%x\n", xxv_pcs_rx_ae_decode_chk.cfgpcsrx64b66btmask1, xxv_pcs_rx_ae_decode_chk.cfgpcsrx64b66btmask1);
        bdmf_session_print(session, "cfgpcsrx64b66btmask0 = %u = 0x%x\n", xxv_pcs_rx_ae_decode_chk.cfgpcsrx64b66btmask0, xxv_pcs_rx_ae_decode_chk.cfgpcsrx64b66btmask0);
        bdmf_session_print(session, "cfgpcsrx64b66bsmask1 = %u = 0x%x\n", xxv_pcs_rx_ae_decode_chk.cfgpcsrx64b66bsmask1, xxv_pcs_rx_ae_decode_chk.cfgpcsrx64b66bsmask1);
        bdmf_session_print(session, "cfgpcsrx64b66bsmask0 = %u = 0x%x\n", xxv_pcs_rx_ae_decode_chk.cfgpcsrx64b66bsmask0, xxv_pcs_rx_ae_decode_chk.cfgpcsrx64b66bsmask0);
        break;
    }
    case BDMF_xxv_pcs_rx_ae_interupt:
    {
        wan_pcs0_xxv_pcs_rx_ae_interupt xxv_pcs_rx_ae_interupt;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_ae_interupt_get(&xxv_pcs_rx_ae_interupt);
        bdmf_session_print(session, "llssramsecflag = %u = 0x%x\n", xxv_pcs_rx_ae_interupt.llssramsecflag, xxv_pcs_rx_ae_interupt.llssramsecflag);
        bdmf_session_print(session, "llsrxmsgoverflow = %u = 0x%x\n", xxv_pcs_rx_ae_interupt.llsrxmsgoverflow, xxv_pcs_rx_ae_interupt.llsrxmsgoverflow);
        bdmf_session_print(session, "llsrxmsgnotempty = %u = 0x%x\n", xxv_pcs_rx_ae_interupt.llsrxmsgnotempty, xxv_pcs_rx_ae_interupt.llsrxmsgnotempty);
        bdmf_session_print(session, "lowber = %u = 0x%x\n", xxv_pcs_rx_ae_interupt.lowber, xxv_pcs_rx_ae_interupt.lowber);
        bdmf_session_print(session, "highber = %u = 0x%x\n", xxv_pcs_rx_ae_interupt.highber, xxv_pcs_rx_ae_interupt.highber);
        bdmf_session_print(session, "intrsoutunderflow = %u = 0x%x\n", xxv_pcs_rx_ae_interupt.intrsoutunderflow, xxv_pcs_rx_ae_interupt.intrsoutunderflow);
        bdmf_session_print(session, "intrsoutoverflow = %u = 0x%x\n", xxv_pcs_rx_ae_interupt.intrsoutoverflow, xxv_pcs_rx_ae_interupt.intrsoutoverflow);
        bdmf_session_print(session, "intrsfrmrunderflow = %u = 0x%x\n", xxv_pcs_rx_ae_interupt.intrsfrmrunderflow, xxv_pcs_rx_ae_interupt.intrsfrmrunderflow);
        bdmf_session_print(session, "intrsfrmroverflow = %u = 0x%x\n", xxv_pcs_rx_ae_interupt.intrsfrmroverflow, xxv_pcs_rx_ae_interupt.intrsfrmroverflow);
        bdmf_session_print(session, "xxvpcsrx64b66bdeccwlk = %u = 0x%x\n", xxv_pcs_rx_ae_interupt.xxvpcsrx64b66bdeccwlk, xxv_pcs_rx_ae_interupt.xxvpcsrx64b66bdeccwlk);
        bdmf_session_print(session, "xxvpcsrxtwostop = %u = 0x%x\n", xxv_pcs_rx_ae_interupt.xxvpcsrxtwostop, xxv_pcs_rx_ae_interupt.xxvpcsrxtwostop);
        bdmf_session_print(session, "xxvpcsrxtwostart = %u = 0x%x\n", xxv_pcs_rx_ae_interupt.xxvpcsrxtwostart, xxv_pcs_rx_ae_interupt.xxvpcsrxtwostart);
        bdmf_session_print(session, "xxvpcsrx64b66bipgdet = %u = 0x%x\n", xxv_pcs_rx_ae_interupt.xxvpcsrx64b66bipgdet, xxv_pcs_rx_ae_interupt.xxvpcsrx64b66bipgdet);
        bdmf_session_print(session, "xxvpcsrx64b66bdecerr = %u = 0x%x\n", xxv_pcs_rx_ae_interupt.xxvpcsrx64b66bdecerr, xxv_pcs_rx_ae_interupt.xxvpcsrx64b66bdecerr);
        bdmf_session_print(session, "ecc_err_ram = %u = 0x%x\n", xxv_pcs_rx_ae_interupt.ecc_err_ram, xxv_pcs_rx_ae_interupt.ecc_err_ram);
        bdmf_session_print(session, "fec_error = %u = 0x%x\n", xxv_pcs_rx_ae_interupt.fec_error, xxv_pcs_rx_ae_interupt.fec_error);
        bdmf_session_print(session, "frmr66unlocked = %u = 0x%x\n", xxv_pcs_rx_ae_interupt.frmr66unlocked, xxv_pcs_rx_ae_interupt.frmr66unlocked);
        bdmf_session_print(session, "frmr66unlockededge = %u = 0x%x\n", xxv_pcs_rx_ae_interupt.frmr66unlockededge, xxv_pcs_rx_ae_interupt.frmr66unlockededge);
        bdmf_session_print(session, "frmr66locked = %u = 0x%x\n", xxv_pcs_rx_ae_interupt.frmr66locked, xxv_pcs_rx_ae_interupt.frmr66locked);
        bdmf_session_print(session, "frmr66lockededge = %u = 0x%x\n", xxv_pcs_rx_ae_interupt.frmr66lockededge, xxv_pcs_rx_ae_interupt.frmr66lockededge);
        bdmf_session_print(session, "frmrrsoutunlock = %u = 0x%x\n", xxv_pcs_rx_ae_interupt.frmrrsoutunlock, xxv_pcs_rx_ae_interupt.frmrrsoutunlock);
        bdmf_session_print(session, "frmrrsoutunlockedge = %u = 0x%x\n", xxv_pcs_rx_ae_interupt.frmrrsoutunlockedge, xxv_pcs_rx_ae_interupt.frmrrsoutunlockedge);
        bdmf_session_print(session, "frmrrsoutlock = %u = 0x%x\n", xxv_pcs_rx_ae_interupt.frmrrsoutlock, xxv_pcs_rx_ae_interupt.frmrrsoutlock);
        bdmf_session_print(session, "frmrrsoutlockedge = %u = 0x%x\n", xxv_pcs_rx_ae_interupt.frmrrsoutlockedge, xxv_pcs_rx_ae_interupt.frmrrsoutlockedge);
        bdmf_session_print(session, "frmrrsinunlock = %u = 0x%x\n", xxv_pcs_rx_ae_interupt.frmrrsinunlock, xxv_pcs_rx_ae_interupt.frmrrsinunlock);
        bdmf_session_print(session, "frmrrsinunlockedge = %u = 0x%x\n", xxv_pcs_rx_ae_interupt.frmrrsinunlockedge, xxv_pcs_rx_ae_interupt.frmrrsinunlockedge);
        bdmf_session_print(session, "frmrrsinlock = %u = 0x%x\n", xxv_pcs_rx_ae_interupt.frmrrsinlock, xxv_pcs_rx_ae_interupt.frmrrsinlock);
        bdmf_session_print(session, "frmrrsinlockedge = %u = 0x%x\n", xxv_pcs_rx_ae_interupt.frmrrsinlockedge, xxv_pcs_rx_ae_interupt.frmrrsinlockedge);
        break;
    }
    case BDMF_xxv_pcs_rx_ae_int_mask:
    {
        wan_pcs0_xxv_pcs_rx_ae_int_mask xxv_pcs_rx_ae_int_mask;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_ae_int_mask_get(&xxv_pcs_rx_ae_int_mask);
        bdmf_session_print(session, "llssramsecflagmask = %u = 0x%x\n", xxv_pcs_rx_ae_int_mask.llssramsecflagmask, xxv_pcs_rx_ae_int_mask.llssramsecflagmask);
        bdmf_session_print(session, "llsrxmsgoverflowmask = %u = 0x%x\n", xxv_pcs_rx_ae_int_mask.llsrxmsgoverflowmask, xxv_pcs_rx_ae_int_mask.llsrxmsgoverflowmask);
        bdmf_session_print(session, "llsrxmsgnotemptymask = %u = 0x%x\n", xxv_pcs_rx_ae_int_mask.llsrxmsgnotemptymask, xxv_pcs_rx_ae_int_mask.llsrxmsgnotemptymask);
        bdmf_session_print(session, "lowbermask = %u = 0x%x\n", xxv_pcs_rx_ae_int_mask.lowbermask, xxv_pcs_rx_ae_int_mask.lowbermask);
        bdmf_session_print(session, "highbermask = %u = 0x%x\n", xxv_pcs_rx_ae_int_mask.highbermask, xxv_pcs_rx_ae_int_mask.highbermask);
        bdmf_session_print(session, "intrsoutunderflowmask = %u = 0x%x\n", xxv_pcs_rx_ae_int_mask.intrsoutunderflowmask, xxv_pcs_rx_ae_int_mask.intrsoutunderflowmask);
        bdmf_session_print(session, "intrsoutoverflowmask = %u = 0x%x\n", xxv_pcs_rx_ae_int_mask.intrsoutoverflowmask, xxv_pcs_rx_ae_int_mask.intrsoutoverflowmask);
        bdmf_session_print(session, "intrsfrmrunderflowmask = %u = 0x%x\n", xxv_pcs_rx_ae_int_mask.intrsfrmrunderflowmask, xxv_pcs_rx_ae_int_mask.intrsfrmrunderflowmask);
        bdmf_session_print(session, "intrsfrmroverflowmask = %u = 0x%x\n", xxv_pcs_rx_ae_int_mask.intrsfrmroverflowmask, xxv_pcs_rx_ae_int_mask.intrsfrmroverflowmask);
        bdmf_session_print(session, "xxvpcsrx64b66bdeccwlkmask = %u = 0x%x\n", xxv_pcs_rx_ae_int_mask.xxvpcsrx64b66bdeccwlkmask, xxv_pcs_rx_ae_int_mask.xxvpcsrx64b66bdeccwlkmask);
        bdmf_session_print(session, "xxvpcsrxtwostopmask = %u = 0x%x\n", xxv_pcs_rx_ae_int_mask.xxvpcsrxtwostopmask, xxv_pcs_rx_ae_int_mask.xxvpcsrxtwostopmask);
        bdmf_session_print(session, "xxvpcsrxtwostartmask = %u = 0x%x\n", xxv_pcs_rx_ae_int_mask.xxvpcsrxtwostartmask, xxv_pcs_rx_ae_int_mask.xxvpcsrxtwostartmask);
        bdmf_session_print(session, "xxvpcsrx64b66bipgdetmask = %u = 0x%x\n", xxv_pcs_rx_ae_int_mask.xxvpcsrx64b66bipgdetmask, xxv_pcs_rx_ae_int_mask.xxvpcsrx64b66bipgdetmask);
        bdmf_session_print(session, "xxvpcsrx64b66bdecerrmask = %u = 0x%x\n", xxv_pcs_rx_ae_int_mask.xxvpcsrx64b66bdecerrmask, xxv_pcs_rx_ae_int_mask.xxvpcsrx64b66bdecerrmask);
        bdmf_session_print(session, "ecc_err_rammask = %u = 0x%x\n", xxv_pcs_rx_ae_int_mask.ecc_err_rammask, xxv_pcs_rx_ae_int_mask.ecc_err_rammask);
        bdmf_session_print(session, "fec_errormask = %u = 0x%x\n", xxv_pcs_rx_ae_int_mask.fec_errormask, xxv_pcs_rx_ae_int_mask.fec_errormask);
        bdmf_session_print(session, "frmr66unlockedmask = %u = 0x%x\n", xxv_pcs_rx_ae_int_mask.frmr66unlockedmask, xxv_pcs_rx_ae_int_mask.frmr66unlockedmask);
        bdmf_session_print(session, "frmr66unlockededgemask = %u = 0x%x\n", xxv_pcs_rx_ae_int_mask.frmr66unlockededgemask, xxv_pcs_rx_ae_int_mask.frmr66unlockededgemask);
        bdmf_session_print(session, "frmr66lockedmask = %u = 0x%x\n", xxv_pcs_rx_ae_int_mask.frmr66lockedmask, xxv_pcs_rx_ae_int_mask.frmr66lockedmask);
        bdmf_session_print(session, "frmr66lockededgemask = %u = 0x%x\n", xxv_pcs_rx_ae_int_mask.frmr66lockededgemask, xxv_pcs_rx_ae_int_mask.frmr66lockededgemask);
        bdmf_session_print(session, "frmrrsoutunlockmask = %u = 0x%x\n", xxv_pcs_rx_ae_int_mask.frmrrsoutunlockmask, xxv_pcs_rx_ae_int_mask.frmrrsoutunlockmask);
        bdmf_session_print(session, "frmrrsoutunlockedgemask = %u = 0x%x\n", xxv_pcs_rx_ae_int_mask.frmrrsoutunlockedgemask, xxv_pcs_rx_ae_int_mask.frmrrsoutunlockedgemask);
        bdmf_session_print(session, "frmrrsoutlockmask = %u = 0x%x\n", xxv_pcs_rx_ae_int_mask.frmrrsoutlockmask, xxv_pcs_rx_ae_int_mask.frmrrsoutlockmask);
        bdmf_session_print(session, "frmrrsoutlockedgemask = %u = 0x%x\n", xxv_pcs_rx_ae_int_mask.frmrrsoutlockedgemask, xxv_pcs_rx_ae_int_mask.frmrrsoutlockedgemask);
        bdmf_session_print(session, "frmrrsinunlockmask = %u = 0x%x\n", xxv_pcs_rx_ae_int_mask.frmrrsinunlockmask, xxv_pcs_rx_ae_int_mask.frmrrsinunlockmask);
        bdmf_session_print(session, "frmrrsinunlockedgemask = %u = 0x%x\n", xxv_pcs_rx_ae_int_mask.frmrrsinunlockedgemask, xxv_pcs_rx_ae_int_mask.frmrrsinunlockedgemask);
        bdmf_session_print(session, "frmrrsinlockmask = %u = 0x%x\n", xxv_pcs_rx_ae_int_mask.frmrrsinlockmask, xxv_pcs_rx_ae_int_mask.frmrrsinlockmask);
        bdmf_session_print(session, "frmrrsinlockedgemask = %u = 0x%x\n", xxv_pcs_rx_ae_int_mask.frmrrsinlockedgemask, xxv_pcs_rx_ae_int_mask.frmrrsinlockedgemask);
        break;
    }
    case BDMF_xxv_pcs_tx_interupt:
    {
        wan_pcs0_xxv_pcs_tx_interupt xxv_pcs_tx_interupt;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_interupt_get(&xxv_pcs_tx_interupt);
        bdmf_session_print(session, "int_ldpc_encoder = %u = 0x%x\n", xxv_pcs_tx_interupt.int_ldpc_encoder, xxv_pcs_tx_interupt.int_ldpc_encoder);
        bdmf_session_print(session, "intparitymissalign = %u = 0x%x\n", xxv_pcs_tx_interupt.intparitymissalign, xxv_pcs_tx_interupt.intparitymissalign);
        bdmf_session_print(session, "intdapagbunderflow = %u = 0x%x\n", xxv_pcs_tx_interupt.intdapagbunderflow, xxv_pcs_tx_interupt.intdapagbunderflow);
        bdmf_session_print(session, "intdapagboverflow = %u = 0x%x\n", xxv_pcs_tx_interupt.intdapagboverflow, xxv_pcs_tx_interupt.intdapagboverflow);
        bdmf_session_print(session, "intfecgbunderflow = %u = 0x%x\n", xxv_pcs_tx_interupt.intfecgbunderflow, xxv_pcs_tx_interupt.intfecgbunderflow);
        bdmf_session_print(session, "intfecgboverflow = %u = 0x%x\n", xxv_pcs_tx_interupt.intfecgboverflow, xxv_pcs_tx_interupt.intfecgboverflow);
        bdmf_session_print(session, "intoutlbgbunderflow = %u = 0x%x\n", xxv_pcs_tx_interupt.intoutlbgbunderflow, xxv_pcs_tx_interupt.intoutlbgbunderflow);
        bdmf_session_print(session, "intoutlbgboverflow = %u = 0x%x\n", xxv_pcs_tx_interupt.intoutlbgboverflow, xxv_pcs_tx_interupt.intoutlbgboverflow);
        bdmf_session_print(session, "intoutgbunderflow = %u = 0x%x\n", xxv_pcs_tx_interupt.intoutgbunderflow, xxv_pcs_tx_interupt.intoutgbunderflow);
        bdmf_session_print(session, "intoutgboverflow = %u = 0x%x\n", xxv_pcs_tx_interupt.intoutgboverflow, xxv_pcs_tx_interupt.intoutgboverflow);
        bdmf_session_print(session, "link_fault = %u = 0x%x\n", xxv_pcs_tx_interupt.link_fault, xxv_pcs_tx_interupt.link_fault);
        bdmf_session_print(session, "int_xcode_4x66_1x257_invld_sh = %u = 0x%x\n", xxv_pcs_tx_interupt.int_xcode_4x66_1x257_invld_sh, xxv_pcs_tx_interupt.int_xcode_4x66_1x257_invld_sh);
        bdmf_session_print(session, "laseroutdis = %u = 0x%x\n", xxv_pcs_tx_interupt.laseroutdis, xxv_pcs_tx_interupt.laseroutdis);
        bdmf_session_print(session, "laseroutdisedge = %u = 0x%x\n", xxv_pcs_tx_interupt.laseroutdisedge, xxv_pcs_tx_interupt.laseroutdisedge);
        bdmf_session_print(session, "laserouten = %u = 0x%x\n", xxv_pcs_tx_interupt.laserouten, xxv_pcs_tx_interupt.laserouten);
        bdmf_session_print(session, "laseroutenedge = %u = 0x%x\n", xxv_pcs_tx_interupt.laseroutenedge, xxv_pcs_tx_interupt.laseroutenedge);
        break;
    }
    case BDMF_xxv_pcs_tx_int_mask:
    {
        wan_pcs0_xxv_pcs_tx_int_mask xxv_pcs_tx_int_mask;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_int_mask_get(&xxv_pcs_tx_int_mask);
        bdmf_session_print(session, "int_ldpc_encoder_mask = %u = 0x%x\n", xxv_pcs_tx_int_mask.int_ldpc_encoder_mask, xxv_pcs_tx_int_mask.int_ldpc_encoder_mask);
        bdmf_session_print(session, "intparitymissalignmask = %u = 0x%x\n", xxv_pcs_tx_int_mask.intparitymissalignmask, xxv_pcs_tx_int_mask.intparitymissalignmask);
        bdmf_session_print(session, "intdapagbunderflowmask = %u = 0x%x\n", xxv_pcs_tx_int_mask.intdapagbunderflowmask, xxv_pcs_tx_int_mask.intdapagbunderflowmask);
        bdmf_session_print(session, "intdapagboverflowmask = %u = 0x%x\n", xxv_pcs_tx_int_mask.intdapagboverflowmask, xxv_pcs_tx_int_mask.intdapagboverflowmask);
        bdmf_session_print(session, "intfecgbunderflowmask = %u = 0x%x\n", xxv_pcs_tx_int_mask.intfecgbunderflowmask, xxv_pcs_tx_int_mask.intfecgbunderflowmask);
        bdmf_session_print(session, "intfecgboverflowmask = %u = 0x%x\n", xxv_pcs_tx_int_mask.intfecgboverflowmask, xxv_pcs_tx_int_mask.intfecgboverflowmask);
        bdmf_session_print(session, "intoutlbgbunderflowmask = %u = 0x%x\n", xxv_pcs_tx_int_mask.intoutlbgbunderflowmask, xxv_pcs_tx_int_mask.intoutlbgbunderflowmask);
        bdmf_session_print(session, "intoutlbgboverflowmask = %u = 0x%x\n", xxv_pcs_tx_int_mask.intoutlbgboverflowmask, xxv_pcs_tx_int_mask.intoutlbgboverflowmask);
        bdmf_session_print(session, "intoutgbunderflowmask = %u = 0x%x\n", xxv_pcs_tx_int_mask.intoutgbunderflowmask, xxv_pcs_tx_int_mask.intoutgbunderflowmask);
        bdmf_session_print(session, "intoutgboverflowmask = %u = 0x%x\n", xxv_pcs_tx_int_mask.intoutgboverflowmask, xxv_pcs_tx_int_mask.intoutgboverflowmask);
        bdmf_session_print(session, "link_faultmask = %u = 0x%x\n", xxv_pcs_tx_int_mask.link_faultmask, xxv_pcs_tx_int_mask.link_faultmask);
        bdmf_session_print(session, "int_xcode_4x66_1x257_invld_shmask = %u = 0x%x\n", xxv_pcs_tx_int_mask.int_xcode_4x66_1x257_invld_shmask, xxv_pcs_tx_int_mask.int_xcode_4x66_1x257_invld_shmask);
        bdmf_session_print(session, "laseroutdismask = %u = 0x%x\n", xxv_pcs_tx_int_mask.laseroutdismask, xxv_pcs_tx_int_mask.laseroutdismask);
        bdmf_session_print(session, "laseroutdisedgemask = %u = 0x%x\n", xxv_pcs_tx_int_mask.laseroutdisedgemask, xxv_pcs_tx_int_mask.laseroutdisedgemask);
        bdmf_session_print(session, "laseroutenmask = %u = 0x%x\n", xxv_pcs_tx_int_mask.laseroutenmask, xxv_pcs_tx_int_mask.laseroutenmask);
        bdmf_session_print(session, "laseroutenedgemask = %u = 0x%x\n", xxv_pcs_tx_int_mask.laseroutenedgemask, xxv_pcs_tx_int_mask.laseroutenedgemask);
        break;
    }
    case BDMF_xxv_pcs_tx_ctl:
    {
        wan_pcs0_xxv_pcs_tx_ctl xxv_pcs_tx_ctl;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ctl_get(&xxv_pcs_tx_ctl);
        bdmf_session_print(session, "cfgbitalignout = %u = 0x%x\n", xxv_pcs_tx_ctl.cfgbitalignout, xxv_pcs_tx_ctl.cfgbitalignout);
        bdmf_session_print(session, "cfgcl49orderdis = %u = 0x%x\n", xxv_pcs_tx_ctl.cfgcl49orderdis, xxv_pcs_tx_ctl.cfgcl49orderdis);
        bdmf_session_print(session, "cfgldpcoutendianflip = %u = 0x%x\n", xxv_pcs_tx_ctl.cfgldpcoutendianflip, xxv_pcs_tx_ctl.cfgldpcoutendianflip);
        bdmf_session_print(session, "cfgldpcinendianflip = %u = 0x%x\n", xxv_pcs_tx_ctl.cfgldpcinendianflip, xxv_pcs_tx_ctl.cfgldpcinendianflip);
        bdmf_session_print(session, "cfgdiffencode = %u = 0x%x\n", xxv_pcs_tx_ctl.cfgdiffencode, xxv_pcs_tx_ctl.cfgdiffencode);
        bdmf_session_print(session, "pcssm = %u = 0x%x\n", xxv_pcs_tx_ctl.pcssm, xxv_pcs_tx_ctl.pcssm);
        bdmf_session_print(session, "cfgfullldpccw = %u = 0x%x\n", xxv_pcs_tx_ctl.cfgfullldpccw, xxv_pcs_tx_ctl.cfgfullldpccw);
        bdmf_session_print(session, "cfgshortlaseron = %u = 0x%x\n", xxv_pcs_tx_ctl.cfgshortlaseron, xxv_pcs_tx_ctl.cfgshortlaseron);
        bdmf_session_print(session, "cfgtxpcsmode = %u = 0x%x\n", xxv_pcs_tx_ctl.cfgtxpcsmode, xxv_pcs_tx_ctl.cfgtxpcsmode);
        bdmf_session_print(session, "cfgenrmtfaultdet = %u = 0x%x\n", xxv_pcs_tx_ctl.cfgenrmtfaultdet, xxv_pcs_tx_ctl.cfgenrmtfaultdet);
        bdmf_session_print(session, "cfglaseroff = %u = 0x%x\n", xxv_pcs_tx_ctl.cfglaseroff, xxv_pcs_tx_ctl.cfglaseroff);
        bdmf_session_print(session, "cfglaseron = %u = 0x%x\n", xxv_pcs_tx_ctl.cfglaseron, xxv_pcs_tx_ctl.cfglaseron);
        bdmf_session_print(session, "cfgrxtx64bloopback = %u = 0x%x\n", xxv_pcs_tx_ctl.cfgrxtx64bloopback, xxv_pcs_tx_ctl.cfgrxtx64bloopback);
        bdmf_session_print(session, "cfgscrdisable = %u = 0x%x\n", xxv_pcs_tx_ctl.cfgscrdisable, xxv_pcs_tx_ctl.cfgscrdisable);
        bdmf_session_print(session, "cfg10gup = %u = 0x%x\n", xxv_pcs_tx_ctl.cfg10gup, xxv_pcs_tx_ctl.cfg10gup);
        bdmf_session_print(session, "cfgolt = %u = 0x%x\n", xxv_pcs_tx_ctl.cfgolt, xxv_pcs_tx_ctl.cfgolt);
        break;
    }
    case BDMF_xxv_pcs_tx_ctl_2:
    {
        bdmf_boolean cfglegacysob;
        uint16_t cfgoutlatency;
        uint16_t cfginlatency;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ctl_2_get(&cfglegacysob, &cfgoutlatency, &cfginlatency);
        bdmf_session_print(session, "cfglegacysob = %u = 0x%x\n", cfglegacysob, cfglegacysob);
        bdmf_session_print(session, "cfgoutlatency = %u = 0x%x\n", cfgoutlatency, cfgoutlatency);
        bdmf_session_print(session, "cfginlatency = %u = 0x%x\n", cfginlatency, cfginlatency);
        break;
    }
    case BDMF_xxv_pcs_tx_frame:
    {
        bdmf_boolean cfgldpcfrmhdrinv;
        uint16_t cfgldpcfrmhdr;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_frame_get(&cfgldpcfrmhdrinv, &cfgldpcfrmhdr);
        bdmf_session_print(session, "cfgldpcfrmhdrinv = %u = 0x%x\n", cfgldpcfrmhdrinv, cfgldpcfrmhdrinv);
        bdmf_session_print(session, "cfgldpcfrmhdr = %u = 0x%x\n", cfgldpcfrmhdr, cfgldpcfrmhdr);
        break;
    }
    case BDMF_xxv_pcs_tx_laser_delay:
    {
        uint16_t cfglaseroffdly;
        uint16_t cfglaserondly;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_laser_delay_get(&cfglaseroffdly, &cfglaserondly);
        bdmf_session_print(session, "cfglaseroffdly = %u = 0x%x\n", cfglaseroffdly, cfglaseroffdly);
        bdmf_session_print(session, "cfglaserondly = %u = 0x%x\n", cfglaserondly, cfglaserondly);
        break;
    }
    case BDMF_xxv_pcs_tx_ber_inject_1:
    {
        uint32_t cfgtxbiterrormask_1;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_1_get(&cfgtxbiterrormask_1);
        bdmf_session_print(session, "cfgtxbiterrormask_1 = %u = 0x%x\n", cfgtxbiterrormask_1, cfgtxbiterrormask_1);
        break;
    }
    case BDMF_xxv_pcs_tx_ber_inject_2:
    {
        uint32_t cfgtxbiterrormask_2;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_2_get(&cfgtxbiterrormask_2);
        bdmf_session_print(session, "cfgtxbiterrormask_2 = %u = 0x%x\n", cfgtxbiterrormask_2, cfgtxbiterrormask_2);
        break;
    }
    case BDMF_xxv_pcs_tx_ber_inject_3:
    {
        uint16_t cfgtxbiterroroffset;
        uint8_t cfgtxbiterrormask_3;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_3_get(&cfgtxbiterroroffset, &cfgtxbiterrormask_3);
        bdmf_session_print(session, "cfgtxbiterroroffset = %u = 0x%x\n", cfgtxbiterroroffset, cfgtxbiterroroffset);
        bdmf_session_print(session, "cfgtxbiterrormask_3 = %u = 0x%x\n", cfgtxbiterrormask_3, cfgtxbiterrormask_3);
        break;
    }
    case BDMF_xxv_pcs_tx_ber_inject_4:
    {
        uint32_t cfgtxbiterrorrate;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_4_get(&cfgtxbiterrorrate);
        bdmf_session_print(session, "cfgtxbiterrorrate = %u = 0x%x\n", cfgtxbiterrorrate, cfgtxbiterrorrate);
        break;
    }
    case BDMF_xxv_pcs_tx_sync_cnt:
    {
        uint16_t cfgsp2cnt;
        uint16_t cfgsp1cnt;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sync_cnt_get(&cfgsp2cnt, &cfgsp1cnt);
        bdmf_session_print(session, "cfgsp2cnt = %u = 0x%x\n", cfgsp2cnt, cfgsp2cnt);
        bdmf_session_print(session, "cfgsp1cnt = %u = 0x%x\n", cfgsp1cnt, cfgsp1cnt);
        break;
    }
    case BDMF_xxv_pcs_tx_bd_cnt:
    {
        uint16_t cfgebdcnt;
        uint16_t cfgsp3cnt;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_bd_cnt_get(&cfgebdcnt, &cfgsp3cnt);
        bdmf_session_print(session, "cfgebdcnt = %u = 0x%x\n", cfgebdcnt, cfgebdcnt);
        bdmf_session_print(session, "cfgsp3cnt = %u = 0x%x\n", cfgsp3cnt, cfgsp3cnt);
        break;
    }
    case BDMF_xxv_pcs_tx_sp1_1:
    {
        uint32_t cfgsp1_1;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp1_1_get(&cfgsp1_1);
        bdmf_session_print(session, "cfgsp1_1 = %u = 0x%x\n", cfgsp1_1, cfgsp1_1);
        break;
    }
    case BDMF_xxv_pcs_tx_sp1_2:
    {
        uint32_t cfgsp1_2;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp1_2_get(&cfgsp1_2);
        bdmf_session_print(session, "cfgsp1_2 = %u = 0x%x\n", cfgsp1_2, cfgsp1_2);
        break;
    }
    case BDMF_xxv_pcs_tx_sp1_3:
    {
        uint32_t cfgsp1_3;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp1_3_get(&cfgsp1_3);
        bdmf_session_print(session, "cfgsp1_3 = %u = 0x%x\n", cfgsp1_3, cfgsp1_3);
        break;
    }
    case BDMF_xxv_pcs_tx_sp1_4:
    {
        uint32_t cfgsp1_4;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp1_4_get(&cfgsp1_4);
        bdmf_session_print(session, "cfgsp1_4 = %u = 0x%x\n", cfgsp1_4, cfgsp1_4);
        break;
    }
    case BDMF_xxv_pcs_tx_sp1_5:
    {
        uint32_t cfgsp1_5;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp1_5_get(&cfgsp1_5);
        bdmf_session_print(session, "cfgsp1_5 = %u = 0x%x\n", cfgsp1_5, cfgsp1_5);
        break;
    }
    case BDMF_xxv_pcs_tx_sp1_6:
    {
        uint32_t cfgsp1_6;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp1_6_get(&cfgsp1_6);
        bdmf_session_print(session, "cfgsp1_6 = %u = 0x%x\n", cfgsp1_6, cfgsp1_6);
        break;
    }
    case BDMF_xxv_pcs_tx_sp1_7:
    {
        uint32_t cfgsp1_7;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp1_7_get(&cfgsp1_7);
        bdmf_session_print(session, "cfgsp1_7 = %u = 0x%x\n", cfgsp1_7, cfgsp1_7);
        break;
    }
    case BDMF_xxv_pcs_tx_sp1_8:
    {
        uint32_t cfgsp1_8;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp1_8_get(&cfgsp1_8);
        bdmf_session_print(session, "cfgsp1_8 = %u = 0x%x\n", cfgsp1_8, cfgsp1_8);
        break;
    }
    case BDMF_xxv_pcs_tx_sp1_9:
    {
        bdmf_boolean cfgsp1_inv;
        bdmf_boolean cfgsp1_9;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp1_9_get(&cfgsp1_inv, &cfgsp1_9);
        bdmf_session_print(session, "cfgsp1_inv = %u = 0x%x\n", cfgsp1_inv, cfgsp1_inv);
        bdmf_session_print(session, "cfgsp1_9 = %u = 0x%x\n", cfgsp1_9, cfgsp1_9);
        break;
    }
    case BDMF_xxv_pcs_tx_sp2_1:
    {
        uint32_t cfgsp2_1;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp2_1_get(&cfgsp2_1);
        bdmf_session_print(session, "cfgsp2_1 = %u = 0x%x\n", cfgsp2_1, cfgsp2_1);
        break;
    }
    case BDMF_xxv_pcs_tx_sp2_2:
    {
        uint32_t cfgsp2_2;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp2_2_get(&cfgsp2_2);
        bdmf_session_print(session, "cfgsp2_2 = %u = 0x%x\n", cfgsp2_2, cfgsp2_2);
        break;
    }
    case BDMF_xxv_pcs_tx_sp2_3:
    {
        uint32_t cfgsp2_3;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp2_3_get(&cfgsp2_3);
        bdmf_session_print(session, "cfgsp2_3 = %u = 0x%x\n", cfgsp2_3, cfgsp2_3);
        break;
    }
    case BDMF_xxv_pcs_tx_sp2_4:
    {
        uint32_t cfgsp2_4;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp2_4_get(&cfgsp2_4);
        bdmf_session_print(session, "cfgsp2_4 = %u = 0x%x\n", cfgsp2_4, cfgsp2_4);
        break;
    }
    case BDMF_xxv_pcs_tx_sp2_5:
    {
        uint32_t cfgsp2_5;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp2_5_get(&cfgsp2_5);
        bdmf_session_print(session, "cfgsp2_5 = %u = 0x%x\n", cfgsp2_5, cfgsp2_5);
        break;
    }
    case BDMF_xxv_pcs_tx_sp2_6:
    {
        uint32_t cfgsp2_6;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp2_6_get(&cfgsp2_6);
        bdmf_session_print(session, "cfgsp2_6 = %u = 0x%x\n", cfgsp2_6, cfgsp2_6);
        break;
    }
    case BDMF_xxv_pcs_tx_sp2_7:
    {
        uint32_t cfgsp2_7;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp2_7_get(&cfgsp2_7);
        bdmf_session_print(session, "cfgsp2_7 = %u = 0x%x\n", cfgsp2_7, cfgsp2_7);
        break;
    }
    case BDMF_xxv_pcs_tx_sp2_8:
    {
        uint32_t cfgsp2_8;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp2_8_get(&cfgsp2_8);
        bdmf_session_print(session, "cfgsp2_8 = %u = 0x%x\n", cfgsp2_8, cfgsp2_8);
        break;
    }
    case BDMF_xxv_pcs_tx_sp2_9:
    {
        bdmf_boolean cfgsp2_inv;
        bdmf_boolean cfgsp2_9;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_sp2_9_get(&cfgsp2_inv, &cfgsp2_9);
        bdmf_session_print(session, "cfgsp2_inv = %u = 0x%x\n", cfgsp2_inv, cfgsp2_inv);
        bdmf_session_print(session, "cfgsp2_9 = %u = 0x%x\n", cfgsp2_9, cfgsp2_9);
        break;
    }
    case BDMF_xxv_pcs_tx_bd_1:
    {
        uint32_t cfgbd_1;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_bd_1_get(&cfgbd_1);
        bdmf_session_print(session, "cfgbd_1 = %u = 0x%x\n", cfgbd_1, cfgbd_1);
        break;
    }
    case BDMF_xxv_pcs_tx_bd_2:
    {
        uint32_t cfgbd_2;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_bd_2_get(&cfgbd_2);
        bdmf_session_print(session, "cfgbd_2 = %u = 0x%x\n", cfgbd_2, cfgbd_2);
        break;
    }
    case BDMF_xxv_pcs_tx_bd_3:
    {
        uint32_t cfgbd_3;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_bd_3_get(&cfgbd_3);
        bdmf_session_print(session, "cfgbd_3 = %u = 0x%x\n", cfgbd_3, cfgbd_3);
        break;
    }
    case BDMF_xxv_pcs_tx_bd_4:
    {
        uint32_t cfgbd_4;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_bd_4_get(&cfgbd_4);
        bdmf_session_print(session, "cfgbd_4 = %u = 0x%x\n", cfgbd_4, cfgbd_4);
        break;
    }
    case BDMF_xxv_pcs_tx_bd_5:
    {
        uint32_t cfgbd_5;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_bd_5_get(&cfgbd_5);
        bdmf_session_print(session, "cfgbd_5 = %u = 0x%x\n", cfgbd_5, cfgbd_5);
        break;
    }
    case BDMF_xxv_pcs_tx_bd_6:
    {
        uint32_t cfgbd_6;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_bd_6_get(&cfgbd_6);
        bdmf_session_print(session, "cfgbd_6 = %u = 0x%x\n", cfgbd_6, cfgbd_6);
        break;
    }
    case BDMF_xxv_pcs_tx_bd_7:
    {
        uint32_t cfgbd_7;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_bd_7_get(&cfgbd_7);
        bdmf_session_print(session, "cfgbd_7 = %u = 0x%x\n", cfgbd_7, cfgbd_7);
        break;
    }
    case BDMF_xxv_pcs_tx_bd_8:
    {
        uint32_t cfgbd_8;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_bd_8_get(&cfgbd_8);
        bdmf_session_print(session, "cfgbd_8 = %u = 0x%x\n", cfgbd_8, cfgbd_8);
        break;
    }
    case BDMF_xxv_pcs_tx_bd_9:
    {
        bdmf_boolean cfgbd_inv;
        bdmf_boolean cfgbd_9;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_bd_9_get(&cfgbd_inv, &cfgbd_9);
        bdmf_session_print(session, "cfgbd_inv = %u = 0x%x\n", cfgbd_inv, cfgbd_inv);
        bdmf_session_print(session, "cfgbd_9 = %u = 0x%x\n", cfgbd_9, cfgbd_9);
        break;
    }
    case BDMF_xxv_pcs_tx_ebd_1:
    {
        uint32_t cfgebd_1;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ebd_1_get(&cfgebd_1);
        bdmf_session_print(session, "cfgebd_1 = %u = 0x%x\n", cfgebd_1, cfgebd_1);
        break;
    }
    case BDMF_xxv_pcs_tx_ebd_2:
    {
        uint32_t cfgebd_2;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ebd_2_get(&cfgebd_2);
        bdmf_session_print(session, "cfgebd_2 = %u = 0x%x\n", cfgebd_2, cfgebd_2);
        break;
    }
    case BDMF_xxv_pcs_tx_ebd_3:
    {
        uint32_t cfgebd_3;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ebd_3_get(&cfgebd_3);
        bdmf_session_print(session, "cfgebd_3 = %u = 0x%x\n", cfgebd_3, cfgebd_3);
        break;
    }
    case BDMF_xxv_pcs_tx_ebd_4:
    {
        uint32_t cfgebd_4;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ebd_4_get(&cfgebd_4);
        bdmf_session_print(session, "cfgebd_4 = %u = 0x%x\n", cfgebd_4, cfgebd_4);
        break;
    }
    case BDMF_xxv_pcs_tx_ebd_5:
    {
        uint32_t cfgebd_5;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ebd_5_get(&cfgebd_5);
        bdmf_session_print(session, "cfgebd_5 = %u = 0x%x\n", cfgebd_5, cfgebd_5);
        break;
    }
    case BDMF_xxv_pcs_tx_ebd_6:
    {
        uint32_t cfgebd_6;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ebd_6_get(&cfgebd_6);
        bdmf_session_print(session, "cfgebd_6 = %u = 0x%x\n", cfgebd_6, cfgebd_6);
        break;
    }
    case BDMF_xxv_pcs_tx_ebd_7:
    {
        uint32_t cfgebd_7;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ebd_7_get(&cfgebd_7);
        bdmf_session_print(session, "cfgebd_7 = %u = 0x%x\n", cfgebd_7, cfgebd_7);
        break;
    }
    case BDMF_xxv_pcs_tx_ebd_8:
    {
        uint32_t cfgebd_8;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ebd_8_get(&cfgebd_8);
        bdmf_session_print(session, "cfgebd_8 = %u = 0x%x\n", cfgebd_8, cfgebd_8);
        break;
    }
    case BDMF_xxv_pcs_tx_ebd_9:
    {
        bdmf_boolean cfgebd_inv;
        bdmf_boolean cfgebd_9;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ebd_9_get(&cfgebd_inv, &cfgebd_9);
        bdmf_session_print(session, "cfgebd_inv = %u = 0x%x\n", cfgebd_inv, cfgebd_inv);
        bdmf_session_print(session, "cfgebd_9 = %u = 0x%x\n", cfgebd_9, cfgebd_9);
        break;
    }
    case BDMF_xxv_pcs_tx_ibi_1:
    {
        uint32_t cfgibi_1;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ibi_1_get(&cfgibi_1);
        bdmf_session_print(session, "cfgibi_1 = %u = 0x%x\n", cfgibi_1, cfgibi_1);
        break;
    }
    case BDMF_xxv_pcs_tx_ibi_2:
    {
        uint32_t cfgibi_2;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ibi_2_get(&cfgibi_2);
        bdmf_session_print(session, "cfgibi_2 = %u = 0x%x\n", cfgibi_2, cfgibi_2);
        break;
    }
    case BDMF_xxv_pcs_tx_ibi_3:
    {
        uint32_t cfgibi_3;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ibi_3_get(&cfgibi_3);
        bdmf_session_print(session, "cfgibi_3 = %u = 0x%x\n", cfgibi_3, cfgibi_3);
        break;
    }
    case BDMF_xxv_pcs_tx_ibi_4:
    {
        uint32_t cfgibi_4;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ibi_4_get(&cfgibi_4);
        bdmf_session_print(session, "cfgibi_4 = %u = 0x%x\n", cfgibi_4, cfgibi_4);
        break;
    }
    case BDMF_xxv_pcs_tx_ibi_5:
    {
        uint32_t cfgibi_5;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ibi_5_get(&cfgibi_5);
        bdmf_session_print(session, "cfgibi_5 = %u = 0x%x\n", cfgibi_5, cfgibi_5);
        break;
    }
    case BDMF_xxv_pcs_tx_ibi_6:
    {
        uint32_t cfgibi_6;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ibi_6_get(&cfgibi_6);
        bdmf_session_print(session, "cfgibi_6 = %u = 0x%x\n", cfgibi_6, cfgibi_6);
        break;
    }
    case BDMF_xxv_pcs_tx_ibi_7:
    {
        uint32_t cfgibi_7;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ibi_7_get(&cfgibi_7);
        bdmf_session_print(session, "cfgibi_7 = %u = 0x%x\n", cfgibi_7, cfgibi_7);
        break;
    }
    case BDMF_xxv_pcs_tx_ibi_8:
    {
        uint32_t cfgibi_8;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ibi_8_get(&cfgibi_8);
        bdmf_session_print(session, "cfgibi_8 = %u = 0x%x\n", cfgibi_8, cfgibi_8);
        break;
    }
    case BDMF_xxv_pcs_tx_ibi_9:
    {
        bdmf_boolean cfgibi_inv;
        bdmf_boolean cfgibi_9;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_ibi_9_get(&cfgibi_inv, &cfgibi_9);
        bdmf_session_print(session, "cfgibi_inv = %u = 0x%x\n", cfgibi_inv, cfgibi_inv);
        bdmf_session_print(session, "cfgibi_9 = %u = 0x%x\n", cfgibi_9, cfgibi_9);
        break;
    }
    case BDMF_xxv_pcs_tx_marker_1:
    {
        uint32_t cfgmarker_1;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_marker_1_get(&cfgmarker_1);
        bdmf_session_print(session, "cfgmarker_1 = %u = 0x%x\n", cfgmarker_1, cfgmarker_1);
        break;
    }
    case BDMF_xxv_pcs_tx_marker_2:
    {
        uint32_t cfgmarker_2;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_marker_2_get(&cfgmarker_2);
        bdmf_session_print(session, "cfgmarker_2 = %u = 0x%x\n", cfgmarker_2, cfgmarker_2);
        break;
    }
    case BDMF_xxv_pcs_tx_marker_3:
    {
        uint32_t cfgmarker_3;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_marker_3_get(&cfgmarker_3);
        bdmf_session_print(session, "cfgmarker_3 = %u = 0x%x\n", cfgmarker_3, cfgmarker_3);
        break;
    }
    case BDMF_xxv_pcs_tx_marker_4:
    {
        uint32_t cfgmarker_4;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_marker_4_get(&cfgmarker_4);
        bdmf_session_print(session, "cfgmarker_4 = %u = 0x%x\n", cfgmarker_4, cfgmarker_4);
        break;
    }
    case BDMF_xxv_pcs_tx_marker_5:
    {
        uint32_t cfgmarker_5;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_marker_5_get(&cfgmarker_5);
        bdmf_session_print(session, "cfgmarker_5 = %u = 0x%x\n", cfgmarker_5, cfgmarker_5);
        break;
    }
    case BDMF_xxv_pcs_tx_marker_6:
    {
        uint32_t cfgmarker_6;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_marker_6_get(&cfgmarker_6);
        bdmf_session_print(session, "cfgmarker_6 = %u = 0x%x\n", cfgmarker_6, cfgmarker_6);
        break;
    }
    case BDMF_xxv_pcs_tx_marker_7:
    {
        uint32_t cfgmarker_7;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_marker_7_get(&cfgmarker_7);
        bdmf_session_print(session, "cfgmarker_7 = %u = 0x%x\n", cfgmarker_7, cfgmarker_7);
        break;
    }
    case BDMF_xxv_pcs_tx_marker_8:
    {
        uint32_t cfgmarker_8;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_marker_8_get(&cfgmarker_8);
        bdmf_session_print(session, "cfgmarker_8 = %u = 0x%x\n", cfgmarker_8, cfgmarker_8);
        break;
    }
    case BDMF_xxv_pcs_tx_marker_9:
    {
        bdmf_boolean cfgmarker_9;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_marker_9_get(&cfgmarker_9);
        bdmf_session_print(session, "cfgmarker_9 = %u = 0x%x\n", cfgmarker_9, cfgmarker_9);
        break;
    }
    case BDMF_xxv_ldpc_ctl:
    {
        bdmf_boolean cfg_xxv_ldpc_enc_bypass_full_itlvr;
        bdmf_boolean cfg_xxv_ldpc_enc_bypass_user_ditlvr;
        err = ag_drv_wan_pcs0_xxv_ldpc_ctl_get(&cfg_xxv_ldpc_enc_bypass_full_itlvr, &cfg_xxv_ldpc_enc_bypass_user_ditlvr);
        bdmf_session_print(session, "cfg_xxv_ldpc_enc_bypass_full_itlvr = %u = 0x%x\n", cfg_xxv_ldpc_enc_bypass_full_itlvr, cfg_xxv_ldpc_enc_bypass_full_itlvr);
        bdmf_session_print(session, "cfg_xxv_ldpc_enc_bypass_user_ditlvr = %u = 0x%x\n", cfg_xxv_ldpc_enc_bypass_user_ditlvr, cfg_xxv_ldpc_enc_bypass_user_ditlvr);
        break;
    }
    case BDMF_xxv_pcs_spare_0:
    {
        uint32_t cfg_xxv_pcs_spare_regs_0;
        err = ag_drv_wan_pcs0_xxv_pcs_spare_0_get(&cfg_xxv_pcs_spare_regs_0);
        bdmf_session_print(session, "cfg_xxv_pcs_spare_regs_0 = %u = 0x%x\n", cfg_xxv_pcs_spare_regs_0, cfg_xxv_pcs_spare_regs_0);
        break;
    }
    case BDMF_xxv_pcs_spare_1:
    {
        uint32_t cfg_xxv_pcs_spare_regs_1;
        err = ag_drv_wan_pcs0_xxv_pcs_spare_1_get(&cfg_xxv_pcs_spare_regs_1);
        bdmf_session_print(session, "cfg_xxv_pcs_spare_regs_1 = %u = 0x%x\n", cfg_xxv_pcs_spare_regs_1, cfg_xxv_pcs_spare_regs_1);
        break;
    }
    case BDMF_xxv_pcs_rx_frmr_status:
    {
        uint8_t rx_frmr_alignment;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_frmr_status_get(&rx_frmr_alignment);
        bdmf_session_print(session, "rx_frmr_alignment = %u = 0x%x\n", rx_frmr_alignment, rx_frmr_alignment);
        break;
    }
    case BDMF_xxv_pcs_rx_sdb_cnt:
    {
        uint32_t sbd_found_cnt;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_sdb_cnt_get(&sbd_found_cnt);
        bdmf_session_print(session, "sbd_found_cnt = %u = 0x%x\n", sbd_found_cnt, sbd_found_cnt);
        break;
    }
    case BDMF_xxv_pcs_rx_edb_cnt:
    {
        uint32_t ebd_found_cnt;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_edb_cnt_get(&ebd_found_cnt);
        bdmf_session_print(session, "ebd_found_cnt = %u = 0x%x\n", ebd_found_cnt, ebd_found_cnt);
        break;
    }
    case BDMF_xxv_pcs_rx_frmr_cnt:
    {
        uint16_t ldpc_persist_decode_fail_cnt;
        uint16_t be_term_cnt;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_frmr_cnt_get(&ldpc_persist_decode_fail_cnt, &be_term_cnt);
        bdmf_session_print(session, "ldpc_persist_decode_fail_cnt = %u = 0x%x\n", ldpc_persist_decode_fail_cnt, ldpc_persist_decode_fail_cnt);
        bdmf_session_print(session, "be_term_cnt = %u = 0x%x\n", be_term_cnt, be_term_cnt);
        break;
    }
    case BDMF_xxv_pcs_rx_fec_cnt:
    {
        uint16_t ldpc_fail_cnt;
        uint16_t ldpc_pass_cnt;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_fec_cnt_get(&ldpc_fail_cnt, &ldpc_pass_cnt);
        bdmf_session_print(session, "ldpc_fail_cnt = %u = 0x%x\n", ldpc_fail_cnt, ldpc_fail_cnt);
        bdmf_session_print(session, "ldpc_pass_cnt = %u = 0x%x\n", ldpc_pass_cnt, ldpc_pass_cnt);
        break;
    }
    case BDMF_xxv_pcs_tx_lls_ctrl:
    {
        wan_pcs0_xxv_pcs_tx_lls_ctrl xxv_pcs_tx_lls_ctrl;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_lls_ctrl_get(&xxv_pcs_tx_lls_ctrl);
        bdmf_session_print(session, "llstxdone = %u = 0x%x\n", xxv_pcs_tx_lls_ctrl.llstxdone, xxv_pcs_tx_lls_ctrl.llstxdone);
        bdmf_session_print(session, "cfgllstxrpt = %u = 0x%x\n", xxv_pcs_tx_lls_ctrl.cfgllstxrpt, xxv_pcs_tx_lls_ctrl.cfgllstxrpt);
        bdmf_session_print(session, "cfgllssubtractoffset = %u = 0x%x\n", xxv_pcs_tx_lls_ctrl.cfgllssubtractoffset, xxv_pcs_tx_lls_ctrl.cfgllssubtractoffset);
        bdmf_session_print(session, "cfgllsusets64 = %u = 0x%x\n", xxv_pcs_tx_lls_ctrl.cfgllsusets64, xxv_pcs_tx_lls_ctrl.cfgllsusets64);
        bdmf_session_print(session, "cfgllsusets48 = %u = 0x%x\n", xxv_pcs_tx_lls_ctrl.cfgllsusets48, xxv_pcs_tx_lls_ctrl.cfgllsusets48);
        bdmf_session_print(session, "cfgllsppsen = %u = 0x%x\n", xxv_pcs_tx_lls_ctrl.cfgllsppsen, xxv_pcs_tx_lls_ctrl.cfgllsppsen);
        bdmf_session_print(session, "cfgllstsupdate = %u = 0x%x\n", xxv_pcs_tx_lls_ctrl.cfgllstsupdate, xxv_pcs_tx_lls_ctrl.cfgllstsupdate);
        bdmf_session_print(session, "cfgllsctcidlehdr = %u = 0x%x\n", xxv_pcs_tx_lls_ctrl.cfgllsctcidlehdr, xxv_pcs_tx_lls_ctrl.cfgllsctcidlehdr);
        bdmf_session_print(session, "cfgllsctcidletshdr = %u = 0x%x\n", xxv_pcs_tx_lls_ctrl.cfgllsctcidletshdr, xxv_pcs_tx_lls_ctrl.cfgllsctcidletshdr);
        bdmf_session_print(session, "cfgllsctcprehdr = %u = 0x%x\n", xxv_pcs_tx_lls_ctrl.cfgllsctcprehdr, xxv_pcs_tx_lls_ctrl.cfgllsctcprehdr);
        bdmf_session_print(session, "cfgllsctcpretshdr = %u = 0x%x\n", xxv_pcs_tx_lls_ctrl.cfgllsctcpretshdr, xxv_pcs_tx_lls_ctrl.cfgllsctcpretshdr);
        bdmf_session_print(session, "cfgllsorderedsettx = %u = 0x%x\n", xxv_pcs_tx_lls_ctrl.cfgllsorderedsettx, xxv_pcs_tx_lls_ctrl.cfgllsorderedsettx);
        bdmf_session_print(session, "cfgllsamcctx = %u = 0x%x\n", xxv_pcs_tx_lls_ctrl.cfgllsamcctx, xxv_pcs_tx_lls_ctrl.cfgllsamcctx);
        bdmf_session_print(session, "cfgllstimestamptx = %u = 0x%x\n", xxv_pcs_tx_lls_ctrl.cfgllstimestamptx, xxv_pcs_tx_lls_ctrl.cfgllstimestamptx);
        bdmf_session_print(session, "cfgllstxpre = %u = 0x%x\n", xxv_pcs_tx_lls_ctrl.cfgllstxpre, xxv_pcs_tx_lls_ctrl.cfgllstxpre);
        bdmf_session_print(session, "cfgllstxpreodd = %u = 0x%x\n", xxv_pcs_tx_lls_ctrl.cfgllstxpreodd, xxv_pcs_tx_lls_ctrl.cfgllstxpreodd);
        bdmf_session_print(session, "cfgllstxidle = %u = 0x%x\n", xxv_pcs_tx_lls_ctrl.cfgllstxidle, xxv_pcs_tx_lls_ctrl.cfgllstxidle);
        bdmf_session_print(session, "cfgllstxalways = %u = 0x%x\n", xxv_pcs_tx_lls_ctrl.cfgllstxalways, xxv_pcs_tx_lls_ctrl.cfgllstxalways);
        break;
    }
    case BDMF_xxv_pcs_tx_lls_data0:
    {
        uint32_t cfgllsmsgdata0;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_lls_data0_get(&cfgllsmsgdata0);
        bdmf_session_print(session, "cfgllsmsgdata0 = %u = 0x%x\n", cfgllsmsgdata0, cfgllsmsgdata0);
        break;
    }
    case BDMF_xxv_pcs_tx_lls_data1:
    {
        uint32_t cfgllsmsgdata1;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_lls_data1_get(&cfgllsmsgdata1);
        bdmf_session_print(session, "cfgllsmsgdata1 = %u = 0x%x\n", cfgllsmsgdata1, cfgllsmsgdata1);
        break;
    }
    case BDMF_xxv_pcs_tx_lls_rate:
    {
        uint16_t cfgllsmsgrate;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_lls_rate_get(&cfgllsmsgrate);
        bdmf_session_print(session, "cfgllsmsgrate = %u = 0x%x\n", cfgllsmsgrate, cfgllsmsgrate);
        break;
    }
    case BDMF_xxv_pcs_tx_lls_offset_low:
    {
        uint32_t cfgllsoffset_low;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_lls_offset_low_get(&cfgllsoffset_low);
        bdmf_session_print(session, "cfgllsoffset_low = %u = 0x%x\n", cfgllsoffset_low, cfgllsoffset_low);
        break;
    }
    case BDMF_xxv_pcs_tx_lls_offset_high:
    {
        uint32_t cfgllsoffset_high;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_lls_offset_high_get(&cfgllsoffset_high);
        bdmf_session_print(session, "cfgllsoffset_high = %u = 0x%x\n", cfgllsoffset_high, cfgllsoffset_high);
        break;
    }
    case BDMF_xxv_pcs_tx_lls_timestamp:
    {
        uint16_t timestamptx;
        uint16_t timestamprx;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_lls_timestamp_get(&timestamptx, &timestamprx);
        bdmf_session_print(session, "timestamptx = %u = 0x%x\n", timestamptx, timestamptx);
        bdmf_session_print(session, "timestamprx = %u = 0x%x\n", timestamprx, timestamprx);
        break;
    }
    case BDMF_xxv_pcs_tx_lls_tx_ts64_low:
    {
        uint32_t timestamptxts_l;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_lls_tx_ts64_low_get(&timestamptxts_l);
        bdmf_session_print(session, "timestamptxts_l = %u = 0x%x\n", timestamptxts_l, timestamptxts_l);
        break;
    }
    case BDMF_xxv_pcs_tx_lls_tx_ts64_high:
    {
        uint32_t timestamptxts_h;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_lls_tx_ts64_high_get(&timestamptxts_h);
        bdmf_session_print(session, "timestamptxts_h = %u = 0x%x\n", timestamptxts_h, timestamptxts_h);
        break;
    }
    case BDMF_xxv_pcs_tx_lls_rx_ts64_low:
    {
        uint32_t timestamprxts_l;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_lls_rx_ts64_low_get(&timestamprxts_l);
        bdmf_session_print(session, "timestamprxts_l = %u = 0x%x\n", timestamprxts_l, timestamprxts_l);
        break;
    }
    case BDMF_xxv_pcs_tx_lls_rx_ts64_high:
    {
        uint32_t timestamprxts_h;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_lls_rx_ts64_high_get(&timestamprxts_h);
        bdmf_session_print(session, "timestamprxts_h = %u = 0x%x\n", timestamprxts_h, timestamprxts_h);
        break;
    }
    case BDMF_xxv_pcs_rx_lls_ctrl:
    {
        wan_pcs0_xxv_pcs_rx_lls_ctrl xxv_pcs_rx_lls_ctrl;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_lls_ctrl_get(&xxv_pcs_rx_lls_ctrl);
        bdmf_session_print(session, "llsmsgrxdatavld = %u = 0x%x\n", xxv_pcs_rx_lls_ctrl.llsmsgrxdatavld, xxv_pcs_rx_lls_ctrl.llsmsgrxdatavld);
        bdmf_session_print(session, "llsmsgrxtsvld = %u = 0x%x\n", xxv_pcs_rx_lls_ctrl.llsmsgrxtsvld, xxv_pcs_rx_lls_ctrl.llsmsgrxtsvld);
        bdmf_session_print(session, "llsrxmsgempty = %u = 0x%x\n", xxv_pcs_rx_lls_ctrl.llsrxmsgempty, xxv_pcs_rx_lls_ctrl.llsrxmsgempty);
        bdmf_session_print(session, "llsrxmsgfull = %u = 0x%x\n", xxv_pcs_rx_lls_ctrl.llsrxmsgfull, xxv_pcs_rx_lls_ctrl.llsrxmsgfull);
        bdmf_session_print(session, "cfgllsorderedsetrx = %u = 0x%x\n", xxv_pcs_rx_lls_ctrl.cfgllsorderedsetrx, xxv_pcs_rx_lls_ctrl.cfgllsorderedsetrx);
        bdmf_session_print(session, "cfgllsamccrx = %u = 0x%x\n", xxv_pcs_rx_lls_ctrl.cfgllsamccrx, xxv_pcs_rx_lls_ctrl.cfgllsamccrx);
        bdmf_session_print(session, "cfgllstimestampenrx = %u = 0x%x\n", xxv_pcs_rx_lls_ctrl.cfgllstimestampenrx, xxv_pcs_rx_lls_ctrl.cfgllstimestampenrx);
        bdmf_session_print(session, "cfgllsmsgack = %u = 0x%x\n", xxv_pcs_rx_lls_ctrl.cfgllsmsgack, xxv_pcs_rx_lls_ctrl.cfgllsmsgack);
        break;
    }
    case BDMF_xxv_pcs_rx_lls_data0:
    {
        uint32_t llsmsgrxdata0;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_lls_data0_get(&llsmsgrxdata0);
        bdmf_session_print(session, "llsmsgrxdata0 = %u = 0x%x\n", llsmsgrxdata0, llsmsgrxdata0);
        break;
    }
    case BDMF_xxv_pcs_rx_lls_data1:
    {
        uint32_t llsmsgrxdata1;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_lls_data1_get(&llsmsgrxdata1);
        bdmf_session_print(session, "llsmsgrxdata1 = %u = 0x%x\n", llsmsgrxdata1, llsmsgrxdata1);
        break;
    }
    case BDMF_xxv_pcs_tx_test_gen_ctl:
    {
        bdmf_boolean cfgxxvpcstxtestgenvlddis;
        bdmf_boolean cfgxxvpcstxtestgenen;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_ctl_get(&cfgxxvpcstxtestgenvlddis, &cfgxxvpcstxtestgenen);
        bdmf_session_print(session, "cfgxxvpcstxtestgenvlddis = %u = 0x%x\n", cfgxxvpcstxtestgenvlddis, cfgxxvpcstxtestgenvlddis);
        bdmf_session_print(session, "cfgxxvpcstxtestgenen = %u = 0x%x\n", cfgxxvpcstxtestgenen, cfgxxvpcstxtestgenen);
        break;
    }
    case BDMF_xxv_pcs_tx_test_gen_sh:
    {
        uint8_t cfgxxvpcstxtestgensh;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_sh_get(&cfgxxvpcstxtestgensh);
        bdmf_session_print(session, "cfgxxvpcstxtestgensh = %u = 0x%x\n", cfgxxvpcstxtestgensh, cfgxxvpcstxtestgensh);
        break;
    }
    case BDMF_xxv_pcs_tx_test_gen_seed_low:
    {
        uint32_t cfgxxvpcstxtestgenseedlow;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_seed_low_get(&cfgxxvpcstxtestgenseedlow);
        bdmf_session_print(session, "cfgxxvpcstxtestgenseedlow = %u = 0x%x\n", cfgxxvpcstxtestgenseedlow, cfgxxvpcstxtestgenseedlow);
        break;
    }
    case BDMF_xxv_pcs_tx_test_gen_seed_high:
    {
        uint32_t cfgxxvpcstxtestgenseedhigh;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_seed_high_get(&cfgxxvpcstxtestgenseedhigh);
        bdmf_session_print(session, "cfgxxvpcstxtestgenseedhigh = %u = 0x%x\n", cfgxxvpcstxtestgenseedhigh, cfgxxvpcstxtestgenseedhigh);
        break;
    }
    case BDMF_xxv_pcs_tx_test_gen_data_low:
    {
        uint32_t cfgxxvpcstxtestgendatalow;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_data_low_get(&cfgxxvpcstxtestgendatalow);
        bdmf_session_print(session, "cfgxxvpcstxtestgendatalow = %u = 0x%x\n", cfgxxvpcstxtestgendatalow, cfgxxvpcstxtestgendatalow);
        break;
    }
    case BDMF_xxv_pcs_tx_test_gen_data_high:
    {
        uint32_t cfgxxvpcstxtestgendatahigh;
        err = ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_data_high_get(&cfgxxvpcstxtestgendatahigh);
        bdmf_session_print(session, "cfgxxvpcstxtestgendatahigh = %u = 0x%x\n", cfgxxvpcstxtestgendatahigh, cfgxxvpcstxtestgendatahigh);
        break;
    }
    case BDMF_xxv_pcs_rx_test_ctl:
    {
        bdmf_boolean cfgxxvpcsrxtestpsudodeten;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_test_ctl_get(&cfgxxvpcsrxtestpsudodeten);
        bdmf_session_print(session, "cfgxxvpcsrxtestpsudodeten = %u = 0x%x\n", cfgxxvpcsrxtestpsudodeten, cfgxxvpcsrxtestpsudodeten);
        break;
    }
    case BDMF_xxv_pcs_rx_psudo_stat:
    {
        bdmf_boolean xxvrxxtestpsudotype;
        bdmf_boolean xxvrxxtestpsudolock;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_psudo_stat_get(&xxvrxxtestpsudotype, &xxvrxxtestpsudolock);
        bdmf_session_print(session, "xxvrxxtestpsudotype = %u = 0x%x\n", xxvrxxtestpsudotype, xxvrxxtestpsudotype);
        bdmf_session_print(session, "xxvrxxtestpsudolock = %u = 0x%x\n", xxvrxxtestpsudolock, xxvrxxtestpsudolock);
        break;
    }
    case BDMF_xxv_pcs_rx_psudo_err_cnt:
    {
        uint32_t xxvrxxtestpsudoerrcnt;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_psudo_err_cnt_get(&xxvrxxtestpsudoerrcnt);
        bdmf_session_print(session, "xxvrxxtestpsudoerrcnt = %u = 0x%x\n", xxvrxxtestpsudoerrcnt, xxvrxxtestpsudoerrcnt);
        break;
    }
    case BDMF_xxv_pcs_rx_test_psudo_pat_sh:
    {
        uint8_t cfgxxvpcsrxtestpsudodetpatsh;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat_sh_get(&cfgxxvpcsrxtestpsudodetpatsh);
        bdmf_session_print(session, "cfgxxvpcsrxtestpsudodetpatsh = %u = 0x%x\n", cfgxxvpcsrxtestpsudodetpatsh, cfgxxvpcsrxtestpsudodetpatsh);
        break;
    }
    case BDMF_xxv_pcs_rx_test_psudo_pat1_low:
    {
        uint32_t cfgxxvpcsrxtestpsudodetpat1low;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat1_low_get(&cfgxxvpcsrxtestpsudodetpat1low);
        bdmf_session_print(session, "cfgxxvpcsrxtestpsudodetpat1low = %u = 0x%x\n", cfgxxvpcsrxtestpsudodetpat1low, cfgxxvpcsrxtestpsudodetpat1low);
        break;
    }
    case BDMF_xxv_pcs_rx_test_psudo_pat1_high:
    {
        uint32_t cfgxxvpcsrxtestpsudodetpat1high;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat1_high_get(&cfgxxvpcsrxtestpsudodetpat1high);
        bdmf_session_print(session, "cfgxxvpcsrxtestpsudodetpat1high = %u = 0x%x\n", cfgxxvpcsrxtestpsudodetpat1high, cfgxxvpcsrxtestpsudodetpat1high);
        break;
    }
    case BDMF_xxv_pcs_rx_test_psudo_pat2_low:
    {
        uint32_t cfgxxvpcsrxtestpsudodetpat2low;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat2_low_get(&cfgxxvpcsrxtestpsudodetpat2low);
        bdmf_session_print(session, "cfgxxvpcsrxtestpsudodetpat2low = %u = 0x%x\n", cfgxxvpcsrxtestpsudodetpat2low, cfgxxvpcsrxtestpsudodetpat2low);
        break;
    }
    case BDMF_xxv_pcs_rx_test_psudo_pat2_high:
    {
        uint32_t cfgxxvpcsrxtestpsudodetpat2high;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat2_high_get(&cfgxxvpcsrxtestpsudodetpat2high);
        bdmf_session_print(session, "cfgxxvpcsrxtestpsudodetpat2high = %u = 0x%x\n", cfgxxvpcsrxtestpsudodetpat2high, cfgxxvpcsrxtestpsudodetpat2high);
        break;
    }
    case BDMF_xxv_pcs_err0_inject_cnt:
    {
        uint32_t xxvpcserr0injectcnt;
        err = ag_drv_wan_pcs0_xxv_pcs_err0_inject_cnt_get(&xxvpcserr0injectcnt);
        bdmf_session_print(session, "xxvpcserr0injectcnt = %u = 0x%x\n", xxvpcserr0injectcnt, xxvpcserr0injectcnt);
        break;
    }
    case BDMF_xxv_pcs_err1_inject_cnt:
    {
        uint32_t xxvpcserr1injectcnt;
        err = ag_drv_wan_pcs0_xxv_pcs_err1_inject_cnt_get(&xxvpcserr1injectcnt);
        bdmf_session_print(session, "xxvpcserr1injectcnt = %u = 0x%x\n", xxvpcserr1injectcnt, xxvpcserr1injectcnt);
        break;
    }
    case BDMF_xxv_pcs_rx_bm_frmr_rogue_onu_detect:
    {
        wan_pcs0_xxv_pcs_rx_bm_frmr_rogue_onu_detect xxv_pcs_rx_bm_frmr_rogue_onu_detect;
        err = ag_drv_wan_pcs0_xxv_pcs_rx_bm_frmr_rogue_onu_detect_get(&xxv_pcs_rx_bm_frmr_rogue_onu_detect);
        bdmf_session_print(session, "cfg_rogue_onu_index = %u = 0x%x\n", xxv_pcs_rx_bm_frmr_rogue_onu_detect.cfg_rogue_onu_index, xxv_pcs_rx_bm_frmr_rogue_onu_detect.cfg_rogue_onu_index);
        bdmf_session_print(session, "cfg_rogue_onu_hamming = %u = 0x%x\n", xxv_pcs_rx_bm_frmr_rogue_onu_detect.cfg_rogue_onu_hamming, xxv_pcs_rx_bm_frmr_rogue_onu_detect.cfg_rogue_onu_hamming);
        bdmf_session_print(session, "cfg_rogue_onu_pattern = %u = 0x%x\n", xxv_pcs_rx_bm_frmr_rogue_onu_detect.cfg_rogue_onu_pattern, xxv_pcs_rx_bm_frmr_rogue_onu_detect.cfg_rogue_onu_pattern);
        bdmf_session_print(session, "cfg_rogue_onu_index_slot_en = %u = 0x%x\n", xxv_pcs_rx_bm_frmr_rogue_onu_detect.cfg_rogue_onu_index_slot_en, xxv_pcs_rx_bm_frmr_rogue_onu_detect.cfg_rogue_onu_index_slot_en);
        bdmf_session_print(session, "cfg_rogue_onu_unassigned_en = %u = 0x%x\n", xxv_pcs_rx_bm_frmr_rogue_onu_detect.cfg_rogue_onu_unassigned_en, xxv_pcs_rx_bm_frmr_rogue_onu_detect.cfg_rogue_onu_unassigned_en);
        break;
    }
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

static int bcm_wan_pcs0_cli_test(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_test_method m = parm[0].value.unumber;
    bdmf_error_t err = BDMF_ERR_OK;

    {
        bdmf_boolean xxv_pcs_rx_common_rst_n=gtmv(m, 1);
        bdmf_boolean xxv_pcs_tx_rst_n=gtmv(m, 1);
        bdmf_boolean xxv_pcs_rx_ae_rst_n=gtmv(m, 1);
        bdmf_boolean xxv_pcs_rx_rst_n=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_soft_reset_set( %u %u %u %u)\n", xxv_pcs_rx_common_rst_n, xxv_pcs_tx_rst_n, xxv_pcs_rx_ae_rst_n, xxv_pcs_rx_rst_n);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_soft_reset_set(xxv_pcs_rx_common_rst_n, xxv_pcs_tx_rst_n, xxv_pcs_rx_ae_rst_n, xxv_pcs_rx_rst_n);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_soft_reset_get( &xxv_pcs_rx_common_rst_n, &xxv_pcs_tx_rst_n, &xxv_pcs_rx_ae_rst_n, &xxv_pcs_rx_rst_n);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_soft_reset_get( %u %u %u %u)\n", xxv_pcs_rx_common_rst_n, xxv_pcs_tx_rst_n, xxv_pcs_rx_ae_rst_n, xxv_pcs_rx_rst_n);
        if(err || xxv_pcs_rx_common_rst_n!=gtmv(m, 1) || xxv_pcs_tx_rst_n!=gtmv(m, 1) || xxv_pcs_rx_ae_rst_n!=gtmv(m, 1) || xxv_pcs_rx_rst_n!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        wan_pcs0_xxv_pcs_rx_int xxv_pcs_rx_int = {.int_no_sbd_in_gnt_window=gtmv(m, 1), .int_no_ebd_after_sbd_in_window=gtmv(m, 1), .intxxvpcsrxtestpsudoerr=gtmv(m, 1), .intxxvpcsrxtestpsudolock=gtmv(m, 1), .int_onu_index_detect=gtmv(m, 1), .int_unassign_detect=gtmv(m, 1), .int_max_time_expired=gtmv(m, 1), .int_cwb_input_ovrn=gtmv(m, 1), .int_cwb_ts_fifo_ovrn=gtmv(m, 1), .int_frmr_ts_fifo_ovrn=gtmv(m, 1), .int_frmr_inbuf_ovrn=gtmv(m, 1), .int_frmr_lock_cm=gtmv(m, 1), .int_frmr_lock_bm=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_int_set( %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", xxv_pcs_rx_int.int_no_sbd_in_gnt_window, xxv_pcs_rx_int.int_no_ebd_after_sbd_in_window, xxv_pcs_rx_int.intxxvpcsrxtestpsudoerr, xxv_pcs_rx_int.intxxvpcsrxtestpsudolock, xxv_pcs_rx_int.int_onu_index_detect, xxv_pcs_rx_int.int_unassign_detect, xxv_pcs_rx_int.int_max_time_expired, xxv_pcs_rx_int.int_cwb_input_ovrn, xxv_pcs_rx_int.int_cwb_ts_fifo_ovrn, xxv_pcs_rx_int.int_frmr_ts_fifo_ovrn, xxv_pcs_rx_int.int_frmr_inbuf_ovrn, xxv_pcs_rx_int.int_frmr_lock_cm, xxv_pcs_rx_int.int_frmr_lock_bm);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_int_set(&xxv_pcs_rx_int);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_int_get( &xxv_pcs_rx_int);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_int_get( %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", xxv_pcs_rx_int.int_no_sbd_in_gnt_window, xxv_pcs_rx_int.int_no_ebd_after_sbd_in_window, xxv_pcs_rx_int.intxxvpcsrxtestpsudoerr, xxv_pcs_rx_int.intxxvpcsrxtestpsudolock, xxv_pcs_rx_int.int_onu_index_detect, xxv_pcs_rx_int.int_unassign_detect, xxv_pcs_rx_int.int_max_time_expired, xxv_pcs_rx_int.int_cwb_input_ovrn, xxv_pcs_rx_int.int_cwb_ts_fifo_ovrn, xxv_pcs_rx_int.int_frmr_ts_fifo_ovrn, xxv_pcs_rx_int.int_frmr_inbuf_ovrn, xxv_pcs_rx_int.int_frmr_lock_cm, xxv_pcs_rx_int.int_frmr_lock_bm);
        if(err || xxv_pcs_rx_int.int_no_sbd_in_gnt_window!=gtmv(m, 1) || xxv_pcs_rx_int.int_no_ebd_after_sbd_in_window!=gtmv(m, 1) || xxv_pcs_rx_int.intxxvpcsrxtestpsudoerr!=gtmv(m, 1) || xxv_pcs_rx_int.intxxvpcsrxtestpsudolock!=gtmv(m, 1) || xxv_pcs_rx_int.int_onu_index_detect!=gtmv(m, 1) || xxv_pcs_rx_int.int_unassign_detect!=gtmv(m, 1) || xxv_pcs_rx_int.int_max_time_expired!=gtmv(m, 1) || xxv_pcs_rx_int.int_cwb_input_ovrn!=gtmv(m, 1) || xxv_pcs_rx_int.int_cwb_ts_fifo_ovrn!=gtmv(m, 1) || xxv_pcs_rx_int.int_frmr_ts_fifo_ovrn!=gtmv(m, 1) || xxv_pcs_rx_int.int_frmr_inbuf_ovrn!=gtmv(m, 1) || xxv_pcs_rx_int.int_frmr_lock_cm!=gtmv(m, 1) || xxv_pcs_rx_int.int_frmr_lock_bm!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        wan_pcs0_xxv_pcs_rx_int_mask xxv_pcs_rx_int_mask = {.int_no_sbd_in_gnt_window_mask=gtmv(m, 1), .int_no_ebd_after_sbd_in_window_mask=gtmv(m, 1), .intxxvpcsrxtestpsudoerrmask=gtmv(m, 1), .intxxvpcsrxtestpsudolockmask=gtmv(m, 1), .int_onu_index_detect_mask=gtmv(m, 1), .int_unassign_detect_mask=gtmv(m, 1), .int_max_time_expired_mask=gtmv(m, 1), .int_cwb_input_ovrn_mask=gtmv(m, 1), .int_cwb_ts_fifo_ovrn_mask=gtmv(m, 1), .int_frmr_ts_fifo_ovrn_mask=gtmv(m, 1), .int_frmr_inbuf_ovrn_mask=gtmv(m, 1), .int_frmr_lock_cm_mask=gtmv(m, 1), .int_frmr_lock_bm_mask=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_int_mask_set( %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", xxv_pcs_rx_int_mask.int_no_sbd_in_gnt_window_mask, xxv_pcs_rx_int_mask.int_no_ebd_after_sbd_in_window_mask, xxv_pcs_rx_int_mask.intxxvpcsrxtestpsudoerrmask, xxv_pcs_rx_int_mask.intxxvpcsrxtestpsudolockmask, xxv_pcs_rx_int_mask.int_onu_index_detect_mask, xxv_pcs_rx_int_mask.int_unassign_detect_mask, xxv_pcs_rx_int_mask.int_max_time_expired_mask, xxv_pcs_rx_int_mask.int_cwb_input_ovrn_mask, xxv_pcs_rx_int_mask.int_cwb_ts_fifo_ovrn_mask, xxv_pcs_rx_int_mask.int_frmr_ts_fifo_ovrn_mask, xxv_pcs_rx_int_mask.int_frmr_inbuf_ovrn_mask, xxv_pcs_rx_int_mask.int_frmr_lock_cm_mask, xxv_pcs_rx_int_mask.int_frmr_lock_bm_mask);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_int_mask_set(&xxv_pcs_rx_int_mask);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_int_mask_get( &xxv_pcs_rx_int_mask);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_int_mask_get( %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", xxv_pcs_rx_int_mask.int_no_sbd_in_gnt_window_mask, xxv_pcs_rx_int_mask.int_no_ebd_after_sbd_in_window_mask, xxv_pcs_rx_int_mask.intxxvpcsrxtestpsudoerrmask, xxv_pcs_rx_int_mask.intxxvpcsrxtestpsudolockmask, xxv_pcs_rx_int_mask.int_onu_index_detect_mask, xxv_pcs_rx_int_mask.int_unassign_detect_mask, xxv_pcs_rx_int_mask.int_max_time_expired_mask, xxv_pcs_rx_int_mask.int_cwb_input_ovrn_mask, xxv_pcs_rx_int_mask.int_cwb_ts_fifo_ovrn_mask, xxv_pcs_rx_int_mask.int_frmr_ts_fifo_ovrn_mask, xxv_pcs_rx_int_mask.int_frmr_inbuf_ovrn_mask, xxv_pcs_rx_int_mask.int_frmr_lock_cm_mask, xxv_pcs_rx_int_mask.int_frmr_lock_bm_mask);
        if(err || xxv_pcs_rx_int_mask.int_no_sbd_in_gnt_window_mask!=gtmv(m, 1) || xxv_pcs_rx_int_mask.int_no_ebd_after_sbd_in_window_mask!=gtmv(m, 1) || xxv_pcs_rx_int_mask.intxxvpcsrxtestpsudoerrmask!=gtmv(m, 1) || xxv_pcs_rx_int_mask.intxxvpcsrxtestpsudolockmask!=gtmv(m, 1) || xxv_pcs_rx_int_mask.int_onu_index_detect_mask!=gtmv(m, 1) || xxv_pcs_rx_int_mask.int_unassign_detect_mask!=gtmv(m, 1) || xxv_pcs_rx_int_mask.int_max_time_expired_mask!=gtmv(m, 1) || xxv_pcs_rx_int_mask.int_cwb_input_ovrn_mask!=gtmv(m, 1) || xxv_pcs_rx_int_mask.int_cwb_ts_fifo_ovrn_mask!=gtmv(m, 1) || xxv_pcs_rx_int_mask.int_frmr_ts_fifo_ovrn_mask!=gtmv(m, 1) || xxv_pcs_rx_int_mask.int_frmr_inbuf_ovrn_mask!=gtmv(m, 1) || xxv_pcs_rx_int_mask.int_frmr_lock_cm_mask!=gtmv(m, 1) || xxv_pcs_rx_int_mask.int_frmr_lock_bm_mask!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_cm_persist_fail_dis=gtmv(m, 1);
        bdmf_boolean cfg_rx_10g_loopback_mode=gtmv(m, 1);
        bdmf_boolean cfg_rx_use_cm_framer=gtmv(m, 1);
        bdmf_boolean cfg_rx_diff_dec=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_common_frmr_ctrl_set( %u %u %u %u)\n", cfg_cm_persist_fail_dis, cfg_rx_10g_loopback_mode, cfg_rx_use_cm_framer, cfg_rx_diff_dec);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_common_frmr_ctrl_set(cfg_cm_persist_fail_dis, cfg_rx_10g_loopback_mode, cfg_rx_use_cm_framer, cfg_rx_diff_dec);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_common_frmr_ctrl_get( &cfg_cm_persist_fail_dis, &cfg_rx_10g_loopback_mode, &cfg_rx_use_cm_framer, &cfg_rx_diff_dec);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_common_frmr_ctrl_get( %u %u %u %u)\n", cfg_cm_persist_fail_dis, cfg_rx_10g_loopback_mode, cfg_rx_use_cm_framer, cfg_rx_diff_dec);
        if(err || cfg_cm_persist_fail_dis!=gtmv(m, 1) || cfg_rx_10g_loopback_mode!=gtmv(m, 1) || cfg_rx_use_cm_framer!=gtmv(m, 1) || cfg_rx_diff_dec!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        wan_pcs0_xxv_pcs_rx_bm_frmr_ctrl xxv_pcs_rx_bm_frmr_ctrl = {.cfg_bm_sbd_codeword_window=gtmv(m, 7), .cfg_bm_sbd_codeword_window_en=gtmv(m, 1), .cfg_bm_force_lock=gtmv(m, 1), .cfg_bm_force_unlock=gtmv(m, 1), .cfg_bm_ebd_hamming_dist=gtmv(m, 5), .cfg_bm_sbd_hamming_dist=gtmv(m, 7)};
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_bm_frmr_ctrl_set( %u %u %u %u %u %u)\n", xxv_pcs_rx_bm_frmr_ctrl.cfg_bm_sbd_codeword_window, xxv_pcs_rx_bm_frmr_ctrl.cfg_bm_sbd_codeword_window_en, xxv_pcs_rx_bm_frmr_ctrl.cfg_bm_force_lock, xxv_pcs_rx_bm_frmr_ctrl.cfg_bm_force_unlock, xxv_pcs_rx_bm_frmr_ctrl.cfg_bm_ebd_hamming_dist, xxv_pcs_rx_bm_frmr_ctrl.cfg_bm_sbd_hamming_dist);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_bm_frmr_ctrl_set(&xxv_pcs_rx_bm_frmr_ctrl);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_bm_frmr_ctrl_get( &xxv_pcs_rx_bm_frmr_ctrl);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_bm_frmr_ctrl_get( %u %u %u %u %u %u)\n", xxv_pcs_rx_bm_frmr_ctrl.cfg_bm_sbd_codeword_window, xxv_pcs_rx_bm_frmr_ctrl.cfg_bm_sbd_codeword_window_en, xxv_pcs_rx_bm_frmr_ctrl.cfg_bm_force_lock, xxv_pcs_rx_bm_frmr_ctrl.cfg_bm_force_unlock, xxv_pcs_rx_bm_frmr_ctrl.cfg_bm_ebd_hamming_dist, xxv_pcs_rx_bm_frmr_ctrl.cfg_bm_sbd_hamming_dist);
        if(err || xxv_pcs_rx_bm_frmr_ctrl.cfg_bm_sbd_codeword_window!=gtmv(m, 7) || xxv_pcs_rx_bm_frmr_ctrl.cfg_bm_sbd_codeword_window_en!=gtmv(m, 1) || xxv_pcs_rx_bm_frmr_ctrl.cfg_bm_force_lock!=gtmv(m, 1) || xxv_pcs_rx_bm_frmr_ctrl.cfg_bm_force_unlock!=gtmv(m, 1) || xxv_pcs_rx_bm_frmr_ctrl.cfg_bm_ebd_hamming_dist!=gtmv(m, 5) || xxv_pcs_rx_bm_frmr_ctrl.cfg_bm_sbd_hamming_dist!=gtmv(m, 7))
            return err ? err : BDMF_ERR_IO;
    }
    {
        wan_pcs0_xxv_pcs_rx_bm_frmr_burst_timers xxv_pcs_rx_bm_frmr_burst_timers = {.cfg_bm_ebd_hunt_cnt=gtmv(m, 8), .cfg_bm_lock_once_per_burst=gtmv(m, 1), .cfg_bm_sob_hunt_be_dis=gtmv(m, 1), .cfg_bm_sob_hunt_win_en=gtmv(m, 1), .cfg_bm_sob_hunt_max=gtmv(m, 8), .cfg_bm_sob_hunt_min=gtmv(m, 8)};
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_bm_frmr_burst_timers_set( %u %u %u %u %u %u)\n", xxv_pcs_rx_bm_frmr_burst_timers.cfg_bm_ebd_hunt_cnt, xxv_pcs_rx_bm_frmr_burst_timers.cfg_bm_lock_once_per_burst, xxv_pcs_rx_bm_frmr_burst_timers.cfg_bm_sob_hunt_be_dis, xxv_pcs_rx_bm_frmr_burst_timers.cfg_bm_sob_hunt_win_en, xxv_pcs_rx_bm_frmr_burst_timers.cfg_bm_sob_hunt_max, xxv_pcs_rx_bm_frmr_burst_timers.cfg_bm_sob_hunt_min);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_bm_frmr_burst_timers_set(&xxv_pcs_rx_bm_frmr_burst_timers);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_bm_frmr_burst_timers_get( &xxv_pcs_rx_bm_frmr_burst_timers);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_bm_frmr_burst_timers_get( %u %u %u %u %u %u)\n", xxv_pcs_rx_bm_frmr_burst_timers.cfg_bm_ebd_hunt_cnt, xxv_pcs_rx_bm_frmr_burst_timers.cfg_bm_lock_once_per_burst, xxv_pcs_rx_bm_frmr_burst_timers.cfg_bm_sob_hunt_be_dis, xxv_pcs_rx_bm_frmr_burst_timers.cfg_bm_sob_hunt_win_en, xxv_pcs_rx_bm_frmr_burst_timers.cfg_bm_sob_hunt_max, xxv_pcs_rx_bm_frmr_burst_timers.cfg_bm_sob_hunt_min);
        if(err || xxv_pcs_rx_bm_frmr_burst_timers.cfg_bm_ebd_hunt_cnt!=gtmv(m, 8) || xxv_pcs_rx_bm_frmr_burst_timers.cfg_bm_lock_once_per_burst!=gtmv(m, 1) || xxv_pcs_rx_bm_frmr_burst_timers.cfg_bm_sob_hunt_be_dis!=gtmv(m, 1) || xxv_pcs_rx_bm_frmr_burst_timers.cfg_bm_sob_hunt_win_en!=gtmv(m, 1) || xxv_pcs_rx_bm_frmr_burst_timers.cfg_bm_sob_hunt_max!=gtmv(m, 8) || xxv_pcs_rx_bm_frmr_burst_timers.cfg_bm_sob_hunt_min!=gtmv(m, 8))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_cm_force_unlock=gtmv(m, 1);
        uint16_t cfg_cm_sync_pattern=gtmv(m, 10);
        uint8_t cfg_cm_hamming_dist=gtmv(m, 2);
        uint8_t cfg_cm_match_target=gtmv(m, 4);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_cm_frmr_ctrl_set( %u %u %u %u)\n", cfg_cm_force_unlock, cfg_cm_sync_pattern, cfg_cm_hamming_dist, cfg_cm_match_target);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_cm_frmr_ctrl_set(cfg_cm_force_unlock, cfg_cm_sync_pattern, cfg_cm_hamming_dist, cfg_cm_match_target);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_cm_frmr_ctrl_get( &cfg_cm_force_unlock, &cfg_cm_sync_pattern, &cfg_cm_hamming_dist, &cfg_cm_match_target);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_cm_frmr_ctrl_get( %u %u %u %u)\n", cfg_cm_force_unlock, cfg_cm_sync_pattern, cfg_cm_hamming_dist, cfg_cm_match_target);
        if(err || cfg_cm_force_unlock!=gtmv(m, 1) || cfg_cm_sync_pattern!=gtmv(m, 10) || cfg_cm_hamming_dist!=gtmv(m, 2) || cfg_cm_match_target!=gtmv(m, 4))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfg_max_ldpc_latency=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_cwb_ctrl_set( %u)\n", cfg_max_ldpc_latency);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_cwb_ctrl_set(cfg_max_ldpc_latency);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_cwb_ctrl_get( &cfg_max_ldpc_latency);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_cwb_ctrl_get( %u)\n", cfg_max_ldpc_latency);
        if(err || cfg_max_ldpc_latency!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfgcl49ordersetdis=gtmv(m, 1);
        bdmf_boolean cfgcl49poncodedis=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_dscram_ctl_set( %u %u)\n", cfgcl49ordersetdis, cfgcl49poncodedis);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_dscram_ctl_set(cfgcl49ordersetdis, cfgcl49poncodedis);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_dscram_ctl_get( &cfgcl49ordersetdis, &cfgcl49poncodedis);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_dscram_ctl_get( %u %u)\n", cfgcl49ordersetdis, cfgcl49poncodedis);
        if(err || cfgcl49ordersetdis!=gtmv(m, 1) || cfgcl49poncodedis!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgscrburstseed_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_dscram_seed_0_set( %u)\n", cfgscrburstseed_0);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_dscram_seed_0_set(cfgscrburstseed_0);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_dscram_seed_0_get( &cfgscrburstseed_0);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_dscram_seed_0_get( %u)\n", cfgscrburstseed_0);
        if(err || cfgscrburstseed_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgscrburstseed_1=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_dscram_seed_1_set( %u)\n", cfgscrburstseed_1);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_dscram_seed_1_set(cfgscrburstseed_1);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_dscram_seed_1_get( &cfgscrburstseed_1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_dscram_seed_1_get( %u)\n", cfgscrburstseed_1);
        if(err || cfgscrburstseed_1!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_rx_xcode_dis_scr_sh_btf=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_xcode_ctrl_set( %u)\n", cfg_rx_xcode_dis_scr_sh_btf);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_xcode_ctrl_set(cfg_rx_xcode_dis_scr_sh_btf);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_xcode_ctrl_get( &cfg_rx_xcode_dis_scr_sh_btf);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_xcode_ctrl_get( %u)\n", cfg_rx_xcode_dis_scr_sh_btf);
        if(err || cfg_rx_xcode_dis_scr_sh_btf!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t xxvpcsrx64b66bdecstartcnt=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_64b66b_start_cnt_set( %u)\n", xxvpcsrx64b66bdecstartcnt);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_64b66b_start_cnt_set(xxvpcsrx64b66bdecstartcnt);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_64b66b_start_cnt_get( &xxvpcsrx64b66bdecstartcnt);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_64b66b_start_cnt_get( %u)\n", xxvpcsrx64b66bdecstartcnt);
        if(err || xxvpcsrx64b66bdecstartcnt!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t xxvpcsrx64b66bdecerrcnt=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_64b66b_dec_err_cnt_set( %u)\n", xxvpcsrx64b66bdecerrcnt);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_64b66b_dec_err_cnt_set(xxvpcsrx64b66bdecerrcnt);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_64b66b_dec_err_cnt_get( &xxvpcsrx64b66bdecerrcnt);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_64b66b_dec_err_cnt_get( %u)\n", xxvpcsrx64b66bdecerrcnt);
        if(err || xxvpcsrx64b66bdecerrcnt!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t xxvpcsrx64b66bdecstopcnt=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_64b66b_stop_cnt_set( %u)\n", xxvpcsrx64b66bdecstopcnt);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_64b66b_stop_cnt_set(xxvpcsrx64b66bdecstopcnt);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_64b66b_stop_cnt_get( &xxvpcsrx64b66bdecstopcnt);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_64b66b_stop_cnt_get( %u)\n", xxvpcsrx64b66bdecstopcnt);
        if(err || xxvpcsrx64b66bdecstopcnt!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        wan_pcs0_xxv_pcs_rx_ae_pcs_ctl xxv_pcs_rx_ae_pcs_ctl = {.cfgminipg4=gtmv(m, 1), .cfg3badcwdisable=gtmv(m, 1), .cfgdiffdecode=gtmv(m, 1), .cfgrxpcsmode=gtmv(m, 2), .cfgpcsrx64b66bdecbypas=gtmv(m, 1), .cfgpcsrxdscrambypas=gtmv(m, 1), .cfgrs528decodedisable=gtmv(m, 1), .cfgtxrxloopback=gtmv(m, 1), .cfglinebitswap=gtmv(m, 1), .cfgbitswap=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_ae_pcs_ctl_set( %u %u %u %u %u %u %u %u %u %u)\n", xxv_pcs_rx_ae_pcs_ctl.cfgminipg4, xxv_pcs_rx_ae_pcs_ctl.cfg3badcwdisable, xxv_pcs_rx_ae_pcs_ctl.cfgdiffdecode, xxv_pcs_rx_ae_pcs_ctl.cfgrxpcsmode, xxv_pcs_rx_ae_pcs_ctl.cfgpcsrx64b66bdecbypas, xxv_pcs_rx_ae_pcs_ctl.cfgpcsrxdscrambypas, xxv_pcs_rx_ae_pcs_ctl.cfgrs528decodedisable, xxv_pcs_rx_ae_pcs_ctl.cfgtxrxloopback, xxv_pcs_rx_ae_pcs_ctl.cfglinebitswap, xxv_pcs_rx_ae_pcs_ctl.cfgbitswap);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_ae_pcs_ctl_set(&xxv_pcs_rx_ae_pcs_ctl);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_ae_pcs_ctl_get( &xxv_pcs_rx_ae_pcs_ctl);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_ae_pcs_ctl_get( %u %u %u %u %u %u %u %u %u %u)\n", xxv_pcs_rx_ae_pcs_ctl.cfgminipg4, xxv_pcs_rx_ae_pcs_ctl.cfg3badcwdisable, xxv_pcs_rx_ae_pcs_ctl.cfgdiffdecode, xxv_pcs_rx_ae_pcs_ctl.cfgrxpcsmode, xxv_pcs_rx_ae_pcs_ctl.cfgpcsrx64b66bdecbypas, xxv_pcs_rx_ae_pcs_ctl.cfgpcsrxdscrambypas, xxv_pcs_rx_ae_pcs_ctl.cfgrs528decodedisable, xxv_pcs_rx_ae_pcs_ctl.cfgtxrxloopback, xxv_pcs_rx_ae_pcs_ctl.cfglinebitswap, xxv_pcs_rx_ae_pcs_ctl.cfgbitswap);
        if(err || xxv_pcs_rx_ae_pcs_ctl.cfgminipg4!=gtmv(m, 1) || xxv_pcs_rx_ae_pcs_ctl.cfg3badcwdisable!=gtmv(m, 1) || xxv_pcs_rx_ae_pcs_ctl.cfgdiffdecode!=gtmv(m, 1) || xxv_pcs_rx_ae_pcs_ctl.cfgrxpcsmode!=gtmv(m, 2) || xxv_pcs_rx_ae_pcs_ctl.cfgpcsrx64b66bdecbypas!=gtmv(m, 1) || xxv_pcs_rx_ae_pcs_ctl.cfgpcsrxdscrambypas!=gtmv(m, 1) || xxv_pcs_rx_ae_pcs_ctl.cfgrs528decodedisable!=gtmv(m, 1) || xxv_pcs_rx_ae_pcs_ctl.cfgtxrxloopback!=gtmv(m, 1) || xxv_pcs_rx_ae_pcs_ctl.cfglinebitswap!=gtmv(m, 1) || xxv_pcs_rx_ae_pcs_ctl.cfgbitswap!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        wan_pcs0_xxv_pcs_rx_ae_sync_ctl xxv_pcs_rx_ae_sync_ctl = {.cfgsyncoutcnt=gtmv(m, 8), .cfgsyncincnt=gtmv(m, 8), .cfgforcesyncpos=gtmv(m, 9), .cfgfastlock=gtmv(m, 1), .cfgrapidlock=gtmv(m, 1), .cfgforceresync=gtmv(m, 1), .cfgforcesync=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_ae_sync_ctl_set( %u %u %u %u %u %u %u)\n", xxv_pcs_rx_ae_sync_ctl.cfgsyncoutcnt, xxv_pcs_rx_ae_sync_ctl.cfgsyncincnt, xxv_pcs_rx_ae_sync_ctl.cfgforcesyncpos, xxv_pcs_rx_ae_sync_ctl.cfgfastlock, xxv_pcs_rx_ae_sync_ctl.cfgrapidlock, xxv_pcs_rx_ae_sync_ctl.cfgforceresync, xxv_pcs_rx_ae_sync_ctl.cfgforcesync);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_ae_sync_ctl_set(&xxv_pcs_rx_ae_sync_ctl);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_ae_sync_ctl_get( &xxv_pcs_rx_ae_sync_ctl);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_ae_sync_ctl_get( %u %u %u %u %u %u %u)\n", xxv_pcs_rx_ae_sync_ctl.cfgsyncoutcnt, xxv_pcs_rx_ae_sync_ctl.cfgsyncincnt, xxv_pcs_rx_ae_sync_ctl.cfgforcesyncpos, xxv_pcs_rx_ae_sync_ctl.cfgfastlock, xxv_pcs_rx_ae_sync_ctl.cfgrapidlock, xxv_pcs_rx_ae_sync_ctl.cfgforceresync, xxv_pcs_rx_ae_sync_ctl.cfgforcesync);
        if(err || xxv_pcs_rx_ae_sync_ctl.cfgsyncoutcnt!=gtmv(m, 8) || xxv_pcs_rx_ae_sync_ctl.cfgsyncincnt!=gtmv(m, 8) || xxv_pcs_rx_ae_sync_ctl.cfgforcesyncpos!=gtmv(m, 9) || xxv_pcs_rx_ae_sync_ctl.cfgfastlock!=gtmv(m, 1) || xxv_pcs_rx_ae_sync_ctl.cfgrapidlock!=gtmv(m, 1) || xxv_pcs_rx_ae_sync_ctl.cfgforceresync!=gtmv(m, 1) || xxv_pcs_rx_ae_sync_ctl.cfgforcesync!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t frmr66aligment=gtmv(m, 7);
        uint16_t frmrrsaligment=gtmv(m, 9);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_ae_sync_status_get( &frmr66aligment, &frmrrsaligment);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_ae_sync_status_get( %u %u)\n", frmr66aligment, frmrrsaligment);
    }
    {
        bdmf_boolean cfgsermask=gtmv(m, 1);
        uint32_t cfgserthresh=gtmv(m, 18);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_sym_alarm_set( %u %u)\n", cfgsermask, cfgserthresh);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_sym_alarm_set(cfgsermask, cfgserthresh);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_sym_alarm_get( &cfgsermask, &cfgserthresh);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_sym_alarm_get( %u %u)\n", cfgsermask, cfgserthresh);
        if(err || cfgsermask!=gtmv(m, 1) || cfgserthresh!=gtmv(m, 18))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t fec_dec_sym_err_cnt=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_sym_err_set( %u)\n", fec_dec_sym_err_cnt);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_sym_err_set(fec_dec_sym_err_cnt);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_sym_err_get( &fec_dec_sym_err_cnt);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_sym_err_get( %u)\n", fec_dec_sym_err_cnt);
        if(err || fec_dec_sym_err_cnt!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t fec_dec_bit_err_cnt=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_bit_err_set( %u)\n", fec_dec_bit_err_cnt);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_bit_err_set(fec_dec_bit_err_cnt);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_bit_err_get( &fec_dec_bit_err_cnt);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_bit_err_get( %u)\n", fec_dec_bit_err_cnt);
        if(err || fec_dec_bit_err_cnt!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t fec_dec_unc_cw=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_unc_err_set( %u)\n", fec_dec_unc_cw);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_unc_err_set(fec_dec_unc_cw);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_unc_err_get( &fec_dec_unc_cw);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_unc_err_get( %u)\n", fec_dec_unc_cw);
        if(err || fec_dec_unc_cw!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t fec_dec_cor_cw=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_cor_err_set( %u)\n", fec_dec_cor_cw);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_cor_err_set(fec_dec_cor_cw);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_cor_err_get( &fec_dec_cor_cw);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_cor_err_get( %u)\n", fec_dec_cor_cw);
        if(err || fec_dec_cor_cw!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        wan_pcs0_xxv_pcs_rx_ae_decode_chk xxv_pcs_rx_ae_decode_chk = {.cfgpcsrx64b66btdlay=gtmv(m, 2), .cfgpcsrx64b66btmask1=gtmv(m, 8), .cfgpcsrx64b66btmask0=gtmv(m, 8), .cfgpcsrx64b66bsmask1=gtmv(m, 2), .cfgpcsrx64b66bsmask0=gtmv(m, 2)};
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_ae_decode_chk_set( %u %u %u %u %u)\n", xxv_pcs_rx_ae_decode_chk.cfgpcsrx64b66btdlay, xxv_pcs_rx_ae_decode_chk.cfgpcsrx64b66btmask1, xxv_pcs_rx_ae_decode_chk.cfgpcsrx64b66btmask0, xxv_pcs_rx_ae_decode_chk.cfgpcsrx64b66bsmask1, xxv_pcs_rx_ae_decode_chk.cfgpcsrx64b66bsmask0);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_ae_decode_chk_set(&xxv_pcs_rx_ae_decode_chk);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_ae_decode_chk_get( &xxv_pcs_rx_ae_decode_chk);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_ae_decode_chk_get( %u %u %u %u %u)\n", xxv_pcs_rx_ae_decode_chk.cfgpcsrx64b66btdlay, xxv_pcs_rx_ae_decode_chk.cfgpcsrx64b66btmask1, xxv_pcs_rx_ae_decode_chk.cfgpcsrx64b66btmask0, xxv_pcs_rx_ae_decode_chk.cfgpcsrx64b66bsmask1, xxv_pcs_rx_ae_decode_chk.cfgpcsrx64b66bsmask0);
        if(err || xxv_pcs_rx_ae_decode_chk.cfgpcsrx64b66btdlay!=gtmv(m, 2) || xxv_pcs_rx_ae_decode_chk.cfgpcsrx64b66btmask1!=gtmv(m, 8) || xxv_pcs_rx_ae_decode_chk.cfgpcsrx64b66btmask0!=gtmv(m, 8) || xxv_pcs_rx_ae_decode_chk.cfgpcsrx64b66bsmask1!=gtmv(m, 2) || xxv_pcs_rx_ae_decode_chk.cfgpcsrx64b66bsmask0!=gtmv(m, 2))
            return err ? err : BDMF_ERR_IO;
    }
    {
        wan_pcs0_xxv_pcs_rx_ae_interupt xxv_pcs_rx_ae_interupt = {.llssramsecflag=gtmv(m, 1), .llsrxmsgoverflow=gtmv(m, 1), .llsrxmsgnotempty=gtmv(m, 1), .lowber=gtmv(m, 1), .highber=gtmv(m, 1), .intrsoutunderflow=gtmv(m, 1), .intrsoutoverflow=gtmv(m, 1), .intrsfrmrunderflow=gtmv(m, 1), .intrsfrmroverflow=gtmv(m, 1), .xxvpcsrx64b66bdeccwlk=gtmv(m, 1), .xxvpcsrxtwostop=gtmv(m, 1), .xxvpcsrxtwostart=gtmv(m, 1), .xxvpcsrx64b66bipgdet=gtmv(m, 1), .xxvpcsrx64b66bdecerr=gtmv(m, 1), .ecc_err_ram=gtmv(m, 1), .fec_error=gtmv(m, 1), .frmr66unlocked=gtmv(m, 1), .frmr66unlockededge=gtmv(m, 1), .frmr66locked=gtmv(m, 1), .frmr66lockededge=gtmv(m, 1), .frmrrsoutunlock=gtmv(m, 1), .frmrrsoutunlockedge=gtmv(m, 1), .frmrrsoutlock=gtmv(m, 1), .frmrrsoutlockedge=gtmv(m, 1), .frmrrsinunlock=gtmv(m, 1), .frmrrsinunlockedge=gtmv(m, 1), .frmrrsinlock=gtmv(m, 1), .frmrrsinlockedge=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_ae_interupt_set( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", xxv_pcs_rx_ae_interupt.llssramsecflag, xxv_pcs_rx_ae_interupt.llsrxmsgoverflow, xxv_pcs_rx_ae_interupt.llsrxmsgnotempty, xxv_pcs_rx_ae_interupt.lowber, xxv_pcs_rx_ae_interupt.highber, xxv_pcs_rx_ae_interupt.intrsoutunderflow, xxv_pcs_rx_ae_interupt.intrsoutoverflow, xxv_pcs_rx_ae_interupt.intrsfrmrunderflow, xxv_pcs_rx_ae_interupt.intrsfrmroverflow, xxv_pcs_rx_ae_interupt.xxvpcsrx64b66bdeccwlk, xxv_pcs_rx_ae_interupt.xxvpcsrxtwostop, xxv_pcs_rx_ae_interupt.xxvpcsrxtwostart, xxv_pcs_rx_ae_interupt.xxvpcsrx64b66bipgdet, xxv_pcs_rx_ae_interupt.xxvpcsrx64b66bdecerr, xxv_pcs_rx_ae_interupt.ecc_err_ram, xxv_pcs_rx_ae_interupt.fec_error, xxv_pcs_rx_ae_interupt.frmr66unlocked, xxv_pcs_rx_ae_interupt.frmr66unlockededge, xxv_pcs_rx_ae_interupt.frmr66locked, xxv_pcs_rx_ae_interupt.frmr66lockededge, xxv_pcs_rx_ae_interupt.frmrrsoutunlock, xxv_pcs_rx_ae_interupt.frmrrsoutunlockedge, xxv_pcs_rx_ae_interupt.frmrrsoutlock, xxv_pcs_rx_ae_interupt.frmrrsoutlockedge, xxv_pcs_rx_ae_interupt.frmrrsinunlock, xxv_pcs_rx_ae_interupt.frmrrsinunlockedge, xxv_pcs_rx_ae_interupt.frmrrsinlock, xxv_pcs_rx_ae_interupt.frmrrsinlockedge);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_ae_interupt_set(&xxv_pcs_rx_ae_interupt);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_ae_interupt_get( &xxv_pcs_rx_ae_interupt);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_ae_interupt_get( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", xxv_pcs_rx_ae_interupt.llssramsecflag, xxv_pcs_rx_ae_interupt.llsrxmsgoverflow, xxv_pcs_rx_ae_interupt.llsrxmsgnotempty, xxv_pcs_rx_ae_interupt.lowber, xxv_pcs_rx_ae_interupt.highber, xxv_pcs_rx_ae_interupt.intrsoutunderflow, xxv_pcs_rx_ae_interupt.intrsoutoverflow, xxv_pcs_rx_ae_interupt.intrsfrmrunderflow, xxv_pcs_rx_ae_interupt.intrsfrmroverflow, xxv_pcs_rx_ae_interupt.xxvpcsrx64b66bdeccwlk, xxv_pcs_rx_ae_interupt.xxvpcsrxtwostop, xxv_pcs_rx_ae_interupt.xxvpcsrxtwostart, xxv_pcs_rx_ae_interupt.xxvpcsrx64b66bipgdet, xxv_pcs_rx_ae_interupt.xxvpcsrx64b66bdecerr, xxv_pcs_rx_ae_interupt.ecc_err_ram, xxv_pcs_rx_ae_interupt.fec_error, xxv_pcs_rx_ae_interupt.frmr66unlocked, xxv_pcs_rx_ae_interupt.frmr66unlockededge, xxv_pcs_rx_ae_interupt.frmr66locked, xxv_pcs_rx_ae_interupt.frmr66lockededge, xxv_pcs_rx_ae_interupt.frmrrsoutunlock, xxv_pcs_rx_ae_interupt.frmrrsoutunlockedge, xxv_pcs_rx_ae_interupt.frmrrsoutlock, xxv_pcs_rx_ae_interupt.frmrrsoutlockedge, xxv_pcs_rx_ae_interupt.frmrrsinunlock, xxv_pcs_rx_ae_interupt.frmrrsinunlockedge, xxv_pcs_rx_ae_interupt.frmrrsinlock, xxv_pcs_rx_ae_interupt.frmrrsinlockedge);
        if(err || xxv_pcs_rx_ae_interupt.llssramsecflag!=gtmv(m, 1) || xxv_pcs_rx_ae_interupt.llsrxmsgoverflow!=gtmv(m, 1) || xxv_pcs_rx_ae_interupt.llsrxmsgnotempty!=gtmv(m, 1) || xxv_pcs_rx_ae_interupt.lowber!=gtmv(m, 1) || xxv_pcs_rx_ae_interupt.highber!=gtmv(m, 1) || xxv_pcs_rx_ae_interupt.intrsoutunderflow!=gtmv(m, 1) || xxv_pcs_rx_ae_interupt.intrsoutoverflow!=gtmv(m, 1) || xxv_pcs_rx_ae_interupt.intrsfrmrunderflow!=gtmv(m, 1) || xxv_pcs_rx_ae_interupt.intrsfrmroverflow!=gtmv(m, 1) || xxv_pcs_rx_ae_interupt.xxvpcsrx64b66bdeccwlk!=gtmv(m, 1) || xxv_pcs_rx_ae_interupt.xxvpcsrxtwostop!=gtmv(m, 1) || xxv_pcs_rx_ae_interupt.xxvpcsrxtwostart!=gtmv(m, 1) || xxv_pcs_rx_ae_interupt.xxvpcsrx64b66bipgdet!=gtmv(m, 1) || xxv_pcs_rx_ae_interupt.xxvpcsrx64b66bdecerr!=gtmv(m, 1) || xxv_pcs_rx_ae_interupt.ecc_err_ram!=gtmv(m, 1) || xxv_pcs_rx_ae_interupt.fec_error!=gtmv(m, 1) || xxv_pcs_rx_ae_interupt.frmr66unlocked!=gtmv(m, 1) || xxv_pcs_rx_ae_interupt.frmr66unlockededge!=gtmv(m, 1) || xxv_pcs_rx_ae_interupt.frmr66locked!=gtmv(m, 1) || xxv_pcs_rx_ae_interupt.frmr66lockededge!=gtmv(m, 1) || xxv_pcs_rx_ae_interupt.frmrrsoutunlock!=gtmv(m, 1) || xxv_pcs_rx_ae_interupt.frmrrsoutunlockedge!=gtmv(m, 1) || xxv_pcs_rx_ae_interupt.frmrrsoutlock!=gtmv(m, 1) || xxv_pcs_rx_ae_interupt.frmrrsoutlockedge!=gtmv(m, 1) || xxv_pcs_rx_ae_interupt.frmrrsinunlock!=gtmv(m, 1) || xxv_pcs_rx_ae_interupt.frmrrsinunlockedge!=gtmv(m, 1) || xxv_pcs_rx_ae_interupt.frmrrsinlock!=gtmv(m, 1) || xxv_pcs_rx_ae_interupt.frmrrsinlockedge!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        wan_pcs0_xxv_pcs_rx_ae_int_mask xxv_pcs_rx_ae_int_mask = {.llssramsecflagmask=gtmv(m, 1), .llsrxmsgoverflowmask=gtmv(m, 1), .llsrxmsgnotemptymask=gtmv(m, 1), .lowbermask=gtmv(m, 1), .highbermask=gtmv(m, 1), .intrsoutunderflowmask=gtmv(m, 1), .intrsoutoverflowmask=gtmv(m, 1), .intrsfrmrunderflowmask=gtmv(m, 1), .intrsfrmroverflowmask=gtmv(m, 1), .xxvpcsrx64b66bdeccwlkmask=gtmv(m, 1), .xxvpcsrxtwostopmask=gtmv(m, 1), .xxvpcsrxtwostartmask=gtmv(m, 1), .xxvpcsrx64b66bipgdetmask=gtmv(m, 1), .xxvpcsrx64b66bdecerrmask=gtmv(m, 1), .ecc_err_rammask=gtmv(m, 1), .fec_errormask=gtmv(m, 1), .frmr66unlockedmask=gtmv(m, 1), .frmr66unlockededgemask=gtmv(m, 1), .frmr66lockedmask=gtmv(m, 1), .frmr66lockededgemask=gtmv(m, 1), .frmrrsoutunlockmask=gtmv(m, 1), .frmrrsoutunlockedgemask=gtmv(m, 1), .frmrrsoutlockmask=gtmv(m, 1), .frmrrsoutlockedgemask=gtmv(m, 1), .frmrrsinunlockmask=gtmv(m, 1), .frmrrsinunlockedgemask=gtmv(m, 1), .frmrrsinlockmask=gtmv(m, 1), .frmrrsinlockedgemask=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_ae_int_mask_set( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", xxv_pcs_rx_ae_int_mask.llssramsecflagmask, xxv_pcs_rx_ae_int_mask.llsrxmsgoverflowmask, xxv_pcs_rx_ae_int_mask.llsrxmsgnotemptymask, xxv_pcs_rx_ae_int_mask.lowbermask, xxv_pcs_rx_ae_int_mask.highbermask, xxv_pcs_rx_ae_int_mask.intrsoutunderflowmask, xxv_pcs_rx_ae_int_mask.intrsoutoverflowmask, xxv_pcs_rx_ae_int_mask.intrsfrmrunderflowmask, xxv_pcs_rx_ae_int_mask.intrsfrmroverflowmask, xxv_pcs_rx_ae_int_mask.xxvpcsrx64b66bdeccwlkmask, xxv_pcs_rx_ae_int_mask.xxvpcsrxtwostopmask, xxv_pcs_rx_ae_int_mask.xxvpcsrxtwostartmask, xxv_pcs_rx_ae_int_mask.xxvpcsrx64b66bipgdetmask, xxv_pcs_rx_ae_int_mask.xxvpcsrx64b66bdecerrmask, xxv_pcs_rx_ae_int_mask.ecc_err_rammask, xxv_pcs_rx_ae_int_mask.fec_errormask, xxv_pcs_rx_ae_int_mask.frmr66unlockedmask, xxv_pcs_rx_ae_int_mask.frmr66unlockededgemask, xxv_pcs_rx_ae_int_mask.frmr66lockedmask, xxv_pcs_rx_ae_int_mask.frmr66lockededgemask, xxv_pcs_rx_ae_int_mask.frmrrsoutunlockmask, xxv_pcs_rx_ae_int_mask.frmrrsoutunlockedgemask, xxv_pcs_rx_ae_int_mask.frmrrsoutlockmask, xxv_pcs_rx_ae_int_mask.frmrrsoutlockedgemask, xxv_pcs_rx_ae_int_mask.frmrrsinunlockmask, xxv_pcs_rx_ae_int_mask.frmrrsinunlockedgemask, xxv_pcs_rx_ae_int_mask.frmrrsinlockmask, xxv_pcs_rx_ae_int_mask.frmrrsinlockedgemask);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_ae_int_mask_set(&xxv_pcs_rx_ae_int_mask);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_ae_int_mask_get( &xxv_pcs_rx_ae_int_mask);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_ae_int_mask_get( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", xxv_pcs_rx_ae_int_mask.llssramsecflagmask, xxv_pcs_rx_ae_int_mask.llsrxmsgoverflowmask, xxv_pcs_rx_ae_int_mask.llsrxmsgnotemptymask, xxv_pcs_rx_ae_int_mask.lowbermask, xxv_pcs_rx_ae_int_mask.highbermask, xxv_pcs_rx_ae_int_mask.intrsoutunderflowmask, xxv_pcs_rx_ae_int_mask.intrsoutoverflowmask, xxv_pcs_rx_ae_int_mask.intrsfrmrunderflowmask, xxv_pcs_rx_ae_int_mask.intrsfrmroverflowmask, xxv_pcs_rx_ae_int_mask.xxvpcsrx64b66bdeccwlkmask, xxv_pcs_rx_ae_int_mask.xxvpcsrxtwostopmask, xxv_pcs_rx_ae_int_mask.xxvpcsrxtwostartmask, xxv_pcs_rx_ae_int_mask.xxvpcsrx64b66bipgdetmask, xxv_pcs_rx_ae_int_mask.xxvpcsrx64b66bdecerrmask, xxv_pcs_rx_ae_int_mask.ecc_err_rammask, xxv_pcs_rx_ae_int_mask.fec_errormask, xxv_pcs_rx_ae_int_mask.frmr66unlockedmask, xxv_pcs_rx_ae_int_mask.frmr66unlockededgemask, xxv_pcs_rx_ae_int_mask.frmr66lockedmask, xxv_pcs_rx_ae_int_mask.frmr66lockededgemask, xxv_pcs_rx_ae_int_mask.frmrrsoutunlockmask, xxv_pcs_rx_ae_int_mask.frmrrsoutunlockedgemask, xxv_pcs_rx_ae_int_mask.frmrrsoutlockmask, xxv_pcs_rx_ae_int_mask.frmrrsoutlockedgemask, xxv_pcs_rx_ae_int_mask.frmrrsinunlockmask, xxv_pcs_rx_ae_int_mask.frmrrsinunlockedgemask, xxv_pcs_rx_ae_int_mask.frmrrsinlockmask, xxv_pcs_rx_ae_int_mask.frmrrsinlockedgemask);
        if(err || xxv_pcs_rx_ae_int_mask.llssramsecflagmask!=gtmv(m, 1) || xxv_pcs_rx_ae_int_mask.llsrxmsgoverflowmask!=gtmv(m, 1) || xxv_pcs_rx_ae_int_mask.llsrxmsgnotemptymask!=gtmv(m, 1) || xxv_pcs_rx_ae_int_mask.lowbermask!=gtmv(m, 1) || xxv_pcs_rx_ae_int_mask.highbermask!=gtmv(m, 1) || xxv_pcs_rx_ae_int_mask.intrsoutunderflowmask!=gtmv(m, 1) || xxv_pcs_rx_ae_int_mask.intrsoutoverflowmask!=gtmv(m, 1) || xxv_pcs_rx_ae_int_mask.intrsfrmrunderflowmask!=gtmv(m, 1) || xxv_pcs_rx_ae_int_mask.intrsfrmroverflowmask!=gtmv(m, 1) || xxv_pcs_rx_ae_int_mask.xxvpcsrx64b66bdeccwlkmask!=gtmv(m, 1) || xxv_pcs_rx_ae_int_mask.xxvpcsrxtwostopmask!=gtmv(m, 1) || xxv_pcs_rx_ae_int_mask.xxvpcsrxtwostartmask!=gtmv(m, 1) || xxv_pcs_rx_ae_int_mask.xxvpcsrx64b66bipgdetmask!=gtmv(m, 1) || xxv_pcs_rx_ae_int_mask.xxvpcsrx64b66bdecerrmask!=gtmv(m, 1) || xxv_pcs_rx_ae_int_mask.ecc_err_rammask!=gtmv(m, 1) || xxv_pcs_rx_ae_int_mask.fec_errormask!=gtmv(m, 1) || xxv_pcs_rx_ae_int_mask.frmr66unlockedmask!=gtmv(m, 1) || xxv_pcs_rx_ae_int_mask.frmr66unlockededgemask!=gtmv(m, 1) || xxv_pcs_rx_ae_int_mask.frmr66lockedmask!=gtmv(m, 1) || xxv_pcs_rx_ae_int_mask.frmr66lockededgemask!=gtmv(m, 1) || xxv_pcs_rx_ae_int_mask.frmrrsoutunlockmask!=gtmv(m, 1) || xxv_pcs_rx_ae_int_mask.frmrrsoutunlockedgemask!=gtmv(m, 1) || xxv_pcs_rx_ae_int_mask.frmrrsoutlockmask!=gtmv(m, 1) || xxv_pcs_rx_ae_int_mask.frmrrsoutlockedgemask!=gtmv(m, 1) || xxv_pcs_rx_ae_int_mask.frmrrsinunlockmask!=gtmv(m, 1) || xxv_pcs_rx_ae_int_mask.frmrrsinunlockedgemask!=gtmv(m, 1) || xxv_pcs_rx_ae_int_mask.frmrrsinlockmask!=gtmv(m, 1) || xxv_pcs_rx_ae_int_mask.frmrrsinlockedgemask!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        wan_pcs0_xxv_pcs_tx_interupt xxv_pcs_tx_interupt = {.int_ldpc_encoder=gtmv(m, 1), .intparitymissalign=gtmv(m, 1), .intdapagbunderflow=gtmv(m, 1), .intdapagboverflow=gtmv(m, 1), .intfecgbunderflow=gtmv(m, 1), .intfecgboverflow=gtmv(m, 1), .intoutlbgbunderflow=gtmv(m, 1), .intoutlbgboverflow=gtmv(m, 1), .intoutgbunderflow=gtmv(m, 1), .intoutgboverflow=gtmv(m, 1), .link_fault=gtmv(m, 1), .int_xcode_4x66_1x257_invld_sh=gtmv(m, 1), .laseroutdis=gtmv(m, 1), .laseroutdisedge=gtmv(m, 1), .laserouten=gtmv(m, 1), .laseroutenedge=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_interupt_set( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", xxv_pcs_tx_interupt.int_ldpc_encoder, xxv_pcs_tx_interupt.intparitymissalign, xxv_pcs_tx_interupt.intdapagbunderflow, xxv_pcs_tx_interupt.intdapagboverflow, xxv_pcs_tx_interupt.intfecgbunderflow, xxv_pcs_tx_interupt.intfecgboverflow, xxv_pcs_tx_interupt.intoutlbgbunderflow, xxv_pcs_tx_interupt.intoutlbgboverflow, xxv_pcs_tx_interupt.intoutgbunderflow, xxv_pcs_tx_interupt.intoutgboverflow, xxv_pcs_tx_interupt.link_fault, xxv_pcs_tx_interupt.int_xcode_4x66_1x257_invld_sh, xxv_pcs_tx_interupt.laseroutdis, xxv_pcs_tx_interupt.laseroutdisedge, xxv_pcs_tx_interupt.laserouten, xxv_pcs_tx_interupt.laseroutenedge);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_interupt_set(&xxv_pcs_tx_interupt);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_interupt_get( &xxv_pcs_tx_interupt);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_interupt_get( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", xxv_pcs_tx_interupt.int_ldpc_encoder, xxv_pcs_tx_interupt.intparitymissalign, xxv_pcs_tx_interupt.intdapagbunderflow, xxv_pcs_tx_interupt.intdapagboverflow, xxv_pcs_tx_interupt.intfecgbunderflow, xxv_pcs_tx_interupt.intfecgboverflow, xxv_pcs_tx_interupt.intoutlbgbunderflow, xxv_pcs_tx_interupt.intoutlbgboverflow, xxv_pcs_tx_interupt.intoutgbunderflow, xxv_pcs_tx_interupt.intoutgboverflow, xxv_pcs_tx_interupt.link_fault, xxv_pcs_tx_interupt.int_xcode_4x66_1x257_invld_sh, xxv_pcs_tx_interupt.laseroutdis, xxv_pcs_tx_interupt.laseroutdisedge, xxv_pcs_tx_interupt.laserouten, xxv_pcs_tx_interupt.laseroutenedge);
        if(err || xxv_pcs_tx_interupt.int_ldpc_encoder!=gtmv(m, 1) || xxv_pcs_tx_interupt.intparitymissalign!=gtmv(m, 1) || xxv_pcs_tx_interupt.intdapagbunderflow!=gtmv(m, 1) || xxv_pcs_tx_interupt.intdapagboverflow!=gtmv(m, 1) || xxv_pcs_tx_interupt.intfecgbunderflow!=gtmv(m, 1) || xxv_pcs_tx_interupt.intfecgboverflow!=gtmv(m, 1) || xxv_pcs_tx_interupt.intoutlbgbunderflow!=gtmv(m, 1) || xxv_pcs_tx_interupt.intoutlbgboverflow!=gtmv(m, 1) || xxv_pcs_tx_interupt.intoutgbunderflow!=gtmv(m, 1) || xxv_pcs_tx_interupt.intoutgboverflow!=gtmv(m, 1) || xxv_pcs_tx_interupt.link_fault!=gtmv(m, 1) || xxv_pcs_tx_interupt.int_xcode_4x66_1x257_invld_sh!=gtmv(m, 1) || xxv_pcs_tx_interupt.laseroutdis!=gtmv(m, 1) || xxv_pcs_tx_interupt.laseroutdisedge!=gtmv(m, 1) || xxv_pcs_tx_interupt.laserouten!=gtmv(m, 1) || xxv_pcs_tx_interupt.laseroutenedge!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        wan_pcs0_xxv_pcs_tx_int_mask xxv_pcs_tx_int_mask = {.int_ldpc_encoder_mask=gtmv(m, 1), .intparitymissalignmask=gtmv(m, 1), .intdapagbunderflowmask=gtmv(m, 1), .intdapagboverflowmask=gtmv(m, 1), .intfecgbunderflowmask=gtmv(m, 1), .intfecgboverflowmask=gtmv(m, 1), .intoutlbgbunderflowmask=gtmv(m, 1), .intoutlbgboverflowmask=gtmv(m, 1), .intoutgbunderflowmask=gtmv(m, 1), .intoutgboverflowmask=gtmv(m, 1), .link_faultmask=gtmv(m, 1), .int_xcode_4x66_1x257_invld_shmask=gtmv(m, 1), .laseroutdismask=gtmv(m, 1), .laseroutdisedgemask=gtmv(m, 1), .laseroutenmask=gtmv(m, 1), .laseroutenedgemask=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_int_mask_set( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", xxv_pcs_tx_int_mask.int_ldpc_encoder_mask, xxv_pcs_tx_int_mask.intparitymissalignmask, xxv_pcs_tx_int_mask.intdapagbunderflowmask, xxv_pcs_tx_int_mask.intdapagboverflowmask, xxv_pcs_tx_int_mask.intfecgbunderflowmask, xxv_pcs_tx_int_mask.intfecgboverflowmask, xxv_pcs_tx_int_mask.intoutlbgbunderflowmask, xxv_pcs_tx_int_mask.intoutlbgboverflowmask, xxv_pcs_tx_int_mask.intoutgbunderflowmask, xxv_pcs_tx_int_mask.intoutgboverflowmask, xxv_pcs_tx_int_mask.link_faultmask, xxv_pcs_tx_int_mask.int_xcode_4x66_1x257_invld_shmask, xxv_pcs_tx_int_mask.laseroutdismask, xxv_pcs_tx_int_mask.laseroutdisedgemask, xxv_pcs_tx_int_mask.laseroutenmask, xxv_pcs_tx_int_mask.laseroutenedgemask);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_int_mask_set(&xxv_pcs_tx_int_mask);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_int_mask_get( &xxv_pcs_tx_int_mask);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_int_mask_get( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", xxv_pcs_tx_int_mask.int_ldpc_encoder_mask, xxv_pcs_tx_int_mask.intparitymissalignmask, xxv_pcs_tx_int_mask.intdapagbunderflowmask, xxv_pcs_tx_int_mask.intdapagboverflowmask, xxv_pcs_tx_int_mask.intfecgbunderflowmask, xxv_pcs_tx_int_mask.intfecgboverflowmask, xxv_pcs_tx_int_mask.intoutlbgbunderflowmask, xxv_pcs_tx_int_mask.intoutlbgboverflowmask, xxv_pcs_tx_int_mask.intoutgbunderflowmask, xxv_pcs_tx_int_mask.intoutgboverflowmask, xxv_pcs_tx_int_mask.link_faultmask, xxv_pcs_tx_int_mask.int_xcode_4x66_1x257_invld_shmask, xxv_pcs_tx_int_mask.laseroutdismask, xxv_pcs_tx_int_mask.laseroutdisedgemask, xxv_pcs_tx_int_mask.laseroutenmask, xxv_pcs_tx_int_mask.laseroutenedgemask);
        if(err || xxv_pcs_tx_int_mask.int_ldpc_encoder_mask!=gtmv(m, 1) || xxv_pcs_tx_int_mask.intparitymissalignmask!=gtmv(m, 1) || xxv_pcs_tx_int_mask.intdapagbunderflowmask!=gtmv(m, 1) || xxv_pcs_tx_int_mask.intdapagboverflowmask!=gtmv(m, 1) || xxv_pcs_tx_int_mask.intfecgbunderflowmask!=gtmv(m, 1) || xxv_pcs_tx_int_mask.intfecgboverflowmask!=gtmv(m, 1) || xxv_pcs_tx_int_mask.intoutlbgbunderflowmask!=gtmv(m, 1) || xxv_pcs_tx_int_mask.intoutlbgboverflowmask!=gtmv(m, 1) || xxv_pcs_tx_int_mask.intoutgbunderflowmask!=gtmv(m, 1) || xxv_pcs_tx_int_mask.intoutgboverflowmask!=gtmv(m, 1) || xxv_pcs_tx_int_mask.link_faultmask!=gtmv(m, 1) || xxv_pcs_tx_int_mask.int_xcode_4x66_1x257_invld_shmask!=gtmv(m, 1) || xxv_pcs_tx_int_mask.laseroutdismask!=gtmv(m, 1) || xxv_pcs_tx_int_mask.laseroutdisedgemask!=gtmv(m, 1) || xxv_pcs_tx_int_mask.laseroutenmask!=gtmv(m, 1) || xxv_pcs_tx_int_mask.laseroutenedgemask!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        wan_pcs0_xxv_pcs_tx_ctl xxv_pcs_tx_ctl = {.cfgbitalignout=gtmv(m, 8), .cfgcl49orderdis=gtmv(m, 1), .cfgldpcoutendianflip=gtmv(m, 1), .cfgldpcinendianflip=gtmv(m, 1), .cfgdiffencode=gtmv(m, 1), .pcssm=gtmv(m, 5), .cfgfullldpccw=gtmv(m, 1), .cfgshortlaseron=gtmv(m, 1), .cfgtxpcsmode=gtmv(m, 2), .cfgenrmtfaultdet=gtmv(m, 1), .cfglaseroff=gtmv(m, 1), .cfglaseron=gtmv(m, 1), .cfgrxtx64bloopback=gtmv(m, 1), .cfgscrdisable=gtmv(m, 1), .cfg10gup=gtmv(m, 1), .cfgolt=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ctl_set( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", xxv_pcs_tx_ctl.cfgbitalignout, xxv_pcs_tx_ctl.cfgcl49orderdis, xxv_pcs_tx_ctl.cfgldpcoutendianflip, xxv_pcs_tx_ctl.cfgldpcinendianflip, xxv_pcs_tx_ctl.cfgdiffencode, xxv_pcs_tx_ctl.pcssm, xxv_pcs_tx_ctl.cfgfullldpccw, xxv_pcs_tx_ctl.cfgshortlaseron, xxv_pcs_tx_ctl.cfgtxpcsmode, xxv_pcs_tx_ctl.cfgenrmtfaultdet, xxv_pcs_tx_ctl.cfglaseroff, xxv_pcs_tx_ctl.cfglaseron, xxv_pcs_tx_ctl.cfgrxtx64bloopback, xxv_pcs_tx_ctl.cfgscrdisable, xxv_pcs_tx_ctl.cfg10gup, xxv_pcs_tx_ctl.cfgolt);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ctl_set(&xxv_pcs_tx_ctl);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ctl_get( &xxv_pcs_tx_ctl);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ctl_get( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", xxv_pcs_tx_ctl.cfgbitalignout, xxv_pcs_tx_ctl.cfgcl49orderdis, xxv_pcs_tx_ctl.cfgldpcoutendianflip, xxv_pcs_tx_ctl.cfgldpcinendianflip, xxv_pcs_tx_ctl.cfgdiffencode, xxv_pcs_tx_ctl.pcssm, xxv_pcs_tx_ctl.cfgfullldpccw, xxv_pcs_tx_ctl.cfgshortlaseron, xxv_pcs_tx_ctl.cfgtxpcsmode, xxv_pcs_tx_ctl.cfgenrmtfaultdet, xxv_pcs_tx_ctl.cfglaseroff, xxv_pcs_tx_ctl.cfglaseron, xxv_pcs_tx_ctl.cfgrxtx64bloopback, xxv_pcs_tx_ctl.cfgscrdisable, xxv_pcs_tx_ctl.cfg10gup, xxv_pcs_tx_ctl.cfgolt);
        if(err || xxv_pcs_tx_ctl.cfgbitalignout!=gtmv(m, 8) || xxv_pcs_tx_ctl.cfgcl49orderdis!=gtmv(m, 1) || xxv_pcs_tx_ctl.cfgldpcoutendianflip!=gtmv(m, 1) || xxv_pcs_tx_ctl.cfgldpcinendianflip!=gtmv(m, 1) || xxv_pcs_tx_ctl.cfgdiffencode!=gtmv(m, 1) || xxv_pcs_tx_ctl.pcssm!=gtmv(m, 5) || xxv_pcs_tx_ctl.cfgfullldpccw!=gtmv(m, 1) || xxv_pcs_tx_ctl.cfgshortlaseron!=gtmv(m, 1) || xxv_pcs_tx_ctl.cfgtxpcsmode!=gtmv(m, 2) || xxv_pcs_tx_ctl.cfgenrmtfaultdet!=gtmv(m, 1) || xxv_pcs_tx_ctl.cfglaseroff!=gtmv(m, 1) || xxv_pcs_tx_ctl.cfglaseron!=gtmv(m, 1) || xxv_pcs_tx_ctl.cfgrxtx64bloopback!=gtmv(m, 1) || xxv_pcs_tx_ctl.cfgscrdisable!=gtmv(m, 1) || xxv_pcs_tx_ctl.cfg10gup!=gtmv(m, 1) || xxv_pcs_tx_ctl.cfgolt!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfglegacysob=gtmv(m, 1);
        uint16_t cfgoutlatency=gtmv(m, 10);
        uint16_t cfginlatency=gtmv(m, 10);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ctl_2_set( %u %u %u)\n", cfglegacysob, cfgoutlatency, cfginlatency);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ctl_2_set(cfglegacysob, cfgoutlatency, cfginlatency);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ctl_2_get( &cfglegacysob, &cfgoutlatency, &cfginlatency);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ctl_2_get( %u %u %u)\n", cfglegacysob, cfgoutlatency, cfginlatency);
        if(err || cfglegacysob!=gtmv(m, 1) || cfgoutlatency!=gtmv(m, 10) || cfginlatency!=gtmv(m, 10))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfgldpcfrmhdrinv=gtmv(m, 1);
        uint16_t cfgldpcfrmhdr=gtmv(m, 10);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_frame_set( %u %u)\n", cfgldpcfrmhdrinv, cfgldpcfrmhdr);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_frame_set(cfgldpcfrmhdrinv, cfgldpcfrmhdr);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_frame_get( &cfgldpcfrmhdrinv, &cfgldpcfrmhdr);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_frame_get( %u %u)\n", cfgldpcfrmhdrinv, cfgldpcfrmhdr);
        if(err || cfgldpcfrmhdrinv!=gtmv(m, 1) || cfgldpcfrmhdr!=gtmv(m, 10))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfglaseroffdly=gtmv(m, 11);
        uint16_t cfglaserondly=gtmv(m, 11);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_laser_delay_set( %u %u)\n", cfglaseroffdly, cfglaserondly);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_laser_delay_set(cfglaseroffdly, cfglaserondly);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_laser_delay_get( &cfglaseroffdly, &cfglaserondly);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_laser_delay_get( %u %u)\n", cfglaseroffdly, cfglaserondly);
        if(err || cfglaseroffdly!=gtmv(m, 11) || cfglaserondly!=gtmv(m, 11))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgtxbiterrormask_1=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_1_set( %u)\n", cfgtxbiterrormask_1);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_1_set(cfgtxbiterrormask_1);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_1_get( &cfgtxbiterrormask_1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_1_get( %u)\n", cfgtxbiterrormask_1);
        if(err || cfgtxbiterrormask_1!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgtxbiterrormask_2=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_2_set( %u)\n", cfgtxbiterrormask_2);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_2_set(cfgtxbiterrormask_2);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_2_get( &cfgtxbiterrormask_2);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_2_get( %u)\n", cfgtxbiterrormask_2);
        if(err || cfgtxbiterrormask_2!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfgtxbiterroroffset=gtmv(m, 12);
        uint8_t cfgtxbiterrormask_3=gtmv(m, 2);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_3_set( %u %u)\n", cfgtxbiterroroffset, cfgtxbiterrormask_3);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_3_set(cfgtxbiterroroffset, cfgtxbiterrormask_3);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_3_get( &cfgtxbiterroroffset, &cfgtxbiterrormask_3);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_3_get( %u %u)\n", cfgtxbiterroroffset, cfgtxbiterrormask_3);
        if(err || cfgtxbiterroroffset!=gtmv(m, 12) || cfgtxbiterrormask_3!=gtmv(m, 2))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgtxbiterrorrate=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_4_set( %u)\n", cfgtxbiterrorrate);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_4_set(cfgtxbiterrorrate);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_4_get( &cfgtxbiterrorrate);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_4_get( %u)\n", cfgtxbiterrorrate);
        if(err || cfgtxbiterrorrate!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfgsp2cnt=gtmv(m, 14);
        uint16_t cfgsp1cnt=gtmv(m, 14);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sync_cnt_set( %u %u)\n", cfgsp2cnt, cfgsp1cnt);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sync_cnt_set(cfgsp2cnt, cfgsp1cnt);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sync_cnt_get( &cfgsp2cnt, &cfgsp1cnt);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sync_cnt_get( %u %u)\n", cfgsp2cnt, cfgsp1cnt);
        if(err || cfgsp2cnt!=gtmv(m, 14) || cfgsp1cnt!=gtmv(m, 14))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfgebdcnt=gtmv(m, 14);
        uint16_t cfgsp3cnt=gtmv(m, 14);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_bd_cnt_set( %u %u)\n", cfgebdcnt, cfgsp3cnt);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_bd_cnt_set(cfgebdcnt, cfgsp3cnt);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_bd_cnt_get( &cfgebdcnt, &cfgsp3cnt);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_bd_cnt_get( %u %u)\n", cfgebdcnt, cfgsp3cnt);
        if(err || cfgebdcnt!=gtmv(m, 14) || cfgsp3cnt!=gtmv(m, 14))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgsp1_1=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp1_1_set( %u)\n", cfgsp1_1);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp1_1_set(cfgsp1_1);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp1_1_get( &cfgsp1_1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp1_1_get( %u)\n", cfgsp1_1);
        if(err || cfgsp1_1!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgsp1_2=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp1_2_set( %u)\n", cfgsp1_2);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp1_2_set(cfgsp1_2);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp1_2_get( &cfgsp1_2);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp1_2_get( %u)\n", cfgsp1_2);
        if(err || cfgsp1_2!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgsp1_3=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp1_3_set( %u)\n", cfgsp1_3);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp1_3_set(cfgsp1_3);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp1_3_get( &cfgsp1_3);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp1_3_get( %u)\n", cfgsp1_3);
        if(err || cfgsp1_3!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgsp1_4=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp1_4_set( %u)\n", cfgsp1_4);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp1_4_set(cfgsp1_4);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp1_4_get( &cfgsp1_4);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp1_4_get( %u)\n", cfgsp1_4);
        if(err || cfgsp1_4!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgsp1_5=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp1_5_set( %u)\n", cfgsp1_5);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp1_5_set(cfgsp1_5);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp1_5_get( &cfgsp1_5);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp1_5_get( %u)\n", cfgsp1_5);
        if(err || cfgsp1_5!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgsp1_6=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp1_6_set( %u)\n", cfgsp1_6);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp1_6_set(cfgsp1_6);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp1_6_get( &cfgsp1_6);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp1_6_get( %u)\n", cfgsp1_6);
        if(err || cfgsp1_6!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgsp1_7=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp1_7_set( %u)\n", cfgsp1_7);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp1_7_set(cfgsp1_7);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp1_7_get( &cfgsp1_7);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp1_7_get( %u)\n", cfgsp1_7);
        if(err || cfgsp1_7!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgsp1_8=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp1_8_set( %u)\n", cfgsp1_8);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp1_8_set(cfgsp1_8);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp1_8_get( &cfgsp1_8);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp1_8_get( %u)\n", cfgsp1_8);
        if(err || cfgsp1_8!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfgsp1_inv=gtmv(m, 1);
        bdmf_boolean cfgsp1_9=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp1_9_set( %u %u)\n", cfgsp1_inv, cfgsp1_9);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp1_9_set(cfgsp1_inv, cfgsp1_9);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp1_9_get( &cfgsp1_inv, &cfgsp1_9);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp1_9_get( %u %u)\n", cfgsp1_inv, cfgsp1_9);
        if(err || cfgsp1_inv!=gtmv(m, 1) || cfgsp1_9!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgsp2_1=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp2_1_set( %u)\n", cfgsp2_1);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp2_1_set(cfgsp2_1);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp2_1_get( &cfgsp2_1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp2_1_get( %u)\n", cfgsp2_1);
        if(err || cfgsp2_1!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgsp2_2=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp2_2_set( %u)\n", cfgsp2_2);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp2_2_set(cfgsp2_2);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp2_2_get( &cfgsp2_2);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp2_2_get( %u)\n", cfgsp2_2);
        if(err || cfgsp2_2!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgsp2_3=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp2_3_set( %u)\n", cfgsp2_3);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp2_3_set(cfgsp2_3);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp2_3_get( &cfgsp2_3);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp2_3_get( %u)\n", cfgsp2_3);
        if(err || cfgsp2_3!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgsp2_4=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp2_4_set( %u)\n", cfgsp2_4);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp2_4_set(cfgsp2_4);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp2_4_get( &cfgsp2_4);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp2_4_get( %u)\n", cfgsp2_4);
        if(err || cfgsp2_4!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgsp2_5=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp2_5_set( %u)\n", cfgsp2_5);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp2_5_set(cfgsp2_5);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp2_5_get( &cfgsp2_5);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp2_5_get( %u)\n", cfgsp2_5);
        if(err || cfgsp2_5!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgsp2_6=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp2_6_set( %u)\n", cfgsp2_6);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp2_6_set(cfgsp2_6);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp2_6_get( &cfgsp2_6);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp2_6_get( %u)\n", cfgsp2_6);
        if(err || cfgsp2_6!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgsp2_7=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp2_7_set( %u)\n", cfgsp2_7);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp2_7_set(cfgsp2_7);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp2_7_get( &cfgsp2_7);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp2_7_get( %u)\n", cfgsp2_7);
        if(err || cfgsp2_7!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgsp2_8=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp2_8_set( %u)\n", cfgsp2_8);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp2_8_set(cfgsp2_8);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp2_8_get( &cfgsp2_8);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp2_8_get( %u)\n", cfgsp2_8);
        if(err || cfgsp2_8!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfgsp2_inv=gtmv(m, 1);
        bdmf_boolean cfgsp2_9=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp2_9_set( %u %u)\n", cfgsp2_inv, cfgsp2_9);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp2_9_set(cfgsp2_inv, cfgsp2_9);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_sp2_9_get( &cfgsp2_inv, &cfgsp2_9);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_sp2_9_get( %u %u)\n", cfgsp2_inv, cfgsp2_9);
        if(err || cfgsp2_inv!=gtmv(m, 1) || cfgsp2_9!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgbd_1=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_bd_1_set( %u)\n", cfgbd_1);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_bd_1_set(cfgbd_1);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_bd_1_get( &cfgbd_1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_bd_1_get( %u)\n", cfgbd_1);
        if(err || cfgbd_1!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgbd_2=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_bd_2_set( %u)\n", cfgbd_2);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_bd_2_set(cfgbd_2);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_bd_2_get( &cfgbd_2);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_bd_2_get( %u)\n", cfgbd_2);
        if(err || cfgbd_2!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgbd_3=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_bd_3_set( %u)\n", cfgbd_3);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_bd_3_set(cfgbd_3);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_bd_3_get( &cfgbd_3);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_bd_3_get( %u)\n", cfgbd_3);
        if(err || cfgbd_3!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgbd_4=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_bd_4_set( %u)\n", cfgbd_4);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_bd_4_set(cfgbd_4);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_bd_4_get( &cfgbd_4);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_bd_4_get( %u)\n", cfgbd_4);
        if(err || cfgbd_4!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgbd_5=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_bd_5_set( %u)\n", cfgbd_5);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_bd_5_set(cfgbd_5);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_bd_5_get( &cfgbd_5);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_bd_5_get( %u)\n", cfgbd_5);
        if(err || cfgbd_5!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgbd_6=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_bd_6_set( %u)\n", cfgbd_6);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_bd_6_set(cfgbd_6);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_bd_6_get( &cfgbd_6);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_bd_6_get( %u)\n", cfgbd_6);
        if(err || cfgbd_6!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgbd_7=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_bd_7_set( %u)\n", cfgbd_7);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_bd_7_set(cfgbd_7);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_bd_7_get( &cfgbd_7);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_bd_7_get( %u)\n", cfgbd_7);
        if(err || cfgbd_7!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgbd_8=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_bd_8_set( %u)\n", cfgbd_8);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_bd_8_set(cfgbd_8);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_bd_8_get( &cfgbd_8);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_bd_8_get( %u)\n", cfgbd_8);
        if(err || cfgbd_8!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfgbd_inv=gtmv(m, 1);
        bdmf_boolean cfgbd_9=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_bd_9_set( %u %u)\n", cfgbd_inv, cfgbd_9);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_bd_9_set(cfgbd_inv, cfgbd_9);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_bd_9_get( &cfgbd_inv, &cfgbd_9);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_bd_9_get( %u %u)\n", cfgbd_inv, cfgbd_9);
        if(err || cfgbd_inv!=gtmv(m, 1) || cfgbd_9!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgebd_1=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ebd_1_set( %u)\n", cfgebd_1);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ebd_1_set(cfgebd_1);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ebd_1_get( &cfgebd_1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ebd_1_get( %u)\n", cfgebd_1);
        if(err || cfgebd_1!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgebd_2=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ebd_2_set( %u)\n", cfgebd_2);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ebd_2_set(cfgebd_2);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ebd_2_get( &cfgebd_2);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ebd_2_get( %u)\n", cfgebd_2);
        if(err || cfgebd_2!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgebd_3=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ebd_3_set( %u)\n", cfgebd_3);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ebd_3_set(cfgebd_3);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ebd_3_get( &cfgebd_3);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ebd_3_get( %u)\n", cfgebd_3);
        if(err || cfgebd_3!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgebd_4=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ebd_4_set( %u)\n", cfgebd_4);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ebd_4_set(cfgebd_4);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ebd_4_get( &cfgebd_4);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ebd_4_get( %u)\n", cfgebd_4);
        if(err || cfgebd_4!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgebd_5=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ebd_5_set( %u)\n", cfgebd_5);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ebd_5_set(cfgebd_5);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ebd_5_get( &cfgebd_5);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ebd_5_get( %u)\n", cfgebd_5);
        if(err || cfgebd_5!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgebd_6=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ebd_6_set( %u)\n", cfgebd_6);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ebd_6_set(cfgebd_6);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ebd_6_get( &cfgebd_6);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ebd_6_get( %u)\n", cfgebd_6);
        if(err || cfgebd_6!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgebd_7=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ebd_7_set( %u)\n", cfgebd_7);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ebd_7_set(cfgebd_7);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ebd_7_get( &cfgebd_7);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ebd_7_get( %u)\n", cfgebd_7);
        if(err || cfgebd_7!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgebd_8=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ebd_8_set( %u)\n", cfgebd_8);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ebd_8_set(cfgebd_8);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ebd_8_get( &cfgebd_8);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ebd_8_get( %u)\n", cfgebd_8);
        if(err || cfgebd_8!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfgebd_inv=gtmv(m, 1);
        bdmf_boolean cfgebd_9=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ebd_9_set( %u %u)\n", cfgebd_inv, cfgebd_9);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ebd_9_set(cfgebd_inv, cfgebd_9);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ebd_9_get( &cfgebd_inv, &cfgebd_9);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ebd_9_get( %u %u)\n", cfgebd_inv, cfgebd_9);
        if(err || cfgebd_inv!=gtmv(m, 1) || cfgebd_9!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgibi_1=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ibi_1_set( %u)\n", cfgibi_1);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ibi_1_set(cfgibi_1);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ibi_1_get( &cfgibi_1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ibi_1_get( %u)\n", cfgibi_1);
        if(err || cfgibi_1!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgibi_2=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ibi_2_set( %u)\n", cfgibi_2);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ibi_2_set(cfgibi_2);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ibi_2_get( &cfgibi_2);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ibi_2_get( %u)\n", cfgibi_2);
        if(err || cfgibi_2!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgibi_3=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ibi_3_set( %u)\n", cfgibi_3);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ibi_3_set(cfgibi_3);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ibi_3_get( &cfgibi_3);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ibi_3_get( %u)\n", cfgibi_3);
        if(err || cfgibi_3!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgibi_4=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ibi_4_set( %u)\n", cfgibi_4);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ibi_4_set(cfgibi_4);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ibi_4_get( &cfgibi_4);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ibi_4_get( %u)\n", cfgibi_4);
        if(err || cfgibi_4!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgibi_5=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ibi_5_set( %u)\n", cfgibi_5);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ibi_5_set(cfgibi_5);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ibi_5_get( &cfgibi_5);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ibi_5_get( %u)\n", cfgibi_5);
        if(err || cfgibi_5!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgibi_6=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ibi_6_set( %u)\n", cfgibi_6);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ibi_6_set(cfgibi_6);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ibi_6_get( &cfgibi_6);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ibi_6_get( %u)\n", cfgibi_6);
        if(err || cfgibi_6!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgibi_7=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ibi_7_set( %u)\n", cfgibi_7);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ibi_7_set(cfgibi_7);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ibi_7_get( &cfgibi_7);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ibi_7_get( %u)\n", cfgibi_7);
        if(err || cfgibi_7!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgibi_8=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ibi_8_set( %u)\n", cfgibi_8);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ibi_8_set(cfgibi_8);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ibi_8_get( &cfgibi_8);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ibi_8_get( %u)\n", cfgibi_8);
        if(err || cfgibi_8!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfgibi_inv=gtmv(m, 1);
        bdmf_boolean cfgibi_9=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ibi_9_set( %u %u)\n", cfgibi_inv, cfgibi_9);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ibi_9_set(cfgibi_inv, cfgibi_9);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_ibi_9_get( &cfgibi_inv, &cfgibi_9);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_ibi_9_get( %u %u)\n", cfgibi_inv, cfgibi_9);
        if(err || cfgibi_inv!=gtmv(m, 1) || cfgibi_9!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgmarker_1=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_marker_1_set( %u)\n", cfgmarker_1);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_marker_1_set(cfgmarker_1);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_marker_1_get( &cfgmarker_1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_marker_1_get( %u)\n", cfgmarker_1);
        if(err || cfgmarker_1!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgmarker_2=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_marker_2_set( %u)\n", cfgmarker_2);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_marker_2_set(cfgmarker_2);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_marker_2_get( &cfgmarker_2);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_marker_2_get( %u)\n", cfgmarker_2);
        if(err || cfgmarker_2!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgmarker_3=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_marker_3_set( %u)\n", cfgmarker_3);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_marker_3_set(cfgmarker_3);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_marker_3_get( &cfgmarker_3);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_marker_3_get( %u)\n", cfgmarker_3);
        if(err || cfgmarker_3!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgmarker_4=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_marker_4_set( %u)\n", cfgmarker_4);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_marker_4_set(cfgmarker_4);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_marker_4_get( &cfgmarker_4);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_marker_4_get( %u)\n", cfgmarker_4);
        if(err || cfgmarker_4!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgmarker_5=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_marker_5_set( %u)\n", cfgmarker_5);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_marker_5_set(cfgmarker_5);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_marker_5_get( &cfgmarker_5);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_marker_5_get( %u)\n", cfgmarker_5);
        if(err || cfgmarker_5!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgmarker_6=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_marker_6_set( %u)\n", cfgmarker_6);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_marker_6_set(cfgmarker_6);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_marker_6_get( &cfgmarker_6);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_marker_6_get( %u)\n", cfgmarker_6);
        if(err || cfgmarker_6!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgmarker_7=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_marker_7_set( %u)\n", cfgmarker_7);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_marker_7_set(cfgmarker_7);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_marker_7_get( &cfgmarker_7);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_marker_7_get( %u)\n", cfgmarker_7);
        if(err || cfgmarker_7!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgmarker_8=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_marker_8_set( %u)\n", cfgmarker_8);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_marker_8_set(cfgmarker_8);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_marker_8_get( &cfgmarker_8);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_marker_8_get( %u)\n", cfgmarker_8);
        if(err || cfgmarker_8!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfgmarker_9=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_marker_9_set( %u)\n", cfgmarker_9);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_marker_9_set(cfgmarker_9);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_marker_9_get( &cfgmarker_9);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_marker_9_get( %u)\n", cfgmarker_9);
        if(err || cfgmarker_9!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_xxv_ldpc_enc_bypass_full_itlvr=gtmv(m, 1);
        bdmf_boolean cfg_xxv_ldpc_enc_bypass_user_ditlvr=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_ldpc_ctl_set( %u %u)\n", cfg_xxv_ldpc_enc_bypass_full_itlvr, cfg_xxv_ldpc_enc_bypass_user_ditlvr);
        if(!err) ag_drv_wan_pcs0_xxv_ldpc_ctl_set(cfg_xxv_ldpc_enc_bypass_full_itlvr, cfg_xxv_ldpc_enc_bypass_user_ditlvr);
        if(!err) ag_drv_wan_pcs0_xxv_ldpc_ctl_get( &cfg_xxv_ldpc_enc_bypass_full_itlvr, &cfg_xxv_ldpc_enc_bypass_user_ditlvr);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_ldpc_ctl_get( %u %u)\n", cfg_xxv_ldpc_enc_bypass_full_itlvr, cfg_xxv_ldpc_enc_bypass_user_ditlvr);
        if(err || cfg_xxv_ldpc_enc_bypass_full_itlvr!=gtmv(m, 1) || cfg_xxv_ldpc_enc_bypass_user_ditlvr!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_xxv_pcs_spare_regs_0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_spare_0_set( %u)\n", cfg_xxv_pcs_spare_regs_0);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_spare_0_set(cfg_xxv_pcs_spare_regs_0);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_spare_0_get( &cfg_xxv_pcs_spare_regs_0);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_spare_0_get( %u)\n", cfg_xxv_pcs_spare_regs_0);
        if(err || cfg_xxv_pcs_spare_regs_0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_xxv_pcs_spare_regs_1=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_spare_1_set( %u)\n", cfg_xxv_pcs_spare_regs_1);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_spare_1_set(cfg_xxv_pcs_spare_regs_1);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_spare_1_get( &cfg_xxv_pcs_spare_regs_1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_spare_1_get( %u)\n", cfg_xxv_pcs_spare_regs_1);
        if(err || cfg_xxv_pcs_spare_regs_1!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t rx_frmr_alignment=gtmv(m, 7);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_frmr_status_get( &rx_frmr_alignment);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_frmr_status_get( %u)\n", rx_frmr_alignment);
    }
    {
        uint32_t sbd_found_cnt=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_sdb_cnt_set( %u)\n", sbd_found_cnt);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_sdb_cnt_set(sbd_found_cnt);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_sdb_cnt_get( &sbd_found_cnt);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_sdb_cnt_get( %u)\n", sbd_found_cnt);
        if(err || sbd_found_cnt!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t ebd_found_cnt=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_edb_cnt_set( %u)\n", ebd_found_cnt);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_edb_cnt_set(ebd_found_cnt);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_edb_cnt_get( &ebd_found_cnt);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_edb_cnt_get( %u)\n", ebd_found_cnt);
        if(err || ebd_found_cnt!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t ldpc_persist_decode_fail_cnt=gtmv(m, 16);
        uint16_t be_term_cnt=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_frmr_cnt_set( %u %u)\n", ldpc_persist_decode_fail_cnt, be_term_cnt);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_frmr_cnt_set(ldpc_persist_decode_fail_cnt, be_term_cnt);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_frmr_cnt_get( &ldpc_persist_decode_fail_cnt, &be_term_cnt);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_frmr_cnt_get( %u %u)\n", ldpc_persist_decode_fail_cnt, be_term_cnt);
        if(err || ldpc_persist_decode_fail_cnt!=gtmv(m, 16) || be_term_cnt!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t ldpc_fail_cnt=gtmv(m, 16);
        uint16_t ldpc_pass_cnt=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_fec_cnt_set( %u %u)\n", ldpc_fail_cnt, ldpc_pass_cnt);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_fec_cnt_set(ldpc_fail_cnt, ldpc_pass_cnt);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_fec_cnt_get( &ldpc_fail_cnt, &ldpc_pass_cnt);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_fec_cnt_get( %u %u)\n", ldpc_fail_cnt, ldpc_pass_cnt);
        if(err || ldpc_fail_cnt!=gtmv(m, 16) || ldpc_pass_cnt!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        wan_pcs0_xxv_pcs_tx_lls_ctrl xxv_pcs_tx_lls_ctrl = {.llstxdone=gtmv(m, 1), .cfgllstxrpt=gtmv(m, 1), .cfgllssubtractoffset=gtmv(m, 1), .cfgllsusets64=gtmv(m, 1), .cfgllsusets48=gtmv(m, 1), .cfgllsppsen=gtmv(m, 1), .cfgllstsupdate=gtmv(m, 1), .cfgllsctcidlehdr=gtmv(m, 3), .cfgllsctcidletshdr=gtmv(m, 3), .cfgllsctcprehdr=gtmv(m, 3), .cfgllsctcpretshdr=gtmv(m, 3), .cfgllsorderedsettx=gtmv(m, 2), .cfgllsamcctx=gtmv(m, 1), .cfgllstimestamptx=gtmv(m, 1), .cfgllstxpre=gtmv(m, 1), .cfgllstxpreodd=gtmv(m, 1), .cfgllstxidle=gtmv(m, 1), .cfgllstxalways=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_lls_ctrl_set( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", xxv_pcs_tx_lls_ctrl.llstxdone, xxv_pcs_tx_lls_ctrl.cfgllstxrpt, xxv_pcs_tx_lls_ctrl.cfgllssubtractoffset, xxv_pcs_tx_lls_ctrl.cfgllsusets64, xxv_pcs_tx_lls_ctrl.cfgllsusets48, xxv_pcs_tx_lls_ctrl.cfgllsppsen, xxv_pcs_tx_lls_ctrl.cfgllstsupdate, xxv_pcs_tx_lls_ctrl.cfgllsctcidlehdr, xxv_pcs_tx_lls_ctrl.cfgllsctcidletshdr, xxv_pcs_tx_lls_ctrl.cfgllsctcprehdr, xxv_pcs_tx_lls_ctrl.cfgllsctcpretshdr, xxv_pcs_tx_lls_ctrl.cfgllsorderedsettx, xxv_pcs_tx_lls_ctrl.cfgllsamcctx, xxv_pcs_tx_lls_ctrl.cfgllstimestamptx, xxv_pcs_tx_lls_ctrl.cfgllstxpre, xxv_pcs_tx_lls_ctrl.cfgllstxpreodd, xxv_pcs_tx_lls_ctrl.cfgllstxidle, xxv_pcs_tx_lls_ctrl.cfgllstxalways);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_lls_ctrl_set(&xxv_pcs_tx_lls_ctrl);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_lls_ctrl_get( &xxv_pcs_tx_lls_ctrl);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_lls_ctrl_get( %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u)\n", xxv_pcs_tx_lls_ctrl.llstxdone, xxv_pcs_tx_lls_ctrl.cfgllstxrpt, xxv_pcs_tx_lls_ctrl.cfgllssubtractoffset, xxv_pcs_tx_lls_ctrl.cfgllsusets64, xxv_pcs_tx_lls_ctrl.cfgllsusets48, xxv_pcs_tx_lls_ctrl.cfgllsppsen, xxv_pcs_tx_lls_ctrl.cfgllstsupdate, xxv_pcs_tx_lls_ctrl.cfgllsctcidlehdr, xxv_pcs_tx_lls_ctrl.cfgllsctcidletshdr, xxv_pcs_tx_lls_ctrl.cfgllsctcprehdr, xxv_pcs_tx_lls_ctrl.cfgllsctcpretshdr, xxv_pcs_tx_lls_ctrl.cfgllsorderedsettx, xxv_pcs_tx_lls_ctrl.cfgllsamcctx, xxv_pcs_tx_lls_ctrl.cfgllstimestamptx, xxv_pcs_tx_lls_ctrl.cfgllstxpre, xxv_pcs_tx_lls_ctrl.cfgllstxpreodd, xxv_pcs_tx_lls_ctrl.cfgllstxidle, xxv_pcs_tx_lls_ctrl.cfgllstxalways);
        if(err || xxv_pcs_tx_lls_ctrl.llstxdone!=gtmv(m, 1) || xxv_pcs_tx_lls_ctrl.cfgllstxrpt!=gtmv(m, 1) || xxv_pcs_tx_lls_ctrl.cfgllssubtractoffset!=gtmv(m, 1) || xxv_pcs_tx_lls_ctrl.cfgllsusets64!=gtmv(m, 1) || xxv_pcs_tx_lls_ctrl.cfgllsusets48!=gtmv(m, 1) || xxv_pcs_tx_lls_ctrl.cfgllsppsen!=gtmv(m, 1) || xxv_pcs_tx_lls_ctrl.cfgllstsupdate!=gtmv(m, 1) || xxv_pcs_tx_lls_ctrl.cfgllsctcidlehdr!=gtmv(m, 3) || xxv_pcs_tx_lls_ctrl.cfgllsctcidletshdr!=gtmv(m, 3) || xxv_pcs_tx_lls_ctrl.cfgllsctcprehdr!=gtmv(m, 3) || xxv_pcs_tx_lls_ctrl.cfgllsctcpretshdr!=gtmv(m, 3) || xxv_pcs_tx_lls_ctrl.cfgllsorderedsettx!=gtmv(m, 2) || xxv_pcs_tx_lls_ctrl.cfgllsamcctx!=gtmv(m, 1) || xxv_pcs_tx_lls_ctrl.cfgllstimestamptx!=gtmv(m, 1) || xxv_pcs_tx_lls_ctrl.cfgllstxpre!=gtmv(m, 1) || xxv_pcs_tx_lls_ctrl.cfgllstxpreodd!=gtmv(m, 1) || xxv_pcs_tx_lls_ctrl.cfgllstxidle!=gtmv(m, 1) || xxv_pcs_tx_lls_ctrl.cfgllstxalways!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgllsmsgdata0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_lls_data0_set( %u)\n", cfgllsmsgdata0);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_lls_data0_set(cfgllsmsgdata0);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_lls_data0_get( &cfgllsmsgdata0);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_lls_data0_get( %u)\n", cfgllsmsgdata0);
        if(err || cfgllsmsgdata0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgllsmsgdata1=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_lls_data1_set( %u)\n", cfgllsmsgdata1);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_lls_data1_set(cfgllsmsgdata1);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_lls_data1_get( &cfgllsmsgdata1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_lls_data1_get( %u)\n", cfgllsmsgdata1);
        if(err || cfgllsmsgdata1!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfgllsmsgrate=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_lls_rate_set( %u)\n", cfgllsmsgrate);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_lls_rate_set(cfgllsmsgrate);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_lls_rate_get( &cfgllsmsgrate);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_lls_rate_get( %u)\n", cfgllsmsgrate);
        if(err || cfgllsmsgrate!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgllsoffset_low=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_lls_offset_low_set( %u)\n", cfgllsoffset_low);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_lls_offset_low_set(cfgllsoffset_low);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_lls_offset_low_get( &cfgllsoffset_low);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_lls_offset_low_get( %u)\n", cfgllsoffset_low);
        if(err || cfgllsoffset_low!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgllsoffset_high=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_lls_offset_high_set( %u)\n", cfgllsoffset_high);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_lls_offset_high_set(cfgllsoffset_high);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_lls_offset_high_get( &cfgllsoffset_high);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_lls_offset_high_get( %u)\n", cfgllsoffset_high);
        if(err || cfgllsoffset_high!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t timestamptx=gtmv(m, 16);
        uint16_t timestamprx=gtmv(m, 16);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_lls_timestamp_get( &timestamptx, &timestamprx);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_lls_timestamp_get( %u %u)\n", timestamptx, timestamprx);
    }
    {
        uint32_t timestamptxts_l=gtmv(m, 32);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_lls_tx_ts64_low_get( &timestamptxts_l);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_lls_tx_ts64_low_get( %u)\n", timestamptxts_l);
    }
    {
        uint32_t timestamptxts_h=gtmv(m, 32);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_lls_tx_ts64_high_get( &timestamptxts_h);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_lls_tx_ts64_high_get( %u)\n", timestamptxts_h);
    }
    {
        uint32_t timestamprxts_l=gtmv(m, 32);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_lls_rx_ts64_low_get( &timestamprxts_l);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_lls_rx_ts64_low_get( %u)\n", timestamprxts_l);
    }
    {
        uint32_t timestamprxts_h=gtmv(m, 32);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_lls_rx_ts64_high_get( &timestamprxts_h);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_lls_rx_ts64_high_get( %u)\n", timestamprxts_h);
    }
    {
        wan_pcs0_xxv_pcs_rx_lls_ctrl xxv_pcs_rx_lls_ctrl = {.llsmsgrxdatavld=gtmv(m, 1), .llsmsgrxtsvld=gtmv(m, 1), .llsrxmsgempty=gtmv(m, 1), .llsrxmsgfull=gtmv(m, 1), .cfgllsorderedsetrx=gtmv(m, 1), .cfgllsamccrx=gtmv(m, 1), .cfgllstimestampenrx=gtmv(m, 1), .cfgllsmsgack=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_lls_ctrl_set( %u %u %u %u %u %u %u %u)\n", xxv_pcs_rx_lls_ctrl.llsmsgrxdatavld, xxv_pcs_rx_lls_ctrl.llsmsgrxtsvld, xxv_pcs_rx_lls_ctrl.llsrxmsgempty, xxv_pcs_rx_lls_ctrl.llsrxmsgfull, xxv_pcs_rx_lls_ctrl.cfgllsorderedsetrx, xxv_pcs_rx_lls_ctrl.cfgllsamccrx, xxv_pcs_rx_lls_ctrl.cfgllstimestampenrx, xxv_pcs_rx_lls_ctrl.cfgllsmsgack);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_lls_ctrl_set(&xxv_pcs_rx_lls_ctrl);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_lls_ctrl_get( &xxv_pcs_rx_lls_ctrl);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_lls_ctrl_get( %u %u %u %u %u %u %u %u)\n", xxv_pcs_rx_lls_ctrl.llsmsgrxdatavld, xxv_pcs_rx_lls_ctrl.llsmsgrxtsvld, xxv_pcs_rx_lls_ctrl.llsrxmsgempty, xxv_pcs_rx_lls_ctrl.llsrxmsgfull, xxv_pcs_rx_lls_ctrl.cfgllsorderedsetrx, xxv_pcs_rx_lls_ctrl.cfgllsamccrx, xxv_pcs_rx_lls_ctrl.cfgllstimestampenrx, xxv_pcs_rx_lls_ctrl.cfgllsmsgack);
        if(err || xxv_pcs_rx_lls_ctrl.llsmsgrxdatavld!=gtmv(m, 1) || xxv_pcs_rx_lls_ctrl.llsmsgrxtsvld!=gtmv(m, 1) || xxv_pcs_rx_lls_ctrl.llsrxmsgempty!=gtmv(m, 1) || xxv_pcs_rx_lls_ctrl.llsrxmsgfull!=gtmv(m, 1) || xxv_pcs_rx_lls_ctrl.cfgllsorderedsetrx!=gtmv(m, 1) || xxv_pcs_rx_lls_ctrl.cfgllsamccrx!=gtmv(m, 1) || xxv_pcs_rx_lls_ctrl.cfgllstimestampenrx!=gtmv(m, 1) || xxv_pcs_rx_lls_ctrl.cfgllsmsgack!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t llsmsgrxdata0=gtmv(m, 32);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_lls_data0_get( &llsmsgrxdata0);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_lls_data0_get( %u)\n", llsmsgrxdata0);
    }
    {
        uint32_t llsmsgrxdata1=gtmv(m, 32);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_lls_data1_get( &llsmsgrxdata1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_lls_data1_get( %u)\n", llsmsgrxdata1);
    }
    {
        bdmf_boolean cfgxxvpcstxtestgenvlddis=gtmv(m, 1);
        bdmf_boolean cfgxxvpcstxtestgenen=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_ctl_set( %u %u)\n", cfgxxvpcstxtestgenvlddis, cfgxxvpcstxtestgenen);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_ctl_set(cfgxxvpcstxtestgenvlddis, cfgxxvpcstxtestgenen);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_ctl_get( &cfgxxvpcstxtestgenvlddis, &cfgxxvpcstxtestgenen);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_ctl_get( %u %u)\n", cfgxxvpcstxtestgenvlddis, cfgxxvpcstxtestgenen);
        if(err || cfgxxvpcstxtestgenvlddis!=gtmv(m, 1) || cfgxxvpcstxtestgenen!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cfgxxvpcstxtestgensh=gtmv(m, 2);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_sh_set( %u)\n", cfgxxvpcstxtestgensh);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_sh_set(cfgxxvpcstxtestgensh);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_sh_get( &cfgxxvpcstxtestgensh);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_sh_get( %u)\n", cfgxxvpcstxtestgensh);
        if(err || cfgxxvpcstxtestgensh!=gtmv(m, 2))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgxxvpcstxtestgenseedlow=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_seed_low_set( %u)\n", cfgxxvpcstxtestgenseedlow);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_seed_low_set(cfgxxvpcstxtestgenseedlow);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_seed_low_get( &cfgxxvpcstxtestgenseedlow);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_seed_low_get( %u)\n", cfgxxvpcstxtestgenseedlow);
        if(err || cfgxxvpcstxtestgenseedlow!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgxxvpcstxtestgenseedhigh=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_seed_high_set( %u)\n", cfgxxvpcstxtestgenseedhigh);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_seed_high_set(cfgxxvpcstxtestgenseedhigh);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_seed_high_get( &cfgxxvpcstxtestgenseedhigh);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_seed_high_get( %u)\n", cfgxxvpcstxtestgenseedhigh);
        if(err || cfgxxvpcstxtestgenseedhigh!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgxxvpcstxtestgendatalow=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_data_low_set( %u)\n", cfgxxvpcstxtestgendatalow);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_data_low_set(cfgxxvpcstxtestgendatalow);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_data_low_get( &cfgxxvpcstxtestgendatalow);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_data_low_get( %u)\n", cfgxxvpcstxtestgendatalow);
        if(err || cfgxxvpcstxtestgendatalow!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgxxvpcstxtestgendatahigh=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_data_high_set( %u)\n", cfgxxvpcstxtestgendatahigh);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_data_high_set(cfgxxvpcstxtestgendatahigh);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_data_high_get( &cfgxxvpcstxtestgendatahigh);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_data_high_get( %u)\n", cfgxxvpcstxtestgendatahigh);
        if(err || cfgxxvpcstxtestgendatahigh!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfgxxvpcsrxtestpsudodeten=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_test_ctl_set( %u)\n", cfgxxvpcsrxtestpsudodeten);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_test_ctl_set(cfgxxvpcsrxtestpsudodeten);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_test_ctl_get( &cfgxxvpcsrxtestpsudodeten);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_test_ctl_get( %u)\n", cfgxxvpcsrxtestpsudodeten);
        if(err || cfgxxvpcsrxtestpsudodeten!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean xxvrxxtestpsudotype=gtmv(m, 1);
        bdmf_boolean xxvrxxtestpsudolock=gtmv(m, 1);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_psudo_stat_get( &xxvrxxtestpsudotype, &xxvrxxtestpsudolock);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_psudo_stat_get( %u %u)\n", xxvrxxtestpsudotype, xxvrxxtestpsudolock);
    }
    {
        uint32_t xxvrxxtestpsudoerrcnt=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_psudo_err_cnt_set( %u)\n", xxvrxxtestpsudoerrcnt);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_psudo_err_cnt_set(xxvrxxtestpsudoerrcnt);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_psudo_err_cnt_get( &xxvrxxtestpsudoerrcnt);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_psudo_err_cnt_get( %u)\n", xxvrxxtestpsudoerrcnt);
        if(err || xxvrxxtestpsudoerrcnt!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cfgxxvpcsrxtestpsudodetpatsh=gtmv(m, 2);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat_sh_set( %u)\n", cfgxxvpcsrxtestpsudodetpatsh);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat_sh_set(cfgxxvpcsrxtestpsudodetpatsh);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat_sh_get( &cfgxxvpcsrxtestpsudodetpatsh);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat_sh_get( %u)\n", cfgxxvpcsrxtestpsudodetpatsh);
        if(err || cfgxxvpcsrxtestpsudodetpatsh!=gtmv(m, 2))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgxxvpcsrxtestpsudodetpat1low=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat1_low_set( %u)\n", cfgxxvpcsrxtestpsudodetpat1low);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat1_low_set(cfgxxvpcsrxtestpsudodetpat1low);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat1_low_get( &cfgxxvpcsrxtestpsudodetpat1low);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat1_low_get( %u)\n", cfgxxvpcsrxtestpsudodetpat1low);
        if(err || cfgxxvpcsrxtestpsudodetpat1low!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgxxvpcsrxtestpsudodetpat1high=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat1_high_set( %u)\n", cfgxxvpcsrxtestpsudodetpat1high);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat1_high_set(cfgxxvpcsrxtestpsudodetpat1high);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat1_high_get( &cfgxxvpcsrxtestpsudodetpat1high);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat1_high_get( %u)\n", cfgxxvpcsrxtestpsudodetpat1high);
        if(err || cfgxxvpcsrxtestpsudodetpat1high!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgxxvpcsrxtestpsudodetpat2low=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat2_low_set( %u)\n", cfgxxvpcsrxtestpsudodetpat2low);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat2_low_set(cfgxxvpcsrxtestpsudodetpat2low);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat2_low_get( &cfgxxvpcsrxtestpsudodetpat2low);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat2_low_get( %u)\n", cfgxxvpcsrxtestpsudodetpat2low);
        if(err || cfgxxvpcsrxtestpsudodetpat2low!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfgxxvpcsrxtestpsudodetpat2high=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat2_high_set( %u)\n", cfgxxvpcsrxtestpsudodetpat2high);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat2_high_set(cfgxxvpcsrxtestpsudodetpat2high);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat2_high_get( &cfgxxvpcsrxtestpsudodetpat2high);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat2_high_get( %u)\n", cfgxxvpcsrxtestpsudodetpat2high);
        if(err || cfgxxvpcsrxtestpsudodetpat2high!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t xxvpcserr0injectcnt=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_err0_inject_cnt_set( %u)\n", xxvpcserr0injectcnt);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_err0_inject_cnt_set(xxvpcserr0injectcnt);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_err0_inject_cnt_get( &xxvpcserr0injectcnt);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_err0_inject_cnt_get( %u)\n", xxvpcserr0injectcnt);
        if(err || xxvpcserr0injectcnt!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t xxvpcserr1injectcnt=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_err1_inject_cnt_set( %u)\n", xxvpcserr1injectcnt);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_err1_inject_cnt_set(xxvpcserr1injectcnt);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_err1_inject_cnt_get( &xxvpcserr1injectcnt);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_err1_inject_cnt_get( %u)\n", xxvpcserr1injectcnt);
        if(err || xxvpcserr1injectcnt!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        wan_pcs0_xxv_pcs_rx_bm_frmr_rogue_onu_detect xxv_pcs_rx_bm_frmr_rogue_onu_detect = {.cfg_rogue_onu_index=gtmv(m, 8), .cfg_rogue_onu_hamming=gtmv(m, 7), .cfg_rogue_onu_pattern=gtmv(m, 2), .cfg_rogue_onu_index_slot_en=gtmv(m, 1), .cfg_rogue_onu_unassigned_en=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_bm_frmr_rogue_onu_detect_set( %u %u %u %u %u)\n", xxv_pcs_rx_bm_frmr_rogue_onu_detect.cfg_rogue_onu_index, xxv_pcs_rx_bm_frmr_rogue_onu_detect.cfg_rogue_onu_hamming, xxv_pcs_rx_bm_frmr_rogue_onu_detect.cfg_rogue_onu_pattern, xxv_pcs_rx_bm_frmr_rogue_onu_detect.cfg_rogue_onu_index_slot_en, xxv_pcs_rx_bm_frmr_rogue_onu_detect.cfg_rogue_onu_unassigned_en);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_bm_frmr_rogue_onu_detect_set(&xxv_pcs_rx_bm_frmr_rogue_onu_detect);
        if(!err) ag_drv_wan_pcs0_xxv_pcs_rx_bm_frmr_rogue_onu_detect_get( &xxv_pcs_rx_bm_frmr_rogue_onu_detect);
        if(!err) bdmf_session_print(session, "ag_drv_wan_pcs0_xxv_pcs_rx_bm_frmr_rogue_onu_detect_get( %u %u %u %u %u)\n", xxv_pcs_rx_bm_frmr_rogue_onu_detect.cfg_rogue_onu_index, xxv_pcs_rx_bm_frmr_rogue_onu_detect.cfg_rogue_onu_hamming, xxv_pcs_rx_bm_frmr_rogue_onu_detect.cfg_rogue_onu_pattern, xxv_pcs_rx_bm_frmr_rogue_onu_detect.cfg_rogue_onu_index_slot_en, xxv_pcs_rx_bm_frmr_rogue_onu_detect.cfg_rogue_onu_unassigned_en);
        if(err || xxv_pcs_rx_bm_frmr_rogue_onu_detect.cfg_rogue_onu_index!=gtmv(m, 8) || xxv_pcs_rx_bm_frmr_rogue_onu_detect.cfg_rogue_onu_hamming!=gtmv(m, 7) || xxv_pcs_rx_bm_frmr_rogue_onu_detect.cfg_rogue_onu_pattern!=gtmv(m, 2) || xxv_pcs_rx_bm_frmr_rogue_onu_detect.cfg_rogue_onu_index_slot_en!=gtmv(m, 1) || xxv_pcs_rx_bm_frmr_rogue_onu_detect.cfg_rogue_onu_unassigned_en!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    return err;
}

static int bcm_wan_pcs0_cli_address(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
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
    case bdmf_address_xxv_pcs_soft_reset : reg = &RU_REG(WAN_PCS0, XXV_PCS_SOFT_RESET); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_int : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_INT); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_int_mask : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_INT_MASK); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_common_frmr_ctrl : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_COMMON_FRMR_CTRL); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_bm_frmr_ctrl : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_BM_FRMR_CTRL); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_bm_frmr_burst_timers : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_BM_FRMR_BURST_TIMERS); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_cm_frmr_ctrl : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_CM_FRMR_CTRL); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_cwb_ctrl : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_CWB_CTRL); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_dscram_ctl : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_DSCRAM_CTL); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_dscram_seed_0 : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_DSCRAM_SEED_0); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_dscram_seed_1 : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_DSCRAM_SEED_1); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_xcode_ctrl : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_XCODE_CTRL); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_64b66b_start_cnt : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_64B66B_START_CNT); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_64b66b_dec_err_cnt : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_64B66B_DEC_ERR_CNT); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_64b66b_stop_cnt : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_64B66B_STOP_CNT); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_ae_pcs_ctl : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_AE_PCS_CTL); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_ae_sync_ctl : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_AE_SYNC_CTL); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_ae_sync_status : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_AE_SYNC_STATUS); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_ae_fec_sym_alarm : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_AE_FEC_SYM_ALARM); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_ae_fec_sym_err : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_AE_FEC_SYM_ERR); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_ae_fec_bit_err : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_AE_FEC_BIT_ERR); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_ae_fec_unc_err : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_AE_FEC_UNC_ERR); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_ae_fec_cor_err : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_AE_FEC_COR_ERR); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_ae_decode_chk : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_AE_DECODE_CHK); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_ae_interupt : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_AE_INTERUPT); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_ae_int_mask : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_AE_INT_MASK); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_interupt : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_INTERUPT); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_int_mask : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_INT_MASK); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_ctl : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_CTL); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_ctl_2 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_CTL_2); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_frame : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_FRAME); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_laser_delay : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_LASER_DELAY); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_ber_inject_1 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_BER_INJECT_1); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_ber_inject_2 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_BER_INJECT_2); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_ber_inject_3 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_BER_INJECT_3); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_ber_inject_4 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_BER_INJECT_4); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_sync_cnt : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_SYNC_CNT); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_bd_cnt : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_BD_CNT); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_sp1_1 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_SP1_1); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_sp1_2 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_SP1_2); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_sp1_3 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_SP1_3); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_sp1_4 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_SP1_4); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_sp1_5 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_SP1_5); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_sp1_6 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_SP1_6); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_sp1_7 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_SP1_7); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_sp1_8 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_SP1_8); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_sp1_9 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_SP1_9); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_sp2_1 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_SP2_1); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_sp2_2 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_SP2_2); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_sp2_3 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_SP2_3); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_sp2_4 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_SP2_4); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_sp2_5 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_SP2_5); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_sp2_6 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_SP2_6); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_sp2_7 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_SP2_7); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_sp2_8 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_SP2_8); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_sp2_9 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_SP2_9); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_bd_1 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_BD_1); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_bd_2 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_BD_2); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_bd_3 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_BD_3); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_bd_4 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_BD_4); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_bd_5 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_BD_5); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_bd_6 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_BD_6); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_bd_7 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_BD_7); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_bd_8 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_BD_8); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_bd_9 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_BD_9); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_ebd_1 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_EBD_1); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_ebd_2 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_EBD_2); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_ebd_3 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_EBD_3); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_ebd_4 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_EBD_4); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_ebd_5 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_EBD_5); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_ebd_6 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_EBD_6); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_ebd_7 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_EBD_7); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_ebd_8 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_EBD_8); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_ebd_9 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_EBD_9); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_ibi_1 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_IBI_1); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_ibi_2 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_IBI_2); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_ibi_3 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_IBI_3); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_ibi_4 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_IBI_4); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_ibi_5 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_IBI_5); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_ibi_6 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_IBI_6); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_ibi_7 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_IBI_7); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_ibi_8 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_IBI_8); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_ibi_9 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_IBI_9); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_marker_1 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_MARKER_1); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_marker_2 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_MARKER_2); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_marker_3 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_MARKER_3); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_marker_4 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_MARKER_4); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_marker_5 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_MARKER_5); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_marker_6 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_MARKER_6); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_marker_7 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_MARKER_7); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_marker_8 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_MARKER_8); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_marker_9 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_MARKER_9); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_ldpc_ctl : reg = &RU_REG(WAN_PCS0, XXV_LDPC_CTL); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_spare_0 : reg = &RU_REG(WAN_PCS0, XXV_PCS_SPARE_0); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_spare_1 : reg = &RU_REG(WAN_PCS0, XXV_PCS_SPARE_1); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_frmr_status : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_FRMR_STATUS); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_sdb_cnt : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_SDB_CNT); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_edb_cnt : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_EDB_CNT); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_frmr_cnt : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_FRMR_CNT); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_fec_cnt : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_FEC_CNT); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_lls_ctrl : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_LLS_CTRL); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_lls_data0 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_LLS_DATA0); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_lls_data1 : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_LLS_DATA1); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_lls_rate : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_LLS_RATE); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_lls_offset_low : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_LLS_OFFSET_LOW); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_lls_offset_high : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_LLS_OFFSET_HIGH); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_lls_timestamp : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_LLS_TIMESTAMP); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_lls_tx_ts64_low : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_LLS_TX_TS64_LOW); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_lls_tx_ts64_high : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_LLS_TX_TS64_HIGH); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_lls_rx_ts64_low : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_LLS_RX_TS64_LOW); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_lls_rx_ts64_high : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_LLS_RX_TS64_HIGH); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_lls_ctrl : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_LLS_CTRL); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_lls_data0 : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_LLS_DATA0); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_lls_data1 : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_LLS_DATA1); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_test_gen_ctl : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_TEST_GEN_CTL); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_test_gen_sh : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_TEST_GEN_SH); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_test_gen_seed_low : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_TEST_GEN_SEED_LOW); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_test_gen_seed_high : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_TEST_GEN_SEED_HIGH); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_test_gen_data_low : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_TEST_GEN_DATA_LOW); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_tx_test_gen_data_high : reg = &RU_REG(WAN_PCS0, XXV_PCS_TX_TEST_GEN_DATA_HIGH); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_test_ctl : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_TEST_CTL); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_psudo_stat : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_PSUDO_STAT); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_psudo_err_cnt : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_PSUDO_ERR_CNT); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_test_psudo_pat_sh : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_TEST_PSUDO_PAT_SH); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_test_psudo_pat1_low : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_TEST_PSUDO_PAT1_LOW); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_test_psudo_pat1_high : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_TEST_PSUDO_PAT1_HIGH); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_test_psudo_pat2_low : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_TEST_PSUDO_PAT2_LOW); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_test_psudo_pat2_high : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_TEST_PSUDO_PAT2_HIGH); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_err0_inject_cnt : reg = &RU_REG(WAN_PCS0, XXV_PCS_ERR0_INJECT_CNT); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_err1_inject_cnt : reg = &RU_REG(WAN_PCS0, XXV_PCS_ERR1_INJECT_CNT); blk = &RU_BLK(WAN_PCS0); break;
    case bdmf_address_xxv_pcs_rx_bm_frmr_rogue_onu_detect : reg = &RU_REG(WAN_PCS0, XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT); blk = &RU_BLK(WAN_PCS0); break;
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

bdmfmon_handle_t ag_drv_wan_pcs0_cli_init(bdmfmon_handle_t driver_dir)
{
    bdmfmon_handle_t dir;

    if ((dir = bdmfmon_dir_find(driver_dir, "wan_pcs0"))!=NULL)
        return dir;
    dir = bdmfmon_dir_add(driver_dir, "wan_pcs0", "wan_pcs0", NULL);

    {
        static bdmfmon_cmd_parm_t set_xxv_pcs_soft_reset[]={
            BDMFMON_MAKE_PARM("xxv_pcs_rx_common_rst_n", "xxv_pcs_rx_common_rst_n", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xxv_pcs_tx_rst_n", "xxv_pcs_tx_rst_n", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xxv_pcs_rx_ae_rst_n", "xxv_pcs_rx_ae_rst_n", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xxv_pcs_rx_rst_n", "xxv_pcs_rx_rst_n", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_int[]={
            BDMFMON_MAKE_PARM("int_no_sbd_in_gnt_window", "int_no_sbd_in_gnt_window", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_no_ebd_after_sbd_in_window", "int_no_ebd_after_sbd_in_window", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intxxvpcsrxtestpsudoerr", "intxxvpcsrxtestpsudoerr", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intxxvpcsrxtestpsudolock", "intxxvpcsrxtestpsudolock", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_onu_index_detect", "int_onu_index_detect", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_unassign_detect", "int_unassign_detect", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_max_time_expired", "int_max_time_expired", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_cwb_input_ovrn", "int_cwb_input_ovrn", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_cwb_ts_fifo_ovrn", "int_cwb_ts_fifo_ovrn", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_frmr_ts_fifo_ovrn", "int_frmr_ts_fifo_ovrn", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_frmr_inbuf_ovrn", "int_frmr_inbuf_ovrn", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_frmr_lock_cm", "int_frmr_lock_cm", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_frmr_lock_bm", "int_frmr_lock_bm", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_int_mask[]={
            BDMFMON_MAKE_PARM("int_no_sbd_in_gnt_window_mask", "int_no_sbd_in_gnt_window_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_no_ebd_after_sbd_in_window_mask", "int_no_ebd_after_sbd_in_window_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intxxvpcsrxtestpsudoerrmask", "intxxvpcsrxtestpsudoerrmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intxxvpcsrxtestpsudolockmask", "intxxvpcsrxtestpsudolockmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_onu_index_detect_mask", "int_onu_index_detect_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_unassign_detect_mask", "int_unassign_detect_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_max_time_expired_mask", "int_max_time_expired_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_cwb_input_ovrn_mask", "int_cwb_input_ovrn_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_cwb_ts_fifo_ovrn_mask", "int_cwb_ts_fifo_ovrn_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_frmr_ts_fifo_ovrn_mask", "int_frmr_ts_fifo_ovrn_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_frmr_inbuf_ovrn_mask", "int_frmr_inbuf_ovrn_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_frmr_lock_cm_mask", "int_frmr_lock_cm_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_frmr_lock_bm_mask", "int_frmr_lock_bm_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_common_frmr_ctrl[]={
            BDMFMON_MAKE_PARM("cfg_cm_persist_fail_dis", "cfg_cm_persist_fail_dis", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_rx_10g_loopback_mode", "cfg_rx_10g_loopback_mode", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_rx_use_cm_framer", "cfg_rx_use_cm_framer", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_rx_diff_dec", "cfg_rx_diff_dec", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_bm_frmr_ctrl[]={
            BDMFMON_MAKE_PARM("cfg_bm_sbd_codeword_window", "cfg_bm_sbd_codeword_window", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_bm_sbd_codeword_window_en", "cfg_bm_sbd_codeword_window_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_bm_force_lock", "cfg_bm_force_lock", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_bm_force_unlock", "cfg_bm_force_unlock", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_bm_ebd_hamming_dist", "cfg_bm_ebd_hamming_dist", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_bm_sbd_hamming_dist", "cfg_bm_sbd_hamming_dist", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_bm_frmr_burst_timers[]={
            BDMFMON_MAKE_PARM("cfg_bm_ebd_hunt_cnt", "cfg_bm_ebd_hunt_cnt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_bm_lock_once_per_burst", "cfg_bm_lock_once_per_burst", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_bm_sob_hunt_be_dis", "cfg_bm_sob_hunt_be_dis", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_bm_sob_hunt_win_en", "cfg_bm_sob_hunt_win_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_bm_sob_hunt_max", "cfg_bm_sob_hunt_max", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_bm_sob_hunt_min", "cfg_bm_sob_hunt_min", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_cm_frmr_ctrl[]={
            BDMFMON_MAKE_PARM("cfg_cm_force_unlock", "cfg_cm_force_unlock", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_cm_sync_pattern", "cfg_cm_sync_pattern", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_cm_hamming_dist", "cfg_cm_hamming_dist", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_cm_match_target", "cfg_cm_match_target", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_cwb_ctrl[]={
            BDMFMON_MAKE_PARM("cfg_max_ldpc_latency", "cfg_max_ldpc_latency", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_dscram_ctl[]={
            BDMFMON_MAKE_PARM("cfgcl49ordersetdis", "cfgcl49ordersetdis", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgcl49poncodedis", "cfgcl49poncodedis", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_dscram_seed_0[]={
            BDMFMON_MAKE_PARM("cfgscrburstseed_0", "cfgscrburstseed_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_dscram_seed_1[]={
            BDMFMON_MAKE_PARM("cfgscrburstseed_1", "cfgscrburstseed_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_xcode_ctrl[]={
            BDMFMON_MAKE_PARM("cfg_rx_xcode_dis_scr_sh_btf", "cfg_rx_xcode_dis_scr_sh_btf", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_64b66b_start_cnt[]={
            BDMFMON_MAKE_PARM("xxvpcsrx64b66bdecstartcnt", "xxvpcsrx64b66bdecstartcnt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_64b66b_dec_err_cnt[]={
            BDMFMON_MAKE_PARM("xxvpcsrx64b66bdecerrcnt", "xxvpcsrx64b66bdecerrcnt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_64b66b_stop_cnt[]={
            BDMFMON_MAKE_PARM("xxvpcsrx64b66bdecstopcnt", "xxvpcsrx64b66bdecstopcnt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_ae_pcs_ctl[]={
            BDMFMON_MAKE_PARM("cfgminipg4", "cfgminipg4", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg3badcwdisable", "cfg3badcwdisable", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgdiffdecode", "cfgdiffdecode", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgrxpcsmode", "cfgrxpcsmode", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgpcsrx64b66bdecbypas", "cfgpcsrx64b66bdecbypas", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgpcsrxdscrambypas", "cfgpcsrxdscrambypas", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgrs528decodedisable", "cfgrs528decodedisable", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgtxrxloopback", "cfgtxrxloopback", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfglinebitswap", "cfglinebitswap", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgbitswap", "cfgbitswap", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_ae_sync_ctl[]={
            BDMFMON_MAKE_PARM("cfgsyncoutcnt", "cfgsyncoutcnt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgsyncincnt", "cfgsyncincnt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgforcesyncpos", "cfgforcesyncpos", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgfastlock", "cfgfastlock", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgrapidlock", "cfgrapidlock", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgforceresync", "cfgforceresync", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgforcesync", "cfgforcesync", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_ae_fec_sym_alarm[]={
            BDMFMON_MAKE_PARM("cfgsermask", "cfgsermask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgserthresh", "cfgserthresh", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_ae_fec_sym_err[]={
            BDMFMON_MAKE_PARM("fec_dec_sym_err_cnt", "fec_dec_sym_err_cnt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_ae_fec_bit_err[]={
            BDMFMON_MAKE_PARM("fec_dec_bit_err_cnt", "fec_dec_bit_err_cnt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_ae_fec_unc_err[]={
            BDMFMON_MAKE_PARM("fec_dec_unc_cw", "fec_dec_unc_cw", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_ae_fec_cor_err[]={
            BDMFMON_MAKE_PARM("fec_dec_cor_cw", "fec_dec_cor_cw", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_ae_decode_chk[]={
            BDMFMON_MAKE_PARM("cfgpcsrx64b66btdlay", "cfgpcsrx64b66btdlay", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgpcsrx64b66btmask1", "cfgpcsrx64b66btmask1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgpcsrx64b66btmask0", "cfgpcsrx64b66btmask0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgpcsrx64b66bsmask1", "cfgpcsrx64b66bsmask1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgpcsrx64b66bsmask0", "cfgpcsrx64b66bsmask0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_ae_interupt[]={
            BDMFMON_MAKE_PARM("llssramsecflag", "llssramsecflag", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("llsrxmsgoverflow", "llsrxmsgoverflow", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("llsrxmsgnotempty", "llsrxmsgnotempty", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("lowber", "lowber", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("highber", "highber", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intrsoutunderflow", "intrsoutunderflow", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intrsoutoverflow", "intrsoutoverflow", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intrsfrmrunderflow", "intrsfrmrunderflow", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intrsfrmroverflow", "intrsfrmroverflow", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xxvpcsrx64b66bdeccwlk", "xxvpcsrx64b66bdeccwlk", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xxvpcsrxtwostop", "xxvpcsrxtwostop", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xxvpcsrxtwostart", "xxvpcsrxtwostart", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xxvpcsrx64b66bipgdet", "xxvpcsrx64b66bipgdet", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xxvpcsrx64b66bdecerr", "xxvpcsrx64b66bdecerr", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("ecc_err_ram", "ecc_err_ram", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("fec_error", "fec_error", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("frmr66unlocked", "frmr66unlocked", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("frmr66unlockededge", "frmr66unlockededge", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("frmr66locked", "frmr66locked", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("frmr66lockededge", "frmr66lockededge", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("frmrrsoutunlock", "frmrrsoutunlock", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("frmrrsoutunlockedge", "frmrrsoutunlockedge", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("frmrrsoutlock", "frmrrsoutlock", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("frmrrsoutlockedge", "frmrrsoutlockedge", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("frmrrsinunlock", "frmrrsinunlock", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("frmrrsinunlockedge", "frmrrsinunlockedge", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("frmrrsinlock", "frmrrsinlock", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("frmrrsinlockedge", "frmrrsinlockedge", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_ae_int_mask[]={
            BDMFMON_MAKE_PARM("llssramsecflagmask", "llssramsecflagmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("llsrxmsgoverflowmask", "llsrxmsgoverflowmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("llsrxmsgnotemptymask", "llsrxmsgnotemptymask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("lowbermask", "lowbermask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("highbermask", "highbermask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intrsoutunderflowmask", "intrsoutunderflowmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intrsoutoverflowmask", "intrsoutoverflowmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intrsfrmrunderflowmask", "intrsfrmrunderflowmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intrsfrmroverflowmask", "intrsfrmroverflowmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xxvpcsrx64b66bdeccwlkmask", "xxvpcsrx64b66bdeccwlkmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xxvpcsrxtwostopmask", "xxvpcsrxtwostopmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xxvpcsrxtwostartmask", "xxvpcsrxtwostartmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xxvpcsrx64b66bipgdetmask", "xxvpcsrx64b66bipgdetmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xxvpcsrx64b66bdecerrmask", "xxvpcsrx64b66bdecerrmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("ecc_err_rammask", "ecc_err_rammask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("fec_errormask", "fec_errormask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("frmr66unlockedmask", "frmr66unlockedmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("frmr66unlockededgemask", "frmr66unlockededgemask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("frmr66lockedmask", "frmr66lockedmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("frmr66lockededgemask", "frmr66lockededgemask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("frmrrsoutunlockmask", "frmrrsoutunlockmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("frmrrsoutunlockedgemask", "frmrrsoutunlockedgemask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("frmrrsoutlockmask", "frmrrsoutlockmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("frmrrsoutlockedgemask", "frmrrsoutlockedgemask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("frmrrsinunlockmask", "frmrrsinunlockmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("frmrrsinunlockedgemask", "frmrrsinunlockedgemask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("frmrrsinlockmask", "frmrrsinlockmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("frmrrsinlockedgemask", "frmrrsinlockedgemask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_interupt[]={
            BDMFMON_MAKE_PARM("int_ldpc_encoder", "int_ldpc_encoder", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intparitymissalign", "intparitymissalign", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intdapagbunderflow", "intdapagbunderflow", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intdapagboverflow", "intdapagboverflow", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intfecgbunderflow", "intfecgbunderflow", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intfecgboverflow", "intfecgboverflow", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intoutlbgbunderflow", "intoutlbgbunderflow", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intoutlbgboverflow", "intoutlbgboverflow", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intoutgbunderflow", "intoutgbunderflow", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intoutgboverflow", "intoutgboverflow", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("link_fault", "link_fault", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_xcode_4x66_1x257_invld_sh", "int_xcode_4x66_1x257_invld_sh", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("laseroutdis", "laseroutdis", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("laseroutdisedge", "laseroutdisedge", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("laserouten", "laserouten", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("laseroutenedge", "laseroutenedge", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_int_mask[]={
            BDMFMON_MAKE_PARM("int_ldpc_encoder_mask", "int_ldpc_encoder_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intparitymissalignmask", "intparitymissalignmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intdapagbunderflowmask", "intdapagbunderflowmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intdapagboverflowmask", "intdapagboverflowmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intfecgbunderflowmask", "intfecgbunderflowmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intfecgboverflowmask", "intfecgboverflowmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intoutlbgbunderflowmask", "intoutlbgbunderflowmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intoutlbgboverflowmask", "intoutlbgboverflowmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intoutgbunderflowmask", "intoutgbunderflowmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("intoutgboverflowmask", "intoutgboverflowmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("link_faultmask", "link_faultmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("int_xcode_4x66_1x257_invld_shmask", "int_xcode_4x66_1x257_invld_shmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("laseroutdismask", "laseroutdismask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("laseroutdisedgemask", "laseroutdisedgemask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("laseroutenmask", "laseroutenmask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("laseroutenedgemask", "laseroutenedgemask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_ctl[]={
            BDMFMON_MAKE_PARM("cfgbitalignout", "cfgbitalignout", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgcl49orderdis", "cfgcl49orderdis", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgldpcoutendianflip", "cfgldpcoutendianflip", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgldpcinendianflip", "cfgldpcinendianflip", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgdiffencode", "cfgdiffencode", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("pcssm", "pcssm", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgfullldpccw", "cfgfullldpccw", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgshortlaseron", "cfgshortlaseron", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgtxpcsmode", "cfgtxpcsmode", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgenrmtfaultdet", "cfgenrmtfaultdet", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfglaseroff", "cfglaseroff", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfglaseron", "cfglaseron", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgrxtx64bloopback", "cfgrxtx64bloopback", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgscrdisable", "cfgscrdisable", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg10gup", "cfg10gup", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgolt", "cfgolt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_ctl_2[]={
            BDMFMON_MAKE_PARM("cfglegacysob", "cfglegacysob", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgoutlatency", "cfgoutlatency", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfginlatency", "cfginlatency", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_frame[]={
            BDMFMON_MAKE_PARM("cfgldpcfrmhdrinv", "cfgldpcfrmhdrinv", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgldpcfrmhdr", "cfgldpcfrmhdr", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_laser_delay[]={
            BDMFMON_MAKE_PARM("cfglaseroffdly", "cfglaseroffdly", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfglaserondly", "cfglaserondly", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_ber_inject_1[]={
            BDMFMON_MAKE_PARM("cfgtxbiterrormask_1", "cfgtxbiterrormask_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_ber_inject_2[]={
            BDMFMON_MAKE_PARM("cfgtxbiterrormask_2", "cfgtxbiterrormask_2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_ber_inject_3[]={
            BDMFMON_MAKE_PARM("cfgtxbiterroroffset", "cfgtxbiterroroffset", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgtxbiterrormask_3", "cfgtxbiterrormask_3", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_ber_inject_4[]={
            BDMFMON_MAKE_PARM("cfgtxbiterrorrate", "cfgtxbiterrorrate", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_sync_cnt[]={
            BDMFMON_MAKE_PARM("cfgsp2cnt", "cfgsp2cnt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgsp1cnt", "cfgsp1cnt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_bd_cnt[]={
            BDMFMON_MAKE_PARM("cfgebdcnt", "cfgebdcnt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgsp3cnt", "cfgsp3cnt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_sp1_1[]={
            BDMFMON_MAKE_PARM("cfgsp1_1", "cfgsp1_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_sp1_2[]={
            BDMFMON_MAKE_PARM("cfgsp1_2", "cfgsp1_2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_sp1_3[]={
            BDMFMON_MAKE_PARM("cfgsp1_3", "cfgsp1_3", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_sp1_4[]={
            BDMFMON_MAKE_PARM("cfgsp1_4", "cfgsp1_4", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_sp1_5[]={
            BDMFMON_MAKE_PARM("cfgsp1_5", "cfgsp1_5", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_sp1_6[]={
            BDMFMON_MAKE_PARM("cfgsp1_6", "cfgsp1_6", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_sp1_7[]={
            BDMFMON_MAKE_PARM("cfgsp1_7", "cfgsp1_7", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_sp1_8[]={
            BDMFMON_MAKE_PARM("cfgsp1_8", "cfgsp1_8", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_sp1_9[]={
            BDMFMON_MAKE_PARM("cfgsp1_inv", "cfgsp1_inv", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgsp1_9", "cfgsp1_9", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_sp2_1[]={
            BDMFMON_MAKE_PARM("cfgsp2_1", "cfgsp2_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_sp2_2[]={
            BDMFMON_MAKE_PARM("cfgsp2_2", "cfgsp2_2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_sp2_3[]={
            BDMFMON_MAKE_PARM("cfgsp2_3", "cfgsp2_3", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_sp2_4[]={
            BDMFMON_MAKE_PARM("cfgsp2_4", "cfgsp2_4", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_sp2_5[]={
            BDMFMON_MAKE_PARM("cfgsp2_5", "cfgsp2_5", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_sp2_6[]={
            BDMFMON_MAKE_PARM("cfgsp2_6", "cfgsp2_6", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_sp2_7[]={
            BDMFMON_MAKE_PARM("cfgsp2_7", "cfgsp2_7", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_sp2_8[]={
            BDMFMON_MAKE_PARM("cfgsp2_8", "cfgsp2_8", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_sp2_9[]={
            BDMFMON_MAKE_PARM("cfgsp2_inv", "cfgsp2_inv", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgsp2_9", "cfgsp2_9", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_bd_1[]={
            BDMFMON_MAKE_PARM("cfgbd_1", "cfgbd_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_bd_2[]={
            BDMFMON_MAKE_PARM("cfgbd_2", "cfgbd_2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_bd_3[]={
            BDMFMON_MAKE_PARM("cfgbd_3", "cfgbd_3", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_bd_4[]={
            BDMFMON_MAKE_PARM("cfgbd_4", "cfgbd_4", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_bd_5[]={
            BDMFMON_MAKE_PARM("cfgbd_5", "cfgbd_5", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_bd_6[]={
            BDMFMON_MAKE_PARM("cfgbd_6", "cfgbd_6", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_bd_7[]={
            BDMFMON_MAKE_PARM("cfgbd_7", "cfgbd_7", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_bd_8[]={
            BDMFMON_MAKE_PARM("cfgbd_8", "cfgbd_8", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_bd_9[]={
            BDMFMON_MAKE_PARM("cfgbd_inv", "cfgbd_inv", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgbd_9", "cfgbd_9", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_ebd_1[]={
            BDMFMON_MAKE_PARM("cfgebd_1", "cfgebd_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_ebd_2[]={
            BDMFMON_MAKE_PARM("cfgebd_2", "cfgebd_2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_ebd_3[]={
            BDMFMON_MAKE_PARM("cfgebd_3", "cfgebd_3", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_ebd_4[]={
            BDMFMON_MAKE_PARM("cfgebd_4", "cfgebd_4", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_ebd_5[]={
            BDMFMON_MAKE_PARM("cfgebd_5", "cfgebd_5", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_ebd_6[]={
            BDMFMON_MAKE_PARM("cfgebd_6", "cfgebd_6", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_ebd_7[]={
            BDMFMON_MAKE_PARM("cfgebd_7", "cfgebd_7", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_ebd_8[]={
            BDMFMON_MAKE_PARM("cfgebd_8", "cfgebd_8", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_ebd_9[]={
            BDMFMON_MAKE_PARM("cfgebd_inv", "cfgebd_inv", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgebd_9", "cfgebd_9", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_ibi_1[]={
            BDMFMON_MAKE_PARM("cfgibi_1", "cfgibi_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_ibi_2[]={
            BDMFMON_MAKE_PARM("cfgibi_2", "cfgibi_2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_ibi_3[]={
            BDMFMON_MAKE_PARM("cfgibi_3", "cfgibi_3", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_ibi_4[]={
            BDMFMON_MAKE_PARM("cfgibi_4", "cfgibi_4", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_ibi_5[]={
            BDMFMON_MAKE_PARM("cfgibi_5", "cfgibi_5", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_ibi_6[]={
            BDMFMON_MAKE_PARM("cfgibi_6", "cfgibi_6", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_ibi_7[]={
            BDMFMON_MAKE_PARM("cfgibi_7", "cfgibi_7", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_ibi_8[]={
            BDMFMON_MAKE_PARM("cfgibi_8", "cfgibi_8", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_ibi_9[]={
            BDMFMON_MAKE_PARM("cfgibi_inv", "cfgibi_inv", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgibi_9", "cfgibi_9", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_marker_1[]={
            BDMFMON_MAKE_PARM("cfgmarker_1", "cfgmarker_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_marker_2[]={
            BDMFMON_MAKE_PARM("cfgmarker_2", "cfgmarker_2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_marker_3[]={
            BDMFMON_MAKE_PARM("cfgmarker_3", "cfgmarker_3", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_marker_4[]={
            BDMFMON_MAKE_PARM("cfgmarker_4", "cfgmarker_4", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_marker_5[]={
            BDMFMON_MAKE_PARM("cfgmarker_5", "cfgmarker_5", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_marker_6[]={
            BDMFMON_MAKE_PARM("cfgmarker_6", "cfgmarker_6", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_marker_7[]={
            BDMFMON_MAKE_PARM("cfgmarker_7", "cfgmarker_7", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_marker_8[]={
            BDMFMON_MAKE_PARM("cfgmarker_8", "cfgmarker_8", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_marker_9[]={
            BDMFMON_MAKE_PARM("cfgmarker_9", "cfgmarker_9", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_ldpc_ctl[]={
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_enc_bypass_full_itlvr", "cfg_xxv_ldpc_enc_bypass_full_itlvr", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_ldpc_enc_bypass_user_ditlvr", "cfg_xxv_ldpc_enc_bypass_user_ditlvr", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_spare_0[]={
            BDMFMON_MAKE_PARM("cfg_xxv_pcs_spare_regs_0", "cfg_xxv_pcs_spare_regs_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_spare_1[]={
            BDMFMON_MAKE_PARM("cfg_xxv_pcs_spare_regs_1", "cfg_xxv_pcs_spare_regs_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_sdb_cnt[]={
            BDMFMON_MAKE_PARM("sbd_found_cnt", "sbd_found_cnt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_edb_cnt[]={
            BDMFMON_MAKE_PARM("ebd_found_cnt", "ebd_found_cnt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_frmr_cnt[]={
            BDMFMON_MAKE_PARM("ldpc_persist_decode_fail_cnt", "ldpc_persist_decode_fail_cnt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("be_term_cnt", "be_term_cnt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_fec_cnt[]={
            BDMFMON_MAKE_PARM("ldpc_fail_cnt", "ldpc_fail_cnt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("ldpc_pass_cnt", "ldpc_pass_cnt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_lls_ctrl[]={
            BDMFMON_MAKE_PARM("llstxdone", "llstxdone", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgllstxrpt", "cfgllstxrpt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgllssubtractoffset", "cfgllssubtractoffset", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgllsusets64", "cfgllsusets64", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgllsusets48", "cfgllsusets48", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgllsppsen", "cfgllsppsen", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgllstsupdate", "cfgllstsupdate", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgllsctcidlehdr", "cfgllsctcidlehdr", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgllsctcidletshdr", "cfgllsctcidletshdr", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgllsctcprehdr", "cfgllsctcprehdr", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgllsctcpretshdr", "cfgllsctcpretshdr", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgllsorderedsettx", "cfgllsorderedsettx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgllsamcctx", "cfgllsamcctx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgllstimestamptx", "cfgllstimestamptx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgllstxpre", "cfgllstxpre", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgllstxpreodd", "cfgllstxpreodd", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgllstxidle", "cfgllstxidle", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgllstxalways", "cfgllstxalways", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_lls_data0[]={
            BDMFMON_MAKE_PARM("cfgllsmsgdata0", "cfgllsmsgdata0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_lls_data1[]={
            BDMFMON_MAKE_PARM("cfgllsmsgdata1", "cfgllsmsgdata1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_lls_rate[]={
            BDMFMON_MAKE_PARM("cfgllsmsgrate", "cfgllsmsgrate", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_lls_offset_low[]={
            BDMFMON_MAKE_PARM("cfgllsoffset_low", "cfgllsoffset_low", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_lls_offset_high[]={
            BDMFMON_MAKE_PARM("cfgllsoffset_high", "cfgllsoffset_high", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_lls_ctrl[]={
            BDMFMON_MAKE_PARM("llsmsgrxdatavld", "llsmsgrxdatavld", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("llsmsgrxtsvld", "llsmsgrxtsvld", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("llsrxmsgempty", "llsrxmsgempty", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("llsrxmsgfull", "llsrxmsgfull", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgllsorderedsetrx", "cfgllsorderedsetrx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgllsamccrx", "cfgllsamccrx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgllstimestampenrx", "cfgllstimestampenrx", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgllsmsgack", "cfgllsmsgack", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_test_gen_ctl[]={
            BDMFMON_MAKE_PARM("cfgxxvpcstxtestgenvlddis", "cfgxxvpcstxtestgenvlddis", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgxxvpcstxtestgenen", "cfgxxvpcstxtestgenen", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_test_gen_sh[]={
            BDMFMON_MAKE_PARM("cfgxxvpcstxtestgensh", "cfgxxvpcstxtestgensh", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_test_gen_seed_low[]={
            BDMFMON_MAKE_PARM("cfgxxvpcstxtestgenseedlow", "cfgxxvpcstxtestgenseedlow", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_test_gen_seed_high[]={
            BDMFMON_MAKE_PARM("cfgxxvpcstxtestgenseedhigh", "cfgxxvpcstxtestgenseedhigh", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_test_gen_data_low[]={
            BDMFMON_MAKE_PARM("cfgxxvpcstxtestgendatalow", "cfgxxvpcstxtestgendatalow", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_tx_test_gen_data_high[]={
            BDMFMON_MAKE_PARM("cfgxxvpcstxtestgendatahigh", "cfgxxvpcstxtestgendatahigh", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_test_ctl[]={
            BDMFMON_MAKE_PARM("cfgxxvpcsrxtestpsudodeten", "cfgxxvpcsrxtestpsudodeten", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_psudo_err_cnt[]={
            BDMFMON_MAKE_PARM("xxvrxxtestpsudoerrcnt", "xxvrxxtestpsudoerrcnt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_test_psudo_pat_sh[]={
            BDMFMON_MAKE_PARM("cfgxxvpcsrxtestpsudodetpatsh", "cfgxxvpcsrxtestpsudodetpatsh", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_test_psudo_pat1_low[]={
            BDMFMON_MAKE_PARM("cfgxxvpcsrxtestpsudodetpat1low", "cfgxxvpcsrxtestpsudodetpat1low", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_test_psudo_pat1_high[]={
            BDMFMON_MAKE_PARM("cfgxxvpcsrxtestpsudodetpat1high", "cfgxxvpcsrxtestpsudodetpat1high", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_test_psudo_pat2_low[]={
            BDMFMON_MAKE_PARM("cfgxxvpcsrxtestpsudodetpat2low", "cfgxxvpcsrxtestpsudodetpat2low", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_test_psudo_pat2_high[]={
            BDMFMON_MAKE_PARM("cfgxxvpcsrxtestpsudodetpat2high", "cfgxxvpcsrxtestpsudodetpat2high", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_err0_inject_cnt[]={
            BDMFMON_MAKE_PARM("xxvpcserr0injectcnt", "xxvpcserr0injectcnt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_err1_inject_cnt[]={
            BDMFMON_MAKE_PARM("xxvpcserr1injectcnt", "xxvpcserr1injectcnt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_pcs_rx_bm_frmr_rogue_onu_detect[]={
            BDMFMON_MAKE_PARM("cfg_rogue_onu_index", "cfg_rogue_onu_index", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_rogue_onu_hamming", "cfg_rogue_onu_hamming", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_rogue_onu_pattern", "cfg_rogue_onu_pattern", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_rogue_onu_index_slot_en", "cfg_rogue_onu_index_slot_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_rogue_onu_unassigned_en", "cfg_rogue_onu_unassigned_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="xxv_pcs_soft_reset", .val=BDMF_xxv_pcs_soft_reset, .parms=set_xxv_pcs_soft_reset },
            { .name="xxv_pcs_rx_int", .val=BDMF_xxv_pcs_rx_int, .parms=set_xxv_pcs_rx_int },
            { .name="xxv_pcs_rx_int_mask", .val=BDMF_xxv_pcs_rx_int_mask, .parms=set_xxv_pcs_rx_int_mask },
            { .name="xxv_pcs_rx_common_frmr_ctrl", .val=BDMF_xxv_pcs_rx_common_frmr_ctrl, .parms=set_xxv_pcs_rx_common_frmr_ctrl },
            { .name="xxv_pcs_rx_bm_frmr_ctrl", .val=BDMF_xxv_pcs_rx_bm_frmr_ctrl, .parms=set_xxv_pcs_rx_bm_frmr_ctrl },
            { .name="xxv_pcs_rx_bm_frmr_burst_timers", .val=BDMF_xxv_pcs_rx_bm_frmr_burst_timers, .parms=set_xxv_pcs_rx_bm_frmr_burst_timers },
            { .name="xxv_pcs_rx_cm_frmr_ctrl", .val=BDMF_xxv_pcs_rx_cm_frmr_ctrl, .parms=set_xxv_pcs_rx_cm_frmr_ctrl },
            { .name="xxv_pcs_rx_cwb_ctrl", .val=BDMF_xxv_pcs_rx_cwb_ctrl, .parms=set_xxv_pcs_rx_cwb_ctrl },
            { .name="xxv_pcs_rx_dscram_ctl", .val=BDMF_xxv_pcs_rx_dscram_ctl, .parms=set_xxv_pcs_rx_dscram_ctl },
            { .name="xxv_pcs_rx_dscram_seed_0", .val=BDMF_xxv_pcs_rx_dscram_seed_0, .parms=set_xxv_pcs_rx_dscram_seed_0 },
            { .name="xxv_pcs_rx_dscram_seed_1", .val=BDMF_xxv_pcs_rx_dscram_seed_1, .parms=set_xxv_pcs_rx_dscram_seed_1 },
            { .name="xxv_pcs_rx_xcode_ctrl", .val=BDMF_xxv_pcs_rx_xcode_ctrl, .parms=set_xxv_pcs_rx_xcode_ctrl },
            { .name="xxv_pcs_rx_64b66b_start_cnt", .val=BDMF_xxv_pcs_rx_64b66b_start_cnt, .parms=set_xxv_pcs_rx_64b66b_start_cnt },
            { .name="xxv_pcs_rx_64b66b_dec_err_cnt", .val=BDMF_xxv_pcs_rx_64b66b_dec_err_cnt, .parms=set_xxv_pcs_rx_64b66b_dec_err_cnt },
            { .name="xxv_pcs_rx_64b66b_stop_cnt", .val=BDMF_xxv_pcs_rx_64b66b_stop_cnt, .parms=set_xxv_pcs_rx_64b66b_stop_cnt },
            { .name="xxv_pcs_rx_ae_pcs_ctl", .val=BDMF_xxv_pcs_rx_ae_pcs_ctl, .parms=set_xxv_pcs_rx_ae_pcs_ctl },
            { .name="xxv_pcs_rx_ae_sync_ctl", .val=BDMF_xxv_pcs_rx_ae_sync_ctl, .parms=set_xxv_pcs_rx_ae_sync_ctl },
            { .name="xxv_pcs_rx_ae_fec_sym_alarm", .val=BDMF_xxv_pcs_rx_ae_fec_sym_alarm, .parms=set_xxv_pcs_rx_ae_fec_sym_alarm },
            { .name="xxv_pcs_rx_ae_fec_sym_err", .val=BDMF_xxv_pcs_rx_ae_fec_sym_err, .parms=set_xxv_pcs_rx_ae_fec_sym_err },
            { .name="xxv_pcs_rx_ae_fec_bit_err", .val=BDMF_xxv_pcs_rx_ae_fec_bit_err, .parms=set_xxv_pcs_rx_ae_fec_bit_err },
            { .name="xxv_pcs_rx_ae_fec_unc_err", .val=BDMF_xxv_pcs_rx_ae_fec_unc_err, .parms=set_xxv_pcs_rx_ae_fec_unc_err },
            { .name="xxv_pcs_rx_ae_fec_cor_err", .val=BDMF_xxv_pcs_rx_ae_fec_cor_err, .parms=set_xxv_pcs_rx_ae_fec_cor_err },
            { .name="xxv_pcs_rx_ae_decode_chk", .val=BDMF_xxv_pcs_rx_ae_decode_chk, .parms=set_xxv_pcs_rx_ae_decode_chk },
            { .name="xxv_pcs_rx_ae_interupt", .val=BDMF_xxv_pcs_rx_ae_interupt, .parms=set_xxv_pcs_rx_ae_interupt },
            { .name="xxv_pcs_rx_ae_int_mask", .val=BDMF_xxv_pcs_rx_ae_int_mask, .parms=set_xxv_pcs_rx_ae_int_mask },
            { .name="xxv_pcs_tx_interupt", .val=BDMF_xxv_pcs_tx_interupt, .parms=set_xxv_pcs_tx_interupt },
            { .name="xxv_pcs_tx_int_mask", .val=BDMF_xxv_pcs_tx_int_mask, .parms=set_xxv_pcs_tx_int_mask },
            { .name="xxv_pcs_tx_ctl", .val=BDMF_xxv_pcs_tx_ctl, .parms=set_xxv_pcs_tx_ctl },
            { .name="xxv_pcs_tx_ctl_2", .val=BDMF_xxv_pcs_tx_ctl_2, .parms=set_xxv_pcs_tx_ctl_2 },
            { .name="xxv_pcs_tx_frame", .val=BDMF_xxv_pcs_tx_frame, .parms=set_xxv_pcs_tx_frame },
            { .name="xxv_pcs_tx_laser_delay", .val=BDMF_xxv_pcs_tx_laser_delay, .parms=set_xxv_pcs_tx_laser_delay },
            { .name="xxv_pcs_tx_ber_inject_1", .val=BDMF_xxv_pcs_tx_ber_inject_1, .parms=set_xxv_pcs_tx_ber_inject_1 },
            { .name="xxv_pcs_tx_ber_inject_2", .val=BDMF_xxv_pcs_tx_ber_inject_2, .parms=set_xxv_pcs_tx_ber_inject_2 },
            { .name="xxv_pcs_tx_ber_inject_3", .val=BDMF_xxv_pcs_tx_ber_inject_3, .parms=set_xxv_pcs_tx_ber_inject_3 },
            { .name="xxv_pcs_tx_ber_inject_4", .val=BDMF_xxv_pcs_tx_ber_inject_4, .parms=set_xxv_pcs_tx_ber_inject_4 },
            { .name="xxv_pcs_tx_sync_cnt", .val=BDMF_xxv_pcs_tx_sync_cnt, .parms=set_xxv_pcs_tx_sync_cnt },
            { .name="xxv_pcs_tx_bd_cnt", .val=BDMF_xxv_pcs_tx_bd_cnt, .parms=set_xxv_pcs_tx_bd_cnt },
            { .name="xxv_pcs_tx_sp1_1", .val=BDMF_xxv_pcs_tx_sp1_1, .parms=set_xxv_pcs_tx_sp1_1 },
            { .name="xxv_pcs_tx_sp1_2", .val=BDMF_xxv_pcs_tx_sp1_2, .parms=set_xxv_pcs_tx_sp1_2 },
            { .name="xxv_pcs_tx_sp1_3", .val=BDMF_xxv_pcs_tx_sp1_3, .parms=set_xxv_pcs_tx_sp1_3 },
            { .name="xxv_pcs_tx_sp1_4", .val=BDMF_xxv_pcs_tx_sp1_4, .parms=set_xxv_pcs_tx_sp1_4 },
            { .name="xxv_pcs_tx_sp1_5", .val=BDMF_xxv_pcs_tx_sp1_5, .parms=set_xxv_pcs_tx_sp1_5 },
            { .name="xxv_pcs_tx_sp1_6", .val=BDMF_xxv_pcs_tx_sp1_6, .parms=set_xxv_pcs_tx_sp1_6 },
            { .name="xxv_pcs_tx_sp1_7", .val=BDMF_xxv_pcs_tx_sp1_7, .parms=set_xxv_pcs_tx_sp1_7 },
            { .name="xxv_pcs_tx_sp1_8", .val=BDMF_xxv_pcs_tx_sp1_8, .parms=set_xxv_pcs_tx_sp1_8 },
            { .name="xxv_pcs_tx_sp1_9", .val=BDMF_xxv_pcs_tx_sp1_9, .parms=set_xxv_pcs_tx_sp1_9 },
            { .name="xxv_pcs_tx_sp2_1", .val=BDMF_xxv_pcs_tx_sp2_1, .parms=set_xxv_pcs_tx_sp2_1 },
            { .name="xxv_pcs_tx_sp2_2", .val=BDMF_xxv_pcs_tx_sp2_2, .parms=set_xxv_pcs_tx_sp2_2 },
            { .name="xxv_pcs_tx_sp2_3", .val=BDMF_xxv_pcs_tx_sp2_3, .parms=set_xxv_pcs_tx_sp2_3 },
            { .name="xxv_pcs_tx_sp2_4", .val=BDMF_xxv_pcs_tx_sp2_4, .parms=set_xxv_pcs_tx_sp2_4 },
            { .name="xxv_pcs_tx_sp2_5", .val=BDMF_xxv_pcs_tx_sp2_5, .parms=set_xxv_pcs_tx_sp2_5 },
            { .name="xxv_pcs_tx_sp2_6", .val=BDMF_xxv_pcs_tx_sp2_6, .parms=set_xxv_pcs_tx_sp2_6 },
            { .name="xxv_pcs_tx_sp2_7", .val=BDMF_xxv_pcs_tx_sp2_7, .parms=set_xxv_pcs_tx_sp2_7 },
            { .name="xxv_pcs_tx_sp2_8", .val=BDMF_xxv_pcs_tx_sp2_8, .parms=set_xxv_pcs_tx_sp2_8 },
            { .name="xxv_pcs_tx_sp2_9", .val=BDMF_xxv_pcs_tx_sp2_9, .parms=set_xxv_pcs_tx_sp2_9 },
            { .name="xxv_pcs_tx_bd_1", .val=BDMF_xxv_pcs_tx_bd_1, .parms=set_xxv_pcs_tx_bd_1 },
            { .name="xxv_pcs_tx_bd_2", .val=BDMF_xxv_pcs_tx_bd_2, .parms=set_xxv_pcs_tx_bd_2 },
            { .name="xxv_pcs_tx_bd_3", .val=BDMF_xxv_pcs_tx_bd_3, .parms=set_xxv_pcs_tx_bd_3 },
            { .name="xxv_pcs_tx_bd_4", .val=BDMF_xxv_pcs_tx_bd_4, .parms=set_xxv_pcs_tx_bd_4 },
            { .name="xxv_pcs_tx_bd_5", .val=BDMF_xxv_pcs_tx_bd_5, .parms=set_xxv_pcs_tx_bd_5 },
            { .name="xxv_pcs_tx_bd_6", .val=BDMF_xxv_pcs_tx_bd_6, .parms=set_xxv_pcs_tx_bd_6 },
            { .name="xxv_pcs_tx_bd_7", .val=BDMF_xxv_pcs_tx_bd_7, .parms=set_xxv_pcs_tx_bd_7 },
            { .name="xxv_pcs_tx_bd_8", .val=BDMF_xxv_pcs_tx_bd_8, .parms=set_xxv_pcs_tx_bd_8 },
            { .name="xxv_pcs_tx_bd_9", .val=BDMF_xxv_pcs_tx_bd_9, .parms=set_xxv_pcs_tx_bd_9 },
            { .name="xxv_pcs_tx_ebd_1", .val=BDMF_xxv_pcs_tx_ebd_1, .parms=set_xxv_pcs_tx_ebd_1 },
            { .name="xxv_pcs_tx_ebd_2", .val=BDMF_xxv_pcs_tx_ebd_2, .parms=set_xxv_pcs_tx_ebd_2 },
            { .name="xxv_pcs_tx_ebd_3", .val=BDMF_xxv_pcs_tx_ebd_3, .parms=set_xxv_pcs_tx_ebd_3 },
            { .name="xxv_pcs_tx_ebd_4", .val=BDMF_xxv_pcs_tx_ebd_4, .parms=set_xxv_pcs_tx_ebd_4 },
            { .name="xxv_pcs_tx_ebd_5", .val=BDMF_xxv_pcs_tx_ebd_5, .parms=set_xxv_pcs_tx_ebd_5 },
            { .name="xxv_pcs_tx_ebd_6", .val=BDMF_xxv_pcs_tx_ebd_6, .parms=set_xxv_pcs_tx_ebd_6 },
            { .name="xxv_pcs_tx_ebd_7", .val=BDMF_xxv_pcs_tx_ebd_7, .parms=set_xxv_pcs_tx_ebd_7 },
            { .name="xxv_pcs_tx_ebd_8", .val=BDMF_xxv_pcs_tx_ebd_8, .parms=set_xxv_pcs_tx_ebd_8 },
            { .name="xxv_pcs_tx_ebd_9", .val=BDMF_xxv_pcs_tx_ebd_9, .parms=set_xxv_pcs_tx_ebd_9 },
            { .name="xxv_pcs_tx_ibi_1", .val=BDMF_xxv_pcs_tx_ibi_1, .parms=set_xxv_pcs_tx_ibi_1 },
            { .name="xxv_pcs_tx_ibi_2", .val=BDMF_xxv_pcs_tx_ibi_2, .parms=set_xxv_pcs_tx_ibi_2 },
            { .name="xxv_pcs_tx_ibi_3", .val=BDMF_xxv_pcs_tx_ibi_3, .parms=set_xxv_pcs_tx_ibi_3 },
            { .name="xxv_pcs_tx_ibi_4", .val=BDMF_xxv_pcs_tx_ibi_4, .parms=set_xxv_pcs_tx_ibi_4 },
            { .name="xxv_pcs_tx_ibi_5", .val=BDMF_xxv_pcs_tx_ibi_5, .parms=set_xxv_pcs_tx_ibi_5 },
            { .name="xxv_pcs_tx_ibi_6", .val=BDMF_xxv_pcs_tx_ibi_6, .parms=set_xxv_pcs_tx_ibi_6 },
            { .name="xxv_pcs_tx_ibi_7", .val=BDMF_xxv_pcs_tx_ibi_7, .parms=set_xxv_pcs_tx_ibi_7 },
            { .name="xxv_pcs_tx_ibi_8", .val=BDMF_xxv_pcs_tx_ibi_8, .parms=set_xxv_pcs_tx_ibi_8 },
            { .name="xxv_pcs_tx_ibi_9", .val=BDMF_xxv_pcs_tx_ibi_9, .parms=set_xxv_pcs_tx_ibi_9 },
            { .name="xxv_pcs_tx_marker_1", .val=BDMF_xxv_pcs_tx_marker_1, .parms=set_xxv_pcs_tx_marker_1 },
            { .name="xxv_pcs_tx_marker_2", .val=BDMF_xxv_pcs_tx_marker_2, .parms=set_xxv_pcs_tx_marker_2 },
            { .name="xxv_pcs_tx_marker_3", .val=BDMF_xxv_pcs_tx_marker_3, .parms=set_xxv_pcs_tx_marker_3 },
            { .name="xxv_pcs_tx_marker_4", .val=BDMF_xxv_pcs_tx_marker_4, .parms=set_xxv_pcs_tx_marker_4 },
            { .name="xxv_pcs_tx_marker_5", .val=BDMF_xxv_pcs_tx_marker_5, .parms=set_xxv_pcs_tx_marker_5 },
            { .name="xxv_pcs_tx_marker_6", .val=BDMF_xxv_pcs_tx_marker_6, .parms=set_xxv_pcs_tx_marker_6 },
            { .name="xxv_pcs_tx_marker_7", .val=BDMF_xxv_pcs_tx_marker_7, .parms=set_xxv_pcs_tx_marker_7 },
            { .name="xxv_pcs_tx_marker_8", .val=BDMF_xxv_pcs_tx_marker_8, .parms=set_xxv_pcs_tx_marker_8 },
            { .name="xxv_pcs_tx_marker_9", .val=BDMF_xxv_pcs_tx_marker_9, .parms=set_xxv_pcs_tx_marker_9 },
            { .name="xxv_ldpc_ctl", .val=BDMF_xxv_ldpc_ctl, .parms=set_xxv_ldpc_ctl },
            { .name="xxv_pcs_spare_0", .val=BDMF_xxv_pcs_spare_0, .parms=set_xxv_pcs_spare_0 },
            { .name="xxv_pcs_spare_1", .val=BDMF_xxv_pcs_spare_1, .parms=set_xxv_pcs_spare_1 },
            { .name="xxv_pcs_rx_sdb_cnt", .val=BDMF_xxv_pcs_rx_sdb_cnt, .parms=set_xxv_pcs_rx_sdb_cnt },
            { .name="xxv_pcs_rx_edb_cnt", .val=BDMF_xxv_pcs_rx_edb_cnt, .parms=set_xxv_pcs_rx_edb_cnt },
            { .name="xxv_pcs_rx_frmr_cnt", .val=BDMF_xxv_pcs_rx_frmr_cnt, .parms=set_xxv_pcs_rx_frmr_cnt },
            { .name="xxv_pcs_rx_fec_cnt", .val=BDMF_xxv_pcs_rx_fec_cnt, .parms=set_xxv_pcs_rx_fec_cnt },
            { .name="xxv_pcs_tx_lls_ctrl", .val=BDMF_xxv_pcs_tx_lls_ctrl, .parms=set_xxv_pcs_tx_lls_ctrl },
            { .name="xxv_pcs_tx_lls_data0", .val=BDMF_xxv_pcs_tx_lls_data0, .parms=set_xxv_pcs_tx_lls_data0 },
            { .name="xxv_pcs_tx_lls_data1", .val=BDMF_xxv_pcs_tx_lls_data1, .parms=set_xxv_pcs_tx_lls_data1 },
            { .name="xxv_pcs_tx_lls_rate", .val=BDMF_xxv_pcs_tx_lls_rate, .parms=set_xxv_pcs_tx_lls_rate },
            { .name="xxv_pcs_tx_lls_offset_low", .val=BDMF_xxv_pcs_tx_lls_offset_low, .parms=set_xxv_pcs_tx_lls_offset_low },
            { .name="xxv_pcs_tx_lls_offset_high", .val=BDMF_xxv_pcs_tx_lls_offset_high, .parms=set_xxv_pcs_tx_lls_offset_high },
            { .name="xxv_pcs_rx_lls_ctrl", .val=BDMF_xxv_pcs_rx_lls_ctrl, .parms=set_xxv_pcs_rx_lls_ctrl },
            { .name="xxv_pcs_tx_test_gen_ctl", .val=BDMF_xxv_pcs_tx_test_gen_ctl, .parms=set_xxv_pcs_tx_test_gen_ctl },
            { .name="xxv_pcs_tx_test_gen_sh", .val=BDMF_xxv_pcs_tx_test_gen_sh, .parms=set_xxv_pcs_tx_test_gen_sh },
            { .name="xxv_pcs_tx_test_gen_seed_low", .val=BDMF_xxv_pcs_tx_test_gen_seed_low, .parms=set_xxv_pcs_tx_test_gen_seed_low },
            { .name="xxv_pcs_tx_test_gen_seed_high", .val=BDMF_xxv_pcs_tx_test_gen_seed_high, .parms=set_xxv_pcs_tx_test_gen_seed_high },
            { .name="xxv_pcs_tx_test_gen_data_low", .val=BDMF_xxv_pcs_tx_test_gen_data_low, .parms=set_xxv_pcs_tx_test_gen_data_low },
            { .name="xxv_pcs_tx_test_gen_data_high", .val=BDMF_xxv_pcs_tx_test_gen_data_high, .parms=set_xxv_pcs_tx_test_gen_data_high },
            { .name="xxv_pcs_rx_test_ctl", .val=BDMF_xxv_pcs_rx_test_ctl, .parms=set_xxv_pcs_rx_test_ctl },
            { .name="xxv_pcs_rx_psudo_err_cnt", .val=BDMF_xxv_pcs_rx_psudo_err_cnt, .parms=set_xxv_pcs_rx_psudo_err_cnt },
            { .name="xxv_pcs_rx_test_psudo_pat_sh", .val=BDMF_xxv_pcs_rx_test_psudo_pat_sh, .parms=set_xxv_pcs_rx_test_psudo_pat_sh },
            { .name="xxv_pcs_rx_test_psudo_pat1_low", .val=BDMF_xxv_pcs_rx_test_psudo_pat1_low, .parms=set_xxv_pcs_rx_test_psudo_pat1_low },
            { .name="xxv_pcs_rx_test_psudo_pat1_high", .val=BDMF_xxv_pcs_rx_test_psudo_pat1_high, .parms=set_xxv_pcs_rx_test_psudo_pat1_high },
            { .name="xxv_pcs_rx_test_psudo_pat2_low", .val=BDMF_xxv_pcs_rx_test_psudo_pat2_low, .parms=set_xxv_pcs_rx_test_psudo_pat2_low },
            { .name="xxv_pcs_rx_test_psudo_pat2_high", .val=BDMF_xxv_pcs_rx_test_psudo_pat2_high, .parms=set_xxv_pcs_rx_test_psudo_pat2_high },
            { .name="xxv_pcs_err0_inject_cnt", .val=BDMF_xxv_pcs_err0_inject_cnt, .parms=set_xxv_pcs_err0_inject_cnt },
            { .name="xxv_pcs_err1_inject_cnt", .val=BDMF_xxv_pcs_err1_inject_cnt, .parms=set_xxv_pcs_err1_inject_cnt },
            { .name="xxv_pcs_rx_bm_frmr_rogue_onu_detect", .val=BDMF_xxv_pcs_rx_bm_frmr_rogue_onu_detect, .parms=set_xxv_pcs_rx_bm_frmr_rogue_onu_detect },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "set", "set", bcm_wan_pcs0_cli_set,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_cmd_parm_t set_default[]={
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="xxv_pcs_soft_reset", .val=BDMF_xxv_pcs_soft_reset, .parms=set_default },
            { .name="xxv_pcs_rx_int", .val=BDMF_xxv_pcs_rx_int, .parms=set_default },
            { .name="xxv_pcs_rx_int_mask", .val=BDMF_xxv_pcs_rx_int_mask, .parms=set_default },
            { .name="xxv_pcs_rx_common_frmr_ctrl", .val=BDMF_xxv_pcs_rx_common_frmr_ctrl, .parms=set_default },
            { .name="xxv_pcs_rx_bm_frmr_ctrl", .val=BDMF_xxv_pcs_rx_bm_frmr_ctrl, .parms=set_default },
            { .name="xxv_pcs_rx_bm_frmr_burst_timers", .val=BDMF_xxv_pcs_rx_bm_frmr_burst_timers, .parms=set_default },
            { .name="xxv_pcs_rx_cm_frmr_ctrl", .val=BDMF_xxv_pcs_rx_cm_frmr_ctrl, .parms=set_default },
            { .name="xxv_pcs_rx_cwb_ctrl", .val=BDMF_xxv_pcs_rx_cwb_ctrl, .parms=set_default },
            { .name="xxv_pcs_rx_dscram_ctl", .val=BDMF_xxv_pcs_rx_dscram_ctl, .parms=set_default },
            { .name="xxv_pcs_rx_dscram_seed_0", .val=BDMF_xxv_pcs_rx_dscram_seed_0, .parms=set_default },
            { .name="xxv_pcs_rx_dscram_seed_1", .val=BDMF_xxv_pcs_rx_dscram_seed_1, .parms=set_default },
            { .name="xxv_pcs_rx_xcode_ctrl", .val=BDMF_xxv_pcs_rx_xcode_ctrl, .parms=set_default },
            { .name="xxv_pcs_rx_64b66b_start_cnt", .val=BDMF_xxv_pcs_rx_64b66b_start_cnt, .parms=set_default },
            { .name="xxv_pcs_rx_64b66b_dec_err_cnt", .val=BDMF_xxv_pcs_rx_64b66b_dec_err_cnt, .parms=set_default },
            { .name="xxv_pcs_rx_64b66b_stop_cnt", .val=BDMF_xxv_pcs_rx_64b66b_stop_cnt, .parms=set_default },
            { .name="xxv_pcs_rx_ae_pcs_ctl", .val=BDMF_xxv_pcs_rx_ae_pcs_ctl, .parms=set_default },
            { .name="xxv_pcs_rx_ae_sync_ctl", .val=BDMF_xxv_pcs_rx_ae_sync_ctl, .parms=set_default },
            { .name="xxv_pcs_rx_ae_sync_status", .val=BDMF_xxv_pcs_rx_ae_sync_status, .parms=set_default },
            { .name="xxv_pcs_rx_ae_fec_sym_alarm", .val=BDMF_xxv_pcs_rx_ae_fec_sym_alarm, .parms=set_default },
            { .name="xxv_pcs_rx_ae_fec_sym_err", .val=BDMF_xxv_pcs_rx_ae_fec_sym_err, .parms=set_default },
            { .name="xxv_pcs_rx_ae_fec_bit_err", .val=BDMF_xxv_pcs_rx_ae_fec_bit_err, .parms=set_default },
            { .name="xxv_pcs_rx_ae_fec_unc_err", .val=BDMF_xxv_pcs_rx_ae_fec_unc_err, .parms=set_default },
            { .name="xxv_pcs_rx_ae_fec_cor_err", .val=BDMF_xxv_pcs_rx_ae_fec_cor_err, .parms=set_default },
            { .name="xxv_pcs_rx_ae_decode_chk", .val=BDMF_xxv_pcs_rx_ae_decode_chk, .parms=set_default },
            { .name="xxv_pcs_rx_ae_interupt", .val=BDMF_xxv_pcs_rx_ae_interupt, .parms=set_default },
            { .name="xxv_pcs_rx_ae_int_mask", .val=BDMF_xxv_pcs_rx_ae_int_mask, .parms=set_default },
            { .name="xxv_pcs_tx_interupt", .val=BDMF_xxv_pcs_tx_interupt, .parms=set_default },
            { .name="xxv_pcs_tx_int_mask", .val=BDMF_xxv_pcs_tx_int_mask, .parms=set_default },
            { .name="xxv_pcs_tx_ctl", .val=BDMF_xxv_pcs_tx_ctl, .parms=set_default },
            { .name="xxv_pcs_tx_ctl_2", .val=BDMF_xxv_pcs_tx_ctl_2, .parms=set_default },
            { .name="xxv_pcs_tx_frame", .val=BDMF_xxv_pcs_tx_frame, .parms=set_default },
            { .name="xxv_pcs_tx_laser_delay", .val=BDMF_xxv_pcs_tx_laser_delay, .parms=set_default },
            { .name="xxv_pcs_tx_ber_inject_1", .val=BDMF_xxv_pcs_tx_ber_inject_1, .parms=set_default },
            { .name="xxv_pcs_tx_ber_inject_2", .val=BDMF_xxv_pcs_tx_ber_inject_2, .parms=set_default },
            { .name="xxv_pcs_tx_ber_inject_3", .val=BDMF_xxv_pcs_tx_ber_inject_3, .parms=set_default },
            { .name="xxv_pcs_tx_ber_inject_4", .val=BDMF_xxv_pcs_tx_ber_inject_4, .parms=set_default },
            { .name="xxv_pcs_tx_sync_cnt", .val=BDMF_xxv_pcs_tx_sync_cnt, .parms=set_default },
            { .name="xxv_pcs_tx_bd_cnt", .val=BDMF_xxv_pcs_tx_bd_cnt, .parms=set_default },
            { .name="xxv_pcs_tx_sp1_1", .val=BDMF_xxv_pcs_tx_sp1_1, .parms=set_default },
            { .name="xxv_pcs_tx_sp1_2", .val=BDMF_xxv_pcs_tx_sp1_2, .parms=set_default },
            { .name="xxv_pcs_tx_sp1_3", .val=BDMF_xxv_pcs_tx_sp1_3, .parms=set_default },
            { .name="xxv_pcs_tx_sp1_4", .val=BDMF_xxv_pcs_tx_sp1_4, .parms=set_default },
            { .name="xxv_pcs_tx_sp1_5", .val=BDMF_xxv_pcs_tx_sp1_5, .parms=set_default },
            { .name="xxv_pcs_tx_sp1_6", .val=BDMF_xxv_pcs_tx_sp1_6, .parms=set_default },
            { .name="xxv_pcs_tx_sp1_7", .val=BDMF_xxv_pcs_tx_sp1_7, .parms=set_default },
            { .name="xxv_pcs_tx_sp1_8", .val=BDMF_xxv_pcs_tx_sp1_8, .parms=set_default },
            { .name="xxv_pcs_tx_sp1_9", .val=BDMF_xxv_pcs_tx_sp1_9, .parms=set_default },
            { .name="xxv_pcs_tx_sp2_1", .val=BDMF_xxv_pcs_tx_sp2_1, .parms=set_default },
            { .name="xxv_pcs_tx_sp2_2", .val=BDMF_xxv_pcs_tx_sp2_2, .parms=set_default },
            { .name="xxv_pcs_tx_sp2_3", .val=BDMF_xxv_pcs_tx_sp2_3, .parms=set_default },
            { .name="xxv_pcs_tx_sp2_4", .val=BDMF_xxv_pcs_tx_sp2_4, .parms=set_default },
            { .name="xxv_pcs_tx_sp2_5", .val=BDMF_xxv_pcs_tx_sp2_5, .parms=set_default },
            { .name="xxv_pcs_tx_sp2_6", .val=BDMF_xxv_pcs_tx_sp2_6, .parms=set_default },
            { .name="xxv_pcs_tx_sp2_7", .val=BDMF_xxv_pcs_tx_sp2_7, .parms=set_default },
            { .name="xxv_pcs_tx_sp2_8", .val=BDMF_xxv_pcs_tx_sp2_8, .parms=set_default },
            { .name="xxv_pcs_tx_sp2_9", .val=BDMF_xxv_pcs_tx_sp2_9, .parms=set_default },
            { .name="xxv_pcs_tx_bd_1", .val=BDMF_xxv_pcs_tx_bd_1, .parms=set_default },
            { .name="xxv_pcs_tx_bd_2", .val=BDMF_xxv_pcs_tx_bd_2, .parms=set_default },
            { .name="xxv_pcs_tx_bd_3", .val=BDMF_xxv_pcs_tx_bd_3, .parms=set_default },
            { .name="xxv_pcs_tx_bd_4", .val=BDMF_xxv_pcs_tx_bd_4, .parms=set_default },
            { .name="xxv_pcs_tx_bd_5", .val=BDMF_xxv_pcs_tx_bd_5, .parms=set_default },
            { .name="xxv_pcs_tx_bd_6", .val=BDMF_xxv_pcs_tx_bd_6, .parms=set_default },
            { .name="xxv_pcs_tx_bd_7", .val=BDMF_xxv_pcs_tx_bd_7, .parms=set_default },
            { .name="xxv_pcs_tx_bd_8", .val=BDMF_xxv_pcs_tx_bd_8, .parms=set_default },
            { .name="xxv_pcs_tx_bd_9", .val=BDMF_xxv_pcs_tx_bd_9, .parms=set_default },
            { .name="xxv_pcs_tx_ebd_1", .val=BDMF_xxv_pcs_tx_ebd_1, .parms=set_default },
            { .name="xxv_pcs_tx_ebd_2", .val=BDMF_xxv_pcs_tx_ebd_2, .parms=set_default },
            { .name="xxv_pcs_tx_ebd_3", .val=BDMF_xxv_pcs_tx_ebd_3, .parms=set_default },
            { .name="xxv_pcs_tx_ebd_4", .val=BDMF_xxv_pcs_tx_ebd_4, .parms=set_default },
            { .name="xxv_pcs_tx_ebd_5", .val=BDMF_xxv_pcs_tx_ebd_5, .parms=set_default },
            { .name="xxv_pcs_tx_ebd_6", .val=BDMF_xxv_pcs_tx_ebd_6, .parms=set_default },
            { .name="xxv_pcs_tx_ebd_7", .val=BDMF_xxv_pcs_tx_ebd_7, .parms=set_default },
            { .name="xxv_pcs_tx_ebd_8", .val=BDMF_xxv_pcs_tx_ebd_8, .parms=set_default },
            { .name="xxv_pcs_tx_ebd_9", .val=BDMF_xxv_pcs_tx_ebd_9, .parms=set_default },
            { .name="xxv_pcs_tx_ibi_1", .val=BDMF_xxv_pcs_tx_ibi_1, .parms=set_default },
            { .name="xxv_pcs_tx_ibi_2", .val=BDMF_xxv_pcs_tx_ibi_2, .parms=set_default },
            { .name="xxv_pcs_tx_ibi_3", .val=BDMF_xxv_pcs_tx_ibi_3, .parms=set_default },
            { .name="xxv_pcs_tx_ibi_4", .val=BDMF_xxv_pcs_tx_ibi_4, .parms=set_default },
            { .name="xxv_pcs_tx_ibi_5", .val=BDMF_xxv_pcs_tx_ibi_5, .parms=set_default },
            { .name="xxv_pcs_tx_ibi_6", .val=BDMF_xxv_pcs_tx_ibi_6, .parms=set_default },
            { .name="xxv_pcs_tx_ibi_7", .val=BDMF_xxv_pcs_tx_ibi_7, .parms=set_default },
            { .name="xxv_pcs_tx_ibi_8", .val=BDMF_xxv_pcs_tx_ibi_8, .parms=set_default },
            { .name="xxv_pcs_tx_ibi_9", .val=BDMF_xxv_pcs_tx_ibi_9, .parms=set_default },
            { .name="xxv_pcs_tx_marker_1", .val=BDMF_xxv_pcs_tx_marker_1, .parms=set_default },
            { .name="xxv_pcs_tx_marker_2", .val=BDMF_xxv_pcs_tx_marker_2, .parms=set_default },
            { .name="xxv_pcs_tx_marker_3", .val=BDMF_xxv_pcs_tx_marker_3, .parms=set_default },
            { .name="xxv_pcs_tx_marker_4", .val=BDMF_xxv_pcs_tx_marker_4, .parms=set_default },
            { .name="xxv_pcs_tx_marker_5", .val=BDMF_xxv_pcs_tx_marker_5, .parms=set_default },
            { .name="xxv_pcs_tx_marker_6", .val=BDMF_xxv_pcs_tx_marker_6, .parms=set_default },
            { .name="xxv_pcs_tx_marker_7", .val=BDMF_xxv_pcs_tx_marker_7, .parms=set_default },
            { .name="xxv_pcs_tx_marker_8", .val=BDMF_xxv_pcs_tx_marker_8, .parms=set_default },
            { .name="xxv_pcs_tx_marker_9", .val=BDMF_xxv_pcs_tx_marker_9, .parms=set_default },
            { .name="xxv_ldpc_ctl", .val=BDMF_xxv_ldpc_ctl, .parms=set_default },
            { .name="xxv_pcs_spare_0", .val=BDMF_xxv_pcs_spare_0, .parms=set_default },
            { .name="xxv_pcs_spare_1", .val=BDMF_xxv_pcs_spare_1, .parms=set_default },
            { .name="xxv_pcs_rx_frmr_status", .val=BDMF_xxv_pcs_rx_frmr_status, .parms=set_default },
            { .name="xxv_pcs_rx_sdb_cnt", .val=BDMF_xxv_pcs_rx_sdb_cnt, .parms=set_default },
            { .name="xxv_pcs_rx_edb_cnt", .val=BDMF_xxv_pcs_rx_edb_cnt, .parms=set_default },
            { .name="xxv_pcs_rx_frmr_cnt", .val=BDMF_xxv_pcs_rx_frmr_cnt, .parms=set_default },
            { .name="xxv_pcs_rx_fec_cnt", .val=BDMF_xxv_pcs_rx_fec_cnt, .parms=set_default },
            { .name="xxv_pcs_tx_lls_ctrl", .val=BDMF_xxv_pcs_tx_lls_ctrl, .parms=set_default },
            { .name="xxv_pcs_tx_lls_data0", .val=BDMF_xxv_pcs_tx_lls_data0, .parms=set_default },
            { .name="xxv_pcs_tx_lls_data1", .val=BDMF_xxv_pcs_tx_lls_data1, .parms=set_default },
            { .name="xxv_pcs_tx_lls_rate", .val=BDMF_xxv_pcs_tx_lls_rate, .parms=set_default },
            { .name="xxv_pcs_tx_lls_offset_low", .val=BDMF_xxv_pcs_tx_lls_offset_low, .parms=set_default },
            { .name="xxv_pcs_tx_lls_offset_high", .val=BDMF_xxv_pcs_tx_lls_offset_high, .parms=set_default },
            { .name="xxv_pcs_tx_lls_timestamp", .val=BDMF_xxv_pcs_tx_lls_timestamp, .parms=set_default },
            { .name="xxv_pcs_tx_lls_tx_ts64_low", .val=BDMF_xxv_pcs_tx_lls_tx_ts64_low, .parms=set_default },
            { .name="xxv_pcs_tx_lls_tx_ts64_high", .val=BDMF_xxv_pcs_tx_lls_tx_ts64_high, .parms=set_default },
            { .name="xxv_pcs_tx_lls_rx_ts64_low", .val=BDMF_xxv_pcs_tx_lls_rx_ts64_low, .parms=set_default },
            { .name="xxv_pcs_tx_lls_rx_ts64_high", .val=BDMF_xxv_pcs_tx_lls_rx_ts64_high, .parms=set_default },
            { .name="xxv_pcs_rx_lls_ctrl", .val=BDMF_xxv_pcs_rx_lls_ctrl, .parms=set_default },
            { .name="xxv_pcs_rx_lls_data0", .val=BDMF_xxv_pcs_rx_lls_data0, .parms=set_default },
            { .name="xxv_pcs_rx_lls_data1", .val=BDMF_xxv_pcs_rx_lls_data1, .parms=set_default },
            { .name="xxv_pcs_tx_test_gen_ctl", .val=BDMF_xxv_pcs_tx_test_gen_ctl, .parms=set_default },
            { .name="xxv_pcs_tx_test_gen_sh", .val=BDMF_xxv_pcs_tx_test_gen_sh, .parms=set_default },
            { .name="xxv_pcs_tx_test_gen_seed_low", .val=BDMF_xxv_pcs_tx_test_gen_seed_low, .parms=set_default },
            { .name="xxv_pcs_tx_test_gen_seed_high", .val=BDMF_xxv_pcs_tx_test_gen_seed_high, .parms=set_default },
            { .name="xxv_pcs_tx_test_gen_data_low", .val=BDMF_xxv_pcs_tx_test_gen_data_low, .parms=set_default },
            { .name="xxv_pcs_tx_test_gen_data_high", .val=BDMF_xxv_pcs_tx_test_gen_data_high, .parms=set_default },
            { .name="xxv_pcs_rx_test_ctl", .val=BDMF_xxv_pcs_rx_test_ctl, .parms=set_default },
            { .name="xxv_pcs_rx_psudo_stat", .val=BDMF_xxv_pcs_rx_psudo_stat, .parms=set_default },
            { .name="xxv_pcs_rx_psudo_err_cnt", .val=BDMF_xxv_pcs_rx_psudo_err_cnt, .parms=set_default },
            { .name="xxv_pcs_rx_test_psudo_pat_sh", .val=BDMF_xxv_pcs_rx_test_psudo_pat_sh, .parms=set_default },
            { .name="xxv_pcs_rx_test_psudo_pat1_low", .val=BDMF_xxv_pcs_rx_test_psudo_pat1_low, .parms=set_default },
            { .name="xxv_pcs_rx_test_psudo_pat1_high", .val=BDMF_xxv_pcs_rx_test_psudo_pat1_high, .parms=set_default },
            { .name="xxv_pcs_rx_test_psudo_pat2_low", .val=BDMF_xxv_pcs_rx_test_psudo_pat2_low, .parms=set_default },
            { .name="xxv_pcs_rx_test_psudo_pat2_high", .val=BDMF_xxv_pcs_rx_test_psudo_pat2_high, .parms=set_default },
            { .name="xxv_pcs_err0_inject_cnt", .val=BDMF_xxv_pcs_err0_inject_cnt, .parms=set_default },
            { .name="xxv_pcs_err1_inject_cnt", .val=BDMF_xxv_pcs_err1_inject_cnt, .parms=set_default },
            { .name="xxv_pcs_rx_bm_frmr_rogue_onu_detect", .val=BDMF_xxv_pcs_rx_bm_frmr_rogue_onu_detect, .parms=set_default },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "get", "get", bcm_wan_pcs0_cli_get,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_test_method[] = {
            { .name="low" , .val=bdmf_test_method_low },
            { .name="mid" , .val=bdmf_test_method_mid },
            { .name="high" , .val=bdmf_test_method_high },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "test", "test", bcm_wan_pcs0_cli_test,
            BDMFMON_MAKE_PARM_ENUM("method", "low: 0000, mid: 1000, high: 1111", enum_table_test_method, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_address[] = {
            { .name="XXV_PCS_SOFT_RESET" , .val=bdmf_address_xxv_pcs_soft_reset },
            { .name="XXV_PCS_RX_INT" , .val=bdmf_address_xxv_pcs_rx_int },
            { .name="XXV_PCS_RX_INT_MASK" , .val=bdmf_address_xxv_pcs_rx_int_mask },
            { .name="XXV_PCS_RX_COMMON_FRMR_CTRL" , .val=bdmf_address_xxv_pcs_rx_common_frmr_ctrl },
            { .name="XXV_PCS_RX_BM_FRMR_CTRL" , .val=bdmf_address_xxv_pcs_rx_bm_frmr_ctrl },
            { .name="XXV_PCS_RX_BM_FRMR_BURST_TIMERS" , .val=bdmf_address_xxv_pcs_rx_bm_frmr_burst_timers },
            { .name="XXV_PCS_RX_CM_FRMR_CTRL" , .val=bdmf_address_xxv_pcs_rx_cm_frmr_ctrl },
            { .name="XXV_PCS_RX_CWB_CTRL" , .val=bdmf_address_xxv_pcs_rx_cwb_ctrl },
            { .name="XXV_PCS_RX_DSCRAM_CTL" , .val=bdmf_address_xxv_pcs_rx_dscram_ctl },
            { .name="XXV_PCS_RX_DSCRAM_SEED_0" , .val=bdmf_address_xxv_pcs_rx_dscram_seed_0 },
            { .name="XXV_PCS_RX_DSCRAM_SEED_1" , .val=bdmf_address_xxv_pcs_rx_dscram_seed_1 },
            { .name="XXV_PCS_RX_XCODE_CTRL" , .val=bdmf_address_xxv_pcs_rx_xcode_ctrl },
            { .name="XXV_PCS_RX_64B66B_START_CNT" , .val=bdmf_address_xxv_pcs_rx_64b66b_start_cnt },
            { .name="XXV_PCS_RX_64B66B_DEC_ERR_CNT" , .val=bdmf_address_xxv_pcs_rx_64b66b_dec_err_cnt },
            { .name="XXV_PCS_RX_64B66B_STOP_CNT" , .val=bdmf_address_xxv_pcs_rx_64b66b_stop_cnt },
            { .name="XXV_PCS_RX_AE_PCS_CTL" , .val=bdmf_address_xxv_pcs_rx_ae_pcs_ctl },
            { .name="XXV_PCS_RX_AE_SYNC_CTL" , .val=bdmf_address_xxv_pcs_rx_ae_sync_ctl },
            { .name="XXV_PCS_RX_AE_SYNC_STATUS" , .val=bdmf_address_xxv_pcs_rx_ae_sync_status },
            { .name="XXV_PCS_RX_AE_FEC_SYM_ALARM" , .val=bdmf_address_xxv_pcs_rx_ae_fec_sym_alarm },
            { .name="XXV_PCS_RX_AE_FEC_SYM_ERR" , .val=bdmf_address_xxv_pcs_rx_ae_fec_sym_err },
            { .name="XXV_PCS_RX_AE_FEC_BIT_ERR" , .val=bdmf_address_xxv_pcs_rx_ae_fec_bit_err },
            { .name="XXV_PCS_RX_AE_FEC_UNC_ERR" , .val=bdmf_address_xxv_pcs_rx_ae_fec_unc_err },
            { .name="XXV_PCS_RX_AE_FEC_COR_ERR" , .val=bdmf_address_xxv_pcs_rx_ae_fec_cor_err },
            { .name="XXV_PCS_RX_AE_DECODE_CHK" , .val=bdmf_address_xxv_pcs_rx_ae_decode_chk },
            { .name="XXV_PCS_RX_AE_INTERUPT" , .val=bdmf_address_xxv_pcs_rx_ae_interupt },
            { .name="XXV_PCS_RX_AE_INT_MASK" , .val=bdmf_address_xxv_pcs_rx_ae_int_mask },
            { .name="XXV_PCS_TX_INTERUPT" , .val=bdmf_address_xxv_pcs_tx_interupt },
            { .name="XXV_PCS_TX_INT_MASK" , .val=bdmf_address_xxv_pcs_tx_int_mask },
            { .name="XXV_PCS_TX_CTL" , .val=bdmf_address_xxv_pcs_tx_ctl },
            { .name="XXV_PCS_TX_CTL_2" , .val=bdmf_address_xxv_pcs_tx_ctl_2 },
            { .name="XXV_PCS_TX_FRAME" , .val=bdmf_address_xxv_pcs_tx_frame },
            { .name="XXV_PCS_TX_LASER_DELAY" , .val=bdmf_address_xxv_pcs_tx_laser_delay },
            { .name="XXV_PCS_TX_BER_INJECT_1" , .val=bdmf_address_xxv_pcs_tx_ber_inject_1 },
            { .name="XXV_PCS_TX_BER_INJECT_2" , .val=bdmf_address_xxv_pcs_tx_ber_inject_2 },
            { .name="XXV_PCS_TX_BER_INJECT_3" , .val=bdmf_address_xxv_pcs_tx_ber_inject_3 },
            { .name="XXV_PCS_TX_BER_INJECT_4" , .val=bdmf_address_xxv_pcs_tx_ber_inject_4 },
            { .name="XXV_PCS_TX_SYNC_CNT" , .val=bdmf_address_xxv_pcs_tx_sync_cnt },
            { .name="XXV_PCS_TX_BD_CNT" , .val=bdmf_address_xxv_pcs_tx_bd_cnt },
            { .name="XXV_PCS_TX_SP1_1" , .val=bdmf_address_xxv_pcs_tx_sp1_1 },
            { .name="XXV_PCS_TX_SP1_2" , .val=bdmf_address_xxv_pcs_tx_sp1_2 },
            { .name="XXV_PCS_TX_SP1_3" , .val=bdmf_address_xxv_pcs_tx_sp1_3 },
            { .name="XXV_PCS_TX_SP1_4" , .val=bdmf_address_xxv_pcs_tx_sp1_4 },
            { .name="XXV_PCS_TX_SP1_5" , .val=bdmf_address_xxv_pcs_tx_sp1_5 },
            { .name="XXV_PCS_TX_SP1_6" , .val=bdmf_address_xxv_pcs_tx_sp1_6 },
            { .name="XXV_PCS_TX_SP1_7" , .val=bdmf_address_xxv_pcs_tx_sp1_7 },
            { .name="XXV_PCS_TX_SP1_8" , .val=bdmf_address_xxv_pcs_tx_sp1_8 },
            { .name="XXV_PCS_TX_SP1_9" , .val=bdmf_address_xxv_pcs_tx_sp1_9 },
            { .name="XXV_PCS_TX_SP2_1" , .val=bdmf_address_xxv_pcs_tx_sp2_1 },
            { .name="XXV_PCS_TX_SP2_2" , .val=bdmf_address_xxv_pcs_tx_sp2_2 },
            { .name="XXV_PCS_TX_SP2_3" , .val=bdmf_address_xxv_pcs_tx_sp2_3 },
            { .name="XXV_PCS_TX_SP2_4" , .val=bdmf_address_xxv_pcs_tx_sp2_4 },
            { .name="XXV_PCS_TX_SP2_5" , .val=bdmf_address_xxv_pcs_tx_sp2_5 },
            { .name="XXV_PCS_TX_SP2_6" , .val=bdmf_address_xxv_pcs_tx_sp2_6 },
            { .name="XXV_PCS_TX_SP2_7" , .val=bdmf_address_xxv_pcs_tx_sp2_7 },
            { .name="XXV_PCS_TX_SP2_8" , .val=bdmf_address_xxv_pcs_tx_sp2_8 },
            { .name="XXV_PCS_TX_SP2_9" , .val=bdmf_address_xxv_pcs_tx_sp2_9 },
            { .name="XXV_PCS_TX_BD_1" , .val=bdmf_address_xxv_pcs_tx_bd_1 },
            { .name="XXV_PCS_TX_BD_2" , .val=bdmf_address_xxv_pcs_tx_bd_2 },
            { .name="XXV_PCS_TX_BD_3" , .val=bdmf_address_xxv_pcs_tx_bd_3 },
            { .name="XXV_PCS_TX_BD_4" , .val=bdmf_address_xxv_pcs_tx_bd_4 },
            { .name="XXV_PCS_TX_BD_5" , .val=bdmf_address_xxv_pcs_tx_bd_5 },
            { .name="XXV_PCS_TX_BD_6" , .val=bdmf_address_xxv_pcs_tx_bd_6 },
            { .name="XXV_PCS_TX_BD_7" , .val=bdmf_address_xxv_pcs_tx_bd_7 },
            { .name="XXV_PCS_TX_BD_8" , .val=bdmf_address_xxv_pcs_tx_bd_8 },
            { .name="XXV_PCS_TX_BD_9" , .val=bdmf_address_xxv_pcs_tx_bd_9 },
            { .name="XXV_PCS_TX_EBD_1" , .val=bdmf_address_xxv_pcs_tx_ebd_1 },
            { .name="XXV_PCS_TX_EBD_2" , .val=bdmf_address_xxv_pcs_tx_ebd_2 },
            { .name="XXV_PCS_TX_EBD_3" , .val=bdmf_address_xxv_pcs_tx_ebd_3 },
            { .name="XXV_PCS_TX_EBD_4" , .val=bdmf_address_xxv_pcs_tx_ebd_4 },
            { .name="XXV_PCS_TX_EBD_5" , .val=bdmf_address_xxv_pcs_tx_ebd_5 },
            { .name="XXV_PCS_TX_EBD_6" , .val=bdmf_address_xxv_pcs_tx_ebd_6 },
            { .name="XXV_PCS_TX_EBD_7" , .val=bdmf_address_xxv_pcs_tx_ebd_7 },
            { .name="XXV_PCS_TX_EBD_8" , .val=bdmf_address_xxv_pcs_tx_ebd_8 },
            { .name="XXV_PCS_TX_EBD_9" , .val=bdmf_address_xxv_pcs_tx_ebd_9 },
            { .name="XXV_PCS_TX_IBI_1" , .val=bdmf_address_xxv_pcs_tx_ibi_1 },
            { .name="XXV_PCS_TX_IBI_2" , .val=bdmf_address_xxv_pcs_tx_ibi_2 },
            { .name="XXV_PCS_TX_IBI_3" , .val=bdmf_address_xxv_pcs_tx_ibi_3 },
            { .name="XXV_PCS_TX_IBI_4" , .val=bdmf_address_xxv_pcs_tx_ibi_4 },
            { .name="XXV_PCS_TX_IBI_5" , .val=bdmf_address_xxv_pcs_tx_ibi_5 },
            { .name="XXV_PCS_TX_IBI_6" , .val=bdmf_address_xxv_pcs_tx_ibi_6 },
            { .name="XXV_PCS_TX_IBI_7" , .val=bdmf_address_xxv_pcs_tx_ibi_7 },
            { .name="XXV_PCS_TX_IBI_8" , .val=bdmf_address_xxv_pcs_tx_ibi_8 },
            { .name="XXV_PCS_TX_IBI_9" , .val=bdmf_address_xxv_pcs_tx_ibi_9 },
            { .name="XXV_PCS_TX_MARKER_1" , .val=bdmf_address_xxv_pcs_tx_marker_1 },
            { .name="XXV_PCS_TX_MARKER_2" , .val=bdmf_address_xxv_pcs_tx_marker_2 },
            { .name="XXV_PCS_TX_MARKER_3" , .val=bdmf_address_xxv_pcs_tx_marker_3 },
            { .name="XXV_PCS_TX_MARKER_4" , .val=bdmf_address_xxv_pcs_tx_marker_4 },
            { .name="XXV_PCS_TX_MARKER_5" , .val=bdmf_address_xxv_pcs_tx_marker_5 },
            { .name="XXV_PCS_TX_MARKER_6" , .val=bdmf_address_xxv_pcs_tx_marker_6 },
            { .name="XXV_PCS_TX_MARKER_7" , .val=bdmf_address_xxv_pcs_tx_marker_7 },
            { .name="XXV_PCS_TX_MARKER_8" , .val=bdmf_address_xxv_pcs_tx_marker_8 },
            { .name="XXV_PCS_TX_MARKER_9" , .val=bdmf_address_xxv_pcs_tx_marker_9 },
            { .name="XXV_LDPC_CTL" , .val=bdmf_address_xxv_ldpc_ctl },
            { .name="XXV_PCS_SPARE_0" , .val=bdmf_address_xxv_pcs_spare_0 },
            { .name="XXV_PCS_SPARE_1" , .val=bdmf_address_xxv_pcs_spare_1 },
            { .name="XXV_PCS_RX_FRMR_STATUS" , .val=bdmf_address_xxv_pcs_rx_frmr_status },
            { .name="XXV_PCS_RX_SDB_CNT" , .val=bdmf_address_xxv_pcs_rx_sdb_cnt },
            { .name="XXV_PCS_RX_EDB_CNT" , .val=bdmf_address_xxv_pcs_rx_edb_cnt },
            { .name="XXV_PCS_RX_FRMR_CNT" , .val=bdmf_address_xxv_pcs_rx_frmr_cnt },
            { .name="XXV_PCS_RX_FEC_CNT" , .val=bdmf_address_xxv_pcs_rx_fec_cnt },
            { .name="XXV_PCS_TX_LLS_CTRL" , .val=bdmf_address_xxv_pcs_tx_lls_ctrl },
            { .name="XXV_PCS_TX_LLS_DATA0" , .val=bdmf_address_xxv_pcs_tx_lls_data0 },
            { .name="XXV_PCS_TX_LLS_DATA1" , .val=bdmf_address_xxv_pcs_tx_lls_data1 },
            { .name="XXV_PCS_TX_LLS_RATE" , .val=bdmf_address_xxv_pcs_tx_lls_rate },
            { .name="XXV_PCS_TX_LLS_OFFSET_LOW" , .val=bdmf_address_xxv_pcs_tx_lls_offset_low },
            { .name="XXV_PCS_TX_LLS_OFFSET_HIGH" , .val=bdmf_address_xxv_pcs_tx_lls_offset_high },
            { .name="XXV_PCS_TX_LLS_TIMESTAMP" , .val=bdmf_address_xxv_pcs_tx_lls_timestamp },
            { .name="XXV_PCS_TX_LLS_TX_TS64_LOW" , .val=bdmf_address_xxv_pcs_tx_lls_tx_ts64_low },
            { .name="XXV_PCS_TX_LLS_TX_TS64_HIGH" , .val=bdmf_address_xxv_pcs_tx_lls_tx_ts64_high },
            { .name="XXV_PCS_TX_LLS_RX_TS64_LOW" , .val=bdmf_address_xxv_pcs_tx_lls_rx_ts64_low },
            { .name="XXV_PCS_TX_LLS_RX_TS64_HIGH" , .val=bdmf_address_xxv_pcs_tx_lls_rx_ts64_high },
            { .name="XXV_PCS_RX_LLS_CTRL" , .val=bdmf_address_xxv_pcs_rx_lls_ctrl },
            { .name="XXV_PCS_RX_LLS_DATA0" , .val=bdmf_address_xxv_pcs_rx_lls_data0 },
            { .name="XXV_PCS_RX_LLS_DATA1" , .val=bdmf_address_xxv_pcs_rx_lls_data1 },
            { .name="XXV_PCS_TX_TEST_GEN_CTL" , .val=bdmf_address_xxv_pcs_tx_test_gen_ctl },
            { .name="XXV_PCS_TX_TEST_GEN_SH" , .val=bdmf_address_xxv_pcs_tx_test_gen_sh },
            { .name="XXV_PCS_TX_TEST_GEN_SEED_LOW" , .val=bdmf_address_xxv_pcs_tx_test_gen_seed_low },
            { .name="XXV_PCS_TX_TEST_GEN_SEED_HIGH" , .val=bdmf_address_xxv_pcs_tx_test_gen_seed_high },
            { .name="XXV_PCS_TX_TEST_GEN_DATA_LOW" , .val=bdmf_address_xxv_pcs_tx_test_gen_data_low },
            { .name="XXV_PCS_TX_TEST_GEN_DATA_HIGH" , .val=bdmf_address_xxv_pcs_tx_test_gen_data_high },
            { .name="XXV_PCS_RX_TEST_CTL" , .val=bdmf_address_xxv_pcs_rx_test_ctl },
            { .name="XXV_PCS_RX_PSUDO_STAT" , .val=bdmf_address_xxv_pcs_rx_psudo_stat },
            { .name="XXV_PCS_RX_PSUDO_ERR_CNT" , .val=bdmf_address_xxv_pcs_rx_psudo_err_cnt },
            { .name="XXV_PCS_RX_TEST_PSUDO_PAT_SH" , .val=bdmf_address_xxv_pcs_rx_test_psudo_pat_sh },
            { .name="XXV_PCS_RX_TEST_PSUDO_PAT1_LOW" , .val=bdmf_address_xxv_pcs_rx_test_psudo_pat1_low },
            { .name="XXV_PCS_RX_TEST_PSUDO_PAT1_HIGH" , .val=bdmf_address_xxv_pcs_rx_test_psudo_pat1_high },
            { .name="XXV_PCS_RX_TEST_PSUDO_PAT2_LOW" , .val=bdmf_address_xxv_pcs_rx_test_psudo_pat2_low },
            { .name="XXV_PCS_RX_TEST_PSUDO_PAT2_HIGH" , .val=bdmf_address_xxv_pcs_rx_test_psudo_pat2_high },
            { .name="XXV_PCS_ERR0_INJECT_CNT" , .val=bdmf_address_xxv_pcs_err0_inject_cnt },
            { .name="XXV_PCS_ERR1_INJECT_CNT" , .val=bdmf_address_xxv_pcs_err1_inject_cnt },
            { .name="XXV_PCS_RX_BM_FRMR_ROGUE_ONU_DETECT" , .val=bdmf_address_xxv_pcs_rx_bm_frmr_rogue_onu_detect },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "address", "address", bcm_wan_pcs0_cli_address,
            BDMFMON_MAKE_PARM_ENUM("method", "method", enum_table_address, 0),
            BDMFMON_MAKE_PARM("index2", "onu_id/alloc_id/port_id/etc...", BDMFMON_PARM_NUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    }
    return dir;
}
#endif /* USE_BDMF_SHELL */

