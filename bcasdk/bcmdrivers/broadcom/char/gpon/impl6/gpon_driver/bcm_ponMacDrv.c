/*
* <:copyright-BRCM:2019:proprietary:gpon
*
*    Copyright (c) 2019 Broadcom
*    All Rights Reserved
*
*  This program is the proprietary software of Broadcom and/or its
*  licensors, and may only be used, duplicated, modified or distributed pursuant
*  to the terms and conditions of a separate, written license agreement executed
*  between you and Broadcom (an "Authorized License").  Except as set forth in
*  an Authorized License, Broadcom grants no license (express or implied), right
*  to use, or waiver of any kind with respect to the Software, and Broadcom
*  expressly reserves all rights in and to the Software and all intellectual
*  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
*
*  Except as expressly set forth in the Authorized License,
*
*  1. This program, including its structure, sequence and organization,
*     constitutes the valuable trade secrets of Broadcom, and you shall use
*     all reasonable efforts to protect the confidentiality thereof, and to
*     use this information only in connection with your use of Broadcom
*     integrated circuit products.
*
*  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*     PERFORMANCE OF THE SOFTWARE.
*
*  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*     LIMITED REMEDY.
* :>
*/

/*
 * bcm_ponMacDrv.c
 *
 *  Created on: Feb, 2019
 *      Author: Ido Brezel
 */

#include <mac_drv.h>
#include <wan_drv.h>
#include <net_port.h>
#include "bdmf_dev.h"
#include "pon_sm_common.h"

static mac_speed_t mac_speed = MAC_SPEED_10000;
bdmf_object_handle *rdpa_port_obj;

static int gpon_mac_cfg_set(mac_dev_t *mac_dev, mac_cfg_t *mac_cfg)
{
    mac_speed = mac_cfg->speed;

    return 0;
}

static PON_MAC_MODE netport_to_stack_mode(int sub_type, int speed)
{
    PON_MAC_MODE mode = NGPON_MODE_ILLEGAL;
    switch (sub_type)
    {
        case  NET_PORT_SUBTYPE_GPON:
            mode = GPON_MODE;
            break;
        case NET_PORT_SUBTYPE_XGPON:
            mode = NGPON_MODE_XGPON;
            break;
        case NET_PORT_SUBTYPE_XGS:
            mode = NGPON_MODE_XGS;
            break;
        case NET_PORT_SUBTYPE_NGPON:
            if (speed == NET_PORT_SPEED_1010)
                mode = NGPON_MODE_NGPON2_10G;
            else if (speed == NET_PORT_SPEED_1025)
                mode = NGPON_MODE_NGPON2_2_5G;
            else
                printk("Error: netport->speed [%d] illegal value for NGPON\n", speed);
            break;
        case NET_PORT_SUBTYPE_HSP:
            switch (speed)
            {
                case NET_PORT_SPEED_5025:
                    mode = HSP_MODE_25G;
                    break;
                case NET_PORT_SPEED_5050:
                    mode = HSP_MODE_50G;
                    break;
                default:
                    printk("Error: netport->speed [%d] illegal value for HSP\n", speed);
                    break;
            }
            break;
        case NET_PORT_SUBTYPE_25GS:
            mode = MSA_25GS_MODE_DS_25G_US;
            break;
        default:
            printk("Error: Illegal value for PON type %d\n", sub_type);
            break;
    }

    return mode;
}

static int net_port_to_serdes_wan_type(int sub_type, int speed)
{
    switch (sub_type)
    {
        case NET_PORT_SUBTYPE_GPON:
            return SERDES_WAN_TYPE_GPON;
        case NET_PORT_SUBTYPE_XGPON:
            return SERDES_WAN_TYPE_XGPON_10G_2_5G;
        case NET_PORT_SUBTYPE_NGPON:
            if (speed == NET_PORT_SPEED_1025)
                return SERDES_WAN_TYPE_NGPON_10G_2_5G;
            else
            __attribute__((__fallthrough__));
        case NET_PORT_SUBTYPE_XGS:
                return SERDES_WAN_TYPE_NGPON_10G_10G;
        case NET_PORT_SUBTYPE_HSP:
            return SERDES_WAN_TYPE_HSP_50G_25G;
        case NET_PORT_SUBTYPE_25GS:
            return SERDES_WAN_TYPE_MSA_25GS;
        default:
            return SERDES_WAN_TYPE_NONE;
    }
}

static int gpon_mac_init(mac_dev_t *mac_dev)
{
    int sub_type = mac_dev->mac_id;
    int speed;
    serdes_wan_type_t serdes_wan_type;
    PON_MAC_MODE stack_mode;
    int rc = -1;

    switch (mac_speed)
    {
        case MAC_SPEED_2500:
            speed = NET_PORT_SPEED_1025;
            break;
        case MAC_SPEED_10000:
            speed = NET_PORT_SPEED_1010;
            break;
        case MAC_SPEED_25000:
            speed = NET_PORT_SPEED_5025;
            break;
        case MAC_SPEED_50000:
            speed = NET_PORT_SPEED_5050;
            break;
        default:
            speed = (mac_speed == MAC_SPEED_2500) ?
                NET_PORT_SPEED_1025 : NET_PORT_SPEED_1010;
    }
    if (sub_type == NET_PORT_SUBTYPE_25GS && speed == NET_PORT_SPEED_5025) 
    {
        speed = NET_PORT_SPEED_2525;
    }

    rdpa_port_obj = (bdmf_object_handle *)mac_dev->priv;

    serdes_wan_type = net_port_to_serdes_wan_type(sub_type, speed);
    if (serdes_wan_type == SERDES_WAN_TYPE_NONE || (rc = wan_serdes_config(serdes_wan_type)))
    {
        printk("Error: %s: failed to initialize serdes: %d\n", __FUNCTION__, rc);
        //return rc;
        WARN_ON(1);
    }

    stack_mode = netport_to_stack_mode(sub_type, speed);
    return bcm_initDriver(stack_mode);
}

static mac_drv_t mac_drv_gpon =
{
    .mac_type = MAC_TYPE_xGPON,
    .name = "GPON",
    .init = gpon_mac_init,
    .cfg_set = gpon_mac_cfg_set,
};

void ponmac_drv_init(void)
{
    mac_driver_set(&mac_drv_gpon);
}

void ponmac_drv_uninit(void)
{
    mac_driver_unset(MAC_TYPE_xGPON);
    bcm_uninitDriver();
}

