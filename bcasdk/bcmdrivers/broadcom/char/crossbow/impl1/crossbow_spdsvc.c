/*
* <:copyright-BRCM:2025:proprietary:standard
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

/*
*******************************************************************************
* File Name  : crossbow_spdsvc.c
*
* Description: Crossbow Spdsvc TR471 functions.
*
*******************************************************************************
*/

//#define DUMP_DATA

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/skbuff.h>
#include <linux/nbuff.h>
#include <linux/bcm_log.h>
#include <linux/kthread.h>
#include <linux/gbpm.h>
#include "linux/blog_net.h"

#include "bcm_crossbow_spdsvc.h"



#include "crossbow_fw.h"
#include "crossbow_driver.h"
#include "crossbow_socket.h"

#include "crossbow_spdsvc.h"

crossbow_spdsvc_hw_t cb_spdsvc_hw_g ;
static crossbow_gpl_spdsvc_callbacks_t _crossbow_gpl_spdsvc_callbacks_g;

/* Crossbow SPDSVC TR471 Generator thread data elements */
typedef struct {
    struct task_struct             *thread;
    wait_queue_head_t              Wqh;
    atomic_t                       workAvail;
    _crossbow_spdsvc_thread_mode_t mode;
} _crossbow_spdsvc_tr471_gen_thread_t;

static _crossbow_spdsvc_tr471_gen_thread_t _crossbow_spdsvc_tr471_gen_thread_g;

static int  _crossbow_spdsvc_tr471_gen_thread(void *data);
static int  _crossbow_spdsvc_tr471_gen_thread_construct(void);
static void _crossbow_spdsvc_tr471_gen_thread_destruct(void);

static void _crossbow_spdsvc_tr471_update_ref_pkt(crossbow_spdsvc_hw_stream_t *cb_spdsvc_hw_stream_p);

/***************************************************************************
 * Buffer pool functions
 **************************************************************************/


/***************************************************************************
 * crossbow_spdsvc_tr471_update_ref_pkt() 
 * Store & update the new burst info in the ref packet.
 **************************************************************************/
void _crossbow_spdsvc_tr471_update_ref_pkt(crossbow_spdsvc_hw_stream_t *cb_spdsvc_hw_stream_p)
{
    crossbow_spdsvc_ref_pkt_info_t *ref_info_p = &cb_spdsvc_hw_stream_p->ref_pkt;

    ref_info_p->data = cb_spdsvc_hw_stream_p->tx_start_params.packet_ptr;
    ref_info_p->len  = cb_spdsvc_hw_stream_p->tx_start_params.packet_length;

    if (cb_spdsvc_hw_stream_p->tx_start_params.payload_length) {
        ref_info_p->lHdr_offset  = cb_spdsvc_hw_stream_p->tx_start_params.packet_length-cb_spdsvc_hw_stream_p->tx_start_params.payload_length;
    }
    else {
        ref_info_p->lHdr_offset  = cb_spdsvc_hw_stream_p->tx_start_params.packet_length-cb_spdsvc_hw_stream_p->tx_start_params.addon_length;
    }

    ref_info_p->l4_offset  = ref_info_p->lHdr_offset-sizeof(BlogUdpHdr_t);

    return;
}

/***************************************************************************
 * Crossbow SPDSVC TR-471 TX Generator Thread
 **************************************************************************/

