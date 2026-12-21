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
// #define DO_NOT_USE_DPI_PARAMS
#include "rdp_drv_olt_cpe_compat.h"
#include "rdp_drv_qm.h"
#include "xrdp_drv_qm_ag.h"
#include "xrdp_drv_bufmng_ag.h"
#include "rdd_image_macros.h"
#include "rdp_platform.h"
#include "hw_defs.h"
#include "xrdp_drv_crdp_ds_cmn_bbh_tx_ag.h"
#include "xrdp_drv_psram_mem_ag.h"
#include "rdd_data_structures_auto.h"
#include "rdp_drv_bbh_tx.h"
#include "data_path_init_common.h"
extern uintptr_t xrdp_virt2phys(const ru_block_rec *ru_block, uint8_t addr_idx);

#ifdef BDMF_SYSTEM_SIM
#include "sim_support.h"
#endif

#include "rdp_common.h"
#include "rdp_drv_qm.h"
#include "xrdp_drv_drivers_common_ag.h"
#include "rdp_drv_cnpl.h"
#include "rdd_data_structures_auto.h"
#include "rdd_runner_reg_dump.h"
#include "data_path_init.h"
#include "rdp_drv_cntr.h"

#include "dhd_defs.h"
#ifdef USE_BDMF_SHELL
#include "drv_shell.h"
#endif
#include "rdp_drv_sbpm.h"

typedef struct
{
    int queue_ds_start;
    int queue_ds_end;
    int queue_us_start;
    int queue_us_end;
    int queue_cpu_rx_gsu_start;
    int queue_cpu_rx_gsu_end;
    int queue_service_start;
    int queue_service_end;
} queue_locations_s;

static queue_locations_s g_queue_locations = {};

// #include "bcm_dev_log.h"
typedef qm_drop_counters_ctrl qm_general_ctrl;
#define drop_cnt_read_clear_pkts             read_clear_pkts          
#define drop_cnt_read_clear_bytes            read_clear_bytes         
#define drop_cnt_max_occupancy_pkts_enable   disable_wrap_around_pkts 
#define drop_cnt_max_occupancy_bytes_enable  disable_wrap_around_bytes
#define ag_drv_qm_general_ctrl_get ag_drv_qm_drop_counters_ctrl_get
#define ag_drv_qm_general_ctrl_set ag_drv_qm_drop_counters_ctrl_set

/* macros still to be fixed !!! */
#define REMAINING_GAP  256


#define SMOOTH_QUEUE_EN 1
#define FADT_EN 0
#define SMOOTH_GLOBAL_EN 1


#define QM_GRAN 2

//#define GET_UPDATE_FIFO_TASK_ID(a,b,c)  8

#define PDFIFO_0_NUM_GSU 4

#define NUM_OF_BBHTX_COPY ONU_NUM_BBHTX
/**********************/


#define NUM_OF_ACTIVE_QMS 1

dev_log_id log_id_qm;

#ifdef ENABLE_CLI
extern bcmcli_entry *debug_cli_dir;         /* Pointer to CLI command parent directory */
static bcmcli_entry *debug_qm_cli_dir;  /* Pointer to CLI command directory */
#endif

static bcmos_bool g_no_ddr = BCMOS_FALSE;

#ifdef A0_BBHTX_CMN_WORKAROUND
# define BBHTX_CMN_CREDITS 44
#else
# define BBHTX_CMN_CREDITS 63
#endif

static const drv_qm_aggr_profile_cfg qm_aggr_profiles[QM_AGGR_PROFILE_NUM] = {
    /* shortq_thr 
       |      target_shortq 
       |      |      target_longq  */
    { 2048,  256,    2000}, /* profile 0: PON 2.5 */
    { 2048,  384,    2000}, /* profile 1: PON 10/XFI/CPU */
    { 2048,  450,    2000}, /* profile 2: PON 25 */
    { 2048,  512,    2000}, /* profile 3: PON 50 */
    { 2048,  832,    2000},
    { 2048, 1024,    2000}, /* profile 5: NNI 50 */
    { 2048, 1536,    2000}, /* profile 6: NNI 100/200 */
    { 2048, 2048,    2000}, /* profile 7: NNI 400/reprocessing */
};



/*
fadt_dynamic_threshold = free_esbpm_bytes >> adjust_factor ;
fadt_threshold= (fadt_dynamic_threshold >  qm_copy_profile_max_thr) ? qm_copy_profile_max_thr : fadt_dynamic_threshold;
fadt_threshold =
  (fadt_threshold > fadt_min_thr)  ? fadt_threshold : qm_copy_profile_max_thr;
                      pct to DDR
  -> [0,th/4[           -> 0%
  -> [th/4,th/2[        -> 25
  -> [th/2,th*3/4[      -> 50
  -> [th*3/4,inf[       -> 100%
  FIXME - fill table with meaningfull values
*/


/*
   peak_rate, occupancy_thr, fadt_min_thr, fadt_adjust_factor 
   occupancy_thr = 1.2 us * datarate
*/
static const drv_qm_copy_dec_profile_cfg qm_copy_dec_profiles[QM_COPY_DEC_PROFILE_NUM] = {
    {  100000, 1200  ,  0x2800, 0}, /* profile 0: 100Mb/s   max queue peak rate */
    {  250000, 3000  ,  0x2800, 0}, /* profile 1: 250Mb/s max queue peak rate */
    {  630000, 7560  ,  0x2800, 0}, /* profile 2: 630Mb/s max queue peak rate */
    { 1600000, 19200 ,  0x2800, 0}, /* profile 3: 1.6Gb/s  max queue peak rate */
    { 4000000, 48000 ,  0x2800, 0}, /* profile 4: 4Gb/s  max queue peak rate */
    {10000000, 120000,  0x2800, 0}, /* profile 5: 10Gb/s max queue peak rate */
    {50000000, 600000,  0x2800, 0}, /* profile 6: 50Gb/s max queue peak rate (= rdpa_speed_50g, max port rate) */
                                   /* profile 7: force DDR */
};




static bcmos_errno _set_queue2gsu_cfg(int gsu_idx, int first_queue_qm_ds, int last_queue_qm_ds);


bdmf_error_t drv_qm_system_init(dpi_params_t *dpi_params)
{
    int      last_index = 0;
    int      i;
    uint16_t number_of_ds_queues = 0;
    uint16_t number_of_gsu_queues;

    for (i = 0; i < dpi_params->number_of_lan_port; i++)
        number_of_ds_queues += dpi_params->max_lan_queues[i];
    if (number_of_ds_queues == 0)
        number_of_ds_queues  = dpi_params->number_of_ds_queues;

    number_of_gsu_queues = number_of_ds_queues + dpi_params->number_of_us_queues + dpi_params->number_of_service_queues + dpi_params->number_of_cpu_rx_gsu_queues;

    if ((number_of_ds_queues                     > QM_QUEUE_DS_MAX_QUANTITY)         ||
        (dpi_params->number_of_us_queues         > QM_QUEUE_US_MAX_QUANTITY)         ||
        (dpi_params->number_of_cpu_rx_gsu_queues > QM_QUEUE_CPU_RX_GSU_MAX_QUANTITY) ||
        (dpi_params->number_of_service_queues    > QM_QUEUE_SERVICE_Q_MAX_QUANTITY)  ||
        (number_of_gsu_queues                    > QM_QUEUE_MAX_GSU_QUANTITY)
       )
    {
        BDMF_TRACE_INFO("qm_system_init: Illegal queue numbers: #q[ds:us:cpu_rx:sq] = [ %3d %3d %3d %3d ] <> [ %3d %3d %3d %3d ] max - #q_tot = %3d <> %3d max\n",
            number_of_ds_queues, dpi_params->number_of_us_queues, dpi_params->number_of_cpu_rx_gsu_queues, dpi_params->number_of_service_queues,
            QM_QUEUE_DS_MAX_QUANTITY, QM_QUEUE_US_MAX_QUANTITY, QM_QUEUE_CPU_RX_GSU_MAX_QUANTITY, QM_QUEUE_SERVICE_Q_MAX_QUANTITY,
            number_of_gsu_queues, QM_QUEUE_MAX_GSU_QUANTITY);
        return BDMF_ERR_NORES;
    }
#if 0
    else
    {
        BDMF_TRACE_INFO("qm_system_init: queue numbers: #q[ds:us:cpu_rx:sq] = [ %3d %3d %3d %3d ] <> [ %3d %3d %3d %3d ] max - #q_tot = %3d <> %3d max\n",
            number_of_ds_queues, dpi_params->number_of_us_queues, dpi_params->number_of_cpu_rx_gsu_queues, dpi_params->number_of_service_queues,
            QM_QUEUE_DS_MAX_QUANTITY, QM_QUEUE_US_MAX_QUANTITY, QM_QUEUE_CPU_RX_GSU_MAX_QUANTITY, QM_QUEUE_SERVICE_Q_MAX_QUANTITY,
            number_of_gsu_queues, QM_QUEUE_MAX_GSU_QUANTITY);
    }
#endif

    /* First set all queus to be empty */
    g_queue_locations.queue_ds_start         = QM_ILLEGAL_QUEUE;
    g_queue_locations.queue_ds_end           = QM_ILLEGAL_QUEUE;
    g_queue_locations.queue_us_start         = QM_ILLEGAL_QUEUE;
    g_queue_locations.queue_us_end           = QM_ILLEGAL_QUEUE;
    g_queue_locations.queue_cpu_rx_gsu_start = QM_ILLEGAL_QUEUE;
    g_queue_locations.queue_cpu_rx_gsu_end   = QM_ILLEGAL_QUEUE;
    g_queue_locations.queue_service_start    = QM_ILLEGAL_QUEUE;
    g_queue_locations.queue_service_end      = QM_ILLEGAL_QUEUE;

    /* Init queue according to system configuration */
    /* US and DS will have at least one Q           */
    /* Set US queue first                           */

    /* US */
    g_queue_locations.queue_us_start = last_index;
    g_queue_locations.queue_us_end   = last_index + dpi_params->number_of_us_queues -1;
    last_index = g_queue_locations.queue_us_end + 1;

    /* DS */
    g_queue_locations.queue_ds_start = QM_ROUNDUP(last_index, QM_DS);
    g_queue_locations.queue_ds_end   = g_queue_locations.queue_ds_start + dpi_params->number_of_ds_queues -1;
    last_index = g_queue_locations.queue_ds_end + 1;

    /* CPU RX GSU */
    if (dpi_params->number_of_cpu_rx_gsu_queues)
    {
        g_queue_locations.queue_cpu_rx_gsu_start = QM_ROUNDUP(last_index, QM_DS);
        g_queue_locations.queue_cpu_rx_gsu_end   = g_queue_locations.queue_cpu_rx_gsu_start + dpi_params->number_of_cpu_rx_gsu_queues -1;
        last_index = g_queue_locations.queue_cpu_rx_gsu_end + 1;
    }

    /* SERVICE */
    if (dpi_params->number_of_service_queues)
    {
        g_queue_locations.queue_service_start = QM_ROUNDUP(last_index, QM_DS);
        g_queue_locations.queue_service_end   = g_queue_locations.queue_service_start + dpi_params->number_of_service_queues -1;
        last_index = g_queue_locations.queue_service_end + 1;
    }

    return BDMF_ERR_OK;
}

