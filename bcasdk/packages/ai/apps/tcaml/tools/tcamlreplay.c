/*
* <:copyright-BRCM:2025:DUAL/GPL:standard
* 
*    Copyright (c) 2025 Broadcom 
*    All Rights Reserved
* 
* Unless you and Broadcom execute a separate written software license
* agreement governing use of this software, this software is licensed
* to you under the terms of the GNU General Public License version 2
* (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
* with the following added to such license:
* 
*    As a special exception, the copyright holders of this software give
*    you permission to link this software with independent modules, and
*    to copy and distribute the resulting executable under terms of your
*    choice, provided that you also meet, for each linked independent
*    module, the terms and conditions of the license of that module.
*    An independent module is a module which is not derived from this
*    software.  The special exception does not apply to any modifications
*    of the software.
* 
* Not withstanding the above, under no circumstances may you combine
* this software in any way with any other Broadcom software provided
* under a license other than the GPL, without Broadcom's express prior
* written consent.
* 
* :>
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pcap.h>
#include <arpa/inet.h>
#include <linux/ip.h>
#include <linux/tcp.h>
#include <linux/udp.h>
#include <getopt.h>
#include <linux/if_packet.h>
#include <linux/if_ether.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>
#include <time.h>
#include <net/if.h>
#include <netinet/in.h>

#define FORCE_IPOE_UNTAG

/* Support IPv4 for now */
#define IP_ADDR_LEN 4
#define MAC_ADDR_LEN 6

#define MIN_ARGS 14

int macstr2bin(const char *mac_str, unsigned char *mac_bin) {
    int values[MAC_ADDR_LEN];
    int i;

    if (sscanf(mac_str, "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx",
               &mac_bin[0], &mac_bin[1], &mac_bin[2],
               &mac_bin[3], &mac_bin[4], &mac_bin[5]) != MAC_ADDR_LEN)
    {
        return -1;
    }

    return 0;
}

static int send_packet(int sock, const u_char *packet, int size, struct sockaddr_ll *sa)
{
    if (sendto(sock, packet, size, 0, (struct sockaddr *)sa, sizeof(*sa)) < 0)
    {
        fprintf(stderr, "Failed to send packet\n");
        return -1;
    }
    return 0;
}

static int create_socket(const char *interface, struct sockaddr_ll *sa)
{
    struct ifreq ifr;
    int sock;

    sock = socket(AF_PACKET, SOCK_RAW, htons(ETH_P_ALL));
    if (sock == -1)
    {
        fprintf(stderr, "Failed to create socket for %s\n", interface);
        return -1;
    }

    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, interface, IFNAMSIZ - 1);
    if (ioctl(sock, SIOCGIFINDEX, &ifr) < 0)
    {
        fprintf(stderr, "Failed to retreive index for %s\n", interface);
        close(sock);
        return -1;
    }

    memset(sa, 0, sizeof(*sa));
    sa->sll_family = AF_PACKET;
    sa->sll_ifindex = ifr.ifr_ifindex;

    return sock;
}

static short ip_checksum(void *b, int len)
{
    uint16_t *buf = b;
    uint32_t sum;
    uint16_t result;

    for(sum = 0; len > 1; len -=2)
        sum += *buf++;
    if (len == 1)
        sum += *(uint8_t *)buf;
    while (sum >> 16)
        sum = (sum & 0xFFFF) + (sum >> 16);
    result = ~sum;
    return result;
}

void compute_tcp_checksum(struct iphdr *ip, unsigned short *tcp)
{
    unsigned long sum = 0;
    unsigned short tcp_len = ntohs(ip->tot_len) - (ip->ihl<<2);
    struct tcphdr *tcph = (struct tcphdr*)(tcp);

    sum += (ip->saddr>>16) & 0xFFFF;
    sum += (ip->saddr) & 0xFFFF;
    sum += (ip->daddr>>16) & 0xFFFF;
    sum += (ip->daddr) & 0xFFFF;
    sum += htons(IPPROTO_TCP);
    sum += htons(tcp_len);

    tcph->check = 0;

    while (tcp_len > 1)
    {
        sum += *tcp++;
        tcp_len -= 2;
    }

    if (tcp_len > 0)
        sum += ((*tcp) & htons(0xFF00));

    while (sum>>16)
        sum = (sum & 0xffff) + (sum >> 16);

    tcph->check = ~sum;
}

