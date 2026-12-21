/*
   Copyright (c) 2026 Broadcom Limited
   All Rights Reserved

    <:label-BRCM:2026:DUAL/GPL:standard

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
 * PTP 1588 hardware timestamping implementation for BCM968850 (impl3)
 *
 * Uses exclusively mac_dev_timesync_* API for all hardware interactions.
 * No direct knowledge of PM10/PM50, XLMAC registers, or pm_intr internals.
 */

#include <linux/if_vlan.h>
#include <linux/ip.h>
#include <net/ip6_checksum.h>
#include <linux/udp.h>
#include <linux/ktime.h>
#include <linux/ethtool.h>
#include "rdpa_api.h"
#include "ptp_1588.h"
#include "time_sync.h"
#include "mac_drv.h"

#define MAX_MAC_DEVS 12

//#define DEBUG

#ifdef DEBUG
#define DEBUG_ADJ
//#define DEBUG_NO_MAC_INTERRUPT

#define ptp1588_dbg_empty() printk("\n")
#define ptp1588_dbg(fmt, ...) \
    printk(KERN_ERR "ptp1588 DBG: %s:%d  "fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__)
#else
#define ptp1588_dbg_empty()
#define ptp1588_dbg(fmt, ...)
#endif

#define ptp1588_err(fmt, ...) \
    printk(KERN_ERR "ptp1588 ERR: "fmt, ##__VA_ARGS__)

int hwts_rx_en;
static int hwts_tx_en;

static inline uint64_t htonll(uint64_t x)
{
    if (htonl(1) == 1)
        return x;
    return ( ((uint64_t)htonl((uint32_t)(x & 0x00000000FFFFFFFFULL))) << 32 ) | (uint64_t)htonl((uint32_t)(x >> 32));
}

static DEFINE_SPINLOCK(ptplock_tx);
static LIST_HEAD(head_list);

static int handle_txstamp(mac_dev_t *mac_dev);

#ifndef DEBUG_NO_MAC_INTERRUPT
static struct tasklet_struct mac_tasklet[MAX_MAC_DEVS];
static mac_dev_t *registered_mac_devs[MAX_MAC_DEVS];
static int mac_has_intr[MAX_MAC_DEVS];
static int num_registered;
static int register_mac_intr(mac_dev_t *mac_dev);
#endif

static ktime_t tod_to_ktime(rdpa_system_tod_t *tod)
{
    uint64_t sec = (uint64_t)tod->sec_ms << 32 | tod->sec_ls;
    uint32_t nsec = tod->nsec;

    return ktime_set(sec, nsec);
}

static void update_ptp_packet_tod(struct ptphdr *ptp_header, rdpa_system_tod_t *tod)
{
    ptp_header->sync.originTimestamp.seconds_msb = htons(tod->sec_ms);
    ptp_header->sync.originTimestamp.seconds_lsb = htonl(tod->sec_ls);
    ptp_header->sync.originTimestamp.nanoseconds = htonl(tod->nsec);
}

static void update_ptp_packet_cf(struct ptphdr *ptp_header, uint64_t ts48)
{
    ts48 &= (1ULL << 48) - 1;
    ts48 = -ts48;
    ts48 <<= 16;

    ptp_header->correctionfield = htonll(ts48);
    ptp1588_dbg("correction field  after: 0x%016llx\n", ptp_header->correctionfield);
}

static unsigned sum_udpv4_pseudo_header(struct sk_buff *sk_b)
{
    struct iphdr * const iph = ip_hdr(sk_b);
    struct udphdr * const uh = udp_hdr(sk_b);
    unsigned sum = 0;

    sum += (iph->saddr >> 16) & 0xFFFF;
    sum += iph->saddr & 0xFFFF;
    sum += (iph->daddr >> 16) & 0xFFFF;
    sum += iph->daddr & 0xFFFF;
    sum += htons(IPPROTO_UDP);
    sum += uh->len;
    return sum;
}

static unsigned sum_udpv6(struct sk_buff *skb)
{
    struct ipv6hdr *ipv6h = ipv6_hdr(skb);
    struct udphdr *uh = udp_hdr(skb);
    unsigned udp_len = ntohs(ipv6h->payload_len);
    __wsum csum;

    uh->check = 0;
    csum = csum_partial((char*)uh, udp_len, 0);
    uh->check = csum_ipv6_magic(&ipv6h->saddr, &ipv6h->daddr, udp_len, ipv6h->nexthdr, csum);

    return 0;
}

static void update_udp_cksum(struct sk_buff *sk_b)
{
    struct udphdr * const uh = udp_hdr(sk_b);
    unsigned short *p_udp_packet = (unsigned short *)uh;
    int udp_len = htons(uh->len);
    unsigned sum = sum_udpv4_pseudo_header(sk_b);

    uh->check = 0;
    while (udp_len > 1) {
            sum += *p_udp_packet++;
            udp_len -= 2;
    }   

    if (udp_len > 0)
            sum += *p_udp_packet & htons(0xFF);

    sum = (sum & 0xFFFF) + (sum >> 16);
    sum = (sum & 0xFFFF) + (sum >> 16);
    sum = ~sum;
    uh->check = ((sum & 0xFFFF) == 0x0000) ? 0xFFFF : (unsigned short)sum;
}

static uint32_t calc_residence_time(uint32_t ts_pre, uint32_t ts_post)
{
    uint32_t ret;

    if (ts_post >= ts_pre)
        ret = ts_post - ts_pre;
    else
        ret = (uint32_t)((uint64_t)ts_post + ((uint64_t)1 << 32) - (uint64_t)ts_pre);

    return ret;
}

int is_pkt_ptp_1588(pNBuff_t pNBuff, rdpa_cpu_tx_info_t *info, char **ptp_offset)
{
    struct ptp_vlan_ethhdr *eh;
    int tags_length = 0;
    struct ptp_info *pi = (struct ptp_info *)&(info->ptp_info);
    struct sk_buff *skb = PNBUFF_2_SKBUFF(pNBuff);

    if (!IS_SKBUFF_PTR(pNBuff) || !hwts_tx_en || !(skb_shinfo(skb)->tx_flags & SKBTX_HW_TSTAMP))
        return 0;

    eh = (struct ptp_vlan_ethhdr *)skb->data;
    if (eh->h_vlan_proto == htons(ETH_P_8021AD))
        tags_length = 2 * VLAN_HLEN;

    if (eh->h_vlan_proto == htons(ETH_P_8021Q))
    {
        tags_length = VLAN_HLEN;
        if (eh->h_vlan_encapsulated_proto == htons(ETH_P_8021Q))
            tags_length = 2 * VLAN_HLEN;
    }

    if ((eh->h_vlan_proto == htons(ETH_P_IP)) ||
        (eh->h_vlan_encapsulated_proto == htons(ETH_P_IP)) ||
        (eh->h_vlan_second_encapsulated_proto == htons(ETH_P_IP)))
    {
        if (ip_hdr(skb)->protocol == IPPROTO_UDP)
        {
            struct udphdr * const uh = udp_hdr(skb);

            if (uh->dest == htons(PTP_1588_EVENT_PORT))
            {
                *ptp_offset = CAST_2_CHAR(uh) + sizeof(struct udphdr);
                pi->txtsoffset = PTP_IP4_TXTSOFFSET + tags_length;
                pi->checksumoffset = PTP_IP4_CSOFFSET + tags_length;
                pi->is_udp = 1;
                return 1;
            }
        }
    }
    else if ((eh->h_vlan_proto == htons(ETH_P_IPV6)) ||
            (eh->h_vlan_encapsulated_proto == htons(ETH_P_IPV6)) ||
            (eh->h_vlan_second_encapsulated_proto == htons(ETH_P_IPV6)))
    {
        if (ipv6_hdr(skb)->nexthdr == IPPROTO_UDP)
        {
            struct udphdr * const uh = udp_hdr(skb);

            if (uh->dest == htons(PTP_1588_EVENT_PORT))
            {
                *ptp_offset = CAST_2_CHAR(uh) + sizeof(struct udphdr);
                pi->txtsoffset = PTP_IP6_TXTSOFFSET + tags_length;
                pi->checksumoffset = PTP_IP6_CSOFFSET + tags_length;
                pi->is_udp = 1;
                return 1;
            }
        }
    }
    else if ((eh->h_vlan_proto == htons(ETH_P_1588)) ||
             (eh->h_vlan_encapsulated_proto == htons(ETH_P_1588)) ||
             (eh->h_vlan_second_encapsulated_proto == htons(ETH_P_1588)))
    {
        *ptp_offset = CAST_2_CHAR(eh) + ETH_HLEN + tags_length;
        pi->txtsoffset = PTP_L2_TXTSOFFSET + tags_length;
        pi->checksumoffset = 0;
        pi->is_udp = 0;
        return 1;
    }

    return 0;
}

static int prepare_stamp(struct sk_buff *sk_b, rdpa_system_tod_t *tod, int sequenceId, int mac_id, int mt)
{
    struct ptp_followup_update *pfu_elem;

    pfu_elem = kmalloc(sizeof(struct ptp_followup_update), GFP_KERNEL);
    if (!pfu_elem)
    {
        ptp1588_err("no available memory for new entry list\n");
        return BDMF_ERR_NOMEM;
    }

    memset(pfu_elem, 0, sizeof(struct ptp_followup_update));
    INIT_LIST_HEAD(&pfu_elem->list);
    pfu_elem->port = mac_id;
    pfu_elem->seq_id = ntohs(sequenceId);
    pfu_elem->ts = (uint32_t)(tod->ts48_nsec);
    pfu_elem->ktime = tod_to_ktime(tod);
    pfu_elem->skb = sk_b;

    spin_lock(&ptplock_tx);
    list_add_tail(&pfu_elem->list, &head_list);
    spin_unlock(&ptplock_tx);

    skb_shinfo(sk_b)->tx_flags |= SKBTX_IN_PROGRESS;

    return 0;
}

static inline void ptp_get_tod(rdpa_system_tod_t *tod)
{
    time_sync_get_tod(tod);
#ifdef DEBUG_ADJ
    tod->sec_ls += 1000000;
#endif
}

int ptp_1588_cpu_send_sysb(bdmf_sysb sysb, rdpa_cpu_tx_info_t *info, char *ptp_header, mac_dev_t *mac_dev)
{
    int rc = 0;
    struct ptphdr *ph = (struct ptphdr *)ptp_header;
    struct ptp_info *pi = (struct ptp_info *)&(info->ptp_info);
    struct sk_buff *sk_b = PNBUFF_2_SKBUFF(sysb);
    rdpa_system_tod_t tod;
    int mac_id = mac_dev->mac_id;

#ifndef DEBUG_NO_MAC_INTERRUPT
    register_mac_intr(mac_dev);
#endif

    ptp_get_tod(&tod);

    switch (ph->messageType)
    {
        default:
        {
            info->ptp_info = 0;
            return rdpa_cpu_send_sysb(sysb, info);
        }
        case (PTP_1588_SYNC):
        {
            pi->os_ts = ntohs(ph->flagField) & TWO_STEP ? 1 : 0;

            if (pi->os_ts)
            {
                pi->checksumoffset = 0;
                prepare_stamp(sk_b, &tod, ph->sequenceId, mac_id, ph->messageType);
            }
            else
            {
                update_ptp_packet_tod(ph, &tod);
                update_ptp_packet_cf(ph, tod.ts48_nsec);
            }
            break;
        }
        case PTP_1588_DELAY_REQ:
        case PTP_1588_PDELAY_REQ:
        {
            pi->os_ts = 1;
            pi->checksumoffset = 0;
            prepare_stamp(sk_b, &tod, ph->sequenceId, mac_id, ph->messageType);
            break;
        }
    }

    if (pi->is_udp)
    {
        if (sk_b->protocol == htons(ETH_P_IP))
            update_udp_cksum(sk_b);
        else
            sum_udpv6(sk_b);
    }

    rc = rdpa_cpu_send_raw((void *)sk_b->data, sk_b->len, info);
    if (rc)
    {
        ptp1588_err("error sending raw: skb 0x%px\n", sk_b);
        goto out;
    }

    if (pi->os_ts)
    {
#ifdef DEBUG_NO_MAC_INTERRUPT
        rc = handle_txstamp(mac_dev);
#else
        {
            int idx;
            for (idx = 0; idx < num_registered; idx++) {
                if (registered_mac_devs[idx] == mac_dev) {
                    if (!mac_has_intr[idx])
                        rc = handle_txstamp(mac_dev);
                    break;
                }
            }
        }
#endif
    }

out:
    if (rc || !pi->os_ts)
        nbuff_flushfree(sysb);

    return rc;
}

static ktime_t get_rx_tstamp(uint32_t skb_ts32)
{
    rdpa_system_tod_t tod;
    uint32_t residence_time;
    ktime_t ts;

    ptp_get_tod(&tod);
    residence_time = calc_residence_time(skb_ts32, (uint32_t)tod.ts48_nsec);
    ts = tod_to_ktime(&tod);
    return ts - residence_time;
}

int ptp_1588_cpu_rx(struct sk_buff *skb, uint32_t mac_ts32)
{
    struct skb_shared_hwtstamps *timestamp = skb_hwtstamps(skb);
    ktime_t ktime_ts = get_rx_tstamp(mac_ts32);

    memset(timestamp, 0, sizeof(struct skb_shared_hwtstamps));
    timestamp->hwtstamp = ktime_ts;

    return 0;
}

static void _hwtstamp(struct sk_buff *skb, ktime_t ktime)
{
    struct skb_shared_hwtstamps skb_hwts;

    memset(&skb_hwts, 0, sizeof(struct skb_shared_hwtstamps));
    skb_hwts.hwtstamp = ktime;
    skb_tstamp_tx(skb, &skb_hwts);
    dev_kfree_skb_any(skb);
}

static int handle_txfifo_single(int mac_id, uint16_t sequence_id, uint32_t ts32)
{
    struct ptp_followup_update *pfu_elem, *temp;
    int match = 0;

    spin_lock(&ptplock_tx);
    list_for_each_entry_safe(pfu_elem, temp, &head_list, list)
    {
        if (pfu_elem->port == mac_id)
        {
            if (pfu_elem->seq_id != sequence_id)
                continue;

            pfu_elem->ts = calc_residence_time(pfu_elem->ts, ts32);

            _hwtstamp(pfu_elem->skb, pfu_elem->ktime + pfu_elem->ts);
            list_del(&pfu_elem->list);
            kfree(pfu_elem);
            match = 1;
            break;
        }
    }
    spin_unlock(&ptplock_tx);

    if (!match)
        ptp1588_err("FATAL: no match for: ts_from_fifo(%u), seq-id=%u, ts32=0x%08x\n", mac_id, sequence_id, ts32);

    return !match;
}

static int handle_txstamp(mac_dev_t *mac_dev)
{
    mac_timesync_fifo_status_t fifo_status;
    int rc;
    int retries = 40;

    while (retries--)
    {
        rc = mac_dev_timesync_tx_info_get(mac_dev, &fifo_status);
        if (!rc)
            return handle_txfifo_single(mac_dev->mac_id,
                (uint16_t)fifo_status.seq_id,
                (uint32_t)fifo_status.timestamp);
    }

    ptp1588_err("get_next_fifo failed\n");
    return -1;
}

#ifndef DEBUG_NO_MAC_INTERRUPT
static void mac_tasklet_handler(unsigned long idx)
{
    mac_dev_t *mac_dev = registered_mac_devs[idx];
    mac_timesync_fifo_status_t fifo_status;

    if (!mac_dev)
        return;

    while (mac_dev_timesync_tx_info_get(mac_dev, &fifo_status) == 0)
    {
        handle_txfifo_single(mac_dev->mac_id,
            (uint16_t)fifo_status.seq_id,
            (uint32_t)fifo_status.timestamp);
    }

    mac_dev_timesync_interrupt_enable_set(mac_dev, 1);
}

static void ptp_mac_intr_cb(mac_dev_t *mac_dev, void *priv)
{
    int idx = (int)(unsigned long)priv;

    mac_dev_timesync_interrupt_enable_set(mac_dev, 0);
    tasklet_hi_schedule(&mac_tasklet[idx]);
}

static int register_mac_intr(mac_dev_t *mac_dev)
{
    int idx;

    for (idx = 0; idx < num_registered; idx++) {
        if (registered_mac_devs[idx] == mac_dev)
            return 0;
    }

    if (num_registered >= MAX_MAC_DEVS)
        return -ENOMEM;

    idx = num_registered;
    registered_mac_devs[idx] = mac_dev;
    mac_has_intr[idx] = 0;

    if (mac_dev_timesync_interrupt_register(mac_dev, ptp_mac_intr_cb,
        (void *)(unsigned long)idx) == 0 &&
        mac_dev_timesync_interrupt_enable_set(mac_dev, 1) == 0)
    {
        tasklet_init(&mac_tasklet[idx], mac_tasklet_handler, idx);
        mac_has_intr[idx] = 1;
    }

    num_registered++;
    return 0;
}
#endif

void ptp_1588_uninit(void)
{
#ifndef DEBUG_NO_MAC_INTERRUPT
    int i;

    for (i = 0; i < num_registered; i++)
    {
        if (registered_mac_devs[i])
        {
            if (mac_has_intr[i])
            {
                mac_dev_timesync_interrupt_enable_set(registered_mac_devs[i], 0);
                mac_dev_timesync_interrupt_unregister(registered_mac_devs[i]);
                tasklet_kill(&mac_tasklet[i]);
            }
            registered_mac_devs[i] = NULL;
            mac_has_intr[i] = 0;
        }
    }
    num_registered = 0;
#endif
}

int ptp_1588_init(void)
{
    return 0;
}

int ptp_ioctl_hwtstamp_set(struct net_device *dev, struct ifreq *ifr)
{
    struct hwtstamp_config config;

    if (copy_from_user(&config, ifr->ifr_data, sizeof(config)))
        return -EFAULT;

    if (config.flags)
        return -EINVAL;

    switch (config.tx_type)
    {
    case HWTSTAMP_TX_OFF:
        hwts_tx_en = false;
        break;
    case HWTSTAMP_TX_ON:
    case HWTSTAMP_TX_ONESTEP_SYNC:
        hwts_tx_en = true;
        break;
    default:
        return -ERANGE;
    }

    if (config.rx_filter != HWTSTAMP_FILTER_NONE)
    {
        hwts_rx_en = true;
        config.rx_filter = HWTSTAMP_FILTER_ALL;
    }
    else
    {
        hwts_rx_en = false;
    }

    return copy_to_user(ifr->ifr_data, &config, sizeof(config)) ?
        -EFAULT : 0;
}

int ptp_ioctl_hwtstamp_get(struct net_device *dev, struct ifreq *ifr)
{
    struct hwtstamp_config config;

    config.flags = 0;
    config.tx_type = hwts_tx_en ? HWTSTAMP_TX_ONESTEP_SYNC : HWTSTAMP_TX_OFF;
    config.rx_filter = (hwts_rx_en ? HWTSTAMP_FILTER_ALL : HWTSTAMP_FILTER_NONE);

    return copy_to_user(ifr->ifr_data, &config, sizeof(config)) ?
        -EFAULT : 0;
}

int ptp_1588_get_ts_info(struct net_device *net, struct ptp_ethtool_ts_info *info)
{
    info->phc_index = -1;
    info->so_timestamping =
        SOF_TIMESTAMPING_TX_HARDWARE |
        SOF_TIMESTAMPING_RX_HARDWARE |
        SOF_TIMESTAMPING_RAW_HARDWARE;
    info->tx_types =
        (1 << HWTSTAMP_TX_ONESTEP_SYNC) |
        (1 << HWTSTAMP_TX_ON) |
        (1 << HWTSTAMP_TX_OFF);
    info->rx_filters =
        (1 << HWTSTAMP_FILTER_NONE) |
        (1 << HWTSTAMP_FILTER_ALL);

    return 0;
}
