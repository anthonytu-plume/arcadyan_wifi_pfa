/*****************************************************************************
 *
 *  Copyright (c) 2022  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:standard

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
*********************************************************************/

#ifndef __BAS_RDPA_H__
#define __BAS_RDPA_H__

#include <netinet/in.h>

#include "bas.h"
#include "bas_client.h"
#include "bas_debug_log.h"
#include "genutil_bcmstdlib_s.h"
#include "cms_util.h"

#include "user_api.h"
#include "rdpa_cpu_basic.h"
#include "rdpa_cpu.h"

#define RDPA_TELEMETRY_NAME               "rdpa"
#define RDPA_TELEMETRY_VERSION            2.0
#define RDPA_TELEMETRY_DESCRIPTION        "rdpa plugin returns data from the runner data path"

#define RDPA_EVENT_NOTIFICATION           "rdpaEvent"
#define RDPA_EVENT_VERSION                2.0
  

/* rdpa custom service */
#define RDPA_CS_NAME                      "rdpa"


#define NETWORK_STATS_FILENAME            "/proc/net/dev"
#define FACHE_PATH_STATS_FILENAME         "/proc/fcache/stats/path"

#define IFNAMESIZE                        32


#define BAS_RDPA_NETWORK_MAX_NUM_IFS      64
#define BAS_RDPA_MAX_NUM_PORTS            64
#define BAS_RDPA_MAX_NUM_QUEUES           32
#define BAS_RDPA_HISTOGRAM_LENGTH         8
#define BAS_RDPA_MAX_NUM_CPU_OBJ          10

#define BAS_SANITY_MODULE_LEN 32
#define BAS_SANITY_SUBMODULE_LEN 32
#define BAS_SANITY_SEVERITY_LEN 32
#define BAS_SANITY_CONTENT_LEN 256

#define TIMER_PERIOD                      50                    /* msec */
#define RESET_TIMER                       (1440 * TIMER_PERIOD)
#define MSEC_IN_SEC                       1000
#define USEC_IN_MSEC                      1000
#define SECONDS_TO_USEC                   1000000

#define HIST_MEMORY_SIZE  ((sizeof(uint64_t)) * BAS_RDPA_HISTOGRAM_LENGTH)

#define KBPS 1000
#define MBPS (1000 * KBPS)
#define GBPS (1000 * MBPS)


typedef struct bdmfmon_enum_val
{
    const char *name;           /**< Enum symbolic name */
    long val;                   /**< Enum internal value */
} bdmfmon_enum_val_t;


typedef struct RdpaVersion_s
{
    char rdpa_ver[256];
    char runner_ver[256];
} Rdpa_version_t;


