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
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <inttypes.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/stat.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>
#include <sys/ioctl.h>
#include "fpi_ioctl.h"
#include "fpictl_api.h"

const char *flow_mode_name[] = {
    "L2",
    "L3 + L4",
    NULL
};

const char *esp_flowtype_name[] = {
    "Ignored",
    "ESP in UDP US FWD",
    "ESP US FWD",
    "ESP in UDP DS",
    "ESP DS (decryption)",
    "ESP in UDP US (encryption)",
    "ESP US (encryption)",
    NULL
};

const char *gre_flow_mode_name[] = {
    "Standard",
    "Proprietary",
    NULL
};

const char *grehdr_mode_name[] = {
    "IPv4",
    "IPv6",
    NULL
};

/*
 *------------------------------------------------------------------------------
 * Function Name: fpictl_open
 * Description  : Opens the Flow Provisioning Interface device.
 * Returns      : device handle if successsful or -1 if error
 *------------------------------------------------------------------------------
 */
static int fpictl_open(void)
{
    int nFd = open(FPI_DRV_DEV_NAME, O_RDWR);
    if (nFd == -1) {
        fprintf(stderr, "open <%s> error no %d\n",
                FPI_DEV_NAME, errno);
        return -1;
    }
    return nFd;
} /* fpictl_open */

