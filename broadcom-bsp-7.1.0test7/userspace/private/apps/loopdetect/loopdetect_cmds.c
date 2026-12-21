/*****************************************************************************
 *
 *  Copyright (c) 2025 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2025:proprietary:standard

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

/***************************************************************************
 * File Name  : loopdetect_cmds.c
 * Description: Linux command line utility that controls the Broadcom
 *              loop detect feature.
 ***************************************************************************/

#include "loopdetect.h"
#include <arpa/inet.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <net/ethernet.h>
#include <sys/socket.h>
#include <poll.h>
#include <linux/if_packet.h>
#include <linux/if_ether.h>
#include <stdio.h>
#include <fcntl.h>
#include <stdlib.h>
#include <ctype.h>
#include <time.h>
#include <pthread.h>
#include "cjson/cJSON.h"
#include "genutil_bcmstdlib_s.h"
#include "genutil_validate.h"

void Usage(void);

int  lpdtStartHandler(POPTION_INFO pOptions, int nNumOptions);

char g_PgmName[PGM_NAME_LEN] = {0};

/*** File Scoped Globals. ***/
COMMAND_INFO g_Cmds[] =
{
    {"active",         {"--if", "--vlan", "--pktcnt", "--action"}, lpdtStartHandler},
};

int loopdetect_transmit(char * ifname, int vlan_id, int pktcnt, int do_action);
void* loopdetect_receive(void* arg);
/*
 *------------------------------------------------------------------------------
 * Function Name: Usage
 * Description  : Displays the fc usage
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
void Usage(void)
{
    printf(
        "loopdetect Control Utility:\n\n"
        "::: Usage:\n\n"

        "       loopdetect active < --if <ifname> >\n"
        "                        [ --vlan <num>]\n"
        "                        [ --pktcnt <num>]\n"
        "                        [ --action <num>]\n"
    );

    return;
} /* Usage */

static int is_all_digits(const char *str) {
    if (str == NULL || *str == '\0') return 0;
    
    for (int i = 0; str[i] != '\0'; i++) {
        if (str[i] < '0' || str[i] > '9') {
            return 0;
        }
    }
    return 1;
}

static int is_valid_interface(const char *ifname) {
    int len = strlen(ifname);
    if (len < 3) return 0;
    
    return ((strncmp(ifname, "eth", 3) == 0 && is_all_digits(&ifname[3])) || 
        (strncmp(ifname, "wl", 2) == 0 && is_all_digits(&ifname[2])));
}

static int tc_rule_cleared(const char *ifname) {
    char command[128];
    FILE *fp;
    char buffer[256];
    size_t total_length = 0;
    
    snprintf(command, sizeof(command),
             "tc -s filter show dev %s ingress pri 8",
             ifname);
    
    fp = popen(command, "r");
    if (fp == NULL) {
        perror("popen");
        return 0;
    }
    
    while (fgets(buffer, sizeof(buffer), fp) != NULL) {
        total_length += strlen(buffer);
    }
    
    pclose(fp);
    
    return (total_length == 0);
}

static void check_loopdetect_rules(int start) {
    FILE *fp;
    char line[512];
    char ifname[64];
    int status;
    char command[256];

    fp = popen("ip link show", "r");
    if (fp == NULL) {
        perror("popen");
        return;
    }

    while (fgets(line, sizeof(line), fp) != NULL) {
        if (sscanf(line, "%*d: %63[^:]:", ifname)) {
            if (is_valid_interface(ifname)) {
                if (start) {
                    if (tc_rule_cleared(ifname)) {
                        printf("%s loopdetect rule is cleared, configure now\n", ifname);
                        snprintf(command, sizeof(command) - 1,
                             "tc filter add dev %s ingress pri 8 u32 match u16 0x88b5 0xffff at -2 action \
                                loopdetect action continue", ifname);
                        status = system(command);
                        if (status != 0) {
                            break;
                        }
                        snprintf(command, sizeof(command) - 1,
                             "tc filter add dev %s egress pri 9 u32 match u16 0x88b5 0xffff at -2 \
                                action loopdetect", ifname);
                        status = system(command);
                        if (status != 0) {
                            break;
                        }
                    }
                    snprintf(command, sizeof(command) - 1,
                             "tc filter add dev %s ingress pri 9 u32 match u16 0x88b5 0xffff at -2 \
                                action mirred ingress redirect dev dummy0", ifname);
                    status = system(command);
                    if (status != 0) {
                        break;
                    }
                } else {
                    snprintf(command, sizeof(command) - 1,
                             "tc -s filter del dev %s ingress pri 9", ifname);
                    status = system(command);
                    if (status != 0) {
                        break;
                    }
                }
            }
        }
    }

    pclose(fp);
}

