/***********************************************************************
 *
 *  Copyright (c) 2007  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2012:proprietary:standard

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
#include <unistd.h>
#include <string.h>
#include <asm/byteorder.h>
#include <errno.h>
#include <getopt.h>

#include "bcm/bcmswapitypes.h"
#include "ethswctl.h"
#include "ethctl_api.h"
#include "bcm/bcmswapistat.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define MAX_SWITCHES 2

int handle_new_format_commands(int argc, char *argv[]);
static int getifname_handler(int argc, cmd_t *cmd, char** argv);

void outputJumboStatus_USB(unsigned int regVal)
{
  // Test if port accepts or rejects jumbo frames.
  if ((regVal & ETHSWCTL_JUMBO_PORT_USB_MASK) != 0) {
    printf("  USB port accepts jumbo frames.\n");
  }
  else {
    printf("  USB port rejects jumbo frames.\n");
  }
}


void outputJumboStatus_GPON_SERDES(unsigned int regVal)
{
  // Test if port accepts or rejects jumbo frames.
  if ((regVal & ETHSWCTL_JUMBO_PORT_GPON_SERDES_MASK) != 0) {
    printf("  GPON_SERDES port accepts jumbo frames.\n");
  }
  else {
    printf("  GPON_SERDES port rejects jumbo frames.\n");
  }
}


void outputJumboStatus_GMII_2(unsigned int regVal)
{
  // Test if port accepts or rejects jumbo frames.
  if ((regVal & ETHSWCTL_JUMBO_PORT_GMII_2_MASK) != 0) {
    printf("  GMII_2 port accepts jumbo frames.\n");
  }
  else {
    printf("  GMII_2 port rejects jumbo frames.\n");
  }
}


void outputJumboStatus_GMII_1(unsigned int regVal)
{
  // Test if port accepts or rejects jumbo frames.
  if ((regVal & ETHSWCTL_JUMBO_PORT_GMII_1_MASK) != 0) {
    printf("  GMII_1 port accepts jumbo frames.\n");
  }
  else {
    printf("  GMII_1 port rejects jumbo frames.\n");
  }
}


void outputJumboStatus_GPHY_1(unsigned int regVal)
{
  // Test if port accepts or rejects jumbo frames.
  if ((regVal & ETHSWCTL_JUMBO_PORT_GPHY_1_MASK) != 0) {
    printf("  GPHY_1 port accepts jumbo frames.\n");
  }
  else {
    printf("  GPHY_1 port rejects jumbo frames.\n");
  }
}


void outputJumboStatus_GPHY_0(unsigned int regVal)
{
  // Test if port accepts or rejects jumbo frames.
  if ((regVal & ETHSWCTL_JUMBO_PORT_GPHY_0_MASK) != 0) {
    printf("  GPHY_0 port accepts jumbo frames.\n");
  }
  else {
    printf("  GPHY_0 port rejects jumbo frames.\n");
  }
}


void outputJumboStatus(int portNum, unsigned int regVal)  // bill
{
    // Switch on specified port.
    switch (portNum & ETHSWCTL_JUMBO_PORT_MASK_VAL) {
        case ETHSWCTL_JUMBO_PORT_ALL:
            printf("JUMBO_PORT_MASK:0x%08X\n", regVal);
            outputJumboStatus_GPHY_0(regVal);
            outputJumboStatus_GPHY_1(regVal);
            outputJumboStatus_GMII_1(regVal);
            outputJumboStatus_GMII_2(regVal);
            outputJumboStatus_GPON_SERDES(regVal);
            outputJumboStatus_USB(regVal);
            break;
        case ETHSWCTL_JUMBO_PORT_USB:
            outputJumboStatus_USB(regVal);
            break;
        case ETHSWCTL_JUMBO_PORT_GPON_SERDES:
            outputJumboStatus_GPON_SERDES(regVal);
            break;
        case ETHSWCTL_JUMBO_PORT_GMII_2:
            outputJumboStatus_GMII_2(regVal);
            break;
        case ETHSWCTL_JUMBO_PORT_GMII_1:
            outputJumboStatus_GMII_1(regVal);
            break;
        case ETHSWCTL_JUMBO_PORT_GPHY_1:
            outputJumboStatus_GPHY_1(regVal);
            break;
        case ETHSWCTL_JUMBO_PORT_GPHY_0:
            outputJumboStatus_GPHY_0(regVal);
            break;
    }
}

static const struct command commands[] = {
    { 0, "getifname", getifname_handler,
        ": Get the interface name for the given port\n"
            "  ethswctl getifname <unit> <port>\n"
            "      NOTE : if only one argument; unit is assumed 0"
    },
};

cmd_t *command_lookup(const char *cmd)
{
    unsigned int i;

    for (i = 0; i < sizeof(commands)/sizeof(commands[0]); i++) {
        if (!strcmp(cmd, commands[i].name))
            return (cmd_t *)&commands[i];
    }

    return NULL;
}

void command_help(const cmd_t *cmd)
{
    fprintf(stderr, "  %s %s\n\n", cmd->name, cmd->help);
}

void command_helpall(char *msg_cmd)
{
    unsigned int i, m = 0;
    char *s = "Usage: ethswctl <command> [arguments...]";
    char *saveptr = NULL;

    if (msg_cmd)
        for (i = 0; i < sizeof(commands)/sizeof(commands[0]); i++)
            if (strstr(commands[i].name, msg_cmd))
                m++;

    for (i = 0; i < sizeof(commands)/sizeof(commands[0]); i++)
    {
        if (!msg_cmd)
        {
            if (s)
                fprintf(stderr, "%s\n", s);
            s = 0;
            command_help(commands+i);
        }
        else
        {
            if (m == 0 || strstr(commands[i].name, msg_cmd))
            {
                char *buf = malloc(strlen(commands[i].help) + 8), *b;
                if (s)
                    fprintf(stderr, "%s\n", s);
                s = 0;
                strcpy(buf, commands[i].help);
                for (;;)
                {
                    b = strtok_r(buf, "\n", &saveptr);
                    if (buf)
                    {
                        free(buf);
                        buf = 0;
                    }
                    if (!b)
                        break;
                    if (strstr(b, "ethswctl"))
                    {
                        fprintf(stderr, "%s\n", b);
                        break;
                    }
                }
            }
        }
    }
    fprintf(stderr, "\n");
}

#define IFNAMESIZ 16
static int getifname_handler(int argc, cmd_t *cmd, char** argv)
{
    char ifname[IFNAMESIZ];
    int ret_val = 0, unit, port;
    char*  argv_port;
    char*  argv_unit =  NULL;

    if (*argv) {
        if (argc >= 4)  /* SYNTAX : ethswctl getifname unit port */
        {
            argv_unit = argv[2]; 
            argv_port = argv[3]; 
        }
        else if (argc >= 3) /* SYNTAX : ethswctl getifname port */
        {
            argv_port = argv[2]; 
        }
        else
        {
            command_help(cmd);
            return -1;
        }

        port = strtol(argv_port, NULL, 0);
        unit = (argv_unit == NULL) ? 0 : strtol(argv_unit, NULL, 0);
        if ((port < 0) || (unit < 0) || (unit > 1) ) {
            command_help(cmd);
            return -1;
        }
        ret_val = bcm_ifname_get(unit, port, ifname);
        if (ret_val == 0) {
            printf("The interface name for unit %d port %d is %s\n", unit, port, ifname);
        }
    } else {
        fprintf(stderr, "%s: argv is NULL for some reason\n", __FUNCTION__);
    }
    return ret_val;
}

int handle_new_format_commands(int argc, char *argv[])
{
    int ret_val = 0;
    cmd_t *cmd;

    cmd = command_lookup(argv[1]);
    if (cmd == NULL) {
        fprintf(stderr, "invalid command [%s]\n", argv[1]);
        command_helpall(argv[1]);
        return -1;
    }

    if (argc < cmd->nargs + 2) {
        fprintf(stderr, "incorrect number of arguments\n");
        command_help(cmd);
        return -1;
    }

    ret_val = cmd->func(argc, cmd, argv);

    return ret_val;
}

static int cmd_partial_match(char *cmd, const char *msg)
{
    static char *delimit = " \t";
    static char cbuf[64];
    char *msg_cmd = cbuf;
    char *saveptr = NULL;
    int ret = 0;

    strncpy(cbuf, msg, sizeof(cbuf)-1);
    msg_cmd = strtok_r(cbuf, delimit, &saveptr);
    msg_cmd = strtok_r(NULL, delimit, &saveptr);
    msg_cmd = strtok_r(NULL, delimit, &saveptr);
    if(strstr(msg_cmd, cmd) != NULL)
        ret = 1;

    return ret;
}

void print_usage(char *cmd)
{
    int i, m = 0, j;

    if (cmd) {
        for(i=0, m=0; i<MAX_NUM_COMMANDS; i++)
            if (cmd_partial_match(cmd, usage_msgs[i]))
                m++;
    }

    fprintf(stderr, "Usage:\n");
    for(i=0; i<MAX_NUM_COMMANDS; i++) {
        if (m == 0 || cmd_partial_match(cmd, usage_msgs[i])) {
            char *firstline = malloc(strlen(usage_msgs[i]) + 8);     // only print 1st line of cmd help msg
            j = strcspn(usage_msgs[i], "\n");
            strncpy(firstline, usage_msgs[i], j);
            firstline[j] = 0;
            fprintf(stderr, "%s\n", firstline);
            free(firstline);
        }
    }
    fprintf(stderr, "\n    Commands with -n <unit> -p <port> can also use -i <if_name> instead.\n\n");
    command_helpall(cmd);
}


static const char *command_lookup2(char *name)
{
    static char *delimit = " \t";
    static char cbuf[64];
    char *cmd = cbuf;
    char *saveptr = NULL;
    int i;

    for(i=0; i<MAX_NUM_COMMANDS; i++) {
        strncpy(cbuf, (char*)usage_msgs[i], sizeof(cbuf)-1);
        cmd = strtok_r(cbuf, delimit, &saveptr);
        cmd = strtok_r(NULL, delimit, &saveptr);
        cmd = strtok_r(NULL, delimit, &saveptr);
        if(strcmp(name, cmd) == 0) {
            return usage_msgs[i];
        }
    }
    return NULL;
}

/* This is a work around for GNU optional argument not working as -a Arg for short option */
static void get_opt_optarg(int argc, char *argv[], unsigned int *opt, unsigned int *param)
{
    if (optind < argc && optarg == NULL && argv[optind][0] != '-')
        optarg = argv[optind++];

    if (optarg != NULL)
    {
        (*opt)++; 
        *param = (unsigned int)(strtoul(optarg, NULL, 0));
    }
}

#if defined(HAS_SF2_CFP)
static int cfp_read(cfpArg_t *cfpArg)
{
    char buf[512] = {0};
    unsigned int i, buf_cnt = 0;
    uint32 v32;

    bcm_cfp_op(cfpArg);

    if (cfpArg->rc == CFP_RC_NON_EXISTING_INDEX)
        return -1;

    buf_cnt += snprintf(buf + buf_cnt, sizeof(buf) - buf_cnt, "  --index %d", cfpArg->index);
    for (i=0; i<sizeof(cfpArg->argFlag)*8; i++) {
        if ((cfpArg->argFlag & (1<<i)) == 0)
            continue;

        switch((1<<i)) {
            case CFP_ARG_SPMAP_M:
                buf_cnt += snprintf(buf + buf_cnt, sizeof(buf) - buf_cnt, " --spmap 0x%x", cfpArg->spmap); 
                break;
            case CFP_ARG_DA_M:
                buf_cnt += snprintf(buf + buf_cnt, sizeof(buf) - buf_cnt, " --da %012llx",  cfpArg->da);
                if (cfpArg->da_mask)
                    buf_cnt += snprintf(buf + buf_cnt, sizeof(buf) - buf_cnt, ",%012llx", cfpArg->da_mask);
                break;
            case CFP_ARG_SA_M:
                buf_cnt += snprintf(buf + buf_cnt, sizeof(buf) - buf_cnt, " --sa %012llx",  cfpArg->sa);
                if (cfpArg->sa_mask)
                    buf_cnt += snprintf(buf + buf_cnt, sizeof(buf) - buf_cnt, ",%012llx", cfpArg->sa_mask);
                break;
            case CFP_ARG_IP_PROTOCOL_M:
                buf_cnt += snprintf(buf + buf_cnt, sizeof(buf) - buf_cnt, " --ip_protocol 0x%04x",  cfpArg->ip_protocol);
                if (cfpArg->ip_protocol_mask)
                    buf_cnt += snprintf(buf + buf_cnt, sizeof(buf) - buf_cnt, ",0x%04x", cfpArg->ip_protocol_mask);
                break;

            case CFP_ARG_L2_FRAMING_M:
                buf_cnt += snprintf(buf + buf_cnt, sizeof(buf) - buf_cnt, " --l2 %d",  cfpArg->l2_framing);
                break;
            case CFP_ARG_L3_FRAMING_M:
                buf_cnt += snprintf(buf + buf_cnt, sizeof(buf) - buf_cnt, " --l3 %d",  cfpArg->l3_framing);
                break;
            case CFP_ARG_DSCP_M:
                buf_cnt += snprintf(buf + buf_cnt, sizeof(buf) - buf_cnt, " --dscp 0x%04x",  cfpArg->dscp);
                if (cfpArg->dscp_mask)
                    buf_cnt += snprintf(buf + buf_cnt, sizeof(buf) - buf_cnt, ",0x%04x", cfpArg->dscp_mask);
                break;
            /* CFP_ARG_PRIORITY_M: */

            /* CFP_ARG_INDEX_M: */
            case CFP_ARG_IPSA_M:
                v32 = htonl(cfpArg->ipsa);
                buf_cnt += snprintf(buf + buf_cnt, sizeof(buf) - buf_cnt, " --ipsa %s", inet_ntoa(*(struct in_addr *)&v32));
                if (cfpArg->ipsa_mask)
                {
                    v32 = htonl(cfpArg->ipsa_mask);
                    buf_cnt += snprintf(buf + buf_cnt, sizeof(buf) - buf_cnt, ",%s", inet_ntoa(*(struct in_addr *)&v32));
                }
                break;
            case CFP_ARG_IPDA_M:
                v32 = htonl(cfpArg->ipda);
                buf_cnt += snprintf(buf + buf_cnt, sizeof(buf) - buf_cnt, " --ipda %s", inet_ntoa(*(struct in_addr *)&v32));
                if (cfpArg->ipda_mask)
                {
                    v32 = htonl(cfpArg->ipda_mask);
                    buf_cnt += snprintf(buf + buf_cnt, sizeof(buf) - buf_cnt, ",%s", inet_ntoa(*(struct in_addr *)&v32));
                }
                break;
            case CFP_ARG_TCPUDP_SPORT_M:
                buf_cnt += snprintf(buf + buf_cnt, sizeof(buf) - buf_cnt, " --tcpudp_sport 0x%x", cfpArg->tcpudp_sport);
                if (cfpArg->tcpudp_sport_mask)
                    buf_cnt += snprintf(buf + buf_cnt, sizeof(buf) - buf_cnt, ",0x%x", cfpArg->tcpudp_sport_mask);
                break;

            case CFP_ARG_TCPUDP_DPORT_M:
                buf_cnt += snprintf(buf + buf_cnt, sizeof(buf) - buf_cnt, " --tcpudp_dport 0x%x", cfpArg->tcpudp_dport);
                if (cfpArg->tcpudp_dport_mask)
                    buf_cnt += snprintf(buf + buf_cnt, sizeof(buf) - buf_cnt, ",0x%x", cfpArg->tcpudp_dport_mask);
                break;
            case CFP_ARG_NEW_DSCP_IB_M:
                buf_cnt += snprintf(buf + buf_cnt, sizeof(buf) - buf_cnt, " --new_dscp_ib 0x%x", cfpArg->new_dscp_ib);
                break;
            case CFP_ARG_CHG_FPMAP_IB_M:
                buf_cnt += snprintf(buf + buf_cnt, sizeof(buf) - buf_cnt, " --chg_fpmap_ib %d", cfpArg->chg_fpmap_ib);
                break;
            case CFP_ARG_FPMAP_IB_M:
                buf_cnt += snprintf(buf + buf_cnt, sizeof(buf) - buf_cnt, " --fpmap_ib 0x%x", cfpArg->fpmap_ib);
                break;

            case CFP_ARG_SVLAN_TAG_M:
                buf_cnt += snprintf(buf + buf_cnt, sizeof(buf) - buf_cnt, " --svtag 0x%x", cfpArg->svtag);
                if (cfpArg->svtag_mask)
                    buf_cnt += snprintf(buf + buf_cnt, sizeof(buf) - buf_cnt, ",0x%x", cfpArg->svtag_mask);
                break;
            case CFP_ARG_CVLAN_TAG_M:
                buf_cnt += snprintf(buf + buf_cnt, sizeof(buf) - buf_cnt, " --svtag 0x%x", cfpArg->cvtag);
                if (cfpArg->cvtag_mask)
                    buf_cnt += snprintf(buf + buf_cnt, sizeof(buf) - buf_cnt, ",0x%x", cfpArg->cvtag_mask);
                break;
            case CFP_ARG_PPPOE_M:
                buf_cnt += snprintf(buf + buf_cnt, sizeof(buf) - buf_cnt, " --pppoe %d", cfpArg->pppoe);
                break;
            case CFP_ARG_ETYPE_SAP_M:
                buf_cnt += snprintf(buf + buf_cnt, sizeof(buf) - buf_cnt, " --etype_sap 0x%x", cfpArg->etype_sap);
                if (cfpArg->etype_sap_mask)
                    buf_cnt += snprintf(buf + buf_cnt, sizeof(buf) - buf_cnt, ",0x%x", cfpArg->etype_sap_mask);
                break;
        }
    }
    printf("%s\n", buf);
    return 1;
}
#endif

