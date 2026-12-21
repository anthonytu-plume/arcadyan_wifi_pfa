/*
  <:copyright-BRCM:2022:proprietary:standard

     Copyright (c) 2022 Broadcom
     All Rights Reserved

   This program is the proprietary software of Broadcom and/or its
   licensors, and may only be used, duplicated, modified or distributed pursuant
   to the terms and conditions of a separate, written license agreement executed
   between you and Broadcom (an "Authorized License").  Except as set forth in
   an Authorized License, Broadcom grants no license (express or implied), right
   to use, or waiver of any kind with respect to the Software, and Broadcom
   expressly reserves all rights in and to the Software and all intellectual
   property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
   NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
   BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

   Except as expressly set forth in the Authorized License,

   1. This program, including its structure, sequence and organization,
      constitutes the valuable trade secrets of Broadcom, and you shall use
      all reasonable efforts to protect the confidentiality thereof, and to
      use this information only in connection with your use of Broadcom
      integrated circuit products.

   2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
      AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
      WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
      RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
      ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
      FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
      COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
      TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
      PERFORMANCE OF THE SOFTWARE.

   3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
      ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
      INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
      WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
      IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
      OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
      SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
      SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
      LIMITED REMEDY.
  :>
*/

/*
*******************************************************************************
* File Name  : spdsvc_crossbow.c
*
* Description: This file contains the Crossbow implementation of the
*              Broadcom Speed Service Driver.
*
*******************************************************************************
*/

#include <linux/netdevice.h>
#include <linux/module.h>
#include <linux/delay.h>
#include <linux/skbuff.h>
#include <linux/nbuff.h>
#include <linux/bcm_log.h>
#include "spdsvc.h"
#include "spdsvc_tr471.h"
#include "bcm_crossbow_spdsvc.h"

int __init spdsvc_hw_construct(void)
{
    int i;

    __print("Speed Service Crossbow Layer Initialized\n");
    crossbow_spdsvc_construct();

    for (i = 0; i < SPDSVC_TR471_MAX_HW_CONN; i++) {
        crossbow_spdsvc_tr471_cb_set((void *)spdsvc_hw_tx_complete_callback, spdsvc_buff_alloc, spdsvc_buff_release);
    }

    return 0;
}

void __exit spdsvc_hw_destruct(void)
{
    int i;

    __print("Speed Service Crossbow Layer UnInitialized\n");
    crossbow_spdsvc_destruct();

    for (i = 0; i < SPDSVC_TR471_MAX_HW_CONN; i++) {
        crossbow_spdsvc_tr471_cb_set((void *) NULL, NULL, NULL);
    }

    return;
}

/* UDP Speedservice functions. Not supported thru Crossbow for now. */
int spdsvc_hw_analyzer_enable(spdsvc_socket_t *socket_p)
{
    __logError("Not supported");
    return 0;
}

int spdsvc_hw_analyzer_disable(void)
{
    __logError("Not supported");
    return 0;
}

int spdsvc_hw_generator_enable(spdsvc_generator_t *generator_p)
{
    __logError("Not supported");
    return 0;
}

int spdsvc_hw_generator_disable(void)
{
    __logError("Not supported");
    return 0;
}

int spdsvc_hw_get_result(spdsvc_result_t *result_p)
{
    int ret=0;

    __logError("Not supported");
    memset(result_p, 0, sizeof(*result_p));

    return ret;
}

/* TR471 functions. Supported by Crossbow */
int spdsvc_hw_tr471_generator_enable(void *param_p)
{
    int ret = 0 ;

    spdsvc_tr471_generator_t *spdsvc_tr471_gen_params = param_p;
    crossbow_spdsvc_tx_start_t crossbow_tr471_tx_params;
    uint8_t hw_stream_idx = TR471_HW_STREAM_IDX(spdsvc_tr471_gen_params->connindex);

    crossbow_tr471_tx_params.total_burst_size       = spdsvc_tr471_gen_params->total_burst_size;
    crossbow_tr471_tx_params.full_length_burst_size = spdsvc_tr471_gen_params->full_length_burst_size;
    crossbow_tr471_tx_params.payload_length         = spdsvc_tr471_gen_params->payload_length;
    crossbow_tr471_tx_params.addon_length           = spdsvc_tr471_gen_params->addon_length;
    crossbow_tr471_tx_params.packet_length          = spdsvc_tr471_gen_params->packet_length;
    crossbow_tr471_tx_params.packet_ptr             = spdsvc_tr471_gen_params->packet_ptr;
    crossbow_tr471_tx_params.is_first_burst         = spdsvc_tr471_gen_params->is_first_burst;
    crossbow_tr471_tx_params.hw_stream_idx          = hw_stream_idx;
    crossbow_tr471_tx_params.is_v6                  = spdsvc_tr471_gen_params->is_v6;;

    ret = crossbow_spdsvc_tr471_generator_enable(&crossbow_tr471_tx_params);
    return(ret);
}

void spdsvc_hw_tx_complete_callback(unsigned long param)
{
    spdsvc_hw_tr471_tx_complete_cb((int)param);
}

int spdsvc_hw_tr471_generator_disable(int connindex)
{
    /* Add Crossbow API to disable generator */
    return 0;
}

int spdsvc_hw_tr471_is_tx_in_progress(int connindex)
{
    return 0;
}

int spdsvc_hw_tr471_analyzer_enable(spdsvc_tuple_t *tuple_p, int connindex)
{
    /* Crossbow support in DS is to pass the data thru GDX for which the SPDSVC
    ** has DS interfacing to receive and process further before forwarding to
    ** UDPST
    **/
    return 0;
}

int spdsvc_hw_tr471_analyzer_disable(int connindex)
{
    int ret = 0;
    return ret;
}

