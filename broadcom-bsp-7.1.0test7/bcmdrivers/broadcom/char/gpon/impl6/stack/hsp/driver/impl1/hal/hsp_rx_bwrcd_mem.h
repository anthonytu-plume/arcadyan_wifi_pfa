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


#ifndef _HSP_RX_BWRCD_MEM_AG_H_
#define _HSP_RX_BWRCD_MEM_AG_H_

#include "access_macros.h"
#include "bdmf_interface.h"
#ifdef USE_BDMF_SHELL
#include "bdmf_shell.h"
#endif
#include "rdp_common.h"


/**************************************************************************************************/
/* sfc_ls: Superframe_LSB - Least significant bits of the superframe counter                      */
/* hec_ok: HEC_correct - HEC received with this allocation record was correct                     */
/* bprofile: Burst_profile - Burst profile                                                        */
/* fwi: Force_wakeup - Force wakeup                                                               */
/* ploamu: PLOAMu - PLOAMu                                                                        */
/* dbru: DBRu - DBRu                                                                              */
/* grantsize: Grant_size - Grant size                                                             */
/**************************************************************************************************/
typedef struct
{
    uint16_t sfc_ls;
    bdmf_boolean hec_ok;
    uint8_t bprofile;
    bdmf_boolean fwi;
    bdmf_boolean ploamu;
    bdmf_boolean dbru;
    uint16_t grantsize;
} hsp_rx_bwrcd_mem_mem_lsb;

bdmf_error_t ag_drv_hsp_rx_bwrcd_mem_mem_msb_get(uint32_t mem_msb_table, uint16_t *starttime, uint16_t *allocid);
bdmf_error_t ag_drv_hsp_rx_bwrcd_mem_mem_lsb_get(uint32_t mem_lsb_table, hsp_rx_bwrcd_mem_mem_lsb *mem_lsb);

#ifdef USE_BDMF_SHELL
enum
{
    cli_hsp_rx_bwrcd_mem_mem_msb,
    cli_hsp_rx_bwrcd_mem_mem_lsb,
};

int bcm_hsp_rx_bwrcd_mem_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms);
bdmfmon_handle_t ag_drv_hsp_rx_bwrcd_mem_cli_init(bdmfmon_handle_t driver_dir);
#endif


#endif

