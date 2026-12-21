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
#include <linux/list.h>
#include <linux/of.h>
#include <linux/of_address.h>

#include <bdmf_dev.h>
#if defined(CONFIG_BRCM_SMC_BOOT)
#include <bp3_license.h>
#endif
#include <pmc_wan.h>
#include "pon_sm_common.h"
#include "pon_pwm_ws_mon.h"
#include <wan_drv.h>
#include "trxbus.h"

#include "hsp_all.h"

/* driver */
#include "hsp_db.h"
#include "hsp_cfg.h"
#include "pon_pwm_api.h"
#ifdef CONFIG_BCM_GPON_TODD
#include "hsp_tod.h"
#endif
#include "aes_cmac.h"
#include "shared_utils.h"
#if defined(USE_LOGGER)
#include "gpon_logger.h"
#endif
#include "rogue_drv.h"
#include "hsp_tune.h"
#include "HSP_BLOCKS.h"

extern spinlock_t lock_ploam_list;
extern struct completion hsp_pon_task_exited;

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
extern PON_CALLBACKS hsp_callbacks;
extern const us_rate_constants_t us_rate_constants[];

/******************************************************************************/
/*                                                                            */
/* Types and values definitions                                               */
/*                                                                            */
/******************************************************************************/

extern const ru_block_rec *HSP_BLOCKS[];
#define HSP_VIRTUAL_BASE ((long unsigned int) HSP_BLOCKS[0]->addr[0])

#define HSP_WRITE_32(a,r)     WRITE_32(HSP_VIRTUAL_BASE + a, r)
#define HSP_READ_32(a,r)      READ_32(HSP_VIRTUAL_BASE + a, r)

/******************************************************************************/
/*                                                                            */
/* Functions Definitions                                                      */
/*                                                                            */
/******************************************************************************/

void hsp_pon_task ( void ) ;
void sm_general_set_initial_state( void );
PON_ERROR_DTE hsp_clear_ranging_alloc_table ( void );
PON_ERROR_DTE hsp_clear_traffic_alloc_table ( void );
PON_ERROR_DTE config_transceiver_data ( void );


bdmf_error_t send_message_to_pon_task ( PON_EVENTS_DTE xi_msg_opcode, ...);
PON_ERROR_DTE hsp_enable_alloc_id_and_tcont ( PON_TCONT_ID_DTE xi_tcont_id ,uint32_t xi_alloc_index,
    PON_ALLOC_ID_DTE xi_alloc_id );

PON_ERROR_DTE hsp_enable_alloc_id_by_index ( uint32_t xi_alloc_index, bdmf_boolean enable );

static PON_ERROR_DTE misc_cfg(uint32_t def_preamble0_value, uint32_t def_preamble1_value, hsp_tx_profile_profile_ctrl *profile_ctrl, uint32_t alloc_cfg1,
    uint32_t start_size, hsp_tx_cfg_func_en *tx_status, uint8_t speed, uint8_t standard, uint8_t txen);

static PON_ERROR_DTE hsp_config_ds_interleave(void);

/* Converts array of 4 bytes into word (incase memcpy is not good due to Big Little/Endian issues) */
static void bytes_to_word(uint8_t *xi_byte_array, uint32_t *xo_word)
{

  uint32_t  * xi_word_p = (uint32_t *) xi_byte_array;

  /* To write to the register : network order to ARM's Little Endian  */

    *xo_word = be32_to_cpu(*xi_word_p);
}

/* Simple error-propagation helper */
#define HSP_CHK(call) do { PON_ERROR_DTE __rc = (call); if (__rc) return __rc; } while (0)

/* LDPC configuration setup */
static PON_ERROR_DTE hsp_config_ldpc(void);
static PON_ERROR_DTE hsp_config_ldpc_itu_hsp_mode(void);
static PON_ERROR_DTE hsp_config_ldpc_25gspon_msa_mode(void);

/* WAN50 PFB Configuration setup */
static PON_ERROR_DTE hsp_config_pfb(void);

/**
 * @brief Set the TX Data Buffer Ready (DBR) flush bits in hardware
 *
 * Controls whether the HSP TX DBR flush logic is enabled or disabled.
 * When enabled, sets both the lower 32-bit and upper 8-bit DBR flush registers
 * to their respective full masks (0xFFFFFFFF and 0xFF). When disabled, clears
 * both registers to 0x0.
 *
 * @param[in] xi_flush_on  Enable (true) or disable (false) DBR flushing
 */
static inline void hsp_set_dbr_flush(bdmf_boolean xi_flush_on)
{
    uint32_t mask_lo = xi_flush_on ? 0xFFFFFFFF : 0x0;
    uint32_t mask_hi = xi_flush_on ? 0xFF : 0x0;
    HSP_WRITE_32(HSP_TX_DBR_FLSH_31_0, mask_lo);
    HSP_WRITE_32(HSP_TX_DBR_FLSH_39_32, mask_hi);
}

/*
 * The function sets the stack to operate in one of 3 modes:
 *    HSP_MODE_12_5G  - asymmetric 12.5G US and 50G DS HSP
 *    HSP_MODE_25G    - asymmetric 25G US 50G DS HSP
 *    HSP_MODE_50G    - symmetric 50G US 50G DS HSP
 * Requires _link_reset() to apply new stack mode to the HW
 */
void hsp_set_stack_mode (PON_MAC_MODE stack_mode, const uint32_t num_tconts)
{
  p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Stack mode is %d  ", stack_mode) ;

  g_hsp_db.onu_params.stack_mode = stack_mode;
  g_hsp_db.rx_params.rx_mac_mode = HSP_MODE_CODE_GET(HSP_MODE_50G);
  g_hsp_db.tx_params.tx_line_rate = hsp_get_us_rate_idx(stack_mode);

  g_hsp_db.tx_params.tx_frame_length    = us_rate_constants[g_hsp_db.tx_params.tx_line_rate].frame_params.words_per_frame;
  g_hsp_db.tx_params.tx_timeline_offset = us_rate_constants[g_hsp_db.tx_params.tx_line_rate].frame_params.timeline_offset;

  g_hsp_db.link_params.system_profile.system_profile_received = BDMF_TRUE;
  g_hsp_db.link_params.ch_profile.channel_profile_received = BDMF_TRUE;

#ifdef CONFIG_BCM_GPON_TODD   
    tod_init_sw(g_hsp_db.onu_params.stack_mode);
#endif 
    api_pwm_set_sm_stack_mode(stack_mode);
    if (IS_HSP(g_hsp_db.onu_params.stack_mode))
        api_pwm_set_sm_wsleep_mode();
    g_pon_common_database.num_tconts = num_tconts;
}

/*
 * The function gets the stack modes against hsp_set_stack_mode()
 */
void hsp_get_stack_mode (PON_MAC_MODE *stack_mode, uint32_t *num_tconts)
{
    if (!stack_mode || !num_tconts)
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "NULL pointer!");
        return;
    }

    *stack_mode = g_hsp_db.onu_params.stack_mode;
    *num_tconts = g_pon_common_database.num_tconts;
}

static void npon_stack_rogue_onu_detect_init (void)
{
    gl_rogue_onu_detect_cb.get_rogue_onu_detection_params = hsp_get_rogue_onu_detection_params;
    gl_rogue_onu_detect_cb.set_rogue_onu_detection_params = hsp_set_rogue_onu_detection_params;
    gl_rogue_onu_detect_cb.cfg_rogue_onu_interrupts = hsp_cfg_rogue_onu_interrupts;
}


PON_ERROR_DTE hsp_enable_transmitter ( bdmf_boolean tx_state )
{
  bdmf_boolean transmitter_enable ;
  bdmf_boolean standard ;
  bdmf_boolean speed ;
  PON_ERROR_DTE hsp_error ;


    hsp_error = ag_drv_hsp_tx_cfg_onu_tx_en_get(&transmitter_enable, &standard, &speed);
    if (hsp_error != PON_NO_ERROR)
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, 
           "Unable to Get Tx state due to Driver error %d !", hsp_error);
        return hsp_error;
    }
    standard = IS_HSP(g_hsp_db.rx_params.rx_mac_mode) ? HSP_MODE_CODE_GET(HSP_MODE_50G) : g_hsp_db.rx_params.rx_mac_mode;

    speed = g_hsp_db.tx_params.tx_line_rate;

    hsp_error = ag_drv_hsp_tx_cfg_onu_tx_en_set(tx_state, standard, speed);
 
    if (hsp_error != PON_NO_ERROR)
       p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, 
          "Unable to Set Tx state due to Driver error %d !", hsp_error);

    return hsp_error;
}

PON_ERROR_DTE hsp_set_omci_ctrl_msk (bdmf_boolean is_valid, uint8_t *msk_p)
{
    PON_ERROR_DTE ret = PON_NO_ERROR;

    if (is_valid && 
        (g_hsp_db.link_params.operation_sm.activation_state != OPERATION_STATE_O5)) 
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, 
           "OMCI-controlled Master Session Key can be set only in O5 state") ;
        ret = PON_ERROR_INVALID_STATE;
    }
    else
    {
        g_hsp_db.onu_params.msk.omci_ctrl_valid = is_valid ;
        if (is_valid)
        {
            memcpy (g_hsp_db.onu_params.msk.omci_ctl_msk, msk_p, HSP_DEFAULT_KEY_SIZE) ;
        }
        hsp_do_keys_gen ();
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, " Setting keys to HW");
        set_rx_ploam_key (HSP_ENCRYP_PLOAM_KEY_TYPE_ONU_1);
        set_tx_ploam_key (HSP_ENCRYP_PLOAM_KEY_TYPE_ONU_1);
    }
    return ret;
}

PON_ERROR_DTE hsp_get_kek (uint8_t *kek_p)
{
    PON_ERROR_DTE ret = PON_NO_ERROR;

    if (g_hsp_db.link_params.operation_sm.activation_state == OPERATION_STATE_O5)
    {
        memcpy (kek_p, g_hsp_db.onu_params.kek_in_bytes, HSP_DEFAULT_KEY_SIZE) ;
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
static int hsp_rx_pm_bwmap_tot_bw_tcont_get(uint32_t hsp_rx_onu_id, uint32_t *cnt)
{
    uint32_t raw_cnt;
    int rc;

    rc = ag_drv_hsp_rx_pm_bwmap_tot_bw_tcont_get (hsp_rx_onu_id, &raw_cnt);
    *cnt = raw_cnt << us_rate_constants[hsp_get_us_rate_idx(g_hsp_db.tx_params.tx_line_rate)].grant_size_shift;

    return rc;
}

/******************************************************************************/
/*                                                                            */
/* Description:                                                               */
/*                                                                            */
/*   XGPON modes use direct mapping of TCONTs 0..7 to corresponding c         */
/*   counters so there is no need to config mapping registers                 */
/*                                                                            */
/******************************************************************************/
static int hsp_dummy_cont_to_cntr_map (uint8_t map_cnt0 __attribute__((unused)),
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
int hsp_rx_pm_bwmap_num_alloc_tcont_get(uint32_t hsp_rx_onu_id, uint16_t *cnt)
{
    int rc;
    uint32_t assignable_cntr_id;

    assignable_cntr_id = hsp_rx_onu_id;

    rc = ag_drv_hsp_rx_pm_bwmap_num_alloc_tcont_get (assignable_cntr_id, cnt);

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
static int hsp_get_enforce_preamble(void)
{
    struct device_node *np = of_find_compatible_node(NULL, NULL, "brcm,hsp-drv");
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
bdmf_error_t hsp_software_init (void)
{
    PON_ERROR_DTE stack_error ;
    uint8_t mac_version_major ;
    uint8_t mac_version_minor ;
    uint32_t mac_date ;
    bdmf_boolean standard ;
    bdmf_boolean speed ;
    PON_ERROR_DTE hsp_error ;
    bdmf_boolean transmitter_enable ;
    PON_PWM_CBS xi_cbs;
    PON_PWM_ERR err_pwm;
    PON_BW_MON_LL_ACC bw_mon_hal_func = {
      hsp_dummy_cont_to_cntr_map,
      hsp_rx_pm_bwmap_tot_bw_tcont_get,
      hsp_rx_pm_bwmap_num_alloc_tcont_get,
      hsp_start_bw_recording,
      hsp_stop_bw_recording,
      hsp_read_bw_record,
      hsp_get_fec_from_burst_profile
    } ;

    p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "start %s", __FUNCTION__ ) ;

    /* Check software state */
    if ( g_software_state == HSP_SOFTWARE_STATE_INITIALIZED ) 
    {
        return HSP_ERROR_SOFTWARE_ALREADY_INITIALIZED;
    }

    init_globals();

    /* OS frequency */
    g_hsp_db.os_resources.os_frequency = bdmf_get_cpu_frequency () ;
    
    /* Allocate OS resources */
    stack_error = create_os_resources ( ) ;
    if ( stack_error != BDMF_ERR_OK )
        return stack_error;

    stack_error = ag_drv_hsp_rx_gen_version_get (&mac_version_minor, &mac_version_major, &mac_date) ;
    if (stack_error != PON_NO_ERROR)
        return stack_error ;

    p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,  
        "\nHSP MAC version Major-%d Minor-%d Date-0x%08X\n\n\n", 
        mac_version_major, mac_version_minor, mac_date) ;
     
    /* Change software state to initialized */
    g_software_state = HSP_SOFTWARE_STATE_INITIALIZED ;

    printk(KERN_INFO "Reading from Tx CFG ONU Tx En\n");
    hsp_error = ag_drv_hsp_tx_cfg_onu_tx_en_get(&transmitter_enable, &standard, &speed);
    if (hsp_error != PON_NO_ERROR)
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to Get Tx state due to Driver error %d !", hsp_error) ;
        return hsp_error ;
    }

    printk(KERN_INFO "Setting Tx DBR registers\n");
    stack_error = ag_drv_hsp_tx_int_isr0_set(&(hsp_tx_int_isr0){ 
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
                                                .tx_tcont_31_dbr = BDMF_FALSE,});
    if (stack_error != PON_NO_ERROR)
    {
        printk(KERN_ERR "ag_drv_hsp_tx_int_isr0_set(): Unable to Get Tx state due to Driver error %d !", stack_error) ;
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "ag_drv_hsp_tx_int_isr0_set(): Unable to Get Tx state due to Driver error %d !", stack_error) ;
       return stack_error ;
    }
    printk(KERN_INFO "ag_drv_hsp_tx_int_isr0_set(): OK\n");
    p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "ag_drv_hsp_tx_int_isr0_set(): OK");
    npon_stack_rogue_onu_detect_init();

    p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "npon_stack_rogue_onu_detect_init(): OK");
    printk(KERN_INFO "npon_stack_rogue_onu_detect_init(): OK\n");
#ifdef CONFIG_BCM_GPON_TODD   
    hsp_tod_register_funcs();
#endif 

    xi_cbs.pwm_lcdg_lof_oper = hsp_lcdg_lof_oper;
    xi_cbs.pwm_send_sr_ploam = hsp_send_sleep_request_ploam;
    xi_cbs.pwm_rx_traffic_oper = hsp_rx_traffic_oper;

    p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "api_pwm_init(): start");
    printk(KERN_INFO "api_pwm_init(): start\n");
    err_pwm = api_pwm_init(&xi_cbs); 
    if (err_pwm != PON_PWM_ERR_OK )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "api_pwm_init(): Driver error %d !", err_pwm) ;
        return PON_GENERAL_ERROR;
    }
    p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "api_pwm_init(): OK");
    printk(KERN_INFO "api_pwm_init(): OK\n");
    bw_mon_low_level_setup(&bw_mon_hal_func);
    printk(KERN_INFO "bw_mon_low_level_setup(): done\n");
    p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "bw_mon_low_level_setup(): done");
    printk(KERN_INFO "bw_mon_low_level_setup(): done\n");
    if ((g_enforce_long_preamble = hsp_get_enforce_preamble()))
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "\n\n Long preamble: %s\n\n", __FUNCTION__ ) ;
        g_hsp_db.physic_params.transceiver_dv_setup_length = 5;
        g_hsp_db.physic_params.transceiver_dv_hold_length = 5;
        g_hsp_db.physic_params.transceiver_dv_setup_pattern_src = 1;
        g_hsp_db.physic_params.transceiver_dv_hold_pattern_src = 1;

        g_hsp_db.physic_params.transceiver_dv_setup_pattern = 0xFFFFFFFF;
        g_hsp_db.physic_params.transceiver_dv_hold_pattern = 0xFFFFFFFF;
    }

    p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "hsp_software_init(): Done") ;
    printk(KERN_INFO "hsp_software_init(): Done\n");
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
    resource_error = bdmf_queue_create(&g_hsp_db.os_resources.pon_messages_queue_id, 
        HSP_QUEUE_LENGTH, sizeof(HSP_MESSAGE));
    if (resource_error != BDMF_ERR_OK)
    {
        release_os_resources();
        return HSP_ERROR_OS_ERROR;
    }

    bdmf_timer_init(&g_hsp_db.os_resources.to1_timer_id, 
        (bdmf_timer_cb_t) p_pon_to1_timer_callback, 0);
    bdmf_timer_init(&g_hsp_db.os_resources.to2_timer_id, 
        (bdmf_timer_cb_t) p_pon_to2_timer_callback, 0);
    bdmf_timer_init(&g_hsp_db.os_resources.tk4_timer_id, 
        (bdmf_timer_cb_t) p_pon_tk4_timer_callback, 0);
    bdmf_timer_init(&g_hsp_db.os_resources.tk5_timer_id, 
        (bdmf_timer_cb_t) p_pon_tk5_timer_callback, 0);
    bdmf_timer_init(&g_hsp_db.os_resources.dwell_timer_id, 
        (bdmf_timer_cb_t) p_pon_dwell_timer_callback, 0);
    bdmf_timer_init(&g_hsp_db.os_resources.ds_sync_check_timer_id, 
        (bdmf_timer_cb_t) p_pon_ds_sync_check_timer_callback, 0);
    bdmf_timer_init(&g_hsp_db.os_resources.sn_ploam_gen_timer_id, 
        (bdmf_timer_cb_t) p_pon_sn_ploam_gen_timer_callback, 0);
    bdmf_timer_init(&g_hsp_db.os_resources.toz_timer_id, 
        (bdmf_timer_cb_t)toz_timer_callback, 0);
    bdmf_timer_init(&g_hsp_db.os_resources.to3_timer_id, 
        (bdmf_timer_cb_t)to3_timer_callback, 0);
    bdmf_timer_init(&g_hsp_db.os_resources.to4_timer_id, 
        (bdmf_timer_cb_t)to4_timer_callback, 0);
    bdmf_timer_init(&g_hsp_db.os_resources.to5_timer_id, 
        (bdmf_timer_cb_t)to5_timer_callback, 0);

#ifdef G989_3_AMD1
    g_hsp_db.os_resources.tcpi_timer_is_running = BDMF_FALSE;
    bdmf_timer_init(&g_hsp_db.os_resources.tcpi_timer_id, 
        (bdmf_timer_cb_t)tcpi_timer_callback, 0);
#endif

#ifdef SUPPORT_TO6
    bdmf_timer_init(&g_hsp_db.os_resources.to6_timer_id, (bdmf_timer_cb_t)to6_timer_callback, 0);
#endif

    /* Create PWM Watchful Sleep Monitor timer */
    bdmf_timer_init(&g_hsp_db.os_resources.ws_mon_timer_id, ws_us_mon_timer_callback, 0);

    /* Create Pon task */
    init_completion(&hsp_pon_task_exited);
    resource_error = bdmf_task_create("HSP",
        g_hsp_db.os_resources.pon_task_priority,
        g_hsp_db.os_resources.stack_size, (void *)hsp_pon_task,
        NULL, &g_hsp_db.os_resources.pon_task_id);

    if (resource_error !=  BDMF_ERR_OK)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
            "OS error while spawning 'HSP' task: %d", resource_error);
        return HSP_ERROR_OS_ERROR;
    }

    p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
        "finish %s", __FUNCTION__ );
    spin_lock_init(&lock_ploam_list);
    INIT_LIST_HEAD(&us_ploam_list);
    return BDMF_ERR_OK;
}
/**
 * @brief 
 * @param orig_lp_sojourn_time 
 * @return uint32_t 
 */
uint32_t lp_state_sojourn_fix(uint32_t orig_lp_sojourn_time)
{
    return orig_lp_sojourn_time;
}
/**
 * @brief 
 * @param tcont_id 
 * @param val 
 * @return PON_ERROR_DTE 
 */
PON_ERROR_DTE gpon_tx_dbr_cnt_get_wrapper(uint32_t tcont_id, uint64_t *val)
{
    uint32_t tmp_val;
    PON_ERROR_DTE rc;

    if ((PON_NO_ERROR == (rc = hsp_tx_get_dbr_cnt((uint8_t)(tcont_id), &tmp_val))) && 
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
    *rate_treshold_bps = DFT_HSP_TX_WS_RATE_THRESHOLD_BPS;
    *max_nb_samples = DFT_HSP_TX_WS_RATE_MON_INTERVAL_USEC;
    *sampling_interval_usec = DFT_WS_HSP_MAX_NUM_BURST_SAMPLES;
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
    if (g_hsp_db.os_resources.pon_task_id != 0)
    {
        resource_error = send_message_to_pon_task(PON_EVENT_TERMINATE);
        if (resource_error != 0)
        {
            p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
                "OS error while sending PON_EVENT_TERMINATE: %d", resource_error);
            return PON_ERROR_OS_ERROR;        
        }
        wait_for_completion(&hsp_pon_task_exited);

        g_hsp_db.os_resources.pon_task_id = 0 ;
    }

    /* Stop all timers BEFORE deleting the message queue */
    /* Delete TO1 timer */
    bdmf_timer_delete(&g_hsp_db.os_resources.to1_timer_id);
    /* Delete TO2 timer */
    bdmf_timer_delete(&g_hsp_db.os_resources.to2_timer_id);
#ifdef SUPPORT_TO6
    /* Delete TO6 timer */
    bdmf_timer_delete(&g_hsp_db.os_resources.to6_timer_id);
#endif
    bdmf_timer_delete(&g_hsp_db.os_resources.ws_mon_timer_id);
    /* Delete TK4 timer */
    bdmf_timer_delete(&g_hsp_db.os_resources.tk4_timer_id);
    /* Delete TK5 timer */
    bdmf_timer_delete(&g_hsp_db.os_resources.tk5_timer_id);
    bdmf_timer_delete(&g_hsp_db.os_resources.toz_timer_id);
    bdmf_timer_delete(&g_hsp_db.os_resources.to3_timer_id);
    bdmf_timer_delete(&g_hsp_db.os_resources.to4_timer_id);
    bdmf_timer_delete(&g_hsp_db.os_resources.to5_timer_id);
    bdmf_timer_delete(&g_hsp_db.os_resources.dwell_timer_id);
    bdmf_timer_delete(&g_hsp_db.os_resources.ds_sync_check_timer_id);
    bdmf_timer_delete(&g_hsp_db.os_resources.sn_ploam_gen_timer_id);
#ifdef G989_3_AMD1
    g_hsp_db.os_resources.tcpi_timer_is_running = BDMF_FALSE;
    bdmf_timer_delete(&g_hsp_db.os_resources.tcpi_timer_id);
#endif


    /**********************/
    /* Delete task queues */
    /**********************/
    resource_error = bdmf_queue_delete(&g_hsp_db.os_resources.pon_messages_queue_id);
    if (resource_error !=  BDMF_ERR_OK)
    {
       p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, "OS error while deleting the 'HSP' task queue: %d", resource_error);
       return HSP_ERROR_OS_ERROR;
    }
    memset(&g_hsp_db.os_resources.pon_messages_queue_id, 0,
             sizeof(g_hsp_db.os_resources.pon_messages_queue_id));

    p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, "finish %s", __FUNCTION__ );

    return BDMF_ERR_OK;
}