static char *bcm_print_pause_string(int pause_encoding)
{
    switch (pause_encoding) {
        case PAUSE_FLOW_CTRL_BOTH:
            return "Both Tx and Rx Pause Enabled";
        case PAUSE_FLOW_CTRL_TX:
            return "Tx Pause Enabled";
        case PAUSE_FLOW_CTRL_RX:
            return "Rx Pause Enabled";
        case PAUSE_FLOW_PFC_TX:
            return "Tx PFC Enabled";
        case PAUSE_FLOW_PFC_RX:
            return "Rx PFC Enabled";
        case PAUSE_FLOW_PFC_BOTH:
            return "Both Tx and Rx PFC Enabled";
        case PAUSE_FLOW_CTRL_OVER:
            return "Link Down";
            break;
        case PAUSE_FLOW_CTRL_NONE:
        default:
            return "Pause Disabled";
    }
}

#define MAX_PERSISTENT_WAN_PORT     39
#ifdef BUILD_STATIC
int ethswctl_main(int argc, char *argv[])
#else
int main(int argc, char *argv[])
#endif
{
    int c;
    char *name = NULL, *operation = NULL, *if_name = NULL, *if_name2 = NULL, *str;
    const char *msg;
    int port = 0, page = 0, exclusive = 0,  priority = 0, type = 0, enable = -1;
    int i, unit = 0, ret_val = 0, channel = -1;
    int sub_port = -1;
    unsigned int param1 = 0, param2 = 0, param3 = 0, param4 = 0, param_b = 0;
    unsigned int val = 0, speed = 0;
    unsigned int val32 = 0;
#if defined(HAS_SF2)
    int que = 0, mode = -1;
    int fwd_map = 0, untag_map = 0, len = 0, lval = -1;
    unsigned long long mac_addr = 0, regdata = 0;
#endif    
    int i8;
    int temp = 0;
    int Type = 0;
    int longIdx;
    int pfc_timer[8];
    char *saveptr = NULL;
#if defined(HAS_SF2_CFP)
    cfpArg_t cfpArg;
#endif
    static char *qosMethodString[4] = {"PortBasedQoS", "MACBasedQoS", "802.1PQoS", "DiffServeQoS"};
#if defined(HAS_SF2)
#define SF2_QOS_TC_SRC_SEL_PKT_TYPE_ALL 8
#define SF2_QOS_TC_SRC_SEL_VAL_MASK 3
    static char *pktTypeMaskString[8] = { "NoMatch", "IPv4/6", "PriorityTagged", "PriorityTagged|IPv4/6",
        "StaticMAC", "StaticMAC|IPv4/6", "StaticMAC|PriorityTagged", "StaticMAC|PriorityTag|IPv4/6"};
    unit = SF2_ETHSWCTL_UNIT;
#endif

#if defined(HAS_SF2_CFP)
    memset(&cfpArg, 0, sizeof(cfpArg));
#endif
    while ((c = getopt_long(argc, argv, "abc:d:e:f:hi:j:l:m:n:o:p:P:qrst:T:u:v:V:wx:y:z:", longopts, &longIdx)) != -1) {

        switch (c) {

            case 'a': opt_a++; break;

            case 'b': opt_b++; get_opt_optarg(argc, argv, &opt_b, &param_b); break;  

            case 'c': opt_c++; exclusive++; name = optarg; break;
#if defined(HAS_SF2)
            case 'd': opt_d++; regdata = (unsigned long long)(strtoull(optarg, NULL, 0)); 
                        que = strtol(optarg, NULL, 0); break;
#endif
            case 'e': opt_e++; enable = (int)strtoul(optarg, NULL, 0); break;
#if defined(HAS_SF2)
            case 'f': opt_f++; fwd_map = (int)(strtol(optarg, NULL, 0)); break;
#endif
            case 'h': opt_h++; break;

            case 'i': opt_i++; if_name = optarg; break;

            case 'j': opt_j++; if_name2 = optarg; break;
#if defined(HAS_SF2)
            case 'l': opt_l++; len = (int) strtol(optarg, NULL, 0);
                      lval = (int) strtol(optarg, NULL, 0); break;

            case 'm': opt_m++; mac_addr = (unsigned long long)(strtoull(optarg, NULL, 16)); 
                      mode = (int)strtoul(optarg, NULL, 0); break;
#endif
            case 'n': opt_n++; unit = channel = (int)(strtol(optarg, NULL, 0)); break;

            case 'o': opt_o++; operation = optarg; break;

            case 'p': opt_p++; 
                        str = strtok_r (optarg, ".", &saveptr);
                        if (str != NULL) port = (int)(strtol(str, NULL, 0)); 
                        if ((str = strtok_r(NULL, ".", &saveptr))) sub_port = (int) strtol(str, NULL, 0);
                        break;

            case 'P': opt_P++; page = (int)(strtol(optarg, NULL, 0)); break;

            case 'q': opt_q++; get_opt_optarg(argc, argv, &opt_q, (unsigned int*)&priority);
#if defined(HAS_SF2_CFP)
                      cfpArg.argFlag |= CFP_ARG_PRIORITY_M;
                      cfpArg.priority = priority;
#endif
                      break;

            case 'r': opt_r++;  break;

            case 's': opt_s++; get_opt_optarg(argc, argv, &opt_s, &speed); break;

            case 't': opt_t++; type = (int)(strtol(optarg, NULL, 0)); break;

#if defined(HAS_SF2)
            case 'T': opt_T++; Type = (int)(strtol(optarg, NULL, 0)); break;

            case 'u': opt_u++; untag_map = (int)(strtol(optarg, NULL, 0)); break;
#endif
            case 'v': opt_v++; val = (unsigned int) strtoul(optarg, NULL, 0); break;

            case 'V': opt_V++; exclusive++; break;

            case 'w': opt_w++; get_opt_optarg(argc, argv, &opt_w, &param4); break;  

            case 'x': opt_x++; param1 = (unsigned int)(strtoul(optarg, NULL, 0)); break;

            case 'y': opt_y++; param2 = (unsigned int)(strtoul(optarg, NULL, 0)); break;

            case 'z': opt_z++; param3 = (unsigned int)(strtoul(optarg, NULL, 0)); break;

            case '?':
                      if(name && (msg = command_lookup2(name))) {
                          fprintf(stderr, "%s", msg);
                      }
                      else {
                          print_usage(NULL);
                      }
                      return -2;
#if defined(HAS_SF2_CFP)
            case OPTVAL(OPT_READ):
                      cfpArg.op = CFPOP_READ;
                      cfpArg.argFlag = CFP_ARG_OP_M;
                      break;
            case OPTVAL(OPT_ADD):
                      cfpArg.op = CFPOP_ADD;
                      cfpArg.argFlag = CFP_ARG_OP_M;
                      break;
            case OPTVAL(OPT_APPEND):
                      cfpArg.op = CFPOP_APPEND;
                      cfpArg.argFlag = CFP_ARG_OP_M;
                      break;
            case OPTVAL(OPT_INSERT):
                      cfpArg.op = CFPOP_INSERT;
                      cfpArg.argFlag = CFP_ARG_OP_M;
                      break;
            case OPTVAL(OPT_DELETE):
                      cfpArg.op = CFPOP_DELETE;
                      cfpArg.argFlag = CFP_ARG_OP_M;
                      break;
            case OPTVAL(OPT_DELETE_ALL):
                      cfpArg.op = CFPOP_DELETE_ALL;
                      cfpArg.argFlag = CFP_ARG_OP_M;
                      break;
            case OPTVAL(OPT_INDEX): 
                      cfpArg.index = strtol(optarg, NULL, 0);
                      cfpArg.argFlag |= CFP_ARG_INDEX_M;
                      break;
            case OPTVAL(OPT_SPMAP):
                      cfpArg.argFlag |= CFP_ARG_SPMAP_M;
                      cfpArg.spmap = strtol(optarg, NULL, 0);
                      break;
            case OPTVAL(OPT_DA):
                      cfpArg.argFlag |= CFP_ARG_DA_M;
                      str = strchr(optarg, ',');
                      if (str) *str = 0;
                      cfpArg.da = (unsigned long long)(strtoull(optarg, NULL, 16)); 
                      if (str) {
                          cfpArg.da_mask = (unsigned long long)(strtoull((str+1), NULL, 16)); 
                          *str = ',';
                      }
                      break;
            case OPTVAL(OPT_SA):
                      cfpArg.argFlag |= CFP_ARG_SA_M;
                      str = strchr(optarg, ',');
                      if (str) *str = 0;
                      cfpArg.sa = (unsigned long long)(strtoull(optarg, NULL, 16)); 
                      if (str) {
                          cfpArg.sa_mask = (unsigned long long)(strtoull((str+1), NULL, 16)); 
                          *str = ',';
                      }
                      break;
            case OPTVAL(OPT_L2):
                      cfpArg.argFlag |= CFP_ARG_L2_FRAMING_M;
                      cfpArg.l2_framing = strtol(optarg, NULL, 0);
                      break;
            case OPTVAL(OPT_L3): 
                      cfpArg.argFlag |= CFP_ARG_L3_FRAMING_M;
                      cfpArg.l3_framing = strtol(optarg, NULL, 0);
                      break;
            case OPTVAL(OPT_SVLAN_TAG):
                      cfpArg.argFlag |= CFP_ARG_SVLAN_TAG_M;
                      str = strchr(optarg, ',');
                      if (str) *str = 0;
                      cfpArg.svtag = strtol(optarg, NULL, 0);
                      if (str) {
                          cfpArg.svtag_mask = strtoull((str+1), NULL, 0); 
                          *str = ',';
                      }
                      break;
            case OPTVAL(OPT_CVLAN_TAG):
                      cfpArg.argFlag |= CFP_ARG_CVLAN_TAG_M;
                      str = strchr(optarg, ',');
                      if (str) *str = 0;
                      cfpArg.cvtag = strtol(optarg, NULL, 0);
                      if (str) {
                          cfpArg.cvtag_mask = strtoull((str+1), NULL, 0);
                          *str = ',';
                      }
                      break;
            case OPTVAL(OPT_PPPOE):
                      cfpArg.argFlag |= CFP_ARG_PPPOE_M;
                      cfpArg.pppoe = 1;
                      break;
            case OPTVAL(OPT_ETYPE):
                      cfpArg.argFlag |= CFP_ARG_ETYPE_SAP_M;
                      str = strchr(optarg, ',');
                      if (str) *str = 0;
                      cfpArg.etype_sap = strtol(optarg, NULL, 0);
                      if (str) {
                          cfpArg.etype_sap_mask = strtoull((str+1), NULL, 0);
                          *str = ',';
                      }
                      break;
            case OPTVAL(OPT_DSCP): 
                      cfpArg.argFlag |= CFP_ARG_DSCP_M;
                      str = strchr(optarg, ',');
                      if (str) *str = 0;
                      cfpArg.dscp = strtol(optarg, NULL, 0);
                      if (str) {
                          cfpArg.dscp_mask = strtoull((str+1), NULL, 0);
                          *str = ',';
                      }
                      break;
            case OPTVAL(OPT_IP_PROTOCOL):
                      cfpArg.argFlag |= CFP_ARG_IP_PROTOCOL_M;
                      str = strchr(optarg, ',');
                      if (str) *str = 0;
                      cfpArg.ip_protocol = strtol(optarg, NULL, 0);
                      if (str) {
                          cfpArg.ip_protocol_mask = strtol((str+1), NULL, 0);
                          *str = ',';
                      }
                      break;
            case OPTVAL(OPT_IPSA):
                      cfpArg.argFlag |= CFP_ARG_IPSA_M;
                      str = strchr(optarg, ',');
                      if (str) *str = 0;
                      if(inet_aton(optarg, (void *)&cfpArg.ipsa) != 0) {
                          cfpArg.ipsa = ntohl(cfpArg.ipsa);
                          if (str) {
                              if(inet_aton(str+1, (void *)&cfpArg.ipsa_mask) != 0) {
                                  cfpArg.ipsa_mask = ntohl(cfpArg.ipsa_mask);
                                  *str = ',';
                              }
                          }
                      }
                      break;
            case OPTVAL(OPT_IPDA):
                      cfpArg.argFlag |= CFP_ARG_IPDA_M;
                      str = strchr(optarg, ',');
                      if (str) *str = 0;
                      if(inet_aton(optarg, (void *)&cfpArg.ipda) != 0) {
                          cfpArg.ipda = ntohl(cfpArg.ipda);
                          if (str) {
                              if(inet_aton(str+1, (void *)&cfpArg.ipda_mask) != 0) {
                                  cfpArg.ipda_mask = ntohl(cfpArg.ipda_mask);
                                  *str = ',';
                              }                              
                          }
                      }
                      break;
            case OPTVAL(OPT_TCPUDP_SPORT):
                      cfpArg.argFlag |= CFP_ARG_TCPUDP_SPORT_M;
                      str = strchr(optarg, ',');
                      if (str) *str = 0;
                      cfpArg.tcpudp_sport = strtol(optarg, NULL, 0);
                      if (str) {
                          cfpArg.tcpudp_sport_mask = strtol(str+1, NULL, 0);
                          *str = ',';
                      }
                      break;
            case OPTVAL(OPT_TCPUDP_DPORT):
                      cfpArg.argFlag |= CFP_ARG_TCPUDP_DPORT_M;
                      str = strchr(optarg, ',');
                      if (str) *str = 0;
                      cfpArg.tcpudp_dport = strtol(optarg, NULL, 0);
                      if (str) {
                          cfpArg.tcpudp_dport = strtol(str+1, NULL, 0);
                          *str = ',';
                      }
                      break;
            case OPTVAL(OPT_CHANGE_FPMAP_IB):
                      cfpArg.argFlag |= CFP_ARG_CHG_FPMAP_IB_M;
                      cfpArg.chg_fpmap_ib = strtol(optarg, NULL, 0);
                      break;
            case OPTVAL(OPT_FPMAP_IB):
                      cfpArg.argFlag |= CFP_ARG_FPMAP_IB_M;
                      cfpArg.fpmap_ib = strtol(optarg, NULL, 0);
                      break;
            case OPTVAL(OPT_NEW_DSCP_IB):
                      cfpArg.argFlag |= CFP_ARG_NEW_DSCP_IB_M;
                      cfpArg.tcpudp_dport = strtol(optarg, NULL, 0);
                      break;
#endif //HAS_SF2_CFP

            default:
                fprintf(stderr, "Unknow arguments: %d, %s\n", c, optarg? optarg: "");
                ret_val = -1;
                goto close_n_ret;
        } /* End of switch */
        temp++;
    } /* End of while */

    if (temp <= 0 && argc >= 2) {
        return handle_new_format_commands(argc, argv);
    }
    
    if (opt_e && enable >= 0) {
        printf("etype_sap =%d \n", enable);
    }
    
    if (opt_P && page > 0) {
        printf("Page number =%d \n", page);
    }

    /* options check */
    if (exclusive > 1 || exclusive == 0) {
        fprintf(stderr, "more than 1 or no exclusive option is entered\n");
        if(name && (msg = command_lookup2(name))) {
            fprintf(stderr, "%s", msg);
        }
        else {
            print_usage(NULL);
        }
        return -2;
    }

    if (opt_V) {
        fprintf(stderr, "%s", version);
        return 0;
    }

    if (!opt_c) {
        print_usage(NULL);
        return 0;
    }
    /* ---- for all platforms */
    if (strcmp(name, "hw-switching") == 0) {
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[HWSWITCHING_MSG]);
            return 0;
        }
        if (opt_o) {
            if (operation != NULL)
            {
                if (strcmp(operation, "enable") == 0) {
                    ret_val = ethswctl_enable_switching();
                } else if (strcmp(operation, "disable") == 0) {
                    ret_val = ethswctl_disable_switching();
                } else {
                    fprintf(stderr, "%s", usage_msgs[HWSWITCHING_MSG]);
                    return 0;
                }
            }
            else {
               fprintf(stderr, "%s", usage_msgs[HWSWITCHING_MSG]);
               return 0;
            }
        } else {
            ret_val = ethswctl_get_switching_status(&i8);
            if (ret_val == 0) {
                if(i8) {
                    printf("Enabled \n");
                } else {
                    printf("Disabled \n");
                }
            }
        }
    } else if (strcmp(name, "softswitch") == 0) {
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[SOFTSWITCH_MSG]);
            return 0;
        }

        if ( opt_o && opt_i ) {
            if (operation != NULL)
            {
                if (strcmp(operation, "enable") == 0) {
                    ret_val = bcm_enet_driver_enable_soft_switching_port(1, if_name);
                }
                else if (strcmp(operation, "disable") == 0) {
                    ret_val = bcm_enet_driver_enable_soft_switching_port(0, if_name);
                }
                else {
                   fprintf(stderr, "%s", usage_msgs[SOFTSWITCH_MSG]);
                   return 0;
                }
            }
            else {
               fprintf(stderr, "%s", usage_msgs[SOFTSWITCH_MSG]);
               return 0;
            }
        }
        else if ( !opt_o && !opt_i ) {
            ret_val = bcm_enet_driver_get_soft_switching_status( &param1 );
            printf("Soft switching enabled port map is %x\n", param1);
        }
        else {
            fprintf(stderr, "%s", usage_msgs[SOFTSWITCH_MSG]);
            return 0;
        }
    } else if (strcmp(name, "mibdump") == 0) {
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[MIBDUMP_MSG]);
            return 0;
        }

        if (!opt_p) {
            port = -1;
            if (!opt_n) {
                unit = -1;
            }
        }
        
        if (opt_i) {
            int u, p;
            if (!bcm_enet_map_ifname_to_unit_port(if_name, &u, &p)) {
                unit = u; port = p;
            }
        }

        if (opt_s) {
            port |= BCM_EXT_6829;
        }

        ret_val = ethswctl_mibdump(unit, port, opt_a, opt_r);
    } else if (strcmp(name, "pause") == 0) {
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[PAUSE_MSG]);
            return 0;
        }
        if (!opt_p && !opt_i) {
            fprintf(stderr, "Port(-p) should be specified\n");
            fprintf(stderr, "%s", usage_msgs[PAUSE_MSG]);
            return 0;
        }
        if (opt_i) {
            int u, p;
            if (!bcm_enet_map_ifname_to_unit_port(if_name, &u, &p)) {
                unit = u; port = p;
                printf("Unit %d Port %d\n", unit, port);
            }
        }
        if (opt_v) {
            if (val > PAUSE_FLOW_PFC_RX)
            {
                fprintf(stderr, "invalid value %d specified\n", val);
                fprintf(stderr, "%s", usage_msgs[PAUSE_MSG]);
                return 0;
            }
            ret_val = bcm_port_pause_capability_set(unit, port, val);
        } else {
            int pfc_ret, pfc_resolution;  

            ret_val = bcm_port_pause_capability_get3(unit, port, &pfc_ret, &pfc_resolution, pfc_timer);
            if (ret_val) {
                goto close_n_ret;
            }

            printf("The pfc_ret = %d, pfc_resolution = %d\n", pfc_ret, pfc_resolution);
            printf("Pause Configuration:\n");
            printf("  %s\n", bcm_print_pause_string(pfc_ret));
            if (pfc_ret == PAUSE_FLOW_PFC_TX || pfc_ret == PAUSE_FLOW_PFC_BOTH) {
                printf("  Current Run Time PFC timers:\n");
                for (i=0; i<8; i++)
                    printf("    Class %d: 0x%x\n", i, pfc_timer[i]);
            }
            printf("Pause Resolution:\n");
            printf("  %s\n", bcm_print_pause_string(pfc_resolution));

        }
    } else if (strcmp(name, "ipg") == 0) {
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[IPG_MSG]);
            return 0;
        }
        if (!opt_p && !opt_i) {
            fprintf(stderr, "Port(-p) should be specified\n");
            fprintf(stderr, "%s", usage_msgs[IPG_MSG]);
            return 0;
        }
        if (opt_i) {
            int u, p;
            if (!bcm_enet_map_ifname_to_unit_port(if_name, &u, &p)) {
                unit = u; port = p;
                printf("Unit %d Port %d\n", unit, port);
            }
        }
        if (opt_v) {
            ret_val = bcm_port_ipg_set(unit, port, val);
        } else {
            int ipg;
            ret_val = bcm_port_ipg_get(unit, port, &ipg);
            if (ret_val) {
                goto close_n_ret;
            }
            
            printf("ipg = %d bytes\n", ipg);
        }
    } else if (strcmp(name, "portctrl") == 0) {
        int is_obj = 0;
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[PORTCTRL_MSG]);
            return 0;
        }
        if (!opt_i) {
            fprintf(stderr, "%s", usage_msgs[PORTCTRL_MSG]);
            return 0;
        }
        if (operation != NULL)
        {
            if (opt_o && (strcmp(operation, "sub") == 0))
                is_obj = 1;
        }        

        /* Disable by default (val not specified )*/
        bcm_port_traffic_enable_ex(if_name, val, is_obj);
        printf("Port %s: %s is_obj (%s)\n", if_name, val ? "Enabled" : "Disabled", is_obj ? "yes" : "no" );

    } else if (strcmp(name, "portloopback") == 0) {
        if (opt_h || (!opt_p && !opt_i)) {
            fprintf(stderr, "%s", usage_msgs[PORTLOOPBACK_MSG]);
            return 0;
        }

        if (opt_i) {
            int u, p;
            if (!bcm_enet_map_ifname_to_unit_port(if_name, &u, &p)) {
                unit = u; port = p;
            }
        }

        if (bcm_get_phyid(unit, port, &sub_port) < 0) {
            fprintf(stderr, "%s", usage_msgs[PORTLOOPBACK_MSG]);
            return 0;
        }

        if (opt_v) {
            ret_val = bcm_port_subport_loopback_set(unit, port, sub_port, speed, val);
            if (ret_val) {
                fprintf(stderr, "Loopback set failed.\n");
                goto close_n_ret;
            }
        } else {
            ret_val = bcm_port_subport_loopback_get(unit, port, sub_port, (int *)&speed, (int *)&param1);
            if (ret_val) {
                fprintf(stderr, "Loopback get failed.\n");
                goto close_n_ret;
            }
            if (param1) {
                printf("Unit %d Port %d loopback is enabled at speed %dMbps\n", unit, port, speed);
            } else {
                printf("Unit %d Port %d loopback is disabled\n", unit, port);
            }
        }
    } else if (strcmp(name, "macloopback") == 0) {
        if (opt_h || (!opt_p && !opt_i)) {
            fprintf(stderr, "%s", usage_msgs[MACLOOPBACK_MSG]);
            return 0;
        }

        if (opt_i) {
            int u, p;
            if (!bcm_enet_map_ifname_to_unit_port(if_name, &u, &p)) {
                unit = u; port = p;
            }
        }

        if (opt_v) {
            ret_val = bcm_mac_loopback_set(unit, port, speed, val);
            if (ret_val) {
                fprintf(stderr, "Loopback set failed.\n");
                goto close_n_ret;
            }
        } else {
            ret_val = bcm_mac_loopback_get(unit, port, (int *)&speed, (int *)&param1);
            if (ret_val) {
                fprintf(stderr, "Loopback get failed.\n");
                goto close_n_ret;
            }
            printf("Unit %d Port %d mac loopback ", unit, port);
            switch (param1) {
            case 0: printf("disabled\n"); break;
            case 1: printf("local\n"); break;
            case 2: printf("remote\n"); break;
            case 3: printf("local & remote\n"); break;
            }
        }
    } else if (strcmp(name, "phyloopback") == 0) {
        if (opt_h || (!opt_p && !opt_i)) {
            fprintf(stderr, "%s", usage_msgs[PHYLOOPBACK_MSG]);
            return 0;
        }

        if (opt_i) {
            int u, p;
            if (!bcm_enet_map_ifname_to_unit_port(if_name, &u, &p)) {
                unit = u; port = p;
            }
        }

        if (opt_v) {
            ret_val = bcm_phy_loopback_set(unit, port, speed, val);
            if (ret_val) {
                fprintf(stderr, "Loopback set failed.\n");
                goto close_n_ret;
            }
        } else {
            ret_val = bcm_phy_loopback_get(unit, port, (int *)&speed, (int *)&param1);
            if (ret_val) {
                fprintf(stderr, "Loopback get failed.\n");
                goto close_n_ret;
            }
            printf("Unit %d Port %d phy loopback ", unit, port);
            switch (param1) {
            case 0: printf("disabled\n"); break;
            case 1: printf("local\n"); break;
            case 2: printf("remote\n"); break;
            case 3: printf("local & remote\n"); break;
            }
        }
    } else if (strcmp(name, "phymode") == 0) {
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[PHYMODE_MSG]);
            return 0;
        }

        if (opt_i) {
            int u, p;
            if (!bcm_enet_map_ifname_to_unit_port(if_name, &u, &p)) {
                unit = u; port = p; opt_p = 1;
                printf("Unit %d Port %d ", unit, port);
            }
        }

        if (opt_p && !opt_y && !opt_z) {
            ret_val = bcm_phy_mode_get(unit, port, (int *)&param1, (int *)&param2);
            if (ret_val) {
                goto close_n_ret;
            }
            if (param1 == 0)
                printf("Down\n");
            else {
                if (param1 == 100000) printf("100G");
                if (param1 == 50000) printf("50G");
                if (param1 == 25000) printf("25G");
                if (param1 == 10000) printf("10G");
                if (param1 == 5000) printf("5G");
                if (param1 == 2500) printf("2.5G");
                if (param1 == 1000) printf("1G");
                if (param1 == 100) printf("100M");
                if (param1 == 10) printf("10M");
                if (param2 == 0) printf(" HD\n");
                if (param2 == 1) printf(" FD\n");
            }
        }
        else if (opt_p &&
                ( (opt_y && param2 == 0 && !opt_z) || /* auto */
                   (opt_y && (param2 == 100000 || param2 == 50000 || param2 == 25000 ||
                   param2 == 10000 || param2 == 5000 || param2 == 2500 ||
                   param2 == 1000 || param2 == 100 || param2 == 10) &&
                    (opt_z && (param3 == 0 || param3 == 1)) ))) {
            ret_val = bcm_phy_mode_set(unit, port, (int)param2, (int)param3);
        }
        else {
            fprintf(stderr, "%s", usage_msgs[PHYMODE_MSG]);
            return 0;
        }
    } else if (strcmp(name, "test") == 0) {
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[TEST_MSG]);
            return 0;
        }
        if (!opt_t) {
            fprintf(stderr, "Type (-t option) should be specified\n");
            ret_val = -1;
            return 0;
        }
        ret_val = bcm_enet_driver_test_config_get(unit, type,
                                                  param1, (int *)&val);
        if (ret_val) {
            goto close_n_ret;
        }
        printf("ret val is %d\n", (int)val);
    } else if (strcmp(name, "clearstats") == 0) {
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[CLEARSTATS_MSG]);
            return 0;
        }

        if (!opt_i) {
            fprintf(stderr, "Interface (-i option) should be specified\n");
            return 0;
        }
        ret_val = bcm_stat_port_clear_by_name(if_name, 0);

        if (ret_val) {
            goto close_n_ret;
        }
        printf("ret val is %d\n", (int)val);
    } else if (strcmp(name, "dosctrl") == 0) {
        struct bcm_dos_ctrl_params dosCtrl;
        memset(&dosCtrl,0, sizeof(dosCtrl));
        if (opt_h ) {
            fprintf(stderr, "%s", usage_msgs[DOSCTRLCTRL_MSG]);
            return 0;
        }
        if (opt_v) {
            if (val & (1<<0)) dosCtrl.da_eq_sa_drop_en =1;
            if (val & (1<<1)) dosCtrl.ip_lan_drop_en =1;
            if (val & (1<<2)) dosCtrl.tcp_blat_drop_en =1;
            if (val & (1<<3)) dosCtrl.udp_blat_drop_en =1;
            if (val & (1<<4)) dosCtrl.tcp_null_scan_drop_en =1;
            if (val & (1<<5)) dosCtrl.tcp_xmas_scan_drop_en =1;
            if (val & (1<<6)) dosCtrl.tcp_synfin_scan_drop_en =1;
            if (val & (1<<7)) dosCtrl.tcp_synerr_drop_en =1;
            if (val & (1<<8)) dosCtrl.tcp_shorthdr_drop_en =1;
            if (val & (1<<9)) dosCtrl.tcp_fragerr_drop_en =1;
            if (val & (1<<10)) dosCtrl.icmpv4_frag_drop_en =1;
            if (val & (1<<11)) dosCtrl.icmpv6_frag_drop_en =1;
            if (val & (1<<12)) dosCtrl.icmpv4_longping_drop_en =1;
            if (val & (1<<13)) dosCtrl.icmpv6_longping_drop_en =1;
            if (val & (1<<14)) dosCtrl.dos_disable_lrn =1;
            ret_val = bcm_dos_ctrl_set(unit,&dosCtrl);
        }
        else {
            ret_val = bcm_dos_ctrl_get(unit,&dosCtrl);

            if (ret_val) {
                goto close_n_ret;
            }
            printf(" DA_SA=%d; IP_LAN=%d; TCP_BLAT=%d; UDP_BLAT=%d; TCP_NULL=%d;\n",(int)dosCtrl.da_eq_sa_drop_en, (int)dosCtrl.ip_lan_drop_en,
                   (int)dosCtrl.tcp_blat_drop_en, (int)dosCtrl.udp_blat_drop_en, (int)dosCtrl.tcp_null_scan_drop_en);
            printf(" TCP_XMAS=%d; TCP_SYNFIN=%d; TCP_SYNERR=%d; TCP_SHORTHDR=%d;\n",(int)dosCtrl.tcp_xmas_scan_drop_en,
                   (int)dosCtrl.tcp_synfin_scan_drop_en, (int)dosCtrl.tcp_synerr_drop_en, (int)dosCtrl.tcp_shorthdr_drop_en);
            printf(" TCP_FRAGERR=%d; ICMPv4_FRAG=%d; ICMPv6_FRAG=%d; ICMPv4_LONGPING=%d;\n",(int)dosCtrl.tcp_fragerr_drop_en,
                   (int)dosCtrl.icmpv4_frag_drop_en,(int)dosCtrl.icmpv6_frag_drop_en,(int)dosCtrl.icmpv4_longping_drop_en);
#if defined(HAS_SF2)
            printf(" ICMPv6_LONGPING=%d;DOS_LRN=%d\n\n",(int)dosCtrl.icmpv6_longping_drop_en, (int)dosCtrl.dos_disable_lrn);
#else
            printf(" ICMPv6_LONGPING=%d\n\n",(int)dosCtrl.icmpv6_longping_drop_en);
#endif

        }
    } else if (strcmp(name, "snoopctrl") == 0) {
        struct bcm_snoop_ctrl_params snoopCtrl;
        memset(&snoopCtrl,0, sizeof(snoopCtrl));
        if (opt_h ) {
            snoopCtrl.usz = 1024;
            if ((snoopCtrl.uptr = malloc(snoopCtrl.usz)) == NULL) {
                fprintf(stderr, "%s", usage_msgs[SNOOPCTRLCTRL_MSG]);
                return 0;
            }
            ret_val = bcm_snoop_ctrl_help(unit, &snoopCtrl);
            if (!ret_val)
                fprintf(stderr, "%s", snoopCtrl.uptr);
            free(snoopCtrl.uptr);
            return 0;
        }
        if (opt_v) {
            snoopCtrl.val = val;
            ret_val = bcm_snoop_ctrl_set(unit,&snoopCtrl);
        }
        else {
            snoopCtrl.usz = 1024;
            if ((snoopCtrl.uptr = malloc(snoopCtrl.usz)) == NULL) {
                fprintf(stderr, "Get snoopctrl malloc failed\n");
                return -1;
            }
            ret_val = bcm_snoop_ctrl_get(unit, &snoopCtrl);
            if (ret_val) {
                free(snoopCtrl.uptr);
                goto close_n_ret;
            }
            printf("    val=0x%x\n%s\n", snoopCtrl.val, snoopCtrl.uptr);
            free(snoopCtrl.uptr);
        }

    } else if (strcmp(name, "setlinkstatus") == 0) {
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[SETLINKSTATUS_MSG]);
            return 0;
        }
        if (opt_i) {
            int u, p;
            if (!bcm_enet_map_ifname_to_unit_port(if_name, &u, &p)) {
                unit = u; port = p; opt_p = 1;
                printf("Unit %d Port %d ", unit, port);
            }
        }
        if (opt_n && opt_p && opt_x && opt_y && opt_z) {
            ret_val = bcm_set_linkstatus(unit, port, param1, param2, param3);
        } else {
            fprintf(stderr, "%s", usage_msgs[SETLINKSTATUS_MSG]);
            return 0;
        }
    } else if (strcmp(name, "wan") == 0) {
        if (opt_h || (!opt_i ^ !opt_o)) {
            fprintf(stderr, "%s", usage_msgs[WAN_MSG]);
            return 0;
        }
        if (opt_o) {
            if (operation != NULL)
            {
                if (strcmp(operation, "enable") == 0) {
                    val = 1;
                } else {
                    val = 0;
                }
                DBG(printf("%s ethswctl -c wan SET if %s val %d\n", __FUNCTION__,
                        if_name, val););
                ret_val = bcm_enet_driver_wan_interface_set(if_name, val);
            }
            else {
                fprintf(stderr, "%s", usage_msgs[WAN_MSG]);
                return 0;
            }
        } else {
            char *if_names;
            unsigned int sz = MAX_PERSISTENT_WAN_PORT * (IFNAMSIZ+1) + 2;
            if ((if_names = malloc(sz)) == NULL) {
                printf("Get Wan, if_names malloc failed\n");
                return -1;
            }
            DBG(printf("%s ethswctl -c wan GET\n", __FUNCTION__););
            if_names[0] = '\0';
            if (bcm_enet_driver_wan_interface_get(if_names, sz) == 0) {
                printf("Interface(s) %s marked WAN\n", if_names);
                printf("%s\n", if_names); // This is for stdout capture and parse
            } else {
                return -1;
            }
        }
    } else if (strcmp(name, "rxratectrl") == 0) {
        if (opt_h || (!opt_p && !opt_i) || ((opt_x && !opt_y) || (!opt_x && opt_y))) {
            fprintf(stderr, "%s", usage_msgs[PORTRXRATECTRL_MSG]);
            return 0;
        }
        if (opt_i) {
            int u, p;
            if (!bcm_enet_map_ifname_to_unit_port(if_name, &u, &p)) {
                unit = u; port = p;
            }
        }
        if (opt_x) { /* Optional Parameter present ==> Set */
            ret_val = bcm_port_rate_ingress_set(unit,port,param1,param2);
        }
        else { /* No Optional Parameter ==> Get */
            ret_val = bcm_port_rate_ingress_get(unit,port,&param1,&param2);
            if (param1 == 0)
                printf("Port %d ingress rate control is disabled\n", port);
            else
                printf("Port %d ingress rate is %d kbps and burst size is %d kbits\n",port,param1,param2);
        }
    }
    /* ---- for SF2 and non-SF2 platforms with different options */
    else if (strcmp(name, "txratectrl") == 0) {

        if (opt_h || (!opt_p && !opt_i) || ((opt_x && !opt_y) || (!opt_x && opt_y))) {
            fprintf(stderr, "%s", usage_msgs[PORTTXRATECTRL_MSG]);
            return 0;
        }
        if (opt_i) {
            int u, p;
            if (!bcm_enet_map_ifname_to_unit_port(if_name, &u, &p)) {
                unit = u; port = p;
            }
        }
        if (opt_x) { /* Optional Parameter present ==> Set */
            int is_pkt_mode;
            priority = opt_q? priority: -1;
            if (priority >= BCM_COS_COUNT || port > IMP_PORT_ID) {
               fprintf(stderr, "%s", usage_msgs[PORTTXRATECTRL_MSG]);
               return 0;
            }

            /* If is_pkt_mode == 0, Byte mode shaper, otherwise Packet mode shaper */
            is_pkt_mode =  (!opt_T || Type == 0)? 0: 1;

            ret_val = bcm_port_rate_egress_set_X(unit,port,param1,param2, priority, is_pkt_mode);
        }
        else { /* No Optional Parameter ==> Get */
#if defined(HAS_SF2)
            egress_shaper_stats_t stats;
            unsigned char q_shaper;
            priority = opt_q? priority: -1;  // Q shaper or port shaper
            printf("\t Egress Shaper Stats: Unit %d  Port %d ", unit, port);
            q_shaper = priority  >= 0;
            if ( !q_shaper) {
                printf("\n\n");
            } else {
                printf(" Queue %d\n\n", priority);

            }
            ret_val = bcm_port_rate_egress_get_X(unit, port,
                                   &param1,&param2, priority, (void *)&stats);
            if (ret_val == 0) {
                if (stats.egress_shaper_flags & SHAPER_RATE_PACKET_MODE) {
                    printf("\t\t Egress shaper Rate : %d pps\n", stats.egress_rate_cfg); 
                } else {
                    printf("\t\t Egress shaper Rate : %d kbps\n", stats.egress_rate_cfg); 
                }
                if (stats.egress_shaper_flags & SHAPER_RATE_PACKET_MODE) {
                    printf("\t\t Egress shaper Burst Size : %d packets\n", stats.egress_burst_sz_cfg);
                } else {
                    printf("\t\t Egress shaper Burst Size : %d Kbits\n", stats.egress_burst_sz_cfg); 
                }

                printf("\t\t Egress shaper Current Tokens (in Bucket): %d\n\n", stats.egress_cur_tokens);
                printf("\t\t Egress Shaper Flags: %s  %s %s %s\n \t\t\t %s  %s  %s\n",
                        stats.egress_shaper_flags & SHAPER_ENABLE? "\tSHAPER ENABLED": "\tSHAPER NOT ENABLED",
                        stats.egress_shaper_flags & SHAPER_RATE_PACKET_MODE? "\tPACKET MODE": "\tBYTE MODE",
                        stats.egress_shaper_flags & SHAPER_BLOCKING_MODE? "\tBLOCKING_MODE ": "",
                        stats.egress_shaper_flags & SHAPER_AVB_MODE? "\tAVB_MODE ": "",
                        /* Only port shaper (Not q shaper) would have IFG attribure */
                        q_shaper? "":
                        stats.egress_shaper_flags & SHAPER_INCLUDE_IFG? "\tL1 RATE(+IFG)": "L2 RATE",
                        stats.egress_shaper_flags & SHAPER_OVF_FLAG? "\tSHAPER OVERFLOWED": "",
                        stats.egress_shaper_flags & SHAPER_INPF_FLAG? "\tSHAPER IN PROFILE": "" );
            } else {
                 printf("bcm_port_rate_egress_get() failed\n");
            }
#else
            ret_val = bcm_port_rate_egress_get_X(unit,port,&param1,&param2, -1, NULL);
            printf("Port %d egress rate is %d kbps and burst size is %d kbits\n",port,param1,param2);
#endif
        }
    } else if (strcmp(name, "cosqpriomethod") == 0) {
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[COSQPRIOMETHOD_MSG]);
            return 0;
        }

        if (opt_i) {
            int u, p;
            if (!bcm_enet_map_ifname_to_unit_port(if_name, &u, &p)) {
                unit = u; port = p; opt_p = 1;
            }
        }
