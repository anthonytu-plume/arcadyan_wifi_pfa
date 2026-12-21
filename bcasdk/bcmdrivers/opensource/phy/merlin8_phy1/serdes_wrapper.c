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

#include <linux/delay.h>
#include "serdes_wrapper.h"
#include "phy_drv.h"

#define srds_access_s phy_dev_s
#define PMD_DEV 1

#include "common/srds_api_err_code.h"
#include "merlin8_phy1_interface.h"
#if defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)
#include "BcmDiagSerdesEth.h"
#include "merlin8_phy1_ucode_image.h"
#endif

#define BASE_MDIO 0x10

err_code_t merlin8_phy1_delay_ms(srds_access_t *sa__, uint32_t delay_ms)
{
    mdelay(delay_ms);

    return ERR_CODE_NONE;
}

err_code_t merlin8_phy1_delay_us(srds_access_t *sa__, uint32_t delay_us)
{
    if (delay_us >= 3000)
    {
        uint32_t tmp_delay_us = delay_us;
        if (delay_us < (0xFFFFFFFF - 1000))
            tmp_delay_us = delay_us + 999;
        msleep(tmp_delay_us/1000);
    }
    else
    {
        udelay(delay_us);
    }

    return ERR_CODE_NONE;
}

err_code_t merlin8_phy1_delay_ns(srds_access_t *sa__, uint16_t delay_ns)
{
    ndelay(delay_ns);

    return ERR_CODE_NONE;
}

uint8_t merlin8_phy1_get_core(srds_access_t *sa__)
{
    return sa__->core_index;
}

uint8_t merlin8_phy1_get_lane(srds_access_t *sa__)
{
    return sa__->lane_index;
}

err_code_t merlin8_phy1_set_lane(srds_access_t *sa__, uint8_t lane_index)
{
    return ERR_CODE_NONE;
}

#define WRITE_32(a, r)  (*(volatile uint32_t*)(a) = *(uint32_t*)&(r))
#define READ_32(a, r)   (*(volatile uint32_t*)&(r) = *(volatile uint32_t*)(a))

int pon_core = -1;

err_code_t merlin8_phy1_pmd_rdt_reg(srds_access_t *sa__, uint16_t address, uint16_t *val)
{
	return phy_dev_c45_read(sa__, PMD_DEV, address, val);
}

err_code_t merlin8_phy1_pmd_wr_reg(srds_access_t *sa__, uint16_t address, uint16_t val)
{
	return phy_dev_c45_write(sa__, PMD_DEV, address, val);
}

err_code_t merlin8_phy1_pmd_mwr_reg(srds_access_t *sa__, uint16_t address, uint16_t mask, uint8_t lsb, uint16_t val)
{
	return phy_dev_c45_write_mask(sa__, PMD_DEV, address, mask, lsb, val);
}

err_code_t merlin8_phy1_pmd_wr_pram(srds_access_t *sa__, int wrCmd, uint32_t val)
{
    return 0;
}

uint8_t merlin8_phy1_get_pll_idx(srds_access_t *sa__)
{
    return 0;
}

err_code_t merlin8_phy1_set_pll_idx(srds_access_t *sa__, uint8_t pll_index)
{
    return ERR_CODE_NONE;
}

void merlin8_phy1_report_raw_eye_scan_stripe(srds_access_t *sa__, uint32_t *buffer, uint16_t size)
{
#if defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)
    uint8_t core_id = sa__->core_index - MERLIN_PHY_BASE_CORE;
    BcmDiagWriteData(
        ((DIAG_SERDES_CLIENT << DIAG_DRV_TYPE_SHIFT) | (core_id << DIAG_DRV_LINE_SHIFT) | LOG_CMD_SERDES_EYEDATA),
        (char *)buffer, sizeof(uint32_t) * size, NULL, 0);
#endif
}

#if defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)

#define SERDES_CORES	2
#define SERDES_BASE	serdesBase

static void *serdesBase = NULL;
uint16 macRegAddrCoreOffset[SERDES_CORES] = {0x000, 0x100};
void BcmDiagSerdesSetBaseAddr(void *serdes_base);

void BcmDiagSerdesSetBaseAddr(void *serdes_base)
{
	serdesBase = serdes_base;
	printk("BcmDiagSerdesSetBaseAddr: serdesBase=0x%lx\n",(uintptr_t)serdesBase);
}

uint8 *merlin_get_ucode_image (unsigned char diagCoreIdx)
{
	uint8 *pImage;

	if(BcmSerdesDiagIsDnloadImageAvailable(diagCoreIdx))
		pImage = BcmSerdesDiagGetDnloadImage(diagCoreIdx);
	else
		pImage = merlin8_phy1_ucode_image;

	return pImage;
}