bcmos_errno drv_qm_init(dpi_params_t *dpi_params, bcmos_bool no_ddr)
{
    bcmos_errno rc = BCM_ERR_OK;
    /* enable the following bit interuppts: 
        9 -  qm_fpm_pool_size_nonexistent
        15 - qm_total_byte_cnt_underrun
        16 - qm_total_pkt_cnt_underrun
        23 - qm_copy_plen_zero
    */
    uint32_t qm_intr_ctrl_word = (1<<9) | (1<<15) | (1<<16) | (1<<23);

    log_id_qm = bcm_dev_log_id_register("qm_log", DEV_LOG_LEVEL_INFO, DEV_LOG_ID_TYPE_BOTH);

    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, log_id_qm, "FPM DDR base=0x%i\n", FPM_DDR_BASE_ADDRESS);

    {
        
        /* Init all queue contexts 
           on OLT, the DROP_ALL profile is in profileIx = 0 -> the HW default is fine
           on ONU, DROP_ALL = 15 -> we need to set all the queues to make sure they're disabled at the time they're getting manipulated */
        {
            qm_q_context q_context = {};
            qm_wred_profile_cfg wred_cfg = {};
            int queue_idx;

            rc = rc ? rc : ag_drv_qm_wred_profile_cfg_set(QM_WRED_PROFILE_DROP_ALL, &wred_cfg);
            wred_cfg.flw_ctrl_en0 =  0;
            wred_cfg.flw_ctrl_en1 =  0;
            wred_cfg.min_thr0 = QM_WRED_PROFILE_CPU_RX_THR_MIN;
            wred_cfg.min_thr1 = QM_WRED_PROFILE_CPU_RX_THR_MAX;
            wred_cfg.max_thr0 = QM_WRED_PROFILE_CPU_RX_THR_MIN;
            wred_cfg.max_thr1 = QM_WRED_PROFILE_CPU_RX_THR_MAX;
            rc = rc ? rc :  ag_drv_qm_wred_profile_cfg_set(QM_WRED_PROFILE_CPU_RX, &wred_cfg);

            q_context.wred_profile = QM_WRED_PROFILE_DROP_ALL;
            for (queue_idx=0; queue_idx < NUM_QUEUES_QM0; queue_idx++)
            {
                rc = rc ? rc : ag_drv_qm_q_context_set(queue_idx, &q_context);
            }
        }

        /* general control */
        {
            qm_general_ctrl general_ctrl = {};
            rc = rc ? rc : ag_drv_qm_general_ctrl_get(&general_ctrl);
            general_ctrl.wred_disable = 0; // activate drop function in case of wred
            general_ctrl.ddr_pd_congestion_disable = 0; // was 1 to be discussed with Asaf/Amir
            general_ctrl.ddr_occupancy_disable = 0; // was 1 to be discussed with Asaf/Amir
            general_ctrl.ddr_fpm_congestion_disable = 0;
            general_ctrl.fpm_ug_disable = 0; /* enable buff_mng */
            general_ctrl.queue_occupancy_ddr_copy_decision_disable = 0;
            general_ctrl.psram_occupancy_ddr_copy_decision_disable = 0;
            general_ctrl.close_aggregation_on_timeout_disable = 0;
            /*general_ctrl.fpm_congestion_buf_release_mechanism_disable = 1;*/ // not used in RTL 11/27/
            general_ctrl.fpm_ug_flow_ctrl_disable = 1;
            /* when 0 exclusive packets can be dropped
               Set it to one to use DDR for exclusive traffic even if the bufmng
               does not give any buffer
            */
            general_ctrl.exclusive_dont_drop = 1;
            general_ctrl.fpm_buffer_global_res_enable = 1; /* enables usage of per queue FPM reservation profile */
            rc = rc ? rc : ag_drv_qm_general_ctrl_set(&general_ctrl);
        }
        
        /* general control2 */
        {
            qm_global_cfg_qm_general_ctrl2 global_cfg_qm_general_ctrl2 = {};
            rc = rc ? rc : ag_drv_qm_global_cfg_qm_general_ctrl2_get(&global_cfg_qm_general_ctrl2);
            global_cfg_qm_general_ctrl2.egress_accumulated_cnt_pkts_read_clear_enable = 0;
            global_cfg_qm_general_ctrl2.egress_accumulated_cnt_bytes_read_clear_enable = 0;
            global_cfg_qm_general_ctrl2.bufmng_en_or_ug_cntr = 1;
            global_cfg_qm_general_ctrl2.qm_is_upstream = 0;
            global_cfg_qm_general_ctrl2.mixed_copy_queue_en = 1;
            global_cfg_qm_general_ctrl2.esbpm_empty_bp_en = 0; //disable or enable backpressure on empty ESBPM?
            rc = rc ? rc : ag_drv_qm_global_cfg_qm_general_ctrl2_set(&global_cfg_qm_general_ctrl2);
        }

        /* esbpm setting */
#define ESBPM_SIZE  0x4000  /* should be 0x4000 = 16k */
        ag_drv_qm_global_cfg_esbpm_empty_thr_set(ESBPM_SIZE-0x200); // empty means "epsram almost full". 0x4000 is size of EPSRAM (512 byte blocks)
        ag_drv_qm_global_cfg_esbpm_high_thr_set(0x100); //smooth handling will kick in from high, to enable dynamic decision, high TH needs to be low
        ag_drv_qm_global_cfg_esbpm_drop_high_thr_set(ESBPM_SIZE-0x100); 

        {
            /* set new smooth modes :
             *   -> keep lvl3 = 100% to DDR
             *   -> user smoothing when above threshold and not below
             */
            uint32_t spare_config = 0;
            ag_drv_qm_qm_eng_spare_config_get(0, &spare_config);
#define SMOOTH_MODE_USE_LVL3 (1<<16)
#define SMOOTH_MODE_USE_SMOOTHING_ABOVE_THRESHOLD (1<<17)

            spare_config |= SMOOTH_MODE_USE_SMOOTHING_ABOVE_THRESHOLD;
             
            ag_drv_qm_qm_eng_spare_config_set(0, spare_config);
        }
        

        
        {   // configure smooth EPSRAM-DDR transition params
            /* queue filling  < threshold => 100% to EPSRAM 
               0-25% EPSRAM filling level => 0% to DDR
               25% - 75% EPSRAM filling level => 25% to DDR
               75% - 93.75% EPSRAM filling level => 87.5% to DDR
               93.75% - 100% EPSRAM filling level ==> 100% to DDR
            */ 
            qm_global_cfg_ddr_copy_decision_smooth_thr global_cfg_ddr_copy_decision_smooth_thr = { 
                                                    .level_0 = 0,      // 0
                                                    .level_1 = 2,      // 2/8
                                                    .level_2 = 7,      // 7/8
                                                    .glbl_esbpm_en = SMOOTH_GLOBAL_EN,
                                                    .esbpm_lvl_0 = 4,   //  4/16
                                                    .esbpm_lvl_1 = 12,  // 12/16
                                                    .esbpm_lvl_2 = 15}; // 15/16
            rc = rc ? rc : ag_drv_qm_global_cfg_ddr_copy_decision_smooth_thr_set(&global_cfg_ddr_copy_decision_smooth_thr);
        }

        /* per queue protection to avoid too many PD on a single queue*/
        rc = rc ? rc : ag_drv_qm_qm_pd_cong_ctrl_set(0x1fffe);

        /* clear counters */
        {
            bcmos_bool mem_init_done = BCMOS_FALSE, dqm_mem_init_done = BCMOS_FALSE, egr_pop_mem_init_done = BCMOS_FALSE, pdfifo_mem_init_done = BCMOS_FALSE;
#if defined(CONFIG_BRCM_QEMU_NO_INDIRECT)
            bcmos_bool wait_for_hw = 0;
#elif defined(SIMULATION_BUILD)
            bcmos_bool wait_for_hw = sim_platform_using_emu() && sim_platform_shmem_get_emu_available_from_name("QM",0,"REGS");
#else
            bcmos_bool wait_for_hw = 1;
#endif    
            rc = rc ? rc : ag_drv_qm_global_cfg_mem_auto_init_set(1, 7, 4, 0);
            while ((!mem_init_done  || !dqm_mem_init_done || !egr_pop_mem_init_done || !pdfifo_mem_init_done) && wait_for_hw)
            {
#if CHIP_VER >= RDP_GEN_101
                qm_global_cfg_mem_auto_init_sts global_cfg_mem_auto_init_sts = {};
                ag_drv_qm_global_cfg_mem_auto_init_sts_get(&global_cfg_mem_auto_init_sts);
                mem_init_done = global_cfg_mem_auto_init_sts.mem_init_done;
                dqm_mem_init_done = global_cfg_mem_auto_init_sts.dqm_mem_init_done;
                egr_pop_mem_init_done = global_cfg_mem_auto_init_sts.egr_pop_mem_init_done;
                pdfifo_mem_init_done = global_cfg_mem_auto_init_sts.pdfifo_mem_init_done;
#else
                ag_drv_qm_global_cfg_mem_auto_init_sts_get(&mem_init_done, &dqm_mem_init_done, &egr_pop_mem_init_done, &pdfifo_mem_init_done);
#endif
                bcmos_usleep(1*BCM_HW_POLL_INTERVAL_US);
            }
        }

        /* DBR/GHOST BW report start queue */
        rc= rc ? rc : drv_qm_dbr_counters_init(MAC_TYPE_XEPON, rdpa_speed_10g);
        
        /* FPM control */
        {
            qm_fpm_ctrl fpm_ctrl = {};
            rc = rc ? rc : ag_drv_qm_fpm_ctrl_get(&fpm_ctrl);
            fpm_ctrl.fpm_pool_bp_enable = 0;
            fpm_ctrl.fpm_congestion_bp_enable = 0;
            /*fpm_ctrl.fpm_prefetch_granularity = 0;*/ // fpm_pool_resolution_qm_bufsize_reg_val[fpm_pool_resolution_index];

            fpm_ctrl.fpm_prefetch_min_pool_size = dpi_params->fpm_buf_size>>10; /* div by 1024 */

            fpm_ctrl.fpm_elementary_token_sel = 1; /* Redwood mode */
            rc = rc ? rc : ag_drv_qm_fpm_ctrl_set(&fpm_ctrl);
#if 0 /* FIXME */
            rc = rc ? rc : ag_drv_qm_cm_cfg_ddr_burst_congestion_thrsh_excl_set(16000); /* buffer has 16k entries – this leaves 384 for exclusive traffic */
            rc = rc ? rc : ag_drv_qm_cm_cfg_ddr_burst_congestion_thrsh_high_set(14000); /* above 14000, normal (low) priority traffic will be dropped,
                                                                                        ** high and exclusive will pass.*/
#endif            
            /* aggregation control */
            rc = rc ? rc : ag_drv_qm_global_cfg_aggregation_ctrl_set(2048 /* max_agg_bytes (register not used) */, 63 /* max_agg_pkts*/, 32 /* min_agg_pkt_size - including EH - no aggregation if packet is smaller */);
            
            /* aggregation timer control prescaler - aggr timeout - pd occupancy
             * enable occupancy value
             * timeout = (1<<prescaler) * number_unit [usecs]
             * note number of unit is between 0-15
             *      prescaler is 3 bits  ==> should be at least 3 usecs => a value of
             * select a prescaler of 2kCycles (value 1) and select a timeout
             * of 4 which gives a 8 usecs timeout. 
             * Max timeout 2*15 => 30 usecs (we have enough flexibility to
             * increase the prescaler).
             */
            rc = rc ? rc : ag_drv_qm_global_cfg_qm_aggregation_timer_ctrl_set(2, 8, 1, 5);
            rc = rc ? rc : ag_drv_qm_global_cfg_qm_agg_to_timer_cfg_set(1, 1, 1, 1);
            {
                qm_qm_agg_to_gsu_cfg  cfg;
                cfg.val0 = 4;
                cfg.timer0 = 0;
                cfg.val1 = 4;
                cfg.timer1 = 0;
                cfg.val2 = 4;
                cfg.timer2 = 0;
                cfg.val3 = 4;
                cfg.timer3 = 0;
                rc = rc ? rc : ag_drv_qm_qm_agg_to_gsu_cfg_set(0, &cfg);
                rc = rc ? rc : ag_drv_qm_qm_agg_to_gsu_cfg_set(1, &cfg);
                rc = rc ? rc : ag_drv_qm_qm_agg_to_gsu_cfg_set(2, &cfg);
            }
            
        }

        /* aggregation profile */
        {
            int profile_idx;
            qm_aggregation_profile_cfg aggr_prof = {};
            aggr_prof.close_on_ecn_enable = 1;
            aggr_prof.ecn_mode = 1;
            aggr_prof.max_pkt = 0x3F;
            aggr_prof.soft_en = 1;
            for (profile_idx=0;profile_idx<QM_AGGR_PROFILE_NUM;profile_idx++)
            {
                aggr_prof.short_queue_thr = qm_aggr_profiles[profile_idx].short_queue_thr;
                aggr_prof.max_bytes_short_queue = QM_AGGR_MAX_SIZE;
                aggr_prof.max_bytes_long_queue  = QM_AGGR_MAX_SIZE;
                aggr_prof.max_gap_short_queue = QM_AGGR_MAX_SIZE - qm_aggr_profiles[profile_idx].target_bytes_short_queue;
                aggr_prof.max_gap_long_queue  = QM_AGGR_MAX_SIZE - qm_aggr_profiles[profile_idx].target_bytes_long_queue;
                ag_drv_qm_aggregation_profile_cfg_set(profile_idx, &aggr_prof);
            }
        }
        
        /* AQM timestamp resolution profile */
        rc = rc ? rc : ag_drv_qm_timestamp_res_profile_set(qm_aqm_ts_profile_idx_128, GET_TIMESTAMP_RESOLUTION(qm_aqm_ts_profile_idx_128));
        rc = rc ? rc : ag_drv_qm_timestamp_res_profile_set(qm_aqm_ts_profile_idx_256, GET_TIMESTAMP_RESOLUTION(qm_aqm_ts_profile_idx_256));
        rc = rc ? rc : ag_drv_qm_timestamp_res_profile_set(qm_aqm_ts_profile_idx_1024, GET_TIMESTAMP_RESOLUTION(qm_aqm_ts_profile_idx_1024));

        /* copy decision profile (profile 7 is reserved to flag force to DDR) */
        {
            int profile_idx;
            for (profile_idx=0;profile_idx<QM_COPY_DEC_PROFILE_NUM;profile_idx++)
            {  
     	        rc = rc ? rc : ag_drv_qm_copy_decision_profile_set(profile_idx, qm_copy_dec_profiles[profile_idx].queue_occupancy_thr/*threshold to force ddr*/, FADT_EN, SMOOTH_QUEUE_EN);
#if FADT_EN
                rc = rc ? rc : ag_drv_qm_copy_decision_fadt_profile_set(profile_idx, qm_copy_dec_profiles[profile_idx].fadt_min_thr, qm_copy_dec_profiles[profile_idx].fadt_adjust_factor);
#endif
            }
        }

        /* set up buffer manager tree and populate thresholds */
        drv_bufmng_init(); 

        rc = rc ? rc : update_fpm_budget();

        {
            int profile_idx;
            for (profile_idx = 0; profile_idx < QM_MBR_PROFILE__NUM_OF; profile_idx++)
              rc = rc ? rc : ag_drv_qm_fpm_buffer_reservation_data_set( profile_idx, 0, 0);
        }

        /* Noam TODO: EPSRAM base address */

        /* DDR congestion control - burst buffer congestion control */
        {
            /*
            ddr_cong_ctrl.ddr_pd_congestion_drop_enable = BCMOS_FALSE; // not relevant anymore 
            ddr_cong_ctrl.ddr_pipe_lower_thr = 100; // not relevant anymore 
            ddr_cong_ctrl.ddr_pipe_higher_thr = 120; // fifo has 192 entries -
                                                     // Amir advise to use 180
                                                     // here - 120 in noam scripts
            */            
            ag_drv_qm_ddr_cong_ctrl_set(BCMOS_FALSE, 100, 120);
        }
        
        /* FPM user group configuration => can likely be removed as we are using bufMng */
        {
            qm_fpm_ug_thr fpm_ug_thr = {};
            fpm_ug_thr.lower_thr = 8*1024;
            fpm_ug_thr.mid_thr = 8*1024;
            fpm_ug_thr.higher_thr = 8*1024;
            rc = rc ? rc : ag_drv_qm_fpm_ug_thr_set(0, &fpm_ug_thr);
            fpm_ug_thr.lower_thr = 24*1024;
            fpm_ug_thr.mid_thr = 24*1024;
            fpm_ug_thr.higher_thr = 24*1024;
            rc = rc ? rc : ag_drv_qm_fpm_ug_thr_set(1, &fpm_ug_thr);
            fpm_ug_thr.lower_thr = 8*1024;
            fpm_ug_thr.mid_thr = 8*1024;
            fpm_ug_thr.higher_thr = 8*1024;
            rc = rc ? rc : ag_drv_qm_fpm_ug_thr_set(2, &fpm_ug_thr);
            fpm_ug_thr.lower_thr = 24*1024;
            fpm_ug_thr.mid_thr = 24*1024;
            fpm_ug_thr.higher_thr = 24*1024;
            rc = rc ? rc : ag_drv_qm_fpm_ug_thr_set(3, &fpm_ug_thr);
        }
        
        /* FPM/MPM enhancement pool sizes */
        {
            /* dpi_params used during test:
               fpm_buf_size = 1K
               fpm_pool_size_tokens_set = 0x01020414
               -> pool_0 = 20K -> enough for jumbo
               -> most packets are aggregated, and should arrive in pool_2 = 2K = max_agg_size
            */
            int fpm_min_pool_size_bytes = dpi_params->fpm_buf_size;
            int pool_0_tokens = (dpi_params->fpm_pool_size_tokens_set >>  0) &0xFF;
            int pool_1_tokens = (dpi_params->fpm_pool_size_tokens_set >>  8) &0xFF;
            int pool_2_tokens = (dpi_params->fpm_pool_size_tokens_set >> 16) &0xFF;
            int pool_3_tokens = (dpi_params->fpm_pool_size_tokens_set >> 24) &0xFF;
            uint16_t pool_0_size_bytes = (fpm_min_pool_size_bytes * pool_0_tokens > 0x3fff) ? 0x3fff : fpm_min_pool_size_bytes * pool_0_tokens;
            uint16_t pool_1_size_bytes = (fpm_min_pool_size_bytes * pool_1_tokens > 0x3fff) ? 0x3fff : fpm_min_pool_size_bytes * pool_1_tokens;
            uint16_t pool_2_size_bytes = (fpm_min_pool_size_bytes * pool_2_tokens > 0x3fff) ? 0x3fff : fpm_min_pool_size_bytes * pool_2_tokens;
            uint16_t pool_3_size_bytes = (fpm_min_pool_size_bytes * pool_3_tokens > 0x3fff) ? 0x3fff : fpm_min_pool_size_bytes * pool_3_tokens;
            rc = rc ? rc : ag_drv_qm_global_cfg_fpm_mpm_enhancement_pool_size_tokens_set(pool_0_tokens, pool_1_tokens, pool_2_tokens, pool_3_tokens);
            rc = rc ? rc : ag_drv_qm_global_cfg_fpm_mpm_enhancement_pool_0_1_size_byte_set(pool_0_size_bytes, pool_1_size_bytes);
            rc = rc ? rc : ag_drv_qm_global_cfg_fpm_mpm_enhancement_pool_2_3_size_byte_set(pool_2_size_bytes, pool_3_size_bytes);
        }
        
        /* BBH TX FIFO address */
        rc = rc ? rc : ag_drv_qm_global_cfg_bbhtx_fifo_addr_set(QM_BBHTX_REQ_ADDR, QM_BBHTX_REQ_OTF);

        /* copy machine configuration */
        {
            int epsram_index = NUM_OF_INGRESS_LAYOUT_BLOCKS*NUM_OF_CHANNELS_PER_INGRESS*2;
            uint64_t psram_addr = xrdp_virt2phys(&RU_BLK(PSRAM_MEM), epsram_index) ;

            rc = rc ? rc : ag_drv_qm_cm_cfg_cm_source_id_set(BB_ID_QMCOPY0_CMNCOPY0_COMMON0_HALF0_ID);
            rc = rc ? rc : ag_drv_qm_cm_cfg_epsram_base_addr_set(psram_addr>>8); //analogue to IPSRAM in _bbh_tx_copy_init
        }
        
        {
            int bbh_tx_id;
            for (bbh_tx_id = 0; bbh_tx_id < NUM_OF_BBHTX_COPY; bbh_tx_id++) 
            {
                int bbhtx_abs_idx = bbh_tx_id;
                int ipsram_index, ipsram_base_add;
                crdp_ds_cmn_bbh_tx_common_configurations_sbpmcfg sbpm_cfg = {};
                crdp_ds_cmn_bbh_tx_common_configurations_general_cfg gen_cfg;
                
                ipsram_index = ((bbh_tx_id/NUM_OF_CHANNELS_PER_INGRESS) * NUM_OF_CHANNELS_PER_INGRESS*2) + (bbhtx_abs_idx%NUM_OF_CHANNELS_PER_INGRESS);
                ipsram_base_add = xrdp_virt2phys(&RU_BLK(PSRAM_MEM), ipsram_index);

                
                rc = rc ? rc : ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_sbpmcfg_get(bbhtx_abs_idx, &sbpm_cfg);
                sbpm_cfg.second_bn_dis = 1;
                sbpm_cfg.mc_type_3 = 1;
                sbpm_cfg.mc_type_2 = 0;
                sbpm_cfg.second_bn_dis = 0;
                
                rc = rc ? rc : ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_sbpmcfg_set(bbhtx_abs_idx, &sbpm_cfg);

                ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_general_cfg_get(bbhtx_abs_idx, &gen_cfg);
                gen_cfg.takedflt = 0;
                gen_cfg.disfecrdtchk = 1;
                ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_general_cfg_set(bbhtx_abs_idx, &gen_cfg);

                
                rc = rc ? rc : ag_drv_crdp_ds_cmn_bbh_tx_mac_type_set(bbhtx_abs_idx, 0, BBHTX_MAC_TYPE_QM);
                rc = rc ? rc : ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_tmbasel_set(bbhtx_abs_idx, 2, ipsram_base_add); /*   only entry 2 (offset #16) is relevant in copy */
                rc = rc ? rc : ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_pdrnrcfg_set(bbhtx_abs_idx, 0, 0, 0, BB_ID_QMCOPY0_CMNCOPY0_COMMON0_HALF0_ID);
                rc = rc ? rc : ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_reorderfifosize_set(bbhtx_abs_idx, 0, 0x80);
                rc = rc ? rc : ag_drv_crdp_ds_cmn_bbh_tx_common_configurations_ubuscredits_set(bbhtx_abs_idx, 0, 0x20);
                rc = rc ? rc : ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pd_byte_th_en_set(bbhtx_abs_idx, 0, 0, 1);
                rc = rc ? rc : ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_pdsize_set(bbhtx_abs_idx, 0, 63); // use all available space in bbhtx fifo, to give qm-cp option to increase nr of credits. No proof yet that increasing nr of credits improves throughput.
                rc = rc ? rc : ag_drv_crdp_ds_cmn_bbh_tx_per_port_configurations_fe_credits_set(bbhtx_abs_idx, 0, 4, 17); // default value => so not really 

                rc = rc ? rc : ag_drv_qm_cm_cfg_cm_bbhtx_set(BB_ID_CPBBHTX0_COPY0_HALF0_ID, BBHTX_CMN_CREDITS,(1<<bbh_tx_id)); // limit the credit to avoid BB corruption inside the BBHtx 
            }
        }
        
        BCM_HW_USLEEP(1);
        rc = rc ? rc : ag_drv_qm_cm_cfg_cm_bbhtx_set(BB_ID_CPBBHTX0_COPY0_HALF0_ID, BBHTX_CMN_CREDITS,0); //taken from Noam's script

        {
            int i;
            for (i = 0; i < NUM_OF_QM_UBUS_REQUESTORS; i++)
            {
                rc = rc ? rc : ag_drv_qm_cm_cfg_ubus_credit_psr_set(i, 0xff, 1, 1);
                rc = rc ? rc : ag_drv_qm_cm_cfg_ubus_credit_ddr_set(i, 0x10, 0, 1);

            }
        }
        {
            qm_cm_cfg_addr_spreader addr_spreader = {};
            addr_spreader.num_active_dram = 2;
            addr_spreader.en_ddr = 1;
            addr_spreader.en_epsr = 1;
            addr_spreader.spare = 2;
            rc = rc ? rc : ag_drv_qm_cm_cfg_addr_spreader_set(&addr_spreader);
        }
        
        {
#ifdef DO_NOT_USE_DPI_PARAMS
            uint64_t ddr_address =  0x00000000;/* FIXME should come from a
                                                   global config
                                                   FPM_DDR_BASE_ADDRESS +
                                                   FPM_FPMINI_SIZE;
                                                */
#else
            uint64_t ddr_address = dpi_params->rdp_ddr_pkt_base_phys;
#endif
            rc = rc ? rc : ag_drv_qm_cm_cfg_fpm_base_addr_set((ddr_address >> 8));
        }
            
        rc = rc ? rc : ag_drv_qm_intr_ctrl_ier_set(qm_intr_ctrl_word);
    }

    /* bdmf_session_print(NULL, "drv_qm_init                         : number_of[ds:us:cpu_rx:sq] = [ %3d %3d %3d %3d ]\n",
        dpi_params->number_of_ds_queues, dpi_params->number_of_us_queues, dpi_params->number_of_cpu_rx_gsu_queues, dpi_params->number_of_service_queues); */

    return rc;
}


