/***********************************************************************
 *
 * Copyright (c) 2024 Broadcom Corporation
 * All Rights Reserved
 *
 * <:label-BRCM:2024:DUAL/GPL:standard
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

/*!\file cms_msg_wifi.h
 * \brief This file contains the message bodies used in CMS wifi related messageds.
 */

#ifndef CMS_MSG_WIFI_H
#define CMS_MSG_WIFI_H

#include "os_defs.h"

/* The list size of 16 is picked completely arbitrarily.
 * If, during implementation, there is a need for larger wlssk ops
 * list, enlarge it here.
 */
#define WLSSK_OP_LIST_MAX 16

struct wlssk_op {
    unsigned int opcode;
    unsigned int bitmap_radios; /* bitmap fields indicating radio indexes which this op may operate on. */
};

struct wlssk_op_list {
    unsigned int len;
    struct wlssk_op oplist[WLSSK_OP_LIST_MAX];
};

typedef struct
{
    /* type can be "Restart", "Hotplug", or "ExecOps" */
    char type[BUFLEN_64];
    /* Below fields are only meaningful when the type is "ExecOps" */
    struct wlssk_op_list oplist;
} CmsMsgWlanChange;

#endif
