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

#include "bas_rdpa.h"
#include "rdpa_telemetry.h"
#include "bas_defines.h"

#undef bool

static struct bdmfmon_enum_val rdpa_cpu_enum_table[] =
{

    {"host", rdpa_cpu_host},
    {"xtm", rdpa_cpu_xtm},
    {"gdx", rdpa_cpu_gdx},
    {"spu", rdpa_cpu_spu},
    {"wlan0", rdpa_cpu_wlan0},
    {"wlan1", rdpa_cpu_wlan1},
    {"wlan2", rdpa_cpu_wlan2},
    {"wlan3", rdpa_cpu_wlan3},
    {"pon", rdpa_cpu_pon},
    {"mirror", rdpa_cpu_mirror},
    {"none", rdpa_cpu_none},
    {NULL, 0}
};


const char *rdpaGetEnumName(bdmfmon_enum_val_t *table, bdmf_enum val)
{
    while (table->name)
    {
        if (table->val == val)
            return table->name;
        ++table;
    }
    return NULL;
}

static int rdpaGetVersion(Rdpa_version_t *RdpaVer)
{
    bdmf_object_handle  rdpa_sys_obj = 0;
    rdpa_sw_version_t   rdpa_sw_version;

    int rc = 0;

    memset(&rdpa_sw_version, 0, sizeof(rdpa_sw_version));
    rc = rdpa_system_get(&rdpa_sys_obj);
    rc = rc ? rc: rdpa_system_sw_version_get(rdpa_sys_obj, &rdpa_sw_version);

    if (rc)
    {
        BAS_LOG_ERROR(("Get rdpa version failed !"));
    }

    snprintf(RdpaVer->rdpa_ver, sizeof(RdpaVer->rdpa_ver), "%d", rdpa_sw_version.rdpa_version_sw_revision);
    strlcpy(RdpaVer->runner_ver, rdpa_sw_version.rdpa_version_firmware_revision, sizeof(RdpaVer->runner_ver));

    return rc;
}

static int rdpaGetDropCounters(RdpaDropCounters_t *DropCounters)
{
    int rc = 0;

#if defined(XRDP) || defined(BCM_XRDP)
    bdmf_object_handle rdpa_sys_obj = 0;
    rdpa_system_stat_t rdpa_system_stat;

    memset(&rdpa_system_stat, 0, sizeof(rdpa_system_stat));
    rc = rdpa_system_get(&rdpa_sys_obj);
    rc = rc ? rc: rdpa_system_stat_get(rdpa_sys_obj, &rdpa_system_stat);

    if (rc)
    {
        BAS_LOG_ERROR(("Get drop counters failed !"));
    }

    DropCounters->connection_action_drop = rdpa_system_stat.common.connection_action;
    DropCounters->cpu_rx_ring_congestion_drop = rdpa_system_stat.common.cpu_rx_ring_congestion;
    DropCounters->cpu_tx_copy_no_fpm_drop = rdpa_system_stat.common.cpu_tx_copy_no_fpm;
    DropCounters->cpu_rx_meter_drop = rdpa_system_stat.common.cpu_rx_meter_drop;
    DropCounters->ingress_resources_congestion_drop = rdpa_system_stat.common.ingress_resources_congestion;
    DropCounters->egress_resources_congestion_drop = rdpa_system_stat.common.egress_resources_congestion;
    DropCounters->ingress_rate_limit_drop = rdpa_system_stat.common.ingress_rate_limit_drop;
    DropCounters->qm_wred_drop = rdpa_system_stat.common.qm_wred_drop;
    DropCounters->qm_fpm_cong_drop = rdpa_system_stat.common.qm_fpm_cong;
    DropCounters->qm_ddr_pd_cong_drop = rdpa_system_stat.common.qm_ddr_pd_cong_drop;
    DropCounters->qm_ddr_byte_cong_drop = rdpa_system_stat.common.qm_ddr_byte_cong_drop;
    DropCounters->qm_pd_cong_drop = rdpa_system_stat.common.qm_pd_cong_drop;
    DropCounters->qm_psram_egress_cong_drop = rdpa_system_stat.common.qm_psram_egress_cong;

    DropCounters->dos_attack_mac_sa_eq_da = rdpa_system_stat.dos_attack.dos_attack_mac_sa_eq_da;
    DropCounters->dos_attack_ip_land = rdpa_system_stat.dos_attack.dos_attack_ip_land;
    DropCounters->dos_attack_tcp_blat = rdpa_system_stat.dos_attack.dos_attack_tcp_blat;
    DropCounters->dos_attack_udp_blat = rdpa_system_stat.dos_attack.dos_attack_udp_blat;
    DropCounters->dos_attack_tcp_nullscan = rdpa_system_stat.dos_attack.dos_attack_tcp_nullscan;
    DropCounters->dos_attack_tcp_xmasscan = rdpa_system_stat.dos_attack.dos_attack_tcp_xmasscan;
    DropCounters->dos_attack_tcp_synfinscan = rdpa_system_stat.dos_attack.dos_attack_tcp_synfinscan;
    DropCounters->dos_attack_tcp_synerror = rdpa_system_stat.dos_attack.dos_attack_tcp_synerror;
    DropCounters->dos_attack_tcp_shorthdr = rdpa_system_stat.dos_attack.dos_attack_tcp_shorthdr;
    DropCounters->dos_attack_tcp_fragerror = rdpa_system_stat.dos_attack.dos_attack_tcp_fragerror;
    DropCounters->dos_attack_icmpv4_fragment = rdpa_system_stat.dos_attack.dos_attack_icmpv4_fragment;
    DropCounters->dos_attack_icmpv6_fragment = rdpa_system_stat.dos_attack.dos_attack_icmpv6_fragment;
    DropCounters->dos_attack_icmpv4_longping = rdpa_system_stat.dos_attack.dos_attack_icmpv4_longping;
    DropCounters->dos_attack_icmpv6_longping = rdpa_system_stat.dos_attack.dos_attack_icmpv6_longping;
#endif

    return rc;
}



