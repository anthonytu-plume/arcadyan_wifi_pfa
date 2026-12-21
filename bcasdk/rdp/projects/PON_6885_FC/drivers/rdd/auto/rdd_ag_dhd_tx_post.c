/*
   Copyright (c) 2025 Broadcom
   All Rights Reserved

    <:label-BRCM:2025:DUAL/GPL:standard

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



/* This is an automated file. Do not edit its contents. */


#include "rdd.h"

#include "rdd_ag_dhd_tx_post.h"

int rdd_ag_dhd_tx_post_dhd_hw_cfg_fpm_thresholds_low_set(uint16_t fpm_thresholds_low)
{
    RDD_DHD_HW_CONFIGURATION_FPM_THRESHOLDS_LOW_WRITE_G(fpm_thresholds_low, RDD_DHD_HW_CFG_ADDRESS_ARR, 0);

    return BDMF_ERR_OK;
}

int rdd_ag_dhd_tx_post_dhd_hw_cfg_fpm_thresholds_low_set_core(uint16_t fpm_thresholds_low, int core_id)
{
    RDD_DHD_HW_CONFIGURATION_FPM_THRESHOLDS_LOW_WRITE_CORE(fpm_thresholds_low, RDD_DHD_HW_CFG_ADDRESS_ARR, 0, core_id);

    return BDMF_ERR_OK;
}

int rdd_ag_dhd_tx_post_dhd_hw_cfg_fpm_thresholds_low_get(uint16_t *fpm_thresholds_low)
{
    RDD_DHD_HW_CONFIGURATION_FPM_THRESHOLDS_LOW_READ_G(*fpm_thresholds_low, RDD_DHD_HW_CFG_ADDRESS_ARR, 0);

    return BDMF_ERR_OK;
}

int rdd_ag_dhd_tx_post_dhd_hw_cfg_fpm_thresholds_low_get_core(uint16_t *fpm_thresholds_low, int core_id)
{
    RDD_DHD_HW_CONFIGURATION_FPM_THRESHOLDS_LOW_READ_CORE(*fpm_thresholds_low, RDD_DHD_HW_CFG_ADDRESS_ARR, 0, core_id);

    return BDMF_ERR_OK;
}

int rdd_ag_dhd_tx_post_dhd_hw_cfg_fpm_thresholds_high_set(uint16_t fpm_thresholds_high)
{
    RDD_DHD_HW_CONFIGURATION_FPM_THRESHOLDS_HIGH_WRITE_G(fpm_thresholds_high, RDD_DHD_HW_CFG_ADDRESS_ARR, 0);

    return BDMF_ERR_OK;
}

int rdd_ag_dhd_tx_post_dhd_hw_cfg_fpm_thresholds_high_set_core(uint16_t fpm_thresholds_high, int core_id)
{
    RDD_DHD_HW_CONFIGURATION_FPM_THRESHOLDS_HIGH_WRITE_CORE(fpm_thresholds_high, RDD_DHD_HW_CFG_ADDRESS_ARR, 0, core_id);

    return BDMF_ERR_OK;
}

int rdd_ag_dhd_tx_post_dhd_hw_cfg_fpm_thresholds_high_get(uint16_t *fpm_thresholds_high)
{
    RDD_DHD_HW_CONFIGURATION_FPM_THRESHOLDS_HIGH_READ_G(*fpm_thresholds_high, RDD_DHD_HW_CFG_ADDRESS_ARR, 0);

    return BDMF_ERR_OK;
}

int rdd_ag_dhd_tx_post_dhd_hw_cfg_fpm_thresholds_high_get_core(uint16_t *fpm_thresholds_high, int core_id)
{
    RDD_DHD_HW_CONFIGURATION_FPM_THRESHOLDS_HIGH_READ_CORE(*fpm_thresholds_high, RDD_DHD_HW_CFG_ADDRESS_ARR, 0, core_id);

    return BDMF_ERR_OK;
}

int rdd_ag_dhd_tx_post_dhd_hw_cfg_fpm_thresholds_excl_set(uint16_t fpm_thresholds_excl)
{
    RDD_DHD_HW_CONFIGURATION_FPM_THRESHOLDS_EXCL_WRITE_G(fpm_thresholds_excl, RDD_DHD_HW_CFG_ADDRESS_ARR, 0);

    return BDMF_ERR_OK;
}

int rdd_ag_dhd_tx_post_dhd_hw_cfg_fpm_thresholds_excl_set_core(uint16_t fpm_thresholds_excl, int core_id)
{
    RDD_DHD_HW_CONFIGURATION_FPM_THRESHOLDS_EXCL_WRITE_CORE(fpm_thresholds_excl, RDD_DHD_HW_CFG_ADDRESS_ARR, 0, core_id);

    return BDMF_ERR_OK;
}

