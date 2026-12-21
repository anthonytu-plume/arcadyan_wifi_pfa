/*
* <:copyright-BRCM:2015:proprietary:gpon
* 
*    Copyright (c) 2015 Broadcom 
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
#include <linux/list.h>
#include <linux/of.h>
#include <linux/of_address.h>

#include <bdmf_dev.h>
#include "pon_sm_common.h"

/* driver */
#include "ngpon_db.h"
#include "pon_pwm_api.h"
#ifdef CONFIG_BCM_GPON_TODD
#include "ngpon_tod.h"
#endif
#include "aes_cmac.h"
#include "shared_utils.h"
#if defined(USE_LOGGER)
#include "gpon_logger.h"
#endif
#include "rogue_drv.h"
#include "ngpon_tune.h"
#include "NGPON_BLOCKS.h"

#include "pon_pwm_ws_mon.h"
#include <wan_drv.h>
#include "trxbus.h"

extern spinlock_t lock_ploam_list;
extern struct completion ngpon_pon_task_exited;

#if !defined(BCMSWAP64)
#define BCMSWAP64(val)  ((uint64)(                \
(((uint64)(val) & 0x00000000000000ffULL) << 56) | \
(((uint64)(val) & 0x000000000000ff00ULL) << 40) | \
(((uint64)(val) & 0x0000000000ff0000ULL) << 24) | \
(((uint64)(val) & 0x00000000ff000000ULL) <<  8) | \
(((uint64)(val) & 0x000000ff00000000ULL) >>  8) | \
(((uint64)(val) & 0x0000ff0000000000ULL) >> 24) | \
(((uint64)(val) & 0x00ff000000000000ULL) >> 40) | \
(((uint64)(val) & 0xff00000000000000ULL) >> 56)))
#endif

extern struct list_head us_ploam_list;


extern NGPON_CALLBACKS ngpon_callbacks;


/******************************************************************************/
/*                                                                            */
/* Types and values definitions                                               */
/*                                                                            */
/******************************************************************************/

extern const ru_block_rec *RU_NGPON_BLOCKS[];
#define NGPON_VIRTUAL_BASE ((long unsigned int) RU_NGPON_BLOCKS[0]->addr[0])

#define NGPON_WRITE_32(a,r)     WRITE_32(NGPON_VIRTUAL_BASE + a, r)
#define NGPON_READ_32(a,r)      READ_32(NGPON_VIRTUAL_BASE + a, r)

/******************************************************************************/
/*                                                                            */
/* Functions Definitions                                                      */
/*                                                                            */
/******************************************************************************/

void ngpon_pon_task ( void ) ;
void sm_general_set_initial_state( void );
PON_ERROR_DTE ngpon_clear_ranging_alloc_table ( void );
PON_ERROR_DTE ngpon_clear_traffic_alloc_table ( void );
PON_ERROR_DTE config_transceiver_data ( void );


bdmf_error_t send_message_to_pon_task ( PON_EVENTS_DTE xi_msg_opcode, ...);
PON_ERROR_DTE ngpon_enable_alloc_id_and_tcont ( PON_TCONT_ID_DTE xi_tcont_id ,uint32_t xi_alloc_index,
                                              PON_ALLOC_ID_DTE xi_alloc_id );

PON_ERROR_DTE ngpon_enable_alloc_id_by_index ( uint32_t xi_alloc_index, bdmf_boolean enable, bdmf_boolean save_mask) ;

static PON_ERROR_DTE misc_cfg(uint32_t def_preamble0_value, uint32_t def_preamble1_value, ngpon_tx_profile_profile_ctrl *profile_ctrl, uint32_t alloc_cfg1,
                uint32_t start_size, ngpon_tx_cfg_func_en *tx_status, uint8_t speed, uint8_t standard, uint8_t txen);

/* Converts array of 4 bytes into word (incase memcpy is not good due to Big Little/Endian issues) */
static void bytes_to_word ( uint8_t * xi_byte_array, uint32_t* xo_word )
{

  uint32_t  * xi_word_p = (uint32_t *) xi_byte_array ;

  /* To write to the register : network order to ARM's Little Endian  */

    *xo_word = be32_to_cpu ( *xi_word_p ) ;
}


/*
 * The function sets the stack to operate in one of 3 modes:
 *    NGPON_MODE_NGPON2_10G  - symmetric 10G US and 10G DS NGPON2
 *    NGPON_MODE_NGPON2_2_5G - asymmetric 2.5G US 10G DS NGPON2
 *    NGPON_MODE_XGPON       - XGPON ( 2.5G US 10G DS )
 *    NGPON_MODE_XGS         - symmetric 10G US and 10G DS NGPON2 w/o NGPON2-specific PLOAMs
 *
 * Requires _link_reset() to apply new stack mode to the HW
 */
void ngpon_set_stack_mode (PON_MAC_MODE stack_mode, const uint32_t num_tconts)
{
  p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Stack mode is %d  ", stack_mode) ;

  g_xgpon_db.onu_params.stack_mode = stack_mode;
  switch (stack_mode)
  {
    case NGPON_MODE_NGPON2_10G:
      g_xgpon_db.rx_params.rx_mac_mode = NGPON_MODE_NGPON2_10G;
      g_xgpon_db.tx_params.tx_line_rate = NGPON_US_LINE_RATE_10G;
      g_xgpon_db.tx_params.tx_frame_length = NGPON_US_FRAME_LENGTH_10G;
      g_xgpon_db.tx_params.tx_timeline_offset = NGPON_TX_DEFAULT_TIMELINE_OFFSET_NGPON2;
    break;

    case NGPON_MODE_NGPON2_2_5G:
      g_xgpon_db.rx_params.rx_mac_mode = NGPON_MODE_NGPON2_10G;
      g_xgpon_db.tx_params.tx_line_rate = NGPON_US_LINE_RATE_2_5G;
      g_xgpon_db.tx_params.tx_frame_length = NGPON_US_FRAME_LENGTH_2_5G;
      g_xgpon_db.tx_params.tx_timeline_offset = NGPON_TX_DEFAULT_TIMELINE_OFFSET_NGPON2;
    break;

    case NGPON_MODE_XGPON:
      g_xgpon_db.rx_params.rx_mac_mode = NGPON_MODE_XGPON;
      g_xgpon_db.tx_params.tx_line_rate = NGPON_US_LINE_RATE_2_5G;
      g_xgpon_db.tx_params.tx_frame_length = NGPON_US_FRAME_LENGTH_2_5G;
      g_xgpon_db.tx_params.tx_timeline_offset = NGPON_TX_DEFAULT_TIMELINE_OFFSET_XGPON;
      /*
       * PLOAMs not expected in XGPON mode are considered to be received 
       */
      g_xgpon_db.link_params.system_profile.system_profile_received = BDMF_TRUE;
      g_xgpon_db.link_params.ch_profile.channel_profile_received = BDMF_TRUE;
    break;

    case NGPON_MODE_XGS:
      g_xgpon_db.rx_params.rx_mac_mode = NGPON_MODE_NGPON2_10G;
      g_xgpon_db.tx_params.tx_line_rate = NGPON_US_LINE_RATE_10G;
      g_xgpon_db.tx_params.tx_frame_length = NGPON_US_FRAME_LENGTH_10G;
      g_xgpon_db.tx_params.tx_timeline_offset = NGPON_TX_DEFAULT_TIMELINE_OFFSET_NGPON2;
      /*
       * PLOAMs not expected in XGPON mode are considered to be received 
       */
      g_xgpon_db.link_params.system_profile.system_profile_received = BDMF_TRUE;
      g_xgpon_db.link_params.ch_profile.channel_profile_received = BDMF_TRUE;
    break;

    case NGPON_MODE_ILLEGAL:
    default:
      p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Illegal mode %d Stack will be configured to work in XGPON mode !", stack_mode) ;
      g_xgpon_db.rx_params.rx_mac_mode = NGPON_MODE_XGPON;
      g_xgpon_db.tx_params.tx_line_rate = NGPON_US_LINE_RATE_2_5G;
      g_xgpon_db.link_params.system_profile.system_profile_received = BDMF_TRUE;
      g_xgpon_db.link_params.ch_profile.channel_profile_received = BDMF_TRUE;
      g_xgpon_db.tx_params.tx_timeline_offset = NGPON_TX_DEFAULT_TIMELINE_OFFSET_XGPON;
  }

#ifdef CONFIG_BCM_GPON_TODD   
    tod_init_sw(g_xgpon_db.onu_params.stack_mode);
#endif 
    api_pwm_set_sm_stack_mode(stack_mode);
    if (IS_NGPON2(g_xgpon_db.onu_params.stack_mode) ||
       (stack_mode == NGPON_MODE_XGS))
        api_pwm_set_sm_wsleep_mode();
    g_pon_common_database.num_tconts = num_tconts;
}

/*
 * The function gets the stack modes against ngpon_set_stack_mode()
 */
void ngpon_get_stack_mode (PON_MAC_MODE *stack_mode, uint32_t *num_tconts)
{
    if (!stack_mode || !num_tconts)
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "NULL pointer!");
        return;
    }

    *stack_mode = g_xgpon_db.onu_params.stack_mode;
    *num_tconts = g_pon_common_database.num_tconts;
}

static void npon_stack_rogue_onu_detect_init (void)
{
    gl_rogue_onu_detect_cb.get_rogue_onu_detection_params = ngpon_get_rogue_onu_detection_params;
    gl_rogue_onu_detect_cb.set_rogue_onu_detection_params = ngpon_set_rogue_onu_detection_params;
    gl_rogue_onu_detect_cb.cfg_rogue_onu_interrupts = ngpon_cfg_rogue_onu_interrupts;
}


PON_ERROR_DTE ngpon_enable_transmitter ( bdmf_boolean tx_state )
{
  bdmf_boolean transmitter_enable ;
  bdmf_boolean standard ;
  bdmf_boolean speed ;
  PON_ERROR_DTE xgpon_error ;


    xgpon_error = ag_drv_ngpon_tx_cfg_onu_tx_en_get(&transmitter_enable, &standard, &speed);
    if (xgpon_error != PON_NO_ERROR)
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, 
           "Unable to Get Tx state due to Driver error %d !", xgpon_error);
        return xgpon_error;
    }
    standard = (g_xgpon_db.rx_params.rx_mac_mode == NGPON_MODE_XGPON)? 0 : 1;
    speed = 0;
    if (g_xgpon_db.rx_params.rx_mac_mode != NGPON_MODE_XGPON)
    {
       speed = (g_xgpon_db.tx_params.tx_line_rate == NGPON_US_LINE_RATE_2_5G)? 0 : 1;
    }

    xgpon_error = ag_drv_ngpon_tx_cfg_onu_tx_en_set(tx_state, standard, speed);
 
    if (xgpon_error != PON_NO_ERROR)
       p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, 
          "Unable to Set Tx state due to Driver error %d !", xgpon_error);

    return xgpon_error;
}

PON_ERROR_DTE ngpon_set_omci_ctrl_msk (bdmf_boolean is_valid, uint8_t *msk_p)
{
    PON_ERROR_DTE ret = PON_NO_ERROR;

    if (is_valid && 
        (g_xgpon_db.link_params.operation_sm.activation_state != OPERATION_STATE_O5)) 
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, 
           "OMCI-controlled Master Session Key can be set only in O5 state") ;
        ret = PON_ERROR_INVALID_STATE;
    }
    else
    {
        g_xgpon_db.onu_params.msk.omci_ctrl_valid = is_valid ;
        if (is_valid)
        {
            memcpy (g_xgpon_db.onu_params.msk.omci_ctl_msk, msk_p, NGPON_DEFAULT_KEY_SIZE) ;
        }
        ngpon_do_keys_gen ();
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, " Setting keys to HW");
        set_rx_ploam_key (NGPON_ENCRYP_PLOAM_KEY_TYPE_ONU_1);
        set_tx_ploam_key (NGPON_ENCRYP_PLOAM_KEY_TYPE_ONU_1);
    }
    return ret;
}

PON_ERROR_DTE ngpon_get_kek (uint8_t *kek_p)
{
    PON_ERROR_DTE ret = PON_NO_ERROR;

    if (g_xgpon_db.link_params.operation_sm.activation_state == OPERATION_STATE_O5)
    {
        memcpy (kek_p, g_xgpon_db.onu_params.kek_in_bytes, NGPON_DEFAULT_KEY_SIZE) ;
    }
    else
    {
        ret = PON_ERROR_INVALID_STATE;
    }
    return ret;
}

/******************************************************************************/
/*                                                                            */
/* Description:                                                               */
/*                                                                            */
/*   Convert BW allocation count in words into byte count.                    */
/*                                                                            */
/******************************************************************************/
static int ngpon_rx_pm_bwmap_tot_bw_tcont_get(uint32_t ngpon_rx_onu_id, uint32_t *cnt)
{
    uint32_t raw_cnt;
    int rc;
    uint32_t assignable_cntr_id;
    uint16_t grant_size_shift; /* (2 ^ shift) bytes */

    assignable_cntr_id = ngpon_rx_onu_id;

    rc = ag_drv_ngpon_rx_pm_bwmap_tot_bw_tcont_get (assignable_cntr_id, &raw_cnt);

    if ((g_xgpon_db.onu_params.stack_mode == NGPON_MODE_NGPON2_2_5G) ||
        (g_xgpon_db.onu_params.stack_mode == NGPON_MODE_XGPON))
    {
        grant_size_shift = 2; /* 2 ^ 2 = 4 bytes */
    }
    else
    {
        grant_size_shift = 4; /* 2 ^ 4 = 16 bytes */
    }

    *cnt = raw_cnt << grant_size_shift;

    return rc;
}

/******************************************************************************/
/*                                                                            */
/* Description:                                                               */
/*                                                                            */
/*   XGPON modes use direct mapping of of TCONTs 0..7 to corresponding c      */
/*   counters so there is no need to config mapping registers                 */
/*                                                                            */
/******************************************************************************/
static int ngpon_dummy_cont_to_cntr_map (uint8_t map_cnt0 __attribute__((unused)),
    uint8_t map_cnt1 __attribute__((unused)), 
    uint8_t map_cnt2 __attribute__((unused)),
    uint8_t map_cnt3 __attribute__((unused)))
{
    return 0;
}

/******************************************************************************/
/*                                                                            */
/* Description:                                                               */
/*                                                                            */
/*   Get one of 4 last (assignable) counters.                                 */
/*                                                                            */
/******************************************************************************/
static int ngpon_rx_pm_bwmap_num_alloc_tcont_get(uint32_t ngpon_rx_onu_id, uint16_t *cnt)
{
    int rc;
    uint32_t assignable_cntr_id;

    assignable_cntr_id = ngpon_rx_onu_id;

    rc = ag_drv_ngpon_rx_pm_bwmap_num_alloc_tcont_get (assignable_cntr_id, cnt);

    return rc;
}

static int g_enforce_long_preamble = 0;

/******************************************************************************/
/*                                                                            */
/* Description:                                                               */
/*                                                                            */
/*   Gets the long preamble state from DT                                     */
/*                                                                            */
/******************************************************************************/
static int ngpon_get_enforce_preamble(void)
{
    struct device_node *np = of_find_compatible_node(NULL, NULL, "brcm,ngpon-drv");
    int enforce_long_preamble = 0;

    if (np != NULL)
    {
        enforce_long_preamble = of_property_read_bool(np, "enforce-long-preamble");
    }
    else
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Failed to get long preamble state\n") ;
    }

    return enforce_long_preamble;
}

/******************************************************************************/
/*                                                                            */
/* Description:                                                               */
/*                                                                            */
/*   This function initialize the XGPON ONU software. It allocates the memory */
/* and the RTOS resources, initializes the internal database and all state    */
/* machines.                                                                  */
/*                                                                            */
/******************************************************************************/
bdmf_error_t ngpon_software_init (void)
{
    PON_ERROR_DTE stack_error ;
    uint8_t mac_version_major ;
    uint8_t mac_version_minor ;
    uint32_t mac_date ;
    uint8_t  tcont_id ;
    bdmf_boolean standard ;
    bdmf_boolean speed ;
    PON_ERROR_DTE xgpon_error ;
    bdmf_boolean transmitter_enable ;
    PON_PWM_CBS xi_cbs;
    PON_PWM_ERR err_pwm;
    PON_BW_MON_LL_ACC bw_mon_hal_func = {
      ngpon_dummy_cont_to_cntr_map,
      ngpon_rx_pm_bwmap_tot_bw_tcont_get,
      ngpon_rx_pm_bwmap_num_alloc_tcont_get,
      ngpon_start_bw_recording,
      ngpon_stop_bw_recording,
      ngpon_read_bw_record,
      ngpon_get_fec_from_burst_profile
    } ;

    p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "start %s", __FUNCTION__ ) ;

    /* Check software state */
    if ( g_software_state == NGPON_SOFTWARE_STATE_INITIALIZED ) 
    {
        return NGPON_ERROR_SOFTWARE_ALREADY_INITIALIZED;
    }

    init_globals();

    /* OS frequency */
    g_xgpon_db.os_resources.os_frequency = bdmf_get_cpu_frequency () ;
    
    /* Allocate OS resources */
    stack_error = create_os_resources ( ) ;
    if ( stack_error != BDMF_ERR_OK )
        return stack_error;

    stack_error = ag_drv_ngpon_rx_gen_version_get (&mac_version_minor, &mac_version_major, &mac_date) ;
    if (stack_error != PON_NO_ERROR)
        return stack_error ;

    p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,  
        "XGPON MAC version Major-%d Minor-%d Date-0x%08X", 
        mac_version_major, mac_version_minor, mac_date) ;
     
    /* Change software state to initialized */
    g_software_state = NGPON_SOFTWARE_STATE_INITIALIZED ;

    printk(KERN_INFO "Reading from Tx CFG ONU Tx En\n");
    xgpon_error = ag_drv_ngpon_tx_cfg_onu_tx_en_get(&transmitter_enable, &standard, &speed);
    if (xgpon_error != PON_NO_ERROR)
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to Get Tx state due to Driver error %d !", xgpon_error) ;
        return xgpon_error ;
    }

    for (tcont_id = NGPON_TRAFFIC_TCONT_ID_LOW;  tcont_id <= NGPON_TRAFFIC_TCONT_ID_HIGH; tcont_id++)
    {
       stack_error = ag_drv_ngpon_tx_int_ier0_set (tcont_id, BDMF_FALSE) ;
       if (stack_error != PON_NO_ERROR)
       {
          return stack_error ;
       }
    }

    npon_stack_rogue_onu_detect_init();

#ifdef CONFIG_BCM_GPON_TODD   
    ngpon_tod_register_funcs();
#endif 

    xi_cbs.pwm_lcdg_lof_oper = ngpon_lcdg_lof_oper;
    xi_cbs.pwm_send_sr_ploam = ngpon_send_sleep_request_ploam;
    xi_cbs.pwm_rx_traffic_oper = ngpon_rx_traffic_oper;

    err_pwm = api_pwm_init(&xi_cbs); 
    if (err_pwm != PON_PWM_ERR_OK )
    {
        return PON_GENERAL_ERROR;
    }

    bw_mon_low_level_setup(&bw_mon_hal_func);

    if ((g_enforce_long_preamble = ngpon_get_enforce_preamble()))
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "\n\n Long preamble: %s\n\n", __FUNCTION__ ) ;
        g_xgpon_db.physic_params.transceiver_dv_setup_length = 3;
        g_xgpon_db.physic_params.transceiver_dv_hold_length = 5;
        g_xgpon_db.physic_params.transceiver_dv_setup_pattern_src = 1;
        g_xgpon_db.physic_params.transceiver_dv_hold_pattern_src = 1;

        g_xgpon_db.physic_params.transceiver_dv_setup_pattern = 0xFFFFFFFF;
        g_xgpon_db.physic_params.transceiver_dv_hold_pattern = 0xFFFFFFFF;
    }

    p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "Done") ;

    return BDMF_ERR_OK;
}


/******************************************************************************/
/*                                                                            */
/* Description:                                                               */
/*                                                                            */
/*   Create all operation system resources.                                   */
/*                                                                            */
/******************************************************************************/
bdmf_error_t create_os_resources(void)
{
    bdmf_error_t resource_error;

    p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, "start %s", __FUNCTION__);

    /* Create task queues */
    /* PON -task queue - special queue containing the actual message */
    resource_error = bdmf_queue_create(&g_xgpon_db.os_resources.pon_messages_queue_id, 
        NGPON_QUEUE_LENGTH, sizeof(NGPON_MESSAGE));
    if (resource_error != BDMF_ERR_OK)
    {
        release_os_resources();
        return NGPON_ERROR_OS_ERROR;
    }

    bdmf_timer_init(&g_xgpon_db.os_resources.to1_timer_id, 
        p_pon_to1_timer_callback, 0);
    bdmf_timer_init(&g_xgpon_db.os_resources.to2_timer_id, 
        (bdmf_timer_cb_t) p_pon_to2_timer_callback, 0);
    bdmf_timer_init(&g_xgpon_db.os_resources.tk4_timer_id, 
        (bdmf_timer_cb_t) p_pon_tk4_timer_callback, 0);
    bdmf_timer_init(&g_xgpon_db.os_resources.tk5_timer_id, 
        (bdmf_timer_cb_t) p_pon_tk5_timer_callback, 0);
    bdmf_timer_init(&g_xgpon_db.os_resources.dwell_timer_id, 
        (bdmf_timer_cb_t) p_pon_dwell_timer_callback, 0);
    bdmf_timer_init(&g_xgpon_db.os_resources.ds_sync_check_timer_id, 
        (bdmf_timer_cb_t) p_pon_ds_sync_check_timer_callback, 0);
    bdmf_timer_init(&g_xgpon_db.os_resources.sn_ploam_gen_timer_id, 
        (bdmf_timer_cb_t) p_pon_sn_ploam_gen_timer_callback, 0);
    bdmf_timer_init(&g_xgpon_db.os_resources.toz_timer_id, 
        (bdmf_timer_cb_t)toz_timer_callback, 0);
    bdmf_timer_init(&g_xgpon_db.os_resources.to3_timer_id, 
        (bdmf_timer_cb_t)to3_timer_callback, 0);
    bdmf_timer_init(&g_xgpon_db.os_resources.to4_timer_id, 
        (bdmf_timer_cb_t)to4_timer_callback, 0);
    bdmf_timer_init(&g_xgpon_db.os_resources.to5_timer_id, 
        (bdmf_timer_cb_t)to5_timer_callback, 0);

#ifdef G989_3_AMD1
    g_xgpon_db.os_resources.tcpi_timer_is_running = BDMF_FALSE;
    bdmf_timer_init(&g_xgpon_db.os_resources.tcpi_timer_id, 
        (bdmf_timer_cb_t)tcpi_timer_callback, 0);
#endif

#ifdef SUPPORT_TO6
    bdmf_timer_init(&g_xgpon_db.os_resources.to6_timer_id, (bdmf_timer_cb_t)to6_timer_callback, 0);
#endif

    /* Create PWM Watchful Sleep Monitor timer */
    bdmf_timer_init(&g_xgpon_db.os_resources.ws_mon_timer_id, ws_us_mon_timer_callback, 0);

    /* Create Pon task */
    init_completion(&ngpon_pon_task_exited);
    resource_error = bdmf_task_create("NGPON",
        g_xgpon_db.os_resources.pon_task_priority,
        g_xgpon_db.os_resources.stack_size, (void *)ngpon_pon_task,
        NULL, &g_xgpon_db.os_resources.pon_task_id);

    if (resource_error !=  BDMF_ERR_OK)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
            "OS error while spawning 'NGPON' task: %d", resource_error);
        return NGPON_ERROR_OS_ERROR;
    }

    p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
        "finish %s", __FUNCTION__ );
#ifndef SIM_ENV
    spin_lock_init(&lock_ploam_list);
    INIT_LIST_HEAD(&us_ploam_list);
#endif
    return BDMF_ERR_OK;
}

/******************************************************************************/
/*                                                                            */
/* Description:                                                               */
/*                                                                            */
/*   Delete all operation system resources.                                   */
/*                                                                            */
/******************************************************************************/
bdmf_error_t release_os_resources ( void )
{
    bdmf_error_t resource_error ;   

    p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "start %s", __FUNCTION__) ;
        
    /**********************/
    /* Delete the tasks   */
    /**********************/
    if (g_xgpon_db.os_resources.pon_task_id != 0)
    {
        resource_error = send_message_to_pon_task(PON_EVENT_TERMINATE);
        if (resource_error != 0)
        {
            p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
                "OS error while sending PON_EVENT_TERMINATE: %d", resource_error);
            return PON_ERROR_OS_ERROR;        
        }
        wait_for_completion(&ngpon_pon_task_exited);
        g_xgpon_db.os_resources.pon_task_id = 0 ;
    }

    /* Stop all timers BEFORE deleting the message queue */
    /* Delete TO1 timer */
    bdmf_timer_delete(&g_xgpon_db.os_resources.to1_timer_id);
    /* Delete TO2 timer */
    bdmf_timer_delete(&g_xgpon_db.os_resources.to2_timer_id);
#ifdef SUPPORT_TO6
    /* Delete TO6 timer */
    bdmf_timer_delete(&g_xgpon_db.os_resources.to6_timer_id);