static int rdpaGetProcNetDev( rdpa_interface_stat_t * pnetwork_data )
{
    char * contents        = NULL;
    char * token_value     = NULL;
    char * saveptr         = NULL;
    int    token_count     = 0;
    int    interface_count = 0;
    char * pos             = NULL;

    do
    {
        pnetwork_data->total_ifs = 0;

        contents = BAS_GetFileContentProc( NETWORK_STATS_FILENAME, 16384 );

        if (contents == NULL)
        {
            fprintf( stderr, "%s - could not open (%s) \n", __FUNCTION__, NETWORK_STATS_FILENAME );
            break;
        }

        pos = contents;

        pos = strchr( pos, '\n' ); /* find end of first line */
        if (pos == NULL) { break; }

        pos++;
        pos = strchr( pos, '\n' ); /* find end of second line */
        if (pos == NULL) { break; }

        pos++;

        token_value = strtok_r( pos, " ", &saveptr );
        while (token_value)
        {
            if (interface_count >= BAS_RDPA_NETWORK_MAX_NUM_IFS)
                break;

            if (token_count == 0) /* first element on the line is the interface name */
            {
                if ((strlen( token_value ) > 1) && (token_value[strlen( token_value )-1] == ':'))
                {
                    token_value[strlen( token_value )-1] = '\0'; /* get rid of colon at the end of the interface name */
                }
                STRNCPY( &pnetwork_data->interface[interface_count].name[0], sizeof(pnetwork_data->interface[interface_count].name)-1,
                        token_value, strlen( token_value ));
                BAS_GetIpFromIfName( token_value, &pnetwork_data->interface[interface_count].ipv4_address[0],
                        sizeof(pnetwork_data->interface[interface_count].ipv4_address));

                pnetwork_data->total_ifs++;
            }
            else if (token_count == 1) /* rx_bytes */
            {
                SSCANF( token_value, "%llu", (long long unsigned int *)&pnetwork_data->interface[interface_count].rx_bytes );
            }
            else if (token_count == 2) /* rx_packets */
            {
                SSCANF( token_value, "%llu", (long long unsigned int *)&pnetwork_data->interface[interface_count].rx_packets );
            }
            else if (token_count == 3) /* rx_errors */
            {
                SSCANF( token_value, "%llu", (long long unsigned int *)&pnetwork_data->interface[interface_count].rx_errors );
            }
            else if (token_count == 9) /* tx_bytes */
            {
                SSCANF( token_value, "%llu", (long long unsigned int *)&pnetwork_data->interface[interface_count].tx_bytes );
            }
            else if (token_count == 10) /* tx_packets */
            {
                SSCANF( token_value, "%llu", (long long unsigned int *)&pnetwork_data->interface[interface_count].tx_packets );
            }
            else if (token_count == 11) /* tx_errors */
            {
                SSCANF( token_value, "%llu", (long long unsigned int *)&pnetwork_data->interface[interface_count].tx_errors );
            }

            token_count++;

            if (strchr( token_value, '\n' )) /* if end of this line */
            {
                /* sometimes the last token also includes the next interface name on the next line ... 0\neth3   0   0   0 */
                token_count = 0;
                interface_count++;
                char * beginning_of_line = strchr( token_value, '\n' );
                if (beginning_of_line)
                {
                    token_value = ++beginning_of_line;
                    /* sometimes, the end of line token does not contain the next interface name */
                    if (strlen( token_value ) == 0)
                    {
                        token_value = strtok_r( NULL, " ", &saveptr );
                    }
                }
            }
            else
            {
                token_value = strtok_r( NULL, " ", &saveptr );
            }
        }

    }
    while (0);

    if (contents != NULL)
    {
       free( contents );
    }

    return(0);
} /* rdpaGetProcNetDev */


static int rdpaGetInterfaceID( char * interface_name, rdpa_interface_stat_t * pnetwork_data, int * interface_id, int * dir )
{

    int i;
    char clean_name[IFNAMESIZE];
    int len;

    *interface_id = 0;

    if (strstr( interface_name, "_rx" ))
    {
        *dir = 0;
    }
    else if (strstr( interface_name, "_tx" ))
    {
        *dir = 1;
    }
    else
    {
        return 0; /* invalid interface */
    }

    /* remove _rx or _tx */
    // Make a copy of interface_name without the last 3 characters
    len = strlen(interface_name);
    if (len < 3 || len >= sizeof(clean_name))
    {
        return 0; // invalid input
    }

    strlcpy(clean_name, interface_name, len - 2);
    clean_name[len - 3] = '\0';

    for (i = 0; i < pnetwork_data->total_ifs; i++)
    {
        /* we have reached the end of known networks */
        if (pnetwork_data->interface[i].name[0] == '\0')
        {
            return 0; /* interface not found */
        }
        /* sanity check ... if the network name starts with a letter */
        if ((('a' <= pnetwork_data->interface[i].name[0]) && (pnetwork_data->interface[i].name[0] <= 'z')) ||
            (('A' <= pnetwork_data->interface[i].name[0]) && (pnetwork_data->interface[i].name[0] <= 'Z')))
        {
            if (!strcmp( clean_name,pnetwork_data->interface[i].name ))
            {
                *interface_id = i;
                return 1;
            }
        }
    }

    return 0;
} /*rdpaGetInterfaceID */

