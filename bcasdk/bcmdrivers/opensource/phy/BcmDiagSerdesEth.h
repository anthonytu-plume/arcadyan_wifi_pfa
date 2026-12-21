/*
   Copyright (c) 2023 Broadcom Corporation
   All Rights Reserved

    <:label-BRCM:2023:DUAL/GPL:standard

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

#ifndef _BCM_DIAG_SERDES_ETH_H
#define _BCM_DIAG_SERDES_ETH_H

#if defined(PHY_146CLASS_SERDES)

#if (defined(CONFIG_BCM94918) || defined(CONFIG_BCM96775) || defined(CONFIG_BCM96776))
#include "phy_drv.h"
#include "serdes_access.h"
#include "merlin8_phy1_interface.h"
#define SRDS_TARGET_ID        SRDS_MERLIN8_PHY1_ID
#else
#include "phy_drv_dsl_serdes.h"
#include "Serdes146Class/phy_drv_merlin16.h"
#include "merlin16_shortfin_diag.h"
#define SRDS_TARGET_ID        SRDS_MERLIN16_SHORTFIN_ID
#endif
#define MERLIN_PHY_BASE_CORE  SHORTFIN_BASE_CORE

#elif defined(PHY_MERLIN8_PHY1)

#include "phy_drv.h"
#include "serdes_access.h"
#include "merlin8_phy1_interface.h"
#define SRDS_TARGET_ID        SRDS_MERLIN8_PHY1_ID
#define MERLIN_PHY_BASE_CORE  MERLIN8_PHY1_BASE_CORE

#elif defined(PHY_MERLIN7_PM10)

#ifdef PHYMOD_SUPPORT
/* Port macro build context: forward-declare types to satisfy serdes_access.h
 * without pulling in phy_drv.h -> dt_access.h -> device.h, which instantiates
 * pgtable inline functions that reference 'current' (undefined here). */
typedef struct phy_dev_s phy_dev_t;
typedef int phy_speed_t;
#else
#include "phy_drv.h"
#endif
#include "serdes_access.h"
#include "merlin7_tsc_interface.h"
#ifndef SRDS_MERLIN7_TSC_ID
#define SRDS_MERLIN7_TSC_ID   3
#endif
#define SRDS_TARGET_ID        SRDS_MERLIN7_TSC_ID
#define MERLIN_PHY_BASE_CORE  0

#else

#include "phy_drv.h"
#include "serdes_access.h"
#include "merlin8_phy1_interface.h"
#define SRDS_TARGET_ID        SRDS_MERLIN8_PHY1_ID
#define MERLIN_PHY_BASE_CORE  MERLIN8_PHY1_BASE_CORE

#endif

#include "BcmDiagSerdes.h"

#define DIAG_SERDES_CLIENT  DIAG_SRDS_ETH_CLIENT

uint8 *merlin_get_ucode_image (unsigned char diagCoreIdx);
uint16 merlin_get_ucode_image_size (unsigned char diagCoreIdx);
uint16 merlin_get_ucode_image_crc (unsigned char diagCoreIdx);

#if defined(PHY_MERLIN8_PHY1)
#define _merlin8_phy1_ucode_image(x)       merlin_get_ucode_image(x)
#define _MERLIN8_PHY1_UCODE_IMAGE_SIZE(x)  merlin_get_ucode_image_size(x)
#define _MERLIN8_PHY1_UCODE_IMAGE_CRC(x)   merlin_get_ucode_image_crc(x)
#endif

void BcmDiagSerdesEthRegister(srds_access_t *phy_dev,  int diagCoreIdx,
                                      srdsDiagApiDepFunctions *pSrdsDiagDepApiFuncs);
int BcmSerdesDiagIsDnloadImageAvailable(unsigned char diagCoreIdx);
uint8 *BcmSerdesDiagGetDnloadImage(unsigned char diagCoreIdx);
uint16 BcmSerdesDiagGetDnloadImageSize(unsigned char diagCoreIdx);
uint16 BcmSerdesDiagGetDnloadImageCrc(unsigned char diagCoreIdx);
uint32 BcmSerdesDiagGetDnloadImageVersion(unsigned char diagCoreIdx);
uint8 BcmSerdesDiagPrintToDiag(unsigned char diagCoreIdx);
uint8 BcmSerdesGdbAttached(unsigned char diagCoreIdx);
void  BcmSerdesWaitGdbTarget(unsigned char diagCoreIdx);

uint8 BcmDiagSerdesEvalRunning(unsigned char diagCoreIdx);
uint8 BcmDiagSerdesRegAcessAllowed(unsigned char diagCoreIdx);
void BcmDiagSerdesEthDumpUcodeMem(int serdesCoreId);

void BcmDiagSerdesMutexLock(srds_access_t *sa__);
void BcmDiagSerdesMutexUnlock(srds_access_t *sa__);
bool BcmDiagSerdesMutexTrylock(srds_access_t *sa__);

serdes_mode_t BcmDiagSerdesModeGet(srds_access_t *sa__);
uint32_t BcmDiagSerdesBaudOrAnModesGet(srds_access_t *sa__);
void BcmDiagSerdesSelectVco(srds_access_t *sa__, uint32_t param1);

#endif