#if defined(HAS_SF2)
        if (!opt_p || !opt_t)
        {
            fprintf(stderr, "-p <port> and -t <packet type mask> should be specified\n");
            fprintf(stderr, "%s", usage_msgs[COSQPRIOMETHOD_MSG]);
            return 0;
        }
#else
        if (!opt_p)
        {
            port = 0;   /* Don't know need port or not depending on HW value */
        }
#endif

        if (opt_v) {
#if defined(HAS_SF2)
            if (type != SF2_QOS_TC_SRC_SEL_PKT_TYPE_ALL && opt_b) {
                val |= 1<<16;
            }
#endif
            ret_val = bcm_cosq_priority_method_set_X(unit, port, val, type);
        } else {
            ret_val = bcm_cosq_priority_method_get_X(unit, port, (int *)&val32, type);
            if (ret_val) {
                goto close_n_ret;
            }
#if defined(HAS_SF2)
            if (type == SF2_QOS_TC_SRC_SEL_PKT_TYPE_ALL) {
                for (i = 0; i < type; i++) {
                    val = (val32 >> (i * 2)) & SF2_QOS_TC_SRC_SEL_VAL_MASK;
                    printf("port %d: Packet Type: %x-%-30s; QoS Method: %x-%s - %s\n",
                            port, i, pktTypeMaskString[i], val, qosMethodString[val], ((val32>>(16+i))&1)? "Disabled": "Enabled");
                }
            } else {
                    val = val32 & SF2_QOS_TC_SRC_SEL_VAL_MASK;
                printf("port %d: Packet Type: %x-%s; QoS Method: %x-%s - %s\n",
                            port, type, pktTypeMaskString[type], val, qosMethodString[val], (val32>>16)? "Disabled": "Enabled");
            }
#else
            if(val32 > DIFFSERV_QOS) {
                val32 = DIFFSERV_QOS;
            }

            if (val32 > MAC_QOS) {
                printf("Port %d QoS Method: %s\n", port, qosMethodString[val32]);
            }else {
                printf("QoS Method: %s\n", qosMethodString[val32]);
            }
#endif
        }
    } else if (strcmp(name, "cosqsched") == 0) {
        int weights[BCM_COS_COUNT];
        port_qos_sched_t qs;

        if (opt_i) {
            int u, p;
            if (!bcm_enet_map_ifname_to_unit_port(if_name, &u, &p)) {
                unit = u; port = p; opt_p = 1;
            }
        }
#if defined(HAS_SF2)
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[COSQSCHED_MSG]);
            return 0;
        }
        if (opt_v || opt_t || opt_T || opt_o || opt_j) { //SET
            ret_val = bcm_cosq_sched_get_X(unit, port, weights, &qs);

            // validate type 1..4
            if (opt_t) {
                if ((type < 1) || (type > 4)) {
                    fprintf(stderr, " sp_qnum (%d) Error: not in range 1..4\n", type);
                    goto close_n_ret;
                }
                qs.num_spq = type;
                qs.sched_mode = 0;
            } else
                if (opt_v) qs.sched_mode = val;

            if (opt_T && Type == 0) qs.wrr_type = 1;
            if (opt_T && Type == 1) qs.wrr_type = 2;
            /*
             * All queues in SP, no weights to program.
             */
            if (opt_j) {
                char *token = strtok_r(if_name2, ":", &saveptr);
                int qidx;
                for (qidx=0; token && qidx < 8; qidx++, token=strtok_r(NULL,":", &saveptr)) {
                    int weight = strtol(token, NULL, 0);
                    if (weight < 0 || weight >= 256) {
                        fprintf(stderr, "invalid weight parameter: q%d weight%d (0..255)\n", qidx, weight);
                        goto close_n_ret;
                    }
                    weights[qidx] = weight;
                    qs.weights_upper = Q_WEIGHT_ALL;
                }
            }
            if (opt_o && ((operation != NULL) && (!strcmp(operation, "upper")))) {
                qs.weights_upper = 1;
                if (opt_x) weights[4] = param1;
                if (opt_y) weights[5] = param2;
                if (opt_z) weights[6] = param3;
                if (opt_w) weights[7] = param4;
            }
            if (opt_o && ((operation != NULL) && (!strcmp(operation, "lower")))) {
                qs.weights_upper = 0;
                if (opt_x) weights[0] = param1;
                if (opt_y) weights[1] = param2;
                if (opt_z) weights[2] = param3;
                if (opt_w) weights[3] = param4;
            }
            ret_val = bcm_cosq_sched_set_X(unit, port, weights, &qs);
        } else { // GET
            ret_val = bcm_cosq_sched_get_X(unit, port, weights, &qs);
            if (ret_val) {
                goto close_n_ret;
            }
            if(qs.sched_mode == BCM_COSQ_STRICT) {
                printf("Strict Priority Scheduling\n");
            } else if (qs.sched_mode == BCM_COSQ_WRR) {
                printf("%s Round Robin Scheduling\n", qs.wrr_type == 1? "Weighted": "Deficit");
                printf("Weights: %d %d %d %d %d %d %d %d\n",
                        weights[7], weights[6], weights[5], weights[4],
                        weights[3], weights[2], weights[1], weights[0]);
            } else if (qs.sched_mode == BCM_COSQ_COMBO) {
                printf("SP+%s combo scheduling\n",  qs.wrr_type == 1? "WRR": "WDR");
                printf("SP from Queue7 to Queue%d and WRR for"
                        " remaining queues\n", BCM_COS_COUNT - qs.num_spq);
                printf("Weights: %d %d %d %d %d %d %d %d\n",
                        weights[7], weights[6], weights[5], weights[4],
                        weights[3], weights[2], weights[1], weights[0]);
            }
        }