uint16 merlin_get_ucode_image_size (unsigned char diagCoreIdx)
{
	uint16 size;

	if(BcmSerdesDiagIsDnloadImageAvailable(diagCoreIdx))
		size = BcmSerdesDiagGetDnloadImageSize(diagCoreIdx);
	else
		size = MERLIN8_PHY1_UCODE_IMAGE_SIZE;

	return size;
}

uint16 merlin_get_ucode_image_crc (unsigned char diagCoreIdx)
{
	uint16 crc;

	if(BcmSerdesDiagIsDnloadImageAvailable(diagCoreIdx))
		crc = BcmSerdesDiagGetDnloadImageCrc(diagCoreIdx);
	else
		crc = MERLIN8_PHY1_UCODE_IMAGE_CRC;

	return crc;
}

static int merlin8_phy1_serdes_core_reset(phy_dev_t *phy_dev)
{
	int ret = 0;
	srds_info_t *info_ptr = merlin8_phy1_INTERNAL_get_merlin8_phy1_info_ptr(phy_dev);

	info_ptr->signature = 0;
	ret |= phy_dev_power_set(phy_dev, 0);
	ret |= phy_dev_power_set(phy_dev, 1);

	return ret;
}

static int merlin8_phy1_serdes_post_core_reset(phy_dev_t *phy_dev)
{
	return 1; //  Indicate to Diag that serdes core is not actually power on and run yet
}

static err_code_t BcmDiagSerdesRegRead(srds_access_t *sa__, void *pBuf, uint addr, int nBytes)
{
	int        i, res;
	uint16_t    *pData = pBuf;
	uint8_t     laneAddr;
	uint16_t   devId = (addr & CMDADDR_DEVID_MASK) >> CMDADDR_DEVID_LSB;

	laneAddr = (uint8_t)((addr >> 16) & 0xF);
	merlin8_phy1_set_lane(sa__, laneAddr);
	if(devId == 0)
		devId = PMD_DEV;
#if 0
	BcmDiagWriteString(sa__->core_index - MERLIN_PHY_BASE_CORE, DIAG_SERDES_CLIENT,
		"BcmDiagSerdesRegRead: devId=%d addr=0x%04x, nBytes=%d, core_index=%d pon_core=%d",
		devId, (uint16_t)addr, nBytes, sa__->core_index, pon_core);
#endif
	for (i = 0; i < (nBytes >> 1); i++) {
		if(0 != (res = phy_dev_c45_read(sa__, devId, (uint16_t)addr+i, pData+i)))
			return (err_code_t)res;
	}
#if 0
	BcmDiagWriteString(sa__->core_index - MERLIN_PHY_BASE_CORE, DIAG_SERDES_CLIENT,
		"BcmDiagSerdesRegRead: data=0x%04x", *pData);
#endif
	return ERR_CODE_NONE;
}

#define _READ_32(a, r)   (*(volatile uint32_t*)(r) = *(volatile uint32_t*)(a))

static err_code_t BcmDiagSerdesMacRegRead(srds_access_t *sa__, void *pBuf, uint addr, int nBytes)
{
	int i;
	uint32_t macRegAddrOffset = (addr & 0xff);
	uint32_t *pData = pBuf;
	u8 coreId = sa__->core_index - MERLIN_PHY_BASE_CORE;
#if 0
	BcmDiagWriteString(sa__->core_index - MERLIN_PHY_BASE_CORE, DIAG_SERDES_CLIENT,
		"BcmDiagSerdesMacRegRead: addr=0x%08x, nBytes=%d, core_index=%d pon_core=%d",
		addr, nBytes, coreId, pon_core);
#endif
	for (i = 0; i < (nBytes >> 2); i++)
		_READ_32(SERDES_BASE + macRegAddrCoreOffset[coreId] + macRegAddrOffset + i*4, pData+i);

	return ERR_CODE_NONE;
	
}

static err_code_t BcmDiagSerdesLpMacRegRead(srds_access_t *sa__, void *pBuf, uint addr, int nBytes)
{
	BcmDiagWriteString(sa__->core_index - MERLIN_PHY_BASE_CORE, DIAG_SERDES_CLIENT,
		"BcmDiagSerdesLpMacRegRead: Not implemented!");
	return ERR_CODE_NONE;
}

static err_code_t BcmDiagSerdesMemRead(srds_access_t *sa__, void *pBuf, uint addr, int nBytes)
{
	err_code_t  res;
	merlin8_phy1_INTERNAL_rdblk_callback_arg_t   arg;

	arg.mem_ptr = pBuf;
	res = merlin8_phy1_INTERNAL_rdblk_uc_generic_ram(sa__,
		addr, nBytes, 0, nBytes, &arg, merlin8_phy1_INTERNAL_rdblk_callback);

	return res;
}

