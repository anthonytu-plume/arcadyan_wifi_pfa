/*
<:copyright-BRCM:2025:DUAL/GPL:standard

   Copyright (c) 2025 Broadcom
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
/****************************************************************************
 *
 * Author: Dima Mamut <dima.mamut@broadcom.com>
*****************************************************************************/

#include <linux/init.h>
#include <linux/kernel.h>
#include "power_rpc_svc.h"
#include "pmc_pma.h"

static char *pma_port_names[PMA_MAX_NUM][PMA_MAX_PORTS] =
{
	[PMA_ID_50] = {
		"pma50_0",
		"pma50_1",
		"pma50_2",
		"pma50_3",
		"pma50"
	},
	[PMA_ID_10] = {
		"pma10_0",
		"pma10_1",
		"pma10_2",
		"pma10_3",
		"pma10"
	}
};

int pmc_pm_power_up(pma_id_e pma_id, pma_port_num_e pma_port_id)
{
	int ret = 0;
	char *pma_port_name = NULL;

	if (pma_id < 0 || pma_id >= PMA_MAX_NUM)
		return -1;

	if (pma_port_id < 0 || pma_port_id >= PMA_MAX_PORTS)
		return -1;

	pma_port_name = pma_port_names[pma_id][pma_port_id];

	ret = bcm_rpc_pwr_set_domain_state(pma_port_name,
					   PWR_DOMAIN_NAME_MAX_LEN,
					   PWR_DOM_STATE_ON,
					   PWR_DOM_RESET_DEASSERT);
	return ret;
}
EXPORT_SYMBOL(pmc_pm_power_up);

int pmc_pm_power_down(pma_id_e pma_id, pma_port_num_e pma_port_id)
{
	int ret = 0;
	char *pma_port_name = NULL;

	if (pma_id < 0 || pma_id >= PMA_MAX_NUM)
		return -1;

	if (pma_port_id < 0 || pma_port_id >= PMA_MAX_PORTS)
		return -1;

	pma_port_name = pma_port_names[pma_id][pma_port_id];

	ret = bcm_rpc_pwr_set_domain_state(pma_port_name,
					   PWR_DOMAIN_NAME_MAX_LEN,
					   PWR_DOM_STATE_OFF,
					   PWR_DOM_RESET_ASSERT);
	return ret;
}
EXPORT_SYMBOL(pmc_pm_power_down);
