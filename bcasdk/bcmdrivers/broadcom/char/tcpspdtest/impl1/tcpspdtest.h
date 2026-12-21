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
* File Name  : tcpspdtest.h
*
* Description: This file contains the Broadcom Tcp Speed Test global definitions.
*
*  Created on: Dec 6, 2016
*      Author: yonatani, ilanb
*******************************************************************************
*/

#ifndef __TCPSPDTEST_H_INCLUDED__
#define __TCPSPDTEST_H_INCLUDED__

#include <linux/netdevice.h>
#include <linux/rtnetlink.h>
#include <linux/errno.h>
#include <linux/types.h>
#include <linux/skbuff.h>
#include <linux/ip.h>
#include <linux/in.h>
#include <net/tcp.h>
#include <net/inet_connection_sock.h>
#include <net/request_sock.h>
#include "bdmf_interface.h"
#include "rdpa_cpu.h"
#include "spdt_defs.h"
#include "tcpspdtest_defs.h"

/******************************************** Defines ********************************************/
//#define TCPSPD_DEBUG

#define PROC_DIR "driver/tcpspdtest"

/* TCPSPDTEST commands */
#define TCPSPD_CMD_ALLOC_STREAM_STR    "alloc_stream"
#define TCPSPD_CMD_FREE_STREAM_STR     "free_stream"
#define TCPSPD_CMD_CONNECT_STR         "connect"
#define TCPSPD_CMD_LISTEN_STR          "listen"
#define TCPSPD_CMD_ACCEPT_STR          "accept"
#define TCPSPD_CMD_DISCONNECT_STR      "disconnect"
#define TCPSPD_CMD_RELEASE_STR         "release"
#define TCPSPD_CMD_DOWNLOAD_STR        "download"
#define TCPSPD_CMD_UPLOAD_STR          "upload"
#define TCPSPD_CMD_STATS_STR           "stats"
#define TCPSPD_CMD_BANDWIDTH_STR       "bandwidth"
#define TCPSPD_CMD_RWND_STR            "rwnd"
#define TCPSPD_CMD_CWND_STR            "cwnd"
#define TCPSPD_CMD_RTO_STR             "rto"
#define TCPSPD_CMD_UP_RATELIMIT_STR    "ratelimit"
#define TCPSPD_CMD_DYNACK_STR          "dynack"
#define TCPSPD_CMD_SHOW_CFG_STR        "show"

/* TCPSPDTEST protocols */
#define TCPSPD_PROTOCOL_HTTP_STR     "http"
#define TCPSPD_PROTOCOL_FTP_STR      "ftp"


