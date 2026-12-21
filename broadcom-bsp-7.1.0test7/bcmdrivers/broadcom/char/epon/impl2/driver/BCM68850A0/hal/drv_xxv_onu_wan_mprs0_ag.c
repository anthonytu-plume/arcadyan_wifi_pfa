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
#include "drv_xxv_onu_wan_mprs0_ag.h"
bdmf_error_t ag_drv_wan_mprs0_xxv_mprs_control_set(const wan_mprs0_xxv_mprs_control *xxv_mprs_control)
{
    uint32_t reg_xxv_mprs_control=0;

#ifdef VALIDATE_PARMS
    if(!xxv_mprs_control)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xxv_mprs_control->cfgencrc8bitflip >= _1BITS_MAX_VAL_) ||
       (xxv_mprs_control->cfg_en_mprs_lpbk_onu >= _1BITS_MAX_VAL_) ||
       (xxv_mprs_control->cfg_en_fec_onu >= _1BITS_MAX_VAL_) ||
       (xxv_mprs_control->cfg_en_p2p >= _1BITS_MAX_VAL_) ||
       (xxv_mprs_control->cfg_en_mprs_lpbk_0 >= _1BITS_MAX_VAL_) ||
       (xxv_mprs_control->cfg_en_fec_0 >= _1BITS_MAX_VAL_) ||
       (xxv_mprs_control->xxv_not_ready >= _1BITS_MAX_VAL_) ||
       (xxv_mprs_control->xxv_mprs_ram_rst_n >= _1BITS_MAX_VAL_) ||
       (xxv_mprs_control->xxv_mprs_rx_rst_n_onu >= _1BITS_MAX_VAL_) ||
       (xxv_mprs_control->xxv_mprs_tx_rst_n_onu >= _1BITS_MAX_VAL_) ||
       (xxv_mprs_control->xxv_mprs_rx_rst_n_0 >= _1BITS_MAX_VAL_) ||
       (xxv_mprs_control->xxv_mprs_tx_rst_n_0 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_mprs_control = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_CONTROL, CFGENCRC8BITFLIP, reg_xxv_mprs_control, xxv_mprs_control->cfgencrc8bitflip);
    reg_xxv_mprs_control = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_CONTROL, CFG_EN_MPRS_LPBK_ONU, reg_xxv_mprs_control, xxv_mprs_control->cfg_en_mprs_lpbk_onu);
    reg_xxv_mprs_control = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_CONTROL, CFG_EN_FEC_ONU, reg_xxv_mprs_control, xxv_mprs_control->cfg_en_fec_onu);
    reg_xxv_mprs_control = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_CONTROL, CFG_EN_P2P, reg_xxv_mprs_control, xxv_mprs_control->cfg_en_p2p);
    reg_xxv_mprs_control = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_CONTROL, CFG_EN_MPRS_LPBK_0, reg_xxv_mprs_control, xxv_mprs_control->cfg_en_mprs_lpbk_0);
    reg_xxv_mprs_control = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_CONTROL, CFG_EN_FEC_0, reg_xxv_mprs_control, xxv_mprs_control->cfg_en_fec_0);
    reg_xxv_mprs_control = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_CONTROL, XXV_NOT_READY, reg_xxv_mprs_control, xxv_mprs_control->xxv_not_ready);
    reg_xxv_mprs_control = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_CONTROL, XXV_MPRS_RAM_RST_N, reg_xxv_mprs_control, xxv_mprs_control->xxv_mprs_ram_rst_n);
    reg_xxv_mprs_control = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_CONTROL, XXV_MPRS_RX_RST_N_ONU, reg_xxv_mprs_control, xxv_mprs_control->xxv_mprs_rx_rst_n_onu);
    reg_xxv_mprs_control = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_CONTROL, XXV_MPRS_TX_RST_N_ONU, reg_xxv_mprs_control, xxv_mprs_control->xxv_mprs_tx_rst_n_onu);
    reg_xxv_mprs_control = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_CONTROL, XXV_MPRS_RX_RST_N_0, reg_xxv_mprs_control, xxv_mprs_control->xxv_mprs_rx_rst_n_0);
    reg_xxv_mprs_control = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_CONTROL, XXV_MPRS_TX_RST_N_0, reg_xxv_mprs_control, xxv_mprs_control->xxv_mprs_tx_rst_n_0);

    RU_REG_WRITE(0, WAN_MPRS0, XXV_MPRS_CONTROL, reg_xxv_mprs_control);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_mprs_control_get(wan_mprs0_xxv_mprs_control *xxv_mprs_control)
{
    uint32_t reg_xxv_mprs_control=0;

#ifdef VALIDATE_PARMS
    if(!xxv_mprs_control)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_MPRS0, XXV_MPRS_CONTROL, reg_xxv_mprs_control);

    xxv_mprs_control->cfgencrc8bitflip = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_CONTROL, CFGENCRC8BITFLIP, reg_xxv_mprs_control);
    xxv_mprs_control->cfg_en_mprs_lpbk_onu = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_CONTROL, CFG_EN_MPRS_LPBK_ONU, reg_xxv_mprs_control);
    xxv_mprs_control->cfg_en_fec_onu = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_CONTROL, CFG_EN_FEC_ONU, reg_xxv_mprs_control);
    xxv_mprs_control->cfg_en_p2p = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_CONTROL, CFG_EN_P2P, reg_xxv_mprs_control);
    xxv_mprs_control->cfg_en_mprs_lpbk_0 = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_CONTROL, CFG_EN_MPRS_LPBK_0, reg_xxv_mprs_control);
    xxv_mprs_control->cfg_en_fec_0 = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_CONTROL, CFG_EN_FEC_0, reg_xxv_mprs_control);
    xxv_mprs_control->xxv_not_ready = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_CONTROL, XXV_NOT_READY, reg_xxv_mprs_control);
    xxv_mprs_control->xxv_mprs_ram_rst_n = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_CONTROL, XXV_MPRS_RAM_RST_N, reg_xxv_mprs_control);
    xxv_mprs_control->xxv_mprs_rx_rst_n_onu = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_CONTROL, XXV_MPRS_RX_RST_N_ONU, reg_xxv_mprs_control);
    xxv_mprs_control->xxv_mprs_tx_rst_n_onu = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_CONTROL, XXV_MPRS_TX_RST_N_ONU, reg_xxv_mprs_control);
    xxv_mprs_control->xxv_mprs_rx_rst_n_0 = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_CONTROL, XXV_MPRS_RX_RST_N_0, reg_xxv_mprs_control);
    xxv_mprs_control->xxv_mprs_tx_rst_n_0 = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_CONTROL, XXV_MPRS_TX_RST_N_0, reg_xxv_mprs_control);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_ecc_interrupt_status_set(const wan_mprs0_xxv_ecc_interrupt_status *xxv_ecc_interrupt_status)
{
    uint32_t reg_xxv_ecc_interrupt_status=0;

#ifdef VALIDATE_PARMS
    if(!xxv_ecc_interrupt_status)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xxv_ecc_interrupt_status->mprs_olt_rx_non_disc_anomaly_int >= _1BITS_MAX_VAL_) ||
       (xxv_ecc_interrupt_status->mprs_olt_rx_disc_anomaly_int >= _1BITS_MAX_VAL_) ||
       (xxv_ecc_interrupt_status->mprs_olt_tx_fifo_overrun_int >= _1BITS_MAX_VAL_) ||
       (xxv_ecc_interrupt_status->mprs_onu_tx_fifo_overrun_int >= _1BITS_MAX_VAL_) ||
       (xxv_ecc_interrupt_status->mprs_olt_tx_parity_misalign_int >= _1BITS_MAX_VAL_) ||
       (xxv_ecc_interrupt_status->mprs_onu_tx_parity_misalign_int >= _1BITS_MAX_VAL_) ||
       (xxv_ecc_interrupt_status->mprs_olt_tx_parity_insert_int >= _1BITS_MAX_VAL_) ||
       (xxv_ecc_interrupt_status->mprs_onu_tx_parity_insert_int >= _1BITS_MAX_VAL_) ||
       (xxv_ecc_interrupt_status->mprs_olt_rx_fifo_error_int >= _1BITS_MAX_VAL_) ||
       (xxv_ecc_interrupt_status->mprs_onu_rx_fifo_error_int >= _1BITS_MAX_VAL_) ||
       (xxv_ecc_interrupt_status->mprs_tx_onu_error_ev_int >= _1BITS_MAX_VAL_) ||
       (xxv_ecc_interrupt_status->mprs_tx_0_error_ev_int >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_ecc_interrupt_status = RU_FIELD_SET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_STATUS, MPRS_OLT_RX_NON_DISC_ANOMALY_INT, reg_xxv_ecc_interrupt_status, xxv_ecc_interrupt_status->mprs_olt_rx_non_disc_anomaly_int);
    reg_xxv_ecc_interrupt_status = RU_FIELD_SET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_STATUS, MPRS_OLT_RX_DISC_ANOMALY_INT, reg_xxv_ecc_interrupt_status, xxv_ecc_interrupt_status->mprs_olt_rx_disc_anomaly_int);
    reg_xxv_ecc_interrupt_status = RU_FIELD_SET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_STATUS, MPRS_OLT_TX_FIFO_OVERRUN_INT, reg_xxv_ecc_interrupt_status, xxv_ecc_interrupt_status->mprs_olt_tx_fifo_overrun_int);
    reg_xxv_ecc_interrupt_status = RU_FIELD_SET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_STATUS, MPRS_ONU_TX_FIFO_OVERRUN_INT, reg_xxv_ecc_interrupt_status, xxv_ecc_interrupt_status->mprs_onu_tx_fifo_overrun_int);
    reg_xxv_ecc_interrupt_status = RU_FIELD_SET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_STATUS, MPRS_OLT_TX_PARITY_MISALIGN_INT, reg_xxv_ecc_interrupt_status, xxv_ecc_interrupt_status->mprs_olt_tx_parity_misalign_int);
    reg_xxv_ecc_interrupt_status = RU_FIELD_SET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_STATUS, MPRS_ONU_TX_PARITY_MISALIGN_INT, reg_xxv_ecc_interrupt_status, xxv_ecc_interrupt_status->mprs_onu_tx_parity_misalign_int);
    reg_xxv_ecc_interrupt_status = RU_FIELD_SET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_STATUS, MPRS_OLT_TX_PARITY_INSERT_INT, reg_xxv_ecc_interrupt_status, xxv_ecc_interrupt_status->mprs_olt_tx_parity_insert_int);
    reg_xxv_ecc_interrupt_status = RU_FIELD_SET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_STATUS, MPRS_ONU_TX_PARITY_INSERT_INT, reg_xxv_ecc_interrupt_status, xxv_ecc_interrupt_status->mprs_onu_tx_parity_insert_int);
    reg_xxv_ecc_interrupt_status = RU_FIELD_SET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_STATUS, MPRS_OLT_RX_FIFO_ERROR_INT, reg_xxv_ecc_interrupt_status, xxv_ecc_interrupt_status->mprs_olt_rx_fifo_error_int);
    reg_xxv_ecc_interrupt_status = RU_FIELD_SET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_STATUS, MPRS_ONU_RX_FIFO_ERROR_INT, reg_xxv_ecc_interrupt_status, xxv_ecc_interrupt_status->mprs_onu_rx_fifo_error_int);
    reg_xxv_ecc_interrupt_status = RU_FIELD_SET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_STATUS, MPRS_TX_ONU_ERROR_EV_INT, reg_xxv_ecc_interrupt_status, xxv_ecc_interrupt_status->mprs_tx_onu_error_ev_int);
    reg_xxv_ecc_interrupt_status = RU_FIELD_SET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_STATUS, MPRS_TX_0_ERROR_EV_INT, reg_xxv_ecc_interrupt_status, xxv_ecc_interrupt_status->mprs_tx_0_error_ev_int);

    RU_REG_WRITE(0, WAN_MPRS0, XXV_ECC_INTERRUPT_STATUS, reg_xxv_ecc_interrupt_status);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_ecc_interrupt_status_get(wan_mprs0_xxv_ecc_interrupt_status *xxv_ecc_interrupt_status)
{
    uint32_t reg_xxv_ecc_interrupt_status=0;

#ifdef VALIDATE_PARMS
    if(!xxv_ecc_interrupt_status)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_MPRS0, XXV_ECC_INTERRUPT_STATUS, reg_xxv_ecc_interrupt_status);

    xxv_ecc_interrupt_status->mprs_olt_rx_non_disc_anomaly_int = RU_FIELD_GET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_STATUS, MPRS_OLT_RX_NON_DISC_ANOMALY_INT, reg_xxv_ecc_interrupt_status);
    xxv_ecc_interrupt_status->mprs_olt_rx_disc_anomaly_int = RU_FIELD_GET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_STATUS, MPRS_OLT_RX_DISC_ANOMALY_INT, reg_xxv_ecc_interrupt_status);
    xxv_ecc_interrupt_status->mprs_olt_tx_fifo_overrun_int = RU_FIELD_GET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_STATUS, MPRS_OLT_TX_FIFO_OVERRUN_INT, reg_xxv_ecc_interrupt_status);
    xxv_ecc_interrupt_status->mprs_onu_tx_fifo_overrun_int = RU_FIELD_GET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_STATUS, MPRS_ONU_TX_FIFO_OVERRUN_INT, reg_xxv_ecc_interrupt_status);
    xxv_ecc_interrupt_status->mprs_olt_tx_parity_misalign_int = RU_FIELD_GET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_STATUS, MPRS_OLT_TX_PARITY_MISALIGN_INT, reg_xxv_ecc_interrupt_status);
    xxv_ecc_interrupt_status->mprs_onu_tx_parity_misalign_int = RU_FIELD_GET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_STATUS, MPRS_ONU_TX_PARITY_MISALIGN_INT, reg_xxv_ecc_interrupt_status);
    xxv_ecc_interrupt_status->mprs_olt_tx_parity_insert_int = RU_FIELD_GET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_STATUS, MPRS_OLT_TX_PARITY_INSERT_INT, reg_xxv_ecc_interrupt_status);
    xxv_ecc_interrupt_status->mprs_onu_tx_parity_insert_int = RU_FIELD_GET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_STATUS, MPRS_ONU_TX_PARITY_INSERT_INT, reg_xxv_ecc_interrupt_status);
    xxv_ecc_interrupt_status->mprs_olt_rx_fifo_error_int = RU_FIELD_GET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_STATUS, MPRS_OLT_RX_FIFO_ERROR_INT, reg_xxv_ecc_interrupt_status);
    xxv_ecc_interrupt_status->mprs_onu_rx_fifo_error_int = RU_FIELD_GET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_STATUS, MPRS_ONU_RX_FIFO_ERROR_INT, reg_xxv_ecc_interrupt_status);
    xxv_ecc_interrupt_status->mprs_tx_onu_error_ev_int = RU_FIELD_GET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_STATUS, MPRS_TX_ONU_ERROR_EV_INT, reg_xxv_ecc_interrupt_status);
    xxv_ecc_interrupt_status->mprs_tx_0_error_ev_int = RU_FIELD_GET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_STATUS, MPRS_TX_0_ERROR_EV_INT, reg_xxv_ecc_interrupt_status);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_ecc_interrupt_mask_set(const wan_mprs0_xxv_ecc_interrupt_mask *xxv_ecc_interrupt_mask)
{
    uint32_t reg_xxv_ecc_interrupt_mask=0;

#ifdef VALIDATE_PARMS
    if(!xxv_ecc_interrupt_mask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xxv_ecc_interrupt_mask->mprs_olt_rx_non_disc_anomaly_int_mask >= _1BITS_MAX_VAL_) ||
       (xxv_ecc_interrupt_mask->mprs_olt_rx_disc_anomaly_int_mask >= _1BITS_MAX_VAL_) ||
       (xxv_ecc_interrupt_mask->mprs_olt_tx_fifo_overrun_int_mask >= _1BITS_MAX_VAL_) ||
       (xxv_ecc_interrupt_mask->mprs_onu_tx_fifo_overrun_int_mask >= _1BITS_MAX_VAL_) ||
       (xxv_ecc_interrupt_mask->mprs_olt_tx_parity_misalign_mask >= _1BITS_MAX_VAL_) ||
       (xxv_ecc_interrupt_mask->mprs_onu_tx_parity_misalign_mask >= _1BITS_MAX_VAL_) ||
       (xxv_ecc_interrupt_mask->mprs_olt_tx_parity_insert_mask >= _1BITS_MAX_VAL_) ||
       (xxv_ecc_interrupt_mask->mprs_onu_tx_parity_insert_mask >= _1BITS_MAX_VAL_) ||
       (xxv_ecc_interrupt_mask->mprs_olt_rx_fifo_error_mask >= _1BITS_MAX_VAL_) ||
       (xxv_ecc_interrupt_mask->mprs_onu_rx_fifo_error_mask >= _1BITS_MAX_VAL_) ||
       (xxv_ecc_interrupt_mask->mprs_tx_onu_error_ev_mask >= _1BITS_MAX_VAL_) ||
       (xxv_ecc_interrupt_mask->mprs_tx_0_error_ev_mask >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_ecc_interrupt_mask = RU_FIELD_SET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_MASK, MPRS_OLT_RX_NON_DISC_ANOMALY_INT_MASK, reg_xxv_ecc_interrupt_mask, xxv_ecc_interrupt_mask->mprs_olt_rx_non_disc_anomaly_int_mask);
    reg_xxv_ecc_interrupt_mask = RU_FIELD_SET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_MASK, MPRS_OLT_RX_DISC_ANOMALY_INT_MASK, reg_xxv_ecc_interrupt_mask, xxv_ecc_interrupt_mask->mprs_olt_rx_disc_anomaly_int_mask);
    reg_xxv_ecc_interrupt_mask = RU_FIELD_SET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_MASK, MPRS_OLT_TX_FIFO_OVERRUN_INT_MASK, reg_xxv_ecc_interrupt_mask, xxv_ecc_interrupt_mask->mprs_olt_tx_fifo_overrun_int_mask);
    reg_xxv_ecc_interrupt_mask = RU_FIELD_SET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_MASK, MPRS_ONU_TX_FIFO_OVERRUN_INT_MASK, reg_xxv_ecc_interrupt_mask, xxv_ecc_interrupt_mask->mprs_onu_tx_fifo_overrun_int_mask);
    reg_xxv_ecc_interrupt_mask = RU_FIELD_SET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_MASK, MPRS_OLT_TX_PARITY_MISALIGN_MASK, reg_xxv_ecc_interrupt_mask, xxv_ecc_interrupt_mask->mprs_olt_tx_parity_misalign_mask);
    reg_xxv_ecc_interrupt_mask = RU_FIELD_SET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_MASK, MPRS_ONU_TX_PARITY_MISALIGN_MASK, reg_xxv_ecc_interrupt_mask, xxv_ecc_interrupt_mask->mprs_onu_tx_parity_misalign_mask);
    reg_xxv_ecc_interrupt_mask = RU_FIELD_SET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_MASK, MPRS_OLT_TX_PARITY_INSERT_MASK, reg_xxv_ecc_interrupt_mask, xxv_ecc_interrupt_mask->mprs_olt_tx_parity_insert_mask);
    reg_xxv_ecc_interrupt_mask = RU_FIELD_SET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_MASK, MPRS_ONU_TX_PARITY_INSERT_MASK, reg_xxv_ecc_interrupt_mask, xxv_ecc_interrupt_mask->mprs_onu_tx_parity_insert_mask);
    reg_xxv_ecc_interrupt_mask = RU_FIELD_SET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_MASK, MPRS_OLT_RX_FIFO_ERROR_MASK, reg_xxv_ecc_interrupt_mask, xxv_ecc_interrupt_mask->mprs_olt_rx_fifo_error_mask);
    reg_xxv_ecc_interrupt_mask = RU_FIELD_SET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_MASK, MPRS_ONU_RX_FIFO_ERROR_MASK, reg_xxv_ecc_interrupt_mask, xxv_ecc_interrupt_mask->mprs_onu_rx_fifo_error_mask);
    reg_xxv_ecc_interrupt_mask = RU_FIELD_SET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_MASK, MPRS_TX_ONU_ERROR_EV_MASK, reg_xxv_ecc_interrupt_mask, xxv_ecc_interrupt_mask->mprs_tx_onu_error_ev_mask);
    reg_xxv_ecc_interrupt_mask = RU_FIELD_SET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_MASK, MPRS_TX_0_ERROR_EV_MASK, reg_xxv_ecc_interrupt_mask, xxv_ecc_interrupt_mask->mprs_tx_0_error_ev_mask);

    RU_REG_WRITE(0, WAN_MPRS0, XXV_ECC_INTERRUPT_MASK, reg_xxv_ecc_interrupt_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_ecc_interrupt_mask_get(wan_mprs0_xxv_ecc_interrupt_mask *xxv_ecc_interrupt_mask)
{
    uint32_t reg_xxv_ecc_interrupt_mask=0;

#ifdef VALIDATE_PARMS
    if(!xxv_ecc_interrupt_mask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_MPRS0, XXV_ECC_INTERRUPT_MASK, reg_xxv_ecc_interrupt_mask);

    xxv_ecc_interrupt_mask->mprs_olt_rx_non_disc_anomaly_int_mask = RU_FIELD_GET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_MASK, MPRS_OLT_RX_NON_DISC_ANOMALY_INT_MASK, reg_xxv_ecc_interrupt_mask);
    xxv_ecc_interrupt_mask->mprs_olt_rx_disc_anomaly_int_mask = RU_FIELD_GET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_MASK, MPRS_OLT_RX_DISC_ANOMALY_INT_MASK, reg_xxv_ecc_interrupt_mask);
    xxv_ecc_interrupt_mask->mprs_olt_tx_fifo_overrun_int_mask = RU_FIELD_GET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_MASK, MPRS_OLT_TX_FIFO_OVERRUN_INT_MASK, reg_xxv_ecc_interrupt_mask);
    xxv_ecc_interrupt_mask->mprs_onu_tx_fifo_overrun_int_mask = RU_FIELD_GET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_MASK, MPRS_ONU_TX_FIFO_OVERRUN_INT_MASK, reg_xxv_ecc_interrupt_mask);
    xxv_ecc_interrupt_mask->mprs_olt_tx_parity_misalign_mask = RU_FIELD_GET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_MASK, MPRS_OLT_TX_PARITY_MISALIGN_MASK, reg_xxv_ecc_interrupt_mask);
    xxv_ecc_interrupt_mask->mprs_onu_tx_parity_misalign_mask = RU_FIELD_GET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_MASK, MPRS_ONU_TX_PARITY_MISALIGN_MASK, reg_xxv_ecc_interrupt_mask);
    xxv_ecc_interrupt_mask->mprs_olt_tx_parity_insert_mask = RU_FIELD_GET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_MASK, MPRS_OLT_TX_PARITY_INSERT_MASK, reg_xxv_ecc_interrupt_mask);
    xxv_ecc_interrupt_mask->mprs_onu_tx_parity_insert_mask = RU_FIELD_GET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_MASK, MPRS_ONU_TX_PARITY_INSERT_MASK, reg_xxv_ecc_interrupt_mask);
    xxv_ecc_interrupt_mask->mprs_olt_rx_fifo_error_mask = RU_FIELD_GET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_MASK, MPRS_OLT_RX_FIFO_ERROR_MASK, reg_xxv_ecc_interrupt_mask);
    xxv_ecc_interrupt_mask->mprs_onu_rx_fifo_error_mask = RU_FIELD_GET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_MASK, MPRS_ONU_RX_FIFO_ERROR_MASK, reg_xxv_ecc_interrupt_mask);
    xxv_ecc_interrupt_mask->mprs_tx_onu_error_ev_mask = RU_FIELD_GET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_MASK, MPRS_TX_ONU_ERROR_EV_MASK, reg_xxv_ecc_interrupt_mask);
    xxv_ecc_interrupt_mask->mprs_tx_0_error_ev_mask = RU_FIELD_GET(0, WAN_MPRS0, XXV_ECC_INTERRUPT_MASK, MPRS_TX_0_ERROR_EV_MASK, reg_xxv_ecc_interrupt_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_data_port_command_set(bdmf_boolean dataportbusy, uint8_t portselect, uint8_t portopcode, uint16_t portaddress)
{
    uint32_t reg_xxv_data_port_command=0;

#ifdef VALIDATE_PARMS
    if((dataportbusy >= _1BITS_MAX_VAL_) ||
       (portselect >= _6BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_data_port_command = RU_FIELD_SET(0, WAN_MPRS0, XXV_DATA_PORT_COMMAND, DATAPORTBUSY, reg_xxv_data_port_command, dataportbusy);
    reg_xxv_data_port_command = RU_FIELD_SET(0, WAN_MPRS0, XXV_DATA_PORT_COMMAND, PORTSELECT, reg_xxv_data_port_command, portselect);
    reg_xxv_data_port_command = RU_FIELD_SET(0, WAN_MPRS0, XXV_DATA_PORT_COMMAND, PORTOPCODE, reg_xxv_data_port_command, portopcode);
    reg_xxv_data_port_command = RU_FIELD_SET(0, WAN_MPRS0, XXV_DATA_PORT_COMMAND, PORTADDRESS, reg_xxv_data_port_command, portaddress);

    RU_REG_WRITE(0, WAN_MPRS0, XXV_DATA_PORT_COMMAND, reg_xxv_data_port_command);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_data_port_command_get(bdmf_boolean *dataportbusy, uint8_t *portselect, uint8_t *portopcode, uint16_t *portaddress)
{
    uint32_t reg_xxv_data_port_command=0;

#ifdef VALIDATE_PARMS
    if(!dataportbusy || !portselect || !portopcode || !portaddress)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_MPRS0, XXV_DATA_PORT_COMMAND, reg_xxv_data_port_command);

    *dataportbusy = RU_FIELD_GET(0, WAN_MPRS0, XXV_DATA_PORT_COMMAND, DATAPORTBUSY, reg_xxv_data_port_command);
    *portselect = RU_FIELD_GET(0, WAN_MPRS0, XXV_DATA_PORT_COMMAND, PORTSELECT, reg_xxv_data_port_command);
    *portopcode = RU_FIELD_GET(0, WAN_MPRS0, XXV_DATA_PORT_COMMAND, PORTOPCODE, reg_xxv_data_port_command);
    *portaddress = RU_FIELD_GET(0, WAN_MPRS0, XXV_DATA_PORT_COMMAND, PORTADDRESS, reg_xxv_data_port_command);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_data_port_0_set(uint32_t portdata0)
{
    uint32_t reg_xxv_data_port_0=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_data_port_0 = RU_FIELD_SET(0, WAN_MPRS0, XXV_DATA_PORT_0, PORTDATA0, reg_xxv_data_port_0, portdata0);

    RU_REG_WRITE(0, WAN_MPRS0, XXV_DATA_PORT_0, reg_xxv_data_port_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_data_port_0_get(uint32_t *portdata0)
{
    uint32_t reg_xxv_data_port_0=0;

#ifdef VALIDATE_PARMS
    if(!portdata0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_MPRS0, XXV_DATA_PORT_0, reg_xxv_data_port_0);

    *portdata0 = RU_FIELD_GET(0, WAN_MPRS0, XXV_DATA_PORT_0, PORTDATA0, reg_xxv_data_port_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_data_port_1_set(uint32_t portdata1)
{
    uint32_t reg_xxv_data_port_1=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_data_port_1 = RU_FIELD_SET(0, WAN_MPRS0, XXV_DATA_PORT_1, PORTDATA1, reg_xxv_data_port_1, portdata1);

    RU_REG_WRITE(0, WAN_MPRS0, XXV_DATA_PORT_1, reg_xxv_data_port_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_data_port_1_get(uint32_t *portdata1)
{
    uint32_t reg_xxv_data_port_1=0;

#ifdef VALIDATE_PARMS
    if(!portdata1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_MPRS0, XXV_DATA_PORT_1, reg_xxv_data_port_1);

    *portdata1 = RU_FIELD_GET(0, WAN_MPRS0, XXV_DATA_PORT_1, PORTDATA1, reg_xxv_data_port_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_data_port_2_set(uint32_t portdata2)
{
    uint32_t reg_xxv_data_port_2=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_data_port_2 = RU_FIELD_SET(0, WAN_MPRS0, XXV_DATA_PORT_2, PORTDATA2, reg_xxv_data_port_2, portdata2);

    RU_REG_WRITE(0, WAN_MPRS0, XXV_DATA_PORT_2, reg_xxv_data_port_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_data_port_2_get(uint32_t *portdata2)
{
    uint32_t reg_xxv_data_port_2=0;

#ifdef VALIDATE_PARMS
    if(!portdata2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_MPRS0, XXV_DATA_PORT_2, reg_xxv_data_port_2);

    *portdata2 = RU_FIELD_GET(0, WAN_MPRS0, XXV_DATA_PORT_2, PORTDATA2, reg_xxv_data_port_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_mprs_tx_fifo_ctl_set(uint8_t cfg_tx_rd_offset_onu, uint8_t cfg_tx_rd_offset_0)
{
    uint32_t reg_xxv_mprs_tx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_mprs_tx_fifo_ctl = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_TX_FIFO_CTL, CFG_TX_RD_OFFSET_ONU, reg_xxv_mprs_tx_fifo_ctl, cfg_tx_rd_offset_onu);
    reg_xxv_mprs_tx_fifo_ctl = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_TX_FIFO_CTL, CFG_TX_RD_OFFSET_0, reg_xxv_mprs_tx_fifo_ctl, cfg_tx_rd_offset_0);

    RU_REG_WRITE(0, WAN_MPRS0, XXV_MPRS_TX_FIFO_CTL, reg_xxv_mprs_tx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_mprs_tx_fifo_ctl_get(uint8_t *cfg_tx_rd_offset_onu, uint8_t *cfg_tx_rd_offset_0)
{
    uint32_t reg_xxv_mprs_tx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if(!cfg_tx_rd_offset_onu || !cfg_tx_rd_offset_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_MPRS0, XXV_MPRS_TX_FIFO_CTL, reg_xxv_mprs_tx_fifo_ctl);

    *cfg_tx_rd_offset_onu = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_TX_FIFO_CTL, CFG_TX_RD_OFFSET_ONU, reg_xxv_mprs_tx_fifo_ctl);
    *cfg_tx_rd_offset_0 = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_TX_FIFO_CTL, CFG_TX_RD_OFFSET_0, reg_xxv_mprs_tx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_mprs_rx_fifo_ctl_set(const wan_mprs0_xxv_mprs_rx_fifo_ctl *xxv_mprs_rx_fifo_ctl)
{
    uint32_t reg_xxv_mprs_rx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if(!xxv_mprs_rx_fifo_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xxv_mprs_rx_fifo_ctl->cfg_dis_esh_sync_onu >= _1BITS_MAX_VAL_) ||
       (xxv_mprs_rx_fifo_ctl->cfg_dis_esh_sync_0 >= _1BITS_MAX_VAL_) ||
       (xxv_mprs_rx_fifo_ctl->cfg_dis_ech_sync_onu >= _1BITS_MAX_VAL_) ||
       (xxv_mprs_rx_fifo_ctl->cfg_dis_ech_sync_0 >= _1BITS_MAX_VAL_) ||
       (xxv_mprs_rx_fifo_ctl->cfg_mprs_rx_bypass_onu >= _1BITS_MAX_VAL_) ||
       (xxv_mprs_rx_fifo_ctl->cfg_mprs_rx_bypass_0 >= _1BITS_MAX_VAL_) ||
       (xxv_mprs_rx_fifo_ctl->cfg_mprs_rx_frc_resync_onu >= _1BITS_MAX_VAL_) ||
       (xxv_mprs_rx_fifo_ctl->cfg_epam_wr_adj_0 >= _6BITS_MAX_VAL_) ||
       (xxv_mprs_rx_fifo_ctl->cfg_mpcp_rx_adj_0 >= _6BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_mprs_rx_fifo_ctl = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL, CFG_DIS_ESH_SYNC_ONU, reg_xxv_mprs_rx_fifo_ctl, xxv_mprs_rx_fifo_ctl->cfg_dis_esh_sync_onu);
    reg_xxv_mprs_rx_fifo_ctl = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL, CFG_DIS_ESH_SYNC_0, reg_xxv_mprs_rx_fifo_ctl, xxv_mprs_rx_fifo_ctl->cfg_dis_esh_sync_0);
    reg_xxv_mprs_rx_fifo_ctl = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL, CFG_DIS_ECH_SYNC_ONU, reg_xxv_mprs_rx_fifo_ctl, xxv_mprs_rx_fifo_ctl->cfg_dis_ech_sync_onu);
    reg_xxv_mprs_rx_fifo_ctl = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL, CFG_DIS_ECH_SYNC_0, reg_xxv_mprs_rx_fifo_ctl, xxv_mprs_rx_fifo_ctl->cfg_dis_ech_sync_0);
    reg_xxv_mprs_rx_fifo_ctl = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL, CFG_MPRS_RX_BYPASS_ONU, reg_xxv_mprs_rx_fifo_ctl, xxv_mprs_rx_fifo_ctl->cfg_mprs_rx_bypass_onu);
    reg_xxv_mprs_rx_fifo_ctl = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL, CFG_MPRS_RX_BYPASS_0, reg_xxv_mprs_rx_fifo_ctl, xxv_mprs_rx_fifo_ctl->cfg_mprs_rx_bypass_0);
    reg_xxv_mprs_rx_fifo_ctl = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL, CFG_MPRS_RX_FRC_RESYNC_ONU, reg_xxv_mprs_rx_fifo_ctl, xxv_mprs_rx_fifo_ctl->cfg_mprs_rx_frc_resync_onu);
    reg_xxv_mprs_rx_fifo_ctl = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL, CFG_EPAM_WR_ADJ_0, reg_xxv_mprs_rx_fifo_ctl, xxv_mprs_rx_fifo_ctl->cfg_epam_wr_adj_0);
    reg_xxv_mprs_rx_fifo_ctl = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL, CFG_MPCP_RX_ADJ_0, reg_xxv_mprs_rx_fifo_ctl, xxv_mprs_rx_fifo_ctl->cfg_mpcp_rx_adj_0);

    RU_REG_WRITE(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL, reg_xxv_mprs_rx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_mprs_rx_fifo_ctl_get(wan_mprs0_xxv_mprs_rx_fifo_ctl *xxv_mprs_rx_fifo_ctl)
{
    uint32_t reg_xxv_mprs_rx_fifo_ctl=0;

#ifdef VALIDATE_PARMS
    if(!xxv_mprs_rx_fifo_ctl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL, reg_xxv_mprs_rx_fifo_ctl);

    xxv_mprs_rx_fifo_ctl->cfg_dis_esh_sync_onu = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL, CFG_DIS_ESH_SYNC_ONU, reg_xxv_mprs_rx_fifo_ctl);
    xxv_mprs_rx_fifo_ctl->cfg_dis_esh_sync_0 = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL, CFG_DIS_ESH_SYNC_0, reg_xxv_mprs_rx_fifo_ctl);
    xxv_mprs_rx_fifo_ctl->cfg_dis_ech_sync_onu = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL, CFG_DIS_ECH_SYNC_ONU, reg_xxv_mprs_rx_fifo_ctl);
    xxv_mprs_rx_fifo_ctl->cfg_dis_ech_sync_0 = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL, CFG_DIS_ECH_SYNC_0, reg_xxv_mprs_rx_fifo_ctl);
    xxv_mprs_rx_fifo_ctl->cfg_mprs_rx_bypass_onu = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL, CFG_MPRS_RX_BYPASS_ONU, reg_xxv_mprs_rx_fifo_ctl);
    xxv_mprs_rx_fifo_ctl->cfg_mprs_rx_bypass_0 = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL, CFG_MPRS_RX_BYPASS_0, reg_xxv_mprs_rx_fifo_ctl);
    xxv_mprs_rx_fifo_ctl->cfg_mprs_rx_frc_resync_onu = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL, CFG_MPRS_RX_FRC_RESYNC_ONU, reg_xxv_mprs_rx_fifo_ctl);
    xxv_mprs_rx_fifo_ctl->cfg_epam_wr_adj_0 = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL, CFG_EPAM_WR_ADJ_0, reg_xxv_mprs_rx_fifo_ctl);
    xxv_mprs_rx_fifo_ctl->cfg_mpcp_rx_adj_0 = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL, CFG_MPCP_RX_ADJ_0, reg_xxv_mprs_rx_fifo_ctl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_mprs_spare_set(uint32_t cfg_xxv_mprs_spare_regs)
{
    uint32_t reg_xxv_mprs_spare=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_mprs_spare = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_SPARE, CFG_XXV_MPRS_SPARE_REGS, reg_xxv_mprs_spare, cfg_xxv_mprs_spare_regs);

    RU_REG_WRITE(0, WAN_MPRS0, XXV_MPRS_SPARE, reg_xxv_mprs_spare);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_mprs_spare_get(uint32_t *cfg_xxv_mprs_spare_regs)
{
    uint32_t reg_xxv_mprs_spare=0;

#ifdef VALIDATE_PARMS
    if(!cfg_xxv_mprs_spare_regs)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_MPRS0, XXV_MPRS_SPARE, reg_xxv_mprs_spare);

    *cfg_xxv_mprs_spare_regs = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_SPARE, CFG_XXV_MPRS_SPARE_REGS, reg_xxv_mprs_spare);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_disc_plid_set(uint16_t cfgdiscplid_1, uint16_t cfgdiscplid_0)
{
    uint32_t reg_xxv_disc_plid=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_disc_plid = RU_FIELD_SET(0, WAN_MPRS0, XXV_DISC_PLID, CFGDISCPLID_1, reg_xxv_disc_plid, cfgdiscplid_1);
    reg_xxv_disc_plid = RU_FIELD_SET(0, WAN_MPRS0, XXV_DISC_PLID, CFGDISCPLID_0, reg_xxv_disc_plid, cfgdiscplid_0);

    RU_REG_WRITE(0, WAN_MPRS0, XXV_DISC_PLID, reg_xxv_disc_plid);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_disc_plid_get(uint16_t *cfgdiscplid_1, uint16_t *cfgdiscplid_0)
{
    uint32_t reg_xxv_disc_plid=0;

#ifdef VALIDATE_PARMS
    if(!cfgdiscplid_1 || !cfgdiscplid_0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_MPRS0, XXV_DISC_PLID, reg_xxv_disc_plid);

    *cfgdiscplid_1 = RU_FIELD_GET(0, WAN_MPRS0, XXV_DISC_PLID, CFGDISCPLID_1, reg_xxv_disc_plid);
    *cfgdiscplid_0 = RU_FIELD_GET(0, WAN_MPRS0, XXV_DISC_PLID, CFGDISCPLID_0, reg_xxv_disc_plid);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_mprs_global_mpcp_eq_get(uint32_t *glb_mpcp_eq)
{
    uint32_t reg_xxv_mprs_global_mpcp_eq=0;

#ifdef VALIDATE_PARMS
    if(!glb_mpcp_eq)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_MPRS0, XXV_MPRS_GLOBAL_MPCP_EQ, reg_xxv_mprs_global_mpcp_eq);

    *glb_mpcp_eq = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_GLOBAL_MPCP_EQ, GLB_MPCP_EQ, reg_xxv_mprs_global_mpcp_eq);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_olt_mprs_tx_esh_cnt_get(uint16_t *esh_olt_tx_cnt_stat)
{
    uint32_t reg_xxv_olt_mprs_tx_esh_cnt=0;

#ifdef VALIDATE_PARMS
    if(!esh_olt_tx_cnt_stat)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_MPRS0, XXV_OLT_MPRS_TX_ESH_CNT, reg_xxv_olt_mprs_tx_esh_cnt);

    *esh_olt_tx_cnt_stat = RU_FIELD_GET(0, WAN_MPRS0, XXV_OLT_MPRS_TX_ESH_CNT, ESH_OLT_TX_CNT_STAT, reg_xxv_olt_mprs_tx_esh_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_olt_mprs_tx_ech_cnt_get(uint16_t *ech_olt_tx_cnt_stat)
{
    uint32_t reg_xxv_olt_mprs_tx_ech_cnt=0;

#ifdef VALIDATE_PARMS
    if(!ech_olt_tx_cnt_stat)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_MPRS0, XXV_OLT_MPRS_TX_ECH_CNT, reg_xxv_olt_mprs_tx_ech_cnt);

    *ech_olt_tx_cnt_stat = RU_FIELD_GET(0, WAN_MPRS0, XXV_OLT_MPRS_TX_ECH_CNT, ECH_OLT_TX_CNT_STAT, reg_xxv_olt_mprs_tx_ech_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_olt_mprs_rx_esh_cnt_get(uint16_t *esh_olt_rx_cnt_stat)
{
    uint32_t reg_xxv_olt_mprs_rx_esh_cnt=0;

#ifdef VALIDATE_PARMS
    if(!esh_olt_rx_cnt_stat)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_MPRS0, XXV_OLT_MPRS_RX_ESH_CNT, reg_xxv_olt_mprs_rx_esh_cnt);

    *esh_olt_rx_cnt_stat = RU_FIELD_GET(0, WAN_MPRS0, XXV_OLT_MPRS_RX_ESH_CNT, ESH_OLT_RX_CNT_STAT, reg_xxv_olt_mprs_rx_esh_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_olt_mprs_rx_ech_cnt_get(uint16_t *ech_olt_rx_cnt_stat)
{
    uint32_t reg_xxv_olt_mprs_rx_ech_cnt=0;

#ifdef VALIDATE_PARMS
    if(!ech_olt_rx_cnt_stat)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_MPRS0, XXV_OLT_MPRS_RX_ECH_CNT, reg_xxv_olt_mprs_rx_ech_cnt);

    *ech_olt_rx_cnt_stat = RU_FIELD_GET(0, WAN_MPRS0, XXV_OLT_MPRS_RX_ECH_CNT, ECH_OLT_RX_CNT_STAT, reg_xxv_olt_mprs_rx_ech_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_onu_mprs_tx_esh_cnt_get(uint16_t *esh_onu_tx_cnt_stat)
{
    uint32_t reg_xxv_onu_mprs_tx_esh_cnt=0;

#ifdef VALIDATE_PARMS
    if(!esh_onu_tx_cnt_stat)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_MPRS0, XXV_ONU_MPRS_TX_ESH_CNT, reg_xxv_onu_mprs_tx_esh_cnt);

    *esh_onu_tx_cnt_stat = RU_FIELD_GET(0, WAN_MPRS0, XXV_ONU_MPRS_TX_ESH_CNT, ESH_ONU_TX_CNT_STAT, reg_xxv_onu_mprs_tx_esh_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_onu_mprs_tx_ech_cnt_get(uint16_t *ech_onu_tx_cnt_stat)
{
    uint32_t reg_xxv_onu_mprs_tx_ech_cnt=0;

#ifdef VALIDATE_PARMS
    if(!ech_onu_tx_cnt_stat)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_MPRS0, XXV_ONU_MPRS_TX_ECH_CNT, reg_xxv_onu_mprs_tx_ech_cnt);

    *ech_onu_tx_cnt_stat = RU_FIELD_GET(0, WAN_MPRS0, XXV_ONU_MPRS_TX_ECH_CNT, ECH_ONU_TX_CNT_STAT, reg_xxv_onu_mprs_tx_ech_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_onu_mprs_rx_esh_cnt_get(uint16_t *esh_onu_rx_cnt_stat)
{
    uint32_t reg_xxv_onu_mprs_rx_esh_cnt=0;

#ifdef VALIDATE_PARMS
    if(!esh_onu_rx_cnt_stat)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_MPRS0, XXV_ONU_MPRS_RX_ESH_CNT, reg_xxv_onu_mprs_rx_esh_cnt);

    *esh_onu_rx_cnt_stat = RU_FIELD_GET(0, WAN_MPRS0, XXV_ONU_MPRS_RX_ESH_CNT, ESH_ONU_RX_CNT_STAT, reg_xxv_onu_mprs_rx_esh_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_onu_mprs_rx_ech_cnt_get(uint16_t *ech_onu_rx_cnt_stat)
{
    uint32_t reg_xxv_onu_mprs_rx_ech_cnt=0;

#ifdef VALIDATE_PARMS
    if(!ech_onu_rx_cnt_stat)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_MPRS0, XXV_ONU_MPRS_RX_ECH_CNT, reg_xxv_onu_mprs_rx_ech_cnt);

    *ech_onu_rx_cnt_stat = RU_FIELD_GET(0, WAN_MPRS0, XXV_ONU_MPRS_RX_ECH_CNT, ECH_ONU_RX_CNT_STAT, reg_xxv_onu_mprs_rx_ech_cnt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_mprs_rx_fifo_ctl_2_set(const wan_mprs0_xxv_mprs_rx_fifo_ctl_2 *xxv_mprs_rx_fifo_ctl_2)
{
    uint32_t reg_xxv_mprs_rx_fifo_ctl_2=0;

#ifdef VALIDATE_PARMS
    if(!xxv_mprs_rx_fifo_ctl_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xxv_mprs_rx_fifo_ctl_2->cfgraidiscardcnt_olt >= _4BITS_MAX_VAL_) ||
       (xxv_mprs_rx_fifo_ctl_2->cfghalfthresh4rovrdet_olt >= _6BITS_MAX_VAL_) ||
       (xxv_mprs_rx_fifo_ctl_2->cfgrovrprtctthresh_olt >= _6BITS_MAX_VAL_) ||
       (xxv_mprs_rx_fifo_ctl_2->cfgdiscsyncptroffset_onu >= _6BITS_MAX_VAL_) ||
       (xxv_mprs_rx_fifo_ctl_2->cfgdiscsyncptroffset_olt >= _6BITS_MAX_VAL_) ||
       (xxv_mprs_rx_fifo_ctl_2->cfgenraidiscard_olt >= _1BITS_MAX_VAL_) ||
       (xxv_mprs_rx_fifo_ctl_2->cfgenrovrprtct_olt >= _1BITS_MAX_VAL_) ||
       (xxv_mprs_rx_fifo_ctl_2->cfgendiscplid_olt >= _1BITS_MAX_VAL_) ||
       (xxv_mprs_rx_fifo_ctl_2->cfgendiscwindow_olt >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_mprs_rx_fifo_ctl_2 = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_2, CFGRAIDISCARDCNT_OLT, reg_xxv_mprs_rx_fifo_ctl_2, xxv_mprs_rx_fifo_ctl_2->cfgraidiscardcnt_olt);
    reg_xxv_mprs_rx_fifo_ctl_2 = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_2, CFGHALFTHRESH4ROVRDET_OLT, reg_xxv_mprs_rx_fifo_ctl_2, xxv_mprs_rx_fifo_ctl_2->cfghalfthresh4rovrdet_olt);
    reg_xxv_mprs_rx_fifo_ctl_2 = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_2, CFGROVRPRTCTTHRESH_OLT, reg_xxv_mprs_rx_fifo_ctl_2, xxv_mprs_rx_fifo_ctl_2->cfgrovrprtctthresh_olt);
    reg_xxv_mprs_rx_fifo_ctl_2 = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_2, CFGDISCSYNCPTROFFSET_ONU, reg_xxv_mprs_rx_fifo_ctl_2, xxv_mprs_rx_fifo_ctl_2->cfgdiscsyncptroffset_onu);
    reg_xxv_mprs_rx_fifo_ctl_2 = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_2, CFGDISCSYNCPTROFFSET_OLT, reg_xxv_mprs_rx_fifo_ctl_2, xxv_mprs_rx_fifo_ctl_2->cfgdiscsyncptroffset_olt);
    reg_xxv_mprs_rx_fifo_ctl_2 = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_2, CFGENRAIDISCARD_OLT, reg_xxv_mprs_rx_fifo_ctl_2, xxv_mprs_rx_fifo_ctl_2->cfgenraidiscard_olt);
    reg_xxv_mprs_rx_fifo_ctl_2 = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_2, CFGENROVRPRTCT_OLT, reg_xxv_mprs_rx_fifo_ctl_2, xxv_mprs_rx_fifo_ctl_2->cfgenrovrprtct_olt);
    reg_xxv_mprs_rx_fifo_ctl_2 = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_2, CFGENDISCPLID_OLT, reg_xxv_mprs_rx_fifo_ctl_2, xxv_mprs_rx_fifo_ctl_2->cfgendiscplid_olt);
    reg_xxv_mprs_rx_fifo_ctl_2 = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_2, CFGENDISCWINDOW_OLT, reg_xxv_mprs_rx_fifo_ctl_2, xxv_mprs_rx_fifo_ctl_2->cfgendiscwindow_olt);

    RU_REG_WRITE(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_2, reg_xxv_mprs_rx_fifo_ctl_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_mprs_rx_fifo_ctl_2_get(wan_mprs0_xxv_mprs_rx_fifo_ctl_2 *xxv_mprs_rx_fifo_ctl_2)
{
    uint32_t reg_xxv_mprs_rx_fifo_ctl_2=0;

#ifdef VALIDATE_PARMS
    if(!xxv_mprs_rx_fifo_ctl_2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_2, reg_xxv_mprs_rx_fifo_ctl_2);

    xxv_mprs_rx_fifo_ctl_2->cfgraidiscardcnt_olt = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_2, CFGRAIDISCARDCNT_OLT, reg_xxv_mprs_rx_fifo_ctl_2);
    xxv_mprs_rx_fifo_ctl_2->cfghalfthresh4rovrdet_olt = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_2, CFGHALFTHRESH4ROVRDET_OLT, reg_xxv_mprs_rx_fifo_ctl_2);
    xxv_mprs_rx_fifo_ctl_2->cfgrovrprtctthresh_olt = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_2, CFGROVRPRTCTTHRESH_OLT, reg_xxv_mprs_rx_fifo_ctl_2);
    xxv_mprs_rx_fifo_ctl_2->cfgdiscsyncptroffset_onu = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_2, CFGDISCSYNCPTROFFSET_ONU, reg_xxv_mprs_rx_fifo_ctl_2);
    xxv_mprs_rx_fifo_ctl_2->cfgdiscsyncptroffset_olt = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_2, CFGDISCSYNCPTROFFSET_OLT, reg_xxv_mprs_rx_fifo_ctl_2);
    xxv_mprs_rx_fifo_ctl_2->cfgenraidiscard_olt = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_2, CFGENRAIDISCARD_OLT, reg_xxv_mprs_rx_fifo_ctl_2);
    xxv_mprs_rx_fifo_ctl_2->cfgenrovrprtct_olt = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_2, CFGENROVRPRTCT_OLT, reg_xxv_mprs_rx_fifo_ctl_2);
    xxv_mprs_rx_fifo_ctl_2->cfgendiscplid_olt = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_2, CFGENDISCPLID_OLT, reg_xxv_mprs_rx_fifo_ctl_2);
    xxv_mprs_rx_fifo_ctl_2->cfgendiscwindow_olt = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_2, CFGENDISCWINDOW_OLT, reg_xxv_mprs_rx_fifo_ctl_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_mprs_rx_fifo_ctl_3_set(const wan_mprs0_xxv_mprs_rx_fifo_ctl_3 *xxv_mprs_rx_fifo_ctl_3)
{
    uint32_t reg_xxv_mprs_rx_fifo_ctl_3=0;

#ifdef VALIDATE_PARMS
    if(!xxv_mprs_rx_fifo_ctl_3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xxv_mprs_rx_fifo_ctl_3->cfgraififocenter_onu >= _6BITS_MAX_VAL_) ||
       (xxv_mprs_rx_fifo_ctl_3->cfgieififocenter_onu >= _6BITS_MAX_VAL_) ||
       (xxv_mprs_rx_fifo_ctl_3->cfghalfthresh4rovrdet_onu >= _6BITS_MAX_VAL_) ||
       (xxv_mprs_rx_fifo_ctl_3->cfgrovrprtctthresh_onu >= _6BITS_MAX_VAL_) ||
       (xxv_mprs_rx_fifo_ctl_3->cfgenpcsraidiscard_onu >= _1BITS_MAX_VAL_) ||
       (xxv_mprs_rx_fifo_ctl_3->cfgenpcsieidiscard_onu >= _1BITS_MAX_VAL_) ||
       (xxv_mprs_rx_fifo_ctl_3->cfgenrovrprtct_onu >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_mprs_rx_fifo_ctl_3 = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_3, CFGRAIFIFOCENTER_ONU, reg_xxv_mprs_rx_fifo_ctl_3, xxv_mprs_rx_fifo_ctl_3->cfgraififocenter_onu);
    reg_xxv_mprs_rx_fifo_ctl_3 = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_3, CFGIEIFIFOCENTER_ONU, reg_xxv_mprs_rx_fifo_ctl_3, xxv_mprs_rx_fifo_ctl_3->cfgieififocenter_onu);
    reg_xxv_mprs_rx_fifo_ctl_3 = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_3, CFGHALFTHRESH4ROVRDET_ONU, reg_xxv_mprs_rx_fifo_ctl_3, xxv_mprs_rx_fifo_ctl_3->cfghalfthresh4rovrdet_onu);
    reg_xxv_mprs_rx_fifo_ctl_3 = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_3, CFGROVRPRTCTTHRESH_ONU, reg_xxv_mprs_rx_fifo_ctl_3, xxv_mprs_rx_fifo_ctl_3->cfgrovrprtctthresh_onu);
    reg_xxv_mprs_rx_fifo_ctl_3 = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_3, CFGENPCSRAIDISCARD_ONU, reg_xxv_mprs_rx_fifo_ctl_3, xxv_mprs_rx_fifo_ctl_3->cfgenpcsraidiscard_onu);
    reg_xxv_mprs_rx_fifo_ctl_3 = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_3, CFGENPCSIEIDISCARD_ONU, reg_xxv_mprs_rx_fifo_ctl_3, xxv_mprs_rx_fifo_ctl_3->cfgenpcsieidiscard_onu);
    reg_xxv_mprs_rx_fifo_ctl_3 = RU_FIELD_SET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_3, CFGENROVRPRTCT_ONU, reg_xxv_mprs_rx_fifo_ctl_3, xxv_mprs_rx_fifo_ctl_3->cfgenrovrprtct_onu);

    RU_REG_WRITE(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_3, reg_xxv_mprs_rx_fifo_ctl_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_wan_mprs0_xxv_mprs_rx_fifo_ctl_3_get(wan_mprs0_xxv_mprs_rx_fifo_ctl_3 *xxv_mprs_rx_fifo_ctl_3)
{
    uint32_t reg_xxv_mprs_rx_fifo_ctl_3=0;

#ifdef VALIDATE_PARMS
    if(!xxv_mprs_rx_fifo_ctl_3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_3, reg_xxv_mprs_rx_fifo_ctl_3);

    xxv_mprs_rx_fifo_ctl_3->cfgraififocenter_onu = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_3, CFGRAIFIFOCENTER_ONU, reg_xxv_mprs_rx_fifo_ctl_3);
    xxv_mprs_rx_fifo_ctl_3->cfgieififocenter_onu = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_3, CFGIEIFIFOCENTER_ONU, reg_xxv_mprs_rx_fifo_ctl_3);
    xxv_mprs_rx_fifo_ctl_3->cfghalfthresh4rovrdet_onu = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_3, CFGHALFTHRESH4ROVRDET_ONU, reg_xxv_mprs_rx_fifo_ctl_3);
    xxv_mprs_rx_fifo_ctl_3->cfgrovrprtctthresh_onu = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_3, CFGROVRPRTCTTHRESH_ONU, reg_xxv_mprs_rx_fifo_ctl_3);
    xxv_mprs_rx_fifo_ctl_3->cfgenpcsraidiscard_onu = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_3, CFGENPCSRAIDISCARD_ONU, reg_xxv_mprs_rx_fifo_ctl_3);
    xxv_mprs_rx_fifo_ctl_3->cfgenpcsieidiscard_onu = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_3, CFGENPCSIEIDISCARD_ONU, reg_xxv_mprs_rx_fifo_ctl_3);
    xxv_mprs_rx_fifo_ctl_3->cfgenrovrprtct_onu = RU_FIELD_GET(0, WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_3, CFGENROVRPRTCT_ONU, reg_xxv_mprs_rx_fifo_ctl_3);

    return BDMF_ERR_OK;
}

