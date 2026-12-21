/*
   Copyright (c) 2024 Broadcom Corporation
   All Rights Reserved

   <:label-BRCM:2024:DUAL/GPL:standard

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

/*
 *	Created on: Mar 2024
 *		Author: yuval.raviv@broadcom.com
 */

/*
 * Merlin8 Phy1 SerDes PHY driver
 */

#include "phy_drv.h"
#include "serdes_access.h"

#define srds_access_s phy_dev_s
#define prog_seq_tbl prog_entry_ext_t

#include "common/srds_api_err_code.h"
#include "merlin8_phy1_interface.h"
#include "public/merlin8_phy1_fields_public.h"
#include "merlin8_phy1/merlin8_phy1_ucode_image.h"
#include "merlin8_phy1/M1_merlin.h"
#include <linux/delay.h>
#if defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)
#include "BcmDiagSerdesEth.h"
extern srdsDiagApiDepFunctions serdesDiagMerlin8Phy1ApiFuncs;
#else
#define _merlin8_phy1_ucode_image(x)       merlin8_phy1_ucode_image
#define _MERLIN8_PHY1_UCODE_IMAGE_SIZE(x)  MERLIN8_PHY1_UCODE_IMAGE_SIZE
#define _MERLIN8_PHY1_UCODE_IMAGE_CRC(x)   MERLIN8_PHY1_UCODE_IMAGE_CRC
#endif

void merlin8_poncode(phy_dev_t *phy_dev);

typedef struct {
	prog_seq_tbl   *pInitVcoTable;
	prog_seq_tbl   *pSetupVcoTable;
	uint8_t        vco_rate;
} vcoInfo;

int vcoIdx[MERLIN8_PHY1_CORES] = { 0 };
static vcoInfo vco_info[] = {
	{NULL, PMD_setup_50_10p3125_VCO, (10.3125 * 4.0) - 22.0},
	{Initialize_12p5_VCO, PMD_setup_50_12p5_VCO,    (12.5 * 4) - 22}
};

static int core_enabled[MERLIN8_PHY1_CORES];
static serdes_mode_t lane_mode[MERLIN8_PHY1_CORES];
static u32 configured_caps[MERLIN8_PHY1_CORES];

static inline int is_inter_phy_type_supported(phy_dev_t *phy_dev, int inter_phy_type)
{
	return phy_dev->inter_phy_types & (1 << inter_phy_type) ? 1 : 0;
}

static int _serdes_core_init(phy_dev_t *phy_dev, int enable)
{
	int ret = 0;
	u8 core_id = phy_dev->core_index - MERLIN8_PHY1_BASE_CORE;
	struct merlin8_phy1_uc_core_config_st core_conf;
	ucode_info_t ucode_info = {};
	vcoInfo *pVcoInfo = &vco_info[vcoIdx[core_id]];

#if defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)
	BcmDiagWriteString(core_id, DIAG_SERDES_CLIENT,
		"_serdes_core_init_1: enable=%d core_enabled=%d, lane_mode=%d\n", enable, core_enabled[core_id], lane_mode[core_id]);
#endif

	if (core_enabled[core_id] == enable) {
#if defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)
		if (enable && (BcmDiagSerdesModeGet(phy_dev) != -1))
			goto ReInitUc;	// In test mode, allow uC re-init in case VCO is changed
#endif
		return 0;
	}

#if defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)
ReInitUc:
#endif

	ret |= serdes_access_config(phy_dev, enable);
	if (ret || !enable)
		goto Exit;

	ret |= wrc_merlin8_phy1_mdio_multi_prts_en(phy_dev, 1);
	ret |= wrc_merlin8_phy1_mdio_brcst_port_addr(phy_dev, phy_dev->addr);
	ret |= merlin8_phy1_uc_reset(phy_dev, 1, ucode_info);
	ret |= merlin8_phy1_ucode_load(phy_dev, _merlin8_phy1_ucode_image(core_id), _MERLIN8_PHY1_UCODE_IMAGE_SIZE(core_id));
	ret |= merlin8_phy1_ucode_load_verify(phy_dev, _merlin8_phy1_ucode_image(core_id), _MERLIN8_PHY1_UCODE_IMAGE_SIZE(core_id));
	ret |= merlin8_phy1_uc_reset(phy_dev, 0, ucode_info);
	ret |= merlin8_phy1_wait_uc_active(phy_dev);
	ret |= merlin8_phy1_ucode_crc_verify(phy_dev, _MERLIN8_PHY1_UCODE_IMAGE_SIZE(core_id), _MERLIN8_PHY1_UCODE_IMAGE_CRC(core_id));
	ret |= merlin8_phy1_init_merlin8_phy1_info(phy_dev);
//	ret |= phy_dev_prog_ext(phy_dev, PMD_setup_50_10p3125_VCO);
	if (pVcoInfo->pInitVcoTable)
		ret |= phy_dev_prog_ext(phy_dev, pVcoInfo->pInitVcoTable);
	ret |= phy_dev_prog_ext(phy_dev, pVcoInfo->pSetupVcoTable);
	ret |= merlin8_phy1_get_uc_core_config(phy_dev, &core_conf);
//	core_conf.field.vco_rate = (10.3125 * 4.0) - 22.0; //19.25
	core_conf.field.vco_rate = pVcoInfo->vco_rate;
	ret |= merlin8_phy1_INTERNAL_set_uc_core_config(phy_dev, core_conf);
	ret |= phy_dev_prog_ext(phy_dev, datapath_reset_core);
	ret |= serdes_access_wait_pll_lock(phy_dev);

Exit:
	if (!ret)
		core_enabled[core_id] = enable;
#if defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)
	BcmDiagWriteString(core_id, DIAG_SERDES_CLIENT,
		"_serdes_core_init_2: enable=%d core_enabled=%d, lane_mode=%d\n", enable, core_enabled[core_id], lane_mode[core_id]);
#endif

	merlin8_poncode(phy_dev);

	return ret;
}