#endif
    /* Delete TK4 timer */
    bdmf_timer_delete(&g_xgpon_db.os_resources.tk4_timer_id);
    /* Delete TK5 timer */
    bdmf_timer_delete(&g_xgpon_db.os_resources.tk5_timer_id);
    bdmf_timer_delete(&g_xgpon_db.os_resources.toz_timer_id);
    bdmf_timer_delete(&g_xgpon_db.os_resources.to3_timer_id);
    bdmf_timer_delete(&g_xgpon_db.os_resources.to4_timer_id);
    bdmf_timer_delete(&g_xgpon_db.os_resources.to5_timer_id);
    bdmf_timer_delete(&g_xgpon_db.os_resources.dwell_timer_id);
    bdmf_timer_delete(&g_xgpon_db.os_resources.ds_sync_check_timer_id);
    bdmf_timer_delete(&g_xgpon_db.os_resources.sn_ploam_gen_timer_id);
#ifdef G989_3_AMD1
    g_xgpon_db.os_resources.tcpi_timer_is_running = BDMF_FALSE;
    bdmf_timer_delete(&g_xgpon_db.os_resources.tcpi_timer_id);
#endif
    bdmf_timer_delete(&g_xgpon_db.os_resources.ws_mon_timer_id);


    /**********************/
    /* Delete task queues */
    /**********************/
    resource_error = bdmf_queue_delete(&g_xgpon_db.os_resources.pon_messages_queue_id);
    if (resource_error !=  BDMF_ERR_OK)
    {
       p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, "OS error while deleting the 'NGPON' task queue: %d", resource_error);
       return NGPON_ERROR_OS_ERROR;
    }
    memset(&g_xgpon_db.os_resources.pon_messages_queue_id, 0,
             sizeof(g_xgpon_db.os_resources.pon_messages_queue_id));

    p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, "finish %s", __FUNCTION__ );

    return BDMF_ERR_OK;
}

PON_ERROR_DTE ngpon_enable_alloc_id_by_index ( uint32_t xi_alloc_index, bdmf_boolean enable, bdmf_boolean save_mask )
{
    PON_ERROR_DTE xgpon_error = PON_NO_ERROR ;
    uint32_t      tcont_en_mask = 0 ;
    uint8_t       tcont_aux_en_mask = 0 ;

    if ( xi_alloc_index < BITS_PER_WORD)
    {

      xgpon_error = ag_drv_ngpon_rx_bwmap_trfc_allocid_en1_get( &tcont_en_mask ); 
      if ( xgpon_error != PON_NO_ERROR )
        {
          p_log ( ge_onu_logger.sections.stack.downstream_ploam.general_id,
                  "Unable to Get bitmask at HW. error %lu",xgpon_error);
          return ( xgpon_error ) ;
        }


      if ( enable )
         tcont_en_mask |= (1 << xi_alloc_index) ;
      else
         tcont_en_mask &= ~(1 << xi_alloc_index) ;

      xgpon_error = ag_drv_ngpon_rx_bwmap_trfc_allocid_en1_set( tcont_en_mask ); 
      if (xgpon_error != PON_NO_ERROR)
        {
          p_log ( ge_onu_logger.sections.stack.downstream_ploam.general_id,
                  "Unable to Enable at HW. error %lu",xgpon_error);
          return (xgpon_error);
        }
        if (save_mask)
            g_xgpon_db.onu_params.xi_alloc_bitmap = 
                (g_xgpon_db.onu_params.xi_alloc_bitmap & 0xFFFFFFFF00000000) | (uint64_t)tcont_en_mask;
    }
    else  if ( xi_alloc_index <= NGPON_TRAFFIC_TCONT_ID_HIGH )
    {
      xgpon_error = ag_drv_ngpon_rx_bwmap_trfc_allocid_en2_get( &tcont_aux_en_mask ); 
      if (xgpon_error != PON_NO_ERROR)
        {
          p_log ( ge_onu_logger.sections.stack.downstream_ploam.general_id,
                  "Unable to Get at HW. error %lu",xgpon_error);
          return (xgpon_error);
        }

      if ( enable )
         tcont_aux_en_mask |= (1 << ( xi_alloc_index - BITS_PER_WORD )) ;
      else
         tcont_aux_en_mask &= ~(1 << ( xi_alloc_index - BITS_PER_WORD )) ;
 
      xgpon_error = ag_drv_ngpon_rx_bwmap_trfc_allocid_en2_set( tcont_aux_en_mask ); 
      if (xgpon_error != PON_NO_ERROR)
        {
          p_log ( ge_onu_logger.sections.stack.downstream_ploam.general_id,
                  "Unable to Enable at HW. error %lu",xgpon_error);
          return (xgpon_error) ;
        }
      if (save_mask)
        g_xgpon_db.onu_params.xi_alloc_bitmap = 
            (g_xgpon_db.onu_params.xi_alloc_bitmap & 0xFFFFFFFF) | ((uint64_t)(tcont_aux_en_mask) << 32);
    }
    else
    {
          p_log ( ge_onu_logger.sections.stack.downstream_ploam.general_id,
                  "Illegal Alloc ID index %lu", xi_alloc_index );
          return ( BDMF_ERR_PARM ) ;
    }
    return (PON_NO_ERROR) ;
}

PON_ERROR_DTE ngpon_enable_alloc_id_and_tcont ( PON_TCONT_ID_DTE xi_tcont_id ,uint32_t xi_alloc_index, PON_ALLOC_ID_DTE xi_alloc_id )
{
    PON_ERROR_DTE xgpon_error ;
    uint8_t       assoc_alloc_id_tcont_id_reg_idx = 0;
    uint8_t       assoc_alloc_id_tcont_id_in_reg ;
    uint8_t       tcont_num[NGPON_NUM_OF_TCONT_AT_ALLOC_INDEX_ARRAY] ;


    /* ALLOC index to Alloc ID */
    xgpon_error = ag_drv_ngpon_rx_bwmap_trfc_allocid_set (xi_alloc_index, xi_alloc_id);
    if (xgpon_error != PON_NO_ERROR)
    {
         p_log ( ge_onu_logger.sections.stack.downstream_ploam.general_id,
                 "Unable to set_alloc_id at HW. error %lu",xgpon_error);
         return ( xgpon_error ) ;
    }

   /* Enable ALLOC ID  */
    xgpon_error = ngpon_enable_alloc_id_by_index (xi_alloc_index, BDMF_TRUE, BDMF_TRUE);
    if (xgpon_error != PON_NO_ERROR)
    {
       p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to get rx_bwmap_trfc_tcnt_assoc  due to Driver errorEnable alloc ID %d !", xgpon_error ) ;
    }

    /* Associate the ALLOC Id to a TCONT   */

    assoc_alloc_id_tcont_id_reg_idx = xi_alloc_index / 4 ; /* 4 alloc ids per register */
    assoc_alloc_id_tcont_id_in_reg = xi_alloc_index % 4 ;
 
    xgpon_error = ag_drv_ngpon_rx_bwmap_trfc_tcnt_assoc_get( assoc_alloc_id_tcont_id_reg_idx,
                                                             &tcont_num[0], &tcont_num[1], &tcont_num[2], &tcont_num[3] ) ;
    if (xgpon_error != PON_NO_ERROR)
    {
       p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to get rx_bwmap_trfc_tcnt_assoc  due to Driver error %d !", xgpon_error ) ;
    }

    tcont_num[assoc_alloc_id_tcont_id_in_reg] = xi_tcont_id ;   /* index is always in range 0..3 */
    xgpon_error = ag_drv_ngpon_rx_bwmap_trfc_tcnt_assoc_set( assoc_alloc_id_tcont_id_reg_idx,
                                                             tcont_num[0], tcont_num[1], tcont_num[2], tcont_num[3] ) ;
    if (xgpon_error != PON_NO_ERROR)
    {
       p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to set rx_bwmap_trfc_tcnt_assoc  due to Driver error %d !", xgpon_error ) ;
    }

    xgpon_error =  ag_drv_ngpon_tx_cfg_tcont_to_onu_id_map_set (xi_tcont_id, NGPON_ONU_INDEX_ONU_0) ;
    if ( PON_NO_ERROR != xgpon_error ) 
    {
        p_log ( ge_onu_logger.sections.stack.downstream_ploam.unknown_message_id,
                "Unable to set ONU to T-CONT mapping in Tx. error %lu",xgpon_error);
     }

    return (PON_NO_ERROR) ;
}

void ngpon_config_alloc_id ( NGPON_ASSIGN_ALLOC_ID_INDICATION_PARAMS assign_alloc_id_struct )
{
    uint32_t        table_index = 0 ;
    uint32_t        alloc_index = 0 ;
    uint32_t        empty_index = 0 ;
    PON_ERROR_DTE   xgpon_error = PON_NO_ERROR;
    bdmf_boolean  alloc_id_found = BDMF_FALSE;

    /*    uint32_t        int_lock_key ; */

    /* Check range of alloc-id */
    if ( !NGPON_ALLOC_ID_IN_RANGE( assign_alloc_id_struct.alloc_id ) )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Alloc-ID out of range: %d !", assign_alloc_id_struct.alloc_id ) ;
        return  ;
    }


    /* Search for this alloc id in the alloc table - index 0 is reserved for default ALLOC ID */
    for ( table_index = 0 ; table_index < NGPON_MAX_NUM_OF_TRAFFIC_TCONT_IDS ; table_index++ )
    {
        if ( g_xgpon_db.tconts_table [ table_index ].alloc_id == assign_alloc_id_struct.alloc_id )
        {
            alloc_id_found =BDMF_TRUE ;
            alloc_index = table_index ;
            p_log ( ge_onu_logger.sections.stack.debug.general_id,
                    "Found Alloc-ID %d at SW T-CONT table index = %d",
                    assign_alloc_id_struct.alloc_id ,table_index ) ;
            break ;
        }
    }


    /* Assign operation */
    if ( assign_alloc_id_struct.assign_flag == BDMF_TRUE )
    {
        /* if the alloc id already appears in the table */
        if ( alloc_id_found == BDMF_TRUE )
        {
            /* if this alloc already assign by the OLT */
            if ( g_xgpon_db.tconts_table [ alloc_index ].assign_alloc_valid_flag == BDMF_TRUE )
            {
                p_log ( ge_onu_logger.sections.stack.debug.general_id,
                        "Alloc-ID %d already assigned\n",
                        g_xgpon_db.tconts_table [ alloc_index ].alloc_id ) ;
               goto clean_up ;
            }
            else
            {
                /* If a TCONT is already associated to this Alloc, update the HW table */
                if ( g_xgpon_db.tconts_table [ alloc_index ].config_tcont_valid_flag == BDMF_TRUE )
                {
                   xgpon_error = ngpon_enable_alloc_id_and_tcont ( g_xgpon_db.tconts_table [ alloc_index ].tcont_id ,
                                                      alloc_index, assign_alloc_id_struct.alloc_id );
                   if ( PON_NO_ERROR != xgpon_error ) 
                   {
                        p_log ( ge_onu_logger.sections.stack.downstream_ploam.general_id,
                                "Unable to set_alloc_id at HW. error %lu",xgpon_error);
                        goto clean_up ;
                   }
                   g_xgpon_db.tconts_table [ alloc_index ].assign_alloc_valid_flag = BDMF_TRUE ;
                   p_log ( ge_onu_logger.sections.stack.debug.general_id,
                             "Added Alloc-ID %lu at T-CONT Table Index %d for TCONT ID %d",
                              assign_alloc_id_struct.alloc_id, alloc_index ,
                              g_xgpon_db.tconts_table [ alloc_index ].tcont_id ) ;
                }
                /* error  - the alloc appear in the table but not associate to any tcont */
                else
                {
                    p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                             "The alloc  %d appears in the Alloc-IDs table but not associate to any T-CONT !", assign_alloc_id_struct.alloc_id ) ;
                    goto clean_up ;
                }

            }
        }
        /* The alloc does not appear in the TCONT Table table */
        else
        {
            /* Find empty entry in the tcont table - index 0 is reserved for default ALLOC ID */
            for ( empty_index = 1 ; empty_index < NGPON_MAX_NUM_OF_TRAFFIC_TCONT_IDS ; empty_index++ )
            {
                if ( ( g_xgpon_db.tconts_table [ empty_index ].assign_alloc_valid_flag == BDMF_FALSE ) &&
                     ( g_xgpon_db.tconts_table [ empty_index ].config_tcont_valid_flag == BDMF_FALSE ) )
                {
                    break;
                }
            }

            if ( NGPON_MAX_NUM_OF_TRAFFIC_TCONT_IDS <= empty_index ) 
            {
                p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                        "Alloc ID table is full - Unable to configure Alloc-ID %d", 
                        assign_alloc_id_struct.alloc_id ) ;
                goto clean_up ;
            }

            /* Assign the Alloc to a Dummy TCONT (last Traffic TCONT so it can answer with idle XGEMs to allocations*/
            xgpon_error = ngpon_enable_alloc_id_and_tcont ( NGPON_DUMMY_TCONT_ID_VALUE ,
                                                            empty_index, assign_alloc_id_struct.alloc_id );
            if ( PON_NO_ERROR != xgpon_error ) 
            {
                 p_log ( ge_onu_logger.sections.stack.downstream_ploam.general_id,
                         "Unable to set_alloc_id at HW. error %lu",xgpon_error);
                 goto clean_up ;
            }
            
            p_log ( ge_onu_logger.sections.stack.debug.general_id,
                      "Added Alloc id %lu at T-CONT Table Index %d for T-CONT %d",
                       assign_alloc_id_struct.alloc_id, empty_index ,
                       NGPON_DUMMY_TCONT_ID_VALUE ) ;

            g_xgpon_db.tconts_table [ empty_index ].alloc_id = assign_alloc_id_struct.alloc_id ;
            g_xgpon_db.tconts_table [ empty_index ].assign_alloc_valid_flag = BDMF_TRUE ;
            g_xgpon_db.tconts_table [ empty_index ].tcont_id = NGPON_DUMMY_TCONT_ID_VALUE ;
            g_xgpon_db.tconts_table [ empty_index ].config_tcont_valid_flag = BDMF_FALSE ;
        }
    }
    /* Deassign operation*/
    else
    {

        /* if alloc id appear in the table */
        if ( ( alloc_id_found == BDMF_TRUE ) && 
             ( g_xgpon_db.tconts_table [ alloc_index ].assign_alloc_valid_flag == BDMF_TRUE ) )
        {
            /* Disable the alloc at the HW table  */
           xgpon_error = ngpon_enable_alloc_id_by_index (alloc_index, BDMF_FALSE, BDMF_TRUE ) ;
            if (xgpon_error != PON_NO_ERROR)
            {
                p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                         "Unable to write Alloc-ID- %d at table  due to Driver error !", g_xgpon_db.tconts_table [ alloc_index ].alloc_id ) ;
                goto clean_up ;
            }
            /* If there is tcont that assigned to this alloc dont remove the alloc just update his flag */
            if (g_xgpon_db.tconts_table [ alloc_index ].config_tcont_valid_flag == BDMF_FALSE )
            {
                g_xgpon_db.tconts_table [ alloc_index ].alloc_id = NGPON_ALLOC_ID_NOT_ASSIGNED ;
            }
            g_xgpon_db.tconts_table [ alloc_index ].assign_alloc_valid_flag = BDMF_FALSE ;

        }
        /* if the alloc not assign yet */
        else
        {
            /* Log */
            p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                     "Unable to deallocate Alloc-ID - %d , the alloc was not assign yet!",
                     g_xgpon_db.tconts_table [ alloc_index ].alloc_id ) ;

            goto clean_up ;
        }
    }


clean_up:  

    xgpon_error = PON_NO_ERROR ;
}


PON_ERROR_DTE  ngpon_assign_tcont ( PON_TCONT_ID_DTE xi_tcont_id, PON_ALLOC_ID_DTE xi_alloc_id )
{
#if 0
    STT_ERROR_DTE  stt_error ;
#endif
    /*    uint32_t     int_lock_key ; */
    PON_ERROR_DTE xgpon_error = PON_NO_ERROR ;
    uint32_t     index       = 0 ;
    uint32_t     tcont_index = 0 ;
    uint32_t     alloc_index = 0 ;
    uint32_t     empty_index = 0 ;
    bdmf_boolean    tcont_found_in_table = BDMF_FALSE ;
    bdmf_boolean    alloc_found_in_table = BDMF_FALSE ;


    /* Verify that the stack is initialized - TBD */

    if ( xi_tcont_id > NGPON_TRAFFIC_TCONT_ID_HIGH ) 
          return NGPON_ERROR_TCONT_ID_OUT_OF_RANGE ;

    /* Lookup  tcont-id and alloc-id in the table */
    for ( index = 0 ; index < NGPON_MAX_NUM_OF_TRAFFIC_TCONT_IDS ; index++ )
    {
        if ( ( g_xgpon_db.tconts_table [ index ].assign_alloc_valid_flag == BDMF_TRUE )||
             ( g_xgpon_db.tconts_table [ index ].config_tcont_valid_flag == BDMF_TRUE ) )
        {
            if ( g_xgpon_db.tconts_table [ index ].tcont_id == xi_tcont_id )
            {
                tcont_found_in_table = BDMF_TRUE ;
                tcont_index = index ;
            }

            if ( g_xgpon_db.tconts_table [ index ].alloc_id == xi_alloc_id )
            {
                alloc_found_in_table = BDMF_TRUE ;
                alloc_index = index ;
            }
        }
    }
    /* Tcont is already in the table - return error */
    if (  ( tcont_found_in_table == BDMF_TRUE ) &&
          ( g_xgpon_db.tconts_table [ alloc_index ].tcont_id != NGPON_DUMMY_TCONT_ID_VALUE ) )
    {
        if (  g_xgpon_db.tconts_table [ tcont_index ].config_tcont_valid_flag == BDMF_TRUE ) 
        {
            p_log ( ge_onu_logger.sections.stack.debug.general_id,
                     "T-CONT %lu is already assigned to Alloc-ID %d",
                     g_xgpon_db.tconts_table [ tcont_index ].tcont_id,
                     g_xgpon_db.tconts_table [ tcont_index ].alloc_id ) ;
            xgpon_error = NGPON_ERROR_TCONT_IS_ALREADY_CONFIGURED ;
            goto clean_up ;
        }
        else
        {
            p_log ( ge_onu_logger.sections.stack.debug.general_id,
                     "T-CONT %lu is associate to another Alloc-ID %lu  ",
                     xi_tcont_id , g_xgpon_db.tconts_table [ tcont_index ].alloc_id ) ;
            xgpon_error = NGPON_ERROR_INVALID_STATE ;
            goto clean_up ;
        }

    }

    /* If the alloc appears in the table */
    if ( alloc_found_in_table == BDMF_TRUE )
    {
        /* check if this alloc already associate to another tcont*/
        if ( g_xgpon_db.tconts_table [ alloc_index ].config_tcont_valid_flag == BDMF_TRUE )
        {
            p_log ( ge_onu_logger.sections.stack.debug.general_id,
                    "Alloc-ID %lu already assigned to T %d",
                    xi_alloc_id,
                    g_xgpon_db.tconts_table [ alloc_index ].tcont_id ) ;
            xgpon_error = NGPON_ERROR_ALLOC_ALREADY_ASSIGN_TO_ANOTHER_TCONT ;
            goto clean_up ;
        }
        else
        {
            /* If the alloc appears in the table and has no tcont associate nor assign alloc flag - wrong state */
            if ( ( g_xgpon_db.tconts_table [ alloc_index ].assign_alloc_valid_flag == BDMF_FALSE ) &&
                 ( g_xgpon_db.tconts_table [ alloc_index ].tcont_id != NGPON_DUMMY_TCONT_ID_VALUE ) )
            {
                xgpon_error = NGPON_ERROR_INVALID_STATE ;

                goto clean_up ;
            }
            else
            {
                /* Alloc Id was already assigned by the OLT - we need to enable all HW RX/TX tables */
                xgpon_error = ngpon_enable_alloc_id_and_tcont ( xi_tcont_id , alloc_index, xi_alloc_id );
                if (PON_NO_ERROR != xgpon_error) 
                {
                     p_log ( ge_onu_logger.sections.stack.downstream_ploam.general_id,
                             "Unable to set_alloc_id at HW. error %lu",xgpon_error);
                     goto clean_up;
                }
                g_xgpon_db.tconts_table [ alloc_index ].assign_alloc_valid_flag = BDMF_TRUE ;
                p_log ( ge_onu_logger.sections.stack.debug.general_id,
                        "Added Alloc-ID %lu at T-CONT Table Index %d for T-CONT %d",
                         xi_alloc_id, alloc_index , xi_tcont_id ) ;
                g_xgpon_db.tconts_table [ alloc_index ].tcont_id = xi_tcont_id ;
                g_xgpon_db.tconts_table [ alloc_index ].config_tcont_valid_flag = BDMF_TRUE ;
            }
        }
    }

    /* if the alloc and the tcont are not in the table */
    else
    {
        for ( empty_index = 0 ; empty_index < NGPON_MAX_NUM_OF_TCONT_IDS ; empty_index++ )
        {
            if ( ( g_xgpon_db.tconts_table [ empty_index ].assign_alloc_valid_flag == BDMF_FALSE ) &&
                 ( g_xgpon_db.tconts_table [ empty_index ].config_tcont_valid_flag == BDMF_FALSE ) )
            {
                break;
            }
        }

        if ( empty_index >= NGPON_MAX_NUM_OF_TCONT_IDS )
        {            
            xgpon_error = NGPON_ERROR_TX_TCONT_TABLE_IS_FULL ;
            goto clean_up ;
        }

        /* add tcont to data base */
        g_xgpon_db.tconts_table [ empty_index ].alloc_id = xi_alloc_id ;
        g_xgpon_db.tconts_table [ empty_index ].tcont_id = xi_tcont_id ;
        g_xgpon_db.tconts_table [ empty_index ].config_tcont_valid_flag =  BDMF_TRUE ;
        
        xgpon_error = ngpon_enable_alloc_id_and_tcont ( xi_tcont_id , empty_index, xi_alloc_id );
    }

clean_up:  
    /* Enable interrupt */
    return ( xgpon_error ) ;
}


PON_ERROR_DTE ngpon_config_xgem_flow(PON_FLOW_ID_DTE xi_flow_id,
    NGPON_XGEM_PORT_ID xi_port_id, PON_FLOW_PRIORITY_DTE xi_priority, 
    NGPON_ENCRYPTION_RING xi_encrypt, bdmf_boolean xi_crc_enable)    
{
    PON_ERROR_DTE xgpon_error;
    uint32_t flow_id_index;
    ngpon_rx_assign_flow flow;

    /*
     * Since the encryption ring configuration is provided in the MIB format:
     *     0 - unencrypted
     *     1 - unicast encryption (bidirectional)
     *     2 - multicast encryption at this GEM
     *     3 - unicast encryption (downstream only)
     *  while the register shall be set to:
     *     0 - ONU#1 key set
     *     1 - ONU#2 key set
     *     2 - multicast key set
     *     3 - plain text (no encryption)
     *  the mapping is provided by the following table
     */
    static uint8_t enc_ring_to_reg_mapping[] = {
      3, /* unencrypted */
      0, /* unicast encryption, we _always_ use keys of ONU #1 */
      2, /* multicast key set */
      0  /* unicast encryption, downstream only - but here the downstream is configured , we _always_ use keys of ONU #1 */
         /* distinction between ucast and ucast_ds is lost, not recorded here, this is ds only */
    } ;


    if (!NGPON_XGEM_FLOW_ID_IN_RANGE(xi_flow_id))
        return NGPON_ERROR_XGEM_FLOW_ID_OUT_OF_RANGE;

    if (!NGPON_XGEM_PORT_ID_IN_RANGE( xi_port_id))
        return NGPON_ERROR_XGEM_PORT_ID_OUT_OF_RANGE;
                
    for (flow_id_index = 0; flow_id_index < NGPON_MAX_NUM_OF_XGEM_FLOW_IDS; flow_id_index ++) 
    {
        if (xi_port_id == g_xgpon_db.ds_xgem_flow_table[flow_id_index].xgem_port_id &&
            g_xgpon_db.ds_xgem_flow_table [flow_id_index].flow_configured && 
            g_xgpon_db.ds_xgem_flow_table[xi_flow_id].enable_flag)
        {
            return NGPON_ERROR_XGEM_PORT_ID_IS_ALREADY_CONFIGURED;
        }
    }

    g_xgpon_db.ds_xgem_flow_table[xi_flow_id].encryption_ring = enc_ring_to_reg_mapping[xi_encrypt];                           
    g_xgpon_db.ds_xgem_flow_table[xi_flow_id].encryption = (xi_encrypt)? BDMF_TRUE : BDMF_FALSE ;
    g_xgpon_db.ds_xgem_flow_table[xi_flow_id].flow_id = xi_flow_id;                             
    g_xgpon_db.ds_xgem_flow_table[xi_flow_id].flow_priority = xi_priority;                          
    g_xgpon_db.ds_xgem_flow_table[xi_flow_id].xgem_port_id = xi_port_id;                           
    g_xgpon_db.ds_xgem_flow_table[xi_flow_id].xgem_port_mask_id = xi_port_id;                           
    g_xgpon_db.ds_xgem_flow_table[xi_flow_id].crc_enable = xi_crc_enable;

    /* Status is set to enable once enable XGEM is called */
    g_xgpon_db.ds_xgem_flow_table [ xi_flow_id ].enable_flag = BDMF_FALSE;

    flow.portid = g_xgpon_db.ds_xgem_flow_table[xi_flow_id].xgem_port_id;
    flow.priority =  g_xgpon_db.ds_xgem_flow_table[xi_flow_id].flow_priority;
    flow.enc_ring = g_xgpon_db.ds_xgem_flow_table[xi_flow_id].encryption_ring; 
    flow.crc_en = g_xgpon_db.ds_xgem_flow_table[xi_flow_id].crc_enable;
    flow.en = g_xgpon_db.ds_xgem_flow_table[xi_flow_id].enable_flag;

    if (OPERATION_STATE_O5 == g_xgpon_db.link_params.operation_sm.activation_state ||
        OPERATION_STATE_O4 == g_xgpon_db.link_params.operation_sm.activation_state)  
    {
        xgpon_error = ag_drv_ngpon_rx_assign_flow_set(
            g_xgpon_db.ds_xgem_flow_table[xi_flow_id].flow_id, &flow);

        if (PON_NO_ERROR != xgpon_error) 
            return xgpon_error;

        p_log(ge_onu_logger.sections.stack.debug.general_id, "assign_flow_set - done");

        g_xgpon_db.ds_xgem_flow_table[xi_flow_id].flow_configured = BDMF_TRUE;
    }

    return PON_NO_ERROR;
}


