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
#include "pm_ag_drv_pma50_pm_regs.h"

int pm_ag_drv_pma50_pm_regs_pm_config1_set(uint8_t instance, uint8_t drvh)
{
	uint32_t reg_pm_config1 = 0;

	reg_pm_config1 = RU_FIELD_SET(instance, PMA50_PM_REGS, PM_CONFIG1, DRVH, reg_pm_config1, drvh);

	RU_REG_WRITE(instance, PMA50_PM_REGS, PM_CONFIG1, reg_pm_config1);

	PM_DEBUG("pm_ag_drv_pma50_pm_regs_pm_config1_set(instance=%d, drvh=0x%x)\n", instance, drvh);

	return 0;
}

int pm_ag_drv_pma50_pm_regs_pm_config1_get(uint8_t instance, uint8_t *drvh)
{
	uint32_t reg_pm_config1;

	RU_REG_READ_IN_PLACE(instance, PMA50_PM_REGS, PM_CONFIG1, reg_pm_config1);

	*drvh = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_CONFIG1, DRVH, reg_pm_config1);

	PM_DEBUG("pm_ag_drv_pma50_pm_regs_pm_config1_get(instance=%d, drvh=0x%x)\n", instance, *drvh);

	return 0;
}

int pm_ag_drv_pma50_pm_regs_pm_config2_set(uint8_t instance, const pma50_pm_regs_pm_config2 *pm_config2)
{
	uint32_t reg_pm_config2 = 0;

	reg_pm_config2 = RU_FIELD_SET(instance, PMA50_PM_REGS, PM_CONFIG2, PLL0_REFIN_EN, reg_pm_config2, pm_config2->pll0_refin_en);
	reg_pm_config2 = RU_FIELD_SET(instance, PMA50_PM_REGS, PM_CONFIG2, PLL0_REFOUT_EN, reg_pm_config2, pm_config2->pll0_refout_en);
	reg_pm_config2 = RU_FIELD_SET(instance, PMA50_PM_REGS, PM_CONFIG2, PLL1_REFIN_EN, reg_pm_config2, pm_config2->pll1_refin_en);
	reg_pm_config2 = RU_FIELD_SET(instance, PMA50_PM_REGS, PM_CONFIG2, PLL1_REFOUT_EN, reg_pm_config2, pm_config2->pll1_refout_en);
	reg_pm_config2 = RU_FIELD_SET(instance, PMA50_PM_REGS, PM_CONFIG2, PMD_PLL0_EN_EXT_CML_REFCLK_IN, reg_pm_config2, pm_config2->pmd_pll0_en_ext_cml_refclk_in);
	reg_pm_config2 = RU_FIELD_SET(instance, PMA50_PM_REGS, PM_CONFIG2, PMD_PLL0_EN_EXT_CML_REFCLK_OUT, reg_pm_config2, pm_config2->pmd_pll0_en_ext_cml_refclk_out);
	reg_pm_config2 = RU_FIELD_SET(instance, PMA50_PM_REGS, PM_CONFIG2, PMD_PLL0_EN_EXT_CMOS_REFCLK_IN, reg_pm_config2, pm_config2->pmd_pll0_en_ext_cmos_refclk_in);
	reg_pm_config2 = RU_FIELD_SET(instance, PMA50_PM_REGS, PM_CONFIG2, PMD_PLL1_EN_EXT_CML_REFCLK_IN, reg_pm_config2, pm_config2->pmd_pll1_en_ext_cml_refclk_in);
	reg_pm_config2 = RU_FIELD_SET(instance, PMA50_PM_REGS, PM_CONFIG2, PMD_PLL1_EN_EXT_CML_REFCLK_OUT, reg_pm_config2, pm_config2->pmd_pll1_en_ext_cml_refclk_out);
	reg_pm_config2 = RU_FIELD_SET(instance, PMA50_PM_REGS, PM_CONFIG2, PMD_PLL1_EN_EXT_CMOS_REFCLK_IN, reg_pm_config2, pm_config2->pmd_pll1_en_ext_cmos_refclk_in);
	reg_pm_config2 = RU_FIELD_SET(instance, PMA50_PM_REGS, PM_CONFIG2, PMD_PLL0_REFCLK_DIV2, reg_pm_config2, pm_config2->pmd_pll0_refclk_div2);
	reg_pm_config2 = RU_FIELD_SET(instance, PMA50_PM_REGS, PM_CONFIG2, PMD_PLL0_REFCLK_DIV4, reg_pm_config2, pm_config2->pmd_pll0_refclk_div4);
	reg_pm_config2 = RU_FIELD_SET(instance, PMA50_PM_REGS, PM_CONFIG2, PMD_PLL1_REFCLK_DIV2, reg_pm_config2, pm_config2->pmd_pll1_refclk_div2);
	reg_pm_config2 = RU_FIELD_SET(instance, PMA50_PM_REGS, PM_CONFIG2, PMD_PLL1_REFCLK_DIV4, reg_pm_config2, pm_config2->pmd_pll1_refclk_div4);

	RU_REG_WRITE(instance, PMA50_PM_REGS, PM_CONFIG2, reg_pm_config2);

	PM_DEBUG("pm_ag_drv_pma50_pm_regs_pm_config2_set(instance=%d, pm_config2->pll0_refin_en=0x%x, pm_config2->pll0_refout_en=0x%x, pm_config2->pll1_refin_en=0x%x, pm_config2->pll1_refout_en=0x%x, pm_config2->pmd_pll0_en_ext_cml_refclk_in=0x%x, pm_config2->pmd_pll0_en_ext_cml_refclk_out=0x%x, pm_config2->pmd_pll0_en_ext_cmos_refclk_in=0x%x, pm_config2->pmd_pll1_en_ext_cml_refclk_in=0x%x, pm_config2->pmd_pll1_en_ext_cml_refclk_out=0x%x, pm_config2->pmd_pll1_en_ext_cmos_refclk_in=0x%x, pm_config2->pmd_pll0_refclk_div2=0x%x, pm_config2->pmd_pll0_refclk_div4=0x%x, pm_config2->pmd_pll1_refclk_div2=0x%x, pm_config2->pmd_pll1_refclk_div4=0x%x)\n", instance, pm_config2->pll0_refin_en, pm_config2->pll0_refout_en, pm_config2->pll1_refin_en, pm_config2->pll1_refout_en, pm_config2->pmd_pll0_en_ext_cml_refclk_in, pm_config2->pmd_pll0_en_ext_cml_refclk_out, pm_config2->pmd_pll0_en_ext_cmos_refclk_in, pm_config2->pmd_pll1_en_ext_cml_refclk_in, pm_config2->pmd_pll1_en_ext_cml_refclk_out, pm_config2->pmd_pll1_en_ext_cmos_refclk_in, pm_config2->pmd_pll0_refclk_div2, pm_config2->pmd_pll0_refclk_div4, pm_config2->pmd_pll1_refclk_div2, pm_config2->pmd_pll1_refclk_div4);

	return 0;
}

