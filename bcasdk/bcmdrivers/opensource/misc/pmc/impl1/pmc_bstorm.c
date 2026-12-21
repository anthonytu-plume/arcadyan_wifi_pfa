/*
<:copyright-BRCM:2026:DUAL/GPL:standard

   Copyright (c) 2026 Broadcom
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
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include "pmc_drv.h"
#include "pmc_bstorm.h"
#include <board.h>
#include "clk_rst.h"

int pmc_ml_init()
{
	int ret = 0;

	ret = pll_ch_bstorm_set(1);
	ret |= PowerOnDevice(PMB_ADDR_BSTM);

	return ret;
}
EXPORT_SYMBOL(pmc_ml_init);

int pmc_ml_shutdown()
{
	int ret = 0;

	ret = PowerOffDevice(PMB_ADDR_BSTM, 0);
	ret |= pll_ch_bstorm_set(0);

	return ret;
}
EXPORT_SYMBOL(pmc_ml_shutdown);
