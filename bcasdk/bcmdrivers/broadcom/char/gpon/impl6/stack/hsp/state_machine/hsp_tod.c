/*
<:copyright-BRCM:2024:proprietary:gpon

   Copyright (c) 2024 Broadcom 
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

#ifdef CONFIG_BCM_GPON_TODD
#include "hsp_tod.h"
#include "hsp_cfg.h"
#include "hsp_all.h"
#include "hsp_db.h"
#include "gpon_tod_common.h"


#define HSP_TOD_NANO_IN_SEC_10G              (NSEC_PER_SEC - 13)                  /* nanoseconds in a complete second, minus a fixed HW offset */
#define HSP_TOD_RX_CLOCKS_IN_SEC_10G         (0x4A28600)                          /* 77.76MHz */
#define HSP_TOD_RX_OPPS_10G                  (HSP_TOD_RX_CLOCKS_IN_SEC_10G / 2)   /* 77.76MHz  / 2 */
#define HSP_TOD_RX_NANOS_PER_CYCLE_10G       (12)
#define HSP_TOD_RX_PARTIAL_NS_INC_10G        (0x1A2)
#define HSP_TOD_RX_PARTIAL_NS_IN_NANO_10G    (0x1E2)

#define HSP_TOD_NANO_IN_SEC_25G              (NSEC_PER_SEC - 5)                   /* nanoseconds in a complete second, minus a fixed HW offset */
#define HSP_TOD_RX_CLOCKS_IN_SEC_25G         (0xB964F00)                          /* 194.4MHz */
#define HSP_TOD_RX_OPPS_25G                  (HSP_TOD_RX_CLOCKS_IN_SEC_25G / 2)   /* 194.4MHz / 2 */
#define HSP_TOD_RX_NANOS_PER_CYCLE_25G       (5)
#define HSP_TOD_RX_PARTIAL_NS_INC_25G        (0x23)
#define HSP_TOD_RX_PARTIAL_NS_IN_NANO_25G    (0xF3)

#define HSP_TOD_NANO_IN_SEC_50G              (NSEC_PER_SEC - 3)                   /* nanoseconds in a complete second, minus a fixed HW offset */
#define HSP_TOD_RX_CLOCKS_IN_SEC_50G         (0x172C9E00)                         /* 388.8MHz */
#define HSP_TOD_RX_OPPS_50G                  (HSP_TOD_RX_CLOCKS_IN_SEC_50G / 2)   /* 388.8MHz / 2 */ 
#define HSP_TOD_RX_NANOS_PER_CYCLE_50G       (2)
#define HSP_TOD_RX_PARTIAL_NS_INC_50G        (0x8B)
#define HSP_TOD_RX_PARTIAL_NS_IN_NANO_50G    (0xF3)

typedef struct {
    /* HSP_RX_TOD NANO_IN_SECS value: ussually approx 1e9 */
    uint32_t nano_in_sec;
    /* HSP_RX_TOD OPPS duty cycle time: clock_hz / 2 */
    uint32_t opps_duty_cycle;
    /* HSP_RX_TOD NANOS_PER_CYCLE value */
    uint32_t nanos_per_cycle;
    /* HSP_RX_TOD PARTIAL_NS_INC value */
    uint32_t partial_ns_inc;
    /* HSP_RX_TOD PARTIAL_NS_IN_NANO value */
    uint32_t partial_ns_in_nano;
} ds_rate_tod_params_t;

const ds_rate_tod_params_t tod_constants[_DS_SIZE_] = {
    [_DS_RATE_10G_]  = {
        .nano_in_sec        = HSP_TOD_NANO_IN_SEC_10G,
        .opps_duty_cycle    = HSP_TOD_RX_OPPS_10G,
        .nanos_per_cycle    = HSP_TOD_RX_NANOS_PER_CYCLE_10G,
        .partial_ns_inc     = HSP_TOD_RX_PARTIAL_NS_INC_10G,
        .partial_ns_in_nano = HSP_TOD_RX_PARTIAL_NS_IN_NANO_10G,
    },
    [_DS_RATE_25G_]  = {
        .nano_in_sec        = HSP_TOD_NANO_IN_SEC_25G,
        .opps_duty_cycle    = HSP_TOD_RX_OPPS_25G,
        .nanos_per_cycle    = HSP_TOD_RX_NANOS_PER_CYCLE_25G,
        .partial_ns_inc     = HSP_TOD_RX_PARTIAL_NS_INC_25G,
        .partial_ns_in_nano = HSP_TOD_RX_PARTIAL_NS_IN_NANO_25G,
    },
    [_DS_RATE_50G_]   = { 
        .nano_in_sec        = HSP_TOD_NANO_IN_SEC_50G,
        .opps_duty_cycle    = HSP_TOD_RX_OPPS_50G,
        .nanos_per_cycle    = HSP_TOD_RX_NANOS_PER_CYCLE_50G,
        .partial_ns_inc     = HSP_TOD_RX_PARTIAL_NS_INC_50G,
        .partial_ns_in_nano = HSP_TOD_RX_PARTIAL_NS_IN_NANO_50G,
    },
};