bcmos_errno drv_qm_init_rnr_group_cfg(tm_hw_info* hw_info, int gsu_idx, int num_queues_qm, int reset, uint8_t num_updatefifo_entries)
{
    bcmos_errno rc;
    
    qm_rnr_group_cfg rnr_group_cfg = {};

    int rnr_idx   = TM_RNR_IDX_FROM_GSU_IDX(gsu_idx);
    int rnr_image = GET_TM_RUNNER_IMAGE(rnr_idx);
    int rnr_bb_id = BB_ID_TM_RNR(rnr_idx);
    int rnr_relative_idx  = TM_RNR_RELATIVE_IDX_FROM_GSU_IDX(gsu_idx);
    int first_queue_qm = hw_info->queue_qm_base_address[QM_DS];
    int last_queue_qm  = hw_info->queue_qm_base_address[QM_DS] + QM_ROUNDUP(num_queues_qm,QM_DS) - 1;
    uint8_t qm_update_fifo_size;

    assert((hw_info->queue_qm_base_address[0] % QM_GRAN) == 0);
    
    if (reset)
    {
        return ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_0+gsu_idx, &rnr_group_cfg);
    }

    switch (num_updatefifo_entries)
    {
        case 1: qm_update_fifo_size = qm_update_fifo_size_1; break;
        case 2: qm_update_fifo_size = qm_update_fifo_size_2; break;
        case 4: qm_update_fifo_size = qm_update_fifo_size_4; break;
        case 8: qm_update_fifo_size = qm_update_fifo_size_8; break;
        default: return BCM_ERR_RANGE;
    }

    /* common */
    rnr_group_cfg.pd_fifo_size = hw_info->pd_fifo_size;
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size;
    rnr_group_cfg.rnr_bb_id = rnr_bb_id;
    rnr_group_cfg.gsu_bb_id = BB_ID_PDFIFO(gsu_idx < PDFIFO_0_NUM_GSU ? 0 : 1);
    rnr_group_cfg.rnr_enable = 1;

    bdmf_session_print(NULL, "QM  rnr group config[%i] :  rnrr_bb_id=%i gsu_bb_id = %i qm_update_fifo_size=%i num_entries=%i\n",
                       qm_rnr_group_0+gsu_idx, rnr_group_cfg.rnr_bb_id, rnr_group_cfg.gsu_bb_id, rnr_group_cfg.upd_fifo_size, num_updatefifo_entries);

    /* QM */
    rnr_group_cfg.upd_fifo_base = GET_OFFSET_UPDATE_FIFO_TABLE(rnr_image, QM_DS, rnr_relative_idx) >> 3;
    rnr_group_cfg.rnr_task = GET_UPDATE_FIFO_TASK_ID(rnr_image, QM_DS, rnr_relative_idx);
    rnr_group_cfg.start_queue = first_queue_qm;
    rnr_group_cfg.end_queue = last_queue_qm;
    rnr_group_cfg.pd_fifo_base = hw_info->pd_fifo_base_offset_qm_ds;
    rc = ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_0+gsu_idx, &rnr_group_cfg);

    rc = rc ? rc : _set_queue2gsu_cfg(qm_rnr_group_0+gsu_idx, first_queue_qm, last_queue_qm);

    return rc;
}

