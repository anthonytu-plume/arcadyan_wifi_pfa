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

#ifndef _HSP_RX_ASSIGN_AG_H_
#define _HSP_RX_ASSIGN_AG_H_

#include "access_macros.h"
#include "bdmf_interface.h"
#ifdef USE_BDMF_SHELL
#include "bdmf_shell.h"
#endif
#include "rdp_common.h"


/**************************************************************************************************/
/* portid: PORTID - Sets the Port-ID for this Flow-ID.This field can be changed only while the fi */
/*         lter is disabled (via the PORTID_EN register).                                         */
/* priority: PRIORITY - Indicates the priority of the flow.This field can be changed only while t */
/*           he filter is disabled (via the PORTID_EN register).                                  */
/* enc_ring: ENC_RING - Sets the encryption keyring to be used. The payload is decrypted using th */
/*           e key indexed by the XGEM header from the selected ring. This field can be changed o */
/*           nly while the filter is disabled (via the PORTID_EN register).                       */
/* crc_en: CRC_EN - Select whether Ethernet CRC calculation is done or not.                       */
/* en: Enable - Select whether the filter is enabled or not. When the filter is disabled, traffic */
/*      is blocked. Configuration changes are allowed only in the disable state. Re-enabling the  */
/*     filter should be done as a separate command.                                               */
/**************************************************************************************************/
typedef struct
{
    uint16_t portid;
    uint8_t priority;
    uint8_t enc_ring;
    bdmf_boolean crc_en;
    bdmf_boolean en;
} hsp_rx_assign_flow;

bdmf_error_t ag_drv_hsp_rx_assign_flow_set(uint32_t flow_table, const hsp_rx_assign_flow *flow);
bdmf_error_t ag_drv_hsp_rx_assign_flow_get(uint32_t flow_table, hsp_rx_assign_flow *flow);
bdmf_error_t ag_drv_hsp_rx_assign_last_flow_set(uint16_t mask);
bdmf_error_t ag_drv_hsp_rx_assign_last_flow_get(uint16_t *mask);

#ifdef USE_BDMF_SHELL
enum
{
    cli_hsp_rx_assign_flow,
    cli_hsp_rx_assign_last_flow,
};

int bcm_hsp_rx_assign_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms);
bdmfmon_handle_t ag_drv_hsp_rx_assign_cli_init(bdmfmon_handle_t driver_dir);
#endif


#endif