PON_ERROR_DTE hsp_enable_alloc_id_by_index ( uint32_t xi_alloc_index, bdmf_boolean enable )
{
    PON_ERROR_DTE hsp_error = PON_NO_ERROR ;
    uint32_t      tcont_en_mask = 0 ;
    uint8_t       tcont_aux_en_mask = 0 ;

    if ( xi_alloc_index < BITS_PER_WORD)
    {

      hsp_error = ag_drv_hsp_rx_bwmap_trfc_allocid_en1_get( &tcont_en_mask ); 
      if ( hsp_error != PON_NO_ERROR )
        {
          p_log ( ge_onu_logger.sections.stack.downstream_ploam.general_id,
                  "Unable to Get bitmask at HW. error %lu",hsp_error);
          return ( hsp_error ) ;
        }


      if ( enable )
         tcont_en_mask |= (1 << xi_alloc_index) ;
      else
         tcont_en_mask &= ~(1 << xi_alloc_index) ;

      hsp_error = ag_drv_hsp_rx_bwmap_trfc_allocid_en1_set( tcont_en_mask ); 
      if (hsp_error != PON_NO_ERROR)
        {
          p_log ( ge_onu_logger.sections.stack.downstream_ploam.general_id,
                  "Unable to Enable at HW. error %lu",hsp_error);
          return (hsp_error);
        }
    }
    else  if ( xi_alloc_index <= HSP_TRAFFIC_TCONT_ID_HIGH )
    {
      hsp_error = ag_drv_hsp_rx_bwmap_trfc_allocid_en2_get( &tcont_aux_en_mask ); 
      if (hsp_error != PON_NO_ERROR)
        {
          p_log ( ge_onu_logger.sections.stack.downstream_ploam.general_id,
                  "Unable to Get at HW. error %lu",hsp_error);
          return (hsp_error);
        }

      if ( enable )
         tcont_aux_en_mask |= (1 << ( xi_alloc_index - BITS_PER_WORD )) ;
      else
         tcont_aux_en_mask &= ~(1 << ( xi_alloc_index - BITS_PER_WORD )) ;
 
      hsp_error = ag_drv_hsp_rx_bwmap_trfc_allocid_en2_set( tcont_aux_en_mask ); 
      if (hsp_error != PON_NO_ERROR)
        {
          p_log ( ge_onu_logger.sections.stack.downstream_ploam.general_id,
                  "Unable to Enable at HW. error %lu",hsp_error);
          return (hsp_error) ;
        }
    }
    else
    {
          p_log ( ge_onu_logger.sections.stack.downstream_ploam.general_id,
                  "Illegal Alloc ID index %lu", xi_alloc_index );
          return ( BDMF_ERR_PARM ) ;
    }

    return (PON_NO_ERROR) ;
}

PON_ERROR_DTE hsp_enable_alloc_id_and_tcont ( PON_TCONT_ID_DTE xi_tcont_id ,uint32_t xi_alloc_index, PON_ALLOC_ID_DTE xi_alloc_id )
{
    PON_ERROR_DTE hsp_error ;
    uint8_t       assoc_alloc_id_tcont_id_reg_idx = 0;
    uint8_t       assoc_alloc_id_tcont_id_in_reg ;
    uint8_t       tcont_num[HSP_NUM_OF_TCONT_AT_ALLOC_INDEX_ARRAY] ;        


    /* ALLOC index to Alloc ID */
    hsp_error = ag_drv_hsp_rx_bwmap_trfc_allocid_set (xi_alloc_index, xi_alloc_id);
    if (hsp_error != PON_NO_ERROR)
    {
         p_log ( ge_onu_logger.sections.stack.downstream_ploam.general_id,
                 "Unable to set_alloc_id at HW. error %lu",hsp_error);
         return ( hsp_error ) ;
    }

   /* Enable ALLOC ID  */
    hsp_error = hsp_enable_alloc_id_by_index (xi_alloc_index, BDMF_TRUE);
    if (hsp_error != PON_NO_ERROR)
    {
       p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to get rx_bwmap_trfc_tcnt_assoc  due to Driver errorEnable alloc ID %d !", hsp_error ) ;
    }

    /* Associate the ALLOC Id to a TCONT   */

    assoc_alloc_id_tcont_id_reg_idx = xi_alloc_index / 4 ; /* 4 alloc ids per register */
    assoc_alloc_id_tcont_id_in_reg = xi_alloc_index % 4 ;
 
    hsp_error = ag_drv_hsp_rx_bwmap_trfc_tcnt_assoc_get( assoc_alloc_id_tcont_id_reg_idx,
                                                             &tcont_num[0], &tcont_num[1], &tcont_num[2], &tcont_num[3] ) ;
    if (hsp_error != PON_NO_ERROR)
    {
       p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to get rx_bwmap_trfc_tcnt_assoc  due to Driver error %d !", hsp_error ) ;
    }

    tcont_num[assoc_alloc_id_tcont_id_in_reg] = xi_tcont_id ;   /* index is always in range 0..3 */
    hsp_error = ag_drv_hsp_rx_bwmap_trfc_tcnt_assoc_set( assoc_alloc_id_tcont_id_reg_idx,
                                                             tcont_num[0], tcont_num[1], tcont_num[2], tcont_num[3] ) ;
    if (hsp_error != PON_NO_ERROR)
    {
       p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to set rx_bwmap_trfc_tcnt_assoc  due to Driver error %d !", hsp_error ) ;
    }

    hsp_error =  ag_drv_hsp_tx_cfg_tcont_to_onu_id_map_set (xi_tcont_id, HSP_ONU_INDEX_ONU_0) ;
    if ( PON_NO_ERROR != hsp_error ) 
    {
        p_log ( ge_onu_logger.sections.stack.downstream_ploam.unknown_message_id,
                "Unable to set ONU to T-CONT mapping in Tx. error %lu",hsp_error);
     }

    return (PON_NO_ERROR) ;
}

void hsp_config_alloc_id ( HSP_ASSIGN_ALLOC_ID_INDICATION_PARAMS assign_alloc_id_struct )
{
    uint32_t        table_index = 0 ;
    uint32_t        alloc_index = 0 ;
    uint32_t        empty_index = 0 ;
    PON_ERROR_DTE   hsp_error = PON_NO_ERROR;
    bdmf_boolean  alloc_id_found = BDMF_FALSE;

    /*    uint32_t        int_lock_key ; */

    /* Check range of alloc-id */
    if ( !HSP_ALLOC_ID_IN_RANGE( assign_alloc_id_struct.alloc_id ) )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Alloc-ID out of range: %d !", assign_alloc_id_struct.alloc_id ) ;
        return  ;
    }


    /* Search for this alloc id in the alloc table - index 0 is reserved for default ALLOC ID */
    for ( table_index = 0 ; table_index < HSP_MAX_NUM_OF_TRAFFIC_TCONT_IDS ; table_index++ )
    {
        if ( g_hsp_db.tconts_table [ table_index ].alloc_id == assign_alloc_id_struct.alloc_id )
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
            if ( g_hsp_db.tconts_table [ alloc_index ].assign_alloc_valid_flag == BDMF_TRUE )
            {
                p_log ( ge_onu_logger.sections.stack.debug.general_id,
                        "Alloc-ID %d already assigned\n",
                        g_hsp_db.tconts_table [ alloc_index ].alloc_id ) ;
               goto clean_up ;
            }
            else
            {
                /* If a TCONT is already associated to this Alloc, update the HW table */
                if ( g_hsp_db.tconts_table [ alloc_index ].config_tcont_valid_flag == BDMF_TRUE )
                {
                   hsp_error = hsp_enable_alloc_id_and_tcont ( g_hsp_db.tconts_table [ alloc_index ].tcont_id ,
                                                      alloc_index, assign_alloc_id_struct.alloc_id );
                   if ( PON_NO_ERROR != hsp_error ) 
                   {
                        p_log ( ge_onu_logger.sections.stack.downstream_ploam.general_id,
                                "Unable to set_alloc_id at HW. error %lu",hsp_error);
                        goto clean_up ;
                   }
                   g_hsp_db.tconts_table [ alloc_index ].assign_alloc_valid_flag = BDMF_TRUE ;
                   p_log ( ge_onu_logger.sections.stack.debug.general_id,
                             "Added Alloc-ID %lu at T-CONT Table Index %d for TCONT ID %d",
                              assign_alloc_id_struct.alloc_id, alloc_index ,
                              g_hsp_db.tconts_table [ alloc_index ].tcont_id ) ;
                }
                /* error  - the alloc appears in the table but not associate to any tcont */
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
            /* Find empty entry in the tcont table - index HSP_DEFAULT_ALLOC_ID_INDEX is reserved for default ALLOC ID */
            for ( empty_index = 0 ; empty_index < HSP_MAX_NUM_OF_TRAFFIC_TCONT_IDS ; empty_index++ )
            {
                if ( empty_index == HSP_DEFAULT_ALLOC_ID_INDEX )
                    continue;
                if ( ( g_hsp_db.tconts_table [ empty_index ].assign_alloc_valid_flag == BDMF_FALSE ) &&
                     ( g_hsp_db.tconts_table [ empty_index ].config_tcont_valid_flag == BDMF_FALSE ) )
                {
                    break;
                }
            }

            if ( HSP_MAX_NUM_OF_TRAFFIC_TCONT_IDS <= empty_index ) 
            {
                p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                        "Alloc ID table is full - Unable to configure Alloc-ID %d", 
                        assign_alloc_id_struct.alloc_id ) ;
                goto clean_up ;
            }

            /* Assign the Alloc to a Dummy TCONT (last Traffic TCONT so it can answer with idle XGEMs to allocations*/
            hsp_error = hsp_enable_alloc_id_and_tcont ( HSP_DUMMY_TCONT_ID_VALUE ,
                                                            empty_index, assign_alloc_id_struct.alloc_id );
            if ( PON_NO_ERROR != hsp_error ) 
            {
                 p_log ( ge_onu_logger.sections.stack.downstream_ploam.general_id,
                         "Unable to set_alloc_id at HW. error %lu",hsp_error);
                 goto clean_up ;
            }
            
            p_log ( ge_onu_logger.sections.stack.debug.general_id,
                      "Added Alloc id %lu at T-CONT Table Index %d for T-CONT %d",
                       assign_alloc_id_struct.alloc_id, empty_index ,
                       HSP_DUMMY_TCONT_ID_VALUE ) ;

            g_hsp_db.tconts_table [ empty_index ].alloc_id = assign_alloc_id_struct.alloc_id ;
            g_hsp_db.tconts_table [ empty_index ].assign_alloc_valid_flag = BDMF_TRUE ;
            g_hsp_db.tconts_table [ empty_index ].tcont_id = HSP_DUMMY_TCONT_ID_VALUE ;
            g_hsp_db.tconts_table [ empty_index ].config_tcont_valid_flag = BDMF_FALSE ;
        }
    }
    /* Deassign operation*/
    else
    {

        /* if alloc id appear in the table */
        if ( ( alloc_id_found == BDMF_TRUE ) && 
             ( g_hsp_db.tconts_table [ alloc_index ].assign_alloc_valid_flag == BDMF_TRUE ) )
        {
            /* Disable the alloc at the HW table  */
           hsp_error = hsp_enable_alloc_id_by_index (alloc_index, BDMF_FALSE ) ;
            if (hsp_error != PON_NO_ERROR)
            {
                p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                         "Unable to write Alloc-ID- %d at table  due to Driver error !", g_hsp_db.tconts_table [ alloc_index ].alloc_id ) ;
                goto clean_up ;
            }
            /* If there is tcont that assigned to this alloc dont remove the alloc just update his flag */
            if (g_hsp_db.tconts_table [ alloc_index ].config_tcont_valid_flag == BDMF_FALSE )
            {
                g_hsp_db.tconts_table [ alloc_index ].alloc_id = HSP_ALLOC_ID_NOT_ASSIGNED ;
            }
            g_hsp_db.tconts_table [ alloc_index ].assign_alloc_valid_flag = BDMF_FALSE ;

        }
        /* if the alloc not assign yet */
        else
        {
            /* Log */
            p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                     "Unable to deallocate Alloc-ID - %d , the alloc was not assign yet!",
                     g_hsp_db.tconts_table [ alloc_index ].alloc_id ) ;

            goto clean_up ;
        }
    }


clean_up:  

    hsp_error = PON_NO_ERROR ;
}


PON_ERROR_DTE  hsp_assign_tcont ( PON_TCONT_ID_DTE xi_tcont_id, PON_ALLOC_ID_DTE xi_alloc_id )
{
#if 0
    STT_ERROR_DTE  stt_error ;
#endif
    /*    uint32_t     int_lock_key ; */
    PON_ERROR_DTE hsp_error = PON_NO_ERROR ;
    uint32_t     index       = 0 ;
    uint32_t     tcont_index = 0 ;
    uint32_t     alloc_index = 0 ;
    uint32_t     empty_index = 0 ;
    bdmf_boolean    tcont_found_in_table = BDMF_FALSE ;
    bdmf_boolean    alloc_found_in_table = BDMF_FALSE ;


    /* Verify that the stack is initialized - TBD */

    if ( xi_tcont_id > HSP_TRAFFIC_TCONT_ID_HIGH ) 
          return HSP_ERROR_TCONT_ID_OUT_OF_RANGE ;

    /* Lookup  tcont-id and alloc-id in the table */
    for ( index = 0 ; index < HSP_MAX_NUM_OF_TRAFFIC_TCONT_IDS ; index++ )
    {
        if ( ( g_hsp_db.tconts_table [ index ].assign_alloc_valid_flag == BDMF_TRUE )||
             ( g_hsp_db.tconts_table [ index ].config_tcont_valid_flag == BDMF_TRUE ) )
        {
            if ( g_hsp_db.tconts_table [ index ].tcont_id == xi_tcont_id )
            {
                tcont_found_in_table = BDMF_TRUE ;
                tcont_index = index ;
            }

            if ( g_hsp_db.tconts_table [ index ].alloc_id == xi_alloc_id )
            {
                alloc_found_in_table = BDMF_TRUE ;
                alloc_index = index ;
            }
        }
    }
    /* Tcont is already in the table - return error */
    if (  ( tcont_found_in_table == BDMF_TRUE ) &&
          ( g_hsp_db.tconts_table [ alloc_index ].tcont_id != HSP_DUMMY_TCONT_ID_VALUE ) )
    {
        if (  g_hsp_db.tconts_table [ tcont_index ].config_tcont_valid_flag == BDMF_TRUE ) 
        {
            p_log ( ge_onu_logger.sections.stack.debug.general_id,
                     "T-CONT %lu is already assigned to Alloc-ID %d",
                     g_hsp_db.tconts_table [ tcont_index ].tcont_id,
                     g_hsp_db.tconts_table [ tcont_index ].alloc_id ) ;
            hsp_error = HSP_ERROR_TCONT_IS_ALREADY_CONFIGURED ;
            goto clean_up ;
        }
        else
        {
            p_log ( ge_onu_logger.sections.stack.debug.general_id,
                     "T-CONT %lu is associate to another Alloc-ID %lu  ",
                     xi_tcont_id , g_hsp_db.tconts_table [ tcont_index ].alloc_id ) ;
            hsp_error = HSP_ERROR_INVALID_STATE ;
            goto clean_up ;
        }

    }

    /* If the alloc appears in the table */
    if ( alloc_found_in_table == BDMF_TRUE )
    {
        /* check if this alloc already associate to another tcont*/
        if ( g_hsp_db.tconts_table [ alloc_index ].config_tcont_valid_flag == BDMF_TRUE )
        {
            p_log ( ge_onu_logger.sections.stack.debug.general_id,
                    "Alloc-ID %lu already assigned to T %d",
                    xi_alloc_id,
                    g_hsp_db.tconts_table [ alloc_index ].tcont_id ) ;
            hsp_error = HSP_ERROR_ALLOC_ALREADY_ASSIGN_TO_ANOTHER_TCONT ;
            goto clean_up ;
        }
        else
        {
            /* If the alloc appears in the table and has no tcont associate nor assign alloc flag - wrong state */
            if ( ( g_hsp_db.tconts_table [ alloc_index ].assign_alloc_valid_flag == BDMF_FALSE ) &&
                 ( g_hsp_db.tconts_table [ alloc_index ].tcont_id != HSP_DUMMY_TCONT_ID_VALUE ) )
            {
                hsp_error = HSP_ERROR_INVALID_STATE ;

                goto clean_up ;
            }
            else
            {
                /* Alloc Id was already assigned by the OLT - we need to enable all HW RX/TX tables */
                hsp_error = hsp_enable_alloc_id_and_tcont ( xi_tcont_id , alloc_index, xi_alloc_id );
                if (PON_NO_ERROR != hsp_error) 
                {
                     p_log ( ge_onu_logger.sections.stack.downstream_ploam.general_id,
                             "Unable to set_alloc_id at HW. error %lu",hsp_error);
                     goto clean_up;
                }
                g_hsp_db.tconts_table [ alloc_index ].assign_alloc_valid_flag = BDMF_TRUE ;
                p_log ( ge_onu_logger.sections.stack.debug.general_id,
                        "Added Alloc-ID %lu at T-CONT Table Index %d for T-CONT %d",
                         xi_alloc_id, alloc_index , xi_tcont_id ) ;
                g_hsp_db.tconts_table [ alloc_index ].tcont_id = xi_tcont_id ;
                g_hsp_db.tconts_table [ alloc_index ].config_tcont_valid_flag = BDMF_TRUE ;
            }
        }
    }

    /* if the alloc and the tcont are not in the table */
    else
    {
        for ( empty_index = 0 ; empty_index < HSP_MAX_NUM_OF_TRAFFIC_TCONT_IDS ; empty_index++ )
        {
            if ( empty_index == HSP_DEFAULT_ALLOC_ID_INDEX )
                continue;
            if ( ( g_hsp_db.tconts_table [ empty_index ].assign_alloc_valid_flag == BDMF_FALSE ) &&
                 ( g_hsp_db.tconts_table [ empty_index ].config_tcont_valid_flag == BDMF_FALSE ) )
            {
                break;
            }
        }

        if ( empty_index >= HSP_MAX_NUM_OF_TRAFFIC_TCONT_IDS )
        {
            hsp_error = HSP_ERROR_TX_TCONT_TABLE_IS_FULL ;
            goto clean_up ;
        }

        /* add tcont to data base */
        g_hsp_db.tconts_table [ empty_index ].alloc_id = xi_alloc_id ;
        g_hsp_db.tconts_table [ empty_index ].tcont_id = xi_tcont_id ;
        g_hsp_db.tconts_table [ empty_index ].config_tcont_valid_flag =  BDMF_TRUE ;
        
        hsp_error = hsp_enable_alloc_id_and_tcont ( xi_tcont_id , empty_index, xi_alloc_id );
    }

clean_up:  
    /* Enable interrupt */
    return ( hsp_error ) ;
}

PON_ERROR_DTE hsp_config_xgem_flow(PON_FLOW_ID_DTE xi_flow_id,
    HSP_XGEM_PORT_ID xi_port_id, PON_FLOW_PRIORITY_DTE xi_priority, 
    HSP_ENCRYPTION_RING xi_encrypt, bdmf_boolean xi_crc_enable)    
{
    PON_ERROR_DTE hsp_error;
    uint32_t flow_id_index;
    hsp_rx_assign_flow flow;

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


    if (!HSP_XGEM_FLOW_ID_IN_RANGE(xi_flow_id))
        return HSP_ERROR_XGEM_FLOW_ID_OUT_OF_RANGE;

    if (!HSP_XGEM_PORT_ID_IN_RANGE( xi_port_id))
        return HSP_ERROR_XGEM_PORT_ID_OUT_OF_RANGE;
                
    for (flow_id_index = 0; flow_id_index < HSP_MAX_NUM_OF_XGEM_FLOW_IDS; flow_id_index ++) 
    {
        if (xi_port_id == g_hsp_db.ds_xgem_flow_table[flow_id_index].xgem_port_id &&
            g_hsp_db.ds_xgem_flow_table [flow_id_index].flow_configured && 
            g_hsp_db.ds_xgem_flow_table[xi_flow_id].enable_flag)
        {
            return HSP_ERROR_XGEM_PORT_ID_IS_ALREADY_CONFIGURED;
        }
    }

    g_hsp_db.ds_xgem_flow_table[xi_flow_id].encryption_ring = enc_ring_to_reg_mapping[xi_encrypt];                           
    g_hsp_db.ds_xgem_flow_table[xi_flow_id].encryption = (xi_encrypt)? BDMF_TRUE : BDMF_FALSE ;
    g_hsp_db.ds_xgem_flow_table[xi_flow_id].flow_id = xi_flow_id;                             
    g_hsp_db.ds_xgem_flow_table[xi_flow_id].flow_priority = xi_priority;                          
    g_hsp_db.ds_xgem_flow_table[xi_flow_id].xgem_port_id = xi_port_id;                           
    g_hsp_db.ds_xgem_flow_table[xi_flow_id].xgem_port_mask_id = xi_port_id;                           
    g_hsp_db.ds_xgem_flow_table[xi_flow_id].crc_enable = xi_crc_enable;

    /* Status is set to enable once enable XGEM is called */
    g_hsp_db.ds_xgem_flow_table [ xi_flow_id ].enable_flag = BDMF_FALSE;

    flow.portid = g_hsp_db.ds_xgem_flow_table[xi_flow_id].xgem_port_id;
    flow.priority =  g_hsp_db.ds_xgem_flow_table[xi_flow_id].flow_priority;
    flow.enc_ring = g_hsp_db.ds_xgem_flow_table[xi_flow_id].encryption_ring; 
    flow.crc_en = g_hsp_db.ds_xgem_flow_table[xi_flow_id].crc_enable;
    flow.en = g_hsp_db.ds_xgem_flow_table[xi_flow_id].enable_flag;

    if (OPERATION_STATE_O5 == g_hsp_db.link_params.operation_sm.activation_state ||
        OPERATION_STATE_O4 == g_hsp_db.link_params.operation_sm.activation_state)  
    {
        hsp_error = ag_drv_hsp_rx_assign_flow_set(
            g_hsp_db.ds_xgem_flow_table[xi_flow_id].flow_id, &flow);

        if (PON_NO_ERROR != hsp_error) 
            return hsp_error;

        p_log(ge_onu_logger.sections.stack.debug.general_id, "assign_flow_set - done");

        g_hsp_db.ds_xgem_flow_table[xi_flow_id].flow_configured = BDMF_TRUE;
    }

    return PON_NO_ERROR;
}


PON_ERROR_DTE hsp_control_xgem_flow(PON_FLOW_ID_DTE xi_flow_id, bdmf_boolean  xi_flow_status)
{
    PON_ERROR_DTE         hsp_error = PON_NO_ERROR;
    hsp_rx_assign_flow  hsp_flow;    

    if ( ! HSP_XGEM_FLOW_ID_IN_RANGE( xi_flow_id ) )
        return HSP_ERROR_XGEM_FLOW_ID_OUT_OF_RANGE ;

    hsp_error =  ag_drv_hsp_rx_assign_flow_get (xi_flow_id, &hsp_flow );
    if (PON_NO_ERROR != hsp_error) 
        return hsp_error ;
    hsp_flow.en = xi_flow_status ;
    hsp_error =  ag_drv_hsp_rx_assign_flow_set (xi_flow_id, &hsp_flow );
    if (PON_NO_ERROR != hsp_error) 
        return hsp_error ;

    g_hsp_db.ds_xgem_flow_table [ xi_flow_id ].enable_flag  = xi_flow_status ; 

    return ( PON_NO_ERROR ) ;
}


PON_ERROR_DTE hsp_remove_xgem_flow ( PON_FLOW_ID_DTE xi_flow_id )
{
    PON_ERROR_DTE         hsp_error = PON_NO_ERROR;
    hsp_rx_assign_flow  hsp_flow;    

    if ( ! HSP_XGEM_FLOW_ID_IN_RANGE( xi_flow_id ) )
        return HSP_ERROR_XGEM_FLOW_ID_OUT_OF_RANGE ;

    if ( HSP_XGEM_FLOW_ID_UNASSIGNED == g_hsp_db.ds_xgem_flow_table [ xi_flow_id ].flow_id ) 
        return HSP_ERROR_FLOW_ID_IS_NOT_CONFIGURED ;

    hsp_error =  ag_drv_hsp_rx_assign_flow_get (xi_flow_id, &hsp_flow );
    if (PON_NO_ERROR != hsp_error) 
        return hsp_error ;
    hsp_flow.en = BDMF_FALSE ;
    hsp_error =  ag_drv_hsp_rx_assign_flow_set (xi_flow_id, &hsp_flow );
    if (PON_NO_ERROR != hsp_error) 
        return hsp_error ;

    g_hsp_db.ds_xgem_flow_table[xi_flow_id].flow_id = HSP_XGEM_FLOW_ID_UNASSIGNED ;
    g_hsp_db.ds_xgem_flow_table[xi_flow_id].xgem_port_id = HSP_XGEM_PORT_ID_UNASSIGNED ;
    g_hsp_db.ds_xgem_flow_table[xi_flow_id].enable_flag = BDMF_FALSE ;
    g_hsp_db.ds_xgem_flow_table[xi_flow_id].flow_configured = BDMF_FALSE ;

    return ( PON_NO_ERROR ) ;
}