static int _crossbow_spdsvc_tr471_gen_thread(void *data)
{
    crossbow_spdsvc_hw_t *cb_spdsvc_hw_p =  (crossbow_spdsvc_hw_t *) data;
    volatile int hw_stream_idx;
    crossbow_spdsvc_hw_stream_t *cb_spdsvc_hw_stream_p;
    int ret = 0;

    while (1)
    {
	/* coverity[double_unlock] - 
	 * Coverity says there could be a problem, but this is a commonly used functionality used throughout the kernel and driver(s) code and
         * is probably correct, so we will not change it.
	 */
        wait_event_interruptible(_crossbow_spdsvc_tr471_gen_thread_g.Wqh,
                                 (atomic_read(&_crossbow_spdsvc_tr471_gen_thread_g.workAvail) || kthread_should_stop()));

        if (kthread_should_stop())
        {
            __logInfo("kthread_should_stop detected on _crossbow_spdsvc_tr471_gen_thread\n");
            break;
        }

        hw_stream_idx = cb_spdsvc_hw_p->active_hw_stream_idx;
        cb_spdsvc_hw_stream_p = &cb_spdsvc_hw_p->cb_spdsvc_hw_stream[hw_stream_idx];

        if (_crossbow_spdsvc_tr471_gen_thread_g.mode == CROSSBOW_SPDSVC_THREAD_MODE_HW_GEN) 
        {
            if (cb_spdsvc_hw_stream_p->state == CROSSBOW_SPDSVC_STATE_TRANSMIT) {
                CROSSBOW_SPDSVC_PROCFS_INC(hw_stream_idx, hw_gen_cnt);
                ret = crossbow_spdsvc_tr471_send_tx_pkts(hw_stream_idx, &cb_spdsvc_hw_g); //return value - ignored for now.
                /* this return value is not useful because the below proceedings will have to be done in both OK/KO cases */
            }
        }
        else {

            CROSSBOW_SPDSVC_PROCFS_INC(hw_stream_idx, error_cnt);
            __logError("CB-TR471Err: invalid generator mode. stream- %d", hw_stream_idx);
        }

        if (cb_spdsvc_hw_stream_p->state != CROSSBOW_SPDSVC_STATE_IDLE)
            cb_spdsvc_hw_stream_p->state = CROSSBOW_SPDSVC_STATE_IDLE;

        _crossbow_spdsvc_tr471_gen_thread_g.mode = CROSSBOW_SPDSVC_THREAD_MODE_INVALID;
        atomic_dec(&_crossbow_spdsvc_tr471_gen_thread_g.workAvail);

        cb_spdsvc_hw_stream_p->tx_count = 0;
        //Assume the tx_complete_cb is initialized. Valid assumption so we can avoid check.
        cb_spdsvc_hw_p->tx_complete_cb ((unsigned long) hw_stream_idx);

    } /* while (1) */

    return 0;
}

/***************************************************************************
 * Crossbow SPDSVC TR-471 User Interface Functions
 **************************************************************************/

static int _crossbow_spdsvc_tr471_gen_thread_construct(void)
{
    memset(&_crossbow_spdsvc_tr471_gen_thread_g, 0, sizeof(_crossbow_spdsvc_tr471_gen_thread_t));

    atomic_set(&_crossbow_spdsvc_tr471_gen_thread_g.workAvail, 0);

    init_waitqueue_head(&_crossbow_spdsvc_tr471_gen_thread_g.Wqh);

    _crossbow_spdsvc_tr471_gen_thread_g.thread = kthread_create(_crossbow_spdsvc_tr471_gen_thread, (void *)&cb_spdsvc_hw_g, "xbow_spdsvc_th");
    if (_crossbow_spdsvc_tr471_gen_thread_g.thread == NULL)
    {
        __logError("Could not kthread_create: _crossbow_spdsvc_tr471_gen_thread");
        return -1;
    }

    _crossbow_spdsvc_tr471_gen_thread_g.mode = CROSSBOW_SPDSVC_THREAD_MODE_INVALID;
    wake_up_process(_crossbow_spdsvc_tr471_gen_thread_g.thread);

    return 0;
}

static void _crossbow_spdsvc_tr471_gen_thread_destruct(void)
{
    if (kthread_stop(_crossbow_spdsvc_tr471_gen_thread_g.thread))
        __logError("Cb-spdsvc Could not kthread_stop\n");
}

int crossbow_spdsvc_construct(void)
{
    int i;
    crossbow_spdsvc_hw_stream_t *cb_spdsvc_hw_stream_p;

    memset (&cb_spdsvc_hw_g, 0, (sizeof(crossbow_spdsvc_hw_t)));

    cb_spdsvc_hw_g.active_hw_stream_idx = CROSSBOW_SPDSVC_DEF_STREAM ;

    cb_spdsvc_hw_stream_p = (crossbow_spdsvc_hw_stream_t *) &cb_spdsvc_hw_g.cb_spdsvc_hw_stream[0];

    for (i=0; i<CROSSBOW_TR471_MAX_NUM_OF_HW_STREAMS; i++) {
        cb_spdsvc_hw_stream_p[i].index = i ;
        cb_spdsvc_hw_stream_p[i].state = CROSSBOW_SPDSVC_STATE_IDLE ;
    }

    /* Crossbow SpdSvc TR471 TX thread - setup */
    _crossbow_spdsvc_tr471_gen_thread_construct();

    return 0;
}

