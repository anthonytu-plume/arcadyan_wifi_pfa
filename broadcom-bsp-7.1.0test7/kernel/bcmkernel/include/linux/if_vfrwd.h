/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * VFRWD	Virtual Forwarding Device
 *
 * Authors:	Ilya Lifshits (2021)
 */
#ifndef _LINUX_IF_VFRWD_H_
#define _LINUX_IF_VFRWD_H_

#include <linux/netdevice.h>
#include <linux/bcm_netdevice.h>

struct vfrwd_dev_private;

/**
 * is_vfrwd_dev - check if device is a vfrwd device
 * @dev: network device
 *
 * Returns true if the device is a vfrwd device.
 */
static inline bool is_vfrwd_dev(const struct net_device *dev)
{
	return is_netdev_vfrwd(dev);
}

/**
 * vfrwd_dev_real_dev - get the real underlying device
 * @dev: vfrwd network device
 *
 * Returns the real underlying device, traversing through nested vfrwd devices.
 */
extern struct net_device *vfrwd_dev_real_dev(const struct net_device *dev);

#endif /* _LINUX_IF_VFRWD_H_ */