static void reset_protocol_checksum(struct iphdr *ip, uint8_t *l4)
{
    if (ip->protocol == IPPROTO_TCP)
    {
        compute_tcp_checksum(ip, (uint16_t *)l4);
    }
    else if (ip->protocol == IPPROTO_UDP)
    {
        ((struct udphdr *)l4)->check = 0;
    }
}

static void modify_packets(const char *wan_iface, const char *lan_iface,
    const char *input_file, struct in_addr wan_ips[], int num_wan_ips,
    const struct in_addr *us_ip, const struct in_addr *ds_ip,
    const uint8_t *ds_mac, const uint8_t *us_mac, int l2_len, int tos)
{
    char errbuf[PCAP_ERRBUF_SIZE];
    pcap_t *handle = NULL;
    struct pcap_pkthdr header;
    u_char *packet = NULL;
    struct iphdr *ip_header = NULL;
    int wan_sock = 0, lan_sock = 0;
    struct sockaddr_ll wan_sa, lan_sa;
    struct timespec current_ts;
    int packet_match = 0;
    struct timespec delay;
    struct timespec last_ts = {0, 0};
    int us_cnt = 0, ds_cnt = 0, other_cnt = 0;
    int curr_cnt = 0, total_cnt = 0;
    double percentage = 0.0;
    struct timespec absolute_send_time = {0, 0};
    struct timespec first_packet_ts = {0, 0};
    int is_first_packet = 1;
    
    handle = pcap_open_offline(input_file, errbuf);
    if (handle == NULL)
    {
        fprintf(stderr, "Could not open input file %s: %s\n", input_file, errbuf);
        return;
    }

    wan_sock = create_socket(wan_iface, &wan_sa);
    if (wan_sock == -1)
    {
        printf("Create socket for WAN fail!\n");
        goto exit;
    }
    lan_sock = create_socket(lan_iface, &lan_sa);
    if (lan_sock == -1)
    {
        printf("Create socket for LAN fail!\n");
        goto exit;
    }

    while ((packet = (u_char *)pcap_next(handle, &header)) != NULL){
        total_cnt++;
    }
    printf("Total pkt cnt = %d\n", total_cnt);
    pcap_close(handle);
    handle = NULL;

    handle = pcap_open_offline(input_file, errbuf);
    if (handle == NULL)
    {
        fprintf(stderr, "Could not open input file %s: %s\n", input_file, errbuf);
        goto exit;
    }

    while ((packet = (u_char *)pcap_next(handle, &header)) != NULL)
    {
        packet_match = 0;
        if (header.len >= l2_len)
        {
            ip_header = (struct iphdr *)(packet + l2_len);
            if (ip_header->version == 4)
            {
#if defined(FORCE_IPOE_UNTAG)
                int delta = 0;
                struct ethhdr tmp;

                delta = l2_len - ETH_HLEN; /* ETH_HLEN is 14 defined in if_ether.h*/
                if(delta){ 
                    /* may contain VLAN tag, PPPoE, PPP headers, strip them from the packet */
                    memcpy(&tmp, packet, sizeof(struct ethhdr));
                    header.len -= delta; /* update the header len */
                    packet += delta; /* move the packet pointer */
                    memcpy(packet, &tmp, sizeof(struct ethhdr)); /* move ethhdr to the new place */
                    ((struct ethhdr *)packet)->h_proto = htons(ETH_P_IP); /* update the ethtype */
                }     
#endif
                if (memcmp(&ip_header->daddr, &wan_ips[0].s_addr, IP_ADDR_LEN) == 0)
                {
                    /* DS packet */
                    memcpy(&ip_header->daddr, &ds_ip->s_addr, IP_ADDR_LEN);
                    memcpy((u_char *)packet, ds_mac, MAC_ADDR_LEN);
                    packet_match = 1;
                }
                else
                {
                    int i;
                    /* WORKAROUND:
                     * This loop is not really required. Only the first wan_ip is relevant.
                     * The loop is introduced to overcome recording the PCAP at the LAN 
                     * interface in which case the source IP is that of the LAN not the WAN.
                     */
                    for (i = 0; i < num_wan_ips; i++)
                    {
                        if (memcmp(&ip_header->saddr, &wan_ips[i].s_addr, IP_ADDR_LEN) == 0)
                        {
                            /* US packet */
                            memcpy(&ip_header->saddr, &us_ip->s_addr, IP_ADDR_LEN);
                            memcpy((u_char *)packet, us_mac, MAC_ADDR_LEN);
                            packet_match = 2;
                        }
                    }
                }
                if (tos < 256)
                    ip_header->tos = tos;
                ip_header->check = 0;
                ip_header->check = ip_checksum(ip_header, sizeof(*ip_header));
                reset_protocol_checksum(ip_header, (uint8_t *)ip_header + sizeof(*ip_header));
            }
        }

        current_ts.tv_sec = header.ts.tv_sec;
        current_ts.tv_nsec = header.ts.tv_usec * 1000;

        if (is_first_packet)
        {
            /* Initialize absolute timing baseline */
            clock_gettime(CLOCK_MONOTONIC, &absolute_send_time);
            first_packet_ts = current_ts;
            is_first_packet = 0;
        }
        else
        {
            /* Calculate absolute time this packet should be sent */
            long long offset_ns = 
                (long long)(current_ts.tv_sec - first_packet_ts.tv_sec) * 1000000000LL +
                (long long)(current_ts.tv_nsec - first_packet_ts.tv_nsec);
            
            struct timespec target_time;
            target_time.tv_sec = absolute_send_time.tv_sec + (offset_ns / 1000000000LL);
            target_time.tv_nsec = absolute_send_time.tv_nsec + (offset_ns % 1000000000LL);
            
            /* Normalize nanoseconds */
            if (target_time.tv_nsec >= 1000000000)
            {
                target_time.tv_sec++;
                target_time.tv_nsec -= 1000000000;
            }
            
            /* Sleep until absolute target time (eliminates cumulative drift!) */
            clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &target_time, NULL);
        }
        
        last_ts = current_ts;

        switch (packet_match)
        {
        case 1:
            send_packet(wan_sock, packet, header.len, &wan_sa);
            ds_cnt++;
            break;
        case 2:
            send_packet(lan_sock, packet, header.len, &lan_sa);
            us_cnt++;
            break;
        default:
            other_cnt++;
            break;
        }
        curr_cnt = ds_cnt + us_cnt + other_cnt;
        
        if (curr_cnt % 1000 == 0) {
            percentage = (double)curr_cnt/total_cnt;
            printf("\rProgress: %d/%d packets [%.1f%%]", curr_cnt, total_cnt, percentage * 100);
            fflush(stdout);
        }
    }/* while loop */
    
    /* Final progress update */
    percentage = (double)curr_cnt/total_cnt;
    printf("\rProgress: %d/%d packets [%.1f%%] - Complete\n", curr_cnt, total_cnt, percentage * 100);

    printf("\n==== Replay Summary ====\n");
    printf("Total pkt cnt: %d\n", total_cnt);
    printf("Valid pkt cnt: %d[%.2f%%], DS(%d)/US(%d)\n", ds_cnt+us_cnt, (double)(ds_cnt+us_cnt)/total_cnt*100, \
                                                       ds_cnt, us_cnt);
    printf("Other pkt cnt: %d[%.2f%%]\n", other_cnt, (double)other_cnt/total_cnt*100);