#else
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[COSQSCHED_MSG]);
            return 0;
        }
        if (opt_v) {
            memset(&qs, 0, sizeof(port_qos_sched_t));
            weights[0] = param1;
            weights[1] = param2;
            weights[2] = param3;
            weights[3] = param4;
            qs.sched_mode = val;
            qs.num_spq = type;
            // in the following arg list:  port, qs.weights_upper, qs.wrr_type do not apply for Legacy
            // They are there as we unified the API across switches
            ret_val = bcm_cosq_sched_set_X(unit, 0, weights, &qs);
        } else {
            ret_val = bcm_cosq_sched_get_X(unit, 0, weights, &qs);
            if (ret_val) {
                goto close_n_ret;
            }
            if(qs.sched_mode == BCM_COSQ_STRICT) {
                printf("Strict Priority Scheduling\n");
            } else if (qs.sched_mode == BCM_COSQ_WRR) {
                printf("Weighted Round Robin Scheduling\n");
                printf("Weights: %d %d %d %d\n", weights[0], weights[1],
                        weights[2], weights[3]);
            } else if (qs.sched_mode == BCM_COSQ_COMBO) {
                printf("SP+WRR combo scheduling\n");
                printf("SP from Queue3 to Queue%d and WRR for"
                        " remaining queues\n", qs.num_spq);
                printf("Weights: %d %d %d %d\n", weights[0], weights[1],
                        weights[2], weights[3]);
            }
        }
