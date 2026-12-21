/***********************************************************************
 *
 * <:copyright-BRCM:2026:DUAL/GPL:standard
 *
 *    Copyright (c) 2026 Broadcom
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
 *
 ************************************************************************/

/*
 * Standalone Astro CDR relock helper invoked by the kernel via
 * call_usermodehelper() on DS-Sync Loss in HSP modes.  Triggers
 * astro_redwood_a0_cdr_relock() so the Astro FW-AP performs CDR
 * relock before the driver resets the Gearbox Rx FIFOs.
 */

#include <stdio.h>
#include <astro_redwood_a0_api.h>

int main(void)
{
    int rc;

    rc = astro_redwood_a0_cdr_relock();
    if (rc)
        fprintf(stderr, "astro_cdr_relock: cdr_relock failed (rc=%d)\n", rc);
    else
        printf("astro_cdr_relock: CDR relock done\n");

    return rc ? 1 : 0;
}
