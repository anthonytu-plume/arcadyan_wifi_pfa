/*
   Copyright (c) 2026 Broadcom Corporation
   All Rights Reserved

    <:label-BRCM:2026:DUAL/GPL:standard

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

#include "drivers_xxv_onu_ag.h"
#include "drv_xxv_onu_xxv_onu_top_ag.h"
bdmf_error_t ag_drv_xxv_onu_top_xxv_onu_top_pbi_reset_set(const xxv_onu_top_xxv_onu_top_pbi_reset *xxv_onu_top_pbi_reset)
{
    uint32_t reg_xxv_onu_top_pbi_reset=0;

#ifdef VALIDATE_PARMS
    if(!xxv_onu_top_pbi_reset)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xxv_onu_top_pbi_reset->cfg_tod_rst_n >= _1BITS_MAX_VAL_) ||
       (xxv_onu_top_pbi_reset->cfg_olt_pmcrx0_rst_n >= _1BITS_MAX_VAL_) ||
       (xxv_onu_top_pbi_reset->cfg_olt_pmctx0_rst_n >= _1BITS_MAX_VAL_) ||
       (xxv_onu_top_pbi_reset->cfg_xxv_mprs0_rst_n >= _1BITS_MAX_VAL_) ||
       (xxv_onu_top_pbi_reset->cfg_xxv_pcs0_rst_n >= _1BITS_MAX_VAL_) ||
       (xxv_onu_top_pbi_reset->cfg_xxvif_rst_n >= _1BITS_MAX_VAL_) ||
       (xxv_onu_top_pbi_reset->cfg_xxv_epn_rst_n >= _1BITS_MAX_VAL_) ||
       (xxv_onu_top_pbi_reset->cfg_xxv_1g_path_rst_n >= _1BITS_MAX_VAL_) ||
       (xxv_onu_top_pbi_reset->cfg_xxv_top_rst_n >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_onu_top_pbi_reset = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_RESET, CFG_TOD_RST_N, reg_xxv_onu_top_pbi_reset, xxv_onu_top_pbi_reset->cfg_tod_rst_n);
    reg_xxv_onu_top_pbi_reset = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_RESET, CFG_OLT_PMCRX0_RST_N, reg_xxv_onu_top_pbi_reset, xxv_onu_top_pbi_reset->cfg_olt_pmcrx0_rst_n);
    reg_xxv_onu_top_pbi_reset = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_RESET, CFG_OLT_PMCTX0_RST_N, reg_xxv_onu_top_pbi_reset, xxv_onu_top_pbi_reset->cfg_olt_pmctx0_rst_n);
    reg_xxv_onu_top_pbi_reset = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_RESET, CFG_XXV_MPRS0_RST_N, reg_xxv_onu_top_pbi_reset, xxv_onu_top_pbi_reset->cfg_xxv_mprs0_rst_n);
    reg_xxv_onu_top_pbi_reset = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_RESET, CFG_XXV_PCS0_RST_N, reg_xxv_onu_top_pbi_reset, xxv_onu_top_pbi_reset->cfg_xxv_pcs0_rst_n);
    reg_xxv_onu_top_pbi_reset = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_RESET, CFG_XXVIF_RST_N, reg_xxv_onu_top_pbi_reset, xxv_onu_top_pbi_reset->cfg_xxvif_rst_n);
    reg_xxv_onu_top_pbi_reset = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_RESET, CFG_XXV_EPN_RST_N, reg_xxv_onu_top_pbi_reset, xxv_onu_top_pbi_reset->cfg_xxv_epn_rst_n);
    reg_xxv_onu_top_pbi_reset = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_RESET, CFG_XXV_1G_PATH_RST_N, reg_xxv_onu_top_pbi_reset, xxv_onu_top_pbi_reset->cfg_xxv_1g_path_rst_n);
    reg_xxv_onu_top_pbi_reset = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_RESET, CFG_XXV_TOP_RST_N, reg_xxv_onu_top_pbi_reset, xxv_onu_top_pbi_reset->cfg_xxv_top_rst_n);

    RU_REG_WRITE(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_RESET, reg_xxv_onu_top_pbi_reset);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_onu_top_xxv_onu_top_pbi_reset_get(xxv_onu_top_xxv_onu_top_pbi_reset *xxv_onu_top_pbi_reset)
{
    uint32_t reg_xxv_onu_top_pbi_reset=0;

#ifdef VALIDATE_PARMS
    if(!xxv_onu_top_pbi_reset)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_RESET, reg_xxv_onu_top_pbi_reset);

    xxv_onu_top_pbi_reset->cfg_tod_rst_n = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_RESET, CFG_TOD_RST_N, reg_xxv_onu_top_pbi_reset);
    xxv_onu_top_pbi_reset->cfg_olt_pmcrx0_rst_n = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_RESET, CFG_OLT_PMCRX0_RST_N, reg_xxv_onu_top_pbi_reset);
    xxv_onu_top_pbi_reset->cfg_olt_pmctx0_rst_n = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_RESET, CFG_OLT_PMCTX0_RST_N, reg_xxv_onu_top_pbi_reset);
    xxv_onu_top_pbi_reset->cfg_xxv_mprs0_rst_n = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_RESET, CFG_XXV_MPRS0_RST_N, reg_xxv_onu_top_pbi_reset);
    xxv_onu_top_pbi_reset->cfg_xxv_pcs0_rst_n = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_RESET, CFG_XXV_PCS0_RST_N, reg_xxv_onu_top_pbi_reset);
    xxv_onu_top_pbi_reset->cfg_xxvif_rst_n = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_RESET, CFG_XXVIF_RST_N, reg_xxv_onu_top_pbi_reset);
    xxv_onu_top_pbi_reset->cfg_xxv_epn_rst_n = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_RESET, CFG_XXV_EPN_RST_N, reg_xxv_onu_top_pbi_reset);
    xxv_onu_top_pbi_reset->cfg_xxv_1g_path_rst_n = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_RESET, CFG_XXV_1G_PATH_RST_N, reg_xxv_onu_top_pbi_reset);
    xxv_onu_top_pbi_reset->cfg_xxv_top_rst_n = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_RESET, CFG_XXV_TOP_RST_N, reg_xxv_onu_top_pbi_reset);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_onu_top_xxv_onu_top_pbi_int_set(const xxv_onu_top_xxv_onu_top_pbi_int *xxv_onu_top_pbi_int)
{
    uint32_t reg_xxv_onu_top_pbi_int=0;

#ifdef VALIDATE_PARMS
    if(!xxv_onu_top_pbi_int)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xxv_onu_top_pbi_int->xxv_top_regs_err_int >= _1BITS_MAX_VAL_) ||
       (xxv_onu_top_pbi_int->xxv_top_sw_int >= _1BITS_MAX_VAL_) ||
       (xxv_onu_top_pbi_int->xxvif_pbi_int >= _1BITS_MAX_VAL_) ||
       (xxv_onu_top_pbi_int->xxv_epn_pbi_int >= _1BITS_MAX_VAL_) ||
       (xxv_onu_top_pbi_int->xxv_pcs0_pbi_int >= _1BITS_MAX_VAL_) ||
       (xxv_onu_top_pbi_int->xxv_mprs0_pbi_int >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_onu_top_pbi_int = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_INT, XXV_TOP_REGS_ERR_INT, reg_xxv_onu_top_pbi_int, xxv_onu_top_pbi_int->xxv_top_regs_err_int);
    reg_xxv_onu_top_pbi_int = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_INT, XXV_TOP_SW_INT, reg_xxv_onu_top_pbi_int, xxv_onu_top_pbi_int->xxv_top_sw_int);
    reg_xxv_onu_top_pbi_int = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_INT, XXVIF_PBI_INT, reg_xxv_onu_top_pbi_int, xxv_onu_top_pbi_int->xxvif_pbi_int);
    reg_xxv_onu_top_pbi_int = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_INT, XXV_EPN_PBI_INT, reg_xxv_onu_top_pbi_int, xxv_onu_top_pbi_int->xxv_epn_pbi_int);
    reg_xxv_onu_top_pbi_int = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_INT, XXV_PCS0_PBI_INT, reg_xxv_onu_top_pbi_int, xxv_onu_top_pbi_int->xxv_pcs0_pbi_int);
    reg_xxv_onu_top_pbi_int = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_INT, XXV_MPRS0_PBI_INT, reg_xxv_onu_top_pbi_int, xxv_onu_top_pbi_int->xxv_mprs0_pbi_int);

    RU_REG_WRITE(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_INT, reg_xxv_onu_top_pbi_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_onu_top_xxv_onu_top_pbi_int_get(xxv_onu_top_xxv_onu_top_pbi_int *xxv_onu_top_pbi_int)
{
    uint32_t reg_xxv_onu_top_pbi_int=0;

#ifdef VALIDATE_PARMS
    if(!xxv_onu_top_pbi_int)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_INT, reg_xxv_onu_top_pbi_int);

    xxv_onu_top_pbi_int->xxv_top_regs_err_int = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_INT, XXV_TOP_REGS_ERR_INT, reg_xxv_onu_top_pbi_int);
    xxv_onu_top_pbi_int->xxv_top_sw_int = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_INT, XXV_TOP_SW_INT, reg_xxv_onu_top_pbi_int);
    xxv_onu_top_pbi_int->xxvif_pbi_int = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_INT, XXVIF_PBI_INT, reg_xxv_onu_top_pbi_int);
    xxv_onu_top_pbi_int->xxv_epn_pbi_int = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_INT, XXV_EPN_PBI_INT, reg_xxv_onu_top_pbi_int);
    xxv_onu_top_pbi_int->xxv_pcs0_pbi_int = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_INT, XXV_PCS0_PBI_INT, reg_xxv_onu_top_pbi_int);
    xxv_onu_top_pbi_int->xxv_mprs0_pbi_int = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_INT, XXV_MPRS0_PBI_INT, reg_xxv_onu_top_pbi_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_onu_top_xxv_onu_top_pbi_int_mask_set(const xxv_onu_top_xxv_onu_top_pbi_int_mask *xxv_onu_top_pbi_int_mask)
{
    uint32_t reg_xxv_onu_top_pbi_int_mask=0;

#ifdef VALIDATE_PARMS
    if(!xxv_onu_top_pbi_int_mask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xxv_onu_top_pbi_int_mask->xxv_top_regs_err_int_mask >= _1BITS_MAX_VAL_) ||
       (xxv_onu_top_pbi_int_mask->xxv_top_sw_int_mask >= _1BITS_MAX_VAL_) ||
       (xxv_onu_top_pbi_int_mask->xxvif_pbi_int_mask >= _1BITS_MAX_VAL_) ||
       (xxv_onu_top_pbi_int_mask->xxv_epn_pbi_int_mask >= _1BITS_MAX_VAL_) ||
       (xxv_onu_top_pbi_int_mask->xxv_pcs0_pbi_int_mask >= _1BITS_MAX_VAL_) ||
       (xxv_onu_top_pbi_int_mask->xxv_mprs0_pbi_int_mask >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_onu_top_pbi_int_mask = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_INT_MASK, XXV_TOP_REGS_ERR_INT_MASK, reg_xxv_onu_top_pbi_int_mask, xxv_onu_top_pbi_int_mask->xxv_top_regs_err_int_mask);
    reg_xxv_onu_top_pbi_int_mask = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_INT_MASK, XXV_TOP_SW_INT_MASK, reg_xxv_onu_top_pbi_int_mask, xxv_onu_top_pbi_int_mask->xxv_top_sw_int_mask);
    reg_xxv_onu_top_pbi_int_mask = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_INT_MASK, XXVIF_PBI_INT_MASK, reg_xxv_onu_top_pbi_int_mask, xxv_onu_top_pbi_int_mask->xxvif_pbi_int_mask);
    reg_xxv_onu_top_pbi_int_mask = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_INT_MASK, XXV_EPN_PBI_INT_MASK, reg_xxv_onu_top_pbi_int_mask, xxv_onu_top_pbi_int_mask->xxv_epn_pbi_int_mask);
    reg_xxv_onu_top_pbi_int_mask = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_INT_MASK, XXV_PCS0_PBI_INT_MASK, reg_xxv_onu_top_pbi_int_mask, xxv_onu_top_pbi_int_mask->xxv_pcs0_pbi_int_mask);
    reg_xxv_onu_top_pbi_int_mask = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_INT_MASK, XXV_MPRS0_PBI_INT_MASK, reg_xxv_onu_top_pbi_int_mask, xxv_onu_top_pbi_int_mask->xxv_mprs0_pbi_int_mask);

    RU_REG_WRITE(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_INT_MASK, reg_xxv_onu_top_pbi_int_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_onu_top_xxv_onu_top_pbi_int_mask_get(xxv_onu_top_xxv_onu_top_pbi_int_mask *xxv_onu_top_pbi_int_mask)
{
    uint32_t reg_xxv_onu_top_pbi_int_mask=0;

#ifdef VALIDATE_PARMS
    if(!xxv_onu_top_pbi_int_mask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_INT_MASK, reg_xxv_onu_top_pbi_int_mask);

    xxv_onu_top_pbi_int_mask->xxv_top_regs_err_int_mask = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_INT_MASK, XXV_TOP_REGS_ERR_INT_MASK, reg_xxv_onu_top_pbi_int_mask);
    xxv_onu_top_pbi_int_mask->xxv_top_sw_int_mask = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_INT_MASK, XXV_TOP_SW_INT_MASK, reg_xxv_onu_top_pbi_int_mask);
    xxv_onu_top_pbi_int_mask->xxvif_pbi_int_mask = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_INT_MASK, XXVIF_PBI_INT_MASK, reg_xxv_onu_top_pbi_int_mask);
    xxv_onu_top_pbi_int_mask->xxv_epn_pbi_int_mask = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_INT_MASK, XXV_EPN_PBI_INT_MASK, reg_xxv_onu_top_pbi_int_mask);
    xxv_onu_top_pbi_int_mask->xxv_pcs0_pbi_int_mask = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_INT_MASK, XXV_PCS0_PBI_INT_MASK, reg_xxv_onu_top_pbi_int_mask);
    xxv_onu_top_pbi_int_mask->xxv_mprs0_pbi_int_mask = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_INT_MASK, XXV_MPRS0_PBI_INT_MASK, reg_xxv_onu_top_pbi_int_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_onu_top_xxv_onu_top_pbi_sw_int_set(bdmf_boolean cfg_xxv_top_sw_int)
{
    uint32_t reg_xxv_onu_top_pbi_sw_int=0;

#ifdef VALIDATE_PARMS
    if((cfg_xxv_top_sw_int >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_onu_top_pbi_sw_int = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_SW_INT, CFG_XXV_TOP_SW_INT, reg_xxv_onu_top_pbi_sw_int, cfg_xxv_top_sw_int);

    RU_REG_WRITE(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_SW_INT, reg_xxv_onu_top_pbi_sw_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_onu_top_xxv_onu_top_pbi_sw_int_get(bdmf_boolean *cfg_xxv_top_sw_int)
{
    uint32_t reg_xxv_onu_top_pbi_sw_int=0;

#ifdef VALIDATE_PARMS
    if(!cfg_xxv_top_sw_int)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_SW_INT, reg_xxv_onu_top_pbi_sw_int);

    *cfg_xxv_top_sw_int = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_PBI_SW_INT, CFG_XXV_TOP_SW_INT, reg_xxv_onu_top_pbi_sw_int);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_onu_top_xxv_onu_top_mode_ch0_set(const xxv_onu_top_xxv_onu_top_mode_ch0 *xxv_onu_top_mode_ch0)
{
    uint32_t reg_xxv_onu_top_mode_ch0=0;

#ifdef VALIDATE_PARMS
    if(!xxv_onu_top_mode_ch0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((xxv_onu_top_mode_ch0->cfg_xxv_onu_use_txclk >= _1BITS_MAX_VAL_) ||
       (xxv_onu_top_mode_ch0->cfgenoltrxfrag0 >= _1BITS_MAX_VAL_) ||
       (xxv_onu_top_mode_ch0->cfgencrc8alt0 >= _1BITS_MAX_VAL_) ||
       (xxv_onu_top_mode_ch0->cfgenup25g0 >= _1BITS_MAX_VAL_) ||
       (xxv_onu_top_mode_ch0->cfg_pcs_tx_rx_loopback0 >= _1BITS_MAX_VAL_) ||
       (xxv_onu_top_mode_ch0->cfgpcsrxaemode0 >= _1BITS_MAX_VAL_) ||
       (xxv_onu_top_mode_ch0->cfgolttx0 >= _1BITS_MAX_VAL_) ||
       (xxv_onu_top_mode_ch0->cfgonutxoltrxloopback0 >= _1BITS_MAX_VAL_) ||
       (xxv_onu_top_mode_ch0->cfgolttxonurxloopback0 >= _1BITS_MAX_VAL_) ||
       (xxv_onu_top_mode_ch0->cfg_xxv_onu_enable0 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_onu_top_mode_ch0 = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_MODE_CH0, CFG_XXV_ONU_USE_TXCLK, reg_xxv_onu_top_mode_ch0, xxv_onu_top_mode_ch0->cfg_xxv_onu_use_txclk);
    reg_xxv_onu_top_mode_ch0 = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_MODE_CH0, CFGENOLTRXFRAG0, reg_xxv_onu_top_mode_ch0, xxv_onu_top_mode_ch0->cfgenoltrxfrag0);
    reg_xxv_onu_top_mode_ch0 = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_MODE_CH0, CFG_USE_PCS_LASER_EN, reg_xxv_onu_top_mode_ch0, xxv_onu_top_mode_ch0->cfg_use_pcs_laser_en);
    reg_xxv_onu_top_mode_ch0 = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_MODE_CH0, CFGENCRC8ALT0, reg_xxv_onu_top_mode_ch0, xxv_onu_top_mode_ch0->cfgencrc8alt0);
    reg_xxv_onu_top_mode_ch0 = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_MODE_CH0, CFGENUP25G0, reg_xxv_onu_top_mode_ch0, xxv_onu_top_mode_ch0->cfgenup25g0);
    reg_xxv_onu_top_mode_ch0 = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_MODE_CH0, CFG_PCS_TX_RX_LOOPBACK0, reg_xxv_onu_top_mode_ch0, xxv_onu_top_mode_ch0->cfg_pcs_tx_rx_loopback0);
    reg_xxv_onu_top_mode_ch0 = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_MODE_CH0, CFGPCSRXAEMODE0, reg_xxv_onu_top_mode_ch0, xxv_onu_top_mode_ch0->cfgpcsrxaemode0);
    reg_xxv_onu_top_mode_ch0 = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_MODE_CH0, CFGOLTTX0, reg_xxv_onu_top_mode_ch0, xxv_onu_top_mode_ch0->cfgolttx0);
    reg_xxv_onu_top_mode_ch0 = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_MODE_CH0, CFGONUTXOLTRXLOOPBACK0, reg_xxv_onu_top_mode_ch0, xxv_onu_top_mode_ch0->cfgonutxoltrxloopback0);
    reg_xxv_onu_top_mode_ch0 = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_MODE_CH0, CFGOLTTXONURXLOOPBACK0, reg_xxv_onu_top_mode_ch0, xxv_onu_top_mode_ch0->cfgolttxonurxloopback0);
    reg_xxv_onu_top_mode_ch0 = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_MODE_CH0, CFG_XXV_ONU_ENABLE0, reg_xxv_onu_top_mode_ch0, xxv_onu_top_mode_ch0->cfg_xxv_onu_enable0);

    RU_REG_WRITE(0, XXV_ONU_TOP, XXV_ONU_TOP_MODE_CH0, reg_xxv_onu_top_mode_ch0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_onu_top_xxv_onu_top_mode_ch0_get(xxv_onu_top_xxv_onu_top_mode_ch0 *xxv_onu_top_mode_ch0)
{
    uint32_t reg_xxv_onu_top_mode_ch0=0;

#ifdef VALIDATE_PARMS
    if(!xxv_onu_top_mode_ch0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_ONU_TOP, XXV_ONU_TOP_MODE_CH0, reg_xxv_onu_top_mode_ch0);

    xxv_onu_top_mode_ch0->cfg_xxv_onu_use_txclk = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_MODE_CH0, CFG_XXV_ONU_USE_TXCLK, reg_xxv_onu_top_mode_ch0);
    xxv_onu_top_mode_ch0->cfgenoltrxfrag0 = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_MODE_CH0, CFGENOLTRXFRAG0, reg_xxv_onu_top_mode_ch0);
    xxv_onu_top_mode_ch0->cfg_use_pcs_laser_en = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_MODE_CH0, CFG_USE_PCS_LASER_EN, reg_xxv_onu_top_mode_ch0);
    xxv_onu_top_mode_ch0->cfgencrc8alt0 = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_MODE_CH0, CFGENCRC8ALT0, reg_xxv_onu_top_mode_ch0);
    xxv_onu_top_mode_ch0->cfgenup25g0 = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_MODE_CH0, CFGENUP25G0, reg_xxv_onu_top_mode_ch0);
    xxv_onu_top_mode_ch0->cfg_pcs_tx_rx_loopback0 = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_MODE_CH0, CFG_PCS_TX_RX_LOOPBACK0, reg_xxv_onu_top_mode_ch0);
    xxv_onu_top_mode_ch0->cfgpcsrxaemode0 = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_MODE_CH0, CFGPCSRXAEMODE0, reg_xxv_onu_top_mode_ch0);
    xxv_onu_top_mode_ch0->cfgolttx0 = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_MODE_CH0, CFGOLTTX0, reg_xxv_onu_top_mode_ch0);
    xxv_onu_top_mode_ch0->cfgonutxoltrxloopback0 = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_MODE_CH0, CFGONUTXOLTRXLOOPBACK0, reg_xxv_onu_top_mode_ch0);
    xxv_onu_top_mode_ch0->cfgolttxonurxloopback0 = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_MODE_CH0, CFGOLTTXONURXLOOPBACK0, reg_xxv_onu_top_mode_ch0);
    xxv_onu_top_mode_ch0->cfg_xxv_onu_enable0 = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_MODE_CH0, CFG_XXV_ONU_ENABLE0, reg_xxv_onu_top_mode_ch0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_onu_top_xxv_onu_top_tod_config_ch0_set(bdmf_boolean cfg_ts48_pre_sync_fifo_disable0, uint8_t cfg_ts48_pre_sync_fifo_load_rate0, uint16_t cfg_ts48_offset0)
{
    uint32_t reg_xxv_onu_top_tod_config_ch0=0;

#ifdef VALIDATE_PARMS
    if((cfg_ts48_pre_sync_fifo_disable0 >= _1BITS_MAX_VAL_) ||
       (cfg_ts48_pre_sync_fifo_load_rate0 >= _5BITS_MAX_VAL_) ||
       (cfg_ts48_offset0 >= _10BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_xxv_onu_top_tod_config_ch0 = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_TOD_CONFIG_CH0, CFG_TS48_PRE_SYNC_FIFO_DISABLE0, reg_xxv_onu_top_tod_config_ch0, cfg_ts48_pre_sync_fifo_disable0);
    reg_xxv_onu_top_tod_config_ch0 = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_TOD_CONFIG_CH0, CFG_TS48_PRE_SYNC_FIFO_LOAD_RATE0, reg_xxv_onu_top_tod_config_ch0, cfg_ts48_pre_sync_fifo_load_rate0);
    reg_xxv_onu_top_tod_config_ch0 = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_TOD_CONFIG_CH0, CFG_TS48_OFFSET0, reg_xxv_onu_top_tod_config_ch0, cfg_ts48_offset0);

    RU_REG_WRITE(0, XXV_ONU_TOP, XXV_ONU_TOP_TOD_CONFIG_CH0, reg_xxv_onu_top_tod_config_ch0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_onu_top_xxv_onu_top_tod_config_ch0_get(bdmf_boolean *cfg_ts48_pre_sync_fifo_disable0, uint8_t *cfg_ts48_pre_sync_fifo_load_rate0, uint16_t *cfg_ts48_offset0)
{
    uint32_t reg_xxv_onu_top_tod_config_ch0=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ts48_pre_sync_fifo_disable0 || !cfg_ts48_pre_sync_fifo_load_rate0 || !cfg_ts48_offset0)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_ONU_TOP, XXV_ONU_TOP_TOD_CONFIG_CH0, reg_xxv_onu_top_tod_config_ch0);

    *cfg_ts48_pre_sync_fifo_disable0 = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_TOD_CONFIG_CH0, CFG_TS48_PRE_SYNC_FIFO_DISABLE0, reg_xxv_onu_top_tod_config_ch0);
    *cfg_ts48_pre_sync_fifo_load_rate0 = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_TOD_CONFIG_CH0, CFG_TS48_PRE_SYNC_FIFO_LOAD_RATE0, reg_xxv_onu_top_tod_config_ch0);
    *cfg_ts48_offset0 = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_TOD_CONFIG_CH0, CFG_TS48_OFFSET0, reg_xxv_onu_top_tod_config_ch0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_onu_top_xxv_onu_top_spare_set(uint32_t cfg_xxv_top_spare_regs)
{
    uint32_t reg_xxv_onu_top_spare=0;

#ifdef VALIDATE_PARMS
#endif

    reg_xxv_onu_top_spare = RU_FIELD_SET(0, XXV_ONU_TOP, XXV_ONU_TOP_SPARE, CFG_XXV_TOP_SPARE_REGS, reg_xxv_onu_top_spare, cfg_xxv_top_spare_regs);

    RU_REG_WRITE(0, XXV_ONU_TOP, XXV_ONU_TOP_SPARE, reg_xxv_onu_top_spare);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_onu_top_xxv_onu_top_spare_get(uint32_t *cfg_xxv_top_spare_regs)
{
    uint32_t reg_xxv_onu_top_spare=0;

#ifdef VALIDATE_PARMS
    if(!cfg_xxv_top_spare_regs)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_ONU_TOP, XXV_ONU_TOP_SPARE, reg_xxv_onu_top_spare);

    *cfg_xxv_top_spare_regs = RU_FIELD_GET(0, XXV_ONU_TOP, XXV_ONU_TOP_SPARE, CFG_XXV_TOP_SPARE_REGS, reg_xxv_onu_top_spare);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_onu_top_epon_top_tod_config_set(const xxv_onu_top_epon_top_tod_config *epon_top_tod_config)
{
    uint32_t reg_epon_top_tod_config=0;

#ifdef VALIDATE_PARMS
    if(!epon_top_tod_config)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if((epon_top_tod_config->cfg_tod_load_ns >= _1BITS_MAX_VAL_) ||
       (epon_top_tod_config->cfg_tod_5g >= _1BITS_MAX_VAL_) ||
       (epon_top_tod_config->cfg_tod_read >= _1BITS_MAX_VAL_) ||
       (epon_top_tod_config->cfg_tod_read_sel >= _2BITS_MAX_VAL_) ||
       (epon_top_tod_config->cfg_tod_pps_clear >= _1BITS_MAX_VAL_) ||
       (epon_top_tod_config->cfg_tod_load >= _1BITS_MAX_VAL_) ||
       (epon_top_tod_config->cfg_tod_seconds >= _19BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_epon_top_tod_config = RU_FIELD_SET(0, XXV_ONU_TOP, EPON_TOP_TOD_CONFIG, CFG_TOD_LOAD_NS, reg_epon_top_tod_config, epon_top_tod_config->cfg_tod_load_ns);
    reg_epon_top_tod_config = RU_FIELD_SET(0, XXV_ONU_TOP, EPON_TOP_TOD_CONFIG, CFG_TOD_5G, reg_epon_top_tod_config, epon_top_tod_config->cfg_tod_5g);
    reg_epon_top_tod_config = RU_FIELD_SET(0, XXV_ONU_TOP, EPON_TOP_TOD_CONFIG, CFG_TOD_READ, reg_epon_top_tod_config, epon_top_tod_config->cfg_tod_read);
    reg_epon_top_tod_config = RU_FIELD_SET(0, XXV_ONU_TOP, EPON_TOP_TOD_CONFIG, CFG_TOD_READ_SEL, reg_epon_top_tod_config, epon_top_tod_config->cfg_tod_read_sel);
    reg_epon_top_tod_config = RU_FIELD_SET(0, XXV_ONU_TOP, EPON_TOP_TOD_CONFIG, CFG_TOD_PPS_CLEAR, reg_epon_top_tod_config, epon_top_tod_config->cfg_tod_pps_clear);
    reg_epon_top_tod_config = RU_FIELD_SET(0, XXV_ONU_TOP, EPON_TOP_TOD_CONFIG, CFG_TOD_LOAD, reg_epon_top_tod_config, epon_top_tod_config->cfg_tod_load);
    reg_epon_top_tod_config = RU_FIELD_SET(0, XXV_ONU_TOP, EPON_TOP_TOD_CONFIG, CFG_TOD_SECONDS, reg_epon_top_tod_config, epon_top_tod_config->cfg_tod_seconds);

    RU_REG_WRITE(0, XXV_ONU_TOP, EPON_TOP_TOD_CONFIG, reg_epon_top_tod_config);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_onu_top_epon_top_tod_config_get(xxv_onu_top_epon_top_tod_config *epon_top_tod_config)
{
    uint32_t reg_epon_top_tod_config=0;

#ifdef VALIDATE_PARMS
    if(!epon_top_tod_config)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_ONU_TOP, EPON_TOP_TOD_CONFIG, reg_epon_top_tod_config);

    epon_top_tod_config->cfg_tod_load_ns = RU_FIELD_GET(0, XXV_ONU_TOP, EPON_TOP_TOD_CONFIG, CFG_TOD_LOAD_NS, reg_epon_top_tod_config);
    epon_top_tod_config->cfg_tod_5g = RU_FIELD_GET(0, XXV_ONU_TOP, EPON_TOP_TOD_CONFIG, CFG_TOD_5G, reg_epon_top_tod_config);
    epon_top_tod_config->cfg_tod_read = RU_FIELD_GET(0, XXV_ONU_TOP, EPON_TOP_TOD_CONFIG, CFG_TOD_READ, reg_epon_top_tod_config);
    epon_top_tod_config->cfg_tod_read_sel = RU_FIELD_GET(0, XXV_ONU_TOP, EPON_TOP_TOD_CONFIG, CFG_TOD_READ_SEL, reg_epon_top_tod_config);
    epon_top_tod_config->cfg_tod_pps_clear = RU_FIELD_GET(0, XXV_ONU_TOP, EPON_TOP_TOD_CONFIG, CFG_TOD_PPS_CLEAR, reg_epon_top_tod_config);
    epon_top_tod_config->cfg_tod_load = RU_FIELD_GET(0, XXV_ONU_TOP, EPON_TOP_TOD_CONFIG, CFG_TOD_LOAD, reg_epon_top_tod_config);
    epon_top_tod_config->cfg_tod_seconds = RU_FIELD_GET(0, XXV_ONU_TOP, EPON_TOP_TOD_CONFIG, CFG_TOD_SECONDS, reg_epon_top_tod_config);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_onu_top_epon_top_tod_ns_set(uint32_t cfg_tod_ns)
{
    uint32_t reg_epon_top_tod_ns=0;

#ifdef VALIDATE_PARMS
#endif

    reg_epon_top_tod_ns = RU_FIELD_SET(0, XXV_ONU_TOP, EPON_TOP_TOD_NS, CFG_TOD_NS, reg_epon_top_tod_ns, cfg_tod_ns);

    RU_REG_WRITE(0, XXV_ONU_TOP, EPON_TOP_TOD_NS, reg_epon_top_tod_ns);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_onu_top_epon_top_tod_ns_get(uint32_t *cfg_tod_ns)
{
    uint32_t reg_epon_top_tod_ns=0;

#ifdef VALIDATE_PARMS
    if(!cfg_tod_ns)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_ONU_TOP, EPON_TOP_TOD_NS, reg_epon_top_tod_ns);

    *cfg_tod_ns = RU_FIELD_GET(0, XXV_ONU_TOP, EPON_TOP_TOD_NS, CFG_TOD_NS, reg_epon_top_tod_ns);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_onu_top_epon_top_tod_mpcp_set(uint32_t cfg_tod_mpcp)
{
    uint32_t reg_epon_top_tod_mpcp=0;

#ifdef VALIDATE_PARMS
#endif

    reg_epon_top_tod_mpcp = RU_FIELD_SET(0, XXV_ONU_TOP, EPON_TOP_TOD_MPCP, CFG_TOD_MPCP, reg_epon_top_tod_mpcp, cfg_tod_mpcp);

    RU_REG_WRITE(0, XXV_ONU_TOP, EPON_TOP_TOD_MPCP, reg_epon_top_tod_mpcp);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_onu_top_epon_top_tod_mpcp_get(uint32_t *cfg_tod_mpcp)
{
    uint32_t reg_epon_top_tod_mpcp=0;

#ifdef VALIDATE_PARMS
    if(!cfg_tod_mpcp)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_ONU_TOP, EPON_TOP_TOD_MPCP, reg_epon_top_tod_mpcp);

    *cfg_tod_mpcp = RU_FIELD_GET(0, XXV_ONU_TOP, EPON_TOP_TOD_MPCP, CFG_TOD_MPCP, reg_epon_top_tod_mpcp);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_onu_top_epon_top_ts48_msb_get(uint16_t *ts48_epon_read_msb)
{
    uint32_t reg_epon_top_ts48_msb=0;

#ifdef VALIDATE_PARMS
    if(!ts48_epon_read_msb)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_ONU_TOP, EPON_TOP_TS48_MSB, reg_epon_top_ts48_msb);

    *ts48_epon_read_msb = RU_FIELD_GET(0, XXV_ONU_TOP, EPON_TOP_TS48_MSB, TS48_EPON_READ_MSB, reg_epon_top_ts48_msb);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_onu_top_epon_top_ts48_lsb_get(uint32_t *ts48_epon_read_lsb)
{
    uint32_t reg_epon_top_ts48_lsb=0;

#ifdef VALIDATE_PARMS
    if(!ts48_epon_read_lsb)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_ONU_TOP, EPON_TOP_TS48_LSB, reg_epon_top_ts48_lsb);

    *ts48_epon_read_lsb = RU_FIELD_GET(0, XXV_ONU_TOP, EPON_TOP_TS48_LSB, TS48_EPON_READ_LSB, reg_epon_top_ts48_lsb);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_onu_top_epon_top_tsec_get(uint32_t *tsec_epon_read)
{
    uint32_t reg_epon_top_tsec=0;

#ifdef VALIDATE_PARMS
    if(!tsec_epon_read)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_ONU_TOP, EPON_TOP_TSEC, reg_epon_top_tsec);

    *tsec_epon_read = RU_FIELD_GET(0, XXV_ONU_TOP, EPON_TOP_TSEC, TSEC_EPON_READ, reg_epon_top_tsec);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_onu_top_epon_top_tns_epon_get(uint32_t *tns_epon_read)
{
    uint32_t reg_epon_top_tns_epon=0;

#ifdef VALIDATE_PARMS
    if(!tns_epon_read)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_ONU_TOP, EPON_TOP_TNS_EPON, reg_epon_top_tns_epon);

    *tns_epon_read = RU_FIELD_GET(0, XXV_ONU_TOP, EPON_TOP_TNS_EPON, TNS_EPON_READ, reg_epon_top_tns_epon);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_onu_top_epon_top_ts48_match_value_set(uint32_t cfg_ts48_mpcp_match_value)
{
    uint32_t reg_epon_top_ts48_match_value=0;

#ifdef VALIDATE_PARMS
#endif

    reg_epon_top_ts48_match_value = RU_FIELD_SET(0, XXV_ONU_TOP, EPON_TOP_TS48_MATCH_VALUE, CFG_TS48_MPCP_MATCH_VALUE, reg_epon_top_ts48_match_value, cfg_ts48_mpcp_match_value);

    RU_REG_WRITE(0, XXV_ONU_TOP, EPON_TOP_TS48_MATCH_VALUE, reg_epon_top_ts48_match_value);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_xxv_onu_top_epon_top_ts48_match_value_get(uint32_t *cfg_ts48_mpcp_match_value)
{
    uint32_t reg_epon_top_ts48_match_value=0;

#ifdef VALIDATE_PARMS
    if(!cfg_ts48_mpcp_match_value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
#endif

    RU_REG_READ(0, XXV_ONU_TOP, EPON_TOP_TS48_MATCH_VALUE, reg_epon_top_ts48_match_value);

    *cfg_ts48_mpcp_match_value = RU_FIELD_GET(0, XXV_ONU_TOP, EPON_TOP_TS48_MATCH_VALUE, CFG_TS48_MPCP_MATCH_VALUE, reg_epon_top_ts48_match_value);

    return BDMF_ERR_OK;
}

#ifdef USE_BDMF_SHELL
enum
{
    BDMF_xxv_onu_top_pbi_reset,
    BDMF_xxv_onu_top_pbi_int,
    BDMF_xxv_onu_top_pbi_int_mask,
    BDMF_xxv_onu_top_pbi_sw_int,
    BDMF_xxv_onu_top_mode_ch0,
    BDMF_xxv_onu_top_tod_config_ch0,
    BDMF_xxv_onu_top_spare,
    BDMF_epon_top_tod_config,
    BDMF_epon_top_tod_ns,
    BDMF_epon_top_tod_mpcp,
    BDMF_epon_top_ts48_msb,
    BDMF_epon_top_ts48_lsb,
    BDMF_epon_top_tsec,
    BDMF_epon_top_tns_epon,
    BDMF_epon_top_ts48_match_value,
};

typedef enum
{
    bdmf_address_xxv_onu_top_pbi_reset,
    bdmf_address_xxv_onu_top_pbi_int,
    bdmf_address_xxv_onu_top_pbi_int_mask,
    bdmf_address_xxv_onu_top_pbi_sw_int,
    bdmf_address_xxv_onu_top_mode_ch0,
    bdmf_address_xxv_onu_top_tod_config_ch0,
    bdmf_address_xxv_onu_top_spare,
    bdmf_address_epon_top_tod_config,
    bdmf_address_epon_top_tod_ns,
    bdmf_address_epon_top_tod_mpcp,
    bdmf_address_epon_top_ts48_msb,
    bdmf_address_epon_top_ts48_lsb,
    bdmf_address_epon_top_tsec,
    bdmf_address_epon_top_tns_epon,
    bdmf_address_epon_top_ts48_match_value,
}
bdmf_address;

static int bcm_xxv_onu_top_cli_set(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err;

    switch(parm[0].value.unumber)
    {
    case BDMF_xxv_onu_top_pbi_reset:
    {
        xxv_onu_top_xxv_onu_top_pbi_reset xxv_onu_top_pbi_reset = { .cfg_tod_rst_n=parm[1].value.unumber, .cfg_olt_pmcrx0_rst_n=parm[2].value.unumber, .cfg_olt_pmctx0_rst_n=parm[3].value.unumber, .cfg_xxv_mprs0_rst_n=parm[4].value.unumber, .cfg_xxv_pcs0_rst_n=parm[5].value.unumber, .cfg_xxvif_rst_n=parm[6].value.unumber, .cfg_xxv_epn_rst_n=parm[7].value.unumber, .cfg_xxv_1g_path_rst_n=parm[8].value.unumber, .cfg_xxv_top_rst_n=parm[9].value.unumber};
        err = ag_drv_xxv_onu_top_xxv_onu_top_pbi_reset_set(&xxv_onu_top_pbi_reset);
        break;
    }
    case BDMF_xxv_onu_top_pbi_int:
    {
        xxv_onu_top_xxv_onu_top_pbi_int xxv_onu_top_pbi_int = { .xxv_top_regs_err_int=parm[1].value.unumber, .xxv_top_sw_int=parm[2].value.unumber, .xxvif_pbi_int=parm[3].value.unumber, .xxv_epn_pbi_int=parm[4].value.unumber, .xxv_pcs0_pbi_int=parm[5].value.unumber, .xxv_mprs0_pbi_int=parm[6].value.unumber};
        err = ag_drv_xxv_onu_top_xxv_onu_top_pbi_int_set(&xxv_onu_top_pbi_int);
        break;
    }
    case BDMF_xxv_onu_top_pbi_int_mask:
    {
        xxv_onu_top_xxv_onu_top_pbi_int_mask xxv_onu_top_pbi_int_mask = { .xxv_top_regs_err_int_mask=parm[1].value.unumber, .xxv_top_sw_int_mask=parm[2].value.unumber, .xxvif_pbi_int_mask=parm[3].value.unumber, .xxv_epn_pbi_int_mask=parm[4].value.unumber, .xxv_pcs0_pbi_int_mask=parm[5].value.unumber, .xxv_mprs0_pbi_int_mask=parm[6].value.unumber};
        err = ag_drv_xxv_onu_top_xxv_onu_top_pbi_int_mask_set(&xxv_onu_top_pbi_int_mask);
        break;
    }
    case BDMF_xxv_onu_top_pbi_sw_int:
        err = ag_drv_xxv_onu_top_xxv_onu_top_pbi_sw_int_set(parm[1].value.unumber);
        break;
    case BDMF_xxv_onu_top_mode_ch0:
    {
        xxv_onu_top_xxv_onu_top_mode_ch0 xxv_onu_top_mode_ch0 = { .cfg_xxv_onu_use_txclk=parm[1].value.unumber, .cfgenoltrxfrag0=parm[2].value.unumber, .cfg_use_pcs_laser_en=parm[3].value.unumber, .cfgencrc8alt0=parm[4].value.unumber, .cfgenup25g0=parm[5].value.unumber, .cfg_pcs_tx_rx_loopback0=parm[6].value.unumber, .cfgpcsrxaemode0=parm[7].value.unumber, .cfgolttx0=parm[8].value.unumber, .cfgonutxoltrxloopback0=parm[9].value.unumber, .cfgolttxonurxloopback0=parm[10].value.unumber, .cfg_xxv_onu_enable0=parm[11].value.unumber};
        err = ag_drv_xxv_onu_top_xxv_onu_top_mode_ch0_set(&xxv_onu_top_mode_ch0);
        break;
    }
    case BDMF_xxv_onu_top_tod_config_ch0:
        err = ag_drv_xxv_onu_top_xxv_onu_top_tod_config_ch0_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case BDMF_xxv_onu_top_spare:
        err = ag_drv_xxv_onu_top_xxv_onu_top_spare_set(parm[1].value.unumber);
        break;
    case BDMF_epon_top_tod_config:
    {
        xxv_onu_top_epon_top_tod_config epon_top_tod_config = { .cfg_tod_load_ns=parm[1].value.unumber, .cfg_tod_5g=parm[2].value.unumber, .cfg_tod_read=parm[3].value.unumber, .cfg_tod_read_sel=parm[4].value.unumber, .cfg_tod_pps_clear=parm[5].value.unumber, .cfg_tod_load=parm[6].value.unumber, .cfg_tod_seconds=parm[7].value.unumber};
        err = ag_drv_xxv_onu_top_epon_top_tod_config_set(&epon_top_tod_config);
        break;
    }
    case BDMF_epon_top_tod_ns:
        err = ag_drv_xxv_onu_top_epon_top_tod_ns_set(parm[1].value.unumber);
        break;
    case BDMF_epon_top_tod_mpcp:
        err = ag_drv_xxv_onu_top_epon_top_tod_mpcp_set(parm[1].value.unumber);
        break;
    case BDMF_epon_top_ts48_match_value:
        err = ag_drv_xxv_onu_top_epon_top_ts48_match_value_set(parm[1].value.unumber);
        break;
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

static int bcm_xxv_onu_top_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t err;

    switch(parm[0].value.unumber)
    {
    case BDMF_xxv_onu_top_pbi_reset:
    {
        xxv_onu_top_xxv_onu_top_pbi_reset xxv_onu_top_pbi_reset;
        err = ag_drv_xxv_onu_top_xxv_onu_top_pbi_reset_get(&xxv_onu_top_pbi_reset);
        bdmf_session_print(session, "cfg_tod_rst_n = %u = 0x%x\n", xxv_onu_top_pbi_reset.cfg_tod_rst_n, xxv_onu_top_pbi_reset.cfg_tod_rst_n);
        bdmf_session_print(session, "cfg_olt_pmcrx0_rst_n = %u = 0x%x\n", xxv_onu_top_pbi_reset.cfg_olt_pmcrx0_rst_n, xxv_onu_top_pbi_reset.cfg_olt_pmcrx0_rst_n);
        bdmf_session_print(session, "cfg_olt_pmctx0_rst_n = %u = 0x%x\n", xxv_onu_top_pbi_reset.cfg_olt_pmctx0_rst_n, xxv_onu_top_pbi_reset.cfg_olt_pmctx0_rst_n);
        bdmf_session_print(session, "cfg_xxv_mprs0_rst_n = %u = 0x%x\n", xxv_onu_top_pbi_reset.cfg_xxv_mprs0_rst_n, xxv_onu_top_pbi_reset.cfg_xxv_mprs0_rst_n);
        bdmf_session_print(session, "cfg_xxv_pcs0_rst_n = %u = 0x%x\n", xxv_onu_top_pbi_reset.cfg_xxv_pcs0_rst_n, xxv_onu_top_pbi_reset.cfg_xxv_pcs0_rst_n);
        bdmf_session_print(session, "cfg_xxvif_rst_n = %u = 0x%x\n", xxv_onu_top_pbi_reset.cfg_xxvif_rst_n, xxv_onu_top_pbi_reset.cfg_xxvif_rst_n);
        bdmf_session_print(session, "cfg_xxv_epn_rst_n = %u = 0x%x\n", xxv_onu_top_pbi_reset.cfg_xxv_epn_rst_n, xxv_onu_top_pbi_reset.cfg_xxv_epn_rst_n);
        bdmf_session_print(session, "cfg_xxv_1g_path_rst_n = %u = 0x%x\n", xxv_onu_top_pbi_reset.cfg_xxv_1g_path_rst_n, xxv_onu_top_pbi_reset.cfg_xxv_1g_path_rst_n);
        bdmf_session_print(session, "cfg_xxv_top_rst_n = %u = 0x%x\n", xxv_onu_top_pbi_reset.cfg_xxv_top_rst_n, xxv_onu_top_pbi_reset.cfg_xxv_top_rst_n);
        break;
    }
    case BDMF_xxv_onu_top_pbi_int:
    {
        xxv_onu_top_xxv_onu_top_pbi_int xxv_onu_top_pbi_int;
        err = ag_drv_xxv_onu_top_xxv_onu_top_pbi_int_get(&xxv_onu_top_pbi_int);
        bdmf_session_print(session, "xxv_top_regs_err_int = %u = 0x%x\n", xxv_onu_top_pbi_int.xxv_top_regs_err_int, xxv_onu_top_pbi_int.xxv_top_regs_err_int);
        bdmf_session_print(session, "xxv_top_sw_int = %u = 0x%x\n", xxv_onu_top_pbi_int.xxv_top_sw_int, xxv_onu_top_pbi_int.xxv_top_sw_int);
        bdmf_session_print(session, "xxvif_pbi_int = %u = 0x%x\n", xxv_onu_top_pbi_int.xxvif_pbi_int, xxv_onu_top_pbi_int.xxvif_pbi_int);
        bdmf_session_print(session, "xxv_epn_pbi_int = %u = 0x%x\n", xxv_onu_top_pbi_int.xxv_epn_pbi_int, xxv_onu_top_pbi_int.xxv_epn_pbi_int);
        bdmf_session_print(session, "xxv_pcs0_pbi_int = %u = 0x%x\n", xxv_onu_top_pbi_int.xxv_pcs0_pbi_int, xxv_onu_top_pbi_int.xxv_pcs0_pbi_int);
        bdmf_session_print(session, "xxv_mprs0_pbi_int = %u = 0x%x\n", xxv_onu_top_pbi_int.xxv_mprs0_pbi_int, xxv_onu_top_pbi_int.xxv_mprs0_pbi_int);
        break;
    }
    case BDMF_xxv_onu_top_pbi_int_mask:
    {
        xxv_onu_top_xxv_onu_top_pbi_int_mask xxv_onu_top_pbi_int_mask;
        err = ag_drv_xxv_onu_top_xxv_onu_top_pbi_int_mask_get(&xxv_onu_top_pbi_int_mask);
        bdmf_session_print(session, "xxv_top_regs_err_int_mask = %u = 0x%x\n", xxv_onu_top_pbi_int_mask.xxv_top_regs_err_int_mask, xxv_onu_top_pbi_int_mask.xxv_top_regs_err_int_mask);
        bdmf_session_print(session, "xxv_top_sw_int_mask = %u = 0x%x\n", xxv_onu_top_pbi_int_mask.xxv_top_sw_int_mask, xxv_onu_top_pbi_int_mask.xxv_top_sw_int_mask);
        bdmf_session_print(session, "xxvif_pbi_int_mask = %u = 0x%x\n", xxv_onu_top_pbi_int_mask.xxvif_pbi_int_mask, xxv_onu_top_pbi_int_mask.xxvif_pbi_int_mask);
        bdmf_session_print(session, "xxv_epn_pbi_int_mask = %u = 0x%x\n", xxv_onu_top_pbi_int_mask.xxv_epn_pbi_int_mask, xxv_onu_top_pbi_int_mask.xxv_epn_pbi_int_mask);
        bdmf_session_print(session, "xxv_pcs0_pbi_int_mask = %u = 0x%x\n", xxv_onu_top_pbi_int_mask.xxv_pcs0_pbi_int_mask, xxv_onu_top_pbi_int_mask.xxv_pcs0_pbi_int_mask);
        bdmf_session_print(session, "xxv_mprs0_pbi_int_mask = %u = 0x%x\n", xxv_onu_top_pbi_int_mask.xxv_mprs0_pbi_int_mask, xxv_onu_top_pbi_int_mask.xxv_mprs0_pbi_int_mask);
        break;
    }
    case BDMF_xxv_onu_top_pbi_sw_int:
    {
        bdmf_boolean cfg_xxv_top_sw_int;
        err = ag_drv_xxv_onu_top_xxv_onu_top_pbi_sw_int_get(&cfg_xxv_top_sw_int);
        bdmf_session_print(session, "cfg_xxv_top_sw_int = %u = 0x%x\n", cfg_xxv_top_sw_int, cfg_xxv_top_sw_int);
        break;
    }
    case BDMF_xxv_onu_top_mode_ch0:
    {
        xxv_onu_top_xxv_onu_top_mode_ch0 xxv_onu_top_mode_ch0;
        err = ag_drv_xxv_onu_top_xxv_onu_top_mode_ch0_get(&xxv_onu_top_mode_ch0);
        bdmf_session_print(session, "cfg_xxv_onu_use_txclk = %u = 0x%x\n", xxv_onu_top_mode_ch0.cfg_xxv_onu_use_txclk, xxv_onu_top_mode_ch0.cfg_xxv_onu_use_txclk);
        bdmf_session_print(session, "cfgenoltrxfrag0 = %u = 0x%x\n", xxv_onu_top_mode_ch0.cfgenoltrxfrag0, xxv_onu_top_mode_ch0.cfgenoltrxfrag0);
        bdmf_session_print(session, "cfg_use_pcs_laser_en = %u = 0x%x\n", xxv_onu_top_mode_ch0.cfg_use_pcs_laser_en, xxv_onu_top_mode_ch0.cfg_use_pcs_laser_en);
        bdmf_session_print(session, "cfgencrc8alt0 = %u = 0x%x\n", xxv_onu_top_mode_ch0.cfgencrc8alt0, xxv_onu_top_mode_ch0.cfgencrc8alt0);
        bdmf_session_print(session, "cfgenup25g0 = %u = 0x%x\n", xxv_onu_top_mode_ch0.cfgenup25g0, xxv_onu_top_mode_ch0.cfgenup25g0);
        bdmf_session_print(session, "cfg_pcs_tx_rx_loopback0 = %u = 0x%x\n", xxv_onu_top_mode_ch0.cfg_pcs_tx_rx_loopback0, xxv_onu_top_mode_ch0.cfg_pcs_tx_rx_loopback0);
        bdmf_session_print(session, "cfgpcsrxaemode0 = %u = 0x%x\n", xxv_onu_top_mode_ch0.cfgpcsrxaemode0, xxv_onu_top_mode_ch0.cfgpcsrxaemode0);
        bdmf_session_print(session, "cfgolttx0 = %u = 0x%x\n", xxv_onu_top_mode_ch0.cfgolttx0, xxv_onu_top_mode_ch0.cfgolttx0);
        bdmf_session_print(session, "cfgonutxoltrxloopback0 = %u = 0x%x\n", xxv_onu_top_mode_ch0.cfgonutxoltrxloopback0, xxv_onu_top_mode_ch0.cfgonutxoltrxloopback0);
        bdmf_session_print(session, "cfgolttxonurxloopback0 = %u = 0x%x\n", xxv_onu_top_mode_ch0.cfgolttxonurxloopback0, xxv_onu_top_mode_ch0.cfgolttxonurxloopback0);
        bdmf_session_print(session, "cfg_xxv_onu_enable0 = %u = 0x%x\n", xxv_onu_top_mode_ch0.cfg_xxv_onu_enable0, xxv_onu_top_mode_ch0.cfg_xxv_onu_enable0);
        break;
    }
    case BDMF_xxv_onu_top_tod_config_ch0:
    {
        bdmf_boolean cfg_ts48_pre_sync_fifo_disable0;
        uint8_t cfg_ts48_pre_sync_fifo_load_rate0;
        uint16_t cfg_ts48_offset0;
        err = ag_drv_xxv_onu_top_xxv_onu_top_tod_config_ch0_get(&cfg_ts48_pre_sync_fifo_disable0, &cfg_ts48_pre_sync_fifo_load_rate0, &cfg_ts48_offset0);
        bdmf_session_print(session, "cfg_ts48_pre_sync_fifo_disable0 = %u = 0x%x\n", cfg_ts48_pre_sync_fifo_disable0, cfg_ts48_pre_sync_fifo_disable0);
        bdmf_session_print(session, "cfg_ts48_pre_sync_fifo_load_rate0 = %u = 0x%x\n", cfg_ts48_pre_sync_fifo_load_rate0, cfg_ts48_pre_sync_fifo_load_rate0);
        bdmf_session_print(session, "cfg_ts48_offset0 = %u = 0x%x\n", cfg_ts48_offset0, cfg_ts48_offset0);
        break;
    }
    case BDMF_xxv_onu_top_spare:
    {
        uint32_t cfg_xxv_top_spare_regs;
        err = ag_drv_xxv_onu_top_xxv_onu_top_spare_get(&cfg_xxv_top_spare_regs);
        bdmf_session_print(session, "cfg_xxv_top_spare_regs = %u = 0x%x\n", cfg_xxv_top_spare_regs, cfg_xxv_top_spare_regs);
        break;
    }
    case BDMF_epon_top_tod_config:
    {
        xxv_onu_top_epon_top_tod_config epon_top_tod_config;
        err = ag_drv_xxv_onu_top_epon_top_tod_config_get(&epon_top_tod_config);
        bdmf_session_print(session, "cfg_tod_load_ns = %u = 0x%x\n", epon_top_tod_config.cfg_tod_load_ns, epon_top_tod_config.cfg_tod_load_ns);
        bdmf_session_print(session, "cfg_tod_5g = %u = 0x%x\n", epon_top_tod_config.cfg_tod_5g, epon_top_tod_config.cfg_tod_5g);
        bdmf_session_print(session, "cfg_tod_read = %u = 0x%x\n", epon_top_tod_config.cfg_tod_read, epon_top_tod_config.cfg_tod_read);
        bdmf_session_print(session, "cfg_tod_read_sel = %u = 0x%x\n", epon_top_tod_config.cfg_tod_read_sel, epon_top_tod_config.cfg_tod_read_sel);
        bdmf_session_print(session, "cfg_tod_pps_clear = %u = 0x%x\n", epon_top_tod_config.cfg_tod_pps_clear, epon_top_tod_config.cfg_tod_pps_clear);
        bdmf_session_print(session, "cfg_tod_load = %u = 0x%x\n", epon_top_tod_config.cfg_tod_load, epon_top_tod_config.cfg_tod_load);
        bdmf_session_print(session, "cfg_tod_seconds = %u = 0x%x\n", epon_top_tod_config.cfg_tod_seconds, epon_top_tod_config.cfg_tod_seconds);
        break;
    }
    case BDMF_epon_top_tod_ns:
    {
        uint32_t cfg_tod_ns;
        err = ag_drv_xxv_onu_top_epon_top_tod_ns_get(&cfg_tod_ns);
        bdmf_session_print(session, "cfg_tod_ns = %u = 0x%x\n", cfg_tod_ns, cfg_tod_ns);
        break;
    }
    case BDMF_epon_top_tod_mpcp:
    {
        uint32_t cfg_tod_mpcp;
        err = ag_drv_xxv_onu_top_epon_top_tod_mpcp_get(&cfg_tod_mpcp);
        bdmf_session_print(session, "cfg_tod_mpcp = %u = 0x%x\n", cfg_tod_mpcp, cfg_tod_mpcp);
        break;
    }
    case BDMF_epon_top_ts48_msb:
    {
        uint16_t ts48_epon_read_msb;
        err = ag_drv_xxv_onu_top_epon_top_ts48_msb_get(&ts48_epon_read_msb);
        bdmf_session_print(session, "ts48_epon_read_msb = %u = 0x%x\n", ts48_epon_read_msb, ts48_epon_read_msb);
        break;
    }
    case BDMF_epon_top_ts48_lsb:
    {
        uint32_t ts48_epon_read_lsb;
        err = ag_drv_xxv_onu_top_epon_top_ts48_lsb_get(&ts48_epon_read_lsb);
        bdmf_session_print(session, "ts48_epon_read_lsb = %u = 0x%x\n", ts48_epon_read_lsb, ts48_epon_read_lsb);
        break;
    }
    case BDMF_epon_top_tsec:
    {
        uint32_t tsec_epon_read;
        err = ag_drv_xxv_onu_top_epon_top_tsec_get(&tsec_epon_read);
        bdmf_session_print(session, "tsec_epon_read = %u = 0x%x\n", tsec_epon_read, tsec_epon_read);
        break;
    }
    case BDMF_epon_top_tns_epon:
    {
        uint32_t tns_epon_read;
        err = ag_drv_xxv_onu_top_epon_top_tns_epon_get(&tns_epon_read);
        bdmf_session_print(session, "tns_epon_read = %u = 0x%x\n", tns_epon_read, tns_epon_read);
        break;
    }
    case BDMF_epon_top_ts48_match_value:
    {
        uint32_t cfg_ts48_mpcp_match_value;
        err = ag_drv_xxv_onu_top_epon_top_ts48_match_value_get(&cfg_ts48_mpcp_match_value);
        bdmf_session_print(session, "cfg_ts48_mpcp_match_value = %u = 0x%x\n", cfg_ts48_mpcp_match_value, cfg_ts48_mpcp_match_value);
        break;
    }
    default:
        err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return err;
}

static int bcm_xxv_onu_top_cli_test(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_test_method m = parm[0].value.unumber;
    bdmf_error_t err = BDMF_ERR_OK;

    {
        xxv_onu_top_xxv_onu_top_pbi_reset xxv_onu_top_pbi_reset = {.cfg_tod_rst_n=gtmv(m, 1), .cfg_olt_pmcrx0_rst_n=gtmv(m, 1), .cfg_olt_pmctx0_rst_n=gtmv(m, 1), .cfg_xxv_mprs0_rst_n=gtmv(m, 1), .cfg_xxv_pcs0_rst_n=gtmv(m, 1), .cfg_xxvif_rst_n=gtmv(m, 1), .cfg_xxv_epn_rst_n=gtmv(m, 1), .cfg_xxv_1g_path_rst_n=gtmv(m, 1), .cfg_xxv_top_rst_n=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_xxv_onu_top_xxv_onu_top_pbi_reset_set( %u %u %u %u %u %u %u %u %u)\n", xxv_onu_top_pbi_reset.cfg_tod_rst_n, xxv_onu_top_pbi_reset.cfg_olt_pmcrx0_rst_n, xxv_onu_top_pbi_reset.cfg_olt_pmctx0_rst_n, xxv_onu_top_pbi_reset.cfg_xxv_mprs0_rst_n, xxv_onu_top_pbi_reset.cfg_xxv_pcs0_rst_n, xxv_onu_top_pbi_reset.cfg_xxvif_rst_n, xxv_onu_top_pbi_reset.cfg_xxv_epn_rst_n, xxv_onu_top_pbi_reset.cfg_xxv_1g_path_rst_n, xxv_onu_top_pbi_reset.cfg_xxv_top_rst_n);
        if(!err) ag_drv_xxv_onu_top_xxv_onu_top_pbi_reset_set(&xxv_onu_top_pbi_reset);
        if(!err) ag_drv_xxv_onu_top_xxv_onu_top_pbi_reset_get( &xxv_onu_top_pbi_reset);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_onu_top_xxv_onu_top_pbi_reset_get( %u %u %u %u %u %u %u %u %u)\n", xxv_onu_top_pbi_reset.cfg_tod_rst_n, xxv_onu_top_pbi_reset.cfg_olt_pmcrx0_rst_n, xxv_onu_top_pbi_reset.cfg_olt_pmctx0_rst_n, xxv_onu_top_pbi_reset.cfg_xxv_mprs0_rst_n, xxv_onu_top_pbi_reset.cfg_xxv_pcs0_rst_n, xxv_onu_top_pbi_reset.cfg_xxvif_rst_n, xxv_onu_top_pbi_reset.cfg_xxv_epn_rst_n, xxv_onu_top_pbi_reset.cfg_xxv_1g_path_rst_n, xxv_onu_top_pbi_reset.cfg_xxv_top_rst_n);
        if(err || xxv_onu_top_pbi_reset.cfg_tod_rst_n!=gtmv(m, 1) || xxv_onu_top_pbi_reset.cfg_olt_pmcrx0_rst_n!=gtmv(m, 1) || xxv_onu_top_pbi_reset.cfg_olt_pmctx0_rst_n!=gtmv(m, 1) || xxv_onu_top_pbi_reset.cfg_xxv_mprs0_rst_n!=gtmv(m, 1) || xxv_onu_top_pbi_reset.cfg_xxv_pcs0_rst_n!=gtmv(m, 1) || xxv_onu_top_pbi_reset.cfg_xxvif_rst_n!=gtmv(m, 1) || xxv_onu_top_pbi_reset.cfg_xxv_epn_rst_n!=gtmv(m, 1) || xxv_onu_top_pbi_reset.cfg_xxv_1g_path_rst_n!=gtmv(m, 1) || xxv_onu_top_pbi_reset.cfg_xxv_top_rst_n!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        xxv_onu_top_xxv_onu_top_pbi_int xxv_onu_top_pbi_int = {.xxv_top_regs_err_int=gtmv(m, 1), .xxv_top_sw_int=gtmv(m, 1), .xxvif_pbi_int=gtmv(m, 1), .xxv_epn_pbi_int=gtmv(m, 1), .xxv_pcs0_pbi_int=gtmv(m, 1), .xxv_mprs0_pbi_int=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_xxv_onu_top_xxv_onu_top_pbi_int_set( %u %u %u %u %u %u)\n", xxv_onu_top_pbi_int.xxv_top_regs_err_int, xxv_onu_top_pbi_int.xxv_top_sw_int, xxv_onu_top_pbi_int.xxvif_pbi_int, xxv_onu_top_pbi_int.xxv_epn_pbi_int, xxv_onu_top_pbi_int.xxv_pcs0_pbi_int, xxv_onu_top_pbi_int.xxv_mprs0_pbi_int);
        if(!err) ag_drv_xxv_onu_top_xxv_onu_top_pbi_int_set(&xxv_onu_top_pbi_int);
        if(!err) ag_drv_xxv_onu_top_xxv_onu_top_pbi_int_get( &xxv_onu_top_pbi_int);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_onu_top_xxv_onu_top_pbi_int_get( %u %u %u %u %u %u)\n", xxv_onu_top_pbi_int.xxv_top_regs_err_int, xxv_onu_top_pbi_int.xxv_top_sw_int, xxv_onu_top_pbi_int.xxvif_pbi_int, xxv_onu_top_pbi_int.xxv_epn_pbi_int, xxv_onu_top_pbi_int.xxv_pcs0_pbi_int, xxv_onu_top_pbi_int.xxv_mprs0_pbi_int);
        if(err || xxv_onu_top_pbi_int.xxv_top_regs_err_int!=gtmv(m, 1) || xxv_onu_top_pbi_int.xxv_top_sw_int!=gtmv(m, 1) || xxv_onu_top_pbi_int.xxvif_pbi_int!=gtmv(m, 1) || xxv_onu_top_pbi_int.xxv_epn_pbi_int!=gtmv(m, 1) || xxv_onu_top_pbi_int.xxv_pcs0_pbi_int!=gtmv(m, 1) || xxv_onu_top_pbi_int.xxv_mprs0_pbi_int!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        xxv_onu_top_xxv_onu_top_pbi_int_mask xxv_onu_top_pbi_int_mask = {.xxv_top_regs_err_int_mask=gtmv(m, 1), .xxv_top_sw_int_mask=gtmv(m, 1), .xxvif_pbi_int_mask=gtmv(m, 1), .xxv_epn_pbi_int_mask=gtmv(m, 1), .xxv_pcs0_pbi_int_mask=gtmv(m, 1), .xxv_mprs0_pbi_int_mask=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_xxv_onu_top_xxv_onu_top_pbi_int_mask_set( %u %u %u %u %u %u)\n", xxv_onu_top_pbi_int_mask.xxv_top_regs_err_int_mask, xxv_onu_top_pbi_int_mask.xxv_top_sw_int_mask, xxv_onu_top_pbi_int_mask.xxvif_pbi_int_mask, xxv_onu_top_pbi_int_mask.xxv_epn_pbi_int_mask, xxv_onu_top_pbi_int_mask.xxv_pcs0_pbi_int_mask, xxv_onu_top_pbi_int_mask.xxv_mprs0_pbi_int_mask);
        if(!err) ag_drv_xxv_onu_top_xxv_onu_top_pbi_int_mask_set(&xxv_onu_top_pbi_int_mask);
        if(!err) ag_drv_xxv_onu_top_xxv_onu_top_pbi_int_mask_get( &xxv_onu_top_pbi_int_mask);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_onu_top_xxv_onu_top_pbi_int_mask_get( %u %u %u %u %u %u)\n", xxv_onu_top_pbi_int_mask.xxv_top_regs_err_int_mask, xxv_onu_top_pbi_int_mask.xxv_top_sw_int_mask, xxv_onu_top_pbi_int_mask.xxvif_pbi_int_mask, xxv_onu_top_pbi_int_mask.xxv_epn_pbi_int_mask, xxv_onu_top_pbi_int_mask.xxv_pcs0_pbi_int_mask, xxv_onu_top_pbi_int_mask.xxv_mprs0_pbi_int_mask);
        if(err || xxv_onu_top_pbi_int_mask.xxv_top_regs_err_int_mask!=gtmv(m, 1) || xxv_onu_top_pbi_int_mask.xxv_top_sw_int_mask!=gtmv(m, 1) || xxv_onu_top_pbi_int_mask.xxvif_pbi_int_mask!=gtmv(m, 1) || xxv_onu_top_pbi_int_mask.xxv_epn_pbi_int_mask!=gtmv(m, 1) || xxv_onu_top_pbi_int_mask.xxv_pcs0_pbi_int_mask!=gtmv(m, 1) || xxv_onu_top_pbi_int_mask.xxv_mprs0_pbi_int_mask!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_xxv_top_sw_int=gtmv(m, 1);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_onu_top_xxv_onu_top_pbi_sw_int_set( %u)\n", cfg_xxv_top_sw_int);
        if(!err) ag_drv_xxv_onu_top_xxv_onu_top_pbi_sw_int_set(cfg_xxv_top_sw_int);
        if(!err) ag_drv_xxv_onu_top_xxv_onu_top_pbi_sw_int_get( &cfg_xxv_top_sw_int);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_onu_top_xxv_onu_top_pbi_sw_int_get( %u)\n", cfg_xxv_top_sw_int);
        if(err || cfg_xxv_top_sw_int!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        xxv_onu_top_xxv_onu_top_mode_ch0 xxv_onu_top_mode_ch0 = {.cfg_xxv_onu_use_txclk=gtmv(m, 1), .cfgenoltrxfrag0=gtmv(m, 1), .cfg_use_pcs_laser_en=gtmv(m, 8), .cfgencrc8alt0=gtmv(m, 1), .cfgenup25g0=gtmv(m, 1), .cfg_pcs_tx_rx_loopback0=gtmv(m, 1), .cfgpcsrxaemode0=gtmv(m, 1), .cfgolttx0=gtmv(m, 1), .cfgonutxoltrxloopback0=gtmv(m, 1), .cfgolttxonurxloopback0=gtmv(m, 1), .cfg_xxv_onu_enable0=gtmv(m, 1)};
        if(!err) bdmf_session_print(session, "ag_drv_xxv_onu_top_xxv_onu_top_mode_ch0_set( %u %u %u %u %u %u %u %u %u %u %u)\n", xxv_onu_top_mode_ch0.cfg_xxv_onu_use_txclk, xxv_onu_top_mode_ch0.cfgenoltrxfrag0, xxv_onu_top_mode_ch0.cfg_use_pcs_laser_en, xxv_onu_top_mode_ch0.cfgencrc8alt0, xxv_onu_top_mode_ch0.cfgenup25g0, xxv_onu_top_mode_ch0.cfg_pcs_tx_rx_loopback0, xxv_onu_top_mode_ch0.cfgpcsrxaemode0, xxv_onu_top_mode_ch0.cfgolttx0, xxv_onu_top_mode_ch0.cfgonutxoltrxloopback0, xxv_onu_top_mode_ch0.cfgolttxonurxloopback0, xxv_onu_top_mode_ch0.cfg_xxv_onu_enable0);
        if(!err) ag_drv_xxv_onu_top_xxv_onu_top_mode_ch0_set(&xxv_onu_top_mode_ch0);
        if(!err) ag_drv_xxv_onu_top_xxv_onu_top_mode_ch0_get( &xxv_onu_top_mode_ch0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_onu_top_xxv_onu_top_mode_ch0_get( %u %u %u %u %u %u %u %u %u %u %u)\n", xxv_onu_top_mode_ch0.cfg_xxv_onu_use_txclk, xxv_onu_top_mode_ch0.cfgenoltrxfrag0, xxv_onu_top_mode_ch0.cfg_use_pcs_laser_en, xxv_onu_top_mode_ch0.cfgencrc8alt0, xxv_onu_top_mode_ch0.cfgenup25g0, xxv_onu_top_mode_ch0.cfg_pcs_tx_rx_loopback0, xxv_onu_top_mode_ch0.cfgpcsrxaemode0, xxv_onu_top_mode_ch0.cfgolttx0, xxv_onu_top_mode_ch0.cfgonutxoltrxloopback0, xxv_onu_top_mode_ch0.cfgolttxonurxloopback0, xxv_onu_top_mode_ch0.cfg_xxv_onu_enable0);
        if(err || xxv_onu_top_mode_ch0.cfg_xxv_onu_use_txclk!=gtmv(m, 1) || xxv_onu_top_mode_ch0.cfgenoltrxfrag0!=gtmv(m, 1) || xxv_onu_top_mode_ch0.cfg_use_pcs_laser_en!=gtmv(m, 8) || xxv_onu_top_mode_ch0.cfgencrc8alt0!=gtmv(m, 1) || xxv_onu_top_mode_ch0.cfgenup25g0!=gtmv(m, 1) || xxv_onu_top_mode_ch0.cfg_pcs_tx_rx_loopback0!=gtmv(m, 1) || xxv_onu_top_mode_ch0.cfgpcsrxaemode0!=gtmv(m, 1) || xxv_onu_top_mode_ch0.cfgolttx0!=gtmv(m, 1) || xxv_onu_top_mode_ch0.cfgonutxoltrxloopback0!=gtmv(m, 1) || xxv_onu_top_mode_ch0.cfgolttxonurxloopback0!=gtmv(m, 1) || xxv_onu_top_mode_ch0.cfg_xxv_onu_enable0!=gtmv(m, 1))
            return err ? err : BDMF_ERR_IO;
    }
    {
        bdmf_boolean cfg_ts48_pre_sync_fifo_disable0=gtmv(m, 1);
        uint8_t cfg_ts48_pre_sync_fifo_load_rate0=gtmv(m, 5);
        uint16_t cfg_ts48_offset0=gtmv(m, 10);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_onu_top_xxv_onu_top_tod_config_ch0_set( %u %u %u)\n", cfg_ts48_pre_sync_fifo_disable0, cfg_ts48_pre_sync_fifo_load_rate0, cfg_ts48_offset0);
        if(!err) ag_drv_xxv_onu_top_xxv_onu_top_tod_config_ch0_set(cfg_ts48_pre_sync_fifo_disable0, cfg_ts48_pre_sync_fifo_load_rate0, cfg_ts48_offset0);
        if(!err) ag_drv_xxv_onu_top_xxv_onu_top_tod_config_ch0_get( &cfg_ts48_pre_sync_fifo_disable0, &cfg_ts48_pre_sync_fifo_load_rate0, &cfg_ts48_offset0);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_onu_top_xxv_onu_top_tod_config_ch0_get( %u %u %u)\n", cfg_ts48_pre_sync_fifo_disable0, cfg_ts48_pre_sync_fifo_load_rate0, cfg_ts48_offset0);
        if(err || cfg_ts48_pre_sync_fifo_disable0!=gtmv(m, 1) || cfg_ts48_pre_sync_fifo_load_rate0!=gtmv(m, 5) || cfg_ts48_offset0!=gtmv(m, 10))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_xxv_top_spare_regs=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_onu_top_xxv_onu_top_spare_set( %u)\n", cfg_xxv_top_spare_regs);
        if(!err) ag_drv_xxv_onu_top_xxv_onu_top_spare_set(cfg_xxv_top_spare_regs);
        if(!err) ag_drv_xxv_onu_top_xxv_onu_top_spare_get( &cfg_xxv_top_spare_regs);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_onu_top_xxv_onu_top_spare_get( %u)\n", cfg_xxv_top_spare_regs);
        if(err || cfg_xxv_top_spare_regs!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        xxv_onu_top_epon_top_tod_config epon_top_tod_config = {.cfg_tod_load_ns=gtmv(m, 1), .cfg_tod_5g=gtmv(m, 1), .cfg_tod_read=gtmv(m, 1), .cfg_tod_read_sel=gtmv(m, 2), .cfg_tod_pps_clear=gtmv(m, 1), .cfg_tod_load=gtmv(m, 1), .cfg_tod_seconds=gtmv(m, 19)};
        if(!err) bdmf_session_print(session, "ag_drv_xxv_onu_top_epon_top_tod_config_set( %u %u %u %u %u %u %u)\n", epon_top_tod_config.cfg_tod_load_ns, epon_top_tod_config.cfg_tod_5g, epon_top_tod_config.cfg_tod_read, epon_top_tod_config.cfg_tod_read_sel, epon_top_tod_config.cfg_tod_pps_clear, epon_top_tod_config.cfg_tod_load, epon_top_tod_config.cfg_tod_seconds);
        if(!err) ag_drv_xxv_onu_top_epon_top_tod_config_set(&epon_top_tod_config);
        if(!err) ag_drv_xxv_onu_top_epon_top_tod_config_get( &epon_top_tod_config);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_onu_top_epon_top_tod_config_get( %u %u %u %u %u %u %u)\n", epon_top_tod_config.cfg_tod_load_ns, epon_top_tod_config.cfg_tod_5g, epon_top_tod_config.cfg_tod_read, epon_top_tod_config.cfg_tod_read_sel, epon_top_tod_config.cfg_tod_pps_clear, epon_top_tod_config.cfg_tod_load, epon_top_tod_config.cfg_tod_seconds);
        if(err || epon_top_tod_config.cfg_tod_load_ns!=gtmv(m, 1) || epon_top_tod_config.cfg_tod_5g!=gtmv(m, 1) || epon_top_tod_config.cfg_tod_read!=gtmv(m, 1) || epon_top_tod_config.cfg_tod_read_sel!=gtmv(m, 2) || epon_top_tod_config.cfg_tod_pps_clear!=gtmv(m, 1) || epon_top_tod_config.cfg_tod_load!=gtmv(m, 1) || epon_top_tod_config.cfg_tod_seconds!=gtmv(m, 19))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_tod_ns=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_onu_top_epon_top_tod_ns_set( %u)\n", cfg_tod_ns);
        if(!err) ag_drv_xxv_onu_top_epon_top_tod_ns_set(cfg_tod_ns);
        if(!err) ag_drv_xxv_onu_top_epon_top_tod_ns_get( &cfg_tod_ns);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_onu_top_epon_top_tod_ns_get( %u)\n", cfg_tod_ns);
        if(err || cfg_tod_ns!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint32_t cfg_tod_mpcp=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_onu_top_epon_top_tod_mpcp_set( %u)\n", cfg_tod_mpcp);
        if(!err) ag_drv_xxv_onu_top_epon_top_tod_mpcp_set(cfg_tod_mpcp);
        if(!err) ag_drv_xxv_onu_top_epon_top_tod_mpcp_get( &cfg_tod_mpcp);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_onu_top_epon_top_tod_mpcp_get( %u)\n", cfg_tod_mpcp);
        if(err || cfg_tod_mpcp!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    {
        uint16_t ts48_epon_read_msb=gtmv(m, 16);
        if(!err) ag_drv_xxv_onu_top_epon_top_ts48_msb_get( &ts48_epon_read_msb);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_onu_top_epon_top_ts48_msb_get( %u)\n", ts48_epon_read_msb);
    }
    {
        uint32_t ts48_epon_read_lsb=gtmv(m, 32);
        if(!err) ag_drv_xxv_onu_top_epon_top_ts48_lsb_get( &ts48_epon_read_lsb);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_onu_top_epon_top_ts48_lsb_get( %u)\n", ts48_epon_read_lsb);
    }
    {
        uint32_t tsec_epon_read=gtmv(m, 19);
        if(!err) ag_drv_xxv_onu_top_epon_top_tsec_get( &tsec_epon_read);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_onu_top_epon_top_tsec_get( %u)\n", tsec_epon_read);
    }
    {
        uint32_t tns_epon_read=gtmv(m, 32);
        if(!err) ag_drv_xxv_onu_top_epon_top_tns_epon_get( &tns_epon_read);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_onu_top_epon_top_tns_epon_get( %u)\n", tns_epon_read);
    }
    {
        uint32_t cfg_ts48_mpcp_match_value=gtmv(m, 32);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_onu_top_epon_top_ts48_match_value_set( %u)\n", cfg_ts48_mpcp_match_value);
        if(!err) ag_drv_xxv_onu_top_epon_top_ts48_match_value_set(cfg_ts48_mpcp_match_value);
        if(!err) ag_drv_xxv_onu_top_epon_top_ts48_match_value_get( &cfg_ts48_mpcp_match_value);
        if(!err) bdmf_session_print(session, "ag_drv_xxv_onu_top_epon_top_ts48_match_value_get( %u)\n", cfg_ts48_mpcp_match_value);
        if(err || cfg_ts48_mpcp_match_value!=gtmv(m, 32))
            return err ? err : BDMF_ERR_IO;
    }
    return err;
}

static int bcm_xxv_onu_top_cli_address(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint32_t i;
    uint32_t j;
    uint32_t index1_start=0;
    uint32_t index1_stop;
    uint32_t index2_start=0;
    uint32_t index2_stop;
    bdmfmon_cmd_parm_t * bdmf_parm;
    const ru_reg_rec * reg;
    const ru_block_rec * blk;
    const char * enum_string = bdmfmon_enum_parm_stringval(session, 0, parm[0].value.unumber);

    if(!enum_string)
        return BDMF_ERR_INTERNAL;

    switch (parm[0].value.unumber)
    {
    case bdmf_address_xxv_onu_top_pbi_reset : reg = &RU_REG(XXV_ONU_TOP, XXV_ONU_TOP_PBI_RESET); blk = &RU_BLK(XXV_ONU_TOP); break;
    case bdmf_address_xxv_onu_top_pbi_int : reg = &RU_REG(XXV_ONU_TOP, XXV_ONU_TOP_PBI_INT); blk = &RU_BLK(XXV_ONU_TOP); break;
    case bdmf_address_xxv_onu_top_pbi_int_mask : reg = &RU_REG(XXV_ONU_TOP, XXV_ONU_TOP_PBI_INT_MASK); blk = &RU_BLK(XXV_ONU_TOP); break;
    case bdmf_address_xxv_onu_top_pbi_sw_int : reg = &RU_REG(XXV_ONU_TOP, XXV_ONU_TOP_PBI_SW_INT); blk = &RU_BLK(XXV_ONU_TOP); break;
    case bdmf_address_xxv_onu_top_mode_ch0 : reg = &RU_REG(XXV_ONU_TOP, XXV_ONU_TOP_MODE_CH0); blk = &RU_BLK(XXV_ONU_TOP); break;
    case bdmf_address_xxv_onu_top_tod_config_ch0 : reg = &RU_REG(XXV_ONU_TOP, XXV_ONU_TOP_TOD_CONFIG_CH0); blk = &RU_BLK(XXV_ONU_TOP); break;
    case bdmf_address_xxv_onu_top_spare : reg = &RU_REG(XXV_ONU_TOP, XXV_ONU_TOP_SPARE); blk = &RU_BLK(XXV_ONU_TOP); break;
    case bdmf_address_epon_top_tod_config : reg = &RU_REG(XXV_ONU_TOP, EPON_TOP_TOD_CONFIG); blk = &RU_BLK(XXV_ONU_TOP); break;
    case bdmf_address_epon_top_tod_ns : reg = &RU_REG(XXV_ONU_TOP, EPON_TOP_TOD_NS); blk = &RU_BLK(XXV_ONU_TOP); break;
    case bdmf_address_epon_top_tod_mpcp : reg = &RU_REG(XXV_ONU_TOP, EPON_TOP_TOD_MPCP); blk = &RU_BLK(XXV_ONU_TOP); break;
    case bdmf_address_epon_top_ts48_msb : reg = &RU_REG(XXV_ONU_TOP, EPON_TOP_TS48_MSB); blk = &RU_BLK(XXV_ONU_TOP); break;
    case bdmf_address_epon_top_ts48_lsb : reg = &RU_REG(XXV_ONU_TOP, EPON_TOP_TS48_LSB); blk = &RU_BLK(XXV_ONU_TOP); break;
    case bdmf_address_epon_top_tsec : reg = &RU_REG(XXV_ONU_TOP, EPON_TOP_TSEC); blk = &RU_BLK(XXV_ONU_TOP); break;
    case bdmf_address_epon_top_tns_epon : reg = &RU_REG(XXV_ONU_TOP, EPON_TOP_TNS_EPON); blk = &RU_BLK(XXV_ONU_TOP); break;
    case bdmf_address_epon_top_ts48_match_value : reg = &RU_REG(XXV_ONU_TOP, EPON_TOP_TS48_MATCH_VALUE); blk = &RU_BLK(XXV_ONU_TOP); break;
    default :
        return BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    if((bdmf_parm = bdmfmon_find_named_parm(session,"index1")))
    {
        index1_start = bdmf_parm->value.unumber;
        index1_stop = index1_start + 1;
    }
    else
        index1_stop = blk->addr_count;
    if((bdmf_parm = bdmfmon_find_named_parm(session,"index2")))
    {
        index2_start = bdmf_parm->value.unumber;
        index2_stop = index2_start + 1;
    }
    else
        index2_stop = reg->ram_count + 1;
    if(index1_stop > blk->addr_count)
    {
        bdmf_session_print(session, "index1 (%u) is out of range (%u).\n", index1_stop, blk->addr_count);
        return BDMF_ERR_RANGE;
    }
    if(index2_stop > (reg->ram_count + 1))
    {
        bdmf_session_print(session, "index2 (%u) is out of range (%u).\n", index2_stop, reg->ram_count + 1);
        return BDMF_ERR_RANGE;
    }
    if(reg->ram_count)
        for (i = index1_start; i < index1_stop; i++)
        {
            bdmf_session_print(session, "index1 = %u\n", i);
            for (j = index2_start; j < index2_stop; j++)
                bdmf_session_print(session, 	 "(%5u) 0x%08X\n", j, (uint32_t)((uint32_t*)(blk->addr[i] + reg->addr) + j));
        }
    else
        for (i = index1_start; i < index1_stop; i++)
            bdmf_session_print(session, "(%3u) 0x%08X\n", i, (uint32_t)((uint32_t*)(blk->addr[i] + reg->addr)));
    return 0;
}

bdmfmon_handle_t ag_drv_xxv_onu_top_cli_init(bdmfmon_handle_t driver_dir)
{
    bdmfmon_handle_t dir;

    if ((dir = bdmfmon_dir_find(driver_dir, "xxv_onu_top"))!=NULL)
        return dir;
    dir = bdmfmon_dir_add(driver_dir, "xxv_onu_top", "xxv_onu_top", NULL);

    {
        static bdmfmon_cmd_parm_t set_xxv_onu_top_pbi_reset[]={
            BDMFMON_MAKE_PARM("cfg_tod_rst_n", "cfg_tod_rst_n", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_olt_pmcrx0_rst_n", "cfg_olt_pmcrx0_rst_n", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_olt_pmctx0_rst_n", "cfg_olt_pmctx0_rst_n", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_mprs0_rst_n", "cfg_xxv_mprs0_rst_n", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_pcs0_rst_n", "cfg_xxv_pcs0_rst_n", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxvif_rst_n", "cfg_xxvif_rst_n", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_epn_rst_n", "cfg_xxv_epn_rst_n", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_1g_path_rst_n", "cfg_xxv_1g_path_rst_n", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_top_rst_n", "cfg_xxv_top_rst_n", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_onu_top_pbi_int[]={
            BDMFMON_MAKE_PARM("xxv_top_regs_err_int", "xxv_top_regs_err_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xxv_top_sw_int", "xxv_top_sw_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xxvif_pbi_int", "xxvif_pbi_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xxv_epn_pbi_int", "xxv_epn_pbi_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xxv_pcs0_pbi_int", "xxv_pcs0_pbi_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xxv_mprs0_pbi_int", "xxv_mprs0_pbi_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_onu_top_pbi_int_mask[]={
            BDMFMON_MAKE_PARM("xxv_top_regs_err_int_mask", "xxv_top_regs_err_int_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xxv_top_sw_int_mask", "xxv_top_sw_int_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xxvif_pbi_int_mask", "xxvif_pbi_int_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xxv_epn_pbi_int_mask", "xxv_epn_pbi_int_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xxv_pcs0_pbi_int_mask", "xxv_pcs0_pbi_int_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("xxv_mprs0_pbi_int_mask", "xxv_mprs0_pbi_int_mask", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_onu_top_pbi_sw_int[]={
            BDMFMON_MAKE_PARM("cfg_xxv_top_sw_int", "cfg_xxv_top_sw_int", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_onu_top_mode_ch0[]={
            BDMFMON_MAKE_PARM("cfg_xxv_onu_use_txclk", "cfg_xxv_onu_use_txclk", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgenoltrxfrag0", "cfgenoltrxfrag0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_use_pcs_laser_en", "cfg_use_pcs_laser_en", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgencrc8alt0", "cfgencrc8alt0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgenup25g0", "cfgenup25g0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_pcs_tx_rx_loopback0", "cfg_pcs_tx_rx_loopback0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgpcsrxaemode0", "cfgpcsrxaemode0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgolttx0", "cfgolttx0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgonutxoltrxloopback0", "cfgonutxoltrxloopback0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfgolttxonurxloopback0", "cfgolttxonurxloopback0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_xxv_onu_enable0", "cfg_xxv_onu_enable0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_onu_top_tod_config_ch0[]={
            BDMFMON_MAKE_PARM("cfg_ts48_pre_sync_fifo_disable0", "cfg_ts48_pre_sync_fifo_disable0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ts48_pre_sync_fifo_load_rate0", "cfg_ts48_pre_sync_fifo_load_rate0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_ts48_offset0", "cfg_ts48_offset0", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_xxv_onu_top_spare[]={
            BDMFMON_MAKE_PARM("cfg_xxv_top_spare_regs", "cfg_xxv_top_spare_regs", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_epon_top_tod_config[]={
            BDMFMON_MAKE_PARM("cfg_tod_load_ns", "cfg_tod_load_ns", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_tod_5g", "cfg_tod_5g", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_tod_read", "cfg_tod_read", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_tod_read_sel", "cfg_tod_read_sel", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_tod_pps_clear", "cfg_tod_pps_clear", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_tod_load", "cfg_tod_load", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_tod_seconds", "cfg_tod_seconds", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_epon_top_tod_ns[]={
            BDMFMON_MAKE_PARM("cfg_tod_ns", "cfg_tod_ns", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_epon_top_tod_mpcp[]={
            BDMFMON_MAKE_PARM("cfg_tod_mpcp", "cfg_tod_mpcp", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_epon_top_ts48_match_value[]={
            BDMFMON_MAKE_PARM("cfg_ts48_mpcp_match_value", "cfg_ts48_mpcp_match_value", BDMFMON_PARM_NUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="xxv_onu_top_pbi_reset", .val=BDMF_xxv_onu_top_pbi_reset, .parms=set_xxv_onu_top_pbi_reset },
            { .name="xxv_onu_top_pbi_int", .val=BDMF_xxv_onu_top_pbi_int, .parms=set_xxv_onu_top_pbi_int },
            { .name="xxv_onu_top_pbi_int_mask", .val=BDMF_xxv_onu_top_pbi_int_mask, .parms=set_xxv_onu_top_pbi_int_mask },
            { .name="xxv_onu_top_pbi_sw_int", .val=BDMF_xxv_onu_top_pbi_sw_int, .parms=set_xxv_onu_top_pbi_sw_int },
            { .name="xxv_onu_top_mode_ch0", .val=BDMF_xxv_onu_top_mode_ch0, .parms=set_xxv_onu_top_mode_ch0 },
            { .name="xxv_onu_top_tod_config_ch0", .val=BDMF_xxv_onu_top_tod_config_ch0, .parms=set_xxv_onu_top_tod_config_ch0 },
            { .name="xxv_onu_top_spare", .val=BDMF_xxv_onu_top_spare, .parms=set_xxv_onu_top_spare },
            { .name="epon_top_tod_config", .val=BDMF_epon_top_tod_config, .parms=set_epon_top_tod_config },
            { .name="epon_top_tod_ns", .val=BDMF_epon_top_tod_ns, .parms=set_epon_top_tod_ns },
            { .name="epon_top_tod_mpcp", .val=BDMF_epon_top_tod_mpcp, .parms=set_epon_top_tod_mpcp },
            { .name="epon_top_ts48_match_value", .val=BDMF_epon_top_ts48_match_value, .parms=set_epon_top_ts48_match_value },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "set", "set", bcm_xxv_onu_top_cli_set,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_cmd_parm_t set_default[]={
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name="xxv_onu_top_pbi_reset", .val=BDMF_xxv_onu_top_pbi_reset, .parms=set_default },
            { .name="xxv_onu_top_pbi_int", .val=BDMF_xxv_onu_top_pbi_int, .parms=set_default },
            { .name="xxv_onu_top_pbi_int_mask", .val=BDMF_xxv_onu_top_pbi_int_mask, .parms=set_default },
            { .name="xxv_onu_top_pbi_sw_int", .val=BDMF_xxv_onu_top_pbi_sw_int, .parms=set_default },
            { .name="xxv_onu_top_mode_ch0", .val=BDMF_xxv_onu_top_mode_ch0, .parms=set_default },
            { .name="xxv_onu_top_tod_config_ch0", .val=BDMF_xxv_onu_top_tod_config_ch0, .parms=set_default },
            { .name="xxv_onu_top_spare", .val=BDMF_xxv_onu_top_spare, .parms=set_default },
            { .name="epon_top_tod_config", .val=BDMF_epon_top_tod_config, .parms=set_default },
            { .name="epon_top_tod_ns", .val=BDMF_epon_top_tod_ns, .parms=set_default },
            { .name="epon_top_tod_mpcp", .val=BDMF_epon_top_tod_mpcp, .parms=set_default },
            { .name="epon_top_ts48_msb", .val=BDMF_epon_top_ts48_msb, .parms=set_default },
            { .name="epon_top_ts48_lsb", .val=BDMF_epon_top_ts48_lsb, .parms=set_default },
            { .name="epon_top_tsec", .val=BDMF_epon_top_tsec, .parms=set_default },
            { .name="epon_top_tns_epon", .val=BDMF_epon_top_tns_epon, .parms=set_default },
            { .name="epon_top_ts48_match_value", .val=BDMF_epon_top_ts48_match_value, .parms=set_default },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "get", "get", bcm_xxv_onu_top_cli_get,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_test_method[] = {
            { .name="low" , .val=bdmf_test_method_low },
            { .name="mid" , .val=bdmf_test_method_mid },
            { .name="high" , .val=bdmf_test_method_high },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "test", "test", bcm_xxv_onu_top_cli_test,
            BDMFMON_MAKE_PARM_ENUM("method", "low: 0000, mid: 1000, high: 1111", enum_table_test_method, 0));
    }
    {
        static bdmfmon_enum_val_t enum_table_address[] = {
            { .name="XXV_ONU_TOP_PBI_RESET" , .val=bdmf_address_xxv_onu_top_pbi_reset },
            { .name="XXV_ONU_TOP_PBI_INT" , .val=bdmf_address_xxv_onu_top_pbi_int },
            { .name="XXV_ONU_TOP_PBI_INT_MASK" , .val=bdmf_address_xxv_onu_top_pbi_int_mask },
            { .name="XXV_ONU_TOP_PBI_SW_INT" , .val=bdmf_address_xxv_onu_top_pbi_sw_int },
            { .name="XXV_ONU_TOP_MODE_CH0" , .val=bdmf_address_xxv_onu_top_mode_ch0 },
            { .name="XXV_ONU_TOP_TOD_CONFIG_CH0" , .val=bdmf_address_xxv_onu_top_tod_config_ch0 },
            { .name="XXV_ONU_TOP_SPARE" , .val=bdmf_address_xxv_onu_top_spare },
            { .name="EPON_TOP_TOD_CONFIG" , .val=bdmf_address_epon_top_tod_config },
            { .name="EPON_TOP_TOD_NS" , .val=bdmf_address_epon_top_tod_ns },
            { .name="EPON_TOP_TOD_MPCP" , .val=bdmf_address_epon_top_tod_mpcp },
            { .name="EPON_TOP_TS48_MSB" , .val=bdmf_address_epon_top_ts48_msb },
            { .name="EPON_TOP_TS48_LSB" , .val=bdmf_address_epon_top_ts48_lsb },
            { .name="EPON_TOP_TSEC" , .val=bdmf_address_epon_top_tsec },
            { .name="EPON_TOP_TNS_EPON" , .val=bdmf_address_epon_top_tns_epon },
            { .name="EPON_TOP_TS48_MATCH_VALUE" , .val=bdmf_address_epon_top_ts48_match_value },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_CMD(dir, "address", "address", bcm_xxv_onu_top_cli_address,
            BDMFMON_MAKE_PARM_ENUM("method", "method", enum_table_address, 0),
            BDMFMON_MAKE_PARM("index2", "onu_id/alloc_id/port_id/etc...", BDMFMON_PARM_NUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    }
    return dir;
}
#endif /* USE_BDMF_SHELL */