PON_ERROR_DTE hsp_remove_tcont ( PON_TCONT_ID_DTE xi_tcont_id )
{
    PON_ERROR_DTE       hsp_error = PON_NO_ERROR ;
    uint32_t            alloc_index ;

    for ( alloc_index = 0 ; alloc_index < HSP_MAX_NUM_OF_TCONT_IDS ; alloc_index ++ ) 
    {
        if ( ( g_hsp_db.tconts_table [ alloc_index ].tcont_id == xi_tcont_id ) &&
             ( g_hsp_db.tconts_table [ alloc_index ].config_tcont_valid_flag == BDMF_TRUE ) )
                break;
    }

    if ( alloc_index >= HSP_MAX_NUM_OF_TCONT_IDS ) 
        return HSP_ERROR_TCONT_ID_IS_NOT_CONFIGURED ;


    if ( g_hsp_db.tconts_table [ alloc_index ].assign_alloc_valid_flag == BDMF_TRUE )
    {
        /* Disable the alloc at the HW table  */
        hsp_error =  hsp_enable_alloc_id_by_index (alloc_index, BDMF_FALSE );
        if ( hsp_error != PON_NO_ERROR )
        {
            p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                     "Unable to write Alloc-ID- %d at table  due to Driver error !", g_hsp_db.tconts_table [ alloc_index ].alloc_id ) ;
            return ( hsp_error ) ;
        }

        /* Assign the Alloc to a Dummy TCONT (last Traffic TCONT so it can answer with idle XGEMs to allocations*/
        hsp_error = hsp_enable_alloc_id_and_tcont ( HSP_DUMMY_TCONT_ID_VALUE ,
                                                        alloc_index, g_hsp_db.tconts_table [ alloc_index ].alloc_id );
        if (PON_NO_ERROR != hsp_error) 
        {
             p_log ( ge_onu_logger.sections.stack.downstream_ploam.general_id,
                     "Unable to set_alloc_id at HW. error %lu",hsp_error);
        }
        
        p_log ( ge_onu_logger.sections.stack.debug.general_id,
                  "Added Alloc-ID %lu at T-CONT Table Index %d for T-CONT %d",
                   g_hsp_db.tconts_table [ alloc_index ].alloc_id, alloc_index ,
                   HSP_DUMMY_TCONT_ID_VALUE ) ;

         g_hsp_db.tconts_table[alloc_index].tcont_id = HSP_DUMMY_TCONT_ID_VALUE ;
    }
    else
    {
          hsp_enable_alloc_id_by_index (alloc_index, BDMF_FALSE);

         g_hsp_db.tconts_table[alloc_index].tcont_id = HSP_TCONT_ID_NOT_ASSIGNED ;
         g_hsp_db.tconts_table[alloc_index].alloc_id = HSP_ALLOC_ID_NOT_ASSIGNED ;
    }

   g_hsp_db.tconts_table [alloc_index].config_tcont_valid_flag = BDMF_FALSE ;
  

    return ( PON_NO_ERROR ) ;
}



PON_ERROR_DTE  hsp_flush_traffic_alloc_table (bdmf_boolean quick)
{
    uint32_t alloc_index ;
 
    /* Flush entries in  SW Rx allocation table */
    for (alloc_index = 0; alloc_index <= HSP_TRAFFIC_TCONT_ID_HIGH; alloc_index++)
    {
      if (g_hsp_db.tconts_table[alloc_index].config_tcont_valid_flag)
      {
 
          if ((HSP_DEFAULT_TCONT_ID != g_hsp_db.tconts_table[alloc_index].tcont_id) &&
             (0xFF != g_hsp_db.tconts_table[alloc_index].tcont_id))
          {
                hsp_callbacks.flush_tcont_callback(g_hsp_db.tconts_table[alloc_index].tcont_id, quick);
          }
       }
    }
    return PON_NO_ERROR ;
}



PON_ERROR_DTE  hsp_clear_traffic_alloc_table ( void )
{
    PON_ERROR_DTE hsp_error ;
    uint32_t alloc_index ;

    /* Clear SW Rx allocation table */
    for ( alloc_index = 0 ; alloc_index <= HSP_TRAFFIC_TCONT_ID_HIGH ; alloc_index++ )
    {
      if (g_hsp_db.tconts_table [ alloc_index ].config_tcont_valid_flag)
      {

          if ((HSP_DEFAULT_TCONT_ID != g_hsp_db.tconts_table[alloc_index].tcont_id) &&
              (0xFF != g_hsp_db.tconts_table[alloc_index].tcont_id))
          {
                hsp_callbacks.flush_tcont_callback(g_hsp_db.tconts_table[alloc_index].tcont_id, BDMF_FALSE);
           }
       }

       
       /* Disable the alloc at the HW table  */

       hsp_error = hsp_enable_alloc_id_by_index (alloc_index, BDMF_FALSE) ;
       if (PON_NO_ERROR != hsp_error) 
       {
            p_log ( ge_onu_logger.sections.stack.downstream_ploam.general_id,
                    "Unable to Enable at HW. error %lu",hsp_error);
       }

       g_hsp_db.tconts_table [ alloc_index ].assign_alloc_valid_flag = BDMF_FALSE ;

       if ( g_hsp_db.tconts_table [ alloc_index ].config_tcont_valid_flag == BDMF_FALSE )
       {
           g_hsp_db.tconts_table [ alloc_index ].alloc_id = HSP_ALLOC_ID_NOT_ASSIGNED ;
           g_hsp_db.tconts_table [ alloc_index ].tcont_id = HSP_TCONT_ID_NOT_ASSIGNED ;
       }
    }


    return ( PON_NO_ERROR ) ;
}


void  hsp_clear_sw_tcont_table ( void )
{
    uint32_t alloc_index ;

    /* Clear SW Rx allocation table */
    for ( alloc_index = 0 ; alloc_index < HSP_MAX_NUM_OF_TCONT_IDS ; alloc_index++ )
    {

       g_hsp_db.tconts_table [ alloc_index ].assign_alloc_valid_flag = BDMF_FALSE ;
       g_hsp_db.tconts_table [ alloc_index ].alloc_id = HSP_ALLOC_ID_NOT_ASSIGNED ;
       g_hsp_db.tconts_table [ alloc_index ].tcont_id = HSP_TCONT_ID_NOT_ASSIGNED ;
       g_hsp_db.tconts_table [ alloc_index ].config_tcont_valid_flag = BDMF_FALSE ;
    }
}


void  hsp_clear_sw_xgem_flow_table ( void )
{
    uint32_t flow_index ;

    /* Clear SW Rx allocation table */
    for ( flow_index = 0 ; flow_index < HSP_MAX_NUM_OF_XGEM_FLOW_IDS ; flow_index++ )
    {
       g_hsp_db.ds_xgem_flow_table [ flow_index ].flow_id = HSP_XGEM_FLOW_ID_UNASSIGNED ;
       g_hsp_db.ds_xgem_flow_table [ flow_index ].xgem_port_id = HSP_XGEM_PORT_ID_UNASSIGNED ;
       g_hsp_db.ds_xgem_flow_table [ flow_index ].enable_flag = BDMF_FALSE ;
       g_hsp_db.ds_xgem_flow_table [ flow_index ].flow_configured = BDMF_FALSE ;
       g_hsp_db.ds_xgem_flow_table [ flow_index ].encryption_ring = 0;
       g_hsp_db.ds_xgem_flow_table [ flow_index ].encryption = BDMF_FALSE;
    }
}

PON_ERROR_DTE  hsp_clear_ranging_alloc_table ( void )
{
    PON_ERROR_DTE hsp_error ;
    uint32_t      alloc_id_index ;

    hsp_error = ag_drv_hsp_rx_bwmap_rngng_allocid_en_set ( BDMF_FALSE ); 
    if (hsp_error != PON_NO_ERROR)
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to clear RX rngng_allocid_en_set %d !", hsp_error ) ;
        return ( hsp_error ) ;
    }
    /* Clear Ranging allocation table */
    for ( alloc_id_index = 0 ; alloc_id_index < HSP_MAX_NUM_OF_RANGING_ALLOC_IDS ; alloc_id_index++ )
    {
        hsp_error = ag_drv_hsp_rx_bwmap_rngng_allocid_set ( alloc_id_index, 0 ); 
        if (hsp_error != PON_NO_ERROR)
        {
           p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to clear Rx Ranging Alloc-ID(rngng_allocid)  %d !", hsp_error ) ;
           return ( hsp_error ) ;
        }

        /* The SW TCONT table reserves TCONTs 0-39 for Traffic and TCONTs 40,41,42,43 for Ranging/SN */
        g_hsp_db.tconts_table [ alloc_id_index + HSP_MAX_NUM_OF_TRAFFIC_TCONT_IDS ].assign_alloc_valid_flag = BDMF_FALSE ;

        if ( g_hsp_db.tconts_table [ alloc_id_index + HSP_MAX_NUM_OF_TRAFFIC_TCONT_IDS ].config_tcont_valid_flag == BDMF_FALSE )
        {
            g_hsp_db.tconts_table [ alloc_id_index + HSP_MAX_NUM_OF_TRAFFIC_TCONT_IDS ].alloc_id = HSP_ALLOC_ID_NOT_ASSIGNED ;
        }
    }
    return ( PON_NO_ERROR ) ;
}

/* Clear parameter set 5: according to 989.3 standard, section 12.1 and 987.3, 12.2.4 */
/* Discard burst profiles, ONU-ID, default Alloc-ID, 
   default XGEM Port ID, Assigned alloc-IDs, EqD */
PON_ERROR_DTE clear_onu_config_5(void)
{
    PON_ERROR_DTE hsp_error = PON_NO_ERROR;
    HSP_PLOAM_TYPE ploam_index;

    hsp_error = clear_default_alloc_id_and_default_xgem_flow_id();
    if (hsp_error != PON_NO_ERROR)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to clear_default_alloc_id_and_default_xgem_flow_id due to Driver error %d", 
            hsp_error);
        return hsp_error;
    }


    /* Clear Ranging allocation table */
    hsp_error = hsp_clear_ranging_alloc_table();
    if (hsp_error != PON_NO_ERROR)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
        "Unable to clear Rx Ranging Alloc-ID and its valid bit due to Driver error %d", 
        hsp_error);
        return hsp_error;
    }    

    /* Clear Traffic allocation table */
    hsp_error = hsp_clear_traffic_alloc_table();
    if (hsp_error != PON_NO_ERROR)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
        "Unable to clear Rx Traffic Alloc-ID and its valid bit due to Driver error %d", 
        hsp_error);
        return hsp_error;
    }

    /* Clear RX ONU ID */
    hsp_error = clear_all_rx_onu_ids();
    if (hsp_error != PON_NO_ERROR)
        return hsp_error;


    /* Clear TX burst Profiles  */
    hsp_error = clear_burst_profiles();
    if (hsp_error != PON_NO_ERROR)
        return hsp_error;
    
    /* Clear TX ONU ID (The 3 ONU indexes must have different ONU Ids)  */
    hsp_error = clear_all_tx_onu_ids();
    if (hsp_error != PON_NO_ERROR)
         return hsp_error;

    /* Clear PLOAMs*/
    for (ploam_index = HSP_PLOAM_TYPE_LOW; ploam_index <= HSP_PLOAM_TYPE_HIGH; ploam_index++)
    { 
        hsp_error = ag_drv_hsp_tx_cfg_plm_cfg_set(ploam_index, BDMF_FALSE, 
            BDMF_FALSE, BDMF_FALSE, BDMF_FALSE);
        if (hsp_error != PON_NO_ERROR)
        {
            p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
            "Unable to disable Tx ploams due to Driver error %d", 
            hsp_error);
            return hsp_error;
        }
    }
    g_hsp_db.onu_params.msk.omci_ctrl_valid = BDMF_FALSE;

    return PON_NO_ERROR;
}

/* Clear parameter set 7: according to 989.3 standard, section 12.1 */
/* Discard System profile and channels profiles */
void clear_onu_config_7(void)
{
    int i;
    HSP_DS_SYSTEM_PROFILE_PLOAM system = {};
    HSP_DS_CHANNEL_PROFILE_PLOAM channel = {};

    save_system_profile_to_db(&system);
    g_hsp_db.link_params.system_profile.system_profile_received = BDMF_TRUE;
    g_hsp_db.link_params.ch_profile.channel_profile_num = 0 ;
    for (i = 0; i < 16; i++)
    { 
        channel.control.index = i;
        channel.control.us_void_indicator = 1;
        channel.control.ds_void_indicator = 1;
        save_channel_profile_to_db(&channel);
    }

    g_hsp_db.link_params.ch_profile.channel_profile_received = BDMF_TRUE;
    g_hsp_db.onu_params.msk.omci_ctrl_valid = BDMF_FALSE;
}

PON_ERROR_DTE clear_default_alloc_id_and_default_xgem_flow_id ( void )
{
    PON_ERROR_DTE hsp_error;
    hsp_rx_assign_flow default_flow;

    /* Disable Default ALLOC ID and associate it with ONU ID */
    hsp_error = ag_drv_hsp_rx_bwmap_trfc_allocid_en1_set(0x0);
    if (PON_NO_ERROR != hsp_error) 
    {
         p_log ( ge_onu_logger.sections.stack.downstream_ploam.general_id,
                 "Unable to set trfc_allocid_en1. error %lu",hsp_error);
         return hsp_error ;
    }

    hsp_error = ag_drv_hsp_rx_bwmap_trfc_allocid_en2_set(0x0);
    if (PON_NO_ERROR != hsp_error) 
    {
         p_log ( ge_onu_logger.sections.stack.downstream_ploam.general_id,
                 "Unable to set trfc_allocid_en2. error %lu",hsp_error);
         return hsp_error ;
    }
    /* to be on the safe side */
    hsp_error = ag_drv_hsp_rx_bwmap_trfc_allocid_set(HSP_DEFAULT_ALLOC_ID_INDEX, BDMF_FALSE);
    if (PON_NO_ERROR != hsp_error)
    {
         p_log ( ge_onu_logger.sections.stack.downstream_ploam.general_id,
                 "Unable to set RX trfc_allocid for HSP_DEFAULT_ALLOC_ID_INDEX . error %lu",hsp_error);
         return hsp_error ;
    }

    g_hsp_db.tconts_table[HSP_DEFAULT_ALLOC_ID_INDEX].assign_alloc_valid_flag = BDMF_FALSE ;
    g_hsp_db.tconts_table[HSP_DEFAULT_ALLOC_ID_INDEX].alloc_id = HSP_ALLOC_ID_NOT_ASSIGNED ;
    g_hsp_db.tconts_table[HSP_DEFAULT_ALLOC_ID_INDEX].tcont_id = HSP_TCONT_ID_NOT_ASSIGNED ;
    g_hsp_db.tconts_table[HSP_DEFAULT_ALLOC_ID_INDEX].config_tcont_valid_flag = BDMF_FALSE ;

    /* Disable Default XGEM flow and associate it with ONU ID */
    default_flow.portid    = HSP_XGEM_PORT_ID_UNASSIGNED;
    default_flow.priority  = 0;
    default_flow.enc_ring  = 0;
    default_flow.crc_en    = BDMF_FALSE;
    default_flow.en        = BDMF_FALSE;
    hsp_error =  ag_drv_hsp_rx_assign_flow_set(HSP_DEFAULT_XGEM_FLOW,&default_flow);
    if (PON_NO_ERROR != hsp_error) 
    {
         p_log ( ge_onu_logger.sections.stack.downstream_ploam.general_id,
                 "Unable to set_xgem_flow_config. error %lu",hsp_error);
         return hsp_error ;
    }
    g_hsp_db.ds_xgem_flow_table[HSP_DEFAULT_XGEM_FLOW].flow_id = HSP_XGEM_FLOW_ID_UNASSIGNED ;
    g_hsp_db.ds_xgem_flow_table[HSP_DEFAULT_XGEM_FLOW].xgem_port_id = HSP_XGEM_PORT_ID_UNASSIGNED ;
    g_hsp_db.ds_xgem_flow_table[HSP_DEFAULT_XGEM_FLOW].enable_flag = BDMF_FALSE ;
    g_hsp_db.ds_xgem_flow_table[HSP_DEFAULT_XGEM_FLOW].flow_configured = BDMF_FALSE ;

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
            "Unable to discard busrt profiles, error %d", rc);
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
    PON_ERROR_DTE hsp_error ;
    uint32_t usr_idx = (uint32_t)hsp_get_us_rate_idx(g_hsp_db.onu_params.stack_mode);

    /* Disable PRIMARY RX ONU ID */
    hsp_error = ag_drv_hsp_rx_ploam_trfc_set ( HSP_ONU_INDEX_ONU_0,
                                                   HSP_DEFAULT_RX_ONU_ID_VALUE ,
                                                   BDMF_FALSE);
    if (hsp_error !=  PON_NO_ERROR)
    {
       p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to disable PRIMARY Rx ONU-ID and its valid bit (rx_ploam_trfc_set) %d !", hsp_error ) ;
       return ( hsp_error ) ;
    }
#if 0    /* not sure whether we need it ??? */
    /* Disable SECONDARY RX ONU ID */
    hsp_error = hsp_drv_rx_set_onu_id_params ( HSP_ONU_INDEX_ONU_1,
                                                   HSP_DEFAULT_RX_ONU_ID_VALUE ,
                                                   BDMF_FALSE);
    if (hsp_error !=  PON_NO_ERROR)
    {
       p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to disable SECONDARY Rx ONU-ID and its valid bit (rx_ploam_trfc_set) %d !", hsp_error ) ;
       return ( hsp_error ) ;
    }
#endif
    /* Disable Broadcast Id and valid bit */
    hsp_error = ag_drv_hsp_rx_ploam_bcst_set ( HSP_DEFAULT_RX_ONU_ID_VALUE, BDMF_FALSE ) ;
    if (hsp_error !=  PON_NO_ERROR)
    {
       p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to disable Rx Broadcast ONU-ID and its valid bit (rx_ploam_bcst_set) %d !", hsp_error ) ;
       return ( hsp_error ) ;
    }

    /* Disable SECONDARY RX ONU ID used for Broadcast ONU ID */
    hsp_error = ag_drv_hsp_rx_ploam_trfc_set (usr_idx, us_rate_constants[usr_idx].bcast_alloc.id, BDMF_FALSE);
    if (hsp_error !=  PON_NO_ERROR)
    {
       p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to disable SECONDARY Rx ONU-ID and its valid bit (rx_ploam_trfc_set) %d !", hsp_error) ;
       return (hsp_error) ;
    }

    return PON_NO_ERROR ;
}


PON_ERROR_DTE clear_all_tx_onu_ids ( void )
{
    PON_ERROR_DTE hsp_error ;

    /* Clear TX ONU ID (The 3 ONU indexes must have different ONU Ids)  */
    hsp_error = ag_drv_hsp_tx_cfg_onu_id_to_plm_map_set ( HSP_ONU_INDEX_ONU_0,
                                                              HSP_DEFAULT_TX_ONU_INDEX_0_ONU_ID_VALUE,
                                                              HSP_PLOAM_TYPE_NORMAL,
                                                              HSP_PLOAM_TYPE_NORMAL );

    if (hsp_error != PON_NO_ERROR)
    {
       p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to set_onu_id_to_ploam_mapping due to Driver error %d !", hsp_error ) ;
       return ( hsp_error ) ;
    }
    hsp_error = ag_drv_hsp_tx_cfg_onu_id_to_plm_map_set ( HSP_ONU_INDEX_ONU_1,
                                                              HSP_DEFAULT_TX_ONU_INDEX_1_ONU_ID_VALUE,
                                                              HSP_PLOAM_TYPE_REGISTRATION,
                                                              HSP_PLOAM_TYPE_IDLE_OR_SN );
    if (hsp_error != PON_NO_ERROR)
    {
       p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to set_onu_id_to_ploam_mapping due to Driver error %d !", hsp_error ) ;
       return ( hsp_error ) ;
    }
    hsp_error =  ag_drv_hsp_tx_cfg_onu_id_to_plm_map_set ( HSP_ONU_INDEX_ONU_BROADCAST,
                                                           HSP_DEFAULT_TX_ONU_INDEX_2_ONU_ID_VALUE,
                                                           HSP_PLOAM_TYPE_REGISTRATION,
                                                           HSP_PLOAM_TYPE_IDLE_OR_SN );
    if (hsp_error != PON_NO_ERROR)
    {
       p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to set_onu_id_to_ploam_mapping due to Driver error %d !", hsp_error ) ;
       return ( hsp_error ) ;
    }


    return PON_NO_ERROR ;
}

PON_ERROR_DTE clear_burst_profiles ( void )
{
    PON_ERROR_DTE               rc = PON_NO_ERROR    ;
    HSP_BURST_PROFILE_INDEX     profile_index  ;
    hsp_tx_profile_profile_ctrl profile_ctrl = {
        .delimiter_len      = 0x04, //reset value
        .preamble_len       = 0x01, //reset value
        .n_psbu             = 0x01, //reset value
        .fec_ind            = 0x00, //reset value
        .preamble_total_len = 0x01, //reset value
        .prof_en            = 0x00  //reset value
        } ;

    /* Disable profile  */
    
            p_log(ge_onu_logger.sections.stack.downstream_ploam.burst_profile_message_id,
            "clear_burst_profiles()\n========>\n");

    /* Clear database */
    for ( profile_index = HSP_BURST_PROFILE_INDEX_LOW ; profile_index <= HSP_BURST_PROFILE_INDEX_HIGH ; profile_index++ )
    {
        g_hsp_db.link_params.burst_profiles.profiles[profile_index].profile_enable = BDMF_FALSE ;

        rc =  ag_drv_hsp_tx_profile_profile_ctrl_set (profile_index, &profile_ctrl ) ;
        if (rc != PON_NO_ERROR)
        {
            p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to disable profile_index due to Driver error %d !", rc ) ;
            return ( rc ) ;
        }

    }

    g_hsp_db.link_params.burst_profiles.burst_profile_received = BDMF_FALSE;

    return (PON_NO_ERROR) ;
}


static PON_ERROR_DTE _config_transceiver_dv ( int tx_sd_polarity_active_low )
{
    PON_ERROR_DTE       hsp_error ;
    hsp_tx_cfg_dv_cfg tx_dv_cfg ;

    tx_dv_cfg.dv_pol          = tx_sd_polarity_active_low ? 1 : 0 ;
    tx_dv_cfg.dv_const        = 0;
    g_hsp_db.physic_params.transceiver_dv_polarity = tx_dv_cfg.dv_pol ;

    tx_dv_cfg.dv_setup_len      = g_hsp_db.physic_params.transceiver_dv_setup_length ;
    tx_dv_cfg.dv_hold_len       = g_hsp_db.physic_params.transceiver_dv_hold_length ;
    tx_dv_cfg.dv_setup_pat_src  = g_hsp_db.physic_params.transceiver_dv_setup_pattern_src ;
    tx_dv_cfg.dv_hold_pat_src   = g_hsp_db.physic_params.transceiver_dv_hold_pattern_src ;

    hsp_error =  ag_drv_hsp_tx_cfg_dv_cfg_set ( &tx_dv_cfg ) ;
    if (hsp_error != PON_NO_ERROR)
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx dv_polarity due to driver error %d !", hsp_error ) ;
        return ( hsp_error ) ;
    }

    hsp_error = ag_drv_hsp_tx_cfg_dv_setup_pat_set ( g_hsp_db.physic_params.transceiver_dv_setup_pattern  ); 
    if (hsp_error != PON_NO_ERROR)
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure transceiver_dv_setup_pattern ,  error %d !", hsp_error ) ;
        return ( hsp_error ) ;
    }
    hsp_error = ag_drv_hsp_tx_cfg_dv_hold_pat_set ( g_hsp_db.physic_params.transceiver_dv_hold_pattern  ); 
    if (hsp_error != PON_NO_ERROR)
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure transceiver_dv_hold_pattern ,  error %d !", hsp_error ) ;
        return ( hsp_error ) ;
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
    PON_ERROR_DTE hsp_error ;
    uint8_t       pattern_word_no ;

    hsp_error = ag_drv_hsp_tx_cfg_dat_pat_cfg_set (g_hsp_db.physic_params.transceiver_dv_off_data_pattern_type,
                                                   g_hsp_db.physic_params.transceiver_data_patten_type,
                                                   g_hsp_db.physic_params.transceiver_data_setup_length,
                                                   g_hsp_db.physic_params.transceiver_data_hold_length) ;
    if (hsp_error != PON_NO_ERROR)
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure transceiver_data_patten_type ,  error %d !", hsp_error ) ;
        return (hsp_error) ;
    }
   
    for ( pattern_word_no = 0 ; pattern_word_no < HSP_MAX_DAT_SETUP_HOLD_REGS; pattern_word_no ++ )
    {
       hsp_error = ag_drv_hsp_tx_cfg_dat_setup_pat_set ( pattern_word_no ,  g_hsp_db.physic_params.transceiver_data_setup_pattern [ pattern_word_no ] ) ;
       if (hsp_error != PON_NO_ERROR)
       {
          p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure transceiver_data_setup_pattern ,  error %d !", hsp_error ) ;
          return (hsp_error) ;
       }
    }

    for ( pattern_word_no = 0 ; pattern_word_no < HSP_MAX_DAT_SETUP_HOLD_REGS; pattern_word_no ++ )
    {
       hsp_error = ag_drv_hsp_tx_cfg_dat_hold_pat_set ( pattern_word_no ,  g_hsp_db.physic_params.transceiver_data_hold_pattern [ pattern_word_no ] ) ;
       if (hsp_error != PON_NO_ERROR)
       {
          p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure transceiver_data_hold_pattern ,  error %d  %d !", hsp_error, pattern_word_no) ;
          return ( hsp_error ) ;
       }
    }

    return PON_NO_ERROR;
}

