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

#ifndef _ETHSWCTL_H_
#define _ETHSWCTL_H_

#include "ethswctl_api.h"

typedef unsigned char u8;
typedef unsigned int u32;
typedef unsigned long long u64;

#define ETHSWCTL_VERSION "0.0.2"
#define ETHSWCTL_RELDATE "January 27, 2009"
#define ETHSWCTL_NAME    "ethswctl"
static char *version =
ETHSWCTL_NAME ".c:v" ETHSWCTL_VERSION " (" ETHSWCTL_RELDATE ")\n"
"o Pratapa Reddy Vaka (pvaka@broadcom.com).\n";

#define cpu_to_le64(x) (u64)__cpu_to_le64((u64)(x))
#define le64_to_cpu(x) (u64)__le64_to_cpu((u64)(x))

/*! 
\addtogroup ethswctl
@{
*/
/*! Devices: all \showinitializer \n OP-::ETHSWSWITCHING */
#define CMD_hwswitching     \
"    ethswctl {-c|--command} hw-switching {-o|--operation} <enable|disable>"                                            \
"\n"
/*! Devices: all \showinitializer \n OP-::ETHSWSOFTSWITCHING */
#define CMD_softswitch      \
"    ethswctl {-c|--command} softswitch [-i] <if_name> [-o] <enable|disable>"                                           \
"\n"
/*! Devices: all \showinitializer \n OP-::ETHSWDUMPMIB */
#define CMD_mibdump         \
"    ethswctl {-c|--command} mibdump [-n <unit>] {-p|--port} <port> {-a|--all} {-r}\n"                                       \
"          To dump ports on entire switch specify -n without -p, to dump all ports don't specify -n -p\n"                 \
"          Specify -r to reset counters after read"                 \
"\n"
/*! Devices: all \showinitializer \n OP-::ETHSWPORTPAUSECAPABILITY */
#define CMD_pause               \
"    ethswctl {-c|--command} pause [-n <unit>] -p <port> [-v <val>]\n"                                                  \
"          val = 0-None, 1-Auto, 2-Both, 3-Tx only, 4-Rx only,\n"                                                       \
"                        5-PFC Both, 6-PFC Tx, 7-PFC Rx\n"
/*! Devices: all \showinitializer \n OP-::ETHSWPORTIPG */
#define CMD_ipg               \
"    ethswctl {-c|--command} ipg [-n <unit>] -p <port> [-v <val>]\n"                                           \
"\n"
/*! Devices: all \showinitializer \n OP-::ETHSWPORTTRAFFICCTRL */
#define CMD_portctrl                \
"    ethswctl {-c|--command} portctrl {-i} <if_name> [-v] <enable = 1 | disable = 0 (default if not specified)>"                                      \
"\n"
/*! Devices: all \showinitializer \n OP-::ETHSWPORTLOOPBACK */
#define CMD_portloopback            \
"    ethswctl {-c|--command} portloopback [-n <unit>] {-p|--port} <port[.sub_port]> [-v <val>] [-s <speed>]\n"          \
"          val:  1-Enable, 0-Disable\n"                                                                                 \
"          speed: speed in the Mbps; If omitted, maximum interface speed will be used\n"                                \
"          sub_port for -p: needed if PHY is behind a crossbar with multiple member ports\n"
/*! Devices: all \showinitializer \n OP-::ETHSWMACLOOPBACK */
#define CMD_macloopback            \
"    ethswctl {-c|--command} macloopback [-n <unit>] {-p|--port} [-v <val>]\n"                                          \
"          val:  0-Disable, 1-Local, 2-Remote, 3-Both\n"
/*! Devices: all \showinitializer \n OP-::ETHSWPHYLOOPBACK */
#define CMD_phyloopback            \
"    ethswctl {-c|--command} phyloopback [-n <unit>] {-p|--port} [-v <val>]\n"                                          \
"          val:  0-Disable, 1-Local, 2-Remote, 3-Both\n"
/*! Devices: all \showinitializer \n OP-::ETHSWPHYMODE */
#define CMD_phymode                 \
"    ethswctl {-c|--command} phymode [-n <unit>] {-p|--port} <port> [-y <speed>] [-z <duplex>]\n"                       \
"          speed = 0-auto, 100000, 50000, 25000, 10000, 5000, 2500, 1000, 100, 10\n"                                                          \
"          duplex: 0-halfduplex, 1-fullduplex\n"
/*! Devices: all \showinitializer \n OP-::ETHSWTEST1 */
#define CMD_test                    \
"    ethswctl {-c|--command} test -t <type>\n"                                                                     \
"          type = 2-Reset MIB\n"
/*! Devices: all \showinitializer \n OP-::ETHSWSTATPORTCLR */
#define CMD_clearstats                    \
"    ethswctl {-c|--command} clearstats -i <interface>\n"
/*! Devices: SF2 based, 6855, 63146 \showinitializer \n OP-::ETHSWDOSCTRL */
#if defined(HAS_SF2)
#define CMD_dosctrl                 \
"    ethswctl {-c|--command} dosctrl [-n <unit>] -v <value>\n"                                                          \
"          <value> = 1-IP_LAN, 2-TCP_BLAT, 3-UDP_BLAT, 4-TCP_NULL\n"                                                    \
"                    5-TCP_XMAS, 6-TCP_SYNFIN, 7-TCP_SYNERR, 8-TCP_SHORTHDR\n"                                          \
"                    9-TCP_FRAGERR, 10-ICMPv4_FRAG, 11-ICMPv6_FRAG, 12-ICMPv4_LONGPING\n"                               \
"                    13-ICMPv6_LONGPING, 14-DOS_LRN\n"
#else
#define CMD_dosctrl                 \
"    ethswctl {-c|--command} dosctrl [-n <unit>] -v <value>\n"                                                          \
"          <value> = 1-IP_LAN, 2-TCP_BLAT, 3-UDP_BLAT, 4-TCP_NULL\n"                                                    \
"                    5-TCP_XMAS, 6-TCP_SYNFIN, 7-TCP_SYNERR, 8-TCP_SHORTHDR\n"                                          \
"                    9-TCP_FRAGERR, 10-ICMPv4_FRAG, 11-ICMPv6_FRAG, 12-ICMPv4_LONGPING\n"                               \
"                    13-ICMPv6_LONGPING\n"
#endif
/*! Devices: SF2 based \showinitializer \n OP-::ETHSWSNOOPCTRL */
#define CMD_snoopctrl               \
"    ethswctl {-c|--command} snoopctrl [-n <unit>] -v <value>\n"                                                        \
"              -h to see bit field definitions\n"
/*! Devices: all \showinitializer \n OP-::ETHSWLINKSTATUS */
#define CMD_setlinkstatus           \
"    ethswctl {-c|--command} setlinkstatus [-n <unit>] -p port -x linkstatus -y speed -z duplex\n"                      \
"          speed = 10-10Mbps, 100-100Mbps, 1000-1000Mbps\n"

