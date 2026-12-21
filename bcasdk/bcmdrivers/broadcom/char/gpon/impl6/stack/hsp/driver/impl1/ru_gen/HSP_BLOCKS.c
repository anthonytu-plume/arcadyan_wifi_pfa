/*
* <:copyright-BRCM:2025:proprietary:gpon
* 
*    Copyright (c) 2025 Broadcom 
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

#include "ru.h"
#include "HSP_BLOCKS.h"

/******************************************************************************
 * Chip: 
 ******************************************************************************/
const ru_block_rec *HSP_BLOCKS[] =
{
    &PFB_CFG_BLOCK,
    &PFB_DBG_BLOCK,
    &HSP_TX_CFG_BLOCK,
    &HSP_TX_PROFILE_BLOCK,
    &HSP_TX_PLOAM_BLOCK,
    &HSP_TX_ENC_BLOCK,
    &HSP_TX_STATUS_BLOCK,
    &HSP_TX_DEBUG_BLOCK,
    &HSP_TX_PERF_MON_BLOCK,
    &HSP_TX_INT_BLOCK,
    &HSP_TX_PROFILE_25G_BLOCK,
    &HSP_RX_GEN_BLOCK,
    &HSP_RX_INT_BLOCK,
    &HSP_RX_PLOAM_BLOCK,
    &HSP_RX_CLK8K_BLOCK,
    &HSP_RX_PLP2_BLOCK,
    &HSP_RX_TOD_BLOCK,
    &HSP_RX_BWMAP_BLOCK,
    &HSP_RX_ASSIGN_BLOCK,
    &HSP_RX_ENC_BLOCK,
    &HSP_RX_BWMAP2_BLOCK,
    &HSP_RX_PROPRIETARY_BLOCK,
    &HSP_RX_PRBS_BLOCK,
    &HSP_RX_PM_BLOCK,
    &HSP_RX_PLP3_BLOCK,
    &HSP_RX_INTERLEAVER_BLOCK,
    &HSP_RX_RECORDING_BLOCK,
    &HSP_RX_HLENDRCD_BLOCK,
    &HSP_RX_BWRCD_MEM_BLOCK,
    NULL
};

const ru_block_rec *LDPC_BLOCKS[] =
{
    &LDPC_BLOCK,
    NULL
};

/* End of file .c */