/* Lane configuration (RAM Variables) */
static int _serdes_lane_uc_cfg(phy_dev_t *phy_dev, serdes_mode_t serdes_mode)
{
	struct merlin8_phy1_uc_lane_config_st lane_conf = {};

	if (phy_dev->cascade_next)
		lane_conf.field.media_type = MEDIA_TYPE_COPPER_CABLE;
	else
		lane_conf.field.media_type = MEDIA_TYPE_OPTICS;

	switch (serdes_mode) {
	case SERDES_MODE_AN_USXGMII_MASTER:
	case SERDES_MODE_AN_USXGMII_SLAVE:
#if defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)
	case SERDES_MODE_AN_10G_USXGMII_MASTER:
	case SERDES_MODE_AN_5G_USXGMII_MASTER:
	case SERDES_MODE_AN_2P5G_USXGMII_MASTER:
	case SERDES_MODE_AN_1G_USXGMII_MASTER:
	case SERDES_MODE_AN_100M_USXGMII_MASTER:
#endif
		lane_conf.field.dfe_on = 1;
		break;
	case SERDES_MODE_FORCE_10G_USXGMII:
	case SERDES_MODE_FORCE_5G_USXGMII:
	case SERDES_MODE_FORCE_2P5G_USXGMII:
	case SERDES_MODE_FORCE_1G_USXGMII:
	case SERDES_MODE_FORCE_100M_USXGMII:
	case SERDES_MODE_FORCE_10M_USXGMII:
	case SERDES_MODE_FORCE_10G_R:
	case SERDES_MODE_FORCE_5G_R:
	case SERDES_MODE_FORCE_2P5G_R:
	case SERDES_MODE_FORCE_5G:
	case SERDES_MODE_FORCE_2P5G:
	case SERDES_MODE_FORCE_1G_R:
	case SERDES_MODE_FORCE_1G:
	case SERDES_MODE_FORCE_100M:
	case SERDES_MODE_FORCE_10M:
		break;
#if defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)
	case SERDES_MODE_AN_SGMII_SLAVE:
	case SERDES_MODE_AN_1G_SGMII_MASTER:
	case SERDES_MODE_AN_100M_SGMII_MASTER:
	case SERDES_MODE_AN_10M_SGMII_MASTER:
	case SERDES_MODE_AN_USR_IEEE:
		lane_conf.field.lane_cfg_from_pcs = 1;
		lane_conf.field.an_enabled = 1;
		lane_conf.field.cl72_auto_polarity_en = 1;
		lane_conf.field.cl72_restart_timeout_en = 1;
		break;
#endif
	default:
		return -1;
	}

	merlin8_phy1_set_uc_lane_cfg(phy_dev, lane_conf);

	return 0;
}

