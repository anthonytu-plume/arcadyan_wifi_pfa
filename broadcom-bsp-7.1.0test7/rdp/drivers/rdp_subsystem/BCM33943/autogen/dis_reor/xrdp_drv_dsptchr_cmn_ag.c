/*
   Copyright (c) 2026 Broadcom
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


#include "xrdp_drv_drivers_common_ag.h"
#include "xrdp_drv_dsptchr_cmn_ag.h"

#define BLOCK_ADDR_COUNT_BITS 0
#define BLOCK_ADDR_COUNT (1<<BLOCK_ADDR_COUNT_BITS)

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add_set(uint8_t dsptchr_cmn_id, uint32_t idx, uint16_t base_add, uint16_t offset_add)
{
    uint32_t reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add = 0;

#ifdef VALIDATE_PARMS
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT) ||
       (idx >= 16))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_PD_RNR_PROF_ADD, BASE_ADD, reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add, base_add);
    reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_PD_RNR_PROF_ADD, OFFSET_ADD, reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add, offset_add);

    RU_REG_RAM_WRITE(dsptchr_cmn_id, idx, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_PD_RNR_PROF_ADD, reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add_get(uint8_t dsptchr_cmn_id, uint32_t idx, uint16_t *base_add, uint16_t *offset_add)
{
    uint32_t reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add;

#ifdef VALIDATE_PARMS
    if (!base_add || !offset_add)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT) ||
       (idx >= 16))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(dsptchr_cmn_id, idx, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_PD_RNR_PROF_ADD, reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add);

    *base_add = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_PD_RNR_PROF_ADD, BASE_ADD, reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add);
    *offset_add = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_PD_RNR_PROF_ADD, OFFSET_ADD, reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_set(uint8_t dsptchr_cmn_id, uint32_t idx, const dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof *task_arb_reord_task_arb_queue_mapping_pd_rnr_prof)
{
    uint32_t reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof = 0;

#ifdef VALIDATE_PARMS
    if(!task_arb_reord_task_arb_queue_mapping_pd_rnr_prof)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT) ||
       (idx >= 6) ||
       (task_arb_reord_task_arb_queue_mapping_pd_rnr_prof->rnr_prof_0_1 >= _4BITS_MAX_VAL_) ||
       (task_arb_reord_task_arb_queue_mapping_pd_rnr_prof->rnr_prof_0_2 >= _4BITS_MAX_VAL_) ||
       (task_arb_reord_task_arb_queue_mapping_pd_rnr_prof->rnr_prof_1_1 >= _4BITS_MAX_VAL_) ||
       (task_arb_reord_task_arb_queue_mapping_pd_rnr_prof->rnr_prof_1_2 >= _4BITS_MAX_VAL_) ||
       (task_arb_reord_task_arb_queue_mapping_pd_rnr_prof->rnr_prof_2_1 >= _4BITS_MAX_VAL_) ||
       (task_arb_reord_task_arb_queue_mapping_pd_rnr_prof->rnr_prof_2_2 >= _4BITS_MAX_VAL_) ||
       (task_arb_reord_task_arb_queue_mapping_pd_rnr_prof->rnr_prof_3_1 >= _4BITS_MAX_VAL_) ||
       (task_arb_reord_task_arb_queue_mapping_pd_rnr_prof->rnr_prof_3_2 >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_PD_RNR_PROF, RNR_PROF_0_1, reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof->rnr_prof_0_1);
    reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_PD_RNR_PROF, RNR_PROF_0_2, reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof->rnr_prof_0_2);
    reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_PD_RNR_PROF, RNR_PROF_1_1, reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof->rnr_prof_1_1);
    reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_PD_RNR_PROF, RNR_PROF_1_2, reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof->rnr_prof_1_2);
    reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_PD_RNR_PROF, RNR_PROF_2_1, reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof->rnr_prof_2_1);
    reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_PD_RNR_PROF, RNR_PROF_2_2, reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof->rnr_prof_2_2);
    reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_PD_RNR_PROF, RNR_PROF_3_1, reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof->rnr_prof_3_1);
    reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_PD_RNR_PROF, RNR_PROF_3_2, reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof->rnr_prof_3_2);

    RU_REG_RAM_WRITE(dsptchr_cmn_id, idx, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_PD_RNR_PROF, reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_get(uint8_t dsptchr_cmn_id, uint32_t idx, dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof *task_arb_reord_task_arb_queue_mapping_pd_rnr_prof)
{
    uint32_t reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof;

#ifdef VALIDATE_PARMS
    if (!task_arb_reord_task_arb_queue_mapping_pd_rnr_prof)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT) ||
       (idx >= 6))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(dsptchr_cmn_id, idx, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_PD_RNR_PROF, reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof);

    task_arb_reord_task_arb_queue_mapping_pd_rnr_prof->rnr_prof_0_1 = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_PD_RNR_PROF, RNR_PROF_0_1, reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof);
    task_arb_reord_task_arb_queue_mapping_pd_rnr_prof->rnr_prof_0_2 = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_PD_RNR_PROF, RNR_PROF_0_2, reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof);
    task_arb_reord_task_arb_queue_mapping_pd_rnr_prof->rnr_prof_1_1 = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_PD_RNR_PROF, RNR_PROF_1_1, reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof);
    task_arb_reord_task_arb_queue_mapping_pd_rnr_prof->rnr_prof_1_2 = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_PD_RNR_PROF, RNR_PROF_1_2, reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof);
    task_arb_reord_task_arb_queue_mapping_pd_rnr_prof->rnr_prof_2_1 = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_PD_RNR_PROF, RNR_PROF_2_1, reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof);
    task_arb_reord_task_arb_queue_mapping_pd_rnr_prof->rnr_prof_2_2 = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_PD_RNR_PROF, RNR_PROF_2_2, reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof);
    task_arb_reord_task_arb_queue_mapping_pd_rnr_prof->rnr_prof_3_1 = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_PD_RNR_PROF, RNR_PROF_3_1, reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof);
    task_arb_reord_task_arb_queue_mapping_pd_rnr_prof->rnr_prof_3_2 = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_PD_RNR_PROF, RNR_PROF_3_2, reg_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_rg_prof_sel_set(uint8_t dsptchr_cmn_id, const dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_rg_prof_sel *task_arb_reord_task_arb_queue_mapping_rg_prof_sel)
{
    uint32_t reg_task_arb_reord_task_arb_queue_mapping_rg_prof_sel = 0;

#ifdef VALIDATE_PARMS
    if(!task_arb_reord_task_arb_queue_mapping_rg_prof_sel)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT) ||
       (task_arb_reord_task_arb_queue_mapping_rg_prof_sel->rnr_g_sel0 >= _1BITS_MAX_VAL_) ||
       (task_arb_reord_task_arb_queue_mapping_rg_prof_sel->rnr_g_sel1 >= _1BITS_MAX_VAL_) ||
       (task_arb_reord_task_arb_queue_mapping_rg_prof_sel->rnr_g_sel2 >= _1BITS_MAX_VAL_) ||
       (task_arb_reord_task_arb_queue_mapping_rg_prof_sel->rnr_g_sel3 >= _1BITS_MAX_VAL_) ||
       (task_arb_reord_task_arb_queue_mapping_rg_prof_sel->rnr_g_sel4 >= _1BITS_MAX_VAL_) ||
       (task_arb_reord_task_arb_queue_mapping_rg_prof_sel->rnr_g_sel5 >= _1BITS_MAX_VAL_) ||
       (task_arb_reord_task_arb_queue_mapping_rg_prof_sel->rnr_g_sel6 >= _1BITS_MAX_VAL_) ||
       (task_arb_reord_task_arb_queue_mapping_rg_prof_sel->rnr_g_sel7 >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_task_arb_reord_task_arb_queue_mapping_rg_prof_sel = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_RG_PROF_SEL, RNR_G_SEL0, reg_task_arb_reord_task_arb_queue_mapping_rg_prof_sel, task_arb_reord_task_arb_queue_mapping_rg_prof_sel->rnr_g_sel0);
    reg_task_arb_reord_task_arb_queue_mapping_rg_prof_sel = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_RG_PROF_SEL, RNR_G_SEL1, reg_task_arb_reord_task_arb_queue_mapping_rg_prof_sel, task_arb_reord_task_arb_queue_mapping_rg_prof_sel->rnr_g_sel1);
    reg_task_arb_reord_task_arb_queue_mapping_rg_prof_sel = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_RG_PROF_SEL, RNR_G_SEL2, reg_task_arb_reord_task_arb_queue_mapping_rg_prof_sel, task_arb_reord_task_arb_queue_mapping_rg_prof_sel->rnr_g_sel2);
    reg_task_arb_reord_task_arb_queue_mapping_rg_prof_sel = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_RG_PROF_SEL, RNR_G_SEL3, reg_task_arb_reord_task_arb_queue_mapping_rg_prof_sel, task_arb_reord_task_arb_queue_mapping_rg_prof_sel->rnr_g_sel3);
    reg_task_arb_reord_task_arb_queue_mapping_rg_prof_sel = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_RG_PROF_SEL, RNR_G_SEL4, reg_task_arb_reord_task_arb_queue_mapping_rg_prof_sel, task_arb_reord_task_arb_queue_mapping_rg_prof_sel->rnr_g_sel4);
    reg_task_arb_reord_task_arb_queue_mapping_rg_prof_sel = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_RG_PROF_SEL, RNR_G_SEL5, reg_task_arb_reord_task_arb_queue_mapping_rg_prof_sel, task_arb_reord_task_arb_queue_mapping_rg_prof_sel->rnr_g_sel5);
    reg_task_arb_reord_task_arb_queue_mapping_rg_prof_sel = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_RG_PROF_SEL, RNR_G_SEL6, reg_task_arb_reord_task_arb_queue_mapping_rg_prof_sel, task_arb_reord_task_arb_queue_mapping_rg_prof_sel->rnr_g_sel6);
    reg_task_arb_reord_task_arb_queue_mapping_rg_prof_sel = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_RG_PROF_SEL, RNR_G_SEL7, reg_task_arb_reord_task_arb_queue_mapping_rg_prof_sel, task_arb_reord_task_arb_queue_mapping_rg_prof_sel->rnr_g_sel7);

    RU_REG_WRITE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_RG_PROF_SEL, reg_task_arb_reord_task_arb_queue_mapping_rg_prof_sel);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_rg_prof_sel_get(uint8_t dsptchr_cmn_id, dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_rg_prof_sel *task_arb_reord_task_arb_queue_mapping_rg_prof_sel)
{
    uint32_t reg_task_arb_reord_task_arb_queue_mapping_rg_prof_sel;

#ifdef VALIDATE_PARMS
    if (!task_arb_reord_task_arb_queue_mapping_rg_prof_sel)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_RG_PROF_SEL, reg_task_arb_reord_task_arb_queue_mapping_rg_prof_sel);

    task_arb_reord_task_arb_queue_mapping_rg_prof_sel->rnr_g_sel0 = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_RG_PROF_SEL, RNR_G_SEL0, reg_task_arb_reord_task_arb_queue_mapping_rg_prof_sel);
    task_arb_reord_task_arb_queue_mapping_rg_prof_sel->rnr_g_sel1 = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_RG_PROF_SEL, RNR_G_SEL1, reg_task_arb_reord_task_arb_queue_mapping_rg_prof_sel);
    task_arb_reord_task_arb_queue_mapping_rg_prof_sel->rnr_g_sel2 = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_RG_PROF_SEL, RNR_G_SEL2, reg_task_arb_reord_task_arb_queue_mapping_rg_prof_sel);
    task_arb_reord_task_arb_queue_mapping_rg_prof_sel->rnr_g_sel3 = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_RG_PROF_SEL, RNR_G_SEL3, reg_task_arb_reord_task_arb_queue_mapping_rg_prof_sel);
    task_arb_reord_task_arb_queue_mapping_rg_prof_sel->rnr_g_sel4 = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_RG_PROF_SEL, RNR_G_SEL4, reg_task_arb_reord_task_arb_queue_mapping_rg_prof_sel);
    task_arb_reord_task_arb_queue_mapping_rg_prof_sel->rnr_g_sel5 = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_RG_PROF_SEL, RNR_G_SEL5, reg_task_arb_reord_task_arb_queue_mapping_rg_prof_sel);
    task_arb_reord_task_arb_queue_mapping_rg_prof_sel->rnr_g_sel6 = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_RG_PROF_SEL, RNR_G_SEL6, reg_task_arb_reord_task_arb_queue_mapping_rg_prof_sel);
    task_arb_reord_task_arb_queue_mapping_rg_prof_sel->rnr_g_sel7 = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_RG_PROF_SEL, RNR_G_SEL7, reg_task_arb_reord_task_arb_queue_mapping_rg_prof_sel);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_set(uint8_t dsptchr_cmn_id, uint16_t src_id, uint16_t dst_id_ovride, bdmf_boolean ovride_en)
{
    uint32_t reg_task_arb_reord_task_arb_bb_cfg_bb_1_cfg = 0;

#ifdef VALIDATE_PARMS
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT) ||
       (src_id >= _9BITS_MAX_VAL_) ||
       (dst_id_ovride >= _9BITS_MAX_VAL_) ||
       (ovride_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_task_arb_reord_task_arb_bb_cfg_bb_1_cfg = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_1_CFG, SRC_ID, reg_task_arb_reord_task_arb_bb_cfg_bb_1_cfg, src_id);
    reg_task_arb_reord_task_arb_bb_cfg_bb_1_cfg = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_1_CFG, DST_ID_OVRIDE, reg_task_arb_reord_task_arb_bb_cfg_bb_1_cfg, dst_id_ovride);
    reg_task_arb_reord_task_arb_bb_cfg_bb_1_cfg = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_1_CFG, OVRIDE_EN, reg_task_arb_reord_task_arb_bb_cfg_bb_1_cfg, ovride_en);

    RU_REG_WRITE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_1_CFG, reg_task_arb_reord_task_arb_bb_cfg_bb_1_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_get(uint8_t dsptchr_cmn_id, uint16_t *src_id, uint16_t *dst_id_ovride, bdmf_boolean *ovride_en)
{
    uint32_t reg_task_arb_reord_task_arb_bb_cfg_bb_1_cfg;

#ifdef VALIDATE_PARMS
    if (!src_id || !dst_id_ovride || !ovride_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_1_CFG, reg_task_arb_reord_task_arb_bb_cfg_bb_1_cfg);

    *src_id = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_1_CFG, SRC_ID, reg_task_arb_reord_task_arb_bb_cfg_bb_1_cfg);
    *dst_id_ovride = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_1_CFG, DST_ID_OVRIDE, reg_task_arb_reord_task_arb_bb_cfg_bb_1_cfg);
    *ovride_en = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_1_CFG, OVRIDE_EN, reg_task_arb_reord_task_arb_bb_cfg_bb_1_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_rt_set(uint8_t dsptchr_cmn_id, uint32_t route_override)
{
    uint32_t reg_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_rt = 0;

#ifdef VALIDATE_PARMS
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT) ||
       (route_override >= _25BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_rt = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_1_CFG_RT, ROUTE_OVERRIDE, reg_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_rt, route_override);

    RU_REG_WRITE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_1_CFG_RT, reg_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_rt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_rt_get(uint8_t dsptchr_cmn_id, uint32_t *route_override)
{
    uint32_t reg_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_rt;

#ifdef VALIDATE_PARMS
    if (!route_override)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_1_CFG_RT, reg_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_rt);

    *route_override = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_1_CFG_RT, ROUTE_OVERRIDE, reg_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_rt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_set(uint8_t dsptchr_cmn_id, uint16_t src_id, uint16_t dst_id_ovride, bdmf_boolean ovride_en)
{
    uint32_t reg_task_arb_reord_task_arb_bb_cfg_bb_2_cfg = 0;

#ifdef VALIDATE_PARMS
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT) ||
       (src_id >= _9BITS_MAX_VAL_) ||
       (dst_id_ovride >= _9BITS_MAX_VAL_) ||
       (ovride_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_task_arb_reord_task_arb_bb_cfg_bb_2_cfg = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_2_CFG, SRC_ID, reg_task_arb_reord_task_arb_bb_cfg_bb_2_cfg, src_id);
    reg_task_arb_reord_task_arb_bb_cfg_bb_2_cfg = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_2_CFG, DST_ID_OVRIDE, reg_task_arb_reord_task_arb_bb_cfg_bb_2_cfg, dst_id_ovride);
    reg_task_arb_reord_task_arb_bb_cfg_bb_2_cfg = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_2_CFG, OVRIDE_EN, reg_task_arb_reord_task_arb_bb_cfg_bb_2_cfg, ovride_en);

    RU_REG_WRITE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_2_CFG, reg_task_arb_reord_task_arb_bb_cfg_bb_2_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_get(uint8_t dsptchr_cmn_id, uint16_t *src_id, uint16_t *dst_id_ovride, bdmf_boolean *ovride_en)
{
    uint32_t reg_task_arb_reord_task_arb_bb_cfg_bb_2_cfg;

#ifdef VALIDATE_PARMS
    if (!src_id || !dst_id_ovride || !ovride_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_2_CFG, reg_task_arb_reord_task_arb_bb_cfg_bb_2_cfg);

    *src_id = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_2_CFG, SRC_ID, reg_task_arb_reord_task_arb_bb_cfg_bb_2_cfg);
    *dst_id_ovride = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_2_CFG, DST_ID_OVRIDE, reg_task_arb_reord_task_arb_bb_cfg_bb_2_cfg);
    *ovride_en = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_2_CFG, OVRIDE_EN, reg_task_arb_reord_task_arb_bb_cfg_bb_2_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_rt_set(uint8_t dsptchr_cmn_id, uint32_t route_override)
{
    uint32_t reg_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_rt = 0;

#ifdef VALIDATE_PARMS
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT) ||
       (route_override >= _25BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_rt = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_2_CFG_RT, ROUTE_OVERRIDE, reg_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_rt, route_override);

    RU_REG_WRITE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_2_CFG_RT, reg_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_rt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_rt_get(uint8_t dsptchr_cmn_id, uint32_t *route_override)
{
    uint32_t reg_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_rt;

#ifdef VALIDATE_PARMS
    if (!route_override)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_2_CFG_RT, reg_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_rt);

    *route_override = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_2_CFG_RT, ROUTE_OVERRIDE, reg_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_rt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_lb_cfg_set(uint8_t dsptchr_cmn_id, bdmf_boolean lb_mode, uint8_t sp_thrshld)
{
    uint32_t reg_task_arb_reord_task_arb_load_balancing_lb_cfg = 0;

#ifdef VALIDATE_PARMS
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT) ||
       (lb_mode >= _1BITS_MAX_VAL_) ||
       (sp_thrshld >= _5BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_task_arb_reord_task_arb_load_balancing_lb_cfg = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_LB_CFG, LB_MODE, reg_task_arb_reord_task_arb_load_balancing_lb_cfg, lb_mode);
    reg_task_arb_reord_task_arb_load_balancing_lb_cfg = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_LB_CFG, SP_THRSHLD, reg_task_arb_reord_task_arb_load_balancing_lb_cfg, sp_thrshld);

    RU_REG_WRITE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_LB_CFG, reg_task_arb_reord_task_arb_load_balancing_lb_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_lb_cfg_get(uint8_t dsptchr_cmn_id, bdmf_boolean *lb_mode, uint8_t *sp_thrshld)
{
    uint32_t reg_task_arb_reord_task_arb_load_balancing_lb_cfg;

#ifdef VALIDATE_PARMS
    if (!lb_mode || !sp_thrshld)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_LB_CFG, reg_task_arb_reord_task_arb_load_balancing_lb_cfg);

    *lb_mode = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_LB_CFG, LB_MODE, reg_task_arb_reord_task_arb_load_balancing_lb_cfg);
    *sp_thrshld = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_LB_CFG, SP_THRSHLD, reg_task_arb_reord_task_arb_load_balancing_lb_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_rg_avlabl_tsk_get(uint8_t dsptchr_cmn_id, uint32_t idx, uint16_t *tsk_cnt_rg_0, uint16_t *tsk_cnt_rg_1)
{
    uint32_t reg_task_arb_reord_task_arb_load_balancing_rg_avlabl_tsk;

#ifdef VALIDATE_PARMS
    if (!tsk_cnt_rg_0 || !tsk_cnt_rg_1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT) ||
       (idx >= 3))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(dsptchr_cmn_id, idx, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_RG_AVLABL_TSK, reg_task_arb_reord_task_arb_load_balancing_rg_avlabl_tsk);

    *tsk_cnt_rg_0 = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_RG_AVLABL_TSK, TSK_CNT_RG_0, reg_task_arb_reord_task_arb_load_balancing_rg_avlabl_tsk);
    *tsk_cnt_rg_1 = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_RG_AVLABL_TSK, TSK_CNT_RG_1, reg_task_arb_reord_task_arb_load_balancing_rg_avlabl_tsk);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_free_task_set(uint8_t dsptchr_cmn_id, uint32_t idx, uint16_t rnr0, uint16_t rnr1)
{
    uint32_t reg_task_arb_reord_task_arb_load_balancing_free_task = 0;

#ifdef VALIDATE_PARMS
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT) ||
       (idx >= 11))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_task_arb_reord_task_arb_load_balancing_free_task = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_FREE_TASK, RNR0, reg_task_arb_reord_task_arb_load_balancing_free_task, rnr0);
    reg_task_arb_reord_task_arb_load_balancing_free_task = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_FREE_TASK, RNR1, reg_task_arb_reord_task_arb_load_balancing_free_task, rnr1);

    RU_REG_RAM_WRITE(dsptchr_cmn_id, idx, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_FREE_TASK, reg_task_arb_reord_task_arb_load_balancing_free_task);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_free_task_get(uint8_t dsptchr_cmn_id, uint32_t idx, uint16_t *rnr0, uint16_t *rnr1)
{
    uint32_t reg_task_arb_reord_task_arb_load_balancing_free_task;

#ifdef VALIDATE_PARMS
    if (!rnr0 || !rnr1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT) ||
       (idx >= 11))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(dsptchr_cmn_id, idx, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_FREE_TASK, reg_task_arb_reord_task_arb_load_balancing_free_task);

    *rnr0 = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_FREE_TASK, RNR0, reg_task_arb_reord_task_arb_load_balancing_free_task);
    *rnr1 = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_FREE_TASK, RNR1, reg_task_arb_reord_task_arb_load_balancing_free_task);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_task_en_dis_set(uint8_t dsptchr_cmn_id, const dsptchr_cmn_task_arb_reord_task_arb_load_balancing_task_en_dis *task_arb_reord_task_arb_load_balancing_task_en_dis)
{
    uint32_t reg_task_arb_reord_task_arb_load_balancing_task_en_dis = 0;

#ifdef VALIDATE_PARMS
    if(!task_arb_reord_task_arb_load_balancing_task_en_dis)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT) ||
       (task_arb_reord_task_arb_load_balancing_task_en_dis->tsk >= _4BITS_MAX_VAL_) ||
       (task_arb_reord_task_arb_load_balancing_task_en_dis->rnr >= _6BITS_MAX_VAL_) ||
       (task_arb_reord_task_arb_load_balancing_task_en_dis->en_dis >= _1BITS_MAX_VAL_) ||
       (task_arb_reord_task_arb_load_balancing_task_en_dis->rnr_all >= _1BITS_MAX_VAL_) ||
       (task_arb_reord_task_arb_load_balancing_task_en_dis->vld >= _1BITS_MAX_VAL_) ||
       (task_arb_reord_task_arb_load_balancing_task_en_dis->done >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_task_arb_reord_task_arb_load_balancing_task_en_dis = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_TASK_EN_DIS, TSK, reg_task_arb_reord_task_arb_load_balancing_task_en_dis, task_arb_reord_task_arb_load_balancing_task_en_dis->tsk);
    reg_task_arb_reord_task_arb_load_balancing_task_en_dis = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_TASK_EN_DIS, RNR, reg_task_arb_reord_task_arb_load_balancing_task_en_dis, task_arb_reord_task_arb_load_balancing_task_en_dis->rnr);
    reg_task_arb_reord_task_arb_load_balancing_task_en_dis = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_TASK_EN_DIS, EN_DIS, reg_task_arb_reord_task_arb_load_balancing_task_en_dis, task_arb_reord_task_arb_load_balancing_task_en_dis->en_dis);
    reg_task_arb_reord_task_arb_load_balancing_task_en_dis = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_TASK_EN_DIS, RNR_ALL, reg_task_arb_reord_task_arb_load_balancing_task_en_dis, task_arb_reord_task_arb_load_balancing_task_en_dis->rnr_all);
    reg_task_arb_reord_task_arb_load_balancing_task_en_dis = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_TASK_EN_DIS, VLD, reg_task_arb_reord_task_arb_load_balancing_task_en_dis, task_arb_reord_task_arb_load_balancing_task_en_dis->vld);
    reg_task_arb_reord_task_arb_load_balancing_task_en_dis = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_TASK_EN_DIS, DONE, reg_task_arb_reord_task_arb_load_balancing_task_en_dis, task_arb_reord_task_arb_load_balancing_task_en_dis->done);

    RU_REG_WRITE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_TASK_EN_DIS, reg_task_arb_reord_task_arb_load_balancing_task_en_dis);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_task_en_dis_get(uint8_t dsptchr_cmn_id, dsptchr_cmn_task_arb_reord_task_arb_load_balancing_task_en_dis *task_arb_reord_task_arb_load_balancing_task_en_dis)
{
    uint32_t reg_task_arb_reord_task_arb_load_balancing_task_en_dis;

#ifdef VALIDATE_PARMS
    if (!task_arb_reord_task_arb_load_balancing_task_en_dis)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_TASK_EN_DIS, reg_task_arb_reord_task_arb_load_balancing_task_en_dis);

    task_arb_reord_task_arb_load_balancing_task_en_dis->tsk = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_TASK_EN_DIS, TSK, reg_task_arb_reord_task_arb_load_balancing_task_en_dis);
    task_arb_reord_task_arb_load_balancing_task_en_dis->rnr = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_TASK_EN_DIS, RNR, reg_task_arb_reord_task_arb_load_balancing_task_en_dis);
    task_arb_reord_task_arb_load_balancing_task_en_dis->en_dis = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_TASK_EN_DIS, EN_DIS, reg_task_arb_reord_task_arb_load_balancing_task_en_dis);
    task_arb_reord_task_arb_load_balancing_task_en_dis->rnr_all = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_TASK_EN_DIS, RNR_ALL, reg_task_arb_reord_task_arb_load_balancing_task_en_dis);
    task_arb_reord_task_arb_load_balancing_task_en_dis->vld = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_TASK_EN_DIS, VLD, reg_task_arb_reord_task_arb_load_balancing_task_en_dis);
    task_arb_reord_task_arb_load_balancing_task_en_dis->done = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_TASK_EN_DIS, DONE, reg_task_arb_reord_task_arb_load_balancing_task_en_dis);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_task_arb_mask_msk_tsk_1023_0_set(uint8_t dsptchr_cmn_id, uint32_t idx, uint32_t mask)
{
    uint32_t reg_task_arb_reord_task_arb_mask_msk_tsk_1023_0 = 0;

#ifdef VALIDATE_PARMS
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT) ||
       (idx >= 22))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_task_arb_reord_task_arb_mask_msk_tsk_1023_0 = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_MASK_MSK_TSK_1023_0, MASK, reg_task_arb_reord_task_arb_mask_msk_tsk_1023_0, mask);

    RU_REG_RAM_WRITE(dsptchr_cmn_id, idx, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_MASK_MSK_TSK_1023_0, reg_task_arb_reord_task_arb_mask_msk_tsk_1023_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_task_arb_mask_msk_tsk_1023_0_get(uint8_t dsptchr_cmn_id, uint32_t idx, uint32_t *mask)
{
    uint32_t reg_task_arb_reord_task_arb_mask_msk_tsk_1023_0;

#ifdef VALIDATE_PARMS
    if (!mask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT) ||
       (idx >= 22))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(dsptchr_cmn_id, idx, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_MASK_MSK_TSK_1023_0, reg_task_arb_reord_task_arb_mask_msk_tsk_1023_0);

    *mask = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_MASK_MSK_TSK_1023_0, MASK, reg_task_arb_reord_task_arb_mask_msk_tsk_1023_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0_set(uint8_t dsptchr_cmn_id, uint32_t idx, uint16_t tsk_msk, uint8_t rnr, bdmf_boolean rnr_en)
{
    uint32_t reg_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0 = 0;

#ifdef VALIDATE_PARMS
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT) ||
       (idx >= 4) ||
       (rnr >= _6BITS_MAX_VAL_) ||
       (rnr_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0 = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_SML_RG_TASK_MASK_TSK_MSK_RNR0, TSK_MSK, reg_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0, tsk_msk);
    reg_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0 = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_SML_RG_TASK_MASK_TSK_MSK_RNR0, RNR, reg_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0, rnr);
    reg_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0 = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_SML_RG_TASK_MASK_TSK_MSK_RNR0, RNR_EN, reg_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0, rnr_en);

    RU_REG_RAM_WRITE(dsptchr_cmn_id, idx, DSPTCHR_CMN, TASK_ARB_REORD_SML_RG_TASK_MASK_TSK_MSK_RNR0, reg_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0_get(uint8_t dsptchr_cmn_id, uint32_t idx, uint16_t *tsk_msk, uint8_t *rnr, bdmf_boolean *rnr_en)
{
    uint32_t reg_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0;

#ifdef VALIDATE_PARMS
    if (!tsk_msk || !rnr || !rnr_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT) ||
       (idx >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(dsptchr_cmn_id, idx, DSPTCHR_CMN, TASK_ARB_REORD_SML_RG_TASK_MASK_TSK_MSK_RNR0, reg_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0);

    *tsk_msk = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_SML_RG_TASK_MASK_TSK_MSK_RNR0, TSK_MSK, reg_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0);
    *rnr = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_SML_RG_TASK_MASK_TSK_MSK_RNR0, RNR, reg_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0);
    *rnr_en = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_SML_RG_TASK_MASK_TSK_MSK_RNR0, RNR_EN, reg_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1_set(uint8_t dsptchr_cmn_id, uint32_t idx, uint16_t tsk_msk, uint8_t rnr, bdmf_boolean rnr_en)
{
    uint32_t reg_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1 = 0;

#ifdef VALIDATE_PARMS
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT) ||
       (idx >= 4) ||
       (rnr >= _6BITS_MAX_VAL_) ||
       (rnr_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1 = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_SML_RG_TASK_MASK_TSK_MSK_RNR1, TSK_MSK, reg_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1, tsk_msk);
    reg_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1 = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_SML_RG_TASK_MASK_TSK_MSK_RNR1, RNR, reg_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1, rnr);
    reg_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1 = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_SML_RG_TASK_MASK_TSK_MSK_RNR1, RNR_EN, reg_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1, rnr_en);

    RU_REG_RAM_WRITE(dsptchr_cmn_id, idx, DSPTCHR_CMN, TASK_ARB_REORD_SML_RG_TASK_MASK_TSK_MSK_RNR1, reg_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1_get(uint8_t dsptchr_cmn_id, uint32_t idx, uint16_t *tsk_msk, uint8_t *rnr, bdmf_boolean *rnr_en)
{
    uint32_t reg_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1;

#ifdef VALIDATE_PARMS
    if (!tsk_msk || !rnr || !rnr_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT) ||
       (idx >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(dsptchr_cmn_id, idx, DSPTCHR_CMN, TASK_ARB_REORD_SML_RG_TASK_MASK_TSK_MSK_RNR1, reg_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1);

    *tsk_msk = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_SML_RG_TASK_MASK_TSK_MSK_RNR1, TSK_MSK, reg_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1);
    *rnr = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_SML_RG_TASK_MASK_TSK_MSK_RNR1, RNR, reg_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1);
    *rnr_en = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_SML_RG_TASK_MASK_TSK_MSK_RNR1, RNR_EN, reg_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_reord_chn_cfg_chn_mode_set(uint8_t dsptchr_cmn_id, const dsptchr_cmn_task_arb_reord_reord_chn_cfg_chn_mode *task_arb_reord_reord_chn_cfg_chn_mode)
{
    uint32_t reg_task_arb_reord_reord_chn_cfg_chn_mode = 0;

#ifdef VALIDATE_PARMS
    if(!task_arb_reord_reord_chn_cfg_chn_mode)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT) ||
       (task_arb_reord_reord_chn_cfg_chn_mode->chn0_cfg >= _2BITS_MAX_VAL_) ||
       (task_arb_reord_reord_chn_cfg_chn_mode->chn1_cfg >= _2BITS_MAX_VAL_) ||
       (task_arb_reord_reord_chn_cfg_chn_mode->chn2_cfg >= _2BITS_MAX_VAL_) ||
       (task_arb_reord_reord_chn_cfg_chn_mode->chn3_cfg >= _2BITS_MAX_VAL_) ||
       (task_arb_reord_reord_chn_cfg_chn_mode->chn4_cfg >= _2BITS_MAX_VAL_) ||
       (task_arb_reord_reord_chn_cfg_chn_mode->chn5_cfg >= _2BITS_MAX_VAL_) ||
       (task_arb_reord_reord_chn_cfg_chn_mode->chn6_cfg >= _2BITS_MAX_VAL_) ||
       (task_arb_reord_reord_chn_cfg_chn_mode->chn7_cfg >= _2BITS_MAX_VAL_) ||
       (task_arb_reord_reord_chn_cfg_chn_mode->chn8_cfg >= _2BITS_MAX_VAL_) ||
       (task_arb_reord_reord_chn_cfg_chn_mode->chn9_cfg >= _2BITS_MAX_VAL_) ||
       (task_arb_reord_reord_chn_cfg_chn_mode->chn_crdt_init >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_task_arb_reord_reord_chn_cfg_chn_mode = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CHN_CFG_CHN_MODE, CHN0_CFG, reg_task_arb_reord_reord_chn_cfg_chn_mode, task_arb_reord_reord_chn_cfg_chn_mode->chn0_cfg);
    reg_task_arb_reord_reord_chn_cfg_chn_mode = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CHN_CFG_CHN_MODE, CHN1_CFG, reg_task_arb_reord_reord_chn_cfg_chn_mode, task_arb_reord_reord_chn_cfg_chn_mode->chn1_cfg);
    reg_task_arb_reord_reord_chn_cfg_chn_mode = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CHN_CFG_CHN_MODE, CHN2_CFG, reg_task_arb_reord_reord_chn_cfg_chn_mode, task_arb_reord_reord_chn_cfg_chn_mode->chn2_cfg);
    reg_task_arb_reord_reord_chn_cfg_chn_mode = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CHN_CFG_CHN_MODE, CHN3_CFG, reg_task_arb_reord_reord_chn_cfg_chn_mode, task_arb_reord_reord_chn_cfg_chn_mode->chn3_cfg);
    reg_task_arb_reord_reord_chn_cfg_chn_mode = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CHN_CFG_CHN_MODE, CHN4_CFG, reg_task_arb_reord_reord_chn_cfg_chn_mode, task_arb_reord_reord_chn_cfg_chn_mode->chn4_cfg);
    reg_task_arb_reord_reord_chn_cfg_chn_mode = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CHN_CFG_CHN_MODE, CHN5_CFG, reg_task_arb_reord_reord_chn_cfg_chn_mode, task_arb_reord_reord_chn_cfg_chn_mode->chn5_cfg);
    reg_task_arb_reord_reord_chn_cfg_chn_mode = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CHN_CFG_CHN_MODE, CHN6_CFG, reg_task_arb_reord_reord_chn_cfg_chn_mode, task_arb_reord_reord_chn_cfg_chn_mode->chn6_cfg);
    reg_task_arb_reord_reord_chn_cfg_chn_mode = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CHN_CFG_CHN_MODE, CHN7_CFG, reg_task_arb_reord_reord_chn_cfg_chn_mode, task_arb_reord_reord_chn_cfg_chn_mode->chn7_cfg);
    reg_task_arb_reord_reord_chn_cfg_chn_mode = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CHN_CFG_CHN_MODE, CHN8_CFG, reg_task_arb_reord_reord_chn_cfg_chn_mode, task_arb_reord_reord_chn_cfg_chn_mode->chn8_cfg);
    reg_task_arb_reord_reord_chn_cfg_chn_mode = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CHN_CFG_CHN_MODE, CHN9_CFG, reg_task_arb_reord_reord_chn_cfg_chn_mode, task_arb_reord_reord_chn_cfg_chn_mode->chn9_cfg);
    reg_task_arb_reord_reord_chn_cfg_chn_mode = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CHN_CFG_CHN_MODE, CHN_CRDT_INIT, reg_task_arb_reord_reord_chn_cfg_chn_mode, task_arb_reord_reord_chn_cfg_chn_mode->chn_crdt_init);
    reg_task_arb_reord_reord_chn_cfg_chn_mode = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CHN_CFG_CHN_MODE, CHN_CRDT_INIT_VAL, reg_task_arb_reord_reord_chn_cfg_chn_mode, task_arb_reord_reord_chn_cfg_chn_mode->chn_crdt_init_val);

    RU_REG_WRITE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CHN_CFG_CHN_MODE, reg_task_arb_reord_reord_chn_cfg_chn_mode);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_reord_chn_cfg_chn_mode_get(uint8_t dsptchr_cmn_id, dsptchr_cmn_task_arb_reord_reord_chn_cfg_chn_mode *task_arb_reord_reord_chn_cfg_chn_mode)
{
    uint32_t reg_task_arb_reord_reord_chn_cfg_chn_mode;

#ifdef VALIDATE_PARMS
    if (!task_arb_reord_reord_chn_cfg_chn_mode)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CHN_CFG_CHN_MODE, reg_task_arb_reord_reord_chn_cfg_chn_mode);

    task_arb_reord_reord_chn_cfg_chn_mode->chn0_cfg = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CHN_CFG_CHN_MODE, CHN0_CFG, reg_task_arb_reord_reord_chn_cfg_chn_mode);
    task_arb_reord_reord_chn_cfg_chn_mode->chn1_cfg = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CHN_CFG_CHN_MODE, CHN1_CFG, reg_task_arb_reord_reord_chn_cfg_chn_mode);
    task_arb_reord_reord_chn_cfg_chn_mode->chn2_cfg = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CHN_CFG_CHN_MODE, CHN2_CFG, reg_task_arb_reord_reord_chn_cfg_chn_mode);
    task_arb_reord_reord_chn_cfg_chn_mode->chn3_cfg = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CHN_CFG_CHN_MODE, CHN3_CFG, reg_task_arb_reord_reord_chn_cfg_chn_mode);
    task_arb_reord_reord_chn_cfg_chn_mode->chn4_cfg = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CHN_CFG_CHN_MODE, CHN4_CFG, reg_task_arb_reord_reord_chn_cfg_chn_mode);
    task_arb_reord_reord_chn_cfg_chn_mode->chn5_cfg = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CHN_CFG_CHN_MODE, CHN5_CFG, reg_task_arb_reord_reord_chn_cfg_chn_mode);
    task_arb_reord_reord_chn_cfg_chn_mode->chn6_cfg = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CHN_CFG_CHN_MODE, CHN6_CFG, reg_task_arb_reord_reord_chn_cfg_chn_mode);
    task_arb_reord_reord_chn_cfg_chn_mode->chn7_cfg = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CHN_CFG_CHN_MODE, CHN7_CFG, reg_task_arb_reord_reord_chn_cfg_chn_mode);
    task_arb_reord_reord_chn_cfg_chn_mode->chn8_cfg = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CHN_CFG_CHN_MODE, CHN8_CFG, reg_task_arb_reord_reord_chn_cfg_chn_mode);
    task_arb_reord_reord_chn_cfg_chn_mode->chn9_cfg = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CHN_CFG_CHN_MODE, CHN9_CFG, reg_task_arb_reord_reord_chn_cfg_chn_mode);
    task_arb_reord_reord_chn_cfg_chn_mode->chn_crdt_init = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CHN_CFG_CHN_MODE, CHN_CRDT_INIT, reg_task_arb_reord_reord_chn_cfg_chn_mode);
    task_arb_reord_reord_chn_cfg_chn_mode->chn_crdt_init_val = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CHN_CFG_CHN_MODE, CHN_CRDT_INIT_VAL, reg_task_arb_reord_reord_chn_cfg_chn_mode);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_reord_cfg_reord_cfg_set(uint8_t dsptchr_cmn_id, bdmf_boolean dsp_half, uint8_t timer_thr)
{
    uint32_t reg_task_arb_reord_reord_cfg_reord_cfg = 0;

#ifdef VALIDATE_PARMS
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT) ||
       (dsp_half >= _1BITS_MAX_VAL_) ||
       (timer_thr >= _6BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_task_arb_reord_reord_cfg_reord_cfg = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CFG_REORD_CFG, DSP_HALF, reg_task_arb_reord_reord_cfg_reord_cfg, dsp_half);
    reg_task_arb_reord_reord_cfg_reord_cfg = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CFG_REORD_CFG, TIMER_THR, reg_task_arb_reord_reord_cfg_reord_cfg, timer_thr);

    RU_REG_WRITE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CFG_REORD_CFG, reg_task_arb_reord_reord_cfg_reord_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_reord_cfg_reord_cfg_get(uint8_t dsptchr_cmn_id, bdmf_boolean *dsp_half, uint8_t *timer_thr)
{
    uint32_t reg_task_arb_reord_reord_cfg_reord_cfg;

#ifdef VALIDATE_PARMS
    if (!dsp_half || !timer_thr)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CFG_REORD_CFG, reg_task_arb_reord_reord_cfg_reord_cfg);

    *dsp_half = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CFG_REORD_CFG, DSP_HALF, reg_task_arb_reord_reord_cfg_reord_cfg);
    *timer_thr = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_CFG_REORD_CFG, TIMER_THR, reg_task_arb_reord_reord_cfg_reord_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_1_cfg_set(uint8_t dsptchr_cmn_id, uint16_t src_id, uint16_t dst_id_ovride, bdmf_boolean ovride_en)
{
    uint32_t reg_task_arb_reord_reord_bb_cfg_bb_1_cfg = 0;

#ifdef VALIDATE_PARMS
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT) ||
       (src_id >= _9BITS_MAX_VAL_) ||
       (dst_id_ovride >= _9BITS_MAX_VAL_) ||
       (ovride_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_task_arb_reord_reord_bb_cfg_bb_1_cfg = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_BB_CFG_BB_1_CFG, SRC_ID, reg_task_arb_reord_reord_bb_cfg_bb_1_cfg, src_id);
    reg_task_arb_reord_reord_bb_cfg_bb_1_cfg = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_BB_CFG_BB_1_CFG, DST_ID_OVRIDE, reg_task_arb_reord_reord_bb_cfg_bb_1_cfg, dst_id_ovride);
    reg_task_arb_reord_reord_bb_cfg_bb_1_cfg = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_BB_CFG_BB_1_CFG, OVRIDE_EN, reg_task_arb_reord_reord_bb_cfg_bb_1_cfg, ovride_en);

    RU_REG_WRITE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_BB_CFG_BB_1_CFG, reg_task_arb_reord_reord_bb_cfg_bb_1_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_1_cfg_get(uint8_t dsptchr_cmn_id, uint16_t *src_id, uint16_t *dst_id_ovride, bdmf_boolean *ovride_en)
{
    uint32_t reg_task_arb_reord_reord_bb_cfg_bb_1_cfg;

#ifdef VALIDATE_PARMS
    if (!src_id || !dst_id_ovride || !ovride_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_BB_CFG_BB_1_CFG, reg_task_arb_reord_reord_bb_cfg_bb_1_cfg);

    *src_id = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_BB_CFG_BB_1_CFG, SRC_ID, reg_task_arb_reord_reord_bb_cfg_bb_1_cfg);
    *dst_id_ovride = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_BB_CFG_BB_1_CFG, DST_ID_OVRIDE, reg_task_arb_reord_reord_bb_cfg_bb_1_cfg);
    *ovride_en = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_BB_CFG_BB_1_CFG, OVRIDE_EN, reg_task_arb_reord_reord_bb_cfg_bb_1_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_1_cfg_rt_set(uint8_t dsptchr_cmn_id, uint32_t route_override)
{
    uint32_t reg_task_arb_reord_reord_bb_cfg_bb_1_cfg_rt = 0;

#ifdef VALIDATE_PARMS
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT) ||
       (route_override >= _25BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_task_arb_reord_reord_bb_cfg_bb_1_cfg_rt = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_BB_CFG_BB_1_CFG_RT, ROUTE_OVERRIDE, reg_task_arb_reord_reord_bb_cfg_bb_1_cfg_rt, route_override);

    RU_REG_WRITE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_BB_CFG_BB_1_CFG_RT, reg_task_arb_reord_reord_bb_cfg_bb_1_cfg_rt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_1_cfg_rt_get(uint8_t dsptchr_cmn_id, uint32_t *route_override)
{
    uint32_t reg_task_arb_reord_reord_bb_cfg_bb_1_cfg_rt;

#ifdef VALIDATE_PARMS
    if (!route_override)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_BB_CFG_BB_1_CFG_RT, reg_task_arb_reord_reord_bb_cfg_bb_1_cfg_rt);

    *route_override = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_BB_CFG_BB_1_CFG_RT, ROUTE_OVERRIDE, reg_task_arb_reord_reord_bb_cfg_bb_1_cfg_rt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_2_cfg_set(uint8_t dsptchr_cmn_id, uint16_t src_id, uint16_t dst_id_ovride, bdmf_boolean ovride_en)
{
    uint32_t reg_task_arb_reord_reord_bb_cfg_bb_2_cfg = 0;

#ifdef VALIDATE_PARMS
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT) ||
       (src_id >= _9BITS_MAX_VAL_) ||
       (dst_id_ovride >= _9BITS_MAX_VAL_) ||
       (ovride_en >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_task_arb_reord_reord_bb_cfg_bb_2_cfg = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_BB_CFG_BB_2_CFG, SRC_ID, reg_task_arb_reord_reord_bb_cfg_bb_2_cfg, src_id);
    reg_task_arb_reord_reord_bb_cfg_bb_2_cfg = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_BB_CFG_BB_2_CFG, DST_ID_OVRIDE, reg_task_arb_reord_reord_bb_cfg_bb_2_cfg, dst_id_ovride);
    reg_task_arb_reord_reord_bb_cfg_bb_2_cfg = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_BB_CFG_BB_2_CFG, OVRIDE_EN, reg_task_arb_reord_reord_bb_cfg_bb_2_cfg, ovride_en);

    RU_REG_WRITE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_BB_CFG_BB_2_CFG, reg_task_arb_reord_reord_bb_cfg_bb_2_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_2_cfg_get(uint8_t dsptchr_cmn_id, uint16_t *src_id, uint16_t *dst_id_ovride, bdmf_boolean *ovride_en)
{
    uint32_t reg_task_arb_reord_reord_bb_cfg_bb_2_cfg;

#ifdef VALIDATE_PARMS
    if (!src_id || !dst_id_ovride || !ovride_en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_BB_CFG_BB_2_CFG, reg_task_arb_reord_reord_bb_cfg_bb_2_cfg);

    *src_id = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_BB_CFG_BB_2_CFG, SRC_ID, reg_task_arb_reord_reord_bb_cfg_bb_2_cfg);
    *dst_id_ovride = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_BB_CFG_BB_2_CFG, DST_ID_OVRIDE, reg_task_arb_reord_reord_bb_cfg_bb_2_cfg);
    *ovride_en = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_BB_CFG_BB_2_CFG, OVRIDE_EN, reg_task_arb_reord_reord_bb_cfg_bb_2_cfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_2_cfg_rt_set(uint8_t dsptchr_cmn_id, uint32_t route_override)
{
    uint32_t reg_task_arb_reord_reord_bb_cfg_bb_2_cfg_rt = 0;

#ifdef VALIDATE_PARMS
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT) ||
       (route_override >= _25BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_task_arb_reord_reord_bb_cfg_bb_2_cfg_rt = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_BB_CFG_BB_2_CFG_RT, ROUTE_OVERRIDE, reg_task_arb_reord_reord_bb_cfg_bb_2_cfg_rt, route_override);

    RU_REG_WRITE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_BB_CFG_BB_2_CFG_RT, reg_task_arb_reord_reord_bb_cfg_bb_2_cfg_rt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_2_cfg_rt_get(uint8_t dsptchr_cmn_id, uint32_t *route_override)
{
    uint32_t reg_task_arb_reord_reord_bb_cfg_bb_2_cfg_rt;

#ifdef VALIDATE_PARMS
    if (!route_override)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_BB_CFG_BB_2_CFG_RT, reg_task_arb_reord_reord_bb_cfg_bb_2_cfg_rt);

    *route_override = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_BB_CFG_BB_2_CFG_RT, ROUTE_OVERRIDE, reg_task_arb_reord_reord_bb_cfg_bb_2_cfg_rt);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_reord_dwrr_cfg_disp_byte_wght_set(uint8_t dsptchr_cmn_id, uint16_t chn0_byte_wght, uint16_t chn1_byte_wght)
{
    uint32_t reg_task_arb_reord_reord_dwrr_cfg_disp_byte_wght = 0;

#ifdef VALIDATE_PARMS
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_task_arb_reord_reord_dwrr_cfg_disp_byte_wght = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_DWRR_CFG_DISP_BYTE_WGHT, CHN0_BYTE_WGHT, reg_task_arb_reord_reord_dwrr_cfg_disp_byte_wght, chn0_byte_wght);
    reg_task_arb_reord_reord_dwrr_cfg_disp_byte_wght = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_DWRR_CFG_DISP_BYTE_WGHT, CHN1_BYTE_WGHT, reg_task_arb_reord_reord_dwrr_cfg_disp_byte_wght, chn1_byte_wght);

    RU_REG_WRITE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_DWRR_CFG_DISP_BYTE_WGHT, reg_task_arb_reord_reord_dwrr_cfg_disp_byte_wght);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_reord_dwrr_cfg_disp_byte_wght_get(uint8_t dsptchr_cmn_id, uint16_t *chn0_byte_wght, uint16_t *chn1_byte_wght)
{
    uint32_t reg_task_arb_reord_reord_dwrr_cfg_disp_byte_wght;

#ifdef VALIDATE_PARMS
    if (!chn0_byte_wght || !chn1_byte_wght)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_DWRR_CFG_DISP_BYTE_WGHT, reg_task_arb_reord_reord_dwrr_cfg_disp_byte_wght);

    *chn0_byte_wght = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_DWRR_CFG_DISP_BYTE_WGHT, CHN0_BYTE_WGHT, reg_task_arb_reord_reord_dwrr_cfg_disp_byte_wght);
    *chn1_byte_wght = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_DWRR_CFG_DISP_BYTE_WGHT, CHN1_BYTE_WGHT, reg_task_arb_reord_reord_dwrr_cfg_disp_byte_wght);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_isr_set(uint8_t dsptchr_cmn_id, const dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_isr *task_arb_reord_cmn_intr_ctrl_isr)
{
    uint32_t reg_task_arb_reord_cmn_intr_ctrl_isr = 0;

#ifdef VALIDATE_PARMS
    if(!task_arb_reord_cmn_intr_ctrl_isr)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT) ||
       (task_arb_reord_cmn_intr_ctrl_isr->disp01_ch0_to >= _1BITS_MAX_VAL_) ||
       (task_arb_reord_cmn_intr_ctrl_isr->disp01_ch1_to >= _1BITS_MAX_VAL_) ||
       (task_arb_reord_cmn_intr_ctrl_isr->disp23_ch0_to >= _1BITS_MAX_VAL_) ||
       (task_arb_reord_cmn_intr_ctrl_isr->disp23_ch1_to >= _1BITS_MAX_VAL_) ||
       (task_arb_reord_cmn_intr_ctrl_isr->disp56_ch0_to >= _1BITS_MAX_VAL_) ||
       (task_arb_reord_cmn_intr_ctrl_isr->disp56_ch1_to >= _1BITS_MAX_VAL_) ||
       (task_arb_reord_cmn_intr_ctrl_isr->disp78_ch0_to >= _1BITS_MAX_VAL_) ||
       (task_arb_reord_cmn_intr_ctrl_isr->disp78_ch1_to >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_task_arb_reord_cmn_intr_ctrl_isr = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_ISR, DISP01_CH0_TO, reg_task_arb_reord_cmn_intr_ctrl_isr, task_arb_reord_cmn_intr_ctrl_isr->disp01_ch0_to);
    reg_task_arb_reord_cmn_intr_ctrl_isr = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_ISR, DISP01_CH1_TO, reg_task_arb_reord_cmn_intr_ctrl_isr, task_arb_reord_cmn_intr_ctrl_isr->disp01_ch1_to);
    reg_task_arb_reord_cmn_intr_ctrl_isr = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_ISR, DISP23_CH0_TO, reg_task_arb_reord_cmn_intr_ctrl_isr, task_arb_reord_cmn_intr_ctrl_isr->disp23_ch0_to);
    reg_task_arb_reord_cmn_intr_ctrl_isr = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_ISR, DISP23_CH1_TO, reg_task_arb_reord_cmn_intr_ctrl_isr, task_arb_reord_cmn_intr_ctrl_isr->disp23_ch1_to);
    reg_task_arb_reord_cmn_intr_ctrl_isr = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_ISR, DISP56_CH0_TO, reg_task_arb_reord_cmn_intr_ctrl_isr, task_arb_reord_cmn_intr_ctrl_isr->disp56_ch0_to);
    reg_task_arb_reord_cmn_intr_ctrl_isr = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_ISR, DISP56_CH1_TO, reg_task_arb_reord_cmn_intr_ctrl_isr, task_arb_reord_cmn_intr_ctrl_isr->disp56_ch1_to);
    reg_task_arb_reord_cmn_intr_ctrl_isr = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_ISR, DISP78_CH0_TO, reg_task_arb_reord_cmn_intr_ctrl_isr, task_arb_reord_cmn_intr_ctrl_isr->disp78_ch0_to);
    reg_task_arb_reord_cmn_intr_ctrl_isr = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_ISR, DISP78_CH1_TO, reg_task_arb_reord_cmn_intr_ctrl_isr, task_arb_reord_cmn_intr_ctrl_isr->disp78_ch1_to);

    RU_REG_WRITE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_ISR, reg_task_arb_reord_cmn_intr_ctrl_isr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_isr_get(uint8_t dsptchr_cmn_id, dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_isr *task_arb_reord_cmn_intr_ctrl_isr)
{
    uint32_t reg_task_arb_reord_cmn_intr_ctrl_isr;

#ifdef VALIDATE_PARMS
    if (!task_arb_reord_cmn_intr_ctrl_isr)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_ISR, reg_task_arb_reord_cmn_intr_ctrl_isr);

    task_arb_reord_cmn_intr_ctrl_isr->disp01_ch0_to = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_ISR, DISP01_CH0_TO, reg_task_arb_reord_cmn_intr_ctrl_isr);
    task_arb_reord_cmn_intr_ctrl_isr->disp01_ch1_to = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_ISR, DISP01_CH1_TO, reg_task_arb_reord_cmn_intr_ctrl_isr);
    task_arb_reord_cmn_intr_ctrl_isr->disp23_ch0_to = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_ISR, DISP23_CH0_TO, reg_task_arb_reord_cmn_intr_ctrl_isr);
    task_arb_reord_cmn_intr_ctrl_isr->disp23_ch1_to = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_ISR, DISP23_CH1_TO, reg_task_arb_reord_cmn_intr_ctrl_isr);
    task_arb_reord_cmn_intr_ctrl_isr->disp56_ch0_to = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_ISR, DISP56_CH0_TO, reg_task_arb_reord_cmn_intr_ctrl_isr);
    task_arb_reord_cmn_intr_ctrl_isr->disp56_ch1_to = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_ISR, DISP56_CH1_TO, reg_task_arb_reord_cmn_intr_ctrl_isr);
    task_arb_reord_cmn_intr_ctrl_isr->disp78_ch0_to = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_ISR, DISP78_CH0_TO, reg_task_arb_reord_cmn_intr_ctrl_isr);
    task_arb_reord_cmn_intr_ctrl_isr->disp78_ch1_to = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_ISR, DISP78_CH1_TO, reg_task_arb_reord_cmn_intr_ctrl_isr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_ism_get(uint8_t dsptchr_cmn_id, uint32_t *ism)
{
    uint32_t reg_task_arb_reord_cmn_intr_ctrl_ism;

#ifdef VALIDATE_PARMS
    if (!ism)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_ISM, reg_task_arb_reord_cmn_intr_ctrl_ism);

    *ism = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_ISM, ISM, reg_task_arb_reord_cmn_intr_ctrl_ism);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_ier_set(uint8_t dsptchr_cmn_id, uint32_t iem)
{
    uint32_t reg_task_arb_reord_cmn_intr_ctrl_ier = 0;

#ifdef VALIDATE_PARMS
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_task_arb_reord_cmn_intr_ctrl_ier = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_IER, IEM, reg_task_arb_reord_cmn_intr_ctrl_ier, iem);

    RU_REG_WRITE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_IER, reg_task_arb_reord_cmn_intr_ctrl_ier);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_ier_get(uint8_t dsptchr_cmn_id, uint32_t *iem)
{
    uint32_t reg_task_arb_reord_cmn_intr_ctrl_ier;

#ifdef VALIDATE_PARMS
    if (!iem)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_IER, reg_task_arb_reord_cmn_intr_ctrl_ier);

    *iem = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_IER, IEM, reg_task_arb_reord_cmn_intr_ctrl_ier);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_itr_set(uint8_t dsptchr_cmn_id, uint32_t ist)
{
    uint32_t reg_task_arb_reord_cmn_intr_ctrl_itr = 0;

#ifdef VALIDATE_PARMS
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_task_arb_reord_cmn_intr_ctrl_itr = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_ITR, IST, reg_task_arb_reord_cmn_intr_ctrl_itr, ist);

    RU_REG_WRITE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_ITR, reg_task_arb_reord_cmn_intr_ctrl_itr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_itr_get(uint8_t dsptchr_cmn_id, uint32_t *ist)
{
    uint32_t reg_task_arb_reord_cmn_intr_ctrl_itr;

#ifdef VALIDATE_PARMS
    if (!ist)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_ITR, reg_task_arb_reord_cmn_intr_ctrl_itr);

    *ist = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_ITR, IST, reg_task_arb_reord_cmn_intr_ctrl_itr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_reord_status_qm_crdt_cntr_sts_get(uint8_t dsptchr_cmn_id, uint8_t *qm_crdt_cntr_sts)
{
    uint32_t reg_task_arb_reord_reord_status_qm_crdt_cntr_sts;

#ifdef VALIDATE_PARMS
    if (!qm_crdt_cntr_sts)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_QM_CRDT_CNTR_STS, reg_task_arb_reord_reord_status_qm_crdt_cntr_sts);

    *qm_crdt_cntr_sts = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_QM_CRDT_CNTR_STS, QM_CRDT_CNTR_STS, reg_task_arb_reord_reord_status_qm_crdt_cntr_sts);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_reord_status_fifo_full_sts_get(uint8_t dsptchr_cmn_id, uint32_t *reord_full)
{
    uint32_t reg_task_arb_reord_reord_status_fifo_full_sts;

#ifdef VALIDATE_PARMS
    if (!reord_full)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_FIFO_FULL_STS, reg_task_arb_reord_reord_status_fifo_full_sts);

    *reord_full = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_FIFO_FULL_STS, REORD_FULL, reg_task_arb_reord_reord_status_fifo_full_sts);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_reord_status_fifo_almost_full_sts_get(uint8_t dsptchr_cmn_id, uint32_t *reord_full)
{
    uint32_t reg_task_arb_reord_reord_status_fifo_almost_full_sts;

#ifdef VALIDATE_PARMS
    if (!reord_full)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_FIFO_ALMOST_FULL_STS, reg_task_arb_reord_reord_status_fifo_almost_full_sts);

    *reord_full = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_FIFO_ALMOST_FULL_STS, REORD_FULL, reg_task_arb_reord_reord_status_fifo_almost_full_sts);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_reord_status_fifo_empty_sts_get(uint8_t dsptchr_cmn_id, uint32_t *reord_empty)
{
    uint32_t reg_task_arb_reord_reord_status_fifo_empty_sts;

#ifdef VALIDATE_PARMS
    if (!reord_empty)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_FIFO_EMPTY_STS, reg_task_arb_reord_reord_status_fifo_empty_sts);

    *reord_empty = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_FIFO_EMPTY_STS, REORD_EMPTY, reg_task_arb_reord_reord_status_fifo_empty_sts);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_reord_status_pd_fifo_used_words_01_get(uint8_t dsptchr_cmn_id, uint8_t *disp0_chn0_uw, uint8_t *disp0_chn1_uw, uint8_t *disp1_chn0_uw, uint8_t *disp1_chn1_uw)
{
    uint32_t reg_task_arb_reord_reord_status_pd_fifo_used_words_01;

#ifdef VALIDATE_PARMS
    if (!disp0_chn0_uw || !disp0_chn1_uw || !disp1_chn0_uw || !disp1_chn1_uw)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_PD_FIFO_USED_WORDS_01, reg_task_arb_reord_reord_status_pd_fifo_used_words_01);

    *disp0_chn0_uw = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_PD_FIFO_USED_WORDS_01, DISP0_CHN0_UW, reg_task_arb_reord_reord_status_pd_fifo_used_words_01);
    *disp0_chn1_uw = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_PD_FIFO_USED_WORDS_01, DISP0_CHN1_UW, reg_task_arb_reord_reord_status_pd_fifo_used_words_01);
    *disp1_chn0_uw = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_PD_FIFO_USED_WORDS_01, DISP1_CHN0_UW, reg_task_arb_reord_reord_status_pd_fifo_used_words_01);
    *disp1_chn1_uw = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_PD_FIFO_USED_WORDS_01, DISP1_CHN1_UW, reg_task_arb_reord_reord_status_pd_fifo_used_words_01);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_reord_status_pd_fifo_used_words_23_get(uint8_t dsptchr_cmn_id, uint8_t *disp2_chn0_uw, uint8_t *disp2_chn1_uw, uint8_t *disp3_chn0_uw, uint8_t *disp3_chn1_uw)
{
    uint32_t reg_task_arb_reord_reord_status_pd_fifo_used_words_23;

#ifdef VALIDATE_PARMS
    if (!disp2_chn0_uw || !disp2_chn1_uw || !disp3_chn0_uw || !disp3_chn1_uw)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_PD_FIFO_USED_WORDS_23, reg_task_arb_reord_reord_status_pd_fifo_used_words_23);

    *disp2_chn0_uw = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_PD_FIFO_USED_WORDS_23, DISP2_CHN0_UW, reg_task_arb_reord_reord_status_pd_fifo_used_words_23);
    *disp2_chn1_uw = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_PD_FIFO_USED_WORDS_23, DISP2_CHN1_UW, reg_task_arb_reord_reord_status_pd_fifo_used_words_23);
    *disp3_chn0_uw = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_PD_FIFO_USED_WORDS_23, DISP3_CHN0_UW, reg_task_arb_reord_reord_status_pd_fifo_used_words_23);
    *disp3_chn1_uw = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_PD_FIFO_USED_WORDS_23, DISP3_CHN1_UW, reg_task_arb_reord_reord_status_pd_fifo_used_words_23);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_reord_status_task_arb_disp0_rg03_req_cntr_get(uint8_t dsptchr_cmn_id, uint8_t *rg0, uint8_t *rg1, uint8_t *rg2, uint8_t *rg3)
{
    uint32_t reg_task_arb_reord_reord_status_task_arb_disp0_rg03_req_cntr;

#ifdef VALIDATE_PARMS
    if (!rg0 || !rg1 || !rg2 || !rg3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP0_RG03_REQ_CNTR, reg_task_arb_reord_reord_status_task_arb_disp0_rg03_req_cntr);

    *rg0 = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP0_RG03_REQ_CNTR, RG0, reg_task_arb_reord_reord_status_task_arb_disp0_rg03_req_cntr);
    *rg1 = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP0_RG03_REQ_CNTR, RG1, reg_task_arb_reord_reord_status_task_arb_disp0_rg03_req_cntr);
    *rg2 = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP0_RG03_REQ_CNTR, RG2, reg_task_arb_reord_reord_status_task_arb_disp0_rg03_req_cntr);
    *rg3 = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP0_RG03_REQ_CNTR, RG3, reg_task_arb_reord_reord_status_task_arb_disp0_rg03_req_cntr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_reord_status_task_arb_disp0_rg47_req_cntr_get(uint8_t dsptchr_cmn_id, uint8_t *rg0, uint8_t *rg1, uint8_t *rg2, uint8_t *rg3)
{
    uint32_t reg_task_arb_reord_reord_status_task_arb_disp0_rg47_req_cntr;

#ifdef VALIDATE_PARMS
    if (!rg0 || !rg1 || !rg2 || !rg3)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP0_RG47_REQ_CNTR, reg_task_arb_reord_reord_status_task_arb_disp0_rg47_req_cntr);

    *rg0 = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP0_RG47_REQ_CNTR, RG0, reg_task_arb_reord_reord_status_task_arb_disp0_rg47_req_cntr);
    *rg1 = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP0_RG47_REQ_CNTR, RG1, reg_task_arb_reord_reord_status_task_arb_disp0_rg47_req_cntr);
    *rg2 = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP0_RG47_REQ_CNTR, RG2, reg_task_arb_reord_reord_status_task_arb_disp0_rg47_req_cntr);
    *rg3 = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP0_RG47_REQ_CNTR, RG3, reg_task_arb_reord_reord_status_task_arb_disp0_rg47_req_cntr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_reord_status_task_arb_disp04_pipe_stg1_get(uint8_t dsptchr_cmn_id, dsptchr_cmn_task_arb_reord_reord_status_task_arb_disp04_pipe_stg1 *task_arb_reord_reord_status_task_arb_disp04_pipe_stg1)
{
    uint32_t reg_task_arb_reord_reord_status_task_arb_disp04_pipe_stg1;

#ifdef VALIDATE_PARMS
    if (!task_arb_reord_reord_status_task_arb_disp04_pipe_stg1)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP04_PIPE_STG1, reg_task_arb_reord_reord_status_task_arb_disp04_pipe_stg1);

    task_arb_reord_reord_status_task_arb_disp04_pipe_stg1->stg1_disp = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP04_PIPE_STG1, STG1_DISP, reg_task_arb_reord_reord_status_task_arb_disp04_pipe_stg1);
    task_arb_reord_reord_status_task_arb_disp04_pipe_stg1->stg1_rg = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP04_PIPE_STG1, STG1_RG, reg_task_arb_reord_reord_status_task_arb_disp04_pipe_stg1);
    task_arb_reord_reord_status_task_arb_disp04_pipe_stg1->stg1_vld = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP04_PIPE_STG1, STG1_VLD, reg_task_arb_reord_reord_status_task_arb_disp04_pipe_stg1);
    task_arb_reord_reord_status_task_arb_disp04_pipe_stg1->stg2_disp = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP04_PIPE_STG1, STG2_DISP, reg_task_arb_reord_reord_status_task_arb_disp04_pipe_stg1);
    task_arb_reord_reord_status_task_arb_disp04_pipe_stg1->stg2_rg = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP04_PIPE_STG1, STG2_RG, reg_task_arb_reord_reord_status_task_arb_disp04_pipe_stg1);
    task_arb_reord_reord_status_task_arb_disp04_pipe_stg1->stg2_vld = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP04_PIPE_STG1, STG2_VLD, reg_task_arb_reord_reord_status_task_arb_disp04_pipe_stg1);
    task_arb_reord_reord_status_task_arb_disp04_pipe_stg1->stg3_disp = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP04_PIPE_STG1, STG3_DISP, reg_task_arb_reord_reord_status_task_arb_disp04_pipe_stg1);
    task_arb_reord_reord_status_task_arb_disp04_pipe_stg1->stg3_rg = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP04_PIPE_STG1, STG3_RG, reg_task_arb_reord_reord_status_task_arb_disp04_pipe_stg1);
    task_arb_reord_reord_status_task_arb_disp04_pipe_stg1->stg3_vld = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP04_PIPE_STG1, STG3_VLD, reg_task_arb_reord_reord_status_task_arb_disp04_pipe_stg1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_reord_status_task_arb_disp04_pipe_stg2_get(uint8_t dsptchr_cmn_id, dsptchr_cmn_task_arb_reord_reord_status_task_arb_disp04_pipe_stg2 *task_arb_reord_reord_status_task_arb_disp04_pipe_stg2)
{
    uint32_t reg_task_arb_reord_reord_status_task_arb_disp04_pipe_stg2;

#ifdef VALIDATE_PARMS
    if (!task_arb_reord_reord_status_task_arb_disp04_pipe_stg2)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP04_PIPE_STG2, reg_task_arb_reord_reord_status_task_arb_disp04_pipe_stg2);

    task_arb_reord_reord_status_task_arb_disp04_pipe_stg2->stg5_disp = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP04_PIPE_STG2, STG5_DISP, reg_task_arb_reord_reord_status_task_arb_disp04_pipe_stg2);
    task_arb_reord_reord_status_task_arb_disp04_pipe_stg2->stg5_rg = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP04_PIPE_STG2, STG5_RG, reg_task_arb_reord_reord_status_task_arb_disp04_pipe_stg2);
    task_arb_reord_reord_status_task_arb_disp04_pipe_stg2->stg5_vld = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP04_PIPE_STG2, STG5_VLD, reg_task_arb_reord_reord_status_task_arb_disp04_pipe_stg2);
    task_arb_reord_reord_status_task_arb_disp04_pipe_stg2->capt_task = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP04_PIPE_STG2, CAPT_TASK, reg_task_arb_reord_reord_status_task_arb_disp04_pipe_stg2);
    task_arb_reord_reord_status_task_arb_disp04_pipe_stg2->capt_task_vld = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP04_PIPE_STG2, CAPT_TASK_VLD, reg_task_arb_reord_reord_status_task_arb_disp04_pipe_stg2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_reord_status_task_arb_fifos_used_words_get(uint8_t dsptchr_cmn_id, uint8_t *disp04_fifo_used_words, uint8_t *disp59_fifo_used_words)
{
    uint32_t reg_task_arb_reord_reord_status_task_arb_fifos_used_words;

#ifdef VALIDATE_PARMS
    if (!disp04_fifo_used_words || !disp59_fifo_used_words)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_FIFOS_USED_WORDS, reg_task_arb_reord_reord_status_task_arb_fifos_used_words);

    *disp04_fifo_used_words = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_FIFOS_USED_WORDS, DISP04_FIFO_USED_WORDS, reg_task_arb_reord_reord_status_task_arb_fifos_used_words);
    *disp59_fifo_used_words = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_FIFOS_USED_WORDS, DISP59_FIFO_USED_WORDS, reg_task_arb_reord_reord_status_task_arb_fifos_used_words);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_reord_status_ccc_mod_sts_get(uint8_t dsptchr_cmn_id, uint16_t *ccc_disp_stat, uint16_t *ccc_disp_stat_sticky)
{
    uint32_t reg_task_arb_reord_reord_status_ccc_mod_sts;

#ifdef VALIDATE_PARMS
    if (!ccc_disp_stat || !ccc_disp_stat_sticky)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_CCC_MOD_STS, reg_task_arb_reord_reord_status_ccc_mod_sts);

    *ccc_disp_stat = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_CCC_MOD_STS, CCC_DISP_STAT, reg_task_arb_reord_reord_status_ccc_mod_sts);
    *ccc_disp_stat_sticky = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_CCC_MOD_STS, CCC_DISP_STAT_STICKY, reg_task_arb_reord_reord_status_ccc_mod_sts);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_clock_gate_control_clk_gate_cntrl_set(uint8_t dsptchr_cmn_id, const dsptchr_cmn_task_arb_reord_clock_gate_control_clk_gate_cntrl *task_arb_reord_clock_gate_control_clk_gate_cntrl)
{
    uint32_t reg_task_arb_reord_clock_gate_control_clk_gate_cntrl = 0;

#ifdef VALIDATE_PARMS
    if(!task_arb_reord_clock_gate_control_clk_gate_cntrl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT) ||
       (task_arb_reord_clock_gate_control_clk_gate_cntrl->bypass_clk_gate >= _1BITS_MAX_VAL_) ||
       (task_arb_reord_clock_gate_control_clk_gate_cntrl->keep_alive_en >= _1BITS_MAX_VAL_) ||
       (task_arb_reord_clock_gate_control_clk_gate_cntrl->keep_alive_intrvl >= _3BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_task_arb_reord_clock_gate_control_clk_gate_cntrl = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CLOCK_GATE_CONTROL_CLK_GATE_CNTRL, BYPASS_CLK_GATE, reg_task_arb_reord_clock_gate_control_clk_gate_cntrl, task_arb_reord_clock_gate_control_clk_gate_cntrl->bypass_clk_gate);
    reg_task_arb_reord_clock_gate_control_clk_gate_cntrl = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CLOCK_GATE_CONTROL_CLK_GATE_CNTRL, TIMER_VAL, reg_task_arb_reord_clock_gate_control_clk_gate_cntrl, task_arb_reord_clock_gate_control_clk_gate_cntrl->timer_val);
    reg_task_arb_reord_clock_gate_control_clk_gate_cntrl = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CLOCK_GATE_CONTROL_CLK_GATE_CNTRL, KEEP_ALIVE_EN, reg_task_arb_reord_clock_gate_control_clk_gate_cntrl, task_arb_reord_clock_gate_control_clk_gate_cntrl->keep_alive_en);
    reg_task_arb_reord_clock_gate_control_clk_gate_cntrl = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CLOCK_GATE_CONTROL_CLK_GATE_CNTRL, KEEP_ALIVE_INTRVL, reg_task_arb_reord_clock_gate_control_clk_gate_cntrl, task_arb_reord_clock_gate_control_clk_gate_cntrl->keep_alive_intrvl);
    reg_task_arb_reord_clock_gate_control_clk_gate_cntrl = RU_FIELD_SET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CLOCK_GATE_CONTROL_CLK_GATE_CNTRL, KEEP_ALIVE_CYC, reg_task_arb_reord_clock_gate_control_clk_gate_cntrl, task_arb_reord_clock_gate_control_clk_gate_cntrl->keep_alive_cyc);

    RU_REG_WRITE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CLOCK_GATE_CONTROL_CLK_GATE_CNTRL, reg_task_arb_reord_clock_gate_control_clk_gate_cntrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_dsptchr_cmn_task_arb_reord_clock_gate_control_clk_gate_cntrl_get(uint8_t dsptchr_cmn_id, dsptchr_cmn_task_arb_reord_clock_gate_control_clk_gate_cntrl *task_arb_reord_clock_gate_control_clk_gate_cntrl)
{
    uint32_t reg_task_arb_reord_clock_gate_control_clk_gate_cntrl;

#ifdef VALIDATE_PARMS
    if (!task_arb_reord_clock_gate_control_clk_gate_cntrl)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((dsptchr_cmn_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CLOCK_GATE_CONTROL_CLK_GATE_CNTRL, reg_task_arb_reord_clock_gate_control_clk_gate_cntrl);

    task_arb_reord_clock_gate_control_clk_gate_cntrl->bypass_clk_gate = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CLOCK_GATE_CONTROL_CLK_GATE_CNTRL, BYPASS_CLK_GATE, reg_task_arb_reord_clock_gate_control_clk_gate_cntrl);
    task_arb_reord_clock_gate_control_clk_gate_cntrl->timer_val = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CLOCK_GATE_CONTROL_CLK_GATE_CNTRL, TIMER_VAL, reg_task_arb_reord_clock_gate_control_clk_gate_cntrl);
    task_arb_reord_clock_gate_control_clk_gate_cntrl->keep_alive_en = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CLOCK_GATE_CONTROL_CLK_GATE_CNTRL, KEEP_ALIVE_EN, reg_task_arb_reord_clock_gate_control_clk_gate_cntrl);
    task_arb_reord_clock_gate_control_clk_gate_cntrl->keep_alive_intrvl = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CLOCK_GATE_CONTROL_CLK_GATE_CNTRL, KEEP_ALIVE_INTRVL, reg_task_arb_reord_clock_gate_control_clk_gate_cntrl);
    task_arb_reord_clock_gate_control_clk_gate_cntrl->keep_alive_cyc = RU_FIELD_GET(dsptchr_cmn_id, DSPTCHR_CMN, TASK_ARB_REORD_CLOCK_GATE_CONTROL_CLK_GATE_CNTRL, KEEP_ALIVE_CYC, reg_task_arb_reord_clock_gate_control_clk_gate_cntrl);

    return BDMF_ERR_OK;
}

#ifdef USE_BDMF_SHELL

typedef enum
{
    bdmf_address_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add,
    bdmf_address_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof,
    bdmf_address_task_arb_reord_task_arb_queue_mapping_rg_prof_sel,
    bdmf_address_task_arb_reord_task_arb_bb_cfg_bb_1_cfg,
    bdmf_address_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_rt,
    bdmf_address_task_arb_reord_task_arb_bb_cfg_bb_2_cfg,
    bdmf_address_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_rt,
    bdmf_address_task_arb_reord_task_arb_load_balancing_lb_cfg,
    bdmf_address_task_arb_reord_task_arb_load_balancing_rg_avlabl_tsk,
    bdmf_address_task_arb_reord_task_arb_load_balancing_free_task,
    bdmf_address_task_arb_reord_task_arb_load_balancing_task_en_dis,
    bdmf_address_task_arb_reord_task_arb_mask_msk_tsk_1023_0,
    bdmf_address_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0,
    bdmf_address_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1,
    bdmf_address_task_arb_reord_reord_chn_cfg_chn_mode,
    bdmf_address_task_arb_reord_reord_cfg_reord_cfg,
    bdmf_address_task_arb_reord_reord_bb_cfg_bb_1_cfg,
    bdmf_address_task_arb_reord_reord_bb_cfg_bb_1_cfg_rt,
    bdmf_address_task_arb_reord_reord_bb_cfg_bb_2_cfg,
    bdmf_address_task_arb_reord_reord_bb_cfg_bb_2_cfg_rt,
    bdmf_address_task_arb_reord_reord_dwrr_cfg_disp_byte_wght,
    bdmf_address_task_arb_reord_cmn_intr_ctrl_isr,
    bdmf_address_task_arb_reord_cmn_intr_ctrl_ism,
    bdmf_address_task_arb_reord_cmn_intr_ctrl_ier,
    bdmf_address_task_arb_reord_cmn_intr_ctrl_itr,
    bdmf_address_task_arb_reord_reord_status_qm_crdt_cntr_sts,
    bdmf_address_task_arb_reord_reord_status_fifo_full_sts,
    bdmf_address_task_arb_reord_reord_status_fifo_almost_full_sts,
    bdmf_address_task_arb_reord_reord_status_fifo_empty_sts,
    bdmf_address_task_arb_reord_reord_status_pd_fifo_used_words_01,
    bdmf_address_task_arb_reord_reord_status_pd_fifo_used_words_23,
    bdmf_address_task_arb_reord_reord_status_task_arb_disp0_rg03_req_cntr,
    bdmf_address_task_arb_reord_reord_status_task_arb_disp0_rg47_req_cntr,
    bdmf_address_task_arb_reord_reord_status_task_arb_disp04_pipe_stg1,
    bdmf_address_task_arb_reord_reord_status_task_arb_disp04_pipe_stg2,
    bdmf_address_task_arb_reord_reord_status_task_arb_fifos_used_words,
    bdmf_address_task_arb_reord_reord_status_ccc_mod_sts,
    bdmf_address_task_arb_reord_clock_gate_control_clk_gate_cntrl,
}
bdmf_address;

static int ag_drv_dsptchr_cmn_cli_set(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t ag_err;

    switch (parm[0].value.unumber)
    {
    case cli_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add:
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case cli_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof:
    {
        dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof task_arb_reord_task_arb_queue_mapping_pd_rnr_prof = { .rnr_prof_0_1 = parm[3].value.unumber, .rnr_prof_0_2 = parm[4].value.unumber, .rnr_prof_1_1 = parm[5].value.unumber, .rnr_prof_1_2 = parm[6].value.unumber, .rnr_prof_2_1 = parm[7].value.unumber, .rnr_prof_2_2 = parm[8].value.unumber, .rnr_prof_3_1 = parm[9].value.unumber, .rnr_prof_3_2 = parm[10].value.unumber};
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_set(parm[1].value.unumber, parm[2].value.unumber, &task_arb_reord_task_arb_queue_mapping_pd_rnr_prof);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_rg_prof_sel:
    {
        dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_rg_prof_sel task_arb_reord_task_arb_queue_mapping_rg_prof_sel = { .rnr_g_sel0 = parm[2].value.unumber, .rnr_g_sel1 = parm[3].value.unumber, .rnr_g_sel2 = parm[4].value.unumber, .rnr_g_sel3 = parm[5].value.unumber, .rnr_g_sel4 = parm[6].value.unumber, .rnr_g_sel5 = parm[7].value.unumber, .rnr_g_sel6 = parm[8].value.unumber, .rnr_g_sel7 = parm[9].value.unumber};
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_rg_prof_sel_set(parm[1].value.unumber, &task_arb_reord_task_arb_queue_mapping_rg_prof_sel);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_1_cfg:
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case cli_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_rt:
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_rt_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_2_cfg:
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case cli_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_rt:
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_rt_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_lb_cfg:
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_lb_cfg_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_free_task:
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_free_task_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case cli_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_task_en_dis:
    {
        dsptchr_cmn_task_arb_reord_task_arb_load_balancing_task_en_dis task_arb_reord_task_arb_load_balancing_task_en_dis = { .tsk = parm[2].value.unumber, .rnr = parm[3].value.unumber, .en_dis = parm[4].value.unumber, .rnr_all = parm[5].value.unumber, .vld = parm[6].value.unumber, .done = parm[7].value.unumber};
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_task_en_dis_set(parm[1].value.unumber, &task_arb_reord_task_arb_load_balancing_task_en_dis);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_task_arb_mask_msk_tsk_1023_0:
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_mask_msk_tsk_1023_0_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0:
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber, parm[5].value.unumber);
        break;
    case cli_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1:
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber, parm[5].value.unumber);
        break;
    case cli_dsptchr_cmn_task_arb_reord_reord_chn_cfg_chn_mode:
    {
        dsptchr_cmn_task_arb_reord_reord_chn_cfg_chn_mode task_arb_reord_reord_chn_cfg_chn_mode = { .chn0_cfg = parm[2].value.unumber, .chn1_cfg = parm[3].value.unumber, .chn2_cfg = parm[4].value.unumber, .chn3_cfg = parm[5].value.unumber, .chn4_cfg = parm[6].value.unumber, .chn5_cfg = parm[7].value.unumber, .chn6_cfg = parm[8].value.unumber, .chn7_cfg = parm[9].value.unumber, .chn8_cfg = parm[10].value.unumber, .chn9_cfg = parm[11].value.unumber, .chn_crdt_init = parm[12].value.unumber, .chn_crdt_init_val = parm[13].value.unumber};
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_chn_cfg_chn_mode_set(parm[1].value.unumber, &task_arb_reord_reord_chn_cfg_chn_mode);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_reord_cfg_reord_cfg:
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_cfg_reord_cfg_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_1_cfg:
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_1_cfg_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case cli_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_1_cfg_rt:
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_1_cfg_rt_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_2_cfg:
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_2_cfg_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case cli_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_2_cfg_rt:
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_2_cfg_rt_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_dsptchr_cmn_task_arb_reord_reord_dwrr_cfg_disp_byte_wght:
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_dwrr_cfg_disp_byte_wght_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_isr:
    {
        dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_isr task_arb_reord_cmn_intr_ctrl_isr = { .disp01_ch0_to = parm[2].value.unumber, .disp01_ch1_to = parm[3].value.unumber, .disp23_ch0_to = parm[4].value.unumber, .disp23_ch1_to = parm[5].value.unumber, .disp56_ch0_to = parm[6].value.unumber, .disp56_ch1_to = parm[7].value.unumber, .disp78_ch0_to = parm[8].value.unumber, .disp78_ch1_to = parm[9].value.unumber};
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_isr_set(parm[1].value.unumber, &task_arb_reord_cmn_intr_ctrl_isr);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_ier:
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_ier_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_itr:
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_itr_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_dsptchr_cmn_task_arb_reord_clock_gate_control_clk_gate_cntrl:
    {
        dsptchr_cmn_task_arb_reord_clock_gate_control_clk_gate_cntrl task_arb_reord_clock_gate_control_clk_gate_cntrl = { .bypass_clk_gate = parm[2].value.unumber, .timer_val = parm[3].value.unumber, .keep_alive_en = parm[4].value.unumber, .keep_alive_intrvl = parm[5].value.unumber, .keep_alive_cyc = parm[6].value.unumber};
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_clock_gate_control_clk_gate_cntrl_set(parm[1].value.unumber, &task_arb_reord_clock_gate_control_clk_gate_cntrl);
        break;
    }
    default:
        ag_err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return ag_err;
}

int bcm_dsptchr_cmn_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t ag_err;

    switch (parm[0].value.unumber)
    {
    case cli_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add:
    {
        uint16_t base_add;
        uint16_t offset_add;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add_get(parm[1].value.unumber, parm[2].value.unumber, &base_add, &offset_add);
        bdmf_session_print(session, "base_add = %u = 0x%x\n", base_add, base_add);
        bdmf_session_print(session, "offset_add = %u = 0x%x\n", offset_add, offset_add);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof:
    {
        dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof task_arb_reord_task_arb_queue_mapping_pd_rnr_prof;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_get(parm[1].value.unumber, parm[2].value.unumber, &task_arb_reord_task_arb_queue_mapping_pd_rnr_prof);
        bdmf_session_print(session, "rnr_prof_0_1 = %u = 0x%x\n", task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_0_1, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_0_1);
        bdmf_session_print(session, "rnr_prof_0_2 = %u = 0x%x\n", task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_0_2, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_0_2);
        bdmf_session_print(session, "rnr_prof_1_1 = %u = 0x%x\n", task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_1_1, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_1_1);
        bdmf_session_print(session, "rnr_prof_1_2 = %u = 0x%x\n", task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_1_2, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_1_2);
        bdmf_session_print(session, "rnr_prof_2_1 = %u = 0x%x\n", task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_2_1, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_2_1);
        bdmf_session_print(session, "rnr_prof_2_2 = %u = 0x%x\n", task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_2_2, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_2_2);
        bdmf_session_print(session, "rnr_prof_3_1 = %u = 0x%x\n", task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_3_1, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_3_1);
        bdmf_session_print(session, "rnr_prof_3_2 = %u = 0x%x\n", task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_3_2, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_3_2);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_rg_prof_sel:
    {
        dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_rg_prof_sel task_arb_reord_task_arb_queue_mapping_rg_prof_sel;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_rg_prof_sel_get(parm[1].value.unumber, &task_arb_reord_task_arb_queue_mapping_rg_prof_sel);
        bdmf_session_print(session, "rnr_g_sel0 = %u = 0x%x\n", task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel0, task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel0);
        bdmf_session_print(session, "rnr_g_sel1 = %u = 0x%x\n", task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel1, task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel1);
        bdmf_session_print(session, "rnr_g_sel2 = %u = 0x%x\n", task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel2, task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel2);
        bdmf_session_print(session, "rnr_g_sel3 = %u = 0x%x\n", task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel3, task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel3);
        bdmf_session_print(session, "rnr_g_sel4 = %u = 0x%x\n", task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel4, task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel4);
        bdmf_session_print(session, "rnr_g_sel5 = %u = 0x%x\n", task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel5, task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel5);
        bdmf_session_print(session, "rnr_g_sel6 = %u = 0x%x\n", task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel6, task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel6);
        bdmf_session_print(session, "rnr_g_sel7 = %u = 0x%x\n", task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel7, task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel7);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_1_cfg:
    {
        uint16_t src_id;
        uint16_t dst_id_ovride;
        bdmf_boolean ovride_en;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_get(parm[1].value.unumber, &src_id, &dst_id_ovride, &ovride_en);
        bdmf_session_print(session, "src_id = %u = 0x%x\n", src_id, src_id);
        bdmf_session_print(session, "dst_id_ovride = %u = 0x%x\n", dst_id_ovride, dst_id_ovride);
        bdmf_session_print(session, "ovride_en = %u = 0x%x\n", ovride_en, ovride_en);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_rt:
    {
        uint32_t route_override;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_rt_get(parm[1].value.unumber, &route_override);
        bdmf_session_print(session, "route_override = %u = 0x%x\n", route_override, route_override);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_2_cfg:
    {
        uint16_t src_id;
        uint16_t dst_id_ovride;
        bdmf_boolean ovride_en;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_get(parm[1].value.unumber, &src_id, &dst_id_ovride, &ovride_en);
        bdmf_session_print(session, "src_id = %u = 0x%x\n", src_id, src_id);
        bdmf_session_print(session, "dst_id_ovride = %u = 0x%x\n", dst_id_ovride, dst_id_ovride);
        bdmf_session_print(session, "ovride_en = %u = 0x%x\n", ovride_en, ovride_en);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_rt:
    {
        uint32_t route_override;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_rt_get(parm[1].value.unumber, &route_override);
        bdmf_session_print(session, "route_override = %u = 0x%x\n", route_override, route_override);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_lb_cfg:
    {
        bdmf_boolean lb_mode;
        uint8_t sp_thrshld;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_lb_cfg_get(parm[1].value.unumber, &lb_mode, &sp_thrshld);
        bdmf_session_print(session, "lb_mode = %u = 0x%x\n", lb_mode, lb_mode);
        bdmf_session_print(session, "sp_thrshld = %u = 0x%x\n", sp_thrshld, sp_thrshld);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_rg_avlabl_tsk:
    {
        uint16_t tsk_cnt_rg_0;
        uint16_t tsk_cnt_rg_1;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_rg_avlabl_tsk_get(parm[1].value.unumber, parm[2].value.unumber, &tsk_cnt_rg_0, &tsk_cnt_rg_1);
        bdmf_session_print(session, "tsk_cnt_rg_0 = %u = 0x%x\n", tsk_cnt_rg_0, tsk_cnt_rg_0);
        bdmf_session_print(session, "tsk_cnt_rg_1 = %u = 0x%x\n", tsk_cnt_rg_1, tsk_cnt_rg_1);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_free_task:
    {
        uint16_t rnr0;
        uint16_t rnr1;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_free_task_get(parm[1].value.unumber, parm[2].value.unumber, &rnr0, &rnr1);
        bdmf_session_print(session, "rnr0 = %u = 0x%x\n", rnr0, rnr0);
        bdmf_session_print(session, "rnr1 = %u = 0x%x\n", rnr1, rnr1);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_task_en_dis:
    {
        dsptchr_cmn_task_arb_reord_task_arb_load_balancing_task_en_dis task_arb_reord_task_arb_load_balancing_task_en_dis;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_task_en_dis_get(parm[1].value.unumber, &task_arb_reord_task_arb_load_balancing_task_en_dis);
        bdmf_session_print(session, "tsk = %u = 0x%x\n", task_arb_reord_task_arb_load_balancing_task_en_dis.tsk, task_arb_reord_task_arb_load_balancing_task_en_dis.tsk);
        bdmf_session_print(session, "rnr = %u = 0x%x\n", task_arb_reord_task_arb_load_balancing_task_en_dis.rnr, task_arb_reord_task_arb_load_balancing_task_en_dis.rnr);
        bdmf_session_print(session, "en_dis = %u = 0x%x\n", task_arb_reord_task_arb_load_balancing_task_en_dis.en_dis, task_arb_reord_task_arb_load_balancing_task_en_dis.en_dis);
        bdmf_session_print(session, "rnr_all = %u = 0x%x\n", task_arb_reord_task_arb_load_balancing_task_en_dis.rnr_all, task_arb_reord_task_arb_load_balancing_task_en_dis.rnr_all);
        bdmf_session_print(session, "vld = %u = 0x%x\n", task_arb_reord_task_arb_load_balancing_task_en_dis.vld, task_arb_reord_task_arb_load_balancing_task_en_dis.vld);
        bdmf_session_print(session, "done = %u = 0x%x\n", task_arb_reord_task_arb_load_balancing_task_en_dis.done, task_arb_reord_task_arb_load_balancing_task_en_dis.done);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_task_arb_mask_msk_tsk_1023_0:
    {
        uint32_t mask;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_mask_msk_tsk_1023_0_get(parm[1].value.unumber, parm[2].value.unumber, &mask);
        bdmf_session_print(session, "mask = %u = 0x%x\n", mask, mask);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0:
    {
        uint16_t tsk_msk;
        uint8_t rnr;
        bdmf_boolean rnr_en;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0_get(parm[1].value.unumber, parm[2].value.unumber, &tsk_msk, &rnr, &rnr_en);
        bdmf_session_print(session, "tsk_msk = %u = 0x%x\n", tsk_msk, tsk_msk);
        bdmf_session_print(session, "rnr = %u = 0x%x\n", rnr, rnr);
        bdmf_session_print(session, "rnr_en = %u = 0x%x\n", rnr_en, rnr_en);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1:
    {
        uint16_t tsk_msk;
        uint8_t rnr;
        bdmf_boolean rnr_en;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1_get(parm[1].value.unumber, parm[2].value.unumber, &tsk_msk, &rnr, &rnr_en);
        bdmf_session_print(session, "tsk_msk = %u = 0x%x\n", tsk_msk, tsk_msk);
        bdmf_session_print(session, "rnr = %u = 0x%x\n", rnr, rnr);
        bdmf_session_print(session, "rnr_en = %u = 0x%x\n", rnr_en, rnr_en);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_reord_chn_cfg_chn_mode:
    {
        dsptchr_cmn_task_arb_reord_reord_chn_cfg_chn_mode task_arb_reord_reord_chn_cfg_chn_mode;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_chn_cfg_chn_mode_get(parm[1].value.unumber, &task_arb_reord_reord_chn_cfg_chn_mode);
        bdmf_session_print(session, "chn0_cfg = %u = 0x%x\n", task_arb_reord_reord_chn_cfg_chn_mode.chn0_cfg, task_arb_reord_reord_chn_cfg_chn_mode.chn0_cfg);
        bdmf_session_print(session, "chn1_cfg = %u = 0x%x\n", task_arb_reord_reord_chn_cfg_chn_mode.chn1_cfg, task_arb_reord_reord_chn_cfg_chn_mode.chn1_cfg);
        bdmf_session_print(session, "chn2_cfg = %u = 0x%x\n", task_arb_reord_reord_chn_cfg_chn_mode.chn2_cfg, task_arb_reord_reord_chn_cfg_chn_mode.chn2_cfg);
        bdmf_session_print(session, "chn3_cfg = %u = 0x%x\n", task_arb_reord_reord_chn_cfg_chn_mode.chn3_cfg, task_arb_reord_reord_chn_cfg_chn_mode.chn3_cfg);
        bdmf_session_print(session, "chn4_cfg = %u = 0x%x\n", task_arb_reord_reord_chn_cfg_chn_mode.chn4_cfg, task_arb_reord_reord_chn_cfg_chn_mode.chn4_cfg);
        bdmf_session_print(session, "chn5_cfg = %u = 0x%x\n", task_arb_reord_reord_chn_cfg_chn_mode.chn5_cfg, task_arb_reord_reord_chn_cfg_chn_mode.chn5_cfg);
        bdmf_session_print(session, "chn6_cfg = %u = 0x%x\n", task_arb_reord_reord_chn_cfg_chn_mode.chn6_cfg, task_arb_reord_reord_chn_cfg_chn_mode.chn6_cfg);
        bdmf_session_print(session, "chn7_cfg = %u = 0x%x\n", task_arb_reord_reord_chn_cfg_chn_mode.chn7_cfg, task_arb_reord_reord_chn_cfg_chn_mode.chn7_cfg);
        bdmf_session_print(session, "chn8_cfg = %u = 0x%x\n", task_arb_reord_reord_chn_cfg_chn_mode.chn8_cfg, task_arb_reord_reord_chn_cfg_chn_mode.chn8_cfg);
        bdmf_session_print(session, "chn9_cfg = %u = 0x%x\n", task_arb_reord_reord_chn_cfg_chn_mode.chn9_cfg, task_arb_reord_reord_chn_cfg_chn_mode.chn9_cfg);
        bdmf_session_print(session, "chn_crdt_init = %u = 0x%x\n", task_arb_reord_reord_chn_cfg_chn_mode.chn_crdt_init, task_arb_reord_reord_chn_cfg_chn_mode.chn_crdt_init);
        bdmf_session_print(session, "chn_crdt_init_val = %u = 0x%x\n", task_arb_reord_reord_chn_cfg_chn_mode.chn_crdt_init_val, task_arb_reord_reord_chn_cfg_chn_mode.chn_crdt_init_val);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_reord_cfg_reord_cfg:
    {
        bdmf_boolean dsp_half;
        uint8_t timer_thr;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_cfg_reord_cfg_get(parm[1].value.unumber, &dsp_half, &timer_thr);
        bdmf_session_print(session, "dsp_half = %u = 0x%x\n", dsp_half, dsp_half);
        bdmf_session_print(session, "timer_thr = %u = 0x%x\n", timer_thr, timer_thr);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_1_cfg:
    {
        uint16_t src_id;
        uint16_t dst_id_ovride;
        bdmf_boolean ovride_en;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_1_cfg_get(parm[1].value.unumber, &src_id, &dst_id_ovride, &ovride_en);
        bdmf_session_print(session, "src_id = %u = 0x%x\n", src_id, src_id);
        bdmf_session_print(session, "dst_id_ovride = %u = 0x%x\n", dst_id_ovride, dst_id_ovride);
        bdmf_session_print(session, "ovride_en = %u = 0x%x\n", ovride_en, ovride_en);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_1_cfg_rt:
    {
        uint32_t route_override;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_1_cfg_rt_get(parm[1].value.unumber, &route_override);
        bdmf_session_print(session, "route_override = %u = 0x%x\n", route_override, route_override);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_2_cfg:
    {
        uint16_t src_id;
        uint16_t dst_id_ovride;
        bdmf_boolean ovride_en;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_2_cfg_get(parm[1].value.unumber, &src_id, &dst_id_ovride, &ovride_en);
        bdmf_session_print(session, "src_id = %u = 0x%x\n", src_id, src_id);
        bdmf_session_print(session, "dst_id_ovride = %u = 0x%x\n", dst_id_ovride, dst_id_ovride);
        bdmf_session_print(session, "ovride_en = %u = 0x%x\n", ovride_en, ovride_en);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_2_cfg_rt:
    {
        uint32_t route_override;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_2_cfg_rt_get(parm[1].value.unumber, &route_override);
        bdmf_session_print(session, "route_override = %u = 0x%x\n", route_override, route_override);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_reord_dwrr_cfg_disp_byte_wght:
    {
        uint16_t chn0_byte_wght;
        uint16_t chn1_byte_wght;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_dwrr_cfg_disp_byte_wght_get(parm[1].value.unumber, &chn0_byte_wght, &chn1_byte_wght);
        bdmf_session_print(session, "chn0_byte_wght = %u = 0x%x\n", chn0_byte_wght, chn0_byte_wght);
        bdmf_session_print(session, "chn1_byte_wght = %u = 0x%x\n", chn1_byte_wght, chn1_byte_wght);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_isr:
    {
        dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_isr task_arb_reord_cmn_intr_ctrl_isr;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_isr_get(parm[1].value.unumber, &task_arb_reord_cmn_intr_ctrl_isr);
        bdmf_session_print(session, "disp01_ch0_to = %u = 0x%x\n", task_arb_reord_cmn_intr_ctrl_isr.disp01_ch0_to, task_arb_reord_cmn_intr_ctrl_isr.disp01_ch0_to);
        bdmf_session_print(session, "disp01_ch1_to = %u = 0x%x\n", task_arb_reord_cmn_intr_ctrl_isr.disp01_ch1_to, task_arb_reord_cmn_intr_ctrl_isr.disp01_ch1_to);
        bdmf_session_print(session, "disp23_ch0_to = %u = 0x%x\n", task_arb_reord_cmn_intr_ctrl_isr.disp23_ch0_to, task_arb_reord_cmn_intr_ctrl_isr.disp23_ch0_to);
        bdmf_session_print(session, "disp23_ch1_to = %u = 0x%x\n", task_arb_reord_cmn_intr_ctrl_isr.disp23_ch1_to, task_arb_reord_cmn_intr_ctrl_isr.disp23_ch1_to);
        bdmf_session_print(session, "disp56_ch0_to = %u = 0x%x\n", task_arb_reord_cmn_intr_ctrl_isr.disp56_ch0_to, task_arb_reord_cmn_intr_ctrl_isr.disp56_ch0_to);
        bdmf_session_print(session, "disp56_ch1_to = %u = 0x%x\n", task_arb_reord_cmn_intr_ctrl_isr.disp56_ch1_to, task_arb_reord_cmn_intr_ctrl_isr.disp56_ch1_to);
        bdmf_session_print(session, "disp78_ch0_to = %u = 0x%x\n", task_arb_reord_cmn_intr_ctrl_isr.disp78_ch0_to, task_arb_reord_cmn_intr_ctrl_isr.disp78_ch0_to);
        bdmf_session_print(session, "disp78_ch1_to = %u = 0x%x\n", task_arb_reord_cmn_intr_ctrl_isr.disp78_ch1_to, task_arb_reord_cmn_intr_ctrl_isr.disp78_ch1_to);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_ism:
    {
        uint32_t ism;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_ism_get(parm[1].value.unumber, &ism);
        bdmf_session_print(session, "ism = %u = 0x%x\n", ism, ism);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_ier:
    {
        uint32_t iem;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_ier_get(parm[1].value.unumber, &iem);
        bdmf_session_print(session, "iem = %u = 0x%x\n", iem, iem);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_itr:
    {
        uint32_t ist;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_itr_get(parm[1].value.unumber, &ist);
        bdmf_session_print(session, "ist = %u = 0x%x\n", ist, ist);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_reord_status_qm_crdt_cntr_sts:
    {
        uint8_t qm_crdt_cntr_sts;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_status_qm_crdt_cntr_sts_get(parm[1].value.unumber, &qm_crdt_cntr_sts);
        bdmf_session_print(session, "qm_crdt_cntr_sts = %u = 0x%x\n", qm_crdt_cntr_sts, qm_crdt_cntr_sts);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_reord_status_fifo_full_sts:
    {
        uint32_t reord_full;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_status_fifo_full_sts_get(parm[1].value.unumber, &reord_full);
        bdmf_session_print(session, "reord_full = %u = 0x%x\n", reord_full, reord_full);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_reord_status_fifo_almost_full_sts:
    {
        uint32_t reord_full;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_status_fifo_almost_full_sts_get(parm[1].value.unumber, &reord_full);
        bdmf_session_print(session, "reord_full = %u = 0x%x\n", reord_full, reord_full);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_reord_status_fifo_empty_sts:
    {
        uint32_t reord_empty;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_status_fifo_empty_sts_get(parm[1].value.unumber, &reord_empty);
        bdmf_session_print(session, "reord_empty = %u = 0x%x\n", reord_empty, reord_empty);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_reord_status_pd_fifo_used_words_01:
    {
        uint8_t disp0_chn0_uw;
        uint8_t disp0_chn1_uw;
        uint8_t disp1_chn0_uw;
        uint8_t disp1_chn1_uw;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_status_pd_fifo_used_words_01_get(parm[1].value.unumber, &disp0_chn0_uw, &disp0_chn1_uw, &disp1_chn0_uw, &disp1_chn1_uw);
        bdmf_session_print(session, "disp0_chn0_uw = %u = 0x%x\n", disp0_chn0_uw, disp0_chn0_uw);
        bdmf_session_print(session, "disp0_chn1_uw = %u = 0x%x\n", disp0_chn1_uw, disp0_chn1_uw);
        bdmf_session_print(session, "disp1_chn0_uw = %u = 0x%x\n", disp1_chn0_uw, disp1_chn0_uw);
        bdmf_session_print(session, "disp1_chn1_uw = %u = 0x%x\n", disp1_chn1_uw, disp1_chn1_uw);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_reord_status_pd_fifo_used_words_23:
    {
        uint8_t disp2_chn0_uw;
        uint8_t disp2_chn1_uw;
        uint8_t disp3_chn0_uw;
        uint8_t disp3_chn1_uw;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_status_pd_fifo_used_words_23_get(parm[1].value.unumber, &disp2_chn0_uw, &disp2_chn1_uw, &disp3_chn0_uw, &disp3_chn1_uw);
        bdmf_session_print(session, "disp2_chn0_uw = %u = 0x%x\n", disp2_chn0_uw, disp2_chn0_uw);
        bdmf_session_print(session, "disp2_chn1_uw = %u = 0x%x\n", disp2_chn1_uw, disp2_chn1_uw);
        bdmf_session_print(session, "disp3_chn0_uw = %u = 0x%x\n", disp3_chn0_uw, disp3_chn0_uw);
        bdmf_session_print(session, "disp3_chn1_uw = %u = 0x%x\n", disp3_chn1_uw, disp3_chn1_uw);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_reord_status_task_arb_disp0_rg03_req_cntr:
    {
        uint8_t rg0;
        uint8_t rg1;
        uint8_t rg2;
        uint8_t rg3;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_status_task_arb_disp0_rg03_req_cntr_get(parm[1].value.unumber, &rg0, &rg1, &rg2, &rg3);
        bdmf_session_print(session, "rg0 = %u = 0x%x\n", rg0, rg0);
        bdmf_session_print(session, "rg1 = %u = 0x%x\n", rg1, rg1);
        bdmf_session_print(session, "rg2 = %u = 0x%x\n", rg2, rg2);
        bdmf_session_print(session, "rg3 = %u = 0x%x\n", rg3, rg3);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_reord_status_task_arb_disp0_rg47_req_cntr:
    {
        uint8_t rg0;
        uint8_t rg1;
        uint8_t rg2;
        uint8_t rg3;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_status_task_arb_disp0_rg47_req_cntr_get(parm[1].value.unumber, &rg0, &rg1, &rg2, &rg3);
        bdmf_session_print(session, "rg0 = %u = 0x%x\n", rg0, rg0);
        bdmf_session_print(session, "rg1 = %u = 0x%x\n", rg1, rg1);
        bdmf_session_print(session, "rg2 = %u = 0x%x\n", rg2, rg2);
        bdmf_session_print(session, "rg3 = %u = 0x%x\n", rg3, rg3);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_reord_status_task_arb_disp04_pipe_stg1:
    {
        dsptchr_cmn_task_arb_reord_reord_status_task_arb_disp04_pipe_stg1 task_arb_reord_reord_status_task_arb_disp04_pipe_stg1;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_status_task_arb_disp04_pipe_stg1_get(parm[1].value.unumber, &task_arb_reord_reord_status_task_arb_disp04_pipe_stg1);
        bdmf_session_print(session, "stg1_disp = %u = 0x%x\n", task_arb_reord_reord_status_task_arb_disp04_pipe_stg1.stg1_disp, task_arb_reord_reord_status_task_arb_disp04_pipe_stg1.stg1_disp);
        bdmf_session_print(session, "stg1_rg = %u = 0x%x\n", task_arb_reord_reord_status_task_arb_disp04_pipe_stg1.stg1_rg, task_arb_reord_reord_status_task_arb_disp04_pipe_stg1.stg1_rg);
        bdmf_session_print(session, "stg1_vld = %u = 0x%x\n", task_arb_reord_reord_status_task_arb_disp04_pipe_stg1.stg1_vld, task_arb_reord_reord_status_task_arb_disp04_pipe_stg1.stg1_vld);
        bdmf_session_print(session, "stg2_disp = %u = 0x%x\n", task_arb_reord_reord_status_task_arb_disp04_pipe_stg1.stg2_disp, task_arb_reord_reord_status_task_arb_disp04_pipe_stg1.stg2_disp);
        bdmf_session_print(session, "stg2_rg = %u = 0x%x\n", task_arb_reord_reord_status_task_arb_disp04_pipe_stg1.stg2_rg, task_arb_reord_reord_status_task_arb_disp04_pipe_stg1.stg2_rg);
        bdmf_session_print(session, "stg2_vld = %u = 0x%x\n", task_arb_reord_reord_status_task_arb_disp04_pipe_stg1.stg2_vld, task_arb_reord_reord_status_task_arb_disp04_pipe_stg1.stg2_vld);
        bdmf_session_print(session, "stg3_disp = %u = 0x%x\n", task_arb_reord_reord_status_task_arb_disp04_pipe_stg1.stg3_disp, task_arb_reord_reord_status_task_arb_disp04_pipe_stg1.stg3_disp);
        bdmf_session_print(session, "stg3_rg = %u = 0x%x\n", task_arb_reord_reord_status_task_arb_disp04_pipe_stg1.stg3_rg, task_arb_reord_reord_status_task_arb_disp04_pipe_stg1.stg3_rg);
        bdmf_session_print(session, "stg3_vld = %u = 0x%x\n", task_arb_reord_reord_status_task_arb_disp04_pipe_stg1.stg3_vld, task_arb_reord_reord_status_task_arb_disp04_pipe_stg1.stg3_vld);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_reord_status_task_arb_disp04_pipe_stg2:
    {
        dsptchr_cmn_task_arb_reord_reord_status_task_arb_disp04_pipe_stg2 task_arb_reord_reord_status_task_arb_disp04_pipe_stg2;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_status_task_arb_disp04_pipe_stg2_get(parm[1].value.unumber, &task_arb_reord_reord_status_task_arb_disp04_pipe_stg2);
        bdmf_session_print(session, "stg5_disp = %u = 0x%x\n", task_arb_reord_reord_status_task_arb_disp04_pipe_stg2.stg5_disp, task_arb_reord_reord_status_task_arb_disp04_pipe_stg2.stg5_disp);
        bdmf_session_print(session, "stg5_rg = %u = 0x%x\n", task_arb_reord_reord_status_task_arb_disp04_pipe_stg2.stg5_rg, task_arb_reord_reord_status_task_arb_disp04_pipe_stg2.stg5_rg);
        bdmf_session_print(session, "stg5_vld = %u = 0x%x\n", task_arb_reord_reord_status_task_arb_disp04_pipe_stg2.stg5_vld, task_arb_reord_reord_status_task_arb_disp04_pipe_stg2.stg5_vld);
        bdmf_session_print(session, "capt_task = %u = 0x%x\n", task_arb_reord_reord_status_task_arb_disp04_pipe_stg2.capt_task, task_arb_reord_reord_status_task_arb_disp04_pipe_stg2.capt_task);
        bdmf_session_print(session, "capt_task_vld = %u = 0x%x\n", task_arb_reord_reord_status_task_arb_disp04_pipe_stg2.capt_task_vld, task_arb_reord_reord_status_task_arb_disp04_pipe_stg2.capt_task_vld);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_reord_status_task_arb_fifos_used_words:
    {
        uint8_t disp04_fifo_used_words;
        uint8_t disp59_fifo_used_words;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_status_task_arb_fifos_used_words_get(parm[1].value.unumber, &disp04_fifo_used_words, &disp59_fifo_used_words);
        bdmf_session_print(session, "disp04_fifo_used_words = %u = 0x%x\n", disp04_fifo_used_words, disp04_fifo_used_words);
        bdmf_session_print(session, "disp59_fifo_used_words = %u = 0x%x\n", disp59_fifo_used_words, disp59_fifo_used_words);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_reord_status_ccc_mod_sts:
    {
        uint16_t ccc_disp_stat;
        uint16_t ccc_disp_stat_sticky;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_status_ccc_mod_sts_get(parm[1].value.unumber, &ccc_disp_stat, &ccc_disp_stat_sticky);
        bdmf_session_print(session, "ccc_disp_stat = %u = 0x%x\n", ccc_disp_stat, ccc_disp_stat);
        bdmf_session_print(session, "ccc_disp_stat_sticky = %u = 0x%x\n", ccc_disp_stat_sticky, ccc_disp_stat_sticky);
        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_clock_gate_control_clk_gate_cntrl:
    {
        dsptchr_cmn_task_arb_reord_clock_gate_control_clk_gate_cntrl task_arb_reord_clock_gate_control_clk_gate_cntrl;
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_clock_gate_control_clk_gate_cntrl_get(parm[1].value.unumber, &task_arb_reord_clock_gate_control_clk_gate_cntrl);
        bdmf_session_print(session, "bypass_clk_gate = %u = 0x%x\n", task_arb_reord_clock_gate_control_clk_gate_cntrl.bypass_clk_gate, task_arb_reord_clock_gate_control_clk_gate_cntrl.bypass_clk_gate);
        bdmf_session_print(session, "timer_val = %u = 0x%x\n", task_arb_reord_clock_gate_control_clk_gate_cntrl.timer_val, task_arb_reord_clock_gate_control_clk_gate_cntrl.timer_val);
        bdmf_session_print(session, "keep_alive_en = %u = 0x%x\n", task_arb_reord_clock_gate_control_clk_gate_cntrl.keep_alive_en, task_arb_reord_clock_gate_control_clk_gate_cntrl.keep_alive_en);
        bdmf_session_print(session, "keep_alive_intrvl = %u = 0x%x\n", task_arb_reord_clock_gate_control_clk_gate_cntrl.keep_alive_intrvl, task_arb_reord_clock_gate_control_clk_gate_cntrl.keep_alive_intrvl);
        bdmf_session_print(session, "keep_alive_cyc = %u = 0x%x\n", task_arb_reord_clock_gate_control_clk_gate_cntrl.keep_alive_cyc, task_arb_reord_clock_gate_control_clk_gate_cntrl.keep_alive_cyc);
        break;
    }
    default:
        ag_err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return ag_err;
}

#ifdef HAL_DRV_TEST_ENABLE
static int ag_drv_dsptchr_cmn_cli_test(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_test_method m = parm[0].value.unumber;
    uint8_t dsptchr_cmn_id = parm[1].value.unumber;
    bdmf_error_t ag_err = BDMF_ERR_OK;
    uint32_t test_success_cnt = 0;
    uint32_t test_failure_cnt = 0;

    {
        uint32_t idx = gtmv(m, 4);
        uint16_t base_add = gtmv(m, 16);
        uint16_t offset_add = gtmv(m, 16);
        bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add_set(%u %u %u %u)\n", dsptchr_cmn_id, idx,
            base_add, offset_add);
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add_set(dsptchr_cmn_id, idx, base_add, offset_add);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add_get(dsptchr_cmn_id, idx, &base_add, &offset_add);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add_get(%u %u %u %u)\n", dsptchr_cmn_id, idx,
                base_add, offset_add);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (base_add != gtmv(m, 16) || offset_add != gtmv(m, 16))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t idx = gtmv(m, 2);
        dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof task_arb_reord_task_arb_queue_mapping_pd_rnr_prof = {.rnr_prof_0_1 = gtmv(m, 4), .rnr_prof_0_2 = gtmv(m, 4), .rnr_prof_1_1 = gtmv(m, 4), .rnr_prof_1_2 = gtmv(m, 4), .rnr_prof_2_1 = gtmv(m, 4), .rnr_prof_2_2 = gtmv(m, 4), .rnr_prof_3_1 = gtmv(m, 4), .rnr_prof_3_2 = gtmv(m, 4)};
        bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_set(%u %u %u %u %u %u %u %u %u %u)\n", dsptchr_cmn_id, idx,
            task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_0_1, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_0_2, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_1_1, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_1_2, 
            task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_2_1, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_2_2, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_3_1, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_3_2);
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_set(dsptchr_cmn_id, idx, &task_arb_reord_task_arb_queue_mapping_pd_rnr_prof);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_get(dsptchr_cmn_id, idx, &task_arb_reord_task_arb_queue_mapping_pd_rnr_prof);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_get(%u %u %u %u %u %u %u %u %u %u)\n", dsptchr_cmn_id, idx,
                task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_0_1, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_0_2, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_1_1, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_1_2, 
                task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_2_1, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_2_2, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_3_1, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_3_2);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_0_1 != gtmv(m, 4) || task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_0_2 != gtmv(m, 4) || task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_1_1 != gtmv(m, 4) || task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_1_2 != gtmv(m, 4) || task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_2_1 != gtmv(m, 4) || task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_2_2 != gtmv(m, 4) || task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_3_1 != gtmv(m, 4) || task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_3_2 != gtmv(m, 4))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_rg_prof_sel task_arb_reord_task_arb_queue_mapping_rg_prof_sel = {.rnr_g_sel0 = gtmv(m, 1), .rnr_g_sel1 = gtmv(m, 1), .rnr_g_sel2 = gtmv(m, 1), .rnr_g_sel3 = gtmv(m, 1), .rnr_g_sel4 = gtmv(m, 1), .rnr_g_sel5 = gtmv(m, 1), .rnr_g_sel6 = gtmv(m, 1), .rnr_g_sel7 = gtmv(m, 1)};
        bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_rg_prof_sel_set(%u %u %u %u %u %u %u %u %u)\n", dsptchr_cmn_id,
            task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel0, task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel1, task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel2, task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel3, 
            task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel4, task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel5, task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel6, task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel7);
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_rg_prof_sel_set(dsptchr_cmn_id, &task_arb_reord_task_arb_queue_mapping_rg_prof_sel);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_rg_prof_sel_get(dsptchr_cmn_id, &task_arb_reord_task_arb_queue_mapping_rg_prof_sel);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_rg_prof_sel_get(%u %u %u %u %u %u %u %u %u)\n", dsptchr_cmn_id,
                task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel0, task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel1, task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel2, task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel3, 
                task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel4, task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel5, task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel6, task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel7);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel0 != gtmv(m, 1) || task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel1 != gtmv(m, 1) || task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel2 != gtmv(m, 1) || task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel3 != gtmv(m, 1) || task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel4 != gtmv(m, 1) || task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel5 != gtmv(m, 1) || task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel6 != gtmv(m, 1) || task_arb_reord_task_arb_queue_mapping_rg_prof_sel.rnr_g_sel7 != gtmv(m, 1))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint16_t src_id = gtmv(m, 9);
        uint16_t dst_id_ovride = gtmv(m, 9);
        bdmf_boolean ovride_en = gtmv(m, 1);
        bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_set(%u %u %u %u)\n", dsptchr_cmn_id,
            src_id, dst_id_ovride, ovride_en);
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_set(dsptchr_cmn_id, src_id, dst_id_ovride, ovride_en);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_get(dsptchr_cmn_id, &src_id, &dst_id_ovride, &ovride_en);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_get(%u %u %u %u)\n", dsptchr_cmn_id,
                src_id, dst_id_ovride, ovride_en);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (src_id != gtmv(m, 9) || dst_id_ovride != gtmv(m, 9) || ovride_en != gtmv(m, 1))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t route_override = gtmv(m, 25);
        bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_rt_set(%u %u)\n", dsptchr_cmn_id,
            route_override);
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_rt_set(dsptchr_cmn_id, route_override);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_rt_get(dsptchr_cmn_id, &route_override);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_rt_get(%u %u)\n", dsptchr_cmn_id,
                route_override);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (route_override != gtmv(m, 25))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint16_t src_id = gtmv(m, 9);
        uint16_t dst_id_ovride = gtmv(m, 9);
        bdmf_boolean ovride_en = gtmv(m, 1);
        bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_set(%u %u %u %u)\n", dsptchr_cmn_id,
            src_id, dst_id_ovride, ovride_en);
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_set(dsptchr_cmn_id, src_id, dst_id_ovride, ovride_en);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_get(dsptchr_cmn_id, &src_id, &dst_id_ovride, &ovride_en);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_get(%u %u %u %u)\n", dsptchr_cmn_id,
                src_id, dst_id_ovride, ovride_en);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (src_id != gtmv(m, 9) || dst_id_ovride != gtmv(m, 9) || ovride_en != gtmv(m, 1))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t route_override = gtmv(m, 25);
        bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_rt_set(%u %u)\n", dsptchr_cmn_id,
            route_override);
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_rt_set(dsptchr_cmn_id, route_override);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_rt_get(dsptchr_cmn_id, &route_override);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_rt_get(%u %u)\n", dsptchr_cmn_id,
                route_override);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (route_override != gtmv(m, 25))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        bdmf_boolean lb_mode = gtmv(m, 1);
        uint8_t sp_thrshld = gtmv(m, 5);
        bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_lb_cfg_set(%u %u %u)\n", dsptchr_cmn_id,
            lb_mode, sp_thrshld);
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_lb_cfg_set(dsptchr_cmn_id, lb_mode, sp_thrshld);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_lb_cfg_get(dsptchr_cmn_id, &lb_mode, &sp_thrshld);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_lb_cfg_get(%u %u %u)\n", dsptchr_cmn_id,
                lb_mode, sp_thrshld);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (lb_mode != gtmv(m, 1) || sp_thrshld != gtmv(m, 5))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t idx = gtmv(m, 1);
        uint16_t tsk_cnt_rg_0 = gtmv(m, 12);
        uint16_t tsk_cnt_rg_1 = gtmv(m, 12);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_rg_avlabl_tsk_get(dsptchr_cmn_id, idx, &tsk_cnt_rg_0, &tsk_cnt_rg_1);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_rg_avlabl_tsk_get(%u %u %u %u)\n", dsptchr_cmn_id, idx,
                tsk_cnt_rg_0, tsk_cnt_rg_1);
        }
    }

    {
        uint32_t idx = gtmv(m, 3);
        uint16_t rnr0 = gtmv(m, 16);
        uint16_t rnr1 = gtmv(m, 16);
        bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_free_task_set(%u %u %u %u)\n", dsptchr_cmn_id, idx,
            rnr0, rnr1);
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_free_task_set(dsptchr_cmn_id, idx, rnr0, rnr1);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_free_task_get(dsptchr_cmn_id, idx, &rnr0, &rnr1);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_free_task_get(%u %u %u %u)\n", dsptchr_cmn_id, idx,
                rnr0, rnr1);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (rnr0 != gtmv(m, 16) || rnr1 != gtmv(m, 16))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        dsptchr_cmn_task_arb_reord_task_arb_load_balancing_task_en_dis task_arb_reord_task_arb_load_balancing_task_en_dis = {.tsk = gtmv(m, 4), .rnr = gtmv(m, 6), .en_dis = gtmv(m, 1), .rnr_all = gtmv(m, 1), .vld = gtmv(m, 1), .done = gtmv(m, 1)};
        bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_task_en_dis_set(%u %u %u %u %u %u %u)\n", dsptchr_cmn_id,
            task_arb_reord_task_arb_load_balancing_task_en_dis.tsk, task_arb_reord_task_arb_load_balancing_task_en_dis.rnr, task_arb_reord_task_arb_load_balancing_task_en_dis.en_dis, task_arb_reord_task_arb_load_balancing_task_en_dis.rnr_all, 
            task_arb_reord_task_arb_load_balancing_task_en_dis.vld, task_arb_reord_task_arb_load_balancing_task_en_dis.done);
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_task_en_dis_set(dsptchr_cmn_id, &task_arb_reord_task_arb_load_balancing_task_en_dis);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_task_en_dis_get(dsptchr_cmn_id, &task_arb_reord_task_arb_load_balancing_task_en_dis);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_task_en_dis_get(%u %u %u %u %u %u %u)\n", dsptchr_cmn_id,
                task_arb_reord_task_arb_load_balancing_task_en_dis.tsk, task_arb_reord_task_arb_load_balancing_task_en_dis.rnr, task_arb_reord_task_arb_load_balancing_task_en_dis.en_dis, task_arb_reord_task_arb_load_balancing_task_en_dis.rnr_all, 
                task_arb_reord_task_arb_load_balancing_task_en_dis.vld, task_arb_reord_task_arb_load_balancing_task_en_dis.done);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (task_arb_reord_task_arb_load_balancing_task_en_dis.tsk != gtmv(m, 4) || task_arb_reord_task_arb_load_balancing_task_en_dis.rnr != gtmv(m, 6) || task_arb_reord_task_arb_load_balancing_task_en_dis.en_dis != gtmv(m, 1) || task_arb_reord_task_arb_load_balancing_task_en_dis.rnr_all != gtmv(m, 1) || task_arb_reord_task_arb_load_balancing_task_en_dis.vld != gtmv(m, 1) || task_arb_reord_task_arb_load_balancing_task_en_dis.done != gtmv(m, 1))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t idx = gtmv(m, 4);
        uint32_t mask = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_mask_msk_tsk_1023_0_set(%u %u %u)\n", dsptchr_cmn_id, idx,
            mask);
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_mask_msk_tsk_1023_0_set(dsptchr_cmn_id, idx, mask);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_mask_msk_tsk_1023_0_get(dsptchr_cmn_id, idx, &mask);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_mask_msk_tsk_1023_0_get(%u %u %u)\n", dsptchr_cmn_id, idx,
                mask);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (mask != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t idx = gtmv(m, 2);
        uint16_t tsk_msk = gtmv(m, 16);
        uint8_t rnr = gtmv(m, 6);
        bdmf_boolean rnr_en = gtmv(m, 1);
        bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0_set(%u %u %u %u %u)\n", dsptchr_cmn_id, idx,
            tsk_msk, rnr, rnr_en);
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0_set(dsptchr_cmn_id, idx, tsk_msk, rnr, rnr_en);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0_get(dsptchr_cmn_id, idx, &tsk_msk, &rnr, &rnr_en);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0_get(%u %u %u %u %u)\n", dsptchr_cmn_id, idx,
                tsk_msk, rnr, rnr_en);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (tsk_msk != gtmv(m, 16) || rnr != gtmv(m, 6) || rnr_en != gtmv(m, 1))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t idx = gtmv(m, 2);
        uint16_t tsk_msk = gtmv(m, 16);
        uint8_t rnr = gtmv(m, 6);
        bdmf_boolean rnr_en = gtmv(m, 1);
        bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1_set(%u %u %u %u %u)\n", dsptchr_cmn_id, idx,
            tsk_msk, rnr, rnr_en);
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1_set(dsptchr_cmn_id, idx, tsk_msk, rnr, rnr_en);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1_get(dsptchr_cmn_id, idx, &tsk_msk, &rnr, &rnr_en);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1_get(%u %u %u %u %u)\n", dsptchr_cmn_id, idx,
                tsk_msk, rnr, rnr_en);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (tsk_msk != gtmv(m, 16) || rnr != gtmv(m, 6) || rnr_en != gtmv(m, 1))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        dsptchr_cmn_task_arb_reord_reord_chn_cfg_chn_mode task_arb_reord_reord_chn_cfg_chn_mode = {.chn0_cfg = gtmv(m, 2), .chn1_cfg = gtmv(m, 2), .chn2_cfg = gtmv(m, 2), .chn3_cfg = gtmv(m, 2), .chn4_cfg = gtmv(m, 2), .chn5_cfg = gtmv(m, 2), .chn6_cfg = gtmv(m, 2), .chn7_cfg = gtmv(m, 2), .chn8_cfg = gtmv(m, 2), .chn9_cfg = gtmv(m, 2), .chn_crdt_init = gtmv(m, 1), .chn_crdt_init_val = gtmv(m, 8)};
        bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_reord_chn_cfg_chn_mode_set(%u %u %u %u %u %u %u %u %u %u %u %u %u)\n", dsptchr_cmn_id,
            task_arb_reord_reord_chn_cfg_chn_mode.chn0_cfg, task_arb_reord_reord_chn_cfg_chn_mode.chn1_cfg, task_arb_reord_reord_chn_cfg_chn_mode.chn2_cfg, task_arb_reord_reord_chn_cfg_chn_mode.chn3_cfg, 
            task_arb_reord_reord_chn_cfg_chn_mode.chn4_cfg, task_arb_reord_reord_chn_cfg_chn_mode.chn5_cfg, task_arb_reord_reord_chn_cfg_chn_mode.chn6_cfg, task_arb_reord_reord_chn_cfg_chn_mode.chn7_cfg, 
            task_arb_reord_reord_chn_cfg_chn_mode.chn8_cfg, task_arb_reord_reord_chn_cfg_chn_mode.chn9_cfg, task_arb_reord_reord_chn_cfg_chn_mode.chn_crdt_init, task_arb_reord_reord_chn_cfg_chn_mode.chn_crdt_init_val);
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_chn_cfg_chn_mode_set(dsptchr_cmn_id, &task_arb_reord_reord_chn_cfg_chn_mode);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_chn_cfg_chn_mode_get(dsptchr_cmn_id, &task_arb_reord_reord_chn_cfg_chn_mode);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_reord_chn_cfg_chn_mode_get(%u %u %u %u %u %u %u %u %u %u %u %u %u)\n", dsptchr_cmn_id,
                task_arb_reord_reord_chn_cfg_chn_mode.chn0_cfg, task_arb_reord_reord_chn_cfg_chn_mode.chn1_cfg, task_arb_reord_reord_chn_cfg_chn_mode.chn2_cfg, task_arb_reord_reord_chn_cfg_chn_mode.chn3_cfg, 
                task_arb_reord_reord_chn_cfg_chn_mode.chn4_cfg, task_arb_reord_reord_chn_cfg_chn_mode.chn5_cfg, task_arb_reord_reord_chn_cfg_chn_mode.chn6_cfg, task_arb_reord_reord_chn_cfg_chn_mode.chn7_cfg, 
                task_arb_reord_reord_chn_cfg_chn_mode.chn8_cfg, task_arb_reord_reord_chn_cfg_chn_mode.chn9_cfg, task_arb_reord_reord_chn_cfg_chn_mode.chn_crdt_init, task_arb_reord_reord_chn_cfg_chn_mode.chn_crdt_init_val);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (task_arb_reord_reord_chn_cfg_chn_mode.chn0_cfg != gtmv(m, 2) || task_arb_reord_reord_chn_cfg_chn_mode.chn1_cfg != gtmv(m, 2) || task_arb_reord_reord_chn_cfg_chn_mode.chn2_cfg != gtmv(m, 2) || task_arb_reord_reord_chn_cfg_chn_mode.chn3_cfg != gtmv(m, 2) || task_arb_reord_reord_chn_cfg_chn_mode.chn4_cfg != gtmv(m, 2) || task_arb_reord_reord_chn_cfg_chn_mode.chn5_cfg != gtmv(m, 2) || task_arb_reord_reord_chn_cfg_chn_mode.chn6_cfg != gtmv(m, 2) || task_arb_reord_reord_chn_cfg_chn_mode.chn7_cfg != gtmv(m, 2) || task_arb_reord_reord_chn_cfg_chn_mode.chn8_cfg != gtmv(m, 2) || task_arb_reord_reord_chn_cfg_chn_mode.chn9_cfg != gtmv(m, 2) || task_arb_reord_reord_chn_cfg_chn_mode.chn_crdt_init != gtmv(m, 1) || task_arb_reord_reord_chn_cfg_chn_mode.chn_crdt_init_val != gtmv(m, 8))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        bdmf_boolean dsp_half = gtmv(m, 1);
        uint8_t timer_thr = gtmv(m, 6);
        bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_reord_cfg_reord_cfg_set(%u %u %u)\n", dsptchr_cmn_id,
            dsp_half, timer_thr);
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_cfg_reord_cfg_set(dsptchr_cmn_id, dsp_half, timer_thr);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_cfg_reord_cfg_get(dsptchr_cmn_id, &dsp_half, &timer_thr);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_reord_cfg_reord_cfg_get(%u %u %u)\n", dsptchr_cmn_id,
                dsp_half, timer_thr);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (dsp_half != gtmv(m, 1) || timer_thr != gtmv(m, 6))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint16_t src_id = gtmv(m, 9);
        uint16_t dst_id_ovride = gtmv(m, 9);
        bdmf_boolean ovride_en = gtmv(m, 1);
        bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_1_cfg_set(%u %u %u %u)\n", dsptchr_cmn_id,
            src_id, dst_id_ovride, ovride_en);
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_1_cfg_set(dsptchr_cmn_id, src_id, dst_id_ovride, ovride_en);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_1_cfg_get(dsptchr_cmn_id, &src_id, &dst_id_ovride, &ovride_en);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_1_cfg_get(%u %u %u %u)\n", dsptchr_cmn_id,
                src_id, dst_id_ovride, ovride_en);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (src_id != gtmv(m, 9) || dst_id_ovride != gtmv(m, 9) || ovride_en != gtmv(m, 1))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t route_override = gtmv(m, 25);
        bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_1_cfg_rt_set(%u %u)\n", dsptchr_cmn_id,
            route_override);
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_1_cfg_rt_set(dsptchr_cmn_id, route_override);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_1_cfg_rt_get(dsptchr_cmn_id, &route_override);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_1_cfg_rt_get(%u %u)\n", dsptchr_cmn_id,
                route_override);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (route_override != gtmv(m, 25))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint16_t src_id = gtmv(m, 9);
        uint16_t dst_id_ovride = gtmv(m, 9);
        bdmf_boolean ovride_en = gtmv(m, 1);
        bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_2_cfg_set(%u %u %u %u)\n", dsptchr_cmn_id,
            src_id, dst_id_ovride, ovride_en);
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_2_cfg_set(dsptchr_cmn_id, src_id, dst_id_ovride, ovride_en);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_2_cfg_get(dsptchr_cmn_id, &src_id, &dst_id_ovride, &ovride_en);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_2_cfg_get(%u %u %u %u)\n", dsptchr_cmn_id,
                src_id, dst_id_ovride, ovride_en);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (src_id != gtmv(m, 9) || dst_id_ovride != gtmv(m, 9) || ovride_en != gtmv(m, 1))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t route_override = gtmv(m, 25);
        bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_2_cfg_rt_set(%u %u)\n", dsptchr_cmn_id,
            route_override);
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_2_cfg_rt_set(dsptchr_cmn_id, route_override);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_2_cfg_rt_get(dsptchr_cmn_id, &route_override);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_2_cfg_rt_get(%u %u)\n", dsptchr_cmn_id,
                route_override);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (route_override != gtmv(m, 25))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint16_t chn0_byte_wght = gtmv(m, 16);
        uint16_t chn1_byte_wght = gtmv(m, 16);
        bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_reord_dwrr_cfg_disp_byte_wght_set(%u %u %u)\n", dsptchr_cmn_id,
            chn0_byte_wght, chn1_byte_wght);
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_dwrr_cfg_disp_byte_wght_set(dsptchr_cmn_id, chn0_byte_wght, chn1_byte_wght);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_dwrr_cfg_disp_byte_wght_get(dsptchr_cmn_id, &chn0_byte_wght, &chn1_byte_wght);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_reord_dwrr_cfg_disp_byte_wght_get(%u %u %u)\n", dsptchr_cmn_id,
                chn0_byte_wght, chn1_byte_wght);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (chn0_byte_wght != gtmv(m, 16) || chn1_byte_wght != gtmv(m, 16))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_isr task_arb_reord_cmn_intr_ctrl_isr = {.disp01_ch0_to = gtmv(m, 1), .disp01_ch1_to = gtmv(m, 1), .disp23_ch0_to = gtmv(m, 1), .disp23_ch1_to = gtmv(m, 1), .disp56_ch0_to = gtmv(m, 1), .disp56_ch1_to = gtmv(m, 1), .disp78_ch0_to = gtmv(m, 1), .disp78_ch1_to = gtmv(m, 1)};
        bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_isr_set(%u %u %u %u %u %u %u %u %u)\n", dsptchr_cmn_id,
            task_arb_reord_cmn_intr_ctrl_isr.disp01_ch0_to, task_arb_reord_cmn_intr_ctrl_isr.disp01_ch1_to, task_arb_reord_cmn_intr_ctrl_isr.disp23_ch0_to, task_arb_reord_cmn_intr_ctrl_isr.disp23_ch1_to, 
            task_arb_reord_cmn_intr_ctrl_isr.disp56_ch0_to, task_arb_reord_cmn_intr_ctrl_isr.disp56_ch1_to, task_arb_reord_cmn_intr_ctrl_isr.disp78_ch0_to, task_arb_reord_cmn_intr_ctrl_isr.disp78_ch1_to);
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_isr_set(dsptchr_cmn_id, &task_arb_reord_cmn_intr_ctrl_isr);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_isr_get(dsptchr_cmn_id, &task_arb_reord_cmn_intr_ctrl_isr);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_isr_get(%u %u %u %u %u %u %u %u %u)\n", dsptchr_cmn_id,
                task_arb_reord_cmn_intr_ctrl_isr.disp01_ch0_to, task_arb_reord_cmn_intr_ctrl_isr.disp01_ch1_to, task_arb_reord_cmn_intr_ctrl_isr.disp23_ch0_to, task_arb_reord_cmn_intr_ctrl_isr.disp23_ch1_to, 
                task_arb_reord_cmn_intr_ctrl_isr.disp56_ch0_to, task_arb_reord_cmn_intr_ctrl_isr.disp56_ch1_to, task_arb_reord_cmn_intr_ctrl_isr.disp78_ch0_to, task_arb_reord_cmn_intr_ctrl_isr.disp78_ch1_to);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (task_arb_reord_cmn_intr_ctrl_isr.disp01_ch0_to != gtmv(m, 1) || task_arb_reord_cmn_intr_ctrl_isr.disp01_ch1_to != gtmv(m, 1) || task_arb_reord_cmn_intr_ctrl_isr.disp23_ch0_to != gtmv(m, 1) || task_arb_reord_cmn_intr_ctrl_isr.disp23_ch1_to != gtmv(m, 1) || task_arb_reord_cmn_intr_ctrl_isr.disp56_ch0_to != gtmv(m, 1) || task_arb_reord_cmn_intr_ctrl_isr.disp56_ch1_to != gtmv(m, 1) || task_arb_reord_cmn_intr_ctrl_isr.disp78_ch0_to != gtmv(m, 1) || task_arb_reord_cmn_intr_ctrl_isr.disp78_ch1_to != gtmv(m, 1))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t ism = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_ism_get(dsptchr_cmn_id, &ism);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_ism_get(%u %u)\n", dsptchr_cmn_id,
                ism);
        }
    }

    {
        uint32_t iem = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_ier_set(%u %u)\n", dsptchr_cmn_id,
            iem);
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_ier_set(dsptchr_cmn_id, iem);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_ier_get(dsptchr_cmn_id, &iem);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_ier_get(%u %u)\n", dsptchr_cmn_id,
                iem);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (iem != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t ist = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_itr_set(%u %u)\n", dsptchr_cmn_id,
            ist);
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_itr_set(dsptchr_cmn_id, ist);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_itr_get(dsptchr_cmn_id, &ist);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_itr_get(%u %u)\n", dsptchr_cmn_id,
                ist);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (ist != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t qm_crdt_cntr_sts = gtmv(m, 8);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_status_qm_crdt_cntr_sts_get(dsptchr_cmn_id, &qm_crdt_cntr_sts);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_reord_status_qm_crdt_cntr_sts_get(%u %u)\n", dsptchr_cmn_id,
                qm_crdt_cntr_sts);
        }
    }

    {
        uint32_t reord_full = gtmv(m, 20);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_status_fifo_full_sts_get(dsptchr_cmn_id, &reord_full);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_reord_status_fifo_full_sts_get(%u %u)\n", dsptchr_cmn_id,
                reord_full);
        }
    }

    {
        uint32_t reord_full = gtmv(m, 20);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_status_fifo_almost_full_sts_get(dsptchr_cmn_id, &reord_full);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_reord_status_fifo_almost_full_sts_get(%u %u)\n", dsptchr_cmn_id,
                reord_full);
        }
    }

    {
        uint32_t reord_empty = gtmv(m, 20);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_status_fifo_empty_sts_get(dsptchr_cmn_id, &reord_empty);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_reord_status_fifo_empty_sts_get(%u %u)\n", dsptchr_cmn_id,
                reord_empty);
        }
    }

    {
        uint8_t disp0_chn0_uw = gtmv(m, 8);
        uint8_t disp0_chn1_uw = gtmv(m, 8);
        uint8_t disp1_chn0_uw = gtmv(m, 8);
        uint8_t disp1_chn1_uw = gtmv(m, 8);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_status_pd_fifo_used_words_01_get(dsptchr_cmn_id, &disp0_chn0_uw, &disp0_chn1_uw, &disp1_chn0_uw, &disp1_chn1_uw);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_reord_status_pd_fifo_used_words_01_get(%u %u %u %u %u)\n", dsptchr_cmn_id,
                disp0_chn0_uw, disp0_chn1_uw, disp1_chn0_uw, disp1_chn1_uw);
        }
    }

    {
        uint8_t disp2_chn0_uw = gtmv(m, 8);
        uint8_t disp2_chn1_uw = gtmv(m, 8);
        uint8_t disp3_chn0_uw = gtmv(m, 8);
        uint8_t disp3_chn1_uw = gtmv(m, 8);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_status_pd_fifo_used_words_23_get(dsptchr_cmn_id, &disp2_chn0_uw, &disp2_chn1_uw, &disp3_chn0_uw, &disp3_chn1_uw);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_reord_status_pd_fifo_used_words_23_get(%u %u %u %u %u)\n", dsptchr_cmn_id,
                disp2_chn0_uw, disp2_chn1_uw, disp3_chn0_uw, disp3_chn1_uw);
        }
    }

    {
        uint8_t rg0 = gtmv(m, 6);
        uint8_t rg1 = gtmv(m, 6);
        uint8_t rg2 = gtmv(m, 6);
        uint8_t rg3 = gtmv(m, 6);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_status_task_arb_disp0_rg03_req_cntr_get(dsptchr_cmn_id, &rg0, &rg1, &rg2, &rg3);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_reord_status_task_arb_disp0_rg03_req_cntr_get(%u %u %u %u %u)\n", dsptchr_cmn_id,
                rg0, rg1, rg2, rg3);
        }
    }

    {
        uint8_t rg0 = gtmv(m, 6);
        uint8_t rg1 = gtmv(m, 6);
        uint8_t rg2 = gtmv(m, 6);
        uint8_t rg3 = gtmv(m, 6);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_status_task_arb_disp0_rg47_req_cntr_get(dsptchr_cmn_id, &rg0, &rg1, &rg2, &rg3);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_reord_status_task_arb_disp0_rg47_req_cntr_get(%u %u %u %u %u)\n", dsptchr_cmn_id,
                rg0, rg1, rg2, rg3);
        }
    }

    {
        dsptchr_cmn_task_arb_reord_reord_status_task_arb_disp04_pipe_stg1 task_arb_reord_reord_status_task_arb_disp04_pipe_stg1 = {.stg1_disp = gtmv(m, 4), .stg1_rg = gtmv(m, 3), .stg1_vld = gtmv(m, 1), .stg2_disp = gtmv(m, 4), .stg2_rg = gtmv(m, 3), .stg2_vld = gtmv(m, 1), .stg3_disp = gtmv(m, 4), .stg3_rg = gtmv(m, 3), .stg3_vld = gtmv(m, 1)};
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_status_task_arb_disp04_pipe_stg1_get(dsptchr_cmn_id, &task_arb_reord_reord_status_task_arb_disp04_pipe_stg1);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_reord_status_task_arb_disp04_pipe_stg1_get(%u %u %u %u %u %u %u %u %u %u)\n", dsptchr_cmn_id,
                task_arb_reord_reord_status_task_arb_disp04_pipe_stg1.stg1_disp, task_arb_reord_reord_status_task_arb_disp04_pipe_stg1.stg1_rg, task_arb_reord_reord_status_task_arb_disp04_pipe_stg1.stg1_vld, task_arb_reord_reord_status_task_arb_disp04_pipe_stg1.stg2_disp, 
                task_arb_reord_reord_status_task_arb_disp04_pipe_stg1.stg2_rg, task_arb_reord_reord_status_task_arb_disp04_pipe_stg1.stg2_vld, task_arb_reord_reord_status_task_arb_disp04_pipe_stg1.stg3_disp, task_arb_reord_reord_status_task_arb_disp04_pipe_stg1.stg3_rg, 
                task_arb_reord_reord_status_task_arb_disp04_pipe_stg1.stg3_vld);
        }
    }

    {
        dsptchr_cmn_task_arb_reord_reord_status_task_arb_disp04_pipe_stg2 task_arb_reord_reord_status_task_arb_disp04_pipe_stg2 = {.stg5_disp = gtmv(m, 4), .stg5_rg = gtmv(m, 3), .stg5_vld = gtmv(m, 1), .capt_task = gtmv(m, 10), .capt_task_vld = gtmv(m, 1)};
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_status_task_arb_disp04_pipe_stg2_get(dsptchr_cmn_id, &task_arb_reord_reord_status_task_arb_disp04_pipe_stg2);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_reord_status_task_arb_disp04_pipe_stg2_get(%u %u %u %u %u %u)\n", dsptchr_cmn_id,
                task_arb_reord_reord_status_task_arb_disp04_pipe_stg2.stg5_disp, task_arb_reord_reord_status_task_arb_disp04_pipe_stg2.stg5_rg, task_arb_reord_reord_status_task_arb_disp04_pipe_stg2.stg5_vld, task_arb_reord_reord_status_task_arb_disp04_pipe_stg2.capt_task, 
                task_arb_reord_reord_status_task_arb_disp04_pipe_stg2.capt_task_vld);
        }
    }

    {
        uint8_t disp04_fifo_used_words = gtmv(m, 6);
        uint8_t disp59_fifo_used_words = gtmv(m, 6);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_status_task_arb_fifos_used_words_get(dsptchr_cmn_id, &disp04_fifo_used_words, &disp59_fifo_used_words);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_reord_status_task_arb_fifos_used_words_get(%u %u %u)\n", dsptchr_cmn_id,
                disp04_fifo_used_words, disp59_fifo_used_words);
        }
    }

    {
        uint16_t ccc_disp_stat = gtmv(m, 10);
        uint16_t ccc_disp_stat_sticky = gtmv(m, 10);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_reord_status_ccc_mod_sts_get(dsptchr_cmn_id, &ccc_disp_stat, &ccc_disp_stat_sticky);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_reord_status_ccc_mod_sts_get(%u %u %u)\n", dsptchr_cmn_id,
                ccc_disp_stat, ccc_disp_stat_sticky);
        }
    }

    {
        dsptchr_cmn_task_arb_reord_clock_gate_control_clk_gate_cntrl task_arb_reord_clock_gate_control_clk_gate_cntrl = {.bypass_clk_gate = gtmv(m, 1), .timer_val = gtmv(m, 8), .keep_alive_en = gtmv(m, 1), .keep_alive_intrvl = gtmv(m, 3), .keep_alive_cyc = gtmv(m, 8)};
        bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_clock_gate_control_clk_gate_cntrl_set(%u %u %u %u %u %u)\n", dsptchr_cmn_id,
            task_arb_reord_clock_gate_control_clk_gate_cntrl.bypass_clk_gate, task_arb_reord_clock_gate_control_clk_gate_cntrl.timer_val, task_arb_reord_clock_gate_control_clk_gate_cntrl.keep_alive_en, task_arb_reord_clock_gate_control_clk_gate_cntrl.keep_alive_intrvl, 
            task_arb_reord_clock_gate_control_clk_gate_cntrl.keep_alive_cyc);
        ag_err = ag_drv_dsptchr_cmn_task_arb_reord_clock_gate_control_clk_gate_cntrl_set(dsptchr_cmn_id, &task_arb_reord_clock_gate_control_clk_gate_cntrl);
        if (!ag_err)
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_clock_gate_control_clk_gate_cntrl_get(dsptchr_cmn_id, &task_arb_reord_clock_gate_control_clk_gate_cntrl);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_clock_gate_control_clk_gate_cntrl_get(%u %u %u %u %u %u)\n", dsptchr_cmn_id,
                task_arb_reord_clock_gate_control_clk_gate_cntrl.bypass_clk_gate, task_arb_reord_clock_gate_control_clk_gate_cntrl.timer_val, task_arb_reord_clock_gate_control_clk_gate_cntrl.keep_alive_en, task_arb_reord_clock_gate_control_clk_gate_cntrl.keep_alive_intrvl, 
                task_arb_reord_clock_gate_control_clk_gate_cntrl.keep_alive_cyc);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (task_arb_reord_clock_gate_control_clk_gate_cntrl.bypass_clk_gate != gtmv(m, 1) || task_arb_reord_clock_gate_control_clk_gate_cntrl.timer_val != gtmv(m, 8) || task_arb_reord_clock_gate_control_clk_gate_cntrl.keep_alive_en != gtmv(m, 1) || task_arb_reord_clock_gate_control_clk_gate_cntrl.keep_alive_intrvl != gtmv(m, 3) || task_arb_reord_clock_gate_control_clk_gate_cntrl.keep_alive_cyc != gtmv(m, 8))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    bdmf_session_print(session, "successes=%u failures=%u\n", test_success_cnt, test_failure_cnt);

    return ag_err;
}
#endif /* #ifdef HAL_DRV_TEST_ENABLE */

