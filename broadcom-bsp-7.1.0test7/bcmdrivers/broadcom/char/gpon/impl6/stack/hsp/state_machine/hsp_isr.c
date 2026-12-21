/*
* <:copyright-BRCM:2024:proprietary:gpon
* 
*    Copyright (c) 2024 Broadcom 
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
/* general */
#include <linux/delay.h>
#include <linux/time.h>
#include <linux/string.h>
#include <linux/interrupt.h>
#include <bcm_ext_timer.h>
#include <bdmf_dev.h>
#include <linux/jiffies.h>

#include "hsp_all.h"
/* driver */
#include "hsp_cfg.h"
#include "hsp_db.h"
#include "pon_pwm_api.h"
#ifdef CONFIG_BCM_GPON_TODD
#include "hsp_tod.h"
#endif
#include "hsp_rx_plp3.h"
#include "aes_cmac.h"

#if defined(USE_LOGGER)
#include "gpon_logger.h"
#endif

#include <wan_drv.h>
#include "bcm_synce_holdover.h"
#include <linux/spinlock.h>

/* hsplock: protects g_hsp_db and serialises all HSP SM dispatch
 * (p_operation_sm / p_key_sm).  Acquirers, and only these:
 *   - hsp_pon_task (process context):        spin_lock_bh()
 *   - hsp_mac_isr tasklet (TASKLET softirq):  spin_lock()
 *   - bdmf_timer callbacks (TIMER softirq):   spin_lock()
 * NEVER acquired from hardirq context - if that ever changes, every
 * spin_lock() above must become spin_lock_irqsave().
 * Must not be held across bdmf_timer_stop() (== timer_delete_sync()) or
 * any m/udelay() path - see bdmf_timer_stop_no_sync() usage in hsp_sm.c.
 */
DEFINE_SPINLOCK(hsplock);

/******************************************************************************/
/*                                                                            */
/* Types and values definitions                                               */
/*                                                                            */
/******************************************************************************/
const uint8_t PLOAM_IK_DEFAULT[]={0X55, 0X55, 0X55, 0X55, 0X55, 0X55, 0X55, 0X55, 0X55, 0X55, 0X55, 0X55, 0X55, 0X55, 0X55, 0X55};


/******************************************************************************/
/*                                                                            */
/* Functions Definitions                                                      */
/*                                                                            */
/******************************************************************************/

void tx_int_handler(void);
PON_ERROR_DTE verify_ds_ploam_packet(HSP_DS_PLOAM * packet_buffer);
void dump_ds_ploam_msg(uint8_t * xi_ploam_ptr);
void handle_rx_interrupt_lof_lcdg(hsp_rx_int_isr * rx_int_isr);
#ifdef AFTER_DEMO_LOTUS_DEV
static void handle_ponid_inconsis_indication(hsp_rx_int_isr *rx_int);
#endif /* AFTER_DEMO_LOTUS_DEV */
void handle_sfc_indication (void);
void _ds_ploam_hanlder(HSP_DS_PLOAM * ploam_ptr, int bypass);
void ds_ploam_hanlder_bypass(HSP_DS_PLOAM * ploam_ptr);

static void rx_int_handler(HSP_DS_PLOAM * ploam_ptr, bdmf_boolean *ploam_valid);

static uint64_t ds_sync_stamp = 0;

static void (*enable_rdpa_gpon_rogue_cb)(struct work_struct *dummy) = NULL;

PON_ERROR_DTE hsp_register_rogue_enable_cb(void (*cb)(struct work_struct *work))
{
    if (cb == NULL)
        return PON_ERROR_INVALID_PARAMETER;
    else
        enable_rdpa_gpon_rogue_cb = cb;
    return PON_NO_ERROR;
}

static void enable_rdpa_gpon_rogue(struct work_struct *dummy);

static struct rogue_onu_enable_work g_rogue_onu_work = {
    .work = __WORK_INITIALIZER(g_rogue_onu_work.work, enable_rdpa_gpon_rogue)
};

static void enable_rdpa_gpon_rogue(struct work_struct *dummy)
{
    if (enable_rdpa_gpon_rogue_cb != NULL)
        enable_rdpa_gpon_rogue_cb(dummy);
    else
        p_log(ge_onu_logger.sections.isr.debug.general_id, "invoked while enable_rdpa_gpon_rogue_cb==NULL");
}

static void schedule_rogue_onu_work(bool enable)
{
    g_rogue_onu_work.enable = enable;
    schedule_work(&g_rogue_onu_work.work);
}



/******************************************************************************/
/*                                                                            */
/* Description:                                                               */
/*                                                                            */
/*   This function is the interrupt service routine(ISR) for the XGPON ONU    */
/*                                                                            */
/******************************************************************************/
PON_ERROR_DTE hsp_mac_isr(void * xi_ploam_message_ptr __attribute__ ((unused)), PON_INTERRUPTS_MASK_DTE xi_interrupt_vector)
{
    uint32_t            error_code;
    HSP_DS_PLOAM        ploam_ptr;
    bdmf_boolean        ploam_valid = BDMF_FALSE;

    /*
    p_log(ge_onu_logger.sections.isr.debug.general_id, "\n===> hsp_mac_isr_tasklet() Stack is in %d state<===\n", g_software_state);
    */
    /* Check software state */
    if (g_software_state == HSP_SOFTWARE_STATE_UNINITIALIZED)
    {
        p_log(ge_onu_logger.sections.isr.debug.general_id, "Tasklet: the stack is not initialized");
        /* Return from the tasklet */
        goto clean_up_tasklet;
    }

    spin_lock(&hsplock);
    if (xi_interrupt_vector.rxpon_interrupt == BDMF_TRUE)
    {
        rx_int_handler(&ploam_ptr, &ploam_valid);
    }

    if (xi_interrupt_vector.txpon_interrupt == BDMF_TRUE)
    {
        tx_int_handler();
    }

    if (ploam_valid == BDMF_TRUE)
    {
        ds_ploam_hanlder(&ploam_ptr);
    }

    spin_unlock(&hsplock);
clean_up_tasklet:
    error_code = 0;

    return PON_NO_ERROR;
}

static void read_ds_ploam(HSP_DS_PLOAM *ploam_ptr)
{
    uint16_t idx;
    uint32_t ploam[16], *ptr = ploam;
    const hsp_rx_int_isr rx_isr = { .plp_sfifo_not_empty = 1 };

    for (idx = 0; idx < 4; idx++)
    {
        ag_drv_hsp_rx_plp3_plp_dout_0_get(ptr);
        *ptr = ntohl(*ptr);
        ptr++;
        ag_drv_hsp_rx_plp3_plp_dout_1_get(ptr);
        *ptr = ntohl(*ptr);
        ptr++;
        ag_drv_hsp_rx_plp3_plp_dout_2_get(ptr);
        *ptr = ntohl(*ptr);
        ptr++;
        ag_drv_hsp_rx_plp3_plp_dout_3_get(ptr);
        *ptr = ntohl(*ptr);
        ptr++;

    }

    ag_drv_hsp_rx_int_isr_set(&rx_isr);

    /* Skip header */
    memcpy(ploam_ptr, &ploam[2], sizeof(HSP_DS_PLOAM));
}

static void rx_int_handler(HSP_DS_PLOAM * ploam_ptr, bdmf_boolean *ploam_valid)
{
    PON_ERROR_DTE  device_error ;
    hsp_rx_int_isr rx_int;
    uint8_t        iter;

    /* Clear the interrupts status of those interrupts that we are */
    /* about to take care of. In that way we would know if another */
    /* interrupt occurred while we took care of a previous         */
    /* interrupt from the same type                                */
    device_error = ag_drv_hsp_rx_int_isr_get(&rx_int);   
    if (device_error != PON_NO_ERROR)
    {
        /* Report the SW error */
        p_log(ge_onu_logger.sections.isr.debug.general_id, "Failed to read Rx ISR");
        /* Return from the tasklet */
        return;
    }

    device_error = ag_drv_hsp_rx_int_isr_set(&rx_int);
    if (device_error != PON_NO_ERROR)
    {
        /* Report the SW error */
        p_log(ge_onu_logger.sections.isr.debug.general_id, "Failed to clean Rx interrupts");
        /* Return from the tasklet */
        return;
    }

    for (iter = 0; iter < sizeof(hsp_rx_int_isr); iter++)
        *((uint8_t*)&rx_int+iter) &= *((uint8_t*)&(g_hsp_db.rx_ier_vector)+iter);

    /* Check the interrupt source and activate corresponding mechanism */

    if (rx_int.tm_fifo_ovf)
    {
        p_log(ge_onu_logger.sections.isr.debug.general_id, "TM FIFO overflow interrupt");
    }

    if (rx_int.bw_fifo_ovf)
    {
        p_log(ge_onu_logger.sections.isr.debug.general_id, "Access FIFO overflow interrupt");
    }

    if (rx_int.aes_fail)
    {
        p_log(ge_onu_logger.sections.isr.debug.general_id, "No AES machines could be allocated to decrypt a fragment interrupt");
    }

    if (rx_int.error_crypto_oflw)
    {
        p_log(ge_onu_logger.sections.isr.debug.general_id, "Xgem Crypto machines (AES/CAM/SM4) are not availale");
    }

#ifdef CONFIG_BCM_GPON_TODD
    if (rx_int.tod_update)
    {
        p_log(ge_onu_logger.sections.isr.debug.rx_event_id, "ToD update interrupt");
        tod_handle_tod_update_interrupt();
    }
#endif 

    if (rx_int.bw_dis_tx)
    {
        p_log(ge_onu_logger.sections.isr.debug.general_id, "Bandwidth allocation to a disabled transmitter interrupt");
    }

    if (rx_int.inv_key)
    {
        p_log(ge_onu_logger.sections.isr.debug.general_id, "Incoming XGEM with a non-valid key index interrupt");
    }

    if (rx_int.bwmap_rec_done)
    {
        p_log(ge_onu_logger.sections.isr.debug.general_id, "Bandwidth map recorder done interrupt");
    }

    if (rx_int.bwmap_rec_done)
    {
        p_log(ge_onu_logger.sections.isr.debug.general_id, "Bandwidth map recorder done interrupt");
    }

#ifdef AFTER_DEMO_LOTUS_DEV
    if (rx_int.ponid_inconsist && ((jiffies - ds_sync_stamp) > msecs_to_jiffies(5000)))
    {
        handle_ponid_inconsis_indication(&rx_int);
    }
#endif /* AFTER_DEMO_LOTUS_DEV */
    if (rx_int.lof_state_change || rx_int.lcdg_state_change || rx_int.fwi_state_change)
    {
        handle_rx_interrupt_lof_lcdg(&rx_int);
    }

    if (rx_int.inv_portid_change)
    {
        p_log(ge_onu_logger.sections.isr.debug.general_id, "Invalid Port-ID between Ethernet fragments interrupt");
    }

    if (rx_int.fec_fatal_error)
    {
        p_log(ge_onu_logger.sections.isr.debug.general_id, "Fatal error in FEC block(check map) interrupt");
    }

    if (rx_int.sfc_indication)
    {
        p_log(ge_onu_logger.sections.isr.debug.general_id, "Indicates the start of the superframe set at gen. interrupt");
        handle_sfc_indication () ;
    }

    if (rx_int.amcc_grant)
    {
        p_log(ge_onu_logger.sections.isr.debug.general_id, "Reserved for AMCC grant indication interrupt");
    }

    if (rx_int.plp_sfifo_not_empty)
    {
        p_log(ge_onu_logger.sections.isr.debug.general_id, "Indicates DS PLOAM interrupt");
        read_ds_ploam(ploam_ptr);
        *ploam_valid = BDMF_TRUE;
    }

    if (rx_int.plp_sfifo_full)
    {
        p_log(ge_onu_logger.sections.isr.debug.general_id, "Indicates DS PLOAM interrupt sfifo_full");
    }

    if (rx_int.plp_start_ovf)
    {
        p_log(ge_onu_logger.sections.isr.debug.general_id, "Indicates DS PLOAM interrupt start_ovf");
    }
}