PON_ERROR_DTE ngpon_control_xgem_flow(PON_FLOW_ID_DTE xi_flow_id, bdmf_boolean  xi_flow_status)
{
    PON_ERROR_DTE         xgpon_error = PON_NO_ERROR;
    ngpon_rx_assign_flow  ngpon_flow;    

    if ( ! NGPON_XGEM_FLOW_ID_IN_RANGE( xi_flow_id ) )
        return NGPON_ERROR_XGEM_FLOW_ID_OUT_OF_RANGE ;

    xgpon_error =  ag_drv_ngpon_rx_assign_flow_get (xi_flow_id, &ngpon_flow );
    if (PON_NO_ERROR != xgpon_error) 
        return xgpon_error ;
    ngpon_flow.en = xi_flow_status ;
    xgpon_error =  ag_drv_ngpon_rx_assign_flow_set (xi_flow_id, &ngpon_flow );
    if (PON_NO_ERROR != xgpon_error) 
        return xgpon_error ;

    g_xgpon_db.ds_xgem_flow_table [ xi_flow_id ].enable_flag  = xi_flow_status ; 

    return ( PON_NO_ERROR ) ;
}


PON_ERROR_DTE ngpon_remove_xgem_flow ( PON_FLOW_ID_DTE xi_flow_id )
{
    PON_ERROR_DTE         xgpon_error = PON_NO_ERROR;
    ngpon_rx_assign_flow  ngpon_flow;    

    if ( ! NGPON_XGEM_FLOW_ID_IN_RANGE( xi_flow_id ) )
        return NGPON_ERROR_XGEM_FLOW_ID_OUT_OF_RANGE ;

    if ( NGPON_XGEM_FLOW_ID_UNASSIGNED == g_xgpon_db.ds_xgem_flow_table [ xi_flow_id ].flow_id ) 
        return NGPON_ERROR_FLOW_ID_IS_NOT_CONFIGURED ;

    xgpon_error =  ag_drv_ngpon_rx_assign_flow_get (xi_flow_id, &ngpon_flow );
    if (PON_NO_ERROR != xgpon_error) 
        return xgpon_error ;
    ngpon_flow.en = BDMF_FALSE ;
    xgpon_error =  ag_drv_ngpon_rx_assign_flow_set (xi_flow_id, &ngpon_flow );
    if (PON_NO_ERROR != xgpon_error) 
        return xgpon_error ;

    g_xgpon_db.ds_xgem_flow_table[xi_flow_id].flow_id = NGPON_XGEM_FLOW_ID_UNASSIGNED ;
    g_xgpon_db.ds_xgem_flow_table[xi_flow_id].xgem_port_id = NGPON_XGEM_PORT_ID_UNASSIGNED ;
    g_xgpon_db.ds_xgem_flow_table[xi_flow_id].enable_flag = BDMF_FALSE ;
    g_xgpon_db.ds_xgem_flow_table[xi_flow_id].flow_configured = BDMF_FALSE ;

    return ( PON_NO_ERROR ) ;
}


PON_ERROR_DTE ngpon_remove_tcont ( PON_TCONT_ID_DTE xi_tcont_id )
{
    PON_ERROR_DTE       xgpon_error = PON_NO_ERROR ;
    uint32_t            alloc_index ;

    for ( alloc_index = 0 ; alloc_index < NGPON_MAX_NUM_OF_TCONT_IDS ; alloc_index ++ ) 
    {
        if ( ( g_xgpon_db.tconts_table [ alloc_index ].tcont_id == xi_tcont_id ) &&
             ( g_xgpon_db.tconts_table [ alloc_index ].config_tcont_valid_flag == BDMF_TRUE ) )
                break;
    }

    if ( alloc_index >= NGPON_MAX_NUM_OF_TCONT_IDS ) 
        return NGPON_ERROR_TCONT_ID_IS_NOT_CONFIGURED ;


    if ( g_xgpon_db.tconts_table [ alloc_index ].assign_alloc_valid_flag == BDMF_TRUE )
    {
        
        /* Disable the alloc at the HW table  */
        xgpon_error =  ngpon_enable_alloc_id_by_index (alloc_index, BDMF_FALSE, BDMF_TRUE );
        if ( xgpon_error != PON_NO_ERROR )
        {
            p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                     "Unable to write Alloc-ID- %d at table  due to Driver error !", g_xgpon_db.tconts_table [ alloc_index ].alloc_id ) ;
            return ( xgpon_error ) ;
        }

        /* Assign the Alloc to a Dummy TCONT (last Traffic TCONT so it can answer with idle XGEMs to allocations*/
        xgpon_error = ngpon_enable_alloc_id_and_tcont ( NGPON_DUMMY_TCONT_ID_VALUE ,
                                                        alloc_index, g_xgpon_db.tconts_table [ alloc_index ].alloc_id );
        if (PON_NO_ERROR != xgpon_error) 
        {
             p_log ( ge_onu_logger.sections.stack.downstream_ploam.general_id,
                     "Unable to set_alloc_id at HW. error %lu",xgpon_error);
        }
        
        p_log ( ge_onu_logger.sections.stack.debug.general_id,
                  "Added Alloc-ID %lu at T-CONT Table Index %d for T-CONT %d",
                   g_xgpon_db.tconts_table [ alloc_index ].alloc_id, alloc_index ,
                   NGPON_DUMMY_TCONT_ID_VALUE ) ;

         g_xgpon_db.tconts_table[alloc_index].tcont_id = NGPON_DUMMY_TCONT_ID_VALUE ;
    }
    else
    {
          ngpon_enable_alloc_id_by_index (alloc_index, BDMF_FALSE, BDMF_TRUE);

         g_xgpon_db.tconts_table[alloc_index].tcont_id = NGPON_TCONT_ID_NOT_ASSIGNED ;
         g_xgpon_db.tconts_table[alloc_index].alloc_id = NGPON_ALLOC_ID_NOT_ASSIGNED ;
    }

   g_xgpon_db.tconts_table [alloc_index].config_tcont_valid_flag = BDMF_FALSE ;
  

    return ( PON_NO_ERROR ) ;
}



PON_ERROR_DTE  ngpon_flush_traffic_alloc_table (bdmf_boolean quick)
{
    uint32_t alloc_index ;
 
    /* Flush entries in  SW Rx allocation table */
    for (alloc_index = 0; alloc_index <= NGPON_TRAFFIC_TCONT_ID_HIGH; alloc_index++)
    {
      if (g_xgpon_db.tconts_table[alloc_index].config_tcont_valid_flag)
      {
 
          if ((NGPON_DEFAULT_TCONT_ID != g_xgpon_db.tconts_table[alloc_index].tcont_id) &&
             (0xFF != g_xgpon_db.tconts_table[alloc_index].tcont_id))
          {
                ngpon_callbacks.flush_tcont_callback(g_xgpon_db.tconts_table[alloc_index].tcont_id, quick);
          }
       }
    }
    return PON_NO_ERROR ;
}



PON_ERROR_DTE  ngpon_clear_traffic_alloc_table ( void )
{
    PON_ERROR_DTE xgpon_error ;
    uint32_t alloc_index ;

    /* Clear SW Rx allocation table */
    for ( alloc_index = 0 ; alloc_index <= NGPON_TRAFFIC_TCONT_ID_HIGH ; alloc_index++ )
    {
      if (g_xgpon_db.tconts_table [ alloc_index ].config_tcont_valid_flag)
      {

          if ((NGPON_DEFAULT_TCONT_ID != g_xgpon_db.tconts_table[alloc_index].tcont_id) &&
              (0xFF != g_xgpon_db.tconts_table[alloc_index].tcont_id))
          {
                ngpon_callbacks.flush_tcont_callback(g_xgpon_db.tconts_table[alloc_index].tcont_id, BDMF_FALSE);
           }
       }

       
       /* Disable the alloc at the HW table  */

       xgpon_error = ngpon_enable_alloc_id_by_index (alloc_index, BDMF_FALSE, BDMF_TRUE) ;
       if (PON_NO_ERROR != xgpon_error) 
       {
            p_log ( ge_onu_logger.sections.stack.downstream_ploam.general_id,
                    "Unable to Enable at HW. error %lu",xgpon_error);
       }

       g_xgpon_db.tconts_table [ alloc_index ].assign_alloc_valid_flag = BDMF_FALSE ;

       if ( g_xgpon_db.tconts_table [ alloc_index ].config_tcont_valid_flag == BDMF_FALSE )
       {
           g_xgpon_db.tconts_table [ alloc_index ].alloc_id = NGPON_ALLOC_ID_NOT_ASSIGNED ;
           g_xgpon_db.tconts_table [ alloc_index ].tcont_id = NGPON_TCONT_ID_NOT_ASSIGNED ;
       }
    }


    return ( PON_NO_ERROR ) ;
}


static void  ngpon_clear_sw_tcont_table ( void )
{
    uint32_t alloc_index ;

    /* Clear SW Rx allocation table */
    for ( alloc_index = 0 ; alloc_index < NGPON_MAX_NUM_OF_TCONT_IDS ; alloc_index++ )
    {

       g_xgpon_db.tconts_table [ alloc_index ].assign_alloc_valid_flag = BDMF_FALSE ;
       g_xgpon_db.tconts_table [ alloc_index ].alloc_id = NGPON_ALLOC_ID_NOT_ASSIGNED ;
       g_xgpon_db.tconts_table [ alloc_index ].tcont_id = NGPON_TCONT_ID_NOT_ASSIGNED ;
       g_xgpon_db.tconts_table [ alloc_index ].config_tcont_valid_flag = BDMF_FALSE ;
    }
}


static void  ngpon_clear_sw_xgem_flow_table ( void )
{
    uint32_t flow_index ;

    /* Clear SW Rx allocation table */
    for ( flow_index = 0 ; flow_index < NGPON_MAX_NUM_OF_XGEM_FLOW_IDS ; flow_index++ )
    {
       g_xgpon_db.ds_xgem_flow_table [ flow_index ].flow_id = NGPON_XGEM_FLOW_ID_UNASSIGNED ;
       g_xgpon_db.ds_xgem_flow_table [ flow_index ].xgem_port_id = NGPON_XGEM_PORT_ID_UNASSIGNED ;
       g_xgpon_db.ds_xgem_flow_table [ flow_index ].enable_flag = BDMF_FALSE ;
       g_xgpon_db.ds_xgem_flow_table [ flow_index ].flow_configured = BDMF_FALSE ;
       g_xgpon_db.ds_xgem_flow_table [ flow_index ].encryption_ring = 0;
       g_xgpon_db.ds_xgem_flow_table [ flow_index ].encryption = BDMF_FALSE;
    }
}

PON_ERROR_DTE  ngpon_clear_ranging_alloc_table ( void )
{
    PON_ERROR_DTE xgpon_error ;
    uint32_t      alloc_id_index ;

    xgpon_error = ag_drv_ngpon_rx_bwmap_rngng_allocid_en_set ( BDMF_FALSE ); 
    if (xgpon_error != PON_NO_ERROR)
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to clear RX rngng_allocid_en_set %d !", xgpon_error ) ;
        return ( xgpon_error ) ;
    }
    /* Clear Ranging allocation table */
    for ( alloc_id_index = 0 ; alloc_id_index < NGPON_MAX_NUM_OF_RANGING_ALLOC_IDS ; alloc_id_index++ )
    {
        xgpon_error = ag_drv_ngpon_rx_bwmap_rngng_allocid_set ( alloc_id_index, 0 ); 
        if (xgpon_error != PON_NO_ERROR)
        {
           p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to clear Rx Ranging Alloc-ID(rngng_allocid)  %d !", xgpon_error ) ;
           return ( xgpon_error ) ;
        }

        /* The SW TCONT table resereves TCONTs 0-39 for Traffic and TCONTs 40,41,42,43 for Ranging/SN */
        g_xgpon_db.tconts_table [ alloc_id_index + NGPON_MAX_NUM_OF_TRAFFIC_TCONT_IDS ].assign_alloc_valid_flag = BDMF_FALSE ;

        if ( g_xgpon_db.tconts_table [ alloc_id_index + NGPON_MAX_NUM_OF_TRAFFIC_TCONT_IDS ].config_tcont_valid_flag == BDMF_FALSE )
        {
            g_xgpon_db.tconts_table [ alloc_id_index + NGPON_MAX_NUM_OF_TRAFFIC_TCONT_IDS ].alloc_id = NGPON_ALLOC_ID_NOT_ASSIGNED ;
        }
    }
    return ( PON_NO_ERROR ) ;
}

PON_ERROR_DTE clear_tx_ploam(void)
{
    PON_ERROR_DTE xgpon_error = PON_NO_ERROR;
    NGPON_PLOAM_TYPE ploam_index;

    for (ploam_index = NGPON_PLOAM_TYPE_LOW; ploam_index <= NGPON_PLOAM_TYPE_HIGH; ploam_index++)
    { 
        xgpon_error = ag_drv_ngpon_tx_cfg_plm_cfg_set(ploam_index, BDMF_FALSE, 
            BDMF_FALSE, BDMF_FALSE, BDMF_FALSE);
        if (xgpon_error != PON_NO_ERROR)
        {
            p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
            "Unable to disable Tx ploams due to Driver error %d", 
            xgpon_error);
            return xgpon_error;
        }
    }

    return PON_NO_ERROR;
}


/* Clear parameter set 5: according to 989.3 standard, section 12.1 and 987.3, 12.2.4 */
/* Discard burst profiles, ONU-ID, default Alloc-ID, 
   default XGEM Port ID, Assigned alloc-IDs, EqD */
PON_ERROR_DTE clear_onu_config_5(void)
{
    PON_ERROR_DTE xgpon_error = PON_NO_ERROR;

    xgpon_error = clear_default_alloc_id_and_default_xgem_flow_id();
    if (xgpon_error != PON_NO_ERROR)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to clear_default_alloc_id_and_default_xgem_flow_id due to Driver error %d", 
            xgpon_error);
        return xgpon_error;
    }


    /* Clear Ranging allocation table */
    xgpon_error = ngpon_clear_ranging_alloc_table();
    if (xgpon_error != PON_NO_ERROR)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
        "Unable to clear Rx Ranging Alloc-ID and its valid bit due to Driver error %d", 
        xgpon_error);
        return xgpon_error;
    }    

    /* Clear Traffic allocation table */
    xgpon_error = ngpon_clear_traffic_alloc_table();
    if (xgpon_error != PON_NO_ERROR)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
        "Unable to clear Rx Traffic Alloc-ID and its valid bit due to Driver error %d", 
        xgpon_error);
        return xgpon_error;
    }

    /* Clear RX ONU ID */
    xgpon_error = clear_all_rx_onu_ids();
    if (xgpon_error != PON_NO_ERROR)
        return xgpon_error;


    /* Clear TX burst Profiles  */
    xgpon_error = clear_burst_profiles();
    if (xgpon_error != PON_NO_ERROR)
        return xgpon_error;
    
    /* Clear TX ONU ID (The 3 ONU indexes must have different ONU Ids)  */
    xgpon_error = clear_all_tx_onu_ids();
    if (xgpon_error != PON_NO_ERROR)
         return xgpon_error;

    /* Clear PLOAMs*/
    xgpon_error = clear_tx_ploam();
    if (xgpon_error != PON_NO_ERROR)
         return xgpon_error;

    g_xgpon_db.onu_params.msk.omci_ctrl_valid = BDMF_FALSE;

    return PON_NO_ERROR;
}

/* Clear parameter set 7: according to 989.3 standard, section 12.1 */
/* Discard System profile and channels profiles */
void clear_onu_config_7(void)
{
    int i;
    NGPON_DS_SYSTEM_PROFILE_PLOAM system = {};
    NGPON_DS_CHANNEL_PROFILE_PLOAM channel = {};

    save_system_profile_to_db(&system);
    if (IS_NGPON2(g_xgpon_db.onu_params.stack_mode))
    {
       g_xgpon_db.link_params.system_profile.system_profile_received = BDMF_FALSE;
    }
    else
    {
       g_xgpon_db.link_params.system_profile.system_profile_received = BDMF_TRUE;
    }

    g_xgpon_db.link_params.ch_profile.channel_profile_num = 0 ;
    for (i=0; i<16; i++) 
    { 
        channel.twdm.control.index = i;
        channel.twdm.control.us_void_indicator = 1;
        channel.twdm.control.ds_void_indicator = 1;
        save_channel_profile_to_db(&channel);
    }

    if (IS_NGPON2(g_xgpon_db.onu_params.stack_mode))
    {
       g_xgpon_db.link_params.ch_profile.channel_profile_received = BDMF_FALSE;
    }
    else
    {
       g_xgpon_db.link_params.ch_profile.channel_profile_received = BDMF_TRUE;
    }
    g_xgpon_db.onu_params.msk.omci_ctrl_valid = BDMF_FALSE;
}

PON_ERROR_DTE clear_default_alloc_id_and_default_xgem_flow_id ( void )
{
    PON_ERROR_DTE xgpon_error;
    ngpon_rx_assign_flow default_flow;

    /* Disable Default ALLOC ID and associate it with ONU ID */
    xgpon_error = ag_drv_ngpon_rx_bwmap_trfc_allocid_en1_set(0x0);
    if (PON_NO_ERROR != xgpon_error) 
    {
         p_log ( ge_onu_logger.sections.stack.downstream_ploam.general_id,
                 "Unable to set trfc_allocid_en1. error %lu",xgpon_error);
         return xgpon_error ;
    }
    g_xgpon_db.onu_params.xi_alloc_bitmap &= ~(0xFFFFFFFF);

    xgpon_error = ag_drv_ngpon_rx_bwmap_trfc_allocid_en2_set(0x0);
    if (PON_NO_ERROR != xgpon_error) 
    {
         p_log ( ge_onu_logger.sections.stack.downstream_ploam.general_id,
                 "Unable to set trfc_allocid_en2. error %lu",xgpon_error);
         return xgpon_error ;
    }
    g_xgpon_db.onu_params.xi_alloc_bitmap &= 0xFFFFFFFF;
    /* to be on the safe side */
    xgpon_error = ag_drv_ngpon_rx_bwmap_trfc_allocid_set(NGPON_DEFAULT_TCONT_ID, BDMF_FALSE);
    if (PON_NO_ERROR != xgpon_error) 
    {
         p_log ( ge_onu_logger.sections.stack.downstream_ploam.general_id,
                 "Unable to set RX trfc_allocid for NGPON_DEFAULT_TCONT_ID . error %lu",xgpon_error);
         return xgpon_error ;
    }

    g_xgpon_db.tconts_table[NGPON_DEFAULT_TCONT_ID].assign_alloc_valid_flag = BDMF_FALSE ;
    g_xgpon_db.tconts_table[NGPON_DEFAULT_TCONT_ID].alloc_id = NGPON_ALLOC_ID_NOT_ASSIGNED ;
    g_xgpon_db.tconts_table[NGPON_DEFAULT_TCONT_ID].tcont_id = NGPON_TCONT_ID_NOT_ASSIGNED ;
    g_xgpon_db.tconts_table[NGPON_DEFAULT_TCONT_ID].config_tcont_valid_flag = BDMF_FALSE ;

    /* Disable Default XGEM flow and associate it with ONU ID */
    default_flow.portid    = NGPON_XGEM_PORT_ID_UNASSIGNED;
    default_flow.priority  = 0;
    default_flow.enc_ring  = 0;
    default_flow.crc_en    = BDMF_FALSE;
    default_flow.en        = BDMF_FALSE;
    xgpon_error =  ag_drv_ngpon_rx_assign_flow_set(NGPON_DEFAULT_XGEM_FLOW,&default_flow);
    if (PON_NO_ERROR != xgpon_error) 
    {
         p_log ( ge_onu_logger.sections.stack.downstream_ploam.general_id,
                 "Unable to set_xgem_flow_config. error %lu",xgpon_error);
         return xgpon_error ;
    }
    g_xgpon_db.ds_xgem_flow_table[NGPON_DEFAULT_XGEM_FLOW].flow_id = NGPON_XGEM_FLOW_ID_UNASSIGNED ;
    g_xgpon_db.ds_xgem_flow_table[NGPON_DEFAULT_XGEM_FLOW].xgem_port_id = NGPON_XGEM_PORT_ID_UNASSIGNED ;
    g_xgpon_db.ds_xgem_flow_table[NGPON_DEFAULT_XGEM_FLOW].enable_flag = BDMF_FALSE ;
    g_xgpon_db.ds_xgem_flow_table[NGPON_DEFAULT_XGEM_FLOW].flow_configured = BDMF_FALSE ;

    return PON_NO_ERROR ;
}


/* Discard burst profiles parameters, ONU ID, 
   default Alloc-ID, default XGEM Port-ID (Parameter set 3). */
PON_ERROR_DTE clear_onu_config_3(void)
{
    PON_ERROR_DTE rc = 0;

    rc = clear_burst_profiles();
    if (rc != PON_NO_ERROR)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to discard burst profiles, error %d", rc);
        return rc;
    }

    rc = clear_default_alloc_id_and_default_xgem_flow_id();
    if (rc != PON_NO_ERROR)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to discard default Alloc-ID or default XGEM Port-ID, error %d", rc);
        return rc;
    }

    rc = clear_all_rx_onu_ids();
    if (rc != PON_NO_ERROR)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to discard Rx ONU ID, error %d", rc);
    }

    rc = clear_all_tx_onu_ids();
    if (rc != PON_NO_ERROR)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to discard Tx ONU ID, error %d", rc);
    }

    return rc;
}


PON_ERROR_DTE clear_all_rx_onu_ids ( void )
{
    PON_ERROR_DTE xgpon_error ;

    /* Disable PRIMARY RX ONU ID */
    xgpon_error = ag_drv_ngpon_rx_ploam_trfc_set ( NGPON_ONU_INDEX_ONU_0,
                                                   NGPON_DEFAULT_RX_ONU_ID_VALUE ,
                                                   BDMF_FALSE);
    if (xgpon_error !=  PON_NO_ERROR)
    {
       p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to disable PRIMARY Rx ONU-ID and its valid bit (rx_ploam_trfc_set) %d !", xgpon_error ) ;
       return ( xgpon_error ) ;
    }
#if 0    /* not sure whether we need it ??? */
    /* Disable SECONDARY RX ONU ID */
    xgpon_error = ngpon_drv_rx_set_onu_id_params ( NGPON_ONU_INDEX_ONU_1,
                                                   NGPON_DEFAULT_RX_ONU_ID_VALUE ,
                                                   BDMF_FALSE);
    if (xgpon_error !=  PON_NO_ERROR)
    {
       p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to disable SECONDARY Rx ONU-ID and its valid bit (rx_ploam_trfc_set) %d !", xgpon_error ) ;
       return ( xgpon_error ) ;
    }
#endif
    /* Disable Broadcast Id and valid bit */
    xgpon_error = ag_drv_ngpon_rx_ploam_bcst_set ( NGPON_DEFAULT_RX_ONU_ID_VALUE, BDMF_FALSE ) ;
    if (xgpon_error !=  PON_NO_ERROR)
    {
       p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to disable Rx Broadcast ONU-ID and its valid bit (rx_ploam_bcst_set) %d !", xgpon_error ) ;
       return ( xgpon_error ) ;
    }

   if (g_xgpon_db.onu_params.stack_mode == NGPON_MODE_XGS)
   {
       /* Disable SECONDARY RX ONU ID used for Broadcast ONU ID 0x3FE [1022] */
       xgpon_error = ag_drv_ngpon_rx_ploam_trfc_set (NGPON_ONU_INDEX_ONU_1,
           XGS_BROADCAST_ONU_ID, BDMF_FALSE);
       if (xgpon_error !=  PON_NO_ERROR)
       {
          p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to disable SECONDARY Rx ONU-ID and its valid bit (rx_ploam_trfc_set) %d !", xgpon_error) ;
          return (xgpon_error) ;
       }
    }

    return PON_NO_ERROR ;
}