/*
 *------------------------------------------------------------------------------
 * Function Name: fpictl_ioctl
 * Description  : Ioctls into Flow Provisioning driver passing the IOCTL command,
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
static int fpictl_ioctl(fpictl_ioctl_t ioctl_cmd, void *arg)
{
    int devFd, ret = -1;

    if ((devFd = fpictl_open()) == -1)
        return -1;

    if ((ret = ioctl(devFd, ioctl_cmd, (uintptr_t)arg)) == -1)
        fprintf(stderr, "fpictl_ioctl <%d> error\n", ioctl_cmd);

    close(devFd);
    return ret;
}

int bcm_fpictl_set_mode(fpi_mode_t mode)
{
    fpictl_data_t fpidata;
    int err = 0;

    fpidata.subsys = fpictl_subsys_mode;
    fpidata.op = fpictl_op_set;
    fpidata.mode = mode;

    if ((err = fpictl_ioctl(fpictl_ioctl_sys, (void *)&fpidata))) {
        if (err == -1)
            fprintf(stderr, "ioctl command return error %d!\n", errno);
    }
    return err;
}

int bcm_fpictl_get_mode(fpi_mode_t *pMode)
{
    fpictl_data_t fpidata;
    int err = 0;

    memset(&fpidata, 0, sizeof(fpidata));
    fpidata.subsys = fpictl_subsys_mode;
    fpidata.op = fpictl_op_get;

    if ((err = fpictl_ioctl(fpictl_ioctl_sys, (void *)&fpidata))) {
        if (err == -1)
            fprintf(stderr, "ioctl command return error %d!\n", errno);
    }
    *pMode = fpidata.mode;
    return err;
}

int bcm_fpictl_set_default_priority(uint8_t prio)
{
    fpictl_data_t fpidata;
    int err = 0;

    fpidata.subsys = fpictl_subsys_def_prio;
    fpidata.op = fpictl_op_set;
    fpidata.def_prio = prio;

    if ((err = fpictl_ioctl(fpictl_ioctl_sys, (void *)&fpidata))) {
        if (err == -1)
            fprintf(stderr, "ioctl command return error %d!\n", errno);
    }
    return err;
}

int bcm_fpictl_get_default_priority(uint8_t *pPrio)
{
    fpictl_data_t fpidata;
    int err = 0;

    memset(&fpidata, 0, sizeof(fpidata));
    fpidata.subsys = fpictl_subsys_def_prio;
    fpidata.op = fpictl_op_get;

    if ((err = fpictl_ioctl(fpictl_ioctl_sys, (void *)&fpidata))) {
        if (err == -1)
            fprintf(stderr, "ioctl command return error %d!\n", errno);
    }
    *pPrio = fpidata.def_prio;
    return err;
}

int bcm_fpictl_add_flow(fpictl_data_t *fpi)
{
    int err = 0;

    if (fpi == NULL)
        return -1;

    fpi->subsys = fpictl_subsys_flow;
    fpi->op = fpictl_op_add;

    if ((err = fpictl_ioctl(fpictl_ioctl_sys, (void *)fpi))) {
        if (err == -1)
            fprintf(stderr, "ioctl command return error %d!\n", errno);
    }
    return err;
}

int bcm_fpictl_delete_flow_by_handle(fpi_flow_handle_t handle)
{
    fpictl_data_t fpidata;
    int err = 0;

    memset(&fpidata, 0, sizeof(fpidata));
    fpidata.subsys = fpictl_subsys_flow;
    fpidata.op = fpictl_op_del_by_handle;
    fpidata.handle = handle;

    if ((err = fpictl_ioctl(fpictl_ioctl_sys, (void *)&fpidata))) {
        if (err == -1)
            fprintf(stderr, "ioctl command return error %d!\n", errno);
    }

    if (fpidata.rc != 0) {
        fprintf(stderr, "failed to delete the flow. %s (rc=%d)!\n",
                bcm_fpictl_err_message(fpidata.rc), fpidata.rc);
        return fpidata.rc;
    }

    return err;
}

int bcm_fpictl_delete_flow_by_key(fpictl_data_t *fpi)
{
    int err = 0;

    if (fpi == NULL)
        return -1;

    fpi->subsys = fpictl_subsys_flow;
    fpi->op = fpictl_op_del_by_key;

    if ((err = fpictl_ioctl(fpictl_ioctl_sys, (void *)fpi))) {
        if (err == -1)
            fprintf(stderr, "ioctl command return error %d!\n", errno);
    }

    if (fpi->rc != 0) {
        fprintf(stderr, "failed to delete the flow. %s (rc=%d)!\n",
                bcm_fpictl_err_message(fpi->rc), fpi->rc);
        return fpi->rc;
    }

    return err;
}

int bcm_fpictl_get_flow(fpi_flow_handle_t handle, fpictl_data_t *fpi)
{
    int err = 0;

    if (fpi == NULL)
        return -1;

    fpi->subsys = fpictl_subsys_flow;
    fpi->op = fpictl_op_get;
    fpi->handle = handle;

    if ((err = fpictl_ioctl(fpictl_ioctl_sys, (void *)fpi))) {
        if (err == -1)
            fprintf(stderr, "ioctl command return error %d!\n", errno);
    }
    return err;
}

static void bcm_fpictl_print_flow(fpictl_data_t *fpi)
{
    int is_ipv6 = 0, dump_size, i;
    fpi_l2_key_t *l2_key;
    fpi_l3l4_key_t *l3l4_key = NULL;

    fprintf(stdout, "Flow: Handle#0x%x\n", (uint32_t)fpi->handle);
    fprintf(stdout, "\tKey info:\tMode: %s (%d)\n",
            flow_mode_name[fpi->flow.key.mode], fpi->flow.key.mode);
    if (fpi->flow.key.use_outer_tunnel_handle)
        fprintf(stdout, "\t\tuse_outer_tunnel_handle is set, "
                        "outer_tunnel_handle is 0x%08x\n",
                (uint32_t)fpi->flow.key.outer_tunnel_handle);

    /* key */
    switch (fpi->flow.key.mode) {
    case fpi_mode_l2:
        l2_key = &fpi->flow.key.l2_key;

        fprintf(stdout, "\t\tIngress Device %s\n",
                l2_key->ingress_device_name);
        fprintf(stdout, "\t\tSRC MAC %02x:%02x:%02x:%02x:%02x:%02x\n",
                l2_key->src_mac[0], l2_key->src_mac[1],
                l2_key->src_mac[2], l2_key->src_mac[3],
                l2_key->src_mac[4], l2_key->src_mac[5]);
        fprintf(stdout, "\t\tDST MAC %02x:%02x:%02x:%02x:%02x:%02x\n",
                l2_key->dst_mac[0], l2_key->dst_mac[1],
                l2_key->dst_mac[2], l2_key->dst_mac[3],
                l2_key->dst_mac[4], l2_key->dst_mac[5]);
        fprintf(stdout, "\t\tEthernet Type 0x%04x\n", l2_key->eth_type);
        fprintf(stdout, "\t\tNumber of Vtag %d\n", l2_key->vtag_num);
        fprintf(stdout, "\t\tPacket Priority %d\n", l2_key->packet_priority);
        break;
    case fpi_mode_l3l4:
        l3l4_key = &fpi->flow.key.l3l4_key;

        fprintf(stdout, "\t\tIngress Device %s\n",
                l3l4_key->ingress_device_name);
        fprintf(stdout, "\t\tNumber of Vtag %d\n", l3l4_key->vtag_num);

        if (l3l4_key->is_ipv6 != 0) {
            fprintf(stdout, "\t\tIP Version 6\n");
            fprintf(stdout, "\t\tSRC IP %04x:%04x:%04x:%04x:%04x:%04x:%04x:%04x\n",
                    (l3l4_key->src_ip[0] >> 16), (l3l4_key->src_ip[0] & 0xffff),
                    (l3l4_key->src_ip[1] >> 16), (l3l4_key->src_ip[1] & 0xffff),
                    (l3l4_key->src_ip[2] >> 16), (l3l4_key->src_ip[2] & 0xffff),
                    (l3l4_key->src_ip[3] >> 16), (l3l4_key->src_ip[3] & 0xffff));
            fprintf(stdout, "\t\tDST IP %04x:%04x:%04x:%04x:%04x:%04x:%04x:%04x\n",
                    (l3l4_key->dst_ip[0] >> 16), (l3l4_key->dst_ip[0] & 0xffff),
                    (l3l4_key->dst_ip[1] >> 16), (l3l4_key->dst_ip[1] & 0xffff),
                    (l3l4_key->dst_ip[2] >> 16), (l3l4_key->dst_ip[2] & 0xffff),
                    (l3l4_key->dst_ip[3] >> 16), (l3l4_key->dst_ip[3] & 0xffff));
            is_ipv6 = 1;
        } else {
            fprintf(stdout, "\t\tIP Version 4\n");
            fprintf(stdout, "\t\tSRC IP %d.%d.%d.%d\n",
                    ((l3l4_key->src_ip[0] >> 24) & 0xff),
                    ((l3l4_key->src_ip[0] >> 16) & 0xff),
                    ((l3l4_key->src_ip[0] >> 8) & 0xff),
                    (l3l4_key->src_ip[0] & 0xff));
            fprintf(stdout, "\t\tDST IP %d.%d.%d.%d\n",
                    ((l3l4_key->dst_ip[0] >> 24) & 0xff),
                    ((l3l4_key->dst_ip[0] >> 16) & 0xff),
                    ((l3l4_key->dst_ip[0] >> 8) & 0xff),
                    (l3l4_key->dst_ip[0] & 0xff));
        }

        fprintf(stdout, "\t\tL4 Proto %d\n", l3l4_key->l4_proto);
        if ((l3l4_key->esp_flow_type != ESP_DS) &&
            (l3l4_key->esp_flow_type != ESP_US_FWD)) {
            fprintf(stdout, "\t\tSRC Port %d\n", l3l4_key->src_port);
            fprintf(stdout, "\t\tDST Port %d\n", l3l4_key->dst_port);
        }

        fprintf(stdout, "\t\tESP SPI Mode %s (%d)\n",
                esp_flowtype_name[l3l4_key->esp_flow_type], l3l4_key->esp_flow_type);
        if ((l3l4_key->esp_flow_type == ESP_DS) ||
            (l3l4_key->esp_flow_type == ESP_US_FWD))
            fprintf(stdout, "\t\tESP SPI 0x%08x\n", l3l4_key->esp_spi);

        fprintf(stdout, "\t\tPacket Priority %d\n", l3l4_key->packet_priority);
        break;
    default:
        return;
    }

    /* context */
    fprintf(stdout, "\tContext info:\n");

    if (fpi->flow.context.parse_next_hdr)
        fprintf(stdout, "\t\tParse next header enabled (Used in outer "
                        "tunnel flow.)\n");

    if (fpi->flow.context.drop) {
        fprintf(stdout, "\t\tDrop is enabled.\n");

        if (fpi->flow.context.vtag_check != 0)
            fprintf(stdout, "\t\tVLAN Tag Check is enabled. VLAN Tag 0x%06x\n",
                    fpi->flow.context.vtag_value);
        else
            fprintf(stdout, "\t\tVLAN Tag Check is disabled.\n");

        return;
    }

    fprintf(stdout, "\t\tEgress Device %s\n",
            fpi->flow.context.egress_device_name);

    if (fpi->wl_info.wl_dst_type != FPI_WL_DST_TYPE_INVALID) {
        fprintf(stdout, "\t\t\tWLAN Interface User Priority %d\n",
                fpi->flow.context.wl_user_priority);
        fprintf(stdout, "\t\t\tGenerated Private Egress Info:\n");
        /* For WLAN types of egress interface */
        switch (fpi->wl_info.wl_dst_type) {
        case FPI_WL_DST_TYPE_WFD_NIC:
            fprintf(stdout, "\t\t\t\tWL DST Type WFD-NIC (%d)\n",
                    fpi->wl_info.wl_dst_type);
            fprintf(stdout, "\t\t\t\tWFD IDX %d\n", fpi->wl_info.radio_idx);
            fprintf(stdout, "\t\t\t\tWFD Key: Domain(%d), Endpoint(%d), "
                            "Incarnation(%d)\n",
                    fpi->wl_info.wfd_nic_key.domain,
                    fpi->wl_info.wfd_nic_key.endpoint,
                    fpi->wl_info.wfd_nic_key.incarnation);
            break;
        case FPI_WL_DST_TYPE_WFD_DHD:
            fprintf(stdout, "\t\t\t\tWL DST Type WFD-DHD (%d)\n",
                    fpi->wl_info.wl_dst_type);
            fprintf(stdout, "\t\t\t\tWFD IDX %d\n", fpi->wl_info.radio_idx);
            fprintf(stdout, "\t\t\t\tWFD Key: Flowring ID(%d), "
                            "Radio Index(%d)\n",
                    fpi->wl_info.flowring_id, fpi->wl_info.radio_idx);
            break;
        case FPI_WL_DST_TYPE_WDO_DIRECT:
            fprintf(stdout, "\t\t\t\tWL DST Type WDO-DIRECT (%d)\n",
                    fpi->wl_info.wl_dst_type);
            fprintf(stdout, "\t\t\t\tRadio Index %d, Flowring ID#%d\n",
                    fpi->wl_info.radio_idx, fpi->wl_info.flowring_id);
            break;
        }
    }

    if (fpi->flow.context.eth_mac_valid_en != 0) {
        fprintf(stdout, "\t\tETH MAC Validation is enabled.\n");
        fprintf(stdout, "\t\t\tSRC MAC %02x:%02x:%02x:%02x:%02x:%02x\n",
                fpi->flow.context.src_mac_valid[0], fpi->flow.context.src_mac_valid[1],
                fpi->flow.context.src_mac_valid[2], fpi->flow.context.src_mac_valid[3],
                fpi->flow.context.src_mac_valid[4], fpi->flow.context.src_mac_valid[5]);
        fprintf(stdout, "\t\t\tDST MAC %02x:%02x:%02x:%02x:%02x:%02x\n",
                fpi->flow.context.dst_mac_valid[0], fpi->flow.context.dst_mac_valid[1],
                fpi->flow.context.dst_mac_valid[2], fpi->flow.context.dst_mac_valid[3],
                fpi->flow.context.dst_mac_valid[4], fpi->flow.context.dst_mac_valid[5]);
    }

    if (fpi->flow.context.vtag_check != 0)
        fprintf(stdout, "\t\tVLAN Tag Check is enabled. VLAN Tag 0x%06x\n",
                fpi->flow.context.vtag_value);

    if (fpi->flow.context.ip_frag_en != 0)
        fprintf(stdout, "\t\tIP Fragmentation is enabled.\n");

    if (fpi->flow.context.vlan_8021q_remove != 0)
        fprintf(stdout, "\t\tVLAN 8021Q Header Remove is enabled.\n");

    if (fpi->flow.context.vlan_8021q_prepend != 0)
        fprintf(stdout, "\t\tVLAN 8021Q Header Prepend is enabled. "
                "Value 0x%08x\n", fpi->flow.context.vlan_8021q_hdr);

    if ((fpi->flow.key.mode == fpi_mode_l3l4) &&
        ((l3l4_key != NULL) && (l3l4_key->esp_flow_type != ESP_DS_UDP) &&
         (l3l4_key->esp_flow_type != ESP_DS) &&
         (fpi->flow.context.parse_next_hdr == 0))) {
        fprintf(stdout, "\t\tSRC MAC %02x:%02x:%02x:%02x:%02x:%02x\n",
                fpi->flow.context.src_mac[0], fpi->flow.context.src_mac[1],
                fpi->flow.context.src_mac[2], fpi->flow.context.src_mac[3],
                fpi->flow.context.src_mac[4], fpi->flow.context.src_mac[5]);
        fprintf(stdout, "\t\tDST MAC %02x:%02x:%02x:%02x:%02x:%02x\n",
                fpi->flow.context.dst_mac[0], fpi->flow.context.dst_mac[1],
                fpi->flow.context.dst_mac[2], fpi->flow.context.dst_mac[3],
                fpi->flow.context.dst_mac[4], fpi->flow.context.dst_mac[5]);
    }

    if (fpi->flow.context.napt_enable == 1)
        fprintf(stdout, "\t\tNAPT is enabled.\n");

    if ((fpi->flow.context.napt_enable == 1) ||
        ((l3l4_key != NULL) && ((l3l4_key->esp_flow_type == ESP_US_UDP) ||
                               (l3l4_key->esp_flow_type == ESP_US)))) {
        /* how do we know if the tunnel outer IP is IPv4 or IPv6 for ESP */
        if (is_ipv6 == 1) {
            fprintf(stdout, "\t\tSRC IP %04x:%04x:%04x:%04x:%04x:%04x:%04x:%04x\n",
                    (fpi->flow.context.src_ip[0] >> 16),
                    (fpi->flow.context.src_ip[0] & 0xffff),
                    (fpi->flow.context.src_ip[1] >> 16),
                    (fpi->flow.context.src_ip[1] & 0xffff),
                    (fpi->flow.context.src_ip[2] >> 16),
                    (fpi->flow.context.src_ip[2] & 0xffff),
                    (fpi->flow.context.src_ip[3] >> 16),
                    (fpi->flow.context.src_ip[3] & 0xffff));
            fprintf(stdout, "\t\tDST IP %04x:%04x:%04x:%04x:%04x:%04x:%04x:%04x\n",
                    (fpi->flow.context.dst_ip[0] >> 16),
                    (fpi->flow.context.dst_ip[0] & 0xffff),
                    (fpi->flow.context.dst_ip[1] >> 16),
                    (fpi->flow.context.dst_ip[1] & 0xffff),
                    (fpi->flow.context.dst_ip[2] >> 16),
                    (fpi->flow.context.dst_ip[2] & 0xffff),
                    (fpi->flow.context.dst_ip[3] >> 16),
                    (fpi->flow.context.dst_ip[3] & 0xffff));
        } else {
            fprintf(stdout, "\t\tSRC IP %d.%d.%d.%d\n",
                    ((fpi->flow.context.src_ip[0] >> 24) & 0xff),
                    ((fpi->flow.context.src_ip[0] >> 16) & 0xff),
                    ((fpi->flow.context.src_ip[0] >> 8) & 0xff),
                    (fpi->flow.context.src_ip[0] & 0xff));
            fprintf(stdout, "\t\tDST IP %d.%d.%d.%d\n",
                    ((fpi->flow.context.dst_ip[0] >> 24) & 0xff),
                    ((fpi->flow.context.dst_ip[0] >> 16) & 0xff),
                    ((fpi->flow.context.dst_ip[0] >> 8) & 0xff),
                    (fpi->flow.context.dst_ip[0] & 0xff));
        }
    }

    if ((fpi->flow.context.napt_enable == 1) ||
        ((l3l4_key != NULL) && (l3l4_key->esp_flow_type == ESP_US_UDP))) {
        fprintf(stdout, "\t\tSRC Port %d\n", fpi->flow.context.src_port);
        fprintf(stdout, "\t\tDST Port %d\n", fpi->flow.context.dst_port);
    }

    if ((l3l4_key != NULL) && ((l3l4_key->esp_flow_type == ESP_DS_UDP) ||
                               (l3l4_key->esp_flow_type == ESP_US_UDP) ||
                               (l3l4_key->esp_flow_type == ESP_US)))
        fprintf(stdout, "\t\tESP SPI 0x%08x\n", fpi->flow.context.esp_spi);

    if ((l3l4_key != NULL) && (l3l4_key->esp_flow_type != ESP_IGNORE))
        fprintf(stdout, "\t\tReferenced by %d IPsec tunnels with %d crypto flows\n",
                (uint32_t)fpi->ipsec_fwd[1], (uint32_t)fpi->ipsec_fwd[0]);

    if (fpi->flow.context.dscp_rewrite != 0)
        fprintf(stdout, "\t\tDSCP Rewrite is enabled with value = 0x%02x\n",
                fpi->flow.context.dscp);

    if (fpi->flow.context.gre.remove != 0) {
        fprintf(stdout, "\t\tGRE Header Remove is enabled for %s.\n",
                grehdr_mode_name[fpi->flow.context.gre.mode]);
        fprintf(stdout, "\t\t\tOuter L2 Header Remove size %d bytes.\n",
                fpi->flow.context.gre.outer_l2hdr_size);
    }

    if (fpi->flow.context.gre.prepend != 0) {
        fprintf(stdout, "\t\tGRE Header Prepend is enabled for %s.\n",
                grehdr_mode_name[fpi->flow.context.gre.mode]);

        fprintf(stdout, "\t\t\tOuter L2 Header Prepend size %d bytes.\n",
                fpi->flow.context.gre.outer_l2hdr_size);
        fprintf(stdout, "\t\t\tOuter L2 Header\n\t\t\t\t");
        for (i = 0; i < fpi->flow.context.gre.outer_l2hdr_size; i++) {
            fprintf(stdout, "%02x", fpi->flow.context.gre.outer_l2hdr[i]);
        }
        fprintf(stdout, "\n");

        if (fpi->flow.context.gre.mode == fpi_grehdr_mode_ipv6)
            dump_size = 40;
        else
            dump_size = 20;
        fprintf(stdout, "\t\t\tEncapsulating %s Header (%d bytes)\n\t\t\t\t",
                grehdr_mode_name[fpi->flow.context.gre.mode], dump_size);
        for (i = 0; i < dump_size; i++) {
            if (i == 20)
                fprintf(stdout, "\n\t\t\t\t");
            fprintf(stdout, "%02x", fpi->flow.context.gre.encap_ip_hdr[i]);
        }
        fprintf(stdout, "\n");
        fprintf(stdout, "\t\t\tGRE Header 0x%08x\n",
                fpi->flow.context.gre.gre_hdr);
    }

    if (fpi->flow.context.l2mesh.remove != 0)
        fprintf(stdout, "\t\tL2 Mesh Outer L2 Header Remove size %d bytes.\n",
                fpi->flow.context.l2mesh.l2hdr_size);

    if (fpi->flow.context.l2mesh.prepend != 0) {
        fprintf(stdout, "\t\tL2 Mesh Outer L2 Header Prepend size %d bytes.\n",
                fpi->flow.context.l2mesh.l2hdr_size);

        fprintf(stdout, "\t\t\tOuter L2 Header\n\t\t\t\t");
        for (i = 0; i < fpi->flow.context.l2mesh.l2hdr_size; i++) {
            fprintf(stdout, "%02x", fpi->flow.context.l2mesh.l2hdr[i]);
        }
        fprintf(stdout, "\n");
    }

    fprintf(stdout, "\t\tEgress Priority %d\n",
            fpi->flow.context.egress_priority);
    fprintf(stdout, "\t\tMax Ingress Packet Size %d\n",
            fpi->flow.context.max_ingress_packet_size);
    if (fpi->flow.context.ip_frag_en != 0)
        fprintf(stdout, "\t\tMax IP Packet Size %d for IP fragmentation\n",
                fpi->flow.context.max_ip_packet_size);
    if (fpi->flow.context.ignore_ip_df)
        fprintf(stdout, "\t\tignore DF bit for IP fragmentation\n");
}