#ifdef HAL_DRV_TEST_ENABLE
static int ag_drv_dsptchr_cmn_cli_ext_test(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_test_method m, input_method = parm[0].value.unumber;
    uint8_t dsptchr_cmn_id = parm[2].value.unumber;
    bdmfmon_cmd_parm_t *p_start, *p_stop;
    bdmf_error_t ag_err = BDMF_ERR_OK;
    uint32_t ext_test_success_cnt = 0;
    uint32_t ext_test_failure_cnt = 0;
    uint32_t start_idx = 0;
    uint32_t stop_idx = 0;

    p_start = bdmfmon_cmd_find(session, "start_idx");
    p_stop = bdmfmon_cmd_find(session, "stop_idx");

    if (p_start)
        start_idx = p_start->value.unumber;
    if (p_stop)
        stop_idx = p_stop->value.unumber;

    if ((start_idx > stop_idx) && (stop_idx != 0))
    {
        bdmf_session_print(session, "ERROR: start_idx must be less than stop_idx\n");
        return BDMF_ERR_PARM;
    }

    m = bdmf_test_method_high; /* "Initialization" method */
    switch (parm[1].value.unumber)
    {
    case cli_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add:
    {
        uint32_t max_idx = 16;
        uint32_t idx = gtmv(m, 4);
        uint16_t base_add = gtmv(m, 16);
        uint16_t offset_add = gtmv(m, 16);

        if ((start_idx >= max_idx) || (stop_idx >= max_idx))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_idx);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (idx = 0; idx < max_idx; idx++)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add_set(%u %u %u %u)\n", dsptchr_cmn_id, idx,
                base_add, offset_add);
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add_set(dsptchr_cmn_id, idx, base_add, offset_add);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", idx);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        base_add = gtmv(m, 16);
        offset_add = gtmv(m, 16);

        for (idx = start_idx; idx <= stop_idx; idx++)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add_set(%u %u %u %u)\n", dsptchr_cmn_id, idx,
                base_add, offset_add);
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add_set(dsptchr_cmn_id, idx, base_add, offset_add);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", idx);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (idx = 0; idx < max_idx; idx++)
        {
            if (idx < start_idx || idx > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add_get(dsptchr_cmn_id, idx, &base_add, &offset_add);

            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add_get(%u %u %u %u)\n", dsptchr_cmn_id, idx,
                base_add, offset_add);

            if (base_add != gtmv(m, 16) || offset_add != gtmv(m, 16) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", idx);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add completed. Number of tested entries %u.\n", max_idx);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof:
    {
        uint32_t max_idx = 6;
        uint32_t idx = gtmv(m, 2);
        dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof task_arb_reord_task_arb_queue_mapping_pd_rnr_prof = {
            .rnr_prof_0_1 = gtmv(m, 4), 
            .rnr_prof_0_2 = gtmv(m, 4), 
            .rnr_prof_1_1 = gtmv(m, 4), 
            .rnr_prof_1_2 = gtmv(m, 4), 
            .rnr_prof_2_1 = gtmv(m, 4), 
            .rnr_prof_2_2 = gtmv(m, 4), 
            .rnr_prof_3_1 = gtmv(m, 4), 
            .rnr_prof_3_2 = gtmv(m, 4) };

        if ((start_idx >= max_idx) || (stop_idx >= max_idx))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_idx);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (idx = 0; idx < max_idx; idx++)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_set(%u %u %u %u %u %u %u %u %u %u)\n", dsptchr_cmn_id, idx,
                task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_0_1, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_0_2, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_1_1, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_1_2, 
                task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_2_1, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_2_2, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_3_1, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_3_2);
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_set(dsptchr_cmn_id, idx, &task_arb_reord_task_arb_queue_mapping_pd_rnr_prof);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", idx);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_0_1 = gtmv(m, 4);
        task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_0_2 = gtmv(m, 4);
        task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_1_1 = gtmv(m, 4);
        task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_1_2 = gtmv(m, 4);
        task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_2_1 = gtmv(m, 4);
        task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_2_2 = gtmv(m, 4);
        task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_3_1 = gtmv(m, 4);
        task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_3_2 = gtmv(m, 4);

        for (idx = start_idx; idx <= stop_idx; idx++)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_set(%u %u %u %u %u %u %u %u %u %u)\n", dsptchr_cmn_id, idx,
                task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_0_1, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_0_2, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_1_1, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_1_2, 
                task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_2_1, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_2_2, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_3_1, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_3_2);
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_set(dsptchr_cmn_id, idx, &task_arb_reord_task_arb_queue_mapping_pd_rnr_prof);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", idx);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (idx = 0; idx < max_idx; idx++)
        {
            if (idx < start_idx || idx > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_get(dsptchr_cmn_id, idx, &task_arb_reord_task_arb_queue_mapping_pd_rnr_prof);

            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_get(%u %u %u %u %u %u %u %u %u %u)\n", dsptchr_cmn_id, idx,
                task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_0_1, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_0_2, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_1_1, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_1_2, 
                task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_2_1, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_2_2, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_3_1, task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_3_2);

            if (task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_0_1 != gtmv(m, 4) || 
                task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_0_2 != gtmv(m, 4) || 
                task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_1_1 != gtmv(m, 4) || 
                task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_1_2 != gtmv(m, 4) || 
                task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_2_1 != gtmv(m, 4) || 
                task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_2_2 != gtmv(m, 4) || 
                task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_3_1 != gtmv(m, 4) || 
                task_arb_reord_task_arb_queue_mapping_pd_rnr_prof.rnr_prof_3_2 != gtmv(m, 4) || 
                0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", idx);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of task_arb_reord_task_arb_queue_mapping_pd_rnr_prof completed. Number of tested entries %u.\n", max_idx);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_free_task:
    {
        uint32_t max_idx = 11;
        uint32_t idx = gtmv(m, 3);
        uint16_t rnr0 = gtmv(m, 16);
        uint16_t rnr1 = gtmv(m, 16);

        if ((start_idx >= max_idx) || (stop_idx >= max_idx))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_idx);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (idx = 0; idx < max_idx; idx++)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_free_task_set(%u %u %u %u)\n", dsptchr_cmn_id, idx,
                rnr0, rnr1);
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_free_task_set(dsptchr_cmn_id, idx, rnr0, rnr1);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", idx);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        rnr0 = gtmv(m, 16);
        rnr1 = gtmv(m, 16);

        for (idx = start_idx; idx <= stop_idx; idx++)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_free_task_set(%u %u %u %u)\n", dsptchr_cmn_id, idx,
                rnr0, rnr1);
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_free_task_set(dsptchr_cmn_id, idx, rnr0, rnr1);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", idx);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (idx = 0; idx < max_idx; idx++)
        {
            if (idx < start_idx || idx > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_free_task_get(dsptchr_cmn_id, idx, &rnr0, &rnr1);

            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_free_task_get(%u %u %u %u)\n", dsptchr_cmn_id, idx,
                rnr0, rnr1);

            if (rnr0 != gtmv(m, 16) || rnr1 != gtmv(m, 16) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", idx);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of task_arb_reord_task_arb_load_balancing_free_task completed. Number of tested entries %u.\n", max_idx);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_task_arb_mask_msk_tsk_1023_0:
    {
        uint32_t max_idx = 22;
        uint32_t idx = gtmv(m, 4);
        uint32_t mask = gtmv(m, 32);

        if ((start_idx >= max_idx) || (stop_idx >= max_idx))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_idx);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (idx = 0; idx < max_idx; idx++)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_mask_msk_tsk_1023_0_set(%u %u %u)\n", dsptchr_cmn_id, idx,
                mask);
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_mask_msk_tsk_1023_0_set(dsptchr_cmn_id, idx, mask);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", idx);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        mask = gtmv(m, 32);

        for (idx = start_idx; idx <= stop_idx; idx++)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_mask_msk_tsk_1023_0_set(%u %u %u)\n", dsptchr_cmn_id, idx,
                mask);
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_mask_msk_tsk_1023_0_set(dsptchr_cmn_id, idx, mask);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", idx);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (idx = 0; idx < max_idx; idx++)
        {
            if (idx < start_idx || idx > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_task_arb_mask_msk_tsk_1023_0_get(dsptchr_cmn_id, idx, &mask);

            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_task_arb_mask_msk_tsk_1023_0_get(%u %u %u)\n", dsptchr_cmn_id, idx,
                mask);

            if (mask != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", idx);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of task_arb_reord_task_arb_mask_msk_tsk_1023_0 completed. Number of tested entries %u.\n", max_idx);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0:
    {
        uint32_t max_idx = 4;
        uint32_t idx = gtmv(m, 2);
        uint16_t tsk_msk = gtmv(m, 16);
        uint8_t rnr = gtmv(m, 6);
        bdmf_boolean rnr_en = gtmv(m, 1);

        if ((start_idx >= max_idx) || (stop_idx >= max_idx))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_idx);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (idx = 0; idx < max_idx; idx++)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0_set(%u %u %u %u %u)\n", dsptchr_cmn_id, idx,
                tsk_msk, rnr, rnr_en);
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0_set(dsptchr_cmn_id, idx, tsk_msk, rnr, rnr_en);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", idx);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        tsk_msk = gtmv(m, 16);
        rnr = gtmv(m, 6);
        rnr_en = gtmv(m, 1);

        for (idx = start_idx; idx <= stop_idx; idx++)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0_set(%u %u %u %u %u)\n", dsptchr_cmn_id, idx,
                tsk_msk, rnr, rnr_en);
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0_set(dsptchr_cmn_id, idx, tsk_msk, rnr, rnr_en);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", idx);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (idx = 0; idx < max_idx; idx++)
        {
            if (idx < start_idx || idx > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0_get(dsptchr_cmn_id, idx, &tsk_msk, &rnr, &rnr_en);

            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0_get(%u %u %u %u %u)\n", dsptchr_cmn_id, idx,
                tsk_msk, rnr, rnr_en);

            if (tsk_msk != gtmv(m, 16) || rnr != gtmv(m, 6) || rnr_en != gtmv(m, 1) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", idx);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0 completed. Number of tested entries %u.\n", max_idx);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1:
    {
        uint32_t max_idx = 4;
        uint32_t idx = gtmv(m, 2);
        uint16_t tsk_msk = gtmv(m, 16);
        uint8_t rnr = gtmv(m, 6);
        bdmf_boolean rnr_en = gtmv(m, 1);

        if ((start_idx >= max_idx) || (stop_idx >= max_idx))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_idx);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (idx = 0; idx < max_idx; idx++)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1_set(%u %u %u %u %u)\n", dsptchr_cmn_id, idx,
                tsk_msk, rnr, rnr_en);
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1_set(dsptchr_cmn_id, idx, tsk_msk, rnr, rnr_en);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", idx);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        tsk_msk = gtmv(m, 16);
        rnr = gtmv(m, 6);
        rnr_en = gtmv(m, 1);

        for (idx = start_idx; idx <= stop_idx; idx++)
        {
            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1_set(%u %u %u %u %u)\n", dsptchr_cmn_id, idx,
                tsk_msk, rnr, rnr_en);
            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1_set(dsptchr_cmn_id, idx, tsk_msk, rnr, rnr_en);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", idx);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (idx = 0; idx < max_idx; idx++)
        {
            if (idx < start_idx || idx > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1_get(dsptchr_cmn_id, idx, &tsk_msk, &rnr, &rnr_en);

            bdmf_session_print(session, "ag_drv_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1_get(%u %u %u %u %u)\n", dsptchr_cmn_id, idx,
                tsk_msk, rnr, rnr_en);

            if (tsk_msk != gtmv(m, 16) || rnr != gtmv(m, 6) || rnr_en != gtmv(m, 1) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", idx);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1 completed. Number of tested entries %u.\n", max_idx);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    default:
        ag_err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }

    return ag_err;
}
#endif /* #ifdef HAL_DRV_TEST_ENABLE */