#endif
    } else if (strcmp(name, "bondchk") == 0) {
        char buf[256] = {0};
        if (opt_h || (!opt_i || !opt_j)) {
            fprintf(stderr, "%s", usage_msgs[BONDCHK_MSG]);
            return 0;
        }
        if( if_name == NULL || if_name2 == NULL) {
            fprintf(stderr, "%s", usage_msgs[BONDCHK_MSG]);
            return 0;
        }
        ret_val = bcm_enet_driver_bonding_check(if_name, if_name2, buf, sizeof(buf));
        if (ret_val)
            printf("Error: %s\n", buf);

    } else if (strcmp(name, "getwanonly") == 0) {
        char buf[512] = {0};
        if (bcm_enet_driver_getWANOnlyEthPortIfNameList(buf, sizeof(buf)) == 0) {
            printf("WAN Only:%s\n", buf);
        } else {
            return -1;
        }
    } else if (strcmp(name, "getwanpreferred") == 0) {
        char buf[512] = {0};
        if (bcm_enet_driver_getWanPreferredPortIfNameList(buf, sizeof(buf)) == 0) {
            printf("WAN preferred:%s\n", buf);
        } else {
            return -1;
        }
    } else if (strcmp(name, "getlanwan") == 0) {
        char buf[512] = {0};
        if (bcm_enet_driver_getLanWanPortIfNameList(buf, sizeof(buf)) == 0) {
            printf("LAN or WAN:%s\n", buf);
        } else {
            return -1;
        }
    } else if (strcmp(name, "getlanonly") == 0) {
        char buf[512] = {0};
        if (bcm_enet_driver_getLANOnlyEthPortIfNameList(buf, sizeof(buf)) == 0) {
            printf("LAN Only:%s\n", buf);
        } else {
            return -1;
        }
    } else if (strcmp(name, "getlanall") == 0) {
        char buf[512] = {0};
        int count = 0;
        if (bcm_enet_driver_getLANEthPortIfNameList(buf, sizeof(buf), &count) == 0) {
            printf("LAN All (count %d):%s\n", count, buf);
        } else {
            return -1;
        }
    } 
    /* ---- for SF2 platforms only */
#if defined(HAS_SF2)
    else if (strcmp(name, "swctrl") == 0) {
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[SWCTRL_MSG]);
            return 0;
        }
        if (!opt_t) {
            fprintf(stderr, "Type (-t option) should be specified\n");
            fprintf(stderr, "%s", usage_msgs[SWCTRL_MSG]);
            return 0;
        }
        if (opt_v) {
            if (val > 2) {
                printf("Illegal val !\n");
                return 0;
            }
            ret_val = bcm_switch_control_set(unit, type, (int)val);
        } else {
            ret_val = ethswctl_control_get(unit, type, &val);
        }
    } else if (strcmp(name, "swprioctrl") == 0) {
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[SWPRIOCTRL_MSG]);
            return 0;
        }

        if (!opt_p) {
            port = -1;
        }

        if (!opt_q) {
            priority = -1;
        }

        if (!opt_t) {
            type = -1;
        }

        if (!opt_d) {
            que = -1;
        }

        if (opt_m && (mode > ThreModeMax || mode < ThreModeMin))
        {
            fprintf(stderr, "Error: Invalid Mode value\n");
            fprintf(stderr, "%s", usage_msgs[SWPRIOCTRL_MSG]);
            return 0;
        }

        if (opt_v || opt_m || opt_l) {
            ret_val = ethswctl_control_priority_op(unit, port, priority, type, &val, &mode, &lval, &que, 0);
        } else {
            ret_val = ethswctl_control_priority_op(unit, port, priority, type, &val, &mode, &lval, &que, 1);
        }
    } else if (strcmp(name, "swflowctrl") == 0) {
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[SWFLOWCTRL_MSG]);
            return 0;
        }
        if (!opt_t) {
            fprintf(stderr, "Type (-t option) should be specified\n");
            fprintf(stderr, "%s", usage_msgs[SWFLOWCTRL_MSG]);
            return 0;
        }
        if (opt_i) {
            int u, p;
            if (!bcm_enet_map_ifname_to_unit_port(if_name, &u, &p)) {
                unit = u; port = p; opt_p = 1;
            }
        }
        if (opt_v) {
            ret_val = ethswctl_flow_control_set(unit, port, type, val);
        } else {
            ret_val = ethswctl_flow_control_get(unit, type, &val);
        }
    } else if (strcmp(name, "quemap") == 0) {
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[SWQUEMAP_MSG]);
            return 0;
        }

        if (!opt_v) val = -1;
        if (!opt_q) priority = -1;
        ret_val = ethswctl_quemap(unit, val, priority);
    } else if (strcmp(name, "quemon") == 0) {
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[SWQUEMON_MSG]);
            return 0;
        }

        if (!opt_p) {
            port = -1;
        }

        if (!opt_q) {
            priority = -1;
        }

        if (!opt_t) {
            type = -1;
        }

        if (opt_i) {
            int u, p;
            if (!bcm_enet_map_ifname_to_unit_port(if_name, &u, &p)) {
                unit = u; port = p; opt_p = 1;
            }
        }

        ret_val = ethswctl_quemon_op(unit, port, priority, type, (int*)&val);
    } else if (strcmp(name, "acb_cfg") == 0) {
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[SWACB_MSG]);
            return 0;
        }
        if (!opt_t) {
            fprintf(stderr, "Type (-t option) should be specified\n");
            fprintf(stderr, "%s", usage_msgs[SWACB_MSG]);
            return 0;
        }
        if (opt_v) {
            ret_val = bcm_acb_cfg_set(unit, priority, type, val);
        } else {
            ret_val = ethswctl_acb_cfg_get(unit, priority, type);
        }
    } else if (strcmp(name, "maclmt") == 0) {
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[SWMACLMT_MSG]);
            return 0;
        }

        if (!opt_p) {
            port = -1;
        }

        if (!opt_t) {
            type = -1;
        }

        if (opt_i) {
            int u, p;
            if (!bcm_enet_map_ifname_to_unit_port(if_name, &u, &p)) {
                unit = u; port = p; opt_p = 1;
            }
        }
        ret_val = ethswctl_maclmt_op(unit, port, type, (int*)&val);
    }
#if defined(HAS_SF2_CFP)
    else if (strcmp(name, "cfp") == 0) {
        if (opt_h || cfpArg.argFlag == 0) {
            fprintf(stderr, "%s", usage_msgs[SWCFPTCAM_MSG]);
            return 0;
        }

        if ((cfpArg.argFlag & CFP_ARG_MUST_ARGS_M) == 0) {
            fprintf(stderr, "Operation or actions arguments are missing\n");
            fprintf(stderr, "%s", usage_msgs[SWCFPTCAM_MSG]);
            return 0;
        }


        if ((cfpArg.argFlag & CFP_ARG_L3_FRAMING_M) == 0) {
            cfpArg.l3_framing = CfpL3Ipv4;
            if (!(cfpArg.argFlag & CFP_ARG_IP_FLAGS)) {
                if ((cfpArg.argFlag & CFP_ARG_ETYPE_SAP_M)) {
                    if (cfpArg.etype_sap == 0x0800) {
                        cfpArg.l3_framing = CfpL3Ipv4;
                        cfpArg.argFlag &= ~CFP_ARG_ETYPE_SAP_M;
                    }
                    else
                        cfpArg.l3_framing = CfpL3NoIP;
                }
            }
            cfpArg.argFlag |= CFP_ARG_L3_FRAMING_M;
        }

        if (((cfpArg.argFlag & CFP_ARG_CHG_FPMAP_IB_M)>0) ^ ((cfpArg.argFlag & CFP_ARG_FPMAP_IB_M)>0)) {
            fprintf(stderr, "--chng_fpmap_ib and --fpmap_ib need to set together.\n");
            ret_val = -1;
            goto close_n_ret;
        }

        if (cfpArg.op == CFPOP_READ) {
            int pr, prSt, prEnd;
            int argFlag = cfpArg.argFlag; /* Save flag to restore it in sequentail read */

            if ((cfpArg.argFlag & CFP_ARG_PRIORITY_M))
                prSt = prEnd = cfpArg.priority;
            else {
                prSt = 0;
                prEnd = 2;
            }

            for (pr = prSt; pr<=prEnd; pr++)
            {
                cfpArg.argFlag = argFlag;
                printf("CFP rules: Priority %d\n", pr);
                printf("==============================================================================\n");
                if ((cfpArg.argFlag & CFP_ARG_INDEX_M)) {
                    cfp_read(&cfpArg);
                    if (cfpArg.rc == CFP_RC_NON_EXISTING_INDEX)
                        fprintf (stderr, "Failed: requested entry of the index does not exist\n");
                }
                else  {
                    for (cfpArg.index = -1, cfpArg.priority = pr, cfpArg.op = CFPOP_READ, cfp_read(&cfpArg), 
                            cfpArg.op = CFPOP_READ_NEXT; cfpArg.rc != CFP_RC_NON_EXISTING_INDEX;) 
                        cfp_read(&cfpArg);
                }
            }
        }
        else
        {
            bcm_cfp_op(&cfpArg);
            switch (cfpArg.rc)
            {
                case CFP_RC_SUCCESS:
                    break;
                case CFP_RC_NON_EXISTING_INDEX:
                    if (cfpArg.op != CFPOP_DELETE_ALL){ fprintf(stderr, "Failed: requested entry of the index does not exist\n"); }
                        ret_val = -1;
                    break;
                case CFP_RC_CFP_FULL:
                    fprintf(stderr, "Failed: Current CFP TCAM resource is full\n");
                    ret_val = -1;
                    break;
                case CFP_RC_UDF_FULL:
                    fprintf(stderr, "Failed: Current CFP UDF resource is full\n");
                    ret_val = -1;
                    break;
            } 
        }
    }