int bcm_fpictl_dump_flow(fpi_flow_handle_t handle)
{
    fpictl_data_t fpidata;
    uint32_t pkt;
    uint64_t byte;
    int err;

    memset(&fpidata, 0, sizeof(fpidata));
    err = bcm_fpictl_get_flow(handle, &fpidata);
    if (err)
        return err;

    bcm_fpictl_print_flow(&fpidata);

    /* stat */
    err = bcm_fpictl_get_stat(handle, &pkt, &byte);
    if (!err)
        fprintf(stdout, "\tStats:\t\tPacket: %u, byte: %" PRIu64 "\n", pkt, byte);

    return err;
}

int bcm_fpictl_get_stat(fpi_flow_handle_t handle, uint32_t *pkt_cnt, uint64_t *byte_cnt)
{
    fpictl_data_t fpidata;
    int err = 0;

    memset(&fpidata, 0, sizeof(fpidata));
    fpidata.subsys = fpictl_subsys_stat;
    fpidata.op = fpictl_op_get;
    fpidata.handle = handle;

    if ((err = fpictl_ioctl(fpictl_ioctl_sys, (void *)&fpidata))) {
        if (err == -1)
            fprintf(stderr, "ioctl command return error %d!\n", errno);
    }

    *pkt_cnt = fpidata.stat.pkt;
    *byte_cnt = fpidata.stat.byte;
    return err;
}