/* Transmitter Configuration */
static int _serdes_lane_txfir_cfg(phy_dev_t *phy_dev, serdes_mode_t serdes_mode)
{
	int ret = 0;

	switch (serdes_mode) {
	case SERDES_MODE_AN_USXGMII_MASTER:
	case SERDES_MODE_AN_USXGMII_SLAVE:
#if defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)
	case SERDES_MODE_AN_10G_USXGMII_MASTER:
	case SERDES_MODE_AN_5G_USXGMII_MASTER:
	case SERDES_MODE_AN_2P5G_USXGMII_MASTER:
	case SERDES_MODE_AN_1G_USXGMII_MASTER:
	case SERDES_MODE_AN_100M_USXGMII_MASTER:
#endif
	case SERDES_MODE_FORCE_10G_USXGMII:
	case SERDES_MODE_FORCE_5G_USXGMII:
	case SERDES_MODE_FORCE_2P5G_USXGMII:
	case SERDES_MODE_FORCE_1G_USXGMII:
	case SERDES_MODE_FORCE_100M_USXGMII:
	case SERDES_MODE_FORCE_10M_USXGMII:
	case SERDES_MODE_FORCE_10G_R:
		ret |= merlin8_phy1_apply_txfir_cfg(phy_dev, 0, 36, 0, 0);
		ret |= merlin8_phy1_config_tx_hpf(phy_dev, 0);
		break;
	case SERDES_MODE_FORCE_5G_R:
	case SERDES_MODE_FORCE_2P5G_R:
	case SERDES_MODE_FORCE_1G_R:
	case SERDES_MODE_FORCE_5G:
	case SERDES_MODE_FORCE_2P5G:
		ret |= merlin8_phy1_apply_txfir_cfg(phy_dev, 0, 36, 0, 0);
		ret |= merlin8_phy1_config_tx_hpf(phy_dev, 0);
		break;
	case SERDES_MODE_FORCE_1G:
	case SERDES_MODE_FORCE_100M:
	case SERDES_MODE_FORCE_10M:
		ret |= merlin8_phy1_apply_txfir_cfg(phy_dev, 0, 36, 0, 0);
		ret |= merlin8_phy1_config_tx_hpf(phy_dev, 0);
		break;
#if defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)
	case SERDES_MODE_AN_1G_SGMII_MASTER:
	case SERDES_MODE_AN_100M_SGMII_MASTER:
	case SERDES_MODE_AN_10M_SGMII_MASTER:
	case SERDES_MODE_AN_SGMII_SLAVE:
	case SERDES_MODE_AN_USR_IEEE:
		ret |= merlin8_phy1_apply_txfir_cfg(phy_dev, 0, 36, 0, 0);
		ret |= merlin8_phy1_config_tx_hpf(phy_dev, 0);
		break;
#endif
	default:
		return -1;
	}

	return ret;
}