#ifdef USE_BDMF_SHELL
enum
{
    BDMF_xxv_mprs_control,
    BDMF_xxv_ecc_interrupt_status,
    BDMF_xxv_ecc_interrupt_mask,
    BDMF_xxv_data_port_command,
    BDMF_xxv_data_port_0,
    BDMF_xxv_data_port_1,
    BDMF_xxv_data_port_2,
    BDMF_xxv_mprs_tx_fifo_ctl,
    BDMF_xxv_mprs_rx_fifo_ctl,
    BDMF_xxv_mprs_spare,
    BDMF_xxv_disc_plid,
    BDMF_xxv_mprs_global_mpcp_eq,
    BDMF_xxv_olt_mprs_tx_esh_cnt,
    BDMF_xxv_olt_mprs_tx_ech_cnt,
    BDMF_xxv_olt_mprs_rx_esh_cnt,
    BDMF_xxv_olt_mprs_rx_ech_cnt,
    BDMF_xxv_onu_mprs_tx_esh_cnt,
    BDMF_xxv_onu_mprs_tx_ech_cnt,
    BDMF_xxv_onu_mprs_rx_esh_cnt,
    BDMF_xxv_onu_mprs_rx_ech_cnt,
    BDMF_xxv_mprs_rx_fifo_ctl_2,
    BDMF_xxv_mprs_rx_fifo_ctl_3,
};