int rdd_ag_dhd_tx_post_dhd_hw_cfg_fpm_thresholds_excl_get(uint16_t *fpm_thresholds_excl)
{
    RDD_DHD_HW_CONFIGURATION_FPM_THRESHOLDS_EXCL_READ_G(*fpm_thresholds_excl, RDD_DHD_HW_CFG_ADDRESS_ARR, 0);

    return BDMF_ERR_OK;
}

int rdd_ag_dhd_tx_post_dhd_hw_cfg_fpm_thresholds_excl_get_core(uint16_t *fpm_thresholds_excl, int core_id)
{
    RDD_DHD_HW_CONFIGURATION_FPM_THRESHOLDS_EXCL_READ_CORE(*fpm_thresholds_excl, RDD_DHD_HW_CFG_ADDRESS_ARR, 0, core_id);

    return BDMF_ERR_OK;
}

int rdd_ag_dhd_tx_post_pd_fifo_table_set(uint32_t _entry, uint32_t pd_word0, uint16_t serial_num, uint8_t header_number_number_of_sbpm_bns, uint16_t bn1_last, uint32_t pd_word2, uint32_t pd_word3)
{
    if(_entry >= RDD_DHD_TX_POST_PD_FIFO_TABLE_SIZE || serial_num >= 2048 || header_number_number_of_sbpm_bns >= 128 || bn1_last >= 16384)
          return BDMF_ERR_PARM;

    RDD_DHD_PROCESSING_QM_DESCRIPTOR_PD_WORD0_WRITE_G(pd_word0, RDD_DHD_TX_POST_PD_FIFO_TABLE_ADDRESS_ARR, _entry);
    RDD_DHD_PROCESSING_QM_DESCRIPTOR_SERIAL_NUM_WRITE_G(serial_num, RDD_DHD_TX_POST_PD_FIFO_TABLE_ADDRESS_ARR, _entry);
    RDD_DHD_PROCESSING_QM_DESCRIPTOR_HEADER_NUMBER_NUMBER_OF_SBPM_BNS_WRITE_G(header_number_number_of_sbpm_bns, RDD_DHD_TX_POST_PD_FIFO_TABLE_ADDRESS_ARR, _entry);
    RDD_DHD_PROCESSING_QM_DESCRIPTOR_BN1_LAST_WRITE_G(bn1_last, RDD_DHD_TX_POST_PD_FIFO_TABLE_ADDRESS_ARR, _entry);
    RDD_DHD_PROCESSING_QM_DESCRIPTOR_PD_WORD2_WRITE_G(pd_word2, RDD_DHD_TX_POST_PD_FIFO_TABLE_ADDRESS_ARR, _entry);
    RDD_DHD_PROCESSING_QM_DESCRIPTOR_PD_WORD3_WRITE_G(pd_word3, RDD_DHD_TX_POST_PD_FIFO_TABLE_ADDRESS_ARR, _entry);

    return BDMF_ERR_OK;
}

int rdd_ag_dhd_tx_post_pd_fifo_table_set_core(uint32_t _entry, uint32_t pd_word0, uint16_t serial_num, uint8_t header_number_number_of_sbpm_bns, uint16_t bn1_last, uint32_t pd_word2, uint32_t pd_word3, int core_id)
{
    if(_entry >= RDD_DHD_TX_POST_PD_FIFO_TABLE_SIZE || serial_num >= 2048 || header_number_number_of_sbpm_bns >= 128 || bn1_last >= 16384)
          return BDMF_ERR_PARM;

    RDD_DHD_PROCESSING_QM_DESCRIPTOR_PD_WORD0_WRITE_CORE(pd_word0, RDD_DHD_TX_POST_PD_FIFO_TABLE_ADDRESS_ARR, _entry, core_id);
    RDD_DHD_PROCESSING_QM_DESCRIPTOR_SERIAL_NUM_WRITE_CORE(serial_num, RDD_DHD_TX_POST_PD_FIFO_TABLE_ADDRESS_ARR, _entry, core_id);
    RDD_DHD_PROCESSING_QM_DESCRIPTOR_HEADER_NUMBER_NUMBER_OF_SBPM_BNS_WRITE_CORE(header_number_number_of_sbpm_bns, RDD_DHD_TX_POST_PD_FIFO_TABLE_ADDRESS_ARR, _entry, core_id);
    RDD_DHD_PROCESSING_QM_DESCRIPTOR_BN1_LAST_WRITE_CORE(bn1_last, RDD_DHD_TX_POST_PD_FIFO_TABLE_ADDRESS_ARR, _entry, core_id);
    RDD_DHD_PROCESSING_QM_DESCRIPTOR_PD_WORD2_WRITE_CORE(pd_word2, RDD_DHD_TX_POST_PD_FIFO_TABLE_ADDRESS_ARR, _entry, core_id);
    RDD_DHD_PROCESSING_QM_DESCRIPTOR_PD_WORD3_WRITE_CORE(pd_word3, RDD_DHD_TX_POST_PD_FIFO_TABLE_ADDRESS_ARR, _entry, core_id);

    return BDMF_ERR_OK;
}