/* Change lane speed */
static int _serdes_lane_speed_cfg(phy_dev_t *phy_dev, serdes_mode_t serdes_mode)
{
#if defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)
	uint32_t p2;
#endif
	int ret = 0;

	switch (serdes_mode) {
	case SERDES_MODE_AN_USXGMII_MASTER:
#if defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)
	case SERDES_MODE_AN_10G_USXGMII_MASTER:
	case SERDES_MODE_AN_5G_USXGMII_MASTER:
	case SERDES_MODE_AN_2P5G_USXGMII_MASTER:
	case SERDES_MODE_AN_1G_USXGMII_MASTER:
	case SERDES_MODE_AN_100M_USXGMII_MASTER:
#endif
		ret |= phy_dev_prog_ext(phy_dev, usxgmii_an_master);
#if !defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)
		ret |= phy_dev_prog_ext(phy_dev, usxgmii_an_10g);
#else
		if ((serdes_mode == SERDES_MODE_AN_USXGMII_MASTER) ||
			(serdes_mode == SERDES_MODE_AN_10G_USXGMII_MASTER))
			ret |= phy_dev_prog_ext(phy_dev, usxgmii_an_10g);
		else if (serdes_mode == SERDES_MODE_AN_5G_USXGMII_MASTER)
			ret |= phy_dev_prog_ext(phy_dev, set_usxgmii_an_speed_5g);
		else if (serdes_mode == SERDES_MODE_AN_2P5G_USXGMII_MASTER)
			ret |= phy_dev_prog_ext(phy_dev, set_usxgmii_an_speed_2p5g);
		else if (serdes_mode == SERDES_MODE_AN_1G_USXGMII_MASTER)
			ret |= phy_dev_prog_ext(phy_dev, set_usxgmii_an_speed_1g);
		else
			ret |= phy_dev_prog_ext(phy_dev, set_usxgmii_an_speed_100m);
		p2 = BcmDiagSerdesBaudOrAnModesGet(phy_dev);
		if (p2 != 0) {
			if (p2 == 1)
				ret |= phy_dev_prog_ext(phy_dev, set_usxgmii_5g_baud);
			else
				ret |= phy_dev_prog_ext(phy_dev, set_usxgmii_2p5g_baud);
		}
#endif
		ret |= phy_dev_prog_ext(phy_dev, set_usxgmii_an_enable);
		break;
#if defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)
	case SERDES_MODE_AN_1G_SGMII_MASTER:
	case SERDES_MODE_AN_100M_SGMII_MASTER:
	case SERDES_MODE_AN_10M_SGMII_MASTER:
	case SERDES_MODE_AN_SGMII_SLAVE:
	case SERDES_MODE_AN_USR_IEEE:
		ret |= phy_dev_prog_ext(phy_dev, AN_timer_config);
		if (serdes_mode == SERDES_MODE_AN_1G_SGMII_MASTER)
			ret |= phy_dev_prog_ext(phy_dev, sgmii_an_speed_1g_master);
		else if (serdes_mode == SERDES_MODE_AN_100M_SGMII_MASTER)
			ret |= phy_dev_prog_ext(phy_dev, sgmii_an_speed_100m_master);
		else if (serdes_mode == SERDES_MODE_AN_10M_SGMII_MASTER)
			ret |= phy_dev_prog_ext(phy_dev, sgmii_an_speed_10m_master);
		else if (serdes_mode == SERDES_MODE_AN_SGMII_SLAVE)
			ret |= phy_dev_prog_ext(phy_dev, sgmii_an_slave);
		else {
			// SERDES_MODE_AN_USR_IEEE
			p2 = BcmDiagSerdesBaudOrAnModesGet(phy_dev);
			if (p2 & MA_USER_MASK) {
				if (p2 & MODE_MA_1G_USER_CL73)
					ret |= phy_dev_prog_ext(phy_dev, auto_neg_1g_user_cl73);
				if (p2 & MODE_MA_10G_KR_USER_CL73)
					ret |= phy_dev_prog_ext(phy_dev, auto_neg_10g_user_cl73);
				if (p2 & MODE_MA_10G_KR_USER_CL73_CL74)
					ret |= phy_dev_prog_ext(phy_dev, auto_neg_10g_user_cl73_cl74_fec);
			}
			else {
				if (p2 & MODE_MA_1G_KX_IEEE_CL73)
					ret |= phy_dev_prog_ext(phy_dev, auto_neg_1g_kx_ieee_cl73);
				if (p2 & MODE_MA_10G_KR_IEEE_CL73)
					ret |= phy_dev_prog_ext(phy_dev, auto_neg_10g_kr_cl73);
				if (p2 & MODE_MA_10G_KR_IEEE_CL73_CL74)
					ret |= phy_dev_prog_ext(phy_dev, auto_neg_10g_kr_cl73_cl74_fec);
				if (p2 & MODE_MA_5G_KR_IEEE_CL73)
					ret |= phy_dev_prog_ext(phy_dev, auto_neg_5g_kr_cl73);
			}
		}
		break;
#endif
	case SERDES_MODE_AN_USXGMII_SLAVE:
		ret |= phy_dev_prog_ext(phy_dev, usxgmii_an_slave);
#if defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)
		p2 = BcmDiagSerdesBaudOrAnModesGet(phy_dev);
		if (p2 != 0) {
			if (p2 == 1)
				ret |= phy_dev_prog_ext(phy_dev, set_usxgmii_5g_baud);
			else
				ret |= phy_dev_prog_ext(phy_dev, set_usxgmii_2p5g_baud);
		}
#endif
		ret |= phy_dev_prog_ext(phy_dev, set_usxgmii_an_enable);
		break;
	case SERDES_MODE_FORCE_10G_USXGMII:
		ret |= phy_dev_prog_ext(phy_dev, force_speed_10g_usxgmii);
		break;
	case SERDES_MODE_FORCE_5G_USXGMII:
		ret |= phy_dev_prog_ext(phy_dev, force_speed_5g_usxgmii);
#if defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)
		p2 = BcmDiagSerdesBaudOrAnModesGet(phy_dev);
		if (p2 == 1)
			ret |= phy_dev_prog_ext(phy_dev, set_usxgmii_5g_baud);
#endif
		break;
	case SERDES_MODE_FORCE_2P5G_USXGMII:
	case SERDES_MODE_FORCE_1G_USXGMII:
	case SERDES_MODE_FORCE_100M_USXGMII:
	case SERDES_MODE_FORCE_10M_USXGMII:
		if (serdes_mode == SERDES_MODE_FORCE_2P5G_USXGMII)
			ret |= phy_dev_prog_ext(phy_dev, force_speed_2p5g_usxgmii);
		else if (serdes_mode == SERDES_MODE_FORCE_1G_USXGMII)
			ret |= phy_dev_prog_ext(phy_dev, force_speed_1g_usxgmii);
		else if (serdes_mode == SERDES_MODE_FORCE_100M_USXGMII)
			ret |= phy_dev_prog_ext(phy_dev, force_speed_100m_usxgmii);
		else
			ret |= phy_dev_prog_ext(phy_dev, force_speed_10m_usxgmii);
#if defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)
		p2 = BcmDiagSerdesBaudOrAnModesGet(phy_dev);
		if (p2 != 0) {
			if (p2 == 1)
				ret |= phy_dev_prog_ext(phy_dev, set_usxgmii_5g_baud);
			else
				ret |= phy_dev_prog_ext(phy_dev, set_usxgmii_2p5g_baud);
		}
#endif
		break;
	case SERDES_MODE_FORCE_10G_R:
		ret |= phy_dev_prog_ext(phy_dev, force_speed_10g_R);
		break;
	case SERDES_MODE_FORCE_5G_R:
		ret |= phy_dev_prog_ext(phy_dev, force_speed_5g_R);
		break;
	case SERDES_MODE_FORCE_2P5G_R:
		ret |= phy_dev_prog_ext(phy_dev, force_speed_2p5g_R);
		break;
	case SERDES_MODE_FORCE_1G_R:
		ret |= phy_dev_prog_ext(phy_dev, force_speed_1g_R);
		break;
	case SERDES_MODE_FORCE_5G:
		ret |= phy_dev_prog_ext(phy_dev, force_speed_5g);
		break;
	case SERDES_MODE_FORCE_2P5G:
		ret |= phy_dev_prog_ext(phy_dev, cl127_2p5g_credit_10p3125_VCO);
		ret |= phy_dev_prog_ext(phy_dev, force_speed_2p5g_x);
		break;
	case SERDES_MODE_FORCE_1G:
		ret |= phy_dev_prog_ext(phy_dev, force_speed_1g);
		break;
	case SERDES_MODE_FORCE_100M:
		ret |= phy_dev_prog_ext(phy_dev, force_speed_100m);
		break;
	case SERDES_MODE_FORCE_10M:
		ret |= phy_dev_prog_ext(phy_dev, force_speed_10m);
		break;
	default:
		return -1;
	}

	return ret;
}

