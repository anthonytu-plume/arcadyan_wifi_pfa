/*
    <:copyright-BRCM:2015:DUAL/GPL:standard

       Copyright (c) 2015 Broadcom
       All Rights Reserved

    Unless you and Broadcom execute a separate written software license
    agreement governing use of this software, this software is licensed
    to you under the terms of the GNU General Public License version 2
    (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
    with the following added to such license:

       As a special exception, the copyright holders of this software give
       you permission to link this software with independent modules, and
       to copy and distribute the resulting executable under terms of your
       choice, provided that you also meet, for each linked independent
       module, the terms and conditions of the license of that module.
       An independent module is a module which is not derived from this
       software.  The special exception does not apply to any modifications
       of the software.

    Not withstanding the above, under no circumstances may you combine
    this software in any way with any other Broadcom software provided
    under a license other than the GPL, without Broadcom's express prior
    written consent.

    :>
*/

#include "rdp_subsystem_common.h"
#include "rdp_drv_cnpl.h"
#include "rdp_drv_qm.h"
#include "rdp_drv_bufmng.h"
#include "rdp_drv_cntr.h"
#include "rdp_common.h"
#include "rdd_defs.h"
#include "XRDP_AG.h"


#if defined(USE_BDMF_SHELL) && defined(_XRDP_DRV_BUFMNG_AG_H_)


static bdmfmon_handle_t bufmng_dir;

#if defined(CONFIG_CPU_RX_FROM_XPM)
static int drv_cnpl_cli_bufmng_disable_cnt_set(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    int32_t cntr_mask = parm[0].value.number;

    if (cntr_mask == -1)
    {
        RDD_BYTES_4_BITS_READ_G(cntr_mask, RDD_BUFMNG_HOST_CNT_DISABLE_TABLE_ADDRESS_ARR, 0);
        bdmf_session_print(session, "Disable mask: %d\n\r", cntr_mask);
    }
    else
    {
        RDD_BYTES_4_BITS_WRITE_G(cntr_mask, RDD_BUFMNG_HOST_CNT_DISABLE_TABLE_ADDRESS_ARR, 0);
    }

    return BDMF_ERR_OK;
}
#endif

void drv_bufmng_cli_init(bdmfmon_handle_t driver_dir)
{
    bufmng_dir = ag_drv_bufmng_cli_init(driver_dir);

    BDMFMON_MAKE_CMD_NOPARM(bufmng_dir, "cfg_get", "cnpl configuration", (bdmfmon_cmd_cb_t)drv_cnpl_cli_config_get);
    BDMFMON_MAKE_CMD_NOPARM(bufmng_dir, "bufmng_cfg_get", "BUFMNG configuration", (bdmfmon_cmd_cb_t)drv_cnpl_cli_bufmng_config_get);
#if defined(CONFIG_CPU_RX_FROM_XPM)
    BDMFMON_MAKE_CMD(bufmng_dir, "host_disable", "BUFMNG disable configured counters for host", drv_cnpl_cli_bufmng_disable_cnt_set,
        BDMFMON_MAKE_PARM_DEFVAL("cntr_mask", "counter mask", BDMFMON_PARM_NUMBER, 0, -1));
#endif
}

void drv_bufmng_cli_exit(bdmfmon_handle_t driver_dir)
{
    if (bufmng_dir)
    {
        bdmfmon_token_destroy(bufmng_dir);
        bufmng_dir = NULL;
    }
}

/******************************************************************************/
/*                                                                            */
/* Driver shell functions                                                     */
/*                                                                            */
/******************************************************************************/
/*

*/
#endif /* USE_BDMF_SHELL */


extern dpi_params_t *p_dpi_cfg;


#if defined(BUFFER_CONGESTION_MGT)
void set_bcm_thresholds(fpm_ug_id_e ug);
#endif