bcmos_errno drv_qm_init_rnr_group_cfg_nogsu(int32_t rnr_bb_id, int32_t rnr_task, int32_t first_queue_qm, int32_t last_queue_qm, int32_t pd_fifo_base, int32_t pd_fifo_log2_size, 
                                            int32_t upd_fifo_base, int32_t upd_fifo_size, int32_t rnr_group_idx, int32_t reset)
{
    bcmos_errno rc;
    qm_rnr_group_cfg rnr_group_cfg = {};
    uint8_t qm_update_fifo_size;

    assert((first_queue_qm % QM_GRAN) == 0);

    if (reset)
    {
        return ag_drv_qm_rnr_group_cfg_set(rnr_group_idx, &rnr_group_cfg);
    }

    switch (upd_fifo_size)
    {
        case 1: qm_update_fifo_size = qm_update_fifo_size_1; break;
        case 2: qm_update_fifo_size = qm_update_fifo_size_2; break;
        case 4: qm_update_fifo_size = qm_update_fifo_size_4; break;
        default: qm_update_fifo_size = qm_update_fifo_size_8; break;
    }


    /* common */
    rnr_group_cfg.pd_fifo_size = pd_fifo_log2_size-2;
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size;
    rnr_group_cfg.rnr_bb_id = rnr_bb_id;
    rnr_group_cfg.gsu_bb_id = rnr_bb_id;
    rnr_group_cfg.rnr_enable = 1;

    /* QM */
    rnr_group_cfg.upd_fifo_base = upd_fifo_base >> 3;
    rnr_group_cfg.rnr_task = rnr_task;
    rnr_group_cfg.start_queue = first_queue_qm;
    rnr_group_cfg.end_queue = last_queue_qm;
    rnr_group_cfg.pd_fifo_base = pd_fifo_base >> 3;
    rc = ag_drv_qm_rnr_group_cfg_set(rnr_group_idx, &rnr_group_cfg);

    rc = rc ? rc : _set_queue2gsu_cfg(rnr_group_idx, first_queue_qm, last_queue_qm);

    return rc;
}

uint32_t drv_qm_get_target_aggr_size_by_aggr_profile(uint8_t aggr_profile)
{
    assert(aggr_profile < QM_AGGR_PROFILE_NUM);
    return qm_aggr_profiles[aggr_profile].target_bytes_long_queue;
}

bcmos_errno drv_qm_init_q_context(uint16_t global_qm_q_idx, uint8_t wred_profile, rdd_aqm_type aqm_type, uint8_t aggr_profile, uint8_t copy_dec_profile, uint8_t res_profile, 
                                  uint8_t bufmng_counter_idx, uint8_t exclusive_priority, uint16_t spare_room_0, uint16_t spare_room_1, drv_qm_epon_overhead_cfg *epon_overhead_cfg)
{
    bcmos_errno rc;
    qm_q_context queue_cfg = {};

    queue_cfg.wred_profile = wred_profile;
    queue_cfg.timestamp_res_profile = drv_qm_get_timestamp_resolution_profile_idx(aqm_type);
    if (aggr_profile == QM_AGGR_PROF_DISABLED)
    {
        queue_cfg.aggregation_disable = 1;
        queue_cfg.aggregation_profile = 0;        
    }
    else
    {
        queue_cfg.aggregation_disable = 0;
        queue_cfg.aggregation_profile = aggr_profile;
    }

    /* spare_room_0 description in Reggae:
     *      Select 1 out of 8 headroom and tailroom pairs. if PDs SOP select is set to 1. This profile is chosen. */
    queue_cfg.spare_room_0 = spare_room_0;

    /* spare_room_1 description in Reggae:
     *      Select 1 out of 8 headroom and tailroom pairs. if PDs SOP select is set to 1. This profile is chosen.
     *      In case of an X/EPON queue these 3 bits are used as the following parameters for overhead calculations:
     *          802.1AE - bit 29
     *          SCI - bit 30
     *          FEC Enable - bit 31 */
    if (epon_overhead_cfg == NULL)
        queue_cfg.spare_room_1 = spare_room_1;
    else
        queue_cfg.spare_room_1 = (epon_overhead_cfg->_802_1ae_overhead) | 
                                 (epon_overhead_cfg->sci_overhead<<1) | 
                                 (epon_overhead_cfg->fec_overhead<<2);


#if 1 /* keep #if 1 to have an easy revert to previous settings */
    queue_cfg.ddr_copy_disable = (g_no_ddr ? 1 : 0);
    queue_cfg.copy_dec_profile = copy_dec_profile;
    /* bdmf_session_print(NULL, "MBR PROFILE FOR QM QUEUE [%d] = %d\n", global_qm_q_idx, res_profile);           */
    queue_cfg.res_profile = res_profile;
    queue_cfg.exclusive_priority = exclusive_priority;
    queue_cfg.fpm_ug_or_bufmng = bufmng_counter_idx;
#else
    queue_cfg.exclusive_priority = 1; /* all packets on this queue are considered as
                                         exclusive */
    queue_cfg.fpm_ug_or_bufmng = 7;
    // keep everything through ddr
    {
        qm_ddr_copy_mode_t qm_ddr_copy_mode = QM_DDR_COPY_MODE_1;

        if (qm_ddr_copy_mode == QM_DDR_COPY_MODE_0)
        {
            queue_cfg.ddr_copy_disable = 1;
            queue_cfg.copy_dec_profile = 0;
        }
        else if (qm_ddr_copy_mode == QM_DDR_COPY_MODE_1)
        {
            queue_cfg.ddr_copy_disable = 0;
            queue_cfg.copy_dec_profile = copy_dec_profile;
        }
    }
#endif
    /*bdmf_trace("QM Configuring phy queue idx = %i\n", global_qm_q_idx);*/
    rc = ag_drv_qm_q_context_set(global_qm_q_idx, &queue_cfg);

    return rc;
}


bcmos_errno drv_qm_set_wred_profile(uint16_t global_qm_q_idx, uint8_t wred_profile_id)
{
    qm_q_context q_context = {};
    bcmos_errno rc;

    rc = ag_drv_qm_q_context_get(global_qm_q_idx, &q_context);
    if (rc != 0)
        return rc;
        
    q_context.wred_profile = wred_profile_id;
    return ag_drv_qm_q_context_set(global_qm_q_idx, &q_context);
}

bcmos_errno drv_qm_set_ddr_copy_disable(uint16_t global_qm_q_idx, uint8_t ddr_copy_disable)
{
    qm_q_context q_context = {};
    bcmos_errno rc;

    rc = ag_drv_qm_q_context_get(global_qm_q_idx, &q_context);
    if (rc != 0)
        return rc;

    q_context.ddr_copy_disable = ddr_copy_disable;
    return ag_drv_qm_q_context_set(global_qm_q_idx, &q_context);
}

bcmos_errno drv_qm_wait_empty_queue(uint16_t global_qm_q_idx)
{
    bcmos_errno rc = BCM_ERR_OK;
    qm_total_valid_cnt total_valid_cnt = {};
    int max_count = 10000; //10ms, so > 5ms tick of tm service task
    ag_drv_qm_total_valid_cnt_get(global_qm_q_idx, &total_valid_cnt);
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, log_id_qm, "-> total_valid_cnt = %d|%d|%d|%d\n",total_valid_cnt.data[3],total_valid_cnt.data[2],total_valid_cnt.data[1],total_valid_cnt.data[0]);
    if (total_valid_cnt.data[0] == 0)
        return rc;

    while (max_count--)
    {
        BCM_HW_USLEEP(1);
        ag_drv_qm_total_valid_cnt_get(global_qm_q_idx, &total_valid_cnt);
        //bcmos_printf("-> total_valid_cnt = %d|%d|%d|%d\n",total_valid_cnt.data[3],total_valid_cnt.data[2],total_valid_cnt.data[1],total_valid_cnt.data[0]);
        if (total_valid_cnt.data[0] == 0)
            break;
    }

    if (max_count == 0)
    {
        BDMF_TRACE_ERR("Failed to drain queue[%d], still contains %d packets", global_qm_q_idx, total_valid_cnt.data[0]);                           
        rc = BCM_ERR_STATE;
    }
    
    return rc; 
}

bcmos_errno drv_qm_reset_pd_fifo_ptr(uint16_t global_qm_q_idx)
{
    return ag_drv_qm_pdfifo_ptr_set(global_qm_q_idx, 0, 0);
}

bcmos_errno drv_qm_set_aqm_enable(uint16_t global_qm_q_idx, uint8_t aqm_enable)
{
    bcmos_errno rc = BCM_ERR_OK;

    if (aqm_enable > 1)
    {
        return BCM_ERR_RANGE;
    }

    {
        uint8_t data = 0;
        uint8_t new_data = 0;
        
        rc = ag_drv_qm_egress_aqm_context_data_get(global_qm_q_idx, &data);
        new_data = (data & 0x7) | (aqm_enable<<3);
        if (new_data != data)
            rc = rc ? rc : ag_drv_qm_egress_aqm_context_data_set(global_qm_q_idx, new_data);
    }

    return rc;
}

bcmos_errno drv_qm_set_aqm_context(uint16_t global_qm_q_idx, uint8_t aqm_enable, rdd_aqm_type aqm_type)
{
    bcmos_errno rc = BCM_ERR_OK;
    uint8_t timestamp_res_profile = drv_qm_get_timestamp_resolution_profile_idx(aqm_type);

    if ((aqm_enable > 1) || (timestamp_res_profile > 7))
    {
        return BCM_ERR_RANGE;
    }

    {
        uint8_t data = (timestamp_res_profile & 0x7) | (aqm_enable<<3);
        rc = rc ? rc : ag_drv_qm_egress_aqm_context_data_set(global_qm_q_idx, data);
    }

    return rc;
}

bcmos_errno drv_qm_set_timestamp_res_profile(uint16_t global_qm_q_idx, rdd_aqm_type aqm_type)
{
    bcmos_errno rc = BCM_ERR_OK;
    uint8_t timestamp_res_profile = drv_qm_get_timestamp_resolution_profile_idx(aqm_type);
    qm_q_context q_context = {};

    if (timestamp_res_profile > 7)
    {
        return BCM_ERR_RANGE;
    }

    rc = rc ? rc : ag_drv_qm_q_context_get(global_qm_q_idx, &q_context);
    q_context.timestamp_res_profile = timestamp_res_profile;
    rc = rc ? rc : ag_drv_qm_q_context_set(global_qm_q_idx, &q_context);

    return rc;
}

static bcmos_errno _set_queue2gsu_cfg(int gsu_idx, int first_queue_qm_ds, int last_queue_qm_ds)
{
    bcmos_errno rc = BCM_ERR_OK;
    {
        int first_queue_block_idx = (first_queue_qm_ds/QM_GRAN);
        int last_queue_block_idx = (last_queue_qm_ds/QM_GRAN);
        int first_reg = first_queue_block_idx / 4; /* 4 gsu_idx per register */
        int last_reg = last_queue_block_idx / 4;
        int num_idx = last_queue_block_idx - first_queue_block_idx + 1;
        int reg_idx, count = 0;
        for (reg_idx = first_reg; reg_idx <= last_reg; reg_idx++)
        {
            qm_queue_queue2gsu queue2gsu_cfg = {};

            rc = rc ? rc : ag_drv_qm_queue_queue2gsu_get(reg_idx, &queue2gsu_cfg);

            if (((first_queue_block_idx%4 == 0) || (count == 1)) && (num_idx > 0))
            {
                queue2gsu_cfg.q2gsu0 = gsu_idx;
                queue2gsu_cfg.q2gsu0_vld = 1;
                num_idx--;
                count = 1;
            }
            if (((first_queue_block_idx%4 == 1) || (count == 1)) && (num_idx > 0))
            {
                queue2gsu_cfg.q2gsu1 = gsu_idx;
                queue2gsu_cfg.q2gsu1_vld = 1;
                num_idx--;
                count = 1;
            }   
            if (((first_queue_block_idx%4 == 2) || (count == 1)) && (num_idx > 0))
            {
                queue2gsu_cfg.q2gsu2 = gsu_idx;
                queue2gsu_cfg.q2gsu2_vld = 1;
                num_idx--;
                count = 1;
            }
            if (((first_queue_block_idx%4 == 3) || (count == 1)) && (num_idx > 0))
            {
                queue2gsu_cfg.q2gsu3 = gsu_idx;
                queue2gsu_cfg.q2gsu3_vld = 1;
                num_idx--;
                count = 1;
            }
            rc = rc ? rc : ag_drv_qm_queue_queue2gsu_set(reg_idx, &queue2gsu_cfg);
        }
    }

    return rc;
}

bcmos_errno drv_qm_set_queue_stats_mode(uint8_t drop_cnt_max_occupancy_enable, uint8_t drop_cnt_wred_drops)
{
    bcmos_errno rc;
    qm_general_ctrl general_ctrl = {};

    /* not supported on A0 */
    if (drop_cnt_max_occupancy_enable || drop_cnt_wred_drops)
        return BCM_ERR_NOT_SUPPORTED;

    rc = ag_drv_qm_general_ctrl_get(&general_ctrl);
    general_ctrl.drop_cnt_read_clear_pkts = 0;
    general_ctrl.drop_cnt_read_clear_bytes = 0; /* read_clear not supported by HW */
    general_ctrl.drop_cnt_max_occupancy_pkts_enable  = drop_cnt_max_occupancy_enable;
    general_ctrl.drop_cnt_max_occupancy_bytes_enable = drop_cnt_max_occupancy_enable;
    general_ctrl.drop_cnt_wred_drops = drop_cnt_wred_drops;
    rc = rc ? rc : ag_drv_qm_general_ctrl_set(&general_ctrl);

    return rc;
}

bcmos_errno drv_qm_get_queue_occupancy(uint16_t global_qm_q_idx, uint32_t *total_valid_bytes_counter)
{
    bcmos_errno rc;
    qm_total_valid_cnt total_valid_cnt = {};
    rc = ag_drv_qm_total_valid_cnt_get(global_qm_q_idx, &total_valid_cnt);
    *total_valid_bytes_counter = total_valid_cnt.data[1];
    return rc;
}

bcmos_errno drv_qm_get_queue_occupancy_ex(uint16_t global_qm_q_idx, uint32_t *pkt_cnt, uint32_t *byte_cnt)
{
    bcmos_errno rc;
    qm_total_valid_cnt total_valid_cnt = {};
    rc = ag_drv_qm_total_valid_cnt_get(global_qm_q_idx, &total_valid_cnt);
    *pkt_cnt = total_valid_cnt.data[0];
    *byte_cnt = total_valid_cnt.data[1];
    return rc;
}

