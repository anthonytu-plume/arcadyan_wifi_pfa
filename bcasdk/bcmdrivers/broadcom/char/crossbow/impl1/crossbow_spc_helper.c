/*
* <:copyright-BRCM:2026:proprietary:standard
* 
*    Copyright (c) 2026 Broadcom 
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

/*
*******************************************************************************
*
* File Name  : crossbow_spc_helper.c
*
* Description: Crossbow SPC Offload API
*
*******************************************************************************
*/

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/bcm_log.h>
#include <linux/nbuff.h>

#include "crossbow_driver.h"
#include "crossbow_socket.h"
#include "crossbow_dhd.h"

#include "crossbow_fwspc_helper.h"
#include "crossbow_spc.h"

static int crossbow_spc_helper_radio_register_hook(void *void_p)
{
    crossbow_fwspc_radio_cfg_t *cfg_p = void_p;

    if(!cfg_p)
    {
        __logError("FWSPC Register: NULL cfg_p");
        return -1;
    }

    return crossbow_spc_radio_register(cfg_p);
}

static int crossbow_spc_helper_radio_unregister_hook(void *void_p)
{
    uint32_t *radio_idx_p = void_p;

    if(!radio_idx_p)
    {
        __logError("FWSPC Unregister: NULL radio_idx");
        return -1;
    }

    return crossbow_spc_radio_unregister(*radio_idx_p);
}

static int crossbow_spc_helper_txpost_request_hook(void *void_p)
{
    crossbow_fwspc_txpost_req_arg_t *arg_p = void_p;

    if(!arg_p || !arg_p->req)
    {
        __logError("FWSPC TXPOST Request: NULL arg_p");
        return -1;
    }

    return crossbow_spc_tx_post_request(arg_p->radio_idx, arg_p->req);
}

static int crossbow_spc_helper_txpost_response_get_hook(void *void_p)
{
    crossbow_fwspc_txpost_response_get_arg_t *arg_p = void_p;

    if(!arg_p)
    {
        __logError("FWSPC TXPOST Response Get: NULL arg");
        return 0;
    }

    return crossbow_spc_tx_post_response(arg_p->radio_idx,
                                         arg_p->out,
                                         arg_p->max);
}

static int crossbow_spc_helper_txcple_request_hook(void *void_p)
{
    crossbow_fwspc_txcple_req_arg_t *arg_p = void_p;

    if(!arg_p || !arg_p->req)
    {
        __logError("FWSPC TXCPLE Request: NULL arg_p");
        return -1;
    }

    return crossbow_spc_tx_complete_request(arg_p->radio_idx, arg_p->req);
}

static int crossbow_spc_helper_rxcple_request_hook(void *void_p)
{
    crossbow_fwspc_rxcple_req_arg_t *arg_p = void_p;

    if(!arg_p || !arg_p->req)
    {
        __logError("FWSPC RXCPLE Request: NULL arg_p");
        return -1;
    }

    return crossbow_spc_rx_complete_request(arg_p->radio_idx, arg_p->req);
}

static int crossbow_spc_helper_dump_hook(void *void_p)
{
    crossbow_spc_stats_dump_all(NULL);

    return 0;
}

void crossbow_spc_helper_construct(void)
{
    bcmFun_reg(BCM_FUN_ID_CROSSBOW_FWSPC_RADIO_REGISTER, crossbow_spc_helper_radio_register_hook);
    bcmFun_reg(BCM_FUN_ID_CROSSBOW_FWSPC_RADIO_UNREGISTER, crossbow_spc_helper_radio_unregister_hook);
    bcmFun_reg(BCM_FUN_ID_CROSSBOW_FWSPC_TXPOST_REQUEST, crossbow_spc_helper_txpost_request_hook);
    bcmFun_reg(BCM_FUN_ID_CROSSBOW_FWSPC_TXPOST_RESPONSE_GET, crossbow_spc_helper_txpost_response_get_hook);
    bcmFun_reg(BCM_FUN_ID_CROSSBOW_FWSPC_TXCPLE_REQUEST, crossbow_spc_helper_txcple_request_hook);
    bcmFun_reg(BCM_FUN_ID_CROSSBOW_FWSPC_RXCPLE_REQUEST, crossbow_spc_helper_rxcple_request_hook);
    bcmFun_reg(BCM_FUN_ID_CROSSBOW_FWSPC_DUMP, crossbow_spc_helper_dump_hook);

    bcm_print("crossbow_dhd_spc_helper: FWSPC SPC helper construct completed\n");
}
