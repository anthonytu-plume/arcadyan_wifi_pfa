/*
* <:copyright-BRCM:2014:proprietary:standard
*
*    Copyright (c) 2014 Broadcom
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

/*****************************************************************************/
/*                                                                           */
/* Include files                                                             */
/*                                                                           */
/*****************************************************************************/

#include "rdp_subsystem_common.h"
#include "xrdp_autogens.h"
#include "rdp_common.h"
#include "rdp_drv_pfb.h"

bdmf_error_t drv_pfb_ing_egress_set(pfb_id_e pfb_id, int channel, int ing_ch_addr, int ing_bb_id, pfb_width_e pfb_width)
{
    crdp_ing_pfb_cfg_egr pfb_ing_egr;
    pfb_ing_egr.fifo_en = 1;
    pfb_ing_egr.cr_rep_gran = 2;
    pfb_ing_egr.my_ch_addr = channel;
    pfb_ing_egr.ing_ch_addr = ing_ch_addr;
    pfb_ing_egr.init_cr = 0;
    pfb_ing_egr.ing_bb_id = ing_bb_id;
    pfb_ing_egr.init_addr_en = 1;
    pfb_ing_egr.if_width = pfb_width;
    pfb_ing_egr.flush_en = 0;
    pfb_ing_egr.iso_input = 0;
    return ag_drv_crdp_ing_pfb_cfg_egr_set(pfb_id, channel, &pfb_ing_egr);
}

bdmf_error_t drv_pfb_egr_egress_set(pfb_id_e pfb_id, int channel, int ing_ch_addr, int ing_bb_id, pfb_width_e pfb_width)
{
    crdp_egr_pfb_cfg_egr pfb_egr_egr;
    pfb_egr_egr.fifo_en = 1;
    pfb_egr_egr.cr_rep_gran = 2;
    pfb_egr_egr.my_ch_addr = channel;
    pfb_egr_egr.ing_ch_addr = ing_ch_addr;
    pfb_egr_egr.init_cr = 0;
    pfb_egr_egr.ing_bb_id = ing_bb_id;
    pfb_egr_egr.init_addr_en = 1;
    pfb_egr_egr.if_width = pfb_width;
    pfb_egr_egr.flush_en = 0;
    pfb_egr_egr.iso_input = 0;
    return ag_drv_crdp_egr_pfb_cfg_egr_set(pfb_id, channel, &pfb_egr_egr);
}