/* mbr related functionality */
qm_mbr_profile mbr_profile[QM_MBR_PROFILE__NUM_OF];

bdmf_error_t drv_qm_fpm_buffer_reservation_profile_cfg(uint8_t profile_id, uint16_t token_threshold)
{
#if 0
    int p;
    bdmf_boolean epsram_or_ddr;
    uint32_t res_table_entry;

    for (p=0; p<QM_MBR_PROFILE__NUM_OF; p++)
    {
        ag_drv_qm_fpm_buffer_reservation_data_get(p, &res_table_entry, &epsram_or_ddr);
        bdmf_session_print(NULL, "MBR PROFILE TABLE[%d] = %d -- num q = %d\n", p, res_table_entry, mbr_profile[p].attached_ds_q_num);
    }
#endif    
    return ag_drv_qm_fpm_buffer_reservation_data_set(profile_id, token_threshold, 0);  
}

bdmf_error_t drv_qm_fpm_buffer_global_res_set(bdmf_boolean enable)
{
    bcmos_errno rc;
    qm_general_ctrl general_ctrl = {};
    rc = ag_drv_qm_general_ctrl_get(&general_ctrl);
    general_ctrl.fpm_buffer_global_res_enable = enable; /* enables usage of per queue FPM reservation profile */
    rc = rc ? rc : ag_drv_qm_general_ctrl_set(&general_ctrl);
    return rc;
}


#if 0  /* FIXME moved to CNPL ? */
bcmos_errno drv_qm_get_queue_counters(uint16_t global_qm_q_idx, qm_dual_counter_type_t type, qm_dual_counter *counters)
{
    bcmos_errno rc;
    switch(type)
    {
    case QM_DUAL_COUNTER_TYPE_DROP:
        {
            qm_drop_counters qm_counters = {};
            rc = ag_drv_qm_drop_counters_get(global_qm_q_idx, &qm_counters);
            /* packets: data0[31:4], bytes: { data0[3:0], data1[31:0]} */
            counters->packets = qm_counters.data[0] >> 4;
            counters->bytes = ((uint64_t)(qm_counters.data[0] & 0xf) << 32) | ((uint64_t)qm_counters.data[1]);
            break;
        }
    case QM_DUAL_COUNTER_TYPE_TX:
        {
            qm_accumulated_counter qm_counters = {};    
            rc = ag_drv_qm_accumulated_counter_get(global_qm_q_idx, &qm_counters);
            /* packets: data0[27:0], bytes: { data1[31:0], data0[31:28]} */
            counters->packets = qm_counters.data[0] & 0xfffffff;
            counters->bytes = ((uint64_t)qm_counters.data[0] >> 28) | ((uint64_t)qm_counters.data[1] << 4);
            break;
        }
    default:
        rc = BCM_ERR_NOT_SUPPORTED;
    }
    return rc;
}
#endif

uint8_t drv_qm_get_copy_decision_profile_idx(uint32_t queue_peak_rate)
{
    uint8_t profile_idx;
    for (profile_idx=0;profile_idx<QM_COPY_DEC_PROFILE_NUM;profile_idx++)
    {
        if (queue_peak_rate <= qm_copy_dec_profiles[profile_idx].max_queue_peak_rate)
            return profile_idx;
    }
    return (QM_COPY_DEC_PROFILE_NUM-1);
}




uint16_t QM_AQM_TIMESTAMP_PROFILE[] = {QM_AQM_TS_RESOLUTION_128, QM_AQM_TS_RESOLUTION_256, QM_AQM_TS_RESOLUTION_1024};

qm_aqm_ts_profile_idx_t drv_qm_get_timestamp_resolution_profile_idx(rdd_aqm_type aqm_type)
{
    if (aqm_type == AQM_TYPE_L4S)
        return qm_aqm_ts_profile_idx_128;
    else if ((aqm_type == AQM_TYPE_PI2) || (aqm_type == AQM_TYPE_PI2_CLASSIC))
        return qm_aqm_ts_profile_idx_256;
    else
        return qm_aqm_ts_profile_idx_1024;
}

uint32_t drv_qm_convert_us_to_timestamp_ticks(uint32_t time_in_us, rdd_aqm_type aqm_type)
{
    /* rounded down */
    qm_aqm_ts_profile_idx_t ts_resolution_profile = drv_qm_get_timestamp_resolution_profile_idx(aqm_type);
    uint32_t ts_resolution = GET_TIMESTAMP_RESOLUTION(ts_resolution_profile);
    return (time_in_us * UBUS_SLV_FREQ_IN_MHZ /* convert us to QM cycles */) /((1<<ts_resolution) * QM_AQM_CLK_COUNTER_CYCLE /* in QM cycles */);
}

uint32_t drv_qm_convert_timestamp_ticks_to_us(uint32_t timestamp_ticks, rdd_aqm_type aqm_type)
{
    /* rounded down */
    qm_aqm_ts_profile_idx_t ts_resolution_profile = drv_qm_get_timestamp_resolution_profile_idx(aqm_type);
    uint32_t ts_resolution = GET_TIMESTAMP_RESOLUTION(ts_resolution_profile);
    return (timestamp_ticks * ((1<<ts_resolution) * QM_AQM_CLK_COUNTER_CYCLE /* in QM cycles */)) / UBUS_SLV_FREQ_IN_MHZ /* convert QM cycles to us */;
}

bcmos_errno drv_qm_cli_sanity_get(bcmcli_session *session, const bcmcli_cmd_parm parm[], uint16_t nParms)
{
    qm_intr_ctrl_isr intr_ctrl_isr = {};
    uint32_t qm_illegal_pd_capture[4] = {};
    int idx;
    bcmos_errno rc = BCM_ERR_OK;

    {
        rc = ag_drv_qm_intr_ctrl_isr_get(&intr_ctrl_isr);

        if (!rc)
        {
            if (intr_ctrl_isr.qm_normal_queue_pd_no_credit)
            {
                bcmcli_print(session, "\n[Error] QM ; qm_normal_queue_pd_no_credit\n");
            }
            if (intr_ctrl_isr.qm_fpm_pool_size_nonexistent)
            {
                bcmcli_print(session, "\n[Error] QM ; qm_fpm_pool_size_nonexistent\n");
            }
            if (intr_ctrl_isr.qm_total_byte_cnt_underrun)
            {
                bcmcli_print(session, "\n[Error] QM ; qm_total_byte_cnt_underrun\n");
            }
            if (intr_ctrl_isr.qm_total_pkt_cnt_underrun)
            {
                bcmcli_print(session, "\n[Error] QM ; qm_total_pkt_cnt_underrun\n");
            }
            if (intr_ctrl_isr.qm_fpm_ug0_underrun)
            {
                bcmcli_print(session, "\n[Error] QM ; qm_fpm_ug0_underrun\n");
            }
            if (intr_ctrl_isr.qm_fpm_ug1_underrun)
            {
                bcmcli_print(session, "\n[Error] QM ; qm_fpm_ug1_underrun\n");
            }
            if (intr_ctrl_isr.qm_fpm_ug2_underrun)
            {
                bcmcli_print(session, "\n[Error] QM ; qm_fpm_ug2_underrun\n");
            }
            if (intr_ctrl_isr.qm_fpm_ug3_underrun)
            {
                bcmcli_print(session, "\n[Error] QM ; qm_fpm_ug3_underrun\n");
            }
        }

        for (idx = 0; idx < 4; idx++) 
        {
            rc = ag_drv_qm_qm_illegal_pd_capture_get(idx, &qm_illegal_pd_capture[idx]);
            if (rc)
                return rc;
            if (qm_illegal_pd_capture[0] || qm_illegal_pd_capture[1] || qm_illegal_pd_capture[2] || qm_illegal_pd_capture[3])
                bcmcli_print(session, "\n[Error] QM ; qm_illegal_pd_capture : idx %u : 0x%x 0x%x 0x%x 0x%x\n", idx,
                    qm_illegal_pd_capture[0], qm_illegal_pd_capture[1], qm_illegal_pd_capture[2], qm_illegal_pd_capture[3]);
        }
    }
    return rc;
}

#ifdef ENABLE_CLI
/*================================  CLI =======================================*/
/*
    Directory: /dEbug/qm
    Commands: print_counters

    Examples:
       /debug/qm/print_counters 0   - Print counter of qm_id 0
*/

/** Print counters of specified (bbh_id, channel_idx) entry
 * @param param[0] Input: qm_id 
 */
static bcmos_errno _cli_qm_print_counters(bcmcli_session *sess, const bcmcli_cmd_parm parm[], uint16_t nParms)
{
    bcmos_errno rc = BCM_ERR_OK;
    //uint8_t qm_id = parm[0].value.number;
    uint32_t counter = 0, i;

    ag_drv_qm_global_egress_drop_counter_get(&counter);
    bcmcli_print(sess, "global_egress_drop: %d\n", counter);
    ag_drv_qm_global_egress_aqm_drop_counter_get(&counter);
    bcmcli_print(sess, "global_egress_aqm_drop: %d\n", counter);
    ag_drv_qm_wred_drop_cnt_get(&counter);
    bcmcli_print(sess, "wred_drop: %d\n", counter);
    ag_drv_qm_fpm_congestion_drop_cnt_get(&counter);
    bcmcli_print(sess, "fpm_congestion_drop: %d\n", counter);
    ag_drv_qm_ddr_pd_congestion_drop_cnt_get(&counter);
    bcmcli_print(sess, "ddr_pd_congestion_drop: %d\n", counter);
    ag_drv_qm_ddr_byte_congestion_drop_cnt_get(&counter);
    bcmcli_print(sess, "ddr_byte_congestion_drop: %d\n", counter);
    ag_drv_qm_fpm_buffer_res_drop_cnt_get(&counter);
    bcmcli_print(sess, "fpm_buffer_res_drop: %d\n", counter);
    ag_drv_qm_qm_pd_congestion_drop_cnt_get(&counter);
    bcmcli_print(sess, "pd_congestion_drop: %d\n", counter);
    for (i = 0; i < 32; i++ )
    {
        ag_drv_qm_fpm_grp_drop_cnt_get(i, &counter);
        if (counter)
            bcmcli_print(sess, "fpm_grp_drop [%d]: %d\n", i, counter);
    }
    for (i = 0; i < 4; i++ )
    {
        ag_drv_qm_fpm_pool_drop_cnt_get(i, &counter);
        bcmcli_print(sess, "fpm_pool_drop [%d]: %d\n", i, counter);
    }
    return rc;
}

/*
    Directory: /dEbug/qm
    Commands: print_counters_per-queue

    Examples:
       /debug/qm/print_counters_per_queue 0 1   - Print counter of qm_id 0 queue 1
*/

/** Print counters of specified (bbh_id, channel_idx) entry
 * @param param[0] Input: qm_id 
 */
static bcmos_errno _cli_qm_print_counters_per_queue(bcmcli_session *sess, const bcmcli_cmd_parm parm[], uint16_t nParms)
{
    bcmos_errno rc = BCM_ERR_OK;
    //uint8_t qm_id = parm[0].value.number;
    uint16_t queue_id = parm[1].value.number;
    uint32_t counter = 0;
    qm_total_valid_cnt total_valid_cnt= {};
    qm_accumulated_counter accumulated_counter= {};
    qm_drop_counters drop_counters = {};
  

    ag_drv_qm_total_valid_cnt_get(queue_id, &total_valid_cnt);
    bcmcli_print(sess, "total_valid_cnt: [%d] [%d] [%d] [%d]\n", total_valid_cnt.data[0], total_valid_cnt.data[1], total_valid_cnt.data[2], total_valid_cnt.data[3]);
    ag_drv_qm_accumulated_counter_get(queue_id, &accumulated_counter);
    bcmcli_print(sess, "accumulated_counter: [%d] [%d]\n", accumulated_counter.data[0], accumulated_counter.data[1]);
    ag_drv_qm_dqm_valid_cnt_get(queue_id, &counter);
    bcmcli_print(sess, "dqm_valid_cnt: %d\n", counter);
    ag_drv_qm_drop_counters_get(queue_id, &drop_counters);
    bcmcli_print(sess, "drop_counters: [%d] [%d]\n", drop_counters.data[0], drop_counters.data[1]);
    return rc;
}

/** Create QM directory under deBug. Add commands 
*/
bcmos_errno rdp_drv_qm_debug_cli_init(void)
{
    if (debug_qm_cli_dir)
    {
        return BCM_ERR_OK;
    }
    
    debug_qm_cli_dir = bcmcli_dir_add(debug_cli_dir, "qm", "QM debug CLI commands", NULL);
    BCMOS_CHECK_RETURN_ERROR(!debug_qm_cli_dir, BCM_ERR_INTERNAL);

    BCMCLI_MAKE_CMD(debug_qm_cli_dir, "print_counters", "Print general QM counters",
                    _cli_qm_print_counters,
                    BCMCLI_MAKE_PARM("qm_id", "QM index", BCMCLI_PARM_UDECIMAL, 0)
                   );

    BCMCLI_MAKE_CMD(debug_qm_cli_dir, "print_counter_per_queue", "Print QM counters per queue",
                    _cli_qm_print_counters_per_queue,
                    BCMCLI_MAKE_PARM("qm_id", "QM index", BCMCLI_PARM_UDECIMAL, 0),
                    BCMCLI_MAKE_PARM("queue_idx", "Queue index", BCMCLI_PARM_UDECIMAL, 0)
                   );

    return BCM_ERR_OK;
}
#endif





/***************************************************************
 * Set of functions currently used by Redwood build and that need to be
 * implemented 
 ***********************************************************/


void drv_qm_drop_counter_clr(void)
{
}