void tx_int_handler(void)
{
    PON_ERROR_DTE        device_error, hsp_error ;
    hsp_tx_int_isr1    tx_int;
    uint8_t              iter;

    HSP_ROGUE_INDICATION_PARAMS rogue_param; 

    device_error = ag_drv_hsp_tx_int_isr1_get(&tx_int);
    if (device_error != PON_NO_ERROR)
    {
        p_log(ge_onu_logger.sections.isr.debug.general_id, "Failed to read Tx interrupts");
        return;
    }

    device_error = ag_drv_hsp_tx_int_isr1_set(&tx_int);
    if (device_error != PON_NO_ERROR)
    {
        p_log(ge_onu_logger.sections.isr.debug.general_id, "Failed to clean Tx interrupts");
        return;
    }

    for (iter = 0; iter < sizeof(hsp_tx_int_isr1); iter++)
        *((uint8_t*)&tx_int+iter) &= *((uint8_t*)&g_hsp_db.tx_ier_vector+iter); 

    /*
     * Shut all DBRx interrupts reported in ISR0
     */
    device_error = ag_drv_hsp_tx_int_isr0_set(&(hsp_tx_int_isr0){ 
                                                 .tx_tcont_0_dbr  = BDMF_TRUE,
                                                 .tx_tcont_1_dbr  = BDMF_TRUE,
                                                 .tx_tcont_2_dbr  = BDMF_TRUE,
                                                 .tx_tcont_3_dbr  = BDMF_TRUE,
                                                 .tx_tcont_4_dbr  = BDMF_TRUE,
                                                 .tx_tcont_5_dbr  = BDMF_TRUE,
                                                 .tx_tcont_6_dbr  = BDMF_TRUE,
                                                 .tx_tcont_7_dbr  = BDMF_TRUE,
                                                 .tx_tcont_8_dbr  = BDMF_TRUE,
                                                 .tx_tcont_9_dbr  = BDMF_TRUE,
                                                 .tx_tcont_10_dbr = BDMF_TRUE,
                                                 .tx_tcont_11_dbr = BDMF_TRUE,
                                                 .tx_tcont_12_dbr = BDMF_TRUE,
                                                 .tx_tcont_13_dbr = BDMF_TRUE,
                                                 .tx_tcont_14_dbr = BDMF_TRUE,
                                                 .tx_tcont_15_dbr = BDMF_TRUE,
                                                 .tx_tcont_16_dbr = BDMF_TRUE,
                                                 .tx_tcont_17_dbr = BDMF_TRUE,
                                                 .tx_tcont_18_dbr = BDMF_TRUE,
                                                 .tx_tcont_19_dbr = BDMF_TRUE,
                                                 .tx_tcont_20_dbr = BDMF_TRUE,
                                                 .tx_tcont_21_dbr = BDMF_TRUE,
                                                 .tx_tcont_22_dbr = BDMF_TRUE,
                                                 .tx_tcont_23_dbr = BDMF_TRUE,
                                                 .tx_tcont_24_dbr = BDMF_TRUE,
                                                 .tx_tcont_25_dbr = BDMF_TRUE,
                                                 .tx_tcont_26_dbr = BDMF_TRUE,
                                                 .tx_tcont_27_dbr = BDMF_TRUE,
                                                 .tx_tcont_28_dbr = BDMF_TRUE,
                                                 .tx_tcont_29_dbr = BDMF_TRUE,
                                                 .tx_tcont_30_dbr = BDMF_TRUE,
                                                 .tx_tcont_31_dbr = BDMF_TRUE,});
    if (device_error != PON_NO_ERROR)
    {
        p_log(ge_onu_logger.sections.isr.debug.general_id, "Failed to clean Tx interrupts (ISR0)");
        return;
    }

    /* Tx PLOAM FIFO 0 */
    if (tx_int.tx_plm_0)
    {
        p_log(ge_onu_logger.sections.isr.debug.general_id, "TX PLOAM FIFO 0 interrupt");
        /* Move PLOAM which waits at the SW buffer head to HW buffer */
        fetch_us_ploam();
    }

    if (tx_int.tx_plm_1)
    {
        p_log(ge_onu_logger.sections.isr.debug.general_id, "TX PLOAM buffer 1 interrupt");
    }

    if (tx_int.tx_plm_2)
    {
        p_log(ge_onu_logger.sections.isr.debug.general_id, "TX PLOAM buffer 2 interrupt");
    }

    if (tx_int.fe_data_overun)
    {
        p_log(ge_onu_logger.sections.isr.debug.general_id, "An overrun occurred in the data forntend buffer interrupt");
    }

    if (tx_int.pd_underun)
    {
        p_log(ge_onu_logger.sections.isr.debug.general_id, "A Packet Descriptor underrun occurred interrupt");
    }

    if (tx_int.pd_overun)
    {
        p_log(ge_onu_logger.sections.isr.debug.general_id, "A Packet Descriptor overrun occurred interrupt");
    }

    if (tx_int.af_err)
    {
        p_log(ge_onu_logger.sections.isr.debug.general_id, "Access FIFO error interrupt");
    }
    if (tx_int.rog_dif)
    {
        p_log(ge_onu_logger.sections.isr.debug.general_id, "Rogue ONU detected - Difference between generated TXEN and examined TXEN for longer than expected interrupt");

        g_gen_counters.rogue_onu_counter++;
        rogue_param.rogue_state = BDMF_TRUE;
        rogue_param.rogue_type = TX_MONITOR_ROGUE_MODE ;

        hsp_error = send_message_to_pon_task (PON_EVENT_USER_INDICATION, PON_INDICATION_ROGUE_ONU, rogue_param);

        if ( hsp_error != BDMF_ERR_OK )
        {
            /* Log */
            p_log (ge_onu_logger.sections.isr.debug.general_id, "Unable to send user indication: error %d !", hsp_error);
        }

        /* clear rogue interrupt */
        hsp_cfg_rogue_onu_interrupts (ROGUE_ONU_TX_INT_CLEAR, 1, 0);

        /* disable the rogue interrupt */
        hsp_cfg_rogue_onu_interrupts (ROGUE_ONU_TX_INT_MASK, 1, 0);

        schedule_rogue_onu_work(FALSE);

        /* Log */
        p_log ( ge_onu_logger.sections.isr.debug.tx_event_id, "Gpon TX: rogue_onu interrupt !!!" ) ;
    }

    if (tx_int.rog_len)
    {
        p_log(ge_onu_logger.sections.isr.debug.general_id, "Rogue ONU detected - transmission longer than predefined time window error interrupt");

        g_gen_counters.rogue_onu_counter++;
        rogue_param.rogue_state = BDMF_TRUE;
        rogue_param.rogue_type = TX_FAULT_ROGUE_MODE;

        hsp_error = send_message_to_pon_task (PON_EVENT_USER_INDICATION, PON_INDICATION_ROGUE_ONU, rogue_param);

        if ( hsp_error != BDMF_ERR_OK )
        {
            /* Log */
            p_log (ge_onu_logger.sections.isr.debug.general_id, "Unable to send user indication: error %d !", hsp_error);
        }

        /* clear rogue interrupt */
        hsp_cfg_rogue_onu_interrupts (ROGUE_ONU_TX_INT_CLEAR, 0, 1);

        /* disable the rogue interrupt*/
        hsp_cfg_rogue_onu_interrupts (ROGUE_ONU_TX_INT_MASK, 0, 1);

        schedule_rogue_onu_work(FALSE);

        /* Log */
        p_log ( ge_onu_logger.sections.isr.debug.tx_event_id, "Gpon TX: rogue_onu interrupt !!!" ) ;
    }
}