int pm_ag_drv_pma50_pm_regs_pm_config2_get(uint8_t instance, pma50_pm_regs_pm_config2 *pm_config2)
{
	uint32_t reg_pm_config2;

	RU_REG_READ_IN_PLACE(instance, PMA50_PM_REGS, PM_CONFIG2, reg_pm_config2);

	pm_config2->pll0_refin_en = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_CONFIG2, PLL0_REFIN_EN, reg_pm_config2);
	pm_config2->pll0_refout_en = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_CONFIG2, PLL0_REFOUT_EN, reg_pm_config2);
	pm_config2->pll1_refin_en = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_CONFIG2, PLL1_REFIN_EN, reg_pm_config2);
	pm_config2->pll1_refout_en = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_CONFIG2, PLL1_REFOUT_EN, reg_pm_config2);
	pm_config2->pmd_pll0_en_ext_cml_refclk_in = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_CONFIG2, PMD_PLL0_EN_EXT_CML_REFCLK_IN, reg_pm_config2);
	pm_config2->pmd_pll0_en_ext_cml_refclk_out = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_CONFIG2, PMD_PLL0_EN_EXT_CML_REFCLK_OUT, reg_pm_config2);
	pm_config2->pmd_pll0_en_ext_cmos_refclk_in = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_CONFIG2, PMD_PLL0_EN_EXT_CMOS_REFCLK_IN, reg_pm_config2);
	pm_config2->pmd_pll1_en_ext_cml_refclk_in = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_CONFIG2, PMD_PLL1_EN_EXT_CML_REFCLK_IN, reg_pm_config2);
	pm_config2->pmd_pll1_en_ext_cml_refclk_out = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_CONFIG2, PMD_PLL1_EN_EXT_CML_REFCLK_OUT, reg_pm_config2);
	pm_config2->pmd_pll1_en_ext_cmos_refclk_in = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_CONFIG2, PMD_PLL1_EN_EXT_CMOS_REFCLK_IN, reg_pm_config2);
	pm_config2->pmd_pll0_refclk_div2 = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_CONFIG2, PMD_PLL0_REFCLK_DIV2, reg_pm_config2);
	pm_config2->pmd_pll0_refclk_div4 = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_CONFIG2, PMD_PLL0_REFCLK_DIV4, reg_pm_config2);
	pm_config2->pmd_pll1_refclk_div2 = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_CONFIG2, PMD_PLL1_REFCLK_DIV2, reg_pm_config2);
	pm_config2->pmd_pll1_refclk_div4 = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_CONFIG2, PMD_PLL1_REFCLK_DIV4, reg_pm_config2);

	PM_DEBUG("pm_ag_drv_pma50_pm_regs_pm_config2_get(instance=%d, pm_config2->pll0_refin_en=0x%x, pm_config2->pll0_refout_en=0x%x, pm_config2->pll1_refin_en=0x%x, pm_config2->pll1_refout_en=0x%x, pm_config2->pmd_pll0_en_ext_cml_refclk_in=0x%x, pm_config2->pmd_pll0_en_ext_cml_refclk_out=0x%x, pm_config2->pmd_pll0_en_ext_cmos_refclk_in=0x%x, pm_config2->pmd_pll1_en_ext_cml_refclk_in=0x%x, pm_config2->pmd_pll1_en_ext_cml_refclk_out=0x%x, pm_config2->pmd_pll1_en_ext_cmos_refclk_in=0x%x, pm_config2->pmd_pll0_refclk_div2=0x%x, pm_config2->pmd_pll0_refclk_div4=0x%x, pm_config2->pmd_pll1_refclk_div2=0x%x, pm_config2->pmd_pll1_refclk_div4=0x%x)\n", instance, pm_config2->pll0_refin_en, pm_config2->pll0_refout_en, pm_config2->pll1_refin_en, pm_config2->pll1_refout_en, pm_config2->pmd_pll0_en_ext_cml_refclk_in, pm_config2->pmd_pll0_en_ext_cml_refclk_out, pm_config2->pmd_pll0_en_ext_cmos_refclk_in, pm_config2->pmd_pll1_en_ext_cml_refclk_in, pm_config2->pmd_pll1_en_ext_cml_refclk_out, pm_config2->pmd_pll1_en_ext_cmos_refclk_in, pm_config2->pmd_pll0_refclk_div2, pm_config2->pmd_pll0_refclk_div4, pm_config2->pmd_pll1_refclk_div2, pm_config2->pmd_pll1_refclk_div4);

	return 0;
}

