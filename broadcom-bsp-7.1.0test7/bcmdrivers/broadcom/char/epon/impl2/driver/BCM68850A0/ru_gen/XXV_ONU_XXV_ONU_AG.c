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

#include "ru.h"

/******************************************************************************
 * Chip: XXV_ONU
 ******************************************************************************/
const ru_block_rec *RU_XXV_ONU_BLOCKS[] =
{
    &WAN50_CFG_BLOCK,
    &WAN50_DBG_BLOCK,
    &XXV_ONU_TOP_BLOCK,
    &WAN_XXVIF_BLOCK,
    &WAN_MPRS0_BLOCK,
    &WAN_PCS0_BLOCK,
    &XXV_EPN_BLOCK,
    &SGBE_ONU_BLOCK,
    &WAN50_IF_TX_CONFIG_BLOCK,
    &WAN50_IF_TX_DEBUG_BLOCK,
    &WAN50_IF_RX_CONFIG_BLOCK,
    &WAN50_IF_RX_DEBUG_BLOCK,
    &WAN50_IF_TX_MAC_CONFIG_BLOCK,
    &WAN50_IF_TX_MAC_DEBUG_BLOCK,
    &GPON_VPB_BLOCK,
    &GPON_NCO_BLOCK,
    &GPON_CLK_PRG_SWCH_BLOCK,
    &LDPC_BLOCK,
    NULL
};

/* End of file XXV_ONU.c */
