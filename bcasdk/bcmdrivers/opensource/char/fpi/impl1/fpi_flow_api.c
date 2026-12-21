/*
<:copyright-BRCM:2025:DUAL/GPL:standard

   Copyright (c) 2025 Broadcom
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

/*
 *******************************************************************************
 * File Name : fpi_flow_api.c
 *
 *******************************************************************************
 */

#include <linux/module.h>
#include <linux/bcm_log.h>
#include "fpi.h"

int fpi_init_l2_flow(fpi_flow_t *flow_p, uint64_t ingress_device_p,
		     uint8_t *src_mac_p, uint8_t *dst_mac_p, uint16_t eth_type,
		     uint8_t vtag_num, uint8_t packet_priority,
		     uint8_t use_outer_tunnel_handle,
		     uint32_t outer_tunnel_handle)
{
	if ((src_mac_p == NULL) || (dst_mac_p == NULL))
		return -EINVAL;

	memset(flow_p, 0x0, sizeof(fpi_flow_t));
	flow_p->key.mode = fpi_mode_l2;
	flow_p->key.l2_key.ingress_device_ptr = ingress_device_p;
	memcpy(flow_p->key.l2_key.src_mac, src_mac_p, ETH_ALEN);
	memcpy(flow_p->key.l2_key.dst_mac, dst_mac_p, ETH_ALEN);
	flow_p->key.l2_key.eth_type = eth_type;
	flow_p->key.l2_key.vtag_num = vtag_num;
	flow_p->key.l2_key.packet_priority = packet_priority;

	flow_p->key.use_outer_tunnel_handle = use_outer_tunnel_handle;
	flow_p->key.outer_tunnel_handle = outer_tunnel_handle;

	return 0;
}
EXPORT_SYMBOL(fpi_init_l2_flow);

int fpi_init_l3l4_flow(fpi_flow_t *flow_p, uint64_t ingress_device_p,
		       uint8_t is_ipv6, uint32_t *src_ip_p, uint32_t *dst_ip_p,
		       uint8_t l4_proto, uint16_t src_port, uint16_t dst_port,
		       uint32_t esp_flow_type, uint32_t esp_spi,
		       uint8_t vtag_num, uint8_t packet_priority,
		       uint8_t use_outer_tunnel_handle,
		       uint32_t outer_tunnel_handle)
{
	if ((src_ip_p == NULL) || (dst_ip_p == NULL))
		return -EINVAL;

	memset(flow_p, 0x0, sizeof(fpi_flow_t));
	flow_p->key.mode = fpi_mode_l3l4;
	flow_p->key.l3l4_key.ingress_device_ptr = ingress_device_p;
	flow_p->key.l3l4_key.is_ipv6 = is_ipv6;

	if (is_ipv6) {
		memcpy(flow_p->key.l3l4_key.src_ip, src_ip_p, 16);
		memcpy(flow_p->key.l3l4_key.dst_ip, dst_ip_p, 16);
	} else {
		memcpy(flow_p->key.l3l4_key.src_ip, src_ip_p, 4);
		memcpy(flow_p->key.l3l4_key.dst_ip, dst_ip_p, 4);
	}
	flow_p->key.l3l4_key.l4_proto = l4_proto;
	flow_p->key.l3l4_key.src_port = src_port;
	flow_p->key.l3l4_key.dst_port = dst_port;

	flow_p->key.l3l4_key.esp_flow_type = esp_flow_type;
	flow_p->key.l3l4_key.esp_spi = esp_spi;

	flow_p->key.l3l4_key.vtag_num = vtag_num;
	flow_p->key.l3l4_key.packet_priority = packet_priority;

	flow_p->key.use_outer_tunnel_handle = use_outer_tunnel_handle;
	flow_p->key.outer_tunnel_handle = outer_tunnel_handle;

	return 0;
}
EXPORT_SYMBOL(fpi_init_l3l4_flow);

int fpi_set_flow_egress_info(fpi_flow_t *flow_p, uint64_t egress_device_p,
			     uint8_t egress_priority, uint8_t wl_user_priority,
			     uint16_t max_ingress_packet_size)
{
	flow_p->context.egress_device_ptr = egress_device_p;
	flow_p->context.egress_priority = egress_priority;
	flow_p->context.wl_user_priority = wl_user_priority;
	flow_p->context.max_ingress_packet_size = max_ingress_packet_size;

	return 0;
}
EXPORT_SYMBOL(fpi_set_flow_egress_info);

int fpi_set_flow_vlan_8021q_action(fpi_flow_t *flow_p, uint8_t do_prepend,
				   uint32_t prepend_hdr_val, uint8_t do_remove)
{
	flow_p->context.vlan_8021q_prepend = do_prepend;
	flow_p->context.vlan_8021q_hdr = prepend_hdr_val;
	flow_p->context.vlan_8021q_remove = do_remove;

	return 0;
}
EXPORT_SYMBOL(fpi_set_flow_vlan_8021q_action);