#ifdef HAL_DRV_TEST_ENABLE
static int ag_drv_dsptchr_cmn_cli_address(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    int chip_rev_idx = RU_CHIP_REV_IDX_GET();
    uint32_t i;
    uint32_t j;
    uint32_t index1_start = 0;
    uint32_t index1_stop;
    uint32_t index2_start = 0;
    uint32_t index2_stop;
    bdmfmon_cmd_parm_t *cliparm;
    const ru_reg_rec *reg;
    const ru_block_rec *blk;
    const char *enum_string = bdmfmon_enum_parm_stringval(session, &parm[0]);

    if(!enum_string)
        return BDMF_ERR_INTERNAL;

    switch (parm[0].value.unumber)
    {
    case bdmf_address_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_PD_RNR_PROF_ADD); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_PD_RNR_PROF); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_task_arb_queue_mapping_rg_prof_sel: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_RG_PROF_SEL); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_task_arb_bb_cfg_bb_1_cfg: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_1_CFG); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_rt: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_1_CFG_RT); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_task_arb_bb_cfg_bb_2_cfg: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_2_CFG); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_rt: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_2_CFG_RT); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_task_arb_load_balancing_lb_cfg: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_LB_CFG); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_task_arb_load_balancing_rg_avlabl_tsk: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_RG_AVLABL_TSK); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_task_arb_load_balancing_free_task: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_FREE_TASK); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_task_arb_load_balancing_task_en_dis: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_TASK_EN_DIS); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_task_arb_mask_msk_tsk_1023_0: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_TASK_ARB_MASK_MSK_TSK_1023_0); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_SML_RG_TASK_MASK_TSK_MSK_RNR0); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_SML_RG_TASK_MASK_TSK_MSK_RNR1); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_reord_chn_cfg_chn_mode: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_REORD_CHN_CFG_CHN_MODE); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_reord_cfg_reord_cfg: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_REORD_CFG_REORD_CFG); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_reord_bb_cfg_bb_1_cfg: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_REORD_BB_CFG_BB_1_CFG); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_reord_bb_cfg_bb_1_cfg_rt: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_REORD_BB_CFG_BB_1_CFG_RT); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_reord_bb_cfg_bb_2_cfg: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_REORD_BB_CFG_BB_2_CFG); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_reord_bb_cfg_bb_2_cfg_rt: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_REORD_BB_CFG_BB_2_CFG_RT); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_reord_dwrr_cfg_disp_byte_wght: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_REORD_DWRR_CFG_DISP_BYTE_WGHT); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_cmn_intr_ctrl_isr: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_ISR); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_cmn_intr_ctrl_ism: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_ISM); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_cmn_intr_ctrl_ier: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_IER); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_cmn_intr_ctrl_itr: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_CMN_INTR_CTRL_ITR); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_reord_status_qm_crdt_cntr_sts: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_QM_CRDT_CNTR_STS); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_reord_status_fifo_full_sts: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_FIFO_FULL_STS); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_reord_status_fifo_almost_full_sts: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_FIFO_ALMOST_FULL_STS); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_reord_status_fifo_empty_sts: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_FIFO_EMPTY_STS); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_reord_status_pd_fifo_used_words_01: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_PD_FIFO_USED_WORDS_01); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_reord_status_pd_fifo_used_words_23: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_PD_FIFO_USED_WORDS_23); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_reord_status_task_arb_disp0_rg03_req_cntr: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP0_RG03_REQ_CNTR); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_reord_status_task_arb_disp0_rg47_req_cntr: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP0_RG47_REQ_CNTR); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_reord_status_task_arb_disp04_pipe_stg1: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP04_PIPE_STG1); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_reord_status_task_arb_disp04_pipe_stg2: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP04_PIPE_STG2); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_reord_status_task_arb_fifos_used_words: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_TASK_ARB_FIFOS_USED_WORDS); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_reord_status_ccc_mod_sts: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_REORD_STATUS_CCC_MOD_STS); blk = &RU_BLK(DSPTCHR_CMN); break;
    case bdmf_address_task_arb_reord_clock_gate_control_clk_gate_cntrl: reg = &RU_REG(DSPTCHR_CMN, TASK_ARB_REORD_CLOCK_GATE_CONTROL_CLK_GATE_CNTRL); blk = &RU_BLK(DSPTCHR_CMN); break;
    default :
        return BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    if ((cliparm = bdmfmon_cmd_find(session, "index1")))
    {
        index1_start = cliparm->value.unumber;
        index1_stop = index1_start + 1;
    }
    else
        index1_stop = blk->addr_count[chip_rev_idx];
    if ((cliparm = bdmfmon_cmd_find(session, "index2")))
    {
        index2_start = cliparm->value.unumber;
        index2_stop = index2_start + 1;
    }
    else
        index2_stop = reg->ram_count;
    if (index1_stop > blk->addr_count[chip_rev_idx])
    {
        bdmf_session_print(session, "index1 (%u) is out of range (%u).\n", index1_stop, blk->addr_count[chip_rev_idx]);
        return BDMF_ERR_RANGE;
    }
    if (index2_stop > (reg->ram_count))
    {
        bdmf_session_print(session, "index2 (%u) is out of range (%u).\n", index2_stop, reg->ram_count);
        return BDMF_ERR_RANGE;
    }
    if (reg->ram_count)
        for (i = index1_start; i < index1_stop; i++)
        {
            bdmf_session_print(session, "index1 = %u\n", i);
            for (j = index2_start; j < index2_stop; j++)
                bdmf_session_print(session, TAB "(%5u) 0x%08X\n", j, ((blk->addr[chip_rev_idx][i] + reg->addr[chip_rev_idx]) + j));
        }
    else
        for (i = index1_start; i < index1_stop; i++)
            bdmf_session_print(session, "(%3u) 0x%08X\n", i, blk->addr[chip_rev_idx][i]+reg->addr[chip_rev_idx]);
    return 0;
}
#endif /* #ifdef HAL_DRV_TEST_ENABLE */