int bcm_fpictl_dump_flowtbl(void)
{
    int err = 0, idx = -1, f_first = 1;
    fpictl_data_t fpidata;
    fpictl_data_t *fpi = &fpidata;

    do {
        memset(fpi, 0x0, sizeof(fpictl_data_t));
        fpi->subsys = fpictl_subsys_flow;
        fpi->op = fpictl_op_getnext;
        fpi->next_idx = idx;

        err = fpictl_ioctl(fpictl_ioctl_sys, (void *)&fpidata);
        if (err == -1)
        {
            fprintf(stderr, "ioctl command return error %d!\n", errno);
            return err;
        }

        if (fpi->next_idx == -1)
            break;

        err = fpi->rc;

        /* if reach here, means it has got a valid entry at the fpi->next_idx */
        if (f_first)
        {
            f_first = 0;
            fprintf(stdout, " key table:\n");
        }

        bcm_fpictl_print_flow(fpi);

        /* getnext automatically get the latest/updated stat too */
        fprintf(stdout, "\tStats:\t\tPacket: %u, byte: %" PRIu64 "\n",
                fpi->stat.pkt, fpi->stat.byte);

        idx = fpi->next_idx;
        fprintf(stdout, "\n");
    } while (err == 0);

    /* means no entry found */
    if (f_first)
        fprintf(stdout, "Flow table is empty.\n");

    return 0;
}

