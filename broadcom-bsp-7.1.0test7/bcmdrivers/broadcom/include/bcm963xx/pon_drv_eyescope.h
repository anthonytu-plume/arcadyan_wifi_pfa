/*
   Copyright (c) 2020 Broadcom Corporation
   All Rights Reserved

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
*/

#ifndef _PON_DRV_EYESCOPE_H_
#define _PON_DRV_EYESCOPE_H_

#define NETLINK_MSG_MAX_LEN 224

/* Generic Netlink Family Name - shared between kernel and userspace */
#define EYESCOPE_GENL_FAMILY_NAME    "eyescope"
#define EYESCOPE_GENL_VERSION        1

/* Attribute types */
enum eyescope_attrs {
    EYESCOPE_ATTR_UNSPEC,
    EYESCOPE_ATTR_MSG,      /* String message */
    __EYESCOPE_ATTR_MAX,
};
#define EYESCOPE_ATTR_MAX (__EYESCOPE_ATTR_MAX - 1)

/* Command types */
enum eyescope_commands {
    EYESCOPE_CMD_UNSPEC,
    EYESCOPE_CMD_NOTIFY,    /* Notification from kernel to userspace */
    __EYESCOPE_CMD_MAX,
};
#define EYESCOPE_CMD_MAX (__EYESCOPE_CMD_MAX - 1)

/* Multicast group name */
#define EYESCOPE_MCGRP_NAME "eyescope_events"

/* Kernel-only functions */
#ifdef __KERNEL__
int eyescope_nl_create(void);
void eyescope_nl_release(void);
int eyescope_nl_send_message(const char *msg);
#endif

#endif
