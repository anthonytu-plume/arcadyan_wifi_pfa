/***********************************************************************
 *
 * Copyright (c) 2025  Broadcom
 * All Rights Reserved
 *
 * <:label-BRCM:2025:DUAL/GPL:standard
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

#include <netlink/netlink.h>
#include <netlink/socket.h>
#include <netlink/genl/genl.h>
#include <netlink/genl/ctrl.h>
#include <bcm_classify_api.h>
#include "bcm_classify_internal.h"

static const char *const bcm_classify_grp_names[BCM_CLASSIFY_GRP_MAX] = {
    [BCM_CLASSIFY_GRP_TRAFFIC] = "traffic",
    [BCM_CLASSIFY_GRP_DEVICE]  = "device",
    [BCM_CLASSIFY_GRP_DB]      = "db",
};

const char *bcm_classify_grp_name(enum bcm_classify_grp grp)
{
    return (grp >= 0 && grp < BCM_CLASSIFY_GRP_MAX) ? bcm_classify_grp_names[grp] : "?";
}

#if defined(BCM_CLASSIFY_DEBUG)
int bcm_classify_debug_enabled(void)
{
    static int cached = -1;

    if (cached < 0)
        cached = getenv("BCM_CLASSIFY_DEBUG") ? 1 : 0;

    return cached;
}
#endif

/*
 * Resolve the bcm-classify family and multicast group ids on a short-lived
 * control socket, so the caller's data socket never has nlctrl replies
 * interleaved with multicast traffic. Unresolved groups are set to -1.
 */
int bcm_classify_resolve_ids(int *family_id, int grp_ids[BCM_CLASSIFY_GRP_MAX])
{
    struct nl_sock *sk;
    int i, ret;

    for (i = 0; i < BCM_CLASSIFY_GRP_MAX; i++)
        grp_ids[i] = -1;

    sk = nl_socket_alloc();
    if (!sk)
        return -NLE_NOMEM;

    ret = genl_connect(sk);
    if (ret < 0) {
        bcm_classify_dbg("genl_connect failed: %s\n", nl_geterror(ret));
        goto out;
    }

    ret = genl_ctrl_resolve(sk, BCM_CLASSIFY_GENL_NAME);
    if (ret < 0) {
        bcm_classify_dbg("genl_ctrl_resolve(%s) failed: %s (is bcm_classify loaded?)\n",
                  BCM_CLASSIFY_GENL_NAME, nl_geterror(ret));
        goto out;
    }
    *family_id = ret;
    bcm_classify_dbg("family %s -> id=%d\n", BCM_CLASSIFY_GENL_NAME, *family_id);

    for (i = 0; i < BCM_CLASSIFY_GRP_MAX; i++) {
        grp_ids[i] = genl_ctrl_resolve_grp(sk, BCM_CLASSIFY_GENL_NAME, bcm_classify_grp_names[i]);
        if (grp_ids[i] < 0)
            bcm_classify_dbg("group '%s' resolve failed: %s\n",
                      bcm_classify_grp_names[i], nl_geterror(grp_ids[i]));
        else
            bcm_classify_dbg("group '%s' -> id=%d\n", bcm_classify_grp_names[i], grp_ids[i]);
    }
    ret = 0;

out:
    nl_socket_free(sk);
    return ret;
}