/*! Devices: all \showinitializer \n ioctl-SIOCSWANPORT */
#define CMD_wan                     \
"    ethswctl {-c|--command} wan [ -i if_name -o <enable|disable> ]"                                                    \
"\n"
/*! Devices: all \showinitializer \n ioctl-SIOCIFREQ_EXT-::SIOCGPORTWANONLY */
#define CMD_getwanonly                     \
"    ethswctl {-c|--command} getwanonly"                                                                                \
"\n"
/*! Devices: all \showinitializer \n ioctl-SIOCIFREQ_EXT-::SIOCGPORTWANPREFERRED */
#define CMD_getwanpreferred                     \
"    ethswctl {-c|--command} getwanpreferred"                                                                           \
"\n"
/*! Devices: all \showinitializer \n ioctl-SIOCIFREQ_EXT-::SIOCGPORTLANONLY */
#define CMD_getlanonly                     \
"    ethswctl {-c|--command} getlanonly"                                                                                \
"\n"
/*! Devices: all \showinitializer \n ioctl-SIOCIFREQ_EXT-::SIOCGPORTLANWAN */
#define CMD_getlanwan                     \
"    ethswctl {-c|--command} getlanwan"                                                                                \
"\n"
/*! Devices: all \showinitializer \n ioctl-SIOCIFREQ_EXT-::SIOCGPORTLANALL */
#define CMD_getlanall                     \
"    ethswctl {-c|--command} getlanall"                                                                                \
"\n"
/*! Devices: all \showinitializer \n OP-::ETHSWPORTRXRATE */
#define CMD_rxratectrl              \
"    ethswctl {-c|--command} rxratectrl [-n <unit>] -p port [-x limit-kbps -y burst-kbits]\n"                           \
"          if -y 0, the Rx rate control will be disabled, thus no rate limitation\n"

/*! Devices: SF2 based; use ::CMD_txratectrl syntax for all other 
\showinitializer \n OP-::ETHSWPORTTXRATE */
#define CMD_txratectrl_sf2          \
"    ethswctl {-c|--command} txratectrl [-n <unit>] -p port [ -q <queue>  -T <pkt or byte>] [-x <limit> -y <burst>]\n"  \
"          specify -q if configuring per q\n"                                                                           \
"          specify -T 1 if packet mode shaper, or it is Byte mode\n"                                                    \
"          limit: kbps units in Byte mode, pps in Packet mode\n"                                                        \
"          burst: kbits units in Byte mode, 1 pkt in Packet mode\n"
/*! Devices: all except SF2 based; use ::CMD_txratectrl_sf2 syntax for SF2 based 
\showinitializer \n OP-::ETHSWPORTTXRATE */
#define CMD_txratectrl              \
"    ethswctl {-c|--command} txratectrl [-n <unit>] -p port [-x limit-kbps -y burst-kbits]"                             \
"\n"
/*! Devices: SF2 based; use ::CMD_cosqpriomethod syntax for all other 
\showinitializer \n OP-::ETHSWCOSPRIORITYMETHOD */
#define CMD_cosqpriomethod_sf2      \
"    ethswctl {-c|--command} cosqpriomethod [-n <unit>] [-p port] -t <pkt_type_mask> [-v <val>] [-b]\n"                 \
"          pkt_type_mask = 0x4-Static DA MAC, 0x2-Priority Tagged, 0x1-ipv4/6, 8-All Types\n"                           \
"             Note: 0x7 means a frame with Da in ARL, Tagged and IPv4, but not All Type\n"                              \
"          val = 0-PORT_QOS, 1-MAC_QOS, 2-8021P_QOS, 3-DIFFSERV_QOS\n"                                                  \
"              When pkt_type_mask is not 8(All Type), <val>'s bit 17 is used to enable/disable this QoS\n"              \
"              When pkt_type_mask is 8(All Type), val's low 16 bits contains 8 TC Select for 8 packet\n"                \
"                  type combination, bit16-24 contains 8 enable bits to enable/disable the QoS\n"                       \
"          -b: Disable specifc QoS of a port(For 8021P_QOS and DIFFSERV_QOS)\n"
/*! Devices: all except SF2 based; use ::CMD_cosqpriomethod_sf2 syntax for SF2 based 
\showinitializer \n OP-::ETHSWCOSPRIORITYMETHOD */
#define CMD_cosqpriomethod          \
"    ethswctl {-c|--command} cosqpriomethod [-n <unit>] -p port [-v <val>]\n"                                           \
"          val = 0-PORT_QOS, 1-MAC_QOS, 2-8021P_QOS, 3-DIFFSERV_QOS\n"
/*! Devices: SF2 based; use ::CMD_cosqsched syntax for all other 
\showinitializer \n OP-::ETHSWCOSSCHED */
#define CMD_cosqsched_sf2           \
"    ethswctl {-c|--command} cosqsched [-n <unit>] -p <port> [-v <val>] [-t <sp_queues>] [ -T <deficit_rr>]\n"          \
"          [ -j <qweight0_7_array> ]\n"                                                                                  \
"          [ [-o <which_queues>] -x <weight1> -y <weight2> -z <weight3> -w <weight4> ]\n"                               \
"          val = 0-SP, 1-WRR\n"                                                                                         \
"          sp_queues: number of SP queues between 1 and 4; Default All queues\n"                                        \
"          deficit_rr = 0- Weighted round robin, 1-Deficit Round Robin\n"                                               \
"          qweight0_7_array = w0:w1..., for example -j 2:3 specify weights for q0,q1, equivalent of -o\n"               \
"          which_queues = 'lower', weights for queue 0..3\n"                                                            \
"                         'upper', weights for queue 4..7\n"                                                            \
"                          Default 'lower'\n"
/*! Devices: all except SF2 based; use ::CMD_cosqsched_sf2 syntax for SF2 based 
\showinitializer \n OP-::ETHSWCOSSCHED */
#define CMD_cosqsched               \
"    ethswctl {-c|--command} cosqsched -v [val] -t <sp_endq> -w <weight1> -x <weight2>\n"                               \
"               -y <weight3> -z <weight4>\n"                                                                            \
"          val = 0-SP, 1-WRR, 2-COMBO\n"                                                                                \
"          sp_endq: Queue where SP scheduling ends. Valid only for COMBO\n"

