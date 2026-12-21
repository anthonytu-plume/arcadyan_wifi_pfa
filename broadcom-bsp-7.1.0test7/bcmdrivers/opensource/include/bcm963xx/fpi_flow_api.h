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
 * File Name : fpi_flow_api.h
 *
 *******************************************************************************
 */

#ifndef __FPI_FLOW_API_H_INCLUDED__
#define __FPI_FLOW_API_H_INCLUDED__
#include "fpi_defs.h"

/*
 * Initializing and setting up a L2 flow with all the information for the L2
 * flow keys.  It should be the first API to use when creating a L2 flow.
 * Return:
 *	0 if succeeds. otherwise, fails
 */
int fpi_init_l2_flow(fpi_flow_t *flow_p, uint64_t ingress_device_p,
		     uint8_t *src_mac_p, uint8_t *dst_mac_p, uint16_t eth_type,
		     uint8_t vtag_num, uint8_t packet_priority,
		     uint8_t use_outer_tunnel_handle,
		     uint32_t outer_tunnel_handle);

/*
 * Initializing and setting up a L3L4 flow with all the information for the
 * flow keys.  It should be the first API to use when creating a L3L4 flow.
 * Return:
 *	0 if succeeds. otherwise, fails
 */
int fpi_init_l3l4_flow(fpi_flow_t *flow_p, uint64_t ingress_device_p,
		       uint8_t is_ipv6, uint32_t *src_ip_p, uint32_t *dst_ip_p,
		       uint8_t l4_proto, uint16_t src_port, uint16_t dst_port,
		       uint32_t esp_flow_type, uint32_t esp_spi,
		       uint8_t vtag_num, uint8_t packet_priority,
		       uint8_t use_outer_tunnel_handle,
		       uint32_t outer_tunnel_handle);

/*
 * Used on all flow creations to configure the common egress information for
 * a flow context.
 * Return:
 *	0 if succeeds. otherwise, fails
 */
int fpi_set_flow_egress_info(fpi_flow_t *flow_p, uint64_t egress_device_p,
			     uint8_t egress_priority, uint8_t wl_user_priority,
			     uint16_t max_ingress_packet_size);

/*
 * Can be used on both L2 and L3L4 flows for prepending a new 8021Q VLAN tag,
 * removing a 802Q VLAN tag, or replacing with a 8021Q VLAN tag by setting
 * both do_prepend and do_remove.
 * Return:
 *	0 if succeeds. otherwise, fails
 */
int fpi_set_flow_vlan_8021q_action(fpi_flow_t *flow_p, uint8_t do_prepend,
				   uint32_t prepend_hdr_val, uint8_t do_remove);

/*
 * Can be used on both L2 and L3L4 flows.  Enable it to check the 12-bit VLAN
 * tag value.
 * Return:
 *	0 if succeeds. otherwise, fails
 */
int fpi_set_flow_vtag_check(fpi_flow_t *flow_p, uint8_t enable,
			    uint16_t vtag_val);

/*
 * Can be used on both L2 and L3L4 flows.  Enable it to perform additional
 * validations on both source and destination Ethernet MAC addresses.
 * Return:
 *	0 if succeeds. otherwise, fails
 */
int fpi_set_flow_eth_mac_valid(fpi_flow_t *flow_p, uint8_t enable,
			       uint8_t *src_mac_p, uint8_t *dst_mac_p);

/*
 * Can be used on both L2 and L3L4 flows.  Enable it to perform DSCP rewrite
 * with the 6-bit provided value.
 * Return:
 *	0 if succeeds. otherwise, fails
 */
int fpi_set_flow_dscp_rewrite(fpi_flow_t *flow_p, uint8_t enable,
			      uint8_t dscp_val);

/*
 * Can be used on both L2 and L3L4 flows.  Enable it to drop the flow.
 * Return:
 *	0 if succeeds. otherwise, fails
 */
int fpi_set_flow_drop(fpi_flow_t *flow_p, uint8_t enable);

/*
 * Can be used on both L2 and L3L4 flows.  Enable it to parse the next header
 * and perform another flow lookup when receiving a tunnel encapsulated flow.
 * Return:
 *	0 if succeeds. otherwise, fails
 */
int fpi_set_flow_parse_next_hdr(fpi_flow_t *flow_p, uint8_t enable);

/*
 * Can be used on both L2 and L3L4 flows.  Set up GRE prepend for the flow.
 * Input:
 * 	grehdr_mode: encapsulating IP header is IPv4 or IPv6
 * 	gre_hdr_val: the 32-bit GRE header value
 * 	encap_ip_hdr_p: pointer to either 20-byte or 40-byte IP header value
 * 	outer_l2hdr_size: usually 14, 18, or 22 bytes
 * 	outer_l2hdr_p: pointer to the outer L2 header value
 * Return:
 *	0 if succeeds. otherwise, fails
 */
int fpi_set_flow_gre_prepend(fpi_flow_t *flow_p, fpi_grehdr_mode_t grehdr_mode,
			     uint32_t gre_hdr_val, uint8_t *encap_ip_hdr_p,
			     uint16_t outer_l2hdr_size, uint8_t *outer_l2hdr_p);

