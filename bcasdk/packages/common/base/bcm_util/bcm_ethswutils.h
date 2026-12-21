/***********************************************************************
 *
 *  Copyright (c) 2020  Broadcom Ltd
 *  All Rights Reserved
 *
<:label-BRCM:2020:DUAL/GPL:standard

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


#ifndef __BCM_ETHSWUTIL_H__
#define __BCM_ETHSWUTIL_H__

/*!\file bcm_ethswutil.h
 * \brief Header file for BCM ethsw util functions.
 *
 */

#include "bcm_retcodes.h"
#include "number_defs.h"


/*
 * Function:
 *    bcm_phy_speed_get
 * Description:
 *  This function tests ethtool speeds list against network interface capabilities bitmap aka 'supported'
 * Parameters:
 *    iface             (IN)  network interface OS name.
 *    is_max_speed_caps (IN)  enables to decide whether to return the lowest (wan assymetric interace) or the highest (either wan/lan ethernet) link speed
 *    link_speed        (OUT) network interface highest supported speed (Mbps)
 * Returns:
 *    0  on success, Negative otherwise
 */
int bcm_phy_speed_get(const char *iface, const char is_max_speed_caps, uint32_t *link_speed);

typedef enum {
   __TS_10_MBPS    = 0x00,
   __TS_100_MBPS         ,
   __TS_1000_MBPS        ,
   __TS_2500_MBPS        ,
   __TS_5000_MBPS        ,
   __TS_10000_MBPS       ,
   __TS_25000_MBPS       ,
   __TS_50000_MBPS       ,
   __TS_100000_MBPS      ,
   __TS_LAST   /*End sentinel*/
} transmission_speeds_t;

#endif /* __BCM_ETHSWUTIL_H__ */
