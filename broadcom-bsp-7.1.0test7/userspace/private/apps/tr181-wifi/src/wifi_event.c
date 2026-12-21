/***********************************************************************
 *
 *
<:copyright-BRCM:2026:proprietary:standard

   Copyright (c) 2026 Broadcom
   All Rights Reserved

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
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>

#include <amxc/amxc_macros.h>

#include "wifi_main.h"
#include "wifi_event.h"
#include "manager.h"
#include "debug.h"
#include <amxutils/amx_utils.h>

#include <bcmevent.h>
#include <security_ipc.h>

#define WIFI_EVENT_PKT_SIZE 4096
#define IFNAME_LEN (16)
#define MACSTR_LEN (18)

static int s_sockfd = -1;

static char const _hex_chars[16] = {
    '0', '1', '2', '3', '4',
    '5', '6', '7', '8', '9',
    'A', 'B', 'C', 'D', 'E', 'F'
};

static char *BINMAC_STR_CONVERT(char *data, char *str_mac, uint32_t len)
{
    int i = 0, pos = 0;

    if (NULL == data || NULL == str_mac || len < MACSTR_LEN) {
        return str_mac;
    }

    memset(str_mac, 0, len);
    for (i = 0; i < 6; i++) {
        uint8_t const byte = (uint8_t)data[i];
        str_mac[pos++] = _hex_chars[(byte & 0xF0) >> 4];
        str_mac[pos++] = _hex_chars[(byte & 0x0F) >> 0];
        if (i < 5) {
            str_mac[pos++] = ':';
        } else {
            str_mac[pos++] = '\0';
        }
    }
    return str_mac;
}

static int handle_association_event(bcm_event_t *dpkt, uint32_t event_type)
{
    bool is_associated = false;
    char str_ifname[IFNAME_LEN] = {0};
    char str_mac[MACSTR_LEN] = {0};
    uint32_t auth_type = 0;
    amxd_status_t status = amxd_status_ok;
    const char* mode = NULL;
    int rc = -1;

    when_null(dpkt, exit);

    if (event_type == WLC_E_ASSOC_IND || event_type == WLC_E_REASSOC_IND) {
        is_associated = true;
    } else if (event_type == WLC_E_DISASSOC || event_type == WLC_E_DISASSOC_IND) {
        is_associated = false;
    }

    dpkt->event.ifname[BCM_MSG_IFNAME_MAX-1] = '\0';
    snprintf(str_ifname, sizeof(str_ifname), "%s", dpkt->event.ifname);
    BINMAC_STR_CONVERT((char *)&dpkt->event.addr, str_mac, sizeof(str_mac));
    if (str_mac[0] == '\0') {
        SAH_TRACEZ_ERROR(ME, "Failed to convert client MAC");
        goto exit;
    }
    auth_type = ntohl(dpkt->event.auth_type);
    SAH_TRACEZ_INFO(ME, "Client %s is %s in %s", str_mac,
                    is_associated ? "associated" : "disassociated",
                    str_ifname);

    mode = manager_get_mode_based_on_ifname(str_ifname);
    when_true_trace(string_is_empty(mode), exit, ERROR, "Failed to get mode based on ifname: %s", str_ifname);
    SAH_TRACEZ_INFO(ME, "Mode based on ifname %s is [%s]", str_ifname, mode);
    if (strcmp(mode, "ap") == 0 || strcmp(mode, "apsta") == 0) {
        if (is_associated) {
            status = manager_add_associated_device_instance(str_ifname, str_mac, auth_type);
        } else {
            status = manager_delete_associated_device_instance(str_ifname, str_mac);
        }
    }

    rc = status == amxd_status_ok ? 0 : -1;

exit:
    return rc;
}

static void handle_wifi_event(int fd, UNUSED void *priv)
{
    uint32_t pkt_buf[(WIFI_EVENT_PKT_SIZE + 3) / 4] = {0};
    char *pkt = (char *)pkt_buf;
    struct sockaddr_in from;
    socklen_t sock_len = sizeof(struct sockaddr_in);
    int buflen = 0;
    bcm_event_t *dpkt = NULL;
    uint32_t event_type;

    buflen = recvfrom(fd, pkt, WIFI_EVENT_PKT_SIZE - 1, 0, (struct sockaddr *)&from, (socklen_t *)&sock_len);
    when_true_trace(buflen < 0, exit, ERROR, "Failed to receive packet");
    pkt[buflen] = '\0';

    when_false_trace((uint32_t)buflen >= (IFNAME_LEN + sizeof(bcm_event_t)), exit, ERROR, "Packet length is too short");

    dpkt = (bcm_event_t *)(pkt + IFNAME_LEN);
    event_type = ntohl(dpkt->event.event_type);
    SAH_TRACEZ_INFO(ME, "Received wifi event type: %d", event_type);

    if (event_type == WLC_E_ASSOC_IND || event_type == WLC_E_REASSOC_IND
        || event_type == WLC_E_DISASSOC
        || event_type == WLC_E_DISASSOC_IND) {
        handle_association_event(dpkt, event_type);
    } else {
        /* Other event types specified in MEVENT are not handled (do nothing):
         *   - WLC_E_AUTH_IND, WLC_E_DEAUTH
         *   - WLC_E_IF, WLC_E_LINK
         */
    }

exit:
    return;
}

int wifi_event_init(void)
{
    struct sockaddr_in sockaddr;
    int reuse = 1;
    amxo_parser_t *parser = wifi_get_parser();
    int rc = -1;

    memset(&sockaddr, 0, sizeof(sockaddr));
    sockaddr.sin_family = AF_INET;
    sockaddr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    sockaddr.sin_port = htons(EAPD_WKSP_MEVENT_UDP_SPORT);

    s_sockfd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    when_true_trace(s_sockfd < 0, cleanup, ERROR, "Failed to create socket");

    int ret = setsockopt(s_sockfd, SOL_SOCKET, SO_REUSEADDR, (char *)&reuse, sizeof(reuse));
    when_true_trace(ret < 0, cleanup, ERROR, "Failed to set socket option");

    ret = bind(s_sockfd, (struct sockaddr *)&sockaddr, sizeof(sockaddr));
    when_true_trace(ret < 0, cleanup, ERROR, "Failed to bind socket");

    if (amxo_connection_add(parser, s_sockfd, handle_wifi_event, NULL, AMXO_CUSTOM, NULL) != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to add fd of wifi event socket to event loop");
        goto cleanup;
    }

    return 0;

cleanup:
    if (s_sockfd >= 0) {
        close(s_sockfd);
        s_sockfd = -1;
    }
    return rc;
}

int wifi_event_cleanup(void)
{
    if (s_sockfd >= 0) {
        amxo_parser_t *parser = wifi_get_parser();
        if (parser) {
            amxo_connection_remove(parser, s_sockfd);
        }
        close(s_sockfd);
        s_sockfd = -1;
    }

    return 0;
}