PON_ERROR_DTE clear_all_tx_onu_ids ( void )
{
    PON_ERROR_DTE xgpon_error ;

    /* Clear TX ONU ID (The 3 ONU indexes must have different ONU Ids)  */
    xgpon_error = ag_drv_ngpon_tx_cfg_onu_id_to_plm_map_set ( NGPON_ONU_INDEX_ONU_0,
                                                              NGPON_DEFAULT_TX_ONU_INDEX_0_ONU_ID_VALUE,
                                                              NGPON_PLOAM_TYPE_NORMAL,
                                                              NGPON_PLOAM_TYPE_NORMAL );

    if (xgpon_error != PON_NO_ERROR)
    {
       p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to set_onu_id_to_ploam_mapping due to Driver error %d !", xgpon_error ) ;
       return ( xgpon_error ) ;
    }
    xgpon_error = ag_drv_ngpon_tx_cfg_onu_id_to_plm_map_set ( NGPON_ONU_INDEX_ONU_1,
                                                              NGPON_DEFAULT_TX_ONU_INDEX_1_ONU_ID_VALUE,
                                                              NGPON_PLOAM_TYPE_REGISTRATION,
                                                              NGPON_PLOAM_TYPE_IDLE_OR_SN );
    if (xgpon_error != PON_NO_ERROR)
    {
       p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to set_onu_id_to_ploam_mapping due to Driver error %d !", xgpon_error ) ;
       return ( xgpon_error ) ;
    }
    xgpon_error =  ag_drv_ngpon_tx_cfg_onu_id_to_plm_map_set ( NGPON_ONU_INDEX_ONU_BROADCAST,
                                                           NGPON_DEFAULT_TX_ONU_INDEX_2_ONU_ID_VALUE,
                                                           NGPON_PLOAM_TYPE_REGISTRATION,
                                                           NGPON_PLOAM_TYPE_IDLE_OR_SN );
    if (xgpon_error != PON_NO_ERROR)
    {
       p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to set_onu_id_to_ploam_mapping due to Driver error %d !", xgpon_error ) ;
       return ( xgpon_error ) ;
    }


    return PON_NO_ERROR ;
}

PON_ERROR_DTE clear_burst_profiles ( void )
{
    PON_ERROR_DTE                 xgpon_error = PON_NO_ERROR    ;
    NGPON_BURST_PROFILE_INDEX     profile_index  ;
    ngpon_tx_profile_profile_ctrl profile_ctrl = {0, 0, BDMF_FALSE, 0, BDMF_FALSE} ;

    /* Disable profile  */
    
    p_log(ge_onu_logger.sections.stack.downstream_ploam.burst_profile_message_id,
        "clear_burst_profiles()\n========>\n");

    /* Clear database */
    for ( profile_index = NGPON_BURST_PROFILE_INDEX_LOW ; profile_index <= NGPON_BURST_PROFILE_INDEX_HIGH ; profile_index++ )
    {
        g_xgpon_db.link_params.burst_profiles.profiles[profile_index].profile_enable = BDMF_FALSE ;

        xgpon_error =  ag_drv_ngpon_tx_profile_profile_ctrl_set (profile_index, &profile_ctrl ) ;
        if (xgpon_error != PON_NO_ERROR)
        {
            p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to disable profile_index due to Driver error %d !", xgpon_error ) ;
            return ( xgpon_error ) ;
        }

    }

    g_xgpon_db.link_params.burst_profiles.burst_profile_received = BDMF_FALSE;

    return (PON_NO_ERROR) ;
}


static PON_ERROR_DTE _config_transceiver_dv ( int tx_sd_polarity_active_low )
{
    PON_ERROR_DTE       xgpon_error ;
    ngpon_tx_cfg_dv_cfg tx_dv_cfg ;

    tx_dv_cfg.dv_pol          = tx_sd_polarity_active_low ? 1 : 0 ;
    g_xgpon_db.physic_params.transceiver_dv_polarity = tx_dv_cfg.dv_pol ;

    tx_dv_cfg.dv_setup_len      = g_xgpon_db.physic_params.transceiver_dv_setup_length ;
    tx_dv_cfg.dv_hold_len       = g_xgpon_db.physic_params.transceiver_dv_hold_length ;
    tx_dv_cfg.dv_setup_pat_src  = g_xgpon_db.physic_params.transceiver_dv_setup_pattern_src ;
    tx_dv_cfg.dv_hold_pat_src   = g_xgpon_db.physic_params.transceiver_dv_hold_pattern_src ;

    xgpon_error =  ag_drv_ngpon_tx_cfg_dv_cfg_set ( &tx_dv_cfg ) ;
    if (xgpon_error != PON_NO_ERROR)
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx dv_polarity due to driver error %d !", xgpon_error ) ;
        return ( xgpon_error ) ;
    }

    xgpon_error = ag_drv_ngpon_tx_cfg_dv_setup_pat_set ( g_xgpon_db.physic_params.transceiver_dv_setup_pattern  ); 
    if (xgpon_error != PON_NO_ERROR)
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure transceiver_dv_setup_pattern ,  error %d !", xgpon_error ) ;
        return ( xgpon_error ) ;
    }
    xgpon_error = ag_drv_ngpon_tx_cfg_dv_hold_pat_set ( g_xgpon_db.physic_params.transceiver_dv_hold_pattern  ); 
    if (xgpon_error != PON_NO_ERROR)
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure transceiver_dv_hold_pattern ,  error %d !", xgpon_error ) ;
        return ( xgpon_error ) ;
    }

    return PON_NO_ERROR ;
}

PON_ERROR_DTE config_transceiver_dv(void)
{
    int rc, txsd_polarity_active_low;

    if ((rc = trx_module_txsd_polarity(&txsd_polarity_active_low)))
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to get optical module txsd polarity!" ) ;
        return PON_IC_ERROR;
    }

    return _config_transceiver_dv(txsd_polarity_active_low);
}

PON_ERROR_DTE config_transceiver_data ( void )
{
    PON_ERROR_DTE xgpon_error ;
    uint8_t       pattern_word_no ;

    xgpon_error = ag_drv_ngpon_tx_cfg_dat_pat_cfg_set ( g_xgpon_db.physic_params.transceiver_data_patten_type,
                                          g_xgpon_db.physic_params.transceiver_data_setup_length,
                                                        g_xgpon_db.physic_params.transceiver_data_hold_length ) ;
    if (xgpon_error != PON_NO_ERROR)
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure transceiver_data_patten_type ,  error %d !", xgpon_error ) ;
        return (xgpon_error) ;
    }
    xgpon_error = ag_drv_ngpon_tx_cfg_dat_pat_set (  g_xgpon_db.physic_params.transceiver_data_pattern_reg ) ;
    if (xgpon_error != PON_NO_ERROR)
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure transceiver_data_pattern ,  error %d !", xgpon_error ) ;
        return ( xgpon_error ) ;
    }
   
    for ( pattern_word_no = 0 ; pattern_word_no < NGPON_MAX_DAT_SETUP_PATTERN_LEN ; pattern_word_no ++ )
    {
       xgpon_error = ag_drv_ngpon_tx_cfg_dat_setup_pat_set ( pattern_word_no ,  g_xgpon_db.physic_params.transceiver_data_setup_pattern [ pattern_word_no ] ) ;
       if (xgpon_error != PON_NO_ERROR)
       {
          p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure transceiver_data_setup_pattern ,  error %d !", xgpon_error ) ;
          return (xgpon_error) ;
       }
    }

    for ( pattern_word_no = 0 ; pattern_word_no < NGPON_MAX_DAT_HOLD_PATTERN_LEN ; pattern_word_no ++ )
    {
       xgpon_error = ag_drv_ngpon_tx_cfg_dat_hold_pat_set ( pattern_word_no ,  g_xgpon_db.physic_params.transceiver_data_hold_pattern [ pattern_word_no ] ) ;
       if (xgpon_error != PON_NO_ERROR)
       {
          p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure transceiver_data_hold_pattern ,  error %d !", xgpon_error ) ;
          return ( xgpon_error ) ;
       }
    }

    return PON_NO_ERROR;
}

static PON_ERROR_DTE config_tcont_groups ( void )
{
    PON_ERROR_DTE xgpon_error ;
    PON_TCONT_ID_DTE tcont_id ;

    uint32_t  tx_queue_offset = 0 ;
    uint32_t  tx_queue_size = 0 ;
    uint32_t  tx_pd_size = 0 ;
    uint32_t  tx_queue_size_group_0 = 0 ;
#if !defined(CONFIG_BCM968565) && !defined(CONFIG_BCM968565B0)
    uint32_t  tx_queue_size_group_1 = 0 ;
    uint32_t  tx_queue_size_group_2 = 0 ;
    uint32_t  tx_queue_size_group_3 = 0 ;
#endif
    uint32_t  tx_pd_offset = 0 ;
 


    /* TCONT Front End buffer configuration - based groups */
    /* 1st Group - TCONT 0-7 */
    for ( tcont_id = NGPON_TX_FIFO_QUEUE_INDEX_LOW ; tcont_id <= NGPON_TX_FIFO_QUEUE_INDEX_HIGH ; tcont_id ++ )
    {
        /* TX FIFO size should be in units of words = 4 bytes */
        tx_queue_size = g_xgpon_db.tx_params.tx_tcont_0_7_queue_size[ tcont_id ] /BYTES_PER_WORD ;
        tx_pd_size    = g_xgpon_db.tx_params.tx_tcont_0_7_pd_size[ tcont_id ] ;

        p_log ( ge_onu_logger.sections.stack.debug.general_id,
                "T-CONT  %d tx_pd_offset %d (0x%X) pd_size %d , tx_queue_offset %d (0x%X) , queue_size %d ",
                tcont_id, tx_pd_offset, tx_pd_offset, tx_pd_size,
                tx_queue_offset, tx_queue_offset, tx_queue_size ) ;
        
        xgpon_error = ag_drv_ngpon_tx_cfg_pd_q_cfg_set ( tcont_id, tx_pd_offset, tx_pd_size ) ;

        if (xgpon_error != PON_NO_ERROR)
        {
            p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx pd q due to driver error %d !", xgpon_error ) ;
            return( xgpon_error ) ;
        }                
        xgpon_error = ag_drv_ngpon_tx_cfg_tx_fifo_q_cfg_set ( tcont_id, tx_queue_offset, tx_queue_size );

        if (xgpon_error != PON_NO_ERROR)
        {
            p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx due to driver error %d !", xgpon_error ) ;
            return( xgpon_error ) ;
        }

        /* Update the buffer descriptor offset */
        tx_pd_offset += tx_pd_size ;

        /* Update the TX FIFO offset. It points to word of 4 bytes */
        tx_queue_offset += tx_queue_size ;
    }

    /* If the number of traffic TCONTs is 40 then we need to config TCONT groups 8-15, 16-23, 24-31, 32-39  */
    /* If the number of traffic TCONTs is only 8 then there is no need to config those groups */
    if ( NGPON_TRAFFIC_TCONT_ID_HIGH > tcont_id ) 
    {
         /*  TCONT Front End buffer configuration for TCONT 8 and up */
    
        /* Group 0 - TCONT 8-15 */
        /* TX FIFO group size ( units of 4 bytes ) */
        tx_queue_size_group_0 = g_xgpon_db.tx_params.tx_tcont_8_15_queue_size / BYTES_PER_WORD   ;
        tx_pd_offset          = NGPON_TX_TCONT_PD_SIZE_TCONT_0_7 * NGPON_TX_QUEUES_PER_GROUP * ( NGPON_TX_GROUP_TCONT_8_TO_TCONT_15 + 1 ) ;
        p_log ( ge_onu_logger.sections.stack.debug.general_id,
                "GROUP_TCONT_8_TO_TCONT_15 (index %d) tx_pd_offset %d tx_queue_offset %d queue_size %d (0x%X)",
                NGPON_TX_GROUP_TCONT_8_TO_TCONT_15, tx_pd_offset, tx_queue_offset, tx_queue_size_group_0, tx_queue_size_group_0 ) ;

        xgpon_error = ag_drv_ngpon_tx_cfg_tx_fifo_grp_cfg_set ( NGPON_TX_GROUP_TCONT_8_TO_TCONT_15, tx_queue_offset, tx_queue_size_group_0 ) ;
        if ( xgpon_error != PON_NO_ERROR )
        {
            p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx fifo group due to driver error %d !", xgpon_error ) ;
            return( xgpon_error ) ;
        }
        xgpon_error = ag_drv_ngpon_tx_cfg_pd_grp_cfg_set ( NGPON_TX_GROUP_TCONT_8_TO_TCONT_15, tx_pd_offset ) ;
        if ( xgpon_error != PON_NO_ERROR )
        {
            p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx group pd due to driver error %d !", xgpon_error ) ;
            return( xgpon_error ) ;
        }
        tx_queue_offset += tx_queue_size_group_0 * NGPON_TX_QUEUES_PER_GROUP ;

#if !defined(CONFIG_BCM968565) && !defined(CONFIG_BCM968565B0)
        /* Group 1 - TCONT 16-23 */
        /* TX FIFO group size ( units of 4 bytes ) */
        tx_queue_size_group_1 = g_xgpon_db.tx_params.tx_tcont_16_23_queue_size / BYTES_PER_WORD ;
        tx_pd_offset          += NGPON_TX_TCONT_PD_SIZE_TCONT_8_15 * NGPON_TX_QUEUES_PER_GROUP  ;
        p_log ( ge_onu_logger.sections.stack.debug.general_id,
                "NGPON_TX_GROUP_TCONT_16_TO_TCONT_23 (index %d) tx_pd_offset %d tx_queue_offset %d queue_size %d (0x%X)",
                 NGPON_TX_GROUP_TCONT_16_TO_TCONT_23,tx_pd_offset ,tx_queue_offset  ,tx_queue_size_group_1,tx_queue_size_group_1 ) ;
        xgpon_error = ag_drv_ngpon_tx_cfg_tx_fifo_grp_cfg_set ( NGPON_TX_GROUP_TCONT_16_TO_TCONT_23, tx_queue_offset,
                                                           tx_queue_size_group_1 ) ;
        if ( xgpon_error != PON_NO_ERROR )
        {
            p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx fifo group due to driver error %d !", xgpon_error ) ;
            return( xgpon_error ) ;
        }
        xgpon_error = ag_drv_ngpon_tx_cfg_pd_grp_cfg_set ( NGPON_TX_GROUP_TCONT_16_TO_TCONT_23, tx_pd_offset ) ;
        if ( xgpon_error != PON_NO_ERROR )
        {
            p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx group pd due to driver error %d !", xgpon_error ) ;
            return( xgpon_error ) ;
        }
        tx_queue_offset += tx_queue_size_group_1 * NGPON_TX_QUEUES_PER_GROUP ;
    
        /* Group 2 - TCONT 24-31 */
        /* TX FIFO group size ( units of 4 bytes ) */
        tx_queue_size_group_2 = g_xgpon_db.tx_params.tx_tcont_24_31_queue_size / BYTES_PER_WORD ;
        tx_pd_offset += NGPON_TX_TCONT_PD_SIZE_TCONT_16_39 * NGPON_TX_QUEUES_PER_GROUP ;
        p_log ( ge_onu_logger.sections.stack.debug.general_id,
                "NGPONXG_TX_GROUP_TCONT_24_TO_TCONT_31 (index %d) tx_pd_offset %d tx_queue_offset %d queue_size %d (0x%X)",
                 NGPON_TX_GROUP_TCONT_24_TO_TCONT_31, tx_pd_offset, tx_queue_offset, tx_queue_size_group_2, tx_queue_size_group_2 ) ;
        xgpon_error = ag_drv_ngpon_tx_cfg_tx_fifo_grp_cfg_set ( NGPON_TX_GROUP_TCONT_24_TO_TCONT_31, tx_queue_offset,
                                                           tx_queue_size_group_2 ) ;
    
        if ( xgpon_error != PON_NO_ERROR )
        {
            p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx fifo group due to driver error %d !", xgpon_error ) ;
            return( xgpon_error ) ;
        }
        xgpon_error = ag_drv_ngpon_tx_cfg_pd_grp_cfg_set ( NGPON_TX_GROUP_TCONT_24_TO_TCONT_31, tx_pd_offset ) ;
        if ( xgpon_error != PON_NO_ERROR )
        {
            p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx group pd due to driver error %d !", xgpon_error ) ;
            return( xgpon_error ) ;
        }
        tx_queue_offset += tx_queue_size_group_2 * NGPON_TX_QUEUES_PER_GROUP ;
    
        /* Group 3 - TCONT 32-39 */
        /* TX FIFO group size ( units of 4 bytes ) */
        tx_queue_size_group_3 = g_xgpon_db.tx_params.tx_tcont_32_39_queue_size /BYTES_PER_WORD ;
        tx_pd_offset += NGPON_TX_TCONT_PD_SIZE_TCONT_16_39 * NGPON_TX_QUEUES_PER_GROUP ;
        p_log ( ge_onu_logger.sections.stack.debug.general_id,
                "NGPON_TX_GROUP_TCONT_32_TO_TCONT_39 (index %d) tx_pd_offset %d tx_queue_offset %d queue_size %d (0x%X)",
                 NGPON_TX_GROUP_TCONT_32_TO_TCONT_39, tx_pd_offset, tx_queue_offset, tx_queue_size_group_3, tx_queue_size_group_3 ) ;
        xgpon_error = ag_drv_ngpon_tx_cfg_tx_fifo_grp_cfg_set ( NGPON_TX_GROUP_TCONT_32_TO_TCONT_39, tx_queue_offset,
                                                           tx_queue_size_group_3 ) ;
    
        if ( xgpon_error != PON_NO_ERROR )
        {
            p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx fifo group due to driver error %d !", xgpon_error ) ;
            return( xgpon_error ) ;
        }
        xgpon_error = ag_drv_ngpon_tx_cfg_pd_grp_cfg_set ( NGPON_TX_GROUP_TCONT_32_TO_TCONT_39, tx_pd_offset ) ;
        if ( xgpon_error != PON_NO_ERROR )
        {
            p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx group pd due to driver error %d !", xgpon_error ) ;
            return( xgpon_error ) ;
        }
#endif /* !CONFIG_BCM968565 */

    }

    return PON_NO_ERROR ;
}

PON_ERROR_DTE ngpon_set_txfifo_queue_configuration(NGPON_TX_FIFO_CFG  *tx_fifo_cfg)
{
    int drv_error;

    /* Verify that the stack is active */
    if (g_software_state != NGPON_SOFTWARE_STATE_INITIALIZED)
    {
        return PON_ERROR_INVALID_STATE;
    }



     p_log(ge_onu_logger.sections.stack.debug.general_id,
         "txfifo_id %d txfifo_id %d tx_bd_offset %d bd_number %d tx_queue_offset %d queue_size %d ",
         tx_fifo_cfg->packet_descriptor_id, tx_fifo_cfg->txfifo_id, 
         tx_fifo_cfg->packet_descriptor_queue_base_address,
         tx_fifo_cfg->packet_descriptor_queue_size, 
         tx_fifo_cfg->tx_queue_offset, tx_fifo_cfg->tx_max_queue_size);

     drv_error = ag_drv_ngpon_tx_cfg_pd_q_cfg_set (tx_fifo_cfg->packet_descriptor_id, 
         tx_fifo_cfg->packet_descriptor_queue_base_address, tx_fifo_cfg->packet_descriptor_queue_size);
     if (drv_error != PON_NO_ERROR)
     {
         p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
             "Unable to set packet descriptor configuration due to driver error %d", drv_error);
         return PON_ERROR_DRIVER_ERROR;
     }

     drv_error = ag_drv_ngpon_tx_cfg_tx_fifo_q_cfg_set (tx_fifo_cfg->txfifo_id, tx_fifo_cfg->tx_queue_offset, 
         tx_fifo_cfg->tx_max_queue_size);
     if (drv_error != PON_NO_ERROR)
    {
         p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
             "Unable to set fifo configuration due to driver error %d", drv_error);
         return PON_ERROR_DRIVER_ERROR;
    }

     return PON_NO_ERROR;
}



PON_ERROR_DTE ngpon_get_txfifo_queue_configuration(uint8_t xi_packet_descriptor_id,
    PON_FIFO_ID_DTE xi_txfifo_id, NGPON_TX_FIFO_CFG  *tx_fifo_cfg)
{
    int drv_error;
    uint16_t tx_queue_size;

    /* Verify that the stack is active */
    if (g_software_state != NGPON_SOFTWARE_STATE_INITIALIZED)
    {
        return PON_ERROR_INVALID_STATE;
    }



     drv_error = ag_drv_ngpon_tx_cfg_pd_q_cfg_get (xi_packet_descriptor_id, 
        &tx_fifo_cfg->packet_descriptor_queue_base_address, &tx_fifo_cfg->packet_descriptor_queue_size);
     if (drv_error != PON_NO_ERROR)
     {
         p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
             "Unable to get packet descriptor configuration due to driver error %d", drv_error);
         return PON_ERROR_DRIVER_ERROR;
     }

     drv_error = ag_drv_ngpon_tx_cfg_tx_fifo_q_cfg_get (xi_txfifo_id, 
        &tx_fifo_cfg->tx_queue_offset, &tx_queue_size);
     if (drv_error != PON_NO_ERROR)
    {
         p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
             "Unable to get fifo configuration due to driver error %d", drv_error);
         return PON_ERROR_DRIVER_ERROR;
    }


    /* TX FIFO queue size(units of 4 bytes) */
    tx_fifo_cfg->tx_max_queue_size = tx_queue_size * 4;
    tx_fifo_cfg->packet_descriptor_id = xi_packet_descriptor_id;
    tx_fifo_cfg->txfifo_id = xi_txfifo_id;

    return PON_NO_ERROR;
}




