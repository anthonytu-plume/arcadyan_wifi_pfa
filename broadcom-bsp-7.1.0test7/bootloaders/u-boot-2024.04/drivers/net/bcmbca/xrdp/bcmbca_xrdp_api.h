/* SPDX-License-Identifier: GPL-2.0+
 *
 *	Copyright 2019 Broadcom Ltd.
 */

#ifndef _BCMBCA_XRD_API_H_
#define _BCMBCA_XRD_API_H_

#include <linux/types.h>

/* Forward declarations - only if not already defined */
#ifndef __MAC_DRV_H__
typedef struct mac_dev_s mac_dev_t;
#endif
#ifndef __PHY_DRV_H__
typedef struct phy_dev_s phy_dev_t;
#endif

int bcmbca_xrdp_init(void);
int bcmbca_xrdp_send(void *buffer, int length, u8 tx_port);
int bcmbca_xrdp_recv(u8 **buffer, u16 *length, u8 *rx_port);

#ifdef XRDP_SBPM
/* SBPM type enum */
typedef enum {
	SBPM_TYPE_INGRESS = 0,
	SBPM_TYPE_EGRESS = 1
} sbpm_type_e;

int drv_sbpm_copy_list(u16 bn, u8 *dest_buffer);
int drv_sbpm_free_list(sbpm_type_e sbpm_type, u16 head_bn);
int drv_sbpm_alloc_list(sbpm_type_e sbpm_type, u32 size, u32 headroom,
			u8 *data, u16 *bn0, u16 *bn1, u8 *bns_num);
#endif

int dt_probe(void);
u32 dt_get_ports_num(void);
char *dt_get_port_name(u32 port_index);
mac_dev_t *dt_get_mac_dev(u32 port_index);
phy_dev_t *dt_get_phy_dev(u32 port_index);
int dt_get_port_reg(int port_index);

#endif
