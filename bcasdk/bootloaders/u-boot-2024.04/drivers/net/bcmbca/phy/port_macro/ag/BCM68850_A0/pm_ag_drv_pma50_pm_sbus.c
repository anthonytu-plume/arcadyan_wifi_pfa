// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (c) 2026 Broadcom Limited
 * All Rights Reserved
 */

#include "pm_drv_log.h"
#include "pm_ag_drv_common.h"
#include "pm_ag_drv_pma50_pm_sbus.h"

int pm_ag_drv_pma50_pm_sbus_sbus_id_set(uint8_t instance, uint8_t port_id, uint8_t cmic_id)
{
	uint32_t reg_sbus_id = 0;

	reg_sbus_id = RU_FIELD_SET(instance, PMA50_PM_SBUS, SBUS_ID, PORT_ID, reg_sbus_id, port_id);
	reg_sbus_id = RU_FIELD_SET(instance, PMA50_PM_SBUS, SBUS_ID, CMIC_ID, reg_sbus_id, cmic_id);

	RU_REG_WRITE(instance, PMA50_PM_SBUS, SBUS_ID, reg_sbus_id);

	PM_DEBUG("pm_ag_drv_pma50_pm_sbus_sbus_id_set(instance=%d, port_id=0x%x, cmic_id=0x%x)\n", instance, port_id, cmic_id);

	return 0;
}

int pm_ag_drv_pma50_pm_sbus_sbus_id_get(uint8_t instance, uint8_t *port_id, uint8_t *cmic_id)
{
	uint32_t reg_sbus_id;

	RU_REG_READ_IN_PLACE(instance, PMA50_PM_SBUS, SBUS_ID, reg_sbus_id);

	*port_id = RU_FIELD_GET(instance, PMA50_PM_SBUS, SBUS_ID, PORT_ID, reg_sbus_id);
	*cmic_id = RU_FIELD_GET(instance, PMA50_PM_SBUS, SBUS_ID, CMIC_ID, reg_sbus_id);

	PM_DEBUG("pm_ag_drv_pma50_pm_sbus_sbus_id_get(instance=%d, port_id=0x%x, cmic_id=0x%x)\n", instance, *port_id, *cmic_id);

	return 0;
}

int pm_ag_drv_pma50_pm_sbus_timeout_set(uint8_t instance, uint16_t timeout_cnt)
{
	uint32_t reg_timeout = 0;

	reg_timeout = RU_FIELD_SET(instance, PMA50_PM_SBUS, TIMEOUT, TIMEOUT_CNT, reg_timeout, timeout_cnt);

	RU_REG_WRITE(instance, PMA50_PM_SBUS, TIMEOUT, reg_timeout);

	PM_DEBUG("pm_ag_drv_pma50_pm_sbus_timeout_set(instance=%d, timeout_cnt=0x%x)\n", instance, timeout_cnt);

	return 0;
}

int pm_ag_drv_pma50_pm_sbus_timeout_get(uint8_t instance, uint16_t *timeout_cnt)
{
	uint32_t reg_timeout;

	RU_REG_READ_IN_PLACE(instance, PMA50_PM_SBUS, TIMEOUT, reg_timeout);

	*timeout_cnt = RU_FIELD_GET(instance, PMA50_PM_SBUS, TIMEOUT, TIMEOUT_CNT, reg_timeout);

	PM_DEBUG("pm_ag_drv_pma50_pm_sbus_timeout_get(instance=%d, timeout_cnt=0x%x)\n", instance, *timeout_cnt);

	return 0;
}

int pm_ag_drv_pma50_pm_sbus_timeout_status_get(uint8_t instance, uint8_t *status)
{
	uint32_t reg_timeout_status;

	RU_REG_READ_IN_PLACE(instance, PMA50_PM_SBUS, TIMEOUT_STATUS, reg_timeout_status);

	*status = RU_FIELD_GET(instance, PMA50_PM_SBUS, TIMEOUT_STATUS, STATUS, reg_timeout_status);

	PM_DEBUG("pm_ag_drv_pma50_pm_sbus_timeout_status_get(instance=%d, status=0x%x)\n", instance, *status);

	return 0;
}

int pm_ag_drv_pma50_pm_sbus_direct_write_data_high_set(uint8_t instance, uint32_t data)
{
	uint32_t reg_direct_write_data_high = 0;

	reg_direct_write_data_high = RU_FIELD_SET(instance, PMA50_PM_SBUS, DIRECT_WRITE_DATA_HIGH, DATA, reg_direct_write_data_high, data);

	RU_REG_WRITE(instance, PMA50_PM_SBUS, DIRECT_WRITE_DATA_HIGH, reg_direct_write_data_high);

	PM_DEBUG("pm_ag_drv_pma50_pm_sbus_direct_write_data_high_set(instance=%d, data=0x%x)\n", instance, data);

	return 0;
}

