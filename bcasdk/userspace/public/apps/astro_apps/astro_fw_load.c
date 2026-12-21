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
 * Standalone Astro firmware loader invoked by the kernel via
 * call_usermodehelper() during wan_serdes_config().  This ensures the
 * Astro SerDes is enabled before the HSP MAC init accesses HSP RX
 * registers.
 */

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <astro_redwood_a0_api.h>
#include <wan_drv.h>

#define ASTRO_FW_PATH              "/etc/astro/astro.fpexe"
#define ASTRO_HOST_MSG_TIMEOUT_MS  1000

int main(int argc, char **argv)
{
    int rc;
    uint8_t major, minor, rev;
    serdes_wan_type_t wan_type = SERDES_WAN_TYPE_NONE;
    astro_serdes_mode_t serdes_mode = ASTRO_PAM4_50G;   /* AS IS default */
    astro_polarity_option_t rx_polarity = ASTRO_NON_INVERTED_POLARITY;

    if (argc > 1)
        wan_type = (serdes_wan_type_t)strtol(argv[1], NULL, 10);

    /* argv[2]: electrical Rx data polarity inversion, "0" or "1" (absent => 0). */
    if (argc > 2)
        rx_polarity = (strtol(argv[2], NULL, 10) != 0) ? ASTRO_INVERTED_POLARITY
                                                       : ASTRO_NON_INVERTED_POLARITY;

    if (wan_type == SERDES_WAN_TYPE_NGPON_10G_10G)
        serdes_mode = ASTRO_NRZ_10G;
    if (wan_type == SERDES_WAN_TYPE_MSA_25GS)
        serdes_mode = ASTRO_NRZ_25G;

    if (wan_type == SERDES_WAN_TYPE_EPON_10G_SYM ||
        wan_type == SERDES_WAN_TYPE_EPON_10G_ASYM ||
        wan_type == SERDES_WAN_TYPE_EPON_25G_ASYM)
        serdes_mode = ASTRO_NRZ_10G;

    if (wan_type == SERDES_WAN_TYPE_EPON_25G_SYM)
        serdes_mode = ASTRO_NRZ_25G;

    rc = astro_redwood_a0_stop_core(ASTRO_HOST_MSG_TIMEOUT_MS);
    if (rc)
    {
        fprintf(stderr, "astro_fw_load: stop_core failed (rc=%d)\n", rc);
        return 1;
    }

    rc = astro_redwood_a0_ucode_download(ASTRO_FW_PATH);
    if (rc)
    {
        fprintf(stderr, "astro_fw_load: ucode_download failed (rc=%d)\n", rc);
        return 1;
    }

    rc = astro_redwood_a0_get_build_version(&major, &minor, &rev);
    if (rc == 0)
        printf("astro_fw_load: firmware version %d.%d.%d\n", major, minor, rev);

    rc = astro_redwood_a0_serdes_config_set_electrical_rx_polarity(rx_polarity);
    if (rc)
    {
        fprintf(stderr, "astro_fw_load: set_electrical_rx_polarity(%d) failed (rc=%d)\n",
                (int)rx_polarity, rc);
        return 1;
    }
    printf("astro_fw_load: electrical rx polarity = %s\n",
           (rx_polarity == ASTRO_INVERTED_POLARITY) ? "inverted" : "non-inverted");

    rc = astro_redwood_a0_enable_serdes(serdes_mode, ASTRO_HOST_MSG_TIMEOUT_MS);
    if (rc)
    {
        fprintf(stderr, "astro_fw_load: enable_serdes failed (rc=%d)\n", rc);
        return 1;
    }

    printf("astro_fw_load: firmware loaded and SerDes enabled\n");
    return 0;
}