#endif //HAS_SF2_CFP
    else if (strcmp(name, "vlan") == 0) {
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[VLAN_MSG]);
            return 0;
        }
        if (!opt_v) {
            fprintf(stderr, "vlan_id (-v option) must be specified\n");
            fprintf(stderr, "%s", usage_msgs[VLAN_MSG]);
            return 0;
        }
        if (opt_f && opt_u) {
                ret_val = bcm_vlan_port_set(unit, (int)val, fwd_map, untag_map);
        } else {
            ret_val = bcm_vlan_port_get(unit, (int)val, &fwd_map, &untag_map);
            if (ret_val) {
                goto close_n_ret;
            }
            printf("The fwd_map is 0x%04x\n", fwd_map);
            printf("The untag_map is 0x%04x\n", untag_map);
        }
    } else if (strcmp(name, "pdefvlan") == 0) {
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[PDEFVLAN_MSG]);
            return 0;
        }
        if (opt_i) {
            int u, p;
            if (!bcm_enet_map_ifname_to_unit_port(if_name, &u, &p)) {
                unit = u; port = p; opt_p = 1;
                printf("Unit %d Port %d ", unit, port);
            }
        }
        if (opt_v) {
            ret_val = bcm_port_defvlan_set(unit, port, val);
        } else {
            ret_val = bcm_port_defvlan_get(unit, port, (int *)&val);
            if (ret_val) {
                goto close_n_ret;
            }
            printf("The default Vlan is 0x%04x\n", val);
        }
    } else if (strcmp(name, "pbvlanmap") == 0) {
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[PBVLANMAP_MSG]);
            return 0;
        }
        if (opt_i) {
            int u, p;
            if (!bcm_enet_map_ifname_to_unit_port(if_name, &u, &p)) {
                unit = u; port = p; opt_p = 1;
                printf("Unit %d Port %d ", unit, port);
            }
        }
        if (opt_v) {
            ret_val = bcm_port_pbvlanmap_set(unit, port, val);
        } else {
            ret_val = bcm_port_pbvlanmap_get(unit, port, &fwd_map);
            if (ret_val) {
                goto close_n_ret;
            }
            printf("The pbvlan_map is 0x%04x\n", fwd_map);
        }
    } else if (strcmp(name, "cosq") == 0) {
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[COSQ_MSG]);
            return 0;
        }
        if (opt_i) {
            int u, p;
            if (!bcm_enet_map_ifname_to_unit_port(if_name, &u, &p)) {
                unit = u; port = p; opt_p = 1;
            }
        }
        if (opt_p && opt_q) {
            if (opt_v) {
                ret_val = bcm_cosq_port_mapping_set(unit, port, priority, val);
            } else {
                ret_val = bcm_cosq_port_mapping_get(unit, port, priority, (int *)&val);
                if (ret_val) {
                    goto close_n_ret;
                }
                printf("For Port %2d, priority %2d is mapped to queue %2d\n",
                        port, priority, val);
            }
        }
    } else if (strcmp(name, "arl") == 0) {
        unsigned char mac[6];
        bcm_vlan_t vid = val;
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[ARL_MSG]);
            return 0;
        }
        if (!opt_m) {
            fprintf(stderr, "-m mac_addr should be specified\n");
            fprintf(stderr, "%s", usage_msgs[ARL_MSG]);
            return 0;
        }
        for (i = 0; i < 6; i++) {
            mac[i] = (mac_addr >> ((5-i)*8)) & 0xff;
        }
        if (opt_x) {
            if (!opt_v) {
                vid = 0;
            }
            ret_val = bcm_arl_write2(unit, (char *)mac, vid, param1);
        } else {
            #define MAX_SWITCH_NUMBER 2
            int n, n1 = 0, n2 = MAX_SWITCH_NUMBER, found = 0;
            unsigned short v16 = 0;
            if (!opt_v) {
                vid = -1;
            }

            if (opt_n) {
                n1 = unit;
                n2 = unit + 1;
            }

            for (n=n1; n < n2; n++) {
                ret_val = bcm_arl_read2(&n, (char *)mac, &vid, &v16);
                if (!ret_val) {
                    printf("Found Entry in %s Switch:\n", unit? "External": "Internal");
                    printf("MAC: %02x:%02x:%02x:%02x:%02x:%02x; VLAN ID: %d\n",
                            mac[0], mac[1], mac[2], mac[3], mac[4], mac[5], vid);
                    printf("Data(15:Valid,14:Static,13:Age,Prio(12-10),8-0:Port/Pmap): 0x%04x\n", v16);
                    found++;
                }
                else {
                    if (n2 == n1 + 1) {
                        printf("Switch unit %d does not exist\n", n1);
                    }
                }
            }

            if (found == 0)
                fprintf(stderr, "Specified MAC address or VLAN was not found.\n");
        }
    } else if (strcmp(name, "arldump") == 0) {
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[ARLDUMP_MSG]);
            return 0;
        }
        ret_val = bcm_arl_dump(unit);
    } else if (strcmp(name, "arlflush") == 0) {
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[ARLFLUSH_MSG]);
            return 0;
        }
        ret_val = bcm_arl_flush(unit);
        if (ret_val) {
            goto close_n_ret;
        }
        printf("ARL table flush done\n");
    } else if (strcmp(name, "jumbo") == 0) { // bill
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[JUMBO_MSG]);
            return 0;
        }

        if (opt_i) {
            int u, p;
            if (!bcm_enet_map_ifname_to_unit_port(if_name, &u, &p)) {
                unit = u; port = p; opt_p = 1;
                printf("Unit %d Port %d ", unit, port);
            }
        }
        if (opt_v) {
            // Read/modify/write current JUMBO control register.
            ret_val = bcm_port_jumbo_control_set(unit, port, (int *)&val);
            if (ret_val) {
                goto close_n_ret;
            }
        }
        else {
            // Read current JUMBO control register.
            ret_val = bcm_port_jumbo_control_get(unit, port, (int *)&val);
            if (ret_val) {
                goto close_n_ret;
            }
        }

        // Output jumbo status register.
        outputJumboStatus(port, val);
    } else if (strcmp(name, "dscp2prio") == 0) {
        if (opt_h || opt_v == 0) {
            fprintf(stderr, "%s", usage_msgs[DSCP2PRIO_MSG]);
            return 0;
        }

        if (opt_q) {
            ret_val = bcm_cosq_dscp_priority_mapping_set(unit, val, priority);
        } else {
            ret_val = bcm_cosq_dscp_priority_mapping_get(unit, val, &priority);
            if (ret_val) {
                goto close_n_ret;
            }
            printf("DSCP %d is mapped to priority %d\n", val, priority);
        }
    } else if (strcmp(name, "pcp2prio") == 0) {
        if (opt_h || opt_v == 0) {
            fprintf(stderr, "%s", usage_msgs[PCP2PRIO_MSG]);
            return 0;
        }

        if (opt_i) {
            int u, p;
            if (!bcm_enet_map_ifname_to_unit_port(if_name, &u, &p)) {
                unit = u; port = p; opt_p = 1;
                printf("Unit %d Port %d ", unit, port);
            }
        }
        if (opt_q) {
            ret_val = bcm_cosq_pcp_priority_mapping_set(unit, port, val, priority);
        } else {
            ret_val = bcm_cosq_pcp_priority_mapping_get(unit, port, val, &priority);
            if (ret_val) {
                goto close_n_ret;
            }
            printf("PCP %d is mapped to priority %d\n", val, priority);
        }
    } else if (strcmp(name, "pid2prio") == 0) {
        if (opt_h || opt_p == 0) {
            fprintf(stderr, "%s", usage_msgs[PID2PRIO_MSG]);
            return 0;
        }

        if (opt_i) {
            int u, p;
            if (!bcm_enet_map_ifname_to_unit_port(if_name, &u, &p)) {
                unit = u; port = p; opt_p = 1;
                printf("Unit %d Port %d ", unit, port);
            }
        }
        if (opt_q) {
            ret_val = bcm_cosq_pid_priority_mapping_set(unit, port, priority);
        } else {
            ret_val = bcm_cosq_pid_priority_mapping_get(unit, port, &priority);
            if (ret_val) {
                goto close_n_ret;
            }
            printf("PID %d is mapped to priority %d\n", port, priority);
        }
    } else if (strcmp(name, "regaccess") == 0) {
        unsigned long long data64 = 0;
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[REGACCESS_MSG]);
            return 0;
        }
        //len = len >= 6? len | SWAP_TYPE_MASK: len;
        if (opt_d) {
            data64 = cpu_to_le64(regdata);
            ret_val = bcm_reg_write_X(unit, val, (char *)&data64, len);
        } else {
            ret_val = bcm_reg_read_X(unit, val, (char *)&data64, len);
            if (ret_val) {
                goto close_n_ret;
            }
            data64 = le64_to_cpu(data64);
            printf("Data: %08x %08x \n", (unsigned int)(data64 >> 32), (unsigned int)(data64) );
        }
    } else if (strcmp(name, "pmdioaccess") == 0) {
        unsigned long long data64 = 0;
        unsigned char data[8];
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[PSEUDOMDIOACCESS_MSG]);
            return 0;
        }
        if (opt_d) {
            data64 = cpu_to_le64(regdata);
            for (i = 0; i < 8; i++) {
                data[i] = (unsigned char) (*( ((char *)&data64) + i));
            }
            DBG(printf("Data: %02x%02x%02x%02x %02x%02x%02x%02x\n", data[7],
             data[6], data[5], data[4], data[3], data[2], data[1], data[0]););
            ret_val = bcm_pseudo_mdio_write(param1, (char*)data, len);
        } else {
            memset(data, 0, sizeof(data));
            ret_val = bcm_pseudo_mdio_read(param1, (char*)data, len);
            if (ret_val) {
                goto close_n_ret;
            }
            printf("Data: %02x%02x%02x%02x %02x%02x%02x%02x\n", data[7],
                data[6], data[5], data[4], data[3],
                data[2], data[1], data[0]);
        }
    } else if (strcmp(name, "switchinfo") == 0) {
        unsigned int u1 = 0, u2 = 0, u3 = 0, u4 = 0, u5 = 0, u6 = 0, u7 = 0;
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[SWITCHINFO_MSG]);
            return 0;
        }
        if (opt_v) {
            ret_val = bcm_get_switch_info(val, &u1, &u2, &u3, (int *)&param4, &u4, &u5, &u6, &u7, &i8);
            printf("Port Map = 0x%x; Phy Port Map = 0x%x\n", u6, u7);
            if ((param4 == MBUS_SPI) || (param4 == MBUS_HS_SPI)) {
                printf("Switch connected through SPI\n");
                printf("VendorID = 0x%x, Dev ID = 0x%x, Rev ID = 0x%x, "
                       "spi_id = %d, spi_cid = %d\n", u1, u2, u3, u4, u5);
            } else if (param4 == MBUS_MDIO) {
                printf("Switch connected through MDIO\n");
                printf("VendorID = 0x%x, Dev ID = 0x%x, Rev ID = 0x%x, ", u1, u2, u3);
            } else if (param4 == MBUS_UBUS) {
                printf("Switch connected through UBUS\n");
                printf("VendorID = 0x%x, Dev ID = 0x%x, Rev ID = 0x%x, epon_port=%d, ", u1, u2, u3, i8);
            } else if (param4 == MBUS_MMAP) {
                printf("switch connected through MMAP\n");
                printf("VendorID = 0x%x, Dev ID = 0x%x, Rev ID = 0x%x, ", u1, u2, u3);
            } else {
                printf("No switch connected\n");
            }
        } else {
            fprintf(stderr, "%s", usage_msgs[SWITCHINFO_MSG]);
            return 0;
        }
    } else if (strcmp(name, "txratecfg") == 0) {
        if (opt_h || (!opt_p && !opt_i) || (opt_t == 0) || (opt_v == 0)) {
            fprintf(stderr, "%s", usage_msgs[PORTTXRATECFG_MSG]);
            return 0;
        }
        if (opt_i) {
            int u, p;
            if (!bcm_enet_map_ifname_to_unit_port(if_name, &u, &p)) {
                unit = u; port = p; opt_p = 1;
                printf("Unit %d Port %d ", unit, port);
            }
        }
        priority = opt_q? priority: -1;
        ret_val = bcm_port_shaper_cfg(unit, port, priority, type, val);
    } else if (strcmp(name, "hwstp") == 0) {
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[HWSTP_MSG]);
            return 0;
        }

        /* We indeed want to check if the interface and option are both non-NULL */
        /* coverity[copy_paste_error] */
        if (opt_o && opt_i) {
            if (operation != NULL)
            {
                if (strcmp(operation, "enable") == 0) {
                    ret_val = bcm_enet_driver_hw_stp_set(1, if_name);
                }
                else if (strcmp(operation, "disable") == 0) {
                    ret_val = bcm_enet_driver_hw_stp_set(0, if_name);
                }
                else {
                    fprintf(stderr, "%s", usage_msgs[HWSTP_MSG]);
                    return 0;
                }
            }
            else {
                fprintf(stderr, "%s", usage_msgs[HWSTP_MSG]);
                return 0;
            }
        }
        else if ( !opt_o && !opt_p ) {
           ret_val = bcm_enet_driver_get_hw_stp_status(&param1);
           printf("HW STP disabled port map: %x\n", param1);
        }
        else {
            fprintf(stderr, "%s", usage_msgs[HWSTP_MSG]);
            return 0;
        }
    } else if (strcmp(name, "ifstp") == 0) {
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[IFSTP_MSG]);
            return 0;
        }

        if (opt_o && opt_i) {
            if (operation != NULL)
            {
                if (strcasecmp(operation, "disabled") == 0) {
                    ret_val = bcm_enet_driver_if_stp_set(if_name, STP_DISABLED);
                }
                else if (strcasecmp(operation, "blocking") == 0) {
                    ret_val = bcm_enet_driver_if_stp_set(if_name, STP_BLOCKING);
                }
                else if (strcasecmp(operation, "discarding") == 0) {
                    ret_val = bcm_enet_driver_if_stp_set(if_name, STP_BLOCKING);
                }
                else if (strcasecmp(operation, "listening") == 0) {
                    ret_val = bcm_enet_driver_if_stp_set(if_name, STP_LISTENING);
                }
                else if (strcasecmp(operation, "learning") == 0) {
                    ret_val = bcm_enet_driver_if_stp_set(if_name, STP_LEARNING);
                }
                else if (strcasecmp(operation, "forwarding") == 0) {
                    ret_val = bcm_enet_driver_if_stp_set(if_name, STP_FORWARDING);
                }
                else {
                    fprintf(stderr, "%s", usage_msgs[IFSTP_MSG]);
                   return 0;
                }
            }
            else {
                fprintf(stderr, "%s", usage_msgs[IFSTP_MSG]);
                return 0;
            }
        }
        else if ( opt_i ) {
           if( if_name == NULL) {
                fprintf(stderr, "%s", usage_msgs[IFSTP_MSG]);
                return 0;
           }
           ret_val = bcm_enet_driver_if_stp_get(if_name, &param1);
           if (!ret_val) printf("%s STP state: %s\n", if_name, 
                param1==STP_BLOCKING?"Blocking":
                param1==STP_FORWARDING?"Forwarding":
                param1==STP_LEARNING?"Learning":
                param1==STP_LISTENING?"Listening":"Disabled");
        }
        else {
            fprintf(stderr, "%s", usage_msgs[IFSTP_MSG]);
            return 0;
        }
    } else if (strcmp(name, "mirror") == 0) {
        int enbl = 0, tx_port = -1, rx_port = -1;
        if (opt_i) {
            int u, p;
            if (!bcm_enet_map_ifname_to_unit_port(if_name, &u, &p)) {
                unit = u; port = p; opt_p = 1;
            }
        }
        if (opt_h || (opt_o && (operation != NULL) && (strcmp(operation, "enable") == 0) && ((!opt_p || !opt_x || !opt_y)))) {
            fprintf(stderr, "%s", usage_msgs[PORT_MIRROR_MSG]);
            return 0;
        }
        if (opt_o) { /* Optional Parameter present ==> Set */
            if ((operation != NULL) && (strcmp(operation, "enable") == 0)) {
                enbl = 1;
            }

            if (opt_v)
                tx_port = val;

            if (opt_w) {
                if (opt_w != 2) {
                    fprintf(stderr, "-w requests argument\n");
                    fprintf(stderr, "%s", usage_msgs[PORT_MIRROR_MSG]);
                    return 0;
                }
                rx_port = param4;
            }

            ret_val = bcm_port_mirror_set(unit,enbl,port,param1,param2, param3, tx_port, rx_port);
        }
        else { /* No Optional Parameter ==> Get */
            ret_val = bcm_port_mirror_get(unit,&enbl,&port,&param1,&param2, &param3, &tx_port, &rx_port);
        }
        if (enbl) {
            printf("%s Switch Port Mirroring is Enabled\n", (unit?"Ext":"Int"));
            printf("Mirror Port            = %d\nIngress Mirror Port Map = 0x%02x\n"
                   "Egress Mirror Port Map = 0x%02x\nBlock no_mirror pkts    = %s\n"
#if defined(HAS_RUNNER)
                   "TX packet mirror port  = %d (Optional; Applicable only to Runner)\n"
                   "RX packet mirror port  = %d (Optional; Applicable only to Runner)\n",
                   port,param1,param2, (param3?"Yes":"No"), tx_port, rx_port);
#else
                   ,port,param1,param2, (param3?"Yes":"No"));
#endif
        }
        else {
            printf("%s Switch Port Mirroring is disabled\n", (unit?"Ext":"Int"));
        }
    } else if (strcmp(name, "trunk") == 0) {
        int enbl = 0;
        if (opt_h ) {
            fprintf(stderr, "%s", usage_msgs[PORT_TRUNK_MSG]);
            return 0;
        }
        if (opt_o) { /* Optional Parameter present ==> Set */
            if (operation != NULL)
            {
                if (strcmp(operation, "sada") == 0) {
                    param1 = 0;
                } else if (strcmp(operation, "da") == 0) {
                    param1 = 1;
                } else if (strcmp(operation, "sa") == 0) {
                    param1 = 2;
                } else {
                    fprintf(stderr, "%s", usage_msgs[PORT_TRUNK_MSG]);
                    return 0;
                }
            }
            else {
                fprintf(stderr, "%s", usage_msgs[PORT_TRUNK_MSG]);
                return 0;
            }

            ret_val = bcm_port_trunk_set(unit,param1);
        }
        else { /* No Optional Parameter ==> Get */
            ret_val = bcm_port_trunk_get(unit,&enbl,&param1,&param2, &param3);
            if (!ret_val) {
                if (enbl) {
                    printf("%s Switch Port Trunking is Enabled\n", (unit?"Ext":"Int"));
                    printf("Hash Selection             = %d <%s>\n",param1,param1==0 ? "SA+DA" : (param1==1 ? "DA" :(param1==2 ? "SA" :"Invalid")));
                    printf("Trunk Group_0 Port Map = 0x%04x <Ports:",param2);
                    for (i = 0; param2 && i < 8; i++) {
                        if (param2 & (1<<i)) {
                            printf(" %d",i);
                            param2 &= ~(1<<i);
                        }
                    }
                    printf(">\n");
                    printf("Trunk Group_1 Port Map = 0x%04x <Ports:",param3);
                    for (i = 0; param3 && i < 8; i++) {
                        if (param3 & (1<<i)) {
                            printf(" %d",i);
                            param3 &= ~(1<<i);
                        }
                    }
                    printf(">\n");
                }
                else {
                    printf("%s Switch Port Mirroring is disabled\n", (unit?"Ext":"Int"));
                }
            }
        }
    } else if (strcmp(name, "stormctrl") == 0) {

        if (opt_i) {
            int u, p;
            if (!bcm_enet_map_ifname_to_unit_port(if_name, &u, &p)) {
                unit = u; port = p; opt_p = 1;
            }
        }
        if (!opt_p) {
            printf("Port(-p) should be specified \n");
            printf("%s", usage_msgs[PORT_STORM_CTRL_MSG]);
            return 0;
        }
        if (opt_t && opt_x && opt_y)
        {              
            bcm_port_storm_ctrl_set(unit, port, type, param1, param2);
        }
        else
        {
            bcm_port_storm_ctrl_get(unit, port, &type, &param1, &param2);
            printf("pkt_type_mask=0x%x, rate=%d, bucket_size=%d\n\n", type, param1, param2);
            printf("%s", usage_msgs[PORT_STORM_CTRL_MSG]);
        }
    }