static int BcmDiagSerdesRdEventLog(srds_access_t *sa__,
	uint8_t micro_num, uint8_t bypass_micro, char *pBuf)
{
	merlin8_phy1_INTERNAL_rdblk_callback_arg_t   arg;
	err_code_t  res;
	int nRead = 0;

	arg.mem_ptr = pBuf;
	res = merlin8_phy1_INTERNAL_read_event_log_with_callback(sa__,
		micro_num, bypass_micro, &arg, merlin8_phy1_INTERNAL_rdblk_callback);
	if (ERR_CODE_NONE == res)
	nRead = (char *)arg.mem_ptr - pBuf;

	return nRead;
}

static err_code_t BcmDiagSerdesMacWrReg(srds_access_t *sa__, uint32_t addr, uint32_t value)
{
	uint16_t   devId = (addr & CMDADDR_DEVID_MASK) >> CMDADDR_DEVID_LSB;
	return (err_code_t)phy_dev_c45_write(sa__, devId, (uint16_t)addr, (uint16_t)value);
}
static err_code_t BcmDiagSerdesLpMacWrReg(srds_access_t *sa__, uint32_t addr, uint32_t value)
{
	BcmDiagWriteString(sa__->core_index - MERLIN_PHY_BASE_CORE, DIAG_SERDES_CLIENT,
		"BcmDiagSerdesLpMacWrReg: Not implemented!");
	return ERR_CODE_NONE;
}

static err_code_t BcmDiagSerdesMacMskWrReg(srds_access_t *sa__,
	uint16_t dev, uint16_t reg, uint16_t mask, uint16_t shift, uint16_t val)
{
	return (err_code_t)phy_dev_c45_write_mask(sa__, dev, reg, mask, shift, val);
}

static err_code_t BcmDiagSerdesForceInitInfo(srds_access_t *sa__)
{
	srds_info_t *info_ptr = merlin8_phy1_INTERNAL_get_merlin8_phy1_info_ptr(sa__);
	
	info_ptr->signature = 0;
	return merlin8_phy1_init_merlin8_phy1_info(sa__);
}

static void BcmDiagSerdesClrInfoSignature(srds_access_t *sa__)
{
	srds_info_t *info_ptr = merlin8_phy1_INTERNAL_get_merlin8_phy1_info_ptr(sa__);
	
	info_ptr->signature = 0;
}

static int BcmDiagGetSrdsInfoWithCheck(srds_access_t *sa__, diag_srds_info_t *pDiagSrdsInfo)
{
	srds_info_t *info_ptr;
	int res = 0;

	info_ptr = merlin8_phy1_INTERNAL_get_merlin8_phy1_info_ptr_with_check(sa__);
	if(NULL != info_ptr) {
		pDiagSrdsInfo->hw_exception_mem_ram_base    = info_ptr->hw_exception_mem_ram_base;
		pDiagSrdsInfo->trace_memory_concurrent_read = info_ptr->trace_memory_concurrent_read;
		pDiagSrdsInfo->trace_mem_ram_size           = info_ptr->trace_mem_ram_size;
	}
	else
		res = 1;

	return res;
}

static void BcmDiagSerdesSetTxEqPreset(srds_access_t *sa__, uint32_t txEqPreset)
{
	BcmDiagWriteString(sa__->core_index - MERLIN_PHY_BASE_CORE, DIAG_SERDES_CLIENT,
		"BcmDiagSerdesSetTxEqPreset: Not implemented!");
}

static void BcmDiagSerdesMacTxEqPreset(srds_access_t *sa__, int txeq)
{
	BcmDiagWriteString(sa__->core_index - MERLIN_PHY_BASE_CORE, DIAG_SERDES_CLIENT,
		"BcmDiagSerdesMacTxEqPreset: Not implemented!");
}


static serdes_mode_t srdsModeSet[SERDES_CORES] = {-1, -1};
static uint32_t  srdsDiagParam2[SERDES_CORES] = {0};

#if (defined(CONFIG_BCM94918) || defined(CONFIG_BCM96775) || defined(CONFIG_BCM96776))
void BcmDiagSerdesSelectVco(srds_access_t *sa__, uint32_t param1)
{
	u8 core_id = sa__->core_index - MERLIN_PHY_BASE_CORE;
	
	BcmDiagWriteString(core_id, DIAG_SERDES_CLIENT,"BcmDiagSerdesSelectVco: param1=%d. Not implemented\n", param1);
}

#else