int pm_ag_drv_pma50_pm_regs_pm_pm_synce_sel_set(uint8_t instance, uint8_t pm_synce_0_sel, uint8_t pm_synce_1_sel)
{
	uint32_t reg_pm_pm_synce_sel = 0;

	reg_pm_pm_synce_sel = RU_FIELD_SET(instance, PMA50_PM_REGS, PM_PM_SYNCE_SEL, PM_SYNCE_0_SEL, reg_pm_pm_synce_sel, pm_synce_0_sel);
	reg_pm_pm_synce_sel = RU_FIELD_SET(instance, PMA50_PM_REGS, PM_PM_SYNCE_SEL, PM_SYNCE_1_SEL, reg_pm_pm_synce_sel, pm_synce_1_sel);

	RU_REG_WRITE(instance, PMA50_PM_REGS, PM_PM_SYNCE_SEL, reg_pm_pm_synce_sel);

	PM_DEBUG("pm_ag_drv_pma50_pm_regs_pm_pm_synce_sel_set(instance=%d, pm_synce_0_sel=0x%x, pm_synce_1_sel=0x%x)\n", instance, pm_synce_0_sel, pm_synce_1_sel);

	return 0;
}

int pm_ag_drv_pma50_pm_regs_pm_pm_synce_sel_get(uint8_t instance, uint8_t *pm_synce_0_sel, uint8_t *pm_synce_1_sel)
{
	uint32_t reg_pm_pm_synce_sel;

	RU_REG_READ_IN_PLACE(instance, PMA50_PM_REGS, PM_PM_SYNCE_SEL, reg_pm_pm_synce_sel);

	*pm_synce_0_sel = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_PM_SYNCE_SEL, PM_SYNCE_0_SEL, reg_pm_pm_synce_sel);
	*pm_synce_1_sel = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_PM_SYNCE_SEL, PM_SYNCE_1_SEL, reg_pm_pm_synce_sel);

	PM_DEBUG("pm_ag_drv_pma50_pm_regs_pm_pm_synce_sel_get(instance=%d, pm_synce_0_sel=0x%x, pm_synce_1_sel=0x%x)\n", instance, *pm_synce_0_sel, *pm_synce_1_sel);

	return 0;
}