PON_ERROR_DTE ngpon_link_reset ( void )
{
#ifdef SIM_ENV
    int i;
#endif
    PON_ERROR_DTE                    xgpon_error ;
    ngpon_rx_gen_rcvrcfg             rx_gen_rcvrcfg ;
#ifdef CONFIG_BCM_GPON_TODD
    bdmf_boolean tod_arm, tod_en;
    uint8_t rdarm;
#endif
    uint32_t   dbru_init_val = 0;
    uint32_t   sync_conf = 0x202;
    uint32_t   tx_filter = 0x1EF;    


    p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "ngpon_link_reset() Entered") ;

    /* Check that the stack is active */
    if ( g_software_state != NGPON_SOFTWARE_STATE_INITIALIZED )
    {
        return ( NGPON_ERROR_SOFTWARE_NOT_INITIALIZED ) ;
    }

    /* Link already activated? */
    if ( g_xgpon_db.link_params.operation_sm.link_state == LINK_STATE_ACTIVE )
    {
        return ( NGPON_ERROR_LINK_IS_ALREADY_ACTIVE ) ;
    }

    xgpon_error = ag_drv_ngpon_rx_gen_rcvrcfg_get ( &rx_gen_rcvrcfg ) ;
    if ( xgpon_error != PON_NO_ERROR )
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                "Unable to get rx configuration due to driver error %d !", xgpon_error ) ;
        return( xgpon_error ) ;
    }
    /* Disable Rx */
    rx_gen_rcvrcfg.rx_enable = BDMF_FALSE ;

    xgpon_error = ag_drv_ngpon_rx_gen_rcvrcfg_set ( &rx_gen_rcvrcfg ) ;

    if ( xgpon_error !=  PON_NO_ERROR )
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                "Unable to set rx configuration due to driver error %d !", xgpon_error ) ;
        return( xgpon_error ) ;
    }
    rx_gen_rcvrcfg.desc_disable = g_xgpon_db.rx_params.rx_descrambler_disable ;
    rx_gen_rcvrcfg.loopback_enable = g_xgpon_db.rx_params.rx_loopback_enable ;
    rx_gen_rcvrcfg.tmf_enable = g_xgpon_db.rx_params.rx_tm_enable ;
    rx_gen_rcvrcfg.rx_data_invert = g_xgpon_db.rx_params.rx_din_polarity ;
    rx_gen_rcvrcfg.mac_mode = g_xgpon_db.rx_params.rx_mac_mode ;

    xgpon_error = ag_drv_ngpon_rx_gen_rcvrcfg_set ( &rx_gen_rcvrcfg ) ;
    if ( xgpon_error !=  PON_NO_ERROR )
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                "Unable to configure rx due to driver error %d !", xgpon_error ) ;
        return( xgpon_error ) ;
    }

    xgpon_error = ag_drv_ngpon_rx_gen_sync_cfg_set( g_xgpon_db.physic_params.num_of_psyncs_for_lof_assertion, 
                                                    g_xgpon_db.physic_params.num_of_psyncs_for_lof_clear, 
                                                    g_xgpon_db.physic_params.ponid_acq_thr, 
                                                    g_xgpon_db.physic_params.ext_sync_holdover_enable ) ;

    if ( xgpon_error !=  PON_NO_ERROR )
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure synchronizer_configuration due to driver error %d !", xgpon_error ) ;
        return ( xgpon_error ) ;
    }  
                    
    /* Disable XGEM hunt */
    NGPON_WRITE_32(NGPON_RX_SYNC_CFG_REG,sync_conf);

    xgpon_error =  ag_drv_ngpon_rx_tod_cfg_set ( g_xgpon_db.rx_params.rx_8khz_phase_difference,
                                                 g_xgpon_db.rx_params.rx_8khz_increm_phase_change,
                                                 g_xgpon_db.rx_params.rx_8khz_clk_output_active_sync_required  ) ;

    if ( xgpon_error != PON_NO_ERROR )
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure 8KHZ clock due to driver error %d !", xgpon_error ) ;
        return( xgpon_error ) ;
    }

    xgpon_error = ag_drv_ngpon_rx_tod_cong_thr_set ( g_xgpon_db.rx_params.rx_congestion_into_threshold,
                                                     g_xgpon_db.rx_params.rx_congestion_out_of_threshold ) ;
    if ( xgpon_error != PON_NO_ERROR )
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure RX congestion thresholds due to driver error %d !", xgpon_error ) ;
        return( xgpon_error ) ;
    }

    xgpon_error = ag_drv_ngpon_rx_gen_sync_psync_value_ms_set ( g_xgpon_db.physic_params.exp_psync_ms ) ;
    if ( xgpon_error != PON_NO_ERROR )
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure Expected Psync (MS) due to driver error %d !", xgpon_error ) ;
        return ( xgpon_error ) ;
    }

    xgpon_error = ag_drv_ngpon_rx_gen_sync_psync_value_ls_set ( g_xgpon_db.physic_params.exp_psync_ls ) ;
    if ( xgpon_error != PON_NO_ERROR )
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure Expected Psync (LS) due to driver error %d !", xgpon_error ) ;
        return ( xgpon_error ) ;
    }




    p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "ngpon_link_reset() -- Configure tx data polarity") ;

    /* Configure tx data polarity */
    xgpon_error = ag_drv_ngpon_tx_cfg_dat_pol_set (g_xgpon_db.tx_params.tx_data_out_polarity ) ;
    if ( xgpon_error != PON_NO_ERROR )
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx data polarity due to driver error %d !", xgpon_error ) ;
        return ( xgpon_error ) ;
    }

    p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "ngpon_link_reset() -- Configure transciever data") ;
    xgpon_error =  config_transceiver_data();
    if ( xgpon_error != PON_NO_ERROR )
        return ( xgpon_error ) ;


    /* TCONT Front End buffer configuration - based groups */
    xgpon_error = config_tcont_groups();
    if ( xgpon_error != PON_NO_ERROR )
             return( xgpon_error ) ;

    xgpon_error = ag_drv_ngpon_tx_cfg_xgem_pyld_min_len_set ( g_xgpon_db.tx_params.tx_min_data_xgem_payload_len );
    if ( xgpon_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx xgem_payload_min_len due to driver error %d !", xgpon_error ) ;
        return( xgpon_error ) ;
    }
    xgpon_error = ag_drv_ngpon_tx_cfg_idle_xgem_pyld_len_set ( g_xgpon_db.tx_params.tx_min_idle_xgem_payload_len ) ;
    if ( xgpon_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx idle_xgem_payload_len due to driver error %d !", xgpon_error ) ;
        return( xgpon_error ) ;
    }  

    /* This function sets the 18 bits Options field of the XGEM header */
    xgpon_error = ag_drv_ngpon_tx_cfg_xgem_hdr_opt_set ( g_xgpon_db.tx_params.tx_xgem_header_options ); 
    if ( xgpon_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx xgem_header_options due to driver error %d !", xgpon_error ) ;
        return( xgpon_error ) ;
    }

    xgpon_error =  ag_drv_ngpon_tx_cfg_start_offset_set ( g_xgpon_db.tx_params.tx_timeline_offset ) ;
    if ( xgpon_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx timeline_offset due to driver error %d !", xgpon_error ) ;
        return( xgpon_error ) ;
    }
    /* DBR source is set to be HW and counters are flushed */
    xgpon_error = ag_drv_ngpon_tx_cfg_dbr_cfg_set ( NGPON_DBR_SRC_HW, BDMF_TRUE);
    if (xgpon_error != PON_NO_ERROR)
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx DBR source as SW  due to driver error %d !", xgpon_error) ;
        return xgpon_error;
    }

    /***************************/
    /* Disable units !!! driver */
    /***************************/
    /* Disable Tx unit */
    p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "ngpon_link_reset() -- Disable Tx") ;

    xgpon_error = ngpon_enable_transmitter ( BDMF_FALSE ) ;
    if ( xgpon_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to Disable Tx due to Driver error %d !", xgpon_error ) ;
        return ( xgpon_error ) ;
    }

    /* RX Disable */
    rx_gen_rcvrcfg.rx_enable = BDMF_FALSE ;
    xgpon_error = ag_drv_ngpon_rx_gen_rcvrcfg_set ( &rx_gen_rcvrcfg ) ;
    if ( xgpon_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to disable Rx unit due to Driver error %d !", xgpon_error ) ;
        return ( xgpon_error ) ;
    }

    xgpon_error = disable_interrupts(true, true);
    if ( xgpon_error != PON_NO_ERROR )
        return ( xgpon_error ) ;

    xgpon_error = clear_interrupts () ;
    if ( xgpon_error != PON_NO_ERROR )
        return ( xgpon_error ) ;

    /*
     *   Do we need to clear interrupts (???)
     */
    p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "ngpon_link_reset() -- Clear interrupts and counters") ;
   

    ngpon_clear_sw_xgem_flow_table() ;
    ngpon_clear_sw_tcont_table();

    xgpon_error = clear_onu_config_5 ();
    if ( xgpon_error != PON_NO_ERROR )
        return ( xgpon_error ) ;


    xgpon_error =  ag_drv_ngpon_tx_cfg_tcont_to_cnt_grp_map_set ( g_xgpon_db.tx_params.tcont_tx_counter_0,
                                                                  g_xgpon_db.tx_params.tcont_tx_counter_1, 
                                                                  g_xgpon_db.tx_params.tcont_tx_counter_2,
                                                                  g_xgpon_db.tx_params.tcont_tx_counter_3 );
    if ( xgpon_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx tcont_to_counter_group due to driver error %d !", xgpon_error ) ;
        return( xgpon_error ) ;
    }
    xgpon_error = ag_drv_ngpon_rx_bwmap_bwcnt_assoc_set ( g_xgpon_db.rx_params.tcont_rx_counter_0,    
                                                           g_xgpon_db.rx_params.tcont_rx_counter_1,    
                                                           g_xgpon_db.rx_params.tcont_rx_counter_2,    
                                                           g_xgpon_db.rx_params.tcont_rx_counter_3 );  
    if ( xgpon_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure rx tcont_to_counter_group due to driver error %d !", xgpon_error ) ;
        return( xgpon_error ) ;
    }
   
    xgpon_error = ag_drv_ngpon_tx_cfg_xgem_hdr_opt_set ( NGPON_DFLT_XGEM_HDR_OPTIONS ) ;
    if ( xgpon_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure XGEM header options error %d !", xgpon_error ) ;
        return ( xgpon_error ) ;
    }

    /* Clear TX PM counters */
    xgpon_error = ngpon_get_all_tx_counters (& g_tx_counters);
    if ( xgpon_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to clear Tx unit PM counters due to Api error %d !", xgpon_error ) ;
        return ( xgpon_error ) ;
    }
    /* Clear RX PM counters */
    xgpon_error = ngpon_get_all_rx_counters (& g_rx_counters, BDMF_TRUE);
    if ( xgpon_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to clear Rx unit PM counters due to Api error %d !", xgpon_error ) ;
        return ( xgpon_error ) ;
    }

    /* Activation state machine control */
    g_xgpon_db.link_params.operation_sm.link_state = LINK_STATE_INACTIVE ;
    g_xgpon_db.link_params.operation_sm.activation_state = OPERATION_STATE_O1 ;



    xgpon_error = ag_drv_ngpon_rx_ploam_trfc_set (NGPON_ONU_INDEX_ONU_0, NGPON_SIM_ONU_1_ID, BDMF_TRUE);

    if ( xgpon_error != PON_NO_ERROR )
    {
       p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to set hardcoded ONU ID #1 and to enable it  Driver error %d !", xgpon_error );
    }
    xgpon_error = ag_drv_ngpon_rx_ploam_trfc_set (NGPON_ONU_INDEX_ONU_1, NGPON_SIM_ONU_2_ID, BDMF_TRUE);

    if ( xgpon_error != PON_NO_ERROR )
    {
       p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to set hardcoded ONU ID #2 and to enable it  Driver error %d !", xgpon_error );
    }
    xgpon_error = ag_drv_ngpon_rx_ploam_trfc_set (NGPON_ONU_INDEX_ONU_0, NGPON_SIM_ONU_3_ID, BDMF_TRUE);
    if ( xgpon_error != PON_NO_ERROR )
    {
       p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to set hardcoded ONU ID #3 and to enable it  Driver error %d !", xgpon_error );
    }

    xgpon_error = ag_drv_ngpon_rx_ploam_gencfg_set (1);   /* No PLOAM filtering */
    if (xgpon_error != PON_NO_ERROR)
    {
       p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to set PLOAM filtering  Driver error %d !", xgpon_error );
    }


    xgpon_error = ag_drv_ngpon_rx_assign_last_flow_set (NGPON_LAST_FLOW_MASK);
    if (xgpon_error != PON_NO_ERROR)
    {
       p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to set Proprietary Access  Driver error %d !", xgpon_error);
    }

    xgpon_error = ag_drv_ngpon_rx_recording_cfg_set ( BDMF_FALSE, BDMF_FALSE, NGPON_ALLOC_ID_4_REC ) ;
    if (xgpon_error != PON_NO_ERROR)
    {
           p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to set BW recording  Driver error %d !", xgpon_error);
    }

    xgpon_error = ag_drv_ngpon_rx_recording_en_set (BDMF_FALSE);
    if (xgpon_error != PON_NO_ERROR)
    {
       p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to enable BW recording  Driver error %d !", xgpon_error);
    }


    xgpon_error = ag_drv_ngpon_tx_cfg_rogue_onu_ctrl_set (BDMF_TRUE, BDMF_TRUE, BDMF_FALSE);
    if (xgpon_error != PON_NO_ERROR)
    {
      p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure rogue ONU control  Driver error %d !", xgpon_error);
    }
    xgpon_error = ag_drv_ngpon_tx_cfg_rogue_level_time_set (NGPON_ROGUE_LEVEL_TIME_WINDOW);
    if (xgpon_error != PON_NO_ERROR)
    {
       p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure rogue level time (window size)  Driver error %d !", xgpon_error ) ;
    }

    xgpon_error = ag_drv_ngpon_tx_cfg_rogue_diff_time_set (NGPON_ROGUE_DIFF_TIME_WINDOW);
    if (xgpon_error != PON_NO_ERROR)
    {
       p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure rogue level time (window size)  Driver error %d !", xgpon_error ) ;
    }


    xgpon_error =  ag_drv_ngpon_tx_cfg_fragmentation_disable_set (BDMF_FALSE); 
    if (xgpon_error != PON_NO_ERROR)
    {
       p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure fragmentation state to Disable  Driver error %d !", xgpon_error);
    }


#ifdef CONFIG_BCM_GPON_TODD
    /* Enable ToD update */

    xgpon_error = ag_drv_ngpon_rx_tod_update_arm_get(&tod_arm, &tod_en, &rdarm);
    if (xgpon_error > 0)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
            "Unable to read AMD2 tod due to driver error %d", xgpon_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    xgpon_error = ag_drv_ngpon_rx_tod_update_arm_set(tod_arm, BDMF_TRUE, rdarm);
    if (xgpon_error > 0)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
            "Unable to enable AMD2 tod due to driver error %d", xgpon_error);
        return PON_ERROR_DRIVER_ERROR;
    }
#endif

    NGPON_WRITE_32(NGPON_TX_DBR_FLSH_REG,dbru_init_val);   /* On TCONT flush operation DBRu counter will be set to 0 */
    NGPON_WRITE_32(NGPON_TX_FILTER, tx_filter);

    g_gen_counters.success_activations_counter = 0;
    p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "ngpon_link_reset() -- Exit");

    return PON_NO_ERROR;
}



PON_ERROR_DTE ngpon_link_activate ( bdmf_boolean xi_initial_state_disable )
{
    PON_ERROR_DTE            xgpon_error ;
    ngpon_rx_gen_rcvrcfg     rx_gen_rcvrcfg ;
    ngpon_tx_cfg_func_en     tx_cfg_func_en;

    OPERATION_SM_PARAMS      operation_sm_params ;

    p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "ngpon_link_activate() -- Enter") ;

    if ( g_software_state != NGPON_SOFTWARE_STATE_INITIALIZED )
    {
        return ( NGPON_ERROR_SOFTWARE_NOT_INITIALIZED ) ;
    }
    if ( g_xgpon_db.link_params.operation_sm.link_state != LINK_STATE_INACTIVE )
    {
        return ( NGPON_ERROR_LINK_IS_NOT_INACTIVE ) ;
    }


    /* Configure RX & TX */
    /* Clear ONU HW configuration */
    p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "ngpon_link_activate() -- Configure Rx and Tx" ) ;
    xgpon_error = clear_onu_config_5 ();
     if ( xgpon_error != PON_NO_ERROR )
         return ( xgpon_error ) ;

    /* Enable Rx unit */
    p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "ngpon_link_activate() -- Enable Rx" ) ;

    xgpon_error = ag_drv_ngpon_rx_gen_rcvrcfg_get ( &rx_gen_rcvrcfg ) ;
    if ( xgpon_error != PON_NO_ERROR )
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                "Unable to get rx (1) configuration due to driver error %d !", xgpon_error ) ;
        return( xgpon_error ) ;
    }
    
    rx_gen_rcvrcfg.desc_disable = g_xgpon_db.rx_params.rx_descrambler_disable ;
    rx_gen_rcvrcfg.loopback_enable = g_xgpon_db.rx_params.rx_loopback_enable ;
    rx_gen_rcvrcfg.tmf_enable = g_xgpon_db.rx_params.rx_tm_enable ;
    rx_gen_rcvrcfg.rx_data_invert = g_xgpon_db.rx_params.rx_din_polarity ;
    rx_gen_rcvrcfg.mac_mode = g_xgpon_db.rx_params.rx_mac_mode ;

    xgpon_error = ag_drv_ngpon_rx_gen_rcvrcfg_set ( &rx_gen_rcvrcfg ) ;

    if ( xgpon_error !=  PON_NO_ERROR )
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                "Unable to configure rx (2) due to driver error %d !", xgpon_error ) ;
        return( xgpon_error ) ;
    }

    xgpon_error  = ag_drv_ngpon_rx_gen_sync_frame_length_set ( g_xgpon_db.rx_params.rx_sync_frame_len ) ;
    if ( xgpon_error !=  PON_NO_ERROR )
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                "Unable to configure rx (3) due to driver error %d !", xgpon_error ) ;
        return( xgpon_error ) ;
    }



    /* Initialization */
    {
        /* Activation state machine control */
        {
            g_xgpon_db.link_params.operation_sm.link_state = LINK_STATE_ACTIVE ;
            if ( xi_initial_state_disable == BDMF_TRUE )
            {
                g_xgpon_db.link_params.operation_sm.activation_state = OPERATION_STATE_O7 ;

                /* Set Broadcast ONU Id */
                xgpon_error = ag_drv_ngpon_rx_ploam_bcst_set ( BROADCAST_ONU_ID, BDMF_TRUE ) ;
                if ( xgpon_error != PON_NO_ERROR )
                {
                   p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to enable Rx Broadcast ONU-ID and its valid bit due to Driver error %d !", xgpon_error ) ;
                   return ( xgpon_error ) ;
                }
                if (g_xgpon_db.onu_params.stack_mode == NGPON_MODE_XGS)
                {
                    /* Enable SECONDARY RX ONU ID used for Broadcast ONU ID 0x3FE [1022] */
                    xgpon_error = ag_drv_ngpon_rx_ploam_trfc_set (NGPON_ONU_INDEX_ONU_1,
                       XGS_BROADCAST_ONU_ID,
                       BDMF_TRUE);
                   if (xgpon_error !=  PON_NO_ERROR)
                   {
                     p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to enable SECONDARY Rx ONU-ID and its valid bit (rx_ploam_trfc_set) %d !", xgpon_error) ;
                     return (xgpon_error) ;
                   }
                }
            }
            else
            {
                g_xgpon_db.link_params.operation_sm.activation_state = OPERATION_STATE_O1 ;
                g_xgpon_db.link_params.sub_sm_state = o1_1_offsync_sub_state;
            }
            /* Set LODS to ON */
            operation_sm_params.lods_state = BDMF_TRUE ;
            p_operation_sm ( OPERATION_EVENT_TIMER_DS_SYNC_CHECK_EXPIRE, & operation_sm_params ) ;
            store_o_state(ACT_DBG_O17);
        }
    }

    /* TX is still Disabled - it'll become enable once we'll get Burst profile*/

    xgpon_error = ag_drv_ngpon_tx_cfg_frame_length_minus_1_set ( g_xgpon_db.tx_params.tx_frame_length ) ;
    if ( xgpon_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure Tx frame length Minus 1 due to Driver error %d !", xgpon_error ) ;
        return ( xgpon_error ) ;
    }
    memset (&tx_cfg_func_en, 0, sizeof(tx_cfg_func_en));
    tx_cfg_func_en.scrmblr_en    = g_xgpon_db.tx_params.tx_scrambler_enable ;
    tx_cfg_func_en.bip_en        = g_xgpon_db.tx_params.tx_bip_enable ;
    tx_cfg_func_en.fec_en        = BDMF_TRUE ;
    tx_cfg_func_en.enc_en        = g_xgpon_db.tx_params.tx_enc_enable ;

    xgpon_error = ag_drv_ngpon_tx_cfg_func_en_set ( & tx_cfg_func_en ) ;
    if ( xgpon_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx_cfg_func_en  due to Driver error %d !", xgpon_error ) ;
        return ( xgpon_error ) ;
    }

    {
       uint32_t reg;

       NGPON_READ_32(NGPON_TX_CMD_FUNC_EN,reg);
       reg |= 0x100;
       NGPON_WRITE_32(NGPON_TX_CMD_FUNC_EN,reg);
    }

    if ( xi_initial_state_disable == BDMF_FALSE )
    {
        sm_general_set_initial_state();
    }

    /* RX becomes Enable */
    rx_gen_rcvrcfg.rx_enable = BDMF_TRUE ;
    xgpon_error = ag_drv_ngpon_rx_gen_rcvrcfg_set ( &rx_gen_rcvrcfg ) ;

    if ( xgpon_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Driver error %d !", xgpon_error ) ;
        return ( xgpon_error ) ;
    }

    p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "ngpon_link_activate() -- Exit\n" ) ;

    return ( PON_NO_ERROR ) ;
}

PON_ERROR_DTE  ngpon_link_deactivate ( void )
{
    PON_ERROR_DTE            xgpon_error ;
    ngpon_rx_gen_rcvrcfg     rx_gen_rcvrcfg ;

    if ( g_software_state != NGPON_SOFTWARE_STATE_INITIALIZED )
        return ( NGPON_ERROR_SOFTWARE_NOT_INITIALIZED ) ;
    if ( g_xgpon_db.link_params.operation_sm.link_state != LINK_STATE_ACTIVE )
        return ( NGPON_ERROR_LINK_IS_NOT_ACTIVE ) ;

    /* Stop TO1 timer */
    bdmf_timer_stop ( & g_xgpon_db.os_resources.to1_timer_id ) ;

    /* Stop TO2 timer */
    bdmf_timer_stop ( &  g_xgpon_db.os_resources.to2_timer_id ) ;

    /* Stop TK4 timer */
    bdmf_timer_stop ( &  g_xgpon_db.os_resources.tk4_timer_id ) ;

    /* Stop TK5 timer */
    bdmf_timer_stop ( & g_xgpon_db.os_resources.tk5_timer_id ) ;

    bdmf_timer_stop ( &g_xgpon_db.os_resources.dwell_timer_id ) ;

    bdmf_timer_stop ( &g_xgpon_db.os_resources.ds_sync_check_timer_id ) ;

    bdmf_timer_stop ( &g_xgpon_db.os_resources.sn_ploam_gen_timer_id) ;

    bdmf_timer_stop (&g_xgpon_db.os_resources.toz_timer_id) ;

    bdmf_timer_stop (&g_xgpon_db.os_resources.to3_timer_id) ;

    bdmf_timer_stop (&g_xgpon_db.os_resources.to4_timer_id) ;

    bdmf_timer_stop (&g_xgpon_db.os_resources.to5_timer_id) ;

#ifdef G989_3_AMD1
    g_xgpon_db.os_resources.tcpi_timer_is_running = BDMF_FALSE;
    bdmf_timer_stop (&g_xgpon_db.os_resources.tcpi_timer_id);
#endif

#ifdef SUPPORT_TO6
    bdmf_timer_stop (&g_xgpon_db.os_resources.to6_timer_id);
#endif

    bdmf_timer_stop (&g_xgpon_db.os_resources.ws_mon_timer_id) ;
    /* Disble interrupts */
    xgpon_error = clear_interrupts () ;
    if ( xgpon_error != PON_NO_ERROR )
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to disable rx and tx interrupts due to Driver error %d !", xgpon_error ) ;
        return ( xgpon_error ) ;

     }

    /* Clear ONU config : Alloc IDs , XGEM flows , TMUS look up table  */
    xgpon_error =  clear_onu_config_5 ();
    if ( xgpon_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to clear_onu_config due to Driver error %d !", xgpon_error ) ;
        return ( xgpon_error ) ;
    }


    /* Disable RX Module */
    xgpon_error = ag_drv_ngpon_rx_gen_rcvrcfg_get ( &rx_gen_rcvrcfg ) ;
    if ( xgpon_error != PON_NO_ERROR )
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                "Unable to get rx configuration due to driver error %d !", xgpon_error ) ;
        return( xgpon_error ) ;
    }    
    xgpon_error = ag_drv_ngpon_rx_gen_rcvrcfg_get ( &rx_gen_rcvrcfg ) ;
    if ( xgpon_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to get Rx config due to Driver error %d !", xgpon_error ) ;
        return ( xgpon_error ) ;
    }

    rx_gen_rcvrcfg.rx_enable = BDMF_FALSE ;
    xgpon_error = ag_drv_ngpon_rx_gen_rcvrcfg_set ( &rx_gen_rcvrcfg ) ;
    if ( xgpon_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to disable Rx unit due to Driver error %d !", xgpon_error ) ;
        return ( xgpon_error ) ;
    }


    /* Report event "Link state transition" with state parameter */
    xgpon_error = send_message_to_pon_task ( PON_EVENT_LINK_STATE_TRANSITION ,
                                               g_xgpon_db.link_params.operation_sm.activation_state,
                                               OPERATION_STATE_O1 ) ;
    if ( xgpon_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to send user indication: error %d !", xgpon_error ) ;
    }


    /* Activation state machine control */
    g_xgpon_db.link_params.operation_sm.link_state = LINK_STATE_INACTIVE ;
    g_xgpon_db.link_params.operation_sm.activation_state = OPERATION_STATE_O1 ;


    return ( PON_NO_ERROR ) ;
}

static PON_ERROR_DTE ngpon_rx_set_bw_recording_cfg(bdmf_boolean rcd_stop_mode,
    NGPON_BW_RECORD_MODE rcd_mode, uint16_t specific_alloc, 
    bdmf_boolean rcd_enable) 
{
    int drv_error;

    if (!NGPON_BW_RECORD_MODE_IN_RANGE(rcd_mode))
        return BDMF_ERR_RANGE;

    if (rcd_enable)
    {
        drv_error = ag_drv_ngpon_rx_recording_cfg_set(rcd_stop_mode, rcd_mode, specific_alloc) ;
        if (drv_error != PON_NO_ERROR)
        {
            return drv_error;
        }
    }

    drv_error = ag_drv_ngpon_rx_recording_en_set(rcd_enable);
    if (drv_error != PON_NO_ERROR)
    {
        return drv_error;
    }

    return PON_NO_ERROR;
}

PON_ERROR_DTE ngpon_start_bw_recording(bdmf_boolean rcd_stop,
    uint32_t record_type, uint32_t alloc_id)
{
    int stack_error;

    /* Check GPON stack state */
    if (g_software_state != NGPON_SOFTWARE_STATE_INITIALIZED)
    {
        return NGPON_ERROR_SOFTWARE_NOT_INITIALIZED;
    }

    stack_error = ngpon_rx_set_bw_recording_cfg(rcd_stop, 
         record_type, alloc_id, BDMF_TRUE);

    return stack_error;
}

PON_ERROR_DTE ngpon_stop_bw_recording(void)
{
    PON_ERROR_DTE stack_error;

    /* Check GPON stack state */
    if (g_software_state != NGPON_SOFTWARE_STATE_INITIALIZED)
    {
        return NGPON_ERROR_SOFTWARE_NOT_INITIALIZED;
    }

    stack_error = ngpon_rx_set_bw_recording_cfg(0, 0, 0, BDMF_FALSE);

    return stack_error;
}