extern int vcoIdx[];
void BcmDiagSerdesSelectVco(srds_access_t *sa__, uint32_t param1)
{
	u8 core_id = sa__->core_index - MERLIN_PHY_BASE_CORE;
	
	BcmDiagWriteString(core_id, DIAG_SERDES_CLIENT,"BcmDiagSerdesSelectVco: param1=%d\n", param1);
	if (param1 < SERDES_CORES)
		vcoIdx[core_id] = param1;
}
#endif
serdes_mode_t BcmDiagSerdesModeGet(srds_access_t *sa__)
{
	u8 core_id = sa__->core_index - MERLIN_PHY_BASE_CORE;
	return srdsModeSet[core_id];
}

uint32_t BcmDiagSerdesBaudOrAnModesGet(srds_access_t *sa__)
{
	u8 core_id = sa__->core_index - MERLIN_PHY_BASE_CORE;
	
	return srdsDiagParam2[core_id];
}

static int BcmDiagSerdesModeSet(srds_access_t *sa__, int mode, uint32_t param2)
{
	char *pStr;
	int ret = 0;
	u8 core_id = sa__->core_index - MERLIN_PHY_BASE_CORE;
	
	switch (mode) {
	case MODE_MF_UNKNOWN:
		srdsModeSet[core_id] = SERDES_MODE_UNKNOWN;
		pStr = "SERDES_MODE_UNKNOWN";
		break;
	case MODE_MF_10G_USXGMII:
		pStr = "force_speed_10g_usxgmii";
		if (param2 > 0) {
			BcmDiagWriteString(core_id, DIAG_SERDES_CLIENT,"Error: Setting serdes mode %s with invalid baud(%d)\n", pStr, param2);
			return -1;
		}
		srdsModeSet[core_id] = SERDES_MODE_FORCE_10G_USXGMII;
		srdsDiagParam2[core_id] = param2;
		break;
	case MODE_MF_5G_USXGMII:
		pStr = "force_speed_5g_usxgmii";
		if (param2 > 1) {
			BcmDiagWriteString(core_id, DIAG_SERDES_CLIENT,"Error: Setting serdes mode %s with invalid baud(%d)\n", pStr, param2);
			return -1;
		}
		srdsModeSet[core_id] = SERDES_MODE_FORCE_5G_USXGMII;
		srdsDiagParam2[core_id] = param2;
		break;
	case MODE_MF_2P5G_USXGMII:
	case MODE_MF_1G_USXGMII:
	case MODE_MF_100M_USXGMII:
	case MODE_MF_10M_USXGMII:
		if (mode == MODE_MF_2P5G_USXGMII) {
			srdsModeSet[core_id] = SERDES_MODE_FORCE_2P5G_USXGMII;
			pStr = "force_speed_2p5g_usxgmii";
		}
		else if (mode == MODE_MF_1G_USXGMII) {
			srdsModeSet[core_id] = SERDES_MODE_FORCE_1G_USXGMII;
			pStr = "force_speed_1g_usxgmii";
		}
		else if (mode == MODE_MF_100M_USXGMII) {
			srdsModeSet[core_id] = SERDES_MODE_FORCE_100M_USXGMII;
			pStr = "force_speed_100m_usxgmii";
		}
		else {
			srdsModeSet[core_id] = SERDES_MODE_FORCE_10M_USXGMII;
			pStr = "force_speed_10m_usxgmii";
		}
		if (param2 > 2) {
			BcmDiagWriteString(core_id, DIAG_SERDES_CLIENT,"Error: Setting serdes mode %s with invalid baud(%d)\n", pStr, param2);
			srdsModeSet[core_id] = -1;
			return -1;
		}
		srdsDiagParam2[core_id] = param2;
		break;
	case MODE_MF_10G_R:
		srdsModeSet[core_id] = SERDES_MODE_FORCE_10G_R;
		pStr = "force_speed_10g_R";
		break;
	case MODE_MF_5G_R:
		srdsModeSet[core_id] = SERDES_MODE_FORCE_5G_R;
		pStr = "force_speed_5g_R";
		break;
	case MODE_MF_2P5G_R:
		srdsModeSet[core_id] = SERDES_MODE_FORCE_2P5G_R;
		pStr = "force_speed_2p5g_R";
		break;
	case MODE_MF_1G_R:
		srdsModeSet[core_id] = SERDES_MODE_FORCE_1G_R;
		pStr = "force_speed_1g_R";
		break;
	case MODE_MF_5G:
		srdsModeSet[core_id] = SERDES_MODE_FORCE_5G;
		pStr = "force_speed_5g";
		break;
	case MODE_MF_2P5G:
		srdsModeSet[core_id] = SERDES_MODE_FORCE_2P5G;
		pStr = "force_speed_2p5g_x";
		break;
	case MODE_MF_1G:
		srdsModeSet[core_id] = SERDES_MODE_FORCE_1G;
		pStr = "force_speed_1g";
		break;
	case MODE_MF_100M:
		srdsModeSet[core_id] = SERDES_MODE_FORCE_100M;
		pStr = "force_speed_100m";
		break;
	case MODE_MF_10M:
		srdsModeSet[core_id] = SERDES_MODE_FORCE_10M;
		pStr = "force_speed_10m";
		break;
	// Mode Auto Negotiation Master/Slave
	case MODE_MA_1G_SGMII_MASTER:
		srdsModeSet[core_id] = SERDES_MODE_AN_1G_SGMII_MASTER;
		pStr = "sgmii_an_1g_master";
		break;
	case MODE_MA_100M_SGMII_MASTER:
		srdsModeSet[core_id] = SERDES_MODE_AN_100M_SGMII_MASTER;
		pStr = "sgmii_an_100m_master";
		break;
	case MODE_MA_10M_SGMII_MASTER:
		srdsModeSet[core_id] = SERDES_MODE_AN_10M_SGMII_MASTER;
		pStr = "sgmii_an_10m_master";
		break;
	case MODE_MA_SGMII_SLAVE:
		srdsModeSet[core_id] = SERDES_MODE_AN_SGMII_SLAVE;
		pStr = "sgmii_an_slave";
		break;
	case MODE_MA_10G_USXGMII_MASTER:
		pStr = "usxgmii_an_10g_master";
		if (param2 > 0) {
			BcmDiagWriteString(core_id, DIAG_SERDES_CLIENT,"Error: Setting serdes mode %s with invalid baud(%d)\n", pStr, param2);
			return -1;
		}
		srdsModeSet[core_id] = SERDES_MODE_AN_10G_USXGMII_MASTER;
		srdsDiagParam2[core_id] = param2;
		break;
	case MODE_MA_5G_USXGMII_MASTER:
		pStr = "usxgmii_an_5g_master";
		if (param2 > 1) {
			BcmDiagWriteString(core_id, DIAG_SERDES_CLIENT,"Error: Setting serdes mode %s with invalid baud(%d)\n", pStr, param2);
			return -1;
		}
		srdsModeSet[core_id] = SERDES_MODE_AN_5G_USXGMII_MASTER;
		srdsDiagParam2[core_id] = param2;
		break;
	case MODE_MA_2P5G_USXGMII_MASTER:
	case MODE_MA_1G_USXGMII_MASTER:
	case MODE_MA_100M_USXGMII_MASTER:
	case MODE_MA_USXGMII_SLAVE:
		if (mode == MODE_MA_2P5G_USXGMII_MASTER) {
			srdsModeSet[core_id] = SERDES_MODE_AN_2P5G_USXGMII_MASTER;
			pStr = "usxgmii_an_2p5g_master";
		}
		else if(mode == MODE_MA_1G_USXGMII_MASTER) {
			srdsModeSet[core_id] = SERDES_MODE_AN_1G_USXGMII_MASTER;
			pStr = "usxgmii_an_1g_master";
		}
		else if(mode == MODE_MA_100M_USXGMII_MASTER) {
			srdsModeSet[core_id] = SERDES_MODE_AN_100M_USXGMII_MASTER;
			pStr = "usxgmii_an_100m_master";
		}
		else {
			srdsModeSet[core_id] = SERDES_MODE_AN_USXGMII_SLAVE;
			pStr = "usxgmii_an_slave";
		}
		if (param2 > 2) {
			BcmDiagWriteString(core_id, DIAG_SERDES_CLIENT,"Error: Setting serdes mode %s with invalid baud(%d)\n", pStr, param2);
			srdsModeSet[core_id] = -1;
			return -1;
		}
		srdsDiagParam2[core_id] = param2;
		break;
	// Mode Auto Negotiation
	case MODE_MA_USR_IEEE:
		if (0 == (param2 & MA_USER_IEEE_MASK)) {
			BcmDiagWriteString(core_id, DIAG_SERDES_CLIENT,"Error: Setting serdes mode MODE_MA_USR_IEEE with invalid an_mode(0x%08X)\n", param2);
			return -1;
		}
		if (param2 & MA_USER_MASK)
			pStr = "an_user";
		else
			pStr = "an_ieee";
		srdsModeSet[core_id] = SERDES_MODE_AN_USR_IEEE;
		srdsDiagParam2[core_id] = param2;
		break;
	default:
		BcmDiagWriteString(core_id, DIAG_SERDES_CLIENT,"Not supported serdes mode: %d\n", mode);
		return -1;
	}
	
	BcmDiagWriteString(core_id, DIAG_SERDES_CLIENT,"Setting serdes mode: %s, param2(0x%08X)\n", pStr, param2);
	ret |= phy_dev_speed_set(sa__, (phy_speed_t)srdsModeSet[core_id], PHY_DUPLEX_UNKNOWN);
	srdsModeSet[core_id] = -1;
	srdsDiagParam2[core_id] = 0;
	
	return ret;
}

