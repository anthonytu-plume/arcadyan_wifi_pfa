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
/****************************************************************************
 *
 * Author: Samyon Furman 
*****************************************************************************/

#include <linux/init.h>
#include <linux/kernel.h>

#include "pmc_xrdp.h"
#include "power_rpc_svc.h"

char* crdp_domain_names[]= 
{
	"crdp_acc",
	"crdp_ing",
	"crdpcmna",
	"crdpcmnb",
	"crdp_egr",
	NULL,
};

int pmc_xrdp_init(void)
{
    int ret_f = 0;
    int i = 0;
    
    while (crdp_domain_names[i])
    {
        int ret;

        ret = bcm_rpc_pwr_set_domain_state(crdp_domain_names[i],
            PWR_DOMAIN_NAME_MAX_LEN, PWR_DOM_STATE_ON, PWR_DOM_RESET_DEASSERT);
        if (ret)
        {
            printk("%s:%d : Error:  call pwr_set_domain_state(%s)\n",__FUNCTION__, __LINE__, crdp_domain_names[i]);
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
    
    while (crdp_domain_names[i])
    {
        int ret;

        ret = bcm_rpc_pwr_set_domain_state(crdp_domain_names[i],
            PWR_DOMAIN_NAME_MAX_LEN, PWR_DOM_STATE_OFF, PWR_DOM_RESET_ASSERT);
        if (ret)
        {
            printk("%s:%d : Error:  call pwr_set_domain_state(%s)\n",__FUNCTION__, __LINE__, crdp_domain_names[i]);
            ret_f = -1;
        }
        i++;
    }
    return ret_f;
}

int pmc_xrdp_power_up(unsigned int xrdp_num)
{
    return 0; 
}

int pmc_xrdp_power_down(unsigned int xrdp_num)
{
    return 0;
}


EXPORT_SYMBOL(pmc_xrdp_init);

