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


#ifndef _HSP_RX_INT_AG_H_
#define _HSP_RX_INT_AG_H_

#include "access_macros.h"
#include "bdmf_interface.h"
#ifdef USE_BDMF_SHELL
#include "bdmf_shell.h"
#endif
#include "rdp_common.h"


/**************************************************************************************************/
/* tm_fifo_ovf: tm_fifo_ovf - TM FIFO overflow                                                    */
/* bw_fifo_ovf: bw_fifo_ovf - Access FIFO overflow                                                */
/* aes_fail: aes_fail - aes fail. when there are no available Mic check (AES) machines for Ploam  */
/*           Mic                                                                                  */
/* fwi_state_change: fwi_state_change - Assertion or negation of FWI in received BWMAPs           */
/* lof_state_change: lof_state_change - Acquire or loss of frame synchronization                  */
/* lcdg_state_change: lcdg_state_change - Assertion or negation of loss of XGEM frame delineation */
/*                     signal                                                                     */
/* error_crypto_oflw: error_crypto_oflw - aes fail. when Xgem Crypto machines (AES/CAM/SM4) are n */
/*                    ot avail                                                                    */
/* tod_update: tod_update - An update of the TOD counters occured                                 */
/* bw_dis_tx: bw_dis_tx - Bandwidth allocation to a disabled transmitter                          */
/* inv_key: inv_key - Incoming XGEM with a non-valid key index                                    */
/* bwmap_rec_done: bwmap_rec_done - Bandwidth map recorder done                                   */
/* ponid_inconsist: ponid_inconsist - First PON-ID inconsistency. Note that a new PON-ID value is */
/*                   available for read only after it has stabilized.                             */
/* inv_portid_change: inv_portid_change - Invalid Port-ID between Ethernet fragments              */
/* fec_fatal_error: fec_fatal_error - Fatal error in FEC block (check map)                        */
/* sfc_indication: sfc_indication - Indicates the start of the superframe set at gen.SYNC_SFC_IND */
/* amcc_grant: amcc_grant - Reserved for AMCC grant indication                                    */
/* dwba: dwba - Reserved for DWBA                                                                 */
/* plp_sfifo_not_empty: plp_sfifo_not_empty - plp_sfifo_not_empty                                 */
/* llrcd_done: llrcd_done - llrcd done                                                            */
/* plp_start_ovf: plp_start_ovf - plp start overflow: Ploam Proc can only handle up to 3 Ploams a */
/*                t the same time. when 4th consecutive Ploam is received - this Int is asserted  */
/* plp_sfifo_full: plp_sfifo_full - plp_sfifo_full                                                */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean tm_fifo_ovf;
    bdmf_boolean bw_fifo_ovf;
    bdmf_boolean aes_fail;
    bdmf_boolean fwi_state_change;
    bdmf_boolean lof_state_change;
    bdmf_boolean lcdg_state_change;
    bdmf_boolean error_crypto_oflw;
    bdmf_boolean tod_update;
    bdmf_boolean bw_dis_tx;
    bdmf_boolean inv_key;
    bdmf_boolean bwmap_rec_done;
    bdmf_boolean ponid_inconsist;
    bdmf_boolean inv_portid_change;
    bdmf_boolean fec_fatal_error;
    bdmf_boolean sfc_indication;
    bdmf_boolean amcc_grant;
    uint8_t dwba;
    bdmf_boolean plp_sfifo_not_empty;
    bdmf_boolean llrcd_done;
    bdmf_boolean plp_start_ovf;
    bdmf_boolean plp_sfifo_full;
} hsp_rx_int_isr;