void handle_rx_interrupt_lof_lcdg(hsp_rx_int_isr * rx_int_isr)
{
    PON_ERROR_DTE                  device_error;
    bdmf_boolean                   frame_sync_state;        
    bdmf_boolean                   xgem_sync_state;         
    bdmf_boolean                   ponid_consist_state;     
    bdmf_boolean                   fwi_state; 
    OPERATION_SM_PARAMS            operation_sm_params;
    PON_OAM_ALARM_STATUS_DTE       alarm_status ;

    /* Check LOF & LCDG */
    device_error = ag_drv_hsp_rx_gen_rcvrstat_get(&frame_sync_state, &xgem_sync_state, &ponid_consist_state, &fwi_state);
    if (device_error != PON_NO_ERROR)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to get receiver_status due to:Driver error %d !", device_error);
    }

    if (rx_int_isr->lof_state_change)
    {
        /* Set the Operation SM according to HW */
        operation_sm_params.lods_state = frame_sync_state ? BDMF_FALSE : BDMF_TRUE;

        p_log ( ge_onu_logger.sections.isr.debug.rx_event_id, "pon LOF state change interrupt - LOF alarm %s", (operation_sm_params.lods_state)? "ON" : "Cleared");

        /* If LOF occurs while in operation state, consider it always as loss of frame on */
        if (operation_sm_params.lods_state)
        {
            /* LODS alarm set */
            synce_holdover_wan_linkdown_atomic_handler();
            p_operation_sm(OPERATION_EVENT_DETECT_LODS, &operation_sm_params);
        }
        else
        {
            /* LODS cleared */
            ds_sync_stamp = jiffies;
            //y0el: check if we need first condition TBR???
            if (/*(g_hsp_db.rx_params.rx_mac_mode != NGPON_MODE_NGPON2_10G) || (g_hsp_db.tx_params.tx_line_rate != NGPON_US_LINE_RATE_10G)
                ||*/ (g_hsp_db.link_params.operation_sm.activation_state == OPERATION_STATE_O6)
                || (g_hsp_db.link_params.operation_sm.activation_state == OPERATION_STATE_O8)
                || (g_hsp_db.link_params.operation_sm.activation_state == OPERATION_STATE_O9)
#ifndef PLL_PPM_ADJ
                || TRUE
#endif
               )
            {
                synce_holdover_wan_linkup_atomic_handler();
                p_operation_sm(OPERATION_EVENT_DS_FRAME_SYNC, &operation_sm_params);
            }
            else
            {
                const hsp_rx_int_isr rx_isr = { .lof_state_change = 1, .lcdg_state_change = 1 };

                // pll_ppm_adj_FracN_10G(NGPON_10_10, 10, FALSE);

                /* ignore rx interrupt requests that happened in the udelays or due to the pll_ppm adj */
                if (ag_drv_hsp_rx_int_isr_set(&rx_isr) != PON_NO_ERROR)
                {
                    p_log ( ge_onu_logger.sections.isr.debug.rx_event_id, "ag_drv_hsp_rx_int_isr_set() failed");
                }

                /* Check LOF again e.g. b/c noise in mechanical reconnect */
                device_error = ag_drv_hsp_rx_gen_rcvrstat_get(&frame_sync_state, &xgem_sync_state, &ponid_consist_state, &fwi_state);
                if (device_error != PON_NO_ERROR)
                {
                    p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to get receiver_status due to:Driver error %d !", device_error);
                }
                operation_sm_params.lods_state = !frame_sync_state;
                if (operation_sm_params.lods_state)
                {
                    p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, "disconnected while connecting...");
                    p_operation_sm(OPERATION_EVENT_DETECT_LODS, &operation_sm_params);
                }
                else
                {
                    synce_holdover_wan_linkup_atomic_handler();
                    p_operation_sm(OPERATION_EVENT_DS_FRAME_SYNC, &operation_sm_params);
                }
            }
        }
        pon_serdes_lof_fixup_irq(operation_sm_params.lods_state);
    }
    if (rx_int_isr->lcdg_state_change)
    {
        alarm_status = (xgem_sync_state == BDMF_TRUE) ? CE_OAM_ALARM_STATUS_OFF : CE_OAM_ALARM_STATUS_ON;
        send_message_to_pon_task(PON_EVENT_OAM, PON_INDICATION_LCDG , alarm_status);
    }

    if (rx_int_isr->fwi_state_change)
    {
        api_pwm_handle_fwi(fwi_state);
    }
}

#ifdef AFTER_DEMO_LOTUS_DEV
static void handle_ponid_inconsis_indication(hsp_rx_int_isr *rx_int)
{
    uint32_t        before_ds_fec, stable_ds_fec, after_ds_fec, before_rx_hw_pon_id, stable_rx_hw_pon_id, after_rx_hw_pon_id, consist_wait = 8, rc, i;
    bdmf_boolean    frame_sync_state, xgem_sync_state, ponid_consist_state, fwi_state; 
    uint8_t         sync_loss_thr, sync_acq_thr, ponid_acq_thr, ext_sync_holdover;

    if ((rc = ag_drv_hsp_rx_gen_sync_cfg_get(&sync_loss_thr, &sync_acq_thr, &ponid_acq_thr, &ext_sync_holdover))) {
        p_log(ge_onu_logger.sections.isr.debug.general_id, "ag_drv_hsp_rx_gen_sync_cfg_get failed, rc=%d", rc);
    }
    consist_wait = 3 + 1 + ponid_acq_thr; /* 3 more just in case */

    before_rx_hw_pon_id = hsp_get_pon_id_fec(&before_ds_fec);
    /* wait for sync and then check if ds_fec changed */
    for (i = 0, ponid_consist_state = BDMF_FALSE; i < consist_wait && !ponid_consist_state; i++) {
        udelay(125);
        (void)ag_drv_hsp_rx_gen_rcvrstat_get(&frame_sync_state, &xgem_sync_state, &ponid_consist_state, &fwi_state);
    }

    if (unlikely(!ponid_consist_state)) {
        p_log(ge_onu_logger.sections.isr.debug.general_id, "ponid not consistent after %dus!", consist_wait * 125);
        /* likely disconnected, lof and lcdg pending, let them be handled now or next rx_int_handler */
    }
    else {
        stable_rx_hw_pon_id = hsp_get_pon_id_fec(&stable_ds_fec);
        if (stable_ds_fec != g_hsp_db.link_params.ds_fec) {
            hsp_pause_rx(); /* disable-enable RX to forget ds_fec toggle headache */
            after_rx_hw_pon_id = hsp_get_pon_id_fec(&after_ds_fec);
            if (unlikely(g_hsp_db.link_params.ds_fec != before_ds_fec)) {
                p_log(ge_onu_logger.sections.isr.debug.general_id, "g_hsp_db.link_params.ds_fec(%s) != before_ds_fec ds_fec(%s) !!!",
                    g_hsp_db.link_params.ds_fec? "enabled" : "disabled",
                    before_ds_fec ? "enabled" : "disabled");
            }
            g_hsp_db.link_params.ds_fec = after_ds_fec;
            rx_int->lof_state_change = rx_int->lcdg_state_change = BDMF_FALSE;
        } else {            /* probably TOL changed */
            after_rx_hw_pon_id = hsp_get_pon_id_fec(&after_ds_fec);
        }
        p_log(ge_onu_logger.sections.isr.debug.general_id, "ds_fec change done!  ds_fec before=%s, stable=%s, after=%s;  ponid before=%08x, stable=%08x, after=%08x; state=%s",
            before_ds_fec? "enabled" : "disabled",
            stable_ds_fec ? "enabled" : "disabled",
            after_ds_fec ? "enabled" : "disabled",
            before_rx_hw_pon_id, stable_rx_hw_pon_id, after_rx_hw_pon_id,
            p_get_operation_state_name(g_hsp_db.link_params.operation_sm.activation_state));
    }
}
#endif /* AFTER_DEMO_LOTUS_DEV */
void handle_sfc_indication ()
{
    OPERATION_SM_PARAMS            operation_sm_params;
    
    /*
     *  Tuning_Control handling - SFC match
     */
    g_hsp_db.rx_ier_vector.sfc_indication_mask = BDMF_FALSE ;

    if (g_hsp_db.link_params.sub_sm_state == o5_2_pending_sub_state)  /* handle SFC_MATCH only when Activation SM 
                                                                           is in 'pending for tuning' state */
    {
        p_operation_sm( OPERATION_EVENT_SFC_MATCH, &operation_sm_params);
    }
}