typedef enum
{
    bdmf_address_xxv_mprs_control,
    bdmf_address_xxv_ecc_interrupt_status,
    bdmf_address_xxv_ecc_interrupt_mask,
    bdmf_address_xxv_data_port_command,
    bdmf_address_xxv_data_port_0,
    bdmf_address_xxv_data_port_1,
    bdmf_address_xxv_data_port_2,
    bdmf_address_xxv_mprs_tx_fifo_ctl,
    bdmf_address_xxv_mprs_rx_fifo_ctl,
    bdmf_address_xxv_mprs_spare,
    bdmf_address_xxv_disc_plid,
    bdmf_address_xxv_mprs_global_mpcp_eq,
    bdmf_address_xxv_olt_mprs_tx_esh_cnt,
    bdmf_address_xxv_olt_mprs_tx_ech_cnt,
    bdmf_address_xxv_olt_mprs_rx_esh_cnt,
    bdmf_address_xxv_olt_mprs_rx_ech_cnt,
    bdmf_address_xxv_onu_mprs_tx_esh_cnt,
    bdmf_address_xxv_onu_mprs_tx_ech_cnt,
    bdmf_address_xxv_onu_mprs_rx_esh_cnt,
    bdmf_address_xxv_onu_mprs_rx_ech_cnt,
    bdmf_address_xxv_mprs_rx_fifo_ctl_2,
    bdmf_address_xxv_mprs_rx_fifo_ctl_3,
}
bdmf_address;