/* Callback functions for gpon/ngpon platforms */
extern PON_TOD_INTERNAL_CALLBACK_FUNC tod_cb;

/* Read current Super Frame */
static int hsp_tod_sf_cntr_get(uint32_t *sf_cntr_ls, uint32_t *sf_cntr_ms)
{
    int rc;
    uint8_t valid;

    rc = ag_drv_hsp_rx_gen_sync_sfc_get(sf_cntr_ms, &valid);
    if (rc != 0 || !valid)
    {
        todd_handle_error(__LINE__, "ag_drv_hsp_rx_gen_sync_sfc_get failed", rc);
        return rc;
    }
   
    rc = ag_drv_hsp_rx_gen_sync_sfc_ls_get(sf_cntr_ls);
    if (rc != 0)
    {
        todd_handle_error(__LINE__, "ag_drv_hsp_rx_gen_sync_sfc_ls_get failed", rc);
        return rc;
    }

    return 0;
}

static int hsp_tod_sf_and_val_set(uint32_t sf_ls, uint32_t sf_ms, 
    uint32_t ls_tod, uint32_t ms_tod, uint32_t ts_val_ls, uint32_t ts_val_ms)
{
    int rc;

    rc = ag_drv_hsp_rx_tod_update_time_ls_set(sf_ls);
    if (rc != 0)
    {
        todd_handle_error(__LINE__, 
            "ag_drv_hsp_rx_tod_update_time_ls_set failed", rc);
        return rc;
    }
   
    rc = ag_drv_hsp_rx_tod_update_time_ms_set(sf_ms);
    if (rc != 0)
    {
        todd_handle_error(__LINE__, 
            "ag_drv_hsp_rx_tod_update_time_ms_set failed", rc);
        return rc;
    }

    /* This 2 registers hold the value of the TOD which the TOD counter should be updated to. 
    The 30 lsb hold the nano seconds value and the 34 msb hold seconds value.
    The first register in the array is the lsb. */
    rc = ag_drv_hsp_rx_tod_update_val_set(0, ls_tod);
    if (rc != 0)
    {
        todd_handle_error(__LINE__, 
            "ag_drv_hsp_rx_tod_update_val_set failed", rc);
        return rc;
    }

    rc = ag_drv_hsp_rx_tod_update_val_set(1, ms_tod);
    if (rc != 0)
    {
        todd_handle_error(__LINE__, 
            "ag_drv_hsp_rx_tod_update_val_set failed", rc);
        return rc;
    }

    /* This 2 registers hold the value of the TS which the TS counter 
    should be updated to. 48 bits in nano seconds. */
    rc = ag_drv_hsp_rx_tod_ts_up_val_set(0, ts_val_ls);
    if (rc != 0)
    {
        todd_handle_error(__LINE__, 
            "ag_drv_hsp_rx_tod_ts_up_val_set failed", rc);
        return rc;
    }

    rc = ag_drv_hsp_rx_tod_ts_up_val_set(1, ts_val_ms);
    if (rc != 0)
    {
        todd_handle_error(__LINE__, 
            "ag_drv_hsp_rx_tod_ts_up_val_set failed", rc);
        return rc;
    }

    return 0;
}

static int hsp_tod_arm_set(uint8_t arm)
{
    int rc;
    uint8_t _arm, enable; 
    uint8_t rdarm;

    rc = ag_drv_hsp_rx_tod_update_arm_get(&_arm, &enable, &rdarm);
    if (rc != 0)
    {
        todd_handle_error(__LINE__, 
            "Failed to read arm enable bit", rc);
        return rc;
    }

    rc = ag_drv_hsp_rx_tod_update_arm_set(arm, enable, rdarm);
    if (rc != 0)
    {
        todd_handle_error(__LINE__, 
            "Failed to set arm bit", rc);
        return rc;
    }

    return 0;
}

static int hsp_nano_in_sec_set(void)
{
    ds_rate_types_t idx = hsp_get_ds_rate_idx(g_hsp_db.onu_params.stack_mode);
    return ag_drv_hsp_rx_tod_nano_in_secs_set(tod_constants[idx].nano_in_sec);
}

static int hsp_opps_set(bdmf_boolean en)
{
    ds_rate_types_t idx = hsp_get_ds_rate_idx(g_hsp_db.onu_params.stack_mode);
    return ag_drv_hsp_rx_tod_opps_set(tod_constants[idx].opps_duty_cycle, en);
}

