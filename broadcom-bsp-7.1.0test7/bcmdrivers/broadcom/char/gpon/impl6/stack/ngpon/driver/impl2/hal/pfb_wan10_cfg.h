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


#ifndef _PFB_WAN10_CFG_AG_H_
#define _PFB_WAN10_CFG_AG_H_

#include "access_macros.h"
#include "bcmtypes.h"
#ifdef USE_BDMF_SHELL
#include "bdmf_shell.h"
#endif


/**************************************************************************************************/
/* fifo_en: FIFO_EN - channel enabled is used as qualifier for the configuration. should be set t */
/*          o 0 before writing any configurations.set to 1 enables the channel.ORed with INIT_ADD */
/*          R_EN. see INIT_ADDR_EN for further description                                        */
/* to_val: TIMEOUT_VAL - timeout value (power of 2)Note: value of 0x0 is used to disable timer fe */
/*         ature                                                                                  */
/* my_ch_addr: MY_CH_ADDR - INGRESS FIFO ID                                                       */
/* egr_ch_addr: EGR_CH_ADDR - destination egress BB target address                                */
/* egr_bb_id: EGR_BB_ID - destination PFB BB ID                                                   */
/* wrr_val: WRR_VAL - if arb_scheme == 0x0 then the arbitration is done according the value here. */
/* init_addr_en: INIT_ADDR_EN - Enable initialization according to incoming credit messages from  */
/*               egress side.if set to 0, then channel parameters are taken from MY_TARGET_ADDR,  */
/*               DEST_TARGET_ADDR, TRGT_BB_ID and WIDTH_IF (new in Lotus PFB)if set to 1, then th */
/*               e values of the above are dismissed. Configured by egressFIFO_EN is ORed with IN */
/*               IT_ADDR_EN. if set to 1 then FIFO_EN is set too.if any configuration of ingress  */
/*               FIFO should be modified then set INIT_ADDR_EN and FIFO_EN to 0 before config.Whe */
/*               n config is done set on consecutive write FIFO_EN =1 and INIT_ADDR_EN = 0/1if IN */
/*               G_INIT_ADDR_EN is set 1,  two following fields are hardwiried:1) cfg_egr_my_targ */
/*               et_addr is set to channel index2) cfg_ing_my_target_addr is set to channel index */
/*               and three other following fields are updated via CREDIT message from egress to i */
/*               ngress:3) cfg_ing_trgt_bb_id = target BB_ID programmmed by EGR4) cr_pfb_ing_cr_i */
/*               f_width = client width  programmed by EGR5)  cfg_ing_dest_target_addr = egress F */
/*               IFO ID programmed by EGR                                                         */
/* if_width: IF_WIDTH - Enable different interface widths on ingress client side. Options:0x0: 32 */
/*            bit0x1: 128 bit0x2: 256 bit                                                         */
/* eop_en: EOP_EN - Enable EOP detection in ingress channel                                       */
/* iso_input: ISO_INPUT - Isolate (=ignore) client input (in case of ingress channel: ignore push */
/*             input signal)                                                                      */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean fifo_en;
    uint8_t to_val;
    uint8_t my_ch_addr;
    uint8_t egr_ch_addr;
    uint8_t egr_bb_id;
    uint8_t wrr_val;
    bdmf_boolean init_addr_en;
    uint8_t if_width;
    bdmf_boolean eop_en;
    bdmf_boolean iso_input;
} pfb_wan10_cfg_cfg_ing;


/**************************************************************************************************/
/* fifo_en: FIFO_EN - fifo enable                                                                 */
/* cr_rep_gran: CR_REP_GRANULARITY - credits reply granularity 8B granulariy (power of 2)         */
/* my_ch_addr: MY_CH_ADDR - egress BB target address                                              */
/* ing_ch_addr: ING_CH_ADDR - source ingress BB target address                                    */
/* init_cr: INIT_CR - init credits override 8B granulariy (power of 2). if 0 (default), then the  */
/*          initial credits are derived from FIFO depth:init_credits_to_ingress = FIFO_size_in_by */
/*          tes/8B                                                                                */
/* ing_bb_id: ING_BB_ID - source PFB BB ID                                                        */
/* init_addr_en: INIT_ADDR_EN - if set to 1, then my_target_addr is hardwired to egress fifo sequ */
/*               ential value: [0..7]if set to 0, then my_target_addr is set according to my_targ */
/*               et_addr reg value                                                                */
/* if_width: IF_WIDTH - Enable different interface widths on egress client side. Options:0x0: 32  */
/*           bit0x1: 128 bit0x2: 256 bit                                                          */
/* flush_en: FLUSH_EN - Flush egress FIFO (the assertion of this bit will cause Egress PFB channe */
/*           l to empty its FIFO, while the emptied data will be not pushed to egress client side */
/*           )                                                                                    */
/* iso_input: ISO_INPUT - Isolate (=ignore) client input (in case of egress channel: ignore pop i */
/*            nput signal)                                                                        */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean fifo_en;
    uint8_t cr_rep_gran;
    uint8_t my_ch_addr;
    uint8_t ing_ch_addr;
    uint8_t init_cr;
    uint8_t ing_bb_id;
    bdmf_boolean init_addr_en;
    uint8_t if_width;
    bdmf_boolean flush_en;
    bdmf_boolean iso_input;
} pfb_wan10_cfg_egr;