static int rdpaGetPathStats( rdpa_interface_stat_t * pnetwork_data )
{
    char * contents        = NULL;
    char * token_value     = NULL;
    char * saveptr         = NULL;
    int    token_count     = 0;
    int    path_count      = 0;
    int    dir             = 0;
    char * pos             = NULL;
    int hw_counter_valid = 0;
    int interface_count = 0;
    int interface_id = 0;
    char interface_name[80];
    uint64_t   num_active_flows = 0;
    uint64_t   hw_accel_bytes = 0;
    uint64_t   hw_accel_packets = 0;
    uint64_t   sw_accel_bytes = 0;
    uint64_t   sw_accel_packets = 0;


    do
    {
        contents = BAS_GetFileContentProc( FACHE_PATH_STATS_FILENAME, 8192 );

        if (contents == NULL)
        {
            fprintf( stderr, "%s - could not open (%s) \n", __FUNCTION__, NETWORK_STATS_FILENAME );
            break;
        }

        BAS_LOG_MSG(("pathstat: %s\n", contents));

        /* # pathstat:
        <Path_73> key=0xffffff40423f0fe5, active_flows=13, sw_pathstat_idx=73, hw_pathstat_idx=0, hw_pathstat_age=0
         sw_pkt_count=182, sw_pkt_bytes=11438
         hw_counter_valid=0, hw_pkt_count=0, hw_pkt_bytes=0
         eth1.0_rx [-14] -> br0_rx [-14] -> blogtcp_local_tx [0] -> End */

        pos = contents;

        pos = strchr( pos, '\n' ); /* find end of first line */
        if (pos == NULL) { break; }

        pos++;

        token_value = strtok_r( pos, " ", &saveptr );
        while (token_value)
        {
            /* remove EOL */
            while (token_value[0] == '\n')
            {
                token_value++;
            }

            BAS_LOG_MSG(("path_count: %d, token_value: %x, token_count = %d\n", path_count, token_value[0], token_count));
            BAS_LOG_MSG(("token_value0: %s\n", token_value));

            if (token_count == 2)
            {
                SSCANF(token_value, "%*[^0123456789]%llu", (long long unsigned int *)&num_active_flows);
            }
            else if (token_count == 7)
            {
                SSCANF(token_value, "%*[^0123456789]%llu", (long long unsigned int *)&sw_accel_packets);
            }
            else if (token_count == 8)
            {
                SSCANF(token_value, "%*[^0123456789]%llu", (long long unsigned int *)&sw_accel_bytes);
            }
            else if (token_count == 10)
            {
                SSCANF(token_value, "%*[^0123456789]%d", &hw_counter_valid);
            }
            else if (token_count == 11)
            {
                SSCANF(token_value, "%*[^0123456789]%llu", (long long unsigned int *)&hw_accel_packets);
            }
            else if (token_count == 12)
            {
                SSCANF(token_value, "%*[^0123456789]%llu", (long long unsigned int *)&hw_accel_bytes);
            }
            else if (token_count == 14 + interface_count*3)
            {

                interface_count++;
                SSCANF( token_value, "%s", interface_name );
                if (rdpaGetInterfaceID(interface_name, pnetwork_data, &interface_id, &dir))
                {
                    pnetwork_data->interface[interface_id].num_active_flows += num_active_flows;
                    if (dir == 0)
                    {
                        if (hw_counter_valid)
                        {
                            pnetwork_data->interface[interface_id].hw_accel_rx_bytes += hw_accel_bytes;
                            pnetwork_data->interface[interface_id].hw_accel_rx_packets += hw_accel_packets;
                        }
                        pnetwork_data->interface[interface_id].sw_accel_rx_bytes += sw_accel_bytes;
                        pnetwork_data->interface[interface_id].sw_accel_rx_packets += sw_accel_packets;
                    }
                    else
                    {
                        if (hw_counter_valid)
                        {
                            pnetwork_data->interface[interface_id].hw_accel_tx_bytes += hw_accel_bytes;
                            pnetwork_data->interface[interface_id].hw_accel_tx_packets += hw_accel_packets;
                        }
                        pnetwork_data->interface[interface_id].sw_accel_tx_bytes += sw_accel_bytes;
                        pnetwork_data->interface[interface_id].sw_accel_tx_packets += sw_accel_packets;
                    }
                }
            }

            token_count++;
            if (strchr( token_value, '\n' )) /* if end of this line */
            {
                /* sometimes the last token also includes the next interface name on the next line ... 0\neth3   0   0   0 */
                char * beginning_of_line = strchr( token_value, '\n' );
                if (beginning_of_line)
                {
                    token_value = ++beginning_of_line;

                    /* sometimes, the end of line token does not contain the next interface name */
                    if (strlen( token_value ) == 0)
                    {
                        token_value = strtok_r( NULL, " ", &saveptr );
                    }
                }

                if (strstr( token_value, "Path" ))
                {
                    path_count++;
                    token_count = 0;
                    interface_count = 0;
                    hw_counter_valid = 0;
                    num_active_flows = 0;
                    hw_accel_bytes = 0;
                    hw_accel_packets = 0;
                    sw_accel_bytes = 0;
                    sw_accel_packets = 0;
                }
            }
            else
            {
                token_value = strtok_r( NULL, " ", &saveptr );
            }


        }


    }
    while (0);

    if (contents != NULL)
    {
       free( contents );
    }

    return(0);
} /* rdpaGetPathStats */