int bcm_fpictl_init_l2_flow(fpi_flow_t *flow_p, char *ingress_device_name,
        uint8_t *src_mac_p, uint8_t *dst_mac_p, uint16_t eth_type,
        uint8_t vtag_num, uint8_t packet_priority,
        uint8_t use_outer_tunnel_handle, uint32_t outer_tunnel_handle)
{
    if ((src_mac_p == NULL) || (dst_mac_p == NULL))
        return -EINVAL;

    memset(flow_p, 0x0, sizeof(fpi_flow_t));
    flow_p->key.mode = fpi_mode_l2;
    strncpy(flow_p->key.l2_key.ingress_device_name, ingress_device_name,
            IFNAMSIZ - 1);
    memcpy(flow_p->key.l2_key.src_mac, src_mac_p, ETH_ALEN);
    memcpy(flow_p->key.l2_key.dst_mac, dst_mac_p, ETH_ALEN);
    flow_p->key.l2_key.eth_type = eth_type;
    flow_p->key.l2_key.vtag_num = vtag_num;
    flow_p->key.l2_key.packet_priority = packet_priority;

    flow_p->key.use_outer_tunnel_handle = use_outer_tunnel_handle;
    flow_p->key.outer_tunnel_handle = outer_tunnel_handle;

    return 0;
}

int bcm_fpictl_init_l3l4_flow(fpi_flow_t *flow_p, char *ingress_device_name,
        uint8_t is_ipv6, uint32_t *src_ip_p, uint32_t *dst_ip_p,
        uint8_t l4_proto, uint16_t src_port, uint16_t dst_port,
        uint32_t esp_flow_type, uint32_t esp_spi,
        uint8_t vtag_num, uint8_t packet_priority,
        uint8_t use_outer_tunnel_handle, uint32_t outer_tunnel_handle)
{
    if ((src_ip_p == NULL) || (dst_ip_p == NULL))
        return -EINVAL;

    memset(flow_p, 0x0, sizeof(fpi_flow_t));
    flow_p->key.mode = fpi_mode_l3l4;
    strncpy(flow_p->key.l3l4_key.ingress_device_name, ingress_device_name,
            IFNAMSIZ - 1);
    flow_p->key.l3l4_key.is_ipv6 = is_ipv6;

    if (is_ipv6) {
        memcpy(flow_p->key.l3l4_key.src_ip, src_ip_p, 16);
        memcpy(flow_p->key.l3l4_key.dst_ip, dst_ip_p, 16);
    } else {
        memcpy(flow_p->key.l3l4_key.src_ip, src_ip_p, 4);
        memcpy(flow_p->key.l3l4_key.dst_ip, dst_ip_p, 4);
    }

    flow_p->key.use_outer_tunnel_handle = use_outer_tunnel_handle;
    flow_p->key.outer_tunnel_handle = outer_tunnel_handle;

    return 0;
}

int bcm_fpictl_set_flow_egress_info(fpi_flow_t *flow_p,
        char *egress_device_name, uint8_t egress_priority,
        uint8_t wl_user_priority, uint16_t max_ingress_packet_size)
{
    strncpy(flow_p->context.egress_device_name, egress_device_name,
            IFNAMSIZ - 1);
    flow_p->context.egress_priority = egress_priority;
    flow_p->context.wl_user_priority = wl_user_priority;
    flow_p->context.max_ingress_packet_size = max_ingress_packet_size;

    return 0;
}

int bcm_fpictl_set_flow_vlan_8021q_action(fpi_flow_t *flow_p,
        uint8_t do_prepend, uint32_t prepend_hdr_val, uint8_t do_remove)
{
    flow_p->context.vlan_8021q_prepend = do_prepend;
    flow_p->context.vlan_8021q_hdr = prepend_hdr_val;
    flow_p->context.vlan_8021q_remove = do_remove;

    return 0;
}

int bcm_fpictl_set_flow_vtag_check(fpi_flow_t *flow_p, uint8_t enable,
        uint16_t vtag_val)
{
    flow_p->context.vtag_check = enable;
    flow_p->context.vtag_value = vtag_val;

    return 0;
}

int bcm_fpictl_set_flow_eth_mac_valid(fpi_flow_t *flow_p, uint8_t enable,
        uint8_t *src_mac_p, uint8_t *dst_mac_p)
{
    if ((src_mac_p == NULL) || (dst_mac_p == NULL))
        return -EINVAL;

    flow_p->context.eth_mac_valid_en = enable;
    memcpy(flow_p->context.src_mac_valid, src_mac_p, ETH_ALEN);
    memcpy(flow_p->context.dst_mac_valid, dst_mac_p, ETH_ALEN);

    return 0;
}

int bcm_fpictl_set_flow_dscp_rewrite(fpi_flow_t *flow_p, uint8_t enable,
        uint8_t dscp_val)
{
    flow_p->context.dscp_rewrite = enable;
    flow_p->context.dscp = dscp_val;

    return 0;
}

int bcm_fpictl_set_flow_drop(fpi_flow_t *flow_p, uint8_t enable)
{
    flow_p->context.drop = enable;

    return 0;
}

int bcm_fpictl_set_flow_parse_next_hdr(fpi_flow_t *flow_p, uint8_t enable)
{
    flow_p->context.parse_next_hdr = enable;

    return 0;
}

int bcm_fpictl_set_flow_gre_prepend(fpi_flow_t *flow_p,
        fpi_grehdr_mode_t grehdr_mode, uint32_t gre_hdr_val,
        uint8_t *encap_ip_hdr_p, uint16_t outer_l2hdr_size,
        uint8_t *outer_l2hdr_p)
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

int bcm_fpictl_set_flow_gre_remove(fpi_flow_t *flow_p,
        fpi_grehdr_mode_t grehdr_mode, uint16_t outer_l2hdr_size)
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