static PON_ERROR_DTE config_tcont_groups ( void )
{
#define BYTES_PER_LINE (BYTES_PER_WORD * 16)
#define NUM_TCONT_GROUPS_8_39 (4)

    PON_ERROR_DTE xgpon_error;
    PON_TCONT_ID_DTE tcont_id;
    uint32_t tx_queue_offset = 0;
    uint32_t tx_pd_offset = 0;
    uint32_t i;

    /* Per-group descriptor for TCONT groups 8-15, 16-23, 24-31, 32-39.
     * Groups 8-39 use a single queue size for all 8 queues in the group. */
    const uint32_t group_ids[NUM_TCONT_GROUPS_8_39] = {
        HSP_TX_GROUP_TCONT_8_TO_TCONT_15,
        HSP_TX_GROUP_TCONT_16_TO_TCONT_23,
        HSP_TX_GROUP_TCONT_24_TO_TCONT_31,
        HSP_TX_GROUP_TCONT_32_TO_TCONT_39
    };
    const uint32_t group_queue_sizes[NUM_TCONT_GROUPS_8_39] = {
        g_hsp_db.tx_params.tx_tcont_8_15_queue_size  / BYTES_PER_LINE,
        g_hsp_db.tx_params.tx_tcont_16_23_queue_size / BYTES_PER_LINE,
        g_hsp_db.tx_params.tx_tcont_24_31_queue_size / BYTES_PER_LINE,
        g_hsp_db.tx_params.tx_tcont_32_39_queue_size / BYTES_PER_LINE
    };

    /* 1st Group - TCONT 0-7: each queue configured individually */
    for (tcont_id = HSP_TX_FIFO_QUEUE_INDEX_LOW; tcont_id <= HSP_TX_FIFO_QUEUE_INDEX_HIGH; tcont_id++)
    {
        uint32_t tx_queue_size = g_hsp_db.tx_params.tx_tcont_0_7_queue_size[tcont_id] / BYTES_PER_LINE;
        uint32_t tx_pd_size    = g_hsp_db.tx_params.tx_tcont_0_7_pd_size[tcont_id];

        p_log(ge_onu_logger.sections.stack.debug.general_id,
              "T-CONT  %d tx_pd_offset %d (0x%X) pd_size %d , tx_queue_offset %d (0x%X) , queue_size %d ",
              tcont_id, tx_pd_offset, tx_pd_offset, tx_pd_size,
              tx_queue_offset, tx_queue_offset, tx_queue_size);

        xgpon_error = ag_drv_hsp_tx_cfg_pd_q_cfg_set(tcont_id, tx_pd_offset, tx_pd_size);
        if (xgpon_error != PON_NO_ERROR)
        {
            p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx pd q due to driver error %d !", xgpon_error);
            return xgpon_error;
        }

        xgpon_error = ag_drv_hsp_tx_cfg_tx_fifo_q_cfg_set(tcont_id, tx_queue_offset, tx_queue_size);
        if (xgpon_error != PON_NO_ERROR)
        {
            p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx due to driver error %d !", xgpon_error);
            return xgpon_error;
        }

        tx_pd_offset    += tx_pd_size;
        tx_queue_offset += tx_queue_size;
    }

    /* If the number of traffic TCONTs is 40 then we need to config TCONT groups
     * 8-15, 16-23, 24-31, 32-39. If only 8 traffic TCONTs there is nothing to do. */
    if (HSP_TRAFFIC_TCONT_ID_HIGH <= HSP_TX_FIFO_QUEUE_INDEX_HIGH)
        return PON_NO_ERROR;

    for (i = 0; i < NUM_TCONT_GROUPS_8_39; i++)
    {
        uint32_t group_id      = group_ids[i];
        uint32_t tx_queue_size = group_queue_sizes[i];

        p_log(ge_onu_logger.sections.stack.debug.general_id,
              "GROUP_TCONT (group index %d) tx_pd_offset %d tx_queue_offset %d queue_size %d (0x%X)",
              group_id, tx_pd_offset, tx_queue_offset, tx_queue_size, tx_queue_size);

        xgpon_error = ag_drv_hsp_tx_cfg_tx_fifo_grp_cfg_set(group_id, tx_queue_offset, tx_queue_size);
        if (xgpon_error != PON_NO_ERROR)
        {
            p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx fifo group due to driver error %d !", xgpon_error);
            return xgpon_error;
        }

        xgpon_error = ag_drv_hsp_tx_cfg_pd_grp_cfg_set(group_id, tx_pd_offset);
        if (xgpon_error != PON_NO_ERROR)
        {
            p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx group pd due to driver error %d !", xgpon_error);
            return xgpon_error;
        }

        tx_queue_offset += tx_queue_size * HSP_TX_QUEUES_PER_GROUP;
        tx_pd_offset    += HSP_TX_TCONT_PD_SIZE_TCONT_8_39 * HSP_TX_QUEUES_PER_GROUP;
    }

    return PON_NO_ERROR;

#undef NUM_TCONT_GROUPS_8_39
#undef BYTES_PER_LINE
}

PON_ERROR_DTE hsp_set_txfifo_queue_configuration(HSP_TX_FIFO_CFG  *tx_fifo_cfg)
{
    int drv_error;

    /* Verify that the stack is active */
    if (g_software_state != HSP_SOFTWARE_STATE_INITIALIZED)
    {
        return PON_ERROR_INVALID_STATE;
    }

     p_log(ge_onu_logger.sections.stack.debug.general_id,
         "txfifo_id %d txfifo_id %d tx_bd_offset %d bd_number %d tx_queue_offset %d queue_size %d ",
         tx_fifo_cfg->packet_descriptor_id, tx_fifo_cfg->txfifo_id, 
         tx_fifo_cfg->packet_descriptor_queue_base_address,
         tx_fifo_cfg->packet_descriptor_queue_size, 
         tx_fifo_cfg->tx_queue_offset, tx_fifo_cfg->tx_max_queue_size);

     drv_error = ag_drv_hsp_tx_cfg_pd_q_cfg_set (tx_fifo_cfg->packet_descriptor_id, 
         tx_fifo_cfg->packet_descriptor_queue_base_address, tx_fifo_cfg->packet_descriptor_queue_size);
     if (drv_error != PON_NO_ERROR)
     {
         p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
             "Unable to set packet descriptor configuration due to driver error %d", drv_error);
         return PON_ERROR_DRIVER_ERROR;
     }

     drv_error = ag_drv_hsp_tx_cfg_tx_fifo_q_cfg_set (tx_fifo_cfg->txfifo_id, tx_fifo_cfg->tx_queue_offset, 
         tx_fifo_cfg->tx_max_queue_size);
     if (drv_error != PON_NO_ERROR)
    {
         p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
             "Unable to set fifo configuration due to driver error %d", drv_error);
         return PON_ERROR_DRIVER_ERROR;
    }

     return PON_NO_ERROR;
}



PON_ERROR_DTE hsp_get_txfifo_queue_configuration(uint8_t xi_packet_descriptor_id,
    PON_FIFO_ID_DTE xi_txfifo_id, HSP_TX_FIFO_CFG  *tx_fifo_cfg)
{
    int drv_error;
    uint16_t tx_queue_size;

    /* Verify that the stack is active */
    if (g_software_state != HSP_SOFTWARE_STATE_INITIALIZED)
    {
        return PON_ERROR_INVALID_STATE;
    }



     drv_error = ag_drv_hsp_tx_cfg_pd_q_cfg_get (xi_packet_descriptor_id, 
        &tx_fifo_cfg->packet_descriptor_queue_base_address, &tx_fifo_cfg->packet_descriptor_queue_size);
     if (drv_error != PON_NO_ERROR)
     {
         p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
             "Unable to get packet descriptor configuration due to driver error %d", drv_error);
         return PON_ERROR_DRIVER_ERROR;
     }

     drv_error = ag_drv_hsp_tx_cfg_tx_fifo_q_cfg_get (xi_txfifo_id, 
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




PON_ERROR_DTE hsp_link_reset ( void )
{
    PON_ERROR_DTE                    hsp_error ;
    hsp_rx_gen_rcvrcfg             rx_gen_rcvrcfg ;
#ifdef CONFIG_BCM_GPON_TODD
    bdmf_boolean tod_arm, tod_en;
    uint8_t rdarm;
#endif
    uint32_t   dbru_init_val = 0;
    uint32_t   sync_conf = 0x202;
    uint32_t   tx_filter = 0x1EF;


    p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "%s() Entered", __func__) ;
    p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "%s() Entered: stack_mode=%d", __func__, g_hsp_db.onu_params.stack_mode);

    /* Check that the stack is active */
    if ( g_software_state != HSP_SOFTWARE_STATE_INITIALIZED )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                "%s: software not initialized, state=%d", __func__, g_software_state);
        return ( HSP_ERROR_SOFTWARE_NOT_INITIALIZED ) ;
    }

    /* Link already activated? */
    if ( g_hsp_db.link_params.operation_sm.link_state == LINK_STATE_ACTIVE )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "%s: link already active", __func__);
        return ( HSP_ERROR_LINK_IS_ALREADY_ACTIVE ) ;
    }


    if (IS_25GS(g_hsp_db.onu_params.stack_mode))
    {
#if defined(CONFIG_BRCM_SMC_BOOT)        
        if (bcm_license_check_msg(BP3_FEATURE_25G_PON_MSA) <= 0)
        {
            return -1;
        }
#endif
        if (pmc_wan_interface_power_control(WAN_INTF_XXV, 1))
        {
            p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                    "%s: failed to power on 25GS-PON WAN interface", __func__);
            return -1;
        }
    }
    else
    {
        if (pmc_wan_interface_power_control(WAN_INTF_HSP, 1))
        {
            p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                    "%s: failed to power off H25GS-PON WAN interface", __func__);
            return -1;
        }
    }
    if (pmc_ldpc_power_control(1))
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                "%s: failed to power on LDPC", __func__);
        return -1;
    }

    hsp_error = hsp_config_pfb();
    if (hsp_error != PON_NO_ERROR)
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                "%s: hsp_config_pfb() failed with error %d", __func__, hsp_error);
        return hsp_error;
    }

    hsp_error = hsp_config_ldpc();
    if (hsp_error != PON_NO_ERROR)
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                "%s: hsp_config_ldpc() failed with error %d", __func__, hsp_error);
        return hsp_error;
    }

    hsp_error = ag_drv_hsp_rx_gen_rcvrcfg_get(&rx_gen_rcvrcfg);
    if (hsp_error != PON_NO_ERROR)
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                "%s: ag_drv_hsp_rx_gen_rcvrcfg_get() failed with error %d", __func__, hsp_error);
        return hsp_error;
    }

    /* Disable Rx */
    rx_gen_rcvrcfg.rx_enable = BDMF_FALSE ;

    hsp_error = ag_drv_hsp_rx_gen_rcvrcfg_set ( &rx_gen_rcvrcfg ) ;

    if ( hsp_error !=  PON_NO_ERROR )
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                "%s: ag_drv_hsp_rx_gen_rcvrcfg_set() (disable rx) failed with error %d", __func__, hsp_error);
        return hsp_error;
    }
    rx_gen_rcvrcfg.desc_disable = g_hsp_db.rx_params.rx_descrambler_disable ;//v
    rx_gen_rcvrcfg.loopback_enable = g_hsp_db.rx_params.rx_loopback_enable ;//v
    rx_gen_rcvrcfg.tmf_enable = g_hsp_db.rx_params.rx_tm_enable ;
    rx_gen_rcvrcfg.rx_data_invert = 0;//reset value
    rx_gen_rcvrcfg.mac_mode = 0x00 ;

    rx_gen_rcvrcfg.k_8b10b      = 0x00; //reset value
    rx_gen_rcvrcfg.mac_mode_hsp = HSP_MODE_CODE_GET(HSP_MODE_50G),
    rx_gen_rcvrcfg.ldpc_flex_fec_hsp = 0x00, //reset value
    rx_gen_rcvrcfg.ldpc_flex_fec_msa = 0x13, //reset value
    rx_gen_rcvrcfg.aes_ifc_len = 0x00, //reset value
    rx_gen_rcvrcfg.aes_ifc_len_sel = 0x00,//reset value
    hsp_error = ag_drv_hsp_rx_gen_rcvrcfg_set ( &rx_gen_rcvrcfg ) ;
    if ( hsp_error !=  PON_NO_ERROR )
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                "%s: ag_drv_hsp_rx_gen_rcvrcfg_set() (configure rx) failed with error %d", __func__, hsp_error);
        return( hsp_error ) ;
    }

    hsp_error = ag_drv_hsp_rx_proprietary_fec_force_set( g_hsp_db.rx_params.rx_force_fec_state,
                                                         g_hsp_db.rx_params.rx_fec_type,
                                                         g_hsp_db.rx_params.rx_fec_force);

    if ( hsp_error !=  PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                "%s: ag_drv_hsp_rx_proprietary_fec_force_set() failed with error %d", __func__, hsp_error);
        return hsp_error;
    }
    
    /* Configure LDPC codewords per frame based on stack mode */
    if (IS_25GS(g_hsp_db.onu_params.stack_mode))
    {
        hsp_error = ag_drv_hsp_rx_gen_fec_ldpc_cw_set(HSP_RX_FEC_LDPC_CW_25G_MSA);
    }
    else
    {
        hsp_error = ag_drv_hsp_rx_gen_fec_ldpc_cw_set(HSP_RX_FEC_LDPC_CW_50G);
    }
    
    if ( hsp_error !=  PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                "%s: ag_drv_hsp_rx_gen_fec_ldpc_cw_set() failed with error %d", __func__, hsp_error);
        return hsp_error;
    }

    hsp_error = ag_drv_hsp_rx_gen_sync_cfg_set( g_hsp_db.physic_params.num_of_psyncs_for_lof_assertion, 
                                                    g_hsp_db.physic_params.num_of_psyncs_for_lof_clear, 
                                                    g_hsp_db.physic_params.ponid_acq_thr, 
                                                    g_hsp_db.physic_params.ext_sync_holdover_enable ) ;

    if ( hsp_error !=  PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure synchronizer_configuration due to driver error %d !", hsp_error ) ;
        return ( hsp_error ) ;
    }

    hsp_error = ag_drv_hsp_rx_gen_xgem_data_len_set (HSP_RX_XGEM_DATA_LENGTH);
    if ( hsp_error !=  PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure xgem data length due to driver error %d !", hsp_error ) ;
        return hsp_error;
    }

    /* Disable XGEM hunt (bit[9] = 1 ) */
    HSP_WRITE_32(HSP_RX_SYNC_CFG_REG,sync_conf); 

    hsp_error =  ag_drv_hsp_rx_clk8k_cfg_set ( g_hsp_db.rx_params.rx_8khz_phase_difference,
                                                   g_hsp_db.rx_params.rx_8khz_increm_phase_change,
                                                   g_hsp_db.rx_params.rx_8khz_clk_output_active_sync_required  ) ;

    if ( hsp_error != PON_NO_ERROR )
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure 8KHZ clock due to driver error %d !", hsp_error ) ;
        return hsp_error;
    }

    hsp_error = ag_drv_hsp_rx_proprietary_ngpon2_fec_params_set (&((hsp_rx_proprietary_ngpon2_fec_params) {
                                                                                       .fec_bit_pos1            = 0x2D,
                                                                                       .fec_on_val1             = 0x01,
                                                                                       .fec_comp_en1            = 0x01,
                                                                                       .fec_bit_pos2            = 0x2E,
                                                                                       .fec_on_val2             = 0x01,
                                                                                       .fec_comp_en2            = 0x01,
                                                                                       .fectype_stability_thr   = 0x00,
                                                                                       .oc_source               = 0x00,
                                                                                       .allow_otf_change        = 0x01,
                                                                                       .fec_off_val1            = 0x00,
                                                                                       .fec_off_val2            = 0x01
                                                                                    }) );//y0el:from HSP simulation
    if ( hsp_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure ngpon2 fec params due to driver error %d !", hsp_error ) ;
        return hsp_error;
    }
    hsp_error = ag_drv_hsp_rx_proprietary_chicken_set (&((hsp_rx_proprietary_chicken) {
                                                                                       .xgem_enc_style          = 0x00,
                                                                                       .disable_hecfix_sync     = 0x00,
                                                                                       .disable_hecfix_xgtch    = 0x00,
                                                                                       .disable_hecfix_xgemh    = 0x00,
                                                                                       .disable_hecdet_sync     = 0x00,
                                                                                       .disable_hecdet_xgtch    = 0x00,
                                                                                       .disable_hecdet_xgemh    = 0x00,
                                                                                       .xgem_del_resync_proc    = 0x00,
                                                                                       .bwmap_data_mask         = 0x00,
                                                                                       .bwmap_14bit_mode        = 0x00,
                                                                                       .hlend_bip_force         = 0x00,
                                                                                       .hlend_bip_state         = 0x00,
                                                                                       .bwmap_series_fwi_ignore = 0x01,
                                                                                       .hecmode_sync            = 0x01,
                                                                                       .hecmode_xgtch           = 0x01,
                                                                                       .hecmode_xgemh           = 0x01,
                                                                                       .hlend_hsp_trailer_force = 0x00,
                                                                                     }) );//y0el:from HSP simulation
    if ( hsp_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure chicken due to driver error %d !", hsp_error ) ;
        return hsp_error;
    }

    hsp_error = ag_drv_hsp_rx_proprietary_ponid_mask_msb_set (0x2EA46);//y0el:from HSP simulation
    if ( hsp_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure pon id mask msb due to driver error %d !", hsp_error ) ;
        return hsp_error;
    }

    hsp_error = ag_drv_hsp_rx_proprietary_ponid_mask_lsb_set (0x80CDC7DB);//y0el:from HSP simulation
    if ( hsp_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure pon id masl lsb due to driver error %d !", hsp_error ) ;
        return hsp_error;
    }

    hsp_error = ag_drv_hsp_rx_proprietary_ploam_use_default_key_set (0x1080880);//y0el:from HSP simulation
    if ( hsp_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure use default key due to driver error %d !", hsp_error ) ;
        return hsp_error;
    }

    hsp_error = ag_drv_hsp_rx_tod_cong_thr_set ( g_hsp_db.rx_params.rx_congestion_into_threshold,
                                                     g_hsp_db.rx_params.rx_congestion_out_of_threshold ) ;
    if ( hsp_error != PON_NO_ERROR )
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure RX congestion thresholds due to driver error %d !", hsp_error ) ;
        return hsp_error;
    }

    hsp_error = ag_drv_hsp_rx_gen_sync_psync_value_ms_set ( g_hsp_db.physic_params.exp_psync_ms ) ;
    if ( hsp_error != PON_NO_ERROR )
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure Expected Psync (MS) due to driver error %d !", hsp_error ) ;
        return hsp_error;
    }

    hsp_error = ag_drv_hsp_rx_gen_sync_psync_value_ls_set ( g_hsp_db.physic_params.exp_psync_ls ) ;
    if ( hsp_error != PON_NO_ERROR )
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure Expected Psync (LS) due to driver error %d !", hsp_error ) ;
        return hsp_error;
    }

    p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "%s -- Configure tx data polarity", __func__) ;

    /* Configure tx data polarity */
    hsp_error = ag_drv_hsp_tx_cfg_dat_pol_set (g_hsp_db.tx_params.tx_data_out_polarity ) ;
    if ( hsp_error != PON_NO_ERROR )
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx data polarity due to driver error %d !", hsp_error ) ;
        return hsp_error;
    }

    p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "%s -- Configure transceiver data", __func__) ;
    hsp_error =  config_transceiver_data();
    if ( hsp_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "%s: config_transceiver_data() failed with error %d\n", __func__, hsp_error);
        return hsp_error;
    }

    /* TCONT Front End buffer configuration - based groups */
    hsp_error = config_tcont_groups();
    if ( hsp_error != PON_NO_ERROR )
    {
        return hsp_error;
    }

    hsp_error = ag_drv_hsp_tx_cfg_xgem_pyld_min_len_set ( g_hsp_db.tx_params.tx_min_data_xgem_payload_len );
    if ( hsp_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx xgem_payload_min_len due to driver error %d !", hsp_error ) ;
        return hsp_error;
    }

    hsp_error = ag_drv_hsp_tx_cfg_idle_xgem_pyld_len_set ( g_hsp_db.tx_params.tx_min_idle_xgem_payload_len ) ;
    if ( hsp_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx idle_xgem_payload_len due to driver error %d !", hsp_error ) ;
        return hsp_error;
    }

    /* This function sets the 18 bits Options field of the XGEM header */
    hsp_error = ag_drv_hsp_tx_cfg_xgem_hdr_opt_set ( g_hsp_db.tx_params.tx_xgem_header_options ); 
    if ( hsp_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx xgem_header_options due to driver error %d !", hsp_error ) ;
        return hsp_error;
    }
    hsp_error =  ag_drv_hsp_tx_cfg_start_offset_set ( g_hsp_db.tx_params.tx_timeline_offset ) ;
    if ( hsp_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx timeline_offset due to driver error %d !", hsp_error ) ;
        return hsp_error;
    }

    /***************************/
    /* Disable units !!! driver */
    /***************************/
    /* Disable Tx unit */
    #if 0
    p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "%s -- Disable Tx", __func__) ;

    hsp_error = hsp_enable_transmitter ( BDMF_FALSE ) ;
    if ( hsp_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to Disable Tx due to Driver error %d !", hsp_error ) ;
        return hsp_error;
    }
    #endif
    /* RX Disable */
    rx_gen_rcvrcfg.rx_enable = BDMF_FALSE ;
    hsp_error = ag_drv_hsp_rx_gen_rcvrcfg_set ( &rx_gen_rcvrcfg ) ;
    if ( hsp_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to disable Rx unit due to Driver error %d !", hsp_error ) ;
        return hsp_error;
    }

    hsp_error = disable_interrupts(true, true);
    if ( hsp_error != PON_NO_ERROR )
    {
        return hsp_error;
    }

    hsp_error = clear_interrupts () ;
    if ( hsp_error != PON_NO_ERROR )
    {
        return hsp_error;
    }

    /*
     *   Do we need to clear interrupts (???)
     */
    p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "%s -- Clear interrupts and counters", __func__) ;
   

    hsp_clear_sw_xgem_flow_table() ;
    hsp_clear_sw_tcont_table();

    hsp_error = clear_onu_config_5 ();
    if ( hsp_error != PON_NO_ERROR )
    {
        return hsp_error;
    }

    hsp_error =  ag_drv_hsp_tx_cfg_tcont_to_cnt_grp_map_set ( g_hsp_db.tx_params.tcont_tx_counter_0,
                                                                  g_hsp_db.tx_params.tcont_tx_counter_1, 
                                                                  g_hsp_db.tx_params.tcont_tx_counter_2,
                                                                  g_hsp_db.tx_params.tcont_tx_counter_3 );
    if ( hsp_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx tcont_to_counter_group due to driver error %d !", hsp_error ) ;
        return hsp_error;
    }
    hsp_error = ag_drv_hsp_rx_bwmap_bwcnt_assoc_set ( g_hsp_db.rx_params.tcont_rx_counter_0,    
                                                           g_hsp_db.rx_params.tcont_rx_counter_1,    
                                                           g_hsp_db.rx_params.tcont_rx_counter_2,    
                                                           g_hsp_db.rx_params.tcont_rx_counter_3 );  
    if ( hsp_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure rx tcont_to_counter_group due to driver error %d !", hsp_error ) ;
        return hsp_error;
    }
   
    hsp_error = ag_drv_hsp_tx_cfg_xgem_hdr_opt_set ( HSP_DFLT_XGEM_HDR_OPTIONS ) ;
    if ( hsp_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure XGEM header options error %d !", hsp_error ) ;
        return hsp_error;
    }

    /* Clear TX PM counters */
    hsp_error = hsp_get_all_tx_counters (& g_tx_counters);
    if ( hsp_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to clear Tx unit PM counters due to Api error %d !", hsp_error ) ;
        return hsp_error;
    }
    /* Clear RX PM counters */
    hsp_error = hsp_get_all_rx_counters (& g_rx_counters, BDMF_TRUE);
    if ( hsp_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to clear Rx unit PM counters due to Api error %d !", hsp_error ) ;
        return hsp_error;
    }

    /* Activation state machine control */
    g_hsp_db.link_params.operation_sm.link_state = LINK_STATE_INACTIVE ;
    g_hsp_db.link_params.operation_sm.activation_state = OPERATION_STATE_O1 ;

    hsp_error = ag_drv_hsp_rx_ploam_trfc_set (HSP_ONU_INDEX_ONU_0, HSP_SIM_ONU_1_ID, BDMF_TRUE);

    if ( hsp_error != PON_NO_ERROR )
    {
       p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to set hardcoded ONU ID #1 and to enable it  Driver error %d !", hsp_error );
    }
    hsp_error = ag_drv_hsp_rx_ploam_trfc_set (HSP_ONU_INDEX_ONU_1, HSP_SIM_ONU_2_ID, BDMF_TRUE);

    if ( hsp_error != PON_NO_ERROR )
    {
       p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to set hardcoded ONU ID #2 and to enable it  Driver error %d !", hsp_error );
    }
    hsp_error = ag_drv_hsp_rx_ploam_trfc_set (HSP_ONU_INDEX_ONU_0, HSP_SIM_ONU_3_ID, BDMF_TRUE);
    if ( hsp_error != PON_NO_ERROR )
    {
       p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to set hardcoded ONU ID #3 and to enable it  Driver error %d !", hsp_error );
    }

    hsp_error = ag_drv_hsp_rx_ploam_gencfg_set (1);   /* No PLOAM filtering */
    if (hsp_error != PON_NO_ERROR)
    {
       p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to set PLOAM filtering  Driver error %d !", hsp_error );
    }


    hsp_error = ag_drv_hsp_rx_assign_last_flow_set (HSP_LAST_FLOW_MASK);
    if (hsp_error != PON_NO_ERROR)
    {
       p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to set Proprietary Access  Driver error %d !", hsp_error);
    }

    hsp_error = ag_drv_hsp_rx_recording_cfg_set ( BDMF_FALSE, BDMF_FALSE, HSP_ALLOC_ID_4_REC ) ;
    if (hsp_error != PON_NO_ERROR)
    {
           p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to set BW recording  Driver error %d !", hsp_error);
    }

    hsp_error = ag_drv_hsp_rx_recording_en_set (BDMF_FALSE, BDMF_FALSE, BDMF_FALSE, BDMF_FALSE);
    if (hsp_error != PON_NO_ERROR)
    {
       p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to enable BW recording  Driver error %d !", hsp_error);
    }


    hsp_error = ag_drv_hsp_tx_cfg_rogue_onu_ctrl_set (BDMF_TRUE, BDMF_TRUE, BDMF_FALSE);
    if (hsp_error != PON_NO_ERROR)
    {
      p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure rogue ONU control  Driver error %d !", hsp_error);
    }
    hsp_error = ag_drv_hsp_tx_cfg_rogue_level_time_set (HSP_ROGUE_LEVEL_TIME_WINDOW);
    if (hsp_error != PON_NO_ERROR)
    {
       p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure rogue level time (window size)  Driver error %d !", hsp_error ) ;
    }

    hsp_error = ag_drv_hsp_tx_cfg_rogue_diff_time_set (HSP_ROGUE_DIFF_TIME_WINDOW);
    if (hsp_error != PON_NO_ERROR)
    {
       p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure rogue level time (window size)  Driver error %d !", hsp_error ) ;
    }


    hsp_error =  ag_drv_hsp_tx_cfg_fragmentation_disable_set (BDMF_FALSE); 
    if (hsp_error != PON_NO_ERROR)
    {
       p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure fragmentation state to Disable  Driver error %d !", hsp_error);
    }

    hsp_error = hsp_config_ds_interleave();
    if (hsp_error != PON_NO_ERROR)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, "Failed to configure DS interleave", hsp_error);
    }