void _ds_ploam_hanlder(HSP_DS_PLOAM * ploam_ptr, int bypass)
{
    OPERATION_SM_PARAMS  operation_sm_params;
    HSP_DS_PLOAM tmp_ploam_p;
    PON_ERROR_DTE  stack_error;

    memcpy(&tmp_ploam_p, ploam_ptr, sizeof(HSP_DS_PLOAM));

    dump_ds_ploam_msg((uint8_t *)(&tmp_ploam_p));
    g_pon_ploam_pm_counters.rx_ploam_total ++;

    /* Check ploam MIC and other */
    stack_error = verify_ds_ploam_packet(&tmp_ploam_p);
    if (!bypass && stack_error != PON_NO_ERROR)
        return;

    tmp_ploam_p.onu_id = ntohs(tmp_ploam_p.onu_id);
    operation_sm_params.ploam_message_ptr = &tmp_ploam_p;

    switch (ploam_ptr->message_id)
    {
        case DS_BURST_PROFILE_MESSAGE_ID:
        {
            g_pon_ploam_pm_counters.rx_ploam_profiles ++;
            p_operation_sm(OPERATION_EVENT_BURST_PROFILE_PLOAM, & operation_sm_params);
            break;
        }
        case DS_ASSIGN_ONU_ID_MESSAGE_ID:
        {
            operation_sm_params.ploam_message_ptr->message.assign_onu_id.assigned_onu_id = 
                ntohs(operation_sm_params.ploam_message_ptr->message.assign_onu_id.assigned_onu_id);
            p_operation_sm(OPERATION_EVENT_ASSIGN_ONU_ID_PLOAM, & operation_sm_params);
            break;
        }
        case DS_RANGING_TIME_MESSAGE_ID:
        {
            g_pon_ploam_pm_counters.rx_ploam_ranging ++;
            if (g_hsp_db.link_params.operation_sm.activation_state == OPERATION_STATE_O5)
            {
                g_pon_ploam_pm_counters.rx_ploam_ranging_in_o5 ++;
            }
            p_operation_sm(OPERATION_EVENT_RANGING_TIME_PLOAM, & operation_sm_params);
            break;
        }
        case DS_DEACTIVATE_ONU_ID_MESSAGE_ID:
        {
            g_pon_ploam_pm_counters.rx_ploam_deactivate ++;
            p_operation_sm(OPERATION_EVENT_DEACTIVATE_ONU_ID_PLOAM, & operation_sm_params);
            break;
        }
        case DS_DISABLE_SERIAL_NUMBER_MESSAGE_ID:
        {
            g_pon_ploam_pm_counters.rx_ploam_disable_sn ++;
            p_operation_sm(OPERATION_EVENT_DISABLE_SERIAL_NUMBER_PLOAM, & operation_sm_params);
            break;
        }
        case DS_REQUEST_REGISTRATION_MESSAGE_ID:
        {
            g_pon_ploam_pm_counters.rx_ploam_req_registration ++;
            p_operation_sm(OPERATION_EVENT_REQUEST_REGISTRATION_PLOAM, & operation_sm_params);
            break;
        }
        case DS_ASSIGN_ALLOC_ID_MESSAGE_ID:
        {
            g_pon_ploam_pm_counters.rx_ploam_assign_alloc_id ++;
            operation_sm_params.ploam_message_ptr->message.assign_alloc_id.alloc_16 = 
                ntohs(operation_sm_params.ploam_message_ptr->message.assign_alloc_id.alloc_16);
            p_log(ge_onu_logger.sections.stack.downstream_ploam.assign_alloc_id_message_id, 
                "DS_ASSIGN_ALLOC_ID_MESSAGE_ID - Alloc ID %d", 
                operation_sm_params.ploam_message_ptr->message.assign_alloc_id.alloc_id.alloc_id);

            p_operation_sm(OPERATION_EVENT_ASSIGN_ALLOC_ID_PLOAM, &operation_sm_params);
            break;
        }
        case DS_KEY_CONTROL_MESSAGE_ID:
        {
            g_pon_ploam_pm_counters.rx_ploam_key_control ++;
            p_operation_sm(OPERATION_EVENT_KEY_CONTROL_PLOAM, &operation_sm_params);
            break;
        }
        case DS_CHANNEL_PROFILE_MESSAGE_ID:
        {
            p_operation_sm(OPERATION_EVENT_CHANNEL_PROFILE_PLOAM, &operation_sm_params);
            break;
        }
        case DS_SYSTEM_PROFILE_MESSAGE_ID:
        {
            p_operation_sm(OPERATION_EVENT_SYSTEM_PROFILE_PLOAM, &operation_sm_params);
            break;
        }
        case DS_TUNING_CONTROL_MESSAGE_ID:
        {
            p_operation_sm(OPERATION_EVENT_TUNING_CONTROL_PLOAM, &operation_sm_params);
            break;
        }
        case  DS_PROTECTION_CONTROL_MESSAGE_ID:
        {
            p_operation_sm(OPERATION_EVENT_PROTECTION_CONTROL_PLOAM, &operation_sm_params);
            break;
        }
        case DS_SLEEP_ALLOW_MESSAGE_ID:
        {
            g_pon_ploam_pm_counters.rx_ploam_sleep_allow ++;
            p_operation_sm(OPERATION_EVENT_SLEEP_ALLOW_PLOAM, &operation_sm_params);
            break;
        }
        case DS_REBOOT_MESSAGE_ID:
        {
            p_operation_sm(OPERATION_EVENT_REBOOT_PLOAM, &operation_sm_params);
            break;
        }
        case DS_GET_SET_ONU_CAPABILITIES_MESSAGE_ID:
        {
            g_pon_ploam_pm_counters.rx_ploam_get_set_capabilities ++;
            p_operation_sm(OPERATION_EVENT_GET_SET_CAPABILITIES_PLOAM, &operation_sm_params);
            break;
        }
        default:
        {
            p_log(ge_onu_logger.sections.stack.downstream_ploam.unknown_message_id,
                 "Message ID: Unknown: %d(0x%02X)", ploam_ptr->message_id, ploam_ptr->message_id);
         break;
        }
    }
}

void ds_ploam_hanlder_bypass(HSP_DS_PLOAM * ploam_ptr)
{
    _ds_ploam_hanlder(ploam_ptr, 1);
}

void ds_ploam_hanlder(HSP_DS_PLOAM * ploam_ptr)
{
    _ds_ploam_hanlder(ploam_ptr, 0);
}

PON_ERROR_DTE verify_ds_ploam_packet(HSP_DS_PLOAM *ploam_ptr)
{
    /* The buffer is twice than necessary to prevent over flow when calculating MIC using CMAC 128
     instead of CMAC 64(All our  CMAC fuctions are built for CMAC 128)       */
    uint8_t calculated_mic[PLOAM_MIC_SIZE * 2];
            
    /* Check MIC Error */
    /* Request Registration/Deactivate ONU /Disable ONU /Get_Set_Capabilities MIC should be calculated using Default Key */
    if (DS_REQUEST_REGISTRATION_MESSAGE_ID != ploam_ptr->message_id &&
        DS_DEACTIVATE_ONU_ID_MESSAGE_ID != ploam_ptr->message_id &&
        DS_DISABLE_SERIAL_NUMBER_MESSAGE_ID != ploam_ptr->message_id &&
        DS_TUNING_CONTROL_MESSAGE_ID != ploam_ptr -> message_id &&
        DS_GET_SET_ONU_CAPABILITIES_MESSAGE_ID != ploam_ptr->message_id &&
        /* The whole PLOAM is in Network order, we have to convert to Host */
        (! ((DS_BURST_PROFILE_MESSAGE_ID == ploam_ptr->message_id)      && (HSP_BROADCAST_ONU_ID == ntohs(ploam_ptr->onu_id)) )) &&
        (! ((DS_BURST_PROFILE_MESSAGE_ID == ploam_ptr->message_id)      && (BROADCAST_ONU_ID == ntohs(ploam_ptr->onu_id)) )) &&
        (! ((DS_ASSIGN_ONU_ID_MESSAGE_ID == ploam_ptr->message_id)      && (BROADCAST_ONU_ID == ntohs(ploam_ptr->onu_id)) )) &&
        (! ((DS_CHANNEL_PROFILE_MESSAGE_ID == ploam_ptr->message_id)    && (BROADCAST_ONU_ID == ntohs(ploam_ptr->onu_id)) )) &&
        (! ((DS_SYSTEM_PROFILE_MESSAGE_ID == ploam_ptr->message_id)     && (BROADCAST_ONU_ID == ntohs(ploam_ptr->onu_id)) )) &&
        (! ((DS_PROTECTION_CONTROL_MESSAGE_ID == ploam_ptr->message_id) && (BROADCAST_ONU_ID == ntohs(ploam_ptr->onu_id)) )) &&
        (! ((DS_REBOOT_MESSAGE_ID == ploam_ptr->message_id)             && (BROADCAST_ONU_ID == ntohs(ploam_ptr->onu_id)) )) &&
        (! ((DS_RANGING_TIME_MESSAGE_ID == ploam_ptr->message_id)       && (BROADCAST_ONU_ID == ntohs(ploam_ptr->onu_id)) )) 
       )
    {

        hsp_generate_mic_for_ds_ploam((uint8_t *) ploam_ptr, calculated_mic,
                g_hsp_db.onu_params.ploam_ik_in_bytes);
        if (memcmp(ploam_ptr->mic, calculated_mic, PLOAM_MIC_SIZE) != 0)
        {
            p_log(ge_onu_logger.sections.stack.downstream_ploam.general_id,
                    "DS PLOAM %d had MIC error, ONU-specific key used:",
                    ploam_ptr->message_id);
            p_log(ge_onu_logger.sections.stack.downstream_ploam.general_id,
                    "OLT MIC: %02X %02X %02X %02X %02X %02X %02X %02X",
                    ploam_ptr->mic[0], ploam_ptr->mic[1], ploam_ptr->mic[2],
                    ploam_ptr->mic[3], ploam_ptr->mic[4], ploam_ptr->mic[5],
                    ploam_ptr->mic[6], ploam_ptr->mic[7]);
            p_log(ge_onu_logger.sections.stack.downstream_ploam.general_id,
                    "ONU MIC with default key: %02X %02X %02X %02X %02X %02X %02X %02X",
                    calculated_mic[0], calculated_mic[1], calculated_mic[2],
                    calculated_mic[3], calculated_mic[4], calculated_mic[5],
                    calculated_mic[6], calculated_mic[7]);

            g_pon_ploam_pm_counters.rx_ploam_mic_error ++;
            return (HSP_ERROR_MIC_ERROR);
        }
    }
    else
    {
        /* Calculate MIC using Default PLOAM Key */
        hsp_generate_mic_for_ds_ploam((uint8_t *) ploam_ptr, calculated_mic,
                PLOAM_IK_DEFAULT);
        if (memcmp(ploam_ptr->mic, calculated_mic, PLOAM_MIC_SIZE) != 0)
        {
            p_log(ge_onu_logger.sections.stack.downstream_ploam.general_id,
                    "DS PLOAM had MIC error:");
            p_log(ge_onu_logger.sections.stack.downstream_ploam.general_id,
                    "OLT MIC: %02X %02X %02X %02X %02X %02X %02X %02X",
                    ploam_ptr->mic[0], ploam_ptr->mic[1], ploam_ptr->mic[2],
                    ploam_ptr->mic[3], ploam_ptr->mic[4], ploam_ptr->mic[5],
                    ploam_ptr->mic[6], ploam_ptr->mic[7]);
            p_log(ge_onu_logger.sections.stack.downstream_ploam.general_id,
                    "ONU MIC with default key: %02X %02X %02X %02X %02X %02X %02X %02X",
                    calculated_mic[0], calculated_mic[1], calculated_mic[2],
                    calculated_mic[3], calculated_mic[4], calculated_mic[5],
                    calculated_mic[6], calculated_mic[7]);

            g_pon_ploam_pm_counters.rx_ploam_mic_error ++;
            return (HSP_ERROR_MIC_ERROR);
        }

    }

    return PON_NO_ERROR;
}



