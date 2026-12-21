/***********************************************************************
 *
 *  Copyright (c) 2023  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2023:proprietary:standard

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
 *
 ************************************************************************/

#ifndef _FPICTL_API_H_
#define _FPICTL_API_H_
#include "fpi_ioctl.h"


/* mode-related APIs */
int bcm_fpictl_set_mode(fpi_mode_t mode);
int bcm_fpictl_get_mode(fpi_mode_t *pMode);
int bcm_fpictl_set_default_priority(uint8_t prio);
int bcm_fpictl_get_default_priority(uint8_t *pPrio);
int bcm_fpictl_set_gre_mode(fpi_gre_mode_t mode);
int bcm_fpictl_set_l2lkp_on_etype(uint8_t enable, uint16_t etype);
int bcm_fpictl_set_lkp_enable(uint8_t enable);
int bcm_fpictl_set_gbl_stat_clr_on_rd_enable(uint8_t enable);
int bcm_fpictl_set_ip_frag_enable(uint8_t enable);
int bcm_fpictl_set_ip_reasm_enable(uint8_t enable);
int bcm_fpictl_dump_status(void);

/* flow-related APIs */
int bcm_fpictl_add_flow(fpictl_data_t *fpi);
int bcm_fpictl_delete_flow_by_handle(fpi_flow_handle_t handle);
int bcm_fpictl_delete_flow_by_key(fpictl_data_t *fpi);
int bcm_fpictl_get_flow(fpi_flow_handle_t handle, fpictl_data_t *fpi);
int bcm_fpictl_dump_flow(fpi_flow_handle_t handle);
int bcm_fpictl_dump_flowtbl(void);

/* flow-configuration / set up APIs. Details of each APIs can be
 * found at bcmdrivers/opensource/include/bcm963xx/fpi_flow_api.h */
int bcm_fpictl_init_l2_flow(fpi_flow_t *flow_p, char *ingress_device_name,
        uint8_t *src_mac_p, uint8_t *dst_mac_p, uint16_t eth_type,
        uint8_t vtag_num, uint8_t packet_priority,
        uint8_t use_outer_tunnel_handle, uint32_t outer_tunnel_handle);
int bcm_fpictl_init_l3l4_flow(fpi_flow_t *flow_p, char *ingress_device_name,
        uint8_t is_ipv6, uint32_t *src_ip_p, uint32_t *dst_ip_p,
        uint8_t l4_proto, uint16_t src_port, uint16_t dst_port,
        uint32_t esp_flow_type, uint32_t esp_spi,
        uint8_t vtag_num, uint8_t packet_priority,
        uint8_t use_outer_tunnel_handle, uint32_t outer_tunnel_handle);
int bcm_fpictl_set_flow_egress_info(fpi_flow_t *flow_p,
        char *egress_device_name, uint8_t egress_priority,
        uint8_t wl_user_priority, uint16_t max_ingress_packet_size);
int bcm_fpictl_set_flow_vlan_8021q_action(fpi_flow_t *flow_p,
        uint8_t do_prepend, uint32_t prepend_hdr_val, uint8_t do_remove);
int bcm_fpictl_set_flow_vtag_check(fpi_flow_t *flow_p, uint8_t enable,
        uint16_t vtag_val);
int bcm_fpictl_set_flow_eth_mac_valid(fpi_flow_t *flow_p, uint8_t enable,
        uint8_t *src_mac_p, uint8_t *dst_mac_p);
int bcm_fpictl_set_flow_dscp_rewrite(fpi_flow_t *flow_p, uint8_t enable,
        uint8_t dscp_val);
int bcm_fpictl_set_flow_drop(fpi_flow_t *flow_p, uint8_t enable);
int bcm_fpictl_set_flow_parse_next_hdr(fpi_flow_t *flow_p, uint8_t enable);
int bcm_fpictl_set_flow_gre_prepend(fpi_flow_t *flow_p,
        fpi_grehdr_mode_t grehdr_mode, uint32_t gre_hdr_val,
        uint8_t *encap_ip_hdr_p, uint16_t outer_l2hdr_size,
        uint8_t *outer_l2hdr_p);
int bcm_fpictl_set_flow_gre_remove(fpi_flow_t *flow_p,
        fpi_grehdr_mode_t grehdr_mode, uint16_t outer_l2hdr_size);
int bcm_fpictl_set_flow_l2mesh_prepend(fpi_flow_t *flow_p, uint16_t l2hdr_size,
        uint8_t *l2hdr_p);
int bcm_fpictl_set_flow_l2mesh_remove(fpi_flow_t *flow_p, uint16_t l2hdr_size);
int bcm_fpictl_set_l3l4_flow_mac(fpi_flow_t *flow_p, uint8_t *src_mac_p,
        uint8_t *dst_mac_p);
int bcm_fpictl_set_l3l4_flow_napt(fpi_flow_t *flow_p, uint8_t enable,
        uint32_t *src_ip_p, uint32_t *dst_ip_p,
        uint16_t src_port, uint16_t dst_port);
int bcm_fpictl_set_l3l4_flow_ip_frag(fpi_flow_t *flow_p, uint8_t enable,
        uint16_t max_ip_packet_size,
        uint8_t ignore_ip_df);
int bcm_fpictl_set_l3l4_flow_ipsec_esp_info(fpi_flow_t *flow_p,
        uint32_t esp_spi, uint32_t *src_ip_p, uint32_t *dst_ip_p,
        uint16_t src_port, uint16_t dst_port);

/* stat-related APIs */
int bcm_fpictl_get_stat(fpi_flow_handle_t handle, uint32_t *pkt_cnt, uint64_t *byte_cnt);
int bcm_fpictl_dump_global_stat(void);

/* AP MAC-related APIs */
int bcm_fpictl_add_ap_mac(uint8_t *mac);
int bcm_fpictl_delete_ap_mac(uint8_t *mac);
int bcm_fpictl_dump_ap_mac(void);

/* error code parsing */
char *bcm_fpictl_err_message(int err);

/* IPsec tunnel APIs */
int bcm_fpictl_add_ipsec_tunnel(fpictl_data_t *fpi);
int bcm_fpictl_delete_ipsec_tunnel(fpictl_data_t *fpi);
int bcm_fpictl_delete_ipsec_tunnel_by_handle(uint32_t handle);
int bcm_fpictl_remap_ipsec_tunnel(fpictl_data_t *fpi);
int bcm_fpictl_dump_ipsec_tunnel(void);

#endif /* _FPICTL_API_H_ */