#ifdef CONFIG_BCM_GPON_TODD
    /* Enable ToD update */

    hsp_error = ag_drv_hsp_rx_tod_update_arm_get(&tod_arm, &tod_en, &rdarm);
    if (hsp_error > 0)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
            "Unable to read AMD2 tod due to driver error %d", hsp_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    hsp_error = ag_drv_hsp_rx_tod_update_arm_set(tod_arm, BDMF_TRUE, rdarm);
    if (hsp_error > 0)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
            "Unable to enable AMD2 tod due to driver error %d", hsp_error);
        return PON_ERROR_DRIVER_ERROR;
    }
#endif

    HSP_WRITE_32(HSP_TX_DBR_FLSH_REG,dbru_init_val);   /* On TCONT flush operation DBRu counter will be set to 0 */

    /* DBR source is set to be HW and counters are flushed */
    if ( PON_NO_ERROR == (hsp_error = ag_drv_hsp_tx_cfg_dbr_cfg_set ( HSP_DBR_SRC_HW)) )
    {
        hsp_set_dbr_flush(BDMF_TRUE);
        hsp_set_dbr_flush(BDMF_FALSE);
    }
    if (hsp_error != PON_NO_ERROR)
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx DBR source as SW  due to driver error %d !", hsp_error) ;
        return hsp_error;
    }

    HSP_WRITE_32(HSP_TX_FILTER, tx_filter);

    g_gen_counters.success_activations_counter = 0;
    p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "%s -- Exit", __func__);

    return PON_NO_ERROR;
}

PON_ERROR_DTE hsp_link_activate ( bdmf_boolean xi_initial_state_disable )
{
    PON_ERROR_DTE       hsp_error ;
    hsp_rx_gen_rcvrcfg  rx_gen_rcvrcfg ;
    OPERATION_SM_PARAMS operation_sm_params ;
    uint32_t usr_idx = (uint32_t)hsp_get_us_rate_idx(g_hsp_db.onu_params.stack_mode);

    p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "hsp_link_activate() -- Enter") ;

    if ( g_software_state != HSP_SOFTWARE_STATE_INITIALIZED )
    {
        return ( HSP_ERROR_SOFTWARE_NOT_INITIALIZED ) ;
    }
    if ( g_hsp_db.link_params.operation_sm.link_state != LINK_STATE_INACTIVE )
    {
        return ( HSP_ERROR_LINK_IS_NOT_INACTIVE ) ;
    }

    /* Configure RX & TX */
    /* Clear ONU HW configuration */
    p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "hsp_link_activate() -- Configure Rx and Tx" ) ;
    hsp_error = clear_onu_config_5 ();
     if ( hsp_error != PON_NO_ERROR )
         return ( hsp_error ) ;

    /* Enable Rx unit */
    p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "hsp_link_activate() -- Enable Rx" ) ;

    hsp_error = ag_drv_hsp_rx_gen_rcvrcfg_get ( &rx_gen_rcvrcfg ) ;
    if ( hsp_error != PON_NO_ERROR )
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                "Unable to get rx (1) configuration due to driver error %d !", hsp_error ) ;
        return( hsp_error ) ;
    }
    
    rx_gen_rcvrcfg.desc_disable = g_hsp_db.rx_params.rx_descrambler_disable ;
    rx_gen_rcvrcfg.loopback_enable = g_hsp_db.rx_params.rx_loopback_enable ;
    rx_gen_rcvrcfg.tmf_enable = g_hsp_db.rx_params.rx_tm_enable ;
    rx_gen_rcvrcfg.rx_data_invert = g_hsp_db.rx_params.rx_din_polarity ;
    rx_gen_rcvrcfg.mac_mode = g_hsp_db.rx_params.rx_mac_mode ;

    hsp_error = ag_drv_hsp_rx_gen_rcvrcfg_set ( &rx_gen_rcvrcfg ) ;

    if ( hsp_error !=  PON_NO_ERROR )
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                "Unable to configure rx (2) due to driver error %d !", hsp_error ) ;
        return( hsp_error ) ;
    }
    hsp_error  = ag_drv_hsp_rx_gen_sync_frame_length_set ( g_hsp_db.rx_params.rx_sync_frame_len ) ;
    if ( hsp_error !=  PON_NO_ERROR )
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                "Unable to configure rx (3) due to driver error %d !", hsp_error ) ;
        return( hsp_error ) ;
    }

    /* Initialization */
    {
        /* Activation state machine control */
        {
            g_hsp_db.link_params.operation_sm.link_state = LINK_STATE_ACTIVE ;
            if ( xi_initial_state_disable == BDMF_TRUE )
            {

                g_hsp_db.link_params.operation_sm.activation_state = OPERATION_STATE_O7 ;

                /* Set Broadcast ONU Id */
                hsp_error = ag_drv_hsp_rx_ploam_bcst_set ( BROADCAST_ONU_ID, BDMF_TRUE ) ;
                if ( hsp_error != PON_NO_ERROR )
                {
                   p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to enable Rx Broadcast ONU-ID and its valid bit due to Driver error %d !", hsp_error ) ;
                   return ( hsp_error ) ;
                }
                /* Enable SECONDARY RX ONU ID / Alloc ID for broadcast according to upstream rate */
                hsp_error = ag_drv_hsp_rx_ploam_trfc_set (usr_idx, 
                        us_rate_constants[usr_idx].bcast_alloc.id, BDMF_TRUE);
                if (hsp_error !=  PON_NO_ERROR)
                {
                  p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to enable SECONDARY Rx ONU-ID and its valid bit (rx_ploam_trfc_set) %d !", hsp_error) ;
                  return (hsp_error) ;
                }
            }
            else
            {
                g_hsp_db.link_params.operation_sm.activation_state = OPERATION_STATE_O1 ;
                g_hsp_db.link_params.sub_sm_state = o1_1_offsync_sub_state;
            }
            /* Set LODS to ON */
            operation_sm_params.lods_state = BDMF_TRUE ;
            p_operation_sm ( OPERATION_EVENT_TIMER_DS_SYNC_CHECK_EXPIRE, & operation_sm_params ) ;
            store_o_state(ACT_DBG_O17);
        }
    }

    /* TX is still Disabled - it'll become enable once we'll get Burst profile*/
    hsp_error = ag_drv_hsp_tx_cfg_frame_length_minus_1_set (g_hsp_db.tx_params.tx_frame_length - 1) ;
    if ( hsp_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure Tx frame length Minus 1 due to Driver error %d !", hsp_error ) ;
        return ( hsp_error ) ;
    }

    hsp_error = ag_drv_hsp_tx_cfg_func_en_set ( & ((hsp_tx_cfg_func_en) {.scrmblr_en    = g_hsp_db.tx_params.tx_scrambler_enable,
                                                                         .bip_en        = g_hsp_db.tx_params.tx_bip_enable,
                                                                         .fec_en        = BDMF_TRUE,
                                                                         .misc_trans_en = BDMF_FALSE,
                                                                         .misc_data_en  = BDMF_FALSE,
                                                                         .enc_en        = g_hsp_db.tx_params.tx_enc_enable,
                                                                         .upto_15       = BDMF_FALSE,
                                                                         .use_gnt_smaller_then_min_pyld_len 
                                                                                        = BDMF_FALSE,
                                                                         .s             = BDMF_FALSE }) );
    if ( hsp_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to configure tx_cfg_func_en  due to Driver error %d !", hsp_error ) ;
        return ( hsp_error ) ;
    }

    if ( xi_initial_state_disable == BDMF_FALSE )
    {
        sm_general_set_initial_state();
    }


    /* This is required in the beginning of the life before rx for 68850 */
    hsp_enable_transmitter(BDMF_TRUE);
    mdelay(1);
    /* RX becomes Enable */
    rx_gen_rcvrcfg.rx_enable = BDMF_TRUE ;
    hsp_error = ag_drv_hsp_rx_gen_rcvrcfg_set ( &rx_gen_rcvrcfg ) ;

    if ( hsp_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Driver error %d !", hsp_error ) ;
        return ( hsp_error ) ;
    }

    p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "hsp_link_activate() -- Exit\n" ) ;
 
    trxbus_mac_rail_request(wantop_bus_get(), 1);

    return ( PON_NO_ERROR ) ;
}

PON_ERROR_DTE  hsp_link_deactivate ( void )
{
    PON_ERROR_DTE            hsp_error ;
    hsp_rx_gen_rcvrcfg     rx_gen_rcvrcfg ;

    if ( g_software_state != HSP_SOFTWARE_STATE_INITIALIZED )
        return ( HSP_ERROR_SOFTWARE_NOT_INITIALIZED ) ;
    if ( g_hsp_db.link_params.operation_sm.link_state != LINK_STATE_ACTIVE )
        return ( HSP_ERROR_LINK_IS_NOT_ACTIVE ) ;

    /* Stop TO1 timer */
    bdmf_timer_stop ( & g_hsp_db.os_resources.to1_timer_id ) ;

    /* Stop TO2 timer */
    bdmf_timer_stop ( &  g_hsp_db.os_resources.to2_timer_id ) ;

    /* Stop TK4 timer */
    bdmf_timer_stop ( &  g_hsp_db.os_resources.tk4_timer_id ) ;

    /* Stop TK5 timer */
    bdmf_timer_stop ( & g_hsp_db.os_resources.tk5_timer_id ) ;

    bdmf_timer_stop ( &g_hsp_db.os_resources.dwell_timer_id ) ;

    bdmf_timer_stop ( &g_hsp_db.os_resources.ds_sync_check_timer_id ) ;

    bdmf_timer_stop ( &g_hsp_db.os_resources.sn_ploam_gen_timer_id) ;

    bdmf_timer_stop (&g_hsp_db.os_resources.toz_timer_id) ;

    bdmf_timer_stop (&g_hsp_db.os_resources.to3_timer_id) ;

    bdmf_timer_stop (&g_hsp_db.os_resources.to4_timer_id) ;

    bdmf_timer_stop (&g_hsp_db.os_resources.to5_timer_id) ;

#ifdef G989_3_AMD1
    g_hsp_db.os_resources.tcpi_timer_is_running = BDMF_FALSE;
    bdmf_timer_stop (&g_hsp_db.os_resources.tcpi_timer_id);
#endif

#ifdef SUPPORT_TO6
    bdmf_timer_stop (&g_hsp_db.os_resources.to6_timer_id);
#endif

    bdmf_timer_stop(&g_hsp_db.os_resources.ws_mon_timer_id);

    /* Disable interrupts */
    hsp_error = clear_interrupts () ;
    if ( hsp_error != PON_NO_ERROR )
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to disable rx and tx interrupts due to Driver error %d !", hsp_error ) ;
        return ( hsp_error ) ;

     }

    /* Clear ONU config : Alloc IDs , XGEM flows , TMUS look up table  */
    hsp_error =  clear_onu_config_5 ();
    if ( hsp_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to clear_onu_config due to Driver error %d !", hsp_error ) ;
        return ( hsp_error ) ;
    }


    /* Disable RX Module */
    hsp_error = ag_drv_hsp_rx_gen_rcvrcfg_get ( &rx_gen_rcvrcfg ) ;
    if ( hsp_error != PON_NO_ERROR )
    {
        /* Log */
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                "Unable to get rx configuration due to driver error %d !", hsp_error ) ;
        return( hsp_error ) ;
    }    
    hsp_error = ag_drv_hsp_rx_gen_rcvrcfg_get ( &rx_gen_rcvrcfg ) ;
    if ( hsp_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to get Rx config due to Driver error %d !", hsp_error ) ;
        return ( hsp_error ) ;
    }

    rx_gen_rcvrcfg.rx_enable = BDMF_FALSE ;
    hsp_error = ag_drv_hsp_rx_gen_rcvrcfg_set ( &rx_gen_rcvrcfg ) ;
    if ( hsp_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to disable Rx unit due to Driver error %d !", hsp_error ) ;
        return ( hsp_error ) ;
    }


    /* Report event "Link state transition" with state parameter */
    hsp_error = send_message_to_pon_task ( PON_EVENT_LINK_STATE_TRANSITION ,
                                               g_hsp_db.link_params.operation_sm.activation_state,
                                               OPERATION_STATE_O1 ) ;
    if ( hsp_error != PON_NO_ERROR )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to send user indication: error %d !", hsp_error ) ;
    }


    /* Activation state machine control */
    g_hsp_db.link_params.operation_sm.link_state = LINK_STATE_INACTIVE ;
    g_hsp_db.link_params.operation_sm.activation_state = OPERATION_STATE_O1 ;


    return ( PON_NO_ERROR ) ;
}
/**
 * @brief Generic wrapper to run list of methods with a same signature 
 * @param fn_list set of functions to be run
 * @param len length of set of functions
 * @param base_fn_name common generic name of functions in the set
 * @param ind if _NO_PAIR_SET_ is set, only function from 'ind' entry is executed, 
 *        otherwise functions from ind & ind + 1 entries are executed
 * @return PON_ERROR_DTE 
 */
PON_ERROR_DTE run_2_u32_prm_ag_drv_fn_list(ag_drv_2_u32_prm_hnd_t *fn_list, const uint32_t len, const char *base_fn_name, const uint32_t ind)
{
    uint32_t idx = ind;
    PON_ERROR_DTE rc = PON_NO_ERROR;

    if (((len > ind + 1) && fn_list[ind + 1].ag_drv_2_u32_prms_fn) || 
        ((_NO_PAIR_SET_ == len) && fn_list[ind].ag_drv_2_u32_prms_fn))
    {
        if ((PON_NO_ERROR == (rc = fn_list[ind].ag_drv_2_u32_prms_fn(fn_list[ind].param1, fn_list[ind].param2))))
        {
            if (_NO_PAIR_SET_ != len)
            {
                idx = ind + 1;
                rc = fn_list[ind + 1].ag_drv_2_u32_prms_fn(fn_list[ind + 1].param1, fn_list[ind + 1].param2);
            }
        }
    }
    else
    {
        rc = PON_ERROR_PARAMETER_OUT_OF_RANGE_ERROR;
    }

    if ((PON_NO_ERROR != rc) && (NULL != base_fn_name))
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "Failed to run %s%u. error %u.", base_fn_name, idx, rc);

    return rc;
}
/**
 * @brief Set preamble control parameters for specific PSBu segment designated by psbu_seg_id
 * @param profile 
 * @return PON_ERROR_DTE 
 */
PON_ERROR_DTE tx_profile_prmbl_ctrl_set(HSP_BURST_PROFILE_INFO* profile, uint32_t pseg_id)
{
    typedef int (*tx_ppcs_fp_t)(uint32_t, const hsp_tx_profile_prmbl_ctrl *);
    uint32_t profile_id = profile->profile_index;
    PON_ERROR_DTE rc = PON_ERROR_PARAMETER_OUT_OF_RANGE_ERROR;
    HSP_BURST_PROFILE_SEGMENT_INFO *seg = &profile->segments[pseg_id];

    if (4 > pseg_id)
        rc = (tx_ppcs_fp_t []){
             [0] = (tx_ppcs_fp_t)ag_drv_hsp_tx_profile_prmbl_ctrl_0_set,
             [1] = (tx_ppcs_fp_t)ag_drv_hsp_tx_profile_prmbl_ctrl_1_set,
             [2] = (tx_ppcs_fp_t)ag_drv_hsp_tx_profile_prmbl_ctrl_2_set,
             [3] = (tx_ppcs_fp_t)ag_drv_hsp_tx_profile_prmbl_ctrl_3_set}[pseg_id](profile_id, 
                                                                    &(hsp_tx_profile_prmbl_ctrl){
                                                                    .prmbl_type = seg->prmbl_type,
                                                                    .prmbl_align = 0,    /* Always 0 */
                                                                    .prmbl_pat_len = seg->preamble_len, /* Length in nibbles */
                                                                    .prmbl_pad_len = (16 * seg->preamble_repeat_counter - seg->preamble_len) % 16, /* exact multiple of 16 nibbles == no padding */
                                                                    .prmbl_prbs_type = seg->prbs_type,  /* 7 if customized (reset value) */
                                                                    .prmbl_dw_cnt = seg->preamble_repeat_counter});

    if (PON_NO_ERROR != rc)
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id,
          "Unable to set ag_drv_hsp_tx_profile_prmbl_ctrl_%u_set. error %d.", pseg_id, rc);
    return rc;
}
/**
 * @brief 
 * @param byte_array 
 * @param swap_msb_lsb 
 * @param msb 
 * @param lsb 
 */
void byte_array_2_words(uint8_t *byte_array, bdmf_boolean swap_msb_lsb, uint32_t *msb, uint32_t *lsb)
{
   if (BDMF_FALSE == swap_msb_lsb)
   {
       bytes_to_word (byte_array, msb);
       bytes_to_word (byte_array + 4, lsb);
   }
   else
   {
       bytes_to_word (byte_array, lsb);
       bytes_to_word (byte_array + 4, msb);
   }
}

static PON_ERROR_DTE hsp_rx_set_bw_recording_cfg(bdmf_boolean rcd_stop_mode,
    HSP_BW_RECORD_MODE rcd_mode, uint16_t specific_alloc, 
    bdmf_boolean rcd_enable) 
{
    int drv_error;

    if (!HSP_BW_RECORD_MODE_IN_RANGE(rcd_mode))
        return BDMF_ERR_RANGE;

    if (rcd_enable)
    {
        /*    
        *   Clear BW recorder status bits
        */
        drv_error = ag_drv_hsp_rx_recording_en_set(BDMF_FALSE, BDMF_FALSE, BDMF_FALSE, BDMF_TRUE);
        if (drv_error != PON_NO_ERROR)
        {
            return drv_error;
        }

        drv_error = ag_drv_hsp_rx_recording_en_set(BDMF_FALSE, BDMF_FALSE, BDMF_FALSE, BDMF_FALSE);
        if (drv_error != PON_NO_ERROR)
        {
            return drv_error;
        }

        drv_error = ag_drv_hsp_rx_recording_cfg_set(rcd_stop_mode, rcd_mode, specific_alloc) ;
        if (drv_error != PON_NO_ERROR)
        {
            return drv_error;
        }
    }

    /*
     *   Now start/stop recording
     */
    drv_error = ag_drv_hsp_rx_recording_en_set(rcd_enable, BDMF_FALSE, BDMF_FALSE, BDMF_FALSE);
    if (drv_error != PON_NO_ERROR)
    {
        return drv_error;
    }

    return PON_NO_ERROR;
}

PON_ERROR_DTE hsp_start_bw_recording(bdmf_boolean record_stop,
    uint32_t record_type, uint32_t alloc_id)
{
    int stack_error;

    /* Check GPON stack state */
    if (g_software_state != HSP_SOFTWARE_STATE_INITIALIZED)
    {
        return HSP_ERROR_SOFTWARE_NOT_INITIALIZED;
    }

    stack_error = hsp_rx_set_bw_recording_cfg(record_stop, 
         record_type, alloc_id, BDMF_TRUE);

    return stack_error;
}

PON_ERROR_DTE hsp_stop_bw_recording(void)
{
    PON_ERROR_DTE stack_error;

    /* Check GPON stack state */
    if (g_software_state != HSP_SOFTWARE_STATE_INITIALIZED)
    {
        return HSP_ERROR_SOFTWARE_NOT_INITIALIZED;
    }

    stack_error = hsp_rx_set_bw_recording_cfg(0, 0, 0, BDMF_FALSE);

    return stack_error;
}

