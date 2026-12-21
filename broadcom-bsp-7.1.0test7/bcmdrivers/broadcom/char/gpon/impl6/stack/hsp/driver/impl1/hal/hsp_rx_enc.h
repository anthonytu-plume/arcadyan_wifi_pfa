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


#ifndef _HSP_RX_ENC_AG_H_
#define _HSP_RX_ENC_AG_H_

#include "access_macros.h"
#include "bdmf_interface.h"
#ifdef USE_BDMF_SHELL
#include "bdmf_shell.h"
#endif
#include "rdp_common.h"


/**************************************************************************************************/
/* key1_onu1: key1_onu1_valid - Unicast key #1 ONU-ID #1 valid                                    */
/* key2_onu1: key2_onu1_valid - Unicast key #2 ONU-ID #1 valid                                    */
/* key1_onu2: key1_onu2_valid - Unicast key #1 ONU-ID #2 valid                                    */
/* key2_onu2: key2_onu2_valid - Unicast key #2 ONU-ID #2 valid                                    */
/* key1_mcst: key1_mcst_valid - Multicast key #1 valid                                            */
/* key2_mcst: key2_mcst_valid - Multicast key #2 valid                                            */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean key1_onu1;
    bdmf_boolean key2_onu1;
    bdmf_boolean key1_onu2;
    bdmf_boolean key2_onu2;
    bdmf_boolean key1_mcst;
    bdmf_boolean key2_mcst;
} hsp_rx_enc_key_valid;


/**************************************************************************************************/
/* unicast1_key1_type: unicast1_key1_type - AES Type for Unicast1, Key1.AES_128 = 0;AES_256 = 1;S */
/*                     M4 = 2;CAM_128 = 3;CAM_256 = 4;                                            */
/* unicast1_key2_type: unicast1_key2_type - AES Type for Unicast1, Key2.AES_128 = 0;AES_256 = 1;S */
/*                     M4 = 2;CAM_128 = 3;CAM_256 = 4;                                            */
/* unicast2_key1_type: unicast2_key1_type - AES Type for Unicast2, Key1.AES_128 = 0;AES_256 = 1;S */
/*                     M4 = 2;CAM_128 = 3;CAM_256 = 4;                                            */
/* unicast2_key2_type: unicast2_key2_type - AES Type for Unicast2, Key2.AES_128 = 0;AES_256 = 1;S */
/*                     M4 = 2;CAM_128 = 3;CAM_256 = 4;                                            */
/* multicast_key1_type: multicast_key1_type - AES Type for Multicast, Key1.AES_128 = 0;AES_256 =  */
/*                      1;SM4 = 2;CAM_128 = 3;CAM_256 = 4;                                        */
/* multicast_key2_type: multicast_key2_type - AES Type for Multicast, Key2.AES_128 = 0;AES_256 =  */
/*                      1;SM4 = 2;CAM_128 = 3;CAM_256 = 4;                                        */
/**************************************************************************************************/
typedef struct
{
    uint8_t unicast1_key1_type;
    uint8_t unicast1_key2_type;
    uint8_t unicast2_key1_type;
    uint8_t unicast2_key2_type;
    uint8_t multicast_key1_type;
    uint8_t multicast_key2_type;
} hsp_rx_enc_type;

