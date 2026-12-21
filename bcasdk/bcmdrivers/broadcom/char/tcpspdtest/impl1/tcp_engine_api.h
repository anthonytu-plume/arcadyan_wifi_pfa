/*
<:copyright-BRCM:2018:DUAL/GPL:standard

   Copyright (c) 2018 Broadcom 
   All Rights Reserved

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
*******************************************************************************
* File Name  : tcp_engine_api.h
*
* Description: This file contains the Broadcom Tcp Speed Test Engine API definitions.
*
*  Created on: Dec 6, 2016
*      Author: Nikolai Iosifov
*******************************************************************************
*/

#ifndef __TCP_ENGINE_API_H_INCLUDED__
#define __TCP_ENGINE_API_H_INCLUDED__

#include "tcpspdtest_defs.h"

#if defined(CONFIG_CRDP)
#define TCP_ENGINE_MAX_BANDWIDTH_MBPS     50000
#else
#define TCP_ENGINE_MAX_BANDWIDTH_MBPS     10000
#endif
#define TCP_ENGINE_MIN_RWMD_BYTES         1000
#define TCP_ENGINE_MAX_RWMD_BYTES         20000000
#define TCP_ENGINE_CWND_INITIAL_MIN_MSS   1         /* Minimum configure allowed value for cwnd initial value in mss */
#define TCP_ENGINE_CWND_INITIAL_MAX_MSS   4         /* Maximum configure allowed value for cwnd initial value in mss */
#define TCP_ENGINE_CWND_MAX_MIN_MSS       (1<<3)    /* Minimum configure allowed value for cwnd_max in mss */
#define TCP_ENGINE_CWND_MAX_MSS           (1<<14)   /* Defualt value for cwnd_max in mss */

#define TCP_ENGINE_DYNACK_THR_DEFAULT 8
#define TCP_ENGINE_DYNACK_THR_MAX     255

#define ICMP_PING_IPV4_LEN  (ETH_HLEN + sizeof(struct iphdr) + sizeof(struct icmphdr))
#define ICMP_PING_IPV6_LEN  (ETH_HLEN + sizeof(struct ipv6hdr) + sizeof(struct icmp6hdr))

typedef void (* tcp_engine_complete_cb_t)(uint8_t stream_idx, void *data, uint16_t len, struct timespec64 time_end);
typedef void (* tcp_engine_response_cb_t)(uint8_t stream_idx, void *data, uint16_t len);

/* Parameters that are set once during module init */
typedef struct
{
    uint32_t pktbuf_size; 
    uint32_t rto_list_len;  
} tcp_engine_config_t;

/* Parameters that are set each time connection is started */
typedef struct
{
    uint16_t bandwidth_Mbps;
    uint32_t rwnd_bytes;
    uint16_t cwnd_initial_mss;     /* initial congestion window size in MSS */
    uint16_t cwnd_initial_thr_mss; /* initial congestion window threshold size in MSS */
    uint16_t cwnd_max_mss;         /* max congestion window size in MSS */
} tcp_engine_conn_config_t;