void dump_ds_ploam_msg(uint8_t * xi_ploam_ptr)
{
    uint32_t i;
    HSP_DS_PLOAM  *ds_ploam =(HSP_DS_PLOAM *) xi_ploam_ptr;

    p_log(ge_onu_logger.sections.stack.downstream_ploam.print_ploam,"DS PLOAM received: ");
    for(i = 0; i < sizeof(HSP_DS_PLOAM); i+=8)
    {
        p_log(ge_onu_logger.sections.stack.downstream_ploam.print_ploam,
                "%02X %02X %02X %02X %02X %02X %02X %02X",
                xi_ploam_ptr[i + 0], xi_ploam_ptr[i + 1], xi_ploam_ptr[i + 2], xi_ploam_ptr[i + 3],
                xi_ploam_ptr[i + 4], xi_ploam_ptr[i + 5], xi_ploam_ptr[i + 6], xi_ploam_ptr[i + 7]);
    }

    p_log(ge_onu_logger.sections.stack.downstream_ploam.print_ploam,
            "ONU ID %u(0x%03X) SeqNo %u(0x%02X)"
          ,ntohs(ds_ploam->onu_id), ntohs(ds_ploam->onu_id),
             ds_ploam->sequence_number, ds_ploam->sequence_number);

    switch(ds_ploam->message_id)
    {
        case DS_BURST_PROFILE_MESSAGE_ID:
        {
            p_log(ge_onu_logger.sections.stack.downstream_ploam.burst_profile_message_id,
            "Message ID: PROFILE(0x%02X)", ds_ploam->message_id);
            p_log(ge_onu_logger.sections.stack.downstream_ploam.burst_profile_message_id,
            "profile_version: 0x%02X,profile_index: 0x%02X",
            ds_ploam->message.burst_profile.control.version, ds_ploam->message.burst_profile.control.index);
            p_log(ge_onu_logger.sections.stack.downstream_ploam.burst_profile_message_id,
            "fec_indication: 0x%02X, delimiter_length: 0x%02X",
            ds_ploam->message.burst_profile.control2.fec_indication, ds_ploam->message.burst_profile.delimiter_ctrl);
            p_log(ge_onu_logger.sections.stack.downstream_ploam.burst_profile_message_id,"delimiter:"
            "%02X %02X %02X %02X %02X %02X %02X %02X",
            ds_ploam->message.burst_profile.delimiter[0], ds_ploam->message.burst_profile.delimiter[1],
            ds_ploam->message.burst_profile.delimiter[2], ds_ploam->message.burst_profile.delimiter[3],
            ds_ploam->message.burst_profile.delimiter[4], ds_ploam->message.burst_profile.delimiter[5],
            ds_ploam->message.burst_profile.delimiter[6], ds_ploam->message.burst_profile.delimiter[7]);
            p_log(ge_onu_logger.sections.stack.downstream_ploam.burst_profile_message_id,
                    "preamble_descriptor: 0x%02X, "
                    "preamble_repeat_counter: 0x%02X ",
                    ds_ploam->message.burst_profile.preamble_descriptor,
                    ntohs(ds_ploam->message.burst_profile.preamble_word_count));
            p_log(ge_onu_logger.sections.stack.downstream_ploam.burst_profile_message_id,"preamble:"
            "%02X %02X %02X %02X %02X %02X %02X %02X",
            ds_ploam->message.burst_profile.preamble_pattern.customized[0], ds_ploam->message.burst_profile.preamble_pattern.customized[1],
            ds_ploam->message.burst_profile.preamble_pattern.customized[2], ds_ploam->message.burst_profile.preamble_pattern.customized[3],
            ds_ploam->message.burst_profile.preamble_pattern.customized[4], ds_ploam->message.burst_profile.preamble_pattern.customized[5],
            ds_ploam->message.burst_profile.preamble_pattern.customized[6], ds_ploam->message.burst_profile.preamble_pattern.customized[7]);

            p_log(ge_onu_logger.sections.stack.downstream_ploam.burst_profile_message_id,"pon_tag:"
            "%02X %02X %02X %02X %02X %02X %02X %02X",
            ds_ploam->message.burst_profile.pon_tag[0], ds_ploam->message.burst_profile.pon_tag[1],
            ds_ploam->message.burst_profile.pon_tag[2], ds_ploam->message.burst_profile.pon_tag[3],
            ds_ploam->message.burst_profile.pon_tag[4], ds_ploam->message.burst_profile.pon_tag[5],
            ds_ploam->message.burst_profile.pon_tag[6], ds_ploam->message.burst_profile.pon_tag[7]);

            p_log(ge_onu_logger.sections.stack.downstream_ploam.burst_profile_message_id,"fec indication: %s",
            ds_ploam->message.burst_profile.control2.fec_indication ? "ON" : "OFF");
            break;
        }
        case DS_ASSIGN_ONU_ID_MESSAGE_ID:
        {
            p_log(ge_onu_logger.sections.stack.downstream_ploam.assign_onu_id_message_id,
                    "Message ID: ASSIGN_ONU_ID(0x%02X)",ds_ploam->message_id );
            p_log(ge_onu_logger.sections.stack.downstream_ploam.assign_onu_id_message_id,
                    "assigned_onu_id: %u(0x%03X)",
                    ntohs(ds_ploam->message.assign_onu_id.assigned_onu_id),
                  ntohs(ds_ploam->message.assign_onu_id.assigned_onu_id));
            p_log(ge_onu_logger.sections.stack.downstream_ploam.assign_onu_id_message_id,
                    "serial_number: %02X %02X %02X %02X %02X %02X %02X %02X",
                    ds_ploam->message.assign_onu_id.serial_number[0],
                    ds_ploam->message.assign_onu_id.serial_number[1],
                    ds_ploam->message.assign_onu_id.serial_number[2],
                    ds_ploam->message.assign_onu_id.serial_number[3],
                    ds_ploam->message.assign_onu_id.serial_number[4],
                    ds_ploam->message.assign_onu_id.serial_number[5],
                    ds_ploam->message.assign_onu_id.serial_number[6],
                    ds_ploam->message.assign_onu_id.serial_number[7]);
            break;
        }
        case DS_RANGING_TIME_MESSAGE_ID:
        {
            p_log(ge_onu_logger.sections.stack.downstream_ploam.ranging_time_message_id,
                    "Message ID: RANGING_TIME(0x%02X)", ds_ploam->message_id);
            p_log(ge_onu_logger.sections.stack.downstream_ploam.ranging_time_message_id,
                    "Ranging Delay interpreted as %s(0x%X)",
                    ds_ploam->message.ranging_time.options.absolute_or_relative == 1 ?
                    "Absolute(Ignore Sign value)": "Relative", ds_ploam->message.ranging_time.options.absolute_or_relative);
            p_log(ge_onu_logger.sections.stack.downstream_ploam.ranging_time_message_id,
                    "Sign: %s the current EqD by the specified value ",
                    ds_ploam->message.ranging_time.options.absolute_or_relative == 1  ? "Not Relevant":
                   (ds_ploam->message.ranging_time.options.sign==0 ?"positive: increase":"negative: decrease"));
            p_log(ge_onu_logger.sections.stack.downstream_ploam.ranging_time_message_id,
                   "Delay: %02X %02X %02X %02X",
                    ds_ploam->message.ranging_time.equalization_delay[0],
                    ds_ploam->message.ranging_time.equalization_delay[1],
                    ds_ploam->message.ranging_time.equalization_delay[2],
                    ds_ploam->message.ranging_time.equalization_delay[3]);
            break;
        }
        case DS_DEACTIVATE_ONU_ID_MESSAGE_ID:
        {
            p_log(ge_onu_logger.sections.stack.downstream_ploam.deactivate_onu_id_message_id,
                     "Message ID: DEACTIVATE_ONU_ID(0x%02X)", ds_ploam->message_id );
            break;
        }
        case DS_DISABLE_SERIAL_NUMBER_MESSAGE_ID:
        {
            p_log(ge_onu_logger.sections.stack.downstream_ploam.disable_serial_number_message_id,
                    "Message ID: DISABLE_SERIAL_NUMBER(0x%02X)\n"
                    "Control: 0x%02X(%s)",
                    ds_ploam->message_id,
                    ds_ploam->message.disable_serial_number.control,
                    ds_ploam->message.disable_serial_number.control == SERIAL_NUMBER_UNICAST_ENABLE ? "ENABLE ONU With the following SN":
                   (ds_ploam->message.disable_serial_number.control == SERIAL_NUMBER_BROADCAST_ENABLE ? "ENABLE ALL":
                     (ds_ploam->message.disable_serial_number.control == SERIAL_NUMBER_UNICAST_DISABLE ? "DISABLE ONU With the following SN" :
                       (ds_ploam->message.disable_serial_number.control == SERIAL_NUMBER_BROADCAST_DISABLE ? "DISABLE ALL": "UNKNOWN"))));
            p_log(ge_onu_logger.sections.stack.downstream_ploam.general_id,
                    "Serial_number: %02X %02X %02X %02X %02X %02X %02X %02X",
                    ds_ploam->message.disable_serial_number.serial_number[0],
                    ds_ploam->message.disable_serial_number.serial_number[1],
                    ds_ploam->message.disable_serial_number.serial_number[2],
                    ds_ploam->message.disable_serial_number.serial_number[3],
                    ds_ploam->message.disable_serial_number.serial_number[4],
                    ds_ploam->message.disable_serial_number.serial_number[5],
                    ds_ploam->message.disable_serial_number.serial_number[6],
                    ds_ploam->message.disable_serial_number.serial_number[7]);
            break;
        }
        case DS_REQUEST_REGISTRATION_MESSAGE_ID:
        {
            p_log(ge_onu_logger.sections.stack.downstream_ploam.request_registration_message_id,
                      "Message ID: REQUEST_REGISTRATION(0x%02X)", ds_ploam->message_id );
            break;
        }
        case DS_ASSIGN_ALLOC_ID_MESSAGE_ID:
        {
            p_log(ge_onu_logger.sections.stack.downstream_ploam.assign_alloc_id_message_id,
                "Message ID: ASSIGN_ALLOC_ID(0x%02X)", ds_ploam->message_id);
            p_log(ge_onu_logger.sections.stack.downstream_ploam.assign_alloc_id_message_id,
                "alloc_id = %u(0x%04X), alloc_type = %s",
                ntohs(ds_ploam->message.assign_alloc_id.alloc_16), 
                ntohs(ds_ploam->message.assign_alloc_id.alloc_16),
                ds_ploam->message.assign_alloc_id.alloc_id_type == ALLOC_TYPE_DEALLOC ?
                    "ALLOC_TYPE_DEALLOC" : "ALLOC_TYPE_XGEM");
            break;
        }
        case DS_KEY_CONTROL_MESSAGE_ID:
        {
            p_log(ge_onu_logger.sections.stack.downstream_ploam.key_control_message_id,
                      "Message ID: KEY_CONTROL(0x%02X)",ds_ploam->message_id);
            p_log(ge_onu_logger.sections.stack.downstream_ploam.key_control_message_id,
                     " control = %s,"
                     " key_index = %s,"
                   , ds_ploam->message.key_control.control_flag.control == KEY_CONTROL_GENERATE_NEW_KEY ? "GENERATE_NEW_KEY" : "CONFIRM_EXISTING_KEY"
                   , ds_ploam->message.key_control.key_index.index == KEY_INDEX_FIRST_KEY ? " KEY_INDEX_FIRST_KEY":
                     (ds_ploam->message.key_control.key_index.index == KEY_INDEX_SECOND_KEY ? " KEY_INDEX_SECOND_KEY": "Unknown"));

            if (ds_ploam->message.key_control.key_length == 0)
            {
                 p_log(ge_onu_logger.sections.stack.downstream_ploam.key_control_message_id," key_length = 256 bytes");
            }
            else
            {
                 p_log(ge_onu_logger.sections.stack.downstream_ploam.key_control_message_id,
                       " key_length = %u Bytes", ds_ploam->message.key_control.key_length);
            }
            break;
        }
        case DS_SLEEP_ALLOW_MESSAGE_ID:
        {
            p_log(ge_onu_logger.sections.stack.downstream_ploam.sleep_allow_message_id,
                      "Message ID: SLEEP_ALLOW(0x%02X)",ds_ploam->message_id );
            p_log(ge_onu_logger.sections.stack.downstream_ploam.sleep_allow_message_id,
                      " control = %s",ds_ploam->message.sleep_allow.control.sleep_allowed == CE_SLEEP_ALLOW_ON ? "SLEEP_ALLOW_ON" : "SLEEP_ALLOW_OFF");
            break;
        }
        case DS_REBOOT_MESSAGE_ID:
        {
            p_log(ge_onu_logger.sections.stack.downstream_ploam.reboot_message_id, "Message ID: REBOOT(0x%02X)", ds_ploam->message_id);
            p_log(ge_onu_logger.sections.stack.downstream_ploam.reboot_message_id, "ONU ID: 0x%02X", ds_ploam->onu_id);
            p_log(ge_onu_logger.sections.stack.downstream_ploam.reboot_message_id, "serial_number: %02X %02X %02X %02X %02X %02X %02X %02X",
                ds_ploam->message.reboot.serial_number[0], ds_ploam->message.reboot.serial_number[1],
                ds_ploam->message.reboot.serial_number[2], ds_ploam->message.reboot.serial_number[3],
                ds_ploam->message.reboot.serial_number[4], ds_ploam->message.reboot.serial_number[5],
                ds_ploam->message.reboot.serial_number[6], ds_ploam->message.reboot.serial_number[7]);
            p_log(ge_onu_logger.sections.stack.downstream_ploam.reboot_message_id, "depth=%x, image=%x, onu_state=%x, flags=%x",
                ds_ploam->message.reboot.reboot_ploam_flags.reboot_depth, ds_ploam->message.reboot.reboot_ploam_flags.reboot_image,
                ds_ploam->message.reboot.reboot_ploam_flags.onu_state, ds_ploam->message.reboot.reboot_ploam_flags.flags);
            break;
        }
        case DS_CHANNEL_PROFILE_MESSAGE_ID:
        {
            p_log(ge_onu_logger.sections.stack.downstream_ploam.sleep_allow_message_id,
                      "Message ID: CHANNEL_PROFILE(0x%02X)",ds_ploam->message_id );
           p_log(ge_onu_logger.sections.stack.downstream_ploam.channel_profile_message_id,"Control octet contents:");
           p_log(ge_onu_logger.sections.stack.downstream_ploam.channel_profile_message_id,"_This_ channel indicator         %d", ds_ploam->message.channel_profile.control.this_channel_indicator);
           p_log(ge_onu_logger.sections.stack.downstream_ploam.channel_profile_message_id,"DS void indicator                %d",  ds_ploam->message.channel_profile.control.ds_void_indicator);
           p_log(ge_onu_logger.sections.stack.downstream_ploam.channel_profile_message_id,"US void indicator                %d",  ds_ploam->message.channel_profile.control.us_void_indicator);
           p_log(ge_onu_logger.sections.stack.downstream_ploam.channel_profile_message_id,"Version                          %d\n",  ds_ploam->message.channel_profile.version.profile_version);

           p_log(ge_onu_logger.sections.stack.downstream_ploam.channel_profile_message_id,"PON ID                           0x%08x",ntohl(ds_ploam->message.channel_profile.pon_id));
           p_log(ge_onu_logger.sections.stack.downstream_ploam.channel_profile_message_id,"Channel Partition Indicator      %d", ds_ploam->message.channel_profile.channel_partition.index);

           p_log(ge_onu_logger.sections.stack.downstream_ploam.channel_profile_message_id,"Default Response Channel PON ID  0x%08x", ntohl(ds_ploam->message.channel_profile.default_response_channel));


           p_log(ge_onu_logger.sections.stack.downstream_ploam.channel_profile_message_id,"US channel index                 %d", ds_ploam->message.channel_profile.uwlch_id.channel_id);

           break ;
        }
        case DS_SYSTEM_PROFILE_MESSAGE_ID:
          {
            p_log(ge_onu_logger.sections.stack.downstream_ploam.system_profile_message_id,
                      "Message ID: SYSTEM_PROFILE(0x%02X)",ds_ploam->message_id );
            p_log(ge_onu_logger.sections.stack.downstream_ploam.system_profile_message_id,"Version                             0x%02x", ds_ploam->message.system_profile.version.version);
            p_log(ge_onu_logger.sections.stack.downstream_ploam.system_profile_message_id,"NGPON2 System ID                    (0x%02x 0x%02x 0x%02x)",
               ds_ploam->message.system_profile.ng2sys_id[0],
               ds_ploam->message.system_profile.ng2sys_id[1],
               ds_ploam->message.system_profile.ng2sys_id[2]
            );
            p_log(ge_onu_logger.sections.stack.downstream_ploam.system_profile_message_id,"Upstream Operation Wavelength bands 0x%02x", ds_ploam->message.system_profile.us_operation_wave_band.twdm);           
            p_log(ge_onu_logger.sections.stack.downstream_ploam.system_profile_message_id,"TWDM Channel Count                  0x%02x", ds_ploam->message.system_profile.twdm_channel_count.ch_profile_num);           
            p_log(ge_onu_logger.sections.stack.downstream_ploam.system_profile_message_id,"TWDM Channel Spacing                0x%02x", ds_ploam->message.system_profile.channel_spacing_twdm);           
            p_log(ge_onu_logger.sections.stack.downstream_ploam.system_profile_message_id,"TWDM Upstream MSE                   0x%02x", ds_ploam->message.system_profile.us_mse_twdm);           
            p_log(ge_onu_logger.sections.stack.downstream_ploam.system_profile_message_id,"FSR/TWDM                            0x%02x 0x%02x", 
                     ds_ploam->message.system_profile.fsr_twdm[0],
                     ds_ploam->message.system_profile.fsr_twdm[1]
            );           
            p_log(ge_onu_logger.sections.stack.downstream_ploam.system_profile_message_id,"TWDM AMCC Control (Use AMCC)        0x%02x", ds_ploam->message.system_profile.amcc_control.reserved1);           
            p_log(ge_onu_logger.sections.stack.downstream_ploam.system_profile_message_id,"TWDM AMCC Control (Min accuracy)    0x%02x", ds_ploam->message.system_profile.amcc_control.min_calibration_accuracy_for_activation_for_in_band); 
            // p_log(ge_onu_logger.sections.stack.downstream_ploam.system_profile_message_id,"Loose calibration bound             0x%02x", ds_ploam->message.system_profile.ptp_wdm_calibration.min_calibration_accuracy_for_activation); 
            p_log(ge_onu_logger.sections.stack.downstream_ploam.system_profile_message_id,"PtP related fields skipped");
 
            break;
        }
        case DS_TUNING_CONTROL_MESSAGE_ID:
        {
            p_log(ge_onu_logger.sections.stack.downstream_ploam.tuning_control_message_id,
                      "Message ID: TUNING_CONTROL(0x%02X)",ds_ploam->message_id );
            p_log(ge_onu_logger.sections.stack.downstream_ploam.tuning_control_message_id,"Operation Code                      0x%02x", ds_ploam->message.tuning_control.operation_code);
            p_log(ge_onu_logger.sections.stack.downstream_ploam.tuning_control_message_id,"Scheduled SFC                       0x%04x", ntohs(ds_ploam->message.tuning_control.scheduled_sfc));
            p_log(ge_onu_logger.sections.stack.downstream_ploam.tuning_control_message_id,"Rollback Flag                       0x%02x", ds_ploam->message.tuning_control.rollback.flag);
            p_log(ge_onu_logger.sections.stack.downstream_ploam.tuning_control_message_id,"Target DS PON ID                    0x%08x", ntohl(ds_ploam->message.tuning_control.target_ds_pon_id));
            p_log(ge_onu_logger.sections.stack.downstream_ploam.tuning_control_message_id,"Target US PON ID                    0x%08x", ntohl(ds_ploam->message.tuning_control.target_us_pon_id));

            break ;
        }

        case  DS_PROTECTION_CONTROL_MESSAGE_ID:
        {
            p_log(ge_onu_logger.sections.stack.downstream_ploam.protection_control_message_id,
                      "Message ID: PROTECTION_CONTROL(0x%02X)",ds_ploam->message_id );
            p_log(ge_onu_logger.sections.stack.downstream_ploam.protection_control_message_id,"Target DS PON ID                       0x%08x", ntohl(ds_ploam->message.protection_control.protect_ds_pon_id));
            p_log(ge_onu_logger.sections.stack.downstream_ploam.protection_control_message_id,"Target US PON ID                       0x%08x", ntohl(ds_ploam->message.protection_control.protect_us_pon_id));

            break ;
        }
        default:
        {
            p_log(ge_onu_logger.sections.stack.downstream_ploam.unknown_message_id,
                    "Message ID: Unknown: %d(0x%02X)",
                    ds_ploam->message_id, ds_ploam->message_id);
            break;
        }
    }

    p_log(ge_onu_logger.sections.stack.downstream_ploam.print_ploam,
           "MIC: %02X %02X %02X %02X %02X %02X %02X %02X",
           xi_ploam_ptr[HSP_PLOAM_LEN_IN_BYTES_NO_MIC + 0], xi_ploam_ptr[HSP_PLOAM_LEN_IN_BYTES_NO_MIC + 1],
           xi_ploam_ptr[HSP_PLOAM_LEN_IN_BYTES_NO_MIC + 2], xi_ploam_ptr[HSP_PLOAM_LEN_IN_BYTES_NO_MIC + 3],
           xi_ploam_ptr[HSP_PLOAM_LEN_IN_BYTES_NO_MIC + 4], xi_ploam_ptr[HSP_PLOAM_LEN_IN_BYTES_NO_MIC + 5],
           xi_ploam_ptr[HSP_PLOAM_LEN_IN_BYTES_NO_MIC + 6], xi_ploam_ptr[HSP_PLOAM_LEN_IN_BYTES_NO_MIC + 7]);
}

