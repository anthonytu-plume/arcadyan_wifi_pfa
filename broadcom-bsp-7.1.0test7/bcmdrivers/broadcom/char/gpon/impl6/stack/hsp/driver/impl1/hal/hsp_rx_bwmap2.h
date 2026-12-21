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


#ifndef _HSP_RX_BWMAP2_AG_H_
#define _HSP_RX_BWMAP2_AG_H_

#include "access_macros.h"
#include "bdmf_interface.h"
#ifdef USE_BDMF_SHELL
#include "bdmf_shell.h"
#endif
#include "rdp_common.h"


/**************************************************************************************************/
/* a0_int: A0_INT - Interrupt associated with ALLOC_ID 0                                          */
/* a1_int: A1_INT - Interrupt associated with ALLOC_ID 1                                          */
/* a2_int: A2_INT - Interrupt associated with ALLOC_ID 2                                          */
/* a3_int: A3_INT - Interrupt associated with ALLOC_ID 3                                          */
/* a4_int: A4_INT - Interrupt associated with ALLOC_ID 4                                          */
/* a5_int: A5_INT - Interrupt associated with ALLOC_ID 5                                          */
/* a6_int: A6_INT - Interrupt associated with ALLOC_ID 6                                          */
/* a7_int: A7_INT - Interrupt associated with ALLOC_ID 7                                          */
/* a8_int: A8_INT - Interrupt associated with ALLOC_ID 8                                          */
/* a9_int: A9_INT - Interrupt associated with ALLOC_ID 9                                          */
/* a10_int: A10_INT - Interrupt associated with ALLOC_ID 10                                       */
/* a11_int: A11_INT - Interrupt associated with ALLOC_ID 11                                       */
/* a12_int: A12_INT - Interrupt associated with ALLOC_ID 12                                       */
/* a13_int: A13_INT - Interrupt associated with ALLOC_ID 13                                       */
/* a14_int: A14_INT - Interrupt associated with ALLOC_ID 14                                       */
/* a15_int: A15_INT - Interrupt associated with ALLOC_ID 15                                       */
/**************************************************************************************************/
typedef struct
{
    uint8_t a0_int;
    uint8_t a1_int;
    uint8_t a2_int;
    uint8_t a3_int;
    uint8_t a4_int;
    uint8_t a5_int;
    uint8_t a6_int;
    uint8_t a7_int;
    uint8_t a8_int;
    uint8_t a9_int;
    uint8_t a10_int;
    uint8_t a11_int;
    uint8_t a12_int;
    uint8_t a13_int;
    uint8_t a14_int;
    uint8_t a15_int;
} hsp_rx_bwmap2_allocid_int_assoc;

bdmf_error_t ag_drv_hsp_rx_bwmap2_trfc_allocid_set(uint32_t trfc_allocid_table, uint16_t value);
bdmf_error_t ag_drv_hsp_rx_bwmap2_trfc_allocid_get(uint32_t trfc_allocid_table, uint16_t *value);
bdmf_error_t ag_drv_hsp_rx_bwmap2_trfc_allocid_en3_set(uint32_t en);
bdmf_error_t ag_drv_hsp_rx_bwmap2_trfc_allocid_en3_get(uint32_t *en);
bdmf_error_t ag_drv_hsp_rx_bwmap2_trfc_allocid_en4_set(uint32_t en);
bdmf_error_t ag_drv_hsp_rx_bwmap2_trfc_allocid_en4_get(uint32_t *en);
bdmf_error_t ag_drv_hsp_rx_bwmap2_trfc_allocid_en5_set(uint32_t en);
bdmf_error_t ag_drv_hsp_rx_bwmap2_trfc_allocid_en5_get(uint32_t *en);
bdmf_error_t ag_drv_hsp_rx_bwmap2_trfc_allocid_en6_set(uint32_t en);
bdmf_error_t ag_drv_hsp_rx_bwmap2_trfc_allocid_en6_get(uint32_t *en);
bdmf_error_t ag_drv_hsp_rx_bwmap2_allocid_int_assoc_set(uint32_t allocid_int_assoc_table, const hsp_rx_bwmap2_allocid_int_assoc *allocid_int_assoc);
bdmf_error_t ag_drv_hsp_rx_bwmap2_allocid_int_assoc_get(uint32_t allocid_int_assoc_table, hsp_rx_bwmap2_allocid_int_assoc *allocid_int_assoc);
bdmf_error_t ag_drv_hsp_rx_bwmap2_allocid_int_en1_set(uint32_t en);
bdmf_error_t ag_drv_hsp_rx_bwmap2_allocid_int_en1_get(uint32_t *en);
bdmf_error_t ag_drv_hsp_rx_bwmap2_allocid_int_en2_set(uint8_t en);
bdmf_error_t ag_drv_hsp_rx_bwmap2_allocid_int_en2_get(uint8_t *en);
bdmf_error_t ag_drv_hsp_rx_bwmap2_allocid_int_en3_set(uint32_t en);
bdmf_error_t ag_drv_hsp_rx_bwmap2_allocid_int_en3_get(uint32_t *en);
bdmf_error_t ag_drv_hsp_rx_bwmap2_allocid_int_en4_set(uint32_t en);
bdmf_error_t ag_drv_hsp_rx_bwmap2_allocid_int_en4_get(uint32_t *en);
bdmf_error_t ag_drv_hsp_rx_bwmap2_allocid_int_en5_set(uint32_t en);
bdmf_error_t ag_drv_hsp_rx_bwmap2_allocid_int_en5_get(uint32_t *en);
bdmf_error_t ag_drv_hsp_rx_bwmap2_allocid_int_en6_set(uint32_t en);
bdmf_error_t ag_drv_hsp_rx_bwmap2_allocid_int_en6_get(uint32_t *en);
bdmf_error_t ag_drv_hsp_rx_bwmap2_trfc_tcnt_assoc_set(uint32_t trfc_tcnt_assoc_table, uint8_t a0_tnum, uint8_t a1_tnum, uint8_t a2_tnum, uint8_t a3_tnum);
bdmf_error_t ag_drv_hsp_rx_bwmap2_trfc_tcnt_assoc_get(uint32_t trfc_tcnt_assoc_table, uint8_t *a0_tnum, uint8_t *a1_tnum, uint8_t *a2_tnum, uint8_t *a3_tnum);

#ifdef USE_BDMF_SHELL
enum
{
    cli_hsp_rx_bwmap2_trfc_allocid,
    cli_hsp_rx_bwmap2_trfc_allocid_en3,
    cli_hsp_rx_bwmap2_trfc_allocid_en4,
    cli_hsp_rx_bwmap2_trfc_allocid_en5,
    cli_hsp_rx_bwmap2_trfc_allocid_en6,
    cli_hsp_rx_bwmap2_allocid_int_assoc,
    cli_hsp_rx_bwmap2_allocid_int_en1,
    cli_hsp_rx_bwmap2_allocid_int_en2,
    cli_hsp_rx_bwmap2_allocid_int_en3,
    cli_hsp_rx_bwmap2_allocid_int_en4,
    cli_hsp_rx_bwmap2_allocid_int_en5,
    cli_hsp_rx_bwmap2_allocid_int_en6,
    cli_hsp_rx_bwmap2_trfc_tcnt_assoc,
};

int bcm_hsp_rx_bwmap2_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms);
bdmfmon_handle_t ag_drv_hsp_rx_bwmap2_cli_init(bdmfmon_handle_t driver_dir);
#endif


#endif