PON_ERROR_DTE hsp_get_bw_recording_data(HSP_ACCESS *accssess_array,
    uint32_t *const number_of_access_read, size_t len)
{
    PON_ERROR_DTE drv_error;
    hsp_rx_recording_status rec_stat = {0};
    uint32_t read_index;
    uint16_t starttime; 
    uint16_t allocid;
    hsp_rx_bwrcd_mem_mem_lsb mem_lsb;

    /* Check GPON stack state */
    if (g_software_state != HSP_SOFTWARE_STATE_INITIALIZED)
    {
        return HSP_ERROR_SOFTWARE_NOT_INITIALIZED;
    }

    drv_error = ag_drv_hsp_rx_recording_status_get(&rec_stat);
    if (drv_error != PON_NO_ERROR)
    {
        return drv_error;
    }
    if (rec_stat.oom)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
            "There was not enough space in the memory for entire map\n");
        return BDMF_ERR_NOMEM;
    }

    if (rec_stat.empty)
    {
        return PON_NO_ERROR;
    }

    if (rec_stat.done)
    {
        for (read_index = 0; read_index <= MIN(rec_stat.last_ptr, len - 1); read_index++)
        {
            drv_error = ag_drv_hsp_rx_bwrcd_mem_mem_msb_get(read_index, 
                &starttime, &allocid);
            if (drv_error != PON_NO_ERROR) 
            { 
                p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
                   "Failed to read rcd data read index=%d MSB register due to driver error %d\n", 
                   read_index, drv_error);
                return drv_error;
            }

            drv_error = ag_drv_hsp_rx_bwrcd_mem_mem_lsb_get(read_index, &mem_lsb);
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
/*   hsp_read_bw_record                                                       */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*   HSP Rx - Read BW recording data                                          */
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
PON_ERROR_DTE hsp_read_bw_record(PON_ACCESS *record_data,
    int *const access_read_num, size_t len)
{
    record_data->access_type = _PAT_HSP;
    return hsp_get_bw_recording_data(record_data->hsp_access, access_read_num, len);
}

/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   PON_ERROR_DTE  hsp_set_hlend_recording                                   */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*   HSP Rx - start/stop HLEND recording                                      */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*   Capture HLEND                                                            */
/*                                                                            */
/* Input:                                                                     */
/*                                                                            */
/*              enable -- start/stop                                          */
/*                                                                            */
/* Output:                                                                    */
/*                                                                            */
/*              N/A                                                           */
/*                                                                            */
/******************************************************************************/
PON_ERROR_DTE  hsp_set_hlend_recording(bdmf_boolean enable)
{
    int drv_error;

    /* Check stack state */
    if (g_software_state != HSP_SOFTWARE_STATE_INITIALIZED)
    {
        return HSP_ERROR_SOFTWARE_NOT_INITIALIZED;
    }

    /*
     *  Clear status  
     */
    drv_error = ag_drv_hsp_rx_recording_en_set(BDMF_FALSE, BDMF_FALSE, BDMF_FALSE, BDMF_TRUE);
    if (drv_error != PON_NO_ERROR)
    {
        return drv_error;
    }

    drv_error = ag_drv_hsp_rx_recording_en_set(BDMF_FALSE, BDMF_FALSE, BDMF_FALSE, BDMF_FALSE);
    if (drv_error != PON_NO_ERROR)
    {
        return drv_error;
    }

    /*
     *  Enable/disable HLEND recording   
     */
    drv_error = ag_drv_hsp_rx_recording_en_set(BDMF_FALSE, BDMF_FALSE, enable, BDMF_FALSE);
    if (drv_error != PON_NO_ERROR)
    {
        return drv_error;
    }

    return PON_NO_ERROR;

}

/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   hsp_get_hlend_recording_data                                             */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*   HSP Rx - Read HLEND recording data                                       */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*   Returns the recorded data and number of accesses recorded.               */
/*                                                                            */
/* Input:                                                                     */
/*                                                                            */
/*   xi_hlend_header - Array storing the recorded data                        */
/*                                                                            */
/*   number_of_access_read - Number of accesses in recorded data (1-32)       */
/*                                                                            */
/* Output:                                                                    */
/*                                                                            */
/*   PON_ERROR_DTE - Success or error returned code                           */
/*   PON_NO_ERROR - No errors or faults                                       */
/*   PON_GENERAL_ERROR - General error                                        */
/*                                                                            */
/******************************************************************************/
PON_ERROR_DTE hsp_get_hlend_recording_data(HSP_HLEND_HEADER *xi_hlend_header,
    uint32_t *const number_of_access_read, size_t len)
{
    PON_ERROR_DTE drv_error;
    hsp_rx_recording_status rec_stat = {0};
    uint16_t sfc;
    uint8_t ploam_num;
    uint16_t bw_map_len;
    uint32_t read_index;

    /* Check GPON stack state */
    if (g_software_state != HSP_SOFTWARE_STATE_INITIALIZED)
    {
        return HSP_ERROR_SOFTWARE_NOT_INITIALIZED;
    }

    drv_error = ag_drv_hsp_rx_recording_status_get(&rec_stat);
    if (drv_error != PON_NO_ERROR)
    {
        return drv_error;
    }
    if (rec_stat.oom)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
            "There was not enough space in the memory for entire HLEND\n");
        return BDMF_ERR_NOMEM;
    }

    if (rec_stat.empty)
    {
        return PON_NO_ERROR;
    }

    if (rec_stat.hlend_done)
    {

        for (read_index = 0; read_index <= MIN(rec_stat.hlend_last_ptr, len - 1); read_index++)
        {
            drv_error = ag_drv_hsp_rx_hlendrcd_header_get(read_index, 
                &bw_map_len, &ploam_num, &sfc);
            if (drv_error != PON_NO_ERROR) 
            { 
                p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
                   "Failed to read HLEND data read index=%d  due to driver error %d\n", 
                   read_index, drv_error);
                return drv_error;
            }
            
            xi_hlend_header[read_index].bw_map_len = bw_map_len; 
            xi_hlend_header[read_index].ploam_num   = ploam_num;
            xi_hlend_header[read_index].sfc_lc      = sfc;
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
/*   hsp_get_rogue_onu_detection_params                                  */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*   HSP Tx - Get Rogue ONU Detection Parameters                     */
/*                                                                            */
/******************************************************************************/
PON_ERROR_DTE hsp_get_rogue_onu_detection_params(PON_TX_ROGUE_ONU_PARAMETERS *rogue_onu_params)
{
    PON_ERROR_DTE drv_error;

    drv_error =  ag_drv_hsp_tx_cfg_rogue_onu_ctrl_get(&rogue_onu_params->rogue_onu_level_clear, 
       &rogue_onu_params->rogue_onu_diff_clear, &rogue_onu_params->source_select) ;
    if (drv_error != PON_NO_ERROR) 
    { 
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
           "Failed to read rogue ONU parameters due to driver error %d\n", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }
    
    drv_error = ag_drv_hsp_tx_cfg_rogue_level_time_get(
        &rogue_onu_params->rogue_onu_level_threshold);        
    if (drv_error != PON_NO_ERROR) 
    { 
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
           "Failed to read rogue ONU level time due to driver error %d\n", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }
    
    drv_error = ag_drv_hsp_tx_cfg_rogue_diff_time_get(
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
/*   hsp_set_rogue_onu_detection_params                                     */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*   HSP Tx - Set Rogue ONU Detection Parameters                     */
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
PON_ERROR_DTE hsp_set_rogue_onu_detection_params(const PON_TX_ROGUE_ONU_PARAMETERS *rogue_onu_parameters)
{
    PON_ERROR_DTE drv_error;

    /* Check the stack state */
    if ( g_software_state != HSP_SOFTWARE_STATE_INITIALIZED )
    {
        return PON_ERROR_INVALID_STATE;
    }

    /*Set the rogue onu parameters*/

    drv_error = ag_drv_hsp_tx_cfg_rogue_onu_ctrl_set(rogue_onu_parameters->rogue_onu_level_clear, 
        rogue_onu_parameters->rogue_onu_diff_clear, rogue_onu_parameters->source_select);
    if (drv_error != PON_NO_ERROR) 
    { 
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
           "Failed to configure rogue detect parameters due to driver error %d\n", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    drv_error =  ag_drv_hsp_tx_cfg_rogue_level_time_set(
       rogue_onu_parameters->rogue_onu_level_threshold);
    if (drv_error != PON_NO_ERROR) 
    { 
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
           "Failed to configure rogue detect parameters (level time) due to driver error %d\n", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    drv_error = ag_drv_hsp_tx_cfg_rogue_diff_time_set(
        rogue_onu_parameters->rogue_onu_diff_threshold);
    if (drv_error != PON_NO_ERROR) 
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, 
           "Failed to configure rogue detect parameters (diff time) due to driver error %d\n", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    /* Save to database */
    g_hsp_db.rogue_onu_detection_parameters.source_indication = rogue_onu_parameters->source_select ;
    g_hsp_db.rogue_onu_detection_parameters.rogue_onu_level_threshold = rogue_onu_parameters->rogue_onu_level_threshold ;
    g_hsp_db.rogue_onu_detection_parameters.rogue_onu_diff_threshold  = rogue_onu_parameters->rogue_onu_diff_threshold ;

    return PON_NO_ERROR;

}

PON_ERROR_DTE _hsp_link_activate(bdmf_boolean xi_initial_state_disable)
{
    PON_ERROR_DTE hsp_error = PON_NO_ERROR ;

    hsp_error = hsp_link_activate(xi_initial_state_disable);
    if (PON_NO_ERROR != hsp_error)
    {
        return PON_GENERAL_ERROR ;
    }

    return PON_NO_ERROR;
}

PON_ERROR_DTE _hsp_link_deactivate(void)
{
    PON_ERROR_DTE hsp_error = PON_NO_ERROR;

    hsp_error = hsp_link_deactivate();
    if (PON_NO_ERROR != hsp_error)
    {
        return PON_GENERAL_ERROR;
    }

    return PON_NO_ERROR;
}

PON_ERROR_DTE hsp_configure_onu_serial_number(PON_SERIAL_NUMBER_DTE sn)
{
    /* Link already activated? */
    if (g_hsp_db.link_params.operation_sm.link_state == LINK_STATE_ACTIVE)
    {
        return PON_ERROR_INVALID_STATE;
    }

    p_log(ge_onu_logger.sections.stack.debug.general_id, 
        "Configured serial number %x %x %x %x %x %x %x %x\n", 
        sn.vendor_code[0], sn.vendor_code[1], sn.vendor_code[2], 
        sn.vendor_code[3], sn.serial_number[0], sn.serial_number[1],
        sn.serial_number[2], sn.serial_number[3]);

    memcpy(g_hsp_db.onu_params.sn.serial_number, &sn, sizeof(HSP_SERIAL_NUMBER));

    return PON_NO_ERROR;
}

PON_ERROR_DTE hsp_configure_onu_password(PON_PASSWORD_DTE  xi_onu_password)
{
    uint32_t i;

    /* Link already activated? */
    if (g_hsp_db.link_params.operation_sm.link_state == LINK_STATE_ACTIVE)
    {
        return (PON_ERROR_INVALID_STATE);
    }

    /* Copy password */
    for (i = 0; i < PON_PASSWORD_FIELD_SIZE; i++)
    {
        g_hsp_db.onu_params.reg_id.reg_id[i] = xi_onu_password.password[i];
    }

#ifdef AKIVAS_DBG
    /* In bringup configuration OLT (Maple) expects all-zero Registration ID */
    for (i = 0; i < PON_PASSWORD_FIELD_SIZE; i++)
    {
        g_hsp_db.onu_params.reg_id.reg_id[i] = 0;
    }

#endif
    return PON_NO_ERROR;
}

PON_ERROR_DTE hsp_set_gem_block_size(PON_GEM_BLOCK_SIZE_DTE xi_gem_block_size)
{
    return PON_NO_ERROR;
}

PON_ERROR_DTE hsp_dba_sr_process_initialize(uint32_t xi_sr_reporting_block,
    uint32_t xi_update_interval)
{
    return PON_NO_ERROR;
}

PON_ERROR_DTE hsp_dba_sr_process_terminate(void)
{
    return PON_NO_ERROR;
}

PON_ERROR_DTE hsp_configure_link_params ( rdpa_gpon_link_cfg_t * const xi_link_default_configuration )
{
    if ( g_software_state != HSP_SOFTWARE_STATE_INITIALIZED )
    {
        return PON_ERROR_INVALID_STATE;
    }

    g_hsp_db.rx_params.rx_din_polarity = xi_link_default_configuration->rx_din_polarity;
    g_hsp_db.tx_params.tx_pls_enable = xi_link_default_configuration->transceiver_power_calibration_mode;
    g_hsp_db.tx_params.tx_data_out_polarity = xi_link_default_configuration->tx_data_polarity;

    g_hsp_db.physic_params.transceiver_dv_hold_pattern = xi_link_default_configuration->transceiver_dv_hold_pattern ;
    g_hsp_db.physic_params.transceiver_dv_polarity = xi_link_default_configuration->transceiver_dv_polarity ;
    g_hsp_db.physic_params.transceiver_dv_setup_pattern = xi_link_default_configuration->transceiver_dv_setup_pattern ;
    g_hsp_db.physic_params.min_response_time = xi_link_default_configuration->min_response_time ;
    g_hsp_db.physic_params.num_of_psyncs_for_lof_assertion = xi_link_default_configuration->number_of_psyncs_for_lof_assertion ;
    g_hsp_db.physic_params.num_of_psyncs_for_lof_clear = xi_link_default_configuration->number_of_psyncs_for_lof_clear ;

    g_hsp_db.onu_params.ber_interval = xi_link_default_configuration->ber_interval ;
    g_hsp_db.onu_params.to1_timer_timeout = xi_link_default_configuration->to1_timeout ;
    g_hsp_db.onu_params.to2_timer_timeout = xi_link_default_configuration->to2_timeout ;
#ifdef SUPPORT_TO6
    g_hsp_db.onu_params.to6_timer_timeout = xi_link_default_configuration->to6_timeout ;
#endif
    g_hsp_db.onu_params.dwell_timer_timeout = xi_link_default_configuration->dwell_timer_timeout ;
    g_hsp_db.onu_params.ber_threshold_for_sd_assertion = xi_link_default_configuration->ber_threshold_for_sd_assertion ;
    g_hsp_db.onu_params.ber_threshold_for_sf_assertion = xi_link_default_configuration->ber_threshold_for_sf_assertion ;

    return ( PON_NO_ERROR ) ;
}

PON_ERROR_DTE hsp_control_port_id_filter(PON_FLOW_ID_DTE xi_flow_id, bool xi_filter_status)
{
    PON_ERROR_DTE gpon_error ;

    gpon_error = hsp_control_xgem_flow(xi_flow_id ,(bdmf_boolean) xi_filter_status);

    return PON_NO_ERROR;
}

PON_ERROR_DTE hsp_modify_encryption_port_id_filter(PON_FLOW_ID_DTE xi_flow_id, bool xi_encryption_mode)
{
    p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Configuration of DS encryption not configurable in XGPON\n");
    return PON_GENERAL_ERROR;
}

PON_ERROR_DTE hsp_configure_port_id_filter(PON_FLOW_ID_DTE xi_flow_id, PON_PORT_ID_DTE xi_port_id_filter, PON_PORT_ID_DTE xi_port_id_mask,
                                             int xi_encryption_mode, PON_FLOW_TYPE_DTE xi_flow_type, PON_FLOW_PRIORITY_DTE xi_flow_priority, bool crcEnable)
{
    PON_ERROR_DTE hsp_error = PON_NO_ERROR ;

    if ( g_software_state != HSP_SOFTWARE_STATE_INITIALIZED )
    {
        return PON_ERROR_INVALID_STATE;
    }

    hsp_error = hsp_config_xgem_flow(xi_flow_id, xi_port_id_filter, xi_flow_priority, (HSP_ENCRYPTION_RING)xi_encryption_mode, (bdmf_boolean)crcEnable);
    if ( PON_NO_ERROR != hsp_error )
        return PON_GENERAL_ERROR ;

    return ( PON_NO_ERROR ) ;
}

PON_ERROR_DTE hsp_configure_tcont(PON_TCONT_ID_DTE xi_tcont_queue_id, PON_ALLOC_ID_DTE xi_alloc_id)
{
    PON_ERROR_DTE hsp_error = PON_NO_ERROR ;

    if ( g_software_state != HSP_SOFTWARE_STATE_INITIALIZED )
    {
        return PON_ERROR_INVALID_STATE;
    }

    hsp_error = hsp_assign_tcont(xi_tcont_queue_id, xi_alloc_id);

    if ( PON_NO_ERROR != hsp_error )
        return PON_GENERAL_ERROR ;

    return PON_NO_ERROR;
}

PON_ERROR_DTE _hsp_remove_tcont ( PON_TCONT_ID_DTE  xi_tcont_id )
{
    PON_ERROR_DTE hsp_error = PON_NO_ERROR ;

    if ( g_software_state != HSP_SOFTWARE_STATE_INITIALIZED )
    {
        return PON_ERROR_INVALID_STATE;
    }

    hsp_error = hsp_remove_tcont(xi_tcont_id);

    if ( PON_NO_ERROR != hsp_error )
        return PON_GENERAL_ERROR ;

    return PON_NO_ERROR;
}

PON_ERROR_DTE _hsp_link_reset ( void )
{
    PON_ERROR_DTE hsp_error = PON_NO_ERROR ;

    if ( g_software_state != HSP_SOFTWARE_STATE_INITIALIZED )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                "%s: state guard failed, g_software_state=%d (expected %d)",
                __func__, g_software_state, HSP_SOFTWARE_STATE_INITIALIZED);
        return PON_ERROR_INVALID_STATE;
    }

    p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "%s: calling hsp_link_reset()", __func__);
    hsp_error = hsp_link_reset();

    if ( PON_NO_ERROR != hsp_error )
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                "%s: hsp_link_reset() failed with error %d", __func__, hsp_error);
        return PON_GENERAL_ERROR ;
    }

    p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "%s: hsp_link_reset() succeeded", __func__);
    return PON_NO_ERROR;
}

PON_ERROR_DTE hsp_mask_rx_pon_interrupts ( void )
{
    PON_ERROR_DTE hsp_error = PON_NO_ERROR ;

    if ( g_software_state != HSP_SOFTWARE_STATE_INITIALIZED )
    {
        return PON_ERROR_INVALID_STATE;
    }

    hsp_error = disable_interrupts(true, false);

    if ( PON_NO_ERROR != hsp_error )
        return PON_GENERAL_ERROR ;

    return PON_NO_ERROR;
}

PON_ERROR_DTE hsp_mask_tx_pon_interrupts ( void )
{
    PON_ERROR_DTE hsp_error = PON_NO_ERROR ;

    if ( g_software_state != HSP_SOFTWARE_STATE_INITIALIZED )
    {
        return PON_ERROR_INVALID_STATE;
    }

    hsp_error = disable_interrupts(false, true);

    if ( PON_NO_ERROR != hsp_error )
        return PON_GENERAL_ERROR ;

    return PON_NO_ERROR;
}

PON_ERROR_DTE hsp_unmask_tx_pon_interrupts ( void )
{
    PON_ERROR_DTE hsp_error = PON_NO_ERROR ;

    if ( g_software_state != HSP_SOFTWARE_STATE_INITIALIZED )
    {
        return PON_ERROR_INVALID_STATE;
    }

    hsp_error = hsp_enable_interrupts(false, true);

    if ( PON_NO_ERROR != hsp_error )
        return PON_GENERAL_ERROR ;

    return PON_NO_ERROR;
}

PON_ERROR_DTE hsp_unmask_rx_pon_interrupts ( void )
{
    PON_ERROR_DTE hsp_error = PON_NO_ERROR ;

    if ( g_software_state != HSP_SOFTWARE_STATE_INITIALIZED )
    {
        return PON_ERROR_INVALID_STATE;
    }

    hsp_error = hsp_enable_interrupts(true, false);

    if ( PON_NO_ERROR != hsp_error )
        return PON_GENERAL_ERROR ;

    return PON_NO_ERROR;
}

PON_ERROR_DTE hsp_tx_set_tcont_to_counter_group_association(uint8_t tcont0, uint8_t tcont1, uint8_t tcont2, uint8_t tcont3)
{
    PON_ERROR_DTE hsp_error = PON_NO_ERROR ;

    hsp_error = ag_drv_hsp_tx_cfg_tcont_to_cnt_grp_map_set(tcont0, tcont1, tcont2, tcont3);
    if (PON_NO_ERROR != hsp_error)
    {
        return PON_ERROR_DRIVER_ERROR;
    }

    return PON_NO_ERROR;
}

PON_ERROR_DTE hsp_tx_set_flush_valid_bit(uint8_t tcont_id, bdmf_boolean flush_enable, bdmf_boolean flush_immediate)
{
    PON_ERROR_DTE drv_error;
    uint32_t   dbr_flush_mask;

    int high_tcont_indx = 0;

    /*
     *     Set T-CONT flush
     */
    drv_error = ag_drv_hsp_tx_cfg_tcont_flush_set(tcont_id, flush_enable, flush_immediate);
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
        HSP_READ_32(HSP_TX_DBR_FLSH_31_0, dbr_flush_mask);
        if (flush_enable)
        {
            dbr_flush_mask |= (1 << tcont_id);
        }
        else
        {
            dbr_flush_mask &= ~(1 << tcont_id);
        }
        HSP_WRITE_32(HSP_TX_DBR_FLSH_31_0, dbr_flush_mask);
    }
    else
    {
        HSP_READ_32(HSP_TX_DBR_FLSH_39_32, dbr_flush_mask);
        high_tcont_indx = tcont_id - 32;
        if (flush_enable)
        {
            dbr_flush_mask |= (1 << high_tcont_indx);
        }
        else
        {
            dbr_flush_mask &= ~(1 << high_tcont_indx);
        }
        HSP_WRITE_32(HSP_TX_DBR_FLSH_39_32, dbr_flush_mask);
    }

    return drv_error;
}

PON_ERROR_DTE hsp_tx_generate_misc_transmit(uint8_t prodc[16], uint8_t prcl,
    uint8_t brc, uint8_t prl, uint16_t msstart, uint16_t msstop, bdmf_boolean enable)
{
    int drv_error;
    PON_ERROR_DTE rc;

    hsp_tx_cfg_func_en tx_status = {};
    hsp_tx_profile_profile_ctrl profile_ctrl = {};
    uint32_t msb_preamble;
    uint32_t lsb_preamble;
    uint32_t alloc_cfg1;
    uint32_t start_size;


    static hsp_tx_cfg_func_en def_tx_status;
    static uint8_t def_speed;
    static uint8_t def_standard;
    static uint8_t def_txen;
    static uint32_t def_start_size;
    static hsp_tx_profile_profile_ctrl def_profile_ctrl;
    static uint32_t def_preamble0_value;
    static uint32_t def_preamble1_value;
    static uint32_t def_alloc_cfg1;

    drv_error = ag_drv_hsp_tx_profile_profile_ctrl_get(0, &profile_ctrl);
    if (drv_error > 0)
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to read hsp_tx_profile_profile_ctrl. error %d.", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    if (profile_ctrl.prof_en == 1)
    {
        profile_ctrl.prof_en = 0;

        drv_error = ag_drv_hsp_tx_profile_profile_ctrl_set(0, &profile_ctrl);
        if (drv_error > 0)
        {
            p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
                "Unable to set hsp_tx_profile_profile_ctrl. error %d.", drv_error);
            return PON_ERROR_DRIVER_ERROR;
        }

        profile_ctrl.prof_en = 1;
    }

    if (enable)
    {
        drv_error = ag_drv_hsp_tx_cfg_onu_tx_en_get(&def_txen, &def_standard, &def_speed);
        if (drv_error > 0)
        {
            p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
                "Unable to read hsp_tx_cfg_onu_tx_en. error %d.", drv_error);
            return PON_ERROR_DRIVER_ERROR;
        }

        drv_error = ag_drv_hsp_tx_cfg_func_en_get(&def_tx_status);
        if (drv_error > 0)
        {
            p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
                "Unable to read hsp_tx_cfg_func_en. error %d.", drv_error);
            return PON_ERROR_DRIVER_ERROR;
        }

        def_tx_status.upto_15 &= 0x1;

        HSP_READ_32(HSP_TX_MISC_ALLOC_CFG_0, def_start_size);
        HSP_READ_32(HSP_TX_MISC_ALLOC_CFG_1, def_alloc_cfg1);

        drv_error = ag_drv_hsp_tx_profile_preamble_0_get(0, &def_preamble0_value);
        if (drv_error > 0)
        {
            p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
                "Unable to read hsp_tx_profile_preamble_0. error %d.", drv_error);
            return PON_ERROR_DRIVER_ERROR;
        }

        drv_error = ag_drv_hsp_tx_profile_preamble_1_get(0, &def_preamble1_value);
        if (drv_error > 0)
        {
            p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
                "Unable to read hsp_tx_profile_preamble_1. error %d.", drv_error);
            return PON_ERROR_DRIVER_ERROR;
        }

        memcpy(&def_profile_ctrl, &profile_ctrl, sizeof(hsp_tx_profile_profile_ctrl));

        tx_status.misc_trans_en = 1;
        tx_status.scrmblr_en = 1;

        profile_ctrl.preamble_len = prcl;
        profile_ctrl.preamble_total_len = prcl * brc;
        profile_ctrl.prof_en = 1;

        if (BDMF_FALSE == g_hsp_db.debug_params.swap_preamble_msb_lsb)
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

