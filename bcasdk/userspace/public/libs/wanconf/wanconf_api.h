/***********************************************************************
 *
 * <:copyright-BRCM:2015:DUAL/GPL:standard
 *
 *    Copyright (c) 2015 Broadcom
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

#ifndef _WANCONF_API_H_
#define _WANCONF_API_H_

#include <net_port.h>

int wanconf_parameters_dump(void);
int wanconf_parameters_get(net_port_t *net_port_p, int *is_auto);
int wanconf_parameters_set(char *wan_type, char *wan_speed, char *wan_port_group);

static inline int _wanconf_netport_port(void)
{
    net_port_t net_port = {};
    int is_auto;

    wanconf_parameters_get(&net_port, &is_auto);

    return net_port.port;
}

static inline int wanconf_is_gpon_variant(void)
{
    int netport_port = _wanconf_netport_port();

    return netport_port == NET_PORT_GPON;
}

static inline int wanconf_is_epon_variant(void)
{
    int netport_port = _wanconf_netport_port();

    return netport_port == NET_PORT_EPON;
}

static inline int wanconf_is_pon_variant(void)
{
    int netport_port = _wanconf_netport_port();

    return netport_port == NET_PORT_GPON || netport_port == NET_PORT_EPON;
}

#endif