PON_ERROR_DTE hsp_generate_mic_for_ds_ploam(uint8_t * xi_ploam, uint8_t *xo_mic, const uint8_t * xi_key)
{
   /* PLOAM-MIC = AES-CMAC(PLOAM_IK, Cdir | PLOAM_CONTENT, 64)
       Where Cdir is the direction code: Cdir = 0x01 for downstream and Cdir = 0x02 for upstream, and
       PLOAM_CONTENT denotes octets 1 to 40 of the PLOAM message. */
   uint8_t ploam_ds_for_mic[HSP_PLOAM_LEN_FOR_MIC_CALACULATION];
   ploam_ds_for_mic[0]= DS_PLOAM_MIC_CDIR;
   memcpy(& ploam_ds_for_mic[1], xi_ploam, HSP_PLOAM_LEN_IN_BYTES_NO_MIC);
   AES_CMAC(xi_key,ploam_ds_for_mic, xo_mic, HSP_PLOAM_LEN_FOR_MIC_CALACULATION);
   return(PON_NO_ERROR);
}

PON_ERROR_DTE  hsp_cfg_rogue_onu_interrupts (PON_ROGUE_ONU_TX_INT_CMD cmd, int rogue_onu_diff, int rogue_onu_level)
{
    hsp_tx_int_ier1    tx_int_ier;
    hsp_tx_int_isr1    tx_int_isr = {};
    PON_ERROR_DTE        device_error;
    uint8_t              rogue_level_clr;
    uint8_t              rogue_diff_clr;
    uint8_t              source_select;

    device_error = ag_drv_hsp_tx_int_ier1_get(&tx_int_ier) ;   
    if(device_error != PON_NO_ERROR)
    {
        /* Report the SW error */
        p_log(ge_onu_logger.sections.isr.debug.general_id, "Failed to get IER for Rogue ONU Tx interrupts");

        return device_error;
    }


    switch (cmd) 
    {
    case ROGUE_ONU_TX_INT_CLEAR:
        /*
         * We have to clear also via ROGUE_ONU_CONTROL Register
         */
        device_error = ag_drv_hsp_tx_cfg_rogue_onu_ctrl_get(&rogue_level_clr, &rogue_diff_clr, &source_select);
        if (device_error != PON_NO_ERROR) 
        {  
           p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
              "Failed to read rogue detect parameters due to driver error %d\n", device_error);
           return PON_ERROR_DRIVER_ERROR;
        }
        if (rogue_onu_diff)
        {
            rogue_diff_clr = 1 ;
            tx_int_isr.rog_dif = 1;
        }
        if (rogue_onu_level)
        {
            rogue_level_clr = 1;
            tx_int_isr.rog_len = 1; 
        }

        device_error = ag_drv_hsp_tx_cfg_rogue_onu_ctrl_set(rogue_level_clr, rogue_diff_clr, source_select);
        if (device_error != PON_NO_ERROR) 
        {  
           p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
              "Failed to configure rogue detect parameters due to driver error %d\n", device_error);
           return PON_ERROR_DRIVER_ERROR;
        }
        udelay (1) ;
        device_error = ag_drv_hsp_tx_int_isr1_set(&tx_int_isr) ;
        break;

    case ROGUE_ONU_TX_INT_MASK:
        /* 'Clean'  is done by writing 1 in Interrupt Status Reg 1
           'Mask'   is done by writing 0 to Interrupt Enable Reg 1
           'Unmask' is done by writing 1 to Interrupt Enable Reg 1 */
         if (rogue_onu_diff)
         {
             tx_int_ier.rog_dif = 0;
             g_hsp_db.tx_ier_vector.rog_dif = 0;
         }
         if (rogue_onu_level)
         {
             tx_int_ier.rog_len = 0; 
             g_hsp_db.tx_ier_vector.rog_len = 0;
         }
         device_error = ag_drv_hsp_tx_int_ier1_set(&tx_int_ier) ;   
         break;

    case ROGUE_ONU_TX_INT_UNMASK:
        /* 'Clean'  is done by writing 1 in Interrupt Status Reg 1
           'Mask'   is done by writing 0 to Interrupt Enable Reg 1
           'Unmask' is done by writing 1 to Interrupt Enable Reg 1
         * We have to clear also via ROGUE_ONU_CONTROL Register    */
         device_error = ag_drv_hsp_tx_cfg_rogue_onu_ctrl_get(&rogue_level_clr, &rogue_diff_clr, &source_select);
         if (device_error != PON_NO_ERROR) 
         {  
            p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
               "Failed to read rogue detect parameters due to driver error %d\n", device_error);
            return PON_ERROR_DRIVER_ERROR;
         }
         if (rogue_onu_diff)
         {
             tx_int_ier.rog_dif = 1;
             g_hsp_db.tx_ier_vector.rog_dif = 1;
             rogue_diff_clr = 0 ;
         }
         if (rogue_onu_level)
         {
             tx_int_ier.rog_len = 1; 
             g_hsp_db.tx_ier_vector.rog_len = 1;
             rogue_level_clr = 0;
         }
         device_error = ag_drv_hsp_tx_cfg_rogue_onu_ctrl_set(rogue_level_clr, rogue_diff_clr, source_select);
         if (device_error != PON_NO_ERROR) 
         {  
            p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
               "Failed to configure rogue detect parameters due to driver error %d\n", device_error);
            return PON_ERROR_DRIVER_ERROR;
         }
         device_error = ag_drv_hsp_tx_int_ier1_set(&tx_int_ier) ;   
         break;

    default:
        p_log(ge_onu_logger.sections.isr.debug.general_id, 
            "Illegal Rogue ONU interrupts configuration operation cmd=%d", cmd);
        return PON_ERROR_DRIVER_ERROR;
    }
    
    if(device_error != PON_NO_ERROR)
    {
        /* Report the SW error */
        p_log(ge_onu_logger.sections.isr.debug.general_id, "Failed to set IER/ISR for Rogue ONU Tx interrupts");
        return device_error;
    }
    return PON_NO_ERROR ;
}