exit:
    if(!lan_sock) close(lan_sock);
    if(!wan_sock) close(wan_sock);
    if(!handle) pcap_close(handle);
}

static struct option long_options[] =
{
    {"help",       no_argument,       0,  'h' },
    {"itf1",       required_argument, 0,  'n' },
    {"itf2",       required_argument, 0,  'l' },
    {"in",         required_argument, 0,  'i' },
    {"wan-ip",     required_argument, 0,  'p' },
    {"us-ip",      required_argument, 0,  'u' },
    {"ds-ip",      required_argument, 0,  'd' },
    {"us-mac",     required_argument, 0,  'c' },
    {"ds-mac",     required_argument, 0,  'w' },
    {"num-vlans",  required_argument, 0,  'v' },
    {"tos",        required_argument, 0,  't' },
    {"pppoe",      no_argument,       0,  'e' },
    {0,            0,                 0,   0  }
};

static const char *option_descriptions[] = {
    "Show this help message and exit",
    "First interface, represents the WAN interface",
    "Second interface, represents the LAN interface",
    "input PCAP file",
    "PC IPv4 address",
    "US IPv4 address to replace source wan-ip in the packet",
    "DS IPv4 address to replace destination wan-ip in the packet",
    "MAC address to replace destination MAC in US packet",
    "MAC address to replace destination MAC in DS packet",
    "[Optional] Number of VLAN IDs in L2 in each packet",
    "[Optional] Change TOS to a new value",
    "[Optional] Packet is encapsulated in PPPoE",
};