/*! devices: SF2 based \showinitializer \n OP-::ETHSWCONTROL */
#define CMD_swctrl          \
"    ethswctl {-c|--command} swctrl [-n <unit>] {-t|--type} <type> [{-v|--value} <val>]\n"                              \
"          type = 0-BUFF_CTRL; val = 1-TXQ_PAUSE_EN, 2-TXQ_DROP_EN, 4-TOT_PAUSE_EN, 8-TOT_DROP_EN\n"                    \
"                 1-8021Q_CTRL; val = 0-DISABLE, 1-ENABLE, Shared VLAN learning, 2-ENABLE, Individual VLAN learning\n"
/*! devices: SF2 based \showinitializer \n OP-::ETHSWPRIOCONTROL */
#define CMD_swprioctrl      \
"    ethswctl {-c|--command} swprioctrl [-m mode] [{-q|--priority} <prio>] [-l <maxStreams>]\n"                         \
"               [{-t|--type} <type>] [{-v|--value} <val>] [-d <ques_per_port>] [-n <unit>] [-p <port>]\n"               \
"               Queue Threshold Configuration Command\n"                                                                \
"          mode = 0-Dynamic Mode: Queue Thresholds are configured by Ethernet driver\n"                                 \
"                         based on WAN queue map and link up port number dynamically.\n"                                \
"                         see ethswctl -c quemap for reference\n"                                                       \
"                 1-Static Mode: Queue thresholds are configured by Ethernet driver\n"                                  \
"                         based on WAN queue map and total port number.\n"                                              \
"                         No reconfiguration based on port link up and down.\n"                                         \
"                 2-Manual Mode: Queue thresholds are configured manually\n"                                            \
"          type = 0-TXQ_RESERVE, 1-TXQ_HI_HYS), 2-TXQ_HI_PAUSE\n"                                                       \
"                 3-TXQ_HI_DROP, 4-TOT_HYST, 5-TOT_PAUSE, 6-TOT_DROP\n"                                                 \
"          maxStreams: Max stream number with best system balanced results under\n"                                     \
"                 Dynamic or Static mode, -1 to set it back to default value\n"
/*! devices: SF2 based \showinitializer \n OP-::ETHSWCONTROL */
#define CMD_swflowctrl      \
"    ethswctl {-c|--command} swflowctrl [-n <unit>] -p <port> {-t|--type} <type> [{-v|--value} <val>]\n"                \
"          type = 0-FC_MODE val=(0-Global, 1-per port)\n"                                                               \
"                 1-TX_BASED_FC, 2-TXQ_PAUSE_EN, 3-TXQ_DROP_EN, 4-TOT_PAUSE_EN\n"                                       \
"                 5-TOT_DROP_EN, 6-QBASED_PAUSE, val=1-ENABLE, 0-DISABLE\n"
/*! devices: SF2 based \showinitializer \n OP-::ETHSWQUEMAP */
#define CMD_quemap          \
"    ethswctl {-c|--command} quemap [-v <WAN Queue Bit Map>] [-q <Ethernet Driver Queue Remapping Map>]\n"              \
"         Get or Set port WAN Queue Bit Map and WAN Queue Mapping Bit Map\n"                                            \
"         <WAN Queue Bit Map>: Each bit of total 8 bits, represents the queue\n"                                        \
"                configured for WAN traffic with more buffer allocated than\n"                                          \
"                the rest queues configured for LAN traffic\n"                                                          \
"         <Ethernet Driver Queue Remapping Bit Map>: Each 4 bits represents the queue number\n"                         \
"                to be mapped to. The 4 bit position represent the queue\n"                                             \
"                number to be mapped from. Ex. -q 0x76543255 means queu 0 and 1\n"                                      \
"                will be both remapped queue 5 by Ethernet driver.\n"                                                   \
"          Note: The two parameters above need to match each other or configuration will\n"                             \
"                be rejected. Ex. -v 0x02 -q 0x11111111 will be accepted, but\n"                                        \
"                -v 0x02 -q 0x11110000 will be rejected. since queue 0 is not WAN queue.\n"                             \
"                Additional Ex. -v 0xaa -q 0x77553311 maps WAN Q 7,6,5,4,3,2,1,0 to Q 7,7,5,5,3,3,1,1.\n"
/*! devices: SF2 based \showinitializer \n OP-::ETHSWQUEMON */
#define CMD_quemon          \
"    ethswctl {-c|--command} quemon [-n <unit>] -p <port> [{-q|-queue} <queue#>]\n"                                     \
"           [{-t|--type} <type>], [{-v|--value} <val>]\n"                                                               \
"        type = 0-QueCurCount, 1-QuePeakCount, 2-SysTotalPeakCount, 3-SysTotalCurCount\n"                               \
"               4-PortPeakRxBuffer, 5-QueFinalCongestedStatus, 6-PortPauseHistory,\n"                                   \
"               7-PortQuantumPauseHistory, 8-PortRxBasedPauseHistory,\n"                                                \
"               9-PortRxBufferErrorHitory, 10-QueCongestedStatus, 11-QueTotalCongestedStatus\n"                         \
"             * Non parameter means all values applied(ex. (no -q)=(all eight queues)).\n"                              \
"             * All counters are in 256byte page unit.\n"                                                               \
"             * The Peak and History value are read-cleared, thus display values from last command.\n"
/*! devices: SF2 based \showinitializer \n OP-::ETHSWACBCONTROL */
#define CMD_acb_cfg         \
"    ethswctl {-c|--command} acb_cfg {-t|--type} <type> [ -q queue] [{-v|--value} <val>]\n"                             \
"          type = 0-read all; 1-acb_en; 2-eop_delay; 3-que_flush; 4-algorithm;\n"                                       \
"                 5-total_xon_hyst 256B unit; 6-queue_xon_hyst 256B unit; 7-pessimistic_mode;\n"                        \
"                 8-total_xon_en; 9-xon_en; 10-total_xoff_en; 11-pkt_len, 1..36;\n"                                     \
"                 12-total_xoff_thresh 256B unit; 13-xoff_thresh 256Bytes unit; 14-pkts_in_flight;\n"                   \
"                 100-dump peak usages for all queues\n"                                                                \
"                 Setting 4-Algorithm will set multiple fields to default values for that algorithm.\n"
/*! devices: SF2 based \showinitializer \n OP-::ETHSWMACLMT */
#define CMD_maclmt          \
"    ethswctl {-c|--command} maclmt [-n <unit>] -p <port> [-t <type>] [-v <val>]\n"                                     \
"        type = 0-portLimitEnable, 1-portLimit, 2-portAction, 3-portlearnedCnt, 4-portOvrLimitPktCnt,\n"                \
"                5-portRstOvrLimitPktCnt,6-globalLimit, 7-globalLearnedCnt, 8-globalRstOvrLimitPktCnt\n"                \
"        * no parameter - dump mac limit config/stat for all ports\n"                                                   \
"        * type 2-portAction after exceeding limit: 0-normal forward, 1-drop, 2-copy to cpu, 3-forward to cpu only\n"
/*! devices: SF2 based with CFP (63158) \showinitializer \n OP-::ETHSWCFP */
#define CMD_cfp             \
"    ethswctl {-c|--command} cfp <Operations> [<Position>] <Matching Conditions> <Actions>\n"                           \
"          ----------------------- <Operations> ---------------------------------------------------------\n"            \
"          --read                      : Read cfp rules.\n"                                                             \
"          --add                       : Add a rule to the top of rules.\n"                                             \
"          --append                    : Append a rule to the end of rules.\n"                                          \
"          --insert                    : Insert a rule in front of a specified rule.\n"                                 \
"                                        --priority and --index are mandatory for this operation.\n"                    \
"          --delete                    : Delete a single CFP rule. --priority and --index are mandatory.\n"             \
"          --delete_all                : Delete multiple CFP rules.\n"                                                  \
"                                      : If --index omitted, all rules of the priority will be deleted.\n"              \
"                                      : If --priority omitted, rules of all priorities will be deleted.\n"             \
"                                      : If both --priority and --index omitted, all rules will be deleted.\n"          \
"          ----------------------- <Positions> -------------------------------------------------------------\n"         \
"          --priority <0-2>            : Priority Group 0-2; 2 is the highest; 0 is the lowest priority.\n"             \
"                                        Priority group has higher priority than rule index (0-255) inside\n"           \
"                                        a priority group. If this option is omitted, for --read operation,\n"          \
"                                        all priority groups will be displayed; for non --read operation,\n"            \
"                                        priority 0 will be used.\n"                                                    \
"          --index <0-255>             : The priority index inside a priority group, index 0 has the highest\n"         \
"                                        priority. The operation Insert needs to use this option to specify\n"          \
"                                        insertion index. If omitted for Read op, all entries inside the\n"             \
"                                        group will be displayed.\n"                                                    \
"          ------------------------ <Matching Conditions> ---------------------------------------------------\n"        \
"          * Each condition is followed by a optional mask, if mask is omitted, all bits will be valid\n"               \
"          --spmap <sourcePortMap>             : Frame receiving source port map, if omitted, all ports valid\n"        \
"          --da <hex 6 bytes>,[<mask>]         : Destination MAC address in hex format.\n"                              \
"          --sa <hex 6 bytes>,[<mask>]         : Source MAC address in hex format.\n"                                   \
"          --svlan_tag <0-0xffff>,[<mask>]     : SVLAN(TPID=0x9100) 2 bytes Service Privider VLAN Tag\n"                \
"          --cvlan_tag <0-0xffff>,[<mask>]     : CVLAN(TPID=0x8100) 2 bytes Customer VLAN Tag\n"                        \
"          --l2 <L2_Framing>                   : 0-EthernetII; 1-SNAP Public; 2-LLC; 3-SNAP Private\n"                  \
"          --pppoe <1|0>                       : PPPoE session or not\n"                                                \
"          --etype_sap <0-0xffff>,[<mask>]     : Ethernet Type when L2=EthernetII or SNAP_Public,\n"                    \
"                                                or {DSAP,SSAP} when L2=LLC or SNAP_Private.\n"                         \
"          --l3 <L3_Framing>                   : 0-IPv4, 1-IPv6, 2-Non IP, when omitted, IPv4 will be used\n"           \
"          --dscp <0-0x3f>,[<mask>]            : IP DSCP field\n"                                                       \
"          --ip_protocol <0-255>,[<mask>]      : IP Protocol Number or IPv6 Next Hearder Protocol Number\n"             \
"          --ipsa <IPv4 address>,[<mask>]      : Source IP address.\n"                                                  \
"          --ipda <IPv4 address>,[<mask>]      : Destination IP address.\n"                                             \
"          --tcp_udp_sport <2 byte value>,[<mask>]    : TCP/UDP source port.\n"                                         \
"          --tcp_udp_dport <2 bype value>,[<mask>]    : TCP/UDP destination port.\n"                                    \
"          ----------------------- <Actions> ---------------------------------------------------------------\n"         \
"          --new_dscp_ib <0-0x3f>      : New change in-band traffic's DSCP to a new value\n"                            \
"          --chng_fpmap_ib <1-3>       : Change in-band traffic Forwarding Port Map\n"                                  \
"                                      : 1-Remove DST_MAP from ARL result; 2-Replace ARL result with DST_MAP\n"         \
"                                        3-Add DST_MAP to ARL result\n"                                                 \
"                                        If omitted and --dst_fpmap_ib set, replacement will be performed\n"            \
"          --fpmap_ib <0-0x1ff>        : New in-band Forwarding Port Map used by --chng_fwd_map_ib\n"                   \
"          ----------------------- <Examples> --------------------------------------------------------------\n"         \
"          ethswctl -c cfp --add --da 102233445566 --chng_fpmap_ib 2 --fpmap_ib 0\n"                                    \
"                  # Discard matched DA packets.\n"                                                                     \
"          ethswctl -c cfp --add --ipda 192.168.0.0,255.255.0.0 --chng_fpmap_ib 2 --fpmap_ib 0x108\n"                   \
"                  # force packet with destination IP address 192.168.0.0:255.255.0.0 to port 8 and 3.\n" 
/*! devices: SF2 based \showinitializer \n OP-::ETHSWVLAN */
#define CMD_vlan            \
"    ethswctl {-c|--command} vlan [-n <unit>] {-v|--value} vlan_id {-f|--fwdmap}\n"                                     \
"          fwd_map {-u|-untagmap} untag_map\n"
/*! devices: SF2 based \showinitializer \n OP-::ETHSWPDEFVLAN */
#define CMD_pdefvlan          \
"    ethswctl {-c|--command} pdefvlan [-n <unit>] {-p|--port} <port> [{-v|--value} <val>]\n"                           \
"          val = port default vlan Id (bit11-0) & priority (bit15-13)\n"
/*! devices: SF2 based \showinitializer \n OP-::ETHSWPBVLAN */
#define CMD_pbvlanmap          \
"    ethswctl {-c|--command} pbvlanmap [-n <unit>] {-p|--port} <port> [{-v|--value} <val>]\n"                           \
"          val = port_map; Bits3-0: UNI\n"
/*! devices: SF2 based \showinitializer \n OP-::ETHSWCOSPORTMAP */
#define CMD_cosq               \
"    ethswctl {-c|--command} cosq [-n <unit>] -p <port> -q <priority> -v <txq>\n"                                       \
"          Set Packet reveived at <port> with CoS <priority> to TxQueue number <txq>\n"
/*! devices: SF2 based \showinitializer \n OP-::ETHSWARLACCESS */
#define CMD_arl                 \
"    ethswctl {-c|--command} arl -m mac [-v <vid>] [-x <data>] [-n <unit>]\n"                                           \
"          data: 15:Valid, 14:Static, 13:Age, 12-10:Priority,\n"                                                        \
"                8-0:Port ID for Unicast or Port Bit Map for Multicast\n"                                               \
"                17-16:mode when static 0-fwd_map 1-dropDest 2-dropSrc 3-fwd_map+host\n"                                \
"          <-x 0> <-v vid> will remove the ARL entry in a specific VLAN\n"                                              \
"          <-x 0> <-v -1> will remove ARL entries in all VLANs\n"
/*! devices: SF2 based \showinitializer \n OP-::ETHSWARLACCESS */
#define CMD_arldump               \
"    ethswctl {-c|--command} arldump [-n <unit>]"                                                                       \
"\n"
/*! devices: SF2 based \showinitializer \n OP-::ETHSWARLACCESS */
#define CMD_arlflush               \
"    ethswctl {-c|--command} arlflush [-n <unit>]"                                                                      \
"\n"
/*! devices: SF2 based \showinitializer \n OP-::ETHSWJUMBO */
#define CMD_jumbo                   \
"    ethswctl {-c|--command} jumbo [-n <unit>] {-p|--port} <port>\n"                                                    \
"          [{-v|--value} <0(disable)|1(enable)>]\n"                                                                     \
"          port = 9-ALL, 6-USB, \n"                                                                                     \
"                 4-GPON_SERDES, 3-GMII_2, 2-GMII_1, 1-GPHY_1, 0-GPHY_0\n"
/*! devices: SF2 based \showinitializer \n OP-::ETHSWCOSPIDPRIOMAP */
#define CMD_pid2prio                \
"    ethswctl {-c|--command} pid2prio [-n <unit>] -p <port> [-q <prio>]\n"                                              \
"          Port id based priority (TC)\n"                                                                               \
"          prio is TC value for the port\n"
/*! devices: SF2 based \showinitializer \n OP-::ETHSWCOSPCPPRIOMAP */
#define CMD_pcp2prio                \
"    ethswctl {-c|--command} pcp2prio -v <pcpVal> [-n <unit>] -p <port> [-q <prio>]\n"                                  \
"          <unit> is switch number, Default 0\n"                                                                        \
"          <port>is switch port\n"                                                                                      \
"          <pcpVal> is the 802.1p priority value\n"                                                                     \
"          <prio> is the switch priority\n"
/*! devices: SF2 based \showinitializer \n OP-::ETHSWCOSDSCPPRIOMAP */
#define CMD_dscp2prio               \
"    ethswctl {-c|--command} dscp2prio [-n <unit>] -v <dscpVal> [-q <prio>] >\n"                                        \
"          <dscpVal> is the DSCP value\n"                                                                               \
"          <prio> is the switch priority\n"
/*! devices: SF2 based \showinitializer \n OP-::ETHSWREGACCESS */
#define CMD_regaccess               \
"    ethswctl {-c|--command} regaccess -v offset -l len [-d <data>] [-n <unit>]"                                        \
"\n"
/*! devices: SF2 based devices: SF2 based \showinitializer \n OP-::ETHSWPSEUDOMDIOACCESS */
#define CMD_pmdioaccess             \
"    ethswctl {-c|--command} pmdioaccess -x addr -l len [-d <data>]"                                                    \
"\n"
/*! devices: SF2 based \showinitializer \n OP-::ETHSWINFO */
#define CMD_switchinfo              \
"    ethswctl {-c|--command} switchinfo -v switch_number"                                                               \
"\n"
/*! devices: SF2 based \showinitializer \n OP-::ETHSWPORTSHAPERCFG */
#define CMD_txratecfg               \
"    ethswctl {-c|--command} txratecfg [-n <unit>] -p port [ -q <queue>  ] -t <shaper_mode_mask> -v <val>\n"            \
"          shaper_mode_mask = b0-Enable Shaper,  b1-packet mode else byte mode\n"                                       \
"                             b2-Shaper Blocked, b3-Include IFG (L1 rate) per Port only\n"                              \
"                             b4-Enable AVB mode\n"                                                                     \
"          val = 1-enable, 0-disable\n"
/*! devices: SF2 based \showinitializer \n OP-::ETHSWHWSTP */
#define CMD_hwstp                   \
"    ethswctl {-c|--command} hwstp [-i] <if_name> [-o] <enable|disable>"                                                \
"\n"
/*! devices: SF2 based \showinitializer \n OP-::ETHSWIFSTP */
#define CMD_ifstp                   \
"    ethswctl {-c|--command} ifstp [-i] <if_name> [-o <disabled|blocking|listening|learning|forwarding>]"               \
"\n"
/*! devices: SF2 based \showinitializer \n OP-::ETHSWMIRROR */
#define CMD_mirror                  \
"    ethswctl {-c|--command} mirror -o <enable|disable> [-n <unit>] [-p <mirror_port> -x <ingress_mirror_port_map>\n"   \
"               -y <egress_mirror_port_map> [-z <block_no_mirror_pkts 0|1>]\n"
/*! devices: all \showinitializer \n OP-::ETHSWBONDCHK */
#define CMD_bondchk                   \
"    ethswctl {-c|--command} bondchk -i if_name1 -j if_name2"                                                           \
"\n"
/*! devices: SF2 based \showinitializer \n OP-::ETHSWPORTTRUNK */
#define CMD_trunk                   \
"    ethswctl {-c|--command} trunk [-n <unit>] [ -o <sada|da|sa> ]"                                                     \
"\n"
/*! devices: SF2 based \showinitializer \n OP-::ETHSWPORTSTORMCTRL */
#define CMD_stormctrl               \
"    ethswctl {-c|--command} stormctrl [-n <unit>] -p port [-t pkt_type_mask -x rate -y bucket_size]\n"                 \
"          pkt_type_mask = 0x1(unicast lookup hit), 0x2(multicast lookup hit), 0x4(reserved mac addr 01-80-c2-00-00- 00~2f)\n"  \
"                         0x8(broadcast), 0x10(multicast lookup fail), 0x20(unicast lookup fail)\n"                     \
"          rate = 1~28   (Bit rate = rate*8*1024/125, that is 64Kb~1.792Mb with resolution 64Kb)\n"                     \
"                 29~127 (Bit rate = (rate-27)1024, that is 2Mb~100Mb with resolution 1Mb)\n"                           \
"                 128~240 (Bit rate = (rate-115)*8*1024, that is 104Mb~1000Mb with resolution 8Mb)\n"                   \
"          bucket_size = 0(4K), 1(8K), 2(16K), 3(32K), 4(64K), others(488K) bytes\n"
/*! devices: xPON \showinitializer \n OP-::ETHSWPORTCREATE */
#define CMD_createport              \
"    ethswctl {-c|--command} createport -p <port> -w <is_wan> -i <name>"                                                \
"\n"
/*! devices: xPON \showinitializer \n OP-::ETHSWPORTDELETE */
#define CMD_deleteport              \
"    ethswctl {-c|--command} deleteport [-p <port> | -i <ifname> ]"                                                     \
"\n"
/*! devices: GPON \showinitializer \n OP-::ETHSWPORTMCASTGEMSET */
#define CMD_gponmcastgemset         \
"    ethswctl {-c|--command} gponmcastgemset -p <mcast_gem_idx>"                                                        \
"\n"
/*! devices: 63158 \showinitializer \n bcm_KeepAlive() */
#define CMD_keepalive               \
"    ethswctl {-c|--command} keepalive -x <timeout(sec)> -y <retries> -z <iterations> -v <sleep(sec)>\n"                \
"                         Zero iterations will cause keepalive to run in monitor mode\n"                                \
"                         In monitor mode, keepalive will run every <sleep> seconds (minimum 60).\n"
/*! @} end of ethswctl group */