static int rdpaGetCpuStats( rdpa_cpu_stat_t * cpuData )
{
    bdmf_object_handle rdpa_cpu_obj = 0;

    int rc = 0;
    cpuData->total_objects = 0;
    bdmf_number num_queues = 0;
    int i, queue_id;

    rdpa_cpu_reason_index_t reason_index = {};
    rdpa_cpu_rx_stat_t rxq_stat = {};

    for (i = rdpa_cpu_port_first; i < rdpa_cpu_port__num_of; i++)
    {
        if (i >= BAS_RDPA_MAX_NUM_CPU_OBJ)
            break;

        if (!rdpa_cpu_get(i, &rdpa_cpu_obj))
        {
            STRNCPY( &cpuData->cpu_object[cpuData->total_objects].name[0], sizeof(cpuData->cpu_object[cpuData->total_objects].name)-1,
                        rdpaGetEnumName(rdpa_cpu_enum_table, i), strlen( rdpaGetEnumName(rdpa_cpu_enum_table, i) ));

            rc = rc ? rc : rdpa_cpu_num_queues_get(rdpa_cpu_obj, &num_queues);
            cpuData->cpu_object[cpuData->total_objects].num_of_queues = num_queues;

            for (queue_id = 0; queue_id < num_queues; queue_id++)
            {
                rc = rc ? rc : rdpa_cpu_rxq_stat_get(rdpa_cpu_obj, queue_id, &rxq_stat);
                cpuData->cpu_object[cpuData->total_objects].queue[queue_id].id = queue_id;
                cpuData->cpu_object[cpuData->total_objects].queue[queue_id].received_packets = rxq_stat.received;
                cpuData->cpu_object[cpuData->total_objects].queue[queue_id].interrupts = rxq_stat.interrupts;
                cpuData->cpu_object[cpuData->total_objects].queue[queue_id].queued_packets = rxq_stat.queued;
                cpuData->cpu_object[cpuData->total_objects].queue[queue_id].dropped_packets = rxq_stat.dropped;
            }

            reason_index.reason = rdpa_cpu_rx_reason_mcast;
            rc = rc ? rc : rdpa_cpu_reason_stat_get(rdpa_cpu_obj, &reason_index, (bdmf_number *)&cpuData->cpu_object[cpuData->total_objects].trap_reason.mcast);

            reason_index.reason = rdpa_cpu_rx_reason_mcast_l2;
            rc = rc ? rc : rdpa_cpu_reason_stat_get(rdpa_cpu_obj, &reason_index, (bdmf_number *)&cpuData->cpu_object[cpuData->total_objects].trap_reason.mcast_l2);

            reason_index.reason = rdpa_cpu_rx_reason_mcast_ipv4;
            rc = rc ? rc : rdpa_cpu_reason_stat_get(rdpa_cpu_obj, &reason_index, (bdmf_number *)&cpuData->cpu_object[cpuData->total_objects].trap_reason.mcast_ipv4);

            reason_index.reason = rdpa_cpu_rx_reason_mcast_control;
            rc = rc ? rc : rdpa_cpu_reason_stat_get(rdpa_cpu_obj, &reason_index, (bdmf_number *)&cpuData->cpu_object[cpuData->total_objects].trap_reason.mcast_control);

            reason_index.reason = rdpa_cpu_rx_reason_mcast_ipv6;
            rc = rc ? rc : rdpa_cpu_reason_stat_get(rdpa_cpu_obj, &reason_index, (bdmf_number *)&cpuData->cpu_object[cpuData->total_objects].trap_reason.mcast_ipv6);

            reason_index.reason = rdpa_cpu_rx_reason_bcast;
            rc = rc ? rc : rdpa_cpu_reason_stat_get(rdpa_cpu_obj, &reason_index, (bdmf_number *)&cpuData->cpu_object[cpuData->total_objects].trap_reason.bcast);

            reason_index.reason = rdpa_cpu_rx_reason_igmp;
            rc = rc ? rc : rdpa_cpu_reason_stat_get(rdpa_cpu_obj, &reason_index, (bdmf_number *)&cpuData->cpu_object[cpuData->total_objects].trap_reason.igmp);

            reason_index.reason = rdpa_cpu_rx_reason_mld;
            rc = rc ? rc : rdpa_cpu_reason_stat_get(rdpa_cpu_obj, &reason_index, (bdmf_number *)&cpuData->cpu_object[cpuData->total_objects].trap_reason.mld);

            reason_index.reason = rdpa_cpu_rx_reason_dhcp;
            rc = rc ? rc : rdpa_cpu_reason_stat_get(rdpa_cpu_obj, &reason_index, (bdmf_number *)&cpuData->cpu_object[cpuData->total_objects].trap_reason.dhcp);

            reason_index.reason = rdpa_cpu_rx_reason_hdr_err;
            rc = rc ? rc : rdpa_cpu_reason_stat_get(rdpa_cpu_obj, &reason_index, (bdmf_number *)&cpuData->cpu_object[cpuData->total_objects].trap_reason.hdr_err);

#if CHIP_VER < RDP_GEN_60
            reason_index.reason = rdpa_cpu_rx_reason_unknown_da;
            rc = rc ? rc : rdpa_cpu_reason_stat_get(rdpa_cpu_obj, &reason_index, (bdmf_number *)&cpuData->cpu_object[cpuData->total_objects].trap_reason.unknown_da);

            reason_index.reason = rdpa_cpu_rx_reason_mac_spoofing;
            rc = rc ? rc : rdpa_cpu_reason_stat_get(rdpa_cpu_obj, &reason_index, (bdmf_number *)&cpuData->cpu_object[cpuData->total_objects].trap_reason.mac_spoofing);

            reason_index.reason = rdpa_cpu_rx_reason_non_tcp_udp;
            rc = rc ? rc : rdpa_cpu_reason_stat_get(rdpa_cpu_obj, &reason_index, (bdmf_number *)&cpuData->cpu_object[cpuData->total_objects].trap_reason.non_tcp_udp);
#endif

            reason_index.reason = rdpa_cpu_rx_reason_ip_frag;
            rc = rc ? rc : rdpa_cpu_reason_stat_get(rdpa_cpu_obj, &reason_index, (bdmf_number *)&cpuData->cpu_object[cpuData->total_objects].trap_reason.ip_frag);

            reason_index.reason = rdpa_cpu_rx_reason_mcast_miss;
            rc = rc ? rc : rdpa_cpu_reason_stat_get(rdpa_cpu_obj, &reason_index, (bdmf_number *)&cpuData->cpu_object[cpuData->total_objects].trap_reason.mcast_miss);

            reason_index.reason = rdpa_cpu_rx_reason_ip_flow_miss;
            rc = rc ? rc : rdpa_cpu_reason_stat_get(rdpa_cpu_obj, &reason_index, (bdmf_number *)&cpuData->cpu_object[cpuData->total_objects].trap_reason.ip_flow_miss);

            reason_index.reason = rdpa_cpu_rx_reason_ttl_expired;
            rc = rc ? rc : rdpa_cpu_reason_stat_get(rdpa_cpu_obj, &reason_index, (bdmf_number *)&cpuData->cpu_object[cpuData->total_objects].trap_reason.ttl_expired);

            reason_index.reason = rdpa_cpu_rx_reason_parser_error;
            rc = rc ? rc : rdpa_cpu_reason_stat_get(rdpa_cpu_obj, &reason_index, (bdmf_number *)&cpuData->cpu_object[cpuData->total_objects].trap_reason.parser_error);

            reason_index.reason = rdpa_cpu_rx_reason_mtu_exceeded;
            rc = rc ? rc : rdpa_cpu_reason_stat_get(rdpa_cpu_obj, &reason_index, (bdmf_number *)&cpuData->cpu_object[cpuData->total_objects].trap_reason.mtu_exceeded);

            cpuData->total_objects++;
            bdmf_put(rdpa_cpu_obj);
        }
    }


    if (rc)
    {
        BAS_LOG_ERROR(("Get rdpa cpu statistics failed !"));
    }

    return rc;
}


static int rdpaUpdatePortQueues(bdmf_object_handle *egress_tm_obj, rdpa_egress_port_stat_t * portData)
{
    uint8_t num_queues = 0;
    int queue_id, idx;
    int rc = 0;
    rdpa_tm_queue_cfg_t queue_cfg = {};
    bdmf_object_handle subsidiary_egress_tm = 0;
    rdpa_stat_1way_t queue_stat = {};
    rdpa_stat_t queue_occupancy = {};

    if (*egress_tm_obj)
    {
        rdpa_subsidiary_type subsidiary_type;

        rdpa_egress_tm_subsidiary_type_get(*egress_tm_obj, &subsidiary_type);
        portData->egress_port[portData->total_ports].subsidiary_type = subsidiary_type;

        rc = rdpa_egress_tm_num_queues_get(*egress_tm_obj, &num_queues);

        BAS_LOG_MSG(("num_queues = %d\n", num_queues));

        num_queues = (num_queues > BAS_RDPA_MAX_NUM_QUEUES) ? BAS_RDPA_MAX_NUM_QUEUES : num_queues;

        for (queue_id = 0; queue_id < num_queues; queue_id++)
        {
            rc = rdpa_egress_tm_queue_cfg_get(*egress_tm_obj, queue_id, &queue_cfg);
            rc = rc ? rc: rdpa_egress_tm_queue_stat_get(*egress_tm_obj, queue_id, &queue_stat);
            rc = rc ? rc: rdpa_egress_tm_queue_occupancy_get(*egress_tm_obj, queue_id, &queue_occupancy);

            idx = portData->egress_port[portData->total_ports].num_of_queues;

            if (rc || (idx >= BAS_RDPA_MAX_NUM_QUEUES))
                continue;

            portData->egress_port[portData->total_ports].num_of_queues++;

            portData->egress_port[portData->total_ports].hw_queue[idx].id = queue_cfg.queue_id;
            portData->egress_port[portData->total_ports].hw_queue[idx].drop_threshold = queue_cfg.drop_threshold;
            portData->egress_port[portData->total_ports].hw_queue[idx].drop_alg = (unsigned int) queue_cfg.drop_alg;
            portData->egress_port[portData->total_ports].hw_queue[idx].passed_packets = queue_stat.passed.packets;
            portData->egress_port[portData->total_ports].hw_queue[idx].passed_bytes = queue_stat.passed.bytes;
            portData->egress_port[portData->total_ports].hw_queue[idx].discarded_packets = queue_stat.discarded.packets;
            portData->egress_port[portData->total_ports].hw_queue[idx].discarded_bytes = queue_stat.discarded.bytes;
            portData->egress_port[portData->total_ports].hw_queue[idx].occupancy_packets = queue_occupancy.packets;
            portData->egress_port[portData->total_ports].hw_queue[idx].occupancy_bytes = queue_occupancy.bytes;


            BAS_LOG_MSG(("queue_id = %d, drop_threshold=%d, passed_bytes=%d, passed_packets=%d, occupancy=%d\n",
                   queue_cfg.queue_id, queue_cfg.drop_threshold, queue_stat.passed.bytes, queue_stat.passed.packets, queue_occupancy.packets));

        }

        for (queue_id = 0; queue_id < num_queues; queue_id++)
        {
            rc = rdpa_egress_tm_subsidiary_get(*egress_tm_obj, queue_id, &subsidiary_egress_tm);
            rc = rc ? rc : rdpaUpdatePortQueues(&subsidiary_egress_tm, portData);
        }

        if (portData->egress_port[portData->total_ports].num_of_queues > 0)
            return 0;
        else
            return -1;
    }

    return -1;
}