static void print_help(const char *prog_name)
{
    printf("Usage: %s [options]\n", prog_name);
    printf("Options:\n");

    for (int i = 0; long_options[i].name != NULL; i++)
    {
        printf("  -%c, --%-10s %s\n", long_options[i].val, long_options[i].name,
            option_descriptions[i]);
    }
}

int main(int argc, char *argv[])
{
    int ret = -1;
    int c;
    const char *wan_iface;
    const char *lan_iface;
    const char *input_pcap;
    struct in_addr *wan_ips = NULL;
    int num_wan_ips = 0;
    struct in_addr us_ip;
    struct in_addr ds_ip;
    uint8_t ds_mac[MAC_ADDR_LEN];
    uint8_t us_mac[MAC_ADDR_LEN];
    int l2_len = 14;
    char *token;
    size_t idx;
    char *ips_str;
    size_t count;
    int tos = -1;

    printf("Parameters:\n");
    while (1)
    {
        int option_index = 0;

        c = getopt_long(argc, argv, "hnlipudcwvte", long_options, &option_index);
        if (c == -1)
            break;

        switch (c)
        {
        case 'n':
            wan_iface = strdup(optarg);
            printf(" WAN Interface: %s\n", wan_iface);
            break;
        case 'l':
            lan_iface = strdup(optarg);
            printf(" LAN Interface: %s\n", lan_iface);
            break;
        case 'i':
            input_pcap = strdup(optarg);
            printf(" Input PCAP: %s\n", input_pcap);
            break;
        case 'p':
            ips_str = strdup(optarg);
            count = 1;

            for (char *p = ips_str; *p; p++)
                if (*p == ',')
                    count++;

            wan_ips = malloc(count * sizeof(struct in_addr));
            if (!wan_ips)
            {
                free(ips_str);
                fprintf(stderr, "Failed to allocate memory\n");
                goto leave;
            }

            token = strtok(ips_str, ",");
            idx = 0;

            while (token)
            {
                if (inet_pton(AF_INET, token, &wan_ips[idx]) != 1)
                {
                    free(ips_str);
                    fprintf(stderr, "Invalid PC IP address format: %s\n", optarg);
                    goto leave;
                }
                printf("PC IP %zu: %s\n", idx + 1, token);
                idx++;
                token = strtok(NULL, ",");
            }
            num_wan_ips = idx;
            free(ips_str);
            break;
        case 'u':
            if (inet_pton(AF_INET, optarg, &us_ip) != 1)
            {
                fprintf(stderr, "Invalid US IP address format: %s\n", optarg);
                goto leave;
            }
            printf(" US IP: %s\n", optarg);
            break;
        case 'd':
            if (inet_pton(AF_INET, optarg, &ds_ip) != 1)
            {
                fprintf(stderr, "Invalid DS IP address format: %s\n", optarg);
                goto leave;
            }
            printf(" DS IP: %s\n", optarg);
            break;
        case 'c':
            if (macstr2bin(optarg, us_mac))
            {
                fprintf(stderr, "Invalid US MAC address format: %s\n", optarg);
                goto leave;
            }
            printf(" US MAC: %s\n", optarg);
            break;
        case 'w':
            if (macstr2bin(optarg, ds_mac))
            {
                fprintf(stderr, "Invalid DS MAC address format: %s\n", optarg);
                goto leave;
            }
            printf(" DS MAC: %s\n", optarg);
            break;
        case 'v':
            l2_len += 4 * atoi(optarg);
            printf(" Num VLANS: %s (l2 len %d)\n", optarg, l2_len);
            break;
        case 't':
            tos = strtol(optarg, NULL, 0);
            printf(" TOS: %s (tos %d)\n", optarg, tos);
            break;
        case 'e':
            l2_len += 8;
            printf(" PPPoE: (l2 len %d)\n", l2_len);
            break;
        case 'h':
            print_help(argv[0]);
            ret = 0;
            goto leave;
        default:
            printf("Invalid option\n");
            print_help(argv[0]);
            goto leave;
        }
    }

    if (optind < MIN_ARGS)
    {
        print_help(argv[0]);
        goto leave;
    }

    modify_packets(wan_iface, lan_iface, input_pcap, wan_ips, num_wan_ips, &us_ip, &ds_ip, ds_mac, us_mac, l2_len, tos);
    ret = 0;
leave:
    if (wan_ips)
        free(wan_ips);
    return ret;
}