/*
 *------------------------------------------------------------------------------
 * Function Name: lpdtStartHandler
 * Description  : Processes loop detect active command.
 * Returns      : 0 - success, non-0 - error
 *------------------------------------------------------------------------------
 */
int lpdtStartHandler(POPTION_INFO pOptions, int nNumOptions)
{
    int nRet = 0;
    int optNumOffset = nNumOptions;
    char * ifname = NULL;
    int vlan_id = -1, pktcnt = 1, do_action = 0;

    if (nNumOptions < 1)
    {
        fprintf(stderr, "%s: incorrect options specified\n", g_PgmName);
        return LOOP_DETECT_INVALID_OPTION;
    }
    
    while (optNumOffset)
    {
        if (!strcmp(pOptions->pOptName, "--if"))
        {
            if (pOptions->nNumParms != 1)
                return LOOP_DETECT_INVALID_OPTION;

            ifname = pOptions->pParms[0];
        }
        else if (!strcmp(pOptions->pOptName, "--vlan"))
        {
            if (pOptions->nNumParms != 1)
                return LOOP_DETECT_INVALID_OPTION;

            vlan_id = atoi(pOptions->pParms[0]);
        }
        else if (!strcmp(pOptions->pOptName, "--pktcnt"))
        {
            if (pOptions->nNumParms != 1)
                return LOOP_DETECT_INVALID_OPTION;

            pktcnt = atoi(pOptions->pParms[0]);
        }
        else if (!strcmp(pOptions->pOptName, "--action"))
        {
            if (pOptions->nNumParms != 1)
                return LOOP_DETECT_INVALID_OPTION;
            
            do_action = atoi(pOptions->pParms[0]);
        }
        else
        {
                fprintf(stderr, "%s: invalid option [%s]\n",
                         g_PgmName, pOptions->pOptName);
                return LOOP_DETECT_INVALID_OPTION;
        }
        optNumOffset--;
        pOptions++;
    }
    
    if (ifname != NULL) {
        check_loopdetect_rules(1);
        nRet = loopdetect_transmit(ifname, vlan_id, pktcnt, do_action);
        if (nRet)
            fprintf(stderr, "%s: failed to active loop detect at %s\n", g_PgmName, ifname);
    }

    return nRet;
}

#define ETHER_TYPE 0x88B5
#define INIT_FRAME_LEN 64
#define TL_SIZE 3

enum {
    TLV_TYPE_FRAME_TYPE,
    TLV_TYPE_VER,
    TLV_TYPE_RANDOM,
    TLV_TYPE_HOP_COUNT,
    TLV_TYPE_INTERFACE,
    TLV_TYPE_DIR,
    TLV_TYPE_VLAN,
    TLV_TYPE_DEVID,
    TLV_TYPE_EMPTY = 255
};


static unsigned char * parse_tlv(unsigned char *data, int len, int parse_type)
{
    unsigned int offset = 0;
    unsigned char *value = NULL, *parse_value = NULL;
    unsigned char type;
    unsigned short length;

    if (data == NULL) {
        fprintf(stderr, "error: data is NULL\n");
        return NULL;
    }

    while (offset + TL_SIZE <= (unsigned int) len) {
        type = *(unsigned char *)(data + offset);
        if (type == TLV_TYPE_EMPTY) {
            offset++;
            continue;
        }
        length = ntohs(*(unsigned short *)(data + offset + sizeof(type)));

        if ((length <= TL_SIZE) || (offset + length > (unsigned int) len) || (length == 0))
            break;

        value = data + offset + TL_SIZE;
        if (type == parse_type) {
            parse_value = value;
        }
        offset += length;
    }
    
   return parse_value;
}

