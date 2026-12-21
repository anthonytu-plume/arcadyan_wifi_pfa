/*
 * <:copyright-BRCM:2022:DUAL/GPL:standard
 * 
 *    Copyright (c) 2022 Broadcom 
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

#ifndef __4918_UBUS4_ID_H__
#define __4918_UBUS4_ID_H__

#define UBUS_MAX_PORT_NUM        27
#define UBUS_NUM_OF_MST_PORTS    18
#define UBUS_PORT_ID_LAST_SYSTOP 0

#define UBUS_PORT_ID_SYS         0
#define UBUS_PORT_ID_MEMC        1
#define UBUS_PORT_ID_BIU         2
#define UBUS_PORT_ID_PER         3
#define UBUS_PORT_ID_USB         4
#define UBUS_PORT_ID_BSTM        6
#define UBUS_PORT_ID_SPU         7
#define UBUS_PORT_ID_PCIE0       8
#define UBUS_PORT_ID_PCIE1       9
#define UBUS_PORT_ID_PCIE2       0xA
#define UBUS_PORT_ID_PCIE3       0xB
#define UBUS_PORT_ID_DMA0        0x13
#define UBUS_PORT_ID_DMA1        0x14
#define UBUS_PORT_ID_DMA2        0x15
#define UBUS_PORT_ID_DMA3        0x16
#define UBUS_PORT_ID_QM          0x17
#define UBUS_PORT_ID_DQM         0x18
#define UBUS_PORT_ID_RQ0         0x19
#define UBUS_PORT_ID_RQ1         0x1A
#define UBUS_PORT_ID_NATC        0x1B

#endif
