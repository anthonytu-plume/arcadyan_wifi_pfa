/*
   Copyright (c) 2026 Broadcom Limited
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

#include <linux/spinlock.h>
#include <linux/delay.h>
#include "pm_drv_log.h"
#include "pm_drv_defs.h"
#include "pm_ag_drv_pma50_pm_sbus.h"
#include "pm_ag_drv_pm50_cdport.h"
#include "phymod/phymod.h"

static spinlock_t pm50_sbus_lock[PM50_CORES];

static uint32_t indir_addr(uint32_t addr, int is_64_bit, int access_type)
{
	uint32_t indirect_addr;
	uint32_t stage_id;
	uint32_t lane_id;
	uint32_t reg_addr;
	uint32_t addr_type;
	uint32_t byte_enables = is_64_bit ? 0 : 4;

	stage_id = addr >> 26 & 0xf;
	lane_id = addr & 0x7;
	reg_addr = ((addr >> 8 & 0x1fff) << 3) | byte_enables; 
	addr_type = addr >> 25 & 0x1;
	indirect_addr = (stage_id << 22) | (access_type << 21) | (addr_type << 20) | (lane_id << 17) | reg_addr;

	return indirect_addr;
}

static uint32_t indir_addr_32bit_access(uint32_t addr)
{
	return indir_addr(addr, 0, 0);
}

static uint32_t indir_addr_64bit_access(uint32_t addr)
{
	return indir_addr(addr, 1, 0);
}

static uint32_t indir_addr_tscreg(void)
{
	return indir_addr(0, 0, 1);
}

#define POLL_RETRIES 100

static int pm_drv_pm50_reg_cmd_poll(uint32_t instance)
{
	uint32_t retries = POLL_RETRIES;
	pma50_pm_sbus_indirect_command sbus_command;

	while (retries--)
	{
		pm_ag_drv_pma50_pm_sbus_indirect_command_get(instance, &sbus_command);

		if (sbus_command.err)
		{
			PM_ERROR("PM50 SBUS error for instance %d\n", instance);

			return -1;
		}

		if (!sbus_command.start_busy)
			return 0;

		udelay(10);
	}

	PM_ERROR("PM50 SBUS timeout for instance %d\n", instance);

	return -2;
}

#define DLEN_MAP(b)	( \
	(b == 4)  ? 0 : \
	(b == 8)  ? 1 : \
	(b == 12) ? 2 : \
	(b == 16) ? 3 : \
	(b == 20) ? 4 : \
	(b == 32) ? 5 : \
	(b == 48) ? 6 : \
	7 )

static void pm_drv_pm50_form_sbus_command(pma50_pm_sbus_indirect_command *sbus_command, int mem_access, uint32_t addr, uint8_t word_count, int read)
{
	uint32_t new_addr = 0;

	if (mem_access)
	{
		new_addr = indir_addr_tscreg();
	}
	else
	{
		if (word_count == 1)
		{
			new_addr = indir_addr_32bit_access(addr);
		}
		else
		{
			new_addr = indir_addr_64bit_access(addr);
		}
	}

	sbus_command->addr = new_addr;
	sbus_command->dlen = DLEN_MAP(word_count * 4);
	sbus_command->read = read;
	sbus_command->start_busy = 1;
}

static int pm_drv_pm50_reg_read(uint8_t instance, uint32_t addr, uint32_t *data0, uint32_t *data1, uint8_t word_count)
{
	int rc = 0;
	pma50_pm_sbus_indirect_command sbus_command;

	pm_drv_pm50_form_sbus_command(&sbus_command, 0, addr, word_count, 1);

	rc |= pm_ag_drv_pma50_pm_sbus_indirect_command_set(instance, &sbus_command);
	rc |= pm_drv_pm50_reg_cmd_poll(instance);
	rc |= pm_ag_drv_pma50_pm_sbus_indirect_read_data_get(instance, 0, data0);

	if (word_count > 1)
	{
		rc |= pm_ag_drv_pma50_pm_sbus_indirect_read_data_get(instance, 1, data1);
	}

	BUG_ON(rc);

	return 0;
}

static int pm_drv_pm50_reg_write(uint8_t instance, uint32_t addr, uint32_t data0, uint32_t data1, uint8_t word_count)
{
	int rc = 0;
	pma50_pm_sbus_indirect_command sbus_command;

	pm_drv_pm50_form_sbus_command(&sbus_command, 0, addr, word_count, 0);

	rc |= pm_ag_drv_pma50_pm_sbus_indirect_write_data_set(instance, 0, data0);

	if (word_count > 1)
	{
		rc |= pm_ag_drv_pma50_pm_sbus_indirect_write_data_set(instance, 1, data1);
	}

	rc |= pm_ag_drv_pma50_pm_sbus_indirect_command_set(instance, &sbus_command);
	rc |= pm_drv_pm50_reg_cmd_poll(instance);

	BUG_ON(rc);

	return 0;
}

#define CDPORT_TSC_UCMEM_DATA_STAGE_ID 1
#define MEM_ACCESS(type) ((type) << 26)

static int pm_drv_pm50_phy_reg_read(uint8_t instance, uint32_t addr, uint32_t *data)
{
	int rc = 0;
	pma50_pm_sbus_indirect_command sbus_command;
	uint32_t rd_data = 0;
	uint32_t tmp;
	int i;

	rc |= pm_ag_drv_pma50_pm_sbus_indirect_addr_phase_set(instance, MEM_ACCESS(CDPORT_TSC_UCMEM_DATA_STAGE_ID));
	rc |= pm_ag_drv_pma50_pm_sbus_indirect_write_data_set(instance, 0, addr);
	rc |= pm_ag_drv_pma50_pm_sbus_indirect_write_data_set(instance, 1, 0);
	rc |= pm_ag_drv_pma50_pm_sbus_indirect_write_data_set(instance, 2, 0);
	rc |= pm_ag_drv_pma50_pm_sbus_indirect_write_data_set(instance, 3, 0);

	pm_drv_pm50_form_sbus_command(&sbus_command, 1, 0, 4, 0);

	rc |= pm_ag_drv_pma50_pm_sbus_indirect_command_set(instance, &sbus_command);
	rc |= pm_drv_pm50_reg_cmd_poll(instance);

	BUG_ON(rc);

	sbus_command.read = 1;

	rc |= pm_ag_drv_pma50_pm_sbus_indirect_command_set(instance, &sbus_command);
	rc |= pm_drv_pm50_reg_cmd_poll(instance);

	for (i = 0; i < 4; i++)
	{
		rc |= pm_ag_drv_pma50_pm_sbus_indirect_read_data_get(instance, i, &tmp);

		if (i == 1)
			rd_data = tmp;
	}

	BUG_ON(rc);

	*data = rd_data >> 16;

	return 0;
}

static int pm_drv_pm50_phy_reg_write(uint32_t instance, uint32_t addr, uint32_t data)
{
	int rc = 0;
	pma50_pm_sbus_indirect_command sbus_command;

	uint32_t mask = data >> 16;
	uint32_t updated_mask = mask ? (~mask) & 0xffff : mask;

	rc |= pm_ag_drv_pma50_pm_sbus_indirect_addr_phase_set(instance, MEM_ACCESS(CDPORT_TSC_UCMEM_DATA_STAGE_ID));
	rc |= pm_ag_drv_pma50_pm_sbus_indirect_write_data_set(instance, 0, addr);
	rc |= pm_ag_drv_pma50_pm_sbus_indirect_write_data_set(instance, 1, ((data & 0xffff) << 16) | updated_mask);
	rc |= pm_ag_drv_pma50_pm_sbus_indirect_write_data_set(instance, 2, 1);
	rc |= pm_ag_drv_pma50_pm_sbus_indirect_write_data_set(instance, 3, 0);

	pm_drv_pm50_form_sbus_command(&sbus_command, 1, 0, 4, 0);

	rc |= pm_ag_drv_pma50_pm_sbus_indirect_command_set(instance, &sbus_command);
	rc |= pm_drv_pm50_reg_cmd_poll(instance);

	BUG_ON(rc);

	return 0;
}

int pm_drv_pm50_reg_read32(uint8_t instance, uint32_t addr, uint32_t *data)
{
	spin_lock_bh(&pm50_sbus_lock[instance]);
	pm_drv_pm50_reg_read(instance, addr, data, NULL, 1);
	spin_unlock_bh(&pm50_sbus_lock[instance]);

	PM_DEBUG("pm_drv_pm50_reg_read32 instance=%d addr=0x%x data=0x%x\n", instance, addr, *data);

	return 0;
}

int pm_drv_pm50_reg_write32(uint8_t instance, uint32_t addr, uint32_t data)
{
	spin_lock_bh(&pm50_sbus_lock[instance]);
	pm_drv_pm50_reg_write(instance, addr, data, 0, 1);
	spin_unlock_bh(&pm50_sbus_lock[instance]);

	PM_DEBUG("pm_drv_pm50_reg_write32 instance=%d addr=0x%x data=0x%x\n", instance, addr, data);

	return 0;
}

int pm_drv_pm50_reg_read64(uint8_t instance, uint32_t addr, uint64_t *data)
{
	uint32_t data0 = 0, data1 = 0;

	spin_lock_bh(&pm50_sbus_lock[instance]);
	pm_drv_pm50_reg_read(instance, addr, &data0, &data1, 2);
	spin_unlock_bh(&pm50_sbus_lock[instance]);

	*data = ((uint64_t)data1 << 32) | data0;

	PM_DEBUG("pm_drv_pm50_reg_read64 instance=%d addr=0x%x data=0x%llx\n", instance, addr, *data);

	return 0;
}

int pm_drv_pm50_reg_write64(uint8_t instance, uint32_t addr, uint64_t data)
{
	spin_lock_bh(&pm50_sbus_lock[instance]);
	pm_drv_pm50_reg_write(instance, addr, data & 0xffffffff, (data >> 32) & 0xffffffff, 2);
	spin_unlock_bh(&pm50_sbus_lock[instance]);

	PM_DEBUG("pm_drv_pm50_reg_write64 instance=%d addr=0x%x data=0x%llx\n", instance, addr, data);

	return 0;
}

int pm_drv_pm50_phy_reg_read32(uint8_t instance, uint32_t addr, uint32_t *data)
{
	spin_lock_bh(&pm50_sbus_lock[instance]);
	pm_drv_pm50_phy_reg_read(instance, addr, data);
	spin_unlock_bh(&pm50_sbus_lock[instance]);

	PM_DEBUG("pm_drv_pm50_phy_reg_read32 instance=%d addr=0x%x data=0x%x\n", instance, addr, *data);

	return 0;
}

int pm_drv_pm50_phy_reg_write32(uint8_t instance, uint32_t addr, uint32_t data)
{
	spin_lock_bh(&pm50_sbus_lock[instance]);
	pm_drv_pm50_phy_reg_write(instance, addr, data);
	spin_unlock_bh(&pm50_sbus_lock[instance]);

	PM_DEBUG("pm_drv_pm50_phy_reg_write32 instance=%d addr=0x%x data=0x%x\n", instance, addr, data);

	return 0;
}

static uint32_t pm50_mem_type_to_word_width(uint32_t type)
{
	switch (type) {
	case phymodMemSpeedIdTable:
		return 5;
	case phymodMemAMTable:
		return 3;
	case phymodMemUMTable:
		return 2;
	case phymodMemTxLkup1588Mpp0:
	case phymodMemTxLkup1588Mpp1:
	case phymodMemRxLkup1588Mpp0:
	case phymodMemRxLkup1588Mpp1:
		return 3;
	case phymodMemSpeedPriorityMapTable:
		return 9;
	case phymodMemTxTwostep1588Ts:
		return 3;
	}

	BUG();
}

static uint32_t pm50_mem_type_to_type(uint32_t type)
{
	switch (type) {
	case phymodMemSpeedIdTable:
		return 2;
	case phymodMemAMTable:
		return 3;
	case phymodMemUMTable:
		return 4;
	case phymodMemTxLkup1588Mpp0:
		return 5;
	case phymodMemTxLkup1588Mpp1:
		return 6;
	case phymodMemRxLkup1588Mpp0:
		return 8;
	case phymodMemRxLkup1588Mpp1:
		return 9;
	case phymodMemSpeedPriorityMapTable:
		return 11;
	case phymodMemTxTwostep1588Ts:
		return 12;
	}

	BUG();
}

static int pm_drv_pm50_phy_mem_rw(uint8_t instance, uint32_t type, uint32_t index, uint32_t words, const uint32_t *data, int read)
{
	int rc = 0;
	int i;
	pma50_pm_sbus_indirect_command sbus_command;

	rc |= pm_ag_drv_pm50_cdport_tsc_mem_ctrl_set(instance, 1);

	spin_lock_bh(&pm50_sbus_lock[instance]);

	rc |= pm_ag_drv_pma50_pm_sbus_indirect_addr_phase_set(instance, MEM_ACCESS(type) | index);

	pm_drv_pm50_form_sbus_command(&sbus_command, 1, 0, words, read);

	if (read)
	{
		rc |= pm_ag_drv_pma50_pm_sbus_indirect_command_set(instance, &sbus_command);
		rc |= pm_drv_pm50_reg_cmd_poll(instance);

		for (i = 0; i < words; i++)
		{
			rc |= pm_ag_drv_pma50_pm_sbus_indirect_read_data_get(instance, i, &data[i]);
		}
	}
	else
	{
		for (i = 0; i < words; i++)
		{
			rc |= pm_ag_drv_pma50_pm_sbus_indirect_write_data_set(instance, i, data[i]);
		}

		rc |= pm_ag_drv_pma50_pm_sbus_indirect_command_set(instance, &sbus_command);
	}

	rc |= pm_drv_pm50_reg_cmd_poll(instance);

	spin_unlock_bh(&pm50_sbus_lock[instance]);

	rc |= pm_ag_drv_pm50_cdport_tsc_mem_ctrl_set(instance, 0);

	BUG_ON(rc);

	return 0;
}

int pm_drv_pm50_phy_mem_read32(uint8_t instance, uint32_t type, uint32_t index, const uint32_t *data)
{
	pm_drv_pm50_phy_mem_rw(instance, pm50_mem_type_to_type(type), index, pm50_mem_type_to_word_width(type), data, 1);

	PM_DEBUG("pm_drv_pm50_phy_mem_read32 instance=%d type=0x%x index=0x%x\n", instance, type, index);

	return 0;
}

int pm_drv_pm50_phy_mem_write32(uint8_t instance, uint32_t type, uint32_t index, const uint32_t *data)
{
	pm_drv_pm50_phy_mem_rw(instance, pm50_mem_type_to_type(type), index, pm50_mem_type_to_word_width(type), data, 0);

	PM_DEBUG("pm_drv_pm50_phy_mem_write32 instance=%d type=0x%x index=0x%x\n", instance, type, index);

	return 0;
}

int pm_drv_pm50_cdmib_mem_read_row(uint8_t instance, uint8_t lane, uint32_t row, const uint64_t *data)
{
	pm_drv_pm50_phy_mem_rw(instance, 0, row | (lane << 4), 16, (uint32_t *)data, 1);

	PM_DEBUG("pm_drv_pm50_cdmib_mem_read_row instance=%d lane=%d row=%d\n", instance, lane, row);

	return 0;
}

#define TSCREG_PCS_DEVICE (0 << 27)
#define TSCREG_PMD_DEVICE (1 << 27)

uint32_t PCS_UPPER_ADDR[] = {
    0x01000000,
    0x01010000,
    0x01020000,
    0x01030000,
    0x02000000,
    0x02010000,
    0x02020000,
    0x02030000,
};

int pm_drv_pm50_pmd_reg_read(uint8_t instance, uint8_t lane, uint16_t addr, uint16_t *data)
{
	uint32_t _data = 0;

	pm_drv_pm50_phy_reg_read32(instance, TSCREG_PMD_DEVICE | lane << 16 | addr, &_data);
	*data = _data;

	PM_DEBUG("pm_drv_pm50_pmd_reg_read instance=%d lane=%d addr=0x%x data=0x%x\n", instance, lane, addr, *data);

	return 0;
}

int pm_drv_pm50_pmd_reg_write(uint8_t instance, uint8_t lane, uint16_t addr, uint16_t data)
{
	pm_drv_pm50_phy_reg_write32(instance, TSCREG_PMD_DEVICE | lane << 16 | addr, data);

	PM_DEBUG("pm_drv_pm50_pmd_reg_write instance=%d lane=%d addr=0x%x data=0x%x\n", instance, lane, addr, data);

	return 0;
}

int pm_drv_pm50_pcs_reg_read(uint8_t instance, uint8_t lane, uint16_t addr, uint16_t *data)
{
	uint32_t _data = 0;

	pm_drv_pm50_phy_reg_read32(instance, TSCREG_PCS_DEVICE | PCS_UPPER_ADDR[lane] | addr, &_data);
	*data = _data;

	PM_DEBUG("pm_drv_pm50_pcs_reg_read instance=%d lane=%d addr=0x%x data=0x%x\n", instance, lane, addr, *data);

	return 0;
}

int pm_drv_pm50_pcs_reg_write(uint8_t instance, uint8_t lane, uint16_t addr, uint16_t data)
{
	pm_drv_pm50_phy_reg_write32(instance, TSCREG_PCS_DEVICE | PCS_UPPER_ADDR[lane] | addr, data);

	PM_DEBUG("pm_drv_pm50_pcs_reg_write instance=%d lane=%d addr=0x%x data=0x%x\n", instance, lane, addr, data);

	return 0;
}

int pm_drv_pm50_reg_access_init(void)
{
	int i;

	for (i = 0; i < PM50_CORES; i++)
		spin_lock_init(&pm50_sbus_lock[i]);

	return 0;
}
