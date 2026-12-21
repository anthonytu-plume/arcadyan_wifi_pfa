/*
* <:copyright-BRCM:2013:DUAL/GPL:standard
*
*    Copyright (c) 2013 Broadcom
*    All Rights Reserved
*
* Unless you and Broadcom execute a separate written software license
* agreement governing use of this software, this software is licensed
* to you under the terms of the GNU General Public License version 2
* (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
* with the following added to such license:
*
*    As a special exception, the copyright holders of this software give
*    you permission to link this software with independent modules, and
*    to copy and distribute the resulting executable under terms of your
*    choice, provided that you also meet, for each linked independent
*    module, the terms and conditions of the license of that module.
*    An independent module is a module which is not derived from this
*    software.  The special exception does not apply to any modifications
*    of the software.
*
* Not withstanding the above, under no circumstances may you combine
* this software in any way with any other Broadcom software provided
* under a license other than the GPL, without Broadcom's express prior
* written consent.
*
* :>
*/

#include "bcm_OS_Deps.h"
#include <linux/bcm_log.h>
#include <rdpa_api.h>
#include "br_private.h"
#include "rdd_fw_defs.h"

#ifdef CONFIG_BCM_BPM_HW_ENABLED
#include <linux/gbpm.h>
#endif

int rdpa_init_system(void);

static bdmf_object_handle rdpa_system = NULL;

int __init rdpa_mw_init(void);
void __exit rdpa_mw_exit(void);


#if defined(CONFIG_BCM_BPM_HW_ENABLED) && !defined(CONFIG_BRCM_QEMU)
extern struct gbpm_hw_buffer_mngr rdpa_buffer_hw_buffer_mngr;
#endif

int __init rdpa_mw_init(void)
{
    int ret = 0;

    rdpa_system_init_cfg_t sys_init_cfg;

    bcmLog_setLogLevel(BCM_LOG_ID_RDPA, BCM_LOG_LEVEL_ERROR);

    rdpa_init_system();

    if (rdpa_system_get(&rdpa_system))
        return -1;

    rdpa_system_init_cfg_get(rdpa_system, &sys_init_cfg);
    BCM_LOG_INFO(BCM_LOG_ID_RDPA, "Loading rdpa_mw\n");

#if defined(CONFIG_BCM_BPM_HW_ENABLED) && !defined(CONFIG_BRCM_QEMU)
    ret = gbpm_register_hw_buffer_manager(&rdpa_buffer_hw_buffer_mngr);
    if (ret) {
        BDMF_TRACE_ERR("Unable to create RDPA Buffer HW BPM\n");
        return ret;
    }
    BCM_LOG_INFO(BCM_LOG_ID_RDPA, "RDPA Buffer HW BPM created\n");
#endif

    return ret;
}

void __exit rdpa_mw_exit(void)
{
    BCM_LOG_INFO(BCM_LOG_ID_RDPA, "Exit\n");
    bdmf_put(rdpa_system);
}

module_init(rdpa_mw_init);
module_exit(rdpa_mw_exit);

MODULE_DESCRIPTION("RDPA MW layer");
MODULE_VERSION("0.9");
MODULE_LICENSE("GPL");