/***************************************************************
 *  drv_qm_drop_stat_get - get QM statistics from HW
 *  INPUT PARAMS:
 *      qm_drop_stat - pointer to structure of QM drop statistics
 ***********************************************************/
int drv_qm_drop_stat_get(drv_qm_drop_cntr_t *qm_drop_stat)
{
    int rc, i;

    memset(qm_drop_stat, 0, sizeof(drv_qm_drop_cntr_t));
    rc = ag_drv_qm_wred_drop_cnt_get(&qm_drop_stat->qm_wred_drop);

    rc = ag_drv_qm_global_egress_aqm_drop_counter_get(&qm_drop_stat->aqm_drop);

    for (i = 0; i < NUM_OF_FPM_UG && !rc; i++)
        rc = ag_drv_qm_fpm_grp_drop_cnt_get(i, &qm_drop_stat->qm_fpm_grp_drop[i]);

    for (i = 0; i < NUM_OF_FPM_POOLS && !rc; i++)
        rc = ag_drv_qm_fpm_pool_drop_cnt_get(i, &qm_drop_stat->qm_fpm_prefetch_drop[i]);

    rc = rc ? rc : ag_drv_qm_fpm_congestion_drop_cnt_get(&qm_drop_stat->qm_fpm_cong_drop);
    rc = rc ? rc : ag_drv_qm_ddr_pd_congestion_drop_cnt_get(&qm_drop_stat->qm_ddr_pd_cong_drop);
    rc = rc ? rc : ag_drv_qm_ddr_byte_congestion_drop_cnt_get(&qm_drop_stat->qm_ddr_byte_cong_drop);
    rc = rc ? rc : ag_drv_qm_qm_pd_congestion_drop_cnt_get(&qm_drop_stat->qm_pd_cong_drop);
    rc = rc ? rc : ag_drv_qm_psram_egress_cong_drp_cnt_get(&qm_drop_stat->qm_psram_egress_cong_drop);
    return rc;
}

int drv_qm_cli_sanity_check(bdmf_session_handle session, bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    qm_intr_ctrl_isr intr_ctrl_isr = {};
    uint32_t pd;
    int rc,idx, err_cnt = 0;

#define CLI_SANITY_ERR(fmt, args...) \
    do { \
        bdmf_session_print(session, fmt, ## args); \
        err_cnt++; \
    } while(0)

    rc = ag_drv_qm_intr_ctrl_isr_get(&intr_ctrl_isr);

    if (!rc)
    {
        /* CRDP-specific interrupt checks - based on BCM6885 QM interrupt structure */
        if (intr_ctrl_isr.qm_timer_wraparound0)
        {
            CLI_SANITY_ERR("\nError:QM: qm_timer_wraparound0\n");
        }
        if (intr_ctrl_isr.qm_timer_wraparound1)
        {
            CLI_SANITY_ERR("\nError:QM: qm_timer_wraparound1\n");
        }
        if (intr_ctrl_isr.qm_timer_wraparound2)
        {
            CLI_SANITY_ERR("\nError:QM: qm_timer_wraparound2\n");
        }
        if (intr_ctrl_isr.qm_timer_wraparound3)
        {
            CLI_SANITY_ERR("\nError:QM: qm_timer_wraparound3\n");
        }
        if (intr_ctrl_isr.qm_normal_queue_pd_no_credit)
        {
            CLI_SANITY_ERR("\nError:QM: qm_normal_queue_pd_no_credit\n");
            LOG_EVENT(system_set, 0, ev_qm_normal_queue_pd_no_cred, 0);
        }
        if (intr_ctrl_isr.qm_non_valid_queue)
        {
            CLI_SANITY_ERR("\nError:QM: qm_non_valid_queue\n");
        }
        if (intr_ctrl_isr.qm_pd_congestion_drop)
        {
            CLI_SANITY_ERR("\nError:QM: qm_pd_congestion_drop\n");
        }
        if (intr_ctrl_isr.qm_esbpm_buf_cnt_negative)
        {
            CLI_SANITY_ERR("\nError:QM: qm_esbpm_buf_cnt_negative\n");
        }
        if (intr_ctrl_isr.qm_fpm_pool_size_nonexistent)
        {
            CLI_SANITY_ERR("\nError:QM: qm_fpm_pool_size_nonexistent\n");
            LOG_EVENT(system_set, 0, ev_qm_fpm_pool_size_nonexiste, 0);
        }
        if (intr_ctrl_isr.qm_exclusive_drop)
        {
            CLI_SANITY_ERR("\nError:QM: qm_exclusive_drop\n");
        }
        if (intr_ctrl_isr.qm_force_epsram_multicast_contradiction)
        {
            CLI_SANITY_ERR("\nError:QM: qm_force_epsram_multicast_contradiction\n");
        }
        if (intr_ctrl_isr.qm_total_byte_cnt_underrun)
        {
            CLI_SANITY_ERR("\nError:QM: qm_total_byte_cnt_underrun\n");
            LOG_EVENT(system_set, 0, ev_qm_total_byte_cnt_underrun, 0);
        }
        if (intr_ctrl_isr.qm_total_pkt_cnt_underrun)
        {
            CLI_SANITY_ERR("\nError:QM: qm_total_pkt_cnt_underrun\n");
            LOG_EVENT(system_set, 0, ev_qm_total_pkt_cnt_underrun, 0);
        }
        if (intr_ctrl_isr.qm_fpm_ug0_underrun)
        {
            CLI_SANITY_ERR("\nError:QM: qm_fpm_ug0_underrun\n");
            LOG_EVENT(system_set, 0, ev_qm_fpm_ug0_underrun, 0);
        }
        if (intr_ctrl_isr.qm_fpm_ug1_underrun)
        {
            CLI_SANITY_ERR("\nError:QM: qm_fpm_ug1_underrun\n");
            LOG_EVENT(system_set, 0, ev_qm_fpm_ug1_underrun, 0);
        }
        if (intr_ctrl_isr.qm_fpm_ug2_underrun)
        {
            CLI_SANITY_ERR("\nError:QM: qm_fpm_ug2_underrun\n");
            LOG_EVENT(system_set, 0, ev_qm_fpm_ug2_underrun, 0);
        }
        if (intr_ctrl_isr.qm_fpm_ug3_underrun)
        {
            CLI_SANITY_ERR("\nError:QM: qm_fpm_ug3_underrun\n");
            LOG_EVENT(system_set, 0, ev_qm_fpm_ug3_underrun, 0);
        }
        if (intr_ctrl_isr.qm_cnpl_drop_counter_intr)
        {
            CLI_SANITY_ERR("\nError:QM: qm_cnpl_drop_counter_intr\n");
        }
        if (intr_ctrl_isr.qm_copy_plen_zero)
        {
            CLI_SANITY_ERR("\nError:QM: qm_copy_plen_zero\n");
        }
        if (intr_ctrl_isr.qm_ingress_bb_unexpected_msg)
        {
            CLI_SANITY_ERR("\nError:QM: qm_ingress_bb_unexpected_msg\n");
        }
        if (intr_ctrl_isr.qm_egress_bb_unexpected_msg)
        {
            CLI_SANITY_ERR("\nError:QM: qm_egress_bb_unexpected_msg\n");
        }
        if (intr_ctrl_isr.qm_cnpl_accumulated_counter_intr)
        {
            CLI_SANITY_ERR("\nError:QM: qm_cnpl_accumulated_counter_intr\n");
        }
    }

    for (idx = 0; err_cnt && idx < 4; idx++) {
        rc = ag_drv_qm_qm_illegal_pd_capture_get(idx, &pd);
        if (rc)
            return rc;
        if (pd)
            bdmf_session_print(session, "\nError:QM: qm_illegal_pd_capture with idx %u : pd = %u = 0x%x\n", idx, pd, pd);
    }

    return rc;
}

int drv_qm_get_max_dynamic_queue_number(void)
{
    return QM_QUEUE_MAX_DYNAMIC_QUANTITY;
}

bdmf_error_t drv_qm_fpm_min_pool_get(uint16_t* fpm_min_pool_size)
{
    return 0;
}

int drv_qm_get_ds_start(void)
{
    return g_queue_locations.queue_ds_start;
}

int drv_qm_get_ds_end(void)
{
    return g_queue_locations.queue_ds_end;
}

int drv_qm_get_us_start(void)
{
    return g_queue_locations.queue_us_start;
}

int drv_qm_get_us_end(void)
{
    return g_queue_locations.queue_us_end;
}

int drv_qm_get_cpu_rx_gsu_start(void)
{
    return g_queue_locations.queue_cpu_rx_gsu_start;
}

int drv_qm_get_cpu_rx_gsu_end(void)
{
    return g_queue_locations.queue_cpu_rx_gsu_end;
}

int drv_qm_get_sq_start(void)
{
    return g_queue_locations.queue_service_start ;
}

int drv_qm_get_sq_end(void)
{
    return g_queue_locations.queue_service_end ;
}

void drv_qm_update_queue_tables(void)
{
    RDD_QUEUE_DYNAMIC_MNG_ENTRY_QM_QUEUE_US_START_WRITE_G(g_queue_locations.queue_us_start, RDD_GENERAL_QUEUE_DYNAMIC_MNG_TABLE_ADDRESS_ARR, 0);
    RDD_QUEUE_DYNAMIC_MNG_ENTRY_QM_QUEUE_US_END_WRITE_G(g_queue_locations.queue_us_end, RDD_GENERAL_QUEUE_DYNAMIC_MNG_TABLE_ADDRESS_ARR, 0);
    RDD_QUEUE_DYNAMIC_MNG_ENTRY_QM_QUEUE_DS_START_WRITE_G(g_queue_locations.queue_ds_start, RDD_GENERAL_QUEUE_DYNAMIC_MNG_TABLE_ADDRESS_ARR, 0);
    RDD_QUEUE_DYNAMIC_MNG_ENTRY_QM_QUEUE_DS_END_WRITE_G(g_queue_locations.queue_ds_end, RDD_GENERAL_QUEUE_DYNAMIC_MNG_TABLE_ADDRESS_ARR, 0);
    RDD_QUEUE_DYNAMIC_MNG_ENTRY_QM_QUEUE_SQ_START_WRITE_G(g_queue_locations.queue_service_start, RDD_GENERAL_QUEUE_DYNAMIC_MNG_TABLE_ADDRESS_ARR, 0);
}


int drv_qm_get_number_of_extra_mbr(void)
{
    return 0;
}

extern bdmf_boolean rdpa_is_epon_ae_mode(void);
int drv_qm_dbr_counters_init(int wantype, rdpa_speed_type speed)
{
    int rc;
    qm_epon_overhead_ctrl epon_counter_cfg = {};

    /* Set epon_cnt_start_queue. Must be a multiple of 128. */
    rc= ag_drv_qm_global_cfg_epon_overhead_ctrl2_set(drv_qm_get_us_start());

    /* DBR reporting counters init */
    rc = rc ? rc : ag_drv_qm_epon_overhead_ctrl_get(&epon_counter_cfg);

    if (wantype == MAC_TYPE_EPON)
        epon_counter_cfg.fec_ipg_length = QM_EPON_IPG_DEFAULT_LENGTH;
    else
        epon_counter_cfg.fec_ipg_length = 0;

    if (wantype == MAC_TYPE_XEPON)
    {
        if (rdpa_is_epon_ae_mode() && ((speed == rdpa_speed_1g) || (speed == rdpa_speed_2_5g)))
            epon_counter_cfg.epon_line_rate = 0;
        else
            epon_counter_cfg.epon_line_rate = 1;
    }
    else
        epon_counter_cfg.epon_line_rate = 0;

    rc = rc ? rc : ag_drv_qm_epon_overhead_ctrl_set(&epon_counter_cfg);

    /* From VLSI:
     *      Redwood’s PON MAC is not standard compliant as it doesn't round up packets when it decrements the status 
     *      counter on transmission. FW/QM shouldn’t round up packets in order to be consistent. 
     * So we don't set the gpon_dbr_ceil on Redwood A0 yet. */
#if 0
    if (wantype == MAC_TYPE_XGPON)
    {
        qm_drop_counters_ctrl drop_ctrl;
        rc = rc ? rc : ag_drv_qm_drop_counters_ctrl_get(&drop_ctrl);
        /* every packet length added ghost counters, QM round up to 4. */
        drop_ctrl.gpon_dbr_ceil = 1;
        rc = rc ? rc : ag_drv_qm_drop_counters_ctrl_set(&drop_ctrl);
    }
#endif

    return rc;
}
#ifdef USE_BDMF_SHELL

static bdmfmon_handle_t qm_dir;

static int _drv_qm_cli_print_not_empty_queues(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint16_t idx;
    qm_total_valid_cnt total_valid_cnt = {};
    uint32_t open_aggr;
    bdmf_error_t rc = BDMF_ERR_OK;

    bdmf_session_print(session, "\nprint non empty queues:\n");
    for (idx = 0; idx < NUM_QUEUES_QM0; idx++)
    {
        open_aggr = 0;
        if (is_qm_queue_aggregation_context_valid(idx))
        {
            open_aggr = 1;
            BDMF_TRACE_DBG("NON ZERO AGG CONTEXT - for queue %d\n", idx);
        }
        rc = ag_drv_qm_total_valid_cnt_get(idx, &total_valid_cnt);
        if (rc)
            break;
        if ((total_valid_cnt.data[0] + open_aggr) || total_valid_cnt.data[1])
        {
            bdmf_session_print(session, "index=%d, packets=%d, bytes=%d\n",
                idx, total_valid_cnt.data[0] + open_aggr, total_valid_cnt.data[1]);
        }
    }
    return rc;
}

static int _drv_qm_cli_wred_profile_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    static uint32_t wred_profile[] = {cli_qm_wred_profile_cfg};

    bdmf_session_print(session, "\nQM wred profile configurations:\n");
    HAL_CLI_PRINT_NUM_OF_LIST(session, qm, wred_profile, QM_MAX_NUM_OF_WRED_PROFILES);

    return BDMF_ERR_OK;
}