static void parse_tlv_json(cJSON *jsonObj, unsigned char *data, int len)
{
    unsigned int offset = 0;
    unsigned char type, *value = NULL;
    unsigned short length;
    cJSON *jsonArray = cJSON_CreateArray();
    cJSON *jsonIfObj = NULL;
    
    while (offset + TL_SIZE <= (unsigned int) len) {
        type = *(unsigned char *)(data + offset);
        if (type == TLV_TYPE_EMPTY) {
            offset++;
            continue;
        }
        length = ntohs(*(unsigned short *)(data + offset + sizeof(type)));
        if ((length <= TL_SIZE) || (offset + length > (unsigned int) len)) {
            goto exit;
        }
        value = data + offset + TL_SIZE;
        switch (type)
        {
            case TLV_TYPE_HOP_COUNT:
                cJSON_AddNumberToObject(jsonObj, "hop", *(unsigned char *)value);
            break;
            case TLV_TYPE_DEVID:
                if (jsonIfObj != NULL)
                {
                    cJSON_AddItemToArray(jsonArray, jsonIfObj);
                    jsonIfObj = NULL;
                }
                jsonIfObj = cJSON_CreateObject();

                cJSON_AddStringToObject(jsonIfObj, "deviceId", (char *)value);
            break;
            case TLV_TYPE_DIR:
                if (*(value) == 0)
                    cJSON_AddStringToObject(jsonIfObj, "dir", "ingress");
                else
                    cJSON_AddStringToObject(jsonIfObj, "dir", "egress");
            break;
            case TLV_TYPE_VLAN:
                cJSON_AddNumberToObject(jsonIfObj, "vlan", *(unsigned short *)value);
            break;
            case TLV_TYPE_INTERFACE:
                cJSON_AddStringToObject(jsonIfObj, "interface", (char *)value);
            break;
        }
        offset += length;
    }

exit:
    if (jsonArray != NULL) {
        if (jsonIfObj != NULL) {
            cJSON_AddItemToArray(jsonArray, jsonIfObj);
        }
        cJSON_AddItemToObject(jsonObj, "loop path", jsonArray);
    }
    
   return;
}

static int append_tlv(unsigned char *ptr, unsigned char type, const void *val, unsigned short vlen)
{
    unsigned short tlv_len = TL_SIZE + vlen;  // type(unsigned short) + length(unsigned short) + value
    
    *((unsigned char *)ptr) = type;
    *((unsigned short *)(ptr + sizeof(type))) = htons(tlv_len);
    memcpy(ptr + TL_SIZE, val, vlen);

    return tlv_len;
}

void get_mac_address(const char *ifname, unsigned char *mac) {
    int fd;
    struct ifreq ifr;
    
    fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) {
        perror("socket");
        exit(EXIT_FAILURE);
    }
    
    strlcpy(ifr.ifr_name, ifname, IFNAMSIZ);
    if (ioctl(fd, SIOCGIFHWADDR, &ifr) < 0) {
        perror("ioctl");
        close(fd);
        exit(EXIT_FAILURE);
    }
    
    memcpy(mac, ifr.ifr_hwaddr.sa_data, 6);
    close(fd);
}


static int random_val;

void get_random_val(unsigned char *val, size_t length) {
    int fd = open("/dev/urandom", O_RDONLY);
    if (fd == -1) {
        perror("open /dev/urandom failed");
        return;
    }

    if ((unsigned int) read(fd, val, length) != length) {
        perror("read failed");
    }

    close(fd);
    return;
}

