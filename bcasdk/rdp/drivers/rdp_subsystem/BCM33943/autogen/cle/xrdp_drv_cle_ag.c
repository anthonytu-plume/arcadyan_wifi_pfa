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
#include "xrdp_drv_cle_ag.h"

#define BLOCK_ADDR_COUNT_BITS 0
#define BLOCK_ADDR_COUNT (1<<BLOCK_ADDR_COUNT_BITS)

bdmf_error_t ag_drv_cle_cl_block_set(uint8_t cle_id, uint16_t block_idx, bdmf_boolean enable)
{
    uint32_t reg_cl_block = 0;

#ifdef VALIDATE_PARMS
    if ((cle_id >= BLOCK_ADDR_COUNT) ||
       (block_idx >= 272) ||
       (enable >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_cl_block = RU_FIELD_SET(cle_id, CLE, CL_BLOCK, ENABLE, reg_cl_block, enable);

    RU_REG_RAM_WRITE(cle_id, block_idx, CLE, CL_BLOCK, reg_cl_block);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_cle_cl_block_get(uint8_t cle_id, uint16_t block_idx, bdmf_boolean *enable)
{
    uint32_t reg_cl_block;

#ifdef VALIDATE_PARMS
    if (!enable)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((cle_id >= BLOCK_ADDR_COUNT) ||
       (block_idx >= 272))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(cle_id, block_idx, CLE, CL_BLOCK, reg_cl_block);

    *enable = RU_FIELD_GET(cle_id, CLE, CL_BLOCK, ENABLE, reg_cl_block);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_cle_ctrl_set(uint8_t cle_id, bdmf_boolean init, uint16_t max_cycles, uint16_t spare)
{
    uint32_t reg_ctrl = 0;

#ifdef VALIDATE_PARMS
    if ((cle_id >= BLOCK_ADDR_COUNT) ||
       (init >= _1BITS_MAX_VAL_) ||
       (max_cycles >= _12BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ctrl = RU_FIELD_SET(cle_id, CLE, CTRL, INIT, reg_ctrl, init);
    reg_ctrl = RU_FIELD_SET(cle_id, CLE, CTRL, MAX_CYCLES, reg_ctrl, max_cycles);
    reg_ctrl = RU_FIELD_SET(cle_id, CLE, CTRL, SPARE, reg_ctrl, spare);

    RU_REG_WRITE(cle_id, CLE, CTRL, reg_ctrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_cle_ctrl_get(uint8_t cle_id, bdmf_boolean *init, uint16_t *max_cycles, uint16_t *spare)
{
    uint32_t reg_ctrl;

#ifdef VALIDATE_PARMS
    if (!init || !max_cycles || !spare)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((cle_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(cle_id, CLE, CTRL, reg_ctrl);

    *init = RU_FIELD_GET(cle_id, CLE, CTRL, INIT, reg_ctrl);
    *max_cycles = RU_FIELD_GET(cle_id, CLE, CTRL, MAX_CYCLES, reg_ctrl);
    *spare = RU_FIELD_GET(cle_id, CLE, CTRL, SPARE, reg_ctrl);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_cle_update_set(uint8_t cle_id, bdmf_boolean update)
{
    uint32_t reg_update = 0;

#ifdef VALIDATE_PARMS
    if ((cle_id >= BLOCK_ADDR_COUNT) ||
       (update >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_update = RU_FIELD_SET(cle_id, CLE, UPDATE, UPDATE, reg_update, update);

    RU_REG_WRITE(cle_id, CLE, UPDATE, reg_update);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_cle_update_get(uint8_t cle_id, bdmf_boolean *update)
{
    uint32_t reg_update;

#ifdef VALIDATE_PARMS
    if (!update)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((cle_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(cle_id, CLE, UPDATE, reg_update);

    *update = RU_FIELD_GET(cle_id, CLE, UPDATE, UPDATE, reg_update);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_cle_status_set(uint8_t cle_id, bdmf_boolean init_done, bdmf_boolean busy_check)
{
    uint32_t reg_status = 0;

#ifdef VALIDATE_PARMS
    if ((cle_id >= BLOCK_ADDR_COUNT) ||
       (init_done >= _1BITS_MAX_VAL_) ||
       (busy_check >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_status = RU_FIELD_SET(cle_id, CLE, STATUS, INIT_DONE, reg_status, init_done);
    reg_status = RU_FIELD_SET(cle_id, CLE, STATUS, BUSY_CHECK, reg_status, busy_check);

    RU_REG_WRITE(cle_id, CLE, STATUS, reg_status);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_cle_status_get(uint8_t cle_id, bdmf_boolean *init_done, bdmf_boolean *busy_check)
{
    uint32_t reg_status;

#ifdef VALIDATE_PARMS
    if (!init_done || !busy_check)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((cle_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(cle_id, CLE, STATUS, reg_status);

    *init_done = RU_FIELD_GET(cle_id, CLE, STATUS, INIT_DONE, reg_status);
    *busy_check = RU_FIELD_GET(cle_id, CLE, STATUS, BUSY_CHECK, reg_status);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_cle_grp_config_set(uint8_t cle_id, uint8_t grp_idx, uint16_t entry_hi, uint16_t entry_lo)
{
    uint32_t reg_grp_config = 0;

#ifdef VALIDATE_PARMS
    if ((cle_id >= BLOCK_ADDR_COUNT) ||
       (grp_idx >= 6) ||
       (entry_hi >= _9BITS_MAX_VAL_) ||
       (entry_lo >= _9BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_grp_config = RU_FIELD_SET(cle_id, CLE, GRP_CONFIG, ENTRY_HI, reg_grp_config, entry_hi);
    reg_grp_config = RU_FIELD_SET(cle_id, CLE, GRP_CONFIG, ENTRY_LO, reg_grp_config, entry_lo);

    RU_REG_RAM_WRITE(cle_id, grp_idx, CLE, GRP_CONFIG, reg_grp_config);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_cle_grp_config_get(uint8_t cle_id, uint8_t grp_idx, uint16_t *entry_hi, uint16_t *entry_lo)
{
    uint32_t reg_grp_config;

#ifdef VALIDATE_PARMS
    if (!entry_hi || !entry_lo)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((cle_id >= BLOCK_ADDR_COUNT) ||
       (grp_idx >= 6))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(cle_id, grp_idx, CLE, GRP_CONFIG, reg_grp_config);

    *entry_hi = RU_FIELD_GET(cle_id, CLE, GRP_CONFIG, ENTRY_HI, reg_grp_config);
    *entry_lo = RU_FIELD_GET(cle_id, CLE, GRP_CONFIG, ENTRY_LO, reg_grp_config);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_cle_int_status_set(uint8_t cle_id, bdmf_boolean cmd_err, bdmf_boolean timeout_err)
{
    uint32_t reg_int_status = 0;

#ifdef VALIDATE_PARMS
    if ((cle_id >= BLOCK_ADDR_COUNT) ||
       (cmd_err >= _1BITS_MAX_VAL_) ||
       (timeout_err >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_int_status = RU_FIELD_SET(cle_id, CLE, INT_STATUS, CMD_ERR, reg_int_status, cmd_err);
    reg_int_status = RU_FIELD_SET(cle_id, CLE, INT_STATUS, TIMEOUT_ERR, reg_int_status, timeout_err);

    RU_REG_WRITE(cle_id, CLE, INT_STATUS, reg_int_status);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_cle_int_status_get(uint8_t cle_id, bdmf_boolean *cmd_err, bdmf_boolean *timeout_err)
{
    uint32_t reg_int_status;

#ifdef VALIDATE_PARMS
    if (!cmd_err || !timeout_err)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((cle_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(cle_id, CLE, INT_STATUS, reg_int_status);

    *cmd_err = RU_FIELD_GET(cle_id, CLE, INT_STATUS, CMD_ERR, reg_int_status);
    *timeout_err = RU_FIELD_GET(cle_id, CLE, INT_STATUS, TIMEOUT_ERR, reg_int_status);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_cle_int_mask_set(uint8_t cle_id, bdmf_boolean cmd_err, bdmf_boolean timeout_err)
{
    uint32_t reg_int_mask = 0;

#ifdef VALIDATE_PARMS
    if ((cle_id >= BLOCK_ADDR_COUNT) ||
       (cmd_err >= _1BITS_MAX_VAL_) ||
       (timeout_err >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_int_mask = RU_FIELD_SET(cle_id, CLE, INT_MASK, CMD_ERR, reg_int_mask, cmd_err);
    reg_int_mask = RU_FIELD_SET(cle_id, CLE, INT_MASK, TIMEOUT_ERR, reg_int_mask, timeout_err);

    RU_REG_WRITE(cle_id, CLE, INT_MASK, reg_int_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_cle_int_mask_get(uint8_t cle_id, bdmf_boolean *cmd_err, bdmf_boolean *timeout_err)
{
    uint32_t reg_int_mask;

#ifdef VALIDATE_PARMS
    if (!cmd_err || !timeout_err)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((cle_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(cle_id, CLE, INT_MASK, reg_int_mask);

    *cmd_err = RU_FIELD_GET(cle_id, CLE, INT_MASK, CMD_ERR, reg_int_mask);
    *timeout_err = RU_FIELD_GET(cle_id, CLE, INT_MASK, TIMEOUT_ERR, reg_int_mask);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_cle_ctrl_1_set(uint8_t cle_id, bdmf_boolean cmd_stop, bdmf_boolean cmd_disable)
{
    uint32_t reg_ctrl_1 = 0;

#ifdef VALIDATE_PARMS
    if ((cle_id >= BLOCK_ADDR_COUNT) ||
       (cmd_stop >= _1BITS_MAX_VAL_) ||
       (cmd_disable >= _1BITS_MAX_VAL_))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_ctrl_1 = RU_FIELD_SET(cle_id, CLE, CTRL_1, CMD_STOP, reg_ctrl_1, cmd_stop);
    reg_ctrl_1 = RU_FIELD_SET(cle_id, CLE, CTRL_1, CMD_DISABLE, reg_ctrl_1, cmd_disable);

    RU_REG_WRITE(cle_id, CLE, CTRL_1, reg_ctrl_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_cle_ctrl_1_get(uint8_t cle_id, bdmf_boolean *cmd_stop, bdmf_boolean *cmd_disable)
{
    uint32_t reg_ctrl_1;

#ifdef VALIDATE_PARMS
    if (!cmd_stop || !cmd_disable)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((cle_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(cle_id, CLE, CTRL_1, reg_ctrl_1);

    *cmd_stop = RU_FIELD_GET(cle_id, CLE, CTRL_1, CMD_STOP, reg_ctrl_1);
    *cmd_disable = RU_FIELD_GET(cle_id, CLE, CTRL_1, CMD_DISABLE, reg_ctrl_1);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_cle_sts_set(uint8_t cle_id, uint32_t debug)
{
    uint32_t reg_sts = 0;

#ifdef VALIDATE_PARMS
    if ((cle_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sts = RU_FIELD_SET(cle_id, CLE, STS, DEBUG, reg_sts, debug);

    RU_REG_WRITE(cle_id, CLE, STS, reg_sts);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_cle_sts_get(uint8_t cle_id, uint32_t *debug)
{
    uint32_t reg_sts;

#ifdef VALIDATE_PARMS
    if (!debug)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((cle_id >= BLOCK_ADDR_COUNT))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_READ_IN_PLACE(cle_id, CLE, STS, reg_sts);

    *debug = RU_FIELD_GET(cle_id, CLE, STS, DEBUG, reg_sts);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_cle_key_set(uint8_t cle_id, uint8_t word_idx, uint32_t key)
{
    uint32_t reg_key = 0;

#ifdef VALIDATE_PARMS
    if ((cle_id >= BLOCK_ADDR_COUNT) ||
       (word_idx >= 24))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_key = RU_FIELD_SET(cle_id, CLE, KEY, KEY, reg_key, key);

    RU_REG_RAM_WRITE(cle_id, word_idx, CLE, KEY, reg_key);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_cle_key_get(uint8_t cle_id, uint8_t word_idx, uint32_t *key)
{
    uint32_t reg_key;

#ifdef VALIDATE_PARMS
    if (!key)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((cle_id >= BLOCK_ADDR_COUNT) ||
       (word_idx >= 24))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(cle_id, word_idx, CLE, KEY, reg_key);

    *key = RU_FIELD_GET(cle_id, CLE, KEY, KEY, reg_key);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_cle_sts_block_set(uint8_t cle_id, uint16_t block_idx, uint32_t debug)
{
    uint32_t reg_sts_block = 0;

#ifdef VALIDATE_PARMS
    if ((cle_id >= BLOCK_ADDR_COUNT) ||
       (block_idx >= 272))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_sts_block = RU_FIELD_SET(cle_id, CLE, STS_BLOCK, DEBUG, reg_sts_block, debug);

    RU_REG_RAM_WRITE(cle_id, block_idx, CLE, STS_BLOCK, reg_sts_block);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_cle_sts_block_get(uint8_t cle_id, uint16_t block_idx, uint32_t *debug)
{
    uint32_t reg_sts_block;

#ifdef VALIDATE_PARMS
    if (!debug)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((cle_id >= BLOCK_ADDR_COUNT) ||
       (block_idx >= 272))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(cle_id, block_idx, CLE, STS_BLOCK, reg_sts_block);

    *debug = RU_FIELD_GET(cle_id, CLE, STS_BLOCK, DEBUG, reg_sts_block);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_cle_data_set(uint8_t cle_id, uint32_t mem_idx, uint32_t data)
{
    uint32_t reg_data = 0;

#ifdef VALIDATE_PARMS
    if ((cle_id >= BLOCK_ADDR_COUNT) ||
       (mem_idx >= 139264))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    reg_data = RU_FIELD_SET(cle_id, CLE, DATA, DATA, reg_data, data);

    RU_REG_RAM_WRITE(cle_id, mem_idx, CLE, DATA, reg_data);

    return BDMF_ERR_OK;
}

bdmf_error_t ag_drv_cle_data_get(uint8_t cle_id, uint32_t mem_idx, uint32_t *data)
{
    uint32_t reg_data;

#ifdef VALIDATE_PARMS
    if (!data)
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_PARM), BDMF_ERR_PARM);
        return BDMF_ERR_PARM;
    }
    if ((cle_id >= BLOCK_ADDR_COUNT) ||
       (mem_idx >= 139264))
    {
        bdmf_trace("ERROR driver %s:%u| err=%s (%d)\n", __FILE__, __LINE__, bdmf_strerror(BDMF_ERR_RANGE), BDMF_ERR_RANGE);
        return BDMF_ERR_RANGE;
    }
#endif

    RU_REG_RAM_READ_IN_PLACE(cle_id, mem_idx, CLE, DATA, reg_data);

    *data = RU_FIELD_GET(cle_id, CLE, DATA, DATA, reg_data);

    return BDMF_ERR_OK;
}

#ifdef USE_BDMF_SHELL

typedef enum
{
    bdmf_address_cl_block,
    bdmf_address_ctrl,
    bdmf_address_update,
    bdmf_address_status,
    bdmf_address_grp_config,
    bdmf_address_int_status,
    bdmf_address_int_mask,
    bdmf_address_ctrl_1,
    bdmf_address_sts,
    bdmf_address_key,
    bdmf_address_sts_block,
    bdmf_address_data,
}
bdmf_address;

static int ag_drv_cle_cli_set(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t ag_err;

    switch (parm[0].value.unumber)
    {
    case cli_cle_cl_block:
        ag_err = ag_drv_cle_cl_block_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_cle_ctrl:
        ag_err = ag_drv_cle_ctrl_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case cli_cle_update:
        ag_err = ag_drv_cle_update_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_cle_status:
        ag_err = ag_drv_cle_status_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_cle_grp_config:
        ag_err = ag_drv_cle_grp_config_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber, parm[4].value.unumber);
        break;
    case cli_cle_int_status:
        ag_err = ag_drv_cle_int_status_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_cle_int_mask:
        ag_err = ag_drv_cle_int_mask_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_cle_ctrl_1:
        ag_err = ag_drv_cle_ctrl_1_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_cle_sts:
        ag_err = ag_drv_cle_sts_set(parm[1].value.unumber, parm[2].value.unumber);
        break;
    case cli_cle_key:
        ag_err = ag_drv_cle_key_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_cle_sts_block:
        ag_err = ag_drv_cle_sts_block_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    case cli_cle_data:
        ag_err = ag_drv_cle_data_set(parm[1].value.unumber, parm[2].value.unumber, parm[3].value.unumber);
        break;
    default:
        ag_err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return ag_err;
}

int bcm_cle_cli_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_error_t ag_err;

    switch (parm[0].value.unumber)
    {
    case cli_cle_cl_block:
    {
        bdmf_boolean enable;
        ag_err = ag_drv_cle_cl_block_get(parm[1].value.unumber, parm[2].value.unumber, &enable);
        bdmf_session_print(session, "enable = %u = 0x%x\n", enable, enable);
        break;
    }
    case cli_cle_ctrl:
    {
        bdmf_boolean init;
        uint16_t max_cycles;
        uint16_t spare;
        ag_err = ag_drv_cle_ctrl_get(parm[1].value.unumber, &init, &max_cycles, &spare);
        bdmf_session_print(session, "init = %u = 0x%x\n", init, init);
        bdmf_session_print(session, "max_cycles = %u = 0x%x\n", max_cycles, max_cycles);
        bdmf_session_print(session, "spare = %u = 0x%x\n", spare, spare);
        break;
    }
    case cli_cle_update:
    {
        bdmf_boolean update;
        ag_err = ag_drv_cle_update_get(parm[1].value.unumber, &update);
        bdmf_session_print(session, "update = %u = 0x%x\n", update, update);
        break;
    }
    case cli_cle_status:
    {
        bdmf_boolean init_done;
        bdmf_boolean busy_check;
        ag_err = ag_drv_cle_status_get(parm[1].value.unumber, &init_done, &busy_check);
        bdmf_session_print(session, "init_done = %u = 0x%x\n", init_done, init_done);
        bdmf_session_print(session, "busy_check = %u = 0x%x\n", busy_check, busy_check);
        break;
    }
    case cli_cle_grp_config:
    {
        uint16_t entry_hi;
        uint16_t entry_lo;
        ag_err = ag_drv_cle_grp_config_get(parm[1].value.unumber, parm[2].value.unumber, &entry_hi, &entry_lo);
        bdmf_session_print(session, "entry_hi = %u = 0x%x\n", entry_hi, entry_hi);
        bdmf_session_print(session, "entry_lo = %u = 0x%x\n", entry_lo, entry_lo);
        break;
    }
    case cli_cle_int_status:
    {
        bdmf_boolean cmd_err;
        bdmf_boolean timeout_err;
        ag_err = ag_drv_cle_int_status_get(parm[1].value.unumber, &cmd_err, &timeout_err);
        bdmf_session_print(session, "cmd_err = %u = 0x%x\n", cmd_err, cmd_err);
        bdmf_session_print(session, "timeout_err = %u = 0x%x\n", timeout_err, timeout_err);
        break;
    }
    case cli_cle_int_mask:
    {
        bdmf_boolean cmd_err;
        bdmf_boolean timeout_err;
        ag_err = ag_drv_cle_int_mask_get(parm[1].value.unumber, &cmd_err, &timeout_err);
        bdmf_session_print(session, "cmd_err = %u = 0x%x\n", cmd_err, cmd_err);
        bdmf_session_print(session, "timeout_err = %u = 0x%x\n", timeout_err, timeout_err);
        break;
    }
    case cli_cle_ctrl_1:
    {
        bdmf_boolean cmd_stop;
        bdmf_boolean cmd_disable;
        ag_err = ag_drv_cle_ctrl_1_get(parm[1].value.unumber, &cmd_stop, &cmd_disable);
        bdmf_session_print(session, "cmd_stop = %u = 0x%x\n", cmd_stop, cmd_stop);
        bdmf_session_print(session, "cmd_disable = %u = 0x%x\n", cmd_disable, cmd_disable);
        break;
    }
    case cli_cle_sts:
    {
        uint32_t debug;
        ag_err = ag_drv_cle_sts_get(parm[1].value.unumber, &debug);
        bdmf_session_print(session, "debug = %u = 0x%x\n", debug, debug);
        break;
    }
    case cli_cle_key:
    {
        uint32_t key;
        ag_err = ag_drv_cle_key_get(parm[1].value.unumber, parm[2].value.unumber, &key);
        bdmf_session_print(session, "key = %u = 0x%x\n", key, key);
        break;
    }
    case cli_cle_sts_block:
    {
        uint32_t debug;
        ag_err = ag_drv_cle_sts_block_get(parm[1].value.unumber, parm[2].value.unumber, &debug);
        bdmf_session_print(session, "debug = %u = 0x%x\n", debug, debug);
        break;
    }
    case cli_cle_data:
    {
        uint32_t data;
        ag_err = ag_drv_cle_data_get(parm[1].value.unumber, parm[2].value.unumber, &data);
        bdmf_session_print(session, "data = %u = 0x%x\n", data, data);
        break;
    }
    default:
        ag_err = BDMF_ERR_NOT_SUPPORTED;
        break;
    }
    return ag_err;
}

#ifdef HAL_DRV_TEST_ENABLE
static int ag_drv_cle_cli_test(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_test_method m = parm[0].value.unumber;
    uint8_t cle_id = parm[1].value.unumber;
    bdmf_error_t ag_err = BDMF_ERR_OK;
    uint32_t test_success_cnt = 0;
    uint32_t test_failure_cnt = 0;

    {
        uint16_t block_idx = gtmv(m, 8);
        bdmf_boolean enable = gtmv(m, 1);
        bdmf_session_print(session, "ag_drv_cle_cl_block_set(%u %u %u)\n", cle_id, block_idx,
            enable);
        ag_err = ag_drv_cle_cl_block_set(cle_id, block_idx, enable);
        if (!ag_err)
            ag_err = ag_drv_cle_cl_block_get(cle_id, block_idx, &enable);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_cle_cl_block_get(%u %u %u)\n", cle_id, block_idx,
                enable);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (enable != gtmv(m, 1))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        bdmf_boolean init = gtmv(m, 1);
        uint16_t max_cycles = gtmv(m, 12);
        uint16_t spare = gtmv(m, 16);
        bdmf_session_print(session, "ag_drv_cle_ctrl_set(%u %u %u %u)\n", cle_id,
            init, max_cycles, spare);
        ag_err = ag_drv_cle_ctrl_set(cle_id, init, max_cycles, spare);
        if (!ag_err)
            ag_err = ag_drv_cle_ctrl_get(cle_id, &init, &max_cycles, &spare);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_cle_ctrl_get(%u %u %u %u)\n", cle_id,
                init, max_cycles, spare);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (init != gtmv(m, 1) || max_cycles != gtmv(m, 12) || spare != gtmv(m, 16))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        bdmf_boolean update = gtmv(m, 1);
        bdmf_session_print(session, "ag_drv_cle_update_set(%u %u)\n", cle_id,
            update);
        ag_err = ag_drv_cle_update_set(cle_id, update);
        if (!ag_err)
            ag_err = ag_drv_cle_update_get(cle_id, &update);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_cle_update_get(%u %u)\n", cle_id,
                update);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (update != gtmv(m, 1))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        bdmf_boolean init_done = gtmv(m, 1);
        bdmf_boolean busy_check = gtmv(m, 1);
        bdmf_session_print(session, "ag_drv_cle_status_set(%u %u %u)\n", cle_id,
            init_done, busy_check);
        ag_err = ag_drv_cle_status_set(cle_id, init_done, busy_check);
        if (!ag_err)
            ag_err = ag_drv_cle_status_get(cle_id, &init_done, &busy_check);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_cle_status_get(%u %u %u)\n", cle_id,
                init_done, busy_check);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (init_done != gtmv(m, 1) || busy_check != gtmv(m, 1))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t grp_idx = gtmv(m, 2);
        uint16_t entry_hi = gtmv(m, 9);
        uint16_t entry_lo = gtmv(m, 9);
        bdmf_session_print(session, "ag_drv_cle_grp_config_set(%u %u %u %u)\n", cle_id, grp_idx,
            entry_hi, entry_lo);
        ag_err = ag_drv_cle_grp_config_set(cle_id, grp_idx, entry_hi, entry_lo);
        if (!ag_err)
            ag_err = ag_drv_cle_grp_config_get(cle_id, grp_idx, &entry_hi, &entry_lo);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_cle_grp_config_get(%u %u %u %u)\n", cle_id, grp_idx,
                entry_hi, entry_lo);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (entry_hi != gtmv(m, 9) || entry_lo != gtmv(m, 9))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        bdmf_boolean cmd_err = gtmv(m, 1);
        bdmf_boolean timeout_err = gtmv(m, 1);
        bdmf_session_print(session, "ag_drv_cle_int_status_set(%u %u %u)\n", cle_id,
            cmd_err, timeout_err);
        ag_err = ag_drv_cle_int_status_set(cle_id, cmd_err, timeout_err);
        if (!ag_err)
            ag_err = ag_drv_cle_int_status_get(cle_id, &cmd_err, &timeout_err);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_cle_int_status_get(%u %u %u)\n", cle_id,
                cmd_err, timeout_err);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (cmd_err != gtmv(m, 1) || timeout_err != gtmv(m, 1))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        bdmf_boolean cmd_err = gtmv(m, 1);
        bdmf_boolean timeout_err = gtmv(m, 1);
        bdmf_session_print(session, "ag_drv_cle_int_mask_set(%u %u %u)\n", cle_id,
            cmd_err, timeout_err);
        ag_err = ag_drv_cle_int_mask_set(cle_id, cmd_err, timeout_err);
        if (!ag_err)
            ag_err = ag_drv_cle_int_mask_get(cle_id, &cmd_err, &timeout_err);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_cle_int_mask_get(%u %u %u)\n", cle_id,
                cmd_err, timeout_err);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (cmd_err != gtmv(m, 1) || timeout_err != gtmv(m, 1))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        bdmf_boolean cmd_stop = gtmv(m, 1);
        bdmf_boolean cmd_disable = gtmv(m, 1);
        bdmf_session_print(session, "ag_drv_cle_ctrl_1_set(%u %u %u)\n", cle_id,
            cmd_stop, cmd_disable);
        ag_err = ag_drv_cle_ctrl_1_set(cle_id, cmd_stop, cmd_disable);
        if (!ag_err)
            ag_err = ag_drv_cle_ctrl_1_get(cle_id, &cmd_stop, &cmd_disable);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_cle_ctrl_1_get(%u %u %u)\n", cle_id,
                cmd_stop, cmd_disable);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (cmd_stop != gtmv(m, 1) || cmd_disable != gtmv(m, 1))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t debug = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_cle_sts_set(%u %u)\n", cle_id,
            debug);
        ag_err = ag_drv_cle_sts_set(cle_id, debug);
        if (!ag_err)
            ag_err = ag_drv_cle_sts_get(cle_id, &debug);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_cle_sts_get(%u %u)\n", cle_id,
                debug);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (debug != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint8_t word_idx = gtmv(m, 4);
        uint32_t key = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_cle_key_set(%u %u %u)\n", cle_id, word_idx,
            key);
        ag_err = ag_drv_cle_key_set(cle_id, word_idx, key);
        if (!ag_err)
            ag_err = ag_drv_cle_key_get(cle_id, word_idx, &key);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_cle_key_get(%u %u %u)\n", cle_id, word_idx,
                key);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (key != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint16_t block_idx = gtmv(m, 8);
        uint32_t debug = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_cle_sts_block_set(%u %u %u)\n", cle_id, block_idx,
            debug);
        ag_err = ag_drv_cle_sts_block_set(cle_id, block_idx, debug);
        if (!ag_err)
            ag_err = ag_drv_cle_sts_block_get(cle_id, block_idx, &debug);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_cle_sts_block_get(%u %u %u)\n", cle_id, block_idx,
                debug);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (debug != gtmv(m, 32))
        {
            test_failure_cnt++;
            bdmf_session_print(session, "  register failed match; failures=%u\n", test_failure_cnt);        }
        else
        {
            test_success_cnt++;
        }
    }

    {
        uint32_t mem_idx = gtmv(m, 17);
        uint32_t data = gtmv(m, 32);
        bdmf_session_print(session, "ag_drv_cle_data_set(%u %u %u)\n", cle_id, mem_idx,
            data);
        ag_err = ag_drv_cle_data_set(cle_id, mem_idx, data);
        if (!ag_err)
            ag_err = ag_drv_cle_data_get(cle_id, mem_idx, &data);

        if (!ag_err)
        {
            bdmf_session_print(session, "ag_drv_cle_data_get(%u %u %u)\n", cle_id, mem_idx,
                data);
        }
        else
        {
            return BDMF_ERR_IO;
        }

        if (data != gtmv(m, 32))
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
static int ag_drv_cle_cli_ext_test(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bdmf_test_method m, input_method = parm[0].value.unumber;
    uint8_t cle_id = parm[2].value.unumber;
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
    case cli_cle_cl_block:
    {
        uint16_t max_block_idx = 272;
        uint16_t block_idx = gtmv(m, 8);
        bdmf_boolean enable = gtmv(m, 1);

        if ((start_idx >= max_block_idx) || (stop_idx >= max_block_idx))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_block_idx);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (block_idx = 0; block_idx < max_block_idx; block_idx++)
        {
            bdmf_session_print(session, "ag_drv_cle_cl_block_set(%u %u %u)\n", cle_id, block_idx,
                enable);
            ag_err = ag_drv_cle_cl_block_set(cle_id, block_idx, enable);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", block_idx);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        enable = gtmv(m, 1);

        for (block_idx = start_idx; block_idx <= stop_idx; block_idx++)
        {
            bdmf_session_print(session, "ag_drv_cle_cl_block_set(%u %u %u)\n", cle_id, block_idx,
                enable);
            ag_err = ag_drv_cle_cl_block_set(cle_id, block_idx, enable);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", block_idx);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (block_idx = 0; block_idx < max_block_idx; block_idx++)
        {
            if (block_idx < start_idx || block_idx > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_cle_cl_block_get(cle_id, block_idx, &enable);

            bdmf_session_print(session, "ag_drv_cle_cl_block_get(%u %u %u)\n", cle_id, block_idx,
                enable);

            if (enable != gtmv(m, 1) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", block_idx);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of cl_block completed. Number of tested entries %u.\n", max_block_idx);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_cle_grp_config:
    {
        uint8_t max_grp_idx = 6;
        uint8_t grp_idx = gtmv(m, 2);
        uint16_t entry_hi = gtmv(m, 9);
        uint16_t entry_lo = gtmv(m, 9);

        if ((start_idx >= max_grp_idx) || (stop_idx >= max_grp_idx))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_grp_idx);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (grp_idx = 0; grp_idx < max_grp_idx; grp_idx++)
        {
            bdmf_session_print(session, "ag_drv_cle_grp_config_set(%u %u %u %u)\n", cle_id, grp_idx,
                entry_hi, entry_lo);
            ag_err = ag_drv_cle_grp_config_set(cle_id, grp_idx, entry_hi, entry_lo);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", grp_idx);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        entry_hi = gtmv(m, 9);
        entry_lo = gtmv(m, 9);

        for (grp_idx = start_idx; grp_idx <= stop_idx; grp_idx++)
        {
            bdmf_session_print(session, "ag_drv_cle_grp_config_set(%u %u %u %u)\n", cle_id, grp_idx,
                entry_hi, entry_lo);
            ag_err = ag_drv_cle_grp_config_set(cle_id, grp_idx, entry_hi, entry_lo);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", grp_idx);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (grp_idx = 0; grp_idx < max_grp_idx; grp_idx++)
        {
            if (grp_idx < start_idx || grp_idx > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_cle_grp_config_get(cle_id, grp_idx, &entry_hi, &entry_lo);

            bdmf_session_print(session, "ag_drv_cle_grp_config_get(%u %u %u %u)\n", cle_id, grp_idx,
                entry_hi, entry_lo);

            if (entry_hi != gtmv(m, 9) || entry_lo != gtmv(m, 9) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", grp_idx);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of grp_config completed. Number of tested entries %u.\n", max_grp_idx);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_cle_key:
    {
        uint8_t max_word_idx = 24;
        uint8_t word_idx = gtmv(m, 4);
        uint32_t key = gtmv(m, 32);

        if ((start_idx >= max_word_idx) || (stop_idx >= max_word_idx))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_word_idx);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (word_idx = 0; word_idx < max_word_idx; word_idx++)
        {
            bdmf_session_print(session, "ag_drv_cle_key_set(%u %u %u)\n", cle_id, word_idx,
                key);
            ag_err = ag_drv_cle_key_set(cle_id, word_idx, key);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", word_idx);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        key = gtmv(m, 32);

        for (word_idx = start_idx; word_idx <= stop_idx; word_idx++)
        {
            bdmf_session_print(session, "ag_drv_cle_key_set(%u %u %u)\n", cle_id, word_idx,
                key);
            ag_err = ag_drv_cle_key_set(cle_id, word_idx, key);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", word_idx);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (word_idx = 0; word_idx < max_word_idx; word_idx++)
        {
            if (word_idx < start_idx || word_idx > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_cle_key_get(cle_id, word_idx, &key);

            bdmf_session_print(session, "ag_drv_cle_key_get(%u %u %u)\n", cle_id, word_idx,
                key);

            if (key != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", word_idx);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of key completed. Number of tested entries %u.\n", max_word_idx);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_cle_sts_block:
    {
        uint16_t max_block_idx = 272;
        uint16_t block_idx = gtmv(m, 8);
        uint32_t debug = gtmv(m, 32);

        if ((start_idx >= max_block_idx) || (stop_idx >= max_block_idx))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_block_idx);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (block_idx = 0; block_idx < max_block_idx; block_idx++)
        {
            bdmf_session_print(session, "ag_drv_cle_sts_block_set(%u %u %u)\n", cle_id, block_idx,
                debug);
            ag_err = ag_drv_cle_sts_block_set(cle_id, block_idx, debug);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", block_idx);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        debug = gtmv(m, 32);

        for (block_idx = start_idx; block_idx <= stop_idx; block_idx++)
        {
            bdmf_session_print(session, "ag_drv_cle_sts_block_set(%u %u %u)\n", cle_id, block_idx,
                debug);
            ag_err = ag_drv_cle_sts_block_set(cle_id, block_idx, debug);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", block_idx);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (block_idx = 0; block_idx < max_block_idx; block_idx++)
        {
            if (block_idx < start_idx || block_idx > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_cle_sts_block_get(cle_id, block_idx, &debug);

            bdmf_session_print(session, "ag_drv_cle_sts_block_get(%u %u %u)\n", cle_id, block_idx,
                debug);

            if (debug != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", block_idx);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of sts_block completed. Number of tested entries %u.\n", max_block_idx);
        bdmf_session_print(session, "SUCCESSES: %u, FAILURES: %u\n", ext_test_success_cnt, ext_test_failure_cnt);
        bdmf_session_print(session, "========================================================================\n\n");

        break;
    }
    case cli_cle_data:
    {
        uint32_t max_mem_idx = 139264;
        uint32_t mem_idx = gtmv(m, 17);
        uint32_t data = gtmv(m, 32);

        if ((start_idx >= max_mem_idx) || (stop_idx >= max_mem_idx))
        {
            bdmf_session_print(session, "ERROR: start_idx and stop_idx must be < %u\n", max_mem_idx);
            return BDMF_ERR_PARM;
        }

        bdmf_session_print(session, "\n ======== Set all array entries to the init values ========\n");
        for (mem_idx = 0; mem_idx < max_mem_idx; mem_idx++)
        {
            bdmf_session_print(session, "ag_drv_cle_data_set(%u %u %u)\n", cle_id, mem_idx,
                data);
            ag_err = ag_drv_cle_data_set(cle_id, mem_idx, data);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting init value to array entry %u\n", mem_idx);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Set the specified entries [%u..%u] ========\n", start_idx, stop_idx);
        /* Set the specified entries to values according to the method */
        m = input_method;
        data = gtmv(m, 32);

        for (mem_idx = start_idx; mem_idx <= stop_idx; mem_idx++)
        {
            bdmf_session_print(session, "ag_drv_cle_data_set(%u %u %u)\n", cle_id, mem_idx,
                data);
            ag_err = ag_drv_cle_data_set(cle_id, mem_idx, data);
            if (ag_err)
            {
                bdmf_session_print(session, "Error on setting value to array entry %u\n", mem_idx);
                return BDMF_ERR_IO;
            }
        }

        bdmf_session_print(session, "\n ======== Read and check all array entries ========\n");
        input_method = m; 
        for (mem_idx = 0; mem_idx < max_mem_idx; mem_idx++)
        {
            if (mem_idx < start_idx || mem_idx > stop_idx)
                m = ag_drv_cli_test_method_high; /* method for checking "unchanged" entries */
            else
                m = input_method; /* method for checking entries [start_idx..stop_idx] */

            ag_err = ag_drv_cle_data_get(cle_id, mem_idx, &data);

            bdmf_session_print(session, "ag_drv_cle_data_get(%u %u %u)\n", cle_id, mem_idx,
                data);

            if (data != gtmv(m, 32) || 0)
            {
                bdmf_session_print(session, "Test failed on comparing set and get results of entry %u\n", mem_idx);
                ext_test_failure_cnt++;
            }
            else
            {
                ext_test_success_cnt++;
            }
        }

        bdmf_session_print(session, "========================================================================\n");
        bdmf_session_print(session, "Test of data completed. Number of tested entries %u.\n", max_mem_idx);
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
static int ag_drv_cle_cli_address(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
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
    case bdmf_address_cl_block: reg = &RU_REG(CLE, CL_BLOCK); blk = &RU_BLK(CLE); break;
    case bdmf_address_ctrl: reg = &RU_REG(CLE, CTRL); blk = &RU_BLK(CLE); break;
    case bdmf_address_update: reg = &RU_REG(CLE, UPDATE); blk = &RU_BLK(CLE); break;
    case bdmf_address_status: reg = &RU_REG(CLE, STATUS); blk = &RU_BLK(CLE); break;
    case bdmf_address_grp_config: reg = &RU_REG(CLE, GRP_CONFIG); blk = &RU_BLK(CLE); break;
    case bdmf_address_int_status: reg = &RU_REG(CLE, INT_STATUS); blk = &RU_BLK(CLE); break;
    case bdmf_address_int_mask: reg = &RU_REG(CLE, INT_MASK); blk = &RU_BLK(CLE); break;
    case bdmf_address_ctrl_1: reg = &RU_REG(CLE, CTRL_1); blk = &RU_BLK(CLE); break;
    case bdmf_address_sts: reg = &RU_REG(CLE, STS); blk = &RU_BLK(CLE); break;
    case bdmf_address_key: reg = &RU_REG(CLE, KEY); blk = &RU_BLK(CLE); break;
    case bdmf_address_sts_block: reg = &RU_REG(CLE, STS_BLOCK); blk = &RU_BLK(CLE); break;
    case bdmf_address_data: reg = &RU_REG(CLE, DATA); blk = &RU_BLK(CLE); break;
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

bdmfmon_handle_t ag_drv_cle_cli_init(bdmfmon_handle_t root_dir)
{
    bdmfmon_handle_t dir;

    dir = bdmfmon_dir_add(root_dir, "cle", "cle", NULL);
    BUG_ON(dir == NULL);

    {
        static bdmfmon_cmd_parm_t set_cl_block[] = {
            BDMFMON_MAKE_PARM("cle_id", "cle_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("block_idx", "block_idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("enable", "enable", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ctrl[] = {
            BDMFMON_MAKE_PARM("cle_id", "cle_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("init", "init", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("max_cycles", "max_cycles", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("spare", "spare", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_update[] = {
            BDMFMON_MAKE_PARM("cle_id", "cle_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("update", "update", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_status[] = {
            BDMFMON_MAKE_PARM("cle_id", "cle_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("init_done", "init_done", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("busy_check", "busy_check", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_grp_config[] = {
            BDMFMON_MAKE_PARM("cle_id", "cle_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("grp_idx", "grp_idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("entry_hi", "entry_hi", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("entry_lo", "entry_lo", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_int_status[] = {
            BDMFMON_MAKE_PARM("cle_id", "cle_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("cmd_err", "cmd_err", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("timeout_err", "timeout_err", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_int_mask[] = {
            BDMFMON_MAKE_PARM("cle_id", "cle_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("cmd_err", "cmd_err", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("timeout_err", "timeout_err", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_ctrl_1[] = {
            BDMFMON_MAKE_PARM("cle_id", "cle_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("cmd_stop", "cmd_stop", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("cmd_disable", "cmd_disable", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sts[] = {
            BDMFMON_MAKE_PARM("cle_id", "cle_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("debug", "debug", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_key[] = {
            BDMFMON_MAKE_PARM("cle_id", "cle_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("word_idx", "word_idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("key", "key", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_sts_block[] = {
            BDMFMON_MAKE_PARM("cle_id", "cle_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("block_idx", "block_idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("debug", "debug", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t set_data[] = {
            BDMFMON_MAKE_PARM("cle_id", "cle_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("mem_idx", "mem_idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("data", "data", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[13];
        uint32_t selector_idx = 0;
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "cl_block", .val = cli_cle_cl_block, .parms = set_cl_block };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "ctrl", .val = cli_cle_ctrl, .parms = set_ctrl };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "update", .val = cli_cle_update, .parms = set_update };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "status", .val = cli_cle_status, .parms = set_status };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "grp_config", .val = cli_cle_grp_config, .parms = set_grp_config };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "int_status", .val = cli_cle_int_status, .parms = set_int_status };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "int_mask", .val = cli_cle_int_mask, .parms = set_int_mask };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "ctrl_1", .val = cli_cle_ctrl_1, .parms = set_ctrl_1 };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "sts", .val = cli_cle_sts, .parms = set_sts };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "key", .val = cli_cle_key, .parms = set_key };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "sts_block", .val = cli_cle_sts_block, .parms = set_sts_block };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "data", .val = cli_cle_data, .parms = set_data };
        selector_table[selector_idx] = (bdmfmon_enum_val_t) BDMFMON_ENUM_LAST;
        BDMFMON_MAKE_CMD(dir, "set", "set", ag_drv_cle_cli_set,
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0));
    }
    {
        static bdmfmon_cmd_parm_t get_default[] = {
            BDMFMON_MAKE_PARM("cle_id", "cle_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_cl_block[] = {
            BDMFMON_MAKE_PARM("cle_id", "cle_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("block_idx", "block_idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_grp_config[] = {
            BDMFMON_MAKE_PARM("cle_id", "cle_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("grp_idx", "grp_idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_key[] = {
            BDMFMON_MAKE_PARM("cle_id", "cle_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("word_idx", "word_idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_sts_block[] = {
            BDMFMON_MAKE_PARM("cle_id", "cle_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("block_idx", "block_idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_cmd_parm_t get_data[] = {
            BDMFMON_MAKE_PARM("cle_id", "cle_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_MAKE_PARM("mem_idx", "mem_idx", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[13];
        uint32_t selector_idx = 0;
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "cl_block", .val = cli_cle_cl_block, .parms = get_cl_block };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "ctrl", .val = cli_cle_ctrl, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "update", .val = cli_cle_update, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "status", .val = cli_cle_status, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "grp_config", .val = cli_cle_grp_config, .parms = get_grp_config };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "int_status", .val = cli_cle_int_status, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "int_mask", .val = cli_cle_int_mask, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "ctrl_1", .val = cli_cle_ctrl_1, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "sts", .val = cli_cle_sts, .parms = get_default };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "key", .val = cli_cle_key, .parms = get_key };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "sts_block", .val = cli_cle_sts_block, .parms = get_sts_block };
        selector_table[selector_idx++] = (bdmfmon_enum_val_t) { .name = "data", .val = cli_cle_data, .parms = get_data };
        selector_table[selector_idx] = (bdmfmon_enum_val_t) BDMFMON_ENUM_LAST;
        BDMFMON_MAKE_CMD(dir, "get", "get", bcm_cle_cli_get,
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
        BDMFMON_MAKE_PARM(dir, "test", "test", ag_drv_cle_cli_test,
            BDMFMON_MAKE_PARM_ENUM("method", "low: 0000, mid: 1000, high: 1111", enum_table_test_method, 0)            BDMFMON_MAKE_PARM("cle_id", "cle_id", BDMFMON_PARM_UNUMBER, 0));
    }
#endif /* #ifdef HAL_DRV_TEST_ENABLE */

#ifdef HAL_DRV_TEST_ENABLE
    {
        static bdmfmon_cmd_parm_t ext_test_default[] = {
            BDMFMON_MAKE_PARM("cle_id", "cle_id", BDMFMON_PARM_UNUMBER, 0),
            BDMFMON_PARM_LIST_TERMINATOR
        };
        static bdmfmon_enum_val_t selector_table[] = {
            { .name = "cl_block", .val = cli_cle_cl_block, .parms = ext_test_default},
            { .name = "grp_config", .val = cli_cle_grp_config, .parms = ext_test_default},
            { .name = "key", .val = cli_cle_key, .parms = ext_test_default},
            { .name = "sts_block", .val = cli_cle_sts_block, .parms = ext_test_default},
            { .name = "data", .val = cli_cle_data, .parms = ext_test_default},
            BDMFMON_ENUM_LAST
        };
        static bdmfmon_enum_val_t enum_table_test_method[] = {
            { .name = "low", .val = ag_drv_cli_test_method_low },
            { .name = "mid", .val = ag_drv_cli_test_method_mid },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_PARM(dir, "ext_test", "ext_test", ag_drv_cle_cli_ext_test,
            BDMFMON_MAKE_PARM_ENUM("method", "low: 0000, mid: 1000, high: 1111", enum_table_test_method, 0),
            BDMFMON_MAKE_PARM_SELECTOR("purpose", "purpose", selector_table, 0),
            BDMFMON_MAKE_PARM("start_idx", "array index to start test", BDMFMON_PARM_UNUMBER, BDMFMON_PARM_FLAG_OPTIONAL),
            BDMFMON_MAKE_PARM("stop_idx", "array index to stop test", BDMFMON_PARM_UNUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    }
#endif /* #ifdef HAL_DRV_TEST_ENABLE */

#ifdef HAL_DRV_TEST_ENABLE
    {
        static bdmfmon_enum_val_t enum_table_address[] = {
            { .name = "CL_BLOCK", .val = bdmf_address_cl_block },
            { .name = "CTRL", .val = bdmf_address_ctrl },
            { .name = "UPDATE", .val = bdmf_address_update },
            { .name = "STATUS", .val = bdmf_address_status },
            { .name = "GRP_CONFIG", .val = bdmf_address_grp_config },
            { .name = "INT_STATUS", .val = bdmf_address_int_status },
            { .name = "INT_MASK", .val = bdmf_address_int_mask },
            { .name = "CTRL_1", .val = bdmf_address_ctrl_1 },
            { .name = "STS", .val = bdmf_address_sts },
            { .name = "KEY", .val = bdmf_address_key },
            { .name = "STS_BLOCK", .val = bdmf_address_sts_block },
            { .name = "DATA", .val = bdmf_address_data },
            BDMFMON_ENUM_LAST
        };
        BDMFMON_MAKE_PARM(dir, "address", "address", bcm_cle_cli_address,
            BDMFMON_MAKE_PARM_ENUM("method", "method", enum_table_address, 0),
            BDMFMON_MAKE_PARM("index1", "cle_id", BDMFMON_PARM_UNUMBER, BDMFMON_PARM_FLAG_OPTIONAL),
            BDMFMON_MAKE_PARM("index2", "onu_id/alloc_id/port_id/etc...", BDMFMON_PARM_UNUMBER, BDMFMON_PARM_FLAG_OPTIONAL));
    }
#endif /* #ifdef HAL_DRV_TEST_ENABLE */

    return dir;
}
#endif /* #ifdef USE_BDMF_SHELL */
