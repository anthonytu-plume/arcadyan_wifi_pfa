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
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <net/if.h>

#include "wifi_util.h"

void wifi_util_do_system_action(const char* from, const char *cmd)
{
    (void)from;
    if (cmd && *cmd) {
        int ret = system(cmd);
        (void)ret;
    }
}

int wifi_util_is_device_found(const char *dev_name)
{
    if (!dev_name || !*dev_name) {
        return 0;
    }

    FILE *fs = fopen("/proc/net/dev", "r");
    if (!fs) {
        return 0;
    }

    char line[512];
    int count = 0;
    int found = 0;
    size_t dev_len = strlen(dev_name);

    while (fgets(line, sizeof(line), fs)) {
        if (count++ < 2) {
            continue;
        }

        char *colon = strchr(line, ':');
        if (!colon) {
            continue;
        }

        char *start = line;
        while (*start == ' ' || *start == '\t') {
            start++;
        }

        if (colon > start && (size_t)(colon - start) == dev_len &&
            strncmp(start, dev_name, dev_len) == 0) {
            found = 1;
            break;
        }
    }

    fclose(fs);
    return found;
}

bool wifi_util_is_interface_link_up(const char *ifname)
{
    if (!ifname || !*ifname) {
        return false;
    }

    int skfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (skfd < 0) {
        return false;
    }

    struct ifreq ifr;
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, ifname, sizeof(ifr.ifr_name) - 1);

    int is_up = 0;
    if (ioctl(skfd, SIOCGIFFLAGS, &ifr) >= 0) {
        is_up = ((ifr.ifr_flags & IFF_UP) && (ifr.ifr_flags & IFF_RUNNING)) ? 1 : 0;
    }

    close(skfd);
    return (is_up != 0);
}