bdmf_error_t ag_drv_hsp_rx_enc_key1_mcst_set(uint32_t key1_mcst_table, uint32_t value);
bdmf_error_t ag_drv_hsp_rx_enc_key1_mcst_get(uint32_t key1_mcst_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_rx_enc_key2_mcst_set(uint32_t key2_mcst_table, uint32_t value);
bdmf_error_t ag_drv_hsp_rx_enc_key2_mcst_get(uint32_t key2_mcst_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_rx_enc_key_valid_set(const hsp_rx_enc_key_valid *key_valid);
bdmf_error_t ag_drv_hsp_rx_enc_key_valid_get(hsp_rx_enc_key_valid *key_valid);
bdmf_error_t ag_drv_hsp_rx_enc_ploam_load_set(bdmf_boolean ploamik_onu1, bdmf_boolean ploamik_onu2, bdmf_boolean ploamik_bcst);
bdmf_error_t ag_drv_hsp_rx_enc_ploam_load_get(bdmf_boolean *ploamik_onu1, bdmf_boolean *ploamik_onu2, bdmf_boolean *ploamik_bcst);
bdmf_error_t ag_drv_hsp_rx_enc_type_set(const hsp_rx_enc_type *type);
bdmf_error_t ag_drv_hsp_rx_enc_type_get(hsp_rx_enc_type *type);
bdmf_error_t ag_drv_hsp_rx_enc_ploamik_onu1_set(uint32_t ploamik_onu1_table, uint32_t value);
bdmf_error_t ag_drv_hsp_rx_enc_ploamik_onu1_get(uint32_t ploamik_onu1_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_rx_enc_ploamik_onu2_set(uint32_t ploamik_onu2_table, uint32_t value);
bdmf_error_t ag_drv_hsp_rx_enc_ploamik_onu2_get(uint32_t ploamik_onu2_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_rx_enc_ploamik_bcst_set(uint32_t ploamik_bcst_table, uint32_t value);
bdmf_error_t ag_drv_hsp_rx_enc_ploamik_bcst_get(uint32_t ploamik_bcst_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu1_0_set(uint32_t value);
bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu1_0_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu1_1_set(uint32_t value);
bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu1_1_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu1_2_set(uint32_t value);
bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu1_2_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu1_3_set(uint32_t value);
bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu1_3_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu2_0_set(uint32_t value);
bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu2_0_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu2_1_set(uint32_t value);
bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu2_1_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu2_2_set(uint32_t value);
bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu2_2_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu2_3_set(uint32_t value);
bdmf_error_t ag_drv_hsp_rx_enc_cmack2_onu2_3_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_rx_enc_cmack2_bcst_0_set(uint32_t value);
bdmf_error_t ag_drv_hsp_rx_enc_cmack2_bcst_0_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_rx_enc_cmack2_bcst_1_set(uint32_t value);
bdmf_error_t ag_drv_hsp_rx_enc_cmack2_bcst_1_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_rx_enc_cmack2_bcst_2_set(uint32_t value);
bdmf_error_t ag_drv_hsp_rx_enc_cmack2_bcst_2_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_rx_enc_cmack2_bcst_3_set(uint32_t value);
bdmf_error_t ag_drv_hsp_rx_enc_cmack2_bcst_3_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_rx_enc_key1_onu1_set(uint32_t key1_onu1_table, uint32_t value);
bdmf_error_t ag_drv_hsp_rx_enc_key1_onu1_get(uint32_t key1_onu1_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_rx_enc_key2_onu1_set(uint32_t key2_onu1_table, uint32_t value);
bdmf_error_t ag_drv_hsp_rx_enc_key2_onu1_get(uint32_t key2_onu1_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_rx_enc_key1_onu2_set(uint32_t key1_onu2_table, uint32_t value);
bdmf_error_t ag_drv_hsp_rx_enc_key1_onu2_get(uint32_t key1_onu2_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_rx_enc_key2_onu2_set(uint32_t key2_onu2_table, uint32_t value);
bdmf_error_t ag_drv_hsp_rx_enc_key2_onu2_get(uint32_t key2_onu2_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_rx_enc_ploamik_lookup_get(uint32_t ploamik_lookup_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_rx_enc_cmack2_lookup_get(uint32_t cmack2_lookup_table, uint32_t *value);

#ifdef USE_BDMF_SHELL
enum
{
    cli_hsp_rx_enc_key1_mcst,
    cli_hsp_rx_enc_key2_mcst,
    cli_hsp_rx_enc_key_valid,
    cli_hsp_rx_enc_ploam_load,
    cli_hsp_rx_enc_type,
    cli_hsp_rx_enc_ploamik_onu1,
    cli_hsp_rx_enc_ploamik_onu2,
    cli_hsp_rx_enc_ploamik_bcst,
    cli_hsp_rx_enc_cmack2_onu1_0,
    cli_hsp_rx_enc_cmack2_onu1_1,
    cli_hsp_rx_enc_cmack2_onu1_2,
    cli_hsp_rx_enc_cmack2_onu1_3,
    cli_hsp_rx_enc_cmack2_onu2_0,
    cli_hsp_rx_enc_cmack2_onu2_1,
    cli_hsp_rx_enc_cmack2_onu2_2,
    cli_hsp_rx_enc_cmack2_onu2_3,
    cli_hsp_rx_enc_cmack2_bcst_0,
    cli_hsp_rx_enc_cmack2_bcst_1,
    cli_hsp_rx_enc_cmack2_bcst_2,
    cli_hsp_rx_enc_cmack2_bcst_3,
    cli_hsp_rx_enc_key1_onu1,
    cli_hsp_rx_enc_key2_onu1,
    cli_hsp_rx_enc_key1_onu2,
    cli_hsp_rx_enc_key2_onu2,
    cli_hsp_rx_enc_ploamik_lookup,
    cli_hsp_rx_enc_cmack2_lookup,
};

int bcm_hsp_rx_enc_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms);
bdmfmon_handle_t ag_drv_hsp_rx_enc_cli_init(bdmfmon_handle_t driver_dir);
#endif


#endif