PON_ERROR_DTE ngpon_get_bw_recording_data(NGPON_ACCESS *accssess_array,
    uint32_t *const number_of_access_read, size_t len)
{
    PON_ERROR_DTE drv_error;
    bdmf_boolean rcd_done;
    bdmf_boolean not_enough_mem;
    bdmf_boolean ecd_empty;
    uint16_t rcd_last_ptr;
    uint32_t read_index;
    uint16_t starttime; 
    uint16_t allocid;
    ngpon_rx_bwrcd_mem_mem_lsb mem_lsb;

    /* Check GPON stack state */
    if (g_software_state != NGPON_SOFTWARE_STATE_INITIALIZED)
    {
        return NGPON_ERROR_SOFTWARE_NOT_INITIALIZED;
    }

    drv_error = ag_drv_ngpon_rx_recording_status_get(&rcd_done, 
        &not_enough_mem, &ecd_empty, &rcd_last_ptr);
    if (drv_error != PON_NO_ERROR)
    {
        return drv_error;
    }
    /*
        The not_enough_mem flag, previously mislabeled as rcd_mismatch, indicates that the bandwidth map exceeds the recorder's capacity. 
        In this case, only the initial portion of the map is recorded. 
        This situation is not considered a failure, and the recorded segment of the bandwidth map can still be analyzed.    
    */
    if (ecd_empty && (g_xgpon_db.onu_params.stack_mode != NGPON_MODE_XGS))
    {
        return PON_NO_ERROR;
    }

    if (rcd_done)
    {
        for (read_index = 0; read_index <= MIN(rcd_last_ptr, len - 1); read_index++)
        {
            drv_error = ag_drv_ngpon_rx_bwrcd_mem_mem_msb_get(read_index, 
                &starttime, &allocid);
            if (drv_error != PON_NO_ERROR) 
            { 
                p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
                   "Failed to read rcd data read index=%d MSB register due to driver error %d\n", 
                   read_index, drv_error);
                return drv_error;
            }

            drv_error = ag_drv_ngpon_rx_bwrcd_mem_mem_lsb_get(read_index, &mem_lsb);
            if (drv_error != PON_NO_ERROR) 
            {
                p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
                   "Failed to read rcd data read index=%d LSB register due to driver error %d\n", 
                   read_index, drv_error);
                return drv_error;
            }
            
            accssess_array[read_index].starttime = starttime; 
            accssess_array[read_index].allocid   = allocid;
            accssess_array[read_index].sfc_ls    = mem_lsb.sfc_ls;
            accssess_array[read_index].hec_ok    = mem_lsb.hec_ok;
            accssess_array[read_index].bprofile  = mem_lsb.bprofile; 
            accssess_array[read_index].fwi       = mem_lsb.fwi;
            accssess_array[read_index].ploamu    = mem_lsb.ploamu;
            accssess_array[read_index].dbru      = mem_lsb.dbru;
            accssess_array[read_index].grantsize = mem_lsb.grantsize;
        }

        *number_of_access_read = read_index;
    }
    else
        *number_of_access_read = 0;

    return PON_NO_ERROR;
}


/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   ngpon_read_bw_record                                                     */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*   NGPON Rx - Read BW recording data                                        */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*   Returns the recorded data and number of accesses recorded.               */
/*                                                                            */
/* Input:                                                                     */
/*                                                                            */
/*   accesses_array - Array storing the recorded data                         */
/*                                                                            */
/*   access_read_num - Number of accesses in recorded data (1-64)             */
/*                                                                            */
/* Output:                                                                    */
/*                                                                            */
/*   PON_ERROR_DTE - Success or error returned code                           */
/*     PON_NO_ERROR - No errors or faults                                     */
/*     PON_GENERAL_ERROR - General error                                      */
/*                                                                            */
/******************************************************************************/
PON_ERROR_DTE ngpon_read_bw_record(PON_ACCESS *record_data,
    int *const access_read_num, size_t len)
{
    record_data->access_type = 1;
    return ngpon_get_bw_recording_data(record_data->ngpon_access, access_read_num, len);
}


/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   ngpon_get_rogue_onu_detection_params                                  */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*   XGPON/NGPON2 Tx - Get Rogue ONU Detection Parameters                     */
/*                                                                            */
/******************************************************************************/
PON_ERROR_DTE ngpon_get_rogue_onu_detection_params(PON_TX_ROGUE_ONU_PARAMETERS *rogue_onu_params)
{
    PON_ERROR_DTE drv_error;

    drv_error =  ag_drv_ngpon_tx_cfg_rogue_onu_ctrl_get(&rogue_onu_params->rogue_onu_level_clear, 
       &rogue_onu_params->rogue_onu_diff_clear, &rogue_onu_params->source_select) ;
    if (drv_error != PON_NO_ERROR) 
    { 
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
           "Failed to read rogue ONU parameters due to driver error %d\n", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }
    
    drv_error = ag_drv_ngpon_tx_cfg_rogue_level_time_get(
        &rogue_onu_params->rogue_onu_level_threshold);        
    if (drv_error != PON_NO_ERROR) 
    { 
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
           "Failed to read rogue ONU level time due to driver error %d\n", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }
    
    drv_error = ag_drv_ngpon_tx_cfg_rogue_diff_time_get(
        &rogue_onu_params->rogue_onu_diff_threshold);        
    if (drv_error != PON_NO_ERROR) 
    { 
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
           "Failed to read rogue ONU level time due to driver error %d\n", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    return PON_NO_ERROR;
}

/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   ngpon_set_rogue_onu_detection_params                                     */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*   XGPON/NGPON2 Tx - Set Rogue ONU Detection Parameters                     */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*   This function Set the rogue ONU detection parameters such as source      */
/*   detection thresholds, and clear counters                                 */
/*                                                                            */
/* Input:                                                                     */
/*                                                                            */
/*   rogue_onu_parameters - Rogue ONU parameters struct                       */
/*                                                                            */
/* Output:                                                                    */
/*                                                                            */
/*   PON_ERROR_DTE - Success or error returned code                           */
/*   PON_NO_ERROR - No errors or faults                                       */
/*   PON_GENERAL_ERROR - General error                                        */
/*                                                                            */
/******************************************************************************/
PON_ERROR_DTE ngpon_set_rogue_onu_detection_params(const PON_TX_ROGUE_ONU_PARAMETERS *rogue_onu_parameters)
{
    PON_ERROR_DTE drv_error;

    /* Check the stack state */
    if ( g_software_state != NGPON_SOFTWARE_STATE_INITIALIZED )
    {
        return PON_ERROR_INVALID_STATE;
    }

    /*Set the rogue onu parameters*/

    drv_error = ag_drv_ngpon_tx_cfg_rogue_onu_ctrl_set(rogue_onu_parameters->rogue_onu_level_clear, 
        rogue_onu_parameters->rogue_onu_diff_clear, rogue_onu_parameters->source_select);
    if (drv_error != PON_NO_ERROR) 
    { 
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
           "Failed to configure rogue detect parameters due to driver error %d\n", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    drv_error =  ag_drv_ngpon_tx_cfg_rogue_level_time_set(
       rogue_onu_parameters->rogue_onu_level_threshold);
    if (drv_error != PON_NO_ERROR) 
    { 
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
           "Failed to configure rogue detect parameters (level time) due to driver error %d\n", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    drv_error = ag_drv_ngpon_tx_cfg_rogue_diff_time_set(
        rogue_onu_parameters->rogue_onu_diff_threshold);
    if (drv_error != PON_NO_ERROR) 
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
           "Failed to configure rogue detect parameters (diff time) due to driver error %d\n", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    /* Save to database */
    g_xgpon_db.rogue_onu_detection_parameters.source_indication = rogue_onu_parameters->source_select ;
    g_xgpon_db.rogue_onu_detection_parameters.rogue_onu_level_threshold = rogue_onu_parameters->rogue_onu_level_threshold ;
    g_xgpon_db.rogue_onu_detection_parameters.rogue_onu_diff_threshold  = rogue_onu_parameters->rogue_onu_diff_threshold ;

    return PON_NO_ERROR;

}

PON_ERROR_DTE _ngpon_link_activate(bdmf_boolean xi_initial_state_disable)
{
    PON_ERROR_DTE xgpon_error = PON_NO_ERROR ;

    xgpon_error = ngpon_link_activate(xi_initial_state_disable);
    if (PON_NO_ERROR != xgpon_error)
    {
        return PON_GENERAL_ERROR ;
    }

    return PON_NO_ERROR;
}

PON_ERROR_DTE _ngpon_link_deactivate(void)
{
    PON_ERROR_DTE xgpon_error = PON_NO_ERROR;

    xgpon_error = ngpon_link_deactivate();
    if (PON_NO_ERROR != xgpon_error)
    {
        return PON_GENERAL_ERROR;
    }

    return PON_NO_ERROR;
}

PON_ERROR_DTE ngpon_configure_onu_serial_number(PON_SERIAL_NUMBER_DTE sn)
{
    /* Link already activated? */
    if (g_xgpon_db.link_params.operation_sm.link_state == LINK_STATE_ACTIVE)
    {
        return PON_ERROR_INVALID_STATE;
    }

    p_log(ge_onu_logger.sections.stack.debug.general_id, 
        "Configured serial number %x %x %x %x %x %x %x %x\n", 
        sn.vendor_code[0], sn.vendor_code[1], sn.vendor_code[2], 
        sn.vendor_code[3], sn.serial_number[0], sn.serial_number[1],
        sn.serial_number[2], sn.serial_number[3]);

    memcpy(g_xgpon_db.onu_params.sn.serial_number, &sn, sizeof(NGPON_SERIAL_NUMBER));

    return PON_NO_ERROR;
}

PON_ERROR_DTE ngpon_configure_onu_password(PON_PASSWORD_DTE  xi_onu_password)
{
    uint32_t i;

    /* Link already activated? */
    if (g_xgpon_db.link_params.operation_sm.link_state == LINK_STATE_ACTIVE)
    {
        return (PON_ERROR_INVALID_STATE);
    }

    /* Copy password */
    for (i = 0; i < PON_PASSWORD_FIELD_SIZE; i++)
    {
        g_xgpon_db.onu_params.reg_id.reg_id[i] = xi_onu_password.password[i];
    }

#ifdef AKIVAS_DBG
    /* In bringup configuration OLT (Maple) expects all-zero Registration ID */
    for (i = 0; i < PON_PASSWORD_FIELD_SIZE; i++)
    {
        g_xgpon_db.onu_params.reg_id.reg_id[i] = 0;
    }

#endif
    return PON_NO_ERROR;
}

PON_ERROR_DTE ngpon_set_gem_block_size(PON_GEM_BLOCK_SIZE_DTE xi_gem_block_size)
{
    return PON_NO_ERROR;
}

PON_ERROR_DTE ngpon_dba_sr_process_initialize(uint32_t xi_sr_reporting_block,
    uint32_t xi_update_interval)
{
    return PON_NO_ERROR;
}

PON_ERROR_DTE ngpon_dba_sr_process_terminate(void)
{
    return PON_NO_ERROR;
}

PON_ERROR_DTE ngpon_configure_link_params ( rdpa_gpon_link_cfg_t * const xi_link_default_configuration )
{
    if ( g_software_state != NGPON_SOFTWARE_STATE_INITIALIZED )
    {
        return PON_ERROR_INVALID_STATE;
    }

    g_xgpon_db.rx_params.rx_din_polarity = xi_link_default_configuration -> rx_din_polarity;
    g_xgpon_db.tx_params.tx_pls_enable = xi_link_default_configuration -> transceiver_power_calibration_mode;
#if !defined(CONFIG_BCM968375) && !defined(CONFIG_BCM968565) && !defined(CONFIG_BCM968565B0)   /* Do not use common DV configuration for Pine/Kona bringup */
    g_xgpon_db.tx_params.tx_data_out_polarity = xi_link_default_configuration -> tx_data_polarity;

    g_xgpon_db.physic_params.transceiver_dv_hold_pattern = xi_link_default_configuration -> transceiver_dv_hold_pattern ;
    g_xgpon_db.physic_params.transceiver_dv_polarity = xi_link_default_configuration -> transceiver_dv_polarity ;
    g_xgpon_db.physic_params.transceiver_dv_setup_pattern = xi_link_default_configuration -> transceiver_dv_setup_pattern ;
#endif
    g_xgpon_db.physic_params.min_response_time = xi_link_default_configuration -> min_response_time ;
    g_xgpon_db.physic_params.num_of_psyncs_for_lof_assertion = xi_link_default_configuration -> number_of_psyncs_for_lof_assertion ;
    g_xgpon_db.physic_params.num_of_psyncs_for_lof_clear = xi_link_default_configuration -> number_of_psyncs_for_lof_clear ;

    g_xgpon_db.onu_params.ber_interval = xi_link_default_configuration -> ber_interval ;
    g_xgpon_db.onu_params.to1_timer_timeout = xi_link_default_configuration -> to1_timeout ;
    g_xgpon_db.onu_params.to2_timer_timeout = xi_link_default_configuration -> to2_timeout ;
#ifdef SUPPORT_TO6
    g_xgpon_db.onu_params.to6_timer_timeout = xi_link_default_configuration -> to6_timeout ;
#endif
    g_xgpon_db.onu_params.dwell_timer_timeout = xi_link_default_configuration -> dwell_timer_timeout ;
    g_xgpon_db.onu_params.ber_threshold_for_sd_assertion = xi_link_default_configuration -> ber_threshold_for_sd_assertion ;
    g_xgpon_db.onu_params.ber_threshold_for_sf_assertion = xi_link_default_configuration -> ber_threshold_for_sf_assertion ;

    return ( PON_NO_ERROR ) ;
}

PON_ERROR_DTE ngpon_control_port_id_filter(PON_FLOW_ID_DTE xi_flow_id, bool xi_filter_status)
{
    PON_ERROR_DTE gpon_error ;

    gpon_error = ngpon_control_xgem_flow(xi_flow_id ,(bdmf_boolean) xi_filter_status);

    return PON_NO_ERROR;
}

PON_ERROR_DTE ngpon_modify_encryption_port_id_filter(PON_FLOW_ID_DTE xi_flow_id, bool xi_encryption_mode)
{
    p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Configuration of DS encryption not configurable in XGPON\n");
    return PON_GENERAL_ERROR;
}

PON_ERROR_DTE ngpon_configure_port_id_filter(PON_FLOW_ID_DTE xi_flow_id, PON_PORT_ID_DTE xi_port_id_filter, PON_PORT_ID_DTE xi_port_id_mask,
                                             int xi_encryption_mode, PON_FLOW_TYPE_DTE xi_flow_type, PON_FLOW_PRIORITY_DTE xi_flow_priority, bool crcEnable)
{
    PON_ERROR_DTE xgpon_error = PON_NO_ERROR ;

    if ( g_software_state != NGPON_SOFTWARE_STATE_INITIALIZED )
    {
        return PON_ERROR_INVALID_STATE;
    }

    xgpon_error = ngpon_config_xgem_flow(xi_flow_id, xi_port_id_filter, xi_flow_priority, (NGPON_ENCRYPTION_RING)xi_encryption_mode, (bdmf_boolean)crcEnable);
    if ( PON_NO_ERROR != xgpon_error )
        return PON_GENERAL_ERROR ;

    return ( PON_NO_ERROR ) ;
}

PON_ERROR_DTE ngpon_configure_tcont(PON_TCONT_ID_DTE xi_tcont_queue_id, PON_ALLOC_ID_DTE xi_alloc_id)
{
    PON_ERROR_DTE xgpon_error = PON_NO_ERROR ;

    if ( g_software_state != NGPON_SOFTWARE_STATE_INITIALIZED )
    {
        return PON_ERROR_INVALID_STATE;
    }

    xgpon_error = ngpon_assign_tcont(xi_tcont_queue_id, xi_alloc_id);

    if ( PON_NO_ERROR != xgpon_error )
        return PON_GENERAL_ERROR ;

    return PON_NO_ERROR;
}

PON_ERROR_DTE _ngpon_remove_tcont ( PON_TCONT_ID_DTE  xi_tcont_id )
{
    PON_ERROR_DTE xgpon_error = PON_NO_ERROR ;

    if ( g_software_state != NGPON_SOFTWARE_STATE_INITIALIZED )
    {
        return PON_ERROR_INVALID_STATE;
    }

    xgpon_error = ngpon_remove_tcont(xi_tcont_id);

    if ( PON_NO_ERROR != xgpon_error )
        return PON_GENERAL_ERROR ;

    return PON_NO_ERROR;
}

PON_ERROR_DTE _ngpon_link_reset ( void )
{
    PON_ERROR_DTE xgpon_error = PON_NO_ERROR ;

    if ( g_software_state != NGPON_SOFTWARE_STATE_INITIALIZED )
    {
        return PON_ERROR_INVALID_STATE;
    }

    xgpon_error = ngpon_link_reset();

    if ( PON_NO_ERROR != xgpon_error )
        return PON_GENERAL_ERROR ;

    return PON_NO_ERROR;
}

PON_ERROR_DTE ngpon_mask_rx_pon_interrupts ( void )
{
    PON_ERROR_DTE xgpon_error = PON_NO_ERROR ;

    if ( g_software_state != NGPON_SOFTWARE_STATE_INITIALIZED )
    {
        return PON_ERROR_INVALID_STATE;
    }

    xgpon_error = disable_interrupts(true, false);

    if ( PON_NO_ERROR != xgpon_error )
        return PON_GENERAL_ERROR ;

    return PON_NO_ERROR;
}

PON_ERROR_DTE ngpon_mask_tx_pon_interrupts ( void )
{
    PON_ERROR_DTE xgpon_error = PON_NO_ERROR ;

    if ( g_software_state != NGPON_SOFTWARE_STATE_INITIALIZED )
    {
        return PON_ERROR_INVALID_STATE;
    }

    xgpon_error = disable_interrupts(false, true);

    if ( PON_NO_ERROR != xgpon_error )
        return PON_GENERAL_ERROR ;

    return PON_NO_ERROR;
}

PON_ERROR_DTE ngpon_unmask_tx_pon_interrupts ( void )
{
    PON_ERROR_DTE xgpon_error = PON_NO_ERROR ;

    if ( g_software_state != NGPON_SOFTWARE_STATE_INITIALIZED )
    {
        return PON_ERROR_INVALID_STATE;
    }

    xgpon_error = ngpon_enable_interrupts(false, true);

    if ( PON_NO_ERROR != xgpon_error )
        return PON_GENERAL_ERROR ;

    return PON_NO_ERROR;
}

PON_ERROR_DTE ngpon_unmask_rx_pon_interrupts ( void )
{
    PON_ERROR_DTE xgpon_error = PON_NO_ERROR ;

    if ( g_software_state != NGPON_SOFTWARE_STATE_INITIALIZED )
    {
        return PON_ERROR_INVALID_STATE;
    }

    xgpon_error = ngpon_enable_interrupts(true, false);

    if ( PON_NO_ERROR != xgpon_error )
        return PON_GENERAL_ERROR ;

    return PON_NO_ERROR;
}

PON_ERROR_DTE ngpon_tx_set_tcont_to_counter_group_association(uint8_t tcont0, uint8_t tcont1, uint8_t tcont2, uint8_t tcont3)
{
    PON_ERROR_DTE xgpon_error = PON_NO_ERROR ;

    xgpon_error = ag_drv_ngpon_tx_cfg_tcont_to_cnt_grp_map_set(tcont0, tcont1, tcont2, tcont3);
    if (PON_NO_ERROR != xgpon_error)
    {
        return PON_ERROR_DRIVER_ERROR;
    }

    return PON_NO_ERROR;
}

PON_ERROR_DTE ngpon_tx_set_flush_valid_bit(uint8_t tcont_id, bdmf_boolean flush_enable, bdmf_boolean flush_immediate)
{
    PON_ERROR_DTE drv_error;
    uint32_t   dbr_flush_mask;

    int high_tcont_indx = 0;

    /*
     *     Set T-CONT flush
     */
    drv_error = ag_drv_ngpon_tx_cfg_tcont_flush_set(tcont_id, flush_enable, flush_immediate);
    if (drv_error != PON_NO_ERROR)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Failed to configure flush parameters due to driver error %d", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    /*
     *   Set DBR flush
     */
    
    if (tcont_id < 32)
    {
        NGPON_READ_32(NGPON_TX_DBR_FLSH_31_0, dbr_flush_mask);
        if (flush_enable)
        {
            dbr_flush_mask |= (1 << tcont_id);
        }
        else
        {
            dbr_flush_mask &= ~(1 << tcont_id);
        }
        NGPON_WRITE_32(NGPON_TX_DBR_FLSH_31_0, dbr_flush_mask);
    }
    else
    {
        NGPON_READ_32(NGPON_TX_DBR_FLSH_39_32, dbr_flush_mask);
        high_tcont_indx = tcont_id - 32;
        if (flush_enable)
        {
            dbr_flush_mask |= (1 << high_tcont_indx);
        }
        else
        {
            dbr_flush_mask &= ~(1 << high_tcont_indx);
        }
        NGPON_WRITE_32(NGPON_TX_DBR_FLSH_39_32, dbr_flush_mask);
    }


    return drv_error;
}

PON_ERROR_DTE ngpon_tx_generate_misc_transmit(uint8_t prodc[16], uint8_t prcl,
    uint8_t brc, uint8_t prl, uint16_t msstart, uint16_t msstop, bdmf_boolean enable)
{
    int drv_error;
    PON_ERROR_DTE rc;

    ngpon_tx_cfg_func_en tx_status = {};
    ngpon_tx_profile_profile_ctrl profile_ctrl = {};
    uint32_t msb_preamble;
    uint32_t lsb_preamble;
    uint32_t alloc_cfg1;
    uint32_t start_size;


    static ngpon_tx_cfg_func_en def_tx_status;
    static uint8_t def_speed;
    static uint8_t def_standard;
    static uint8_t def_txen;
    static uint32_t def_start_size;
    static ngpon_tx_profile_profile_ctrl def_profile_ctrl;
    static uint32_t def_preamble0_value;
    static uint32_t def_preamble1_value;
    static uint32_t def_alloc_cfg1;

    drv_error = ag_drv_ngpon_tx_profile_profile_ctrl_get(0, &profile_ctrl);
    if (drv_error > 0)
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to read ngpon_tx_profile_profile_ctrl. error %d.", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    if (profile_ctrl.prof_en == 1)
    {
        profile_ctrl.prof_en = 0;

        drv_error = ag_drv_ngpon_tx_profile_profile_ctrl_set(0, &profile_ctrl);
        if (drv_error > 0)
        {
            p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
                "Unable to set ngpon_tx_profile_profile_ctrl. error %d.", drv_error);
            return PON_ERROR_DRIVER_ERROR;
        }

        profile_ctrl.prof_en = 1;
    }

    if (enable)
    {
        drv_error = ag_drv_ngpon_tx_cfg_onu_tx_en_get(&def_txen, &def_standard, &def_speed);
        if (drv_error > 0)
        {
            p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
                "Unable to read ngpon_tx_cfg_onu_tx_en. error %d.", drv_error);
            return PON_ERROR_DRIVER_ERROR;
        }

        drv_error = ag_drv_ngpon_tx_cfg_func_en_get(&def_tx_status);
        if (drv_error > 0)
        {
            p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
                "Unable to read ngpon_tx_cfg_func_en. error %d.", drv_error);
            return PON_ERROR_DRIVER_ERROR;
        }

        def_tx_status.reserved0 &= 0x1;

        NGPON_READ_32(NGPON_TX_MISC_ALLOC_CFG_0, def_start_size);
        NGPON_READ_32(NGPON_TX_MISC_ALLOC_CFG_1, def_alloc_cfg1);

        drv_error = ag_drv_ngpon_tx_profile_preamble_0_get(0, &def_preamble0_value);
        if (drv_error > 0)
        {
            p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
                "Unable to read ngpon_tx_profile_preamble_0. error %d.", drv_error);
            return PON_ERROR_DRIVER_ERROR;
        }

        drv_error = ag_drv_ngpon_tx_profile_preamble_1_get(0, &def_preamble1_value);
        if (drv_error > 0)
        {
            p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
                "Unable to read ngpon_tx_profile_preamble_1. error %d.", drv_error);
            return PON_ERROR_DRIVER_ERROR;
        }

        memcpy(&def_profile_ctrl, &profile_ctrl, sizeof(ngpon_tx_profile_profile_ctrl));

        tx_status.reserved2 = 1;
        tx_status.scrmblr_en = 1;

        profile_ctrl.preamble_len = prcl;
        profile_ctrl.preamble_total_len = prcl * brc;
        profile_ctrl.prof_en = 1;

        if (BDMF_FALSE == g_xgpon_db.debug_params.swap_preamble_msb_lsb)
        {
            bytes_to_word (prodc , &msb_preamble);
            bytes_to_word (&prodc[4] , &lsb_preamble);
        }
        else
        {
            bytes_to_word (prodc , &lsb_preamble);
            bytes_to_word (&prodc[4] , &msb_preamble);
        }

        start_size = ((0x0000ffff & (msstop - msstart)) | (0xffff0000 & (msstart << 16)));
        alloc_cfg1 = def_alloc_cfg1 & 0xfffcffff;

        rc = misc_cfg(msb_preamble, lsb_preamble, &profile_ctrl, alloc_cfg1, start_size, &tx_status, def_speed, def_standard, 1);
        if (rc)
            return rc;
    }
    else
    {
        /* Restore default */
        rc = misc_cfg(def_preamble0_value, def_preamble0_value, &def_profile_ctrl, def_alloc_cfg1, def_start_size, &def_tx_status, def_speed, def_standard, 0);
        if (rc)
            return rc;
    }

    return PON_NO_ERROR;
}

