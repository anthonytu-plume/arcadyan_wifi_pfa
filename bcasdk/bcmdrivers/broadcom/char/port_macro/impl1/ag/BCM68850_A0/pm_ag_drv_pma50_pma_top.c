/*
   Copyright (c) 2026 Broadcom Limited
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

#include "pm_drv_log.h"
#include "pm_ag_drv_common.h"
#include "pm_ag_drv_pma50_pma_top.h"

int pm_ag_drv_pma50_pma_top_cfg_set(uint8_t instance, uint8_t tdm_cfg)
{
	uint32_t reg_cfg = 0;

	reg_cfg = RU_FIELD_SET(instance, PMA50_PMA_TOP, CFG, TDM_CFG, reg_cfg, tdm_cfg);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, CFG, reg_cfg);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_cfg_set(instance=%d, tdm_cfg=0x%x)\n", instance, tdm_cfg);

	return 0;
}

int pm_ag_drv_pma50_pma_top_cfg_get(uint8_t instance, uint8_t *tdm_cfg)
{
	uint32_t reg_cfg;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, CFG, reg_cfg);

	*tdm_cfg = RU_FIELD_GET(instance, PMA50_PMA_TOP, CFG, TDM_CFG, reg_cfg);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_cfg_get(instance=%d, tdm_cfg=0x%x)\n", instance, *tdm_cfg);

	return 0;
}

int pm_ag_drv_pma50_pma_top_fc_cfg_set(uint8_t instance, uint8_t fc_rx_mode_sel, uint8_t fc_rx_discard_sel, uint8_t fc_rx_en, uint8_t fc_tx_en)
{
	uint32_t reg_fc_cfg = 0;

	reg_fc_cfg = RU_FIELD_SET(instance, PMA50_PMA_TOP, FC_CFG, FC_RX_MODE_SEL, reg_fc_cfg, fc_rx_mode_sel);
	reg_fc_cfg = RU_FIELD_SET(instance, PMA50_PMA_TOP, FC_CFG, FC_RX_DISCARD_SEL, reg_fc_cfg, fc_rx_discard_sel);
	reg_fc_cfg = RU_FIELD_SET(instance, PMA50_PMA_TOP, FC_CFG, FC_RX_EN, reg_fc_cfg, fc_rx_en);
	reg_fc_cfg = RU_FIELD_SET(instance, PMA50_PMA_TOP, FC_CFG, FC_TX_EN, reg_fc_cfg, fc_tx_en);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, FC_CFG, reg_fc_cfg);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_fc_cfg_set(instance=%d, fc_rx_mode_sel=0x%x, fc_rx_discard_sel=0x%x, fc_rx_en=0x%x, fc_tx_en=0x%x)\n", instance, fc_rx_mode_sel, fc_rx_discard_sel, fc_rx_en, fc_tx_en);

	return 0;
}

int pm_ag_drv_pma50_pma_top_fc_cfg_get(uint8_t instance, uint8_t *fc_rx_mode_sel, uint8_t *fc_rx_discard_sel, uint8_t *fc_rx_en, uint8_t *fc_tx_en)
{
	uint32_t reg_fc_cfg;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, FC_CFG, reg_fc_cfg);

	*fc_rx_mode_sel = RU_FIELD_GET(instance, PMA50_PMA_TOP, FC_CFG, FC_RX_MODE_SEL, reg_fc_cfg);
	*fc_rx_discard_sel = RU_FIELD_GET(instance, PMA50_PMA_TOP, FC_CFG, FC_RX_DISCARD_SEL, reg_fc_cfg);
	*fc_rx_en = RU_FIELD_GET(instance, PMA50_PMA_TOP, FC_CFG, FC_RX_EN, reg_fc_cfg);
	*fc_tx_en = RU_FIELD_GET(instance, PMA50_PMA_TOP, FC_CFG, FC_TX_EN, reg_fc_cfg);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_fc_cfg_get(instance=%d, fc_rx_mode_sel=0x%x, fc_rx_discard_sel=0x%x, fc_rx_en=0x%x, fc_tx_en=0x%x)\n", instance, *fc_rx_mode_sel, *fc_rx_discard_sel, *fc_rx_en, *fc_tx_en);

	return 0;
}

int pm_ag_drv_pma50_pma_top_tx_enable_set(uint8_t instance, uint8_t enable)
{
	uint32_t reg_tx_enable = 0;

	reg_tx_enable = RU_FIELD_SET(instance, PMA50_PMA_TOP, TX_ENABLE, ENABLE, reg_tx_enable, enable);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, TX_ENABLE, reg_tx_enable);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_tx_enable_set(instance=%d, enable=0x%x)\n", instance, enable);

	return 0;
}

int pm_ag_drv_pma50_pma_top_tx_enable_get(uint8_t instance, uint8_t *enable)
{
	uint32_t reg_tx_enable;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, TX_ENABLE, reg_tx_enable);

	*enable = RU_FIELD_GET(instance, PMA50_PMA_TOP, TX_ENABLE, ENABLE, reg_tx_enable);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_tx_enable_get(instance=%d, enable=0x%x)\n", instance, *enable);

	return 0;
}

int pm_ag_drv_pma50_pma_top_tx_flush_abort_set(uint8_t instance, const pma50_pma_top_tx_flush_abort *tx_flush_abort)
{
	uint32_t reg_tx_flush_abort = 0;

	reg_tx_flush_abort = RU_FIELD_SET(instance, PMA50_PMA_TOP, TX_FLUSH_ABORT, FLUSH_0, reg_tx_flush_abort, tx_flush_abort->flush_0);
	reg_tx_flush_abort = RU_FIELD_SET(instance, PMA50_PMA_TOP, TX_FLUSH_ABORT, FLUSH_1, reg_tx_flush_abort, tx_flush_abort->flush_1);
	reg_tx_flush_abort = RU_FIELD_SET(instance, PMA50_PMA_TOP, TX_FLUSH_ABORT, FLUSH_2, reg_tx_flush_abort, tx_flush_abort->flush_2);
	reg_tx_flush_abort = RU_FIELD_SET(instance, PMA50_PMA_TOP, TX_FLUSH_ABORT, FLUSH_3, reg_tx_flush_abort, tx_flush_abort->flush_3);
	reg_tx_flush_abort = RU_FIELD_SET(instance, PMA50_PMA_TOP, TX_FLUSH_ABORT, ABORT_0, reg_tx_flush_abort, tx_flush_abort->abort_0);
	reg_tx_flush_abort = RU_FIELD_SET(instance, PMA50_PMA_TOP, TX_FLUSH_ABORT, ABORT_1, reg_tx_flush_abort, tx_flush_abort->abort_1);
	reg_tx_flush_abort = RU_FIELD_SET(instance, PMA50_PMA_TOP, TX_FLUSH_ABORT, ABORT_2, reg_tx_flush_abort, tx_flush_abort->abort_2);
	reg_tx_flush_abort = RU_FIELD_SET(instance, PMA50_PMA_TOP, TX_FLUSH_ABORT, ABORT_3, reg_tx_flush_abort, tx_flush_abort->abort_3);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, TX_FLUSH_ABORT, reg_tx_flush_abort);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_tx_flush_abort_set(instance=%d, tx_flush_abort->flush_0=0x%x, tx_flush_abort->flush_1=0x%x, tx_flush_abort->flush_2=0x%x, tx_flush_abort->flush_3=0x%x, tx_flush_abort->abort_0=0x%x, tx_flush_abort->abort_1=0x%x, tx_flush_abort->abort_2=0x%x, tx_flush_abort->abort_3=0x%x)\n", instance, tx_flush_abort->flush_0, tx_flush_abort->flush_1, tx_flush_abort->flush_2, tx_flush_abort->flush_3, tx_flush_abort->abort_0, tx_flush_abort->abort_1, tx_flush_abort->abort_2, tx_flush_abort->abort_3);

	return 0;
}

int pm_ag_drv_pma50_pma_top_tx_flush_abort_get(uint8_t instance, pma50_pma_top_tx_flush_abort *tx_flush_abort)
{
	uint32_t reg_tx_flush_abort;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, TX_FLUSH_ABORT, reg_tx_flush_abort);

	tx_flush_abort->flush_0 = RU_FIELD_GET(instance, PMA50_PMA_TOP, TX_FLUSH_ABORT, FLUSH_0, reg_tx_flush_abort);
	tx_flush_abort->flush_1 = RU_FIELD_GET(instance, PMA50_PMA_TOP, TX_FLUSH_ABORT, FLUSH_1, reg_tx_flush_abort);
	tx_flush_abort->flush_2 = RU_FIELD_GET(instance, PMA50_PMA_TOP, TX_FLUSH_ABORT, FLUSH_2, reg_tx_flush_abort);
	tx_flush_abort->flush_3 = RU_FIELD_GET(instance, PMA50_PMA_TOP, TX_FLUSH_ABORT, FLUSH_3, reg_tx_flush_abort);
	tx_flush_abort->abort_0 = RU_FIELD_GET(instance, PMA50_PMA_TOP, TX_FLUSH_ABORT, ABORT_0, reg_tx_flush_abort);
	tx_flush_abort->abort_1 = RU_FIELD_GET(instance, PMA50_PMA_TOP, TX_FLUSH_ABORT, ABORT_1, reg_tx_flush_abort);
	tx_flush_abort->abort_2 = RU_FIELD_GET(instance, PMA50_PMA_TOP, TX_FLUSH_ABORT, ABORT_2, reg_tx_flush_abort);
	tx_flush_abort->abort_3 = RU_FIELD_GET(instance, PMA50_PMA_TOP, TX_FLUSH_ABORT, ABORT_3, reg_tx_flush_abort);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_tx_flush_abort_get(instance=%d, tx_flush_abort->flush_0=0x%x, tx_flush_abort->flush_1=0x%x, tx_flush_abort->flush_2=0x%x, tx_flush_abort->flush_3=0x%x, tx_flush_abort->abort_0=0x%x, tx_flush_abort->abort_1=0x%x, tx_flush_abort->abort_2=0x%x, tx_flush_abort->abort_3=0x%x)\n", instance, tx_flush_abort->flush_0, tx_flush_abort->flush_1, tx_flush_abort->flush_2, tx_flush_abort->flush_3, tx_flush_abort->abort_0, tx_flush_abort->abort_1, tx_flush_abort->abort_2, tx_flush_abort->abort_3);

	return 0;
}

int pm_ag_drv_pma50_pma_top_tx_status_get(uint8_t instance, pma50_pma_top_tx_status *tx_status)
{
	uint32_t reg_tx_status;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, TX_STATUS, reg_tx_status);

	tx_status->fifo_0_full = RU_FIELD_GET(instance, PMA50_PMA_TOP, TX_STATUS, FIFO_0_FULL, reg_tx_status);
	tx_status->fifo_1_full = RU_FIELD_GET(instance, PMA50_PMA_TOP, TX_STATUS, FIFO_1_FULL, reg_tx_status);
	tx_status->fifo_2_full = RU_FIELD_GET(instance, PMA50_PMA_TOP, TX_STATUS, FIFO_2_FULL, reg_tx_status);
	tx_status->fifo_3_full = RU_FIELD_GET(instance, PMA50_PMA_TOP, TX_STATUS, FIFO_3_FULL, reg_tx_status);
	tx_status->fifo_0_empty = RU_FIELD_GET(instance, PMA50_PMA_TOP, TX_STATUS, FIFO_0_EMPTY, reg_tx_status);
	tx_status->fifo_1_empty = RU_FIELD_GET(instance, PMA50_PMA_TOP, TX_STATUS, FIFO_1_EMPTY, reg_tx_status);
	tx_status->fifo_2_empty = RU_FIELD_GET(instance, PMA50_PMA_TOP, TX_STATUS, FIFO_2_EMPTY, reg_tx_status);
	tx_status->fifo_3_empty = RU_FIELD_GET(instance, PMA50_PMA_TOP, TX_STATUS, FIFO_3_EMPTY, reg_tx_status);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_tx_status_get(instance=%d, tx_status->fifo_0_full=0x%x, tx_status->fifo_1_full=0x%x, tx_status->fifo_2_full=0x%x, tx_status->fifo_3_full=0x%x, tx_status->fifo_0_empty=0x%x, tx_status->fifo_1_empty=0x%x, tx_status->fifo_2_empty=0x%x, tx_status->fifo_3_empty=0x%x)\n", instance, tx_status->fifo_0_full, tx_status->fifo_1_full, tx_status->fifo_2_full, tx_status->fifo_3_full, tx_status->fifo_0_empty, tx_status->fifo_1_empty, tx_status->fifo_2_empty, tx_status->fifo_3_empty);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_enable_set(uint8_t instance, uint8_t enable)
{
	uint32_t reg_rx_enable = 0;

	reg_rx_enable = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_ENABLE, ENABLE, reg_rx_enable, enable);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_ENABLE, reg_rx_enable);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_enable_set(instance=%d, enable=0x%x)\n", instance, enable);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_enable_get(uint8_t instance, uint8_t *enable)
{
	uint32_t reg_rx_enable;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_ENABLE, reg_rx_enable);

	*enable = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_ENABLE, ENABLE, reg_rx_enable);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_enable_get(instance=%d, enable=0x%x)\n", instance, *enable);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_flush_set(uint8_t instance, uint8_t flush_0, uint8_t flush_1, uint8_t flush_2, uint8_t flush_3)
{
	uint32_t reg_rx_flush = 0;

	reg_rx_flush = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_FLUSH, FLUSH_0, reg_rx_flush, flush_0);
	reg_rx_flush = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_FLUSH, FLUSH_1, reg_rx_flush, flush_1);
	reg_rx_flush = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_FLUSH, FLUSH_2, reg_rx_flush, flush_2);
	reg_rx_flush = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_FLUSH, FLUSH_3, reg_rx_flush, flush_3);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_FLUSH, reg_rx_flush);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_flush_set(instance=%d, flush_0=0x%x, flush_1=0x%x, flush_2=0x%x, flush_3=0x%x)\n", instance, flush_0, flush_1, flush_2, flush_3);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_flush_get(uint8_t instance, uint8_t *flush_0, uint8_t *flush_1, uint8_t *flush_2, uint8_t *flush_3)
{
	uint32_t reg_rx_flush;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_FLUSH, reg_rx_flush);

	*flush_0 = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_FLUSH, FLUSH_0, reg_rx_flush);
	*flush_1 = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_FLUSH, FLUSH_1, reg_rx_flush);
	*flush_2 = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_FLUSH, FLUSH_2, reg_rx_flush);
	*flush_3 = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_FLUSH, FLUSH_3, reg_rx_flush);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_flush_get(instance=%d, flush_0=0x%x, flush_1=0x%x, flush_2=0x%x, flush_3=0x%x)\n", instance, *flush_0, *flush_1, *flush_2, *flush_3);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_status_get(uint8_t instance, pma50_pma_top_rx_status *rx_status)
{
	uint32_t reg_rx_status;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_STATUS, reg_rx_status);

	rx_status->fifo_0_full = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_STATUS, FIFO_0_FULL, reg_rx_status);
	rx_status->fifo_1_full = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_STATUS, FIFO_1_FULL, reg_rx_status);
	rx_status->fifo_2_full = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_STATUS, FIFO_2_FULL, reg_rx_status);
	rx_status->fifo_3_full = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_STATUS, FIFO_3_FULL, reg_rx_status);
	rx_status->fifo_0_empty = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_STATUS, FIFO_0_EMPTY, reg_rx_status);
	rx_status->fifo_1_empty = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_STATUS, FIFO_1_EMPTY, reg_rx_status);
	rx_status->fifo_2_empty = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_STATUS, FIFO_2_EMPTY, reg_rx_status);
	rx_status->fifo_3_empty = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_STATUS, FIFO_3_EMPTY, reg_rx_status);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_status_get(instance=%d, rx_status->fifo_0_full=0x%x, rx_status->fifo_1_full=0x%x, rx_status->fifo_2_full=0x%x, rx_status->fifo_3_full=0x%x, rx_status->fifo_0_empty=0x%x, rx_status->fifo_1_empty=0x%x, rx_status->fifo_2_empty=0x%x, rx_status->fifo_3_empty=0x%x)\n", instance, rx_status->fifo_0_full, rx_status->fifo_1_full, rx_status->fifo_2_full, rx_status->fifo_3_full, rx_status->fifo_0_empty, rx_status->fifo_1_empty, rx_status->fifo_2_empty, rx_status->fifo_3_empty);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_threshold0_set(uint8_t instance, uint16_t fifo_threshold)
{
	uint32_t reg_rx_threshold0 = 0;

	reg_rx_threshold0 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_THRESHOLD0, FIFO_THRESHOLD, reg_rx_threshold0, fifo_threshold);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_THRESHOLD0, reg_rx_threshold0);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_threshold0_set(instance=%d, fifo_threshold=0x%x)\n", instance, fifo_threshold);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_threshold0_get(uint8_t instance, uint16_t *fifo_threshold)
{
	uint32_t reg_rx_threshold0;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_THRESHOLD0, reg_rx_threshold0);

	*fifo_threshold = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_THRESHOLD0, FIFO_THRESHOLD, reg_rx_threshold0);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_threshold0_get(instance=%d, fifo_threshold=0x%x)\n", instance, *fifo_threshold);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_threshold1_set(uint8_t instance, uint16_t fifo_threshold)
{
	uint32_t reg_rx_threshold1 = 0;

	reg_rx_threshold1 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_THRESHOLD1, FIFO_THRESHOLD, reg_rx_threshold1, fifo_threshold);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_THRESHOLD1, reg_rx_threshold1);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_threshold1_set(instance=%d, fifo_threshold=0x%x)\n", instance, fifo_threshold);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_threshold1_get(uint8_t instance, uint16_t *fifo_threshold)
{
	uint32_t reg_rx_threshold1;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_THRESHOLD1, reg_rx_threshold1);

	*fifo_threshold = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_THRESHOLD1, FIFO_THRESHOLD, reg_rx_threshold1);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_threshold1_get(instance=%d, fifo_threshold=0x%x)\n", instance, *fifo_threshold);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_threshold2_set(uint8_t instance, uint16_t fifo_threshold)
{
	uint32_t reg_rx_threshold2 = 0;

	reg_rx_threshold2 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_THRESHOLD2, FIFO_THRESHOLD, reg_rx_threshold2, fifo_threshold);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_THRESHOLD2, reg_rx_threshold2);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_threshold2_set(instance=%d, fifo_threshold=0x%x)\n", instance, fifo_threshold);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_threshold2_get(uint8_t instance, uint16_t *fifo_threshold)
{
	uint32_t reg_rx_threshold2;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_THRESHOLD2, reg_rx_threshold2);

	*fifo_threshold = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_THRESHOLD2, FIFO_THRESHOLD, reg_rx_threshold2);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_threshold2_get(instance=%d, fifo_threshold=0x%x)\n", instance, *fifo_threshold);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_threshold3_set(uint8_t instance, uint16_t fifo_threshold)
{
	uint32_t reg_rx_threshold3 = 0;

	reg_rx_threshold3 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_THRESHOLD3, FIFO_THRESHOLD, reg_rx_threshold3, fifo_threshold);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_THRESHOLD3, reg_rx_threshold3);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_threshold3_set(instance=%d, fifo_threshold=0x%x)\n", instance, fifo_threshold);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_threshold3_get(uint8_t instance, uint16_t *fifo_threshold)
{
	uint32_t reg_rx_threshold3;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_THRESHOLD3, reg_rx_threshold3);

	*fifo_threshold = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_THRESHOLD3, FIFO_THRESHOLD, reg_rx_threshold3);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_threshold3_get(instance=%d, fifo_threshold=0x%x)\n", instance, *fifo_threshold);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_packet_drop_count0_set(uint8_t instance, uint32_t packet_drop_count)
{
	uint32_t reg_rx_packet_drop_count0 = 0;

	reg_rx_packet_drop_count0 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_PACKET_DROP_COUNT0, PACKET_DROP_COUNT, reg_rx_packet_drop_count0, packet_drop_count);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_PACKET_DROP_COUNT0, reg_rx_packet_drop_count0);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_packet_drop_count0_set(instance=%d, packet_drop_count=0x%x)\n", instance, packet_drop_count);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_packet_drop_count0_get(uint8_t instance, uint32_t *packet_drop_count)
{
	uint32_t reg_rx_packet_drop_count0;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_PACKET_DROP_COUNT0, reg_rx_packet_drop_count0);

	*packet_drop_count = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_PACKET_DROP_COUNT0, PACKET_DROP_COUNT, reg_rx_packet_drop_count0);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_packet_drop_count0_get(instance=%d, packet_drop_count=0x%x)\n", instance, *packet_drop_count);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_packet_drop_count1_set(uint8_t instance, uint32_t packet_drop_count)
{
	uint32_t reg_rx_packet_drop_count1 = 0;

	reg_rx_packet_drop_count1 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_PACKET_DROP_COUNT1, PACKET_DROP_COUNT, reg_rx_packet_drop_count1, packet_drop_count);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_PACKET_DROP_COUNT1, reg_rx_packet_drop_count1);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_packet_drop_count1_set(instance=%d, packet_drop_count=0x%x)\n", instance, packet_drop_count);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_packet_drop_count1_get(uint8_t instance, uint32_t *packet_drop_count)
{
	uint32_t reg_rx_packet_drop_count1;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_PACKET_DROP_COUNT1, reg_rx_packet_drop_count1);

	*packet_drop_count = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_PACKET_DROP_COUNT1, PACKET_DROP_COUNT, reg_rx_packet_drop_count1);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_packet_drop_count1_get(instance=%d, packet_drop_count=0x%x)\n", instance, *packet_drop_count);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_packet_drop_count2_set(uint8_t instance, uint32_t packet_drop_count)
{
	uint32_t reg_rx_packet_drop_count2 = 0;

	reg_rx_packet_drop_count2 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_PACKET_DROP_COUNT2, PACKET_DROP_COUNT, reg_rx_packet_drop_count2, packet_drop_count);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_PACKET_DROP_COUNT2, reg_rx_packet_drop_count2);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_packet_drop_count2_set(instance=%d, packet_drop_count=0x%x)\n", instance, packet_drop_count);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_packet_drop_count2_get(uint8_t instance, uint32_t *packet_drop_count)
{
	uint32_t reg_rx_packet_drop_count2;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_PACKET_DROP_COUNT2, reg_rx_packet_drop_count2);

	*packet_drop_count = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_PACKET_DROP_COUNT2, PACKET_DROP_COUNT, reg_rx_packet_drop_count2);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_packet_drop_count2_get(instance=%d, packet_drop_count=0x%x)\n", instance, *packet_drop_count);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_packet_drop_count3_set(uint8_t instance, uint32_t packet_drop_count)
{
	uint32_t reg_rx_packet_drop_count3 = 0;

	reg_rx_packet_drop_count3 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_PACKET_DROP_COUNT3, PACKET_DROP_COUNT, reg_rx_packet_drop_count3, packet_drop_count);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_PACKET_DROP_COUNT3, reg_rx_packet_drop_count3);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_packet_drop_count3_set(instance=%d, packet_drop_count=0x%x)\n", instance, packet_drop_count);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_packet_drop_count3_get(uint8_t instance, uint32_t *packet_drop_count)
{
	uint32_t reg_rx_packet_drop_count3;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_PACKET_DROP_COUNT3, reg_rx_packet_drop_count3);

	*packet_drop_count = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_PACKET_DROP_COUNT3, PACKET_DROP_COUNT, reg_rx_packet_drop_count3);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_packet_drop_count3_get(instance=%d, packet_drop_count=0x%x)\n", instance, *packet_drop_count);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_byte_drop_count0_set(uint8_t instance, uint32_t byte_drop_count)
{
	uint32_t reg_rx_byte_drop_count0 = 0;

	reg_rx_byte_drop_count0 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_BYTE_DROP_COUNT0, BYTE_DROP_COUNT, reg_rx_byte_drop_count0, byte_drop_count);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_BYTE_DROP_COUNT0, reg_rx_byte_drop_count0);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_byte_drop_count0_set(instance=%d, byte_drop_count=0x%x)\n", instance, byte_drop_count);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_byte_drop_count0_get(uint8_t instance, uint32_t *byte_drop_count)
{
	uint32_t reg_rx_byte_drop_count0;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_BYTE_DROP_COUNT0, reg_rx_byte_drop_count0);

	*byte_drop_count = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_BYTE_DROP_COUNT0, BYTE_DROP_COUNT, reg_rx_byte_drop_count0);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_byte_drop_count0_get(instance=%d, byte_drop_count=0x%x)\n", instance, *byte_drop_count);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_byte_drop_count1_set(uint8_t instance, uint32_t byte_drop_count)
{
	uint32_t reg_rx_byte_drop_count1 = 0;

	reg_rx_byte_drop_count1 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_BYTE_DROP_COUNT1, BYTE_DROP_COUNT, reg_rx_byte_drop_count1, byte_drop_count);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_BYTE_DROP_COUNT1, reg_rx_byte_drop_count1);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_byte_drop_count1_set(instance=%d, byte_drop_count=0x%x)\n", instance, byte_drop_count);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_byte_drop_count1_get(uint8_t instance, uint32_t *byte_drop_count)
{
	uint32_t reg_rx_byte_drop_count1;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_BYTE_DROP_COUNT1, reg_rx_byte_drop_count1);

	*byte_drop_count = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_BYTE_DROP_COUNT1, BYTE_DROP_COUNT, reg_rx_byte_drop_count1);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_byte_drop_count1_get(instance=%d, byte_drop_count=0x%x)\n", instance, *byte_drop_count);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_byte_drop_count2_set(uint8_t instance, uint32_t byte_drop_count)
{
	uint32_t reg_rx_byte_drop_count2 = 0;

	reg_rx_byte_drop_count2 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_BYTE_DROP_COUNT2, BYTE_DROP_COUNT, reg_rx_byte_drop_count2, byte_drop_count);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_BYTE_DROP_COUNT2, reg_rx_byte_drop_count2);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_byte_drop_count2_set(instance=%d, byte_drop_count=0x%x)\n", instance, byte_drop_count);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_byte_drop_count2_get(uint8_t instance, uint32_t *byte_drop_count)
{
	uint32_t reg_rx_byte_drop_count2;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_BYTE_DROP_COUNT2, reg_rx_byte_drop_count2);

	*byte_drop_count = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_BYTE_DROP_COUNT2, BYTE_DROP_COUNT, reg_rx_byte_drop_count2);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_byte_drop_count2_get(instance=%d, byte_drop_count=0x%x)\n", instance, *byte_drop_count);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_byte_drop_count3_set(uint8_t instance, uint32_t byte_drop_count)
{
	uint32_t reg_rx_byte_drop_count3 = 0;

	reg_rx_byte_drop_count3 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_BYTE_DROP_COUNT3, BYTE_DROP_COUNT, reg_rx_byte_drop_count3, byte_drop_count);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_BYTE_DROP_COUNT3, reg_rx_byte_drop_count3);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_byte_drop_count3_set(instance=%d, byte_drop_count=0x%x)\n", instance, byte_drop_count);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_byte_drop_count3_get(uint8_t instance, uint32_t *byte_drop_count)
{
	uint32_t reg_rx_byte_drop_count3;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_BYTE_DROP_COUNT3, reg_rx_byte_drop_count3);

	*byte_drop_count = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_BYTE_DROP_COUNT3, BYTE_DROP_COUNT, reg_rx_byte_drop_count3);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_byte_drop_count3_get(instance=%d, byte_drop_count=0x%x)\n", instance, *byte_drop_count);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_pattern0_set(uint8_t instance, uint32_t pattern)
{
	uint32_t reg_rx_match_pattern0 = 0;

	reg_rx_match_pattern0 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN0, PATTERN, reg_rx_match_pattern0, pattern);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN0, reg_rx_match_pattern0);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_pattern0_set(instance=%d, pattern=0x%x)\n", instance, pattern);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_pattern0_get(uint8_t instance, uint32_t *pattern)
{
	uint32_t reg_rx_match_pattern0;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN0, reg_rx_match_pattern0);

	*pattern = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN0, PATTERN, reg_rx_match_pattern0);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_pattern0_get(instance=%d, pattern=0x%x)\n", instance, *pattern);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_pattern1_set(uint8_t instance, uint32_t pattern)
{
	uint32_t reg_rx_match_pattern1 = 0;

	reg_rx_match_pattern1 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN1, PATTERN, reg_rx_match_pattern1, pattern);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN1, reg_rx_match_pattern1);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_pattern1_set(instance=%d, pattern=0x%x)\n", instance, pattern);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_pattern1_get(uint8_t instance, uint32_t *pattern)
{
	uint32_t reg_rx_match_pattern1;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN1, reg_rx_match_pattern1);

	*pattern = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN1, PATTERN, reg_rx_match_pattern1);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_pattern1_get(instance=%d, pattern=0x%x)\n", instance, *pattern);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_pattern2_set(uint8_t instance, uint32_t pattern)
{
	uint32_t reg_rx_match_pattern2 = 0;

	reg_rx_match_pattern2 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN2, PATTERN, reg_rx_match_pattern2, pattern);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN2, reg_rx_match_pattern2);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_pattern2_set(instance=%d, pattern=0x%x)\n", instance, pattern);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_pattern2_get(uint8_t instance, uint32_t *pattern)
{
	uint32_t reg_rx_match_pattern2;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN2, reg_rx_match_pattern2);

	*pattern = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN2, PATTERN, reg_rx_match_pattern2);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_pattern2_get(instance=%d, pattern=0x%x)\n", instance, *pattern);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_pattern3_set(uint8_t instance, uint32_t pattern)
{
	uint32_t reg_rx_match_pattern3 = 0;

	reg_rx_match_pattern3 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN3, PATTERN, reg_rx_match_pattern3, pattern);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN3, reg_rx_match_pattern3);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_pattern3_set(instance=%d, pattern=0x%x)\n", instance, pattern);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_pattern3_get(uint8_t instance, uint32_t *pattern)
{
	uint32_t reg_rx_match_pattern3;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN3, reg_rx_match_pattern3);

	*pattern = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN3, PATTERN, reg_rx_match_pattern3);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_pattern3_get(instance=%d, pattern=0x%x)\n", instance, *pattern);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_pattern4_set(uint8_t instance, uint32_t pattern)
{
	uint32_t reg_rx_match_pattern4 = 0;

	reg_rx_match_pattern4 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN4, PATTERN, reg_rx_match_pattern4, pattern);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN4, reg_rx_match_pattern4);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_pattern4_set(instance=%d, pattern=0x%x)\n", instance, pattern);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_pattern4_get(uint8_t instance, uint32_t *pattern)
{
	uint32_t reg_rx_match_pattern4;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN4, reg_rx_match_pattern4);

	*pattern = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN4, PATTERN, reg_rx_match_pattern4);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_pattern4_get(instance=%d, pattern=0x%x)\n", instance, *pattern);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_pattern5_set(uint8_t instance, uint32_t pattern)
{
	uint32_t reg_rx_match_pattern5 = 0;

	reg_rx_match_pattern5 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN5, PATTERN, reg_rx_match_pattern5, pattern);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN5, reg_rx_match_pattern5);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_pattern5_set(instance=%d, pattern=0x%x)\n", instance, pattern);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_pattern5_get(uint8_t instance, uint32_t *pattern)
{
	uint32_t reg_rx_match_pattern5;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN5, reg_rx_match_pattern5);

	*pattern = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN5, PATTERN, reg_rx_match_pattern5);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_pattern5_get(instance=%d, pattern=0x%x)\n", instance, *pattern);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_pattern6_0_set(uint8_t instance, uint32_t pattern)
{
	uint32_t reg_rx_match_pattern6_0 = 0;

	reg_rx_match_pattern6_0 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN6_0, PATTERN, reg_rx_match_pattern6_0, pattern);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN6_0, reg_rx_match_pattern6_0);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_pattern6_0_set(instance=%d, pattern=0x%x)\n", instance, pattern);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_pattern6_0_get(uint8_t instance, uint32_t *pattern)
{
	uint32_t reg_rx_match_pattern6_0;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN6_0, reg_rx_match_pattern6_0);

	*pattern = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN6_0, PATTERN, reg_rx_match_pattern6_0);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_pattern6_0_get(instance=%d, pattern=0x%x)\n", instance, *pattern);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_pattern6_1_set(uint8_t instance, uint32_t pattern)
{
	uint32_t reg_rx_match_pattern6_1 = 0;

	reg_rx_match_pattern6_1 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN6_1, PATTERN, reg_rx_match_pattern6_1, pattern);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN6_1, reg_rx_match_pattern6_1);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_pattern6_1_set(instance=%d, pattern=0x%x)\n", instance, pattern);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_pattern6_1_get(uint8_t instance, uint32_t *pattern)
{
	uint32_t reg_rx_match_pattern6_1;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN6_1, reg_rx_match_pattern6_1);

	*pattern = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN6_1, PATTERN, reg_rx_match_pattern6_1);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_pattern6_1_get(instance=%d, pattern=0x%x)\n", instance, *pattern);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_pattern7_0_set(uint8_t instance, uint32_t pattern)
{
	uint32_t reg_rx_match_pattern7_0 = 0;

	reg_rx_match_pattern7_0 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN7_0, PATTERN, reg_rx_match_pattern7_0, pattern);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN7_0, reg_rx_match_pattern7_0);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_pattern7_0_set(instance=%d, pattern=0x%x)\n", instance, pattern);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_pattern7_0_get(uint8_t instance, uint32_t *pattern)
{
	uint32_t reg_rx_match_pattern7_0;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN7_0, reg_rx_match_pattern7_0);

	*pattern = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN7_0, PATTERN, reg_rx_match_pattern7_0);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_pattern7_0_get(instance=%d, pattern=0x%x)\n", instance, *pattern);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_pattern7_1_set(uint8_t instance, uint32_t pattern)
{
	uint32_t reg_rx_match_pattern7_1 = 0;

	reg_rx_match_pattern7_1 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN7_1, PATTERN, reg_rx_match_pattern7_1, pattern);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN7_1, reg_rx_match_pattern7_1);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_pattern7_1_set(instance=%d, pattern=0x%x)\n", instance, pattern);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_pattern7_1_get(uint8_t instance, uint32_t *pattern)
{
	uint32_t reg_rx_match_pattern7_1;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN7_1, reg_rx_match_pattern7_1);

	*pattern = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_MATCH_PATTERN7_1, PATTERN, reg_rx_match_pattern7_1);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_pattern7_1_get(instance=%d, pattern=0x%x)\n", instance, *pattern);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_mask0_set(uint8_t instance, uint32_t mask)
{
	uint32_t reg_rx_match_mask0 = 0;

	reg_rx_match_mask0 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_MATCH_MASK0, MASK, reg_rx_match_mask0, mask);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_MATCH_MASK0, reg_rx_match_mask0);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_mask0_set(instance=%d, mask=0x%x)\n", instance, mask);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_mask0_get(uint8_t instance, uint32_t *mask)
{
	uint32_t reg_rx_match_mask0;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_MATCH_MASK0, reg_rx_match_mask0);

	*mask = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_MATCH_MASK0, MASK, reg_rx_match_mask0);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_mask0_get(instance=%d, mask=0x%x)\n", instance, *mask);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_mask1_set(uint8_t instance, uint32_t mask)
{
	uint32_t reg_rx_match_mask1 = 0;

	reg_rx_match_mask1 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_MATCH_MASK1, MASK, reg_rx_match_mask1, mask);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_MATCH_MASK1, reg_rx_match_mask1);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_mask1_set(instance=%d, mask=0x%x)\n", instance, mask);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_mask1_get(uint8_t instance, uint32_t *mask)
{
	uint32_t reg_rx_match_mask1;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_MATCH_MASK1, reg_rx_match_mask1);

	*mask = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_MATCH_MASK1, MASK, reg_rx_match_mask1);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_mask1_get(instance=%d, mask=0x%x)\n", instance, *mask);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_mask2_set(uint8_t instance, uint32_t mask)
{
	uint32_t reg_rx_match_mask2 = 0;

	reg_rx_match_mask2 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_MATCH_MASK2, MASK, reg_rx_match_mask2, mask);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_MATCH_MASK2, reg_rx_match_mask2);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_mask2_set(instance=%d, mask=0x%x)\n", instance, mask);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_mask2_get(uint8_t instance, uint32_t *mask)
{
	uint32_t reg_rx_match_mask2;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_MATCH_MASK2, reg_rx_match_mask2);

	*mask = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_MATCH_MASK2, MASK, reg_rx_match_mask2);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_mask2_get(instance=%d, mask=0x%x)\n", instance, *mask);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_mask3_set(uint8_t instance, uint32_t mask)
{
	uint32_t reg_rx_match_mask3 = 0;

	reg_rx_match_mask3 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_MATCH_MASK3, MASK, reg_rx_match_mask3, mask);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_MATCH_MASK3, reg_rx_match_mask3);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_mask3_set(instance=%d, mask=0x%x)\n", instance, mask);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_mask3_get(uint8_t instance, uint32_t *mask)
{
	uint32_t reg_rx_match_mask3;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_MATCH_MASK3, reg_rx_match_mask3);

	*mask = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_MATCH_MASK3, MASK, reg_rx_match_mask3);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_mask3_get(instance=%d, mask=0x%x)\n", instance, *mask);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_mask4_set(uint8_t instance, uint32_t mask)
{
	uint32_t reg_rx_match_mask4 = 0;

	reg_rx_match_mask4 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_MATCH_MASK4, MASK, reg_rx_match_mask4, mask);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_MATCH_MASK4, reg_rx_match_mask4);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_mask4_set(instance=%d, mask=0x%x)\n", instance, mask);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_mask4_get(uint8_t instance, uint32_t *mask)
{
	uint32_t reg_rx_match_mask4;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_MATCH_MASK4, reg_rx_match_mask4);

	*mask = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_MATCH_MASK4, MASK, reg_rx_match_mask4);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_mask4_get(instance=%d, mask=0x%x)\n", instance, *mask);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_mask5_set(uint8_t instance, uint32_t mask)
{
	uint32_t reg_rx_match_mask5 = 0;

	reg_rx_match_mask5 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_MATCH_MASK5, MASK, reg_rx_match_mask5, mask);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_MATCH_MASK5, reg_rx_match_mask5);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_mask5_set(instance=%d, mask=0x%x)\n", instance, mask);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_mask5_get(uint8_t instance, uint32_t *mask)
{
	uint32_t reg_rx_match_mask5;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_MATCH_MASK5, reg_rx_match_mask5);

	*mask = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_MATCH_MASK5, MASK, reg_rx_match_mask5);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_mask5_get(instance=%d, mask=0x%x)\n", instance, *mask);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_mask6_0_set(uint8_t instance, uint32_t mask)
{
	uint32_t reg_rx_match_mask6_0 = 0;

	reg_rx_match_mask6_0 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_MATCH_MASK6_0, MASK, reg_rx_match_mask6_0, mask);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_MATCH_MASK6_0, reg_rx_match_mask6_0);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_mask6_0_set(instance=%d, mask=0x%x)\n", instance, mask);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_mask6_0_get(uint8_t instance, uint32_t *mask)
{
	uint32_t reg_rx_match_mask6_0;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_MATCH_MASK6_0, reg_rx_match_mask6_0);

	*mask = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_MATCH_MASK6_0, MASK, reg_rx_match_mask6_0);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_mask6_0_get(instance=%d, mask=0x%x)\n", instance, *mask);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_mask6_1_set(uint8_t instance, uint32_t mask)
{
	uint32_t reg_rx_match_mask6_1 = 0;

	reg_rx_match_mask6_1 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_MATCH_MASK6_1, MASK, reg_rx_match_mask6_1, mask);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_MATCH_MASK6_1, reg_rx_match_mask6_1);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_mask6_1_set(instance=%d, mask=0x%x)\n", instance, mask);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_mask6_1_get(uint8_t instance, uint32_t *mask)
{
	uint32_t reg_rx_match_mask6_1;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_MATCH_MASK6_1, reg_rx_match_mask6_1);

	*mask = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_MATCH_MASK6_1, MASK, reg_rx_match_mask6_1);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_mask6_1_get(instance=%d, mask=0x%x)\n", instance, *mask);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_mask7_0_set(uint8_t instance, uint32_t mask)
{
	uint32_t reg_rx_match_mask7_0 = 0;

	reg_rx_match_mask7_0 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_MATCH_MASK7_0, MASK, reg_rx_match_mask7_0, mask);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_MATCH_MASK7_0, reg_rx_match_mask7_0);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_mask7_0_set(instance=%d, mask=0x%x)\n", instance, mask);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_mask7_0_get(uint8_t instance, uint32_t *mask)
{
	uint32_t reg_rx_match_mask7_0;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_MATCH_MASK7_0, reg_rx_match_mask7_0);

	*mask = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_MATCH_MASK7_0, MASK, reg_rx_match_mask7_0);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_mask7_0_get(instance=%d, mask=0x%x)\n", instance, *mask);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_mask7_1_set(uint8_t instance, uint32_t mask)
{
	uint32_t reg_rx_match_mask7_1 = 0;

	reg_rx_match_mask7_1 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_MATCH_MASK7_1, MASK, reg_rx_match_mask7_1, mask);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_MATCH_MASK7_1, reg_rx_match_mask7_1);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_mask7_1_set(instance=%d, mask=0x%x)\n", instance, mask);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_mask7_1_get(uint8_t instance, uint32_t *mask)
{
	uint32_t reg_rx_match_mask7_1;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_MATCH_MASK7_1, reg_rx_match_mask7_1);

	*mask = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_MATCH_MASK7_1, MASK, reg_rx_match_mask7_1);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_mask7_1_get(instance=%d, mask=0x%x)\n", instance, *mask);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_offset0_set(uint8_t instance, uint8_t offset)
{
	uint32_t reg_rx_match_offset0 = 0;

	reg_rx_match_offset0 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET0, OFFSET, reg_rx_match_offset0, offset);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET0, reg_rx_match_offset0);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_offset0_set(instance=%d, offset=0x%x)\n", instance, offset);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_offset0_get(uint8_t instance, uint8_t *offset)
{
	uint32_t reg_rx_match_offset0;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET0, reg_rx_match_offset0);

	*offset = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET0, OFFSET, reg_rx_match_offset0);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_offset0_get(instance=%d, offset=0x%x)\n", instance, *offset);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_offset1_set(uint8_t instance, uint8_t offset)
{
	uint32_t reg_rx_match_offset1 = 0;

	reg_rx_match_offset1 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET1, OFFSET, reg_rx_match_offset1, offset);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET1, reg_rx_match_offset1);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_offset1_set(instance=%d, offset=0x%x)\n", instance, offset);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_offset1_get(uint8_t instance, uint8_t *offset)
{
	uint32_t reg_rx_match_offset1;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET1, reg_rx_match_offset1);

	*offset = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET1, OFFSET, reg_rx_match_offset1);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_offset1_get(instance=%d, offset=0x%x)\n", instance, *offset);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_offset2_set(uint8_t instance, uint8_t offset)
{
	uint32_t reg_rx_match_offset2 = 0;

	reg_rx_match_offset2 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET2, OFFSET, reg_rx_match_offset2, offset);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET2, reg_rx_match_offset2);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_offset2_set(instance=%d, offset=0x%x)\n", instance, offset);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_offset2_get(uint8_t instance, uint8_t *offset)
{
	uint32_t reg_rx_match_offset2;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET2, reg_rx_match_offset2);

	*offset = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET2, OFFSET, reg_rx_match_offset2);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_offset2_get(instance=%d, offset=0x%x)\n", instance, *offset);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_offset3_set(uint8_t instance, uint8_t offset)
{
	uint32_t reg_rx_match_offset3 = 0;

	reg_rx_match_offset3 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET3, OFFSET, reg_rx_match_offset3, offset);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET3, reg_rx_match_offset3);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_offset3_set(instance=%d, offset=0x%x)\n", instance, offset);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_offset3_get(uint8_t instance, uint8_t *offset)
{
	uint32_t reg_rx_match_offset3;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET3, reg_rx_match_offset3);

	*offset = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET3, OFFSET, reg_rx_match_offset3);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_offset3_get(instance=%d, offset=0x%x)\n", instance, *offset);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_offset4_set(uint8_t instance, uint8_t offset)
{
	uint32_t reg_rx_match_offset4 = 0;

	reg_rx_match_offset4 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET4, OFFSET, reg_rx_match_offset4, offset);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET4, reg_rx_match_offset4);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_offset4_set(instance=%d, offset=0x%x)\n", instance, offset);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_offset4_get(uint8_t instance, uint8_t *offset)
{
	uint32_t reg_rx_match_offset4;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET4, reg_rx_match_offset4);

	*offset = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET4, OFFSET, reg_rx_match_offset4);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_offset4_get(instance=%d, offset=0x%x)\n", instance, *offset);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_offset5_set(uint8_t instance, uint8_t offset)
{
	uint32_t reg_rx_match_offset5 = 0;

	reg_rx_match_offset5 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET5, OFFSET, reg_rx_match_offset5, offset);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET5, reg_rx_match_offset5);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_offset5_set(instance=%d, offset=0x%x)\n", instance, offset);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_offset5_get(uint8_t instance, uint8_t *offset)
{
	uint32_t reg_rx_match_offset5;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET5, reg_rx_match_offset5);

	*offset = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET5, OFFSET, reg_rx_match_offset5);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_offset5_get(instance=%d, offset=0x%x)\n", instance, *offset);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_offset6_set(uint8_t instance, uint8_t offset)
{
	uint32_t reg_rx_match_offset6 = 0;

	reg_rx_match_offset6 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET6, OFFSET, reg_rx_match_offset6, offset);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET6, reg_rx_match_offset6);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_offset6_set(instance=%d, offset=0x%x)\n", instance, offset);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_offset6_get(uint8_t instance, uint8_t *offset)
{
	uint32_t reg_rx_match_offset6;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET6, reg_rx_match_offset6);

	*offset = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET6, OFFSET, reg_rx_match_offset6);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_offset6_get(instance=%d, offset=0x%x)\n", instance, *offset);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_offset7_set(uint8_t instance, uint8_t offset)
{
	uint32_t reg_rx_match_offset7 = 0;

	reg_rx_match_offset7 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET7, OFFSET, reg_rx_match_offset7, offset);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET7, reg_rx_match_offset7);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_offset7_set(instance=%d, offset=0x%x)\n", instance, offset);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_match_offset7_get(uint8_t instance, uint8_t *offset)
{
	uint32_t reg_rx_match_offset7;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET7, reg_rx_match_offset7);

	*offset = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_MATCH_OFFSET7, OFFSET, reg_rx_match_offset7);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_match_offset7_get(instance=%d, offset=0x%x)\n", instance, *offset);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_priority_match_enable0_set(uint8_t instance, uint8_t enable_priority_match)
{
	uint32_t reg_rx_priority_match_enable0 = 0;

	reg_rx_priority_match_enable0 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_PRIORITY_MATCH_ENABLE0, ENABLE_PRIORITY_MATCH, reg_rx_priority_match_enable0, enable_priority_match);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_PRIORITY_MATCH_ENABLE0, reg_rx_priority_match_enable0);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_priority_match_enable0_set(instance=%d, enable_priority_match=0x%x)\n", instance, enable_priority_match);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_priority_match_enable0_get(uint8_t instance, uint8_t *enable_priority_match)
{
	uint32_t reg_rx_priority_match_enable0;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_PRIORITY_MATCH_ENABLE0, reg_rx_priority_match_enable0);

	*enable_priority_match = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_PRIORITY_MATCH_ENABLE0, ENABLE_PRIORITY_MATCH, reg_rx_priority_match_enable0);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_priority_match_enable0_get(instance=%d, enable_priority_match=0x%x)\n", instance, *enable_priority_match);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_priority_match_enable1_set(uint8_t instance, uint8_t enable_priority_match)
{
	uint32_t reg_rx_priority_match_enable1 = 0;

	reg_rx_priority_match_enable1 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_PRIORITY_MATCH_ENABLE1, ENABLE_PRIORITY_MATCH, reg_rx_priority_match_enable1, enable_priority_match);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_PRIORITY_MATCH_ENABLE1, reg_rx_priority_match_enable1);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_priority_match_enable1_set(instance=%d, enable_priority_match=0x%x)\n", instance, enable_priority_match);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_priority_match_enable1_get(uint8_t instance, uint8_t *enable_priority_match)
{
	uint32_t reg_rx_priority_match_enable1;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_PRIORITY_MATCH_ENABLE1, reg_rx_priority_match_enable1);

	*enable_priority_match = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_PRIORITY_MATCH_ENABLE1, ENABLE_PRIORITY_MATCH, reg_rx_priority_match_enable1);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_priority_match_enable1_get(instance=%d, enable_priority_match=0x%x)\n", instance, *enable_priority_match);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_priority_match_enable2_set(uint8_t instance, uint8_t enable_priority_match)
{
	uint32_t reg_rx_priority_match_enable2 = 0;

	reg_rx_priority_match_enable2 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_PRIORITY_MATCH_ENABLE2, ENABLE_PRIORITY_MATCH, reg_rx_priority_match_enable2, enable_priority_match);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_PRIORITY_MATCH_ENABLE2, reg_rx_priority_match_enable2);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_priority_match_enable2_set(instance=%d, enable_priority_match=0x%x)\n", instance, enable_priority_match);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_priority_match_enable2_get(uint8_t instance, uint8_t *enable_priority_match)
{
	uint32_t reg_rx_priority_match_enable2;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_PRIORITY_MATCH_ENABLE2, reg_rx_priority_match_enable2);

	*enable_priority_match = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_PRIORITY_MATCH_ENABLE2, ENABLE_PRIORITY_MATCH, reg_rx_priority_match_enable2);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_priority_match_enable2_get(instance=%d, enable_priority_match=0x%x)\n", instance, *enable_priority_match);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_priority_match_enable3_set(uint8_t instance, uint8_t enable_priority_match)
{
	uint32_t reg_rx_priority_match_enable3 = 0;

	reg_rx_priority_match_enable3 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_PRIORITY_MATCH_ENABLE3, ENABLE_PRIORITY_MATCH, reg_rx_priority_match_enable3, enable_priority_match);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_PRIORITY_MATCH_ENABLE3, reg_rx_priority_match_enable3);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_priority_match_enable3_set(instance=%d, enable_priority_match=0x%x)\n", instance, enable_priority_match);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_priority_match_enable3_get(uint8_t instance, uint8_t *enable_priority_match)
{
	uint32_t reg_rx_priority_match_enable3;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_PRIORITY_MATCH_ENABLE3, reg_rx_priority_match_enable3);

	*enable_priority_match = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_PRIORITY_MATCH_ENABLE3, ENABLE_PRIORITY_MATCH, reg_rx_priority_match_enable3);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_priority_match_enable3_get(instance=%d, enable_priority_match=0x%x)\n", instance, *enable_priority_match);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_detect_match_enable0_set(uint8_t instance, uint8_t enable_detect)
{
	uint32_t reg_rx_detect_match_enable0 = 0;

	reg_rx_detect_match_enable0 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_DETECT_MATCH_ENABLE0, ENABLE_DETECT, reg_rx_detect_match_enable0, enable_detect);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_DETECT_MATCH_ENABLE0, reg_rx_detect_match_enable0);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_detect_match_enable0_set(instance=%d, enable_detect=0x%x)\n", instance, enable_detect);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_detect_match_enable0_get(uint8_t instance, uint8_t *enable_detect)
{
	uint32_t reg_rx_detect_match_enable0;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_DETECT_MATCH_ENABLE0, reg_rx_detect_match_enable0);

	*enable_detect = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_DETECT_MATCH_ENABLE0, ENABLE_DETECT, reg_rx_detect_match_enable0);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_detect_match_enable0_get(instance=%d, enable_detect=0x%x)\n", instance, *enable_detect);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_detect_match_enable1_set(uint8_t instance, uint8_t enable_detect)
{
	uint32_t reg_rx_detect_match_enable1 = 0;

	reg_rx_detect_match_enable1 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_DETECT_MATCH_ENABLE1, ENABLE_DETECT, reg_rx_detect_match_enable1, enable_detect);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_DETECT_MATCH_ENABLE1, reg_rx_detect_match_enable1);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_detect_match_enable1_set(instance=%d, enable_detect=0x%x)\n", instance, enable_detect);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_detect_match_enable1_get(uint8_t instance, uint8_t *enable_detect)
{
	uint32_t reg_rx_detect_match_enable1;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_DETECT_MATCH_ENABLE1, reg_rx_detect_match_enable1);

	*enable_detect = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_DETECT_MATCH_ENABLE1, ENABLE_DETECT, reg_rx_detect_match_enable1);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_detect_match_enable1_get(instance=%d, enable_detect=0x%x)\n", instance, *enable_detect);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_detect_match_enable2_set(uint8_t instance, uint8_t enable_detect)
{
	uint32_t reg_rx_detect_match_enable2 = 0;

	reg_rx_detect_match_enable2 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_DETECT_MATCH_ENABLE2, ENABLE_DETECT, reg_rx_detect_match_enable2, enable_detect);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_DETECT_MATCH_ENABLE2, reg_rx_detect_match_enable2);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_detect_match_enable2_set(instance=%d, enable_detect=0x%x)\n", instance, enable_detect);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_detect_match_enable2_get(uint8_t instance, uint8_t *enable_detect)
{
	uint32_t reg_rx_detect_match_enable2;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_DETECT_MATCH_ENABLE2, reg_rx_detect_match_enable2);

	*enable_detect = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_DETECT_MATCH_ENABLE2, ENABLE_DETECT, reg_rx_detect_match_enable2);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_detect_match_enable2_get(instance=%d, enable_detect=0x%x)\n", instance, *enable_detect);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_detect_match_enable3_set(uint8_t instance, uint8_t enable_detect)
{
	uint32_t reg_rx_detect_match_enable3 = 0;

	reg_rx_detect_match_enable3 = RU_FIELD_SET(instance, PMA50_PMA_TOP, RX_DETECT_MATCH_ENABLE3, ENABLE_DETECT, reg_rx_detect_match_enable3, enable_detect);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, RX_DETECT_MATCH_ENABLE3, reg_rx_detect_match_enable3);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_detect_match_enable3_set(instance=%d, enable_detect=0x%x)\n", instance, enable_detect);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_detect_match_enable3_get(uint8_t instance, uint8_t *enable_detect)
{
	uint32_t reg_rx_detect_match_enable3;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_DETECT_MATCH_ENABLE3, reg_rx_detect_match_enable3);

	*enable_detect = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_DETECT_MATCH_ENABLE3, ENABLE_DETECT, reg_rx_detect_match_enable3);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_detect_match_enable3_get(instance=%d, enable_detect=0x%x)\n", instance, *enable_detect);

	return 0;
}

int pm_ag_drv_pma50_pma_top_tx_if_ctrl0_set(uint8_t instance, uint16_t set_credits)
{
	uint32_t reg_tx_if_ctrl0 = 0;

	reg_tx_if_ctrl0 = RU_FIELD_SET(instance, PMA50_PMA_TOP, TX_IF_CTRL0, SET_CREDITS, reg_tx_if_ctrl0, set_credits);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, TX_IF_CTRL0, reg_tx_if_ctrl0);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_tx_if_ctrl0_set(instance=%d, set_credits=0x%x)\n", instance, set_credits);

	return 0;
}

int pm_ag_drv_pma50_pma_top_tx_if_ctrl0_get(uint8_t instance, uint16_t *set_credits)
{
	uint32_t reg_tx_if_ctrl0;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, TX_IF_CTRL0, reg_tx_if_ctrl0);

	*set_credits = RU_FIELD_GET(instance, PMA50_PMA_TOP, TX_IF_CTRL0, SET_CREDITS, reg_tx_if_ctrl0);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_tx_if_ctrl0_get(instance=%d, set_credits=0x%x)\n", instance, *set_credits);

	return 0;
}

int pm_ag_drv_pma50_pma_top_tx_if_ctrl1_set(uint8_t instance, uint16_t set_credits)
{
	uint32_t reg_tx_if_ctrl1 = 0;

	reg_tx_if_ctrl1 = RU_FIELD_SET(instance, PMA50_PMA_TOP, TX_IF_CTRL1, SET_CREDITS, reg_tx_if_ctrl1, set_credits);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, TX_IF_CTRL1, reg_tx_if_ctrl1);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_tx_if_ctrl1_set(instance=%d, set_credits=0x%x)\n", instance, set_credits);

	return 0;
}

int pm_ag_drv_pma50_pma_top_tx_if_ctrl1_get(uint8_t instance, uint16_t *set_credits)
{
	uint32_t reg_tx_if_ctrl1;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, TX_IF_CTRL1, reg_tx_if_ctrl1);

	*set_credits = RU_FIELD_GET(instance, PMA50_PMA_TOP, TX_IF_CTRL1, SET_CREDITS, reg_tx_if_ctrl1);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_tx_if_ctrl1_get(instance=%d, set_credits=0x%x)\n", instance, *set_credits);

	return 0;
}

int pm_ag_drv_pma50_pma_top_tx_if_ctrl2_set(uint8_t instance, uint16_t set_credits)
{
	uint32_t reg_tx_if_ctrl2 = 0;

	reg_tx_if_ctrl2 = RU_FIELD_SET(instance, PMA50_PMA_TOP, TX_IF_CTRL2, SET_CREDITS, reg_tx_if_ctrl2, set_credits);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, TX_IF_CTRL2, reg_tx_if_ctrl2);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_tx_if_ctrl2_set(instance=%d, set_credits=0x%x)\n", instance, set_credits);

	return 0;
}

int pm_ag_drv_pma50_pma_top_tx_if_ctrl2_get(uint8_t instance, uint16_t *set_credits)
{
	uint32_t reg_tx_if_ctrl2;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, TX_IF_CTRL2, reg_tx_if_ctrl2);

	*set_credits = RU_FIELD_GET(instance, PMA50_PMA_TOP, TX_IF_CTRL2, SET_CREDITS, reg_tx_if_ctrl2);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_tx_if_ctrl2_get(instance=%d, set_credits=0x%x)\n", instance, *set_credits);

	return 0;
}

int pm_ag_drv_pma50_pma_top_tx_if_ctrl3_set(uint8_t instance, uint16_t set_credits)
{
	uint32_t reg_tx_if_ctrl3 = 0;

	reg_tx_if_ctrl3 = RU_FIELD_SET(instance, PMA50_PMA_TOP, TX_IF_CTRL3, SET_CREDITS, reg_tx_if_ctrl3, set_credits);

	RU_REG_WRITE(instance, PMA50_PMA_TOP, TX_IF_CTRL3, reg_tx_if_ctrl3);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_tx_if_ctrl3_set(instance=%d, set_credits=0x%x)\n", instance, set_credits);

	return 0;
}

int pm_ag_drv_pma50_pma_top_tx_if_ctrl3_get(uint8_t instance, uint16_t *set_credits)
{
	uint32_t reg_tx_if_ctrl3;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, TX_IF_CTRL3, reg_tx_if_ctrl3);

	*set_credits = RU_FIELD_GET(instance, PMA50_PMA_TOP, TX_IF_CTRL3, SET_CREDITS, reg_tx_if_ctrl3);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_tx_if_ctrl3_get(instance=%d, set_credits=0x%x)\n", instance, *set_credits);

	return 0;
}

int pm_ag_drv_pma50_pma_top_tx_fifo_fill_lvl0_get(uint8_t instance, uint16_t *fifo_fill_lvl)
{
	uint32_t reg_tx_fifo_fill_lvl0;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, TX_FIFO_FILL_LVL0, reg_tx_fifo_fill_lvl0);

	*fifo_fill_lvl = RU_FIELD_GET(instance, PMA50_PMA_TOP, TX_FIFO_FILL_LVL0, FIFO_FILL_LVL, reg_tx_fifo_fill_lvl0);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_tx_fifo_fill_lvl0_get(instance=%d, fifo_fill_lvl=0x%x)\n", instance, *fifo_fill_lvl);

	return 0;
}

int pm_ag_drv_pma50_pma_top_tx_fifo_fill_lvl1_get(uint8_t instance, uint16_t *fifo_fill_lvl)
{
	uint32_t reg_tx_fifo_fill_lvl1;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, TX_FIFO_FILL_LVL1, reg_tx_fifo_fill_lvl1);

	*fifo_fill_lvl = RU_FIELD_GET(instance, PMA50_PMA_TOP, TX_FIFO_FILL_LVL1, FIFO_FILL_LVL, reg_tx_fifo_fill_lvl1);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_tx_fifo_fill_lvl1_get(instance=%d, fifo_fill_lvl=0x%x)\n", instance, *fifo_fill_lvl);

	return 0;
}

int pm_ag_drv_pma50_pma_top_tx_fifo_fill_lvl2_get(uint8_t instance, uint16_t *fifo_fill_lvl)
{
	uint32_t reg_tx_fifo_fill_lvl2;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, TX_FIFO_FILL_LVL2, reg_tx_fifo_fill_lvl2);

	*fifo_fill_lvl = RU_FIELD_GET(instance, PMA50_PMA_TOP, TX_FIFO_FILL_LVL2, FIFO_FILL_LVL, reg_tx_fifo_fill_lvl2);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_tx_fifo_fill_lvl2_get(instance=%d, fifo_fill_lvl=0x%x)\n", instance, *fifo_fill_lvl);

	return 0;
}

int pm_ag_drv_pma50_pma_top_tx_fifo_fill_lvl3_get(uint8_t instance, uint16_t *fifo_fill_lvl)
{
	uint32_t reg_tx_fifo_fill_lvl3;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, TX_FIFO_FILL_LVL3, reg_tx_fifo_fill_lvl3);

	*fifo_fill_lvl = RU_FIELD_GET(instance, PMA50_PMA_TOP, TX_FIFO_FILL_LVL3, FIFO_FILL_LVL, reg_tx_fifo_fill_lvl3);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_tx_fifo_fill_lvl3_get(instance=%d, fifo_fill_lvl=0x%x)\n", instance, *fifo_fill_lvl);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_fifo_fill_lvl0_get(uint8_t instance, uint16_t *fifo_fill_lvl)
{
	uint32_t reg_rx_fifo_fill_lvl0;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_FIFO_FILL_LVL0, reg_rx_fifo_fill_lvl0);

	*fifo_fill_lvl = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_FIFO_FILL_LVL0, FIFO_FILL_LVL, reg_rx_fifo_fill_lvl0);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_fifo_fill_lvl0_get(instance=%d, fifo_fill_lvl=0x%x)\n", instance, *fifo_fill_lvl);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_fifo_fill_lvl1_get(uint8_t instance, uint16_t *fifo_fill_lvl)
{
	uint32_t reg_rx_fifo_fill_lvl1;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_FIFO_FILL_LVL1, reg_rx_fifo_fill_lvl1);

	*fifo_fill_lvl = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_FIFO_FILL_LVL1, FIFO_FILL_LVL, reg_rx_fifo_fill_lvl1);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_fifo_fill_lvl1_get(instance=%d, fifo_fill_lvl=0x%x)\n", instance, *fifo_fill_lvl);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_fifo_fill_lvl2_get(uint8_t instance, uint16_t *fifo_fill_lvl)
{
	uint32_t reg_rx_fifo_fill_lvl2;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_FIFO_FILL_LVL2, reg_rx_fifo_fill_lvl2);

	*fifo_fill_lvl = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_FIFO_FILL_LVL2, FIFO_FILL_LVL, reg_rx_fifo_fill_lvl2);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_fifo_fill_lvl2_get(instance=%d, fifo_fill_lvl=0x%x)\n", instance, *fifo_fill_lvl);

	return 0;
}

int pm_ag_drv_pma50_pma_top_rx_fifo_fill_lvl3_get(uint8_t instance, uint16_t *fifo_fill_lvl)
{
	uint32_t reg_rx_fifo_fill_lvl3;

	RU_REG_READ_IN_PLACE(instance, PMA50_PMA_TOP, RX_FIFO_FILL_LVL3, reg_rx_fifo_fill_lvl3);

	*fifo_fill_lvl = RU_FIELD_GET(instance, PMA50_PMA_TOP, RX_FIFO_FILL_LVL3, FIFO_FILL_LVL, reg_rx_fifo_fill_lvl3);

	PM_DEBUG("pm_ag_drv_pma50_pma_top_rx_fifo_fill_lvl3_get(instance=%d, fifo_fill_lvl=0x%x)\n", instance, *fifo_fill_lvl);

	return 0;
}

