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
#include "xrdp_drv_bbh_rx_common_ag.h"

#define BLOCK_ADDR_COUNT_BITS 0
#define BLOCK_ADDR_COUNT (1<<BLOCK_ADDR_COUNT_BITS)

bdmf_error_t ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterncfg_set(uint8_t bbh_rx_common_id, uint8_t index, uint8_t location, bdmf_boolean no_drop_en, bdmf_boolean viqclassen, uint8_t viq)
{
    uint32_t reg_bbh_rx_common_bbhrx_filters_patterncfg = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_rx_common_id >= BLOCK_ADDR_COUNT) ||
       (index >= 48) ||
       (location >= _5BITS_MAX_VAL_) ||
       (no_drop_en >= _1BITS_MAX_VAL_) ||
       (viqclassen >= _1BITS_MAX_VAL_) ||
       (viq >= _5BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_bbh_rx_common_bbhrx_filters_patterncfg = RU_FIELD_SET(bbh_rx_common_id, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG, LOCATION, reg_bbh_rx_common_bbhrx_filters_patterncfg, location);
    reg_bbh_rx_common_bbhrx_filters_patterncfg = RU_FIELD_SET(bbh_rx_common_id, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG, NO_DROP_EN, reg_bbh_rx_common_bbhrx_filters_patterncfg, no_drop_en);
    reg_bbh_rx_common_bbhrx_filters_patterncfg = RU_FIELD_SET(bbh_rx_common_id, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG, VIQCLASSEN, reg_bbh_rx_common_bbhrx_filters_patterncfg, viqclassen);
    reg_bbh_rx_common_bbhrx_filters_patterncfg = RU_FIELD_SET(bbh_rx_common_id, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG, VIQ, reg_bbh_rx_common_bbhrx_filters_patterncfg, viq);

    RU_REG_RAM_WRITE(bbh_rx_common_id, index, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG, reg_bbh_rx_common_bbhrx_filters_patterncfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterncfg_get(uint8_t bbh_rx_common_id, uint8_t index, uint8_t *location, bdmf_boolean *no_drop_en, bdmf_boolean *viqclassen, uint8_t *viq)
{
    uint32_t reg_bbh_rx_common_bbhrx_filters_patterncfg;

#ifdef VALIDATE_PARMS
    if (!location || !no_drop_en || !viqclassen || !viq)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_rx_common_id >= BLOCK_ADDR_COUNT) ||
       (index >= 48))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_rx_common_id, index, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG, reg_bbh_rx_common_bbhrx_filters_patterncfg);

    *location = RU_FIELD_GET(bbh_rx_common_id, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG, LOCATION, reg_bbh_rx_common_bbhrx_filters_patterncfg);
    *no_drop_en = RU_FIELD_GET(bbh_rx_common_id, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG, NO_DROP_EN, reg_bbh_rx_common_bbhrx_filters_patterncfg);
    *viqclassen = RU_FIELD_GET(bbh_rx_common_id, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG, VIQCLASSEN, reg_bbh_rx_common_bbhrx_filters_patterncfg);
    *viq = RU_FIELD_GET(bbh_rx_common_id, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG, VIQ, reg_bbh_rx_common_bbhrx_filters_patterncfg);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata4b_set(uint8_t bbh_rx_common_id, uint8_t index, uint32_t patterndata)
{
    uint32_t reg_bbh_rx_common_bbhrx_filters_patterndata4b = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_rx_common_id >= BLOCK_ADDR_COUNT) ||
       (index >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_bbh_rx_common_bbhrx_filters_patterndata4b = RU_FIELD_SET(bbh_rx_common_id, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA4B, PATTERNDATA, reg_bbh_rx_common_bbhrx_filters_patterndata4b, patterndata);

    RU_REG_RAM_WRITE(bbh_rx_common_id, index, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA4B, reg_bbh_rx_common_bbhrx_filters_patterndata4b);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata4b_get(uint8_t bbh_rx_common_id, uint8_t index, uint32_t *patterndata)
{
    uint32_t reg_bbh_rx_common_bbhrx_filters_patterndata4b;

#ifdef VALIDATE_PARMS
    if (!patterndata)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_rx_common_id >= BLOCK_ADDR_COUNT) ||
       (index >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_rx_common_id, index, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA4B, reg_bbh_rx_common_bbhrx_filters_patterndata4b);

    *patterndata = RU_FIELD_GET(bbh_rx_common_id, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA4B, PATTERNDATA, reg_bbh_rx_common_bbhrx_filters_patterndata4b);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask4b_set(uint8_t bbh_rx_common_id, uint8_t index, uint32_t patternmask)
{
    uint32_t reg_bbh_rx_common_bbhrx_filters_patternmask4b = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_rx_common_id >= BLOCK_ADDR_COUNT) ||
       (index >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_bbh_rx_common_bbhrx_filters_patternmask4b = RU_FIELD_SET(bbh_rx_common_id, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK4B, PATTERNMASK, reg_bbh_rx_common_bbhrx_filters_patternmask4b, patternmask);

    RU_REG_RAM_WRITE(bbh_rx_common_id, index, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK4B, reg_bbh_rx_common_bbhrx_filters_patternmask4b);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask4b_get(uint8_t bbh_rx_common_id, uint8_t index, uint32_t *patternmask)
{
    uint32_t reg_bbh_rx_common_bbhrx_filters_patternmask4b;

#ifdef VALIDATE_PARMS
    if (!patternmask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_rx_common_id >= BLOCK_ADDR_COUNT) ||
       (index >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_rx_common_id, index, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK4B, reg_bbh_rx_common_bbhrx_filters_patternmask4b);

    *patternmask = RU_FIELD_GET(bbh_rx_common_id, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK4B, PATTERNMASK, reg_bbh_rx_common_bbhrx_filters_patternmask4b);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata8b_set(uint8_t bbh_rx_common_id, uint8_t index, uint32_t patterndata)
{
    uint32_t reg_bbh_rx_common_bbhrx_filters_patterndata8b = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_rx_common_id >= BLOCK_ADDR_COUNT) ||
       (index >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_bbh_rx_common_bbhrx_filters_patterndata8b = RU_FIELD_SET(bbh_rx_common_id, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA8B, PATTERNDATA, reg_bbh_rx_common_bbhrx_filters_patterndata8b, patterndata);

    RU_REG_RAM_WRITE(bbh_rx_common_id, index, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA8B, reg_bbh_rx_common_bbhrx_filters_patterndata8b);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata8b_get(uint8_t bbh_rx_common_id, uint8_t index, uint32_t *patterndata)
{
    uint32_t reg_bbh_rx_common_bbhrx_filters_patterndata8b;

#ifdef VALIDATE_PARMS
    if (!patterndata)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_rx_common_id >= BLOCK_ADDR_COUNT) ||
       (index >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_rx_common_id, index, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA8B, reg_bbh_rx_common_bbhrx_filters_patterndata8b);

    *patterndata = RU_FIELD_GET(bbh_rx_common_id, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA8B, PATTERNDATA, reg_bbh_rx_common_bbhrx_filters_patterndata8b);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask8b_set(uint8_t bbh_rx_common_id, uint8_t index, uint32_t patternmask)
{
    uint32_t reg_bbh_rx_common_bbhrx_filters_patternmask8b = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_rx_common_id >= BLOCK_ADDR_COUNT) ||
       (index >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_bbh_rx_common_bbhrx_filters_patternmask8b = RU_FIELD_SET(bbh_rx_common_id, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK8B, PATTERNMASK, reg_bbh_rx_common_bbhrx_filters_patternmask8b, patternmask);

    RU_REG_RAM_WRITE(bbh_rx_common_id, index, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK8B, reg_bbh_rx_common_bbhrx_filters_patternmask8b);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask8b_get(uint8_t bbh_rx_common_id, uint8_t index, uint32_t *patternmask)
{
    uint32_t reg_bbh_rx_common_bbhrx_filters_patternmask8b;

#ifdef VALIDATE_PARMS
    if (!patternmask)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_rx_common_id >= BLOCK_ADDR_COUNT) ||
       (index >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_rx_common_id, index, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK8B, reg_bbh_rx_common_bbhrx_filters_patternmask8b);

    *patternmask = RU_FIELD_GET(bbh_rx_common_id, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK8B, PATTERNMASK, reg_bbh_rx_common_bbhrx_filters_patternmask8b);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen4b_set(uint8_t bbh_rx_common_id, uint8_t index, uint32_t patternen4b)
{
    uint32_t reg_bbh_rx_common_bbhrx_filters_patternen4b = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_rx_common_id >= BLOCK_ADDR_COUNT) ||
       (index >= 40))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_bbh_rx_common_bbhrx_filters_patternen4b = RU_FIELD_SET(bbh_rx_common_id, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN4B, PATTERNEN4B, reg_bbh_rx_common_bbhrx_filters_patternen4b, patternen4b);

    RU_REG_RAM_WRITE(bbh_rx_common_id, index, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN4B, reg_bbh_rx_common_bbhrx_filters_patternen4b);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen4b_get(uint8_t bbh_rx_common_id, uint8_t index, uint32_t *patternen4b)
{
    uint32_t reg_bbh_rx_common_bbhrx_filters_patternen4b;

#ifdef VALIDATE_PARMS
    if (!patternen4b)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_rx_common_id >= BLOCK_ADDR_COUNT) ||
       (index >= 40))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_rx_common_id, index, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN4B, reg_bbh_rx_common_bbhrx_filters_patternen4b);

    *patternen4b = RU_FIELD_GET(bbh_rx_common_id, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN4B, PATTERNEN4B, reg_bbh_rx_common_bbhrx_filters_patternen4b);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen8b_set(uint8_t bbh_rx_common_id, uint8_t index, uint16_t patternen8b)
{
    uint32_t reg_bbh_rx_common_bbhrx_filters_patternen8b = 0;

#ifdef VALIDATE_PARMS
    if ((bbh_rx_common_id >= BLOCK_ADDR_COUNT) ||
       (index >= 40))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_bbh_rx_common_bbhrx_filters_patternen8b = RU_FIELD_SET(bbh_rx_common_id, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN8B, PATTERNEN8B, reg_bbh_rx_common_bbhrx_filters_patternen8b, patternen8b);

    RU_REG_RAM_WRITE(bbh_rx_common_id, index, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN8B, reg_bbh_rx_common_bbhrx_filters_patternen8b);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen8b_get(uint8_t bbh_rx_common_id, uint8_t index, uint16_t *patternen8b)
{
    uint32_t reg_bbh_rx_common_bbhrx_filters_patternen8b;

#ifdef VALIDATE_PARMS
    if (!patternen8b)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((bbh_rx_common_id >= BLOCK_ADDR_COUNT) ||
       (index >= 40))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(bbh_rx_common_id, index, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN8B, reg_bbh_rx_common_bbhrx_filters_patternen8b);

    *patternen8b = RU_FIELD_GET(bbh_rx_common_id, BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN8B, PATTERNEN8B, reg_bbh_rx_common_bbhrx_filters_patternen8b);

    return BDMF_ERR_OK;
}

#ifdef USE_BDMF_SHELL

typedef enum
{
    bdmf_address_bbh_rx_common_bbhrx_filters_patterncfg,
    bdmf_address_bbh_rx_common_bbhrx_filters_patterndata4b,
    bdmf_address_bbh_rx_common_bbhrx_filters_patternmask4b,
    bdmf_address_bbh_rx_common_bbhrx_filters_patterndata8b,
    bdmf_address_bbh_rx_common_bbhrx_filters_patternmask8b,
    bdmf_address_bbh_rx_common_bbhrx_filters_patternen4b,
    bdmf_address_bbh_rx_common_bbhrx_filters_patternen8b,
}
bdmf_address;

static int ag_drv_bbh_rx_common_cli_set(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t ag_err;

    switch (parm[0].value.unumber)
    {
    case cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterncfg:
        ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterncfg_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber, parm[5].value.unumber, parm[6].value.unumber);
        break;
    case cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata4b:
        ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata4b_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask4b:
        ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask4b_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata8b:
        ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata8b_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask8b:
        ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask8b_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen4b:
        ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen4b_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen8b:
        ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen8b_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    default:
        ag_err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return ag_err;
}

int bcm_bbh_rx_common_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t ag_err;

    switch (parm[0].value.unumber)
    {
    case cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterncfg:
    {
        uint8_t location;
        bdmf_boolean no_drop_en;
        bdmf_boolean viqclassen;
        uint8_t viq;
        ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterncfg_get(parm[1].value.unumber, parm[2].value.unumber, &location, &no_drop_en, &viqclassen, &viq);
        bdmf_session_print(session, "location = %u = 0x%x\n", location, location);
        bdmf_session_print(session, "no_drop_en = %u = 0x%x\n", no_drop_en, no_drop_en);
        bdmf_session_print(session, "viqclassen = %u = 0x%x\n", viqclassen, viqclassen);
        bdmf_session_print(session, "viq = %u = 0x%x\n", viq, viq);
        break;
    }
    case cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata4b:
    {
        uint32_t patterndata;
        ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata4b_get(parm[1].value.unumber, parm[2].value.unumber, &patterndata);
        bdmf_session_print(session, "patterndata = %u = 0x%x\n", patterndata, patterndata);
        break;
    }
    case cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask4b:
    {
        uint32_t patternmask;
        ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask4b_get(parm[1].value.unumber, parm[2].value.unumber, &patternmask);
        bdmf_session_print(session, "patternmask = %u = 0x%x\n", patternmask, patternmask);
        break;
    }
    case cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata8b:
    {
        uint32_t patterndata;
        ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata8b_get(parm[1].value.unumber, parm[2].value.unumber, &patterndata);
        bdmf_session_print(session, "patterndata = %u = 0x%x\n", patterndata, patterndata);
        break;
    }
    case cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask8b:
    {
        uint32_t patternmask;
        ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask8b_get(parm[1].value.unumber, parm[2].value.unumber, &patternmask);
        bdmf_session_print(session, "patternmask = %u = 0x%x\n", patternmask, patternmask);
        break;
    }
    case cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen4b:
    {
        uint32_t patternen4b;
        ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen4b_get(parm[1].value.unumber, parm[2].value.unumber, &patternen4b);
        bdmf_session_print(session, "patternen4b = %u = 0x%x\n", patternen4b, patternen4b);
        break;
    }
    case cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen8b:
    {
        uint16_t patternen8b;
        ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen8b_get(parm[1].value.unumber, parm[2].value.unumber, &patternen8b);
        bdmf_session_print(session, "patternen8b = %u = 0x%x\n", patternen8b, patternen8b);
        break;
    }
    default:
        ag_err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return ag_err;
}

#ifdef HAL_DRV_TEST_ENABLE
static int ag_drv_bbh_rx_common_cli_test(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_test_method m = parm[0].value.unumber;
    uint8_t bbh_rx_common_id = parm[1].value.unumber;
    bdmf_error_t ag_err = BDMF_ERR_OK;
    uint32_t test_success_cnt = 0;
    uint32_t test_failure_cnt = 0;

    {
        uint8_t index = gtmv(m, 5);
        uint8_t location = gtmv(m, 5);
        bdmf_boolean no_drop_en = gtmv(m, 1);
        bdmf_boolean viqclassen = gtmv(m, 1);
        uint8_t viq = gtmv(m, 5);
        bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterncfg_set(%u %u %u %u %u %u)\n", bbh_rx_common_id, index,
            location, no_drop_en, viqclassen, viq);
        ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterncfg_set(bbh_rx_common_id, index, location, no_drop_en, viqclassen, viq);
        if (!ag_err)
            ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterncfg_get(bbh_rx_common_id, index, &location, &no_drop_en, &viqclassen, &viq);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterncfg_get(%u %u %u %u %u %u)\n", bbh_rx_common_id, index,
                location, no_drop_en, viqclassen, viq);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (location != gtmv(m, 5) || no_drop_en != gtmv(m, 1) || viqclassen != gtmv(m, 1) || viq != gtmv(m, 5))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t index = gtmv(m, 5);
        uint32_t patterndata = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata4b_set(%u %u %u)\n", bbh_rx_common_id, index,
            patterndata);
        ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata4b_set(bbh_rx_common_id, index, patterndata);
        if (!ag_err)
            ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata4b_get(bbh_rx_common_id, index, &patterndata);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata4b_get(%u %u %u)\n", bbh_rx_common_id, index,
                patterndata);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (patterndata != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t index = gtmv(m, 5);
        uint32_t patternmask = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask4b_set(%u %u %u)\n", bbh_rx_common_id, index,
            patternmask);
        ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask4b_set(bbh_rx_common_id, index, patternmask);
        if (!ag_err)
            ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask4b_get(bbh_rx_common_id, index, &patternmask);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask4b_get(%u %u %u)\n", bbh_rx_common_id, index,
                patternmask);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (patternmask != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t index = gtmv(m, 5);
        uint32_t patterndata = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata8b_set(%u %u %u)\n", bbh_rx_common_id, index,
            patterndata);
        ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata8b_set(bbh_rx_common_id, index, patterndata);
        if (!ag_err)
            ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata8b_get(bbh_rx_common_id, index, &patterndata);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata8b_get(%u %u %u)\n", bbh_rx_common_id, index,
                patterndata);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (patterndata != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t index = gtmv(m, 5);
        uint32_t patternmask = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask8b_set(%u %u %u)\n", bbh_rx_common_id, index,
            patternmask);
        ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask8b_set(bbh_rx_common_id, index, patternmask);
        if (!ag_err)
            ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask8b_get(bbh_rx_common_id, index, &patternmask);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask8b_get(%u %u %u)\n", bbh_rx_common_id, index,
                patternmask);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (patternmask != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t index = gtmv(m, 5);
        uint32_t patternen4b = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen4b_set(%u %u %u)\n", bbh_rx_common_id, index,
            patternen4b);
        ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen4b_set(bbh_rx_common_id, index, patternen4b);
        if (!ag_err)
            ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen4b_get(bbh_rx_common_id, index, &patternen4b);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen4b_get(%u %u %u)\n", bbh_rx_common_id, index,
                patternen4b);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (patternen4b != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t index = gtmv(m, 5);
        uint16_t patternen8b = gtmv(m, 16);
        bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen8b_set(%u %u %u)\n", bbh_rx_common_id, index,
            patternen8b);
        ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen8b_set(bbh_rx_common_id, index, patternen8b);
        if (!ag_err)
            ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen8b_get(bbh_rx_common_id, index, &patternen8b);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen8b_get(%u %u %u)\n", bbh_rx_common_id, index,
                patternen8b);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (patternen8b != gtmv(m, 16))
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
static int ag_drv_bbh_rx_common_cli_ext_test(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_test_method m, input_method = parm[0].value.unumber;
    uint8_t bbh_rx_common_id = parm[2].value.unumber;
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
    case cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterncfg:
    {
        uint8_t max_index = 48;
        uint8_t index = gtmv(m, 5);
        uint8_t location = gtmv(m, 5);
        bdmf_boolean no_drop_en = gtmv(m, 1);
        bdmf_boolean viqclassen = gtmv(m, 1);
        uint8_t viq = gtmv(m, 5);

        if ((start_idx >= max_index) || (stop_idx >= max_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (index = 0; index < max_index; index++)
        {
            bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterncfg_set(%u %u %u %u %u %u)\n", bbh_rx_common_id, index,
                location, no_drop_en, viqclassen, viq);
            ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterncfg_set(bbh_rx_common_id, index, location, no_drop_en, viqclassen, viq);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        location = gtmv(m, 5);
        no_drop_en = gtmv(m, 1);
        viqclassen = gtmv(m, 1);
        viq = gtmv(m, 5);

        for (index = start_idx; index <= stop_idx; index++)
        {
            bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterncfg_set(%u %u %u %u %u %u)\n", bbh_rx_common_id, index,
                location, no_drop_en, viqclassen, viq);
            ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterncfg_set(bbh_rx_common_id, index, location, no_drop_en, viqclassen, viq);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (index = 0; index < max_index; index++)
        {
            if (index < start_idx || index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterncfg_get(bbh_rx_common_id, index, &location, &no_drop_en, &viqclassen, &viq);

            bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterncfg_get(%u %u %u %u %u %u)\n", bbh_rx_common_id, index,
                location, no_drop_en, viqclassen, viq);

            if (location != gtmv(m, 5) || no_drop_en != gtmv(m, 1) || viqclassen != gtmv(m, 1) || viq != gtmv(m, 5) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of bbh_rx_common_bbhrx_filters_patterncfg completed. Number of tested entries %u.\n", max_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata4b:
    {
        uint8_t max_index = 32;
        uint8_t index = gtmv(m, 5);
        uint32_t patterndata = gtmv(m, 32);

        if ((start_idx >= max_index) || (stop_idx >= max_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (index = 0; index < max_index; index++)
        {
            bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata4b_set(%u %u %u)\n", bbh_rx_common_id, index,
                patterndata);
            ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata4b_set(bbh_rx_common_id, index, patterndata);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        patterndata = gtmv(m, 32);

        for (index = start_idx; index <= stop_idx; index++)
        {
            bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata4b_set(%u %u %u)\n", bbh_rx_common_id, index,
                patterndata);
            ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata4b_set(bbh_rx_common_id, index, patterndata);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (index = 0; index < max_index; index++)
        {
            if (index < start_idx || index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata4b_get(bbh_rx_common_id, index, &patterndata);

            bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata4b_get(%u %u %u)\n", bbh_rx_common_id, index,
                patterndata);

            if (patterndata != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of bbh_rx_common_bbhrx_filters_patterndata4b completed. Number of tested entries %u.\n", max_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask4b:
    {
        uint8_t max_index = 32;
        uint8_t index = gtmv(m, 5);
        uint32_t patternmask = gtmv(m, 32);

        if ((start_idx >= max_index) || (stop_idx >= max_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (index = 0; index < max_index; index++)
        {
            bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask4b_set(%u %u %u)\n", bbh_rx_common_id, index,
                patternmask);
            ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask4b_set(bbh_rx_common_id, index, patternmask);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        patternmask = gtmv(m, 32);

        for (index = start_idx; index <= stop_idx; index++)
        {
            bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask4b_set(%u %u %u)\n", bbh_rx_common_id, index,
                patternmask);
            ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask4b_set(bbh_rx_common_id, index, patternmask);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (index = 0; index < max_index; index++)
        {
            if (index < start_idx || index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask4b_get(bbh_rx_common_id, index, &patternmask);

            bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask4b_get(%u %u %u)\n", bbh_rx_common_id, index,
                patternmask);

            if (patternmask != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of bbh_rx_common_bbhrx_filters_patternmask4b completed. Number of tested entries %u.\n", max_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata8b:
    {
        uint8_t max_index = 32;
        uint8_t index = gtmv(m, 5);
        uint32_t patterndata = gtmv(m, 32);

        if ((start_idx >= max_index) || (stop_idx >= max_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (index = 0; index < max_index; index++)
        {
            bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata8b_set(%u %u %u)\n", bbh_rx_common_id, index,
                patterndata);
            ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata8b_set(bbh_rx_common_id, index, patterndata);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        patterndata = gtmv(m, 32);

        for (index = start_idx; index <= stop_idx; index++)
        {
            bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata8b_set(%u %u %u)\n", bbh_rx_common_id, index,
                patterndata);
            ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata8b_set(bbh_rx_common_id, index, patterndata);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (index = 0; index < max_index; index++)
        {
            if (index < start_idx || index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata8b_get(bbh_rx_common_id, index, &patterndata);

            bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata8b_get(%u %u %u)\n", bbh_rx_common_id, index,
                patterndata);

            if (patterndata != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of bbh_rx_common_bbhrx_filters_patterndata8b completed. Number of tested entries %u.\n", max_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask8b:
    {
        uint8_t max_index = 32;
        uint8_t index = gtmv(m, 5);
        uint32_t patternmask = gtmv(m, 32);

        if ((start_idx >= max_index) || (stop_idx >= max_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (index = 0; index < max_index; index++)
        {
            bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask8b_set(%u %u %u)\n", bbh_rx_common_id, index,
                patternmask);
            ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask8b_set(bbh_rx_common_id, index, patternmask);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        patternmask = gtmv(m, 32);

        for (index = start_idx; index <= stop_idx; index++)
        {
            bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask8b_set(%u %u %u)\n", bbh_rx_common_id, index,
                patternmask);
            ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask8b_set(bbh_rx_common_id, index, patternmask);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (index = 0; index < max_index; index++)
        {
            if (index < start_idx || index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask8b_get(bbh_rx_common_id, index, &patternmask);

            bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask8b_get(%u %u %u)\n", bbh_rx_common_id, index,
                patternmask);

            if (patternmask != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of bbh_rx_common_bbhrx_filters_patternmask8b completed. Number of tested entries %u.\n", max_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen4b:
    {
        uint8_t max_index = 40;
        uint8_t index = gtmv(m, 5);
        uint32_t patternen4b = gtmv(m, 32);

        if ((start_idx >= max_index) || (stop_idx >= max_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (index = 0; index < max_index; index++)
        {
            bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen4b_set(%u %u %u)\n", bbh_rx_common_id, index,
                patternen4b);
            ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen4b_set(bbh_rx_common_id, index, patternen4b);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        patternen4b = gtmv(m, 32);

        for (index = start_idx; index <= stop_idx; index++)
        {
            bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen4b_set(%u %u %u)\n", bbh_rx_common_id, index,
                patternen4b);
            ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen4b_set(bbh_rx_common_id, index, patternen4b);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (index = 0; index < max_index; index++)
        {
            if (index < start_idx || index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen4b_get(bbh_rx_common_id, index, &patternen4b);

            bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen4b_get(%u %u %u)\n", bbh_rx_common_id, index,
                patternen4b);

            if (patternen4b != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of bbh_rx_common_bbhrx_filters_patternen4b completed. Number of tested entries %u.\n", max_index);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen8b:
    {
        uint8_t max_index = 40;
        uint8_t index = gtmv(m, 5);
        uint16_t patternen8b = gtmv(m, 16);

        if ((start_idx >= max_index) || (stop_idx >= max_index))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_index);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (index = 0; index < max_index; index++)
        {
            bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen8b_set(%u %u %u)\n", bbh_rx_common_id, index,
                patternen8b);
            ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen8b_set(bbh_rx_common_id, index, patternen8b);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        patternen8b = gtmv(m, 16);

        for (index = start_idx; index <= stop_idx; index++)
        {
            bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen8b_set(%u %u %u)\n", bbh_rx_common_id, index,
                patternen8b);
            ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen8b_set(bbh_rx_common_id, index, patternen8b);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", index);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (index = 0; index < max_index; index++)
        {
            if (index < start_idx || index > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen8b_get(bbh_rx_common_id, index, &patternen8b);

            bdmf_session_print(session, "ag_drv_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen8b_get(%u %u %u)\n", bbh_rx_common_id, index,
                patternen8b);

            if (patternen8b != gtmv(m, 16) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", index);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of bbh_rx_common_bbhrx_filters_patternen8b completed. Number of tested entries %u.\n", max_index);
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
static int ag_drv_bbh_rx_common_cli_address(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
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
    case bdmf_address_bbh_rx_common_bbhrx_filters_patterncfg: reg = &RU_REG(BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG); blk = &RU_BLK(BBH_RX_COMMON); break;
    case bdmf_address_bbh_rx_common_bbhrx_filters_patterndata4b: reg = &RU_REG(BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA4B); blk = &RU_BLK(BBH_RX_COMMON); break;
    case bdmf_address_bbh_rx_common_bbhrx_filters_patternmask4b: reg = &RU_REG(BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK4B); blk = &RU_BLK(BBH_RX_COMMON); break;
    case bdmf_address_bbh_rx_common_bbhrx_filters_patterndata8b: reg = &RU_REG(BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA8B); blk = &RU_BLK(BBH_RX_COMMON); break;
    case bdmf_address_bbh_rx_common_bbhrx_filters_patternmask8b: reg = &RU_REG(BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK8B); blk = &RU_BLK(BBH_RX_COMMON); break;
    case bdmf_address_bbh_rx_common_bbhrx_filters_patternen4b: reg = &RU_REG(BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN4B); blk = &RU_BLK(BBH_RX_COMMON); break;
    case bdmf_address_bbh_rx_common_bbhrx_filters_patternen8b: reg = &RU_REG(BBH_RX_COMMON, BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN8B); blk = &RU_BLK(BBH_RX_COMMON); break;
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

bdmfmon_handle_t ag_drv_bbh_rx_common_cli_init(bdmfmon_handle_t root_dir)
{
    bdmfmon_handle_t dir;

    dir = bdmfmon_dir_add(root_dir, "bbh_rx_common", "bbh_rx_common", NULL);
    BUG_ON(dir == NULL);

    {
        static bdmfmon_cmd_parm_t set_bbh_rx_common_bbhrx_filters_patterncfg[] = {
            BDMFMON_MAKE_PARM("bbh_rx_common_id", "bbh_rx_common_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("location", "location", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("no_drop_en", "no_drop_en", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("viqclassen", "viqclassen", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("viq", "viq", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_bbh_rx_common_bbhrx_filters_patterndata4b[] = {
            BDMFMON_MAKE_PARM("bbh_rx_common_id", "bbh_rx_common_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("patterndata", "patterndata", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_bbh_rx_common_bbhrx_filters_patternmask4b[] = {
            BDMFMON_MAKE_PARM("bbh_rx_common_id", "bbh_rx_common_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("patternmask", "patternmask", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_bbh_rx_common_bbhrx_filters_patterndata8b[] = {
            BDMFMON_MAKE_PARM("bbh_rx_common_id", "bbh_rx_common_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("patterndata", "patterndata", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_bbh_rx_common_bbhrx_filters_patternmask8b[] = {
            BDMFMON_MAKE_PARM("bbh_rx_common_id", "bbh_rx_common_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("patternmask", "patternmask", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_bbh_rx_common_bbhrx_filters_patternen4b[] = {
            BDMFMON_MAKE_PARM("bbh_rx_common_id", "bbh_rx_common_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("patternen4b", "patternen4b", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_bbh_rx_common_bbhrx_filters_patternen8b[] = {
            BDMFMON_MAKE_PARM("bbh_rx_common_id", "bbh_rx_common_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("patternen8b", "patternen8b", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[8];
        uint32_t selector_idx = 0;
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "bbh_rx_common_bbhrx_filters_patterncfg", .val = cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterncfg, .parms = set_bbh_rx_common_bbhrx_filters_patterncfg };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "bbh_rx_common_bbhrx_filters_patterndata4b", .val = cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata4b, .parms = set_bbh_rx_common_bbhrx_filters_patterndata4b };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "bbh_rx_common_bbhrx_filters_patternmask4b", .val = cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask4b, .parms = set_bbh_rx_common_bbhrx_filters_patternmask4b };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "bbh_rx_common_bbhrx_filters_patterndata8b", .val = cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata8b, .parms = set_bbh_rx_common_bbhrx_filters_patterndata8b };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "bbh_rx_common_bbhrx_filters_patternmask8b", .val = cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask8b, .parms = set_bbh_rx_common_bbhrx_filters_patternmask8b };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "bbh_rx_common_bbhrx_filters_patternen4b", .val = cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen4b, .parms = set_bbh_rx_common_bbhrx_filters_patternen4b };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "bbh_rx_common_bbhrx_filters_patternen8b", .val = cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen8b, .parms = set_bbh_rx_common_bbhrx_filters_patternen8b };
        selector_table[selector_idx] = (bdmfmon_enum_val_t) BDMFMON_ENUM_LAST;
        BDMFMON_MAKE_CMD(dir, "set", "set", ag_drv_bbh_rx_common_cli_set,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_cmd_parm_t get_bbh_rx_common_bbhrx_filters_patterncfg[] = {
            BDMFMON_MAKE_PARM("bbh_rx_common_id", "bbh_rx_common_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_bbh_rx_common_bbhrx_filters_patterndata4b[] = {
            BDMFMON_MAKE_PARM("bbh_rx_common_id", "bbh_rx_common_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_bbh_rx_common_bbhrx_filters_patternmask4b[] = {
            BDMFMON_MAKE_PARM("bbh_rx_common_id", "bbh_rx_common_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_bbh_rx_common_bbhrx_filters_patterndata8b[] = {
            BDMFMON_MAKE_PARM("bbh_rx_common_id", "bbh_rx_common_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_bbh_rx_common_bbhrx_filters_patternmask8b[] = {
            BDMFMON_MAKE_PARM("bbh_rx_common_id", "bbh_rx_common_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_bbh_rx_common_bbhrx_filters_patternen4b[] = {
            BDMFMON_MAKE_PARM("bbh_rx_common_id", "bbh_rx_common_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_bbh_rx_common_bbhrx_filters_patternen8b[] = {
            BDMFMON_MAKE_PARM("bbh_rx_common_id", "bbh_rx_common_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("index", "index", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[8];
        uint32_t selector_idx = 0;
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "bbh_rx_common_bbhrx_filters_patterncfg", .val = cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterncfg, .parms = get_bbh_rx_common_bbhrx_filters_patterncfg };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "bbh_rx_common_bbhrx_filters_patterndata4b", .val = cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata4b, .parms = get_bbh_rx_common_bbhrx_filters_patterndata4b };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "bbh_rx_common_bbhrx_filters_patternmask4b", .val = cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask4b, .parms = get_bbh_rx_common_bbhrx_filters_patternmask4b };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "bbh_rx_common_bbhrx_filters_patterndata8b", .val = cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata8b, .parms = get_bbh_rx_common_bbhrx_filters_patterndata8b };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "bbh_rx_common_bbhrx_filters_patternmask8b", .val = cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask8b, .parms = get_bbh_rx_common_bbhrx_filters_patternmask8b };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "bbh_rx_common_bbhrx_filters_patternen4b", .val = cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen4b, .parms = get_bbh_rx_common_bbhrx_filters_patternen4b };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "bbh_rx_common_bbhrx_filters_patternen8b", .val = cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen8b, .parms = get_bbh_rx_common_bbhrx_filters_patternen8b };
        selector_table[selector_idx] = (bdmfmon_enum_val_t) BDMFMON_ENUM_LAST;
        BDMFMON_MAKE_CMD(dir, "get", "get", bcm_bbh_rx_common_cli_get,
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
        BDMFMON_MAKE_PARM(dir, "test", "test", ag_drv_bbh_rx_common_cli_test,
            BDMFMON_MAKE_PARM_ENUM("method", "low: 0000, mid: 1000, high: 1111", enum_table_test_method, 0)            BDMFMON_MAKE_PARM("bbh_rx_common_id", "bbh_rx_common_id", BDMFMON_PARM_UNUMBER, 0));
    }
#endif /* #ifdef HAL_DRV_TEST_ENABLE */

#ifdef HAL_DRV_TEST_ENABLE
    {
        static bdmfmon_cmd_parm_t ext_test_default[] = {
            BDMFMON_MAKE_PARM("bbh_rx_common_id", "bbh_rx_common_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name = "bbh_rx_common_bbhrx_filters_patterncfg", .val = cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterncfg, .parms = ext_test_default},
            { .name = "bbh_rx_common_bbhrx_filters_patterndata4b", .val = cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata4b, .parms = ext_test_default},
            { .name = "bbh_rx_common_bbhrx_filters_patternmask4b", .val = cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask4b, .parms = ext_test_default},
            { .name = "bbh_rx_common_bbhrx_filters_patterndata8b", .val = cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patterndata8b, .parms = ext_test_default},
            { .name = "bbh_rx_common_bbhrx_filters_patternmask8b", .val = cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternmask8b, .parms = ext_test_default},
            { .name = "bbh_rx_common_bbhrx_filters_patternen4b", .val = cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen4b, .parms = ext_test_default},
            { .name = "bbh_rx_common_bbhrx_filters_patternen8b", .val = cli_bbh_rx_common_bbh_rx_common_bbhrx_filters_patternen8b, .parms = ext_test_default},
            BDMFMON_ENUM_LAST
        };
        static bdmfmon_enum_val_t enum_table_test_method[] = {
            { .name = "low", .val = ag_drv_cli_test_method_low },
            { .name = "mid", .val = ag_drv_cli_test_method_mid },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_PARM(dir, "ext_test", "ext_test", ag_drv_bbh_rx_common_cli_ext_test,
            BDMFMON_MAKE_PARM_ENUM("method", "low: 0000, mid: 1000, high: 1111", enum_table_test_method, 0),
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0),
            BDMFMON_MAKE_PARM("start_idx", "array index to start test", BDMFMON_PARM_UNUMBER, BDMFMON_PARM_FLAG_OPTIONAL),
            BDMFMON_MAKE_PARM("stop_idx", "array index to stop test", BDMFMON_PARM_UNUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    }
#endif /* #ifdef HAL_DRV_TEST_ENABLE */

#ifdef HAL_DRV_TEST_ENABLE
    {
        static bdmfmon_enum_val_t enum_table_address[] = {
            { .name = "BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG", .val = bdmf_address_bbh_rx_common_bbhrx_filters_patterncfg },
            { .name = "BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA4B", .val = bdmf_address_bbh_rx_common_bbhrx_filters_patterndata4b },
            { .name = "BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK4B", .val = bdmf_address_bbh_rx_common_bbhrx_filters_patternmask4b },
            { .name = "BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA8B", .val = bdmf_address_bbh_rx_common_bbhrx_filters_patterndata8b },
            { .name = "BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK8B", .val = bdmf_address_bbh_rx_common_bbhrx_filters_patternmask8b },
            { .name = "BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN4B", .val = bdmf_address_bbh_rx_common_bbhrx_filters_patternen4b },
            { .name = "BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN8B", .val = bdmf_address_bbh_rx_common_bbhrx_filters_patternen8b },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_PARM(dir, "address", "address", bcm_bbh_rx_common_cli_address,
            BDMFMON_MAKE_PARM_ENUM("method", "method", enum_table_address, 0),
            BDMFMON_MAKE_PARM("index1", "bbh_rx_common_id", BDMFMON_PARM_UNUMBER, BDMFMON_PARM_FLAG_OPTIONAL),
            BDMFMON_MAKE_PARM("index2", "onu_id/alloc_id/port_id/etc...", BDMFMON_PARM_UNUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    }
#endif /* #ifdef HAL_DRV_TEST_ENABLE */

    return dir;
}
#endif /* #ifdef USE_BDMF_SHELL */