int loopdetect_transmit(char * ifname, int vlan_id, int pktcnt, int do_action) {
    int sockfd;
    struct sockaddr_ll sll;
    struct ifreq ifr;
    
    unsigned char frame[INIT_FRAME_LEN];
    struct ether_header *eth = (struct ether_header *)frame;
    unsigned char src_mac[6], dst_mac[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    int ret = 0, frame_size = 0, pkts = pktcnt, rcv_action = do_action;
    unsigned char detect_type = 0, version = 0, hop_count = 0;
    pthread_t tid;
    char cmd[128];
    
    /* creat sock fd */
    sockfd = socket(AF_PACKET, SOCK_RAW, htons(ETHER_TYPE));
    if (sockfd < 0) {
        perror("socket");
        exit(EXIT_FAILURE);
    }
    memset(&ifr, 0, sizeof(struct ifreq));
    strlcpy(ifr.ifr_name, ifname, IFNAMSIZ);
    if (ioctl(sockfd, SIOCGIFINDEX, &ifr) < 0) {
        perror("ioctl");
        goto exit;
    }

    /* configure sock address */
    memset(&sll, 0, sizeof(struct sockaddr_ll));
    sll.sll_family = AF_PACKET;
    sll.sll_protocol = htons(ETHER_TYPE);
    sll.sll_ifindex = ifr.ifr_ifindex;
    sll.sll_halen = ETH_ALEN;
    memcpy(sll.sll_addr, dst_mac, ETH_ALEN);
    
    if (vlan_id != -1) {
        sprintf(cmd, "tc filter add dev %s egress pri 8 protocol 0x88B5 flower action vlan push id %d continue", ifname, vlan_id);
        ret = system(cmd);
        if (ret == -1) {
            perror("vlan tc rule");
            goto exit;
        }
    }
    
    if (pthread_create(&tid, NULL, loopdetect_receive, &rcv_action) != 0) {
        perror("pthread_create");
        goto exit;
    }
    /* generate frame data */
    get_mac_address(ifname, src_mac);
    memcpy(eth->ether_dhost, dst_mac, ETH_ALEN);
    memcpy(eth->ether_shost, src_mac, ETH_ALEN);
    eth->ether_type = htons(ETHER_TYPE);
    frame_size = ETH_HLEN;

    get_random_val((unsigned char *)&random_val, sizeof(random_val));
    frame_size += append_tlv(frame + frame_size, TLV_TYPE_FRAME_TYPE, &detect_type, sizeof(detect_type));
    frame_size += append_tlv(frame + frame_size, TLV_TYPE_VER, &version, sizeof(version));
    frame_size += append_tlv(frame + frame_size, TLV_TYPE_RANDOM, &random_val, sizeof(random_val));
    frame_size += append_tlv(frame + frame_size, TLV_TYPE_HOP_COUNT, &hop_count, sizeof(hop_count));
    memset(frame + frame_size, TLV_TYPE_EMPTY, INIT_FRAME_LEN - frame_size);
    
    printf("loopdetect start at [%s], vlan [%d], pkt count [%d], action [%s]\n", ifname, vlan_id, pkts, do_action ? "yes":"no");

    while (pkts) {
        sleep(2);
        /* transmit frame */
        if (sendto(sockfd, frame, INIT_FRAME_LEN, 0, (struct sockaddr *)&sll, sizeof(sll)) < 0) {
            perror("sendto");
            break;
        }
        pkts --;
    }

    pthread_join(tid, NULL);
    if (vlan_id != -1) {
        sprintf(cmd, "tc filter del dev %s egress pri 8", ifname);
        ret = system(cmd);
        if (ret == -1) {
            perror("delete vlan tc rule");
        }
    }

exit:
    close(sockfd);
    printf("loopdetect complete\n");
    
    return ret;
}

#define SINGLE_VLAN_OFFSET 12
#define DOUBLE_VLAN_OFFSET 16
#define VLAN_SIZE 4
static int is_vlan_frame(const unsigned char *data) {
    uint16_t vlan = ntohs(*(uint16_t *)data);

    if ((vlan == 0x8100) || (vlan == 0x9100) || (vlan == 0x88A8))
    {
        return 1;
    }
    else
        return 0;
}

static int l2_frame_offset(const unsigned char *data) {
    if (is_vlan_frame(data+SINGLE_VLAN_OFFSET)) {
        if (is_vlan_frame(data + DOUBLE_VLAN_OFFSET)) {
            return DOUBLE_VLAN_OFFSET + VLAN_SIZE;
        }
        else
            return SINGLE_VLAN_OFFSET + VLAN_SIZE;
    } else {
        return ETH_HLEN;
    }
}


#define RX_BUFFER_LEN 2048
static unsigned char rx_buffer[RX_BUFFER_LEN];

int receive_buffer(int sockfd) {
    int rc = 0;

    memset(rx_buffer, 0, sizeof(rx_buffer));
    rc = recvfrom(sockfd, rx_buffer, sizeof(rx_buffer)-1, 0, NULL, NULL);
    if (rc <= 0) {
        return 0;
    }

    return rc;
}

void *loopdetect_receive(void* arg) {
    int sockfd;
    struct sockaddr_ll sll;
    struct ifreq ifr;
    unsigned char *parse_val = NULL;
    char *cjson_output = NULL;
    int num_bytes, l2_offset;
    struct pollfd pfd;
    cJSON *jsonObj = NULL;
    int rcv_action = *(int *)arg;
    struct ether_header *eth;

    sockfd = socket(AF_PACKET, SOCK_RAW, htons(ETHER_TYPE));
    if (sockfd < 0) {
        perror("socket");
        return NULL;
    }
    
    memset(&ifr, 0, sizeof(struct ifreq));
    strlcpy(ifr.ifr_name, "dummy0", IFNAMSIZ);
    if (ioctl(sockfd, SIOCGIFINDEX, &ifr) < 0) {
        perror("ioctl");
        close(sockfd);
        return NULL;
    }

    memset(&sll, 0, sizeof(struct sockaddr_ll));
    sll.sll_family = AF_PACKET;
    sll.sll_protocol = htons(ETHER_TYPE);
    sll.sll_ifindex = ifr.ifr_ifindex;

    if (bind(sockfd, (struct sockaddr*)&sll, sizeof(sll)) < 0) {
        perror("bind");
        close(sockfd);
        return NULL;
    }
    
    pfd.fd = sockfd;
    pfd.events = POLLIN;
    
    printf("listening for EtherType 0x%X on interface...\n", ETHER_TYPE);

    while (1) {
        int poll_rc = poll(&pfd, 1, 10000); /* 10s timeout */
        if (poll_rc < 0) {
            perror("poll");
            break;
        } else if (poll_rc == 0) {
            break; /* timeout */
        }

        num_bytes = receive_buffer(sockfd);
        if (num_bytes == 0) {
            break;
        }

        printf("received packet: %d bytes\n", num_bytes);
        l2_offset = l2_frame_offset(rx_buffer);
        if (num_bytes <= l2_offset) {
            printf("invalid l2 offset\n");
            continue;
        }
        parse_val = parse_tlv(rx_buffer+l2_offset, num_bytes-l2_offset, TLV_TYPE_RANDOM);
        if ((parse_val == NULL) || (*(int *)parse_val != random_val)) {
            printf("no valid random value found\n");
            continue;
        }

        jsonObj = cJSON_CreateObject();
        if (jsonObj == NULL) {
            printf("failed to create jsonObj!\n");
            break;
        }
        parse_tlv_json(jsonObj, rx_buffer+l2_offset, num_bytes-l2_offset);
        
        eth = (struct ether_header *)rx_buffer;
        printf("sender MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
               eth->ether_shost[0], eth->ether_shost[1], eth->ether_shost[2],
               eth->ether_shost[3], eth->ether_shost[4], eth->ether_shost[5]);

        cjson_output = cJSON_Print(jsonObj);  
        if (cjson_output != NULL) {
            printf("%s\n", cjson_output);
            cJSON_free(cjson_output);
        }
        cJSON_Delete(jsonObj);
        sleep(1);
        parse_val = parse_tlv(rx_buffer+l2_offset, num_bytes-l2_offset, TLV_TYPE_INTERFACE);
        if ((parse_val != NULL) && rcv_action) {
            char cmd[64];

            if (!genutil_validateIfname((char *)parse_val) || !is_valid_interface((char *)parse_val)) {
                printf("invalid or disallowed interface name in TLV: %s\n", parse_val ? (char *)parse_val : "NULL");
                continue;
            }

            /* Cross-check: Ensure the interface exists and its MAC matches the frame source MAC */
            memset(&ifr, 0, sizeof(ifr));
            strlcpy(ifr.ifr_name, (char *)parse_val, IFNAMSIZ);
            if (ioctl(sockfd, SIOCGIFHWADDR, &ifr) < 0 ||
                memcmp(ifr.ifr_hwaddr.sa_data, eth->ether_shost, ETH_ALEN) != 0) {
                printf("interface in TLV does not match frame source MAC\n");
                continue;
            }

            snprintf(cmd, sizeof(cmd), "ifconfig %s down", parse_val);
            if (system(cmd) == -1) {
                perror("ifconfig");
            }
        }
    }
    
    check_loopdetect_rules(0);
    close(sockfd);
    return NULL;
}