int fpi_set_flow_vtag_check(fpi_flow_t *flow_p, uint8_t enable,
			    uint16_t vtag_val)
{
	flow_p->context.vtag_check = enable;
	flow_p->context.vtag_value = vtag_val;

	return 0;
}
EXPORT_SYMBOL(fpi_set_flow_vtag_check);

int fpi_set_flow_eth_mac_valid(fpi_flow_t *flow_p, uint8_t enable,
			       uint8_t *src_mac_p, uint8_t *dst_mac_p)
{
	if ((src_mac_p == NULL) || (dst_mac_p == NULL))
		return -EINVAL;

	flow_p->context.eth_mac_valid_en = enable;
	memcpy(flow_p->context.src_mac_valid, src_mac_p, ETH_ALEN);
	memcpy(flow_p->context.dst_mac_valid, dst_mac_p, ETH_ALEN);

	return 0;
}
EXPORT_SYMBOL(fpi_set_flow_eth_mac_valid);

int fpi_set_flow_dscp_rewrite(fpi_flow_t *flow_p, uint8_t enable,
			      uint8_t dscp_val)
{
	flow_p->context.dscp_rewrite = enable;
	flow_p->context.dscp = dscp_val;

	return 0;
}
EXPORT_SYMBOL(fpi_set_flow_dscp_rewrite);

int fpi_set_flow_drop(fpi_flow_t *flow_p, uint8_t enable)
{
	flow_p->context.drop = enable;

	return 0;
}
EXPORT_SYMBOL(fpi_set_flow_drop);

int fpi_set_flow_parse_next_hdr(fpi_flow_t *flow_p, uint8_t enable)
{
	flow_p->context.parse_next_hdr = enable;

	return 0;
}
EXPORT_SYMBOL(fpi_set_flow_parse_next_hdr);

int fpi_set_flow_gre_prepend(fpi_flow_t *flow_p, fpi_grehdr_mode_t grehdr_mode,
			     uint32_t gre_hdr_val, uint8_t *encap_ip_hdr_p,
			     uint16_t outer_l2hdr_size, uint8_t *outer_l2hdr_p)
{
	if ((flow_p->context.gre.remove) || (encap_ip_hdr_p == NULL) ||
	    (outer_l2hdr_p == NULL))
		return -EINVAL;

	/* outer_l2hdr_size has to be either 14, 18, or 22 */
	if ((outer_l2hdr_size != 14) && (outer_l2hdr_size != 18) &&
	    (outer_l2hdr_size != 22))
		return -EINVAL;

	flow_p->context.gre.prepend = 1;
	flow_p->context.gre.mode = grehdr_mode;
	flow_p->context.gre.gre_hdr = gre_hdr_val;
	if (grehdr_mode == fpi_grehdr_mode_ipv4)
		memcpy(flow_p->context.gre.encap_ip_hdr, encap_ip_hdr_p, 20);
	else /* if (grehdr_mode == fpi_grehdr_mode_ipv6) */
		memcpy(flow_p->context.gre.encap_ip_hdr, encap_ip_hdr_p, 40);
	flow_p->context.gre.outer_l2hdr_size = outer_l2hdr_size;
	memcpy(flow_p->context.gre.outer_l2hdr, outer_l2hdr_p,
	       outer_l2hdr_size);

	return 0;
}
EXPORT_SYMBOL(fpi_set_flow_gre_prepend);

int fpi_set_flow_gre_remove(fpi_flow_t *flow_p, fpi_grehdr_mode_t grehdr_mode,
			    uint16_t outer_l2hdr_size)
{
	if (flow_p->context.gre.prepend)
		return -EINVAL;

	/* outer_l2hdr_size has to be either 14, 18, or 22 */
	if ((outer_l2hdr_size != 14) && (outer_l2hdr_size != 18) &&
	    (outer_l2hdr_size != 22))
		return -EINVAL;

	flow_p->context.gre.remove = 1;
	flow_p->context.gre.outer_l2hdr_size = outer_l2hdr_size;

	return 0;
}
EXPORT_SYMBOL(fpi_set_flow_gre_remove);

int fpi_set_flow_l2mesh_prepend(fpi_flow_t *flow_p, uint16_t l2hdr_size,
				uint8_t *l2hdr_p)
{
	if ((flow_p->context.l2mesh.remove) || (l2hdr_p == NULL))
		return -EINVAL;

	/* outer_l2hdr_size has to be either 14, 18, or 22 */
	if ((l2hdr_size != 14) && (l2hdr_size != 18) && (l2hdr_size != 22))
		return -EINVAL;

	flow_p->context.l2mesh.prepend = 1;
	flow_p->context.l2mesh.l2hdr_size = l2hdr_size;
	memcpy(flow_p->context.l2mesh.l2hdr, l2hdr_p, l2hdr_size);

	return 0;
}
EXPORT_SYMBOL(fpi_set_flow_l2mesh_prepend);

int fpi_set_flow_l2mesh_remove(fpi_flow_t *flow_p, uint16_t l2hdr_size)
{
	if (flow_p->context.l2mesh.prepend)
		return -EINVAL;

	/* outer_l2hdr_size has to be either 14, 18, or 22 */
	if ((l2hdr_size != 14) && (l2hdr_size != 18) && (l2hdr_size != 22))
		return -EINVAL;

	flow_p->context.l2mesh.remove = 1;
	flow_p->context.l2mesh.l2hdr_size = l2hdr_size;

	return 0;
}
EXPORT_SYMBOL(fpi_set_flow_l2mesh_remove);

