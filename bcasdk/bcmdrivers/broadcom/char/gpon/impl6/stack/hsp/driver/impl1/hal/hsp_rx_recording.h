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


#ifndef _HSP_RX_RECORDING_AG_H_
#define _HSP_RX_RECORDING_AG_H_

#include "access_macros.h"
#include "bdmf_interface.h"
#ifdef USE_BDMF_SHELL
#include "bdmf_shell.h"
#endif
#include "rdp_common.h"


/**************************************************************************************************/
/* done: bwrcd_done - Recording done. The SW may start reading the results.Will be self cleared w */
/*       hen the SW restarts the recording.                                                       */
/* oom: bwrcd_out_of_mem - Not enough memory for a single frame (only when configured to stop at  */
/*      end of frame)                                                                             */
/* empty: bwrcd_empty - Indicates no access was recorded. Used in order to distinguish between em */
/*        pty and full.                                                                           */
/* last_ptr: bwrcd_last_ptr - Points to the last word address which was recorded. Indicates how m */
/*           any entries are valid in the RAM (from 0 to the pointer).This is word (128bits) addr */
/*           ess. Use the following equation to convert to byte address:byte_address_decimal = 16 */
/*            * word_address_decimal + 8Please note:The HW stores up to 2 allocation in the same  */
/*           word address.If number of recorded allocations is an odd number then last word addre */
/*           ss will contain only 1 valid allocation, the non-valid allocation will be zero value */
/*            (64 bit zero).word address 0 :contains allocation number 1 at start offset byte add */
/*           ress 0x0contains allocation number 2 at start offset byte address 0x8word address 1  */
/*           :contains allocation number 3 at start offset byte address 0x10contains allocation n */
/*           umber 4 at start offset byte address 0x18word address 2 :contains allocation number  */
/*           5 at start offset byte address 0x20contains allocation number 6 at start offset byte */
/*            address 0x28...word address 511 :contains allocation number 1023 at start offset by */
/*           te address 0x1FF0contains allocation number 1024 at start offset byte address 0x1FF8 */
/* bwest_done: bwest_done - Indicates that BW estimation is done.The SW may start reading the res */
/*             ults.Will be self cleared when the SW restarts the BW estimation.                  */
/* bwest_gov: bwest_gov - This bit indicates that BW estimation grant size accumulation is overfl */
/*            ow.It is  self clear when SW restart a new BW estimation.                           */
/* hlend_done: hlend_done - Indicates that HLend recording is done.The SW may start reading the r */
/*             esults.Will be self cleared when the SW restarts the recording.                    */
/* hlend_last_ptr: hlend_last_ptr - Points to the last address which was recorded. Indicates how  */
/*                 many entries are valid in the RAM (from 0 to the pointer).                     */
/* hlend_empty: hlend_empty - HLend recorder memory empty indication.When set it indicates that H */
/*              Lend recorder memory is empty.                                                    */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean done;
    bdmf_boolean oom;
    bdmf_boolean empty;
    uint16_t last_ptr;
    bdmf_boolean bwest_done;
    bdmf_boolean bwest_gov;
    bdmf_boolean hlend_done;
    uint8_t hlend_last_ptr;
    bdmf_boolean hlend_empty;
} hsp_rx_recording_status;

bdmf_error_t ag_drv_hsp_rx_recording_trig_set(uint8_t first_trig, uint8_t next_trig, uint16_t trig_delay);
bdmf_error_t ag_drv_hsp_rx_recording_trig_get(uint8_t *first_trig, uint8_t *next_trig, uint16_t *trig_delay);
bdmf_error_t ag_drv_hsp_rx_recording_mem_data_get(uint32_t mem_data_table, uint32_t *data);
bdmf_error_t ag_drv_hsp_rx_recording_cfg_set(bdmf_boolean stop, uint8_t filt, uint16_t spec);
bdmf_error_t ag_drv_hsp_rx_recording_cfg_get(bdmf_boolean *stop, uint8_t *filt, uint16_t *spec);
bdmf_error_t ag_drv_hsp_rx_recording_en_set(bdmf_boolean en, bdmf_boolean bwest_en, bdmf_boolean hlend_en, bdmf_boolean clr_status);
bdmf_error_t ag_drv_hsp_rx_recording_en_get(bdmf_boolean *en, bdmf_boolean *bwest_en, bdmf_boolean *hlend_en, bdmf_boolean *clr_status);
bdmf_error_t ag_drv_hsp_rx_recording_status_get(hsp_rx_recording_status *status);
bdmf_error_t ag_drv_hsp_rx_recording_bwest_cfg_set(uint8_t filt, uint16_t spec, uint8_t nfrm);
bdmf_error_t ag_drv_hsp_rx_recording_bwest_cfg_get(uint8_t *filt, uint16_t *spec, uint8_t *nfrm);
bdmf_error_t ag_drv_hsp_rx_recording_bwest_grantsize_acc_get(uint32_t *value);



#endif