int crossbow_spdsvc_destruct(void)
{
    //int i;
    //crossbow_spdsvc_hw_stream_t *cb_spdsvc_hw_stream_p;

    cb_spdsvc_hw_g.active_hw_stream_idx = CROSSBOW_SPDSVC_DEF_STREAM ;
    /* Crossbow SpdSvc TR471 TX thread - un setup */
    _crossbow_spdsvc_tr471_gen_thread_destruct();

    return 0;
}

int crossbow_spdsvc_tr471_generator_enable(crossbow_spdsvc_tx_start_t *crossbow_tr471_tx_params_p)
{
    int                          hw_stream_idx = crossbow_tr471_tx_params_p->hw_stream_idx;
    crossbow_spdsvc_hw_stream_t  *cb_spdsvc_hw_stream_p = (crossbow_spdsvc_hw_stream_t *) &cb_spdsvc_hw_g.cb_spdsvc_hw_stream[hw_stream_idx];

    /* HW offload can only be started in following state:
    CROSSBOW_SPDSVC_STATE_IDLE = Subsequent burst, when last burst was done i.e. completed (successfully/failure)
    */
    if (cb_spdsvc_hw_stream_p->state != CROSSBOW_SPDSVC_STATE_IDLE)
    {
        __logError("Crossbow:TR471 offload generator (hw_stream_idx = %d) called in invalid state = %d \n", hw_stream_idx, cb_spdsvc_hw_stream_p->state);
        return -1;
    }

    cb_spdsvc_hw_stream_p->state = CROSSBOW_SPDSVC_STATE_TRANSMIT;
    memcpy (&cb_spdsvc_hw_stream_p->tx_start_params, crossbow_tr471_tx_params_p, sizeof (crossbow_spdsvc_tx_start_t));

    /* Setup the ref packet */
    _crossbow_spdsvc_tr471_update_ref_pkt (cb_spdsvc_hw_stream_p);

    cb_spdsvc_hw_g.active_hw_stream_idx = hw_stream_idx;
    _crossbow_spdsvc_tr471_gen_thread_g.mode = CROSSBOW_SPDSVC_THREAD_MODE_HW_GEN;
    atomic_inc(&_crossbow_spdsvc_tr471_gen_thread_g.workAvail);
    wake_up_interruptible(&(_crossbow_spdsvc_tr471_gen_thread_g.Wqh));
    return 0;
}

void crossbow_spdsvc_tr471_cb_set(spdsvc_tr471_burst_cmpl_func_t spdsvc_tr471_burst_cmpl_func,
                                  spdsvc_tr471_buff_alloc_func_t spdsvc_tr471_buff_alloc_func,
                                  spdsvc_tr471_buff_release_func_t spdsvc_tr471_buff_release_func)
{
    cb_spdsvc_hw_g.tx_complete_cb  = spdsvc_tr471_burst_cmpl_func;
    cb_spdsvc_hw_g.buff_alloc_cb   = spdsvc_tr471_buff_alloc_func;
    cb_spdsvc_hw_g.buff_release_cb = spdsvc_tr471_buff_release_func;

    _crossbow_gpl_spdsvc_callbacks_g.buff_release = cb_spdsvc_hw_g.buff_release_cb;
    crossbow_gpl_spdsvc_callbacks_bind(&_crossbow_gpl_spdsvc_callbacks_g);
}

EXPORT_SYMBOL(crossbow_spdsvc_construct);
EXPORT_SYMBOL(crossbow_spdsvc_destruct);
EXPORT_SYMBOL(crossbow_spdsvc_tr471_generator_enable);
EXPORT_SYMBOL(crossbow_spdsvc_tr471_cb_set);