static int _serdes_lane_init(phy_dev_t *phy_dev, int core_enabled, serdes_mode_t serdes_mode)
{
	int ret = 0;
	u8 core_id = phy_dev->core_index - MERLIN8_PHY1_BASE_CORE;

#if defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)
	BcmDiagWriteString(core_id, DIAG_SERDES_CLIENT,
		"_serdes_lane_init_1: serdes_mode=%d, core_enabled=%d, lane_mode=%d\n", serdes_mode, core_enabled, lane_mode[core_id]);
#endif

	if (lane_mode[core_id] == serdes_mode) {
#if defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)
		serdes_mode_t srds_test_mode = BcmDiagSerdesModeGet(phy_dev);
		if ((srds_test_mode != -1) && (srds_test_mode == serdes_mode))
			goto ReInitLane;	// In test mode, allow lane re-init.
#endif
		return 0;
	}

#if defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)
ReInitLane:
#endif

	ret |= serdes_access_lane_enable(phy_dev, serdes_mode != SERDES_MODE_UNKNOWN);

	if (!core_enabled)
		goto Exit;

	ret |= phy_dev_prog_ext(phy_dev, change_speed);
	ret |= phy_dev_prog_ext(phy_dev, powerdn_lane);

	if (serdes_mode == SERDES_MODE_UNKNOWN)
		goto Exit;

	ret |= phy_dev_prog_ext(phy_dev, powerup_lane);
	ret |= phy_dev_prog_ext(phy_dev, en_datapath_reset_lane);
	ret |= _serdes_lane_uc_cfg(phy_dev, serdes_mode);
	ret |= _serdes_lane_txfir_cfg(phy_dev, serdes_mode);
	ret |= _serdes_lane_speed_cfg(phy_dev, serdes_mode);
	ret |= phy_dev_prog_ext(phy_dev, lpi_enable);
	ret |= wr_merlin8_phy1_ams_tx_dcc_en(phy_dev, 0);
	ret |= phy_dev_prog_ext(phy_dev, datapath_reset_lane);
	ret |= phy_dev_xfi_tx_polarity_set(phy_dev, phy_dev->xfi_tx_polarity_inverse);
	ret |= phy_dev_xfi_rx_polarity_set(phy_dev, phy_dev->xfi_rx_polarity_inverse);

Exit:
	lane_mode[core_id] = serdes_mode;
#if defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)
	BcmDiagWriteString(core_id, DIAG_SERDES_CLIENT,
		"_serdes_lane_init_2: serdes_mode=%d, core_enabled=%d, lane_mode=%d\n", serdes_mode, core_enabled, lane_mode[core_id]);
#endif

	return ret;
}