static int _drv_qm_cli_queue_cfg_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    static uint32_t queue_cfg[] = {cli_qm_q_context};

    bdmf_session_print(session, "\nQM queue configurations:\n");
    HAL_CLI_PRINT_NUM_OF_LIST(session, qm, queue_cfg, MAX_TX_QUEUES__NUM_OF);

    return BDMF_ERR_OK;
}

static int _drv_qm_cli_copy_decision_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    static uint32_t copy_profile[] = {cli_qm_copy_decision_profile};

    bdmf_session_print(session, "\nQM copy decision profile configurations:\n");
    HAL_CLI_PRINT_NUM_OF_LIST(session, qm, copy_profile, QM_MAX_COPY_DECISION_PROFILE);

    return BDMF_ERR_OK;
}

static int _drv_qm_cli_rnr_grp_cfg_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    static uint32_t rnr_grp[] = {cli_qm_rnr_group_cfg};

    bdmf_session_print(session, "\nQM runner group configurations:\n");
    HAL_CLI_PRINT_NUM_OF_LIST(session, qm, rnr_grp, qm_rnr_group_num);

    return BDMF_ERR_OK;
}

int drv_qm_cli_config_get(bdmf_session_handle session, bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    static uint32_t qm_cfg[] = {cli_qm_enable_ctrl, cli_qm_drop_counters_ctrl, cli_qm_global_cfg_aggregation_ctrl,
                                cli_qm_ddr_sop_offset, cli_qm_epon_overhead_ctrl, cli_qm_ddr_cong_ctrl,
                                cli_qm_qm_pd_cong_ctrl};
    static uint32_t fpm_ug_cfg[] = {cli_qm_fpm_ug_thr, cli_qm_fpm_pool_thr};
    static uint32_t fpm_cfg[] = {cli_qm_fpm_ctrl, cli_qm_global_cfg_fpm_coherent_base_addr};

    bdmf_boolean get_all_cfg = (bdmf_boolean)parm[0].value.number;

    bdmf_session_print(session, "\nQM global configurations:\n");
    HAL_CLI_PRINT_LIST(session, qm, qm_cfg);

    bdmf_session_print(session, "\nQM fpm configurations:\n");
    HAL_CLI_PRINT_LIST(session, qm, fpm_cfg);
    HAL_CLI_PRINT_NUM_OF_LIST(session, qm, fpm_ug_cfg, NUM_OF_FPM_UG);

    if (get_all_cfg)
    {
        _drv_qm_cli_wred_profile_get(session, parm, n_parms);
        _drv_qm_cli_queue_cfg_get(session, parm, n_parms);
        _drv_qm_cli_copy_decision_get(session, parm, n_parms);
        _drv_qm_cli_rnr_grp_cfg_get(session, parm, n_parms);
    }

    return 0;
}

int drv_qm_cli_debug_get(bdmf_session_handle session, bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmfmon_cmd_parm_t parm_;
    static uint32_t qm_debug[] = {
        cli_qm_good_lvl1_pkts_cnt, cli_qm_good_lvl1_bytes_cnt,
        cli_qm_good_lvl2_pkts_cnt, cli_qm_good_lvl2_bytes_cnt,
        cli_qm_copied_pkts_cnt, cli_qm_copied_bytes_cnt,
        cli_qm_agg_pkts_cnt, cli_qm_agg_bytes_cnt,
        cli_qm_agg_1_pkts_cnt, cli_qm_agg_2_pkts_cnt, cli_qm_agg_3_pkts_cnt, cli_qm_agg_4_pkts_cnt,
        cli_qm_wred_drop_cnt, cli_qm_fpm_congestion_drop_cnt,
        cli_qm_ddr_pd_congestion_drop_cnt, cli_qm_ddr_byte_congestion_drop_cnt,
        cli_qm_qm_pd_congestion_drop_cnt,
        cli_qm_ingress_stat, cli_qm_egress_stat, cli_qm_cm_stat, cli_qm_fpm_prefetch_stat,
        cli_qm_qm_connect_ack_counter, cli_qm_qm_ddr_wr_reply_counter, cli_qm_qm_ddr_pipe_byte_counter,
        cli_qm_ddr_cong_ctrl, cli_qm_fpm_pool_thr, cli_qm_fpm_ug_thr, cli_qm_rnr_group_cfg};
    static uint32_t fpm_ug_debug[] = {cli_qm_fpm_grp_drop_cnt};
    static uint32_t fpm_pool_debug[] = {cli_qm_fpm_pool_drop_cnt};

    bdmf_session_print(session, "\nQM debug information:\n");
    HAL_CLI_PRINT_LIST(session, qm, qm_debug);

    bdmf_session_print(session, "\nQM bufmng debug information:\n");
    HAL_CLI_PRINT_NUM_OF_LIST(session, qm, fpm_ug_debug, NUM_OF_FPM_UG);

    bdmf_session_print(session, "\nQM fpm pool debug information:\n");
    HAL_CLI_PRINT_NUM_OF_LIST(session, qm, fpm_pool_debug, NUM_OF_FPM_POOLS);

    bdmf_session_print(session, "\nQM fpm prefetch fifo status debug information:\n");
    parm_.value.unumber = cli_qm_fpm_prefetch_fifo0_status;
    bcm_qm_cli_get(session, &parm_, 1);
    parm_.value.unumber = cli_qm_fpm_prefetch_fifo1_status;
    bcm_qm_cli_get(session, &parm_, 1);
    parm_.value.unumber = cli_qm_fpm_prefetch_fifo2_status;
    bcm_qm_cli_get(session, &parm_, 1);
    parm_.value.unumber = cli_qm_fpm_prefetch_fifo3_status;
    bcm_qm_cli_get(session, &parm_, 1);

    bdmf_session_print(session, "\nQM cm common input fifo status debug information:\n");
    parm_.value.unumber = cli_qm_cm_common_input_fifo_status;
    bcm_qm_cli_get(session, &parm_, 1);

    bdmf_session_print(session, "\nQM cm rd pd fifo information:\n");
    parm_.value.unumber = cli_qm_cm_rd_pd_fifo_status;
    bcm_qm_cli_get(session, &parm_, 1);

    bdmf_session_print(session, "\nQM cm wr pd fifo information:\n");
    parm_.value.unumber = cli_qm_cm_wr_pd_fifo_status;
    bcm_qm_cli_get(session, &parm_, 1);

    bdmf_session_print(session, "\nQM pre cm fifo information:\n");
    parm_.value.unumber = cli_qm_pre_cm_fifo_status;
    bcm_qm_cli_get(session, &parm_, 1);

    return drv_qm_cli_sanity_check(session, parm, n_parms);
}

static int _drv_qm_read_print_pd(bdmf_session_handle session, const uint32_t *pd_data)
{
    uint8_t idx;
    uint32_t pd[4];

    for (idx = 0; idx < 4; idx++)
    {
        bdmf_session_print(session, "%3d:%2d 0x%08x\n", (32*(3-idx)+31), 32*(3-idx), pd_data[3-idx]);
        pd[idx] = __swap4bytes(pd_data[3-idx]);
    }
    dump_RDD_PROCESSING_TX_DESCRIPTOR(session, (unsigned char *)pd);

    return BDMF_ERR_OK;
}

static int _drv_qm_cli_print_captured_pd(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    qm_qm_ingress_processed_pd_capture ingress_pd = {};
    qm_qm_cm_processed_pd_capture cm_pd = {};
    uint32_t illegal_pd[4] = {};
    bdmf_error_t rc;
    int idx;

    bdmf_session_print(session, "\nQM last ingress processed PD captured:\n");
    rc = ag_drv_qm_qm_ingress_processed_pd_capture_get(0, &ingress_pd);
    if (!rc)
        _drv_qm_read_print_pd(session, ingress_pd.data);

    bdmf_session_print(session, "\nQM last illegal PD captured:\n");
    for (idx = 0; idx < 4; idx++)
        rc = rc ? rc : ag_drv_qm_qm_illegal_pd_capture_get(idx, &illegal_pd[idx]);
    if (!rc)
        _drv_qm_read_print_pd(session, illegal_pd);

    bdmf_session_print(session, "\nQM last copy machine processed PD captured:\n");
    rc = rc ? rc : ag_drv_qm_qm_cm_processed_pd_capture_get(0, &cm_pd);
    if (!rc)
        _drv_qm_read_print_pd(session, cm_pd.data);

    return rc;
}

static int _drv_qm_cli_print_flushed_queues(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_session_print(session, "flush_queues counter not available on CRDP\n");
    return BDMF_ERR_OK;
}

static int _qm_cli_qcfg_g_helper(uint16_t startAddr, uint16_t endAddr,
    bdmf_boolean disableCopy, bdmf_boolean forceCopy, bdmf_boolean aggregation_disable, uint16_t makeaction)
{
    qm_q_context cfg = {};
    uint16_t q_idx;
    bdmf_error_t err;

    for (q_idx = startAddr; q_idx <= endAddr; q_idx++)
    {
        err = ag_drv_qm_q_context_get(q_idx, &cfg);
        if (err)
            return err;
        cfg.ddr_copy_disable = (makeaction & (1 << QM_CNFG_G_DISABLE_COPY_TO_DDR_S)) ? disableCopy : cfg.ddr_copy_disable;
        if (makeaction & (1 << QM_CNFG_G_FORCE_COPY_TO_DDR_S))
            cfg.copy_dec_profile = forceCopy ? QM_COPY_DEC_PROFILE_COPY_TO_DDR : QM_COPY_DEC_PROFILE_LOW;
        cfg.aggregation_disable = (makeaction & (1 << QM_CNFG_G_DISABLE_AGGREGATION_S)) ? aggregation_disable : cfg.aggregation_disable;
        err = ag_drv_qm_q_context_set(q_idx, &cfg);
        if (err)
            return err;
    }
    return BDMF_ERR_OK;
}

static int _qm_cli_qcfg_g_disable_aggregation_handler(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_boolean us = (bdmf_boolean)parm[0].value.number;
    bdmf_boolean ds = (bdmf_boolean)parm[1].value.number;
    bdmf_error_t err = BDMF_ERR_OK;

    if (us)
    {
        err = _qm_cli_qcfg_g_helper(drv_qm_get_us_start(), drv_qm_get_us_end(), 0, 0,
            (bdmf_boolean)parm[2].value.number, 1 << QM_CNFG_G_DISABLE_AGGREGATION_S);
        if (err)
            return err;
    }
    if (ds)
    {
        err = _qm_cli_qcfg_g_helper(drv_qm_get_ds_start(), drv_qm_get_ds_end(), 0, 0,
            (bdmf_boolean)parm[2].value.number, 1 << QM_CNFG_G_DISABLE_AGGREGATION_S);
        if (err)
            return err;
    }
    return BDMF_ERR_OK;
}

static int _qm_cli_qcfg_g_copy_to_ddr_handler(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_boolean us = (bdmf_boolean)parm[0].value.number;
    bdmf_boolean ds = (bdmf_boolean)parm[1].value.number;
    bdmf_boolean sq = (bdmf_boolean)parm[2].value.number;
    bdmf_boolean disable_copy = (bdmf_boolean)parm[3].value.number;
    bdmf_boolean force_copy = (bdmf_boolean)parm[4].value.number;
    bdmf_error_t err = BDMF_ERR_OK;

    if (us)
    {
        err = _qm_cli_qcfg_g_helper(drv_qm_get_us_start(), drv_qm_get_us_end(),
            disable_copy, force_copy, 0, (1 << QM_CNFG_G_DISABLE_COPY_TO_DDR_S) | (1 << QM_CNFG_G_FORCE_COPY_TO_DDR_S));
        if (err)
            return err;
    }
    if (ds)
    {
        err = _qm_cli_qcfg_g_helper(drv_qm_get_ds_start(), drv_qm_get_ds_end(),
            disable_copy, force_copy, 0, (1 << QM_CNFG_G_DISABLE_COPY_TO_DDR_S) | (1 << QM_CNFG_G_FORCE_COPY_TO_DDR_S));
        if (err)
            return err;
    }
    if (sq)
    {
        err = _qm_cli_qcfg_g_helper(drv_qm_get_sq_start(), drv_qm_get_sq_end(),
            disable_copy, force_copy, 0, (1 << QM_CNFG_G_DISABLE_COPY_TO_DDR_S) | (1 << QM_CNFG_G_FORCE_COPY_TO_DDR_S));
        if (err)
            return err;
    }
    return BDMF_ERR_OK;
}

static int _qm_cli_force_copy_handler(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_boolean us = (bdmf_boolean)parm[0].value.number;
    bdmf_boolean ds = (bdmf_boolean)parm[1].value.number;
    bdmf_boolean sq = (bdmf_boolean)parm[2].value.number;
    bdmf_error_t err = BDMF_ERR_OK;

    if (us)
    {
        err = _qm_cli_qcfg_g_helper(drv_qm_get_us_start(), drv_qm_get_us_end(), 0, 1, 0, (1 << QM_CNFG_G_FORCE_COPY_TO_DDR_S));
        if (err)
            return err;
    }
    if (ds)
    {
        err = _qm_cli_qcfg_g_helper(drv_qm_get_ds_start(), drv_qm_get_ds_end(), 0, 1, 0, (1 << QM_CNFG_G_FORCE_COPY_TO_DDR_S));
        if (err)
            return err;
    }
    if (sq)
    {
        err = _qm_cli_qcfg_g_helper(drv_qm_get_sq_start(), drv_qm_get_sq_end(), 0, 1, 0, (1 << QM_CNFG_G_FORCE_COPY_TO_DDR_S));
        if (err)
            return err;
    }
    return BDMF_ERR_OK;
}