typedef enum msgs_e {
  /* ---- for all platforms */
  HWSWITCHING_MSG = 0,
  SOFTSWITCH_MSG,
  MIBDUMP_MSG,
  BONDCHK_MSG,
  PAUSE_MSG,
  IPG_MSG,
  PORTCTRL_MSG,
  PORTLOOPBACK_MSG,
  MACLOOPBACK_MSG,
  PHYLOOPBACK_MSG,
  PHYMODE_MSG,
  TEST_MSG,
  CLEARSTATS_MSG,
  DOSCTRLCTRL_MSG,
  SNOOPCTRLCTRL_MSG,
  SETLINKSTATUS_MSG,
  WAN_MSG,
  GETWANONLY_MSG,
  GETWANPREFERRED_MSG,
  GETLANONLY_MSG,
  GETLANWAN_MSG,
  GETLANALL_MSG,
  PORTRXRATECTRL_MSG,
  /* ---- for SF2 and non-SF2 platforms with different options */
  PORTTXRATECTRL_MSG,
  COSQPRIOMETHOD_MSG,
  COSQSCHED_MSG,
  /* ---- for SF2 platforms only */
#if defined(HAS_SF2)
  SWCTRL_MSG,
  SWPRIOCTRL_MSG,
  SWFLOWCTRL_MSG,
  SWQUEMAP_MSG,
  SWQUEMON_MSG,
  SWACB_MSG,
  SWMACLMT_MSG,
#if defined(HAS_SF2_CFP)
  SWCFPTCAM_MSG,
#endif
  VLAN_MSG,
  PDEFVLAN_MSG,
  PBVLANMAP_MSG,
  COSQ_MSG,
  ARL_MSG,
  ARLDUMP_MSG,
  ARLFLUSH_MSG,
  JUMBO_MSG,
  PID2PRIO_MSG,
  PCP2PRIO_MSG,
  DSCP2PRIO_MSG,
  REGACCESS_MSG,
  PSEUDOMDIOACCESS_MSG,
  SWITCHINFO_MSG,
  PORTTXRATECFG_MSG,
  HWSTP_MSG,
  IFSTP_MSG,
  PORT_MIRROR_MSG,
  PORT_TRUNK_MSG,
  PORT_STORM_CTRL_MSG,
#endif
  /* ---- for PON platforms only */
  CREATEPORT_MSG,
  DELETEPORT_MSG,
  GPONMCASTGEMSET_MSG,
  /* ---- for DSL runner platforms only */
#if defined(HAS_RUNNER)
  KEEPALIVE_MSG,
#endif
  MAX_NUM_COMMANDS,
}msgs_t;

