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
#ifndef __PCIE_PHY_DEV_H
#define __PCIE_PHY_DEV_H

#ifdef __cplusplus
extern "C" {
#endif

#if defined(CONFIG_BCM_PCIE_MERLIN7_PHY)

#include "merlin7_pcieg3_ucode.h"

#define PCIE_PHY_MERLIN_PROCESS            PCIE_PHY_7NM
#define PCIE_PHY_MERLIN                    PCIE_PHY_MERLIN7
#define PCIE_PHY_MERLIN_EXT                PCIE_PHY_MERLIN7_EXT
#define PCIE_PHY_MERLIN_EXT_DEV            "merlin7-pcieg3"
#define PCIE_PHY_MERLIN_DEV                "Merlin7"
#define MERLIN_PCIEG3_UCODE_IMAGE_VERSION  MERLIN7_PCIEG3_UCODE_IMAGE_VERSION
#define MERLIN_PCIEG3_UCODE_IMAGE_SIZE     MERLIN7_PCIEG3_UCODE_IMAGE_SIZE
#define MERLIN_PCIEG3_UCODE_IMAGE_CRC      MERLIN7_PCIEG3_UCODE_IMAGE_CRC
#define merlin_pcieg3_ucode_image          merlin7_pcieg3_ucode_image

#else

#include "merlin8_pcieg3_ucode.h"

#define PCIE_PHY_MERLIN_PROCESS            PCIE_PHY_8NM
#define PCIE_PHY_MERLIN                    PCIE_PHY_MERLIN8
#define PCIE_PHY_MERLIN_EXT                PCIE_PHY_MERLIN8_EXT
#define PCIE_PHY_MERLIN_EXT_DEV            "merlin8-pcieg3"
#define PCIE_PHY_MERLIN_DEV                "Merlin8"
#define MERLIN_PCIEG3_UCODE_IMAGE_VERSION  MERLIN8_PCIEG3_UCODE_IMAGE_VERSION
#define MERLIN_PCIEG3_UCODE_IMAGE_SIZE     MERLIN8_PCIEG3_UCODE_IMAGE_SIZE
#define MERLIN_PCIEG3_UCODE_IMAGE_CRC      MERLIN8_PCIEG3_UCODE_IMAGE_CRC
#define merlin_pcieg3_ucode_image          merlin8_pcieg3_ucode_image
#if defined(MERLIN8_PCIEG3_UCODE_TXPRESET_ADDR)
#define MERLIN_PCIEG3_UCODE_TXPRESET_ADDR  MERLIN8_PCIEG3_UCODE_TXPRESET_ADDR
#endif /* MERLIN8_PCIEG3_UCODE_TXPRESET_ADDR */

#endif /* !CONFIG_BCM_PCIE_MERLIN7_PHY */

#ifdef __cplusplus
}
#endif

#endif /* __PCIE_PHY_DEV_H */
