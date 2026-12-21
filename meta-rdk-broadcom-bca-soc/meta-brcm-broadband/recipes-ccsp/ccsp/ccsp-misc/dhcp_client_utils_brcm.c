/***********************************************************************
 *
 *  Copyright (c) 2023  Broadcom Ltd
 *  All Rights Reserved
 *
<:label-BRCM:2023:DUAL/GPL:standard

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
 *
 ************************************************************************/
/*
  Broadcom utils for dhcp
*/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

#include "dibbler_client_utils.h"

#include "platform_hal.h"


#if defined(_PLATFORM_BCM_BROADBAND_)
#define DIBBLER_INACTIVE_MODE_CONFIG            "inactive-mode\n"  
/* This is to update duid-type as duid-en for ppp interfaces.
   Return 1 for processed, 0 for not. */
int update_global_config(char *ifname, FILE *fout)
{
    char iftype_file[BUFLEN_128] = {0};
    FILE *fp = NULL;
    char macbuf[BUFLEN_32] = {0};
    char buf[BUFLEN_64] = {0};
    char args[BUFLEN_128] = {0};
    unsigned int i,j;

    if((ifname == NULL) || (fout ==NULL ))
        return 0;

    fputs(DIBBLER_INACTIVE_MODE_CONFIG, fout);

    snprintf(iftype_file, sizeof(iftype_file), "/sys/class/net/%s/type", ifname);

    memset(buf, 0, sizeof(buf));
    if ((fp = fopen(iftype_file, "r")) == NULL)
    {
        return 0;
    }

    if (NULL == fgets(buf, sizeof(buf), fp))
    {
        fclose(fp);
        return 0;
    }
    fclose(fp);

    // #define ARPHRD_PPP 512
    if (atoi(buf) != 512)
        return 0;

    // Use SN+interface name(hex) as duid to make sure duid is unique.
    // This is an example method to generate duid for ppp interface.
    if (platform_hal_GetSerialNumber(macbuf) != RETURN_OK)
        strncpy(macbuf, "021018000000", sizeof(macbuf));

    memset(buf, 0, sizeof(buf));
    // Convert ifname to hex
    for (i = 0, j = 0; i < strlen(ifname); ++i, j += 2)
        sprintf(buf + j, "%02x", ifname[i] & 0xff);

    /* Broadcom en id 4413 */
    snprintf(args, sizeof(args), "\nduid-type duid-en 4413 0x%s%s\n", macbuf, buf);
    fputs(args, fout);

    return 1;
}

int is_voip_interface(const char *ifname)
{
    char voip_ifname[BUFLEN_16] = {0};

    if (syscfg_get(NULL, "voip_ifname", voip_ifname, sizeof(voip_ifname)) == 0)
    {
        if (strcmp(voip_ifname, ifname) == 0)
            return 1;
    }
    return 0;
}

int get_dhcpv4_opt_list_brcm(dhcp_params * params, dhcp_opt_list ** req_opt_list, dhcp_opt_list ** send_opt_list)
{
    char *pbuf_option43 = NULL;
    char *pbuf_option60 = NULL;
    char *pbuf_option125 = NULL;

    if ( (params == NULL) || (req_opt_list == NULL) || (send_opt_list == NULL))
        return 0;

    if (is_voip_interface(params->ifname))
    {
        pbuf_option43 = (char *)malloc(BUFLEN_512);
        pbuf_option60 = (char *)malloc(BUFLEN_512);
        pbuf_option125 = (char *)malloc(BUFLEN_512);
        memset(pbuf_option43, 0, sizeof(BUFLEN_512));
        memset(pbuf_option60, 0, sizeof(BUFLEN_512));
        memset(pbuf_option125, 0, sizeof(BUFLEN_512));

        // Set request options for VoIP interface
        add_dhcp_opt_to_list(req_opt_list, DHCPV4_OPT_2, NULL);
        add_dhcp_opt_to_list(req_opt_list, 4, NULL);
        add_dhcp_opt_to_list(req_opt_list, 7, NULL);
        add_dhcp_opt_to_list(req_opt_list, DHCPV4_OPT_43, NULL);
        add_dhcp_opt_to_list(req_opt_list, 54, NULL);
        add_dhcp_opt_to_list(req_opt_list, 99, NULL);
        add_dhcp_opt_to_list(req_opt_list, DHCPV4_OPT_122, NULL);
        add_dhcp_opt_to_list(req_opt_list, 123, NULL);
        add_dhcp_opt_to_list(req_opt_list, DHCPV4_OPT_125, NULL);

        // Set send options for VoIP interface
        add_dhcp_opt_to_list(send_opt_list, DHCPV4_OPT_125, pbuf_option125);
        add_dhcp_opt_to_list(send_opt_list, DHCPV4_OPT_60, pbuf_option60);
        add_dhcp_opt_to_list(send_opt_list, DHCPV4_OPT_43, pbuf_option43);
    }
    return 0;
}

int get_dhcpv6_opt_list_brcm(dhcp_params * params, dhcp_opt_list ** req_opt_list, dhcp_opt_list ** send_opt_list)
{
    char *pbuf_option16 = NULL;
    char *pbuf_option17 = NULL;

    if ( (params == NULL) || (req_opt_list == NULL) || (send_opt_list == NULL))
        return  0;

    add_dhcp_opt_to_list (req_opt_list, DHCPV6_OPT_5, NULL);
    if (is_voip_interface(params->ifname))
    {
        pbuf_option16 = (char *)malloc(BUFLEN_512);
        pbuf_option17 = (char *)malloc(BUFLEN_512);
        memset(pbuf_option16, 0, sizeof(BUFLEN_512));
        memset(pbuf_option17, 0, sizeof(BUFLEN_512));

        // Set request options for VoIP interface
        add_dhcp_opt_to_list (req_opt_list, DHCPV6_OPT_23, NULL);
        add_dhcp_opt_to_list (req_opt_list, DHCPV6_OPT_24, NULL);
        add_dhcp_opt_to_list (req_opt_list, DHCPV6_OPT_31, NULL);
        add_dhcp_opt_to_list (req_opt_list, 67, NULL);
        add_dhcp_opt_to_list (req_opt_list, DHCPV6_OPT_17, NULL);
        add_dhcp_opt_to_list (req_opt_list, DHCPV6_OPT_82, NULL);
        add_dhcp_opt_to_list (req_opt_list, DHCPV6_OPT_83, NULL);  
        add_dhcp_opt_to_list (req_opt_list, 37, NULL);
        add_dhcp_opt_to_list (req_opt_list, 39, NULL);
        add_dhcp_opt_to_list (req_opt_list, 56, NULL);

        // Set send option 16 and 17 for VoIP interface
        add_dhcp_opt_to_list (send_opt_list, DHCPV6_OPT_16, pbuf_option16);
        add_dhcp_opt_to_list (send_opt_list, DHCPV6_OPT_17, pbuf_option17);
    }
    else
    {
        add_dhcp_opt_to_list (req_opt_list, DHCPV6_OPT_25, NULL);
    }

    return 0;
}
#endif