void wifi_util_get_intf_stats_uint64(const char *dev_name,
                                     uint64_t *byte_rx, uint64_t *packet_rx,
                                     uint64_t *byte_multi_rx, uint64_t *packet_multi_rx,
                                     uint64_t *packet_uni_rx, uint64_t *packet_bcast_rx,
                                     uint64_t *err_rx, uint64_t *drop_rx,
                                     uint64_t *byte_tx, uint64_t *packet_tx,
                                     uint64_t *byte_multi_tx, uint64_t *packet_multi_tx,
                                     uint64_t *packet_uni_tx, uint64_t *packet_bcast_tx,
                                     uint64_t *err_tx, uint64_t *drop_tx)
{
    if (!byte_rx || !packet_rx || !byte_multi_rx || !packet_multi_rx ||
        !packet_uni_rx || !packet_bcast_rx || !err_rx || !drop_rx ||
        !byte_tx || !packet_tx || !byte_multi_tx || !packet_multi_tx ||
        !packet_uni_tx || !packet_bcast_tx || !err_tx || !drop_tx) {
        return;
    }

    *byte_rx = 0;
    *packet_rx = 0;
    *byte_multi_rx = 0;
    *packet_multi_rx = 0;
    *packet_uni_rx = 0;
    *packet_bcast_rx = 0;
    *err_rx = 0;
    *drop_rx = 0;
    *byte_tx = 0;
    *packet_tx = 0;
    *byte_multi_tx = 0;
    *packet_multi_tx = 0;
    *packet_uni_tx = 0;
    *packet_bcast_tx = 0;
    *err_tx = 0;
    *drop_tx = 0;

    if (!dev_name || !*dev_name) {
        return;
    }

    /* Try Broadcom /proc/net/dev_extstats first */
    FILE *fs = fopen("/proc/net/dev_extstats", "r");
    bool is_extstats = true;
    if (!fs) {
        fs = fopen("/proc/net/dev", "r");
        is_extstats = false;
        if (!fs) {
            return;
        }
    }

    char line[512];
    int count = 0;
    size_t dev_len = strlen(dev_name);

    while (fgets(line, sizeof(line), fs)) {
        if (count++ < 2) {
            continue;
        }

        char *colon = strchr(line, ':');
        if (!colon) {
            continue;
        }

        char *start = line;
        while (*start == ' ' || *start == '\t') {
            start++;
        }

        if (colon > start && (size_t)(colon - start) == dev_len &&
            strncmp(start, dev_name, dev_len) == 0) {
            if (is_extstats) {
                /* dev_extstats: dummy rxByte rxPacket rxErr rxDrop dummy dummy dummy rxPacketMulti
                 * txByte txPacket txErr txDrop dummy dummy dummy dummy txPacketMulti
                 * rxMultiByte txMultiByte rxPacketUni txPacketUni rxPacketBcast txPacketBcast dummy
                 */
                char dummy[32] = {0};
                char rx_b[32] = {0}, rx_p[32] = {0}, rx_e[32] = {0}, rx_d[32] = {0}, rx_pm[32] = {0};
                char tx_b[32] = {0}, tx_p[32] = {0}, tx_e[32] = {0}, tx_d[32] = {0}, tx_pm[32] = {0};
                char rx_mb[32] = {0}, tx_mb[32] = {0}, rx_pu[32] = {0}, tx_pu[32] = {0};
                char rx_pb[32] = {0}, tx_pb[32] = {0};

                int parsed = sscanf(colon + 1,
                    "%31s %31s %31s %31s %31s %31s %31s %31s "
                    "%31s %31s %31s %31s %31s %31s %31s %31s %31s "
                    "%31s %31s %31s %31s %31s %31s %31s",
                    rx_b, rx_p, rx_e, rx_d, dummy, dummy, dummy, rx_pm,
                    tx_b, tx_p, tx_e, tx_d, dummy, dummy, dummy, dummy, tx_pm,
                    rx_mb, tx_mb, rx_pu, tx_pu, rx_pb, tx_pb, dummy);

                if (parsed >= 12) {
                    *byte_rx = strtoull(rx_b, NULL, 10);
                    *packet_rx = strtoull(rx_p, NULL, 10);
                    *err_rx = strtoull(rx_e, NULL, 10);
                    *drop_rx = strtoull(rx_d, NULL, 10);
                    *packet_multi_rx = strtoull(rx_pm, NULL, 10);
                    *byte_tx = strtoull(tx_b, NULL, 10);
                    *packet_tx = strtoull(tx_p, NULL, 10);
                    *err_tx = strtoull(tx_e, NULL, 10);
                    *drop_tx = strtoull(tx_d, NULL, 10);
                    *packet_multi_tx = strtoull(tx_pm, NULL, 10);
                    *byte_multi_rx = strtoull(rx_mb, NULL, 10);
                    *byte_multi_tx = strtoull(tx_mb, NULL, 10);
                    *packet_uni_rx = strtoull(rx_pu, NULL, 10);
                    *packet_uni_tx = strtoull(tx_pu, NULL, 10);
                    *packet_bcast_rx = strtoull(rx_pb, NULL, 10);
                    *packet_bcast_tx = strtoull(tx_pb, NULL, 10);
                }
            } else {
                /* standard /proc/net/dev */
                unsigned long long rx_b = 0, rx_p = 0, rx_e = 0, rx_d = 0, rx_m = 0;
                unsigned long long tx_b = 0, tx_p = 0, tx_e = 0, tx_d = 0;
                unsigned long long dummy_ull = 0;

                int parsed = sscanf(colon + 1,
                    "%llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu",
                    &rx_b, &rx_p, &rx_e, &rx_d, &dummy_ull, &dummy_ull, &dummy_ull, &rx_m,
                    &tx_b, &tx_p, &tx_e, &tx_d);

                if (parsed >= 12) {
                    *byte_rx = rx_b;
                    *packet_rx = rx_p;
                    *err_rx = rx_e;
                    *drop_rx = rx_d;
                    *packet_multi_rx = rx_m;
                    *byte_tx = tx_b;
                    *packet_tx = tx_p;
                    *err_tx = tx_e;
                    *drop_tx = tx_d;
                }
            }
            break;
        }
    }

    fclose(fs);
}