/**************************************************************************************************/
/* tm_fifo_ovf: tm_fifo_ovf - TM FIFO overflow                                                    */
/* bw_fifo_ovf: bw_fifo_ovf - Access FIFO overflow                                                */
/* aes_fail: aes_fail - AES fail to allocate error (no AES machines could be allocated to decrypt */
/*            a fragment)                                                                         */
/* fwi_state_change: fwi_state_change - Assertion or negation of FWI in received BWMAPs           */
/* lof_state_change: lof_state_change - Acquire or loss of frame synchronization                  */
/* lcdg_state_change: lcdg_state_change - Assertion or negation of loss of XGEM frame delineation */
/*                     signal                                                                     */
/* error_crypto_oflw: error_crypto_oflw - aes fail. when Xgem Crypto machines (AES/CAM/SM4) are n */
/*                    ot avail                                                                    */
/* tod_update: tod_update - An update of the TOD counters occured                                 */
/* bw_dis_tx: bw_dis_tx - Bandwidth allocation to a disabled transmitter                          */
/* inv_key: inv_key - Incoming XGEM with a non-valid key index                                    */
/* bwmap_rec_done: bwmap_rec_done - Bandwidth map recorder done                                   */
/* ponid_inconsist: ponid_inconsist - First PON-ID inconsistency                                  */
/* inv_portid_change: inv_portid_change - Invalid Port-ID between Ethernet fragments              */
/* fec_fatal_error: fec_fatal_error - Fatal error in FEC block (check map)                        */
/* sfc_indication: sfc_indication - Indicates the start of the superframe set at gen.SYNC_SFC_IND */
/* amcc_grant: amcc_grant - Reserved for AMCC grant indication                                    */
/* dwba: dwba - Reserved for DWBA                                                                 */
/* plp_sfifo_not_empty: plp_sfifo_not_empty - Reserved for DWBA                                   */
/* llrcd_done: llrcd_done - llrcd done                                                            */
/* plp_start_ovf: plp_start_ovf - plp start overflow                                              */
/* plp_sfifo_full: plp_sfifo_full - plp sfifo full                                                */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean tm_fifo_ovf;
    bdmf_boolean bw_fifo_ovf;
    bdmf_boolean aes_fail;
    bdmf_boolean fwi_state_change;
    bdmf_boolean lof_state_change;
    bdmf_boolean lcdg_state_change;
    bdmf_boolean error_crypto_oflw;
    bdmf_boolean tod_update;
    bdmf_boolean bw_dis_tx;
    bdmf_boolean inv_key;
    bdmf_boolean bwmap_rec_done;
    bdmf_boolean ponid_inconsist;
    bdmf_boolean inv_portid_change;
    bdmf_boolean fec_fatal_error;
    bdmf_boolean sfc_indication;
    bdmf_boolean amcc_grant;
    uint8_t dwba;
    bdmf_boolean plp_sfifo_not_empty;
    bdmf_boolean llrcd_done;
    bdmf_boolean plp_start_ovf;
    bdmf_boolean plp_sfifo_full;
} hsp_rx_int_ism;


/**************************************************************************************************/
/* tm_fifo_ovf_mask: tm_fifo_ovf_mask - TM FIFO overflow mask                                     */
/* bw_fifo_ovf_mask: bw_fifo_ovf_mask - Access FIFO overflow mask                                 */
/* aes_fail_mask: aes_fail_mask - AES fail to allocate error mask                                 */
/* fwi_state_change_mask: fwi_state_change_mask - FWI state change mask                           */
/* lof_state_change_mask: lof_state_change_mask - Acquire or loss of frame synchronization mask   */
/* lcdg_state_change_mask: lcdg_state_change_mask - Assertion or negation of loss of XGEM LCDG ma */
/*                         sk                                                                     */
/* error_crypto_oflw_mask: error_crypto_oflw_mask - error_crypto_oflw mask                        */
/* tod_update_mask: tod_update_mask - TOD counters update mask                                    */
/* bw_dis_tx_mask: bw_dis_tx_mask - Bandwidth allocation to a disabled transmitter mask           */
/* inv_key_mask: inv_key_mask - Incoming XGEM with a non-valid key index mask                     */
/* bwmap_rec_done_mask: bwmap_rec_done_mask - Bandwidth map recorder done mask                    */
/* ponid_inconsist_mask: ponid_inconsist_mask - First PON-ID inconsistency mask                   */
/* inv_portid_change_mask: inv_portid_change_mask - Invalid Port-ID between Ethernet fragments ma */
/*                         sk                                                                     */
/* fec_fatal_error_mask: fec_fatal_error_mask - FEC fatal error mask                              */
/* sfc_indication_mask: sfc_indication_mask - Mask of indication of the start of the superframe s */
/*                      et at gen.SYNC_SFC_IND                                                    */
/* amcc_grant_mask: amcc_grant_mask - Mask of AMCC grant indication                               */
/* dwba_mask: dwba_mask - Reserved for DWBA                                                       */
/* plp_sfifo_not_empty: plp_sfifo_not_empty - plp_sfifo_not_empty                                 */
/* llrcd_done: llrcd_done - llrcd done                                                            */
/* plp_start_ovf: plp_start_ovf - plp start overflow                                              */
/* plp_sfifo_full: plp_sfifo_full - plp_sfifo_full                                                */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean tm_fifo_ovf_mask;
    bdmf_boolean bw_fifo_ovf_mask;
    bdmf_boolean aes_fail_mask;
    bdmf_boolean fwi_state_change_mask;
    bdmf_boolean lof_state_change_mask;
    bdmf_boolean lcdg_state_change_mask;
    bdmf_boolean error_crypto_oflw_mask;
    bdmf_boolean tod_update_mask;
    bdmf_boolean bw_dis_tx_mask;
    bdmf_boolean inv_key_mask;
    bdmf_boolean bwmap_rec_done_mask;
    bdmf_boolean ponid_inconsist_mask;
    bdmf_boolean inv_portid_change_mask;
    bdmf_boolean fec_fatal_error_mask;
    bdmf_boolean sfc_indication_mask;
    bdmf_boolean amcc_grant_mask;
    uint8_t dwba_mask;
    bdmf_boolean plp_sfifo_not_empty;
    bdmf_boolean llrcd_done;
    bdmf_boolean plp_start_ovf;
    bdmf_boolean plp_sfifo_full;
} hsp_rx_int_ier;