static int bcm_wan_mprs0_cli_set(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err;

    switch(parm[0].value.unumber)
    {
    case BDMF_xxv_mprs_control:
    {
        wan_mprs0_xxv_mprs_control xxv_mprs_control = { .cfgencrc8bitflip=parm[1].value.unumber, .cfg_en_mprs_lpbk_onu=parm[2].value.unumber, .cfg_en_fec_onu=parm[3].value.unumber, .cfg_en_p2p=parm[4].value.unumber, .cfg_en_mprs_lpbk_0=parm[5].value.unumber, .cfg_en_fec_0=parm[6].value.unumber, .xxv_not_ready=parm[7].value.unumber, .xxv_mprs_ram_rst_n=parm[8].value.unumber, .xxv_mprs_rx_rst_n_onu=parm[9].value.unumber, .xxv_mprs_tx_rst_n_onu=parm[10].value.unumber, .xxv_mprs_rx_rst_n_0=parm[11].value.unumber, .xxv_mprs_tx_rst_n_0=parm[12].value.unumber};
        err = ag_drv_wan_mprs0_xxv_mprs_control_set(&xxv_mprs_control);
        break;
    }
    case BDMF_xxv_ecc_interrupt_status:
    {
        wan_mprs0_xxv_ecc_interrupt_status xxv_ecc_interrupt_status = { .mprs_olt_rx_non_disc_anomaly_int=parm[1].value.unumber, .mprs_olt_rx_disc_anomaly_int=parm[2].value.unumber, .mprs_olt_tx_fifo_overrun_int=parm[3].value.unumber, .mprs_onu_tx_fifo_overrun_int=parm[4].value.unumber, .mprs_olt_tx_parity_misalign_int=parm[5].value.unumber, .mprs_onu_tx_parity_misalign_int=parm[6].value.unumber, .mprs_olt_tx_parity_insert_int=parm[7].value.unumber, .mprs_onu_tx_parity_insert_int=parm[8].value.unumber, .mprs_olt_rx_fifo_error_int=parm[9].value.unumber, .mprs_onu_rx_fifo_error_int=parm[10].value.unumber, .mprs_tx_onu_error_ev_int=parm[11].value.unumber, .mprs_tx_0_error_ev_int=parm[12].value.unumber};
        err = ag_drv_wan_mprs0_xxv_ecc_interrupt_status_set(&xxv_ecc_interrupt_status);
        break;
    }
    case BDMF_xxv_ecc_interrupt_mask:
    {
        wan_mprs0_xxv_ecc_interrupt_mask xxv_ecc_interrupt_mask = { .mprs_olt_rx_non_disc_anomaly_int_mask=parm[1].value.unumber, .mprs_olt_rx_disc_anomaly_int_mask=parm[2].value.unumber, .mprs_olt_tx_fifo_overrun_int_mask=parm[3].value.unumber, .mprs_onu_tx_fifo_overrun_int_mask=parm[4].value.unumber, .mprs_olt_tx_parity_misalign_mask=parm[5].value.unumber, .mprs_onu_tx_parity_misalign_mask=parm[6].value.unumber, .mprs_olt_tx_parity_insert_mask=parm[7].value.unumber, .mprs_onu_tx_parity_insert_mask=parm[8].value.unumber, .mprs_olt_rx_fifo_error_mask=parm[9].value.unumber, .mprs_onu_rx_fifo_error_mask=parm[10].value.unumber, .mprs_tx_onu_error_ev_mask=parm[11].value.unumber, .mprs_tx_0_error_ev_mask=parm[12].value.unumber};
        err = ag_drv_wan_mprs0_xxv_ecc_interrupt_mask_set(&xxv_ecc_interrupt_mask);
        break;
    }
    case BDMF_xxv_data_port_command:
        err = ag_drv_wan_mprs0_xxv_data_port_command_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case BDMF_xxv_data_port_0:
        err = ag_drv_wan_mprs0_xxv_data_port_0_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_data_port_1:
        err = ag_drv_wan_mprs0_xxv_data_port_1_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_data_port_2:
        err = ag_drv_wan_mprs0_xxv_data_port_2_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_mprs_tx_fifo_ctl:
        err = ag_drv_wan_mprs0_xxv_mprs_tx_fifo_ctl_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_mprs_rx_fifo_ctl:
    {
        wan_mprs0_xxv_mprs_rx_fifo_ctl xxv_mprs_rx_fifo_ctl = { .cfg_dis_esh_sync_onu=parm[1].value.unumber, .cfg_dis_esh_sync_0=parm[2].value.unumber, .cfg_dis_ech_sync_onu=parm[3].value.unumber, .cfg_dis_ech_sync_0=parm[4].value.unumber, .cfg_mprs_rx_bypass_onu=parm[5].value.unumber, .cfg_mprs_rx_bypass_0=parm[6].value.unumber, .cfg_mprs_rx_frc_resync_onu=parm[7].value.unumber, .cfg_epam_wr_adj_0=parm[8].value.unumber, .cfg_mpcp_rx_adj_0=parm[9].value.unumber};
        err = ag_drv_wan_mprs0_xxv_mprs_rx_fifo_ctl_set(&xxv_mprs_rx_fifo_ctl);
        break;
    }
    case BDMF_xxv_mprs_spare:
        err = ag_drv_wan_mprs0_xxv_mprs_spare_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_disc_plid:
        err = ag_drv_wan_mprs0_xxv_disc_plid_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case BDMF_xxv_mprs_rx_fifo_ctl_2:
    {
        wan_mprs0_xxv_mprs_rx_fifo_ctl_2 xxv_mprs_rx_fifo_ctl_2 = { .cfgraidiscardcnt_olt=parm[1].value.unumber, .cfghalfthresh4rovrdet_olt=parm[2].value.unumber, .cfgrovrprtctthresh_olt=parm[3].value.unumber, .cfgdiscsyncptroffset_onu=parm[4].value.unumber, .cfgdiscsyncptroffset_olt=parm[5].value.unumber, .cfgenraidiscard_olt=parm[6].value.unumber, .cfgenrovrprtct_olt=parm[7].value.unumber, .cfgendiscplid_olt=parm[8].value.unumber, .cfgendiscwindow_olt=parm[9].value.unumber};
        err = ag_drv_wan_mprs0_xxv_mprs_rx_fifo_ctl_2_set(&xxv_mprs_rx_fifo_ctl_2);
        break;
    }
    case BDMF_xxv_mprs_rx_fifo_ctl_3:
    {
        wan_mprs0_xxv_mprs_rx_fifo_ctl_3 xxv_mprs_rx_fifo_ctl_3 = { .cfgraififocenter_onu=parm[1].value.unumber, .cfgieififocenter_onu=parm[2].value.unumber, .cfghalfthresh4rovrdet_onu=parm[3].value.unumber, .cfgrovrprtctthresh_onu=parm[4].value.unumber, .cfgenpcsraidiscard_onu=parm[5].value.unumber, .cfgenpcsieidiscard_onu=parm[6].value.unumber, .cfgenrovrprtct_onu=parm[7].value.unumber};
        err = ag_drv_wan_mprs0_xxv_mprs_rx_fifo_ctl_3_set(&xxv_mprs_rx_fifo_ctl_3);
        break;
    }
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

static int bcm_wan_mprs0_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err;

    switch(parm[0].value.unumber)
    {
    case BDMF_xxv_mprs_control:
    {
        wan_mprs0_xxv_mprs_control xxv_mprs_control;
        err = ag_drv_wan_mprs0_xxv_mprs_control_get(&xxv_mprs_control);
        bdmf_session_print(session, "cfgencrc8bitflip = %u = 0x%x\n", xxv_mprs_control.cfgencrc8bitflip, xxv_mprs_control.cfgencrc8bitflip);
        bdmf_session_print(session, "cfg_en_mprs_lpbk_onu = %u = 0x%x\n", xxv_mprs_control.cfg_en_mprs_lpbk_onu, xxv_mprs_control.cfg_en_mprs_lpbk_onu);
        bdmf_session_print(session, "cfg_en_fec_onu = %u = 0x%x\n", xxv_mprs_control.cfg_en_fec_onu, xxv_mprs_control.cfg_en_fec_onu);
        bdmf_session_print(session, "cfg_en_p2p = %u = 0x%x\n", xxv_mprs_control.cfg_en_p2p, xxv_mprs_control.cfg_en_p2p);
        bdmf_session_print(session, "cfg_en_mprs_lpbk_0 = %u = 0x%x\n", xxv_mprs_control.cfg_en_mprs_lpbk_0, xxv_mprs_control.cfg_en_mprs_lpbk_0);
        bdmf_session_print(session, "cfg_en_fec_0 = %u = 0x%x\n", xxv_mprs_control.cfg_en_fec_0, xxv_mprs_control.cfg_en_fec_0);
        bdmf_session_print(session, "xxv_not_ready = %u = 0x%x\n", xxv_mprs_control.xxv_not_ready, xxv_mprs_control.xxv_not_ready);
        bdmf_session_print(session, "xxv_mprs_ram_rst_n = %u = 0x%x\n", xxv_mprs_control.xxv_mprs_ram_rst_n, xxv_mprs_control.xxv_mprs_ram_rst_n);
        bdmf_session_print(session, "xxv_mprs_rx_rst_n_onu = %u = 0x%x\n", xxv_mprs_control.xxv_mprs_rx_rst_n_onu, xxv_mprs_control.xxv_mprs_rx_rst_n_onu);
        bdmf_session_print(session, "xxv_mprs_tx_rst_n_onu = %u = 0x%x\n", xxv_mprs_control.xxv_mprs_tx_rst_n_onu, xxv_mprs_control.xxv_mprs_tx_rst_n_onu);
        bdmf_session_print(session, "xxv_mprs_rx_rst_n_0 = %u = 0x%x\n", xxv_mprs_control.xxv_mprs_rx_rst_n_0, xxv_mprs_control.xxv_mprs_rx_rst_n_0);
        bdmf_session_print(session, "xxv_mprs_tx_rst_n_0 = %u = 0x%x\n", xxv_mprs_control.xxv_mprs_tx_rst_n_0, xxv_mprs_control.xxv_mprs_tx_rst_n_0);
        break;
    }
    case BDMF_xxv_ecc_interrupt_status:
    {
        wan_mprs0_xxv_ecc_interrupt_status xxv_ecc_interrupt_status;
        err = ag_drv_wan_mprs0_xxv_ecc_interrupt_status_get(&xxv_ecc_interrupt_status);
        bdmf_session_print(session, "mprs_olt_rx_non_disc_anomaly_int = %u = 0x%x\n", xxv_ecc_interrupt_status.mprs_olt_rx_non_disc_anomaly_int, xxv_ecc_interrupt_status.mprs_olt_rx_non_disc_anomaly_int);
        bdmf_session_print(session, "mprs_olt_rx_disc_anomaly_int = %u = 0x%x\n", xxv_ecc_interrupt_status.mprs_olt_rx_disc_anomaly_int, xxv_ecc_interrupt_status.mprs_olt_rx_disc_anomaly_int);
        bdmf_session_print(session, "mprs_olt_tx_fifo_overrun_int = %u = 0x%x\n", xxv_ecc_interrupt_status.mprs_olt_tx_fifo_overrun_int, xxv_ecc_interrupt_status.mprs_olt_tx_fifo_overrun_int);
        bdmf_session_print(session, "mprs_onu_tx_fifo_overrun_int = %u = 0x%x\n", xxv_ecc_interrupt_status.mprs_onu_tx_fifo_overrun_int, xxv_ecc_interrupt_status.mprs_onu_tx_fifo_overrun_int);
        bdmf_session_print(session, "mprs_olt_tx_parity_misalign_int = %u = 0x%x\n", xxv_ecc_interrupt_status.mprs_olt_tx_parity_misalign_int, xxv_ecc_interrupt_status.mprs_olt_tx_parity_misalign_int);
        bdmf_session_print(session, "mprs_onu_tx_parity_misalign_int = %u = 0x%x\n", xxv_ecc_interrupt_status.mprs_onu_tx_parity_misalign_int, xxv_ecc_interrupt_status.mprs_onu_tx_parity_misalign_int);
        bdmf_session_print(session, "mprs_olt_tx_parity_insert_int = %u = 0x%x\n", xxv_ecc_interrupt_status.mprs_olt_tx_parity_insert_int, xxv_ecc_interrupt_status.mprs_olt_tx_parity_insert_int);
        bdmf_session_print(session, "mprs_onu_tx_parity_insert_int = %u = 0x%x\n", xxv_ecc_interrupt_status.mprs_onu_tx_parity_insert_int, xxv_ecc_interrupt_status.mprs_onu_tx_parity_insert_int);
        bdmf_session_print(session, "mprs_olt_rx_fifo_error_int = %u = 0x%x\n", xxv_ecc_interrupt_status.mprs_olt_rx_fifo_error_int, xxv_ecc_interrupt_status.mprs_olt_rx_fifo_error_int);
        bdmf_session_print(session, "mprs_onu_rx_fifo_error_int = %u = 0x%x\n", xxv_ecc_interrupt_status.mprs_onu_rx_fifo_error_int, xxv_ecc_interrupt_status.mprs_onu_rx_fifo_error_int);
        bdmf_session_print(session, "mprs_tx_onu_error_ev_int = %u = 0x%x\n", xxv_ecc_interrupt_status.mprs_tx_onu_error_ev_int, xxv_ecc_interrupt_status.mprs_tx_onu_error_ev_int);
        bdmf_session_print(session, "mprs_tx_0_error_ev_int = %u = 0x%x\n", xxv_ecc_interrupt_status.mprs_tx_0_error_ev_int, xxv_ecc_interrupt_status.mprs_tx_0_error_ev_int);
        break;
    }
    case BDMF_xxv_ecc_interrupt_mask:
    {
        wan_mprs0_xxv_ecc_interrupt_mask xxv_ecc_interrupt_mask;
        err = ag_drv_wan_mprs0_xxv_ecc_interrupt_mask_get(&xxv_ecc_interrupt_mask);
        bdmf_session_print(session, "mprs_olt_rx_non_disc_anomaly_int_mask = %u = 0x%x\n", xxv_ecc_interrupt_mask.mprs_olt_rx_non_disc_anomaly_int_mask, xxv_ecc_interrupt_mask.mprs_olt_rx_non_disc_anomaly_int_mask);
        bdmf_session_print(session, "mprs_olt_rx_disc_anomaly_int_mask = %u = 0x%x\n", xxv_ecc_interrupt_mask.mprs_olt_rx_disc_anomaly_int_mask, xxv_ecc_interrupt_mask.mprs_olt_rx_disc_anomaly_int_mask);
        bdmf_session_print(session, "mprs_olt_tx_fifo_overrun_int_mask = %u = 0x%x\n", xxv_ecc_interrupt_mask.mprs_olt_tx_fifo_overrun_int_mask, xxv_ecc_interrupt_mask.mprs_olt_tx_fifo_overrun_int_mask);
        bdmf_session_print(session, "mprs_onu_tx_fifo_overrun_int_mask = %u = 0x%x\n", xxv_ecc_interrupt_mask.mprs_onu_tx_fifo_overrun_int_mask, xxv_ecc_interrupt_mask.mprs_onu_tx_fifo_overrun_int_mask);
        bdmf_session_print(session, "mprs_olt_tx_parity_misalign_mask = %u = 0x%x\n", xxv_ecc_interrupt_mask.mprs_olt_tx_parity_misalign_mask, xxv_ecc_interrupt_mask.mprs_olt_tx_parity_misalign_mask);
        bdmf_session_print(session, "mprs_onu_tx_parity_misalign_mask = %u = 0x%x\n", xxv_ecc_interrupt_mask.mprs_onu_tx_parity_misalign_mask, xxv_ecc_interrupt_mask.mprs_onu_tx_parity_misalign_mask);
        bdmf_session_print(session, "mprs_olt_tx_parity_insert_mask = %u = 0x%x\n", xxv_ecc_interrupt_mask.mprs_olt_tx_parity_insert_mask, xxv_ecc_interrupt_mask.mprs_olt_tx_parity_insert_mask);
        bdmf_session_print(session, "mprs_onu_tx_parity_insert_mask = %u = 0x%x\n", xxv_ecc_interrupt_mask.mprs_onu_tx_parity_insert_mask, xxv_ecc_interrupt_mask.mprs_onu_tx_parity_insert_mask);
        bdmf_session_print(session, "mprs_olt_rx_fifo_error_mask = %u = 0x%x\n", xxv_ecc_interrupt_mask.mprs_olt_rx_fifo_error_mask, xxv_ecc_interrupt_mask.mprs_olt_rx_fifo_error_mask);
        bdmf_session_print(session, "mprs_onu_rx_fifo_error_mask = %u = 0x%x\n", xxv_ecc_interrupt_mask.mprs_onu_rx_fifo_error_mask, xxv_ecc_interrupt_mask.mprs_onu_rx_fifo_error_mask);
        bdmf_session_print(session, "mprs_tx_onu_error_ev_mask = %u = 0x%x\n", xxv_ecc_interrupt_mask.mprs_tx_onu_error_ev_mask, xxv_ecc_interrupt_mask.mprs_tx_onu_error_ev_mask);
        bdmf_session_print(session, "mprs_tx_0_error_ev_mask = %u = 0x%x\n", xxv_ecc_interrupt_mask.mprs_tx_0_error_ev_mask, xxv_ecc_interrupt_mask.mprs_tx_0_error_ev_mask);
        break;
    }
    case BDMF_xxv_data_port_command:
    {
        bdmf_boolean dataportbusy;
        uint8_t portselect;
        uint8_t portopcode;
        uint16_t portaddress;
        err = ag_drv_wan_mprs0_xxv_data_port_command_get(&dataportbusy, &portselect, &portopcode, &portaddress);
        bdmf_session_print(session, "dataportbusy = %u = 0x%x\n", dataportbusy, dataportbusy);
        bdmf_session_print(session, "portselect = %u = 0x%x\n", portselect, portselect);
        bdmf_session_print(session, "portopcode = %u = 0x%x\n", portopcode, portopcode);
        bdmf_session_print(session, "portaddress = %u = 0x%x\n", portaddress, portaddress);
        break;
    }
    case BDMF_xxv_data_port_0:
    {
        uint32_t portdata0;
        err = ag_drv_wan_mprs0_xxv_data_port_0_get(&portdata0);
        bdmf_session_print(session, "portdata0 = %u = 0x%x\n", portdata0, portdata0);
        break;
    }
    case BDMF_xxv_data_port_1:
    {
        uint32_t portdata1;
        err = ag_drv_wan_mprs0_xxv_data_port_1_get(&portdata1);
        bdmf_session_print(session, "portdata1 = %u = 0x%x\n", portdata1, portdata1);
        break;
    }
    case BDMF_xxv_data_port_2:
    {
        uint32_t portdata2;
        err = ag_drv_wan_mprs0_xxv_data_port_2_get(&portdata2);
        bdmf_session_print(session, "portdata2 = %u = 0x%x\n", portdata2, portdata2);
        break;
    }
    case BDMF_xxv_mprs_tx_fifo_ctl:
    {
        uint8_t cfg_tx_rd_offset_onu;
        uint8_t cfg_tx_rd_offset_0;
        err = ag_drv_wan_mprs0_xxv_mprs_tx_fifo_ctl_get(&cfg_tx_rd_offset_onu, &cfg_tx_rd_offset_0);
        bdmf_session_print(session, "cfg_tx_rd_offset_onu = %u = 0x%x\n", cfg_tx_rd_offset_onu, cfg_tx_rd_offset_onu);
        bdmf_session_print(session, "cfg_tx_rd_offset_0 = %u = 0x%x\n", cfg_tx_rd_offset_0, cfg_tx_rd_offset_0);
        break;
    }
    case BDMF_xxv_mprs_rx_fifo_ctl:
    {
        wan_mprs0_xxv_mprs_rx_fifo_ctl xxv_mprs_rx_fifo_ctl;
        err = ag_drv_wan_mprs0_xxv_mprs_rx_fifo_ctl_get(&xxv_mprs_rx_fifo_ctl);
        bdmf_session_print(session, "cfg_dis_esh_sync_onu = %u = 0x%x\n", xxv_mprs_rx_fifo_ctl.cfg_dis_esh_sync_onu, xxv_mprs_rx_fifo_ctl.cfg_dis_esh_sync_onu);
        bdmf_session_print(session, "cfg_dis_esh_sync_0 = %u = 0x%x\n", xxv_mprs_rx_fifo_ctl.cfg_dis_esh_sync_0, xxv_mprs_rx_fifo_ctl.cfg_dis_esh_sync_0);
        bdmf_session_print(session, "cfg_dis_ech_sync_onu = %u = 0x%x\n", xxv_mprs_rx_fifo_ctl.cfg_dis_ech_sync_onu, xxv_mprs_rx_fifo_ctl.cfg_dis_ech_sync_onu);
        bdmf_session_print(session, "cfg_dis_ech_sync_0 = %u = 0x%x\n", xxv_mprs_rx_fifo_ctl.cfg_dis_ech_sync_0, xxv_mprs_rx_fifo_ctl.cfg_dis_ech_sync_0);
        bdmf_session_print(session, "cfg_mprs_rx_bypass_onu = %u = 0x%x\n", xxv_mprs_rx_fifo_ctl.cfg_mprs_rx_bypass_onu, xxv_mprs_rx_fifo_ctl.cfg_mprs_rx_bypass_onu);
        bdmf_session_print(session, "cfg_mprs_rx_bypass_0 = %u = 0x%x\n", xxv_mprs_rx_fifo_ctl.cfg_mprs_rx_bypass_0, xxv_mprs_rx_fifo_ctl.cfg_mprs_rx_bypass_0);
        bdmf_session_print(session, "cfg_mprs_rx_frc_resync_onu = %u = 0x%x\n", xxv_mprs_rx_fifo_ctl.cfg_mprs_rx_frc_resync_onu, xxv_mprs_rx_fifo_ctl.cfg_mprs_rx_frc_resync_onu);
        bdmf_session_print(session, "cfg_epam_wr_adj_0 = %u = 0x%x\n", xxv_mprs_rx_fifo_ctl.cfg_epam_wr_adj_0, xxv_mprs_rx_fifo_ctl.cfg_epam_wr_adj_0);
        bdmf_session_print(session, "cfg_mpcp_rx_adj_0 = %u = 0x%x\n", xxv_mprs_rx_fifo_ctl.cfg_mpcp_rx_adj_0, xxv_mprs_rx_fifo_ctl.cfg_mpcp_rx_adj_0);
        break;
    }
    case BDMF_xxv_mprs_spare:
    {
        uint32_t cfg_xxv_mprs_spare_regs;
        err = ag_drv_wan_mprs0_xxv_mprs_spare_get(&cfg_xxv_mprs_spare_regs);
        bdmf_session_print(session, "cfg_xxv_mprs_spare_regs = %u = 0x%x\n", cfg_xxv_mprs_spare_regs, cfg_xxv_mprs_spare_regs);
        break;
    }
    case BDMF_xxv_disc_plid:
    {
        uint16_t cfgdiscplid_1;
        uint16_t cfgdiscplid_0;
        err = ag_drv_wan_mprs0_xxv_disc_plid_get(&cfgdiscplid_1, &cfgdiscplid_0);
        bdmf_session_print(session, "cfgdiscplid_1 = %u = 0x%x\n", cfgdiscplid_1, cfgdiscplid_1);
        bdmf_session_print(session, "cfgdiscplid_0 = %u = 0x%x\n", cfgdiscplid_0, cfgdiscplid_0);
        break;
    }
    case BDMF_xxv_mprs_global_mpcp_eq:
    {
        uint32_t glb_mpcp_eq;
        err = ag_drv_wan_mprs0_xxv_mprs_global_mpcp_eq_get(&glb_mpcp_eq);
        bdmf_session_print(session, "glb_mpcp_eq = %u = 0x%x\n", glb_mpcp_eq, glb_mpcp_eq);
        break;
    }
    case BDMF_xxv_olt_mprs_tx_esh_cnt:
    {
        uint16_t esh_olt_tx_cnt_stat;
        err = ag_drv_wan_mprs0_xxv_olt_mprs_tx_esh_cnt_get(&esh_olt_tx_cnt_stat);
        bdmf_session_print(session, "esh_olt_tx_cnt_stat = %u = 0x%x\n", esh_olt_tx_cnt_stat, esh_olt_tx_cnt_stat);
        break;
    }
    case BDMF_xxv_olt_mprs_tx_ech_cnt:
    {
        uint16_t ech_olt_tx_cnt_stat;
        err = ag_drv_wan_mprs0_xxv_olt_mprs_tx_ech_cnt_get(&ech_olt_tx_cnt_stat);
        bdmf_session_print(session, "ech_olt_tx_cnt_stat = %u = 0x%x\n", ech_olt_tx_cnt_stat, ech_olt_tx_cnt_stat);
        break;
    }
    case BDMF_xxv_olt_mprs_rx_esh_cnt:
    {
        uint16_t esh_olt_rx_cnt_stat;
        err = ag_drv_wan_mprs0_xxv_olt_mprs_rx_esh_cnt_get(&esh_olt_rx_cnt_stat);
        bdmf_session_print(session, "esh_olt_rx_cnt_stat = %u = 0x%x\n", esh_olt_rx_cnt_stat, esh_olt_rx_cnt_stat);
        break;
    }
    case BDMF_xxv_olt_mprs_rx_ech_cnt:
    {
        uint16_t ech_olt_rx_cnt_stat;
        err = ag_drv_wan_mprs0_xxv_olt_mprs_rx_ech_cnt_get(&ech_olt_rx_cnt_stat);
        bdmf_session_print(session, "ech_olt_rx_cnt_stat = %u = 0x%x\n", ech_olt_rx_cnt_stat, ech_olt_rx_cnt_stat);
        break;
    }
    case BDMF_xxv_onu_mprs_tx_esh_cnt:
    {
        uint16_t esh_onu_tx_cnt_stat;
        err = ag_drv_wan_mprs0_xxv_onu_mprs_tx_esh_cnt_get(&esh_onu_tx_cnt_stat);
        bdmf_session_print(session, "esh_onu_tx_cnt_stat = %u = 0x%x\n", esh_onu_tx_cnt_stat, esh_onu_tx_cnt_stat);
        break;
    }
    case BDMF_xxv_onu_mprs_tx_ech_cnt:
    {
        uint16_t ech_onu_tx_cnt_stat;
        err = ag_drv_wan_mprs0_xxv_onu_mprs_tx_ech_cnt_get(&ech_onu_tx_cnt_stat);
        bdmf_session_print(session, "ech_onu_tx_cnt_stat = %u = 0x%x\n", ech_onu_tx_cnt_stat, ech_onu_tx_cnt_stat);
        break;
    }
    case BDMF_xxv_onu_mprs_rx_esh_cnt:
    {
        uint16_t esh_onu_rx_cnt_stat;
        err = ag_drv_wan_mprs0_xxv_onu_mprs_rx_esh_cnt_get(&esh_onu_rx_cnt_stat);
        bdmf_session_print(session, "esh_onu_rx_cnt_stat = %u = 0x%x\n", esh_onu_rx_cnt_stat, esh_onu_rx_cnt_stat);
        break;
    }
    case BDMF_xxv_onu_mprs_rx_ech_cnt:
    {
        uint16_t ech_onu_rx_cnt_stat;
        err = ag_drv_wan_mprs0_xxv_onu_mprs_rx_ech_cnt_get(&ech_onu_rx_cnt_stat);
        bdmf_session_print(session, "ech_onu_rx_cnt_stat = %u = 0x%x\n", ech_onu_rx_cnt_stat, ech_onu_rx_cnt_stat);
        break;
    }
    case BDMF_xxv_mprs_rx_fifo_ctl_2:
    {
        wan_mprs0_xxv_mprs_rx_fifo_ctl_2 xxv_mprs_rx_fifo_ctl_2;
        err = ag_drv_wan_mprs0_xxv_mprs_rx_fifo_ctl_2_get(&xxv_mprs_rx_fifo_ctl_2);
        bdmf_session_print(session, "cfgraidiscardcnt_olt = %u = 0x%x\n", xxv_mprs_rx_fifo_ctl_2.cfgraidiscardcnt_olt, xxv_mprs_rx_fifo_ctl_2.cfgraidiscardcnt_olt);
        bdmf_session_print(session, "cfghalfthresh4rovrdet_olt = %u = 0x%x\n", xxv_mprs_rx_fifo_ctl_2.cfghalfthresh4rovrdet_olt, xxv_mprs_rx_fifo_ctl_2.cfghalfthresh4rovrdet_olt);
        bdmf_session_print(session, "cfgrovrprtctthresh_olt = %u = 0x%x\n", xxv_mprs_rx_fifo_ctl_2.cfgrovrprtctthresh_olt, xxv_mprs_rx_fifo_ctl_2.cfgrovrprtctthresh_olt);
        bdmf_session_print(session, "cfgdiscsyncptroffset_onu = %u = 0x%x\n", xxv_mprs_rx_fifo_ctl_2.cfgdiscsyncptroffset_onu, xxv_mprs_rx_fifo_ctl_2.cfgdiscsyncptroffset_onu);
        bdmf_session_print(session, "cfgdiscsyncptroffset_olt = %u = 0x%x\n", xxv_mprs_rx_fifo_ctl_2.cfgdiscsyncptroffset_olt, xxv_mprs_rx_fifo_ctl_2.cfgdiscsyncptroffset_olt);
        bdmf_session_print(session, "cfgenraidiscard_olt = %u = 0x%x\n", xxv_mprs_rx_fifo_ctl_2.cfgenraidiscard_olt, xxv_mprs_rx_fifo_ctl_2.cfgenraidiscard_olt);
        bdmf_session_print(session, "cfgenrovrprtct_olt = %u = 0x%x\n", xxv_mprs_rx_fifo_ctl_2.cfgenrovrprtct_olt, xxv_mprs_rx_fifo_ctl_2.cfgenrovrprtct_olt);
        bdmf_session_print(session, "cfgendiscplid_olt = %u = 0x%x\n", xxv_mprs_rx_fifo_ctl_2.cfgendiscplid_olt, xxv_mprs_rx_fifo_ctl_2.cfgendiscplid_olt);
        bdmf_session_print(session, "cfgendiscwindow_olt = %u = 0x%x\n", xxv_mprs_rx_fifo_ctl_2.cfgendiscwindow_olt, xxv_mprs_rx_fifo_ctl_2.cfgendiscwindow_olt);
        break;
    }
    case BDMF_xxv_mprs_rx_fifo_ctl_3:
    {
        wan_mprs0_xxv_mprs_rx_fifo_ctl_3 xxv_mprs_rx_fifo_ctl_3;
        err = ag_drv_wan_mprs0_xxv_mprs_rx_fifo_ctl_3_get(&xxv_mprs_rx_fifo_ctl_3);
        bdmf_session_print(session, "cfgraififocenter_onu = %u = 0x%x\n", xxv_mprs_rx_fifo_ctl_3.cfgraififocenter_onu, xxv_mprs_rx_fifo_ctl_3.cfgraififocenter_onu);
        bdmf_session_print(session, "cfgieififocenter_onu = %u = 0x%x\n", xxv_mprs_rx_fifo_ctl_3.cfgieififocenter_onu, xxv_mprs_rx_fifo_ctl_3.cfgieififocenter_onu);
        bdmf_session_print(session, "cfghalfthresh4rovrdet_onu = %u = 0x%x\n", xxv_mprs_rx_fifo_ctl_3.cfghalfthresh4rovrdet_onu, xxv_mprs_rx_fifo_ctl_3.cfghalfthresh4rovrdet_onu);
        bdmf_session_print(session, "cfgrovrprtctthresh_onu = %u = 0x%x\n", xxv_mprs_rx_fifo_ctl_3.cfgrovrprtctthresh_onu, xxv_mprs_rx_fifo_ctl_3.cfgrovrprtctthresh_onu);
        bdmf_session_print(session, "cfgenpcsraidiscard_onu = %u = 0x%x\n", xxv_mprs_rx_fifo_ctl_3.cfgenpcsraidiscard_onu, xxv_mprs_rx_fifo_ctl_3.cfgenpcsraidiscard_onu);
        bdmf_session_print(session, "cfgenpcsieidiscard_onu = %u = 0x%x\n", xxv_mprs_rx_fifo_ctl_3.cfgenpcsieidiscard_onu, xxv_mprs_rx_fifo_ctl_3.cfgenpcsieidiscard_onu);
        bdmf_session_print(session, "cfgenrovrprtct_onu = %u = 0x%x\n", xxv_mprs_rx_fifo_ctl_3.cfgenrovrprtct_onu, xxv_mprs_rx_fifo_ctl_3.cfgenrovrprtct_onu);
        break;
    }
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

static int bcm_wan_mprs0_cli_test(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_test_method m = parm[0].value.unumber;
    bdmf_error_t err = BDMF_ERR_OK;

    {
        wan_mprs0_xxv_mprs_control xxv_mprs_control = {.cfgencrc8bitflip=gtmv(m, 1), .cfg_en_mprs_lpbk_onu=gtmv(m, 1), .cfg_en_fec_onu=gtmv(m, 1), .cfg_en_p2p=gtmv(m, 1), .cfg_en_mprs_lpbk_0=gtmv(m, 1), .cfg_en_fec_0=gtmv(m, 1), .xxv_not_ready=gtmv(m, 1), .xxv_mprs_ram_rst_n=gtmv(m, 1), .xxv_mprs_rx_rst_n_onu=gtmv(m, 1), .xxv_mprs_tx_rst_n_onu=gtmv(m, 1), .xxv_mprs_rx_rst_n_0=gtmv(m, 1), .xxv_mprs_tx_rst_n_0=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_mprs_control_set( %u %u %u %u %u %u %u %u %u %u %u %u)\n", xxv_mprs_control.cfgencrc8bitflip, xxv_mprs_control.cfg_en_mprs_lpbk_onu, xxv_mprs_control.cfg_en_fec_onu, xxv_mprs_control.cfg_en_p2p, xxv_mprs_control.cfg_en_mprs_lpbk_0, xxv_mprs_control.cfg_en_fec_0, xxv_mprs_control.xxv_not_ready, xxv_mprs_control.xxv_mprs_ram_rst_n, xxv_mprs_control.xxv_mprs_rx_rst_n_onu, xxv_mprs_control.xxv_mprs_tx_rst_n_onu, xxv_mprs_control.xxv_mprs_rx_rst_n_0, xxv_mprs_control.xxv_mprs_tx_rst_n_0);
        if(!err) ag_drv_wan_mprs0_xxv_mprs_control_set(&xxv_mprs_control);
        if(!err) ag_drv_wan_mprs0_xxv_mprs_control_get( &xxv_mprs_control);
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_mprs_control_get( %u %u %u %u %u %u %u %u %u %u %u %u)\n", xxv_mprs_control.cfgencrc8bitflip, xxv_mprs_control.cfg_en_mprs_lpbk_onu, xxv_mprs_control.cfg_en_fec_onu, xxv_mprs_control.cfg_en_p2p, xxv_mprs_control.cfg_en_mprs_lpbk_0, xxv_mprs_control.cfg_en_fec_0, xxv_mprs_control.xxv_not_ready, xxv_mprs_control.xxv_mprs_ram_rst_n, xxv_mprs_control.xxv_mprs_rx_rst_n_onu, xxv_mprs_control.xxv_mprs_tx_rst_n_onu, xxv_mprs_control.xxv_mprs_rx_rst_n_0, xxv_mprs_control.xxv_mprs_tx_rst_n_0);
        if(err || xxv_mprs_control.cfgencrc8bitflip!=gtmv(m, 1) || xxv_mprs_control.cfg_en_mprs_lpbk_onu!=gtmv(m, 1) || xxv_mprs_control.cfg_en_fec_onu!=gtmv(m, 1) || xxv_mprs_control.cfg_en_p2p!=gtmv(m, 1) || xxv_mprs_control.cfg_en_mprs_lpbk_0!=gtmv(m, 1) || xxv_mprs_control.cfg_en_fec_0!=gtmv(m, 1) || xxv_mprs_control.xxv_not_ready!=gtmv(m, 1) || xxv_mprs_control.xxv_mprs_ram_rst_n!=gtmv(m, 1) || xxv_mprs_control.xxv_mprs_rx_rst_n_onu!=gtmv(m, 1) || xxv_mprs_control.xxv_mprs_tx_rst_n_onu!=gtmv(m, 1) || xxv_mprs_control.xxv_mprs_rx_rst_n_0!=gtmv(m, 1) || xxv_mprs_control.xxv_mprs_tx_rst_n_0!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        wan_mprs0_xxv_ecc_interrupt_status xxv_ecc_interrupt_status = {.mprs_olt_rx_non_disc_anomaly_int=gtmv(m, 1), .mprs_olt_rx_disc_anomaly_int=gtmv(m, 1), .mprs_olt_tx_fifo_overrun_int=gtmv(m, 1), .mprs_onu_tx_fifo_overrun_int=gtmv(m, 1), .mprs_olt_tx_parity_misalign_int=gtmv(m, 1), .mprs_onu_tx_parity_misalign_int=gtmv(m, 1), .mprs_olt_tx_parity_insert_int=gtmv(m, 1), .mprs_onu_tx_parity_insert_int=gtmv(m, 1), .mprs_olt_rx_fifo_error_int=gtmv(m, 1), .mprs_onu_rx_fifo_error_int=gtmv(m, 1), .mprs_tx_onu_error_ev_int=gtmv(m, 1), .mprs_tx_0_error_ev_int=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_ecc_interrupt_status_set( %u %u %u %u %u %u %u %u %u %u %u %u)\n", xxv_ecc_interrupt_status.mprs_olt_rx_non_disc_anomaly_int, xxv_ecc_interrupt_status.mprs_olt_rx_disc_anomaly_int, xxv_ecc_interrupt_status.mprs_olt_tx_fifo_overrun_int, xxv_ecc_interrupt_status.mprs_onu_tx_fifo_overrun_int, xxv_ecc_interrupt_status.mprs_olt_tx_parity_misalign_int, xxv_ecc_interrupt_status.mprs_onu_tx_parity_misalign_int, xxv_ecc_interrupt_status.mprs_olt_tx_parity_insert_int, xxv_ecc_interrupt_status.mprs_onu_tx_parity_insert_int, xxv_ecc_interrupt_status.mprs_olt_rx_fifo_error_int, xxv_ecc_interrupt_status.mprs_onu_rx_fifo_error_int, xxv_ecc_interrupt_status.mprs_tx_onu_error_ev_int, xxv_ecc_interrupt_status.mprs_tx_0_error_ev_int);
        if(!err) ag_drv_wan_mprs0_xxv_ecc_interrupt_status_set(&xxv_ecc_interrupt_status);
        if(!err) ag_drv_wan_mprs0_xxv_ecc_interrupt_status_get( &xxv_ecc_interrupt_status);
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_ecc_interrupt_status_get( %u %u %u %u %u %u %u %u %u %u %u %u)\n", xxv_ecc_interrupt_status.mprs_olt_rx_non_disc_anomaly_int, xxv_ecc_interrupt_status.mprs_olt_rx_disc_anomaly_int, xxv_ecc_interrupt_status.mprs_olt_tx_fifo_overrun_int, xxv_ecc_interrupt_status.mprs_onu_tx_fifo_overrun_int, xxv_ecc_interrupt_status.mprs_olt_tx_parity_misalign_int, xxv_ecc_interrupt_status.mprs_onu_tx_parity_misalign_int, xxv_ecc_interrupt_status.mprs_olt_tx_parity_insert_int, xxv_ecc_interrupt_status.mprs_onu_tx_parity_insert_int, xxv_ecc_interrupt_status.mprs_olt_rx_fifo_error_int, xxv_ecc_interrupt_status.mprs_onu_rx_fifo_error_int, xxv_ecc_interrupt_status.mprs_tx_onu_error_ev_int, xxv_ecc_interrupt_status.mprs_tx_0_error_ev_int);
        if(err || xxv_ecc_interrupt_status.mprs_olt_rx_non_disc_anomaly_int!=gtmv(m, 1) || xxv_ecc_interrupt_status.mprs_olt_rx_disc_anomaly_int!=gtmv(m, 1) || xxv_ecc_interrupt_status.mprs_olt_tx_fifo_overrun_int!=gtmv(m, 1) || xxv_ecc_interrupt_status.mprs_onu_tx_fifo_overrun_int!=gtmv(m, 1) || xxv_ecc_interrupt_status.mprs_olt_tx_parity_misalign_int!=gtmv(m, 1) || xxv_ecc_interrupt_status.mprs_onu_tx_parity_misalign_int!=gtmv(m, 1) || xxv_ecc_interrupt_status.mprs_olt_tx_parity_insert_int!=gtmv(m, 1) || xxv_ecc_interrupt_status.mprs_onu_tx_parity_insert_int!=gtmv(m, 1) || xxv_ecc_interrupt_status.mprs_olt_rx_fifo_error_int!=gtmv(m, 1) || xxv_ecc_interrupt_status.mprs_onu_rx_fifo_error_int!=gtmv(m, 1) || xxv_ecc_interrupt_status.mprs_tx_onu_error_ev_int!=gtmv(m, 1) || xxv_ecc_interrupt_status.mprs_tx_0_error_ev_int!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        wan_mprs0_xxv_ecc_interrupt_mask xxv_ecc_interrupt_mask = {.mprs_olt_rx_non_disc_anomaly_int_mask=gtmv(m, 1), .mprs_olt_rx_disc_anomaly_int_mask=gtmv(m, 1), .mprs_olt_tx_fifo_overrun_int_mask=gtmv(m, 1), .mprs_onu_tx_fifo_overrun_int_mask=gtmv(m, 1), .mprs_olt_tx_parity_misalign_mask=gtmv(m, 1), .mprs_onu_tx_parity_misalign_mask=gtmv(m, 1), .mprs_olt_tx_parity_insert_mask=gtmv(m, 1), .mprs_onu_tx_parity_insert_mask=gtmv(m, 1), .mprs_olt_rx_fifo_error_mask=gtmv(m, 1), .mprs_onu_rx_fifo_error_mask=gtmv(m, 1), .mprs_tx_onu_error_ev_mask=gtmv(m, 1), .mprs_tx_0_error_ev_mask=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_ecc_interrupt_mask_set( %u %u %u %u %u %u %u %u %u %u %u %u)\n", xxv_ecc_interrupt_mask.mprs_olt_rx_non_disc_anomaly_int_mask, xxv_ecc_interrupt_mask.mprs_olt_rx_disc_anomaly_int_mask, xxv_ecc_interrupt_mask.mprs_olt_tx_fifo_overrun_int_mask, xxv_ecc_interrupt_mask.mprs_onu_tx_fifo_overrun_int_mask, xxv_ecc_interrupt_mask.mprs_olt_tx_parity_misalign_mask, xxv_ecc_interrupt_mask.mprs_onu_tx_parity_misalign_mask, xxv_ecc_interrupt_mask.mprs_olt_tx_parity_insert_mask, xxv_ecc_interrupt_mask.mprs_onu_tx_parity_insert_mask, xxv_ecc_interrupt_mask.mprs_olt_rx_fifo_error_mask, xxv_ecc_interrupt_mask.mprs_onu_rx_fifo_error_mask, xxv_ecc_interrupt_mask.mprs_tx_onu_error_ev_mask, xxv_ecc_interrupt_mask.mprs_tx_0_error_ev_mask);
        if(!err) ag_drv_wan_mprs0_xxv_ecc_interrupt_mask_set(&xxv_ecc_interrupt_mask);
        if(!err) ag_drv_wan_mprs0_xxv_ecc_interrupt_mask_get( &xxv_ecc_interrupt_mask);
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_ecc_interrupt_mask_get( %u %u %u %u %u %u %u %u %u %u %u %u)\n", xxv_ecc_interrupt_mask.mprs_olt_rx_non_disc_anomaly_int_mask, xxv_ecc_interrupt_mask.mprs_olt_rx_disc_anomaly_int_mask, xxv_ecc_interrupt_mask.mprs_olt_tx_fifo_overrun_int_mask, xxv_ecc_interrupt_mask.mprs_onu_tx_fifo_overrun_int_mask, xxv_ecc_interrupt_mask.mprs_olt_tx_parity_misalign_mask, xxv_ecc_interrupt_mask.mprs_onu_tx_parity_misalign_mask, xxv_ecc_interrupt_mask.mprs_olt_tx_parity_insert_mask, xxv_ecc_interrupt_mask.mprs_onu_tx_parity_insert_mask, xxv_ecc_interrupt_mask.mprs_olt_rx_fifo_error_mask, xxv_ecc_interrupt_mask.mprs_onu_rx_fifo_error_mask, xxv_ecc_interrupt_mask.mprs_tx_onu_error_ev_mask, xxv_ecc_interrupt_mask.mprs_tx_0_error_ev_mask);
        if(err || xxv_ecc_interrupt_mask.mprs_olt_rx_non_disc_anomaly_int_mask!=gtmv(m, 1) || xxv_ecc_interrupt_mask.mprs_olt_rx_disc_anomaly_int_mask!=gtmv(m, 1) || xxv_ecc_interrupt_mask.mprs_olt_tx_fifo_overrun_int_mask!=gtmv(m, 1) || xxv_ecc_interrupt_mask.mprs_onu_tx_fifo_overrun_int_mask!=gtmv(m, 1) || xxv_ecc_interrupt_mask.mprs_olt_tx_parity_misalign_mask!=gtmv(m, 1) || xxv_ecc_interrupt_mask.mprs_onu_tx_parity_misalign_mask!=gtmv(m, 1) || xxv_ecc_interrupt_mask.mprs_olt_tx_parity_insert_mask!=gtmv(m, 1) || xxv_ecc_interrupt_mask.mprs_onu_tx_parity_insert_mask!=gtmv(m, 1) || xxv_ecc_interrupt_mask.mprs_olt_rx_fifo_error_mask!=gtmv(m, 1) || xxv_ecc_interrupt_mask.mprs_onu_rx_fifo_error_mask!=gtmv(m, 1) || xxv_ecc_interrupt_mask.mprs_tx_onu_error_ev_mask!=gtmv(m, 1) || xxv_ecc_interrupt_mask.mprs_tx_0_error_ev_mask!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean dataportbusy=gtmv(m, 1);
        uint8_t portselect=gtmv(m, 6);
        uint8_t portopcode=gtmv(m, 8);
        uint16_t portaddress=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_data_port_command_set( %u %u %u %u)\n", dataportbusy, portselect, portopcode, portaddress);
        if(!err) ag_drv_wan_mprs0_xxv_data_port_command_set(dataportbusy, portselect, portopcode, portaddress);
        if(!err) ag_drv_wan_mprs0_xxv_data_port_command_get( &dataportbusy, &portselect, &portopcode, &portaddress);
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_data_port_command_get( %u %u %u %u)\n", dataportbusy, portselect, portopcode, portaddress);
        if(err || dataportbusy!=gtmv(m, 1) || portselect!=gtmv(m, 6) || portopcode!=gtmv(m, 8) || portaddress!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t portdata0=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_data_port_0_set( %u)\n", portdata0);
        if(!err) ag_drv_wan_mprs0_xxv_data_port_0_set(portdata0);
        if(!err) ag_drv_wan_mprs0_xxv_data_port_0_get( &portdata0);
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_data_port_0_get( %u)\n", portdata0);
        if(err || portdata0!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t portdata1=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_data_port_1_set( %u)\n", portdata1);
        if(!err) ag_drv_wan_mprs0_xxv_data_port_1_set(portdata1);
        if(!err) ag_drv_wan_mprs0_xxv_data_port_1_get( &portdata1);
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_data_port_1_get( %u)\n", portdata1);
        if(err || portdata1!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t portdata2=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_data_port_2_set( %u)\n", portdata2);
        if(!err) ag_drv_wan_mprs0_xxv_data_port_2_set(portdata2);
        if(!err) ag_drv_wan_mprs0_xxv_data_port_2_get( &portdata2);
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_data_port_2_get( %u)\n", portdata2);
        if(err || portdata2!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint8_t cfg_tx_rd_offset_onu=gtmv(m, 8);
        uint8_t cfg_tx_rd_offset_0=gtmv(m, 8);
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_mprs_tx_fifo_ctl_set( %u %u)\n", cfg_tx_rd_offset_onu, cfg_tx_rd_offset_0);
        if(!err) ag_drv_wan_mprs0_xxv_mprs_tx_fifo_ctl_set(cfg_tx_rd_offset_onu, cfg_tx_rd_offset_0);
        if(!err) ag_drv_wan_mprs0_xxv_mprs_tx_fifo_ctl_get( &cfg_tx_rd_offset_onu, &cfg_tx_rd_offset_0);
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_mprs_tx_fifo_ctl_get( %u %u)\n", cfg_tx_rd_offset_onu, cfg_tx_rd_offset_0);
        if(err || cfg_tx_rd_offset_onu!=gtmv(m, 8) || cfg_tx_rd_offset_0!=gtmv(m, 8))
            return err ? err : BDMF_ERR_IO;
    }
    {
        wan_mprs0_xxv_mprs_rx_fifo_ctl xxv_mprs_rx_fifo_ctl = {.cfg_dis_esh_sync_onu=gtmv(m, 1), .cfg_dis_esh_sync_0=gtmv(m, 1), .cfg_dis_ech_sync_onu=gtmv(m, 1), .cfg_dis_ech_sync_0=gtmv(m, 1), .cfg_mprs_rx_bypass_onu=gtmv(m, 1), .cfg_mprs_rx_bypass_0=gtmv(m, 1), .cfg_mprs_rx_frc_resync_onu=gtmv(m, 1), .cfg_epam_wr_adj_0=gtmv(m, 6), .cfg_mpcp_rx_adj_0=gtmv(m, 6)};
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_mprs_rx_fifo_ctl_set( %u %u %u %u %u %u %u %u %u)\n", xxv_mprs_rx_fifo_ctl.cfg_dis_esh_sync_onu, xxv_mprs_rx_fifo_ctl.cfg_dis_esh_sync_0, xxv_mprs_rx_fifo_ctl.cfg_dis_ech_sync_onu, xxv_mprs_rx_fifo_ctl.cfg_dis_ech_sync_0, xxv_mprs_rx_fifo_ctl.cfg_mprs_rx_bypass_onu, xxv_mprs_rx_fifo_ctl.cfg_mprs_rx_bypass_0, xxv_mprs_rx_fifo_ctl.cfg_mprs_rx_frc_resync_onu, xxv_mprs_rx_fifo_ctl.cfg_epam_wr_adj_0, xxv_mprs_rx_fifo_ctl.cfg_mpcp_rx_adj_0);
        if(!err) ag_drv_wan_mprs0_xxv_mprs_rx_fifo_ctl_set(&xxv_mprs_rx_fifo_ctl);
        if(!err) ag_drv_wan_mprs0_xxv_mprs_rx_fifo_ctl_get( &xxv_mprs_rx_fifo_ctl);
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_mprs_rx_fifo_ctl_get( %u %u %u %u %u %u %u %u %u)\n", xxv_mprs_rx_fifo_ctl.cfg_dis_esh_sync_onu, xxv_mprs_rx_fifo_ctl.cfg_dis_esh_sync_0, xxv_mprs_rx_fifo_ctl.cfg_dis_ech_sync_onu, xxv_mprs_rx_fifo_ctl.cfg_dis_ech_sync_0, xxv_mprs_rx_fifo_ctl.cfg_mprs_rx_bypass_onu, xxv_mprs_rx_fifo_ctl.cfg_mprs_rx_bypass_0, xxv_mprs_rx_fifo_ctl.cfg_mprs_rx_frc_resync_onu, xxv_mprs_rx_fifo_ctl.cfg_epam_wr_adj_0, xxv_mprs_rx_fifo_ctl.cfg_mpcp_rx_adj_0);
        if(err || xxv_mprs_rx_fifo_ctl.cfg_dis_esh_sync_onu!=gtmv(m, 1) || xxv_mprs_rx_fifo_ctl.cfg_dis_esh_sync_0!=gtmv(m, 1) || xxv_mprs_rx_fifo_ctl.cfg_dis_ech_sync_onu!=gtmv(m, 1) || xxv_mprs_rx_fifo_ctl.cfg_dis_ech_sync_0!=gtmv(m, 1) || xxv_mprs_rx_fifo_ctl.cfg_mprs_rx_bypass_onu!=gtmv(m, 1) || xxv_mprs_rx_fifo_ctl.cfg_mprs_rx_bypass_0!=gtmv(m, 1) || xxv_mprs_rx_fifo_ctl.cfg_mprs_rx_frc_resync_onu!=gtmv(m, 1) || xxv_mprs_rx_fifo_ctl.cfg_epam_wr_adj_0!=gtmv(m, 6) || xxv_mprs_rx_fifo_ctl.cfg_mpcp_rx_adj_0!=gtmv(m, 6))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_xxv_mprs_spare_regs=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_mprs_spare_set( %u)\n", cfg_xxv_mprs_spare_regs);
        if(!err) ag_drv_wan_mprs0_xxv_mprs_spare_set(cfg_xxv_mprs_spare_regs);
        if(!err) ag_drv_wan_mprs0_xxv_mprs_spare_get( &cfg_xxv_mprs_spare_regs);
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_mprs_spare_get( %u)\n", cfg_xxv_mprs_spare_regs);
        if(err || cfg_xxv_mprs_spare_regs!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t cfgdiscplid_1=gtmv(m, 16);
        uint16_t cfgdiscplid_0=gtmv(m, 16);
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_disc_plid_set( %u %u)\n", cfgdiscplid_1, cfgdiscplid_0);
        if(!err) ag_drv_wan_mprs0_xxv_disc_plid_set(cfgdiscplid_1, cfgdiscplid_0);
        if(!err) ag_drv_wan_mprs0_xxv_disc_plid_get( &cfgdiscplid_1, &cfgdiscplid_0);
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_disc_plid_get( %u %u)\n", cfgdiscplid_1, cfgdiscplid_0);
        if(err || cfgdiscplid_1!=gtmv(m, 16) || cfgdiscplid_0!=gtmv(m, 16))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t glb_mpcp_eq=gtmv(m, 32);
        if(!err) ag_drv_wan_mprs0_xxv_mprs_global_mpcp_eq_get( &glb_mpcp_eq);
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_mprs_global_mpcp_eq_get( %u)\n", glb_mpcp_eq);
    }
    {
        uint16_t esh_olt_tx_cnt_stat=gtmv(m, 16);
        if(!err) ag_drv_wan_mprs0_xxv_olt_mprs_tx_esh_cnt_get( &esh_olt_tx_cnt_stat);
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_olt_mprs_tx_esh_cnt_get( %u)\n", esh_olt_tx_cnt_stat);
    }
    {
        uint16_t ech_olt_tx_cnt_stat=gtmv(m, 16);
        if(!err) ag_drv_wan_mprs0_xxv_olt_mprs_tx_ech_cnt_get( &ech_olt_tx_cnt_stat);
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_olt_mprs_tx_ech_cnt_get( %u)\n", ech_olt_tx_cnt_stat);
    }
    {
        uint16_t esh_olt_rx_cnt_stat=gtmv(m, 16);
        if(!err) ag_drv_wan_mprs0_xxv_olt_mprs_rx_esh_cnt_get( &esh_olt_rx_cnt_stat);
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_olt_mprs_rx_esh_cnt_get( %u)\n", esh_olt_rx_cnt_stat);
    }
    {
        uint16_t ech_olt_rx_cnt_stat=gtmv(m, 16);
        if(!err) ag_drv_wan_mprs0_xxv_olt_mprs_rx_ech_cnt_get( &ech_olt_rx_cnt_stat);
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_olt_mprs_rx_ech_cnt_get( %u)\n", ech_olt_rx_cnt_stat);
    }
    {
        uint16_t esh_onu_tx_cnt_stat=gtmv(m, 16);
        if(!err) ag_drv_wan_mprs0_xxv_onu_mprs_tx_esh_cnt_get( &esh_onu_tx_cnt_stat);
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_onu_mprs_tx_esh_cnt_get( %u)\n", esh_onu_tx_cnt_stat);
    }
    {
        uint16_t ech_onu_tx_cnt_stat=gtmv(m, 16);
        if(!err) ag_drv_wan_mprs0_xxv_onu_mprs_tx_ech_cnt_get( &ech_onu_tx_cnt_stat);
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_onu_mprs_tx_ech_cnt_get( %u)\n", ech_onu_tx_cnt_stat);
    }
    {
        uint16_t esh_onu_rx_cnt_stat=gtmv(m, 16);
        if(!err) ag_drv_wan_mprs0_xxv_onu_mprs_rx_esh_cnt_get( &esh_onu_rx_cnt_stat);
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_onu_mprs_rx_esh_cnt_get( %u)\n", esh_onu_rx_cnt_stat);
    }
    {
        uint16_t ech_onu_rx_cnt_stat=gtmv(m, 16);
        if(!err) ag_drv_wan_mprs0_xxv_onu_mprs_rx_ech_cnt_get( &ech_onu_rx_cnt_stat);
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_onu_mprs_rx_ech_cnt_get( %u)\n", ech_onu_rx_cnt_stat);
    }
    {
        wan_mprs0_xxv_mprs_rx_fifo_ctl_2 xxv_mprs_rx_fifo_ctl_2 = {.cfgraidiscardcnt_olt=gtmv(m, 4), .cfghalfthresh4rovrdet_olt=gtmv(m, 6), .cfgrovrprtctthresh_olt=gtmv(m, 6), .cfgdiscsyncptroffset_onu=gtmv(m, 6), .cfgdiscsyncptroffset_olt=gtmv(m, 6), .cfgenraidiscard_olt=gtmv(m, 1), .cfgenrovrprtct_olt=gtmv(m, 1), .cfgendiscplid_olt=gtmv(m, 1), .cfgendiscwindow_olt=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_mprs_rx_fifo_ctl_2_set( %u %u %u %u %u %u %u %u %u)\n", xxv_mprs_rx_fifo_ctl_2.cfgraidiscardcnt_olt, xxv_mprs_rx_fifo_ctl_2.cfghalfthresh4rovrdet_olt, xxv_mprs_rx_fifo_ctl_2.cfgrovrprtctthresh_olt, xxv_mprs_rx_fifo_ctl_2.cfgdiscsyncptroffset_onu, xxv_mprs_rx_fifo_ctl_2.cfgdiscsyncptroffset_olt, xxv_mprs_rx_fifo_ctl_2.cfgenraidiscard_olt, xxv_mprs_rx_fifo_ctl_2.cfgenrovrprtct_olt, xxv_mprs_rx_fifo_ctl_2.cfgendiscplid_olt, xxv_mprs_rx_fifo_ctl_2.cfgendiscwindow_olt);
        if(!err) ag_drv_wan_mprs0_xxv_mprs_rx_fifo_ctl_2_set(&xxv_mprs_rx_fifo_ctl_2);
        if(!err) ag_drv_wan_mprs0_xxv_mprs_rx_fifo_ctl_2_get( &xxv_mprs_rx_fifo_ctl_2);
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_mprs_rx_fifo_ctl_2_get( %u %u %u %u %u %u %u %u %u)\n", xxv_mprs_rx_fifo_ctl_2.cfgraidiscardcnt_olt, xxv_mprs_rx_fifo_ctl_2.cfghalfthresh4rovrdet_olt, xxv_mprs_rx_fifo_ctl_2.cfgrovrprtctthresh_olt, xxv_mprs_rx_fifo_ctl_2.cfgdiscsyncptroffset_onu, xxv_mprs_rx_fifo_ctl_2.cfgdiscsyncptroffset_olt, xxv_mprs_rx_fifo_ctl_2.cfgenraidiscard_olt, xxv_mprs_rx_fifo_ctl_2.cfgenrovrprtct_olt, xxv_mprs_rx_fifo_ctl_2.cfgendiscplid_olt, xxv_mprs_rx_fifo_ctl_2.cfgendiscwindow_olt);
        if(err || xxv_mprs_rx_fifo_ctl_2.cfgraidiscardcnt_olt!=gtmv(m, 4) || xxv_mprs_rx_fifo_ctl_2.cfghalfthresh4rovrdet_olt!=gtmv(m, 6) || xxv_mprs_rx_fifo_ctl_2.cfgrovrprtctthresh_olt!=gtmv(m, 6) || xxv_mprs_rx_fifo_ctl_2.cfgdiscsyncptroffset_onu!=gtmv(m, 6) || xxv_mprs_rx_fifo_ctl_2.cfgdiscsyncptroffset_olt!=gtmv(m, 6) || xxv_mprs_rx_fifo_ctl_2.cfgenraidiscard_olt!=gtmv(m, 1) || xxv_mprs_rx_fifo_ctl_2.cfgenrovrprtct_olt!=gtmv(m, 1) || xxv_mprs_rx_fifo_ctl_2.cfgendiscplid_olt!=gtmv(m, 1) || xxv_mprs_rx_fifo_ctl_2.cfgendiscwindow_olt!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        wan_mprs0_xxv_mprs_rx_fifo_ctl_3 xxv_mprs_rx_fifo_ctl_3 = {.cfgraififocenter_onu=gtmv(m, 6), .cfgieififocenter_onu=gtmv(m, 6), .cfghalfthresh4rovrdet_onu=gtmv(m, 6), .cfgrovrprtctthresh_onu=gtmv(m, 6), .cfgenpcsraidiscard_onu=gtmv(m, 1), .cfgenpcsieidiscard_onu=gtmv(m, 1), .cfgenrovrprtct_onu=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_mprs_rx_fifo_ctl_3_set( %u %u %u %u %u %u %u)\n", xxv_mprs_rx_fifo_ctl_3.cfgraififocenter_onu, xxv_mprs_rx_fifo_ctl_3.cfgieififocenter_onu, xxv_mprs_rx_fifo_ctl_3.cfghalfthresh4rovrdet_onu, xxv_mprs_rx_fifo_ctl_3.cfgrovrprtctthresh_onu, xxv_mprs_rx_fifo_ctl_3.cfgenpcsraidiscard_onu, xxv_mprs_rx_fifo_ctl_3.cfgenpcsieidiscard_onu, xxv_mprs_rx_fifo_ctl_3.cfgenrovrprtct_onu);
        if(!err) ag_drv_wan_mprs0_xxv_mprs_rx_fifo_ctl_3_set(&xxv_mprs_rx_fifo_ctl_3);
        if(!err) ag_drv_wan_mprs0_xxv_mprs_rx_fifo_ctl_3_get( &xxv_mprs_rx_fifo_ctl_3);
        if(!err) bdmf_session_print(session, "ag_drv_wan_mprs0_xxv_mprs_rx_fifo_ctl_3_get( %u %u %u %u %u %u %u)\n", xxv_mprs_rx_fifo_ctl_3.cfgraififocenter_onu, xxv_mprs_rx_fifo_ctl_3.cfgieififocenter_onu, xxv_mprs_rx_fifo_ctl_3.cfghalfthresh4rovrdet_onu, xxv_mprs_rx_fifo_ctl_3.cfgrovrprtctthresh_onu, xxv_mprs_rx_fifo_ctl_3.cfgenpcsraidiscard_onu, xxv_mprs_rx_fifo_ctl_3.cfgenpcsieidiscard_onu, xxv_mprs_rx_fifo_ctl_3.cfgenrovrprtct_onu);
        if(err || xxv_mprs_rx_fifo_ctl_3.cfgraififocenter_onu!=gtmv(m, 6) || xxv_mprs_rx_fifo_ctl_3.cfgieififocenter_onu!=gtmv(m, 6) || xxv_mprs_rx_fifo_ctl_3.cfghalfthresh4rovrdet_onu!=gtmv(m, 6) || xxv_mprs_rx_fifo_ctl_3.cfgrovrprtctthresh_onu!=gtmv(m, 6) || xxv_mprs_rx_fifo_ctl_3.cfgenpcsraidiscard_onu!=gtmv(m, 1) || xxv_mprs_rx_fifo_ctl_3.cfgenpcsieidiscard_onu!=gtmv(m, 1) || xxv_mprs_rx_fifo_ctl_3.cfgenrovrprtct_onu!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    return err;
}

static int bcm_wan_mprs0_cli_address(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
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
    case bdmf_address_xxv_mprs_control : reg = &RU_REG(WAN_MPRS0, XXV_MPRS_CONTROL); blk = &RU_BLK(WAN_MPRS0); break;
    case bdmf_address_xxv_ecc_interrupt_status : reg = &RU_REG(WAN_MPRS0, XXV_ECC_INTERRUPT_STATUS); blk = &RU_BLK(WAN_MPRS0); break;
    case bdmf_address_xxv_ecc_interrupt_mask : reg = &RU_REG(WAN_MPRS0, XXV_ECC_INTERRUPT_MASK); blk = &RU_BLK(WAN_MPRS0); break;
    case bdmf_address_xxv_data_port_command : reg = &RU_REG(WAN_MPRS0, XXV_DATA_PORT_COMMAND); blk = &RU_BLK(WAN_MPRS0); break;
    case bdmf_address_xxv_data_port_0 : reg = &RU_REG(WAN_MPRS0, XXV_DATA_PORT_0); blk = &RU_BLK(WAN_MPRS0); break;
    case bdmf_address_xxv_data_port_1 : reg = &RU_REG(WAN_MPRS0, XXV_DATA_PORT_1); blk = &RU_BLK(WAN_MPRS0); break;
    case bdmf_address_xxv_data_port_2 : reg = &RU_REG(WAN_MPRS0, XXV_DATA_PORT_2); blk = &RU_BLK(WAN_MPRS0); break;
    case bdmf_address_xxv_mprs_tx_fifo_ctl : reg = &RU_REG(WAN_MPRS0, XXV_MPRS_TX_FIFO_CTL); blk = &RU_BLK(WAN_MPRS0); break;
    case bdmf_address_xxv_mprs_rx_fifo_ctl : reg = &RU_REG(WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL); blk = &RU_BLK(WAN_MPRS0); break;
    case bdmf_address_xxv_mprs_spare : reg = &RU_REG(WAN_MPRS0, XXV_MPRS_SPARE); blk = &RU_BLK(WAN_MPRS0); break;
    case bdmf_address_xxv_disc_plid : reg = &RU_REG(WAN_MPRS0, XXV_DISC_PLID); blk = &RU_BLK(WAN_MPRS0); break;
    case bdmf_address_xxv_mprs_global_mpcp_eq : reg = &RU_REG(WAN_MPRS0, XXV_MPRS_GLOBAL_MPCP_EQ); blk = &RU_BLK(WAN_MPRS0); break;
    case bdmf_address_xxv_olt_mprs_tx_esh_cnt : reg = &RU_REG(WAN_MPRS0, XXV_OLT_MPRS_TX_ESH_CNT); blk = &RU_BLK(WAN_MPRS0); break;
    case bdmf_address_xxv_olt_mprs_tx_ech_cnt : reg = &RU_REG(WAN_MPRS0, XXV_OLT_MPRS_TX_ECH_CNT); blk = &RU_BLK(WAN_MPRS0); break;
    case bdmf_address_xxv_olt_mprs_rx_esh_cnt : reg = &RU_REG(WAN_MPRS0, XXV_OLT_MPRS_RX_ESH_CNT); blk = &RU_BLK(WAN_MPRS0); break;
    case bdmf_address_xxv_olt_mprs_rx_ech_cnt : reg = &RU_REG(WAN_MPRS0, XXV_OLT_MPRS_RX_ECH_CNT); blk = &RU_BLK(WAN_MPRS0); break;
    case bdmf_address_xxv_onu_mprs_tx_esh_cnt : reg = &RU_REG(WAN_MPRS0, XXV_ONU_MPRS_TX_ESH_CNT); blk = &RU_BLK(WAN_MPRS0); break;
    case bdmf_address_xxv_onu_mprs_tx_ech_cnt : reg = &RU_REG(WAN_MPRS0, XXV_ONU_MPRS_TX_ECH_CNT); blk = &RU_BLK(WAN_MPRS0); break;
    case bdmf_address_xxv_onu_mprs_rx_esh_cnt : reg = &RU_REG(WAN_MPRS0, XXV_ONU_MPRS_RX_ESH_CNT); blk = &RU_BLK(WAN_MPRS0); break;
    case bdmf_address_xxv_onu_mprs_rx_ech_cnt : reg = &RU_REG(WAN_MPRS0, XXV_ONU_MPRS_RX_ECH_CNT); blk = &RU_BLK(WAN_MPRS0); break;
    case bdmf_address_xxv_mprs_rx_fifo_ctl_2 : reg = &RU_REG(WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_2); blk = &RU_BLK(WAN_MPRS0); break;
    case bdmf_address_xxv_mprs_rx_fifo_ctl_3 : reg = &RU_REG(WAN_MPRS0, XXV_MPRS_RX_FIFO_CTL_3); blk = &RU_BLK(WAN_MPRS0); break;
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

bdmfmon_handle_t ag_drv_wan_mprs0_cli_init(bdmfmon_handle_t driver_dir)
{
    bdmfmon_handle_t dir;

    if ((dir = bdmfmon_dir_find(driver_dir, "wan_mprs0"))!=NULL)
        return dir;
    dir = bdmfmon_dir_add(driver_dir, "wan_mprs0", "wan_mprs0", NULL);

    {
        static bdmfmon_cmd_parm_t set_xxv_mprs_control[]={
            BDMFMON_MAKE_PARM("cfgencrc8bitflip", "cfgencrc8bitflip", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_en_mprs_lpbk_onu", "cfg_en_mprs_lpbk_onu", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_en_fec_onu", "cfg_en_fec_onu", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_en_p2p", "cfg_en_p2p", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_en_mprs_lpbk_0", "cfg_en_mprs_lpbk_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_en_fec_0", "cfg_en_fec_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xxv_not_ready", "xxv_not_ready", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xxv_mprs_ram_rst_n", "xxv_mprs_ram_rst_n", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xxv_mprs_rx_rst_n_onu", "xxv_mprs_rx_rst_n_onu", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xxv_mprs_tx_rst_n_onu", "xxv_mprs_tx_rst_n_onu", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xxv_mprs_rx_rst_n_0", "xxv_mprs_rx_rst_n_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xxv_mprs_tx_rst_n_0", "xxv_mprs_tx_rst_n_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_ecc_interrupt_status[]={
            BDMFMON_MAKE_PARM("mprs_olt_rx_non_disc_anomaly_int", "mprs_olt_rx_non_disc_anomaly_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("mprs_olt_rx_disc_anomaly_int", "mprs_olt_rx_disc_anomaly_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("mprs_olt_tx_fifo_overrun_int", "mprs_olt_tx_fifo_overrun_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("mprs_onu_tx_fifo_overrun_int", "mprs_onu_tx_fifo_overrun_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("mprs_olt_tx_parity_misalign_int", "mprs_olt_tx_parity_misalign_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("mprs_onu_tx_parity_misalign_int", "mprs_onu_tx_parity_misalign_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("mprs_olt_tx_parity_insert_int", "mprs_olt_tx_parity_insert_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("mprs_onu_tx_parity_insert_int", "mprs_onu_tx_parity_insert_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("mprs_olt_rx_fifo_error_int", "mprs_olt_rx_fifo_error_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("mprs_onu_rx_fifo_error_int", "mprs_onu_rx_fifo_error_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("mprs_tx_onu_error_ev_int", "mprs_tx_onu_error_ev_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("mprs_tx_0_error_ev_int", "mprs_tx_0_error_ev_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_ecc_interrupt_mask[]={
            BDMFMON_MAKE_PARM("mprs_olt_rx_non_disc_anomaly_int_mask", "mprs_olt_rx_non_disc_anomaly_int_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("mprs_olt_rx_disc_anomaly_int_mask", "mprs_olt_rx_disc_anomaly_int_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("mprs_olt_tx_fifo_overrun_int_mask", "mprs_olt_tx_fifo_overrun_int_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("mprs_onu_tx_fifo_overrun_int_mask", "mprs_onu_tx_fifo_overrun_int_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("mprs_olt_tx_parity_misalign_mask", "mprs_olt_tx_parity_misalign_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("mprs_onu_tx_parity_misalign_mask", "mprs_onu_tx_parity_misalign_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("mprs_olt_tx_parity_insert_mask", "mprs_olt_tx_parity_insert_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("mprs_onu_tx_parity_insert_mask", "mprs_onu_tx_parity_insert_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("mprs_olt_rx_fifo_error_mask", "mprs_olt_rx_fifo_error_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("mprs_onu_rx_fifo_error_mask", "mprs_onu_rx_fifo_error_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("mprs_tx_onu_error_ev_mask", "mprs_tx_onu_error_ev_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("mprs_tx_0_error_ev_mask", "mprs_tx_0_error_ev_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_data_port_command[]={
            BDMFMON_MAKE_PARM("dataportbusy", "dataportbusy", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("portselect", "portselect", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("portopcode", "portopcode", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("portaddress", "portaddress", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_data_port_0[]={
            BDMFMON_MAKE_PARM("portdata0", "portdata0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_data_port_1[]={
            BDMFMON_MAKE_PARM("portdata1", "portdata1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_data_port_2[]={
            BDMFMON_MAKE_PARM("portdata2", "portdata2", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_mprs_tx_fifo_ctl[]={
            BDMFMON_MAKE_PARM("cfg_tx_rd_offset_onu", "cfg_tx_rd_offset_onu", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_tx_rd_offset_0", "cfg_tx_rd_offset_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_mprs_rx_fifo_ctl[]={
            BDMFMON_MAKE_PARM("cfg_dis_esh_sync_onu", "cfg_dis_esh_sync_onu", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_dis_esh_sync_0", "cfg_dis_esh_sync_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_dis_ech_sync_onu", "cfg_dis_ech_sync_onu", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_dis_ech_sync_0", "cfg_dis_ech_sync_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_mprs_rx_bypass_onu", "cfg_mprs_rx_bypass_onu", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_mprs_rx_bypass_0", "cfg_mprs_rx_bypass_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_mprs_rx_frc_resync_onu", "cfg_mprs_rx_frc_resync_onu", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_epam_wr_adj_0", "cfg_epam_wr_adj_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_mpcp_rx_adj_0", "cfg_mpcp_rx_adj_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_mprs_spare[]={
            BDMFMON_MAKE_PARM("cfg_xxv_mprs_spare_regs", "cfg_xxv_mprs_spare_regs", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_disc_plid[]={
            BDMFMON_MAKE_PARM("cfgdiscplid_1", "cfgdiscplid_1", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgdiscplid_0", "cfgdiscplid_0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_mprs_rx_fifo_ctl_2[]={
            BDMFMON_MAKE_PARM("cfgraidiscardcnt_olt", "cfgraidiscardcnt_olt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfghalfthresh4rovrdet_olt", "cfghalfthresh4rovrdet_olt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgrovrprtctthresh_olt", "cfgrovrprtctthresh_olt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgdiscsyncptroffset_onu", "cfgdiscsyncptroffset_onu", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgdiscsyncptroffset_olt", "cfgdiscsyncptroffset_olt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgenraidiscard_olt", "cfgenraidiscard_olt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgenrovrprtct_olt", "cfgenrovrprtct_olt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgendiscplid_olt", "cfgendiscplid_olt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgendiscwindow_olt", "cfgendiscwindow_olt", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_mprs_rx_fifo_ctl_3[]={
            BDMFMON_MAKE_PARM("cfgraififocenter_onu", "cfgraififocenter_onu", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgieififocenter_onu", "cfgieififocenter_onu", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfghalfthresh4rovrdet_onu", "cfghalfthresh4rovrdet_onu", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgrovrprtctthresh_onu", "cfgrovrprtctthresh_onu", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgenpcsraidiscard_onu", "cfgenpcsraidiscard_onu", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgenpcsieidiscard_onu", "cfgenpcsieidiscard_onu", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgenrovrprtct_onu", "cfgenrovrprtct_onu", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="xxv_mprs_control", .val=BDMF_xxv_mprs_control, .parms=set_xxv_mprs_control },
            { .name="xxv_ecc_interrupt_status", .val=BDMF_xxv_ecc_interrupt_status, .parms=set_xxv_ecc_interrupt_status },
            { .name="xxv_ecc_interrupt_mask", .val=BDMF_xxv_ecc_interrupt_mask, .parms=set_xxv_ecc_interrupt_mask },
            { .name="xxv_data_port_command", .val=BDMF_xxv_data_port_command, .parms=set_xxv_data_port_command },
            { .name="xxv_data_port_0", .val=BDMF_xxv_data_port_0, .parms=set_xxv_data_port_0 },
            { .name="xxv_data_port_1", .val=BDMF_xxv_data_port_1, .parms=set_xxv_data_port_1 },
            { .name="xxv_data_port_2", .val=BDMF_xxv_data_port_2, .parms=set_xxv_data_port_2 },
            { .name="xxv_mprs_tx_fifo_ctl", .val=BDMF_xxv_mprs_tx_fifo_ctl, .parms=set_xxv_mprs_tx_fifo_ctl },
            { .name="xxv_mprs_rx_fifo_ctl", .val=BDMF_xxv_mprs_rx_fifo_ctl, .parms=set_xxv_mprs_rx_fifo_ctl },
            { .name="xxv_mprs_spare", .val=BDMF_xxv_mprs_spare, .parms=set_xxv_mprs_spare },
            { .name="xxv_disc_plid", .val=BDMF_xxv_disc_plid, .parms=set_xxv_disc_plid },
            { .name="xxv_mprs_rx_fifo_ctl_2", .val=BDMF_xxv_mprs_rx_fifo_ctl_2, .parms=set_xxv_mprs_rx_fifo_ctl_2 },
            { .name="xxv_mprs_rx_fifo_ctl_3", .val=BDMF_xxv_mprs_rx_fifo_ctl_3, .parms=set_xxv_mprs_rx_fifo_ctl_3 },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "set", "set", bcm_wan_mprs0_cli_set,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_cmd_parm_t set_default[]={
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="xxv_mprs_control", .val=BDMF_xxv_mprs_control, .parms=set_default },
            { .name="xxv_ecc_interrupt_status", .val=BDMF_xxv_ecc_interrupt_status, .parms=set_default },
            { .name="xxv_ecc_interrupt_mask", .val=BDMF_xxv_ecc_interrupt_mask, .parms=set_default },
            { .name="xxv_data_port_command", .val=BDMF_xxv_data_port_command, .parms=set_default },
            { .name="xxv_data_port_0", .val=BDMF_xxv_data_port_0, .parms=set_default },
            { .name="xxv_data_port_1", .val=BDMF_xxv_data_port_1, .parms=set_default },
            { .name="xxv_data_port_2", .val=BDMF_xxv_data_port_2, .parms=set_default },
            { .name="xxv_mprs_tx_fifo_ctl", .val=BDMF_xxv_mprs_tx_fifo_ctl, .parms=set_default },
            { .name="xxv_mprs_rx_fifo_ctl", .val=BDMF_xxv_mprs_rx_fifo_ctl, .parms=set_default },
            { .name="xxv_mprs_spare", .val=BDMF_xxv_mprs_spare, .parms=set_default },
            { .name="xxv_disc_plid", .val=BDMF_xxv_disc_plid, .parms=set_default },
            { .name="xxv_mprs_global_mpcp_eq", .val=BDMF_xxv_mprs_global_mpcp_eq, .parms=set_default },
            { .name="xxv_olt_mprs_tx_esh_cnt", .val=BDMF_xxv_olt_mprs_tx_esh_cnt, .parms=set_default },
            { .name="xxv_olt_mprs_tx_ech_cnt", .val=BDMF_xxv_olt_mprs_tx_ech_cnt, .parms=set_default },
            { .name="xxv_olt_mprs_rx_esh_cnt", .val=BDMF_xxv_olt_mprs_rx_esh_cnt, .parms=set_default },
            { .name="xxv_olt_mprs_rx_ech_cnt", .val=BDMF_xxv_olt_mprs_rx_ech_cnt, .parms=set_default },
            { .name="xxv_onu_mprs_tx_esh_cnt", .val=BDMF_xxv_onu_mprs_tx_esh_cnt, .parms=set_default },
            { .name="xxv_onu_mprs_tx_ech_cnt", .val=BDMF_xxv_onu_mprs_tx_ech_cnt, .parms=set_default },
            { .name="xxv_onu_mprs_rx_esh_cnt", .val=BDMF_xxv_onu_mprs_rx_esh_cnt, .parms=set_default },
            { .name="xxv_onu_mprs_rx_ech_cnt", .val=BDMF_xxv_onu_mprs_rx_ech_cnt, .parms=set_default },
            { .name="xxv_mprs_rx_fifo_ctl_2", .val=BDMF_xxv_mprs_rx_fifo_ctl_2, .parms=set_default },
            { .name="xxv_mprs_rx_fifo_ctl_3", .val=BDMF_xxv_mprs_rx_fifo_ctl_3, .parms=set_default },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "get", "get", bcm_wan_mprs0_cli_get,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_test_method[] = {
            { .name="low" , .val=bdmf_test_method_low },
            { .name="mid" , .val=bdmf_test_method_mid },
            { .name="high" , .val=bdmf_test_method_high },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "test", "test", bcm_wan_mprs0_cli_test,
            BDMFMON_MAKE_PARM_ENUM("method", "low: 0000, mid: 1000, high: 1111", enum_table_test_method, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_address[] = {
            { .name="XXV_MPRS_CONTROL" , .val=bdmf_address_xxv_mprs_control },
            { .name="XXV_ECC_INTERRUPT_STATUS" , .val=bdmf_address_xxv_ecc_interrupt_status },
            { .name="XXV_ECC_INTERRUPT_MASK" , .val=bdmf_address_xxv_ecc_interrupt_mask },
            { .name="XXV_DATA_PORT_COMMAND" , .val=bdmf_address_xxv_data_port_command },
            { .name="XXV_DATA_PORT_0" , .val=bdmf_address_xxv_data_port_0 },
            { .name="XXV_DATA_PORT_1" , .val=bdmf_address_xxv_data_port_1 },
            { .name="XXV_DATA_PORT_2" , .val=bdmf_address_xxv_data_port_2 },
            { .name="XXV_MPRS_TX_FIFO_CTL" , .val=bdmf_address_xxv_mprs_tx_fifo_ctl },
            { .name="XXV_MPRS_RX_FIFO_CTL" , .val=bdmf_address_xxv_mprs_rx_fifo_ctl },
            { .name="XXV_MPRS_SPARE" , .val=bdmf_address_xxv_mprs_spare },
            { .name="XXV_DISC_PLID" , .val=bdmf_address_xxv_disc_plid },
            { .name="XXV_MPRS_GLOBAL_MPCP_EQ" , .val=bdmf_address_xxv_mprs_global_mpcp_eq },
            { .name="XXV_OLT_MPRS_TX_ESH_CNT" , .val=bdmf_address_xxv_olt_mprs_tx_esh_cnt },
            { .name="XXV_OLT_MPRS_TX_ECH_CNT" , .val=bdmf_address_xxv_olt_mprs_tx_ech_cnt },
            { .name="XXV_OLT_MPRS_RX_ESH_CNT" , .val=bdmf_address_xxv_olt_mprs_rx_esh_cnt },
            { .name="XXV_OLT_MPRS_RX_ECH_CNT" , .val=bdmf_address_xxv_olt_mprs_rx_ech_cnt },
            { .name="XXV_ONU_MPRS_TX_ESH_CNT" , .val=bdmf_address_xxv_onu_mprs_tx_esh_cnt },
            { .name="XXV_ONU_MPRS_TX_ECH_CNT" , .val=bdmf_address_xxv_onu_mprs_tx_ech_cnt },
            { .name="XXV_ONU_MPRS_RX_ESH_CNT" , .val=bdmf_address_xxv_onu_mprs_rx_esh_cnt },
            { .name="XXV_ONU_MPRS_RX_ECH_CNT" , .val=bdmf_address_xxv_onu_mprs_rx_ech_cnt },
            { .name="XXV_MPRS_RX_FIFO_CTL_2" , .val=bdmf_address_xxv_mprs_rx_fifo_ctl_2 },
            { .name="XXV_MPRS_RX_FIFO_CTL_3" , .val=bdmf_address_xxv_mprs_rx_fifo_ctl_3 },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "address", "address", bcm_wan_mprs0_cli_address,
            BDMFMON_MAKE_PARM_ENUM("method", "method", enum_table_address, 0),
            BDMFMON_MAKE_PARM("index2", "onu_id/alloc_id/port_id/etc...", BDMFMON_PARM_NUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    }
    return dir;
}
#endif /* USE_BDMF_SHELL */