static const char *usage_msgs[] =  {
    [HWSWITCHING_MSG]       = CMD_hwswitching,
    [SOFTSWITCH_MSG]        = CMD_softswitch,
    [MIBDUMP_MSG]           = CMD_mibdump,
    [BONDCHK_MSG]           = CMD_bondchk,
    [PAUSE_MSG]             = CMD_pause,
    [IPG_MSG]               = CMD_ipg,
    [PORTCTRL_MSG]          = CMD_portctrl,
    [PORTLOOPBACK_MSG]      = CMD_portloopback,
    [MACLOOPBACK_MSG]       = CMD_macloopback,
    [PHYLOOPBACK_MSG]       = CMD_phyloopback,
    [PHYMODE_MSG]           = CMD_phymode,
    [TEST_MSG]              = CMD_test,
    [CLEARSTATS_MSG]        = CMD_clearstats,    
    [DOSCTRLCTRL_MSG]       = CMD_dosctrl,
    [SNOOPCTRLCTRL_MSG]     = CMD_snoopctrl,
    [SETLINKSTATUS_MSG]     = CMD_setlinkstatus,
    [WAN_MSG]               = CMD_wan,
    [GETWANONLY_MSG]        = CMD_getwanonly,
    [GETWANPREFERRED_MSG]   = CMD_getwanpreferred,
    [GETLANONLY_MSG]        = CMD_getlanonly,
    [GETLANWAN_MSG]         = CMD_getlanwan,
    [GETLANALL_MSG]         = CMD_getlanall,
    [PORTRXRATECTRL_MSG]    = CMD_rxratectrl,
#if defined(HAS_SF2)
    [PORTTXRATECTRL_MSG]    = CMD_txratectrl_sf2,
    [COSQPRIOMETHOD_MSG]    = CMD_cosqpriomethod_sf2,
    [COSQSCHED_MSG]         = CMD_cosqsched_sf2,
#else
    [PORTTXRATECTRL_MSG]    = CMD_txratectrl,
    [COSQPRIOMETHOD_MSG]    = CMD_cosqpriomethod,
    [COSQSCHED_MSG]         = CMD_cosqsched,
#endif
#if defined(HAS_SF2)
    [SWCTRL_MSG]            = CMD_swctrl,
    [SWPRIOCTRL_MSG]        = CMD_swprioctrl,
    [SWFLOWCTRL_MSG]        = CMD_swflowctrl,
    [SWQUEMAP_MSG]          = CMD_quemap,
    [SWQUEMON_MSG]          = CMD_quemon,
    [SWACB_MSG]             = CMD_acb_cfg,
    [SWMACLMT_MSG]          = CMD_maclmt,
#if defined(HAS_SF2_CFP)
    [SWCFPTCAM_MSG]         = CMD_cfp,
#endif //HAS_SF2_CFP
    [VLAN_MSG]              = CMD_vlan,
    [PDEFVLAN_MSG]          = CMD_pdefvlan,
    [PBVLANMAP_MSG]         = CMD_pbvlanmap,
    [COSQ_MSG]              = CMD_cosq,
    [ARL_MSG]               = CMD_arl,
    [ARLDUMP_MSG]           = CMD_arldump,
    [ARLFLUSH_MSG]          = CMD_arlflush,
    [JUMBO_MSG]             = CMD_jumbo,
    [PID2PRIO_MSG]          = CMD_pid2prio,
    [PCP2PRIO_MSG]          = CMD_pcp2prio,
    [DSCP2PRIO_MSG]         = CMD_dscp2prio,
    [REGACCESS_MSG]         = CMD_regaccess,
    [PSEUDOMDIOACCESS_MSG]  = CMD_pmdioaccess,
    [SWITCHINFO_MSG]        = CMD_switchinfo,
    [PORTTXRATECFG_MSG]     = CMD_txratecfg,
    [HWSTP_MSG]             = CMD_hwstp,
    [IFSTP_MSG]             = CMD_ifstp,
    [PORT_MIRROR_MSG]       = CMD_mirror,
    [PORT_TRUNK_MSG]        = CMD_trunk,
    [PORT_STORM_CTRL_MSG]   = CMD_stormctrl,
#endif
    [CREATEPORT_MSG]         = CMD_createport,
    [DELETEPORT_MSG]         = CMD_deleteport,
    [GPONMCASTGEMSET_MSG]    = CMD_gponmcastgemset,
#if defined(HAS_RUNNER)
    [KEEPALIVE_MSG]          = CMD_keepalive,
#endif
};