int rdd_ag_dhd_tx_post_pd_fifo_table_get(uint32_t _entry, uint32_t *pd_word0, uint16_t *serial_num, uint8_t *header_number_number_of_sbpm_bns, uint16_t *bn1_last, uint32_t *pd_word2, uint32_t *pd_word3)
{
    if(_entry >= RDD_DHD_TX_POST_PD_FIFO_TABLE_SIZE)
          return BDMF_ERR_PARM;

    RDD_DHD_PROCESSING_QM_DESCRIPTOR_PD_WORD0_READ_G(*pd_word0, RDD_DHD_TX_POST_PD_FIFO_TABLE_ADDRESS_ARR, _entry);
    RDD_DHD_PROCESSING_QM_DESCRIPTOR_SERIAL_NUM_READ_G(*serial_num, RDD_DHD_TX_POST_PD_FIFO_TABLE_ADDRESS_ARR, _entry);
    RDD_DHD_PROCESSING_QM_DESCRIPTOR_HEADER_NUMBER_NUMBER_OF_SBPM_BNS_READ_G(*header_number_number_of_sbpm_bns, RDD_DHD_TX_POST_PD_FIFO_TABLE_ADDRESS_ARR, _entry);
    RDD_DHD_PROCESSING_QM_DESCRIPTOR_BN1_LAST_READ_G(*bn1_last, RDD_DHD_TX_POST_PD_FIFO_TABLE_ADDRESS_ARR, _entry);
    RDD_DHD_PROCESSING_QM_DESCRIPTOR_PD_WORD2_READ_G(*pd_word2, RDD_DHD_TX_POST_PD_FIFO_TABLE_ADDRESS_ARR, _entry);
    RDD_DHD_PROCESSING_QM_DESCRIPTOR_PD_WORD3_READ_G(*pd_word3, RDD_DHD_TX_POST_PD_FIFO_TABLE_ADDRESS_ARR, _entry);

    return BDMF_ERR_OK;
}

int rdd_ag_dhd_tx_post_pd_fifo_table_get_core(uint32_t _entry, uint32_t *pd_word0, uint16_t *serial_num, uint8_t *header_number_number_of_sbpm_bns, uint16_t *bn1_last, uint32_t *pd_word2, uint32_t *pd_word3, int core_id)
{
    if(_entry >= RDD_DHD_TX_POST_PD_FIFO_TABLE_SIZE)
          return BDMF_ERR_PARM;

    RDD_DHD_PROCESSING_QM_DESCRIPTOR_PD_WORD0_READ_CORE(*pd_word0, RDD_DHD_TX_POST_PD_FIFO_TABLE_ADDRESS_ARR, _entry, core_id);
    RDD_DHD_PROCESSING_QM_DESCRIPTOR_SERIAL_NUM_READ_CORE(*serial_num, RDD_DHD_TX_POST_PD_FIFO_TABLE_ADDRESS_ARR, _entry, core_id);
    RDD_DHD_PROCESSING_QM_DESCRIPTOR_HEADER_NUMBER_NUMBER_OF_SBPM_BNS_READ_CORE(*header_number_number_of_sbpm_bns, RDD_DHD_TX_POST_PD_FIFO_TABLE_ADDRESS_ARR, _entry, core_id);
    RDD_DHD_PROCESSING_QM_DESCRIPTOR_BN1_LAST_READ_CORE(*bn1_last, RDD_DHD_TX_POST_PD_FIFO_TABLE_ADDRESS_ARR, _entry, core_id);
    RDD_DHD_PROCESSING_QM_DESCRIPTOR_PD_WORD2_READ_CORE(*pd_word2, RDD_DHD_TX_POST_PD_FIFO_TABLE_ADDRESS_ARR, _entry, core_id);
    RDD_DHD_PROCESSING_QM_DESCRIPTOR_PD_WORD3_READ_CORE(*pd_word3, RDD_DHD_TX_POST_PD_FIFO_TABLE_ADDRESS_ARR, _entry, core_id);

    return BDMF_ERR_OK;
}