static int hsp_tod_ts_get(gpon_todd_tstamp_t *tod, uint64_t *ts)
{
    int rc;
    union time_of_day time_of_day;
    bdmf_boolean uparm, en, rdarm;
    uint32_t low, high;

    rc = ag_drv_hsp_rx_tod_update_arm_get(&uparm, &en, &rdarm);
    if (rc != 0)
    {
        todd_handle_error(__LINE__, "Failed to read timestamp MS", rc);
        return rc;
    }

    rc = ag_drv_hsp_rx_tod_update_arm_set(uparm, en, 1);
    if (rc != 0)
    {
        todd_handle_error(__LINE__, "Failed to read timestamp MS", rc);
        return rc;
    }

    rc = ag_drv_hsp_rx_tod_tod_rd_val_get(1, &time_of_day.tod_high);
    if (rc != 0)
    {
        todd_handle_error(__LINE__, "Failed to read TOD MS", rc);
        return rc;
    }

    rc = ag_drv_hsp_rx_tod_tod_rd_val_get(0, &time_of_day.tod_low);
    if (rc != 0)
    {
        todd_handle_error(__LINE__, "Failed to read TOD LS", rc);
        return rc;
    }

    rc = ag_drv_hsp_rx_tod_ts_rd_val_get(0, &low);
    if (rc != 0)
    {
        todd_handle_error(__LINE__, "Failed to read Timestamp LS", rc);
        return rc;
    }

    rc = ag_drv_hsp_rx_tod_ts_rd_val_get(1, &high);
    if (rc != 0)
    {
        todd_handle_error(__LINE__, "Failed to read Timestamp LS", rc);
        return rc;
    }

    tod->sec_ls = (uint32_t)(time_of_day.sec & 0xffffffff);
    tod->sec_ms = (uint16_t)(time_of_day.sec >> 32);
    tod->nsec = time_of_day.nanosec;
    *ts = ( ((uint64_t)high) << 32 ) | low;

    return 0;
}

static int hsp_sf_bits_num_get(void)
{
    return SF_BITS_NUM;
}

static int hsp_enable_disable_tod_isr(int state)
{
    int rc;
    hsp_rx_int_ier ier;
    
    rc = ag_drv_hsp_rx_int_ier_get(&ier);
    if (rc != 0)
    {
        todd_handle_error(__LINE__, "Failed to read IER vector", rc);
        return rc;
    }

    ier.tod_update_mask = (state)? 1 : 0;
    rc = ag_drv_hsp_rx_int_ier_set(&ier);
    if (rc != 0)
    {
        todd_handle_error(__LINE__, "Failed to set IER vector", rc);
        return rc;
    }

    return 0;
}

static int hsp_enable_tod_isr(void)
{
    return hsp_enable_disable_tod_isr(1);
}

static int hsp_disable_tod_isr(void)
{
    return hsp_enable_disable_tod_isr(0);
}

static int hsp_nano_per_clk_set(void)
{
    ds_rate_types_t idx = hsp_get_ds_rate_idx(g_hsp_db.onu_params.stack_mode);
    return ag_drv_hsp_rx_tod_nanos_per_cycle_set(tod_constants[idx].nanos_per_cycle);
}

static int hsp_nano_parts_inc_set(void)
{
    ds_rate_types_t idx = hsp_get_ds_rate_idx(g_hsp_db.onu_params.stack_mode);
    return ag_drv_hsp_rx_tod_partial_ns_inc_set(tod_constants[idx].partial_ns_inc);
}

static int hsp_nano_parts_in_nano_set(void)
{
    ds_rate_types_t idx = hsp_get_ds_rate_idx(g_hsp_db.onu_params.stack_mode);
    return ag_drv_hsp_rx_tod_partial_ns_in_nano_set(tod_constants[idx].partial_ns_in_nano);
}

void hsp_tod_register_funcs(void)
{
    tod_cb.tod_ts_get = hsp_tod_ts_get;
    tod_cb.tod_sf_and_val_set = hsp_tod_sf_and_val_set;            //Pending VLSI clarification on how ToD TS is calculted
    tod_cb.tod_arm_set = hsp_tod_arm_set;
    tod_cb.tod_sf_cntr_get = hsp_tod_sf_cntr_get;
    tod_cb.tod_opps_set = hsp_opps_set;
    tod_cb.tod_nano_in_sec_set = hsp_nano_in_sec_set;
    tod_cb.tod_sf_bits_num_get = hsp_sf_bits_num_get;
    tod_cb.tod_get_receiver_status = hsp_rx_get_receiver_status;
    tod_cb.tod_enable_tod_isr = hsp_enable_tod_isr;
    tod_cb.tod_disable_tod_isr = hsp_disable_tod_isr;
    tod_cb.nano_per_clk_set = hsp_nano_per_clk_set;
    tod_cb.nano_parts_inc_set = hsp_nano_parts_inc_set;
    tod_cb.nano_parts_in_nano_set = hsp_nano_parts_in_nano_set;
    tod_cb.gponclkout_10mhz_cfg = time_sync_gponclkout_10mhz_cfg;
}

#endif 