int rdpaGetEgressPortsStats( rdpa_egress_port_stat_t * portData)
{
    int rc = 0;

    bdmf_object_handle rdpa_port_obj = 0;
    bdmf_object_handle rdpa_tcont_obj = 0;
    bdmf_object_handle rdpa_llid_obj = 0;
    rdpa_port_tm_cfg_t port_tm_cfg = {};
    int i = 0;
    portData->total_ports = 0;
    char port_name[IFNAMESIZE];
    bdmf_object_handle  egress_tm_obj = 0;
    bdmf_number index = 0;
    rdpa_port_stat_t port_stat = {};

    while ((rdpa_port_obj = bdmf_get_next(rdpa_port_drv(), rdpa_port_obj, NULL)))
    {
        /* just for protection on memory corruption */
        if (i++ >= BAS_RDPA_MAX_NUM_PORTS)
            continue;

        rdpa_port_name_get(rdpa_port_obj, port_name, IFNAMESIZE-1);
        rdpa_port_tm_cfg_get(rdpa_port_obj, &port_tm_cfg);
        rdpa_port_stat_get(rdpa_port_obj, &port_stat);

        STRNCPY( &portData->egress_port[portData->total_ports].name[0], IFNAMESIZE-1,
                    port_name, IFNAMESIZE-1);

        BAS_LOG_MSG(("rdpaGetEgressPortsStats port: %s\n", port_name));

        portData->egress_port[portData->total_ports].num_of_queues = 0;
        portData->egress_port[portData->total_ports].tx_ecn_pkt = port_stat.tx_ecn_pkt;
        portData->egress_port[portData->total_ports].tx_ecn_bytes = port_stat.tx_ecn_bytes;

        rc = rdpaUpdatePortQueues(&port_tm_cfg.sched, portData);

        if (!rc)
        {
            portData->total_ports++;
        }
    }

    while ((rdpa_tcont_obj = bdmf_get_next(rdpa_tcont_drv(), rdpa_tcont_obj, NULL)))
    {
        /* just for protection on memory corruption */
        if (i++ >= BAS_RDPA_MAX_NUM_PORTS)
            continue;

        rdpa_tcont_index_get(rdpa_tcont_obj, &index);

        rdpa_tcont_egress_tm_get(rdpa_tcont_obj, &egress_tm_obj);

        snprintf(portData->egress_port[portData->total_ports].name, IFNAMESIZE-1, "tcont%d", (int)index);

        BAS_LOG_MSG(("rdpaGetEgressPortsStats port: %s\n", portData->egress_port[portData->total_ports].name));

        portData->egress_port[portData->total_ports].num_of_queues = 0;
        rc = rdpaUpdatePortQueues(&egress_tm_obj, portData);

        if (!rc)
        {
            portData->total_ports++;
        }
    }

    while ((rdpa_llid_obj = bdmf_get_next(rdpa_llid_drv(), rdpa_llid_obj, NULL)))
    {
        /* just for protection on memory corruption */
        if (i++ >= BAS_RDPA_MAX_NUM_PORTS)
            continue;

        rdpa_llid_index_get(rdpa_llid_obj, &index);

        rdpa_llid_egress_tm_get(rdpa_llid_obj, &egress_tm_obj);

        snprintf(portData->egress_port[portData->total_ports].name, IFNAMESIZE-1, "llid%d", (int)index);

        BAS_LOG_MSG(("rdpaGetEgressPortsStats port: %s\n", portData->egress_port[portData->total_ports].name));

        portData->egress_port[portData->total_ports].num_of_queues = 0;
        rc = rdpaUpdatePortQueues(&egress_tm_obj, portData);

        if (!rc)
        {
            portData->total_ports++;
        }
    }

    if (rc)
    {
        BAS_LOG_MSG(("Get rdpa egress ports statistics failed !"));
    }

    return rc;
}

int rdpaEgressPortQueueActive( rdpa_egress_port_stat_t * portData, int i, int queue_id)
{
    /* always include both queues for dualq in report */
    if ((portData->egress_port[i].hw_queue[queue_id].passed_packets) ||
        (portData->egress_port[i].hw_queue[queue_id].discarded_packets) ||
        (portData->egress_port[i].hw_queue[queue_id].occupancy_packets) ||
        (portData->egress_port[i].subsidiary_type == rdpa_subsidiary_l4s))
            return 1;

    return 0;
}

int rdpaEgressPortActive( rdpa_egress_port_stat_t * portData, int i )
{
    int queue_id;

    for (queue_id = 0; queue_id < portData->egress_port[i].num_of_queues; queue_id++)
    {
        if (rdpaEgressPortQueueActive(portData, i, queue_id))
        {
            return 1;
        }
    }

    return 0;
}

/**
 *  Function: This function will
 *     1. 
 *     2. Convert to json format
 *     3. Return error code if any
 **/