srdsDiagApiDepFunctions serdesDiagMerlin8Phy1ApiFuncs =
{
	.srdsInit       = merlin8_phy1_serdes_core_reset,
	.srdsPostInit   = merlin8_phy1_serdes_post_core_reset,
	.srdsDisplayDiagData    = merlin8_phy1_display_diag_data_core,
	.srdsUcCmd      = (srdsUcCmdType)merlin8_phy1_pmd_uc_cmd,
	.srdsRdReg   = BcmDiagSerdesRegRead,
	.srdsMacRdReg   = BcmDiagSerdesMacRegRead,
	.srdsLpMacRdReg = BcmDiagSerdesLpMacRegRead,
	.srdsRdBlkRam   = BcmDiagSerdesMemRead,
	.srdsRdBlkProgRam   = merlin8_phy1_rdblk_uc_prog_ram,
	.srdsRdEventLog = BcmDiagSerdesRdEventLog,
	.srdsPmdWrReg   = merlin8_phy1_acc_wr_reg,
	.srdsMacWrReg   = BcmDiagSerdesMacWrReg,
	.srdsLpMacWrReg = BcmDiagSerdesLpMacWrReg,
	.srdsPmdMskWrReg    = merlin8_phy1_acc_mwr_reg,
	.srdsMacMskWrReg    = BcmDiagSerdesMacMskWrReg,
	.srdsWrLMem     = merlin8_phy1_wr_long_uc_ram,
	.srdsWrWMem     = merlin8_phy1_wrw_uc_ram,
	.srdsWrBMem     = merlin8_phy1_wrb_uc_ram,
	.srdsClrInfoSig = BcmDiagSerdesClrInfoSignature,
	.diagSrdsGetInfoWithCheck   = BcmDiagGetSrdsInfoWithCheck,
	.srdsForceInitInfo  = BcmDiagSerdesForceInitInfo,
	.srdsSetLane    = merlin8_phy1_set_lane,
	.srdsSetTxEqPreset  = BcmDiagSerdesSetTxEqPreset,
	.srdsMacTxEqPreset  = BcmDiagSerdesMacTxEqPreset,
	.srdsPmdWrPram  = merlin8_phy1_pmd_wr_pram,
	.diagSrdsMutexLock    = BcmDiagSerdesMutexLock,
	.diagSrdsMutexUnlock  = BcmDiagSerdesMutexUnlock,
	.diagSrdsMutexTryLock = BcmDiagSerdesMutexTrylock,
	.diagSrdsModeSet     = BcmDiagSerdesModeSet
};