PON_ERROR_DTE clear_interrupts (void)
{
    PON_ERROR_DTE          stack_error ;

    /* Writing "1" clears the interrupt source */
    stack_error =  ag_drv_hsp_tx_int_isr0_set( &(hsp_tx_int_isr0) {
                                                .tx_tcont_0_dbr  = BDMF_TRUE,
                                                .tx_tcont_1_dbr  = BDMF_TRUE,
                                                .tx_tcont_2_dbr  = BDMF_TRUE,
                                                .tx_tcont_3_dbr  = BDMF_TRUE,
                                                .tx_tcont_4_dbr  = BDMF_TRUE,
                                                .tx_tcont_5_dbr  = BDMF_TRUE,
                                                .tx_tcont_6_dbr  = BDMF_TRUE,
                                                .tx_tcont_7_dbr  = BDMF_TRUE,
                                                .tx_tcont_8_dbr  = BDMF_TRUE,
                                                .tx_tcont_9_dbr  = BDMF_TRUE,
                                                .tx_tcont_10_dbr = BDMF_TRUE,
                                                .tx_tcont_11_dbr = BDMF_TRUE,
                                                .tx_tcont_12_dbr = BDMF_TRUE,
                                                .tx_tcont_13_dbr = BDMF_TRUE,
                                                .tx_tcont_14_dbr = BDMF_TRUE,
                                                .tx_tcont_15_dbr = BDMF_TRUE,
                                                .tx_tcont_16_dbr = BDMF_TRUE,
                                                .tx_tcont_17_dbr = BDMF_TRUE,
                                                .tx_tcont_18_dbr = BDMF_TRUE,
                                                .tx_tcont_19_dbr = BDMF_TRUE,
                                                .tx_tcont_20_dbr = BDMF_TRUE,
                                                .tx_tcont_21_dbr = BDMF_TRUE,
                                                .tx_tcont_22_dbr = BDMF_TRUE,
                                                .tx_tcont_23_dbr = BDMF_TRUE,
                                                .tx_tcont_24_dbr = BDMF_TRUE,
                                                .tx_tcont_25_dbr = BDMF_TRUE,
                                                .tx_tcont_26_dbr = BDMF_TRUE,
                                                .tx_tcont_27_dbr = BDMF_TRUE,
                                                .tx_tcont_28_dbr = BDMF_TRUE,
                                                .tx_tcont_29_dbr = BDMF_TRUE,
                                                .tx_tcont_30_dbr = BDMF_TRUE,
                                                .tx_tcont_31_dbr = BDMF_TRUE,} );
    if ( stack_error != PON_NO_ERROR )
    {
       return ( stack_error ) ;
    }

    /* Writing "1" clears the interrupt source */
    stack_error = ag_drv_hsp_tx_int_isr1_set ( &(hsp_tx_int_isr1) {
                                                .tx_plm_0        = BDMF_TRUE,
                                                .tx_plm_1        = BDMF_TRUE,
                                                .tx_plm_2        = BDMF_TRUE,
                                                .crypto_oflw     = BDMF_TRUE,
                                                .mic_crypto_oflw = BDMF_TRUE,
                                                .fe_data_overun  = BDMF_TRUE,
                                                .pd_underun      = BDMF_TRUE,
                                                .pd_overun       = BDMF_TRUE,
                                                .af_err          = BDMF_TRUE,
                                                .rog_dif         = BDMF_TRUE,
                                                .rog_len         = BDMF_TRUE,
                                                .tx_tcont_32_dbr = BDMF_TRUE,
                                                .tx_tcont_33_dbr = BDMF_TRUE,
                                                .tx_tcont_34_dbr = BDMF_TRUE,
                                                .tx_tcont_35_dbr = BDMF_TRUE,
                                                .tx_tcont_36_dbr = BDMF_TRUE,
                                                .tx_tcont_37_dbr = BDMF_TRUE,
                                                .tx_tcont_38_dbr = BDMF_TRUE,
                                                .tx_tcont_39_dbr = BDMF_TRUE,} ) ;
    if ( stack_error != PON_NO_ERROR )
    {
        return ( stack_error ) ;
    }


    /* Clear RX Interrupts */
     stack_error = ag_drv_hsp_rx_int_isr_set ( &(hsp_rx_int_isr) {
                                               .tm_fifo_ovf          = BDMF_TRUE,
                                               .bw_fifo_ovf          = BDMF_TRUE,
                                               .aes_fail             = BDMF_TRUE,
                                               .fwi_state_change     = BDMF_TRUE,
                                               .lof_state_change     = BDMF_TRUE,
                                               .lcdg_state_change    = BDMF_TRUE,
                                               .error_crypto_oflw    = BDMF_TRUE,
                                               .tod_update           = BDMF_TRUE,
                                               .bw_dis_tx            = BDMF_TRUE,
                                               .inv_key              = BDMF_TRUE,
                                               .bwmap_rec_done       = BDMF_TRUE,
                                               .ponid_inconsist      = BDMF_TRUE,
                                               .inv_portid_change    = BDMF_TRUE,
                                               .fec_fatal_error      = BDMF_TRUE,
                                               .sfc_indication       = BDMF_TRUE,
                                               .amcc_grant           = BDMF_TRUE,
                                               .dwba                 = BDMF_FALSE,
                                               .plp_sfifo_not_empty  = BDMF_TRUE,
                                               .llrcd_done           = BDMF_TRUE,
                                               .plp_start_ovf        = BDMF_TRUE,
                                               .plp_sfifo_full       = BDMF_TRUE,} ) ;
    if (stack_error != PON_NO_ERROR)
    {
        return ( stack_error ) ;
    }

    return (PON_NO_ERROR);
}