static PON_ERROR_DTE misc_cfg(uint32_t def_preamble0_value, uint32_t def_preamble1_value, hsp_tx_profile_profile_ctrl *profile_ctrl, uint32_t alloc_cfg1,
                                                          uint32_t start_size, hsp_tx_cfg_func_en *tx_status, uint8_t speed, uint8_t standard, uint8_t txen)
{
    int drv_error;
    uint32_t msb_preamble, lsb_preamble;

    drv_error = ag_drv_hsp_tx_cfg_onu_tx_en_set(0, standard, speed);
    if (drv_error > 0)
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to set hsp_tx_cfg_onu_tx_en. error %d.", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    HSP_WRITE_32(HSP_TX_MISC_ALLOC_CFG_0, start_size);//??
    HSP_WRITE_32(HSP_TX_MISC_ALLOC_CFG_1, alloc_cfg1);//??

    byte_array_2_words(g_hsp_db.link_params.burst_profiles.profiles[0].segments[0].preamble, g_hsp_db.debug_params.swap_preamble_msb_lsb, &msb_preamble, &lsb_preamble);
    if (0 < (drv_error = run_2_u32_prm_ag_drv_fn_list((ag_drv_2_u32_prm_hnd_t[]) {
                                [0] = {.ag_drv_2_u32_prms_fn = (ag_drv_fp_2_u32_pms_t)ag_drv_hsp_tx_profile_preamble_0_set, .param1 = 0, .param2 = msb_preamble},
                                [1] = {.ag_drv_2_u32_prms_fn = (ag_drv_fp_2_u32_pms_t)ag_drv_hsp_tx_profile_preamble_1_set, .param1 = 0, .param2 = lsb_preamble},
                                [2] = {.ag_drv_2_u32_prms_fn = (ag_drv_fp_2_u32_pms_t)ag_drv_hsp_tx_profile_preamble_2_set, .param1 = 0, .param2 = msb_preamble},
                                [3] = {.ag_drv_2_u32_prms_fn = (ag_drv_fp_2_u32_pms_t)ag_drv_hsp_tx_profile_preamble_3_set, .param1 = 0, .param2 = lsb_preamble},
                                [4] = {.ag_drv_2_u32_prms_fn = (ag_drv_fp_2_u32_pms_t)ag_drv_hsp_tx_profile_preamble_4_set, .param1 = 0, .param2 = msb_preamble},
                                [5] = {.ag_drv_2_u32_prms_fn = (ag_drv_fp_2_u32_pms_t)ag_drv_hsp_tx_profile_preamble_5_set, .param1 = 0, .param2 = lsb_preamble},
                                [6] = {.ag_drv_2_u32_prms_fn = (ag_drv_fp_2_u32_pms_t)ag_drv_hsp_tx_profile_preamble_6_set, .param1 = 0, .param2 = msb_preamble},
                                [7] = {.ag_drv_2_u32_prms_fn = (ag_drv_fp_2_u32_pms_t)ag_drv_hsp_tx_profile_preamble_7_set, .param1 = 0, .param2 = lsb_preamble},
                                [8] = {0}, /*End Sentinel*/ }, 8, 
                                "ag_drv_hsp_tx_profile_preamble_", 0)))
        return PON_ERROR_DRIVER_ERROR;
    
    drv_error = ag_drv_hsp_tx_cfg_func_en_set(tx_status);
    if (drv_error > 0)
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to set hsp_tx_cfg_func_en. error %d.", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }
    if ((profile_ctrl->delimiter_len == 0) && (txen == 1))
    {
        uint32_t msb_delimiter, lsb_delimiter;

        profile_ctrl->delimiter_len = 8;
        byte_array_2_words(g_hsp_db.link_params.burst_profiles.profiles[0].segments[0].delimiter, g_hsp_db.debug_params.swap_delimiter_msb_lsb, &msb_delimiter, &lsb_delimiter);
        if (0 < (drv_error = run_2_u32_prm_ag_drv_fn_list((ag_drv_2_u32_prm_hnd_t[]) {
                                [0] = {.ag_drv_2_u32_prms_fn = (ag_drv_fp_2_u32_pms_t)ag_drv_hsp_tx_profile_delimiter_0_set, .param1 = 0, .param2 = msb_delimiter},
                                [1] = {.ag_drv_2_u32_prms_fn = (ag_drv_fp_2_u32_pms_t)ag_drv_hsp_tx_profile_delimiter_1_set, .param1 = 0, .param2 = lsb_delimiter},
                                [2] = {.ag_drv_2_u32_prms_fn = (ag_drv_fp_2_u32_pms_t)ag_drv_hsp_tx_profile_delimiter_2_set, .param1 = 0, .param2 = msb_delimiter},
                                [3] = {.ag_drv_2_u32_prms_fn = (ag_drv_fp_2_u32_pms_t)ag_drv_hsp_tx_profile_delimiter_3_set, .param1 = 0, .param2 = lsb_delimiter},
                                [4] = {.ag_drv_2_u32_prms_fn = (ag_drv_fp_2_u32_pms_t)ag_drv_hsp_tx_profile_delimiter_4_set, .param1 = 0, .param2 = msb_delimiter},
                                [5] = {.ag_drv_2_u32_prms_fn = (ag_drv_fp_2_u32_pms_t)ag_drv_hsp_tx_profile_delimiter_5_set, .param1 = 0, .param2 = lsb_delimiter},
                                [6] = {.ag_drv_2_u32_prms_fn = (ag_drv_fp_2_u32_pms_t)ag_drv_hsp_tx_profile_delimiter_6_set, .param1 = 0, .param2 = msb_delimiter},
                                [7] = {.ag_drv_2_u32_prms_fn = (ag_drv_fp_2_u32_pms_t)ag_drv_hsp_tx_profile_delimiter_7_set, .param1 = 0, .param2 = lsb_delimiter},
                                [8] = {0} /*End Sentinel*/ }, 8,
                                "ag_drv_hsp_tx_profile_delimiter_", 0)))
           return PON_ERROR_DRIVER_ERROR;
    }
    if (0 < (drv_error = run_2_u32_prm_ag_drv_fn_list((ag_drv_2_u32_prm_hnd_t[]) {
                                [0] = {.ag_drv_2_u32_prms_fn = (ag_drv_fp_2_u32_pms_t)ag_drv_hsp_tx_profile_delimiter_ctrl_0_set, .param1 = 0, .param2 = 0x0002},
                                [1] = {.ag_drv_2_u32_prms_fn = (ag_drv_fp_2_u32_pms_t)ag_drv_hsp_tx_profile_delimiter_ctrl_1_set, .param1 = 0, .param2 = 0x0002},
                                [2] = {.ag_drv_2_u32_prms_fn = (ag_drv_fp_2_u32_pms_t)ag_drv_hsp_tx_profile_delimiter_ctrl_2_set, .param1 = 0, .param2 = 0x0002},
                                [3] = {.ag_drv_2_u32_prms_fn = (ag_drv_fp_2_u32_pms_t)ag_drv_hsp_tx_profile_delimiter_ctrl_3_set, .param1 = 0, .param2 = 0x0002},
                                [4] = {0} /*End Sentinel*/ }, _NO_PAIR_SET_,
                                "ag_drv_hsp_tx_profile_preamble_", 0)))
    {
        return PON_ERROR_DRIVER_ERROR;
    }
    if (PON_NO_ERROR!= (drv_error = tx_profile_prmbl_ctrl_set(&g_hsp_db.link_params.burst_profiles.profiles[0], 0))) 
    {
        return drv_error;
    }

    drv_error = ag_drv_hsp_tx_profile_profile_ctrl_set(0, profile_ctrl);
    if (drv_error > 0)
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to set hsp_tx_profile_profile_ctrl. error %d.", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    drv_error = ag_drv_hsp_tx_cfg_onu_tx_en_set(txen, standard, speed);
    if (drv_error > 0)
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to set hsp_tx_cfg_onu_tx_en. error %d.", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    return PON_NO_ERROR;
}

PON_ERROR_DTE hsp_get_link_status(LINK_STATE_DTE * const xo_state,
    LINK_SUB_STATE_DTE * const xo_sub_state, LINK_OPERATION_STATES_DTE * const xo_operational_state)
{
    uint8_t  sub_state_string_offset = 0;


    if ( g_software_state != HSP_SOFTWARE_STATE_INITIALIZED )
    {
        return PON_ERROR_INVALID_STATE;
    }
    /*
     *   Sub-states of HSP state machine are reported via "sub_state" parameter
     *
     * Since original intention was to present unknown/standby/operational/stop
     * HSP state machine sub states are represented by values above rdpa_pon_oper_state_stop 
     * in rdpa_pon_sub_state enum - therefore offset is required
     */
    switch (g_hsp_db.link_params.operation_sm.activation_state)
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

    *xo_state = g_hsp_db.link_params.operation_sm.link_state ;
    *xo_sub_state = g_hsp_db.link_params.sub_sm_state + sub_state_string_offset ;
    *xo_operational_state = g_hsp_db.link_params.operation_sm.activation_state ;

    return PON_NO_ERROR;
}

PON_ERROR_DTE hsp_get_link_parameters ( rdpa_gpon_link_cfg_t * const xo_parameters )
{
    rdpa_gpon_link_cfg_t link_parameters ;

    if ( g_software_state != HSP_SOFTWARE_STATE_INITIALIZED )
    {
        return PON_ERROR_INVALID_STATE;
    }

    link_parameters.rx_din_polarity                    = g_hsp_db.rx_params.rx_din_polarity;
    link_parameters.transceiver_power_calibration_mode = g_hsp_db.tx_params.tx_pls_enable;
    link_parameters.tx_data_polarity                   = g_hsp_db.tx_params.tx_data_out_polarity;

    link_parameters.transceiver_dv_hold_pattern           = g_hsp_db.physic_params.transceiver_dv_hold_pattern;
    link_parameters.transceiver_dv_polarity               = g_hsp_db.physic_params.transceiver_dv_polarity;
    link_parameters.transceiver_dv_setup_pattern          = g_hsp_db.physic_params.transceiver_dv_setup_pattern;
    link_parameters.transceiver_power_calibration_pattern = 0; //g_hsp_db.physic_params. ;
    link_parameters.transceiver_power_calibration_size    = 0; //g_hsp_db.physic_params. ;
    link_parameters.min_response_time                     = g_hsp_db.physic_params.min_response_time;
    link_parameters.number_of_psyncs_for_lof_assertion    = g_hsp_db.physic_params.num_of_psyncs_for_lof_assertion;
    link_parameters.number_of_psyncs_for_lof_clear        = g_hsp_db.physic_params.num_of_psyncs_for_lof_clear;

    link_parameters.ber_interval                   = g_hsp_db.onu_params.ber_interval;
    link_parameters.to1_timeout                    = g_hsp_db.onu_params.to1_timer_timeout;
    link_parameters.to2_timeout                    = g_hsp_db.onu_params.to2_timer_timeout;
#ifdef SUPPORT_TO6
    link_parameters.to6_timeout                    = g_hsp_db.onu_params.to6_timer_timeout;
#endif
    link_parameters.dwell_timer_timeout            = g_hsp_db.onu_params.dwell_timer_timeout;
    link_parameters.ber_threshold_for_sd_assertion = g_hsp_db.onu_params.ber_threshold_for_sd_assertion;
    link_parameters.ber_threshold_for_sf_assertion = g_hsp_db.onu_params.ber_threshold_for_sf_assertion;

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

PON_ERROR_DTE hsp_get_burst_prof(rdpa_gpon_burst_prof_t * const xo_burst_prof, const int index)
{
    HSP_BURST_PROFILE_INFO *prof;
    const HSP_BURST_PROFILE_INFO *src;

    if (g_software_state != HSP_SOFTWARE_STATE_INITIALIZED)
        return PON_ERROR_INVALID_STATE;

    if (index > HSP_BURST_PROFILE_INDEX_HIGH)
        return PON_ERROR_PARAMETER_OUT_OF_RANGE_ERROR;

    src = &g_hsp_db.link_params.burst_profiles.profiles[index];

    if (!src->profile_enable)
        return PON_BURST_PROF_NOT_ENABLED_YET;

    prof = &g_hsp_db.link_params.burst_profiles.profiles[index];

    /* Zero the output first so fields not present in HSP_BURST_PROFILE_INFO
     * (fec_type, prmbl_align, prmbl_pad_len) are returned as 0 rather than
     * containing whatever garbage was on the caller's stack.
     */
    memset(xo_burst_prof, 0, sizeof(*xo_burst_prof));

    xo_burst_prof->profile_enable = prof->profile_enable;
    xo_burst_prof->profile_index = prof->profile_index;
    xo_burst_prof->profile_version = prof->profile_version;
    xo_burst_prof->fec_ind = prof->fec_ind;
    xo_burst_prof->n_psbu_seg = prof->n_psbu_seg;
    xo_burst_prof->psbu_seg_id = 0;
    xo_burst_prof->cross = prof->cross;
    xo_burst_prof->specific_line_rate = prof->specific_line_rate;
    memcpy(xo_burst_prof->pon_tag, prof->pon_tag, PON_TAG_SIZE);
    xo_burst_prof->downstream_pon_id = prof->downstream_pon_id;
    xo_burst_prof->onu_rssi_min = prof->onu_rssi_min;
    xo_burst_prof->onu_rssi_max = prof->onu_rssi_max;
    
    /* Using segment 0 as default for legacy queries */
    xo_burst_prof->delimiter_len = prof->segments[0].delimiter_len;
    memcpy(xo_burst_prof->delimiter, prof->segments[0].delimiter, DELIMITER_MAX_LENGTH);
    xo_burst_prof->preamble_len = prof->segments[0].preamble_len;
    xo_burst_prof->prmbl_type = prof->segments[0].prmbl_type;
    xo_burst_prof->prbs_type = prof->segments[0].prbs_type;
    xo_burst_prof->preamble_seed = prof->segments[0].preamble_seed;
    xo_burst_prof->preamble_repeat_counter = prof->segments[0].preamble_repeat_counter;
    memcpy(xo_burst_prof->preamble, prof->segments[0].preamble, PREAMBLE_MAX_LENGTH);

    reverse_8bytes(xo_burst_prof->preamble); /* wire order → display order */
    reverse_8bytes(xo_burst_prof->pon_tag);  /* wire order → display order */

    return PON_NO_ERROR;
}

PON_ERROR_DTE hsp_get_fec_from_burst_profile(uint8_t *fec_ind, int size)
{
    PON_ERROR_DTE rc;
    rdpa_gpon_burst_prof_t burst_prof;
    int i;

    if ( fec_ind == NULL )
    {
        return PON_ERROR_INVALID_PARAMETER;
    }

    for ( i = 0; i < MIN(size, (HSP_BURST_PROFILE_INDEX_HIGH + 1)); i++ )
    {
        rc = hsp_get_burst_prof (&burst_prof, i);
        if ( rc != PON_NO_ERROR )
        {
            break;
        }
        fec_ind[i] = burst_prof.fec_ind;
    }

    return rc;
}

PON_ERROR_DTE hsp_get_onu_id ( uint16_t * const xo_onu_id )
{
    if ( g_software_state != HSP_SOFTWARE_STATE_INITIALIZED )
    {
        return PON_ERROR_INVALID_STATE;
    }

    *xo_onu_id = g_hsp_db.onu_params.onu_id;

    return ( PON_NO_ERROR ) ;
}

PON_ERROR_DTE hsp_get_overhead_and_length(PON_TX_OVERHEAD_DTE  * const xo_pon_overhead, uint8_t * const xo_pon_overhead_length,
                                             uint8_t * const xo_pon_overhead_repetition_length, uint8_t * const xo_pon_overhead_repetition)
{

    if (g_software_state != HSP_SOFTWARE_STATE_INITIALIZED)
    {
        return PON_ERROR_INVALID_STATE;
    }

    return PON_NO_ERROR;
}

PON_ERROR_DTE hsp_get_transceiver_power_level(uint8_t * const xo_transceiver_power_level)
{
    if (g_software_state != HSP_SOFTWARE_STATE_INITIALIZED)
    {
        return PON_ERROR_INVALID_STATE;
    }

    /* Current power-level of the optical transceiver */
    /* No support in DB */
    *xo_transceiver_power_level = 0; //g_hsp_db.onu_params.

    return ( PON_NO_ERROR ) ;
}

PON_ERROR_DTE hsp_get_equalization_delay (uint32_t* const xo_equalization_delay)
{
    if (g_software_state != HSP_SOFTWARE_STATE_INITIALIZED)
    {
        return PON_ERROR_INVALID_STATE;
    }

    *xo_equalization_delay = g_hsp_db.physic_params.eqd_in_bits;

    return PON_NO_ERROR;
}

PON_ERROR_DTE hsp_get_initial_equalization_delay (uint32_t* const xo_equalization_delay)
{
    if (g_software_state != HSP_SOFTWARE_STATE_INITIALIZED)
    {
        return PON_ERROR_INVALID_STATE;
    }

    *xo_equalization_delay = g_hsp_db.physic_params.eqd_in_bits_o5_entry;

    return PON_NO_ERROR;
}

PON_ERROR_DTE hsp_get_aes_encryption_key ( AES_KEY_DTE * xi_aes_encryption_key, uint8_t xi_fragment_index )
{
    if ( g_hsp_db.link_params.operation_sm.activation_state != OPERATION_STATE_O5 &&
         g_hsp_db.link_params.operation_sm.activation_state != OPERATION_STATE_O7 )
    {
        return PON_ERROR_INVALID_STATE;
    }

    memcpy(xi_aes_encryption_key, &g_hsp_db.link_params.key_sm.new_key[xi_fragment_index], 
        sizeof(AES_KEY_DTE));

    return PON_NO_ERROR;
}

PON_ERROR_DTE hsp_set_multicast_encryption_key (uint8_t is_encrypted, uint32_t key_index, uint8_t* encryption_key)
{
    uint32_t *encryption_key_p = (uint32_t *) encryption_key;
    hsp_rx_enc_key_valid  key_valid;
    int i;
    PON_ERROR_DTE hsp_error = PON_NO_ERROR;

    AES_KEY e_engine_key;
    uint8_t decrypted_key [HSP_DEFAULT_KEY_SIZE];

    if (is_encrypted && (g_hsp_db.link_params.key_sm.key_state = CS_KEY_STATE_ACTIVE_KN4))
    {
        /* mcast key is encrypted and key exchange with OLT is completed */
        
        AES_set_decrypt_key (g_hsp_db.onu_params.kek_in_bytes, 128, &e_engine_key);
        AES_decrypt (encryption_key, decrypted_key, &e_engine_key);
        encryption_key_p = (uint32_t *) decrypted_key; 
    }
    

    hsp_error = ag_drv_hsp_rx_enc_key_valid_get (&key_valid);
    if (hsp_error != PON_NO_ERROR)
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                "Unable to get key valid (rx) : error %d !", hsp_error ) ;
    }

    /*  Write new key to Multicast_keyX and set as valid  */
    if (key_index == KEY_INDEX_FIRST_KEY) 
    {
        for (i=0; i<4; i++)
        {
            hsp_error = ag_drv_hsp_rx_enc_key1_mcst_set(i, htonl(*(encryption_key_p+i)));
            if (hsp_error != PON_NO_ERROR)
            {
                p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to write word %d of the key to rx: error %d !", i, hsp_error) ;
            }
        }
        key_valid.key1_mcst = BDMF_TRUE ;
    }
    else
    {
        for (i=0 ; i < 4 ; i ++ )
        {
            hsp_error = ag_drv_hsp_rx_enc_key2_mcst_set(i, htonl(*(encryption_key_p+i)));
            if ( hsp_error != PON_NO_ERROR )
            {
                p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to write word %d of the key to rx: error %d !", i, hsp_error);
            }
        }
        key_valid.key2_mcst = BDMF_TRUE ;
    }

    hsp_error = ag_drv_hsp_rx_enc_key_valid_set (&key_valid);
    if (hsp_error != PON_NO_ERROR)
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
                "Unable to set key valid (rx) : error %d !", hsp_error ) ;
    }

    if (hsp_error == PON_NO_ERROR)
    {
        /* Dump New key */
        p_log (ge_onu_logger.sections.stack.upstream_ploam.key_report_message_id,
                "New Key has been written to MAC RX :") ;
        dump_key (encryption_key, CE_HSP_DEFAULT_AES_KEY_BYTES_SIZE);
    }
    return hsp_error;
}


PON_ERROR_DTE hsp_get_multicast_encryption_key (uint32_t key_index, uint8_t* encryption_key, uint8_t* mcast_key_valid)
{
   uint32_t *encryption_key_p = (uint32_t *) encryption_key;
   hsp_rx_enc_key_valid  key_valid;
   int i;
   PON_ERROR_DTE hsp_error = PON_NO_ERROR;
   

   hsp_error = ag_drv_hsp_rx_enc_key_valid_get (&key_valid);
   if (hsp_error != PON_NO_ERROR)
   {
      p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
              "Unable to get key valid (rx) : error %d !", hsp_error ) ;
   }

   /*  Read new key from Multicast_keyX */
   if (key_index == KEY_INDEX_FIRST_KEY) 
   {
      for (i=0; i<4; i++)
      {
         hsp_error = ag_drv_hsp_rx_enc_key1_mcst_get(i, encryption_key_p+i);
         if (hsp_error != PON_NO_ERROR)
         {
           p_log (ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to read word %d of the key to rx: error %d !", i, hsp_error) ;
         }
      }
      *mcast_key_valid =  key_valid.key1_mcst;
   }
   else
   {
      for (i=0 ; i < 4 ; i ++ )
      {
         hsp_error = ag_drv_hsp_rx_enc_key2_mcst_get(i, encryption_key_p+i);
         if ( hsp_error != PON_NO_ERROR )
         {
           p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id, "Unable to read word %d of the key to rx: error %d !", i, hsp_error);
         }
      }
      *mcast_key_valid = key_valid.key2_mcst;
   }

   *encryption_key = ntohl(*encryption_key);
    
   /* TODO: Encrypt with AES-ECB using the KEK */

   if (hsp_error == PON_NO_ERROR)
   {
       /* Dump New key */
      p_log (ge_onu_logger.sections.stack.upstream_ploam.key_report_message_id,
          "Key has been read from MAC RX :") ;
      dump_key (encryption_key, CE_HSP_DEFAULT_AES_KEY_BYTES_SIZE);
   }
   return hsp_error;
}