int bcm_fpictl_set_flow_l2mesh_prepend(fpi_flow_t *flow_p, uint16_t l2hdr_size,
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

int bcm_fpictl_set_flow_l2mesh_remove(fpi_flow_t *flow_p, uint16_t l2hdr_size)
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

int bcm_fpictl_set_l3l4_flow_mac(fpi_flow_t *flow_p, uint8_t *src_mac_p,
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

int bcm_fpictl_set_l3l4_flow_napt(fpi_flow_t *flow_p, uint8_t enable,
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

int bcm_fpictl_set_l3l4_flow_ip_frag(fpi_flow_t *flow_p, uint8_t enable,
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

int bcm_fpictl_set_l3l4_flow_ipsec_esp_info(fpi_flow_t *flow_p,
        uint32_t esp_spi, uint32_t *src_ip_p, uint32_t *dst_ip_p,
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

int bcm_fpictl_add_ap_mac(uint8_t *mac)
{
    fpictl_data_t fpidata;
    int err = 0;

    fpidata.subsys = fpictl_subsys_apmac;
    fpidata.op = fpictl_op_add;
    memcpy(fpidata.flow.context.src_mac, mac, ETH_ALEN);

    if ((err = fpictl_ioctl(fpictl_ioctl_sys, (void *)&fpidata))) {
        if (err == -1)
            fprintf(stderr, "ioctl command return error %d!\n", errno);
    }
    return err;
}

int bcm_fpictl_delete_ap_mac(uint8_t *mac)
{
    fpictl_data_t fpidata;
    int err = 0;

    fpidata.subsys = fpictl_subsys_apmac;
    fpidata.op = fpictl_op_del_by_key;
    memcpy(fpidata.flow.context.src_mac, mac, ETH_ALEN);

    if ((err = fpictl_ioctl(fpictl_ioctl_sys, (void *)&fpidata))) {
        if (err == -1)
            fprintf(stderr, "ioctl command return error %d!\n", errno);
    }
    return err;
}

int bcm_fpictl_dump_ap_mac(void)
{
    int err = 0, idx = -1, f_first = 1;
    fpictl_data_t fpidata;
    fpictl_data_t *fpi = &fpidata;
    uint8_t *mac;

    do {
        memset(fpi, 0x0, sizeof(fpictl_data_t));
        fpi->subsys = fpictl_subsys_apmac;
        fpi->op = fpictl_op_getnext;
        fpi->next_idx = idx;

        err = fpictl_ioctl(fpictl_ioctl_sys, (void *)&fpidata);
        if (err == -1)
        {
            fprintf(stderr, "ioctl command return error %d!\n", errno);
            return err;
        }

        if (fpi->next_idx == -1)
            break;

        err = fpi->rc;

        /* if reach here, means it has got a valid entry at the fpi->next_idx */
        if (f_first)
        {
            f_first = 0;
            fprintf(stdout, "AP MAC table:\n");
        }

        mac = fpi->flow.context.src_mac;
        idx = fpi->next_idx;
        fprintf(stdout, "\tMAC[%d] = %02x:%02x:%02x:%02x:%02x:%02x\n",
                idx, mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    } while (err == 0);

    /* means no entry found */
    if (f_first)
        fprintf(stdout, "AP Mac table is empty.\n");

    return 0;
}

char *bcm_fpictl_err_message(int err)
{
    switch (err) {
    case 0:
        return "OK";
    case -ENOSPC:
        return "Out of resource";
    case -EEXIST:
        return "Duplicate entry";
    case -EKEYREJECTED:
        return "Collision occurs";
    case -EINVAL:
        return "Invalid parameters";
    case -ENOENT:
        return "Can't find the flow/tunnel/entry";
    case -EPERM:
        return "HW accelerator is not ready";
    }
    return "Unknown";
}

int bcm_fpictl_set_gre_mode(fpi_gre_mode_t mode)
{
    fpictl_data_t fpidata;
    int err = 0;

    fpidata.subsys = fpictl_subsys_gre_mode;
    fpidata.op = fpictl_op_set;
    fpidata.gre_mode = mode;

    if ((err = fpictl_ioctl(fpictl_ioctl_sys, (void *)&fpidata))) {
        if (err == -1)
            fprintf(stderr, "ioctl command return error %d!\n", errno);
    }
    return err;
}

int bcm_fpictl_set_l2lkp_on_etype(uint8_t enable, uint16_t etype)
{
    fpictl_data_t fpidata;
    int err = 0;

    fpidata.subsys = fpictl_subsys_l2lkp_on_etype;
    fpidata.op = fpictl_op_set;
    fpidata.enable = enable;
    fpidata.flow.key.l2_key.eth_type = etype;

    if ((err = fpictl_ioctl(fpictl_ioctl_sys, (void *)&fpidata))) {
        if (err == -1)
            fprintf(stderr, "ioctl command return error %d!\n", errno);
    }
    return err;
}

int bcm_fpictl_set_lkp_enable(uint8_t enable)
{
    fpictl_data_t fpidata;
    int err = 0;

    fpidata.subsys = fpictl_subsys_lkp_enable;
    fpidata.op = fpictl_op_set;
    fpidata.enable = enable;

    if ((err = fpictl_ioctl(fpictl_ioctl_sys, (void *)&fpidata))) {
        if (err == -1)
            fprintf(stderr, "ioctl command return error %d!\n", errno);
    }
    return err;
}

int bcm_fpictl_set_gbl_stat_clr_on_rd_enable(uint8_t enable)
{
    fpictl_data_t fpidata;
    int err = 0;

    fpidata.subsys = fpictl_subsys_gbl_stat_clr_on_rd_enable;
    fpidata.op = fpictl_op_set;
    fpidata.enable = enable;

    if ((err = fpictl_ioctl(fpictl_ioctl_sys, (void *)&fpidata))) {
        if (err == -1)
            fprintf(stderr, "ioctl command return error %d!\n", errno);
    }
    return err;
}

int bcm_fpictl_set_ip_frag_enable(uint8_t enable)
{
    fpictl_data_t fpidata;
    int err = 0;

    fpidata.subsys = fpictl_subsys_ip_frag_enable;
    fpidata.op = fpictl_op_set;
    fpidata.enable = enable;

    if ((err = fpictl_ioctl(fpictl_ioctl_sys, (void *)&fpidata))) {
        if (err == -1)
            fprintf(stderr, "ioctl command return error %d!\n", errno);
    }
    return err;
}

int bcm_fpictl_set_ip_reasm_enable(uint8_t enable)
{
    fpictl_data_t fpidata;
    int err = 0;

    fpidata.subsys = fpictl_subsys_ip_reasm_enable;
    fpidata.op = fpictl_op_set;
    fpidata.enable = enable;

    if ((err = fpictl_ioctl(fpictl_ioctl_sys, (void *)&fpidata))) {
        if (err == -1)
            fprintf(stderr, "ioctl command return error %d!\n", errno);
    }
    return err;
}

int bcm_fpictl_add_ipsec_tunnel(fpictl_data_t *fpi)
{
    int err = 0;

    if (fpi == NULL)
        return -1;

    fpi->subsys = fpictl_subsys_ipsec_tunnel;
    fpi->op = fpictl_op_add;

    if ((err = fpictl_ioctl(fpictl_ioctl_sys, (void *)fpi))) {
        if (err == -1)
            fprintf(stderr, "ioctl command return error %d!\n", errno);
    }
    return err;
}


int bcm_fpictl_delete_ipsec_tunnel(fpictl_data_t *fpi)
{
    int err = 0;

    if (fpi == NULL)
        return -1;

    fpi->subsys = fpictl_subsys_ipsec_tunnel;
    fpi->op = fpictl_op_del_by_key;

    if ((err = fpictl_ioctl(fpictl_ioctl_sys, (void *)fpi))) {
        if (err == -1)
            fprintf(stderr, "ioctl command return error %d!\n", errno);
    }
    return err;
}

int bcm_fpictl_delete_ipsec_tunnel_by_handle(uint32_t handle)
{
    fpictl_data_t fpidata;
    int err = 0;

    memset(&fpidata, 0, sizeof(fpidata));
    fpidata.subsys = fpictl_subsys_ipsec_tunnel;
    fpidata.op = fpictl_op_del_by_handle;
    fpidata.handle = (fpi_flow_handle_t)handle;

    if ((err = fpictl_ioctl(fpictl_ioctl_sys, (void *)&fpidata))) {
        if (err == -1)
            fprintf(stderr, "ioctl command return error %d!\n", errno);
    }

    if (fpidata.rc != 0) {
        fprintf(stderr, "failed to delete the ipsec tunnel. %s (rc=%d)!\n",
                bcm_fpictl_err_message(fpidata.rc), fpidata.rc);
        return fpidata.rc;
    }

    return err;
}

int bcm_fpictl_remap_ipsec_tunnel(fpictl_data_t *fpi)
{
    int err = 0;

    if (fpi == NULL)
        return -1;

    fpi->subsys = fpictl_subsys_ipsec_tunnel;
    fpi->op = fpictl_op_remap;

    if (fpi->ipsec_tun.is_us == 0) {
        fprintf(stderr, "ipsec tunnel remap only supported with us tunnels\n");
        return -1;
    }

    if ((err = fpictl_ioctl(fpictl_ioctl_sys, (void *)fpi))) {
        if (err == -1)
            fprintf(stderr, "ioctl command return error %d!\n", errno);
    }
    return err;
}


int bcm_fpictl_dump_ipsec_tunnel(void)
{
    int i, err = 0, idx = -1, f_first = 1;
    fpictl_data_t fpidata;
    fpictl_data_t *fpi = &fpidata;

    do {
        memset(fpi, 0x0, sizeof(fpictl_data_t));
        fpi->subsys = fpictl_subsys_ipsec_tunnel;
        fpi->op = fpictl_op_getnext;
        fpi->next_idx = idx;

        err = fpictl_ioctl(fpictl_ioctl_sys, (void *)&fpidata);
        if (err == -1)
        {
            fprintf(stderr, "ioctl command return error %d!\n", errno);
            return err;
        }

        if (fpi->next_idx == -1)
            break;

        err = fpi->rc;

        /* if reach here, means it has got a valid entry at the fpi->next_idx */
        if (f_first)
        {
            f_first = 0;
            fprintf(stdout, "IPsec tunnel table:\n");
        }

        fprintf(stdout, "Handle %2d device %s\n",
                (uint32_t)fpi->handle, fpi->ipsec_tun.tun_dev_name);
        fprintf(stdout, "\t\tESP SPI 0x%08x ", fpi->ipsec_tun.esp_spi);
        fprintf(stdout, "is_ipv6 %d is_us %d\n", fpi->ipsec_tun.is_ipv6,
                fpi->ipsec_tun.is_us);
        fprintf(stdout, "\t\tcrypto flows %d fwd flows %d handle: ",
                fpi->ipsec_flows.crypto, fpi->ipsec_flows.fwd);
        for (i = 0; i < fpi->ipsec_flows.fwd; i++)
            fprintf(stdout, "0x%x ", (uint32_t)fpi->ipsec_fwd[i]);
        fprintf(stdout, "\n");
        idx = fpi->next_idx;

    } while (err == 0);

    /* means no entry found */
    if (f_first)
        fprintf(stdout, "IPsec tunnel table is empty.\n");

    return 0;
}

int bcm_fpictl_dump_status(void)
{
    int err = 0;
    uint8_t def_prio = 0;
    fpictl_data_t fpidata;
    fpictl_data_t *fpi = &fpidata;

    fprintf(stdout, "FPI Various Status, Mode, and Version:\n");

    memset(fpi, 0x0, sizeof(fpictl_data_t));

    /* get version */
    fpi->subsys = fpictl_subsys_ver;
    fpi->op = fpictl_op_get;
    if ((err = fpictl_ioctl(fpictl_ioctl_sys, (void *)&fpidata))) {
        if (err == -1)
            fprintf(stderr, "ioctl command return error %d!\n", errno);
        return err;
    }
    fprintf(stdout, "\tVersion: %s\n", fpi->ver);

    err = bcm_fpictl_get_default_priority(&def_prio);
    if (err == 0)
        fprintf(stdout, "\tDefault Priority is %d\n", def_prio);

    /* Get lkp_enable */
    fpi->subsys = fpictl_subsys_lkp_enable;
    fpi->op = fpictl_op_get;
    if ((err = fpictl_ioctl(fpictl_ioctl_sys, (void *)&fpidata))) {
        if (err == -1)
            fprintf(stderr, "ioctl command return error %d!\n", errno);
        return err;
    }
    if (fpi->enable)
        fprintf(stdout, "\tHW Flow Lookup is enabled.\n");
    else
        fprintf(stdout, "\tHW Flow Lookup is disabled.\n");

    /* Get gbl_stat_clr_on_rd_enable */
    fpi->subsys = fpictl_subsys_gbl_stat_clr_on_rd_enable;
    fpi->op = fpictl_op_get;
    if ((err = fpictl_ioctl(fpictl_ioctl_sys, (void *)&fpidata))) {
        if (err == -1)
            fprintf(stderr, "ioctl command return error %d!\n", errno);
        return err;
    }
    if (fpi->enable)
        fprintf(stdout, "\tGlobal Stats Clear-on-Read is enabled.\n");
    else
        fprintf(stdout, "\tGlobal Stats Clear-on-Read is disabled.\n");

    /* Get ip_frag_enable */
    fpi->subsys = fpictl_subsys_ip_frag_enable;
    fpi->op = fpictl_op_get;
    if ((err = fpictl_ioctl(fpictl_ioctl_sys, (void *)&fpidata))) {
        if (err == -1)
            fprintf(stderr, "ioctl command return error %d!\n", errno);
        return err;
    }
    if (fpi->enable)
        fprintf(stdout, "\tHW IP Fragmentation is enabled.\n");
    else
        fprintf(stdout, "\tHW IP Fragmentation is disabled.\n");

    /* Get ip_reasm_enable */
    fpi->subsys = fpictl_subsys_ip_reasm_enable;
    fpi->op = fpictl_op_get;
    if ((err = fpictl_ioctl(fpictl_ioctl_sys, (void *)&fpidata))) {
        if (err == -1)
            fprintf(stderr, "ioctl command return error %d!\n", errno);
        return err;
    }
    if (fpi->enable)
        fprintf(stdout, "\tHW IP Reassembly is enabled.\n");
    else
        fprintf(stdout, "\tHW IP Reassembly is disabled.\n");

    /* Get L2Lkp on EtherType */
    fpi->subsys = fpictl_subsys_l2lkp_on_etype;
    fpi->op = fpictl_op_get;
    if ((err = fpictl_ioctl(fpictl_ioctl_sys, (void *)&fpidata))) {
        if (err == -1)
            fprintf(stderr, "ioctl command return error %d!\n", errno);
        return err;
    }
    if (fpi->enable)
        fprintf(stdout, "\tL2 Lookup on EtherType mode is enabled on "
                "EtherType = 0x%4x\n", fpi->flow.key.l2_key.eth_type);
    else
        fprintf(stdout, "\tL2 Lookup on EtherType mode is disabled.\n");

    /* Get GRE mode */
    memset(fpi, 0x0, sizeof(fpictl_data_t));
    fpi->subsys = fpictl_subsys_gre_mode;
    fpi->op = fpictl_op_get;
    if ((err = fpictl_ioctl(fpictl_ioctl_sys, (void *)&fpidata))) {
        if (err == -1)
            fprintf(stderr, "ioctl command return error %d!\n", errno);
        return err;
    }
    fprintf(stdout, "\tGRE Mode: %s\n\n", gre_flow_mode_name[fpi->gre_mode]);

    return 0;
}

int bcm_fpictl_dump_global_stat(void)
{
    fpictl_data_t fpidata;
    int err = 0;

    memset(&fpidata, 0, sizeof(fpidata));
    fpidata.subsys = fpictl_subsys_gbl_stat;
    fpidata.op = fpictl_op_get;

    if ((err = fpictl_ioctl(fpictl_ioctl_sys, (void *)&fpidata))) {
        if (err == -1)
            fprintf(stderr, "ioctl command return error %d!\n", errno);
    }

    fprintf(stdout, "FPI Global Stats:\n");
    fprintf(stdout, "\tFlow:\n");
    fprintf(stdout, "\t\tactive =\t%d\n", fpidata.gbl_stat.flow.active);
    fprintf(stdout, "\t\tactivates =\t%d\n", fpidata.gbl_stat.flow.activates);
    fprintf(stdout, "\t\tdeactivates =\t%d\n",
            fpidata.gbl_stat.flow.deactivates);
    fprintf(stdout, "\t\tfailures_activate =\t%d\n",
            fpidata.gbl_stat.flow.failures_activate);
    fprintf(stdout, "\t\tfailures_deactivate =\t%d\n\n",
            fpidata.gbl_stat.flow.failures_deactivate);

    fprintf(stdout, "\tIPSEC Tunnel:\n");
    fprintf(stdout, "\t\tactive =\t%d\n", fpidata.gbl_stat.ipsec_tun.active);
    fprintf(stdout, "\t\tactivates =\t%d\n", fpidata.gbl_stat.ipsec_tun.activates);
    fprintf(stdout, "\t\tdeactivates =\t%d\n",
            fpidata.gbl_stat.ipsec_tun.deactivates);
    fprintf(stdout, "\t\tfailures_activate =\t%d\n",
            fpidata.gbl_stat.ipsec_tun.failures_activate);
    fprintf(stdout, "\t\tfailures_deactivate =\t%d\n\n",
            fpidata.gbl_stat.ipsec_tun.failures_deactivate);

    fprintf(stdout, "\tIP Fragment:\n");
    fprintf(stdout, "\t\tPackets received =\t%d\n",
            fpidata.gbl_stat.ip_frag.packets_received);
    fprintf(stdout, "\t\tFragments transmitted =\t%d\n",
            fpidata.gbl_stat.ip_frag.fragments_transmitted);
    fprintf(stdout, "\t\tNo buffer drop =\t%d\n\n",
            fpidata.gbl_stat.ip_frag.no_buffer_drop);

    fprintf(stdout, "\tIP Reassembly:\n");
    fprintf(stdout, "\t\tFragments received =\t%d\n",
            fpidata.gbl_stat.ip_reasm.fragments_received);
    fprintf(stdout, "\t\tPackets Reassembled =\t%d\n",
            fpidata.gbl_stat.ip_reasm.packets_reassembled);
    fprintf(stdout, "\t\tToo many fragment trap =\t%d\n",
            fpidata.gbl_stat.ip_reasm.too_many_fragments_trap);
    fprintf(stdout, "\t\tPacket length too big trap =\t%d\n",
            fpidata.gbl_stat.ip_reasm.packet_length_too_big_trap);
    fprintf(stdout, "\t\tBuffer type mismatch trap =\t%d\n",
            fpidata.gbl_stat.ip_reasm.buffer_type_mismatch_trap);
    fprintf(stdout, "\t\tNo buffer trap =\t%d\n",
            fpidata.gbl_stat.ip_reasm.no_buffer_trap);
    fprintf(stdout, "\t\tNo available context trap =\t%d\n",
            fpidata.gbl_stat.ip_reasm.no_available_ctx_trap);
    fprintf(stdout, "\t\tFirst fragment flow miss trap =\t%d\n",
            fpidata.gbl_stat.ip_reasm.flow_miss_trap);
    fprintf(stdout, "\t\tTimeout trap =\t%d\n\n",
            fpidata.gbl_stat.ip_reasm.timeout_trap);

    fprintf(stdout, "\tError:\n");
    fprintf(stdout, "\t\tOut of resource =\t%d\n",
            fpidata.gbl_stat.err.outresrc);
    fprintf(stdout, "\t\tDuplicated =\t%d\n", fpidata.gbl_stat.err.dupl);
    fprintf(stdout, "\t\tRejected =\t%d\n", fpidata.gbl_stat.err.reject);
    fprintf(stdout, "\t\tInvalid  =\t%d\n", fpidata.gbl_stat.err.invalid);
    fprintf(stdout, "\t\tEntry not found =\t%d\n",
            fpidata.gbl_stat.err.notfound);
    fprintf(stdout, "\t\tWLAN client not found =\t%d\n",
            fpidata.gbl_stat.err.wlnotfound);
    fprintf(stdout, "\t\tMiscellaneous =\t%d\n\n", fpidata.gbl_stat.err.misc);

    return 0;
}