PON_ERROR_DTE disable_interrupts (bool rx, bool tx)
{
    hsp_tx_int_ier1        tx_interrupts = {0} ;
    hsp_rx_int_ier         rx_interrupts = {0} ;
    PON_ERROR_DTE                     stack_error ;

    if (tx)
    {
        stack_error = ag_drv_hsp_tx_int_ier0_set ( &(hsp_tx_int_ier0) {
                                                .tx_tcont_0_dbr  = BDMF_FALSE,
                                                .tx_tcont_1_dbr  = BDMF_FALSE,
                                                .tx_tcont_2_dbr  = BDMF_FALSE,
                                                .tx_tcont_3_dbr  = BDMF_FALSE,
                                                .tx_tcont_4_dbr  = BDMF_FALSE,
                                                .tx_tcont_5_dbr  = BDMF_FALSE,
                                                .tx_tcont_6_dbr  = BDMF_FALSE,
                                                .tx_tcont_7_dbr  = BDMF_FALSE,
                                                .tx_tcont_8_dbr  = BDMF_FALSE,
                                                .tx_tcont_9_dbr  = BDMF_FALSE,
                                                .tx_tcont_10_dbr = BDMF_FALSE,
                                                .tx_tcont_11_dbr = BDMF_FALSE,
                                                .tx_tcont_12_dbr = BDMF_FALSE,
                                                .tx_tcont_13_dbr = BDMF_FALSE,
                                                .tx_tcont_14_dbr = BDMF_FALSE,
                                                .tx_tcont_15_dbr = BDMF_FALSE,
                                                .tx_tcont_16_dbr = BDMF_FALSE,
                                                .tx_tcont_17_dbr = BDMF_FALSE,
                                                .tx_tcont_18_dbr = BDMF_FALSE,
                                                .tx_tcont_19_dbr = BDMF_FALSE,
                                                .tx_tcont_20_dbr = BDMF_FALSE,
                                                .tx_tcont_21_dbr = BDMF_FALSE,
                                                .tx_tcont_22_dbr = BDMF_FALSE,
                                                .tx_tcont_23_dbr = BDMF_FALSE,
                                                .tx_tcont_24_dbr = BDMF_FALSE,
                                                .tx_tcont_25_dbr = BDMF_FALSE,
                                                .tx_tcont_26_dbr = BDMF_FALSE,
                                                .tx_tcont_27_dbr = BDMF_FALSE,
                                                .tx_tcont_28_dbr = BDMF_FALSE,
                                                .tx_tcont_29_dbr = BDMF_FALSE,
                                                .tx_tcont_30_dbr = BDMF_FALSE,
                                                .tx_tcont_31_dbr = BDMF_FALSE,} ) ;
        if ( stack_error != PON_NO_ERROR )
        {
            return ( stack_error ) ;
        }

        stack_error = ag_drv_hsp_tx_int_ier1_set ( &tx_interrupts ) ;
        if ( stack_error != PON_NO_ERROR )
        {
            return ( stack_error ) ;
        }
    }

    if (rx)
    {
        stack_error = ag_drv_hsp_rx_int_ier_set ( & rx_interrupts ) ;
        if ( stack_error != PON_NO_ERROR )
        {
            return ( stack_error ) ;
        }
    }

    return (PON_NO_ERROR);
}

PON_ERROR_DTE hsp_enable_interrupts (bool rx, bool tx)
{
    PON_ERROR_DTE stack_error;

    if (tx)
    {
        stack_error = ag_drv_hsp_tx_int_ier1_set (&g_hsp_db.tx_ier_vector);
        if (stack_error != PON_NO_ERROR)
        {
            return stack_error ;
        }
    }

    if (rx)
    {
        stack_error = ag_drv_hsp_rx_int_ier_set (&g_hsp_db.rx_ier_vector);
        if (stack_error != PON_NO_ERROR)
        {
            return stack_error ;
        }
    }

    return PON_NO_ERROR ;
}

static uint32_t hsp_calc_omci_mic(uint8_t direction, uint8_t *buffer, uint32_t length)
{
    uint32_t mic[4] = {0,0,0,0};

    hsp_generate_bc_ecmac_sg(g_hsp_db.onu_params.omci_ik_in_bytes, 
                             &direction, 1, 
                             buffer, length, 
                             (uint8_t *)mic, 
                             HSP_ENCRYPTION_KEY_TYPE_AES_128);

   return mic[0];
}


uint32_t hsp_calc_ds_omci_mic(uint8_t *buffer, uint32_t length)
{
  return  ntohl(hsp_calc_omci_mic(HSP_OMCI_DIR_DS, buffer, length));
}

uint32_t hsp_calc_us_omci_mic(uint8_t *buffer, uint32_t length)
{
  return  ntohl(hsp_calc_omci_mic(HSP_OMCI_DIR_US, buffer, length));
}