bdmf_error_t update_fpm_budget()
{
    int rc = BDMF_ERR_OK;
    int32_t dhd_rx_post_rsv_tokens = 0;
    uint32_t fpm_thr[NUM_OF_FPM_UG];
    qm_fpm_ug_thr fpm_ug_thr;
#if !defined(BUFMNG_HW_RUNNER_SUPPORT)
    uint32_t low_prio_budget, high_prio_budget, excl_prio_budget;
#endif
#if defined(BUFMNG_HW_RUNNER_SUPPORT)
    int32_t total_thr, group_rsv_tokens, port_rsv_tokens;
#endif
    int32_t i;
    uint32_t configured_total_fpm_tokens = drv_xpm_get_num_of_tokens();
    uint32_t total_available_tokens = drv_xpm_get_num_of_dynamic_tokens();

    fpm_thr[FPM_DS_UG] = 0;
    fpm_thr[FPM_US_UG] = 0;
    fpm_thr[FPM_WLAN_UG] = 0;

    for (i = 0; i < RDPA_MAX_DHD_OFFL_RADIOS; i++)
    {
        dhd_rx_post_rsv_tokens += p_dpi_cfg->dhd_rsv_tokens[i];
    }

#if !defined(BUFMNG_HW_QM_SUPPORT)  /* UG Based groups partionining */
    /* User defined token allocation */
    if (p_dpi_cfg->fpm_token_allocation_user_mode)
    {
        fpm_thr[FPM_DS_UG] = p_dpi_cfg->fpm_tokens_allocation.ds_total_fpm_tokens;
        fpm_thr[FPM_US_UG] = p_dpi_cfg->fpm_tokens_allocation.us_total_fpm_tokens;
        BUG_ON(p_dpi_cfg->fpm_tokens_allocation.cpu_wlan_total_fpm_tokens < dhd_rx_post_rsv_tokens);
        fpm_thr[FPM_WLAN_UG] = p_dpi_cfg->fpm_tokens_allocation.cpu_wlan_total_fpm_tokens - dhd_rx_post_rsv_tokens;
    }
    else /* Default configuration will apply */
    {
        fpm_thr[FPM_DS_UG] = (total_available_tokens * DS_FPM_UG_DEFAULT_PERCENTAGE) / 100;
        fpm_thr[FPM_US_UG] = (total_available_tokens * US_FPM_UG_DEFAULT_PERCENTAGE) / 100;
        fpm_thr[FPM_WLAN_UG] = (total_available_tokens * WLAN_FPM_UG_DEFAULT_PERCENTAGE) / 100;
        rdpa_system_group_allocation_defaults_set(US_FPM_UG_DEFAULT_PERCENTAGE, DS_FPM_UG_DEFAULT_PERCENTAGE, WLAN_FPM_UG_DEFAULT_PERCENTAGE);

        /* in case WLAN default configuration will apply */
#if !defined(CONFIG_CPU_RX_FROM_XPM)
        /* reserve only for DHD radios */
        if (p_dpi_cfg->num_of_dhd_radios)
#else
        /* reserve for NIC/DHD radios */
        if (p_dpi_cfg->num_of_wlan_ports)
#endif
        {
            if (p_dpi_cfg->xepon_on)
            {
                fpm_thr[FPM_DS_UG] = (total_available_tokens * DS_FPM_UG_XEPON_PERCENTAGE) / 100;
                fpm_thr[FPM_US_UG] = (total_available_tokens * US_FPM_UG_XEPON_PERCENTAGE) / 100;
                fpm_thr[FPM_WLAN_UG] = ((total_available_tokens * WLAN_FPM_UG_XEPON_PERCENTAGE) / 100) - dhd_rx_post_rsv_tokens;
                rdpa_system_group_allocation_defaults_set(US_FPM_UG_XEPON_PERCENTAGE, DS_FPM_UG_XEPON_PERCENTAGE, WLAN_FPM_UG_XEPON_PERCENTAGE);
            }
            else
            {
                fpm_thr[FPM_DS_UG] = (total_available_tokens * DS_FPM_UG_NO_XEPON_PERCENTAGE) / 100;
                fpm_thr[FPM_US_UG] = (total_available_tokens * US_FPM_UG_NO_XEPON_PERCENTAGE) / 100;
                fpm_thr[FPM_WLAN_UG] = ((total_available_tokens * WLAN_FPM_UG_NO_XEPON_PERCENTAGE) / 100) - dhd_rx_post_rsv_tokens;
                rdpa_system_group_allocation_defaults_set(US_FPM_UG_NO_XEPON_PERCENTAGE, DS_FPM_UG_NO_XEPON_PERCENTAGE, WLAN_FPM_UG_NO_XEPON_PERCENTAGE);
            }
        }
    }

    /* Update DS UG thresholds */
    fpm_ug_thr.higher_thr = fpm_thr[FPM_DS_UG];
    fpm_ug_thr.mid_thr = fpm_thr[FPM_DS_UG] - (fpm_thr[FPM_DS_UG] * p_dpi_cfg->fpm_tokens_allocation.ds_excl_prio_rsv_percent) / 100;

    /* Certain percent from total allocation are reserved for high priority traffic */
    fpm_ug_thr.lower_thr = fpm_ug_thr.mid_thr - (fpm_thr[FPM_DS_UG] * p_dpi_cfg->fpm_tokens_allocation.ds_high_prio_rsv_percent) / 100;

    /* Check for wrap around issues */
    if ((fpm_ug_thr.lower_thr > fpm_ug_thr.higher_thr) || (fpm_ug_thr.lower_thr == 0))
    {
        BDMF_TRACE_ERR("Illegal lower UG %d thresholds high=%d med=%d low=%d\n",
            FPM_DS_UG, fpm_ug_thr.higher_thr, fpm_ug_thr.mid_thr, fpm_ug_thr.lower_thr);
        return BDMF_ERR_PARM;
    }
    rc = ag_drv_qm_fpm_ug_thr_set(FPM_DS_UG, &fpm_ug_thr);
    if (rc)
        return rc;

    /* Update US UG thresholds */
    fpm_ug_thr.higher_thr = fpm_thr[FPM_US_UG];
    fpm_ug_thr.mid_thr = fpm_thr[FPM_US_UG] - (fpm_thr[FPM_US_UG] * p_dpi_cfg->fpm_tokens_allocation.us_excl_prio_rsv_percent) / 100;
    /* Certain percent from total allocation are reserved for high priority traffic */
    fpm_ug_thr.lower_thr = fpm_ug_thr.mid_thr - (fpm_thr[FPM_US_UG] * p_dpi_cfg->fpm_tokens_allocation.us_high_prio_rsv_percent) / 100;
    /* Check for wrap around issues */
    if ((fpm_ug_thr.lower_thr > fpm_ug_thr.higher_thr) || (fpm_ug_thr.lower_thr == 0))
    {
        BDMF_TRACE_ERR("Illegal UG %d thresholds high=%d med=%d low=%d\n",
            FPM_US_UG, fpm_ug_thr.higher_thr, fpm_ug_thr.mid_thr, fpm_ug_thr.lower_thr);
        return BDMF_ERR_PARM;
    }
    rc = ag_drv_qm_fpm_ug_thr_set(FPM_US_UG, &fpm_ug_thr);

    /* Update WLAN UG thresholds */
    fpm_ug_thr.higher_thr = fpm_thr[FPM_WLAN_UG];
    fpm_ug_thr.mid_thr = fpm_ug_thr.higher_thr;
    fpm_ug_thr.lower_thr = fpm_ug_thr.higher_thr;
    rc = rc ? rc : ag_drv_qm_fpm_ug_thr_set(FPM_WLAN_UG, &fpm_ug_thr);

#if !defined(BUFMNG_HW_RUNNER_SUPPORT)
    /* set budget fpm */
    if (p_dpi_cfg->num_of_dhd_radios)
    {
        excl_prio_budget = fpm_thr[FPM_WLAN_UG];
        high_prio_budget = excl_prio_budget - (fpm_thr[FPM_WLAN_UG] * p_dpi_cfg->fpm_tokens_allocation.cpu_wlan_excl_prio_rsv_percent) / 100;
        low_prio_budget = high_prio_budget - (fpm_thr[FPM_WLAN_UG] * p_dpi_cfg->fpm_tokens_allocation.cpu_wlan_high_prio_rsv_percent) / 100;
        rc = rc ? rc : rdd_dhd_helper_fpm_thresholds_set(low_prio_budget, high_prio_budget, excl_prio_budget);
    }
#endif

    if (rc)
        return rc;

    BDMF_TRACE_INFO("FPM group allocation set:  DS = %u, US = %u, WLAN_CPU = %u for: %u WLAN ports(%u DHD radios)\n",
        fpm_thr[FPM_DS_UG], fpm_thr[FPM_US_UG], fpm_thr[FPM_WLAN_UG], p_dpi_cfg->num_of_wlan_ports, p_dpi_cfg->num_of_dhd_radios);

#endif  /* UG Based partionining */

    /* last group is temporary all pass - does not change*/
    /* All pass group - for CPU and WLAN in short term solution to exploit the UG counters. Can be moved to UG 7*/
#if CHIP_VER < RDP_GEN_60
    fpm_ug_thr.higher_thr = (configured_total_fpm_tokens-1);
    fpm_ug_thr.mid_thr    = (configured_total_fpm_tokens-1);
    fpm_ug_thr.lower_thr  = (configured_total_fpm_tokens-1);
#else
    fpm_ug_thr.higher_thr = (configured_total_fpm_tokens/2-1);
    fpm_ug_thr.mid_thr    = (configured_total_fpm_tokens/2-1);
    fpm_ug_thr.lower_thr  = (configured_total_fpm_tokens/2-1);
#endif
    rc = ag_drv_qm_fpm_ug_thr_set(FPM_ALL_PASS_UG, &fpm_ug_thr);

    /* Configure BUFMNG counters */
#if defined(BUFMNG_HW_RUNNER_SUPPORT)
    if (!p_dpi_cfg->fpm_token_allocation_user_mode)
    {
        rdpa_system_bufmng_allocation_defaults_set();
    }

#if !defined(RDP_SIM)
    rc = rc ? rc : bufmng_rsrv_thr_update(BUF_MNG_CPU_RX_CNTR, p_dpi_cfg->bufmng_port_reservation.cpu_norm_rsv_fpm_tokens);
    rc = rc ? rc : bufmng_rsrv_thr_update(BUF_MNG_CPU_RX_HIGH_CNTR, p_dpi_cfg->bufmng_port_reservation.cpu_high_rsv_fpm_tokens);
    rc = rc ? rc : bufmng_max_thr_update(BUF_MNG_CPU_RX_CNTR, p_dpi_cfg->bufmng_port_reservation.cpu_norm_max_fpm_tokens);
    rc = rc ? rc : bufmng_max_thr_update(BUF_MNG_CPU_RX_HIGH_CNTR, p_dpi_cfg->bufmng_port_reservation.cpu_high_max_fpm_tokens);

    rc = rc ? rc : bufmng_rsrv_thr_update(BUF_MNG_WLAN_0_CNTR, p_dpi_cfg->bufmng_port_reservation.wlan_norm_rsv_fpm_tokens[0]);
    rc = rc ? rc : bufmng_rsrv_thr_update(BUF_MNG_WLAN_HIGH_0_CNTR, p_dpi_cfg->bufmng_port_reservation.wlan_high_rsv_fpm_tokens[0]);
    rc = rc ? rc : bufmng_max_thr_update(BUF_MNG_WLAN_0_CNTR, p_dpi_cfg->bufmng_port_reservation.wlan_norm_max_fpm_tokens[0]);
    rc = rc ? rc : bufmng_max_thr_update(BUF_MNG_WLAN_HIGH_0_CNTR, p_dpi_cfg->bufmng_port_reservation.wlan_high_max_fpm_tokens[0]);

    rc = rc ? rc : bufmng_rsrv_thr_update(BUF_MNG_WLAN_1_CNTR, p_dpi_cfg->bufmng_port_reservation.wlan_norm_rsv_fpm_tokens[1]);
    rc = rc ? rc : bufmng_rsrv_thr_update(BUF_MNG_WLAN_HIGH_1_CNTR, p_dpi_cfg->bufmng_port_reservation.wlan_high_rsv_fpm_tokens[1]);
    rc = rc ? rc : bufmng_max_thr_update(BUF_MNG_WLAN_1_CNTR, p_dpi_cfg->bufmng_port_reservation.wlan_norm_max_fpm_tokens[1]);
    rc = rc ? rc : bufmng_max_thr_update(BUF_MNG_WLAN_HIGH_1_CNTR, p_dpi_cfg->bufmng_port_reservation.wlan_high_max_fpm_tokens[1]);

    rc = rc ? rc : bufmng_rsrv_thr_update(BUF_MNG_WLAN_2_CNTR, p_dpi_cfg->bufmng_port_reservation.wlan_norm_rsv_fpm_tokens[2]);
    rc = rc ? rc : bufmng_rsrv_thr_update(BUF_MNG_WLAN_HIGH_2_CNTR, p_dpi_cfg->bufmng_port_reservation.wlan_high_rsv_fpm_tokens[2]);
    rc = rc ? rc : bufmng_max_thr_update(BUF_MNG_WLAN_2_CNTR, p_dpi_cfg->bufmng_port_reservation.wlan_norm_max_fpm_tokens[2]);
    rc = rc ? rc : bufmng_max_thr_update(BUF_MNG_WLAN_HIGH_2_CNTR, p_dpi_cfg->bufmng_port_reservation.wlan_high_max_fpm_tokens[2]);

    rc = rc ? rc : bufmng_rsrv_thr_update(BUF_MNG_WLAN_3_CNTR, p_dpi_cfg->bufmng_port_reservation.wlan_norm_rsv_fpm_tokens[3]);
    rc = rc ? rc : bufmng_rsrv_thr_update(BUF_MNG_WLAN_HIGH_3_CNTR, p_dpi_cfg->bufmng_port_reservation.wlan_high_rsv_fpm_tokens[3]);
    rc = rc ? rc : bufmng_max_thr_update(BUF_MNG_WLAN_3_CNTR, p_dpi_cfg->bufmng_port_reservation.wlan_norm_max_fpm_tokens[3]);
    rc = rc ? rc : bufmng_max_thr_update(BUF_MNG_WLAN_HIGH_3_CNTR, p_dpi_cfg->bufmng_port_reservation.wlan_high_max_fpm_tokens[3]);

    for (i = 0; i < RDPA_MAX_DHD_OFFL_RADIOS; i++)
    {
        rc = rc ? rc : bufmng_rsrv_thr_update(BUF_MNG_WLAN_RX_0_CNTR + i, p_dpi_cfg->dhd_rsv_tokens[i]);
    }
#endif

    rc = rc ? rc : bufmng_rsrv_thr_update(BUF_MNG_WLAN_TOTAL_CNTR, p_dpi_cfg->bufmng_group_allocation.wlan_rsv_fpm_tokens);
    rc = rc ? rc : bufmng_max_thr_update(BUF_MNG_WLAN_TOTAL_CNTR, p_dpi_cfg->bufmng_group_allocation.wlan_max_fpm_tokens);

    total_thr = fpm_thr[FPM_WLAN_UG];  /* Total budget for WLAN_CPU group */

#if defined(BUFMNG_HW_QM_SUPPORT) 
#if !defined(RDP_SIM)
    rc = rc ? rc : bufmng_rsrv_thr_update(BUF_MNG_BE1_GROUP_CNTR, p_dpi_cfg->bufmng_group_allocation.be1_rsv_fpm_tokens);
    rc = rc ? rc : bufmng_max_thr_update(BUF_MNG_BE1_GROUP_CNTR, p_dpi_cfg->bufmng_group_allocation.be1_max_fpm_tokens);
    rc = rc ? rc : bufmng_rsrv_thr_update(BUF_MNG_BE2_GROUP_CNTR, p_dpi_cfg->bufmng_group_allocation.be2_rsv_fpm_tokens);
    rc = rc ? rc : bufmng_max_thr_update(BUF_MNG_BE2_GROUP_CNTR, p_dpi_cfg->bufmng_group_allocation.be2_max_fpm_tokens);
    rc = rc ? rc : bufmng_rsrv_thr_update(BUF_MNG_WIRED_GROUP_CNTR, p_dpi_cfg->bufmng_group_allocation.phy_rsv_fpm_tokens);
    rc = rc ? rc : bufmng_max_thr_update(BUF_MNG_WIRED_GROUP_CNTR, p_dpi_cfg->bufmng_group_allocation.phy_max_fpm_tokens);
#endif
    total_thr = total_available_tokens;
#endif

    group_rsv_tokens = p_dpi_cfg->bufmng_group_allocation.wlan_rsv_fpm_tokens + p_dpi_cfg->bufmng_group_allocation.be1_rsv_fpm_tokens +
            p_dpi_cfg->bufmng_group_allocation.be2_rsv_fpm_tokens + p_dpi_cfg->bufmng_group_allocation.phy_rsv_fpm_tokens;

#if !defined(RDP_SIM)
    port_rsv_tokens = p_dpi_cfg->bufmng_port_reservation.cpu_norm_rsv_fpm_tokens + p_dpi_cfg->bufmng_port_reservation.cpu_high_rsv_fpm_tokens +
            p_dpi_cfg->bufmng_port_reservation.wlan_norm_rsv_fpm_tokens[0] + p_dpi_cfg->bufmng_port_reservation.wlan_high_rsv_fpm_tokens[0] +
            p_dpi_cfg->bufmng_port_reservation.wlan_norm_rsv_fpm_tokens[1] + p_dpi_cfg->bufmng_port_reservation.wlan_high_rsv_fpm_tokens[1] +
            p_dpi_cfg->bufmng_port_reservation.wlan_norm_rsv_fpm_tokens[2] + p_dpi_cfg->bufmng_port_reservation.wlan_high_rsv_fpm_tokens[2] +
            p_dpi_cfg->bufmng_port_reservation.wlan_norm_rsv_fpm_tokens[3] + p_dpi_cfg->bufmng_port_reservation.wlan_high_rsv_fpm_tokens[3];
#else
   port_rsv_tokens = 0;
#endif

#if !defined(CONFIG_CPU_RX_FROM_XPM)
    if (!p_dpi_cfg->num_of_dhd_radios)
    {
        /* port created before dhd_init, so just wait with port reservation calculation */
        port_rsv_tokens = 0;
        dhd_rx_post_rsv_tokens = 0;
    }
#endif

    /* calculate total number of tokens available for oversubscri[tion */
#if defined(BUFMNG_HW_QM_SUPPORT)
    total_thr -=  group_rsv_tokens + port_rsv_tokens + dhd_rx_post_rsv_tokens;
#else
    /* dhd_rx_post_rsv_tokens was already deducted from fpm_thr[FPM_WLAN_UG] above */
    total_thr -=  group_rsv_tokens + port_rsv_tokens;
#endif

    if(total_thr < 0)
    {
        BDMF_TRACE_ERR("\n!! Buffer management total budget < 0 !!:  group_rsv_tokens = %d, port_rsv_tokens = %d, mbr_tokens = %d, total_thr = %d\n",
               group_rsv_tokens, port_rsv_tokens, p_dpi_cfg->fpm_tokens_allocation.mbr_rsv_fpm_tokens, total_thr);
        total_thr = 0;
    }

    /* for root node max_thr is meaningless, but set anyway for debug */
    rc = rc ? rc : bufmng_rsrv_thr_update(BUF_MNG_TOTAL_BUDGET_CNTR, total_thr);
    rc = rc ? rc : bufmng_max_thr_update(BUF_MNG_TOTAL_BUDGET_CNTR, total_thr);

    BDMF_TRACE_INFO("Buffer management set:  group_rsv_tokens = %d, port_rsv_tokens = %d, mbr_tokens = %d, total_thr = %d\n",
               group_rsv_tokens, port_rsv_tokens, p_dpi_cfg->fpm_tokens_allocation.mbr_rsv_fpm_tokens, total_thr);
#endif

#if defined(BUFFER_CONGESTION_MGT)
    /* The BCM thresholds are a function of the group thresholds, so update them too */
    set_bcm_thresholds(FPM_DS_UG);
    set_bcm_thresholds(FPM_US_UG);
#endif

    return rc;
}