/**************************************************************************************************/
/* arb_scheme: ARB_SCHEME - Configure the arbitration scheme:0. (Weighted) Round robin (default)1 */
/*             . Strict priority. FIFO with the lower interface number gets the highest priority  */
/* route_addr_overwr_en: ROUTE_ADDR_OVERWR_EN - Enable of override of PFB BB256 route address for */
/*                        any outcoming transaction (data/credit/pwire) from PFB unit on broadbus */
/*                       . In case , the route addr will applied constantly from ROUTE_ADDR_OVERW */
/*                       R_VAL                                                                    */
/* src_bb_id: SRC_BB_ID - Configure source BB_ID of pfb_top, which can be used alternately (upon  */
/*            overiide_en) to wired input of BB_ID                                                */
/* src_bb_id_ovr_en: SRC_BB_ID_OVR_EN - Enable of override of source BB_ID of pfb_top, which can  */
/*                   be used alternately to wired input of BB_ID                                  */
/* flush_pace_timeout: FLUSH_PACE_TIMEOUT - timeout value in power of 2 (in clock cycles) that us */
/*                     ed for pace pop during egress flushNote: value of 0x0 is used to disable t */
/*                     imer feature                                                               */
/* route_addr_overwr_val: ROUTE_ADDR_OVERWR_VAL - If Enabled of override of PFB BB256 route addre */
/*                        ss for any outcoming transaction (data/credit/pwire) from PFB unit on b */
/*                        roadbus. In case , the route addr will applied constantly from this ROU */
/*                        TE_ADDR_OVERWR_VAL[15:0]. Note that formal PFB BB addr is 17-bit, but p */
/*                        ractically only 15bit are in use , so 16bit config are enough           */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean arb_scheme;
    bdmf_boolean route_addr_overwr_en;
    uint8_t src_bb_id;
    bdmf_boolean src_bb_id_ovr_en;
    uint8_t flush_pace_timeout;
    uint16_t route_addr_overwr_val;
} pfb_wan10_cfg_gbl;

bdmf_error_t ag_drv_pfb_wan10_cfg_cfg_ing_set(uint32_t cfg_ing_table, const pfb_wan10_cfg_cfg_ing *cfg_ing);
bdmf_error_t ag_drv_pfb_wan10_cfg_cfg_ing_get(uint32_t cfg_ing_table, pfb_wan10_cfg_cfg_ing *cfg_ing);
bdmf_error_t ag_drv_pfb_wan10_cfg_egr_set(uint32_t cfg_egr_table, const pfb_wan10_cfg_egr *egr);
bdmf_error_t ag_drv_pfb_wan10_cfg_egr_get(uint32_t cfg_egr_table, pfb_wan10_cfg_egr *egr);
bdmf_error_t ag_drv_pfb_wan10_cfg_gbl_set(const pfb_wan10_cfg_gbl *gbl);
bdmf_error_t ag_drv_pfb_wan10_cfg_gbl_get(pfb_wan10_cfg_gbl *gbl);
bdmf_error_t ag_drv_pfb_wan10_cfg_ing_pwire_set(uint32_t ing_pwire_table, uint8_t mask, uint8_t to_val, uint8_t ing_spare_cfg, uint16_t pwire_val);
bdmf_error_t ag_drv_pfb_wan10_cfg_ing_pwire_get(uint32_t ing_pwire_table, uint8_t *mask, uint8_t *to_val, uint8_t *ing_spare_cfg, uint16_t *pwire_val);
bdmf_error_t ag_drv_pfb_wan10_cfg_egr_pwire_set(uint32_t egr_pwire_table, uint8_t mask, uint8_t to_val, uint8_t egr_spare_cfg, uint16_t pwire_val);
bdmf_error_t ag_drv_pfb_wan10_cfg_egr_pwire_get(uint32_t egr_pwire_table, uint8_t *mask, uint8_t *to_val, uint8_t *egr_spare_cfg, uint16_t *pwire_val);
bdmf_error_t ag_drv_pfb_wan10_cfg_ing_eop_mask_set(uint32_t ing_eop_mask_table, uint16_t mask, uint16_t eop_msb_mask);
bdmf_error_t ag_drv_pfb_wan10_cfg_ing_eop_mask_get(uint32_t ing_eop_mask_table, uint16_t *mask, uint16_t *eop_msb_mask);



#endif