static int _phy_init_mode(phy_dev_t *phy_dev, serdes_mode_t serdes_mode)
{
	int ret;
	int enable_core = 1;
	phy_dev_t base_phy = *phy_dev;
#if defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)
	u8 core_id = phy_dev->core_index - MERLIN8_PHY1_BASE_CORE;
#endif
	base_phy.lane_index = 0;
	base_phy.addr = phy_dev->addr - phy_dev->lane_index;

#if defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)
	BcmDiagSerdesEthRegister(phy_dev, phy_dev->core_index - MERLIN8_PHY1_BASE_CORE, &serdesDiagMerlin8Phy1ApiFuncs);
	BcmDiagWriteString(core_id, DIAG_SERDES_CLIENT,
		"_phy_init_mode_1: serdes_mode=%d, core_enabled=%d, lane_mode=%d", serdes_mode, core_enabled[core_id], lane_mode[core_id]);
#endif
#if defined(SERDES_LINK_POWER_DOWN)
	enable_core = serdes_mode != SERDES_MODE_UNKNOWN;
#endif

	ret = _serdes_core_init(&base_phy, enable_core);
	if (ret)
		goto Exit;

	ret = _serdes_lane_init(phy_dev, enable_core, serdes_mode);
	if (ret)
		goto Exit;

Exit:
#if defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)
	BcmDiagWriteString(core_id, DIAG_SERDES_CLIENT,
		"_phy_init_mode_2: serdes_mode=%d, core_enabled=%d, lane_mode=%d", serdes_mode, core_enabled[core_id], lane_mode[core_id]);
#endif
	return ret;
}

static int _phy_init(phy_dev_t *phy_dev)
{
	return _phy_init_mode(phy_dev, SERDES_MODE_UNKNOWN);
}

static int _phy_speed_set(phy_dev_t *phy_dev, phy_speed_t speed, phy_duplex_t duplex)
{
	return phy_dev_caps_set(phy_dev, phy_speed_to_cap(speed, duplex) | PHY_CAP_AUTONEG);
}

static int _phy_caps_get(phy_dev_t *phy_dev, int caps_type,  u32 *pcaps)
{
	u8 core_id = phy_dev->core_index - MERLIN8_PHY1_BASE_CORE;
	*pcaps = 0;

	if (caps_type == CAPS_TYPE_SUPPORTED) {
		*pcaps |= PHY_CAP_AUTONEG;
		*pcaps |= PHY_CAP_10_FULL | PHY_CAP_100_FULL | PHY_CAP_1000_FULL;
		*pcaps |= PHY_CAP_2500 | PHY_CAP_5000 | PHY_CAP_10000;
	}

	if (caps_type == CAPS_TYPE_ADVERTISE)
		*pcaps = configured_caps[core_id];

	if (phy_dev->pause_rx && phy_dev->pause_tx)
		*pcaps |= PHY_CAP_PAUSE;
	else if (phy_dev->pause_rx)
		*pcaps |= PHY_CAP_PAUSE | PHY_CAP_PAUSE_ASYM;
	else if (phy_dev->pause_tx)
		*pcaps |= PHY_CAP_PAUSE_ASYM;

	return 0;
}