/* Command-line flags. */
unsigned int
opt_a = 0,    /* Indicates all or subset for mibdump */
opt_b = 0,    /* disable flag */
opt_c = 0,    /* Command name */
opt_d = 0,    /* data */
opt_e = 0,    /* Enable/Disable */
opt_f = 0,    /* forward_map */
opt_h = 0,    /* Help*/
opt_i = 0,    /* Interface name */
opt_j = 0,    /* Interface name2 */
opt_l = 0,    /* Length */
opt_m = 0,    /* MAC address */
opt_n = 0,    /* MAC address */
opt_o = 0,    /* Enable/Disable operation */
opt_p = 0,    /* Port number */
opt_P = 0,    /* Page number */
opt_q = 0,    /* Priority */
opt_r = 0,    /* Read */
opt_s = 0,    /* indicates access to external spi slave device */
opt_t = 0,    /* Type parameter */
opt_T = 0,    /* Type parameter */
opt_u = 0,    /* untag_map */
opt_v = 0,    /* Value*/
opt_V = 0,    /* Version flag */
opt_w = 0,    /* Generic param4 */
opt_x = 0,    /* Generic param1 */
opt_y = 0,    /* Generic param2 */
opt_z = 0;    /* Generic param3 */

#define OPTVAL(x)   (128 + (x))