int rdpa_telemetry_get_data( BAS_ObjectHandle objectRdpa )
{
    int                         rc                       = 0;
    int                         i                        = 0;
    int                         queue_id                 = 0;
    int                         stat_id                  = 0;

    BAS_ArrayHandle             objectNetworkStat       = NULL;
    BAS_ObjectHandle            objectItem              = NULL;
    BAS_ObjectHandle            objectCounters          = NULL;
    BAS_ObjectHandle            objectInfo              = NULL;
    BAS_ArrayHandle             objectQueueStat         = NULL;
    BAS_ArrayHandle             objectQueueStatistics   = NULL;
    BAS_ArrayHandle             objectPortsStat         = NULL;
    BAS_ArrayHandle             objectCpuStat           = NULL;
    BAS_ObjectHandle            objectQueueElem         = NULL;
    BAS_ObjectHandle            objectTrapReasons        = NULL;

    Rdpa_version_t              RdpaVer;
    rdpa_interface_stat_t *     networkData              = NULL;
    RdpaDropCounters_t          RdpaDropCounters;
    rdpa_cpu_stat_t *           cpuData                  = NULL;
    rdpa_egress_port_stat_t *   portData                 = NULL;


    memset(&RdpaVer, 0, sizeof(RdpaVer));
    rc = rdpaGetVersion(&RdpaVer);
    CHECK_ERROR_GOTO("Unable to get version data", rc, skipVerInfo);

    BAS_Object_AddString(objectRdpa, "rdpaVer", RdpaVer.rdpa_ver );
    BAS_Object_AddString(objectRdpa, "runnerVer", RdpaVer.runner_ver );

skipVerInfo:

    networkData = calloc( 1, sizeof(*networkData));
    CHECK_PTR_ERROR_GOTO( "Unable to allocate memory", networkData, rc, -1, error );

    rdpaGetProcNetDev( networkData );
    rdpaGetPathStats( networkData );

    objectNetworkStat = BAS_Object_AddArray( objectRdpa, "interface" );
    CHECK_PTR_GOTO( objectNetworkStat, skipNetworks );

    for (i = 0; (i < networkData->total_ifs) && (i < BAS_RDPA_NETWORK_MAX_NUM_IFS); i++)
    {
        /* we have reached the end of known networks */
        if (networkData->interface[i].name[0] == '\0')
        {
            break;
        }
        /* sanity check ... if the network name starts with a letter */
        if ((('a' <= networkData->interface[i].name[0]) && (networkData->interface[i].name[0] <= 'z')) ||
            (('A' <= networkData->interface[i].name[0]) && (networkData->interface[i].name[0] <= 'Z')))
        {
            objectItem = BAS_Array_AddObject( objectNetworkStat );
            CHECK_PTR_GOTO( objectItem, skipNetworks );

            BAS_Object_AddString(objectItem, "name", networkData->interface[i].name );
            BAS_Object_AddString(objectItem, "address", networkData->interface[i].ipv4_address );
            BAS_Object_AddString(objectItem, "addressV6", networkData->interface[i].ipv6_address );
            BAS_Object_AddUint64(objectItem, "rxBytes", networkData->interface[i].rx_bytes );
            BAS_Object_AddUint64(objectItem, "rxPackets", networkData->interface[i].rx_packets );
            BAS_Object_AddUint64(objectItem, "txBytes", networkData->interface[i].tx_bytes );
            BAS_Object_AddUint64(objectItem, "txPackets", networkData->interface[i].tx_packets );
            BAS_Object_AddUint64(objectItem, "rxErrors", networkData->interface[i].rx_errors );
            BAS_Object_AddUint64(objectItem, "txErrors", networkData->interface[i].tx_errors );
            BAS_Object_AddUint64(objectItem, "numActiveFlows", networkData->interface[i].num_active_flows );
            BAS_Object_AddUint64(objectItem, "hwAccelRxBytes", networkData->interface[i].hw_accel_rx_bytes );
            BAS_Object_AddUint64(objectItem, "hwAccelRxPackets", networkData->interface[i].hw_accel_rx_packets );
            BAS_Object_AddUint64(objectItem, "swAccelRxBytes", networkData->interface[i].sw_accel_rx_bytes );
            BAS_Object_AddUint64(objectItem, "swAccelRxPackets", networkData->interface[i].sw_accel_rx_packets );
            BAS_Object_AddUint64(objectItem, "hwAccelTxBytes", networkData->interface[i].hw_accel_tx_bytes );
            BAS_Object_AddUint64(objectItem, "hwAccelTxPackets", networkData->interface[i].hw_accel_tx_packets );
            BAS_Object_AddUint64(objectItem, "swAccelTxBytes", networkData->interface[i].sw_accel_tx_bytes );
            BAS_Object_AddUint64(objectItem, "swAccelTxPackets", networkData->interface[i].sw_accel_tx_packets );
        }
    }

skipNetworks:

    objectCounters = BAS_Object_AddObject( objectRdpa, "dropCounters" );
    CHECK_PTR_GOTO( objectCounters, skipDropCounters );

    objectInfo = BAS_Object_AddObject( objectCounters, "generalDropCounter" );
    CHECK_PTR_GOTO( objectInfo, skipDropCounters );

    memset(&RdpaDropCounters, 0, sizeof(RdpaDropCounters));
    rc = rdpaGetDropCounters(&RdpaDropCounters);
    CHECK_ERROR_GOTO("Unable to get drop counters", rc, skipDropCounters);

    BAS_Object_AddUint64(objectInfo, "connectionActionDrop", RdpaDropCounters.connection_action_drop );
    BAS_Object_AddUint64(objectInfo, "cpuRxRingCongestionDrop", RdpaDropCounters.cpu_rx_ring_congestion_drop );
    BAS_Object_AddUint64(objectInfo, "cpuTxCopyNoFpmDrop", RdpaDropCounters.cpu_tx_copy_no_fpm_drop );
    BAS_Object_AddUint64(objectInfo, "cpuRxMeterDrop", RdpaDropCounters.cpu_rx_meter_drop );
    BAS_Object_AddUint64(objectInfo, "ingressResourcesCongestionDrop", RdpaDropCounters.ingress_resources_congestion_drop );
    BAS_Object_AddUint64(objectInfo, "egressResourcesCongestionDrop", RdpaDropCounters.egress_resources_congestion_drop );
    BAS_Object_AddUint64(objectInfo, "ingressRateLimitDrop", RdpaDropCounters.ingress_rate_limit_drop );
    BAS_Object_AddUint64(objectInfo, "qmWredDrop", RdpaDropCounters.qm_wred_drop );
    BAS_Object_AddUint64(objectInfo, "qmFpmCongDrop", RdpaDropCounters.qm_fpm_cong_drop );
    BAS_Object_AddUint64(objectInfo, "qmDdrPdCongDrop", RdpaDropCounters.qm_ddr_pd_cong_drop );
    BAS_Object_AddUint64(objectInfo, "qmDdrByteCongDrop", RdpaDropCounters.qm_ddr_byte_cong_drop );
    BAS_Object_AddUint64(objectInfo, "qmPdCongDrop", RdpaDropCounters.qm_pd_cong_drop );
    BAS_Object_AddUint64(objectInfo, "qmPsramEgressCongDrop", RdpaDropCounters.qm_psram_egress_cong_drop );


    objectInfo = BAS_Object_AddObject( objectCounters, "ddosAttackDropCounter" );
    CHECK_PTR_GOTO( objectInfo, skipDropCounters );

    BAS_Object_AddUint64(objectInfo, "macSaEqDa", RdpaDropCounters.dos_attack_mac_sa_eq_da );
    BAS_Object_AddUint64(objectInfo, "ipLand", RdpaDropCounters.dos_attack_ip_land );
    BAS_Object_AddUint64(objectInfo, "tcpBlat", RdpaDropCounters.dos_attack_tcp_blat );
    BAS_Object_AddUint64(objectInfo, "udpBlat", RdpaDropCounters.dos_attack_udp_blat );
    BAS_Object_AddUint64(objectInfo, "tcpNullscan", RdpaDropCounters.dos_attack_tcp_nullscan );
    BAS_Object_AddUint64(objectInfo, "tcpXmasscan", RdpaDropCounters.dos_attack_tcp_xmasscan );
    BAS_Object_AddUint64(objectInfo, "tcpSynfinscan", RdpaDropCounters.dos_attack_tcp_synfinscan );
    BAS_Object_AddUint64(objectInfo, "tcpSynerror", RdpaDropCounters.dos_attack_tcp_synerror );
    BAS_Object_AddUint64(objectInfo, "tcpShorthdr", RdpaDropCounters.dos_attack_tcp_shorthdr );
    BAS_Object_AddUint64(objectInfo, "tcpFragerror", RdpaDropCounters.dos_attack_tcp_fragerror );
    BAS_Object_AddUint64(objectInfo, "icmpv4Fragment", RdpaDropCounters.dos_attack_icmpv4_fragment );
    BAS_Object_AddUint64(objectInfo, "icmpv6Fragment", RdpaDropCounters.dos_attack_icmpv6_fragment );
    BAS_Object_AddUint64(objectInfo, "icmpv4Longping", RdpaDropCounters.dos_attack_icmpv4_longping );
    BAS_Object_AddUint64(objectInfo, "icmpv6Longping", RdpaDropCounters.dos_attack_icmpv6_longping );

skipDropCounters:

    portData = calloc( 1, sizeof(*portData));
    CHECK_PTR_ERROR_GOTO( "portData not allocated in memory", portData, rc, -1, error );

    rdpaGetEgressPortsStats( portData );

    objectPortsStat = BAS_Object_AddArray( objectRdpa, "egressPortsStat" );
    CHECK_PTR_GOTO( objectPortsStat, skipPorts );

    for (i = 0; (i < portData->total_ports) && (i < BAS_RDPA_MAX_NUM_PORTS); i++)
    {
        /* we have reached the end of known networks */
        /*if (portData->egress_port[i].name[0] == '\0')
        {
            break;
        }*/

        if (!rdpaEgressPortActive( portData, i ))
            continue;

        /* sanity check ... if the network name starts with a letter */
        if (((('a' <= portData->egress_port[i].name[0]) && (portData->egress_port[i].name[0] <= 'z')) ||
             (('A' <= portData->egress_port[i].name[0]) && (portData->egress_port[i].name[0] <= 'Z'))) &&
            (portData->egress_port[i].num_of_queues))
        {
            objectItem = BAS_Array_AddObject( objectPortsStat );
            CHECK_PTR_GOTO( objectItem, skipPorts );

            BAS_Object_AddString( objectItem, "name", portData->egress_port[i].name );

            objectQueueStat = BAS_Object_AddArray( objectItem, "hwQueue" );
            CHECK_PTR_GOTO( objectQueueStat, skipPorts );

            for (queue_id = 0; queue_id < portData->egress_port[i].num_of_queues; queue_id++)
            {
                uint64_t tx_ecn_pkt, tx_ecn_bytes;

                if (!rdpaEgressPortQueueActive( portData, i, queue_id ))
                    continue;

                objectItem = BAS_Array_AddObject( objectQueueStat );
                CHECK_PTR_GOTO( objectItem, skipPorts );


                BAS_Object_AddUint32( objectItem, "id", portData->egress_port[i].hw_queue[queue_id].id );
                BAS_Object_AddUint64( objectItem, "dropThreshold", portData->egress_port[i].hw_queue[queue_id].drop_threshold );
                if (portData->egress_port[i].hw_queue[queue_id].drop_alg == rdpa_tm_drop_alg_dualq_laqm)
                {
                    /* patch to support old enum with existing dualq_pi2: "tail", "red", "wred", "flow", "codel", "pi2", "dualq_pi2", "dualq_laqm" */
                    portData->egress_port[i].hw_queue[queue_id].drop_alg = rdpa_tm_drop_alg_dualq_laqm + 1;
                }
                BAS_Object_AddUint32( objectItem, "dropAlg", portData->egress_port[i].hw_queue[queue_id].drop_alg );
                BAS_Object_AddUint64( objectItem, "passedPackets", portData->egress_port[i].hw_queue[queue_id].passed_packets );
                BAS_Object_AddUint64( objectItem, "passedBytes", portData->egress_port[i].hw_queue[queue_id].passed_bytes );
                BAS_Object_AddUint64( objectItem, "discardedPackets", portData->egress_port[i].hw_queue[queue_id].discarded_packets );
                BAS_Object_AddUint64( objectItem, "discardedBytes", portData->egress_port[i].hw_queue[queue_id].discarded_bytes );
                BAS_Object_AddUint64( objectItem, "occupancyPackets", portData->egress_port[i].hw_queue[queue_id].occupancy_packets );
                BAS_Object_AddUint64( objectItem, "occupancyBytes", portData->egress_port[i].hw_queue[queue_id].occupancy_bytes );


                /* update dualq statistics */
                if (portData->egress_port[i].subsidiary_type == rdpa_subsidiary_l4s)
                {
                    tx_ecn_pkt = portData->egress_port[i].tx_ecn_pkt;
                    tx_ecn_bytes = portData->egress_port[i].tx_ecn_bytes;
                }
                else
                {
                    tx_ecn_pkt = 0;
                    tx_ecn_bytes = 0;
                }

                BAS_Object_AddUint64( objectItem, "tx_ecn_pkt", tx_ecn_pkt );
                BAS_Object_AddUint64( objectItem, "tx_ecn_bytes", tx_ecn_bytes );

                if (portDataBins)
                {
                    objectQueueStatistics = BAS_Object_AddArray( objectItem, "latencyHist" );
                    CHECK_PTR_GOTO( objectQueueStatistics, skipPorts );

                    for (stat_id = 0; stat_id < BAS_RDPA_HISTOGRAM_LENGTH; stat_id++)
                    {
                        BAS_Array_AddUint64(objectQueueStatistics, portDataBins->egress_port[i].hw_queue[queue_id].latency_hist[stat_id]);
                    }

                    objectQueueStatistics = BAS_Object_AddArray( objectItem, "transmitRateHist" );
                    CHECK_PTR_GOTO( objectQueueStatistics, skipPorts );

                    for (stat_id = 0; stat_id < BAS_RDPA_HISTOGRAM_LENGTH; stat_id++)
                    {
                        BAS_Array_AddUint64(objectQueueStatistics, portDataBins->egress_port[i].hw_queue[queue_id].transmit_rate_hist[stat_id]);
                    }

                    objectQueueStatistics = BAS_Object_AddArray( objectItem, "discardRateHist" );
                    CHECK_PTR_GOTO( objectQueueStatistics, skipPorts );

                    for (stat_id = 0; stat_id < BAS_RDPA_HISTOGRAM_LENGTH; stat_id++)
                    {
                        BAS_Array_AddUint64(objectQueueStatistics, portDataBins->egress_port[i].hw_queue[queue_id].discard_rate_hist[stat_id]);
                    }
                }
            }
        }
    }

skipPorts:

    objectCpuStat = BAS_Object_AddArray( objectRdpa, "cpuInterfaceStat" );
    CHECK_PTR_GOTO( objectCpuStat, skipCpuStats );

    cpuData = calloc( 1, sizeof(*cpuData));
    CHECK_PTR_ERROR_GOTO( "Unable to allocate memory", cpuData, rc, -1, error );

    rdpaGetCpuStats( cpuData );

    for (i = 0; i < (cpuData->total_objects) && i < (BAS_RDPA_MAX_NUM_CPU_OBJ); i++)
    {
        /* we have reached the end of known networks */
        if (cpuData->cpu_object[i].name[0] == '\0')
        {
            break;
        }
        /* sanity check ... if the name starts with a letter */
        if (((('a' <= cpuData->cpu_object[i].name[0]) && (cpuData->cpu_object[i].name[0] <= 'z')) ||
             (('A' <= cpuData->cpu_object[i].name[0]) && (cpuData->cpu_object[i].name[0] <= 'Z'))) &&
            (cpuData->cpu_object[i].num_of_queues))
        {
            objectItem = BAS_Array_AddObject( objectCpuStat );
            CHECK_PTR_GOTO( objectItem, skipCpuStats );

            BAS_Object_AddString( objectItem, "name", cpuData->cpu_object[i].name );

            objectQueueStat = BAS_Object_AddArray( objectItem, "queue" );
            CHECK_PTR_GOTO( objectQueueStat, skipCpuStats );

            for (queue_id = 0; queue_id < (cpuData->cpu_object[i].num_of_queues) && (queue_id < BAS_RDPA_MAX_NUM_QUEUES); queue_id++)
            {
                objectQueueElem = BAS_Array_AddObject( objectQueueStat );
                CHECK_PTR_GOTO( objectQueueElem, skipCpuStats );

                BAS_Object_AddUint32( objectQueueElem, "id", cpuData->cpu_object[i].queue[queue_id].id );
                BAS_Object_AddUint64( objectQueueElem, "receivedPackets", cpuData->cpu_object[i].queue[queue_id].received_packets );
                BAS_Object_AddUint64( objectQueueElem, "interrupts", cpuData->cpu_object[i].queue[queue_id].interrupts );
                BAS_Object_AddUint64( objectQueueElem, "discardedPackets", cpuData->cpu_object[i].queue[queue_id].dropped_packets );
            }

            objectTrapReasons = BAS_Object_AddObject( objectItem, "trapReasons" );
            CHECK_PTR_GOTO( objectTrapReasons, skipCpuStats );

            BAS_Object_AddUint64(objectTrapReasons, "mcast", cpuData->cpu_object[i].trap_reason.mcast );
            BAS_Object_AddUint64(objectTrapReasons, "mcastL2", cpuData->cpu_object[i].trap_reason.mcast_l2 );
            BAS_Object_AddUint64(objectTrapReasons, "mcastIpv4", cpuData->cpu_object[i].trap_reason.mcast_ipv4 );
            BAS_Object_AddUint64(objectTrapReasons, "mcastIpv6", cpuData->cpu_object[i].trap_reason.mcast_ipv6 );
            BAS_Object_AddUint64(objectTrapReasons, "mcastControl", cpuData->cpu_object[i].trap_reason.mcast_control );
            BAS_Object_AddUint64(objectTrapReasons, "bcast", cpuData->cpu_object[i].trap_reason.bcast );
            BAS_Object_AddUint64(objectTrapReasons, "igmp", cpuData->cpu_object[i].trap_reason.igmp );
            BAS_Object_AddUint64(objectTrapReasons, "mld", cpuData->cpu_object[i].trap_reason.mld);
            BAS_Object_AddUint64(objectTrapReasons, "dhcp", cpuData->cpu_object[i].trap_reason.dhcp );
            BAS_Object_AddUint64(objectTrapReasons, "hdrErr", cpuData->cpu_object[i].trap_reason.hdr_err );
            BAS_Object_AddUint64(objectTrapReasons, "unknownDa", cpuData->cpu_object[i].trap_reason.unknown_da );
            BAS_Object_AddUint64(objectTrapReasons, "ipFrag", cpuData->cpu_object[i].trap_reason.ip_frag );
            BAS_Object_AddUint64(objectTrapReasons, "macSpoofing", cpuData->cpu_object[i].trap_reason.mac_spoofing );
            BAS_Object_AddUint64(objectTrapReasons, "mcastMiss", cpuData->cpu_object[i].trap_reason.mcast_miss );
            BAS_Object_AddUint64(objectTrapReasons, "ipSec", cpuData->cpu_object[i].trap_reason.ipsec );
            BAS_Object_AddUint64(objectTrapReasons, "nonTcpUdp", cpuData->cpu_object[i].trap_reason.non_tcp_udp );
            BAS_Object_AddUint64(objectTrapReasons, "ipFlowMiss", cpuData->cpu_object[i].trap_reason.ip_flow_miss );
            BAS_Object_AddUint64(objectTrapReasons, "tcpFlags", cpuData->cpu_object[i].trap_reason.tcp_flags );
            BAS_Object_AddUint64(objectTrapReasons, "ttlExpired", cpuData->cpu_object[i].trap_reason.ttl_expired );
            BAS_Object_AddUint64(objectTrapReasons, "parserError", cpuData->cpu_object[i].trap_reason.parser_error );
            BAS_Object_AddUint64(objectTrapReasons, "mtuExceeded", cpuData->cpu_object[i].trap_reason.mtu_exceeded );
        }
    }

skipCpuStats:

error:

    FRE( networkData );
    FRE( cpuData );
    FRE( portData );

    return(rc);
}