static int _phy_caps_set(phy_dev_t *phy_dev, uint32_t caps)
{
	int ret;
	u8 core_id = phy_dev->core_index - MERLIN8_PHY1_BASE_CORE;
	phy_speed_t speed = PHY_SPEED_UNKNOWN;
	serdes_mode_t serdes_mode = SERDES_MODE_UNKNOWN;
	phy_dev->link = 0;
	phy_dev->speed = PHY_SPEED_UNKNOWN;
	phy_dev->duplex = PHY_DUPLEX_UNKNOWN;
	phy_dev->pause_rx = 0;
	phy_dev->pause_tx = 0;

	configured_caps[core_id] = caps;

	if (caps & PHY_CAP_PAUSE) {
		phy_dev->pause_rx = 1;
		phy_dev->pause_tx = (caps & PHY_CAP_PAUSE_ASYM) ? 0 : 1;
	} else if (caps & PHY_CAP_PAUSE_ASYM) {
		phy_dev->pause_tx = 1;
	}

	if (caps & PHY_CAP_10000)
		speed = PHY_SPEED_10000;
	else if (caps & PHY_CAP_5000)
		speed = PHY_SPEED_5000;
	else if (caps & PHY_CAP_2500)
		speed = PHY_SPEED_2500;
	else if (caps & PHY_CAP_1000_FULL)
		speed = PHY_SPEED_1000;
	else if (caps & PHY_CAP_100_FULL)
		speed = PHY_SPEED_100;
	else if (caps & PHY_CAP_10_FULL)
		speed = PHY_SPEED_10;

#if defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)
	if((serdes_mode_t)speed == BcmDiagSerdesModeGet(phy_dev)) {
		serdes_mode = (serdes_mode_t)speed;
		BcmDiagWriteString(core_id, DIAG_SERDES_CLIENT, "srdsModeSet=%d\n", (int)serdes_mode);
	}
	else
#endif
	if (speed == PHY_SPEED_UNKNOWN) {
		serdes_mode = SERDES_MODE_UNKNOWN;
	} else if (is_inter_phy_type_supported(phy_dev, INTER_PHY_TYPE_USXGMII)) {
		if (speed == PHY_SPEED_10000)
			serdes_mode = SERDES_MODE_FORCE_10G_USXGMII;
		else if (speed == PHY_SPEED_5000)
			serdes_mode = SERDES_MODE_FORCE_5G_USXGMII;
		else if (speed == PHY_SPEED_2500)
			serdes_mode = SERDES_MODE_FORCE_2P5G_USXGMII;
		else if (speed == PHY_SPEED_1000)
			serdes_mode = SERDES_MODE_FORCE_1G_USXGMII;
		else if (speed == PHY_SPEED_100)
			serdes_mode = SERDES_MODE_FORCE_100M_USXGMII;
		else if (speed == PHY_SPEED_10)
			serdes_mode = SERDES_MODE_FORCE_10M_USXGMII;
	} else {
		if (speed == PHY_SPEED_10000) {
			if (is_inter_phy_type_supported(phy_dev, INTER_PHY_TYPE_10GBASE_R))
				serdes_mode = SERDES_MODE_FORCE_10G_R;
		} else if (speed == PHY_SPEED_5000) {
			if (is_inter_phy_type_supported(phy_dev, INTER_PHY_TYPE_5GBASE_R))
				serdes_mode = SERDES_MODE_FORCE_5G_R;
			else if (is_inter_phy_type_supported(phy_dev, INTER_PHY_TYPE_5GBASE_X))
				serdes_mode = SERDES_MODE_FORCE_5G;
		} else if (speed == PHY_SPEED_2500) {
			if (is_inter_phy_type_supported(phy_dev, INTER_PHY_TYPE_2P5GBASE_R))
				serdes_mode = SERDES_MODE_FORCE_2P5G_R;
			else if (is_inter_phy_type_supported(phy_dev, INTER_PHY_TYPE_2P5GBASE_X))
				serdes_mode = SERDES_MODE_FORCE_2P5G;
		} else if (speed == PHY_SPEED_1000) {
			if (is_inter_phy_type_supported(phy_dev, INTER_PHY_TYPE_1GBASE_R))
				serdes_mode = SERDES_MODE_FORCE_1G_R;
			else if (is_inter_phy_type_supported(phy_dev, INTER_PHY_TYPE_1GBASE_X))
				serdes_mode = SERDES_MODE_FORCE_1G;
		} else if (speed == PHY_SPEED_100) {
			serdes_mode = SERDES_MODE_FORCE_100M;
		} else if (speed == PHY_SPEED_10) {
			serdes_mode = SERDES_MODE_FORCE_10M;
		}
	}

	ret = _phy_init_mode(phy_dev, serdes_mode);
	if (ret)
		return ret;

	return 0;
}

static int _phy_read_status(phy_dev_t *phy_dev)
{
	int ret = 0;
	u8 link_status, module_detect;
	phy_speed_t speed = PHY_SPEED_UNKNOWN;

	ret = serdes_access_get_status(phy_dev, &link_status, &module_detect);
	if (ret)
		goto Exit_Dn;

	if (link_status) {
		ret = serdes_access_get_speed(phy_dev, &speed);
		if (ret)
			goto Exit_Dn;

		if (speed != PHY_SPEED_UNKNOWN) {
			phy_dev->link = 1;
			phy_dev->speed = speed;
			phy_dev->duplex = PHY_DUPLEX_FULL;
			return 0;
		}
	}

Exit_Dn:
	phy_dev->link = 0;
	phy_dev->speed = PHY_SPEED_UNKNOWN;
	phy_dev->duplex = PHY_DUPLEX_UNKNOWN;
	return ret;
}

int ephy_leds_init(void * _leds_info);
static int _phy_leds_init(phy_dev_t *phy_dev, void *leds_info)
{
	return ephy_leds_init(leds_info);
}

static int _phy_diag(phy_dev_t *phy_dev, int level)
{
	int ret;

	phy_dev_enable_read_status(phy_dev, 0);
	ret = merlin8_phy1_display_diag_data(phy_dev, level);
	phy_dev_enable_read_status(phy_dev, 1);

	return ret;
}