static PON_ERROR_DTE misc_cfg(uint32_t def_preamble0_value, uint32_t def_preamble1_value, ngpon_tx_profile_profile_ctrl *profile_ctrl, uint32_t alloc_cfg1,
                                                          uint32_t start_size, ngpon_tx_cfg_func_en *tx_status, uint8_t speed, uint8_t standard, uint8_t txen)
{
    int drv_error;

    drv_error = ag_drv_ngpon_tx_cfg_onu_tx_en_set(0, standard, speed);
    if (drv_error > 0)
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to set ngpon_tx_cfg_onu_tx_en. error %d.", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    NGPON_WRITE_32(NGPON_TX_MISC_ALLOC_CFG_0, start_size);
    NGPON_WRITE_32(NGPON_TX_MISC_ALLOC_CFG_1, alloc_cfg1);

    drv_error = ag_drv_ngpon_tx_profile_preamble_0_set(0, def_preamble0_value);
    if (drv_error > 0)
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to set ngpon_tx_profile_preamble_0. error %d.", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    drv_error = ag_drv_ngpon_tx_profile_preamble_1_set(0, def_preamble1_value);
    if (drv_error > 0)
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to set ngpon_tx_profile_preamble_1. error %d.", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

        drv_error = ag_drv_ngpon_tx_cfg_func_en_set(tx_status);
    if (drv_error > 0)
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to set ngpon_tx_cfg_func_en. error %d.", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    if ((profile_ctrl->delimiter_len == 0) && (txen == 1))
    {
        profile_ctrl->delimiter_len = 8;

        drv_error = ag_drv_ngpon_tx_profile_delimiter_0_set(0, 0xb3bdd310);
        if (drv_error > 0)
        {
            p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
                "Unable to set ngpon_tx_profile_delimiter_0. error %d.", drv_error);
            return PON_ERROR_DRIVER_ERROR;
        }

        drv_error = ag_drv_ngpon_tx_profile_delimiter_1_set(0, 0xb2c50fa1);
        if (drv_error > 0)
        {
            p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
                "Unable to set ngpon_tx_profile_delimiter_0. error %d.", drv_error);
            return PON_ERROR_DRIVER_ERROR;
        }
    }

    drv_error = ag_drv_ngpon_tx_profile_profile_ctrl_set(0, profile_ctrl);
    if (drv_error > 0)
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to set ngpon_tx_profile_profile_ctrl. error %d.", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    drv_error = ag_drv_ngpon_tx_cfg_onu_tx_en_set(txen, standard, speed);
    if (drv_error > 0)
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to set ngpon_tx_cfg_onu_tx_en. error %d.", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    return PON_NO_ERROR;
}

PON_ERROR_DTE ngpon_get_link_status(LINK_STATE_DTE * const xo_state,
    LINK_SUB_STATE_DTE * const xo_sub_state, LINK_OPERATION_STATES_DTE * const xo_operational_state)
{
    uint8_t  sub_state_string_offset = 0;


    if ( g_software_state != NGPON_SOFTWARE_STATE_INITIALIZED )
    {
        return PON_ERROR_INVALID_STATE;
    }
    /*
     *   Sub-states of NGPON2 state machine are reported via "sub_state" parameter
     *
     * Since original intention was to present unknown/standby/operational/stop
     * NGPON2 state machine sub states are represented by values above rdpa_pon_oper_state_stop 
     * in rdpa_pon_sub_state enum - therefore offset is required
     */
    switch (g_xgpon_db.link_params.operation_sm.activation_state)
    {
       case OPERATION_STATE_O1:
         sub_state_string_offset = O1_SUB_STATE_STRINGS_IN_RDPA ;
         break;

      case OPERATION_STATE_O5:
         sub_state_string_offset = O5_SUB_STATE_STRINGS_IN_RDPA ;
         break;

      case OPERATION_STATE_O8:
         sub_state_string_offset = O8_SUB_STATE_STRINGS_IN_RDPA ;
         break;

      default:
        sub_state_string_offset = 0;
    }

    *xo_state = g_xgpon_db.link_params.operation_sm.link_state ;
    *xo_sub_state = g_xgpon_db.link_params.sub_sm_state + sub_state_string_offset ;
    *xo_operational_state = g_xgpon_db.link_params.operation_sm.activation_state ;

    return PON_NO_ERROR;
}

PON_ERROR_DTE ngpon_get_link_parameters ( rdpa_gpon_link_cfg_t * const xo_parameters )
{
    rdpa_gpon_link_cfg_t link_parameters ;

    if ( g_software_state != NGPON_SOFTWARE_STATE_INITIALIZED )
    {
        return PON_ERROR_INVALID_STATE;
    }

    link_parameters.rx_din_polarity                    = g_xgpon_db.rx_params.rx_din_polarity;
    link_parameters.transceiver_power_calibration_mode = g_xgpon_db.tx_params.tx_pls_enable;
    link_parameters.tx_data_polarity                   = g_xgpon_db.tx_params.tx_data_out_polarity;

    link_parameters.transceiver_dv_hold_pattern           = g_xgpon_db.physic_params.transceiver_dv_hold_pattern;
    link_parameters.transceiver_dv_polarity               = g_xgpon_db.physic_params.transceiver_dv_polarity;
    link_parameters.transceiver_dv_setup_pattern          = g_xgpon_db.physic_params.transceiver_dv_setup_pattern;
    link_parameters.transceiver_power_calibration_pattern = 0; //g_xgpon_db.physic_params. ;
    link_parameters.transceiver_power_calibration_size    = 0; //g_xgpon_db.physic_params. ;
    link_parameters.min_response_time                     = g_xgpon_db.physic_params.min_response_time;
    link_parameters.number_of_psyncs_for_lof_assertion    = g_xgpon_db.physic_params.num_of_psyncs_for_lof_assertion;
    link_parameters.number_of_psyncs_for_lof_clear        = g_xgpon_db.physic_params.num_of_psyncs_for_lof_clear;

    link_parameters.ber_interval                   = g_xgpon_db.onu_params.ber_interval;
    link_parameters.to1_timeout                    = g_xgpon_db.onu_params.to1_timer_timeout;
    link_parameters.to2_timeout                    = g_xgpon_db.onu_params.to2_timer_timeout;
#ifdef SUPPORT_TO6
    link_parameters.to6_timeout                    = g_xgpon_db.onu_params.to6_timer_timeout;
#endif
    link_parameters.dwell_timer_timeout            = g_xgpon_db.onu_params.dwell_timer_timeout;
    link_parameters.ber_threshold_for_sd_assertion = g_xgpon_db.onu_params.ber_threshold_for_sd_assertion;
    link_parameters.ber_threshold_for_sf_assertion = g_xgpon_db.onu_params.ber_threshold_for_sf_assertion;

    /* Set output values */
    *xo_parameters = link_parameters ;

    return ( PON_NO_ERROR ) ;
}

static void reverse_8bytes(uint8_t v[])
{
    int i;
    uint8_t t;

    for ( i = 0; i < 8/2; i++ ) {
        t = v[i];
        v[i] = v[8-1-i];
        v[8-1-i] = t;
    }
}

PON_ERROR_DTE ngpon_get_burst_prof(rdpa_gpon_burst_prof_t * const xo_burst_prof, const int index)
{
    const XGPON_BURST_PROFILE_INFO *src;

    if (g_software_state != NGPON_SOFTWARE_STATE_INITIALIZED)
        return PON_ERROR_INVALID_STATE;

    if (index > NGPON_BURST_PROFILE_INDEX_HIGH)
        return PON_ERROR_PARAMETER_OUT_OF_RANGE_ERROR;

    src = &g_xgpon_db.link_params.burst_profiles.profiles[index];

    if (!src->profile_enable)
        return PON_BURST_PROF_NOT_ENABLED_YET;

    memset(xo_burst_prof, 0, sizeof(*xo_burst_prof));

    xo_burst_prof->profile_enable           = src->profile_enable;
    xo_burst_prof->profile_index            = src->profile_index;
    xo_burst_prof->profile_version          = src->profile_version;
    xo_burst_prof->fec_ind                  = src->fec_ind;
    xo_burst_prof->delimiter_len            = src->delimiter_len;
    xo_burst_prof->fec_type                 = src->fec_type;
    memcpy(xo_burst_prof->delimiter, src->delimiter, DELIMITER_MAX_LENGTH);
    xo_burst_prof->preamble_len              = src->preamble_len;
    xo_burst_prof->preamble_repeat_counter   = src->preamble_repeat_counter;
    memcpy(xo_burst_prof->preamble, src->preamble, PREAMBLE_MAX_LENGTH);
    memcpy(xo_burst_prof->pon_tag, src->pon_tag, PON_TAG_SIZE);

#ifdef G989_3_AMD2
    xo_burst_prof->downstream_pon_id         = src->downstream_pon_id;
    xo_burst_prof->cross                     = src->cross;
#endif

    xo_burst_prof->specific_line_rate        = src->specific_line_rate;

    /* Reverse for print order */
    reverse_8bytes(xo_burst_prof->preamble);
    reverse_8bytes(xo_burst_prof->pon_tag);

    return PON_NO_ERROR;
}

PON_ERROR_DTE ngpon_get_fec_from_burst_profile(uint8_t *fec_ind, int size)
{
    PON_ERROR_DTE rc;
    rdpa_gpon_burst_prof_t burst_prof;
    int i;

    if ( fec_ind == NULL )
    {
        return PON_ERROR_INVALID_PARAMETER;
    }

    for ( i = 0; i < MIN(size, (NGPON_BURST_PROFILE_INDEX_HIGH + 1)); i++ )
    {
        rc = ngpon_get_burst_prof (&burst_prof, i);
        if ( rc != PON_NO_ERROR )
        {
            break;
        }
        fec_ind[i] = burst_prof.fec_ind;
    }

    return rc;
}

PON_ERROR_DTE ngpon_get_onu_id ( uint16_t * const xo_onu_id )
{
    if ( g_software_state != NGPON_SOFTWARE_STATE_INITIALIZED )
    {
        return PON_ERROR_INVALID_STATE;
    }

    *xo_onu_id = g_xgpon_db.onu_params.onu_id;

    return ( PON_NO_ERROR ) ;
}

PON_ERROR_DTE ngpon_get_overhead_and_length(PON_TX_OVERHEAD_DTE  * const xo_pon_overhead, uint8_t * const xo_pon_overhead_length,
                                             uint8_t * const xo_pon_overhead_repetition_length, uint8_t * const xo_pon_overhead_repetition)
{

    if (g_software_state != NGPON_SOFTWARE_STATE_INITIALIZED)
    {
        return PON_ERROR_INVALID_STATE;
    }

    return PON_NO_ERROR;
}

PON_ERROR_DTE ngpon_get_transceiver_power_level(uint8_t * const xo_transceiver_power_level)
{
    if (g_software_state != NGPON_SOFTWARE_STATE_INITIALIZED)
    {
        return PON_ERROR_INVALID_STATE;
    }

    /* Current power-level of the optical transceiver */
    /* No support in DB */
    *xo_transceiver_power_level = 0; //g_xgpon_db.onu_params.

    return ( PON_NO_ERROR ) ;
}

PON_ERROR_DTE ngpon_get_equalization_delay (uint32_t* const xo_equalization_delay)
{
    if (g_software_state != NGPON_SOFTWARE_STATE_INITIALIZED)
    {
        return PON_ERROR_INVALID_STATE;
    }

    *xo_equalization_delay = g_xgpon_db.physic_params.eqd_in_bits;

    return PON_NO_ERROR;
}

PON_ERROR_DTE ngpon_get_initial_equalization_delay (uint32_t* const xo_equalization_delay)
{
    if (g_software_state != NGPON_SOFTWARE_STATE_INITIALIZED)
    {
        return PON_ERROR_INVALID_STATE;
    }

    *xo_equalization_delay = g_xgpon_db.physic_params.eqd_in_bits_o5_entry;

    return PON_NO_ERROR;
}

PON_ERROR_DTE ngpon_get_aes_encryption_key ( AES_KEY_DTE * xi_aes_encryption_key, uint8_t xi_fragment_index )
{
    if ( g_xgpon_db.link_params.operation_sm.activation_state != OPERATION_STATE_O5 &&
         g_xgpon_db.link_params.operation_sm.activation_state != OPERATION_STATE_O7 )
    {
        return PON_ERROR_INVALID_STATE;
    }

    memcpy(xi_aes_encryption_key, &g_xgpon_db.link_params.key_sm.new_key[xi_fragment_index], 
        sizeof(AES_KEY_DTE));

    return PON_NO_ERROR;
}

PON_ERROR_DTE ngpon_set_multicast_encryption_key (uint8_t is_encrypted, uint32_t key_index, uint8_t* encryption_key)
{
    uint32_t *encryption_key_p = (uint32_t *) encryption_key;
    ngpon_rx_enc_key_valid  key_valid;
    int i;
    PON_ERROR_DTE ngpon_error = PON_NO_ERROR;

    AES_KEY e_engine_key;
    uint8_t decrypted_key [NGPON_DEFAULT_KEY_SIZE];

    if (is_encrypted && (g_xgpon_db.link_params.key_sm.key_state == CS_KEY_STATE_ACTIVE_KN4))
    {
        /* mcast key is encrypted and key exchange with OLT is completed */
        
        AES_set_decrypt_key (g_xgpon_db.onu_params.kek_in_bytes, 128, &e_engine_key);
        AES_decrypt (encryption_key, decrypted_key, &e_engine_key);
        encryption_key_p = (uint32_t *) decrypted_key; 
    }
    else if (is_encrypted)
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Encrypted multicast key received before key exchange completed !" ) ;
        return PON_ERROR_INVALID_STATE;
   }   

    ngpon_error = ag_drv_ngpon_rx_enc_key_valid_get (&key_valid);
    if (ngpon_error != PON_NO_ERROR)
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                "Unable to get key valid (rx) : error %d !", ngpon_error ) ;
    }

    /*  Write new key to Multicast_keyX and set as valid  */
    if (key_index == KEY_INDEX_FIRST_KEY) 
    {
        for (i=0; i<4; i++)
        {
            ngpon_error = ag_drv_ngpon_rx_enc_key1_mcst_set(i, htonl(*(encryption_key_p+i)));
            if (ngpon_error != PON_NO_ERROR)
            {
                p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to write word %d of the key to rx: error %d !", i, ngpon_error) ;
            }
        }
        key_valid.key1_mcst = BDMF_TRUE ;
    }
    else
    {
        for (i=0 ; i < 4 ; i ++ )
        {
            ngpon_error = ag_drv_ngpon_rx_enc_key2_mcst_set(i, htonl(*(encryption_key_p+i)));
            if ( ngpon_error != PON_NO_ERROR )
            {
                p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to write word %d of the key to rx: error %d !", i, ngpon_error);
            }
        }
        key_valid.key2_mcst = BDMF_TRUE ;
    }

    ngpon_error = ag_drv_ngpon_rx_enc_key_valid_set (&key_valid);
    if (ngpon_error != PON_NO_ERROR)
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                "Unable to set key valid (rx) : error %d !", ngpon_error ) ;
    }

    if (ngpon_error == PON_NO_ERROR)
    {
        /* Dump New key */
        p_log (ge_onu_logger.sections.stack.upstream_ploam.key_report_message_id,
                "New Key has been written to MAC RX :") ;
        dump_key (encryption_key, CE_XGPON_DEFAULT_AES_KEY_BYTES_SIZE);
    }
    return ngpon_error;
}


PON_ERROR_DTE ngpon_get_multicast_encryption_key (uint32_t key_index, uint8_t* encryption_key, uint8_t* mcast_key_valid)
{
   uint32_t *encryption_key_p = (uint32_t *) encryption_key;
   ngpon_rx_enc_key_valid  key_valid;
   int i;
   PON_ERROR_DTE ngpon_error = PON_NO_ERROR;
   

   ngpon_error = ag_drv_ngpon_rx_enc_key_valid_get (&key_valid);
   if (ngpon_error != PON_NO_ERROR)
   {
      p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
              "Unable to get key valid (rx) : error %d !", ngpon_error ) ;
   }

   /*  Read new key from Multicast_keyX */
   if (key_index == KEY_INDEX_FIRST_KEY) 
   {
      for (i=0; i<4; i++)
      {
         ngpon_error = ag_drv_ngpon_rx_enc_key1_mcst_get(i, encryption_key_p+i);
         if (ngpon_error != PON_NO_ERROR)
         {
           p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to read word %d of the key to rx: error %d !", i, ngpon_error) ;
         }
      }
      *mcast_key_valid =  key_valid.key1_mcst;
   }
   else
   {
      for (i=0 ; i < 4 ; i ++ )
      {
         ngpon_error = ag_drv_ngpon_rx_enc_key2_mcst_get(i, encryption_key_p+i);
         if ( ngpon_error != PON_NO_ERROR )
         {
           p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to read word %d of the key to rx: error %d !", i, ngpon_error);
         }
      }
      *mcast_key_valid = key_valid.key2_mcst;
   }

   *encryption_key = ntohl(*encryption_key);
    
   /* TODO: Encrypt with AES-ECB using the KEK */

   if (ngpon_error == PON_NO_ERROR)
   {
       /* Dump New key */
      p_log (ge_onu_logger.sections.stack.upstream_ploam.key_report_message_id,
          "Key has been read from MAC RX :") ;
      dump_key (encryption_key, CE_XGPON_DEFAULT_AES_KEY_BYTES_SIZE);
   }
   return ngpon_error;
}

PON_ERROR_DTE ngpon_get_rxpon_ploam_counters (PON_RX_PLOAM_COUNTERS_DTE * const xo_rxpon_ploam_counters)
{
    uint16_t counter0, counter1;

    if (g_software_state != NGPON_SOFTWARE_STATE_INITIALIZED)
    {
            return PON_ERROR_INVALID_STATE;
    }

    ag_drv_ngpon_rx_pm_plp_valid_onuid_get(0, &counter0);
    ag_drv_ngpon_rx_pm_plp_valid_onuid_get(1, &counter1);

    xo_rxpon_ploam_counters->valid_onu_id_ploam_counter = counter0 + counter1;

    ag_drv_ngpon_rx_pm_plp_valid_bcst_get(&counter0);

    xo_rxpon_ploam_counters->valid_broadcast_ploam_counter = counter0;


    xo_rxpon_ploam_counters->ploam_total_counter          = g_pon_ploam_pm_counters.rx_ploam_total;
    g_pon_ploam_pm_counters.rx_ploam_total = 0;

    xo_rxpon_ploam_counters->ploam_mic_error_counter         = g_pon_ploam_pm_counters.rx_ploam_mic_error;
    g_pon_ploam_pm_counters.rx_ploam_mic_error = 0;

    xo_rxpon_ploam_counters->ploam_profiles_counter          = g_pon_ploam_pm_counters.rx_ploam_profiles;
    g_pon_ploam_pm_counters.rx_ploam_profiles = 0;

    xo_rxpon_ploam_counters->ploam_ranging_in_o5_counter = g_pon_ploam_pm_counters.rx_ploam_ranging_in_o5;
    g_pon_ploam_pm_counters.rx_ploam_ranging_in_o5 = 0;

    xo_rxpon_ploam_counters->ploam_ranging_counter           = g_pon_ploam_pm_counters.rx_ploam_ranging;
    g_pon_ploam_pm_counters.rx_ploam_ranging = 0;

    xo_rxpon_ploam_counters->ploam_deactivate_counter        = g_pon_ploam_pm_counters.rx_ploam_deactivate;
    g_pon_ploam_pm_counters.rx_ploam_deactivate = 0;

    xo_rxpon_ploam_counters->ploam_disable_sn_counter        = g_pon_ploam_pm_counters.rx_ploam_disable_sn;
    g_pon_ploam_pm_counters.rx_ploam_disable_sn = 0;

    xo_rxpon_ploam_counters->ploam_req_registration_counter  = g_pon_ploam_pm_counters.rx_ploam_req_registration;
    g_pon_ploam_pm_counters.rx_ploam_req_registration = 0;

    xo_rxpon_ploam_counters->ploam_assign_alloc_id_counter   = g_pon_ploam_pm_counters.rx_ploam_assign_alloc_id;
    g_pon_ploam_pm_counters.rx_ploam_assign_alloc_id = 0;

    xo_rxpon_ploam_counters->ploam_key_control_counter       = g_pon_ploam_pm_counters.rx_ploam_key_control;
    g_pon_ploam_pm_counters.rx_ploam_key_control = 0;

    xo_rxpon_ploam_counters->ploam_sleep_allow_counter       = g_pon_ploam_pm_counters.rx_ploam_sleep_allow;
    g_pon_ploam_pm_counters.rx_ploam_sleep_allow = 0;

    xo_rxpon_ploam_counters->ploam_unknown_counter = 0;    /* Not supported yet */

    return PON_NO_ERROR;
}

PON_ERROR_DTE ngpon_get_txpon_ploam_counters (PON_TX_PLOAM_COUNTERS_DTE * const xo_txpon_ploam_counters)
{

    xo_txpon_ploam_counters->ploam_total_counter = g_pon_ploam_pm_counters.tx_ploam_total;
    g_pon_ploam_pm_counters.tx_ploam_total = 0;

    xo_txpon_ploam_counters->ploam_regist_counter = g_pon_ploam_pm_counters.tx_ploam_regist;
    g_pon_ploam_pm_counters.tx_ploam_regist = 0;

    xo_txpon_ploam_counters->ploam_ack_counter = g_pon_ploam_pm_counters.tx_ploam_ack;
    g_pon_ploam_pm_counters.tx_ploam_ack = 0;

    xo_txpon_ploam_counters->ploam_key_report_counter = g_pon_ploam_pm_counters.tx_ploam_key_report;
    g_pon_ploam_pm_counters.tx_ploam_key_report = 0;

    xo_txpon_ploam_counters->ploam_sleep_request = g_pon_ploam_pm_counters.tx_ploam_sleep_request;
    g_pon_ploam_pm_counters.tx_ploam_sleep_request = 0;


    return PON_NO_ERROR;
}

PON_ERROR_DTE ngpon_get_txpon_ploam_buff_counters (uint32_t *normal_ploam_buff_counter, uint32_t *idle_ploam_buff_counter)
{
    uint32_t tx_reg_ploam_buff_counter;

    ag_drv_ngpon_tx_perf_mon_req_plm_get(NGPON_PLOAM_TYPE_NORMAL, normal_ploam_buff_counter);
    ag_drv_ngpon_tx_perf_mon_req_plm_get(NGPON_PLOAM_TYPE_REGISTRATION, &tx_reg_ploam_buff_counter);

    *normal_ploam_buff_counter += tx_reg_ploam_buff_counter;
    ag_drv_ngpon_tx_perf_mon_req_plm_get(NGPON_PLOAM_TYPE_IDLE_OR_SN, idle_ploam_buff_counter);

    return PON_NO_ERROR;    
}

PON_ERROR_DTE ngpon_get_txpon_pm_counters(uint16_t *const illegal_access_counter)
{
    int drv_error;
 
    drv_error = ag_drv_ngpon_tx_perf_mon_ilgl_accs_cnt_get(illegal_access_counter);
    if (drv_error > 0)
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to read illegal_access_counter due to driver error %d.", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    return PON_NO_ERROR;
}

PON_ERROR_DTE ngpon_get_port_id_configuration(PON_FLOW_ID_DTE xi_flow_id, bool * const xo_filter_status, PON_PORT_ID_DTE * const xo_port_id_filter,
                                              PON_PORT_ID_DTE * const xo_port_id_mask, int * const xo_encryption_mode, PON_FLOW_TYPE_DTE * const xo_flow_type,
                                              PON_FLOW_PRIORITY_DTE * const xo_flow_priority, bool * xo_crc_enable)
{
    /*
     * Since the encryption ring configuration is provided in the MIB format:
     *     0 - unencrypted
     *     1 - unicast encryption (bidirectional)
     *     2 - multicast encryption at this GEM
     *     3 - unicast encryption (downstream only)
     *  while the register is set to:
     *     0 - ONU#1 key set
     *     1 - ONU#2 key set
     *     2 - multicast key set
     *     3 - plain text (no encryption)
     *  the mapping is provided by the following table
     */
  static uint8_t reg_to_enc_ring_mapping[] = {   /* In case the encryption is enabled: */
      1, /* unicast encryption, we _always_ use keys of ONU #1  */
      1, /* unicast encryption (not used) */
      2, /* multicast key set */
      0  /* unencrypted */
    } ;

    if (g_software_state != NGPON_SOFTWARE_STATE_INITIALIZED)
    {
        return PON_ERROR_INVALID_STATE;
    }

    *xo_filter_status = g_xgpon_db.ds_xgem_flow_table[xi_flow_id].enable_flag;
    *xo_port_id_filter = g_xgpon_db.ds_xgem_flow_table[xi_flow_id].xgem_port_id;
    *xo_port_id_mask = g_xgpon_db.ds_xgem_flow_table[xi_flow_id].xgem_port_mask_id;
    *xo_encryption_mode = reg_to_enc_ring_mapping[g_xgpon_db.ds_xgem_flow_table[xi_flow_id].encryption_ring];
    *xo_flow_type = (g_xgpon_db.ds_xgem_flow_table[xi_flow_id].flow_priority == PON_FLOW_PRIORITY_OMCI)? 
        PON_FLOW_TYPE_TDM /* is interpreded as OMCI by RDPA */ : PON_FLOW_TYPE_ETH; 
    *xo_flow_priority = g_xgpon_db.ds_xgem_flow_table[xi_flow_id].flow_priority;
    *xo_crc_enable = g_xgpon_db.ds_xgem_flow_table[xi_flow_id].crc_enable;

    return PON_NO_ERROR;
}