static int _qm_cli_dont_copy_handler(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_boolean us = (bdmf_boolean)parm[0].value.number;
    bdmf_boolean ds = (bdmf_boolean)parm[1].value.number;
    bdmf_boolean sq = (bdmf_boolean)parm[2].value.number;
    bdmf_error_t err = BDMF_ERR_OK;

    if (us)
    {
        err = _qm_cli_qcfg_g_helper(drv_qm_get_us_start(), drv_qm_get_us_end(), 1, 0, 0, (1 << QM_CNFG_G_DISABLE_COPY_TO_DDR_S));
        if (err)
            return err;
    }
    if (ds)
    {
        err = _qm_cli_qcfg_g_helper(drv_qm_get_ds_start(), drv_qm_get_ds_end(), 1, 0, 0, (1 << QM_CNFG_G_DISABLE_COPY_TO_DDR_S));
        if (err)
            return err;
    }
    if (sq)
    {
        err = _qm_cli_qcfg_g_helper(drv_qm_get_sq_start(), drv_qm_get_sq_end(), 1, 0, 0, (1 << QM_CNFG_G_DISABLE_COPY_TO_DDR_S));
        if (err)
            return err;
    }
    return BDMF_ERR_OK;
}

void drv_qm_cli_init(bdmfmon_handle_t driver_dir)
{
    ag_drv_qm_cli_init(driver_dir);
    if (!(qm_dir = bdmfmon_dir_find(driver_dir, "qm")))
        return;

    BDMFMON_MAKE_CMD_NOPARM(qm_dir, "wred", "wred profile configuration", _drv_qm_cli_wred_profile_get);
    BDMFMON_MAKE_CMD_NOPARM(qm_dir, "queue", "queue profile configuration", _drv_qm_cli_queue_cfg_get);
    BDMFMON_MAKE_CMD_NOPARM(qm_dir, "copy", "copy decision profile configuration", _drv_qm_cli_copy_decision_get);
    BDMFMON_MAKE_CMD_NOPARM(qm_dir, "rg", "runner group configuration", _drv_qm_cli_rnr_grp_cfg_get);
    BDMFMON_MAKE_CMD(qm_dir, "cfg_get", "qm configurations", (bdmfmon_cmd_cb_t)drv_qm_cli_config_get,
        BDMFMON_MAKE_PARM_ENUM_DEFVAL("full_cfg", "Print all configurations", bdmfmon_enum_bool_table, 0, "no"));
    BDMFMON_MAKE_CMD_NOPARM(qm_dir, "debug_get", "get debug information", (bdmfmon_cmd_cb_t)drv_qm_cli_debug_get);
    BDMFMON_MAKE_CMD_NOPARM(qm_dir, "sanity", "sanity check", (bdmfmon_cmd_cb_t)drv_qm_cli_sanity_check);
    BDMFMON_MAKE_CMD_NOPARM(qm_dir, "print_non_empty_queues", "print all non empty queues for debug",
        _drv_qm_cli_print_not_empty_queues);
    BDMFMON_MAKE_CMD_NOPARM(qm_dir, "print_flushed_queues", "print all RDP flushed packets per queue",
        _drv_qm_cli_print_flushed_queues);
    BDMFMON_MAKE_CMD_NOPARM(qm_dir, "print_captured_pd", "print packet descriptors captured by QM",
        _drv_qm_cli_print_captured_pd);
    BDMFMON_MAKE_CMD(qm_dir, "qcfg_g_disable_aggregation", "Configure group of queues(US or DS) to disable (or not) aggregation",
        _qm_cli_qcfg_g_disable_aggregation_handler,
        BDMFMON_MAKE_PARM_ENUM("US", "up stream queues", bdmfmon_enum_bool_table, 0),
        BDMFMON_MAKE_PARM_ENUM("DS", "dp stream queues", bdmfmon_enum_bool_table, 0),
        BDMFMON_MAKE_PARM_ENUM("disable_aggregation", "Disable aggregation", bdmfmon_enum_bool_table, 0));
    BDMFMON_MAKE_CMD(qm_dir, "qcfg_g_copy_to_ddr", "Configure group of queues(US or DS or SQ) to control copy to ddr",
        _qm_cli_qcfg_g_copy_to_ddr_handler,
        BDMFMON_MAKE_PARM_ENUM("US", "up stream queues", bdmfmon_enum_bool_table, 0),
        BDMFMON_MAKE_PARM_ENUM("DS", "dp stream queues", bdmfmon_enum_bool_table, 0),
        BDMFMON_MAKE_PARM_ENUM("SQ", "service queues", bdmfmon_enum_bool_table, 0),
        BDMFMON_MAKE_PARM_ENUM("disable_copy", "Disable copy to DDR", bdmfmon_enum_bool_table, 0),
        BDMFMON_MAKE_PARM_ENUM("force_copy", "Force copy to DDR", bdmfmon_enum_bool_table, 0));
    BDMFMON_MAKE_CMD(qm_dir, "force_copy", "Force copy to DDR for group of queues (US or DS or SQ)", _qm_cli_force_copy_handler,
        BDMFMON_MAKE_PARM_ENUM("US", "up stream queues", bdmfmon_enum_bool_table, 0),
        BDMFMON_MAKE_PARM_ENUM("DS", "dp stream queues", bdmfmon_enum_bool_table, 0),
        BDMFMON_MAKE_PARM_ENUM("SQ", "service queues", bdmfmon_enum_bool_table, 0));
    BDMFMON_MAKE_CMD(qm_dir, "dont_copy", "Disable copy to DDR for group of queues (US or DS or SQ)", _qm_cli_dont_copy_handler,
        BDMFMON_MAKE_PARM_ENUM("US", "up stream queues", bdmfmon_enum_bool_table, 0),
        BDMFMON_MAKE_PARM_ENUM("DS", "dp stream queues", bdmfmon_enum_bool_table, 0),
        BDMFMON_MAKE_PARM_ENUM("SQ", "service queues", bdmfmon_enum_bool_table, 0));
}

void drv_qm_cli_exit(bdmfmon_handle_t driver_dir)
{
    if (qm_dir)
    {
        bdmfmon_token_destroy(qm_dir);
        qm_dir = NULL;
    }
}

#endif

bdmf_boolean is_qm_queue_aggregation_context_valid(uint16_t qm_queue)
{
    uint32_t reg_idx, bit_idx, context_valid;
    int rc;

    reg_idx = qm_queue / 32;
    bit_idx = qm_queue % 32;
    rc = ag_drv_qm_aggr_context_get(reg_idx, &context_valid);
    if (rc)
    {
        BDMF_TRACE_ERR("ag_drv_qm_aggr_context_get returned %d for reg_idx=%d\n", rc, reg_idx);
        return 0;
    }
    return (context_valid & (1 << bit_idx)) ? 1 : 0;
}

#if 0

/* Below is a list of xrdp functions still to be ported to crdp (or removed if obsolete) */

#if defined(BUFFER_CONGESTION_MGT)
void set_bcm_thresholds(fpm_ug_id_e ug);
#endif


extern bdmf_boolean rdpa_is_epon_ae_mode(void);
extern uint32_t flush_queues[QM_QUEUE_MAX_DYNAMIC_QUANTITY];
extern uint32_t flush_queues_not_assigned_to_q;


int drv_qm_get_us_epon_start(void)
{
    return g_queue_locations.queue_us_epon_start;
}

int drv_qm_get_us_epon_end(void)
{
    return g_queue_locations.queue_us_epon_end;
}


int drv_qm_get_tm_core_per_image(int image_index)
{
    return 0;
}

int drv_qm_get_tm_core(uint16_t tm_index, rdpa_traffic_dir dir)
{
    return 0;
}

int drv_qm_get_first_ds_queue_for_tm_index(uint16_t tm_index)
{
    return 0;
}

int drv_qm_get_last_ds_queue_for_tm_index(uint16_t tm_index)
{
    return 0;   
}


int drv_qm_get_ds_tm_index(uint16_t queue_index)
{
    return 0;   
}

uint16_t drv_qm_get_relative_queue_index(uint16_t queue_index)
{
    uint16_t queue_start;

    if (queue_index >= drv_qm_get_us_start() && queue_index <= drv_qm_get_us_end())
    {
        queue_start = drv_qm_get_us_start();
    }
    else if (queue_index >= drv_qm_get_sq_start() && queue_index <= drv_qm_get_sq_end())
    {
        queue_start = drv_qm_get_sq_start();
    }
    else /* DS */
    {
        queue_start =  drv_qm_get_ds_start(queue_index);
    }

    return queue_index - queue_start;
}

int drv_qm_get_runner_idx(uint16_t queue_index)
{
    return 0;
}

int drv_qm_get_update_fifo_idx(uint16_t queue_index)
{
    return 0;
}

int drv_qm_get_ds_end(uint16_t queue_index)
{
#if !defined(MULTIPLE_BBH_TX_LAN) || defined(MULTIPLE_TM_ON_RNR_CORE)
    return g_queue_locations.queue_ds_end;
#else
    if (queue_index >= QM_QUEUE_DS_TX_2_START && queue_index <= QM_QUEUE_DS_TX_2_END)
        return QM_QUEUE_DS_TX_2_END;
    else if (queue_index >= QM_QUEUE_DS_TX_1_START && queue_index <= QM_QUEUE_DS_TX_1_END)
        return QM_QUEUE_DS_TX_1_END;
    else if (queue_index >= QM_QUEUE_DS_TX_0_START && queue_index <= QM_QUEUE_DS_TX_0_END)
        return QM_QUEUE_DS_TX_0_END;
    else
    {
        /* probably US case to verify location */
        return QM_QUEUE_DS_END;
    }
#endif
}


bdmf_fastlock   qm_engine_lock[2];


#define QM_ERR_RETURN(err, fmt, args...) \
    do { \
        if (err) \
        { \
            bdmf_trace("ERR: QM: %s#%d: " fmt, __FUNCTION__, __LINE__, ## args);\
            return err; \
        } \
    } while (0)

#define RU_REQ_WRITE_CONST(i,b,r,v) \
    do { \
        uint32_t _v = v; \
        RU_REG_WRITE(i, b, r, _v);\
    } while (0)

/******************************************************************************/
/*                                                                            */
/* Types and values definitions                                               */
/*                                                                            */
/******************************************************************************/

/******************************************************************************/
/*                                                                            */
/* Macros definitions                                                         */
/*                                                                            */
/******************************************************************************/


/******************************************************************************/
/*                                                                            */
/* Global variables definitions                                               */
/*                                                                            */
/******************************************************************************/


/******************************************************************************/
/*                                                                            */
/* API functions implementations                                              */
/*                                                                            */
/******************************************************************************/



void drv_qm_drop_counter_clr(void)
{
}

bdmf_error_t drv_qm_fpm_min_pool_get(uint16_t* fpm_min_pool_size)
{
    return 0;
}

bdmf_error_t drv_qm_exit(void)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

/* Configure queue */
bdmf_error_t drv_qm_queue_config(rdp_qm_queue_idx_t q_idx, qm_q_context *cfg)
{
    /* Setup queue profile */
    return ag_drv_qm_q_context_set(q_idx, cfg);
}

/* Get Configure queue */
bdmf_error_t drv_qm_queue_get_config(rdp_qm_queue_idx_t q_idx, qm_q_context *cfg)
{
    return 0;
}

/* Flush queue */

bdmf_error_t drv_qm_queue_flush(rdp_qm_queue_idx_t q_idx)
{
    return 0;
}

/* Flush and disable queue */
bdmf_error_t drv_qm_queue_disable(rdp_qm_queue_idx_t q_idx, bdmf_boolean flush)
{
    return 0;
}

/* Enable queue. Must be configured first */
bdmf_error_t drv_qm_queue_enable(rdp_qm_queue_idx_t q_idx)
{
    return 0;
}
/**************************************************************************************
 * force_copy_ddr_on_queue - enable, disable copy to ddr flag on queue
 * ASSUMPTION: queue should be dissabled and flushed before calling to this function
 * INPUT PARAMS: queue index, enable/disable copy flag
 * OUTPUT: err/ok flag
 **************************************************************************************/
bdmf_error_t force_copy_ddr_on_queue(rdp_qm_queue_idx_t q_idx, bdmf_boolean copy_to_ddr, uint32_t is_epon_wan)
{
    return 0;
}


int drv_qm_config_clock_autogate(bdmf_boolean auto_gate, uint8_t timer_val)
{
    return 0;
}

/***************************************************************
 *  drv_qm_drop_stat_get - get QM statistics from HW
 *  INPUT PARAMS:
 *      qm_drop_stat - pointer to structure of QM drop statistics
 ***********************************************************/
int drv_qm_drop_stat_get(drv_qm_drop_cntr_t *qm_drop_stat)
{
    return 0;
}

int drv_qm_get_number_of_extra_mbr(void)
{
    return 0;
}





bdmf_error_t drv_qm_merge_us_epon_queue_reservation(void)
{
    return BDMF_ERR_OK;
}


int drv_qm_data_path_qm_aggregation_init(void)
{
    return 0;
}

bdmf_error_t drv_qm_drop_counter_get(uint16_t q_idx, uint32_t *data)
{
    qm_drop_counters drop_counters;
    bdmf_error_t rc;

    rc = ag_drv_qm_drop_counters_get(q_idx/2, &drop_counters);
    if (!rc) 
    {
        *data = drop_counters.data[0];
    }
    return rc;
}

#ifdef USE_BDMF_SHELL

void drv_qm_cli_exit(bdmfmon_handle_t driver_dir)
{

}

#endif /* USE_BDMF_SHELL */
#endif