int fpi_set_l3l4_flow_mac(fpi_flow_t *flow_p, uint8_t *src_mac_p,
			  uint8_t *dst_mac_p)
{
	if (flow_p->key.mode != fpi_mode_l3l4)
		return -EINVAL;

	if ((src_mac_p == NULL) || (dst_mac_p == NULL))
		return -EINVAL;

	memcpy(flow_p->context.src_mac, src_mac_p, ETH_ALEN);
	memcpy(flow_p->context.dst_mac, dst_mac_p, ETH_ALEN);

	return 0;
}
EXPORT_SYMBOL(fpi_set_l3l4_flow_mac);

int fpi_set_l3l4_flow_napt(fpi_flow_t *flow_p, uint8_t enable,
			   uint32_t *src_ip_p, uint32_t *dst_ip_p,
			   uint16_t src_port, uint16_t dst_port)
{
	if (flow_p->key.mode != fpi_mode_l3l4)
		return -EINVAL;

	flow_p->context.napt_enable = enable;

	if (enable) {
		if ((src_ip_p == NULL) || (dst_ip_p == NULL))
			return -EINVAL;

		if (flow_p->key.l3l4_key.is_ipv6) {
			memcpy(flow_p->context.src_ip, src_ip_p, 16);
			memcpy(flow_p->context.dst_ip, dst_ip_p, 16);
		} else {
			memcpy(flow_p->context.src_ip, src_ip_p, 4);
			memcpy(flow_p->context.dst_ip, dst_ip_p, 4);
		}
		flow_p->context.src_port = src_port;
		flow_p->context.dst_port = dst_port;
	}

	return 0;
}
EXPORT_SYMBOL(fpi_set_l3l4_flow_napt);

int fpi_set_l3l4_flow_ip_frag(fpi_flow_t *flow_p, uint8_t enable,
			      uint16_t max_ip_packet_size,
			      uint8_t ignore_ip_df)
{
	if (flow_p->key.mode != fpi_mode_l3l4)
		return -EINVAL;

	flow_p->context.ip_frag_en = enable;
	flow_p->context.max_ip_packet_size = max_ip_packet_size;
	flow_p->context.ignore_ip_df = ignore_ip_df;

	return 0;
}
EXPORT_SYMBOL(fpi_set_l3l4_flow_ip_frag);

int fpi_set_l3l4_flow_ipsec_esp_info(fpi_flow_t *flow_p, uint32_t esp_spi,
			   uint32_t *src_ip_p, uint32_t *dst_ip_p,
			   uint16_t src_port, uint16_t dst_port)
{
	if (flow_p->key.mode != fpi_mode_l3l4)
		return -EINVAL;

	flow_p->context.esp_spi = esp_spi;

	if ((flow_p->key.l3l4_key.esp_flow_type == ESP_US_UDP) ||
	    (flow_p->key.l3l4_key.esp_flow_type == ESP_US)) {
		if ((src_ip_p == NULL) || (dst_ip_p == NULL))
			return -EINVAL;

		if (flow_p->key.l3l4_key.is_ipv6) {
			memcpy(flow_p->context.src_ip, src_ip_p, 16);
			memcpy(flow_p->context.dst_ip, dst_ip_p, 16);
		} else {
			memcpy(flow_p->context.src_ip, src_ip_p, 4);
			memcpy(flow_p->context.dst_ip, dst_ip_p, 4);
		}
		flow_p->context.src_port = src_port;
		flow_p->context.dst_port = dst_port;
	}

	return 0;
}
EXPORT_SYMBOL(fpi_set_l3l4_flow_ipsec_esp_info);

int fpi_set_ipsec_tunnel_info(fpi_ipsec_tunnel_t *tun_p,
			      uint64_t tun_device_p, uint32_t esp_spi,
			      uint32_t new_spi, uint8_t is_us, uint8_t is_ipv6)
{
	memset(tun_p, 0x0, sizeof(fpi_ipsec_tunnel_t));

	tun_p->tun_device_ptr = tun_device_p;
	tun_p->esp_spi = esp_spi;
	tun_p->new_spi = new_spi;
	tun_p->is_us = is_us;
	tun_p->is_ipv6 = is_ipv6;

	return 0;
}
EXPORT_SYMBOL(fpi_set_ipsec_tunnel_info);

#if defined(CONFIG_BCM_SCORE) || defined(CONFIG_BCM_SCORE_MODULE)
int fpi_set_flow_score_info(fpi_flow_t *flow_p, uint16_t score_stream_key,
			    uint16_t score_dcp_bitmask)
{
	flow_p->context.score.stream_key = score_stream_key;
	flow_p->context.score.dcp_bitmask = score_dcp_bitmask;

	return 0;
}
EXPORT_SYMBOL(fpi_set_flow_score_info);
#endif /* CONFIG_BCM_SCORE */