/******************************************** Functions ******************************************/
int tcp_engine_ping_reply(void *data_iph, uint16_t ping_seq, uint16_t id);
int tcpspd_engine_hijack_hook_conn_learn(uint8_t stream_idx, void *data, int update_conn_info, uint8_t hook_in);
int tcpspd_engine_hijack_tcp_in(uint8_t stream_idx, void *data);
int tcpspd_engine_hijack_tcp_out(uint8_t stream_idx, void *data, uint8_t ip_summed);
int tcpspd_engine_hijack_tcp_in6(uint8_t stream_idx, void *data);
int tcpspd_engine_hijack_tcp_out6(uint8_t stream_idx, void *data, uint8_t ip_summed);
uint32_t tcpspd_engine_get_expected_request_ack_seq(uint8_t stream_idx, uint16_t size);
void tcpspd_engine_update_seq_for_request(uint8_t stream_idx, uint32_t seq);
int tcpspd_engine_send_request(uint8_t stream_idx, uint8_t *data, uint16_t size);
int tcpspd_engine_send_data(uint8_t stream_idx, uint8_t *data, uint16_t size);
int tcpspd_engine_start_tx(uint8_t stream_idx, uint64_t size);
void tcpspd_engine_print_stats(void);
int tcpspd_engine_init_icmp(uint8_t stream_idx);
void tcpspd_engine_set_state_up(uint8_t stream_idx);
void tcpspd_engine_set_test_on_off(uint8_t is_on, uint8_t stream_idx);
int tcpspd_engine_is_state_up(uint8_t stream_idx);
int tcpspd_engine_stream_init(uint8_t stream_idx);
int tcpspd_engine_is_sock_learned(uint8_t stream_idx);
void tcpspd_engine_set_sack(uint8_t stream_idx);
void tcpspd_engine_pkt_retransmit_set(uint8_t stream_idx, uint32_t num_pkt);
void tcpspd_engine_set_mss(uint8_t stream_idx, uint32_t snd_mss, uint32_t adv_mss);
void tcpspd_engine_set_resp_handle_token(uint8_t stream_idx, uint16_t num);
void tcpspd_engine_set_peer(uint8_t stream_idx, uint32_t peer_win);
void tcpspd_engine_set_txwscale(uint8_t stream_idx, uint8_t txwscale);
void tcpspd_engine_set_rtt(uint8_t stream_idx, uint32_t rtt);
int tcpspd_engine_set_rwnd(uint8_t stream_idx, uint32_t rwnd_bytes, uint32_t rtt, uint8_t wsacle, uint16_t bandwidth_Mbps);
int tcpspd_engine_set_cwnd(uint8_t stream_idx, uint16_t cwnd_initial_mss, uint16_t cwnd_max_mss, uint16_t bandwidth_Mbps);
uint32_t tcpspd_engine_get_rtt(uint8_t stream_idx);
int tcpspd_engine_set_rto(uint32_t initial_rto_usec, uint16_t rto_ratio, uint8_t is_dynamic_rto_time);
int tcpspd_engine_set_bucket_ratelimit(uint8_t is_enabled, uint32_t rate_Mbps);
int tcpspd_engine_set_dynack(uint8_t thr_max);
int tcpspd_engine_set_rwnd_dyn(uint8_t is_set, uint8_t *is_enabled);
int tcpspd_engine_set_cwnd_dyn(uint8_t is_set, uint8_t *is_enabled);
void tcpspd_engine_show_global_settings(tcp_engine_conn_config_t *hw_config, tcp_engine_conn_config_t *sw_config);
int tcpspd_engine_set_spdsts_print(uint8_t is_enabled, uint8_t is_total, uint32_t interval_ms);
void tcpspd_engine_print_last_spdsts(uint8_t stream_idx);
void tcpspd_engine_set_expected_bytes(uint8_t stream_idx, uint64_t bytes);
void tcpspd_engine_cpu_flow_learn_set(uint8_t stream_idx, uint8_t val);
uint8_t tcpspd_engine_cpu_flow_learn_get(uint8_t stream_idx);
uint64_t tcpspd_engine_get_expected_bytes(uint8_t stream_idx);
int tcpspd_engine_get_bytes(uint8_t stream_idx, uint64_t *bytes);
int tcpspd_engine_init_rto_sack(uint8_t stream_idx);
int tcpspd_engine_uninit_rto_sack(uint8_t stream_idx);
int tcpspd_engine_init_rnr_download(uint8_t stream_idx, uint16_t req_pkt_size, uint8_t is_update);
int tcpspd_engine_uninit_rnr_download(uint8_t stream_idx);
int tcpspd_engine_init_rnr_upload(uint8_t stream_idx, uint16_t req_pkt_size);
int tcpspd_engine_uninit_rnr_upload(uint8_t stream_idx);
int tcpspd_engine_init_tcb(uint8_t stream_idx, uint8_t is_upload, tcp_engine_response_cb_t response_cb, tcp_engine_complete_cb_t complete_cb);
int tcpspd_engine_is_fin_rst(uint8_t stream_idx, void *data);
int tcpspd_engine_disconnect(uint8_t stream_idx, void *data);
void tcpspd_engine_conn_config_set(uint8_t stream_idx, tcp_engine_conn_config_t *config);

int tcpspd_engine_init(tcp_engine_config_t *config);
int tcpspd_engine_shutdown(void);
void tcpspd_engine_modify_queue_depth(uint8_t stream_idx, uint8_t is_on);

#endif /* __TCP_ENGINE_API_H_INCLUDED___ */