struct option longopts[] = {
    /* { name  has_arg, *flag  val } */
    {"all",       0, 0, 'a'}, /* mibdump parameter */
    {"command",   1, 0, 'c'}, /* Command Name */
    {"operation", 1, 0, 'o'}, /* Enable/Disable Operation for hw-switching */
    {"port",    1, 0, 'p'}, /* Port Number for mibdump */
    {"Page",    1, 0, 'P'}, /* Page Number for pagedump */
    {"version",   0, 0, 'V'}, /* Emit version information.*/
    {"help",      0, 0, 'h'}, /* Emit help message */
    {"value",     1, 0, 'v'}, /* Value parameter*/
    {"priority",  1, 0, 'q'}, /* Priority */
    {"type",      1, 0, 't'}, /* Type */
    {"length",    1, 0, 'l'},	/* Type */
    {"untagmap",  1, 0, 'u'}, /* VLAN untag map */
    {"fwdmap",    1, 0, 'f'}, /* VLAN fwd map */
    {"param1",    1, 0, 'x'}, /* Generic parameter1 */
    {"param2",    1, 0, 'y'}, /* generic parameter2 */
    {"param3",    1, 0, 'z'}, /* generic parameter3 */
    {"param4",    1, 0, 'w'}, /* Generic parameter4 */
    {"interface", 1, 0, 'i'}, /* Interface name */
    {"interface2",1, 0, 'j'}, /* Interface name */
    {"mac",       1, 0, 'm'}, /* MAC address */
    {"unit",      1, 0, 'n'},	/* unit */        
    {"length",    1, 0, 'l'},	/* Length */
    {"type",      1, 0, 'T'}, /* wrr Type */

    {"read",        0, 0, OPTVAL(OPT_READ)},         
    {"add",         0, 0, OPTVAL(OPT_ADD)},         
    {"append",      0, 0, OPTVAL(OPT_APPEND)},         
    {"insert",      0, 0, OPTVAL(OPT_INSERT)},         

    {"delete",      0, 0, OPTVAL(OPT_DELETE)},         
    {"delete_all",  0, 0, OPTVAL(OPT_DELETE_ALL)},
    {"index",       1, 0, OPTVAL(OPT_INDEX)},
    {"spmap",       1, 0, OPTVAL(OPT_SPMAP)},

    {"da",          1, 0, OPTVAL(OPT_DA)},
    {"sa",          1, 0, OPTVAL(OPT_SA)},
    {"svlan_tag",   1, 0, OPTVAL(OPT_SVLAN_TAG)},
    {"cvlan_tag",   1, 0, OPTVAL(OPT_CVLAN_TAG)},

