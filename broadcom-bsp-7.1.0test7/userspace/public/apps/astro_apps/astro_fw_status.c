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
 * Command /usr/sbin/astro_fw_status used to check fw load status.
 * Supports -v/--ver to display firmware version and exit.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <astro_redwood_a0_api.h>

static void print_version(void)
{
    int rc;
    uint8_t major, minor, rev;

    rc = astro_redwood_a0_get_build_version(&major, &minor, &rev);
    if (rc)
    {
        fprintf(stderr, "astro_fw_status: get_build_version failed (rc=%d)\n", rc);
        exit(1);
    }

    printf("%u.%u.%u\n", major, minor, rev);
}

int main(int argc, char *argv[])
{
    int rc;
    astro_lane_state_t state;
    uint8_t substate;

    /* Check for version flag */
    if (argc > 1 && (strcmp(argv[1], "-v") == 0 || strcmp(argv[1], "--ver") == 0))
    {
        print_version();
        return 0;
    }

    rc = astro_redwood_a0_get_lane_state(&state, &substate);
    if (rc)
    {
        fprintf(stderr, "astro_fw_status: get_lane_state failed (rc=%d)\n", rc);
        return 1;
    }

    printf("Astro Lane State: %s (%d)\n", astro_redwood_a0_get_lane_state_str(state), state);

    if (state == ASTRO_LANE_BOOTSTRAP)
    {
        printf("Astro Bootstrap Substate: %s (%d)\n", astro_redwood_a0_get_bootstrap_state_str((astro_bootstrap_substate_t)substate), substate);
    }
    else
    {
        printf("Astro Substate: %d\n", substate);
    }

    if (state == ASTRO_LANE_TRACKING)
    {
        printf("Status: TRACKING\n");
    }
    else
    {
        printf("Status: NOT TRACKING\n");
    }

    return 0;
}