static int _phy_prbs(phy_dev_t *phy_dev, int param)
{
	phy_speed_t speed = phy_dev->speed;
	int ret = 0, prbs_mode = -1;
	u16 val = 0;
	u8 lock, lock_lost;
	u32 errors;

	if (param < 0)
		goto Exit;

	if (param == 0) {
		printk("PRBS disable\n");
		ret |= merlin8_phy1_rx_prbs_en(phy_dev, 0);
		ret |= merlin8_phy1_tx_prbs_en(phy_dev, 0);
		return ret;
	}

	if (param == 7)
		prbs_mode = PRBS_7;
	else if (param == 9)
		prbs_mode = PRBS_9;
	else if (param == 11)
		prbs_mode = PRBS_11;
	else if (param == 15)
		prbs_mode = PRBS_15;
	else if (param == 23)
		prbs_mode = PRBS_23;
	else if (param == 31)
		prbs_mode = PRBS_31;
	else if (param == 58)
		prbs_mode = PRBS_58;

	if (prbs_mode < 0) {
		printk("PRBS does not support mode %d\n", prbs_mode);
		return -1;
	}

	if (speed == PHY_SPEED_1000)
		val = 9;
	else if (speed == PHY_SPEED_2500)
		val = 4;
	else if (speed == PHY_SPEED_5000)
		val = 1;
	else if (speed == PHY_SPEED_10000)
		val = 0;

	wr_merlin8_phy1_osr_mode_frc(phy_dev, 1);
	wr_merlin8_phy1_osr_mode_frc_val(phy_dev, val);

	printk("PRBS mode %d enable, speed %d\n", param, speed);
	ret |= merlin8_phy1_config_tx_prbs(phy_dev, prbs_mode, 0);
	ret |= merlin8_phy1_config_rx_prbs(phy_dev, prbs_mode, PRBS_SELF_SYNC_HYSTERESIS, 0);

	ret |= merlin8_phy1_tx_prbs_en(phy_dev, 1);
	ret |= merlin8_phy1_rx_prbs_en(phy_dev, 1);
	msleep(10);

Exit:
	ret |= merlin8_phy1_prbs_chk_lock_state(phy_dev, &lock);
	ret |= merlin8_phy1_prbs_err_count_state(phy_dev, &errors, &lock_lost);
	printk("PRBS %s locked\n", lock ? "" : "not");

	msleep(10);
	ret |= merlin8_phy1_prbs_err_count_state(phy_dev, &errors, &lock_lost);
	printk("PRBS errors: %d, lock_lost: %d\n", errors, lock_lost);

	msleep(10);
	ret |= merlin8_phy1_prbs_err_count_state(phy_dev, &errors, &lock_lost);
	printk("PRBS errors: %d, lock_lost: %d\n", errors, lock_lost);

	msleep(10);
	ret |= merlin8_phy1_prbs_err_count_state(phy_dev, &errors, &lock_lost);
	printk("PRBS errors: %d, lock_lost: %d\n", errors, lock_lost);

	return ret;
}

static int _phy_txfir_cfg_get(phy_dev_t *phy_dev, s8 *pre, s8 *main, s8 *post1, s8 *post2, s8 *hpf)
{
	return merlin8_phy1_read_tx_afe(phy_dev, MERLIN8_PHY1_TX_AFE_PRE, pre) ||
		merlin8_phy1_read_tx_afe(phy_dev, MERLIN8_PHY1_TX_AFE_MAIN, main) ||
		merlin8_phy1_read_tx_afe(phy_dev, MERLIN8_PHY1_TX_AFE_POST1, post1) ||
		merlin8_phy1_read_tx_afe(phy_dev, MERLIN8_PHY1_TX_AFE_POST2, post2) ||
		merlin8_phy1_rd_tx_hpf_config(phy_dev, (uint8_t *)hpf);
}

static int _phy_txfir_cfg_set(phy_dev_t *phy_dev, s8 pre, s8 main, s8 post1, s8 post2, s8 hpf)
{
	return merlin8_phy1_apply_txfir_cfg(phy_dev, pre, main, post1, post2) ||
		merlin8_phy1_config_tx_hpf(phy_dev, hpf);
}

static int _phy_xfi_tx_polarity_set(phy_dev_t *phy_dev, int inverse)
{
	return wr_merlin8_phy1_tx_pmd_dp_invert(phy_dev, inverse);
}

static int _phy_xfi_rx_polarity_set(phy_dev_t *phy_dev, int inverse)
{
	return wr_merlin8_phy1_rx_pmd_dp_invert(phy_dev, inverse);
}

phy_drv_t phy_drv_merlin8_phy1 = {

	.phy_type = PHY_TYPE_MERLIN8_PHY1,
	.read_status = _phy_read_status,
	.speed_set = _phy_speed_set,
	.caps_get = _phy_caps_get,
	.caps_set = _phy_caps_set,
	.leds_init = _phy_leds_init,
	.diag = _phy_diag,
	.prbs = _phy_prbs,
	.txfir_cfg_get = _phy_txfir_cfg_get,
	.txfir_cfg_set = _phy_txfir_cfg_set,
	.xfi_tx_polarity_inverse_set = _phy_xfi_tx_polarity_set,
	.xfi_rx_polarity_inverse_set = _phy_xfi_rx_polarity_set,
	.init = _phy_init,
	.name = "MERLIN",
};