int pm_ag_drv_pma50_pm_regs_pm_status0_get(uint8_t instance, uint8_t *pm_lane_0_status, uint8_t *pm_lane_1_status, uint8_t *pm_lane_2_status, uint8_t *pm_lane_3_status)
{
	uint32_t reg_pm_status0;

	RU_REG_READ_IN_PLACE(instance, PMA50_PM_REGS, PM_STATUS0, reg_pm_status0);

	*pm_lane_0_status = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_STATUS0, PM_LANE_0_STATUS, reg_pm_status0);
	*pm_lane_1_status = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_STATUS0, PM_LANE_1_STATUS, reg_pm_status0);
	*pm_lane_2_status = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_STATUS0, PM_LANE_2_STATUS, reg_pm_status0);
	*pm_lane_3_status = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_STATUS0, PM_LANE_3_STATUS, reg_pm_status0);

	PM_DEBUG("pm_ag_drv_pma50_pm_regs_pm_status0_get(instance=%d, pm_lane_0_status=0x%x, pm_lane_1_status=0x%x, pm_lane_2_status=0x%x, pm_lane_3_status=0x%x)\n", instance, *pm_lane_0_status, *pm_lane_1_status, *pm_lane_2_status, *pm_lane_3_status);

	return 0;
}

int pm_ag_drv_pma50_pm_regs_pm_status1_get(uint8_t instance, uint8_t *pm_port_to_cmic_link_status, uint8_t *pm_port_to_ip_link_status, uint8_t *pm_port_en_ind)
{
	uint32_t reg_pm_status1;

	RU_REG_READ_IN_PLACE(instance, PMA50_PM_REGS, PM_STATUS1, reg_pm_status1);

	*pm_port_to_cmic_link_status = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_STATUS1, PM_PORT_TO_CMIC_LINK_STATUS, reg_pm_status1);
	*pm_port_to_ip_link_status = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_STATUS1, PM_PORT_TO_IP_LINK_STATUS, reg_pm_status1);
	*pm_port_en_ind = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_STATUS1, PM_PORT_EN_IND, reg_pm_status1);

	PM_DEBUG("pm_ag_drv_pma50_pm_regs_pm_status1_get(instance=%d, pm_port_to_cmic_link_status=0x%x, pm_port_to_ip_link_status=0x%x, pm_port_en_ind=0x%x)\n", instance, *pm_port_to_cmic_link_status, *pm_port_to_ip_link_status, *pm_port_en_ind);

	return 0;
}