PON_ERROR_DTE ngpon_get_encryption_error_counter(uint32_t *const xo_rx_encryption_error)
{
    if (g_software_state != NGPON_SOFTWARE_STATE_INITIALIZED)
    {
        return PON_ERROR_INVALID_STATE;
    }

    /* No support in H/W */
    *xo_rx_encryption_error = 0;

    return PON_NO_ERROR;
}

PON_ERROR_DTE ngpon_get_tcont_configuration(PON_TCONT_ID_DTE xi_tcont_id, PON_TCONT_DTE * const xo_tcont_cfg )
{
    uint32_t index;

    if (g_software_state != NGPON_SOFTWARE_STATE_INITIALIZED)
    {
        return PON_ERROR_INVALID_STATE;
    }

    if ( !NGPON_TCONT_ID_IN_RANGE ( xi_tcont_id ) )
    {
        return PON_ERROR_PARAMETER_OUT_OF_RANGE_ERROR ;
    }

    for ( index = 0 ; index < NGPON_MAX_NUM_OF_TCONT_IDS ; index++ )
    {
        if (g_xgpon_db.tconts_table[index].config_tcont_valid_flag == BDMF_TRUE &&
            g_xgpon_db.tconts_table[index].tcont_id == xi_tcont_id)
        {
            xo_tcont_cfg->tcont_id = xi_tcont_id;
            xo_tcont_cfg->alloc_id = g_xgpon_db.tconts_table[index].alloc_id;
            xo_tcont_cfg->assign_alloc_valid_flag = g_xgpon_db.tconts_table[index].assign_alloc_valid_flag;
            xo_tcont_cfg->config_tcont_valid_flag = g_xgpon_db.tconts_table[index].config_tcont_valid_flag;
            xo_tcont_cfg->tcont_queue_size = g_xgpon_db.tconts_table[index].tcont_queue_size;
            break;
        }
    }
    if ( index == NGPON_MAX_NUM_OF_TCONT_IDS )
    {
        return ( PON_ERROR_TCONT_NOT_ASSIGNED );
    }

    return ( PON_NO_ERROR ) ;
}

PON_ERROR_DTE ngpon_get_tcont_queue_pm_counters(PON_FIFO_ID_DTE xi_fifo_id, uint32_t * const xo_transmitted_idle_counter,
                                                uint32_t * const xo_transmitted_gem_counter, uint32_t * const xo_transmitted_packet_counter,
                                                uint16_t *const xo_requested_dbr_counter, uint16_t * const xo_valid_access_counter)
{
    PON_ERROR_DTE drv_error;

    if (g_software_state != NGPON_SOFTWARE_STATE_INITIALIZED)
    {
        return PON_ERROR_INVALID_STATE;
    }

    if (xi_fifo_id > 3)
    {
        return PON_ERROR_PARAMETER_OUT_OF_RANGE_ERROR ;
    }

    drv_error = ag_drv_ngpon_tx_perf_mon_tx_xgem_idle_cnt_get(xi_fifo_id, xo_transmitted_idle_counter);
    if (drv_error > 0)
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to read transmitted_idle_counter due to driver error %d.", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    drv_error = ag_drv_ngpon_tx_perf_mon_tx_xgem_frm_cnt_get(xi_fifo_id, xo_transmitted_gem_counter);
    if (drv_error > 0)
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to read transmitted_gem_counter due to driver error %d.", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    drv_error = ag_drv_ngpon_tx_perf_mon_tx_pckt_cnt_get(xi_fifo_id, xo_transmitted_packet_counter);
    if (drv_error > 0)
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to read transmitted_packet_counter due to driver error %d.", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    drv_error = ag_drv_ngpon_tx_perf_mon_rx_accs_cnt_get(xi_fifo_id, xo_valid_access_counter);
    if (drv_error > 0)
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to read valid_access_counter due to driver error %d.", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    drv_error = ag_drv_ngpon_tx_perf_mon_req_dbr_cnt_get(xi_fifo_id, xo_requested_dbr_counter);
    if (drv_error > 0)
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to read requested_dbr_counter due to driver error %d.", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    return PON_NO_ERROR;
}

PON_ERROR_DTE ngpon_rx_get_receiver_status(bdmf_boolean *lof_state, bdmf_boolean *fec_state, bdmf_boolean *lcdg_state)
{
    PON_ERROR_DTE drv_error;
    bdmf_boolean pon_id, fwi;
    uint32_t     reg;

    drv_error = ag_drv_ngpon_rx_gen_rcvrstat_get(lof_state, lcdg_state, &pon_id, &fwi);

    /* not supported in H/W for XG-PON and XGS */
    *fec_state = BDMF_TRUE;

    if (IS_NGPON2(g_xgpon_db.onu_params.stack_mode))
    {
        NGPON_READ_32(NGPON_RX_DBG_GENSTAT, reg);
        *fec_state = ((reg & 0x3)  == 0x3)? BDMF_FALSE : BDMF_TRUE ;
    }
    
    if (drv_error > 0)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to read recevier status due to driver error %d", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    return PON_NO_ERROR;
}

PON_ERROR_DTE ngpon_get_rxpon_pm_counters (PON_RXPON_PM_COUNTERS * const rxpon_pm_counters)
{
    PON_ERROR_DTE rc;
 
    rc = ngpon_get_all_rx_counters(&g_rx_counters, BDMF_FALSE);
    if (rc == PON_NO_ERROR)
    {
        rxpon_pm_counters->PSBd_hec_fix_count =           g_rx_counters.superframe_hec_fix_counter + g_rx_counters.pon_id_hec_fix_counter;
        rxpon_pm_counters->PSBd_hec_error_count =         g_rx_counters.sync_ponid_hec_err_counter;
        rxpon_pm_counters->hlend_hec_fix_count =          g_rx_counters.hlend_hec_fix_counter;
        rxpon_pm_counters->hlend_hec_error_count =        g_rx_counters.hlend_hec_err_counter;
        rxpon_pm_counters->bwmap_hec_fix_count =          g_rx_counters.bwmap_hec_err_counter;
        rxpon_pm_counters->bwmap_hec_error_count =        g_rx_counters.bwmap_hec_fix_counter;        
        rxpon_pm_counters->XGEM_key_errors =              g_rx_counters.xgem_frame_invalid_key_idx_counter;
        rxpon_pm_counters->XGEM_HEC_error_count =         g_rx_counters.lcdg_counter;
        rxpon_pm_counters->fs_bip_err_count =             g_rx_counters.fs_bip_err_counter;
        rxpon_pm_counters->FEC_corrected_bits =           g_rx_counters.corrected_fec_bits_counter;
        rxpon_pm_counters->FEC_corrected_symbols =        g_rx_counters.corrected_fec_symbols_counter;
        rxpon_pm_counters->FEC_corrected_code_words =     g_rx_counters.corrected_fec_words_counter;
        rxpon_pm_counters->FEC_uncorrectable_code_words = g_rx_counters.uncorrected_fec_words_counter;
        rxpon_pm_counters->del_pass_pkt_counter         = g_rx_counters.del_pass_pkt_counter;
        rxpon_pm_counters->success_activations =          g_gen_counters.success_activations_counter;
    }
    else
    {
        memset (rxpon_pm_counters, 0, sizeof(PON_RXPON_PM_COUNTERS));
    }

    return rc;
}

PON_ERROR_DTE ngpon_tx_get_flush_valid_bit(uint8_t *tcont_id, bdmf_boolean *flush_enable,
                                           bdmf_boolean *flush_immediate, bdmf_boolean *flush_done)
{
    PON_ERROR_DTE drv_error;    

    drv_error = ag_drv_ngpon_tx_cfg_tcont_flush_get(tcont_id, flush_enable, flush_immediate);
    if (drv_error > 0)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Failed to read flush parameters due to driver error %d", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    drv_error = ag_drv_ngpon_tx_status_tcont_flsh_done_get(flush_done);
    if (drv_error > 0)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Failed to read flush status due to driver error %d", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    return PON_NO_ERROR;
}

PON_ERROR_DTE ngpon_get_pon_id_parameters (PON_ID_PARAMETERS *xo_pon_param)
{
    /*PON_ID_PARAMETERS pon_param;

    pon_param.pon_id_type = g_xgpon_db.onu_params.

    memcpy(xo_pon_param, &pon_param, sizeof(PON_ID_PARAMETERS));*/

    return PON_NO_ERROR;
}


PON_ERROR_DTE ngpon_modify_tcont (PON_TCONT_ID_DTE xi_tcont_id,
    PON_ALLOC_ID_DTE xi_new_alloc_id)
{
    PON_ERROR_DTE rc = PON_NO_ERROR;
    NGPON_ASSIGN_ALLOC_ID_INDICATION_PARAMS alloc_id_cfg = {};

    rc = ngpon_remove_tcont (xi_tcont_id);
    if (rc != PON_NO_ERROR)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Attempt to modify non-existent T-CONT tcont_id=%d rc=%d",
            (int) xi_tcont_id, rc);
        return rc;
    }
    alloc_id_cfg.alloc_id = xi_new_alloc_id;
    alloc_id_cfg.assign_flag = BDMF_TRUE;

    ngpon_config_alloc_id (alloc_id_cfg);

    rc= ngpon_assign_tcont (xi_tcont_id, xi_new_alloc_id);
    if (rc != PON_NO_ERROR)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Failed to assign T-CONT to Alloc-ID alloc_id=%d tcont=%d rc=%d",
            (int) xi_new_alloc_id, (int) xi_tcont_id, rc);
    }

    return PON_NO_ERROR;  
}

void ngpon_configure_omci_key (uint8_t *omci_ik_p)
{
  memcpy (g_xgpon_db.onu_params.omci_ik_in_bytes, omci_ik_p, NGPON_DEFAULT_KEY_SIZE);
}


void ngpon_configure_tx_ploam_key(uint8_t *ploam_tx_ik_p)
{
    PON_ERROR_DTE xgpon_error = PON_NO_ERROR;  

    memcpy (g_xgpon_db.onu_params.ploam_ik_in_bytes, ploam_tx_ik_p, NGPON_DEFAULT_KEY_SIZE);

    xgpon_error = set_tx_ploam_key (NGPON_ENCRYP_PLOAM_KEY_TYPE_ONU_1);
    if (xgpon_error != PON_NO_ERROR)
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to set default Tx ploam_key: error %d", xgpon_error);
    }
}

void ngpon_configure_rx_ploam_key(uint8_t *ploam_rx_ik_p)
{
    PON_ERROR_DTE xgpon_error = PON_NO_ERROR;  

    memcpy (g_xgpon_db.onu_params.ploam_ik_in_bytes, ploam_rx_ik_p, NGPON_DEFAULT_KEY_SIZE);

    xgpon_error = set_rx_ploam_key (NGPON_ENCRYP_PLOAM_KEY_TYPE_ONU_1);
    if (xgpon_error != PON_NO_ERROR)
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to set default Tx ploam_key: error %d", xgpon_error);
    }
}


/******************************************************************************/
/*                                                                            */
/* Description:                                                               */
/*                                                                            */
/*   Check, whether the SFC_INDICATION is enabled - means that                */
/* somebody is expected to handle this interrupt                              */
/*                                                                            */
/******************************************************************************/
bdmf_boolean ngpon_is_sfc_indication_int_set ()
{
    PON_ERROR_DTE stack_error ;
    uint32_t ms_value;
    uint8_t  enable;
    uint8_t  holdover;

    

    stack_error = ag_drv_ngpon_rx_gen_sync_sfc_ind_get (&ms_value, &enable, &holdover) ;
    if (stack_error != PON_NO_ERROR)
    {
        return BDMF_FALSE ;
    }

    return enable ;
}

/******************************************************************************/
/*                                                                            */
/* Description:                                                               */
/*                                                                            */
/*   Configure SYNC_SFC_IND Register and enable corresponding interrupt       */
/* somebody is expected to handle this interrupt                              */
/*                                                                            */
/******************************************************************************/
PON_ERROR_DTE ngpon_set_sfc_indication_int (uint32_t sfc_msb, uint32_t sfc_lsb)
{
    PON_ERROR_DTE stack_error ;
    uint32_t ms_value ;
    uint8_t  enable ;
    uint8_t  holdover ;


    /*
     *  Set 'enable' bit in SYNC_SFC_IND Register to 0
     */
    stack_error = ag_drv_ngpon_rx_gen_sync_sfc_ind_get (&ms_value, &enable, &holdover) ;
    if (stack_error != PON_NO_ERROR)
    {
        return PON_ERROR_DRIVER_ERROR ;
    }
    enable = 0 ; 
    stack_error = ag_drv_ngpon_rx_gen_sync_sfc_ind_set (ms_value, enable, holdover) ;
    if (stack_error != PON_NO_ERROR)
    {
        return PON_ERROR_DRIVER_ERROR ;
    }
    
    /*
     * Set MSB and LSB
     */
    stack_error = ag_drv_ngpon_rx_gen_sync_sfc_ind_ls_set (sfc_lsb) ;
    if (stack_error != PON_NO_ERROR)
    {
        return PON_ERROR_DRIVER_ERROR ;
    }


    enable = 0 ;
    holdover = 0;
    stack_error = ag_drv_ngpon_rx_gen_sync_sfc_ind_set (sfc_msb, enable, holdover) ;
    if (stack_error != PON_NO_ERROR)
    {
        return PON_ERROR_DRIVER_ERROR ;
    }
    

    enable = 1 ;
    holdover = 0;
    stack_error = ag_drv_ngpon_rx_gen_sync_sfc_ind_set (sfc_msb, enable, holdover) ;
    if (stack_error != PON_NO_ERROR)
    {
        return PON_ERROR_DRIVER_ERROR ;
    }

    /*
     * Enable interrupt
     */

    g_xgpon_db.rx_ier_vector.sfc_indication_mask = BDMF_TRUE ;

    stack_error = ag_drv_ngpon_rx_int_ier_set (&g_xgpon_db.rx_ier_vector) ;
    if ( stack_error != PON_NO_ERROR )
    {
        return ( stack_error ) ;
    }
     
    return PON_NO_ERROR ;
}

/******************************************************************************/
/*                                                                            */
/* Description:                                                               */
/*                                                                            */
/*   Configure SYNC_SFC_IND Register and enable corresponding interrupt       */
/* somebody is expected to handle this interrupt                              */
/*                                                                            */
/******************************************************************************/
PON_ERROR_DTE ngpon_clear_sfc_indication_int ()
{
    PON_ERROR_DTE stack_error ;
    uint32_t ms_value ;
    uint8_t  enable ;
    uint8_t  holdover ;


    /*
     *  Set 'enable' bit in SYNC_SFC_IND Register to 0
     */
    stack_error = ag_drv_ngpon_rx_gen_sync_sfc_ind_get (&ms_value, &enable, &holdover) ;
    if (stack_error != PON_NO_ERROR)
    {
        return PON_ERROR_DRIVER_ERROR ;
    }
    enable = 0 ; 
    stack_error = ag_drv_ngpon_rx_gen_sync_sfc_ind_set (ms_value, enable, holdover) ;
    if (stack_error != PON_NO_ERROR)
    {
        return PON_ERROR_DRIVER_ERROR ;
    }
    /*
     * Disable interrupt
     */

    g_xgpon_db.rx_ier_vector.sfc_indication_mask = BDMF_FALSE ;

    stack_error = ag_drv_ngpon_rx_int_ier_set (&g_xgpon_db.rx_ier_vector) ;
    if ( stack_error != PON_NO_ERROR )
    {
        return ( stack_error ) ;
    }
     
    return PON_NO_ERROR ;

}


/******************************************************************************/
/* 96858 specific to recover rx mac after unexpected ds_fec toggle            */
/* toggle MAC_RX_ENABLE to unhang, wait until sync, and ignore LOF/XGEM       */
/* errors logged but should not prevent rx mac recovery                       */
/******************************************************************************/
void ngpon_pause_rx(void)
{
    int                 rc1, rc2, rc3, rc4, rc5, i;
    ngpon_rx_int_ier    ier_save = { .lof_state_change_mask = BDMF_TRUE, .lcdg_state_change_mask = BDMF_TRUE, .ponid_inconsist_mask = BDMF_TRUE, } , ier_tmp;
    ngpon_rx_gen_rcvrcfg rcvrcfg = {};
    ngpon_rx_int_isr    pending_rx_int;
    bdmf_boolean        frame_sync_state, xgem_sync_state, ponid_consist_state, fwi_state;

    if ((rc1 = ag_drv_ngpon_rx_int_ier_get(&ier_save))) 
    {
        p_log( ge_onu_logger.sections.stack.debug.sw_errors_id, "Failed to read IER vector", rc1) ;
    }
    else
    {
        ier_tmp = ier_save;
        ier_tmp.lcdg_state_change_mask = ier_tmp.lof_state_change_mask = BDMF_FALSE;
        if ((rc2 = ag_drv_ngpon_rx_int_ier_set(&ier_tmp)))
        {
            p_log( ge_onu_logger.sections.stack.debug.sw_errors_id, "Failed to set IER vector", rc2) ;
        }
    }

    if ((rc3 = ag_drv_ngpon_rx_gen_rcvrcfg_get(&rcvrcfg)))
    {
        p_log( ge_onu_logger.sections.stack.debug.sw_errors_id, "Failed to read RCVRCFG", rc3) ;
    }
    rcvrcfg.rx_enable = BDMF_FALSE;
    if ((rc3 = ag_drv_ngpon_rx_gen_rcvrcfg_set(&rcvrcfg)))
    {
        p_log( ge_onu_logger.sections.stack.debug.sw_errors_id, "Failed to set RCVRCFG rx_enable==FALSE", rc3) ;
    }

    udelay(RX_DISABLE_HOLD_USEC); /* rare event, no Rx and no Tx anyway, wont miss much... */

    rcvrcfg.rx_enable = BDMF_TRUE;
    if ((rc3 = ag_drv_ngpon_rx_gen_rcvrcfg_set(&rcvrcfg)))
    {
        p_log( ge_onu_logger.sections.stack.debug.sw_errors_id, "Failed to set RCVRCFG rx_enable==TRUE", rc3) ;
    }

    /* wait for sync and then erase lof/lcdg pending and record ds_fec */
    for (frame_sync_state = xgem_sync_state = ponid_consist_state = fwi_state = BDMF_FALSE, i = 0; i < 8; i++) {
        udelay(125);
        (void)ag_drv_ngpon_rx_gen_rcvrstat_get(&frame_sync_state, &xgem_sync_state, &ponid_consist_state, &fwi_state);
        if (frame_sync_state && xgem_sync_state && ponid_consist_state)
            break;
    }

    if (rc1 == 0)
    {
        if ((rc2 = ag_drv_ngpon_rx_int_ier_set(&ier_save)))
        {
            p_log( ge_onu_logger.sections.stack.debug.sw_errors_id, "Failed to restore IER vector", rc2) ;
        }
    }

    if ((rc4 = ag_drv_ngpon_rx_int_isr_get(&pending_rx_int)))
    {
        p_log( ge_onu_logger.sections.stack.debug.sw_errors_id, "Failed to read ISR vector", rc4) ;
    }
    else
    {
        p_log( ge_onu_logger.sections.stack.debug.sw_errors_id, "ignoring pending lof=%x and lcdg=%x", pending_rx_int.lof_state_change, pending_rx_int.lcdg_state_change);
        pending_rx_int.lof_state_change = pending_rx_int.lcdg_state_change = 0x1;
        if ((rc5 = ag_drv_ngpon_rx_int_isr_set(&pending_rx_int)))
        {
            p_log( ge_onu_logger.sections.stack.debug.sw_errors_id, "Failed to set ISR vector", rc5) ;
        }
    }
}

PON_ERROR_DTE ngpon_tx_get_dbr_cnt(uint8_t tcont_id, uint32_t *cnt_p)
{
    PON_ERROR_DTE drv_error = PON_NO_ERROR;

    if (tcont_id <= NGPON_TRAFFIC_TCONT_ID_HIGH)
    {
        NGPON_READ_32(NGPON_TX_STATUS_DBR_CNT + tcont_id*4, *cnt_p);
    }
    else
    {
        drv_error = PON_ERROR_INVALID_PARAMETER;   
    }

    return drv_error;
}

PON_ERROR_DTE ngpon_get_rogue_onu_counter (uint32_t *rogue_count)
{
    PON_ERROR_DTE rc = PON_NO_ERROR;

    *rogue_count = g_gen_counters.rogue_onu_counter;

    return rc;
}
/**
 * @brief SFP Tx power control wrapper
 * @param enable 
 */
void tx_sfp_ctrl_wrapper(int enable)
{
    trxbus_mac_rail_request(wantop_bus_get(), enable);
}
/**
 * @brief XGS MAC Tx enabler wrapper
 * @param enable 
 */
void tx_mac_ctrl_wrapper(int enable)
{
    if ( enable )
    {
        ag_drv_ngpon_rx_bwmap_trfc_allocid_en1_set(g_xgpon_db.onu_params.xi_alloc_bitmap & 0xFFFFFFFF); 
        ag_drv_ngpon_rx_bwmap_trfc_allocid_en2_set((g_xgpon_db.onu_params.xi_alloc_bitmap >> 32) & 0xFF);
    }
    else
    {
        ag_drv_ngpon_rx_bwmap_trfc_allocid_en1_set(0); 
        ag_drv_ngpon_rx_bwmap_trfc_allocid_en2_set(0);
    }
}
/**
 * @brief 
 * @param orig_lp_sojourn_time 
 * @return uint32_t 
 */
uint32_t lp_state_sojourn_fix(uint32_t orig_lp_sojourn_time)
{
    /* Reduce sojourn time to 80% */
    return 4 * orig_lp_sojourn_time / 5;
}
/**
 * @brief 
 * @param tcont_id 
 * @param val 
 * @return PON_ERROR_DTE 
 */
PON_ERROR_DTE  gpon_tx_dbr_cnt_get_wrapper(uint32_t tcont_id, uint64_t *val)
{
    uint32_t tmp_val;
    PON_ERROR_DTE rc;

    if ((PON_NO_ERROR == (rc = ngpon_tx_get_dbr_cnt((uint8_t)(tcont_id), &tmp_val))) && 
        (0 > (int32_t)tmp_val))
        rc = PON_ERROR_PARAMETER_OUT_OF_RANGE_ERROR;
    else
        *val = (uint64_t)tmp_val;

    return rc;
}
/**
 * @brief 
 * @param rate_treshold_bps 
 * @param max_nb_samples 
 * @param sampling_interval_usec 
 */
void pon_mon_params_default_get(uint32_t *rate_treshold_bps ,uint32_t *max_nb_samples, uint32_t *sampling_interval_usec)
{
    *rate_treshold_bps = DFT_XGS_TX_WS_RATE_THRESHOLD_BPS;
    *max_nb_samples = DFT_WS_XGS_MAX_NUM_BURST_SAMPLES;
    *sampling_interval_usec = DFT_XGS_TX_WS_RATE_MON_INTERVAL_USEC;
}

#if defined(CONFIG_BCM968850)
PON_ERROR_DTE ngpon_config_pfb(void)
{
    pfb_wan10_cfg_egr egr = {};
    PON_ERROR_DTE rc;

    /* 0 - for data */
    ag_drv_pfb_wan10_cfg_egr_get(0, &egr);
    egr.fifo_en = 1;
    egr.cr_rep_gran = 0x2;
    egr.my_ch_addr = 0x0;
    egr.ing_ch_addr = 0x0;
    egr.init_cr = 0x0;
    egr.ing_bb_id = 0x1;
    egr.init_addr_en = 1;
    egr.if_width = 0x1;
    egr.flush_en = 0;
    egr.iso_input = 0;
    rc = ag_drv_pfb_wan10_cfg_egr_set(0, &egr);
    if (rc)
        return rc;

    /* 1 - Request/Next alloc from MAC */
    ag_drv_pfb_wan10_cfg_egr_get(1, &egr);
    egr.fifo_en = 0x1;
    egr.cr_rep_gran = 0x2;
    egr.my_ch_addr = 0x1;
    egr.ing_ch_addr = 0x1;
    egr.init_cr = 0x0;
    egr.ing_bb_id = 0x1;
    egr.init_addr_en = 1;
    egr.if_width = 0x1;
    egr.flush_en = 0;
    egr.iso_input = 0;
    rc = ag_drv_pfb_wan10_cfg_egr_set(1, &egr);
    if (rc)
        return rc;

    return PON_NO_ERROR;
}
#endif