PON_ERROR_DTE hsp_get_rxpon_ploam_counters (PON_RX_PLOAM_COUNTERS_DTE * const xo_rxpon_ploam_counters)
{
    uint16_t counter0, counter1;

    if (g_software_state != HSP_SOFTWARE_STATE_INITIALIZED)
    {
            return PON_ERROR_INVALID_STATE;
    }

    ag_drv_hsp_rx_pm_plp_valid_onuid_get(0, &counter0);
    ag_drv_hsp_rx_pm_plp_valid_onuid_get(1, &counter1);

    xo_rxpon_ploam_counters->valid_onu_id_ploam_counter = counter0 + counter1;

    ag_drv_hsp_rx_pm_plp_valid_bcst_get(&counter0);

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

PON_ERROR_DTE hsp_get_txpon_ploam_counters (PON_TX_PLOAM_COUNTERS_DTE * const xo_txpon_ploam_counters)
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

PON_ERROR_DTE hsp_get_txpon_ploam_buff_counters (uint32_t *normal_ploam_buff_counter, uint32_t *idle_ploam_buff_counter)
{
    uint32_t tx_reg_ploam_buff_counter;

    ag_drv_hsp_tx_perf_mon_req_plm_get(HSP_PLOAM_TYPE_NORMAL, normal_ploam_buff_counter);
    ag_drv_hsp_tx_perf_mon_req_plm_get(HSP_PLOAM_TYPE_REGISTRATION, &tx_reg_ploam_buff_counter);

    *normal_ploam_buff_counter += tx_reg_ploam_buff_counter;
    ag_drv_hsp_tx_perf_mon_req_plm_get(HSP_PLOAM_TYPE_IDLE_OR_SN, idle_ploam_buff_counter);

    return PON_NO_ERROR;    
}

PON_ERROR_DTE hsp_get_txpon_pm_counters(uint16_t *const illegal_access_counter)
{
    int drv_error;
 
    drv_error = ag_drv_hsp_tx_perf_mon_ilgl_accs_cnt_get(illegal_access_counter);
    if (drv_error > 0)
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to read illegal_access_counter due to driver error %d.", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    return PON_NO_ERROR;
}

PON_ERROR_DTE hsp_get_port_id_configuration(PON_FLOW_ID_DTE xi_flow_id, bool * const xo_filter_status, PON_PORT_ID_DTE * const xo_port_id_filter,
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

    if (g_software_state != HSP_SOFTWARE_STATE_INITIALIZED)
    {
        return PON_ERROR_INVALID_STATE;
    }

    *xo_filter_status = g_hsp_db.ds_xgem_flow_table[xi_flow_id].enable_flag;
    *xo_port_id_filter = g_hsp_db.ds_xgem_flow_table[xi_flow_id].xgem_port_id;
    *xo_port_id_mask = g_hsp_db.ds_xgem_flow_table[xi_flow_id].xgem_port_mask_id;
    *xo_encryption_mode = reg_to_enc_ring_mapping[g_hsp_db.ds_xgem_flow_table[xi_flow_id].encryption_ring];
    *xo_flow_type = (g_hsp_db.ds_xgem_flow_table[xi_flow_id].flow_priority == PON_FLOW_PRIORITY_OMCI)? 
        PON_FLOW_TYPE_TDM /* is interpreted as OMCI by RDPA */ : PON_FLOW_TYPE_ETH; 
    *xo_flow_priority = g_hsp_db.ds_xgem_flow_table[xi_flow_id].flow_priority;
    *xo_crc_enable = g_hsp_db.ds_xgem_flow_table[xi_flow_id].crc_enable;

    return PON_NO_ERROR;
}

PON_ERROR_DTE hsp_get_encryption_error_counter(uint32_t *const xo_rx_encryption_error)
{
    if (g_software_state != HSP_SOFTWARE_STATE_INITIALIZED)
    {
        return PON_ERROR_INVALID_STATE;
    }

    /* No support in H/W */
    *xo_rx_encryption_error = 0;

    return PON_NO_ERROR;
}

PON_ERROR_DTE hsp_get_tcont_configuration(PON_TCONT_ID_DTE xi_tcont_id, PON_TCONT_DTE * const xo_tcont_cfg )
{
    uint32_t index;

    if (g_software_state != HSP_SOFTWARE_STATE_INITIALIZED)
    {
        return PON_ERROR_INVALID_STATE;
    }

    if ( !HSP_TCONT_ID_IN_RANGE ( xi_tcont_id ) )
    {
        return PON_ERROR_PARAMETER_OUT_OF_RANGE_ERROR ;
    }

    for ( index = 0 ; index < HSP_MAX_NUM_OF_TCONT_IDS ; index++ )
    {
        if (g_hsp_db.tconts_table[index].config_tcont_valid_flag == BDMF_TRUE &&
            g_hsp_db.tconts_table[index].tcont_id == xi_tcont_id)
        {
            xo_tcont_cfg->tcont_id = xi_tcont_id;
            xo_tcont_cfg->alloc_id = g_hsp_db.tconts_table[index].alloc_id;
            xo_tcont_cfg->assign_alloc_valid_flag = g_hsp_db.tconts_table[index].assign_alloc_valid_flag;
            xo_tcont_cfg->config_tcont_valid_flag = g_hsp_db.tconts_table[index].config_tcont_valid_flag;
            xo_tcont_cfg->tcont_queue_size = g_hsp_db.tconts_table[index].tcont_queue_size;
            break;
        }
    }
    if ( index == HSP_MAX_NUM_OF_TCONT_IDS )
    {
        return ( PON_ERROR_TCONT_NOT_ASSIGNED );
    }

    return ( PON_NO_ERROR ) ;
}

PON_ERROR_DTE hsp_get_tcont_queue_pm_counters(PON_FIFO_ID_DTE xi_fifo_id, uint32_t * const xo_transmitted_idle_counter,
                                                uint32_t * const xo_transmitted_gem_counter, uint32_t * const xo_transmitted_packet_counter,
                                                uint16_t *const xo_requested_dbr_counter, uint16_t * const xo_valid_access_counter)
{
    PON_ERROR_DTE drv_error;

    if (g_software_state != HSP_SOFTWARE_STATE_INITIALIZED)
    {
        return PON_ERROR_INVALID_STATE;
    }

    if (xi_fifo_id > 3)
    {
        return PON_ERROR_PARAMETER_OUT_OF_RANGE_ERROR ;
    }

    drv_error = ag_drv_hsp_tx_perf_mon_tx_xgem_idle_cnt_get(xi_fifo_id, xo_transmitted_idle_counter);
    if (drv_error > 0)
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to read transmitted_idle_counter due to driver error %d.", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    drv_error = ag_drv_hsp_tx_perf_mon_tx_xgem_frm_cnt_get(xi_fifo_id, xo_transmitted_gem_counter);
    if (drv_error > 0)
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to read transmitted_gem_counter due to driver error %d.", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    drv_error = ag_drv_hsp_tx_perf_mon_tx_pckt_cnt_get(xi_fifo_id, xo_transmitted_packet_counter);
    if (drv_error > 0)
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to read transmitted_packet_counter due to driver error %d.", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    drv_error = ag_drv_hsp_tx_perf_mon_rx_accs_cnt_get(xi_fifo_id, xo_valid_access_counter);
    if (drv_error > 0)
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to read valid_access_counter due to driver error %d.", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    drv_error = ag_drv_hsp_tx_perf_mon_req_dbr_cnt_get(xi_fifo_id, xo_requested_dbr_counter);
    if (drv_error > 0)
    {
        p_log (ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to read requested_dbr_counter due to driver error %d.", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    return PON_NO_ERROR;
}

PON_ERROR_DTE hsp_rx_get_receiver_status(bdmf_boolean *lof_state, bdmf_boolean *fec_state, bdmf_boolean *lcdg_state)
{
    PON_ERROR_DTE drv_error;
    bdmf_boolean pon_id, fwi;
    uint32_t     reg;

    drv_error = ag_drv_hsp_rx_gen_rcvrstat_get(lof_state, lcdg_state, &pon_id, &fwi);

    *fec_state = BDMF_TRUE;

    HSP_READ_32(HSP_RX_DBG_GENSTAT, reg);
    *fec_state = ((reg & 0x3)  == 0x3)? BDMF_FALSE : BDMF_TRUE ; /*0x0 = ACT_K_232, 0x3 = ACT_K_248*/
    
    if (drv_error > 0)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to read receiver status due to driver error %d", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    return PON_NO_ERROR;
}

PON_ERROR_DTE hsp_get_rxpon_pm_counters (PON_RXPON_PM_COUNTERS * const rxpon_pm_counters)
{
    PON_ERROR_DTE rc;
 
    rc = hsp_get_all_rx_counters(&g_rx_counters, BDMF_FALSE);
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

PON_ERROR_DTE hsp_tx_get_flush_valid_bit(uint8_t *tcont_id, bdmf_boolean *flush_enable,
                                           bdmf_boolean *flush_immediate, bdmf_boolean *flush_done)
{
    PON_ERROR_DTE drv_error;    

    drv_error = ag_drv_hsp_tx_cfg_tcont_flush_get(tcont_id, flush_enable, flush_immediate);
    if (drv_error > 0)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Failed to read flush parameters due to driver error %d", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    drv_error = ag_drv_hsp_tx_status_tcont_flsh_done_get(flush_done);
    if (drv_error > 0)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Failed to read flush status due to driver error %d", drv_error);
        return PON_ERROR_DRIVER_ERROR;
    }

    return PON_NO_ERROR;
}

PON_ERROR_DTE hsp_get_pon_id_parameters (PON_ID_PARAMETERS *xo_pon_param)
{
    /*PON_ID_PARAMETERS pon_param;

    pon_param.pon_id_type = g_hsp_db.onu_params.

    memcpy(xo_pon_param, &pon_param, sizeof(PON_ID_PARAMETERS));*/

    return PON_NO_ERROR;
}


PON_ERROR_DTE hsp_modify_tcont (PON_TCONT_ID_DTE xi_tcont_id,
    PON_ALLOC_ID_DTE xi_new_alloc_id)
{
    PON_ERROR_DTE rc = PON_NO_ERROR;
    HSP_ASSIGN_ALLOC_ID_INDICATION_PARAMS alloc_id_cfg = {};

    rc = hsp_remove_tcont (xi_tcont_id);
    if (rc != PON_NO_ERROR)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Attempt to modify non-existent T-CONT tcont_id=%d rc=%d",
            (int) xi_tcont_id, rc);
        return rc;
    }
    alloc_id_cfg.alloc_id = xi_new_alloc_id;
    alloc_id_cfg.assign_flag = BDMF_TRUE;

    hsp_config_alloc_id (alloc_id_cfg);

    rc= hsp_assign_tcont (xi_tcont_id, xi_new_alloc_id);
    if (rc != PON_NO_ERROR)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Failed to assign T-CONT to Alloc-ID alloc_id=%d tcont=%d rc=%d",
            (int) xi_new_alloc_id, (int) xi_tcont_id, rc);
    }

    return PON_NO_ERROR;  
}

void hsp_configure_omci_key (uint8_t *omci_ik_p)
{
  memcpy (g_hsp_db.onu_params.omci_ik_in_bytes, omci_ik_p, HSP_DEFAULT_KEY_SIZE);
}


void hsp_configure_tx_ploam_key(uint8_t *ploam_tx_ik_p)
{
    PON_ERROR_DTE hsp_error = PON_NO_ERROR;  

    memcpy (g_hsp_db.onu_params.ploam_ik_in_bytes, ploam_tx_ik_p, HSP_DEFAULT_KEY_SIZE);

    hsp_error = set_tx_ploam_key (HSP_ENCRYP_PLOAM_KEY_TYPE_ONU_1);
    if (hsp_error != PON_NO_ERROR)
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to set default Tx ploam_key: error %d", hsp_error);
    }
}

void hsp_configure_rx_ploam_key(uint8_t *ploam_rx_ik_p)
{
    PON_ERROR_DTE hsp_error = PON_NO_ERROR;  

    memcpy (g_hsp_db.onu_params.ploam_ik_in_bytes, ploam_rx_ik_p, HSP_DEFAULT_KEY_SIZE);

    hsp_error = set_rx_ploam_key (HSP_ENCRYP_PLOAM_KEY_TYPE_ONU_1);
    if (hsp_error != PON_NO_ERROR)
    {
        p_log ( ge_onu_logger.sections.stack.debug.sw_errors_id,
            "Unable to set default Tx ploam_key: error %d", hsp_error);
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
bdmf_boolean hsp_is_sfc_indication_int_set ()
{
    PON_ERROR_DTE stack_error ;
    uint32_t ms_value;
    uint8_t  enable;
    uint8_t  holdover;

    stack_error = ag_drv_hsp_rx_gen_sync_sfc_ind_get (&ms_value, &enable, &holdover) ;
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
PON_ERROR_DTE hsp_set_sfc_indication_int (uint32_t sfc_msb, uint32_t sfc_lsb)
{
    PON_ERROR_DTE stack_error ;
    uint32_t ms_value ;
    uint8_t  enable ;
    uint8_t  holdover ;


    /*
     *  Set 'enable' bit in SYNC_SFC_IND Register to 0
     */
    stack_error = ag_drv_hsp_rx_gen_sync_sfc_ind_get (&ms_value, &enable, &holdover) ;
    if (stack_error != PON_NO_ERROR)
    {
        return PON_ERROR_DRIVER_ERROR ;
    }
    enable = 0 ; 
    stack_error = ag_drv_hsp_rx_gen_sync_sfc_ind_set (ms_value, enable, holdover) ;
    if (stack_error != PON_NO_ERROR)
    {
        return PON_ERROR_DRIVER_ERROR ;
    }
    
    /*
     * Set MSB and LSB
     */
    stack_error = ag_drv_hsp_rx_gen_sync_sfc_ind_ls_set (sfc_lsb) ;
    if (stack_error != PON_NO_ERROR)
    {
        return PON_ERROR_DRIVER_ERROR ;
    }


    enable = 0 ;
    holdover = 0;
    stack_error = ag_drv_hsp_rx_gen_sync_sfc_ind_set (sfc_msb, enable, holdover) ;
    if (stack_error != PON_NO_ERROR)
    {
        return PON_ERROR_DRIVER_ERROR ;
    }
    

    enable = 1 ;
    holdover = 0;
    stack_error = ag_drv_hsp_rx_gen_sync_sfc_ind_set (sfc_msb, enable, holdover) ;
    if (stack_error != PON_NO_ERROR)
    {
        return PON_ERROR_DRIVER_ERROR ;
    }

    /*
     * Enable interrupt
     */
    g_hsp_db.rx_ier_vector.sfc_indication_mask = BDMF_TRUE ;
    stack_error = ag_drv_hsp_rx_int_ier_set (&g_hsp_db.rx_ier_vector);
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
PON_ERROR_DTE hsp_clear_sfc_indication_int ()
{
    PON_ERROR_DTE stack_error ;
    uint32_t ms_value ;
    uint8_t  enable ;
    uint8_t  holdover ;


    /*
     *  Set 'enable' bit in SYNC_SFC_IND Register to 0
     */
    stack_error = ag_drv_hsp_rx_gen_sync_sfc_ind_get (&ms_value, &enable, &holdover) ;
    if (stack_error != PON_NO_ERROR)
    {
        return PON_ERROR_DRIVER_ERROR ;
    }
    enable = 0 ; 
    stack_error = ag_drv_hsp_rx_gen_sync_sfc_ind_set (ms_value, enable, holdover) ;
    if (stack_error != PON_NO_ERROR)
    {
        return PON_ERROR_DRIVER_ERROR ;
    }
    /*
     * Disable interrupt
     */

    g_hsp_db.rx_ier_vector.sfc_indication_mask = BDMF_FALSE ;

    stack_error = ag_drv_hsp_rx_int_ier_set ((hsp_rx_int_ier *)&g_hsp_db.rx_ier_vector) ;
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
void hsp_pause_rx(void)
{
    int                 rc1, rc2, rc3, rc4, rc5, i;
    hsp_rx_int_ier    ier_save = { .lof_state_change_mask = BDMF_TRUE, .lcdg_state_change_mask = BDMF_TRUE, .ponid_inconsist_mask = BDMF_TRUE, } , ier_tmp;
    hsp_rx_gen_rcvrcfg rcvrcfg = {};
    hsp_rx_int_isr    pending_rx_int;
    bdmf_boolean        frame_sync_state, xgem_sync_state, ponid_consist_state, fwi_state;

    if ((rc1 = ag_drv_hsp_rx_int_ier_get(&ier_save))) 
    {
        p_log( ge_onu_logger.sections.stack.debug.sw_errors_id, "Failed to read IER vector", rc1) ;
    }
    else
    {
        ier_tmp = ier_save;
        ier_tmp.lcdg_state_change_mask = ier_tmp.lof_state_change_mask = BDMF_FALSE;
        if ((rc2 = ag_drv_hsp_rx_int_ier_set(&ier_tmp)))
        {
            p_log( ge_onu_logger.sections.stack.debug.sw_errors_id, "Failed to set IER vector", rc2) ;
        }
    }

    if ((rc3 = ag_drv_hsp_rx_gen_rcvrcfg_get(&rcvrcfg)))
    {
        p_log( ge_onu_logger.sections.stack.debug.sw_errors_id, "Failed to read RCVRCFG", rc3) ;
    }
    rcvrcfg.rx_enable = BDMF_FALSE;
    if ((rc3 = ag_drv_hsp_rx_gen_rcvrcfg_set(&rcvrcfg)))
    {
        p_log( ge_onu_logger.sections.stack.debug.sw_errors_id, "Failed to set RCVRCFG rx_enable==FALSE", rc3) ;
    }

    udelay(RX_DISABLE_HOLD_USEC); /* rare event, no Rx and no Tx anyway, wont miss much... */

    rcvrcfg.rx_enable = BDMF_TRUE;
    if ((rc3 = ag_drv_hsp_rx_gen_rcvrcfg_set(&rcvrcfg)))
    {
        p_log( ge_onu_logger.sections.stack.debug.sw_errors_id, "Failed to set RCVRCFG rx_enable==TRUE", rc3) ;
    }

    /* wait for sync and then erase lof/lcdg pending and record ds_fec */
    for (frame_sync_state = xgem_sync_state = ponid_consist_state = fwi_state = BDMF_FALSE, i = 0; i < 8; i++) {
        udelay(125);
        (void)ag_drv_hsp_rx_gen_rcvrstat_get(&frame_sync_state, &xgem_sync_state, &ponid_consist_state, &fwi_state);
        if (frame_sync_state && xgem_sync_state && ponid_consist_state)
            break;
    }

    if (rc1 == 0)
    {
        if ((rc2 = ag_drv_hsp_rx_int_ier_set(&ier_save)))
        {
            p_log( ge_onu_logger.sections.stack.debug.sw_errors_id, "Failed to restore IER vector", rc2) ;
        }
    }

    if ((rc4 = ag_drv_hsp_rx_int_isr_get(&pending_rx_int)))
    {
        p_log( ge_onu_logger.sections.stack.debug.sw_errors_id, "Failed to read ISR vector", rc4) ;
    }
    else
    {
        p_log( ge_onu_logger.sections.stack.debug.sw_errors_id, "ignoring pending lof=%x and lcdg=%x", pending_rx_int.lof_state_change, pending_rx_int.lcdg_state_change);
        pending_rx_int.lof_state_change = pending_rx_int.lcdg_state_change = 0x1;
        if ((rc5 = ag_drv_hsp_rx_int_isr_set(&pending_rx_int)))
        {
            p_log( ge_onu_logger.sections.stack.debug.sw_errors_id, "Failed to set ISR vector", rc5) ;
        }
    }
}

PON_ERROR_DTE hsp_tx_get_dbr_cnt(uint8_t tcont_id, uint32_t *cnt_p)
{
    PON_ERROR_DTE drv_error = PON_NO_ERROR;

    if (tcont_id <= HSP_TRAFFIC_TCONT_ID_HIGH)
    {
        ag_drv_hsp_tx_cfg_dbr_get(tcont_id, cnt_p);
    }
    else
    {
        drv_error = PON_ERROR_INVALID_PARAMETER;   
    }

    return drv_error;
}

PON_ERROR_DTE hsp_get_rogue_onu_counter (uint32_t *rogue_count)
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

    hsp_enable_transmitter(enable ? BDMF_TRUE : BDMF_FALSE);
}

/**
 * @brief WAN50 PFB configuration for HSP MAC
 * 
 */
static PON_ERROR_DTE hsp_config_pfb(void)
{
    pfb_cfg_cfg_egr egr = {};

    printk("PFB-hsp\n");
    /* 0 - for data */
    ag_drv_pfb_cfg_cfg_egr_get(0, &egr);
    egr.my_ch_addr = 0;
    egr.ing_ch_addr = 0;
    egr.ing_bb_id = 1;
    egr.if_width = 2;
    egr.init_addr_en = 1;
    egr.fifo_en = 1;
    HSP_CHK(ag_drv_pfb_cfg_cfg_egr_set(0, &egr));

    /* 1 - Request/Next alloc from MAC */
    ag_drv_pfb_cfg_cfg_egr_get(1, &egr);
    egr.my_ch_addr = 1;
    egr.ing_ch_addr = 1;
    egr.ing_bb_id = 1;
    egr.if_width = 1;
    egr.init_addr_en = 1;
    egr.fifo_en = 1;
    HSP_CHK(ag_drv_pfb_cfg_cfg_egr_set(1, &egr));

    /* 2 - Request/Next alloc from MAC */
    ag_drv_pfb_cfg_cfg_egr_get(2, &egr);
    egr.my_ch_addr = 2;
    egr.ing_ch_addr = 2;
    egr.ing_bb_id = 1;
    egr.if_width = 1;
    egr.init_addr_en = 1;
    egr.fifo_en = 1;
    HSP_CHK(ag_drv_pfb_cfg_cfg_egr_set(2, &egr));

    return PON_NO_ERROR;
}


static PON_ERROR_DTE hsp_config_ldpc_itu_hsp_mode(void)
{
    ldpc_dec_ctrl_0 dec_ctrl = {
        .cfg_xxv_ldpc_dec_max_iter_fail_0   = 0x4,
        .cfg_itu_hsp_mode_0                 = BDMF_TRUE,
        .cfg_itu_hsp_puncturing_mode_0      = BDMF_TRUE,
        .cfg_wan_onu_mode_0                 = BDMF_TRUE,
    };
    ldpc_soft_reset soft_reset = {
        .ldpc_decoder_rst_n = BDMF_TRUE,
        .ldpc_encoder_rst_n = BDMF_TRUE,
        .ldpc_cwb_rst_n     = BDMF_TRUE,
        .wanh_ldpc_dec_rst_n= BDMF_TRUE,
        .wanh_ldpc_enc_rst_n= BDMF_TRUE,
    };
    ldpc_cwb_fill_thresh_0 cwb_fill_thresh_0 = {
        .cfg_cwb_ldpc_iter_en_0      = BDMF_FALSE,
        .cfg_ldpc_iter_cnt_lo_0      = 0,
        .cfg_ldpc_iter_cnt_hi_0      = 0,
        .cfg_cwb_fill_thresh_lo_0    = 0,
        .cfg_cwb_fill_thresh_hi_0    = 0,
    };

    /* 1) Decoder control (enable HSP, puncturing, WAN ONU mode, set max-iter-fail = 0x4) */
    HSP_CHK(ag_drv_ldpc_dec_ctrl_0_set(&dec_ctrl));

    /* 2) Bring blocks out of reset */
    HSP_CHK(ag_drv_ldpc_soft_reset_set(&soft_reset));

    /* 3) CWB controls: no word swaps, no FEC bypass, num_fec_fails=0x1F */
    HSP_CHK(ag_drv_ldpc_cwb_ctrl_0_set(BDMF_FALSE, BDMF_FALSE, BDMF_FALSE, 0x1F));

    /* 4) Early fail detection (enable=TRUE, iter=0x1, parity threshold=0x320) */
    HSP_CHK(ag_drv_ldpc_dec_early_fail_det_0_set(0x320, 0x1, BDMF_TRUE));

    /* 5) CWB fill thresholds / iteration counters: all zeros, and iter_en = FALSE */
    HSP_CHK(ag_drv_ldpc_cwb_fill_thresh_0_set(&cwb_fill_thresh_0));

    /* 6) Encoder TX latency config = 0xC0 */
    HSP_CHK(ag_drv_ldpc_enc_itu_onu_tx_latency_cfg_set(0xC0));

    return PON_NO_ERROR;
}

static PON_ERROR_DTE hsp_config_ldpc_25gspon_msa_mode(void)
{
    ldpc_dec_ctrl_0 dec_ctrl = {
        .cfg_xxv_ldpc_dec_max_iter_fail_0   = 0x4,
        .cfg_itu_hsp_mode_0                 = BDMF_TRUE,
        .cfg_itu_hsp_puncturing_mode_0      = BDMF_FALSE,
        .cfg_wan_onu_mode_0                 = BDMF_TRUE,
    };
    ldpc_soft_reset soft_reset = {
        .ldpc_decoder_rst_n = BDMF_TRUE,
        .ldpc_encoder_rst_n = BDMF_TRUE,
        .ldpc_cwb_rst_n     = BDMF_TRUE,
        .wanh_ldpc_dec_rst_n= BDMF_TRUE,
        .wanh_ldpc_enc_rst_n= BDMF_TRUE,
    };
    ldpc_cwb_fill_thresh_0 cwb_fill_thresh_0 = {
        .cfg_cwb_ldpc_iter_en_0      = BDMF_FALSE,
        .cfg_ldpc_iter_cnt_lo_0      = 0,
        .cfg_ldpc_iter_cnt_hi_0      = 0,
        .cfg_cwb_fill_thresh_lo_0    = 0,
        .cfg_cwb_fill_thresh_hi_0    = 0,
    };

    /* 1) Decoder control (enable ITU mode, disable HSP puncturing for MSA, WAN ONU mode) */
    HSP_CHK(ag_drv_ldpc_dec_ctrl_0_set(&dec_ctrl));

    /* 2) Bring blocks out of reset */
    HSP_CHK(ag_drv_ldpc_soft_reset_set(&soft_reset));

    /* 3) CWB controls: no word swaps, no FEC bypass, num_fec_fails=0x1F */
    HSP_CHK(ag_drv_ldpc_cwb_ctrl_0_set(BDMF_FALSE, BDMF_FALSE, BDMF_FALSE, 0x1F));

    /* 4) Early fail detection (enable=TRUE, iter=0x1, parity threshold=0x320) */
    HSP_CHK(ag_drv_ldpc_dec_early_fail_det_0_set(0x320, 0x1, BDMF_TRUE));

    /* 5) CWB fill thresholds / iteration counters: all zeros, and iter_en = FALSE */
    HSP_CHK(ag_drv_ldpc_cwb_fill_thresh_0_set(&cwb_fill_thresh_0));

    /* 6) Encoder TX latency config = 0xC0 */
    HSP_CHK(ag_drv_ldpc_enc_itu_onu_tx_latency_cfg_set(0xC0));

    return PON_NO_ERROR;
}

static PON_ERROR_DTE hsp_config_ldpc(void)
{
    PON_MAC_MODE stack_mode = g_hsp_db.onu_params.stack_mode;
    
    /* Determine LDPC mode based on stack_mode */
    if (IS_25GS(stack_mode))
    {
        /* 25GS-PON MSA modes use LDPC(17132/17152, 14592) */
        p_log(ge_onu_logger.sections.stack.debug.general_id,
            "Configuring LDPC for 25GS-PON MSA mode (stack_mode=0x%x)", stack_mode);
        return hsp_config_ldpc_25gspon_msa_mode();
    }
    
    if (IS_HSP(stack_mode))
    {
        /* HSP modes (ITU-T G.9804) use LDPC(17280, 14592) */
        p_log(ge_onu_logger.sections.stack.debug.general_id,
            "Configuring LDPC for ITU-T G.9804 HSP mode (stack_mode=0x%x)", stack_mode);
        return hsp_config_ldpc_itu_hsp_mode();
    }
    
    /* Log error for unsupported mode */
    p_log(ge_onu_logger.sections.stack.debug.sw_errors_id,
        "Unsupported stack_mode 0x%x for LDPC configuration!", stack_mode);
    return PON_ERROR_INVALID_PARAMETER;
}

static PON_ERROR_DTE hsp_config_ds_interleave(void)
{
    hsp_rx_interleaver_inter_cfg inter_cfg = {0};
    PON_ERROR_DTE error;

    error = ag_drv_hsp_rx_interleaver_inter_cfg_get(&inter_cfg);
    if (error != PON_NO_ERROR)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, "Failed to get DS interleave configuration", error);
        return error;
    }
    inter_cfg.block_en = BDMF_TRUE;
    inter_cfg.blobk_bypass = BDMF_FALSE;
    error = ag_drv_hsp_rx_interleaver_inter_cfg_set(&inter_cfg);
    if (error != PON_NO_ERROR)
    {
        p_log(ge_onu_logger.sections.stack.debug.sw_errors_id, "Failed to set DS interleave configuration", error);
        return error;
    }
    return PON_NO_ERROR;
}