int pm_ag_drv_pma50_pm_regs_pm_status2_get(uint8_t instance, uint8_t *pm_rx_link_interruption, uint8_t *pm_rx_local_fault, uint8_t *pm_rx_remote_fault)
{
	uint32_t reg_pm_status2;

	RU_REG_READ_IN_PLACE(instance, PMA50_PM_REGS, PM_STATUS2, reg_pm_status2);

	*pm_rx_link_interruption = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_STATUS2, PM_RX_LINK_INTERRUPTION, reg_pm_status2);
	*pm_rx_local_fault = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_STATUS2, PM_RX_LOCAL_FAULT, reg_pm_status2);
	*pm_rx_remote_fault = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_STATUS2, PM_RX_REMOTE_FAULT, reg_pm_status2);

	PM_DEBUG("pm_ag_drv_pma50_pm_regs_pm_status2_get(instance=%d, pm_rx_link_interruption=0x%x, pm_rx_local_fault=0x%x, pm_rx_remote_fault=0x%x)\n", instance, *pm_rx_link_interruption, *pm_rx_local_fault, *pm_rx_remote_fault);

	return 0;
}

int pm_ag_drv_pma50_pm_regs_pm_status3_get(uint8_t instance, uint8_t *rs0, uint8_t *rs1, uint8_t *rs2, uint8_t *rs3)
{
	uint32_t reg_pm_status3;

	RU_REG_READ_IN_PLACE(instance, PMA50_PM_REGS, PM_STATUS3, reg_pm_status3);

	*rs0 = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_STATUS3, RS0, reg_pm_status3);
	*rs1 = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_STATUS3, RS1, reg_pm_status3);
	*rs2 = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_STATUS3, RS2, reg_pm_status3);
	*rs3 = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_STATUS3, RS3, reg_pm_status3);

	PM_DEBUG("pm_ag_drv_pma50_pm_regs_pm_status3_get(instance=%d, rs0=0x%x, rs1=0x%x, rs2=0x%x, rs3=0x%x)\n", instance, *rs0, *rs1, *rs2, *rs3);

	return 0;
}

int pm_ag_drv_pma50_pm_regs_pm_reset_set(uint8_t instance, uint8_t pm_core_rst_n, uint8_t pma_sbus_rst_n)
{
	uint32_t reg_pm_reset = 0;

	reg_pm_reset = RU_FIELD_SET(instance, PMA50_PM_REGS, PM_RESET, PM_CORE_RST_N, reg_pm_reset, pm_core_rst_n);
	reg_pm_reset = RU_FIELD_SET(instance, PMA50_PM_REGS, PM_RESET, PMA_SBUS_RST_N, reg_pm_reset, pma_sbus_rst_n);

	RU_REG_WRITE(instance, PMA50_PM_REGS, PM_RESET, reg_pm_reset);

	PM_DEBUG("pm_ag_drv_pma50_pm_regs_pm_reset_set(instance=%d, pm_core_rst_n=0x%x, pma_sbus_rst_n=0x%x)\n", instance, pm_core_rst_n, pma_sbus_rst_n);

	return 0;
}

int pm_ag_drv_pma50_pm_regs_pm_reset_get(uint8_t instance, uint8_t *pm_core_rst_n, uint8_t *pma_sbus_rst_n)
{
	uint32_t reg_pm_reset;

	RU_REG_READ_IN_PLACE(instance, PMA50_PM_REGS, PM_RESET, reg_pm_reset);

	*pm_core_rst_n = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_RESET, PM_CORE_RST_N, reg_pm_reset);
	*pma_sbus_rst_n = RU_FIELD_GET(instance, PMA50_PM_REGS, PM_RESET, PMA_SBUS_RST_N, reg_pm_reset);

	PM_DEBUG("pm_ag_drv_pma50_pm_regs_pm_reset_get(instance=%d, pm_core_rst_n=0x%x, pma_sbus_rst_n=0x%x)\n", instance, *pm_core_rst_n, *pma_sbus_rst_n);

	return 0;
}