int pm_ag_drv_pma50_pm_sbus_direct_write_data_high_get(uint8_t instance, uint32_t *data)
{
	uint32_t reg_direct_write_data_high;

	RU_REG_READ_IN_PLACE(instance, PMA50_PM_SBUS, DIRECT_WRITE_DATA_HIGH, reg_direct_write_data_high);

	*data = RU_FIELD_GET(instance, PMA50_PM_SBUS, DIRECT_WRITE_DATA_HIGH, DATA, reg_direct_write_data_high);

	PM_DEBUG("pm_ag_drv_pma50_pm_sbus_direct_write_data_high_get(instance=%d, data=0x%x)\n", instance, *data);

	return 0;
}

int pm_ag_drv_pma50_pm_sbus_direct_read_data_high_set(uint8_t instance, uint32_t data)
{
	uint32_t reg_direct_read_data_high = 0;

	reg_direct_read_data_high = RU_FIELD_SET(instance, PMA50_PM_SBUS, DIRECT_READ_DATA_HIGH, DATA, reg_direct_read_data_high, data);

	RU_REG_WRITE(instance, PMA50_PM_SBUS, DIRECT_READ_DATA_HIGH, reg_direct_read_data_high);

	PM_DEBUG("pm_ag_drv_pma50_pm_sbus_direct_read_data_high_set(instance=%d, data=0x%x)\n", instance, data);

	return 0;
}

int pm_ag_drv_pma50_pm_sbus_direct_read_data_high_get(uint8_t instance, uint32_t *data)
{
	uint32_t reg_direct_read_data_high;

	RU_REG_READ_IN_PLACE(instance, PMA50_PM_SBUS, DIRECT_READ_DATA_HIGH, reg_direct_read_data_high);

	*data = RU_FIELD_GET(instance, PMA50_PM_SBUS, DIRECT_READ_DATA_HIGH, DATA, reg_direct_read_data_high);

	PM_DEBUG("pm_ag_drv_pma50_pm_sbus_direct_read_data_high_get(instance=%d, data=0x%x)\n", instance, *data);

	return 0;
}

int pm_ag_drv_pma50_pm_sbus_indirect_command_set(uint8_t instance, const pma50_pm_sbus_indirect_command *indirect_command)
{
	uint32_t reg_indirect_command = 0;

	reg_indirect_command = RU_FIELD_SET(instance, PMA50_PM_SBUS, INDIRECT_COMMAND, ADDR, reg_indirect_command, indirect_command->addr);
	reg_indirect_command = RU_FIELD_SET(instance, PMA50_PM_SBUS, INDIRECT_COMMAND, DLEN, reg_indirect_command, indirect_command->dlen);
	reg_indirect_command = RU_FIELD_SET(instance, PMA50_PM_SBUS, INDIRECT_COMMAND, READ, reg_indirect_command, indirect_command->read);
	reg_indirect_command = RU_FIELD_SET(instance, PMA50_PM_SBUS, INDIRECT_COMMAND, ERR, reg_indirect_command, indirect_command->err);
	reg_indirect_command = RU_FIELD_SET(instance, PMA50_PM_SBUS, INDIRECT_COMMAND, START_BUSY, reg_indirect_command, indirect_command->start_busy);

	RU_REG_WRITE(instance, PMA50_PM_SBUS, INDIRECT_COMMAND, reg_indirect_command);

	PM_DEBUG("pm_ag_drv_pma50_pm_sbus_indirect_command_set(instance=%d, indirect_command->addr=0x%x, indirect_command->dlen=0x%x, indirect_command->read=0x%x, indirect_command->err=0x%x, indirect_command->start_busy=0x%x)\n", instance, indirect_command->addr, indirect_command->dlen, indirect_command->read, indirect_command->err, indirect_command->start_busy);

	return 0;
}

int pm_ag_drv_pma50_pm_sbus_indirect_command_get(uint8_t instance, pma50_pm_sbus_indirect_command *indirect_command)
{
	uint32_t reg_indirect_command;

	RU_REG_READ_IN_PLACE(instance, PMA50_PM_SBUS, INDIRECT_COMMAND, reg_indirect_command);

	indirect_command->addr = RU_FIELD_GET(instance, PMA50_PM_SBUS, INDIRECT_COMMAND, ADDR, reg_indirect_command);
	indirect_command->dlen = RU_FIELD_GET(instance, PMA50_PM_SBUS, INDIRECT_COMMAND, DLEN, reg_indirect_command);
	indirect_command->read = RU_FIELD_GET(instance, PMA50_PM_SBUS, INDIRECT_COMMAND, READ, reg_indirect_command);
	indirect_command->err = RU_FIELD_GET(instance, PMA50_PM_SBUS, INDIRECT_COMMAND, ERR, reg_indirect_command);
	indirect_command->start_busy = RU_FIELD_GET(instance, PMA50_PM_SBUS, INDIRECT_COMMAND, START_BUSY, reg_indirect_command);

	PM_DEBUG("pm_ag_drv_pma50_pm_sbus_indirect_command_get(instance=%d, indirect_command->addr=0x%x, indirect_command->dlen=0x%x, indirect_command->read=0x%x, indirect_command->err=0x%x, indirect_command->start_busy=0x%x)\n", instance, indirect_command->addr, indirect_command->dlen, indirect_command->read, indirect_command->err, indirect_command->start_busy);

	return 0;
}

