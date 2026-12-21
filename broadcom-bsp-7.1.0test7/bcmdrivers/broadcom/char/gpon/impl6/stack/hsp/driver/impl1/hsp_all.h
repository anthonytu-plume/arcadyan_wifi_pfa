/*
* <:copyright-BRCM:2024:proprietary:gpon
* 
*    Copyright (c) 2024 Broadcom 
*    All Rights Reserved
* 
*  This program is the proprietary software of Broadcom and/or its
*  licensors, and may only be used, duplicated, modified or distributed pursuant
*  to the terms and conditions of a separate, written license agreement executed
*  between you and Broadcom (an "Authorized License").  Except as set forth in
*  an Authorized License, Broadcom grants no license (express or implied), right
*  to use, or waiver of any kind with respect to the Software, and Broadcom
*  expressly reserves all rights in and to the Software and all intellectual
*  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
* 
*  Except as expressly set forth in the Authorized License,
* 
*  1. This program, including its structure, sequence and organization,
*     constitutes the valuable trade secrets of Broadcom, and you shall use
*     all reasonable efforts to protect the confidentiality thereof, and to
*     use this information only in connection with your use of Broadcom
*     integrated circuit products.
* 
*  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*     PERFORMANCE OF THE SOFTWARE.
* 
*  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*     LIMITED REMEDY.
* :>
*/

#ifndef __HSP_ALL_H__
#define __HSP_ALL_H__

#include "ru.h"

#include "hsp_rx_assign.h"
#include "hsp_rx_bwmap.h"
#include "hsp_rx_enc.h"
#include "hsp_rx_gen.h"
#include "hsp_rx_int.h"
#include "hsp_rx_ploam.h"
#include "hsp_rx_plp2.h"
#include "hsp_rx_int.h"
#include "hsp_rx_pm.h"
#include "hsp_rx_recording.h"
#include "hsp_rx_hlendrcd.h"
#include "hsp_rx_clk8k.h"
#include "hsp_rx_bwrcd_mem.h"
#include "hsp_rx_proprietary.h"
#include "hsp_rx_plp3.h"
#include "hsp_rx_interleaver.h"

#include "hsp_rx_tod.h"
#include "hsp_tx_cfg.h"
#include "hsp_tx_enc.h"
#include "hsp_tx_int.h"
#include "hsp_tx_perf_mon.h"
#include "hsp_tx_ploam.h"
#include "hsp_tx_profile.h"
#include "hsp_tx_profile_25g.h"
#include "hsp_tx_status.h"
#include "pfb_cfg.h"
#include "pfb_dbg.h"
#include "ldpc.h"


#if HSP_DRV_BASE_RX > HSP_DRV_BASE_TX
    #define HSP_TX_OFFSET       (0)
    #define HSP_RX_OFFSET       (HSP_DRV_BASE_RX - HSP_DRV_BASE_TX)
#else
    #define HSP_TX_OFFSET       (HSP_DRV_BASE_TX - HSP_DRV_BASE_RX)
    #define HSP_RX_OFFSET       (0)
#endif
/*----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------*/
/*                                                        Offset                    Physical Address         Register Name                                 Title                          */
/*----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------*/
#define HSP_RX_SYNC_CFG_REG     (HSP_RX_OFFSET + 0x0F00) /*0x801C0F00               0x801C0F00               PROP_ONU_RX_PROP_SYNC_CFG                     SYNC_ADDITIONAL_PARAMS Register*/
#define HSP_RX_DBG_GENSTAT      (HSP_RX_OFFSET + 0x0F10) /*0x801C0F10               0x801C0F10               PROP_ONU_RX_PROP_DBG_GENSTAT                  GENERAL_STATUS Register*/

#define HSP_TX_CMD_FUNC_EN      (HSP_TX_OFFSET + 0x0004) /*0x80180004               0x80180004               CFG_AND_CMD_ONU_TX_CFG_AND_CMD_FUNC_EN        FUNCTION_ENABLE Register*/
#define HSP_TX_FILTER           (HSP_TX_OFFSET + 0x0380) /*0x80180380               0x80180380               CFG_AND_CMD_ONU_TX_CFG_AND_CMD_AF_ERR_FILT    ACCESS_ERROR_FILTER Register*/
#define HSP_TX_DBR_FLSH_31_0    (HSP_TX_OFFSET + 0x0390) /*0x80180390               0x80180390               CFG_AND_CMD_ONU_TX_CFG_AND_CMD_DBR_FLSH_31_0  DBR_FLUSH_TCONT_31_0 Register*/
#define HSP_TX_DBR_FLSH_39_32   (HSP_TX_OFFSET + 0x0394) /*0x80180394               0x80180394               CFG_AND_CMD_ONU_TX_CFG_AND_CMD_DBR_FLSH_39_32 DBR_FLUSH_TCONT_39_32 Register*/
#define HSP_TX_DBR_FLSH_REG     (HSP_TX_OFFSET + 0x0398) /*0x80180398               0x80180398               CFG_AND_CMD_ONU_TX_CFG_AND_CMD_DBR_FLSH_VAL   DBR_FLUSH_VALUE Register*/
#define HSP_TX_STATUS_DBR_CNT   (HSP_TX_OFFSET + 0x2210) /*0x80182210 .. 0x801822A  0x80182210 .. 0x801822A  STATUS_ONU_TX_STATUS_DBR_CNT%i	               DBR_COUNTER 0..39 Register*/
#define HSP_TX_MISC_ALLOC_CFG_0 (HSP_TX_OFFSET + 0x3000) /*0x80183000               0x80183000               DEBUG_ONU_TX_DEBUG_MISC_ALLOC_CFG_0           MISC_ALLOC_CONFIG_0 Registert*/
#define HSP_TX_MISC_ALLOC_CFG_1 (HSP_TX_OFFSET + 0x3004) /*0x80183004               0x80183004               DEBUG_ONU_TX_DEBUG_MISC_ALLOC_CFG_1           MISC_ALLOC_CONFIG_1 Register*/

#endif /* !__HSP_ALL_H__ */