bdmfmon_handle_t ag_drv_dsptchr_cmn_cli_init(bdmfmon_handle_t root_dir)
{
    bdmfmon_handle_t dir;

    dir = bdmfmon_dir_add(root_dir, "dsptchr_cmn", "dsptchr_cmn", NULL);
    BUG_ON(dir == NULL);

    {
        static bdmfmon_cmd_parm_t set_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("idx", "idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("base_add", "base_add", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("offset_add", "offset_add", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("idx", "idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("rnr_prof_0_1", "rnr_prof_0_1", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("rnr_prof_0_2", "rnr_prof_0_2", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("rnr_prof_1_1", "rnr_prof_1_1", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("rnr_prof_1_2", "rnr_prof_1_2", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("rnr_prof_2_1", "rnr_prof_2_1", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("rnr_prof_2_2", "rnr_prof_2_2", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("rnr_prof_3_1", "rnr_prof_3_1", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("rnr_prof_3_2", "rnr_prof_3_2", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_task_arb_reord_task_arb_queue_mapping_rg_prof_sel[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("rnr_g_sel0", "rnr_g_sel0", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("rnr_g_sel1", "rnr_g_sel1", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("rnr_g_sel2", "rnr_g_sel2", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("rnr_g_sel3", "rnr_g_sel3", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("rnr_g_sel4", "rnr_g_sel4", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("rnr_g_sel5", "rnr_g_sel5", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("rnr_g_sel6", "rnr_g_sel6", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("rnr_g_sel7", "rnr_g_sel7", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_task_arb_reord_task_arb_bb_cfg_bb_1_cfg[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("src_id", "src_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("dst_id_ovride", "dst_id_ovride", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ovride_en", "ovride_en", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_rt[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("route_override", "route_override", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_task_arb_reord_task_arb_bb_cfg_bb_2_cfg[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("src_id", "src_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("dst_id_ovride", "dst_id_ovride", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ovride_en", "ovride_en", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_rt[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("route_override", "route_override", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_task_arb_reord_task_arb_load_balancing_lb_cfg[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("lb_mode", "lb_mode", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("sp_thrshld", "sp_thrshld", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_task_arb_reord_task_arb_load_balancing_free_task[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("idx", "idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("rnr0", "rnr0", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("rnr1", "rnr1", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_task_arb_reord_task_arb_load_balancing_task_en_dis[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("tsk", "tsk", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("rnr", "rnr", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("en_dis", "en_dis", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("rnr_all", "rnr_all", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("vld", "vld", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("done", "done", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_task_arb_reord_task_arb_mask_msk_tsk_1023_0[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("idx", "idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("mask", "mask", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("idx", "idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("tsk_msk", "tsk_msk", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("rnr", "rnr", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("rnr_en", "rnr_en", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("idx", "idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("tsk_msk", "tsk_msk", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("rnr", "rnr", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("rnr_en", "rnr_en", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_task_arb_reord_reord_chn_cfg_chn_mode[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("chn0_cfg", "chn0_cfg", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("chn1_cfg", "chn1_cfg", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("chn2_cfg", "chn2_cfg", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("chn3_cfg", "chn3_cfg", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("chn4_cfg", "chn4_cfg", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("chn5_cfg", "chn5_cfg", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("chn6_cfg", "chn6_cfg", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("chn7_cfg", "chn7_cfg", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("chn8_cfg", "chn8_cfg", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("chn9_cfg", "chn9_cfg", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("chn_crdt_init", "chn_crdt_init", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("chn_crdt_init_val", "chn_crdt_init_val", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_task_arb_reord_reord_cfg_reord_cfg[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("dsp_half", "dsp_half", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("timer_thr", "timer_thr", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_task_arb_reord_reord_bb_cfg_bb_1_cfg[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("src_id", "src_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("dst_id_ovride", "dst_id_ovride", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ovride_en", "ovride_en", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_task_arb_reord_reord_bb_cfg_bb_1_cfg_rt[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("route_override", "route_override", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_task_arb_reord_reord_bb_cfg_bb_2_cfg[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("src_id", "src_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("dst_id_ovride", "dst_id_ovride", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ovride_en", "ovride_en", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_task_arb_reord_reord_bb_cfg_bb_2_cfg_rt[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("route_override", "route_override", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_task_arb_reord_reord_dwrr_cfg_disp_byte_wght[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("chn0_byte_wght", "chn0_byte_wght", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("chn1_byte_wght", "chn1_byte_wght", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_task_arb_reord_cmn_intr_ctrl_isr[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("disp01_ch0_to", "disp01_ch0_to", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("disp01_ch1_to", "disp01_ch1_to", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("disp23_ch0_to", "disp23_ch0_to", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("disp23_ch1_to", "disp23_ch1_to", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("disp56_ch0_to", "disp56_ch0_to", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("disp56_ch1_to", "disp56_ch1_to", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("disp78_ch0_to", "disp78_ch0_to", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("disp78_ch1_to", "disp78_ch1_to", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_task_arb_reord_cmn_intr_ctrl_ier[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("iem", "iem", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_task_arb_reord_cmn_intr_ctrl_itr[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ist", "ist", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_task_arb_reord_clock_gate_control_clk_gate_cntrl[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("bypass_clk_gate", "bypass_clk_gate", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("timer_val", "timer_val", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("keep_alive_en", "keep_alive_en", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("keep_alive_intrvl", "keep_alive_intrvl", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("keep_alive_cyc", "keep_alive_cyc", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[39];
        uint32_t selector_idx = 0;
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add", .val = cli_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add, .parms = set_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_task_arb_queue_mapping_pd_rnr_prof", .val = cli_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof, .parms = set_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_task_arb_queue_mapping_rg_prof_sel", .val = cli_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_rg_prof_sel, .parms = set_task_arb_reord_task_arb_queue_mapping_rg_prof_sel };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_task_arb_bb_cfg_bb_1_cfg", .val = cli_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_1_cfg, .parms = set_task_arb_reord_task_arb_bb_cfg_bb_1_cfg };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_task_arb_bb_cfg_bb_1_cfg_rt", .val = cli_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_rt, .parms = set_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_rt };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_task_arb_bb_cfg_bb_2_cfg", .val = cli_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_2_cfg, .parms = set_task_arb_reord_task_arb_bb_cfg_bb_2_cfg };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_task_arb_bb_cfg_bb_2_cfg_rt", .val = cli_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_rt, .parms = set_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_rt };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_task_arb_load_balancing_lb_cfg", .val = cli_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_lb_cfg, .parms = set_task_arb_reord_task_arb_load_balancing_lb_cfg };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_task_arb_load_balancing_free_task", .val = cli_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_free_task, .parms = set_task_arb_reord_task_arb_load_balancing_free_task };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_task_arb_load_balancing_task_en_dis", .val = cli_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_task_en_dis, .parms = set_task_arb_reord_task_arb_load_balancing_task_en_dis };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_task_arb_mask_msk_tsk_1023_0", .val = cli_dsptchr_cmn_task_arb_reord_task_arb_mask_msk_tsk_1023_0, .parms = set_task_arb_reord_task_arb_mask_msk_tsk_1023_0 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0", .val = cli_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0, .parms = set_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1", .val = cli_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1, .parms = set_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_reord_chn_cfg_chn_mode", .val = cli_dsptchr_cmn_task_arb_reord_reord_chn_cfg_chn_mode, .parms = set_task_arb_reord_reord_chn_cfg_chn_mode };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_reord_cfg_reord_cfg", .val = cli_dsptchr_cmn_task_arb_reord_reord_cfg_reord_cfg, .parms = set_task_arb_reord_reord_cfg_reord_cfg };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_reord_bb_cfg_bb_1_cfg", .val = cli_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_1_cfg, .parms = set_task_arb_reord_reord_bb_cfg_bb_1_cfg };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_reord_bb_cfg_bb_1_cfg_rt", .val = cli_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_1_cfg_rt, .parms = set_task_arb_reord_reord_bb_cfg_bb_1_cfg_rt };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_reord_bb_cfg_bb_2_cfg", .val = cli_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_2_cfg, .parms = set_task_arb_reord_reord_bb_cfg_bb_2_cfg };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_reord_bb_cfg_bb_2_cfg_rt", .val = cli_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_2_cfg_rt, .parms = set_task_arb_reord_reord_bb_cfg_bb_2_cfg_rt };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_reord_dwrr_cfg_disp_byte_wght", .val = cli_dsptchr_cmn_task_arb_reord_reord_dwrr_cfg_disp_byte_wght, .parms = set_task_arb_reord_reord_dwrr_cfg_disp_byte_wght };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_cmn_intr_ctrl_isr", .val = cli_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_isr, .parms = set_task_arb_reord_cmn_intr_ctrl_isr };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_cmn_intr_ctrl_ier", .val = cli_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_ier, .parms = set_task_arb_reord_cmn_intr_ctrl_ier };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_cmn_intr_ctrl_itr", .val = cli_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_itr, .parms = set_task_arb_reord_cmn_intr_ctrl_itr };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_clock_gate_control_clk_gate_cntrl", .val = cli_dsptchr_cmn_task_arb_reord_clock_gate_control_clk_gate_cntrl, .parms = set_task_arb_reord_clock_gate_control_clk_gate_cntrl };
        selector_table[selector_idx] = (bdmfmon_enum_val_t) BDMFMON_ENUM_LAST;
        BDMFMON_MAKE_CMD(dir, "set", "set", ag_drv_dsptchr_cmn_cli_set,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_cmd_parm_t get_default[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("idx", "idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("idx", "idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_task_arb_reord_task_arb_load_balancing_rg_avlabl_tsk[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("idx", "idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_task_arb_reord_task_arb_load_balancing_free_task[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("idx", "idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_task_arb_reord_task_arb_mask_msk_tsk_1023_0[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("idx", "idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("idx", "idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("idx", "idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[39];
        uint32_t selector_idx = 0;
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add", .val = cli_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add, .parms = get_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_task_arb_queue_mapping_pd_rnr_prof", .val = cli_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof, .parms = get_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_task_arb_queue_mapping_rg_prof_sel", .val = cli_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_rg_prof_sel, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_task_arb_bb_cfg_bb_1_cfg", .val = cli_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_1_cfg, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_task_arb_bb_cfg_bb_1_cfg_rt", .val = cli_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_rt, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_task_arb_bb_cfg_bb_2_cfg", .val = cli_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_2_cfg, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_task_arb_bb_cfg_bb_2_cfg_rt", .val = cli_dsptchr_cmn_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_rt, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_task_arb_load_balancing_lb_cfg", .val = cli_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_lb_cfg, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_task_arb_load_balancing_rg_avlabl_tsk", .val = cli_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_rg_avlabl_tsk, .parms = get_task_arb_reord_task_arb_load_balancing_rg_avlabl_tsk };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_task_arb_load_balancing_free_task", .val = cli_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_free_task, .parms = get_task_arb_reord_task_arb_load_balancing_free_task };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_task_arb_load_balancing_task_en_dis", .val = cli_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_task_en_dis, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_task_arb_mask_msk_tsk_1023_0", .val = cli_dsptchr_cmn_task_arb_reord_task_arb_mask_msk_tsk_1023_0, .parms = get_task_arb_reord_task_arb_mask_msk_tsk_1023_0 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0", .val = cli_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0, .parms = get_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1", .val = cli_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1, .parms = get_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_reord_chn_cfg_chn_mode", .val = cli_dsptchr_cmn_task_arb_reord_reord_chn_cfg_chn_mode, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_reord_cfg_reord_cfg", .val = cli_dsptchr_cmn_task_arb_reord_reord_cfg_reord_cfg, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_reord_bb_cfg_bb_1_cfg", .val = cli_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_1_cfg, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_reord_bb_cfg_bb_1_cfg_rt", .val = cli_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_1_cfg_rt, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_reord_bb_cfg_bb_2_cfg", .val = cli_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_2_cfg, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_reord_bb_cfg_bb_2_cfg_rt", .val = cli_dsptchr_cmn_task_arb_reord_reord_bb_cfg_bb_2_cfg_rt, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_reord_dwrr_cfg_disp_byte_wght", .val = cli_dsptchr_cmn_task_arb_reord_reord_dwrr_cfg_disp_byte_wght, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_cmn_intr_ctrl_isr", .val = cli_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_isr, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_cmn_intr_ctrl_ism", .val = cli_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_ism, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_cmn_intr_ctrl_ier", .val = cli_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_ier, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_cmn_intr_ctrl_itr", .val = cli_dsptchr_cmn_task_arb_reord_cmn_intr_ctrl_itr, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_reord_status_qm_crdt_cntr_sts", .val = cli_dsptchr_cmn_task_arb_reord_reord_status_qm_crdt_cntr_sts, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_reord_status_fifo_full_sts", .val = cli_dsptchr_cmn_task_arb_reord_reord_status_fifo_full_sts, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_reord_status_fifo_almost_full_sts", .val = cli_dsptchr_cmn_task_arb_reord_reord_status_fifo_almost_full_sts, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_reord_status_fifo_empty_sts", .val = cli_dsptchr_cmn_task_arb_reord_reord_status_fifo_empty_sts, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_reord_status_pd_fifo_used_words_01", .val = cli_dsptchr_cmn_task_arb_reord_reord_status_pd_fifo_used_words_01, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_reord_status_pd_fifo_used_words_23", .val = cli_dsptchr_cmn_task_arb_reord_reord_status_pd_fifo_used_words_23, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_reord_status_task_arb_disp0_rg03_req_cntr", .val = cli_dsptchr_cmn_task_arb_reord_reord_status_task_arb_disp0_rg03_req_cntr, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_reord_status_task_arb_disp0_rg47_req_cntr", .val = cli_dsptchr_cmn_task_arb_reord_reord_status_task_arb_disp0_rg47_req_cntr, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_reord_status_task_arb_disp04_pipe_stg1", .val = cli_dsptchr_cmn_task_arb_reord_reord_status_task_arb_disp04_pipe_stg1, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_reord_status_task_arb_disp04_pipe_stg2", .val = cli_dsptchr_cmn_task_arb_reord_reord_status_task_arb_disp04_pipe_stg2, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_reord_status_task_arb_fifos_used_words", .val = cli_dsptchr_cmn_task_arb_reord_reord_status_task_arb_fifos_used_words, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_reord_status_ccc_mod_sts", .val = cli_dsptchr_cmn_task_arb_reord_reord_status_ccc_mod_sts, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "task_arb_reord_clock_gate_control_clk_gate_cntrl", .val = cli_dsptchr_cmn_task_arb_reord_clock_gate_control_clk_gate_cntrl, .parms = get_default };
        selector_table[selector_idx] = (bdmfmon_enum_val_t) BDMFMON_ENUM_LAST;
        BDMFMON_MAKE_CMD(dir, "get", "get", bcm_dsptchr_cmn_cli_get,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
#ifdef HAL_DRV_TEST_ENABLE
    {
        static bdmfmon_enum_val_t enum_table_test_method[] = {
            { .name = "low", .val = ag_drv_cli_test_method_low },
            { .name = "mid", .val = ag_drv_cli_test_method_mid },
            { .name = "high", .val = ag_drv_cli_test_method_high },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_PARM(dir, "test", "test", ag_drv_dsptchr_cmn_cli_test,
            BDMFMON_MAKE_PARM_ENUM("method", "low: 0000, mid: 1000, high: 1111", enum_table_test_method, 0)            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0));
    }
#endif /* #ifdef HAL_DRV_TEST_ENABLE */

#ifdef HAL_DRV_TEST_ENABLE
    {
        static bdmfmon_cmd_parm_t ext_test_default[] = {
            BDMFMON_MAKE_PARM("dsptchr_cmn_id", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name = "task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add", .val = cli_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add, .parms = ext_test_default},
            { .name = "task_arb_reord_task_arb_queue_mapping_pd_rnr_prof", .val = cli_dsptchr_cmn_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof, .parms = ext_test_default},
            { .name = "task_arb_reord_task_arb_load_balancing_free_task", .val = cli_dsptchr_cmn_task_arb_reord_task_arb_load_balancing_free_task, .parms = ext_test_default},
            { .name = "task_arb_reord_task_arb_mask_msk_tsk_1023_0", .val = cli_dsptchr_cmn_task_arb_reord_task_arb_mask_msk_tsk_1023_0, .parms = ext_test_default},
            { .name = "task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0", .val = cli_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0, .parms = ext_test_default},
            { .name = "task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1", .val = cli_dsptchr_cmn_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1, .parms = ext_test_default},
            BDMFMON_ENUM_LAST
        };
        static bdmfmon_enum_val_t enum_table_test_method[] = {
            { .name = "low", .val = ag_drv_cli_test_method_low },
            { .name = "mid", .val = ag_drv_cli_test_method_mid },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_PARM(dir, "ext_test", "ext_test", ag_drv_dsptchr_cmn_cli_ext_test,
            BDMFMON_MAKE_PARM_ENUM("method", "low: 0000, mid: 1000, high: 1111", enum_table_test_method, 0),
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0),
            BDMFMON_MAKE_PARM("start_idx", "array index to start test", BDMFMON_PARM_UNUMBER, BDMFMON_PARM_FLAG_OPTIONAL),
            BDMFMON_MAKE_PARM("stop_idx", "array index to stop test", BDMFMON_PARM_UNUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    }
#endif /* #ifdef HAL_DRV_TEST_ENABLE */

#ifdef HAL_DRV_TEST_ENABLE
    {
        static bdmfmon_enum_val_t enum_table_address[] = {
            { .name = "TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_PD_RNR_PROF_ADD", .val = bdmf_address_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof_add },
            { .name = "TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_PD_RNR_PROF", .val = bdmf_address_task_arb_reord_task_arb_queue_mapping_pd_rnr_prof },
            { .name = "TASK_ARB_REORD_TASK_ARB_QUEUE_MAPPING_RG_PROF_SEL", .val = bdmf_address_task_arb_reord_task_arb_queue_mapping_rg_prof_sel },
            { .name = "TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_1_CFG", .val = bdmf_address_task_arb_reord_task_arb_bb_cfg_bb_1_cfg },
            { .name = "TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_1_CFG_RT", .val = bdmf_address_task_arb_reord_task_arb_bb_cfg_bb_1_cfg_rt },
            { .name = "TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_2_CFG", .val = bdmf_address_task_arb_reord_task_arb_bb_cfg_bb_2_cfg },
            { .name = "TASK_ARB_REORD_TASK_ARB_BB_CFG_BB_2_CFG_RT", .val = bdmf_address_task_arb_reord_task_arb_bb_cfg_bb_2_cfg_rt },
            { .name = "TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_LB_CFG", .val = bdmf_address_task_arb_reord_task_arb_load_balancing_lb_cfg },
            { .name = "TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_RG_AVLABL_TSK", .val = bdmf_address_task_arb_reord_task_arb_load_balancing_rg_avlabl_tsk },
            { .name = "TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_FREE_TASK", .val = bdmf_address_task_arb_reord_task_arb_load_balancing_free_task },
            { .name = "TASK_ARB_REORD_TASK_ARB_LOAD_BALANCING_TASK_EN_DIS", .val = bdmf_address_task_arb_reord_task_arb_load_balancing_task_en_dis },
            { .name = "TASK_ARB_REORD_TASK_ARB_MASK_MSK_TSK_1023_0", .val = bdmf_address_task_arb_reord_task_arb_mask_msk_tsk_1023_0 },
            { .name = "TASK_ARB_REORD_SML_RG_TASK_MASK_TSK_MSK_RNR0", .val = bdmf_address_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr0 },
            { .name = "TASK_ARB_REORD_SML_RG_TASK_MASK_TSK_MSK_RNR1", .val = bdmf_address_task_arb_reord_sml_rg_task_mask_tsk_msk_rnr1 },
            { .name = "TASK_ARB_REORD_REORD_CHN_CFG_CHN_MODE", .val = bdmf_address_task_arb_reord_reord_chn_cfg_chn_mode },
            { .name = "TASK_ARB_REORD_REORD_CFG_REORD_CFG", .val = bdmf_address_task_arb_reord_reord_cfg_reord_cfg },
            { .name = "TASK_ARB_REORD_REORD_BB_CFG_BB_1_CFG", .val = bdmf_address_task_arb_reord_reord_bb_cfg_bb_1_cfg },
            { .name = "TASK_ARB_REORD_REORD_BB_CFG_BB_1_CFG_RT", .val = bdmf_address_task_arb_reord_reord_bb_cfg_bb_1_cfg_rt },
            { .name = "TASK_ARB_REORD_REORD_BB_CFG_BB_2_CFG", .val = bdmf_address_task_arb_reord_reord_bb_cfg_bb_2_cfg },
            { .name = "TASK_ARB_REORD_REORD_BB_CFG_BB_2_CFG_RT", .val = bdmf_address_task_arb_reord_reord_bb_cfg_bb_2_cfg_rt },
            { .name = "TASK_ARB_REORD_REORD_DWRR_CFG_DISP_BYTE_WGHT", .val = bdmf_address_task_arb_reord_reord_dwrr_cfg_disp_byte_wght },
            { .name = "TASK_ARB_REORD_CMN_INTR_CTRL_ISR", .val = bdmf_address_task_arb_reord_cmn_intr_ctrl_isr },
            { .name = "TASK_ARB_REORD_CMN_INTR_CTRL_ISM", .val = bdmf_address_task_arb_reord_cmn_intr_ctrl_ism },
            { .name = "TASK_ARB_REORD_CMN_INTR_CTRL_IER", .val = bdmf_address_task_arb_reord_cmn_intr_ctrl_ier },
            { .name = "TASK_ARB_REORD_CMN_INTR_CTRL_ITR", .val = bdmf_address_task_arb_reord_cmn_intr_ctrl_itr },
            { .name = "TASK_ARB_REORD_REORD_STATUS_QM_CRDT_CNTR_STS", .val = bdmf_address_task_arb_reord_reord_status_qm_crdt_cntr_sts },
            { .name = "TASK_ARB_REORD_REORD_STATUS_FIFO_FULL_STS", .val = bdmf_address_task_arb_reord_reord_status_fifo_full_sts },
            { .name = "TASK_ARB_REORD_REORD_STATUS_FIFO_ALMOST_FULL_STS", .val = bdmf_address_task_arb_reord_reord_status_fifo_almost_full_sts },
            { .name = "TASK_ARB_REORD_REORD_STATUS_FIFO_EMPTY_STS", .val = bdmf_address_task_arb_reord_reord_status_fifo_empty_sts },
            { .name = "TASK_ARB_REORD_REORD_STATUS_PD_FIFO_USED_WORDS_01", .val = bdmf_address_task_arb_reord_reord_status_pd_fifo_used_words_01 },
            { .name = "TASK_ARB_REORD_REORD_STATUS_PD_FIFO_USED_WORDS_23", .val = bdmf_address_task_arb_reord_reord_status_pd_fifo_used_words_23 },
            { .name = "TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP0_RG03_REQ_CNTR", .val = bdmf_address_task_arb_reord_reord_status_task_arb_disp0_rg03_req_cntr },
            { .name = "TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP0_RG47_REQ_CNTR", .val = bdmf_address_task_arb_reord_reord_status_task_arb_disp0_rg47_req_cntr },
            { .name = "TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP04_PIPE_STG1", .val = bdmf_address_task_arb_reord_reord_status_task_arb_disp04_pipe_stg1 },
            { .name = "TASK_ARB_REORD_REORD_STATUS_TASK_ARB_DISP04_PIPE_STG2", .val = bdmf_address_task_arb_reord_reord_status_task_arb_disp04_pipe_stg2 },
            { .name = "TASK_ARB_REORD_REORD_STATUS_TASK_ARB_FIFOS_USED_WORDS", .val = bdmf_address_task_arb_reord_reord_status_task_arb_fifos_used_words },
            { .name = "TASK_ARB_REORD_REORD_STATUS_CCC_MOD_STS", .val = bdmf_address_task_arb_reord_reord_status_ccc_mod_sts },
            { .name = "TASK_ARB_REORD_CLOCK_GATE_CONTROL_CLK_GATE_CNTRL", .val = bdmf_address_task_arb_reord_clock_gate_control_clk_gate_cntrl },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_PARM(dir, "address", "address", bcm_dsptchr_cmn_cli_address,
            BDMFMON_MAKE_PARM_ENUM("method", "method", enum_table_address, 0),
            BDMFMON_MAKE_PARM("index1", "dsptchr_cmn_id", BDMFMON_PARM_UNUMBER, BDMFMON_PARM_FLAG_OPTIONAL),
            BDMFMON_MAKE_PARM("index2", "onu_id/alloc_id/port_id/etc...", BDMFMON_PARM_UNUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    }
#endif /* #ifdef HAL_DRV_TEST_ENABLE */

    return dir;
}
#endif /* #ifdef USE_BDMF_SHELL */
