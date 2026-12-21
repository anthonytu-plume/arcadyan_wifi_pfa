/*
  <:copyright-BRCM:2023:proprietary:standard

  Copyright (c) 2023 Broadcom 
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
*
* File Name  : crossbow_gdx.c
*
* Description: Crossbow GDX Interface
*
*******************************************************************************
*/

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/kthread.h>
#include <linux/slab.h>
#include <linux/nbuff.h>
#include <linux/bcm_log.h>

#include "sysport_rsb.h"
#include "sysport_classifier.h"
#include "archer.h"
#include "archer_driver.h"
#include "crossbow_driver.h"
#include "crossbow_socket.h"
#include "crossbow_gdx.h"
#include "bcm_pktfwd.h"
#include "gdx.h"

#define CROSSBOW_GDX_STATS_UPDATE(_counter)  ((_counter++))
#define CROSSBOW_GDX_SOCKET_BUDGET_FWQ    256
typedef struct {
    crossbow_socket_id_t socket_id;
    /* Stats */
    uint32_t gdx_tx_cnt;
    uint32_t gdx_fwd_cnt;
    uint32_t gdx_miss_cnt;
    int (*miss_handler)(void *argp);
    int (*fwd_prep_handler)(void);
    int (*fwd_handler)(void *argp, uint32_t val32);
    int (*fwd_done_handler)(void);
} crossbow_gdx_t;

static crossbow_gdx_t crossbow_gdx_g;

static int crossbow_gdx_rx_send_hook(void *void_p)
{
    pNBuff_t pNBuff = (pNBuff_t)void_p;
    if (!pNBuff)
        return -1;
    crossbow_socket_receive_lock(crossbow_gdx_g.socket_id);
    if (crossbow_socket_receive(crossbow_gdx_g.socket_id, pNBuff) != 0)
        nbuff_free(pNBuff);
    crossbow_socket_receive_unlock(crossbow_gdx_g.socket_id);
    crossbow_socket_receive_update(crossbow_gdx_g.socket_id);
    CROSSBOW_GDX_STATS_UPDATE(crossbow_gdx_g.gdx_tx_cnt);
    return 0;
}

static void crossbow_gdx_miss_packet(crossbow_socket_id_t socket_id, pNBuff_t pNBuff)
{
   if (crossbow_gdx_g.miss_handler)
   {
       crossbow_gdx_g.miss_handler(pNBuff);
   }
   else
   {
       nbuff_free(pNBuff);
   }
   CROSSBOW_GDX_STATS_UPDATE(crossbow_gdx_g.gdx_miss_cnt);
}

static void crossbow_gdx_miss_done(crossbow_socket_id_t socket_id)
{

}

static void crossbow_gdx_forward_prep(void *arg_p)
{
   if (crossbow_gdx_g.fwd_prep_handler)
   {
       crossbow_gdx_g.fwd_prep_handler();
   }

}

static void crossbow_gdx_forward_packet(void *arg_p, crossbow_fwq_packet_t *packet_p)
{
    pNBuff_t pNBuff;
    uint32_t user_value;

    crossbow_socket_packet_to_nbuff(packet_p, &pNBuff, &user_value);

    if (crossbow_gdx_g.fwd_handler)
    {
        crossbow_gdx_g.fwd_handler(pNBuff, user_value);
    }
    else
    {
        nbuff_free(pNBuff);
    }
    CROSSBOW_GDX_STATS_UPDATE(crossbow_gdx_g.gdx_fwd_cnt);
}

static void crossbow_gdx_forward_done(void *arg_p, int pkt_cnt)
{
   if (crossbow_gdx_g.fwd_done_handler)
   {
       crossbow_gdx_g.fwd_done_handler();
   }

}

/*******************************************************************
 *
 * XBOW<-->GDX Statistics
 *
 *******************************************************************/