#endif  // CONFIG_BCM_PHYDIAG_SERDES_ETH

/* API functions used in PON mode */
phy_dev_t *merlin_core_init(int core)
{
	phy_dev_t *phy_dev = phy_dev_get(PHY_TYPE_MERLIN8_PHY1, BASE_MDIO + core);
	phy_dev_t *phy_dev_next;
	int trxbus_save;

	if (!phy_dev)
		return NULL;

	phy_dev_next = phy_dev->cascade_next ?: phy_dev;

	/* skip serdes_access_config() gpio config if trxbus exists */
	trxbus_save = phy_dev_next->trxbus;
	phy_dev_next->trxbus = -1;

	phy_dev_power_set(phy_dev, 0);
	phy_dev_speed_set(phy_dev, PHY_SPEED_1000, PHY_DUPLEX_FULL);
	pon_core = core;

	phy_dev_next->trxbus = trxbus_save;

	return phy_dev;
}
EXPORT_SYMBOL(merlin_core_init);

int merlin_core_uninit(int core)
{
	phy_dev_t *phy_dev = phy_dev_get(PHY_TYPE_MERLIN8_PHY1, BASE_MDIO + core);
	phy_dev_t *phy_dev_next;
	int trxbus_save;

	if (!phy_dev)
		return -1;

	phy_dev_next = phy_dev->cascade_next ?: phy_dev;

	/* skip serdes_access_config() gpio config if trxbus exists */
	trxbus_save = phy_dev_next->trxbus;
	phy_dev_next->trxbus = -1;

	phy_dev_power_set(phy_dev, 0);
	phy_dev_speed_set(phy_dev, PHY_SPEED_UNKNOWN, PHY_DUPLEX_UNKNOWN);
	pon_core = -1;

	phy_dev_next->trxbus = trxbus_save;

	return 0;
}
EXPORT_SYMBOL(merlin_core_uninit);