#endif //HAS_SF2
        else if (strcmp(name, "createport") == 0) {
        struct net_port_t net_port =
        {
            .port = port,
            .is_wan = param4,
        };

        if (if_name)
            strncpy(net_port.ifname, if_name, IFNAMSIZ);

        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[CREATEPORT_MSG]);
            return 0;
        }

        if (opt_p) {
            ret_val = bcm_port_create(&net_port);
            if (ret_val) {
                goto close_n_ret;
            }
            printf("port %d created as %s with name %s\n", port, param4 ? "WAN" : "LAN", net_port.ifname);
        }
        else {
            fprintf(stderr, "%s", usage_msgs[CREATEPORT_MSG]);
            return 0;
        }
    } else if (strcmp(name, "deleteport") == 0) {
        struct net_port_t net_port =
        {
            .port = port,
        };

        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[DELETEPORT_MSG]);
            return 0;
        }

        if (if_name)
            strncpy(net_port.ifname, if_name, IFNAMSIZ);

        if (opt_p || opt_i) {
            ret_val = bcm_port_delete(&net_port);
            if (ret_val) {
                goto close_n_ret;
            }
            printf("port %d deleted\n", port);
        }
        else {
            fprintf(stderr, "%s", usage_msgs[DELETEPORT_MSG]);
            return 0;
        }
    } else if (strcmp(name, "gponmcastgemset") == 0) {
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[GPONMCASTGEMSET_MSG]);
            return 0;
        }

        if (opt_p) {
            ret_val = ethswctl_gpon_mcast_gem_set(port);
            if (ret_val) {
                goto close_n_ret;
            }
            printf("port %d set as gpon mcast gem idx\n", port);
        }
        else {
            fprintf(stderr, "%s", usage_msgs[GPONMCASTGEMSET_MSG]);
            return 0;
        }

    }
    /* ---- for DSL runner platforms only */
#if defined(HAS_RUNNER)
    else if (strcmp(name, "keepalive") == 0) {
        if (opt_h) {
            fprintf(stderr, "%s", usage_msgs[KEEPALIVE_MSG]);
            return 0;
        }
        else
        {
            unsigned int tries;
            unsigned int iter = param3;
            unsigned int successes = 0;
            if (!opt_x)
            {
                param1 = 1;
            }
            if (!opt_y)
            {
                param2 = 4;
            }
            if (!opt_z)
            {
                iter = 1;
                param3 = iter;
            }
            if (param3)
            {
                val = 1;
            }
            else
            {
                if (!opt_v || val < 60)
                {
                    val = 60;
                }
            }
            printf("Starting runner keepalive with timeout of %us, %u retries",
                   param1, param2);
            if (param3)
            {
                printf(", %u iterations\n", param3);
            }
            else
            {
                printf(", monitor mode every %ds\n", val);
            }

            // coverity msg : INFINITE_LOOP, If "param3" is initially false then it will remain false.
            // It is designed to have infinite loop when in monitor mode.
            //     ethswctl {-c|--command} keepalive -x <timeout(sec)> -y <retries> -z <iterations> -v <sleep(sec)>
            //             Zero iterations will cause keepalive to run in monitor mode
            /* coverity[exit_condition] */
            while (iter || !param3)
            {
                tries = param2 + 1;
                if (param3)
                {
                    iter--;
                }
                do
                {
                    tries--;
                    ret_val = bcm_KeepAlive(param1);
                    if (ret_val == BCM_E_NONE)
                    {
                        successes++;
                        break;
                    }
                    else if (ret_val == -ETIME)
                    {
                        if (!tries && !param3)
                        {
                            printf("runner keepalive: runner is unresponsive! (%d attempts)\n",
                                   param2 - tries + 1);
                        }
                        ret_val = BCM_E_NONE;
                    }
                }
                while (tries);
                if (ret_val < 0)
                {
                    if (ret_val == -ENETDOWN)
                    {
                        printf("runner keepalive interface bcmswlpbk0 is down\n");
                    }
                    else if (ret_val == -ENOLINK)
                    {
                        printf("runner keepalive interface bcmswlpbk0 link is down\n");
                    }
                    else
                    {
                        printf("runner keepalive error %d\n",
                               ret_val);
                    }
                }
                if (iter || !param3)
                {
                    sleep(val);
                }
            }
            if (param3)
            {
                printf("--- Runner keep alive statistics ---\n");
                printf("%d iterations, %d successes\n",
                       param3, successes);
            }
        }
    }
#endif //HAS_RUNNER
    else {
        print_usage(name);
        return 0;
    }

close_n_ret:
    if (ret_val) {
        fprintf(stderr, "Failure\n");
    } else {
        printf("Success.\n");
    }
    return ret_val;
}

static int getThreConfMode(int unit)
{
    int val;

    bcm_switch_control_get(unit, bcmSwitchBufferControl, &val);
    return (val & (1 << bcmSwitchFcMode)) > 0;
}

#define ethswctl_control_priority_get_single(unit, port, priority, type, val) \
    ethswctl_control_priority_op_single(unit, port, priority, type, (void *)val, 1)
#define ethswctl_control_priority_set_single(unit, port, priority, type, val) \
    ethswctl_control_priority_op_single(unit, port, priority, type, (void *)&val, 0)

#if defined(HAS_SF2)
static int ethswctl_control_priority_op_single(int unit, int port, 
        int priority, int type, int *val, int get)
#else
static int ethswctl_control_priority_op_single(int unit, int port __attribute__((unused)), 
        int priority, int type, int *val, int get)
#endif
{
    int ret_val;

    switch (type) {
        case TOTAL_DROP_THRESHOLD:
            type = bcmSwitchTotalDropThreshold;
            break;
        case TOTAL_PAUSE_THRESHOLD:
            type = bcmSwitchTotalPauseThreshold;
            break;
        case TOTAL_HYST_THRESHOLD:
            type = bcmSwitchTotalHysteresisThreshold;
            break;
        case TXQ_HI_DROP_THRESHOLD:
            type = bcmSwitchTxQHiDropThreshold;
            break;
        case TXQ_HI_PAUSE_THRESHOLD:
            type = bcmSwitchTxQHiPauseThreshold;
            break;
        case TXQ_HI_HYST_THRESHOLD:
            type = bcmSwitchTxQHiHysteresisThreshold;
            break;
#if defined(HAS_SF2)
        case TXQ_RSERVE_THRESHOLD:
            type = bcmSwitchTxQHiReserveThreshold;
            break;
        case TXQ_THRED_CONFIG_MODE:
            type = bcmSwitchTxQThresholdConfigMode;
            break;
        case GET_TOTAL_PORTS:
            type = bcmSwitchTotalPorts;
            break;
        case GET_LINK_UP_LAN_PORTS:
            type = bcmSwitchLinkUpLanPorts;
            break;
        case GET_LINK_UP_WAN_PORTS:
            type = bcmSwitchLinkUpWanPorts;
            break;
        case TXQ_MAX_STREAMS:
            type = bcmSwitchMaxStreams;
            break;
        case TXQ_CUR_STREAMS:
            type = bcmSwitchCurStreams;
            break;
        case TXQ_ACT_QUE_PER_PORT:
            type = bcmSwitchActQuePerPort;
            break;
#else
        case TXQ_LO_DROP_THRESHOLD:
            type = bcmSwitchTxQLowDropThreshold;
            break;
#endif
        default:
            printf("Invalid Threshold type %d\n", type);
            return -1;
    }
#if defined(HAS_SF2)
    if (get)
        ret_val = bcm_switch_control_priority_getX(unit, port, priority, type, (void *)val);
    else
        ret_val = bcm_switch_control_priority_setX(unit, port, priority, type, *val);
#else
    if (get)
        ret_val = bcm_switch_control_priority_get(unit, priority, type, (void *)val);
    else
        ret_val = bcm_switch_control_priority_set(unit, priority, type, *val);
#endif
    return ret_val;
}

static int get_switch_pmap(int unit)
{
    static unsigned int pmap[MAX_SWITCHES] = {-1,-1}; 
    int i8, i4;
    unsigned int u1 = 0, u2 = 0, u3 = 0, u4 = 0, u5 = 0, u7 = 0;

    if(pmap[unit] == (unsigned int)-1) {
        pmap[unit] = 0;
        bcm_get_switch_info(unit, &u1, &u2, &u3, &i4, &u4, &u5, &pmap[unit], &u7, &i8);
    }

    return pmap[unit];
}

int ethswctl_control_priority_op(int unit, int port,
    int queue, int type, unsigned int *val, int *threConfMode, int *maxStr, int *actQues, int get)
{
    int ret_val = 0, j, p, q, t, pmap, threPortConfMode, totalPorts = 0, 
        lanUpPorts = 0, wanUpPorts = 0, curStreams = 0, setMode;

    pmap = get_switch_pmap(unit) | (1<<SF2_IMP0_PORT) | (1<<SF2_WAN_IMP1_PORT);
    threPortConfMode = getThreConfMode(unit);

    if (!threPortConfMode && port != -1 && port != SF2_IMP0_PORT && port != SF2_WAN_IMP1_PORT) {
        fprintf(stderr, "Error: Global Flow Threshold mode; no port number other than IMP0(8)/IMP1(5) should be specified\n"
                "    Or use ethswctl -c swflowctrl -t 0 -v 1 to set Port Flow Threshold Mode first.\n");
        return -1;
    }

    if (!get) { // For set 
        setMode = *threConfMode;

        if (*threConfMode == -1) {
            ethswctl_control_priority_get_single(unit, 0, 0, TXQ_THRED_CONFIG_MODE, (void *)threConfMode);
        }

        if (*threConfMode == 0 && type != -1) {
            fprintf(stderr, "Error: Auto Threshold mode does not allow to set queue thresholds manually.\n"
                    "       Set the mode to manually.\n");
            return -1;
        }

        if (setMode != -1)
            ret_val = ethswctl_control_priority_set_single(unit, 0, 0, TXQ_THRED_CONFIG_MODE, setMode);

        if (*maxStr != -1)
            ret_val |= ethswctl_control_priority_set_single(unit, 0, 0, TXQ_MAX_STREAMS, *maxStr);

        if (*actQues != -1)
            ret_val |= ethswctl_control_priority_set_single(unit, 0, 0, TXQ_ACT_QUE_PER_PORT, *actQues);

        if (type == -1) return ret_val;
    }
    else { // For get
        static char *threConfModeStr[ThreModeTotalCnt] = {"Dyanmic", "Static", "Manual"};
        ethswctl_control_priority_get_single(unit, 0, 0, TXQ_THRED_CONFIG_MODE, (void *)threConfMode);
        ethswctl_control_priority_get_single(unit, 0, 0, GET_TOTAL_PORTS, (void *)&totalPorts);
        ethswctl_control_priority_get_single(unit, 0, 0, GET_LINK_UP_LAN_PORTS, (void *)&lanUpPorts);
        ethswctl_control_priority_get_single(unit, 0, 0, GET_LINK_UP_WAN_PORTS, (void *)&wanUpPorts);
        ethswctl_control_priority_get_single(unit, 0, 0, TXQ_MAX_STREAMS, (void *)maxStr);
        ethswctl_control_priority_get_single(unit, 0, 0, TXQ_CUR_STREAMS, (void *)&curStreams);
        ethswctl_control_priority_get_single(unit, 0, 0, TXQ_ACT_QUE_PER_PORT, (void *)actQues);
        printf("Current Thredshold Configuration Mode: %s\n", threConfModeStr[*threConfMode]);
        printf("Total Ports         : %d\n", totalPorts);
        printf("Link Up LAN Ports   : %d\n", lanUpPorts);
        printf("Link Up WAN Ports   : %d\n", wanUpPorts);
        printf("Max Stream Number   : %d\n", *maxStr);
        printf("Cur Stream Number   : %d\n", curStreams);
        printf("Act Queu Per Port   : %d\n", *actQues);
    }

    printf("%s Flow Threshold Mode.\n", threPortConfMode? "Port": "Global");
    for( j=0, p = port==-1? 0: port; p <= SF2_IMP0_PORT; p++, j++) {
        int allPortModeNextPort[3] = {SF2_WAN_IMP1_PORT-1, SF2_IMP0_PORT-1, 255};

        if((pmap & (1<<p)) == 0) {
            continue;
        }

        for(q = queue==-1? 0: queue; q < SF2_MAX_QUEUES; q++) {
            for(t = type==-1? 0: type; t < TXQ_MAX_TYPES; t++) {
                if (get) {
                    ret_val = ethswctl_control_priority_get_single(unit, p, q, t, val);
                }
                else {
                    ret_val = ethswctl_control_priority_set_single(unit, p, q, t, *val);
                }

                if (ret_val == 0) {
                    if ( p == SF2_IMP0_PORT) {
                        printf("IMP0, ");
                    }
                    else if ( p == SF2_WAN_IMP1_PORT) {
                        printf("WAN/IMP1, ");
                    }
                    else if(!threPortConfMode) {
                        printf("All Ports, ");
                    }
                    else {
                        printf("   Port %d, ", p);
                    }

                    printf("Queue %d, Type:%d-%-32s: 0x%04x (%d) %s\n",
                            q, t, buf_thresh_literals[t], (short)*val, (short)*val,
                            get? "": ": Succeeded");
                }
                if(type != -1) break;
            }
            if(queue != -1) break;
            if(q < 7) printf("--------------------------------------------------------------------------\n");
        }

        if (port != -1) break;
        if (port == -1 && !threPortConfMode)
            p = allPortModeNextPort[j];
        printf("==========================================================================\n");
    }
    return ret_val;
}

static int is_quemap_valid(int queWan, int queRemap)
{
    int i, q, wq = 0;

    for(i=0; i<8; i++)
    {
        q = (queRemap >> i*4) & 0xf;
        wq |= (1<<q);
    }
    return wq == queWan;
}

#define FC_LAN_TXQ_QUEUES 8
void queue_map_print(int queWan, int queRemap)
{
    int i, q;

    printf("WAN Queue Bit Map: 0x%01x, Ethernet Driver Queue Remapping Map: 0x%08x\n", queWan, queRemap);
    if(queWan)
    {
        printf("WAN Queues: ");
        for(i=0, q=0; q<FC_LAN_TXQ_QUEUES; q++)
        {
            if (queWan & (1<<q))
            {
                printf("%s%d", i? ", ": "", q);
                i=1;
            }
        }
        printf("\n");

        printf("Ethernet Queue Remapping:\n");
        for(i=0, q=0; q<FC_LAN_TXQ_QUEUES; q++)
        {
            printf("  Ethernet Queue %d -> Switch Queue %d\n", q, (queRemap>>(q*4)) & 0xf);
        }
    }
}

int ethswctl_quemap(int unit, int queWan, int queRemap)
{
    int rc = 0, curWan = 0, curRemap = 0;

    if (queWan == -1 || queRemap == -1)
    {
        rc = ethswctl_quemap_call(unit, &curWan, &curRemap, 0);
    }

    if (queWan == -1 && queRemap == -1)
    {
        queue_map_print(curWan, curRemap);
        return rc;
    }
    else if (queWan == -1)
    {
        if (is_quemap_valid(curWan, queRemap) == 0)
        {
            fprintf(stderr, "Mismatching Current WAN queue map and Queue remapping:\n"
                            "Current Wan Queue: 0x%01x, New Queue Remapping: 0x%08x\n",
                            curWan, queRemap);
            return -1;
        }
    }
    else if (queRemap == -1)
    {
        if (is_quemap_valid(queWan, curRemap) == 0)
        {
            fprintf(stderr, "Mismatching of New WAN queue map and current Queue remapping:\n"
                            "New Wan Queue: 0x%01x, Current Queue Remapping: 0x%08x\n",
                            queWan, curRemap);
            return -1;
        }
    }
    else
    {
        if (is_quemap_valid(queWan, queRemap) == 0)
        {
            fprintf(stderr, "Mismatching of New WAN queue map and New Queue remapping:\n"
                            "New Wan Queue: 0x%01x, New Queue Remapping: 0x%08x\n",
                            queWan, queRemap);
            return -1;
        }
    }

    rc = ethswctl_quemap_call(unit, &queWan, &queRemap, 1);
    queue_map_print(queWan, queRemap);

    return rc;
}