void crossbow_gdx_stats(void)
{
   bcm_print("GDX\n");
   bcm_print("\tTX Packets %u, Fwd Packets %u Miss Packets %u\n",crossbow_gdx_g.gdx_tx_cnt,
                                                                crossbow_gdx_g.gdx_fwd_cnt,
                                                                crossbow_gdx_g.gdx_miss_cnt);
}

static int crossbow_gdx_bind_hook(void *void_p)
{
    int ret;
    gdx_acc_bind_arg_t *bind_argp = (gdx_acc_bind_arg_t *)void_p;

    if (!bind_argp)
    {
        __logError("Invalid bind argument (NULL)");
        return -1;
    }

    if (bind_argp->initialized)
    {
        __logError("Already XBow GDX binding done");
        return -1;
    }

    if (!bind_argp->gdx_miss_pkt_handler_cb)
    {
        __logError("Invalid Miss packet handler (NULL)");
        return -1;
    }

    if (!bind_argp->gdx_hit_pkt_handler_cb)
    {
        __logError("Invalid Fwd packet handler (NULL)");
        return -1;
    }

    crossbow_gdx_g.socket_id        = CROSSBOW_SOCKET_ID_GDX;
    crossbow_gdx_g.miss_handler     = bind_argp->gdx_miss_pkt_handler_cb;
    crossbow_gdx_g.fwd_prep_handler      = bind_argp->gdx_fwd_pkt_prep_cb;
    crossbow_gdx_g.fwd_handler      = bind_argp->gdx_hit_pkt_handler_cb;
    crossbow_gdx_g.fwd_done_handler = bind_argp->gdx_fwd_pkt_done_cb;
    bind_argp->gdx_acc_send_pkt     = (HOOKP)crossbow_gdx_rx_send_hook;
    ret = crossbow_socket_attach(crossbow_gdx_g.socket_id,
                                 crossbow_gdx_miss_packet,
                                 crossbow_gdx_miss_done,
                                 crossbow_gdx_forward_prep,
                                 crossbow_gdx_forward_packet,
                                 crossbow_gdx_forward_done,
                                 NULL, CROSSBOW_FWQ_BUFFER_TYPE_NBUFF);
    if (!ret)
    {
        /* Update the budget for FWQ of GDX socket */
        ret = crossbow_socket_budget(crossbow_gdx_g.socket_id, CROSSBOW_GDX_SOCKET_BUDGET_FWQ, 1);
        if (!ret)
        {
            bind_argp->initialized         = 1;
            bcm_print("XBow GDX binding done\n");
        }
    }
    return ret;
}

static int crossbow_gdx_unbind_hook(void *void_p)
{
    int ret;
    gdx_acc_bind_arg_t *bind_argp = (gdx_acc_bind_arg_t *)void_p;

    if (!bind_argp)
    {
        __logError("Invalid bind argument (NULL)");
        return -1;
    }

    ret = crossbow_socket_detach(crossbow_gdx_g.socket_id);

    if (!ret)
    {
        crossbow_gdx_g.socket_id       = 0;
        crossbow_gdx_g.miss_handler    = NULL;
        crossbow_gdx_g.fwd_handler     = NULL;
        bind_argp->gdx_acc_send_pkt    = NULL;
        bind_argp->initialized         = 0;
        bcm_print("XBow GDX unbinding done \n");
    }
    return ret;
}

/*******************************************************************
 *
 * Initialization
 *
 *******************************************************************/

int crossbow_gdx_construct(void)
{
    memset(&crossbow_gdx_g, 0, sizeof(crossbow_gdx_t));

    bcmFun_reg(BCM_FUN_ID_HWACC_GDX_BIND, crossbow_gdx_bind_hook);
    bcmFun_reg(BCM_FUN_ID_HWACC_GDX_UNBIND, crossbow_gdx_unbind_hook);

    bcm_print("Crossbow GDX Interface Initialized\n");

    return 0;
}
