/*
* <:copyright-BRCM:2017:proprietary:gpon
* 
*    Copyright (c) 2017 Broadcom 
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

#ifndef NGPON_ALL_H_INCLUDED
#define NGPON_ALL_H_INCLUDED

/*#include "ru.h"*/

#include "ngpon_rx_assign.h"
#include "ngpon_rx_bwmap.h"
#include "ngpon_rx_enc.h"
#include "ngpon_rx_gen.h"
#include "ngpon_rx_int.h"
#include "ngpon_rx_ploam.h"
#include "ngpon_rx_plp2.h"
#include "ngpon_rx_plp3.h"
#include "ngpon_rx_pm.h"
#include "ngpon_rx_recording.h"
#include "ngpon_rx_tod.h"
#include "ngpon_tx_cfg.h"
#include "ngpon_tx_enc.h"
#include "ngpon_tx_int.h"
#include "ngpon_tx_perf_mon.h"
#include "ngpon_tx_ploam.h"
#include "ngpon_tx_profile.h"
#include "ngpon_tx_status.h"
#include "ngpon_rx_bwrcd_mem.h"
#if defined(CONFIG_BCM968850)
#include "pfb_wan10_cfg.h"
#endif

#if defined(CONFIG_BCM96858) || defined(CONFIG_BCM963158) 
#define NGPON_TX_OFFSET  0x8000
#else
#define NGPON_TX_OFFSET  0x4000
#endif

#define NGPON_RX_SYNC_CFG_REG     0x0f00
#define NGPON_RX_DBG_GENSTAT      0x0f10
#define NGPON_TX_DBR_FLSH_REG     (NGPON_TX_OFFSET+0x0398)
#define NGPON_TX_CMD_FUNC_EN      (NGPON_TX_OFFSET+0x0004)
#define NGPON_TX_DBR_FLSH_31_0    (NGPON_TX_OFFSET+0x0390)
#define NGPON_TX_DBR_FLSH_39_32   (NGPON_TX_OFFSET+0x0394)
#define NGPON_TX_MISC_ALLOC_CFG_0 (NGPON_TX_OFFSET+0x3000)
#define NGPON_TX_MISC_ALLOC_CFG_1 (NGPON_TX_OFFSET+0x3004)
#define NGPON_TX_STATUS_DBR_CNT   (NGPON_TX_OFFSET+0x2210)
#define NGPON_TX_FILTER           (NGPON_TX_OFFSET+0x0380)

#endif /* NGPON_ALL_H_INCLUDED */