typedef struct RdpaDropCounters_s
{
    uint32_t connection_action_drop;
    uint32_t cpu_rx_ring_congestion_drop;
    uint32_t cpu_tx_copy_no_fpm_drop;
    uint32_t cpu_rx_meter_drop;
    uint32_t ingress_resources_congestion_drop;
    uint32_t egress_resources_congestion_drop;
    uint32_t ingress_isolation_drop;
    uint32_t ingress_rate_limit_drop;
    uint32_t qm_wred_drop;
    uint32_t qm_fpm_cong_drop;
    uint32_t qm_ddr_pd_cong_drop;
    uint32_t qm_ddr_byte_cong_drop;
    uint32_t qm_pd_cong_drop;
    uint32_t qm_psram_egress_cong_drop;
    uint32_t dos_attack_mac_sa_eq_da;    /**< Drop due to DOS_ATTACK_MAC_SA_EQ_DA    */
    uint32_t dos_attack_ip_land;         /**< Drop due to DOS_ATTACK_IP_LAND         */
    uint32_t dos_attack_tcp_blat;        /**< Drop due to DOS_ATTACK_TCP_BLAT        */
    uint32_t dos_attack_udp_blat;        /**< Drop due to DOS_ATTACK_UDP_BLAT        */
    uint32_t dos_attack_tcp_nullscan;    /**< Drop due to DOS_ATTACK_TCP_NULLScan    */
    uint32_t dos_attack_tcp_xmasscan;    /**< Drop due to DOS_ATTACK_TCP_XMASScan    */
    uint32_t dos_attack_tcp_synfinscan;  /**< Drop due to DOS_ATTACK_TCP_SYNFINScan  */
    uint32_t dos_attack_tcp_synerror;    /**< Drop due to DOS_ATTACK_TCP_SYNError    */
    uint32_t dos_attack_tcp_shorthdr;    /**< Drop due to DOS_ATTACK_TCP_ShortHDR    */
    uint32_t dos_attack_tcp_fragerror;   /**< Drop due to DOS_ATTACK_TCP_FragError   */
    uint32_t dos_attack_icmpv4_fragment; /**< Drop due to DOS_ATTACK_ICMPv4_Fragment */
    uint32_t dos_attack_icmpv6_fragment; /**< Drop due to DOS_ATTACK_ICMPv6_Fragment */
    uint32_t dos_attack_icmpv4_longping; /**< Drop due to DOS_ATTACK_ICMPv4_LongPing */
    uint32_t dos_attack_icmpv6_longping; /**< Drop due to DOS_ATTACK_ICMPv6_LongPing */
} RdpaDropCounters_t;

typedef struct rdpa_interface_stat_s
{
    uint32_t       total_ifs;
    struct
    {
        char       name[IFNAMESIZE];
        char       ipv4_address[20];
        char       ipv6_address[INET6_ADDRSTRLEN];
        uint64_t   rx_bytes;
        uint64_t   rx_packets;
        uint64_t   tx_bytes;
        uint64_t   tx_packets;
        uint64_t   rx_errors;
        uint64_t   tx_errors;
        uint64_t   num_active_flows;
        uint64_t   hw_accel_rx_bytes;
        uint64_t   hw_accel_rx_packets;
        uint64_t   sw_accel_rx_bytes;
        uint64_t   sw_accel_rx_packets;
        uint64_t   hw_accel_tx_bytes;
        uint64_t   hw_accel_tx_packets;
        uint64_t   sw_accel_tx_bytes;
        uint64_t   sw_accel_tx_packets;
    } interface[BAS_RDPA_NETWORK_MAX_NUM_IFS];
} rdpa_interface_stat_t;



typedef struct rdpa_egress_port_stat_s
{
    uint32_t           total_ports;
    struct
    {
        char           name[IFNAMESIZE];
        uint32_t       num_of_queues;
        uint64_t       tx_ecn_pkt;
        uint64_t       tx_ecn_bytes;
        rdpa_subsidiary_type subsidiary_type;
        struct
        {
            uint32_t   id;
            uint64_t   drop_threshold;
            rdpa_tm_drop_alg   drop_alg;
            uint64_t   passed_packets;
            uint64_t   passed_bytes;
            uint64_t   discarded_packets;
            uint64_t   discarded_bytes;
            uint64_t   occupancy_packets;
            uint64_t   occupancy_bytes;
            uint64_t   latency_hist[BAS_RDPA_HISTOGRAM_LENGTH];
            uint64_t   transmit_rate_hist[BAS_RDPA_HISTOGRAM_LENGTH];
            uint64_t   discard_rate_hist[BAS_RDPA_HISTOGRAM_LENGTH];
        } hw_queue[BAS_RDPA_MAX_NUM_QUEUES];
    } egress_port[BAS_RDPA_MAX_NUM_PORTS];
} rdpa_egress_port_stat_t;