int pm_ag_drv_pma50_pm_sbus_indirect_write_data_set(uint8_t instance, uint8_t address, uint32_t data)
{
	uint32_t reg_indirect_write_data = 0;

	reg_indirect_write_data = RU_FIELD_SET(instance, PMA50_PM_SBUS, INDIRECT_WRITE_DATA, DATA, reg_indirect_write_data, data);

	RU_REG_RAM_WRITE(instance, address, PMA50_PM_SBUS, INDIRECT_WRITE_DATA, reg_indirect_write_data);

	PM_DEBUG("pm_ag_drv_pma50_pm_sbus_indirect_write_data_set(instance=%d, address=0x%x, data=0x%x)\n", instance, address, data);

	return 0;
}

int pm_ag_drv_pma50_pm_sbus_indirect_write_data_get(uint8_t instance, uint8_t address, uint32_t *data)
{
	uint32_t reg_indirect_write_data;

	RU_REG_RAM_READ_IN_PLACE(instance, address, PMA50_PM_SBUS, INDIRECT_WRITE_DATA, reg_indirect_write_data);

	*data = RU_FIELD_GET(instance, PMA50_PM_SBUS, INDIRECT_WRITE_DATA, DATA, reg_indirect_write_data);

	PM_DEBUG("pm_ag_drv_pma50_pm_sbus_indirect_write_data_get(instance=%d, address=0x%x, data=0x%x)\n", instance, address, *data);

	return 0;
}

int pm_ag_drv_pma50_pm_sbus_indirect_addr_phase_set(uint8_t instance, uint32_t data)
{
	uint32_t reg_indirect_addr_phase = 0;

	reg_indirect_addr_phase = RU_FIELD_SET(instance, PMA50_PM_SBUS, INDIRECT_ADDR_PHASE, DATA, reg_indirect_addr_phase, data);

	RU_REG_WRITE(instance, PMA50_PM_SBUS, INDIRECT_ADDR_PHASE, reg_indirect_addr_phase);

	PM_DEBUG("pm_ag_drv_pma50_pm_sbus_indirect_addr_phase_set(instance=%d, data=0x%x)\n", instance, data);

	return 0;
}

int pm_ag_drv_pma50_pm_sbus_indirect_addr_phase_get(uint8_t instance, uint32_t *data)
{
	uint32_t reg_indirect_addr_phase;

	RU_REG_READ_IN_PLACE(instance, PMA50_PM_SBUS, INDIRECT_ADDR_PHASE, reg_indirect_addr_phase);

	*data = RU_FIELD_GET(instance, PMA50_PM_SBUS, INDIRECT_ADDR_PHASE, DATA, reg_indirect_addr_phase);

	PM_DEBUG("pm_ag_drv_pma50_pm_sbus_indirect_addr_phase_get(instance=%d, data=0x%x)\n", instance, *data);

	return 0;
}

int pm_ag_drv_pma50_pm_sbus_indirect_read_data_set(uint8_t instance, uint8_t address, uint32_t data)
{
	uint32_t reg_indirect_read_data = 0;

	reg_indirect_read_data = RU_FIELD_SET(instance, PMA50_PM_SBUS, INDIRECT_READ_DATA, DATA, reg_indirect_read_data, data);

	RU_REG_RAM_WRITE(instance, address, PMA50_PM_SBUS, INDIRECT_READ_DATA, reg_indirect_read_data);

	PM_DEBUG("pm_ag_drv_pma50_pm_sbus_indirect_read_data_set(instance=%d, data=0x%x)\n", instance, data);

	return 0;
}

int pm_ag_drv_pma50_pm_sbus_indirect_read_data_get(uint8_t instance, uint8_t address, uint32_t *data)
{
	uint32_t reg_indirect_read_data;

	RU_REG_RAM_READ_IN_PLACE(instance, address, PMA50_PM_SBUS, INDIRECT_READ_DATA, reg_indirect_read_data);

	*data = RU_FIELD_GET(instance, PMA50_PM_SBUS, INDIRECT_READ_DATA, DATA, reg_indirect_read_data);

	PM_DEBUG("pm_ag_drv_pma50_pm_sbus_indirect_read_data_get(instance=%d, data=0x%x)\n", instance, *data);

	return 0;
}