/******************************************** Macros *********************************************/
#ifdef TCPSPD_DEBUG
#define tc_debug(fmt, ...) \
       pr_info("%s:%d "fmt,__FUNCTION__, __LINE__, ##__VA_ARGS__)
#else
#define tc_debug(fmt, ...) \
       no_printk(KERN_DEBUG pr_fmt(fmt), ##__VA_ARGS__)
#endif

#define tc_err(fmt, ...) \
    pr_err("%s:%d Error! "fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__)

#define tc_info(fmt, ...) \
    pr_info(fmt, ##__VA_ARGS__);


/******************************************** Types **********************************************/
typedef enum
{
    TCPSPD_MODE_NONE = 0,
    TCPSPD_MODE_HTTP = 80,
    TCPSPD_MODE_FTP = 21,
    TCPSPD_MODE_IPERF3 = TCPSPD_MODE_FTP, /* Similar handling, port is meaningless as mode is not configurable from procfs */
    TCPSPD_MODE_BASIC = TCPSPD_MODE_FTP,  /* Similar handling, similarily to above */
} tcpspd_mode_t;

typedef enum
{
    TCPSPD_STATE_FREE,
    TCPSPD_STATE_ALLOCATED,
    TCPSPD_STATE_CONNECTED,
    TCPSPD_STATE_LISTENING,
    TCPSPD_STATE_DISCONNECTED,
    TCPSPD_STATE_RELEASED,
    TCPSPD_STATE_RUNNING,
    TCPSPD_STATE_DONE_DATA,
} tcpspd_state_t;

typedef enum
{
    TCPSPD_LISTEN_STATE_OFF,
    TCPSPD_LISTEN_STATE_ON,
    TCPSPD_LISTEN_STATE_DONE,
} tcpspd_listen_stream_status_t;


typedef struct
{
    struct socket       *srv_socket;
    struct socket       *udp_socket;     /* Client socket (sk) reference, released with sockfd_put */
    struct socket       *udp_srv_socket; /* Server/listen socket reference, released with sockfd_put */
    tcpspd_mode_t       mode;
    spdt_stream_dir_t   action;
    tcpspd_state_t        state;
    spdt_stream_params_t  stream_params;
    struct sock           *sk;
    uint8_t             end_of_test_spd_report:1;
    uint8_t             add_flow:1;
    uint8_t             hw_accel:1;
    uint8_t             emitted:1;
    uint8_t             sinitted:1;
    uint8_t             refpkt:1;
    uint8_t             queue_depth_pending:1;
    uint16_t            payload_offset;
    struct net_device   *netdev;
    atomic_t            wait_listen_stream_status;
    uint32_t            tcp_disconnect_stats[TCP_MAX_STATES]; /* disconnect stats while closing the socket */
    struct net_device   *host_dev;
} tcpspd_t;

extern int rnr_engine;
extern tcpspd_t g_tcpspd[];
#define STREAM_IS_HWACCEL(idx) (rnr_engine && g_tcpspd[(idx)].hw_accel)

extern tcp_spdt_rep_t g_spd_report[];
extern struct rtnl_link_stats64 g_spd_iface_stats_start[];
extern bcm_recycle_key_t tcp_buff_recycle_key;
extern void *tcp_buff_recycle_key_ptr;

/******************************************** Functions ******************************************/
/* #ib#todo#: split to .h files */
int tcpspd_cmd_listen(uint8_t stream_idx, int sockfd, spdt_stream_dir_t dir, tcpspd_mode_t mode, spdt_conn_params_t *params);
int tcpspd_cmd_accept(uint8_t *stream_idx, int sockfd, spdt_conn_params_t *params);
int tcpspd_cmd_connect(uint8_t stream_idx, spdt_stream_dir_t dir, tcpspd_mode_t mode, spdt_conn_params_t *params);
int tcpspd_cmd_download(uint8_t stream_idx,  char *host_str, char *filename, uint64_t length);
int tcpspd_cmd_upload(uint8_t stream_idx, char *filename, uint64_t length);
int tcpspd_cmd_oob_send(uint8_t stream_idx, char *buff, uint64_t length);
int tcpspd_cmd_msg_send(uint8_t stream_idx, char *buff, uint64_t length);
int tcpspd_cmd_msg_recv(uint8_t stream_idx, char *buff, uint64_t length, uint64_t *received);
int tcpspd_cmd_disconnect(uint8_t stream_idx);
int tcpspd_cmd_release(uint8_t stream_idx);
int tcpspd_udp_abort(uint8_t stream_idx);
int tcpspd_cmd_stream_idx(uint8_t *stream_idx, uint8_t *num_streams, tcpspdtest_genl_cmd_param_t cmd_param);
int tcpspd_cmd_protocol(uint8_t stream_idx, spdt_proto_t *protocol, tcpspdtest_genl_cmd_param_t cmd_param);
int tcpspd_cmd_stream_params(uint8_t stream_idx, spdt_stream_params_t *req_stream_params, spdt_stream_params_t *stream_params, tcpspdtest_genl_cmd_param_t cmd_param);
int tcpspd_cmd_num_streams(uint8_t stream_idx, uint8_t *num_streams, uint8_t *num_udp_streams);
int tcpspd_cmd_speed_report_blocking(uint8_t stream_idx);

int tcpspd_prtcl_send_request_and_wait_ack(uint8_t stream_idx, uint8_t *reqstr, int len);
int tcpspd_prtcl_http_download_request(uint8_t stream_idx, unsigned char *host_str, unsigned char *filename);
int tcpspd_prtcl_http_upload_request(uint8_t stream_idx, unsigned char *filename, uint64_t upload_size);
int tcpspd_prtcl_ftp_download_request(uint8_t stream_idx, uint64_t download_size);
int tcpspd_prtcl_ftp_upload_request(uint8_t stream_idx, uint64_t upload_size);
int tcpspd_prtcl_nf_hook(uint8_t stream_idx, struct sk_buff *skb, unsigned int hooknum, int *nf_rc);

int tcpspd_get_iface_stats_by_stream(uint8_t stream_idx, struct rtnl_link_stats64 *dev_stats);

/* UDP and TCP engine functions */
int udpspd_engine_init(void);
int _tcp_recv(pNBuff_t nbuff, BlogFcArgs_t *fc_args);
int tcpspd_engine_packet_rcv(void *buff);
void tcpspd_print_addr(struct sockaddr_storage *addr);
void tcpspd_print_conn_params(spdt_conn_params_t *params);
void tcpspd_print_stream_params(spdt_stream_params_t *params);
void tcpspd_print_context(uint8_t idx);
int tcpspd_pkt_to_runner_start_arr(uint8_t stream_idx, uint32_t seq, uint16_t rss);
void tcp_pNBuff_recycle_hook(pNBuff_t pNBuff, unsigned long context, uint32_t flags);
int udpspd_engine_shutdown(void);
int rdpa_irq_queue_get(int index);

static __inline__ long tcpspd_calc_delay_us(struct timespec64 *start_time, struct timespec64 *end_time)
{
    return (end_time->tv_sec - start_time->tv_sec) * 1000000 + (end_time->tv_nsec - start_time->tv_nsec)/1000;
}

static __inline__ void tcpspd_timespec_add_us(struct timespec64 *end_time, uint32_t add_usec)
{
    end_time->tv_nsec += add_usec * 1000;
    if (1000000000 < end_time->tv_nsec)
    {
        uint32_t add_sec = end_time->tv_nsec / 1000000000;
        if (add_sec > 1) printk("=== add_sec:%u\n", add_sec);
        end_time->tv_sec += add_sec;
        end_time->tv_nsec -= add_sec * 1000000000;
    }
}

#endif /* __TCPSPDTEST_H_INCLUDED__ */
