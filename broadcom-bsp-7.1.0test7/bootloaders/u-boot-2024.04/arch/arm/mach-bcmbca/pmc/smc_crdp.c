// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright 2024 Broadcom Ltd.
 */

#include "pmc_drv.h"
#include "pmc_xrdp.h"
#include "power_rpc_svc.h"
#include <stdio.h>
#include <string.h>

char *crdp_domain_names[] = {
#if defined(CONFIG_BCM68850)
	"crdp_acc",
	"crdp_ing",
	"crdpcmna",
	"crdpcmnb",
	"crdp_egr",
#endif
	NULL,
};

int pmc_xrdp_init(void)
{
	int ret_f = 0;
	int i = 0;

	while (crdp_domain_names[i]) {
		int ret;

		ret = bcm_rpc_pwr_set_domain_state(crdp_domain_names[i],
						   PWR_DOMAIN_NAME_MAX_LEN,
						   PWR_DOM_STATE_ON,
						   PWR_DOM_RESET_DEASSERT);
		if (ret) {
			printf("%s:%d : Error:  call pwr_set_domain_state(%s)\n", __func__,
			       __LINE__, crdp_domain_names[i]);
			ret_f = -1;
		}
		i++;
	}

	return ret_f;
}

int pmc_xrdp_shutdown(void)
{
	int ret_f = 0;
	int i = 0;

	while (crdp_domain_names[i]) {
		int ret;

		ret = bcm_rpc_pwr_set_domain_state(crdp_domain_names[i],
						   PWR_DOMAIN_NAME_MAX_LEN,
						   PWR_DOM_STATE_OFF,
						   PWR_DOM_RESET_ASSERT);
		if (ret) {
			printf("%s:%d : Error:  call pwr_set_domain_state(%s)\n", __func__,
			       __LINE__, crdp_domain_names[i]);
			ret_f = -1;
		}
		i++;
	}

	return ret_f;
}

int pmc_xrdp_reset(void)
{
	return 0;
}