    {"pppoe",       1, 0, OPTVAL(OPT_PPPOE)},
    {"etype_sap",   1, 0, OPTVAL(OPT_ETYPE)},
    {"l2",          1, 0, OPTVAL(OPT_L2)},
    {"l3",          1, 0, OPTVAL(OPT_L3)},
    {"dscp",        1, 0, OPTVAL(OPT_DSCP)},
    {"ip_protocol", 1, 0, OPTVAL(OPT_IP_PROTOCOL)},
    {"ipsa",        1, 0, OPTVAL(OPT_IPSA)},
    {"ipda",        1, 0, OPTVAL(OPT_IPDA)},
    {"tcp_udp_sport",   1, 0, OPTVAL(OPT_TCPUDP_SPORT)},

    {"tcp_udp_dport",   1, 0, OPTVAL(OPT_TCPUDP_DPORT)},
/*
    {"slan_vid",    1, 0, OPTVAL(OPT_SVLAN_VID)},
    {"svlan_pcp",   1, 0, OPTVAL(OPT_SVLAN_PCP)},

    {"clan_vid",    1, 0, OPTVAL(OPT_CVLAN_VID)},
    {"cvlan_pcp",   1, 0, OPTVAL(OPT_CVLAN_PCP)},


*/
    {"new_dscp_ib",     1, 0, OPTVAL(OPT_NEW_DSCP_IB)},
    {"chng_fpmap_ib",   1, 0, OPTVAL(OPT_CHANGE_FPMAP_IB)},
    {"fpmap_ib",        1, 0, OPTVAL(OPT_FPMAP_IB)},
    {0, 0, 0, 0}
};

/* Defines for swctrl value parameter */
#define SWITCH_BUFFER_CONTROL   0

/* Defines for swprioctrl type parameter */
enum {
#if defined(HAS_SF2)
    TXQ_RSERVE_THRESHOLD,
#else
    TXQ_LO_DROP_THRESHOLD,
#endif
    TXQ_HI_HYST_THRESHOLD,
    TXQ_HI_PAUSE_THRESHOLD,
    TXQ_HI_DROP_THRESHOLD,
    TOTAL_HYST_THRESHOLD,
    TOTAL_PAUSE_THRESHOLD,
    TOTAL_DROP_THRESHOLD,
    TXQ_MAX_TYPES,
    TXQ_THRED_CONFIG_MODE,
    GET_TOTAL_PORTS,
    GET_LINK_UP_LAN_PORTS,
    GET_LINK_UP_WAN_PORTS,
    TXQ_MAX_STREAMS,
    TXQ_CUR_STREAMS,
    TXQ_ACT_QUE_PER_PORT,
};
#define SF2_MAX_QUEUES 8

static char *buf_thresh_literals [] = {
#if defined(HAS_SF2)
          "SwitchTxQHiReserveThreshold",
#else
          "SwitchTxQLowDropThreshold",
#endif
          "SwitchTxQHiHysteresisThreshold",
          "SwitchTxQHiPauseThreshold",
          "SwitchTxQHiDropThreshold",
          "SwitchTotalHysteresisThreshold",
          "SwitchTotalPauseThreshold",
          "SwitchTotalDropThreshold",
};
/* Local functions */
#if defined(HAS_SF2)
static int ethswctl_control_get(int unit, int type, unsigned int *val);
#endif
int ethswctl_flow_control_get(int unit, int type, unsigned int *val);
int ethswctl_flow_control_set(int unit, int port, int type, unsigned int val);
int ethswctl_acb_cfg_get(int unit, int queue, int type);
int ethswctl_control_priority_op(int unit, int port, int queue, int type, unsigned int *val, 
    int *thrMode, int *maxStr, int *actQue, int get);
#define ethswctl_control_priority_get(unit, port, queue, type, val, thrMod, maxStre, actQue) \
    ethswctl_control_priority_op(unit, port, queue, val, manMode, maxStr, actQue, 1)
#define ethswctl_control_priority_set(unit, port, queue, type, val, thrMode, maxStr, actQue) \
    ethswctl_control_priority_op(unit, port, queue, val, manMode, maxStr, actQue, 0)
int ethswctl_quemon_op(int unit, int port, int queue, int type, int *val);
int ethswctl_maclmt_op(int unit, int port, int type, int *val);
int ethswctl_quemap(int unit, int val, int priority);
int ethswctl_wrr_param_get(int unit);
int ethswctl_wrr_param_set(int unit, int type, unsigned int val);

/* Defines for WRR parameter type */
#define WRR_MAX_PKTS_PER_RND    0
#define WRR_CH0_WEIGHT          1
#define WRR_CH1_WEIGHT          2
#define WRR_CH2_WEIGHT          3
#define WRR_CH3_WEIGHT          4

#define ETHSWCTL_DISABLE 0
#define ETHSWCTL_ENABLE  1

#define SF2_IMP0_PORT                       8
#define SF2_WAN_IMP1_PORT                   5

// Defines for JUMBO register control
#define ETHSWCTL_JUMBO_PORT_ALL                       9   // bill
#define ETHSWCTL_JUMBO_PORT_USB                       6
#define ETHSWCTL_JUMBO_PORT_GPON_SERDES               4
#define ETHSWCTL_JUMBO_PORT_GMII_2                    3
#define ETHSWCTL_JUMBO_PORT_GMII_1                    2
#define ETHSWCTL_JUMBO_PORT_GPHY_1                    1
#define ETHSWCTL_JUMBO_PORT_GPHY_0                    0

#define ETHSWCTL_JUMBO_PORT_USB_MASK                  0x0040
#define ETHSWCTL_JUMBO_PORT_GPON_SERDES_MASK          0x0010
#define ETHSWCTL_JUMBO_PORT_GMII_2_MASK               0x0008
#define ETHSWCTL_JUMBO_PORT_GMII_1_MASK               0x0004
#define ETHSWCTL_JUMBO_PORT_GPHY_1_MASK               0x0002
#define ETHSWCTL_JUMBO_PORT_GPHY_0_MASK               0x0001
#define ETHSWCTL_JUMBO_PORT_MASK_VAL                  0x01FF

typedef struct command cmd_t;
typedef int (cmd_func_t)(int, cmd_t *cmd, char** argv);

struct command
{
    int         nargs;
    const char  *name;
    cmd_func_t  *func;
    const char  *help;
};

cmd_t *command_lookup(const char *cmd);
void command_help(const cmd_t *);
void command_helpall(char *msg_cmd);

#endif  /* _ETHSWCTL_H_ */
