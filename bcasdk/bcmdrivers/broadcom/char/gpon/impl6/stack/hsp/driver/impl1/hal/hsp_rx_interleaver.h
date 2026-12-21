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


#ifndef _HSP_RX_INTERLEAVER_AG_H_
#define _HSP_RX_INTERLEAVER_AG_H_

#include "access_macros.h"
#include "bdmf_interface.h"
#ifdef USE_BDMF_SHELL
#include "bdmf_shell.h"
#endif
#include "rdp_common.h"


/**************************************************************************************************/
/* input_polarity: input_polarity - Interleave serdes data input Polarity0 &ndash; No inverse1 -  */
/*                 Inverse                                                                        */
/* psync_max_errors: psync_max_errors - Max errors threshold in PSBD                              */
/* blobk_bypass: block_bypass - Interleaved block bypassMainly for debug purpose in case we want  */
/*               block to be enabled and bypass for debug                                         */
/* bypass_cw_en_src_fsm: bypass_cw_enable_search_fsm - 0 &ndash; Disable bypass search FSM1 &ndas */
/*                       h; enable bypass search FSM                                              */
/* fifo_th: fifo_threshold - Number of 128bit data entries in FIFO, should be aligned with CW siz */
/*          e                                                                                     */
/* cw_size: cw_size - Number of 128bit data in code word                                          */
/* timeout: timeout - Number of cycles from CW match to HUNT de-assertion                         */
/* block_en: block_enable - Interleaved block enable0&ndash; Block disables1- Block enable        */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean input_polarity;
    uint8_t psync_max_errors;
    bdmf_boolean blobk_bypass;
    bdmf_boolean bypass_cw_en_src_fsm;
    uint16_t fifo_th;
    uint16_t cw_size;
    uint8_t timeout;
    bdmf_boolean block_en;
} hsp_rx_interleaver_inter_cfg;

bdmf_error_t ag_drv_hsp_rx_interleaver_inter_cfg_set(const hsp_rx_interleaver_inter_cfg *inter_cfg);
bdmf_error_t ag_drv_hsp_rx_interleaver_inter_cfg_get(hsp_rx_interleaver_inter_cfg *inter_cfg);
bdmf_error_t ag_drv_hsp_rx_interleaver_inter_dbg_get(bdmf_boolean *match_lock, uint8_t *align_ps, uint8_t *align_ps_match);

#ifdef USE_BDMF_SHELL
enum
{
    cli_hsp_rx_interleaver_inter_cfg,
    cli_hsp_rx_interleaver_inter_dbg,
};

int bcm_hsp_rx_interleaver_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms);
bdmfmon_handle_t ag_drv_hsp_rx_interleaver_cli_init(bdmfmon_handle_t driver_dir);
#endif


#endif

