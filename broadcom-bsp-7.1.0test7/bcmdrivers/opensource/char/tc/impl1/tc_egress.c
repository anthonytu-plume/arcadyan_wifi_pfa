/*
   <:copyright-BRCM:2026:DUAL/GPL:standard

      Copyright (c) 2026 Broadcom
      All Rights Reserved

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

#include <linux/etherdevice.h>
#include <linux/version.h>
#include <net/pkt_cls.h>
#include <net/flow_offload.h>
#include <linux/pkt_cls.h>
#include <linux/rhashtable.h>
#include "tc_int.h"
#include "bcm_tc.h"

static int tc_egress_del_rule(unsigned long cookie)
{
    struct tc_entry *entry;

    entry = rhashtable_lookup_fast(&tc_entries_ht, &cookie, tc_entries_ht_params);
    if (!entry)
        return 0;

    if (entry->type == TC_ENTRY_MIRROR)
        tc_del_mirror(entry);

    rhashtable_remove_fast(&tc_entries_ht, &entry->ht_node, tc_entries_ht_params);
    kfree(entry);
    return 0;
}

static int tc_egress_setup_block_cb(enum tc_setup_type type, void *type_data, void *cb_priv)
{
    struct net_device *dev = (struct net_device *)cb_priv;
    int rc;

    __debug("egress filter type %d\n", type);
    switch (type)
    {
    case TC_SETUP_CLSFLOWER:
    {
#ifdef TC_BCM_SUPPORT_FLOWER_BASED_MIRROR
        struct flow_cls_offload *f = (struct flow_cls_offload *)type_data;
        __debug("egress flower command %d\n", f->command);
        switch (f->command)
        {
        case FLOW_CLS_REPLACE:
            rc = tc_handle_mirred(dev, f->rule, false, f->cookie, f->common.extack);
            return (rc == -EAGAIN) ? -EOPNOTSUPP : rc;
        case FLOW_CLS_DESTROY:
            return tc_egress_del_rule(f->cookie);
        }
#endif
        return -EOPNOTSUPP;
    }
    case TC_SETUP_CLSMATCHALL:
    {
        struct tc_cls_matchall_offload *f = (struct tc_cls_matchall_offload *)type_data;
        __debug("egress matchall command %d\n", f->command);
        switch (f->command)
        {
        case TC_CLSMATCHALL_REPLACE:
            rc = tc_handle_mirred(dev, f->rule, false, f->cookie, f->common.extack);
            return (rc == -EAGAIN) ? -EOPNOTSUPP : rc;
        case TC_CLSMATCHALL_DESTROY:
            return tc_egress_del_rule(f->cookie);
        default:
            return -EOPNOTSUPP;
        }
    }
#ifdef TC_BCM_SUPPORT_U32_BASED_MIRROR
    case TC_SETUP_CLSU32:
    {
        struct tc_cls_u32_offload *f = (struct tc_cls_u32_offload *)type_data;
        __debug("egress u32 command %d\n", f->command);
        switch (f->command)
        {
        case TC_CLSU32_NEW_KNODE:
        case TC_CLSU32_REPLACE_KNODE:
            rc = tc_handle_mirred_u32(dev, f);
            return (rc == -EAGAIN) ? -EOPNOTSUPP : rc;
        case TC_CLSU32_DELETE_KNODE:
            return tc_egress_del_rule(f->knode.handle);
        default:
            return -EOPNOTSUPP;
        }
    }
#endif /* TC_BCM_SUPPORT_U32_BASED_MIRROR */
    default:
        return 0;
    }
}

static LIST_HEAD(egress_block_cb_list);

int tc_egress_setup_block(struct net_device *dev, void *type_data)
{
    __debug("Registering egress TC (dev %s)\n", dev->name);

    return flow_block_cb_setup_simple(type_data, &egress_block_cb_list,
                                      tc_egress_setup_block_cb, dev, dev, false);
}
EXPORT_SYMBOL(tc_egress_setup_block);

int tc_egress_init(void)
{
    return 0;
}

void tc_egress_exit(void)
{
}