int ethswctl_quemon_op(int unit, int port, int queue, int type, int *val)
{
    int ret_val = 0, p = 0, q = 0, t, pmap,
        queCache[QUE_MON_MAX_TYPES] = {0}, portCache[QUE_MON_MAX_TYPES] = {0};    /* Cache data for Bit Map data */
    static char *fc_type_name[QUE_MON_MAX_TYPES] = {
        "QueCurCount",
        "QuePeakCount",
        "SysTotalPeakCount",
        "SysTotalCurCount",

        "PortPeakRxBuffer", 
        "QueFinalCongestedStatus", 
        "PortPauseHistory",
        "PortQuantumPauseHistory", 

        "PortRxBasedPauseHistory",
        "PortRxBufferErrorHitory",
        "QueCongestedStatus", 
        "QueTotalCongestedStatus"
    };

    static char *fc_que_stat_name[] = {
        "Below HW Reserved", "Above HW Reserved and Not In Pause", 
        "Above Hysteresis and In Pause", 
        "Above Drop"};

    enum {
        QueMonTypeSys,
        QueMonTypePort,
        QueMonTypePortBits,
        QueMonTypeQue,
        QueMonTypeQueBits,
    };

    static int queMonType[QUE_MON_MAX_TYPES] = {
        QueMonTypeQue, QueMonTypeQue, QueMonTypeSys, QueMonTypeSys,
        QueMonTypePort, QueMonTypeQueBits, QueMonTypePortBits, QueMonTypePortBits,
        QueMonTypePortBits, QueMonTypePortBits, QueMonTypeQueBits, QueMonTypeQueBits,
    };

    pmap = get_switch_pmap(unit) | (1<<SF2_IMP0_PORT) | (1<<SF2_WAN_IMP1_PORT);

    for(t = type==-1? 0: type; t < QUE_MON_MAX_TYPES; t++) {
        if (type == -1 && t == 0) printf("==========================================================================\n");
        if (queMonType[t] != QueMonTypeSys) continue;
        if((ret_val = ethswctl_quemon_get(unit, p, q, t, val)) != 0) continue;
        printf("Type:%d-%-32s: 0x%04x (%d)\n",
                t, fc_type_name[t], *val, *val);
        if(type != -1) break;
    }
    if (type == -1) printf("==========================================================================\n");
        
    for( p = port==-1? 0: port; p <= SF2_IMP0_PORT; p++) {
        if((pmap & (1<<p)) == 0) continue;

        printf("Port %d:\n", p);
        for(t = type==-1? 0: type; t < QUE_MON_MAX_TYPES; t++) {
            if (queMonType[t] == QueMonTypePort) {
                ret_val = ethswctl_quemon_get(unit, p, q, t, val);
                if(ret_val != 0) continue;
                printf(" Type:%d-%-32s: 0x%04x (%d)\n", t, fc_type_name[t], *val, *val);
            }
            else if (queMonType[t] == QueMonTypePortBits) {
                if (p != 0 || port != -1) {
                    ret_val = ethswctl_quemon_get(unit, p, q, t, &portCache[t]);
                    if(ret_val != 0) continue;
                }
                *val = (portCache[t] >> p) & 1;
                printf(" Type:%d-%-32s: %s\n", t, fc_type_name[t], *val? "Yes": "No");
            }
            else continue;

            if(type != -1) break;
        }
        printf("--------------------------------------------------------------------------\n");
        
        for(q = queue==-1? 0: queue; q < SF2_MAX_QUEUES; q++) {
            for(t = type==-1? 0: type; t < QUE_MON_MAX_TYPES; t++) {
                if (queMonType[t] == QueMonTypeQue) {
                    ret_val = ethswctl_quemon_get(unit, p, q, t, val);
                    if(ret_val != 0) continue;
                }
                else if (queMonType[t] == QueMonTypeQueBits) {
                    if (q == 0 || queue != -1) {
                        ret_val = ethswctl_quemon_get(unit, p, q, t, &queCache[t]);
                        if(ret_val != 0) continue;
                    }
                    *val = (queCache[t] >> (q*2)) & 3;
                }
                else continue;

                printf("Queue %d, Type:%2d-%-28s: 0x%x:(%d)", q, t, fc_type_name[t], *val, *val);
                if (queMonType[t] == QueMonTypeQueBits) printf(" - %s", fc_que_stat_name[*val]);
                printf("\n");
                if(type != -1) break;
            }
            if(queue != -1) break;
            if(q < 7) printf("--------------------------------------------------------------------------\n");
        }
        if (port != -1) break;
        printf("==========================================================================\n");
    }
    return 0;
}

#if defined(HAS_SF2)
int ethswctl_maclmt_op(int unit, int port, int type, int *val)
{
    int ret_val = 0, p = 0, pmap;

    static char *maclmt_action[] = {
        "0=incOvrLmtPktCnt + forward", "1=incOvrLmtPktCnt + drop", 
        "2=incOvrLmtPktCnt + copy to CPU", "3=incOvrLmtPktCnt + redirect to CPU"
    };
    pmap = get_switch_pmap(unit) | (1<<SF2_IMP0_PORT);

    if (PORT_LIMIT_EN <= type  && type < MACLMT_MAX_TYPES) {    // set operation
        ret_val = bcm_port_maclmt_set(unit, port, type, val);
    } else if ( type == -1) {                                   // get operation
        int enable = 0, limit = 0, action = 0, learned = 0, pkt_cnt = 0;
        for (p = (port==-1) ? 0 : port; p <= SF2_IMP0_PORT; p++) {
            if ((pmap & 1<< p) == 0) continue;
            if ((ret_val = bcm_port_maclmt_get(unit, p, PORT_LIMIT_EN, &enable)) != 0 ||
                (ret_val = bcm_port_maclmt_get(unit, p, PORT_LIMIT, &limit)) != 0 ||
                (ret_val = bcm_port_maclmt_get(unit, p, PORT_ACTION, &action)) != 0 ||
                (ret_val = bcm_port_maclmt_get(unit, p, PORT_LEARNED_COUNT, &learned)) != 0 ||
                (ret_val = bcm_port_maclmt_get(unit, p, PORT_OVER_LIMIT_PKT_COUNT, &pkt_cnt)) != 0) {
                printf("Error getting port attribute %d\n", ret_val);
                return ret_val;
            }
            printf("port %d %s limit=[%d MACs] ovrLmtAction=[%s] learned=[%d MACs] ovrLmtCnt=[%d pkt]\n", p, enable? "enable ":"disable", limit, maclmt_action[action], learned, pkt_cnt);
            if (port !=-1) break;
        }
        if ((ret_val = bcm_port_maclmt_get(unit, port, GLOBAL_LIMIT, &limit)) !=0 ||
            (ret_val = bcm_port_maclmt_get(unit, port, GLOBAL_LEARNED_COUNT, &learned)) !=0) {
            printf("Error getting global attribute %d\n", ret_val);
            return ret_val;
        }
        printf(" global limit=[%d MACs] learned=[%d MACs]\n", limit, learned);
    }
    
    return ret_val;
}

#define VLAN_CTRL 1
static int ethswctl_control_get(int unit, int type, unsigned int *val)
{
    int ret_val = 0;

    ret_val = bcm_switch_control_get(unit, type, (int *)val);
    if (ret_val != 0) {
        printf("bcm_switch_control_get failed\n");
        return ret_val;
    }

    if (type == VLAN_CTRL) {
        if (*val == 0) {
            printf("802.1Q VLAN DISABLED\n");
        } else if ( *val == 1){
            printf("802.1Q VLAN ENABLED, Shared VLAN learning mode.\n");
        } else if ( *val == 2){
            printf("802.1Q VLAN ENABLED, Individual VLAN learning mode.\n");
        }
    } else {
        printf("The Buffer Control Val = 0x%04x\n", (unsigned short)(*val));
        if ( (*val) & BCM_SWITCH_TOTAL_DROP) {
            printf("    Total Drop is Enabled\n");
        } else {
            printf("    Total Drop is Disabled\n");
        }
        if ((*val) & BCM_SWITCH_TOTAL_PAUSE) {
            printf("    Total Pause is Enabled\n");
        } else {
            printf("    Total {Pause is Disabled\n");
        }
        if ((*val) & BCM_SWITCH_TXQ_DROP) {
            printf("    Tx Queue Drop is Enabled\n");
        } else {
            printf("    Tx Queue Drop is Disabled\n");
        }
        if ((*val) & BCM_SWITCH_TXQ_PAUSE) {
            printf("    Tx Queue Pause is Enabled\n");
        } else {
            printf("    Tx Queue Pause is Disabled\n");
        }
    }

    return ret_val;
}
#endif //HAS_SF2

int ethswctl_flow_control_get(int unit, int type __attribute__((unused)), unsigned int *val)
{
    int ret_val = 0;

    ret_val = bcm_switch_control_get(unit, bcmSwitchBufferControl, (int *)val);
    if (ret_val != 0) {
        printf("bcm_switch_control_get failed\n");
        return ret_val;
    }
    printf("The Flow Control modes Val = 0x%04x\n", (unsigned short)(*val));
    printf("    %s Flow control\n", ((*val) & (1 << bcmSwitchFcMode))? "Port": "Global");
    printf("    %s based Flow control\n", ((*val) & (1 << bcmSwitchTxBasedFc))? "Tx": "Rx");
    printf("    Switch TxQ Pause is %s\n", ((*val) & (1 << bcmSwitchTxQpauseEn))?
                                                 "Enabled": "Disabled");
    printf("    Switch TxQ Pause Imp0 is %s\n", ((*val) & (1 << bcmSwitchTxQpauseEnImp0))?
                                                 "Enabled": "Disabled");
    printf("    Switch TxQ Drop is %s\n", ((*val) & (1 << bcmSwitchTxQdropEn))?
                                                 "Enabled": "Disabled");
    printf("    Switch Tx Total Pause is %s\n", ((*val) & (1 << bcmSwitchTxTotPauseEn))?
                                                 "Enabled": "Disabled");
    printf("    Switch Tx Total Pause Imp0 is %s\n", ((*val) & (1 << bcmSwitchTxTotPauseEnImp0))?
                                                 "Enabled": "Disabled");
    printf("    Switch Tx Total Drop is %s\n", ((*val) & (1 << bcmSwitchTxTotdropEn))?
                                                 "Enabled": "Disabled");
    printf("    Queue based Pause is %s\n", ((*val) & (1 << bcmSwitchQbasedpauseEn))?
                                                 "Enabled": "Disabled");
    return 0;
}

int ethswctl_flow_control_set(int unit, int port, int type, unsigned int val)
{

    // type is  bcm_switch_fc_t
    type =  ((port == 8) && (type == bcmSwitchTxQpauseEn))? bcmSwitchTxQpauseEnImp0: type;
    type =  ((port == 8) && (type == bcmSwitchTxTotPauseEn))? bcmSwitchTxTotPauseEnImp0: type;
    return bcm_switch_control_setX(unit, bcmSwitchBufferControl, (bcm_switch_fc_t)type, (int)val);
}

int ethswctl_acb_cfg_get(int unit, int queue, int type)
{
    int ret_val = 0;
    acb_q_params_t val;
    ret_val = bcm_acb_cfg_get(unit, queue, type, (void *)&val);
    if (ret_val != 0) {
        printf("bcm_acb_cfg_get() failed\n");
        return ret_val;
    }
    switch (type) {
        case acb_en:
            printf("ACB is %s\n", val.acb_en? "Enabled": "Disabled");
            break;
#if defined(ACB_ALGORITHM2)
        case acb_eop_delay:
            printf("ACB EOP Delay is %d\n", val.eop_delay);
            break;
        case acb_flush:
            printf("ACB Queue flush is %d\n", val.flush);
            break;
        case acb_algorithm:
            printf("ACB Algorithm is %d\n", val.algorithm);
            break;
#endif
        case acb_tot_xon_hyst:
            printf("ACB Total Xon Hysteresis is %d\n", val.total_xon_hyst);
            break;
        case acb_xon_hyst:
            printf("ACB Xon Hysteresis is %d\n", val.xon_hyst);
            break;
        case acb_q_pessimistic_mode:
            printf("ACB q pessimistic mode is %s\n", val.acb_queue_config.pessimistic_mode? "Enabled": "Disabled");
            break;
        case acb_q_total_xon_en:
            printf("ACB q Total Xon is %s\n", val.acb_queue_config.total_xon_en? "Enabled": "Disabled");
            break;
        case acb_q_xon_en:
            printf("ACB q Xon is %s\n", val.acb_queue_config.xon_en? "Enabled": "Disabled");
            break;
        case acb_q_total_xoff_en:
            printf("ACB q Total Xoff is %s\n", val.acb_queue_config.total_xoff_en? "Enabled": "Disabled");
            break;
        case acb_q_pkt_len:
            printf("ACB q pkt len is %d Buffers\n", val.acb_queue_config.pkt_len);
            break;
        case acb_q_tot_xoff_thresh:
            printf("ACB q Total Xoff Threshold is %d Buffers\n", val.acb_queue_config.total_xoff_threshold);
            break;
        case acb_q_xoff_thresh:
            printf("ACB q Xoff Threshold is %d Buffers\n", val.acb_queue_config.xoff_threshold);
            break;
#if defined(ACB_ALGORITHM2)
        case acb_q_pkts_in_flight:
            printf("ACB q in flight is %d\n", val.pkts_in_flight);
            break;
#endif
        case acb_parms_all:
            printf("ACB is %s\n", val.acb_en? "Enabled": "Disabled");
            printf("ACB Total Xon Hysteresis is %d\n", val.total_xon_hyst);
            printf("ACB Xon Hysteresis is %d\n", val.xon_hyst);
            printf("ACB q %d, pessimistic mode is %s\n", queue,
                               val.acb_queue_config.pessimistic_mode? "Enabled": "Disabled");
            printf("ACB q %d, Total Xon is %s\n", queue,
                               val.acb_queue_config.total_xon_en? "Enabled": "Disabled");
            printf("ACB q %d, Xon is %s\n", queue,
                               val.acb_queue_config.xon_en? "Enabled": "Disabled");
            printf("ACB q %d, Total Xoff is %s\n", queue,
                               val.acb_queue_config.total_xoff_en? "Enabled": "Disabled");
            printf("ACB q %d, pkt len is %d Buffers\n", queue,
                               val.acb_queue_config.pkt_len);
            printf("ACB q %d, Total Xoff Threshold is %d Buffers\n", queue,
                               val.acb_queue_config.total_xoff_threshold);
            printf("ACB q %d, Xoff Threshold is %d Buffers\n", queue,
                               val.acb_queue_config.xoff_threshold);
#if defined(ACB_ALGORITHM2)
            printf("ACB EOP Delay is %d\n", val.eop_delay);
            printf("ACB Queue flush is %d\n", val.flush);
            printf("ACB Algorithm is %d\n", val.algorithm);
            printf("ACB q in flight is %d\n", val.pkts_in_flight);
#endif
            break;
    }
    return 0;
}

