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
#include "xrdp_drv_tcam_ag.h"

#define BLOCK_ADDR_COUNT_BITS 0
#define BLOCK_ADDR_COUNT (1<<BLOCK_ADDR_COUNT_BITS)

bdmf_error_t ag_drv_tcam_cfg_dinm_set(uint8_t tcam_id, uint32_t cfg_dinm, uint32_t ram_line)
{
    uint32_t reg_cfg_dinm = 0;

#ifdef VALIDATE_PARMS
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (cfg_dinm >= 64))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_cfg_dinm = RU_FIELD_SET(tcam_id, TCAM, CFG_DINM, RAM_LINE, reg_cfg_dinm, ram_line);

    RU_REG_RAM_WRITE(tcam_id, cfg_dinm, TCAM, CFG_DINM, reg_cfg_dinm);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_cfg_dinm_get(uint8_t tcam_id, uint32_t cfg_dinm, uint32_t *ram_line)
{
    uint32_t reg_cfg_dinm;

#ifdef VALIDATE_PARMS
    if (!ram_line)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (cfg_dinm >= 64))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(tcam_id, cfg_dinm, TCAM, CFG_DINM, reg_cfg_dinm);

    *ram_line = RU_FIELD_GET(tcam_id, TCAM, CFG_DINM, RAM_LINE, reg_cfg_dinm);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_cfg_blksel_set(uint8_t tcam_id, uint32_t cfg_blksel, uint32_t ram_line)
{
    uint32_t reg_cfg_blksel = 0;

#ifdef VALIDATE_PARMS
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (cfg_blksel >= 2))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_cfg_blksel = RU_FIELD_SET(tcam_id, TCAM, CFG_BLKSEL, RAM_LINE, reg_cfg_blksel, ram_line);

    RU_REG_RAM_WRITE(tcam_id, cfg_blksel, TCAM, CFG_BLKSEL, reg_cfg_blksel);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_cfg_blksel_get(uint8_t tcam_id, uint32_t cfg_blksel, uint32_t *ram_line)
{
    uint32_t reg_cfg_blksel;

#ifdef VALIDATE_PARMS
    if (!ram_line)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (cfg_blksel >= 2))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(tcam_id, cfg_blksel, TCAM, CFG_BLKSEL, reg_cfg_blksel);

    *ram_line = RU_FIELD_GET(tcam_id, TCAM, CFG_BLKSEL, RAM_LINE, reg_cfg_blksel);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_cfg_tm_set(uint8_t tcam_id, uint32_t cfg_tm, uint32_t ram_line)
{
    uint32_t reg_cfg_tm = 0;

#ifdef VALIDATE_PARMS
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (cfg_tm >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_cfg_tm = RU_FIELD_SET(tcam_id, TCAM, CFG_TM, RAM_LINE, reg_cfg_tm, ram_line);

    RU_REG_RAM_WRITE(tcam_id, cfg_tm, TCAM, CFG_TM, reg_cfg_tm);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_cfg_tm_get(uint8_t tcam_id, uint32_t cfg_tm, uint32_t *ram_line)
{
    uint32_t reg_cfg_tm;

#ifdef VALIDATE_PARMS
    if (!ram_line)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (cfg_tm >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(tcam_id, cfg_tm, TCAM, CFG_TM, reg_cfg_tm);

    *ram_line = RU_FIELD_GET(tcam_id, TCAM, CFG_TM, RAM_LINE, reg_cfg_tm);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_counters_searches_get(uint8_t tcam_id, uint32_t counters_searches, uint32_t *cnt)
{
    uint32_t reg_counters_searches;

#ifdef VALIDATE_PARMS
    if (!cnt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (counters_searches >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(tcam_id, counters_searches, TCAM, COUNTERS_SEARCHES, reg_counters_searches);

    *cnt = RU_FIELD_GET(tcam_id, TCAM, COUNTERS_SEARCHES, CNT, reg_counters_searches);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_counters_hits_get(uint8_t tcam_id, uint8_t tcam_idx, uint32_t *cnt)
{
    uint32_t reg_counters_hits;

#ifdef VALIDATE_PARMS
    if (!cnt)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (tcam_idx >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(tcam_id, tcam_idx, TCAM, COUNTERS_HITS, reg_counters_hits);

    *cnt = RU_FIELD_GET(tcam_id, TCAM, COUNTERS_HITS, CNT, reg_counters_hits);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_tcam_mem_indirect_op_set(uint8_t tcam_id, uint8_t cmd)
{
    uint32_t reg_tcam_mem_indirect_op = 0;

#ifdef VALIDATE_PARMS
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (cmd >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_tcam_mem_indirect_op = RU_FIELD_SET(tcam_id, TCAM, TCAM_MEM_INDIRECT_OP, CMD, reg_tcam_mem_indirect_op, cmd);

    RU_REG_WRITE(tcam_id, TCAM, TCAM_MEM_INDIRECT_OP, reg_tcam_mem_indirect_op);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_tcam_mem_indirect_op_get(uint8_t tcam_id, uint8_t *cmd)
{
    uint32_t reg_tcam_mem_indirect_op;

#ifdef VALIDATE_PARMS
    if (!cmd)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((tcam_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(tcam_id, TCAM, TCAM_MEM_INDIRECT_OP, reg_tcam_mem_indirect_op);

    *cmd = RU_FIELD_GET(tcam_id, TCAM, TCAM_MEM_INDIRECT_OP, CMD, reg_tcam_mem_indirect_op);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_tcam_mem_indirect_op_done_get(uint8_t tcam_id, bdmf_boolean *done)
{
    uint32_t reg_tcam_mem_indirect_op_done;

#ifdef VALIDATE_PARMS
    if (!done)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((tcam_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(tcam_id, TCAM, TCAM_MEM_INDIRECT_OP_DONE, reg_tcam_mem_indirect_op_done);

    *done = RU_FIELD_GET(tcam_id, TCAM, TCAM_MEM_INDIRECT_OP_DONE, DONE, reg_tcam_mem_indirect_op_done);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_tcam_mem_indirect_addr_set(uint8_t tcam_id, uint16_t entry_addr, uint8_t mem_id)
{
    uint32_t reg_tcam_mem_indirect_addr = 0;

#ifdef VALIDATE_PARMS
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (entry_addr >= _10BITS_MAX_VAL_) ||
       (mem_id >= _4BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_tcam_mem_indirect_addr = RU_FIELD_SET(tcam_id, TCAM, TCAM_MEM_INDIRECT_ADDR, ENTRY_ADDR, reg_tcam_mem_indirect_addr, entry_addr);
    reg_tcam_mem_indirect_addr = RU_FIELD_SET(tcam_id, TCAM, TCAM_MEM_INDIRECT_ADDR, MEM_ID, reg_tcam_mem_indirect_addr, mem_id);

    RU_REG_WRITE(tcam_id, TCAM, TCAM_MEM_INDIRECT_ADDR, reg_tcam_mem_indirect_addr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_tcam_mem_indirect_addr_get(uint8_t tcam_id, uint16_t *entry_addr, uint8_t *mem_id)
{
    uint32_t reg_tcam_mem_indirect_addr;

#ifdef VALIDATE_PARMS
    if (!entry_addr || !mem_id)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((tcam_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(tcam_id, TCAM, TCAM_MEM_INDIRECT_ADDR, reg_tcam_mem_indirect_addr);

    *entry_addr = RU_FIELD_GET(tcam_id, TCAM, TCAM_MEM_INDIRECT_ADDR, ENTRY_ADDR, reg_tcam_mem_indirect_addr);
    *mem_id = RU_FIELD_GET(tcam_id, TCAM, TCAM_MEM_INDIRECT_ADDR, MEM_ID, reg_tcam_mem_indirect_addr);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_tcam_mem_indirect_valid_in_set(uint8_t tcam_id, uint8_t valid)
{
    uint32_t reg_tcam_mem_indirect_valid_in = 0;

#ifdef VALIDATE_PARMS
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (valid >= _2BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_tcam_mem_indirect_valid_in = RU_FIELD_SET(tcam_id, TCAM, TCAM_MEM_INDIRECT_VALID_IN, VALID, reg_tcam_mem_indirect_valid_in, valid);

    RU_REG_WRITE(tcam_id, TCAM, TCAM_MEM_INDIRECT_VALID_IN, reg_tcam_mem_indirect_valid_in);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_tcam_mem_indirect_valid_in_get(uint8_t tcam_id, uint8_t *valid)
{
    uint32_t reg_tcam_mem_indirect_valid_in;

#ifdef VALIDATE_PARMS
    if (!valid)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((tcam_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(tcam_id, TCAM, TCAM_MEM_INDIRECT_VALID_IN, reg_tcam_mem_indirect_valid_in);

    *valid = RU_FIELD_GET(tcam_id, TCAM, TCAM_MEM_INDIRECT_VALID_IN, VALID, reg_tcam_mem_indirect_valid_in);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_tcam_mem_indirect_valid_out_get(uint8_t tcam_id, uint8_t *valid)
{
    uint32_t reg_tcam_mem_indirect_valid_out;

#ifdef VALIDATE_PARMS
    if (!valid)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((tcam_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(tcam_id, TCAM, TCAM_MEM_INDIRECT_VALID_OUT, reg_tcam_mem_indirect_valid_out);

    *valid = RU_FIELD_GET(tcam_id, TCAM, TCAM_MEM_INDIRECT_VALID_OUT, VALID, reg_tcam_mem_indirect_valid_out);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_tcam_mem_indirect_data_out_get(uint8_t tcam_id, uint8_t indirect_data, uint32_t *value)
{
    uint32_t reg_tcam_mem_indirect_data_out;

#ifdef VALIDATE_PARMS
    if (!value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (indirect_data >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(tcam_id, indirect_data, TCAM, TCAM_MEM_INDIRECT_DATA_OUT, reg_tcam_mem_indirect_data_out);

    *value = RU_FIELD_GET(tcam_id, TCAM, TCAM_MEM_INDIRECT_DATA_OUT, VALUE, reg_tcam_mem_indirect_data_out);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_tcam_mem_indirect_data_in_set(uint8_t tcam_id, uint8_t indirect_data_in, uint32_t value)
{
    uint32_t reg_tcam_mem_indirect_data_in = 0;

#ifdef VALIDATE_PARMS
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (indirect_data_in >= 16))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_tcam_mem_indirect_data_in = RU_FIELD_SET(tcam_id, TCAM, TCAM_MEM_INDIRECT_DATA_IN, VALUE, reg_tcam_mem_indirect_data_in, value);

    RU_REG_RAM_WRITE(tcam_id, indirect_data_in, TCAM, TCAM_MEM_INDIRECT_DATA_IN, reg_tcam_mem_indirect_data_in);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_tcam_mem_indirect_data_in_get(uint8_t tcam_id, uint8_t indirect_data_in, uint32_t *value)
{
    uint32_t reg_tcam_mem_indirect_data_in;

#ifdef VALIDATE_PARMS
    if (!value)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (indirect_data_in >= 16))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(tcam_id, indirect_data_in, TCAM, TCAM_MEM_INDIRECT_DATA_IN, reg_tcam_mem_indirect_data_in);

    *value = RU_FIELD_GET(tcam_id, TCAM, TCAM_MEM_INDIRECT_DATA_IN, VALUE, reg_tcam_mem_indirect_data_in);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_tcam_debug_bus_select_set(uint8_t tcam_id, uint8_t select_module)
{
    uint32_t reg_tcam_debug_bus_select = 0;

#ifdef VALIDATE_PARMS
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (select_module >= _2BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_tcam_debug_bus_select = RU_FIELD_SET(tcam_id, TCAM, TCAM_DEBUG_BUS_SELECT, SELECT_MODULE, reg_tcam_debug_bus_select, select_module);

    RU_REG_WRITE(tcam_id, TCAM, TCAM_DEBUG_BUS_SELECT, reg_tcam_debug_bus_select);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_tcam_debug_bus_select_get(uint8_t tcam_id, uint8_t *select_module)
{
    uint32_t reg_tcam_debug_bus_select;

#ifdef VALIDATE_PARMS
    if (!select_module)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((tcam_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(tcam_id, TCAM, TCAM_DEBUG_BUS_SELECT, reg_tcam_debug_bus_select);

    *select_module = RU_FIELD_GET(tcam_id, TCAM, TCAM_DEBUG_BUS_SELECT, SELECT_MODULE, reg_tcam_debug_bus_select);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_profiles_key_builder_offsets_set(uint8_t tcam_id, uint8_t instance, uint8_t profile_key_builder_offset, uint32_t ram_line)
{
    uint32_t reg_profiles_key_builder_offsets = 0;

#ifdef VALIDATE_PARMS
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (instance >= 4) ||
       (profile_key_builder_offset >= 40))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_profiles_key_builder_offsets = RU_FIELD_SET(tcam_id, TCAM, PROFILES_KEY_BUILDER_OFFSETS, RAM_LINE, reg_profiles_key_builder_offsets, ram_line);

    RU_REG_RAM2_WRITE(tcam_id, instance, profile_key_builder_offset, TCAM, PROFILES_KEY_BUILDER_OFFSETS, reg_profiles_key_builder_offsets);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_profiles_key_builder_offsets_get(uint8_t tcam_id, uint8_t instance, uint8_t profile_key_builder_offset, uint32_t *ram_line)
{
    uint32_t reg_profiles_key_builder_offsets;

#ifdef VALIDATE_PARMS
    if (!ram_line)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (instance >= 4) ||
       (profile_key_builder_offset >= 40))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM2_READ_IN_PLACE(tcam_id, instance, profile_key_builder_offset, TCAM, PROFILES_KEY_BUILDER_OFFSETS, reg_profiles_key_builder_offsets);

    *ram_line = RU_FIELD_GET(tcam_id, TCAM, PROFILES_KEY_BUILDER_OFFSETS, RAM_LINE, reg_profiles_key_builder_offsets);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_profiles_inner_shift_set(uint8_t tcam_id, uint8_t instance, uint8_t profile_inner_shift, uint32_t ram_line)
{
    uint32_t reg_profiles_inner_shift = 0;

#ifdef VALIDATE_PARMS
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (instance >= 4) ||
       (profile_inner_shift >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_profiles_inner_shift = RU_FIELD_SET(tcam_id, TCAM, PROFILES_INNER_SHIFT, RAM_LINE, reg_profiles_inner_shift, ram_line);

    RU_REG_RAM2_WRITE(tcam_id, instance, profile_inner_shift, TCAM, PROFILES_INNER_SHIFT, reg_profiles_inner_shift);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_profiles_inner_shift_get(uint8_t tcam_id, uint8_t instance, uint8_t profile_inner_shift, uint32_t *ram_line)
{
    uint32_t reg_profiles_inner_shift;

#ifdef VALIDATE_PARMS
    if (!ram_line)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (instance >= 4) ||
       (profile_inner_shift >= 32))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM2_READ_IN_PLACE(tcam_id, instance, profile_inner_shift, TCAM, PROFILES_INNER_SHIFT, reg_profiles_inner_shift);

    *ram_line = RU_FIELD_GET(tcam_id, TCAM, PROFILES_INNER_SHIFT, RAM_LINE, reg_profiles_inner_shift);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_profiles_cntxin_sp_id_0_set(uint8_t tcam_id, uint8_t profile_sp_id, uint32_t ram_line)
{
    uint32_t reg_profiles_cntxin_sp_id_0 = 0;

#ifdef VALIDATE_PARMS
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (profile_sp_id >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_profiles_cntxin_sp_id_0 = RU_FIELD_SET(tcam_id, TCAM, PROFILES_CNTXIN_SP_ID_0, RAM_LINE, reg_profiles_cntxin_sp_id_0, ram_line);

    RU_REG_RAM_WRITE(tcam_id, profile_sp_id, TCAM, PROFILES_CNTXIN_SP_ID_0, reg_profiles_cntxin_sp_id_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_profiles_cntxin_sp_id_0_get(uint8_t tcam_id, uint8_t profile_sp_id, uint32_t *ram_line)
{
    uint32_t reg_profiles_cntxin_sp_id_0;

#ifdef VALIDATE_PARMS
    if (!ram_line)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (profile_sp_id >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(tcam_id, profile_sp_id, TCAM, PROFILES_CNTXIN_SP_ID_0, reg_profiles_cntxin_sp_id_0);

    *ram_line = RU_FIELD_GET(tcam_id, TCAM, PROFILES_CNTXIN_SP_ID_0, RAM_LINE, reg_profiles_cntxin_sp_id_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_profiles_cntxin_sp_id_1_set(uint8_t tcam_id, uint8_t profile_sp_id, uint32_t ram_line)
{
    uint32_t reg_profiles_cntxin_sp_id_1 = 0;

#ifdef VALIDATE_PARMS
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (profile_sp_id >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_profiles_cntxin_sp_id_1 = RU_FIELD_SET(tcam_id, TCAM, PROFILES_CNTXIN_SP_ID_1, RAM_LINE, reg_profiles_cntxin_sp_id_1, ram_line);

    RU_REG_RAM_WRITE(tcam_id, profile_sp_id, TCAM, PROFILES_CNTXIN_SP_ID_1, reg_profiles_cntxin_sp_id_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_profiles_cntxin_sp_id_1_get(uint8_t tcam_id, uint8_t profile_sp_id, uint32_t *ram_line)
{
    uint32_t reg_profiles_cntxin_sp_id_1;

#ifdef VALIDATE_PARMS
    if (!ram_line)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (profile_sp_id >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(tcam_id, profile_sp_id, TCAM, PROFILES_CNTXIN_SP_ID_1, reg_profiles_cntxin_sp_id_1);

    *ram_line = RU_FIELD_GET(tcam_id, TCAM, PROFILES_CNTXIN_SP_ID_1, RAM_LINE, reg_profiles_cntxin_sp_id_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_profiles_cntxin_mask_set(uint8_t tcam_id, uint8_t instance, uint8_t profile_cntxin_mask, uint32_t ram_line)
{
    uint32_t reg_profiles_cntxin_mask = 0;

#ifdef VALIDATE_PARMS
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (instance >= 4) ||
       (profile_cntxin_mask >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_profiles_cntxin_mask = RU_FIELD_SET(tcam_id, TCAM, PROFILES_CNTXIN_MASK, RAM_LINE, reg_profiles_cntxin_mask, ram_line);

    RU_REG_RAM2_WRITE(tcam_id, instance, profile_cntxin_mask, TCAM, PROFILES_CNTXIN_MASK, reg_profiles_cntxin_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_profiles_cntxin_mask_get(uint8_t tcam_id, uint8_t instance, uint8_t profile_cntxin_mask, uint32_t *ram_line)
{
    uint32_t reg_profiles_cntxin_mask;

#ifdef VALIDATE_PARMS
    if (!ram_line)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (instance >= 4) ||
       (profile_cntxin_mask >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM2_READ_IN_PLACE(tcam_id, instance, profile_cntxin_mask, TCAM, PROFILES_CNTXIN_MASK, reg_profiles_cntxin_mask);

    *ram_line = RU_FIELD_GET(tcam_id, TCAM, PROFILES_CNTXIN_MASK, RAM_LINE, reg_profiles_cntxin_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_profiles_sp_mask_0_set(uint8_t tcam_id, uint8_t profile_sp_mask, uint32_t ram_line)
{
    uint32_t reg_profiles_sp_mask_0 = 0;

#ifdef VALIDATE_PARMS
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (profile_sp_mask >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_profiles_sp_mask_0 = RU_FIELD_SET(tcam_id, TCAM, PROFILES_SP_MASK_0, RAM_LINE, reg_profiles_sp_mask_0, ram_line);

    RU_REG_RAM_WRITE(tcam_id, profile_sp_mask, TCAM, PROFILES_SP_MASK_0, reg_profiles_sp_mask_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_profiles_sp_mask_0_get(uint8_t tcam_id, uint8_t profile_sp_mask, uint32_t *ram_line)
{
    uint32_t reg_profiles_sp_mask_0;

#ifdef VALIDATE_PARMS
    if (!ram_line)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (profile_sp_mask >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(tcam_id, profile_sp_mask, TCAM, PROFILES_SP_MASK_0, reg_profiles_sp_mask_0);

    *ram_line = RU_FIELD_GET(tcam_id, TCAM, PROFILES_SP_MASK_0, RAM_LINE, reg_profiles_sp_mask_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_profiles_sp_mask_1_set(uint8_t tcam_id, uint8_t profile_sp_mask, uint32_t ram_line)
{
    uint32_t reg_profiles_sp_mask_1 = 0;

#ifdef VALIDATE_PARMS
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (profile_sp_mask >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_profiles_sp_mask_1 = RU_FIELD_SET(tcam_id, TCAM, PROFILES_SP_MASK_1, RAM_LINE, reg_profiles_sp_mask_1, ram_line);

    RU_REG_RAM_WRITE(tcam_id, profile_sp_mask, TCAM, PROFILES_SP_MASK_1, reg_profiles_sp_mask_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_profiles_sp_mask_1_get(uint8_t tcam_id, uint8_t profile_sp_mask, uint32_t *ram_line)
{
    uint32_t reg_profiles_sp_mask_1;

#ifdef VALIDATE_PARMS
    if (!ram_line)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (profile_sp_mask >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(tcam_id, profile_sp_mask, TCAM, PROFILES_SP_MASK_1, reg_profiles_sp_mask_1);

    *ram_line = RU_FIELD_GET(tcam_id, TCAM, PROFILES_SP_MASK_1, RAM_LINE, reg_profiles_sp_mask_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_profiles_sp_mask_2_set(uint8_t tcam_id, uint8_t profile_sp_mask, uint32_t ram_line)
{
    uint32_t reg_profiles_sp_mask_2 = 0;

#ifdef VALIDATE_PARMS
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (profile_sp_mask >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_profiles_sp_mask_2 = RU_FIELD_SET(tcam_id, TCAM, PROFILES_SP_MASK_2, RAM_LINE, reg_profiles_sp_mask_2, ram_line);

    RU_REG_RAM_WRITE(tcam_id, profile_sp_mask, TCAM, PROFILES_SP_MASK_2, reg_profiles_sp_mask_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_profiles_sp_mask_2_get(uint8_t tcam_id, uint8_t profile_sp_mask, uint32_t *ram_line)
{
    uint32_t reg_profiles_sp_mask_2;

#ifdef VALIDATE_PARMS
    if (!ram_line)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (profile_sp_mask >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(tcam_id, profile_sp_mask, TCAM, PROFILES_SP_MASK_2, reg_profiles_sp_mask_2);

    *ram_line = RU_FIELD_GET(tcam_id, TCAM, PROFILES_SP_MASK_2, RAM_LINE, reg_profiles_sp_mask_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_profiles_sp_mask_3_set(uint8_t tcam_id, uint8_t profile_sp_mask, uint32_t ram_line)
{
    uint32_t reg_profiles_sp_mask_3 = 0;

#ifdef VALIDATE_PARMS
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (profile_sp_mask >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_profiles_sp_mask_3 = RU_FIELD_SET(tcam_id, TCAM, PROFILES_SP_MASK_3, RAM_LINE, reg_profiles_sp_mask_3, ram_line);

    RU_REG_RAM_WRITE(tcam_id, profile_sp_mask, TCAM, PROFILES_SP_MASK_3, reg_profiles_sp_mask_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_profiles_sp_mask_3_get(uint8_t tcam_id, uint8_t profile_sp_mask, uint32_t *ram_line)
{
    uint32_t reg_profiles_sp_mask_3;

#ifdef VALIDATE_PARMS
    if (!ram_line)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (profile_sp_mask >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(tcam_id, profile_sp_mask, TCAM, PROFILES_SP_MASK_3, reg_profiles_sp_mask_3);

    *ram_line = RU_FIELD_GET(tcam_id, TCAM, PROFILES_SP_MASK_3, RAM_LINE, reg_profiles_sp_mask_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_profiles_rslt_mux_0_set(uint8_t tcam_id, uint8_t profile_rslt_mux, uint32_t ram_line)
{
    uint32_t reg_profiles_rslt_mux_0 = 0;

#ifdef VALIDATE_PARMS
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (profile_rslt_mux >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_profiles_rslt_mux_0 = RU_FIELD_SET(tcam_id, TCAM, PROFILES_RSLT_MUX_0, RAM_LINE, reg_profiles_rslt_mux_0, ram_line);

    RU_REG_RAM_WRITE(tcam_id, profile_rslt_mux, TCAM, PROFILES_RSLT_MUX_0, reg_profiles_rslt_mux_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_profiles_rslt_mux_0_get(uint8_t tcam_id, uint8_t profile_rslt_mux, uint32_t *ram_line)
{
    uint32_t reg_profiles_rslt_mux_0;

#ifdef VALIDATE_PARMS
    if (!ram_line)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (profile_rslt_mux >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(tcam_id, profile_rslt_mux, TCAM, PROFILES_RSLT_MUX_0, reg_profiles_rslt_mux_0);

    *ram_line = RU_FIELD_GET(tcam_id, TCAM, PROFILES_RSLT_MUX_0, RAM_LINE, reg_profiles_rslt_mux_0);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_profiles_rslt_mux_1_set(uint8_t tcam_id, uint8_t profile_rslt_mux, uint32_t ram_line)
{
    uint32_t reg_profiles_rslt_mux_1 = 0;

#ifdef VALIDATE_PARMS
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (profile_rslt_mux >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_profiles_rslt_mux_1 = RU_FIELD_SET(tcam_id, TCAM, PROFILES_RSLT_MUX_1, RAM_LINE, reg_profiles_rslt_mux_1, ram_line);

    RU_REG_RAM_WRITE(tcam_id, profile_rslt_mux, TCAM, PROFILES_RSLT_MUX_1, reg_profiles_rslt_mux_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_profiles_rslt_mux_1_get(uint8_t tcam_id, uint8_t profile_rslt_mux, uint32_t *ram_line)
{
    uint32_t reg_profiles_rslt_mux_1;

#ifdef VALIDATE_PARMS
    if (!ram_line)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (profile_rslt_mux >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(tcam_id, profile_rslt_mux, TCAM, PROFILES_RSLT_MUX_1, reg_profiles_rslt_mux_1);

    *ram_line = RU_FIELD_GET(tcam_id, TCAM, PROFILES_RSLT_MUX_1, RAM_LINE, reg_profiles_rslt_mux_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_profiles_rslt_mux_2_set(uint8_t tcam_id, uint8_t profile_rslt_mux, uint32_t ram_line)
{
    uint32_t reg_profiles_rslt_mux_2 = 0;

#ifdef VALIDATE_PARMS
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (profile_rslt_mux >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_profiles_rslt_mux_2 = RU_FIELD_SET(tcam_id, TCAM, PROFILES_RSLT_MUX_2, RAM_LINE, reg_profiles_rslt_mux_2, ram_line);

    RU_REG_RAM_WRITE(tcam_id, profile_rslt_mux, TCAM, PROFILES_RSLT_MUX_2, reg_profiles_rslt_mux_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_profiles_rslt_mux_2_get(uint8_t tcam_id, uint8_t profile_rslt_mux, uint32_t *ram_line)
{
    uint32_t reg_profiles_rslt_mux_2;

#ifdef VALIDATE_PARMS
    if (!ram_line)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (profile_rslt_mux >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(tcam_id, profile_rslt_mux, TCAM, PROFILES_RSLT_MUX_2, reg_profiles_rslt_mux_2);

    *ram_line = RU_FIELD_GET(tcam_id, TCAM, PROFILES_RSLT_MUX_2, RAM_LINE, reg_profiles_rslt_mux_2);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_profiles_rslt_mux_3_set(uint8_t tcam_id, uint8_t profile_rslt_mux, uint32_t ram_line)
{
    uint32_t reg_profiles_rslt_mux_3 = 0;

#ifdef VALIDATE_PARMS
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (profile_rslt_mux >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_profiles_rslt_mux_3 = RU_FIELD_SET(tcam_id, TCAM, PROFILES_RSLT_MUX_3, RAM_LINE, reg_profiles_rslt_mux_3, ram_line);

    RU_REG_RAM_WRITE(tcam_id, profile_rslt_mux, TCAM, PROFILES_RSLT_MUX_3, reg_profiles_rslt_mux_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_profiles_rslt_mux_3_get(uint8_t tcam_id, uint8_t profile_rslt_mux, uint32_t *ram_line)
{
    uint32_t reg_profiles_rslt_mux_3;

#ifdef VALIDATE_PARMS
    if (!ram_line)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (profile_rslt_mux >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(tcam_id, profile_rslt_mux, TCAM, PROFILES_RSLT_MUX_3, reg_profiles_rslt_mux_3);

    *ram_line = RU_FIELD_GET(tcam_id, TCAM, PROFILES_RSLT_MUX_3, RAM_LINE, reg_profiles_rslt_mux_3);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_profiles_rslt_builder_set(uint8_t tcam_id, uint8_t instance, uint8_t profile_rslt_builder, uint32_t ram_line)
{
    uint32_t reg_profiles_rslt_builder = 0;

#ifdef VALIDATE_PARMS
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (instance >= 4) ||
       (profile_rslt_builder >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_profiles_rslt_builder = RU_FIELD_SET(tcam_id, TCAM, PROFILES_RSLT_BUILDER, RAM_LINE, reg_profiles_rslt_builder, ram_line);

    RU_REG_RAM2_WRITE(tcam_id, instance, profile_rslt_builder, TCAM, PROFILES_RSLT_BUILDER, reg_profiles_rslt_builder);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_profiles_rslt_builder_get(uint8_t tcam_id, uint8_t instance, uint8_t profile_rslt_builder, uint32_t *ram_line)
{
    uint32_t reg_profiles_rslt_builder;

#ifdef VALIDATE_PARMS
    if (!ram_line)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (instance >= 4) ||
       (profile_rslt_builder >= 8))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM2_READ_IN_PLACE(tcam_id, instance, profile_rslt_builder, TCAM, PROFILES_RSLT_BUILDER, reg_profiles_rslt_builder);

    *ram_line = RU_FIELD_GET(tcam_id, TCAM, PROFILES_RSLT_BUILDER, RAM_LINE, reg_profiles_rslt_builder);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_profiles_tcam_concat_set(uint8_t tcam_id, uint8_t profile_tcam_concat, uint16_t en)
{
    uint32_t reg_profiles_tcam_concat = 0;

#ifdef VALIDATE_PARMS
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (profile_tcam_concat >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_profiles_tcam_concat = RU_FIELD_SET(tcam_id, TCAM, PROFILES_TCAM_CONCAT, EN, reg_profiles_tcam_concat, en);

    RU_REG_RAM_WRITE(tcam_id, profile_tcam_concat, TCAM, PROFILES_TCAM_CONCAT, reg_profiles_tcam_concat);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_tcam_profiles_tcam_concat_get(uint8_t tcam_id, uint8_t profile_tcam_concat, uint16_t *en)
{
    uint32_t reg_profiles_tcam_concat;

#ifdef VALIDATE_PARMS
    if (!en)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((tcam_id >= BLOCK_ADDR_COUNT) ||
       (profile_tcam_concat >= 4))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(tcam_id, profile_tcam_concat, TCAM, PROFILES_TCAM_CONCAT, reg_profiles_tcam_concat);

    *en = RU_FIELD_GET(tcam_id, TCAM, PROFILES_TCAM_CONCAT, EN, reg_profiles_tcam_concat);

    return BDMF_ERR_OK;
}

#ifdef USE_BDMF_SHELL

typedef enum
{
    bdmf_address_cfg_dinm,
    bdmf_address_cfg_blksel,
    bdmf_address_cfg_tm,
    bdmf_address_counters_searches,
    bdmf_address_counters_hits,
    bdmf_address_tcam_mem_indirect_op,
    bdmf_address_tcam_mem_indirect_op_done,
    bdmf_address_tcam_mem_indirect_addr,
    bdmf_address_tcam_mem_indirect_valid_in,
    bdmf_address_tcam_mem_indirect_valid_out,
    bdmf_address_tcam_mem_indirect_data_out,
    bdmf_address_tcam_mem_indirect_data_in,
    bdmf_address_tcam_debug_bus_select,
    bdmf_address_profiles_key_builder_offsets,
    bdmf_address_profiles_inner_shift,
    bdmf_address_profiles_cntxin_sp_id_0,
    bdmf_address_profiles_cntxin_sp_id_1,
    bdmf_address_profiles_cntxin_mask,
    bdmf_address_profiles_sp_mask_0,
    bdmf_address_profiles_sp_mask_1,
    bdmf_address_profiles_sp_mask_2,
    bdmf_address_profiles_sp_mask_3,
    bdmf_address_profiles_rslt_mux_0,
    bdmf_address_profiles_rslt_mux_1,
    bdmf_address_profiles_rslt_mux_2,
    bdmf_address_profiles_rslt_mux_3,
    bdmf_address_profiles_rslt_builder,
    bdmf_address_profiles_tcam_concat,
}
bdmf_address;

static int ag_drv_tcam_cli_set(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t ag_err;

    switch (parm[0].value.unumber)
    {
    case cli_tcam_cfg_dinm:
        ag_err = ag_drv_tcam_cfg_dinm_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_tcam_cfg_blksel:
        ag_err = ag_drv_tcam_cfg_blksel_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_tcam_cfg_tm:
        ag_err = ag_drv_tcam_cfg_tm_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_tcam_tcam_mem_indirect_op:
        ag_err = ag_drv_tcam_tcam_mem_indirect_op_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_tcam_tcam_mem_indirect_addr:
        ag_err = ag_drv_tcam_tcam_mem_indirect_addr_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_tcam_tcam_mem_indirect_valid_in:
        ag_err = ag_drv_tcam_tcam_mem_indirect_valid_in_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_tcam_tcam_mem_indirect_data_in:
        ag_err = ag_drv_tcam_tcam_mem_indirect_data_in_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_tcam_tcam_debug_bus_select:
        ag_err = ag_drv_tcam_tcam_debug_bus_select_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_tcam_profiles_key_builder_offsets:
        ag_err = ag_drv_tcam_profiles_key_builder_offsets_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case cli_tcam_profiles_inner_shift:
        ag_err = ag_drv_tcam_profiles_inner_shift_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case cli_tcam_profiles_cntxin_sp_id_0:
        ag_err = ag_drv_tcam_profiles_cntxin_sp_id_0_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_tcam_profiles_cntxin_sp_id_1:
        ag_err = ag_drv_tcam_profiles_cntxin_sp_id_1_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_tcam_profiles_cntxin_mask:
        ag_err = ag_drv_tcam_profiles_cntxin_mask_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case cli_tcam_profiles_sp_mask_0:
        ag_err = ag_drv_tcam_profiles_sp_mask_0_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_tcam_profiles_sp_mask_1:
        ag_err = ag_drv_tcam_profiles_sp_mask_1_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_tcam_profiles_sp_mask_2:
        ag_err = ag_drv_tcam_profiles_sp_mask_2_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_tcam_profiles_sp_mask_3:
        ag_err = ag_drv_tcam_profiles_sp_mask_3_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_tcam_profiles_rslt_mux_0:
        ag_err = ag_drv_tcam_profiles_rslt_mux_0_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_tcam_profiles_rslt_mux_1:
        ag_err = ag_drv_tcam_profiles_rslt_mux_1_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_tcam_profiles_rslt_mux_2:
        ag_err = ag_drv_tcam_profiles_rslt_mux_2_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_tcam_profiles_rslt_mux_3:
        ag_err = ag_drv_tcam_profiles_rslt_mux_3_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_tcam_profiles_rslt_builder:
        ag_err = ag_drv_tcam_profiles_rslt_builder_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case cli_tcam_profiles_tcam_concat:
        ag_err = ag_drv_tcam_profiles_tcam_concat_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    default:
        ag_err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return ag_err;
}

int bcm_tcam_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t ag_err;

    switch (parm[0].value.unumber)
    {
    case cli_tcam_cfg_dinm:
    {
        uint32_t ram_line;
        ag_err = ag_drv_tcam_cfg_dinm_get(parm[1].value.unumber, parm[2].value.unumber, &ram_line);
        bdmf_session_print(session, "ram_line = %u = 0x%x\n", ram_line, ram_line);
        break;
    }
    case cli_tcam_cfg_blksel:
    {
        uint32_t ram_line;
        ag_err = ag_drv_tcam_cfg_blksel_get(parm[1].value.unumber, parm[2].value.unumber, &ram_line);
        bdmf_session_print(session, "ram_line = %u = 0x%x\n", ram_line, ram_line);
        break;
    }
    case cli_tcam_cfg_tm:
    {
        uint32_t ram_line;
        ag_err = ag_drv_tcam_cfg_tm_get(parm[1].value.unumber, parm[2].value.unumber, &ram_line);
        bdmf_session_print(session, "ram_line = %u = 0x%x\n", ram_line, ram_line);
        break;
    }
    case cli_tcam_counters_searches:
    {
        uint32_t cnt;
        ag_err = ag_drv_tcam_counters_searches_get(parm[1].value.unumber, parm[2].value.unumber, &cnt);
        bdmf_session_print(session, "cnt = %u = 0x%x\n", cnt, cnt);
        break;
    }
    case cli_tcam_counters_hits:
    {
        uint32_t cnt;
        ag_err = ag_drv_tcam_counters_hits_get(parm[1].value.unumber, parm[2].value.unumber, &cnt);
        bdmf_session_print(session, "cnt = %u = 0x%x\n", cnt, cnt);
        break;
    }
    case cli_tcam_tcam_mem_indirect_op:
    {
        uint8_t cmd;
        ag_err = ag_drv_tcam_tcam_mem_indirect_op_get(parm[1].value.unumber, &cmd);
        bdmf_session_print(session, "cmd = %u = 0x%x\n", cmd, cmd);
        break;
    }
    case cli_tcam_tcam_mem_indirect_op_done:
    {
        bdmf_boolean done;
        ag_err = ag_drv_tcam_tcam_mem_indirect_op_done_get(parm[1].value.unumber, &done);
        bdmf_session_print(session, "done = %u = 0x%x\n", done, done);
        break;
    }
    case cli_tcam_tcam_mem_indirect_addr:
    {
        uint16_t entry_addr;
        uint8_t mem_id;
        ag_err = ag_drv_tcam_tcam_mem_indirect_addr_get(parm[1].value.unumber, &entry_addr, &mem_id);
        bdmf_session_print(session, "entry_addr = %u = 0x%x\n", entry_addr, entry_addr);
        bdmf_session_print(session, "mem_id = %u = 0x%x\n", mem_id, mem_id);
        break;
    }
    case cli_tcam_tcam_mem_indirect_valid_in:
    {
        uint8_t valid;
        ag_err = ag_drv_tcam_tcam_mem_indirect_valid_in_get(parm[1].value.unumber, &valid);
        bdmf_session_print(session, "valid = %u = 0x%x\n", valid, valid);
        break;
    }
    case cli_tcam_tcam_mem_indirect_valid_out:
    {
        uint8_t valid;
        ag_err = ag_drv_tcam_tcam_mem_indirect_valid_out_get(parm[1].value.unumber, &valid);
        bdmf_session_print(session, "valid = %u = 0x%x\n", valid, valid);
        break;
    }
    case cli_tcam_tcam_mem_indirect_data_out:
    {
        uint32_t value;
        ag_err = ag_drv_tcam_tcam_mem_indirect_data_out_get(parm[1].value.unumber, parm[2].value.unumber, &value);
        bdmf_session_print(session, "value = %u = 0x%x\n", value, value);
        break;
    }
    case cli_tcam_tcam_mem_indirect_data_in:
    {
        uint32_t value;
        ag_err = ag_drv_tcam_tcam_mem_indirect_data_in_get(parm[1].value.unumber, parm[2].value.unumber, &value);
        bdmf_session_print(session, "value = %u = 0x%x\n", value, value);
        break;
    }
    case cli_tcam_tcam_debug_bus_select:
    {
        uint8_t select_module;
        ag_err = ag_drv_tcam_tcam_debug_bus_select_get(parm[1].value.unumber, &select_module);
        bdmf_session_print(session, "select_module = %u = 0x%x\n", select_module, select_module);
        break;
    }
    case cli_tcam_profiles_key_builder_offsets:
    {
        uint32_t ram_line;
        ag_err = ag_drv_tcam_profiles_key_builder_offsets_get(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, &ram_line);
        bdmf_session_print(session, "ram_line = %u = 0x%x\n", ram_line, ram_line);
        break;
    }
    case cli_tcam_profiles_inner_shift:
    {
        uint32_t ram_line;
        ag_err = ag_drv_tcam_profiles_inner_shift_get(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, &ram_line);
        bdmf_session_print(session, "ram_line = %u = 0x%x\n", ram_line, ram_line);
        break;
    }
    case cli_tcam_profiles_cntxin_sp_id_0:
    {
        uint32_t ram_line;
        ag_err = ag_drv_tcam_profiles_cntxin_sp_id_0_get(parm[1].value.unumber, parm[2].value.unumber, &ram_line);
        bdmf_session_print(session, "ram_line = %u = 0x%x\n", ram_line, ram_line);
        break;
    }
    case cli_tcam_profiles_cntxin_sp_id_1:
    {
        uint32_t ram_line;
        ag_err = ag_drv_tcam_profiles_cntxin_sp_id_1_get(parm[1].value.unumber, parm[2].value.unumber, &ram_line);
        bdmf_session_print(session, "ram_line = %u = 0x%x\n", ram_line, ram_line);
        break;
    }
    case cli_tcam_profiles_cntxin_mask:
    {
        uint32_t ram_line;
        ag_err = ag_drv_tcam_profiles_cntxin_mask_get(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, &ram_line);
        bdmf_session_print(session, "ram_line = %u = 0x%x\n", ram_line, ram_line);
        break;
    }
    case cli_tcam_profiles_sp_mask_0:
    {
        uint32_t ram_line;
        ag_err = ag_drv_tcam_profiles_sp_mask_0_get(parm[1].value.unumber, parm[2].value.unumber, &ram_line);
        bdmf_session_print(session, "ram_line = %u = 0x%x\n", ram_line, ram_line);
        break;
    }
    case cli_tcam_profiles_sp_mask_1:
    {
        uint32_t ram_line;
        ag_err = ag_drv_tcam_profiles_sp_mask_1_get(parm[1].value.unumber, parm[2].value.unumber, &ram_line);
        bdmf_session_print(session, "ram_line = %u = 0x%x\n", ram_line, ram_line);
        break;
    }
    case cli_tcam_profiles_sp_mask_2:
    {
        uint32_t ram_line;
        ag_err = ag_drv_tcam_profiles_sp_mask_2_get(parm[1].value.unumber, parm[2].value.unumber, &ram_line);
        bdmf_session_print(session, "ram_line = %u = 0x%x\n", ram_line, ram_line);
        break;
    }
    case cli_tcam_profiles_sp_mask_3:
    {
        uint32_t ram_line;
        ag_err = ag_drv_tcam_profiles_sp_mask_3_get(parm[1].value.unumber, parm[2].value.unumber, &ram_line);
        bdmf_session_print(session, "ram_line = %u = 0x%x\n", ram_line, ram_line);
        break;
    }
    case cli_tcam_profiles_rslt_mux_0:
    {
        uint32_t ram_line;
        ag_err = ag_drv_tcam_profiles_rslt_mux_0_get(parm[1].value.unumber, parm[2].value.unumber, &ram_line);
        bdmf_session_print(session, "ram_line = %u = 0x%x\n", ram_line, ram_line);
        break;
    }
    case cli_tcam_profiles_rslt_mux_1:
    {
        uint32_t ram_line;
        ag_err = ag_drv_tcam_profiles_rslt_mux_1_get(parm[1].value.unumber, parm[2].value.unumber, &ram_line);
        bdmf_session_print(session, "ram_line = %u = 0x%x\n", ram_line, ram_line);
        break;
    }
    case cli_tcam_profiles_rslt_mux_2:
    {
        uint32_t ram_line;
        ag_err = ag_drv_tcam_profiles_rslt_mux_2_get(parm[1].value.unumber, parm[2].value.unumber, &ram_line);
        bdmf_session_print(session, "ram_line = %u = 0x%x\n", ram_line, ram_line);
        break;
    }
    case cli_tcam_profiles_rslt_mux_3:
    {
        uint32_t ram_line;
        ag_err = ag_drv_tcam_profiles_rslt_mux_3_get(parm[1].value.unumber, parm[2].value.unumber, &ram_line);
        bdmf_session_print(session, "ram_line = %u = 0x%x\n", ram_line, ram_line);
        break;
    }
    case cli_tcam_profiles_rslt_builder:
    {
        uint32_t ram_line;
        ag_err = ag_drv_tcam_profiles_rslt_builder_get(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, &ram_line);
        bdmf_session_print(session, "ram_line = %u = 0x%x\n", ram_line, ram_line);
        break;
    }
    case cli_tcam_profiles_tcam_concat:
    {
        uint16_t en;
        ag_err = ag_drv_tcam_profiles_tcam_concat_get(parm[1].value.unumber, parm[2].value.unumber, &en);
        bdmf_session_print(session, "en = %u = 0x%x\n", en, en);
        break;
    }
    default:
        ag_err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return ag_err;
}

#ifdef HAL_DRV_TEST_ENABLE
static int ag_drv_tcam_cli_test(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_test_method m = parm[0].value.unumber;
    uint8_t tcam_id = parm[1].value.unumber;
    bdmf_error_t ag_err = BDMF_ERR_OK;
    uint32_t test_success_cnt = 0;
    uint32_t test_failure_cnt = 0;

    {
        uint32_t cfg_dinm = gtmv(m, 6);
        uint32_t ram_line = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_tcam_cfg_dinm_set(%u %u %u)\n", tcam_id, cfg_dinm,
            ram_line);
        ag_err = ag_drv_tcam_cfg_dinm_set(tcam_id, cfg_dinm, ram_line);
        if (!ag_err)
            ag_err = ag_drv_tcam_cfg_dinm_get(tcam_id, cfg_dinm, &ram_line);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_tcam_cfg_dinm_get(%u %u %u)\n", tcam_id, cfg_dinm,
                ram_line);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (ram_line != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t cfg_blksel = gtmv(m, 1);
        uint32_t ram_line = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_tcam_cfg_blksel_set(%u %u %u)\n", tcam_id, cfg_blksel,
            ram_line);
        ag_err = ag_drv_tcam_cfg_blksel_set(tcam_id, cfg_blksel, ram_line);
        if (!ag_err)
            ag_err = ag_drv_tcam_cfg_blksel_get(tcam_id, cfg_blksel, &ram_line);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_tcam_cfg_blksel_get(%u %u %u)\n", tcam_id, cfg_blksel,
                ram_line);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (ram_line != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t cfg_tm = gtmv(m, 3);
        uint32_t ram_line = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_tcam_cfg_tm_set(%u %u %u)\n", tcam_id, cfg_tm,
            ram_line);
        ag_err = ag_drv_tcam_cfg_tm_set(tcam_id, cfg_tm, ram_line);
        if (!ag_err)
            ag_err = ag_drv_tcam_cfg_tm_get(tcam_id, cfg_tm, &ram_line);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_tcam_cfg_tm_get(%u %u %u)\n", tcam_id, cfg_tm,
                ram_line);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (ram_line != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t counters_searches = gtmv(m, 2);
        uint32_t cnt = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_tcam_counters_searches_get(tcam_id, counters_searches, &cnt);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_tcam_counters_searches_get(%u %u %u)\n", tcam_id, counters_searches,
                cnt);
        }
    }

    {
        uint8_t tcam_idx = gtmv(m, 2);
        uint32_t cnt = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_tcam_counters_hits_get(tcam_id, tcam_idx, &cnt);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_tcam_counters_hits_get(%u %u %u)\n", tcam_id, tcam_idx,
                cnt);
        }
    }

    {
        uint8_t cmd = gtmv(m, 4);
        bdmf_session_print(session, "ag_drv_tcam_tcam_mem_indirect_op_set(%u %u)\n", tcam_id,
            cmd);
        ag_err = ag_drv_tcam_tcam_mem_indirect_op_set(tcam_id, cmd);
        if (!ag_err)
            ag_err = ag_drv_tcam_tcam_mem_indirect_op_get(tcam_id, &cmd);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_tcam_tcam_mem_indirect_op_get(%u %u)\n", tcam_id,
                cmd);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (cmd != gtmv(m, 4))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        bdmf_boolean done = gtmv(m, 1);
        if (!ag_err)
            ag_err = ag_drv_tcam_tcam_mem_indirect_op_done_get(tcam_id, &done);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_tcam_tcam_mem_indirect_op_done_get(%u %u)\n", tcam_id,
                done);
        }
    }

    {
        uint16_t entry_addr = gtmv(m, 10);
        uint8_t mem_id = gtmv(m, 4);
        bdmf_session_print(session, "ag_drv_tcam_tcam_mem_indirect_addr_set(%u %u %u)\n", tcam_id,
            entry_addr, mem_id);
        ag_err = ag_drv_tcam_tcam_mem_indirect_addr_set(tcam_id, entry_addr, mem_id);
        if (!ag_err)
            ag_err = ag_drv_tcam_tcam_mem_indirect_addr_get(tcam_id, &entry_addr, &mem_id);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_tcam_tcam_mem_indirect_addr_get(%u %u %u)\n", tcam_id,
                entry_addr, mem_id);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (entry_addr != gtmv(m, 10) || mem_id != gtmv(m, 4))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t valid = gtmv(m, 2);
        bdmf_session_print(session, "ag_drv_tcam_tcam_mem_indirect_valid_in_set(%u %u)\n", tcam_id,
            valid);
        ag_err = ag_drv_tcam_tcam_mem_indirect_valid_in_set(tcam_id, valid);
        if (!ag_err)
            ag_err = ag_drv_tcam_tcam_mem_indirect_valid_in_get(tcam_id, &valid);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_tcam_tcam_mem_indirect_valid_in_get(%u %u)\n", tcam_id,
                valid);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (valid != gtmv(m, 2))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t valid = gtmv(m, 2);
        if (!ag_err)
            ag_err = ag_drv_tcam_tcam_mem_indirect_valid_out_get(tcam_id, &valid);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_tcam_tcam_mem_indirect_valid_out_get(%u %u)\n", tcam_id,
                valid);
        }
    }

    {
        uint8_t indirect_data = gtmv(m, 3);
        uint32_t value = gtmv(m, 32);
        if (!ag_err)
            ag_err = ag_drv_tcam_tcam_mem_indirect_data_out_get(tcam_id, indirect_data, &value);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_tcam_tcam_mem_indirect_data_out_get(%u %u %u)\n", tcam_id, indirect_data,
                value);
        }
    }

    {
        uint8_t indirect_data_in = gtmv(m, 4);
        uint32_t value = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_tcam_tcam_mem_indirect_data_in_set(%u %u %u)\n", tcam_id, indirect_data_in,
            value);
        ag_err = ag_drv_tcam_tcam_mem_indirect_data_in_set(tcam_id, indirect_data_in, value);
        if (!ag_err)
            ag_err = ag_drv_tcam_tcam_mem_indirect_data_in_get(tcam_id, indirect_data_in, &value);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_tcam_tcam_mem_indirect_data_in_get(%u %u %u)\n", tcam_id, indirect_data_in,
                value);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (value != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t select_module = gtmv(m, 2);
        bdmf_session_print(session, "ag_drv_tcam_tcam_debug_bus_select_set(%u %u)\n", tcam_id,
            select_module);
        ag_err = ag_drv_tcam_tcam_debug_bus_select_set(tcam_id, select_module);
        if (!ag_err)
            ag_err = ag_drv_tcam_tcam_debug_bus_select_get(tcam_id, &select_module);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_tcam_tcam_debug_bus_select_get(%u %u)\n", tcam_id,
                select_module);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (select_module != gtmv(m, 2))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t instance = gtmv(m, 2);
        uint8_t profile_key_builder_offset = gtmv(m, 5);
        uint32_t ram_line = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_tcam_profiles_key_builder_offsets_set(%u %u %u)\n", tcam_id, instance,
            ram_line);
        ag_err = ag_drv_tcam_profiles_key_builder_offsets_set(tcam_id, instance, ram_line);
        if (!ag_err)
            ag_err = ag_drv_tcam_profiles_key_builder_offsets_get(tcam_id, instance, &ram_line);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_key_builder_offsets_get(%u %u %u)\n", tcam_id, instance,
                ram_line);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (ram_line != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t instance = gtmv(m, 2);
        uint8_t profile_inner_shift = gtmv(m, 5);
        uint32_t ram_line = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_tcam_profiles_inner_shift_set(%u %u %u)\n", tcam_id, instance,
            ram_line);
        ag_err = ag_drv_tcam_profiles_inner_shift_set(tcam_id, instance, ram_line);
        if (!ag_err)
            ag_err = ag_drv_tcam_profiles_inner_shift_get(tcam_id, instance, &ram_line);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_inner_shift_get(%u %u %u)\n", tcam_id, instance,
                ram_line);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (ram_line != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t profile_sp_id = gtmv(m, 2);
        uint32_t ram_line = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_tcam_profiles_cntxin_sp_id_0_set(%u %u %u)\n", tcam_id, profile_sp_id,
            ram_line);
        ag_err = ag_drv_tcam_profiles_cntxin_sp_id_0_set(tcam_id, profile_sp_id, ram_line);
        if (!ag_err)
            ag_err = ag_drv_tcam_profiles_cntxin_sp_id_0_get(tcam_id, profile_sp_id, &ram_line);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_cntxin_sp_id_0_get(%u %u %u)\n", tcam_id, profile_sp_id,
                ram_line);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (ram_line != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t profile_sp_id = gtmv(m, 2);
        uint32_t ram_line = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_tcam_profiles_cntxin_sp_id_1_set(%u %u %u)\n", tcam_id, profile_sp_id,
            ram_line);
        ag_err = ag_drv_tcam_profiles_cntxin_sp_id_1_set(tcam_id, profile_sp_id, ram_line);
        if (!ag_err)
            ag_err = ag_drv_tcam_profiles_cntxin_sp_id_1_get(tcam_id, profile_sp_id, &ram_line);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_cntxin_sp_id_1_get(%u %u %u)\n", tcam_id, profile_sp_id,
                ram_line);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (ram_line != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t instance = gtmv(m, 2);
        uint8_t profile_cntxin_mask = gtmv(m, 3);
        uint32_t ram_line = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_tcam_profiles_cntxin_mask_set(%u %u %u)\n", tcam_id, instance,
            ram_line);
        ag_err = ag_drv_tcam_profiles_cntxin_mask_set(tcam_id, instance, ram_line);
        if (!ag_err)
            ag_err = ag_drv_tcam_profiles_cntxin_mask_get(tcam_id, instance, &ram_line);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_cntxin_mask_get(%u %u %u)\n", tcam_id, instance,
                ram_line);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (ram_line != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t profile_sp_mask = gtmv(m, 2);
        uint32_t ram_line = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_tcam_profiles_sp_mask_0_set(%u %u %u)\n", tcam_id, profile_sp_mask,
            ram_line);
        ag_err = ag_drv_tcam_profiles_sp_mask_0_set(tcam_id, profile_sp_mask, ram_line);
        if (!ag_err)
            ag_err = ag_drv_tcam_profiles_sp_mask_0_get(tcam_id, profile_sp_mask, &ram_line);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_sp_mask_0_get(%u %u %u)\n", tcam_id, profile_sp_mask,
                ram_line);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (ram_line != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t profile_sp_mask = gtmv(m, 2);
        uint32_t ram_line = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_tcam_profiles_sp_mask_1_set(%u %u %u)\n", tcam_id, profile_sp_mask,
            ram_line);
        ag_err = ag_drv_tcam_profiles_sp_mask_1_set(tcam_id, profile_sp_mask, ram_line);
        if (!ag_err)
            ag_err = ag_drv_tcam_profiles_sp_mask_1_get(tcam_id, profile_sp_mask, &ram_line);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_sp_mask_1_get(%u %u %u)\n", tcam_id, profile_sp_mask,
                ram_line);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (ram_line != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t profile_sp_mask = gtmv(m, 2);
        uint32_t ram_line = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_tcam_profiles_sp_mask_2_set(%u %u %u)\n", tcam_id, profile_sp_mask,
            ram_line);
        ag_err = ag_drv_tcam_profiles_sp_mask_2_set(tcam_id, profile_sp_mask, ram_line);
        if (!ag_err)
            ag_err = ag_drv_tcam_profiles_sp_mask_2_get(tcam_id, profile_sp_mask, &ram_line);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_sp_mask_2_get(%u %u %u)\n", tcam_id, profile_sp_mask,
                ram_line);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (ram_line != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t profile_sp_mask = gtmv(m, 2);
        uint32_t ram_line = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_tcam_profiles_sp_mask_3_set(%u %u %u)\n", tcam_id, profile_sp_mask,
            ram_line);
        ag_err = ag_drv_tcam_profiles_sp_mask_3_set(tcam_id, profile_sp_mask, ram_line);
        if (!ag_err)
            ag_err = ag_drv_tcam_profiles_sp_mask_3_get(tcam_id, profile_sp_mask, &ram_line);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_sp_mask_3_get(%u %u %u)\n", tcam_id, profile_sp_mask,
                ram_line);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (ram_line != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t profile_rslt_mux = gtmv(m, 2);
        uint32_t ram_line = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_tcam_profiles_rslt_mux_0_set(%u %u %u)\n", tcam_id, profile_rslt_mux,
            ram_line);
        ag_err = ag_drv_tcam_profiles_rslt_mux_0_set(tcam_id, profile_rslt_mux, ram_line);
        if (!ag_err)
            ag_err = ag_drv_tcam_profiles_rslt_mux_0_get(tcam_id, profile_rslt_mux, &ram_line);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_rslt_mux_0_get(%u %u %u)\n", tcam_id, profile_rslt_mux,
                ram_line);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (ram_line != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t profile_rslt_mux = gtmv(m, 2);
        uint32_t ram_line = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_tcam_profiles_rslt_mux_1_set(%u %u %u)\n", tcam_id, profile_rslt_mux,
            ram_line);
        ag_err = ag_drv_tcam_profiles_rslt_mux_1_set(tcam_id, profile_rslt_mux, ram_line);
        if (!ag_err)
            ag_err = ag_drv_tcam_profiles_rslt_mux_1_get(tcam_id, profile_rslt_mux, &ram_line);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_rslt_mux_1_get(%u %u %u)\n", tcam_id, profile_rslt_mux,
                ram_line);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (ram_line != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t profile_rslt_mux = gtmv(m, 2);
        uint32_t ram_line = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_tcam_profiles_rslt_mux_2_set(%u %u %u)\n", tcam_id, profile_rslt_mux,
            ram_line);
        ag_err = ag_drv_tcam_profiles_rslt_mux_2_set(tcam_id, profile_rslt_mux, ram_line);
        if (!ag_err)
            ag_err = ag_drv_tcam_profiles_rslt_mux_2_get(tcam_id, profile_rslt_mux, &ram_line);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_rslt_mux_2_get(%u %u %u)\n", tcam_id, profile_rslt_mux,
                ram_line);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (ram_line != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t profile_rslt_mux = gtmv(m, 2);
        uint32_t ram_line = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_tcam_profiles_rslt_mux_3_set(%u %u %u)\n", tcam_id, profile_rslt_mux,
            ram_line);
        ag_err = ag_drv_tcam_profiles_rslt_mux_3_set(tcam_id, profile_rslt_mux, ram_line);
        if (!ag_err)
            ag_err = ag_drv_tcam_profiles_rslt_mux_3_get(tcam_id, profile_rslt_mux, &ram_line);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_rslt_mux_3_get(%u %u %u)\n", tcam_id, profile_rslt_mux,
                ram_line);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (ram_line != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t instance = gtmv(m, 2);
        uint8_t profile_rslt_builder = gtmv(m, 3);
        uint32_t ram_line = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_tcam_profiles_rslt_builder_set(%u %u %u)\n", tcam_id, instance,
            ram_line);
        ag_err = ag_drv_tcam_profiles_rslt_builder_set(tcam_id, instance, ram_line);
        if (!ag_err)
            ag_err = ag_drv_tcam_profiles_rslt_builder_get(tcam_id, instance, &ram_line);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_rslt_builder_get(%u %u %u)\n", tcam_id, instance,
                ram_line);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (ram_line != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t profile_tcam_concat = gtmv(m, 2);
        uint16_t en = gtmv(m, 16);
        bdmf_session_print(session, "ag_drv_tcam_profiles_tcam_concat_set(%u %u %u)\n", tcam_id, profile_tcam_concat,
            en);
        ag_err = ag_drv_tcam_profiles_tcam_concat_set(tcam_id, profile_tcam_concat, en);
        if (!ag_err)
            ag_err = ag_drv_tcam_profiles_tcam_concat_get(tcam_id, profile_tcam_concat, &en);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_tcam_concat_get(%u %u %u)\n", tcam_id, profile_tcam_concat,
                en);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (en != gtmv(m, 16))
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
static int ag_drv_tcam_cli_ext_test(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_test_method m, input_method = parm[0].value.unumber;
    uint8_t tcam_id = parm[2].value.unumber;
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
    case cli_tcam_cfg_dinm:
    {
        uint32_t max_cfg_dinm = 64;
        uint32_t cfg_dinm = gtmv(m, 6);
        uint32_t ram_line = gtmv(m, 32);

        if ((start_idx >= max_cfg_dinm) || (stop_idx >= max_cfg_dinm))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_cfg_dinm);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (cfg_dinm = 0; cfg_dinm < max_cfg_dinm; cfg_dinm++)
        {
            bdmf_session_print(session, "ag_drv_tcam_cfg_dinm_set(%u %u %u)\n", tcam_id, cfg_dinm,
                ram_line);
            ag_err = ag_drv_tcam_cfg_dinm_set(tcam_id, cfg_dinm, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", cfg_dinm);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        ram_line = gtmv(m, 32);

        for (cfg_dinm = start_idx; cfg_dinm <= stop_idx; cfg_dinm++)
        {
            bdmf_session_print(session, "ag_drv_tcam_cfg_dinm_set(%u %u %u)\n", tcam_id, cfg_dinm,
                ram_line);
            ag_err = ag_drv_tcam_cfg_dinm_set(tcam_id, cfg_dinm, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", cfg_dinm);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (cfg_dinm = 0; cfg_dinm < max_cfg_dinm; cfg_dinm++)
        {
            if (cfg_dinm < start_idx || cfg_dinm > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_tcam_cfg_dinm_get(tcam_id, cfg_dinm, &ram_line);

            bdmf_session_print(session, "ag_drv_tcam_cfg_dinm_get(%u %u %u)\n", tcam_id, cfg_dinm,
                ram_line);

            if (ram_line != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", cfg_dinm);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of cfg_dinm completed. Number of tested entries %u.\n", max_cfg_dinm);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_tcam_cfg_blksel:
    {
        uint32_t max_cfg_blksel = 2;
        uint32_t cfg_blksel = gtmv(m, 1);
        uint32_t ram_line = gtmv(m, 32);

        if ((start_idx >= max_cfg_blksel) || (stop_idx >= max_cfg_blksel))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_cfg_blksel);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (cfg_blksel = 0; cfg_blksel < max_cfg_blksel; cfg_blksel++)
        {
            bdmf_session_print(session, "ag_drv_tcam_cfg_blksel_set(%u %u %u)\n", tcam_id, cfg_blksel,
                ram_line);
            ag_err = ag_drv_tcam_cfg_blksel_set(tcam_id, cfg_blksel, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", cfg_blksel);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        ram_line = gtmv(m, 32);

        for (cfg_blksel = start_idx; cfg_blksel <= stop_idx; cfg_blksel++)
        {
            bdmf_session_print(session, "ag_drv_tcam_cfg_blksel_set(%u %u %u)\n", tcam_id, cfg_blksel,
                ram_line);
            ag_err = ag_drv_tcam_cfg_blksel_set(tcam_id, cfg_blksel, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", cfg_blksel);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (cfg_blksel = 0; cfg_blksel < max_cfg_blksel; cfg_blksel++)
        {
            if (cfg_blksel < start_idx || cfg_blksel > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_tcam_cfg_blksel_get(tcam_id, cfg_blksel, &ram_line);

            bdmf_session_print(session, "ag_drv_tcam_cfg_blksel_get(%u %u %u)\n", tcam_id, cfg_blksel,
                ram_line);

            if (ram_line != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", cfg_blksel);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of cfg_blksel completed. Number of tested entries %u.\n", max_cfg_blksel);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_tcam_cfg_tm:
    {
        uint32_t max_cfg_tm = 8;
        uint32_t cfg_tm = gtmv(m, 3);
        uint32_t ram_line = gtmv(m, 32);

        if ((start_idx >= max_cfg_tm) || (stop_idx >= max_cfg_tm))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_cfg_tm);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (cfg_tm = 0; cfg_tm < max_cfg_tm; cfg_tm++)
        {
            bdmf_session_print(session, "ag_drv_tcam_cfg_tm_set(%u %u %u)\n", tcam_id, cfg_tm,
                ram_line);
            ag_err = ag_drv_tcam_cfg_tm_set(tcam_id, cfg_tm, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", cfg_tm);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        ram_line = gtmv(m, 32);

        for (cfg_tm = start_idx; cfg_tm <= stop_idx; cfg_tm++)
        {
            bdmf_session_print(session, "ag_drv_tcam_cfg_tm_set(%u %u %u)\n", tcam_id, cfg_tm,
                ram_line);
            ag_err = ag_drv_tcam_cfg_tm_set(tcam_id, cfg_tm, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", cfg_tm);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (cfg_tm = 0; cfg_tm < max_cfg_tm; cfg_tm++)
        {
            if (cfg_tm < start_idx || cfg_tm > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_tcam_cfg_tm_get(tcam_id, cfg_tm, &ram_line);

            bdmf_session_print(session, "ag_drv_tcam_cfg_tm_get(%u %u %u)\n", tcam_id, cfg_tm,
                ram_line);

            if (ram_line != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", cfg_tm);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of cfg_tm completed. Number of tested entries %u.\n", max_cfg_tm);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_tcam_tcam_mem_indirect_data_in:
    {
        uint8_t max_indirect_data_in = 16;
        uint8_t indirect_data_in = gtmv(m, 4);
        uint32_t value = gtmv(m, 32);

        if ((start_idx >= max_indirect_data_in) || (stop_idx >= max_indirect_data_in))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_indirect_data_in);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (indirect_data_in = 0; indirect_data_in < max_indirect_data_in; indirect_data_in++)
        {
            bdmf_session_print(session, "ag_drv_tcam_tcam_mem_indirect_data_in_set(%u %u %u)\n", tcam_id, indirect_data_in,
                value);
            ag_err = ag_drv_tcam_tcam_mem_indirect_data_in_set(tcam_id, indirect_data_in, value);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", indirect_data_in);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        value = gtmv(m, 32);

        for (indirect_data_in = start_idx; indirect_data_in <= stop_idx; indirect_data_in++)
        {
            bdmf_session_print(session, "ag_drv_tcam_tcam_mem_indirect_data_in_set(%u %u %u)\n", tcam_id, indirect_data_in,
                value);
            ag_err = ag_drv_tcam_tcam_mem_indirect_data_in_set(tcam_id, indirect_data_in, value);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", indirect_data_in);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (indirect_data_in = 0; indirect_data_in < max_indirect_data_in; indirect_data_in++)
        {
            if (indirect_data_in < start_idx || indirect_data_in > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_tcam_tcam_mem_indirect_data_in_get(tcam_id, indirect_data_in, &value);

            bdmf_session_print(session, "ag_drv_tcam_tcam_mem_indirect_data_in_get(%u %u %u)\n", tcam_id, indirect_data_in,
                value);

            if (value != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", indirect_data_in);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of tcam_mem_indirect_data_in completed. Number of tested entries %u.\n", max_indirect_data_in);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_tcam_profiles_key_builder_offsets:
    {
        uint8_t max_instance = 4;
        uint8_t instance = gtmv(m, 2);
        uint8_t profile_key_builder_offset = gtmv(m, 5);
        uint32_t ram_line = gtmv(m, 32);

        if ((start_idx >= max_instance) || (stop_idx >= max_instance))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_instance);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (instance = 0; instance < max_instance; instance++)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_key_builder_offsets_set(%u %u %u)\n", tcam_id, instance,
                ram_line);
            ag_err = ag_drv_tcam_profiles_key_builder_offsets_set(tcam_id, instance, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", instance);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        ram_line = gtmv(m, 32);

        for (instance = start_idx; instance <= stop_idx; instance++)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_key_builder_offsets_set(%u %u %u)\n", tcam_id, instance,
                ram_line);
            ag_err = ag_drv_tcam_profiles_key_builder_offsets_set(tcam_id, instance, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", instance);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (instance = 0; instance < max_instance; instance++)
        {
            if (instance < start_idx || instance > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_tcam_profiles_key_builder_offsets_get(tcam_id, instance, &ram_line);

            bdmf_session_print(session, "ag_drv_tcam_profiles_key_builder_offsets_get(%u %u %u)\n", tcam_id, instance,
                ram_line);

            if (ram_line != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", instance);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of profiles_key_builder_offsets completed. Number of tested entries %u.\n", max_instance);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_tcam_profiles_inner_shift:
    {
        uint8_t max_instance = 4;
        uint8_t instance = gtmv(m, 2);
        uint8_t profile_inner_shift = gtmv(m, 5);
        uint32_t ram_line = gtmv(m, 32);

        if ((start_idx >= max_instance) || (stop_idx >= max_instance))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_instance);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (instance = 0; instance < max_instance; instance++)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_inner_shift_set(%u %u %u)\n", tcam_id, instance,
                ram_line);
            ag_err = ag_drv_tcam_profiles_inner_shift_set(tcam_id, instance, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", instance);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        ram_line = gtmv(m, 32);

        for (instance = start_idx; instance <= stop_idx; instance++)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_inner_shift_set(%u %u %u)\n", tcam_id, instance,
                ram_line);
            ag_err = ag_drv_tcam_profiles_inner_shift_set(tcam_id, instance, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", instance);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (instance = 0; instance < max_instance; instance++)
        {
            if (instance < start_idx || instance > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_tcam_profiles_inner_shift_get(tcam_id, instance, &ram_line);

            bdmf_session_print(session, "ag_drv_tcam_profiles_inner_shift_get(%u %u %u)\n", tcam_id, instance,
                ram_line);

            if (ram_line != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", instance);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of profiles_inner_shift completed. Number of tested entries %u.\n", max_instance);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_tcam_profiles_cntxin_sp_id_0:
    {
        uint8_t max_profile_sp_id = 4;
        uint8_t profile_sp_id = gtmv(m, 2);
        uint32_t ram_line = gtmv(m, 32);

        if ((start_idx >= max_profile_sp_id) || (stop_idx >= max_profile_sp_id))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_profile_sp_id);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (profile_sp_id = 0; profile_sp_id < max_profile_sp_id; profile_sp_id++)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_cntxin_sp_id_0_set(%u %u %u)\n", tcam_id, profile_sp_id,
                ram_line);
            ag_err = ag_drv_tcam_profiles_cntxin_sp_id_0_set(tcam_id, profile_sp_id, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", profile_sp_id);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        ram_line = gtmv(m, 32);

        for (profile_sp_id = start_idx; profile_sp_id <= stop_idx; profile_sp_id++)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_cntxin_sp_id_0_set(%u %u %u)\n", tcam_id, profile_sp_id,
                ram_line);
            ag_err = ag_drv_tcam_profiles_cntxin_sp_id_0_set(tcam_id, profile_sp_id, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", profile_sp_id);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (profile_sp_id = 0; profile_sp_id < max_profile_sp_id; profile_sp_id++)
        {
            if (profile_sp_id < start_idx || profile_sp_id > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_tcam_profiles_cntxin_sp_id_0_get(tcam_id, profile_sp_id, &ram_line);

            bdmf_session_print(session, "ag_drv_tcam_profiles_cntxin_sp_id_0_get(%u %u %u)\n", tcam_id, profile_sp_id,
                ram_line);

            if (ram_line != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", profile_sp_id);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of profiles_cntxin_sp_id_0 completed. Number of tested entries %u.\n", max_profile_sp_id);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_tcam_profiles_cntxin_sp_id_1:
    {
        uint8_t max_profile_sp_id = 4;
        uint8_t profile_sp_id = gtmv(m, 2);
        uint32_t ram_line = gtmv(m, 32);

        if ((start_idx >= max_profile_sp_id) || (stop_idx >= max_profile_sp_id))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_profile_sp_id);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (profile_sp_id = 0; profile_sp_id < max_profile_sp_id; profile_sp_id++)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_cntxin_sp_id_1_set(%u %u %u)\n", tcam_id, profile_sp_id,
                ram_line);
            ag_err = ag_drv_tcam_profiles_cntxin_sp_id_1_set(tcam_id, profile_sp_id, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", profile_sp_id);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        ram_line = gtmv(m, 32);

        for (profile_sp_id = start_idx; profile_sp_id <= stop_idx; profile_sp_id++)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_cntxin_sp_id_1_set(%u %u %u)\n", tcam_id, profile_sp_id,
                ram_line);
            ag_err = ag_drv_tcam_profiles_cntxin_sp_id_1_set(tcam_id, profile_sp_id, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", profile_sp_id);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (profile_sp_id = 0; profile_sp_id < max_profile_sp_id; profile_sp_id++)
        {
            if (profile_sp_id < start_idx || profile_sp_id > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_tcam_profiles_cntxin_sp_id_1_get(tcam_id, profile_sp_id, &ram_line);

            bdmf_session_print(session, "ag_drv_tcam_profiles_cntxin_sp_id_1_get(%u %u %u)\n", tcam_id, profile_sp_id,
                ram_line);

            if (ram_line != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", profile_sp_id);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of profiles_cntxin_sp_id_1 completed. Number of tested entries %u.\n", max_profile_sp_id);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_tcam_profiles_cntxin_mask:
    {
        uint8_t max_instance = 4;
        uint8_t instance = gtmv(m, 2);
        uint8_t profile_cntxin_mask = gtmv(m, 3);
        uint32_t ram_line = gtmv(m, 32);

        if ((start_idx >= max_instance) || (stop_idx >= max_instance))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_instance);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (instance = 0; instance < max_instance; instance++)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_cntxin_mask_set(%u %u %u)\n", tcam_id, instance,
                ram_line);
            ag_err = ag_drv_tcam_profiles_cntxin_mask_set(tcam_id, instance, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", instance);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        ram_line = gtmv(m, 32);

        for (instance = start_idx; instance <= stop_idx; instance++)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_cntxin_mask_set(%u %u %u)\n", tcam_id, instance,
                ram_line);
            ag_err = ag_drv_tcam_profiles_cntxin_mask_set(tcam_id, instance, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", instance);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (instance = 0; instance < max_instance; instance++)
        {
            if (instance < start_idx || instance > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_tcam_profiles_cntxin_mask_get(tcam_id, instance, &ram_line);

            bdmf_session_print(session, "ag_drv_tcam_profiles_cntxin_mask_get(%u %u %u)\n", tcam_id, instance,
                ram_line);

            if (ram_line != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", instance);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of profiles_cntxin_mask completed. Number of tested entries %u.\n", max_instance);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_tcam_profiles_sp_mask_0:
    {
        uint8_t max_profile_sp_mask = 4;
        uint8_t profile_sp_mask = gtmv(m, 2);
        uint32_t ram_line = gtmv(m, 32);

        if ((start_idx >= max_profile_sp_mask) || (stop_idx >= max_profile_sp_mask))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_profile_sp_mask);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (profile_sp_mask = 0; profile_sp_mask < max_profile_sp_mask; profile_sp_mask++)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_sp_mask_0_set(%u %u %u)\n", tcam_id, profile_sp_mask,
                ram_line);
            ag_err = ag_drv_tcam_profiles_sp_mask_0_set(tcam_id, profile_sp_mask, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", profile_sp_mask);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        ram_line = gtmv(m, 32);

        for (profile_sp_mask = start_idx; profile_sp_mask <= stop_idx; profile_sp_mask++)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_sp_mask_0_set(%u %u %u)\n", tcam_id, profile_sp_mask,
                ram_line);
            ag_err = ag_drv_tcam_profiles_sp_mask_0_set(tcam_id, profile_sp_mask, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", profile_sp_mask);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (profile_sp_mask = 0; profile_sp_mask < max_profile_sp_mask; profile_sp_mask++)
        {
            if (profile_sp_mask < start_idx || profile_sp_mask > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_tcam_profiles_sp_mask_0_get(tcam_id, profile_sp_mask, &ram_line);

            bdmf_session_print(session, "ag_drv_tcam_profiles_sp_mask_0_get(%u %u %u)\n", tcam_id, profile_sp_mask,
                ram_line);

            if (ram_line != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", profile_sp_mask);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of profiles_sp_mask_0 completed. Number of tested entries %u.\n", max_profile_sp_mask);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_tcam_profiles_sp_mask_1:
    {
        uint8_t max_profile_sp_mask = 4;
        uint8_t profile_sp_mask = gtmv(m, 2);
        uint32_t ram_line = gtmv(m, 32);

        if ((start_idx >= max_profile_sp_mask) || (stop_idx >= max_profile_sp_mask))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_profile_sp_mask);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (profile_sp_mask = 0; profile_sp_mask < max_profile_sp_mask; profile_sp_mask++)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_sp_mask_1_set(%u %u %u)\n", tcam_id, profile_sp_mask,
                ram_line);
            ag_err = ag_drv_tcam_profiles_sp_mask_1_set(tcam_id, profile_sp_mask, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", profile_sp_mask);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        ram_line = gtmv(m, 32);

        for (profile_sp_mask = start_idx; profile_sp_mask <= stop_idx; profile_sp_mask++)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_sp_mask_1_set(%u %u %u)\n", tcam_id, profile_sp_mask,
                ram_line);
            ag_err = ag_drv_tcam_profiles_sp_mask_1_set(tcam_id, profile_sp_mask, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", profile_sp_mask);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (profile_sp_mask = 0; profile_sp_mask < max_profile_sp_mask; profile_sp_mask++)
        {
            if (profile_sp_mask < start_idx || profile_sp_mask > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_tcam_profiles_sp_mask_1_get(tcam_id, profile_sp_mask, &ram_line);

            bdmf_session_print(session, "ag_drv_tcam_profiles_sp_mask_1_get(%u %u %u)\n", tcam_id, profile_sp_mask,
                ram_line);

            if (ram_line != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", profile_sp_mask);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of profiles_sp_mask_1 completed. Number of tested entries %u.\n", max_profile_sp_mask);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_tcam_profiles_sp_mask_2:
    {
        uint8_t max_profile_sp_mask = 4;
        uint8_t profile_sp_mask = gtmv(m, 2);
        uint32_t ram_line = gtmv(m, 32);

        if ((start_idx >= max_profile_sp_mask) || (stop_idx >= max_profile_sp_mask))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_profile_sp_mask);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (profile_sp_mask = 0; profile_sp_mask < max_profile_sp_mask; profile_sp_mask++)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_sp_mask_2_set(%u %u %u)\n", tcam_id, profile_sp_mask,
                ram_line);
            ag_err = ag_drv_tcam_profiles_sp_mask_2_set(tcam_id, profile_sp_mask, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", profile_sp_mask);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        ram_line = gtmv(m, 32);

        for (profile_sp_mask = start_idx; profile_sp_mask <= stop_idx; profile_sp_mask++)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_sp_mask_2_set(%u %u %u)\n", tcam_id, profile_sp_mask,
                ram_line);
            ag_err = ag_drv_tcam_profiles_sp_mask_2_set(tcam_id, profile_sp_mask, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", profile_sp_mask);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (profile_sp_mask = 0; profile_sp_mask < max_profile_sp_mask; profile_sp_mask++)
        {
            if (profile_sp_mask < start_idx || profile_sp_mask > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_tcam_profiles_sp_mask_2_get(tcam_id, profile_sp_mask, &ram_line);

            bdmf_session_print(session, "ag_drv_tcam_profiles_sp_mask_2_get(%u %u %u)\n", tcam_id, profile_sp_mask,
                ram_line);

            if (ram_line != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", profile_sp_mask);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of profiles_sp_mask_2 completed. Number of tested entries %u.\n", max_profile_sp_mask);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_tcam_profiles_sp_mask_3:
    {
        uint8_t max_profile_sp_mask = 4;
        uint8_t profile_sp_mask = gtmv(m, 2);
        uint32_t ram_line = gtmv(m, 32);

        if ((start_idx >= max_profile_sp_mask) || (stop_idx >= max_profile_sp_mask))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_profile_sp_mask);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (profile_sp_mask = 0; profile_sp_mask < max_profile_sp_mask; profile_sp_mask++)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_sp_mask_3_set(%u %u %u)\n", tcam_id, profile_sp_mask,
                ram_line);
            ag_err = ag_drv_tcam_profiles_sp_mask_3_set(tcam_id, profile_sp_mask, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", profile_sp_mask);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        ram_line = gtmv(m, 32);

        for (profile_sp_mask = start_idx; profile_sp_mask <= stop_idx; profile_sp_mask++)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_sp_mask_3_set(%u %u %u)\n", tcam_id, profile_sp_mask,
                ram_line);
            ag_err = ag_drv_tcam_profiles_sp_mask_3_set(tcam_id, profile_sp_mask, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", profile_sp_mask);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (profile_sp_mask = 0; profile_sp_mask < max_profile_sp_mask; profile_sp_mask++)
        {
            if (profile_sp_mask < start_idx || profile_sp_mask > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_tcam_profiles_sp_mask_3_get(tcam_id, profile_sp_mask, &ram_line);

            bdmf_session_print(session, "ag_drv_tcam_profiles_sp_mask_3_get(%u %u %u)\n", tcam_id, profile_sp_mask,
                ram_line);

            if (ram_line != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", profile_sp_mask);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of profiles_sp_mask_3 completed. Number of tested entries %u.\n", max_profile_sp_mask);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_tcam_profiles_rslt_mux_0:
    {
        uint8_t max_profile_rslt_mux = 4;
        uint8_t profile_rslt_mux = gtmv(m, 2);
        uint32_t ram_line = gtmv(m, 32);

        if ((start_idx >= max_profile_rslt_mux) || (stop_idx >= max_profile_rslt_mux))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_profile_rslt_mux);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (profile_rslt_mux = 0; profile_rslt_mux < max_profile_rslt_mux; profile_rslt_mux++)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_rslt_mux_0_set(%u %u %u)\n", tcam_id, profile_rslt_mux,
                ram_line);
            ag_err = ag_drv_tcam_profiles_rslt_mux_0_set(tcam_id, profile_rslt_mux, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", profile_rslt_mux);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        ram_line = gtmv(m, 32);

        for (profile_rslt_mux = start_idx; profile_rslt_mux <= stop_idx; profile_rslt_mux++)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_rslt_mux_0_set(%u %u %u)\n", tcam_id, profile_rslt_mux,
                ram_line);
            ag_err = ag_drv_tcam_profiles_rslt_mux_0_set(tcam_id, profile_rslt_mux, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", profile_rslt_mux);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (profile_rslt_mux = 0; profile_rslt_mux < max_profile_rslt_mux; profile_rslt_mux++)
        {
            if (profile_rslt_mux < start_idx || profile_rslt_mux > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_tcam_profiles_rslt_mux_0_get(tcam_id, profile_rslt_mux, &ram_line);

            bdmf_session_print(session, "ag_drv_tcam_profiles_rslt_mux_0_get(%u %u %u)\n", tcam_id, profile_rslt_mux,
                ram_line);

            if (ram_line != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", profile_rslt_mux);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of profiles_rslt_mux_0 completed. Number of tested entries %u.\n", max_profile_rslt_mux);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_tcam_profiles_rslt_mux_1:
    {
        uint8_t max_profile_rslt_mux = 4;
        uint8_t profile_rslt_mux = gtmv(m, 2);
        uint32_t ram_line = gtmv(m, 32);

        if ((start_idx >= max_profile_rslt_mux) || (stop_idx >= max_profile_rslt_mux))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_profile_rslt_mux);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (profile_rslt_mux = 0; profile_rslt_mux < max_profile_rslt_mux; profile_rslt_mux++)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_rslt_mux_1_set(%u %u %u)\n", tcam_id, profile_rslt_mux,
                ram_line);
            ag_err = ag_drv_tcam_profiles_rslt_mux_1_set(tcam_id, profile_rslt_mux, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", profile_rslt_mux);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        ram_line = gtmv(m, 32);

        for (profile_rslt_mux = start_idx; profile_rslt_mux <= stop_idx; profile_rslt_mux++)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_rslt_mux_1_set(%u %u %u)\n", tcam_id, profile_rslt_mux,
                ram_line);
            ag_err = ag_drv_tcam_profiles_rslt_mux_1_set(tcam_id, profile_rslt_mux, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", profile_rslt_mux);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (profile_rslt_mux = 0; profile_rslt_mux < max_profile_rslt_mux; profile_rslt_mux++)
        {
            if (profile_rslt_mux < start_idx || profile_rslt_mux > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_tcam_profiles_rslt_mux_1_get(tcam_id, profile_rslt_mux, &ram_line);

            bdmf_session_print(session, "ag_drv_tcam_profiles_rslt_mux_1_get(%u %u %u)\n", tcam_id, profile_rslt_mux,
                ram_line);

            if (ram_line != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", profile_rslt_mux);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of profiles_rslt_mux_1 completed. Number of tested entries %u.\n", max_profile_rslt_mux);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_tcam_profiles_rslt_mux_2:
    {
        uint8_t max_profile_rslt_mux = 4;
        uint8_t profile_rslt_mux = gtmv(m, 2);
        uint32_t ram_line = gtmv(m, 32);

        if ((start_idx >= max_profile_rslt_mux) || (stop_idx >= max_profile_rslt_mux))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_profile_rslt_mux);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (profile_rslt_mux = 0; profile_rslt_mux < max_profile_rslt_mux; profile_rslt_mux++)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_rslt_mux_2_set(%u %u %u)\n", tcam_id, profile_rslt_mux,
                ram_line);
            ag_err = ag_drv_tcam_profiles_rslt_mux_2_set(tcam_id, profile_rslt_mux, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", profile_rslt_mux);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        ram_line = gtmv(m, 32);

        for (profile_rslt_mux = start_idx; profile_rslt_mux <= stop_idx; profile_rslt_mux++)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_rslt_mux_2_set(%u %u %u)\n", tcam_id, profile_rslt_mux,
                ram_line);
            ag_err = ag_drv_tcam_profiles_rslt_mux_2_set(tcam_id, profile_rslt_mux, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", profile_rslt_mux);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (profile_rslt_mux = 0; profile_rslt_mux < max_profile_rslt_mux; profile_rslt_mux++)
        {
            if (profile_rslt_mux < start_idx || profile_rslt_mux > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_tcam_profiles_rslt_mux_2_get(tcam_id, profile_rslt_mux, &ram_line);

            bdmf_session_print(session, "ag_drv_tcam_profiles_rslt_mux_2_get(%u %u %u)\n", tcam_id, profile_rslt_mux,
                ram_line);

            if (ram_line != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", profile_rslt_mux);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of profiles_rslt_mux_2 completed. Number of tested entries %u.\n", max_profile_rslt_mux);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_tcam_profiles_rslt_mux_3:
    {
        uint8_t max_profile_rslt_mux = 4;
        uint8_t profile_rslt_mux = gtmv(m, 2);
        uint32_t ram_line = gtmv(m, 32);

        if ((start_idx >= max_profile_rslt_mux) || (stop_idx >= max_profile_rslt_mux))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_profile_rslt_mux);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (profile_rslt_mux = 0; profile_rslt_mux < max_profile_rslt_mux; profile_rslt_mux++)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_rslt_mux_3_set(%u %u %u)\n", tcam_id, profile_rslt_mux,
                ram_line);
            ag_err = ag_drv_tcam_profiles_rslt_mux_3_set(tcam_id, profile_rslt_mux, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", profile_rslt_mux);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        ram_line = gtmv(m, 32);

        for (profile_rslt_mux = start_idx; profile_rslt_mux <= stop_idx; profile_rslt_mux++)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_rslt_mux_3_set(%u %u %u)\n", tcam_id, profile_rslt_mux,
                ram_line);
            ag_err = ag_drv_tcam_profiles_rslt_mux_3_set(tcam_id, profile_rslt_mux, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", profile_rslt_mux);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (profile_rslt_mux = 0; profile_rslt_mux < max_profile_rslt_mux; profile_rslt_mux++)
        {
            if (profile_rslt_mux < start_idx || profile_rslt_mux > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_tcam_profiles_rslt_mux_3_get(tcam_id, profile_rslt_mux, &ram_line);

            bdmf_session_print(session, "ag_drv_tcam_profiles_rslt_mux_3_get(%u %u %u)\n", tcam_id, profile_rslt_mux,
                ram_line);

            if (ram_line != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", profile_rslt_mux);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of profiles_rslt_mux_3 completed. Number of tested entries %u.\n", max_profile_rslt_mux);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_tcam_profiles_rslt_builder:
    {
        uint8_t max_instance = 4;
        uint8_t instance = gtmv(m, 2);
        uint8_t profile_rslt_builder = gtmv(m, 3);
        uint32_t ram_line = gtmv(m, 32);

        if ((start_idx >= max_instance) || (stop_idx >= max_instance))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_instance);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (instance = 0; instance < max_instance; instance++)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_rslt_builder_set(%u %u %u)\n", tcam_id, instance,
                ram_line);
            ag_err = ag_drv_tcam_profiles_rslt_builder_set(tcam_id, instance, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", instance);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        ram_line = gtmv(m, 32);

        for (instance = start_idx; instance <= stop_idx; instance++)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_rslt_builder_set(%u %u %u)\n", tcam_id, instance,
                ram_line);
            ag_err = ag_drv_tcam_profiles_rslt_builder_set(tcam_id, instance, ram_line);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", instance);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (instance = 0; instance < max_instance; instance++)
        {
            if (instance < start_idx || instance > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_tcam_profiles_rslt_builder_get(tcam_id, instance, &ram_line);

            bdmf_session_print(session, "ag_drv_tcam_profiles_rslt_builder_get(%u %u %u)\n", tcam_id, instance,
                ram_line);

            if (ram_line != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", instance);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of profiles_rslt_builder completed. Number of tested entries %u.\n", max_instance);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_tcam_profiles_tcam_concat:
    {
        uint8_t max_profile_tcam_concat = 4;
        uint8_t profile_tcam_concat = gtmv(m, 2);
        uint16_t en = gtmv(m, 16);

        if ((start_idx >= max_profile_tcam_concat) || (stop_idx >= max_profile_tcam_concat))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_profile_tcam_concat);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (profile_tcam_concat = 0; profile_tcam_concat < max_profile_tcam_concat; profile_tcam_concat++)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_tcam_concat_set(%u %u %u)\n", tcam_id, profile_tcam_concat,
                en);
            ag_err = ag_drv_tcam_profiles_tcam_concat_set(tcam_id, profile_tcam_concat, en);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", profile_tcam_concat);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        en = gtmv(m, 16);

        for (profile_tcam_concat = start_idx; profile_tcam_concat <= stop_idx; profile_tcam_concat++)
        {
            bdmf_session_print(session, "ag_drv_tcam_profiles_tcam_concat_set(%u %u %u)\n", tcam_id, profile_tcam_concat,
                en);
            ag_err = ag_drv_tcam_profiles_tcam_concat_set(tcam_id, profile_tcam_concat, en);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", profile_tcam_concat);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (profile_tcam_concat = 0; profile_tcam_concat < max_profile_tcam_concat; profile_tcam_concat++)
        {
            if (profile_tcam_concat < start_idx || profile_tcam_concat > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_tcam_profiles_tcam_concat_get(tcam_id, profile_tcam_concat, &en);

            bdmf_session_print(session, "ag_drv_tcam_profiles_tcam_concat_get(%u %u %u)\n", tcam_id, profile_tcam_concat,
                en);

            if (en != gtmv(m, 16) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", profile_tcam_concat);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of profiles_tcam_concat completed. Number of tested entries %u.\n", max_profile_tcam_concat);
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
static int ag_drv_tcam_cli_address(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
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
    case bdmf_address_cfg_dinm: reg = &RU_REG(TCAM, CFG_DINM); blk = &RU_BLK(TCAM); break;
    case bdmf_address_cfg_blksel: reg = &RU_REG(TCAM, CFG_BLKSEL); blk = &RU_BLK(TCAM); break;
    case bdmf_address_cfg_tm: reg = &RU_REG(TCAM, CFG_TM); blk = &RU_BLK(TCAM); break;
    case bdmf_address_counters_searches: reg = &RU_REG(TCAM, COUNTERS_SEARCHES); blk = &RU_BLK(TCAM); break;
    case bdmf_address_counters_hits: reg = &RU_REG(TCAM, COUNTERS_HITS); blk = &RU_BLK(TCAM); break;
    case bdmf_address_tcam_mem_indirect_op: reg = &RU_REG(TCAM, TCAM_MEM_INDIRECT_OP); blk = &RU_BLK(TCAM); break;
    case bdmf_address_tcam_mem_indirect_op_done: reg = &RU_REG(TCAM, TCAM_MEM_INDIRECT_OP_DONE); blk = &RU_BLK(TCAM); break;
    case bdmf_address_tcam_mem_indirect_addr: reg = &RU_REG(TCAM, TCAM_MEM_INDIRECT_ADDR); blk = &RU_BLK(TCAM); break;
    case bdmf_address_tcam_mem_indirect_valid_in: reg = &RU_REG(TCAM, TCAM_MEM_INDIRECT_VALID_IN); blk = &RU_BLK(TCAM); break;
    case bdmf_address_tcam_mem_indirect_valid_out: reg = &RU_REG(TCAM, TCAM_MEM_INDIRECT_VALID_OUT); blk = &RU_BLK(TCAM); break;
    case bdmf_address_tcam_mem_indirect_data_out: reg = &RU_REG(TCAM, TCAM_MEM_INDIRECT_DATA_OUT); blk = &RU_BLK(TCAM); break;
    case bdmf_address_tcam_mem_indirect_data_in: reg = &RU_REG(TCAM, TCAM_MEM_INDIRECT_DATA_IN); blk = &RU_BLK(TCAM); break;
    case bdmf_address_tcam_debug_bus_select: reg = &RU_REG(TCAM, TCAM_DEBUG_BUS_SELECT); blk = &RU_BLK(TCAM); break;
    case bdmf_address_profiles_key_builder_offsets: reg = &RU_REG(TCAM, PROFILES_KEY_BUILDER_OFFSETS); blk = &RU_BLK(TCAM); break;
    case bdmf_address_profiles_inner_shift: reg = &RU_REG(TCAM, PROFILES_INNER_SHIFT); blk = &RU_BLK(TCAM); break;
    case bdmf_address_profiles_cntxin_sp_id_0: reg = &RU_REG(TCAM, PROFILES_CNTXIN_SP_ID_0); blk = &RU_BLK(TCAM); break;
    case bdmf_address_profiles_cntxin_sp_id_1: reg = &RU_REG(TCAM, PROFILES_CNTXIN_SP_ID_1); blk = &RU_BLK(TCAM); break;
    case bdmf_address_profiles_cntxin_mask: reg = &RU_REG(TCAM, PROFILES_CNTXIN_MASK); blk = &RU_BLK(TCAM); break;
    case bdmf_address_profiles_sp_mask_0: reg = &RU_REG(TCAM, PROFILES_SP_MASK_0); blk = &RU_BLK(TCAM); break;
    case bdmf_address_profiles_sp_mask_1: reg = &RU_REG(TCAM, PROFILES_SP_MASK_1); blk = &RU_BLK(TCAM); break;
    case bdmf_address_profiles_sp_mask_2: reg = &RU_REG(TCAM, PROFILES_SP_MASK_2); blk = &RU_BLK(TCAM); break;
    case bdmf_address_profiles_sp_mask_3: reg = &RU_REG(TCAM, PROFILES_SP_MASK_3); blk = &RU_BLK(TCAM); break;
    case bdmf_address_profiles_rslt_mux_0: reg = &RU_REG(TCAM, PROFILES_RSLT_MUX_0); blk = &RU_BLK(TCAM); break;
    case bdmf_address_profiles_rslt_mux_1: reg = &RU_REG(TCAM, PROFILES_RSLT_MUX_1); blk = &RU_BLK(TCAM); break;
    case bdmf_address_profiles_rslt_mux_2: reg = &RU_REG(TCAM, PROFILES_RSLT_MUX_2); blk = &RU_BLK(TCAM); break;
    case bdmf_address_profiles_rslt_mux_3: reg = &RU_REG(TCAM, PROFILES_RSLT_MUX_3); blk = &RU_BLK(TCAM); break;
    case bdmf_address_profiles_rslt_builder: reg = &RU_REG(TCAM, PROFILES_RSLT_BUILDER); blk = &RU_BLK(TCAM); break;
    case bdmf_address_profiles_tcam_concat: reg = &RU_REG(TCAM, PROFILES_TCAM_CONCAT); blk = &RU_BLK(TCAM); break;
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

bdmfmon_handle_t ag_drv_tcam_cli_init(bdmfmon_handle_t root_dir)
{
    bdmfmon_handle_t dir;

    dir = bdmfmon_dir_add(root_dir, "tcam", "tcam", NULL);
    BUG_ON(dir == NULL);

    {
        static bdmfmon_cmd_parm_t set_cfg_dinm[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_dinm", "cfg_dinm", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ram_line", "ram_line", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_cfg_blksel[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_blksel", "cfg_blksel", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ram_line", "ram_line", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_cfg_tm[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_tm", "cfg_tm", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ram_line", "ram_line", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_tcam_mem_indirect_op[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("cmd", "cmd", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_tcam_mem_indirect_addr[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("entry_addr", "entry_addr", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("mem_id", "mem_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_tcam_mem_indirect_valid_in[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("valid", "valid", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_tcam_mem_indirect_data_in[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("indirect_data_in", "indirect_data_in", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("value", "value", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_tcam_debug_bus_select[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("select_module", "select_module", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_profiles_key_builder_offsets[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("instance", "instance", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("profile_key_builder_offset", "profile_key_builder_offset", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ram_line", "ram_line", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_profiles_inner_shift[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("instance", "instance", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("profile_inner_shift", "profile_inner_shift", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ram_line", "ram_line", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_profiles_cntxin_sp_id_0[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("profile_sp_id", "profile_sp_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ram_line", "ram_line", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_profiles_cntxin_sp_id_1[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("profile_sp_id", "profile_sp_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ram_line", "ram_line", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_profiles_cntxin_mask[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("instance", "instance", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("profile_cntxin_mask", "profile_cntxin_mask", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ram_line", "ram_line", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_profiles_sp_mask_0[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("profile_sp_mask", "profile_sp_mask", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ram_line", "ram_line", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_profiles_sp_mask_1[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("profile_sp_mask", "profile_sp_mask", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ram_line", "ram_line", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_profiles_sp_mask_2[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("profile_sp_mask", "profile_sp_mask", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ram_line", "ram_line", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_profiles_sp_mask_3[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("profile_sp_mask", "profile_sp_mask", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ram_line", "ram_line", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_profiles_rslt_mux_0[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("profile_rslt_mux", "profile_rslt_mux", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ram_line", "ram_line", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_profiles_rslt_mux_1[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("profile_rslt_mux", "profile_rslt_mux", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ram_line", "ram_line", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_profiles_rslt_mux_2[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("profile_rslt_mux", "profile_rslt_mux", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ram_line", "ram_line", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_profiles_rslt_mux_3[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("profile_rslt_mux", "profile_rslt_mux", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ram_line", "ram_line", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_profiles_rslt_builder[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("instance", "instance", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("profile_rslt_builder", "profile_rslt_builder", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("ram_line", "ram_line", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_profiles_tcam_concat[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("profile_tcam_concat", "profile_tcam_concat", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("en", "en", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[29];
        uint32_t selector_idx = 0;
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "cfg_dinm", .val = cli_tcam_cfg_dinm, .parms = set_cfg_dinm };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "cfg_blksel", .val = cli_tcam_cfg_blksel, .parms = set_cfg_blksel };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "cfg_tm", .val = cli_tcam_cfg_tm, .parms = set_cfg_tm };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "tcam_mem_indirect_op", .val = cli_tcam_tcam_mem_indirect_op, .parms = set_tcam_mem_indirect_op };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "tcam_mem_indirect_addr", .val = cli_tcam_tcam_mem_indirect_addr, .parms = set_tcam_mem_indirect_addr };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "tcam_mem_indirect_valid_in", .val = cli_tcam_tcam_mem_indirect_valid_in, .parms = set_tcam_mem_indirect_valid_in };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "tcam_mem_indirect_data_in", .val = cli_tcam_tcam_mem_indirect_data_in, .parms = set_tcam_mem_indirect_data_in };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "tcam_debug_bus_select", .val = cli_tcam_tcam_debug_bus_select, .parms = set_tcam_debug_bus_select };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "profiles_key_builder_offsets", .val = cli_tcam_profiles_key_builder_offsets, .parms = set_profiles_key_builder_offsets };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "profiles_inner_shift", .val = cli_tcam_profiles_inner_shift, .parms = set_profiles_inner_shift };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "profiles_cntxin_sp_id_0", .val = cli_tcam_profiles_cntxin_sp_id_0, .parms = set_profiles_cntxin_sp_id_0 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "profiles_cntxin_sp_id_1", .val = cli_tcam_profiles_cntxin_sp_id_1, .parms = set_profiles_cntxin_sp_id_1 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "profiles_cntxin_mask", .val = cli_tcam_profiles_cntxin_mask, .parms = set_profiles_cntxin_mask };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "profiles_sp_mask_0", .val = cli_tcam_profiles_sp_mask_0, .parms = set_profiles_sp_mask_0 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "profiles_sp_mask_1", .val = cli_tcam_profiles_sp_mask_1, .parms = set_profiles_sp_mask_1 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "profiles_sp_mask_2", .val = cli_tcam_profiles_sp_mask_2, .parms = set_profiles_sp_mask_2 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "profiles_sp_mask_3", .val = cli_tcam_profiles_sp_mask_3, .parms = set_profiles_sp_mask_3 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "profiles_rslt_mux_0", .val = cli_tcam_profiles_rslt_mux_0, .parms = set_profiles_rslt_mux_0 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "profiles_rslt_mux_1", .val = cli_tcam_profiles_rslt_mux_1, .parms = set_profiles_rslt_mux_1 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "profiles_rslt_mux_2", .val = cli_tcam_profiles_rslt_mux_2, .parms = set_profiles_rslt_mux_2 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "profiles_rslt_mux_3", .val = cli_tcam_profiles_rslt_mux_3, .parms = set_profiles_rslt_mux_3 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "profiles_rslt_builder", .val = cli_tcam_profiles_rslt_builder, .parms = set_profiles_rslt_builder };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "profiles_tcam_concat", .val = cli_tcam_profiles_tcam_concat, .parms = set_profiles_tcam_concat };
        selector_table[selector_idx] = (bdmfmon_enum_val_t) BDMFMON_ENUM_LAST;
        BDMFMON_MAKE_CMD(dir, "set", "set", ag_drv_tcam_cli_set,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_cmd_parm_t get_default[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_cfg_dinm[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_dinm", "cfg_dinm", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_cfg_blksel[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_blksel", "cfg_blksel", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_cfg_tm[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("cfg_tm", "cfg_tm", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_counters_searches[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("counters_searches", "counters_searches", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_counters_hits[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("tcam_idx", "tcam_idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_tcam_mem_indirect_data_out[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("indirect_data", "indirect_data", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_tcam_mem_indirect_data_in[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("indirect_data_in", "indirect_data_in", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_profiles_key_builder_offsets[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("instance", "instance", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("profile_key_builder_offset", "profile_key_builder_offset", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_profiles_inner_shift[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("instance", "instance", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("profile_inner_shift", "profile_inner_shift", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_profiles_cntxin_sp_id_0[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("profile_sp_id", "profile_sp_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_profiles_cntxin_sp_id_1[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("profile_sp_id", "profile_sp_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_profiles_cntxin_mask[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("instance", "instance", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("profile_cntxin_mask", "profile_cntxin_mask", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_profiles_sp_mask_0[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("profile_sp_mask", "profile_sp_mask", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_profiles_sp_mask_1[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("profile_sp_mask", "profile_sp_mask", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_profiles_sp_mask_2[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("profile_sp_mask", "profile_sp_mask", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_profiles_sp_mask_3[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("profile_sp_mask", "profile_sp_mask", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_profiles_rslt_mux_0[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("profile_rslt_mux", "profile_rslt_mux", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_profiles_rslt_mux_1[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("profile_rslt_mux", "profile_rslt_mux", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_profiles_rslt_mux_2[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("profile_rslt_mux", "profile_rslt_mux", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_profiles_rslt_mux_3[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("profile_rslt_mux", "profile_rslt_mux", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_profiles_rslt_builder[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("instance", "instance", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("profile_rslt_builder", "profile_rslt_builder", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_profiles_tcam_concat[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("profile_tcam_concat", "profile_tcam_concat", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[29];
        uint32_t selector_idx = 0;
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "cfg_dinm", .val = cli_tcam_cfg_dinm, .parms = get_cfg_dinm };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "cfg_blksel", .val = cli_tcam_cfg_blksel, .parms = get_cfg_blksel };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "cfg_tm", .val = cli_tcam_cfg_tm, .parms = get_cfg_tm };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "counters_searches", .val = cli_tcam_counters_searches, .parms = get_counters_searches };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "counters_hits", .val = cli_tcam_counters_hits, .parms = get_counters_hits };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "tcam_mem_indirect_op", .val = cli_tcam_tcam_mem_indirect_op, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "tcam_mem_indirect_op_done", .val = cli_tcam_tcam_mem_indirect_op_done, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "tcam_mem_indirect_addr", .val = cli_tcam_tcam_mem_indirect_addr, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "tcam_mem_indirect_valid_in", .val = cli_tcam_tcam_mem_indirect_valid_in, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "tcam_mem_indirect_valid_out", .val = cli_tcam_tcam_mem_indirect_valid_out, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "tcam_mem_indirect_data_out", .val = cli_tcam_tcam_mem_indirect_data_out, .parms = get_tcam_mem_indirect_data_out };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "tcam_mem_indirect_data_in", .val = cli_tcam_tcam_mem_indirect_data_in, .parms = get_tcam_mem_indirect_data_in };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "tcam_debug_bus_select", .val = cli_tcam_tcam_debug_bus_select, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "profiles_key_builder_offsets", .val = cli_tcam_profiles_key_builder_offsets, .parms = get_profiles_key_builder_offsets };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "profiles_inner_shift", .val = cli_tcam_profiles_inner_shift, .parms = get_profiles_inner_shift };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "profiles_cntxin_sp_id_0", .val = cli_tcam_profiles_cntxin_sp_id_0, .parms = get_profiles_cntxin_sp_id_0 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "profiles_cntxin_sp_id_1", .val = cli_tcam_profiles_cntxin_sp_id_1, .parms = get_profiles_cntxin_sp_id_1 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "profiles_cntxin_mask", .val = cli_tcam_profiles_cntxin_mask, .parms = get_profiles_cntxin_mask };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "profiles_sp_mask_0", .val = cli_tcam_profiles_sp_mask_0, .parms = get_profiles_sp_mask_0 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "profiles_sp_mask_1", .val = cli_tcam_profiles_sp_mask_1, .parms = get_profiles_sp_mask_1 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "profiles_sp_mask_2", .val = cli_tcam_profiles_sp_mask_2, .parms = get_profiles_sp_mask_2 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "profiles_sp_mask_3", .val = cli_tcam_profiles_sp_mask_3, .parms = get_profiles_sp_mask_3 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "profiles_rslt_mux_0", .val = cli_tcam_profiles_rslt_mux_0, .parms = get_profiles_rslt_mux_0 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "profiles_rslt_mux_1", .val = cli_tcam_profiles_rslt_mux_1, .parms = get_profiles_rslt_mux_1 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "profiles_rslt_mux_2", .val = cli_tcam_profiles_rslt_mux_2, .parms = get_profiles_rslt_mux_2 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "profiles_rslt_mux_3", .val = cli_tcam_profiles_rslt_mux_3, .parms = get_profiles_rslt_mux_3 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "profiles_rslt_builder", .val = cli_tcam_profiles_rslt_builder, .parms = get_profiles_rslt_builder };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "profiles_tcam_concat", .val = cli_tcam_profiles_tcam_concat, .parms = get_profiles_tcam_concat };
        selector_table[selector_idx] = (bdmfmon_enum_val_t) BDMFMON_ENUM_LAST;
        BDMFMON_MAKE_CMD(dir, "get", "get", bcm_tcam_cli_get,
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
        BDMFMON_MAKE_PARM(dir, "test", "test", ag_drv_tcam_cli_test,
            BDMFMON_MAKE_PARM_ENUM("method", "low: 0000, mid: 1000, high: 1111", enum_table_test_method, 0)            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0));
    }
#endif /* #ifdef HAL_DRV_TEST_ENABLE */

#ifdef HAL_DRV_TEST_ENABLE
    {
        static bdmfmon_cmd_parm_t ext_test_default[] = {
            BDMFMON_MAKE_PARM("tcam_id", "tcam_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name = "cfg_dinm", .val = cli_tcam_cfg_dinm, .parms = ext_test_default},
            { .name = "cfg_blksel", .val = cli_tcam_cfg_blksel, .parms = ext_test_default},
            { .name = "cfg_tm", .val = cli_tcam_cfg_tm, .parms = ext_test_default},
            { .name = "tcam_mem_indirect_data_in", .val = cli_tcam_tcam_mem_indirect_data_in, .parms = ext_test_default},
            { .name = "profiles_key_builder_offsets", .val = cli_tcam_profiles_key_builder_offsets, .parms = ext_test_default},
            { .name = "profiles_inner_shift", .val = cli_tcam_profiles_inner_shift, .parms = ext_test_default},
            { .name = "profiles_cntxin_sp_id_0", .val = cli_tcam_profiles_cntxin_sp_id_0, .parms = ext_test_default},
            { .name = "profiles_cntxin_sp_id_1", .val = cli_tcam_profiles_cntxin_sp_id_1, .parms = ext_test_default},
            { .name = "profiles_cntxin_mask", .val = cli_tcam_profiles_cntxin_mask, .parms = ext_test_default},
            { .name = "profiles_sp_mask_0", .val = cli_tcam_profiles_sp_mask_0, .parms = ext_test_default},
            { .name = "profiles_sp_mask_1", .val = cli_tcam_profiles_sp_mask_1, .parms = ext_test_default},
            { .name = "profiles_sp_mask_2", .val = cli_tcam_profiles_sp_mask_2, .parms = ext_test_default},
            { .name = "profiles_sp_mask_3", .val = cli_tcam_profiles_sp_mask_3, .parms = ext_test_default},
            { .name = "profiles_rslt_mux_0", .val = cli_tcam_profiles_rslt_mux_0, .parms = ext_test_default},
            { .name = "profiles_rslt_mux_1", .val = cli_tcam_profiles_rslt_mux_1, .parms = ext_test_default},
            { .name = "profiles_rslt_mux_2", .val = cli_tcam_profiles_rslt_mux_2, .parms = ext_test_default},
            { .name = "profiles_rslt_mux_3", .val = cli_tcam_profiles_rslt_mux_3, .parms = ext_test_default},
            { .name = "profiles_rslt_builder", .val = cli_tcam_profiles_rslt_builder, .parms = ext_test_default},
            { .name = "profiles_tcam_concat", .val = cli_tcam_profiles_tcam_concat, .parms = ext_test_default},
            BDMFMON_ENUM_LAST
        };
        static bdmfmon_enum_val_t enum_table_test_method[] = {
            { .name = "low", .val = ag_drv_cli_test_method_low },
            { .name = "mid", .val = ag_drv_cli_test_method_mid },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_PARM(dir, "ext_test", "ext_test", ag_drv_tcam_cli_ext_test,
            BDMFMON_MAKE_PARM_ENUM("method", "low: 0000, mid: 1000, high: 1111", enum_table_test_method, 0),
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0),
            BDMFMON_MAKE_PARM("start_idx", "array index to start test", BDMFMON_PARM_UNUMBER, BDMFMON_PARM_FLAG_OPTIONAL),
            BDMFMON_MAKE_PARM("stop_idx", "array index to stop test", BDMFMON_PARM_UNUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    }
#endif /* #ifdef HAL_DRV_TEST_ENABLE */

#ifdef HAL_DRV_TEST_ENABLE
    {
        static bdmfmon_enum_val_t enum_table_address[] = {
            { .name = "CFG_DINM", .val = bdmf_address_cfg_dinm },
            { .name = "CFG_BLKSEL", .val = bdmf_address_cfg_blksel },
            { .name = "CFG_TM", .val = bdmf_address_cfg_tm },
            { .name = "COUNTERS_SEARCHES", .val = bdmf_address_counters_searches },
            { .name = "COUNTERS_HITS", .val = bdmf_address_counters_hits },
            { .name = "TCAM_MEM_INDIRECT_OP", .val = bdmf_address_tcam_mem_indirect_op },
            { .name = "TCAM_MEM_INDIRECT_OP_DONE", .val = bdmf_address_tcam_mem_indirect_op_done },
            { .name = "TCAM_MEM_INDIRECT_ADDR", .val = bdmf_address_tcam_mem_indirect_addr },
            { .name = "TCAM_MEM_INDIRECT_VALID_IN", .val = bdmf_address_tcam_mem_indirect_valid_in },
            { .name = "TCAM_MEM_INDIRECT_VALID_OUT", .val = bdmf_address_tcam_mem_indirect_valid_out },
            { .name = "TCAM_MEM_INDIRECT_DATA_OUT", .val = bdmf_address_tcam_mem_indirect_data_out },
            { .name = "TCAM_MEM_INDIRECT_DATA_IN", .val = bdmf_address_tcam_mem_indirect_data_in },
            { .name = "TCAM_DEBUG_BUS_SELECT", .val = bdmf_address_tcam_debug_bus_select },
            { .name = "PROFILES_KEY_BUILDER_OFFSETS", .val = bdmf_address_profiles_key_builder_offsets },
            { .name = "PROFILES_INNER_SHIFT", .val = bdmf_address_profiles_inner_shift },
            { .name = "PROFILES_CNTXIN_SP_ID_0", .val = bdmf_address_profiles_cntxin_sp_id_0 },
            { .name = "PROFILES_CNTXIN_SP_ID_1", .val = bdmf_address_profiles_cntxin_sp_id_1 },
            { .name = "PROFILES_CNTXIN_MASK", .val = bdmf_address_profiles_cntxin_mask },
            { .name = "PROFILES_SP_MASK_0", .val = bdmf_address_profiles_sp_mask_0 },
            { .name = "PROFILES_SP_MASK_1", .val = bdmf_address_profiles_sp_mask_1 },
            { .name = "PROFILES_SP_MASK_2", .val = bdmf_address_profiles_sp_mask_2 },
            { .name = "PROFILES_SP_MASK_3", .val = bdmf_address_profiles_sp_mask_3 },
            { .name = "PROFILES_RSLT_MUX_0", .val = bdmf_address_profiles_rslt_mux_0 },
            { .name = "PROFILES_RSLT_MUX_1", .val = bdmf_address_profiles_rslt_mux_1 },
            { .name = "PROFILES_RSLT_MUX_2", .val = bdmf_address_profiles_rslt_mux_2 },
            { .name = "PROFILES_RSLT_MUX_3", .val = bdmf_address_profiles_rslt_mux_3 },
            { .name = "PROFILES_RSLT_BUILDER", .val = bdmf_address_profiles_rslt_builder },
            { .name = "PROFILES_TCAM_CONCAT", .val = bdmf_address_profiles_tcam_concat },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_PARM(dir, "address", "address", bcm_tcam_cli_address,
            BDMFMON_MAKE_PARM_ENUM("method", "method", enum_table_address, 0),
            BDMFMON_MAKE_PARM("index1", "tcam_id", BDMFMON_PARM_UNUMBER, BDMFMON_PARM_FLAG_OPTIONAL),
            BDMFMON_MAKE_PARM("index2", "onu_id/alloc_id/port_id/etc...", BDMFMON_PARM_UNUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    }
#endif /* #ifdef HAL_DRV_TEST_ENABLE */

    return dir;
}
#endif /* #ifdef USE_BDMF_SHELL */