int merlin_core_txfir_get(int core, int8_t *pre, int8_t *main, int8_t *post1, int8_t *post2)
{
	phy_dev_t *phy_dev = phy_dev_get(PHY_TYPE_MERLIN8_PHY1, BASE_MDIO + core);

	if (!phy_dev)
		return -1;

	return merlin8_phy1_read_tx_afe(phy_dev, MERLIN8_PHY1_TX_AFE_PRE, pre) ||
		merlin8_phy1_read_tx_afe(phy_dev, MERLIN8_PHY1_TX_AFE_MAIN, main) ||
		merlin8_phy1_read_tx_afe(phy_dev, MERLIN8_PHY1_TX_AFE_POST1, post1) ||
		merlin8_phy1_read_tx_afe(phy_dev, MERLIN8_PHY1_TX_AFE_POST2, post2);
}
EXPORT_SYMBOL(merlin_core_txfir_get);

int merlin_core_txfir_set(int core, int8_t pre, int8_t main, int8_t post1, int8_t post2)
{
	phy_dev_t *phy_dev = phy_dev_get(PHY_TYPE_MERLIN8_PHY1, BASE_MDIO + core);

	if (!phy_dev)
		return -1;
	
	return merlin8_phy1_apply_txfir_cfg(phy_dev, pre, main, post1, post2);
}
EXPORT_SYMBOL(merlin_core_txfir_set);

#include "merlin8_phy1_diag.h"
#include "merlin8_phy1_access.h"
#include "merlin8_phy1_functions.h"

static int merlin_pon_link;

static int merlin_link(phy_dev_t *phy_dev)
{
	int link = 0;

	if (pon_core >= 0 && merlin_pon_link)
		link = 1;

	if (phy_dev->link)
		link = 1;

	return link;
}

static err_code_t merlin8_phy1_get_eye_scan(srds_access_t *sa__, uint32_t buf[64][63])
{
	INIT_SRDS_ERR_CODE
	uint32_t stripe[EYE_SCAN_DISPLAY_SRIPE_SIZE] = { 0 };
	uint16_t status = 0;
	int16_t x,y;
	uint8_t dig_lpbk_en;
	int16_t slicer_range_mV;
	err_code_t ret;

	dig_lpbk_en = rd_dig_lpbk_en();
	if (dig_lpbk_en) {
		printk("Eye scan is not supported while digital loopback is enabled\n");
		return ERR_CODE_INVALID_DIG_LPBK_STATE;
	}

	ret = merlin8_phy1_INTERNAL_ladder_setting_to_mV(sa__, 31, rd_p1_thresh_sel(), INVALID_SLICER, &slicer_range_mV);
	if (ret)
		goto Exit;

	ret = merlin8_phy1_meas_eye_scan_start(sa__, EYE_SCAN_HORIZ);
	if (ret)
		goto Exit;

	for (y = EYE_SCAN_NRZ_VERTICAL_IDX_MAX * 2; y >= 0; y -= EYE_SCAN_NRZ_VERTICAL_STEP) {
		if (!merlin_link(sa__)) {
			printk("Eye scan is not supported while Merlin PON link is down\n");
			ret = -1;
			goto Exit;
		}

		ret = merlin8_phy1_read_eye_scan_stripe(sa__, stripe, &status);
		if (ret)
			goto Exit;

		for (x = 0; x < EYE_SCAN_DISPLAY_SRIPE_SIZE; x++) {
			buf[x][y] = stripe[x];
		}
	}

Exit:
	merlin8_phy1_meas_eye_scan_done(sa__);
	return ret;
}

int merlin_pon_eye(uint32_t buf[64][63])
{
	phy_dev_t *phy_dev;
	int core = 0;

	if (pon_core > 0)
		core = pon_core;

	phy_dev = phy_dev_get(PHY_TYPE_MERLIN8_PHY1, BASE_MDIO + core);
	if (!phy_dev)
		return -1;

	if (!merlin_link(phy_dev))
		return -1;

	return merlin8_phy1_get_eye_scan(phy_dev, buf);
}
EXPORT_SYMBOL(merlin_pon_eye);

void merlin_pon_link_set(int enable)
{
	merlin_pon_link = enable;
}

void merlin8_poncode(phy_dev_t *phy_dev);
#if defined(CONFIG_BCM968375)
#include <pmc_core_api.h>

#define RESCAL_VAL_MAX                      15
#define RESCAL_VAL_INV                      0xFF
#define DEFAULT_PONCODE						9

typedef struct {
	u16 vcode;
	u8 poncode;
} rescal_entry_t;

/*
 * 68375 B0 Variation table (ver3) provided by PHY team based on the following
 *  parameters
 *
 * PCIE_AVDD0P75    0.75
 * RREF             4530
 * LSB              0.0011090088
 * R                2400
 * Parasitic        0
 */