/**************************************************************************************************/
/* tm_fifo_ovf_test: tm_fifo_ovf_test - TM FIFO overflow test                                     */
/* bw_fifo_ovf_test: bw_fifo_ovf_test - Access FIFO overflow test                                 */
/* aes_fail_test: aes_fail_test - AES fail to allocate error test                                 */
/* fwi_state_change_test: fwi_state_change_test - FWI state change test                           */
/* lof_state_change_test: lof_state_change_test - Acquire or loss of frame synchronization test   */
/* lcdg_state_change_test: lcdg_state_change_test - Assertion or negation of loss of XGEM LCDG te */
/*                         st                                                                     */
/* error_crypto_oflw_test: error_crypto_oflw_test - error_crypto_oflw test                        */
/* tod_update_test: tod_update_test - TOD counters update test                                    */
/* bw_dis_tx_test: bw_dis_tx_test - Bandwidth allocation to a disabled transmitter test           */
/* inv_key_test: inv_key_test - Incoming XGEM with a non-valid key index test                     */
/* bwmap_rec_done_test: bwmap_rec_done_test - Bandwidth map recorder done test                    */
/* ponid_inconsist_test: ponid_inconsist_test - First PON-ID inconsistency test                   */
/* inv_portid_change_test: inv_portid_change_test - Invalid Port-ID between Ethernet fragments te */
/*                         st                                                                     */
/* fec_fatal_error_test: fec_fatal_error_test - FEC fatal error test                              */
/* sfc_indication_test: sfc_indication_test - Test of indication of the start of the superframe s */
/*                      et at gen.SYNC_SFC_IND                                                    */
/* amcc_grant_test: amcc_grant_test - Test of AMCC grant indication                               */
/* dwba_test: dwba_test - Reserved for DWBA                                                       */
/* plp_sfifo_not_empty: plp_sfifo_not_empty - plp_sfifo_not_empty                                 */
/* llrcd_done: llrcd_done - llrcd done                                                            */
/* plp_start_ovf: plp_start_ovf - plp_start_overflow                                              */
/* plp_sfifo_full: plp_sfifo_full - plp_sfifo_full                                                */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean tm_fifo_ovf_test;
    bdmf_boolean bw_fifo_ovf_test;
    bdmf_boolean aes_fail_test;
    bdmf_boolean fwi_state_change_test;
    bdmf_boolean lof_state_change_test;
    bdmf_boolean lcdg_state_change_test;
    bdmf_boolean error_crypto_oflw_test;
    bdmf_boolean tod_update_test;
    bdmf_boolean bw_dis_tx_test;
    bdmf_boolean inv_key_test;
    bdmf_boolean bwmap_rec_done_test;
    bdmf_boolean ponid_inconsist_test;
    bdmf_boolean inv_portid_change_test;
    bdmf_boolean fec_fatal_error_test;
    bdmf_boolean sfc_indication_test;
    bdmf_boolean amcc_grant_test;
    uint8_t dwba_test;
    bdmf_boolean plp_sfifo_not_empty;
    bdmf_boolean llrcd_done;
    bdmf_boolean plp_start_ovf;
    bdmf_boolean plp_sfifo_full;
} hsp_rx_int_itr;

bdmf_error_t ag_drv_hsp_rx_int_isr_set(const hsp_rx_int_isr *isr);
bdmf_error_t ag_drv_hsp_rx_int_isr_get(hsp_rx_int_isr *isr);
bdmf_error_t ag_drv_hsp_rx_int_ism_get(hsp_rx_int_ism *ism);
bdmf_error_t ag_drv_hsp_rx_int_ier_set(const hsp_rx_int_ier *ier);
bdmf_error_t ag_drv_hsp_rx_int_ier_get(hsp_rx_int_ier *ier);
bdmf_error_t ag_drv_hsp_rx_int_itr_set(const hsp_rx_int_itr *itr);
bdmf_error_t ag_drv_hsp_rx_int_itr_get(hsp_rx_int_itr *itr);

#ifdef USE_BDMF_SHELL
enum
{
    cli_hsp_rx_int_isr,
    cli_hsp_rx_int_ism,
    cli_hsp_rx_int_ier,
    cli_hsp_rx_int_itr,
};

int bcm_hsp_rx_int_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms);
bdmfmon_handle_t ag_drv_hsp_rx_int_cli_init(bdmfmon_handle_t driver_dir);
#endif


#endif

