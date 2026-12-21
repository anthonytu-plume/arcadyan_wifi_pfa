#ifndef _TMCTL_TC_NETLINK_H_
#define _TMCTL_TC_NETLINK_H_

#include "tmctl_api.h"
#include "tmctl_tc_commands.h"

int tc_netlink_batch_run(struct tc_command *cmds, int count);
/* 1: matching root, 0: absent, -EEXIST: different configured root,
 * -1: lookup failed. A default qdisc with handle 0 counts as absent. */
int tc_netlink_has_root(const char *ifname, const char *root_handle,
                        const char *root_kind);
int tc_netlink_gpon_config_load(const char *ifname, int gpon_idx, tc_queueInfo_t *qinfo, int *qnum, tc_portShaper_t *port_shaper);
int tc_netlink_get_stats(const char *ifname, uint32_t classid_maj, uint32_t classid_min, tmctl_queueStats_t *stats_p);

#endif /* _TMCTL_TC_NETLINK_H_ */