static rescal_entry_t rescal_table_rev21_ver3[] = {
	/*
	 *  R         Compensate Measured     Convert     ADC   ADC    PON CODE 
	 *  variation                         to          Code  Code
	 *  (%)       (%)        V            LSB         (DEC) (HEX) 
	 */
	{/* 0.233     -0.233     0.5332925221 480.8731251 481*/ 0x1E1, 0b0010 },
	{/* 0.194     -0.194     0.5255708186 473.9104179 474*/ 0x1DA, 0b0011 },
	{/* 0.156     -0.156     0.5182591982 467.3174851 467*/ 0x1D3, 0b0100 },
	{/* 0.121     -0.121     0.5117025122 461.4052812 461*/ 0x1CD, 0b0101 },
	{/* 0.088     -0.088     0.5056706555 455.9663192 456*/ 0x1C8, 0b0101 },
	{/* 0.057     -0.057     0.5001324854 450.9725174 451*/ 0x1C3, 0b0101 },
	{/* 0.028     -0.028     0.4950603252 446.3989196 446*/ 0x1BE, 0b0110 },
	{/* 0         0          0.4902597403 442.0702028 442*/ 0x1BA, 0b0111 },
	{/* -0.026    0.026      0.4858846748 438.1251795 438*/ 0x1B6, 0b0111 },
	{/* -0.051    0.051      0.4817508933 434.3977235 434*/ 0x1B2, 0b0111 },
	{/* -0.075    0.075      0.4778481013 430.8785521 431*/ 0x1AF, 0b1000 },
	{/* -0.098    0.098      0.4741668062 427.5591058 428*/ 0x1AC, 0b1001 },
	{/* -0.11     0.11       0.4722685571 425.8474430 426*/ 0x1AA, 0b1010 },
	{/* -0.14     0.14       0.4675887696 421.6276500 422*/ 0x1A6, 0b1010 },
	{/* -0.159    0.159      0.4646725751 418.9980996 419*/ 0x1A3, 0b1011 },
	{/* -0.178    0.178      0.4617925298 416.4011452 416*/ 0x1A0, 0b1011 }
};

static u8 get_rescal_poncode(void)
{
	rescal_entry_t *rescal_table = rescal_table_rev21_ver3;
	u8 poncode = RESCAL_VAL_INV;
	u16 vcode, curr_diff = USHRT_MAX;
	int tmon = 0, temp = 0;
	int vmon = 0, i = 0;
	int rc;

	/* Try to get PMC resistor calibration value first */
	rc = GetRCalSetting_1UM_VERT_V2(&vmon, &tmon);
	if (rc != kPMC_NO_ERROR) {
		printk("GetRCalSetting_1UM_VERT_V2 failed (rc %d)\n", rc);
		return 0;
	}

	/*
	 * Convert tmon to temparature in milli degree celcius
	 * T = (418.67 - 0.5086 * o_ADC_data)(C)
	 * T(milli) = (418670 - (5086 * o_ADC_data)/10) (C)
	 */
	temp = 418670 - ((5086 * tmon) / 10);

	/*  Use fixed poncode of "1001" if temperature is 60C or above */
	if (temp >= 60000)
		return DEFAULT_PONCODE;

	vcode = (u16)vmon;
	if ((vcode > rescal_table[0].vcode) ||
		(vcode < rescal_table[RESCAL_VAL_MAX].vcode)) {
		printk("vmon code [0x%x] out of range [0x%x - 0x%x]\n",
			vcode, rescal_table[0].vcode,
			rescal_table[RESCAL_VAL_MAX].vcode);
		return DEFAULT_PONCODE;
	}

	/* Convert vcode to poncode based on the lookup table */
	for (i = 0; i <= RESCAL_VAL_MAX; i++) {
		s32 diff = abs(rescal_table[i].vcode - vcode);

		if (diff < curr_diff) {
			curr_diff = diff;
			poncode = rescal_table[i].poncode;
		}
	}

	printk("MERLIN VCODE [0x%x] => PONCODE [0x%x]\n", vcode, poncode);

	return poncode;
}

int pmc_merlin_set_rescal(unsigned int merlin_num, unsigned int rescal_val);

void merlin8_poncode(phy_dev_t *phy_dev)
{
	static u8 pc = RESCAL_VAL_INV;
	
	if (pc == RESCAL_VAL_INV)
		pc = get_rescal_poncode();

	printk("merlin8_poncode rescal=%d\n", pc);

	pmc_merlin_set_rescal(phy_dev->addr - BASE_MDIO, pc);
}
#else
void merlin8_poncode(phy_dev_t *phy_dev)
{
}
#endif