typedef struct rdpa_cpu_stat_s
{
    uint32_t           total_objects;
    struct
    {
        char           name[IFNAMESIZE];
        uint32_t       num_of_queues;
        struct
        {
            uint32_t   id;
            uint64_t   received_packets;
            uint64_t   interrupts;
            uint64_t   dropped_packets;
            uint64_t   queued_packets;
        } queue[BAS_RDPA_MAX_NUM_QUEUES];
        struct
        {
            uint64_t   mcast;
            uint64_t   mcast_l2;
            uint64_t   mcast_ipv4;
            uint64_t   mcast_ipv6;
            uint64_t   mcast_control;
            uint64_t   bcast;
            uint64_t   igmp;
            uint64_t   mld;
            uint64_t   dhcp;
            uint64_t   hdr_err;
            uint64_t   unknown_sa;
            uint64_t   unknown_da;
            uint64_t   ip_frag;
            uint64_t   mac_spoofing;
            uint64_t   mcast_miss;
            uint64_t   ipsec;
            uint64_t   non_tcp_udp;
            uint64_t   ip_flow_miss;
            uint64_t   tcp_flags;
            uint64_t   ttl_expired;
            uint64_t   parser_error;
            uint64_t   mtu_exceeded;
        } trap_reason;
    } cpu_object[BAS_RDPA_MAX_NUM_CPU_OBJ];
} rdpa_cpu_stat_t;


typedef struct RdpaDdosCounters_s
{
    uint32_t dos_attack_mac_sa_eq_da;    /**< Drop due to DOS_ATTACK_MAC_SA_EQ_DA    */
    uint32_t dos_attack_ip_land;         /**< Drop due to DOS_ATTACK_IP_LAND         */
    uint32_t dos_attack_tcp_blat;        /**< Drop due to DOS_ATTACK_TCP_BLAT        */
    uint32_t dos_attack_udp_blat;        /**< Drop due to DOS_ATTACK_UDP_BLAT        */
    uint32_t dos_attack_tcp_nullscan;    /**< Drop due to DOS_ATTACK_TCP_NULLScan    */
    uint32_t dos_attack_tcp_xmasscan;    /**< Drop due to DOS_ATTACK_TCP_XMASScan    */
    uint32_t dos_attack_tcp_synfinscan;  /**< Drop due to DOS_ATTACK_TCP_SYNFINScan  */
    uint32_t dos_attack_tcp_synerror;    /**< Drop due to DOS_ATTACK_TCP_SYNError    */
    uint32_t dos_attack_tcp_shorthdr;    /**< Drop due to DOS_ATTACK_TCP_ShortHDR    */
    uint32_t dos_attack_tcp_fragerror;   /**< Drop due to DOS_ATTACK_TCP_FragError   */
    uint32_t dos_attack_icmpv4_fragment; /**< Drop due to DOS_ATTACK_ICMPv4_Fragment */
    uint32_t dos_attack_icmpv6_fragment; /**< Drop due to DOS_ATTACK_ICMPv6_Fragment */
    uint32_t dos_attack_icmpv4_longping; /**< Drop due to DOS_ATTACK_ICMPv4_LongPing */
    uint32_t dos_attack_icmpv6_longping; /**< Drop due to DOS_ATTACK_ICMPv6_LongPing */
} RdpaDdosCounters_t;

typedef struct BasDpEvent_t {
   DlistNode dlist;
   char module[BAS_SANITY_MODULE_LEN];
   char submodule[BAS_SANITY_SUBMODULE_LEN];
   char severity[BAS_SANITY_SEVERITY_LEN];
   char content[BAS_SANITY_CONTENT_LEN];
   bool status;
   bool reported;
} BasDpEvent;

extern rdpa_egress_port_stat_t *   portDataBins;
extern uint64_t bas_rdpa_reset_counter;
extern uint64_t bas_rdpa_stat_period;


void rdpa_telemetry_handler(BAS_MessageHandle req, BAS_MessageHandle resp);
void startProcessingRdpaStatus(BAS_EventLoop loop);
void stopProcessingRdpaStatus(BAS_EventLoop loop);

void rdpa_csHandler_help(BAS_MessageHandle req, BAS_MessageHandle resp, void *context);
void rdpa_csHandler_setParams(BAS_MessageHandle req, BAS_MessageHandle resp, void *context);


#endif // __BAS_RDPA_H__