/*
 * Should be used only on L3L4 flows.  Set up GRE remove for the flow.
 * Input:
 * 	grehdr_mode: encapsulated IP header is IPv4 or IPv6
 * 	outer_l2hdr_size: usually 14, 18, or 22 bytes
 * Output:
 * Return:
 *	0 if succeeds. otherwise, fails
 */
int fpi_set_flow_gre_remove(fpi_flow_t *flow_p, fpi_grehdr_mode_t grehdr_mode,
			    uint16_t outer_l2hdr_size);

/*
 * Can be used on both L2 and L3L4 flows.  Set up L2Mesh prepend for the flow.
 * Input:
 * 	l2hdr_size: usually 14, 18, or 22 bytes
 * 	l2hdr_p: pointer to the outer L2 header value
 * Output:
 * Return:
 *	0 if succeeds. otherwise, fails
 */
int fpi_set_flow_l2mesh_prepend(fpi_flow_t *flow_p, uint16_t l2hdr_size,
				uint8_t *l2hdr_p);

/*
 * Can be used on both L2 and L3L4 flows.  Set up L2Mesh remove for the flow.
 * Input:
 * 	l2hdr_size: usually 14, 18, or 22 bytes
 * Return:
 *	0 if succeeds. otherwise, fails
 */
int fpi_set_flow_l2mesh_remove(fpi_flow_t *flow_p, uint16_t l2hdr_size);

/*
 * Should always be used on L3L4 flow.  Provide 6-byte of source and
 * destination MAC addresses.
 * Return:
 *	0 if succeeds. otherwise, fails
 */
int fpi_set_l3l4_flow_mac(fpi_flow_t *flow_p, uint8_t *src_mac_p,
			  uint8_t *dst_mac_p);

/*
 * Can only be used on L3L4 flow.  Configure NAPT/NAT6 for the flow.
 * IPv4 and IPv6 differentiation will be performed by using the previously
 * configured key parameter.
 * Return:
 *	0 if succeeds. otherwise, fails
 */
int fpi_set_l3l4_flow_napt(fpi_flow_t *flow_p, uint8_t enable,
			   uint32_t *src_ip_p, uint32_t *dst_ip_p,
			   uint16_t src_port, uint16_t dst_port);

/*
 * Can only be used on L3L4 flow.  Enable IP fragmentation logic for the flow.
 * Input:
 * 	max_ip_packet_size: max IP packet size to perform IP fragmentation
 * 	ignore_ip_df: ignore the "do not fragment" bit in the IP header.
 * Return:
 *	0 if succeeds. otherwise, fails
 */
int fpi_set_l3l4_flow_ip_frag(fpi_flow_t *flow_p, uint8_t enable,
			      uint16_t max_ip_packet_size,
			      uint8_t ignore_ip_df);

/*
 * Can only be used on L3L4 flow with proper ESP flow type configured in the
 * flow key. The ESP flow types that should use the following APIs are:
 * ESP_US, ESP_US_UDP, ESP_US_FWD_UDP, and ESP_DS_UDP.
 * src_ip_p and dst_ip_p are required fields for ESP flow types: ESP_US_UDP
 * and ESP_US.
 * src_port and dst_port are required fileds for ESP flow types: ESP_US_UDP.
 * Return:
 * 	0 if succeeds. otherwise, fails
 */
int fpi_set_l3l4_flow_ipsec_esp_info(fpi_flow_t *flow_p, uint32_t esp_spi,
			   uint32_t *src_ip_p, uint32_t *dst_ip_p,
			   uint16_t src_port, uint16_t dst_port);

/*
 * Used for configure IPSec tunnel info. The info can be used for adding IPSec
 * tunnel and remapping IPsec tunnel.  Parameter new_spi is only used for
 * remapping.
 * Return:
 * 	0 if succeeds. otherwise, fails
 */
int fpi_set_ipsec_tunnel_info(fpi_ipsec_tunnel_t *tun_p,
			      uint64_t tun_device_p, uint32_t esp_spi,
			      uint32_t new_spi, uint8_t is_us, uint8_t is_ipv6);

#if defined(CONFIG_BCM_SCORE) || defined(CONFIG_BCM_SCORE_MODULE)
/*
 * Set SCORE monitoring parameters in a flow's context.
 * Can be used on both L2 and L3L4 flows.
 *
 * Direct provisioning: call this before fpi_add_flow() so that FPI programs
 * SCORE info into the HW context at add time.
 *
 * Auto-provisioning: do NOT call this at add time — SCORE assignment is
 * unknown then. SCORE is pushed to HW mid-life via fpi_update_flow() when
 * the UPDATE_SCOREINFO event fires.
 *
 * Input:
 *	score_stream_key: 16-bit stream key stored in context.score.stream_key; 0 = no SCORE monitoring.
 *	score_dcp_bitmask: DCP bitmask for this flow.
 * Return:
 *	0 if succeeds. otherwise, fails
 */
int fpi_set_flow_score_info(fpi_flow_t *flow_p, uint16_t score_stream_key,
			    uint16_t score_dcp_bitmask);
#endif /* CONFIG_BCM_SCORE */

#endif /* __FPI_FLOW_API_H_INCLUDED__ */
