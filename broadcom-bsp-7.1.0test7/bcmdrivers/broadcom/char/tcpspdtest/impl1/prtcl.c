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
* File Name  : prtcl.c
*
* Description: This file contains the Broadcom Tcp Speed Test Protocols Implementation.
*
*  Created on: Dec 6, 2016
*      Author: yonatani, ilanb
*******************************************************************************
*/

#include <linux/inet.h>
#include <linux/string.h>
#include "tcpspdtest.h"
#include "sock_mgr.h"
#include "tcp_engine_api.h"
#include "genl_msgs.h"

/******************************************** Defines ********************************************/
/* HTTP defines */
#define HTTP_STR_LEN           256
#define HTTP_REQ_GET           "GET /%s HTTP/1.1\r\nHost: %s\r\nConnection: keep-alive\r\nAccept: */*\r\n\r\n"

#define HTTP_POST              "POST /%s HTTP/1.1\r\nHost: %pISpc\r\nConnection: keep-alive\r\n"\
                                    "Content-Type: application/x-binary\r\nContent-Length: %llu\r\nContent-Disposition: attachment; filename=\"file\"\r\n\r\n"
#define HTTP_RESP_PREFIX       "HTTP/1.1"
#define HTTP_RESP_OK           "HTTP/1.1 200"
#define HTTP_RESP_CONTENT_LEN  "Content-Length: "
#define HTTP_RESP_LOCATION     "Location:"
#define HTTP_RESP_CLIENT_ERR   "HTTP/1.1 4" /* all http client errors start with 4xx */
#define HTTP_RESP_SERVER_ERR   "HTTP/1.1 5" /* all http server errors start with 5xx */


#define HTTP_HANDLE_FIRST_RESP_TOKEN  5

#if defined(CONFIG_BRCM_QEMU)
#define PRTCL_NUM_RETRIES 300
#define PRTCL_WAIT_MSEC 1
#else
#define PRTCL_NUM_RETRIES 20
#define PRTCL_WAIT_MSEC 5
#endif
#define PRTCL_WAIT_LOOP 150

/******************************************** Typess *********************************************/
typedef enum
{
    /* Download */
    HTTP_STATE_WAIT_GET_RESP,
    HTTP_STATE_GET_RESP_DONE,
    HTTP_STATE_GET_RESP_ERR,

    /* Upload */
    HTTP_UP_STATE_WAIT_POST_RESP_ACK,
    HTTP_UP_STATE_DATA_TRANSFER_START,
    HTTP_UP_STATE_DATA_TRANSFER_DONE,

    /* not http related states */
    PRTCL_STATE_WAIT_FIRST_DOWN_DATA,
    PRTCL_STATE_FIRST_DOWN_DATA_RECEIVED,
    PRTCL_STATE_WAIT_ACK,
    PRTCL_STATE_ACK_RECEIVED,
} prtcl_state_t;

/**************************************** Global / Static ****************************************/
/* Static, Externs */
struct prtcl_sniff_info_t {
    uint32_t            ack_seq; /* expected ack sequence */
    atomic_t            state;
};
static struct prtcl_sniff_info_t prtcl_info[SPDT_NUM_OF_STREAMS];

static struct timespec64 _time_eom[SPDT_NUM_OF_STREAMS];
static struct timespec64 _time_rom[SPDT_NUM_OF_STREAMS];
static struct timespec64 _time_bom[SPDT_NUM_OF_STREAMS];

/**************************************** Implementation *****************************************/

static void http_handle_response(uint8_t stream_idx, uint8_t *payload, uint16_t payload_len)
{
#define HTTP_RESP_CODE_OK 200
#define HTTP_RESP_CODE_REDIRECT_FIRST 300
#define HTTP_RESP_CODE_REDIRECT_LAST 399

    uint8_t payload_saved_last_byte, tmp_saved;
    char url_str[512];
    char *str_start = NULL, *str_end = NULL, *str_tmp = NULL;
    int sts_code = 0;

    if ((!payload || payload_len == 0))
        return;

    payload_saved_last_byte = payload[payload_len - 1];
    payload[payload_len - 1] = '\0';

    /* This function may be called during data transfer. In order to affect performance less,
      **  just scan http header by strnstr first. If there is no desired http header, exit.
      */
    str_tmp = strnstr(payload, HTTP_RESP_PREFIX, 9);
    if (!str_tmp)
        goto exit;

    /* get status code */
    str_tmp += strlen(HTTP_RESP_PREFIX);
    sscanf(str_tmp, "%d", &sts_code);

    if (sts_code != HTTP_RESP_CODE_OK)
        tc_info("\n[%hhu] sts_code=%d\n", stream_idx, sts_code);

    if (sts_code == HTTP_RESP_CODE_OK)
    {
        if (g_tcpspd[stream_idx].action == SPDT_DIR_TX)
        {
            strscpy(g_spd_report[stream_idx].msg.other, str_tmp, SPDT_OTHER_STAT_MAX_LEN);
            g_spd_report[stream_idx].status = TCPSPDTEST_GENL_CMD_STATUS_OK;
            tcpspd_genl_send_event(stream_idx, &(g_spd_report[stream_idx]), g_spd_report[stream_idx].status);
        }
        tc_debug("[%hhu] Rec :%s\n", stream_idx, HTTP_RESP_OK);
    }
    else if((sts_code >= HTTP_RESP_CODE_REDIRECT_FIRST) && (sts_code <= HTTP_RESP_CODE_REDIRECT_LAST)) /* Redirects */
    {
         /* Just handle when engine is up, otherwise exit.
              **  If sends redirect msg into netlink queue too early(engine is down), 
              **  will disturb msg sequence in queue.
              */
        if (!tcpspd_engine_is_state_up(stream_idx))
            goto exit;

        str_start=strstr(payload, HTTP_RESP_LOCATION);
        if (!str_start)
        {
            tc_err("[%hhu] Invalid Redirect New URL: %s\n", stream_idx, payload);
            goto exit;
        }

        str_end = strstr(str_start, "\r\n");
        if (!str_end)
        {
            tc_err("[%hhu] Invalid Redirect New URL: %s\n", stream_idx, payload);
            goto exit;
        }

        str_start += strlen(HTTP_RESP_LOCATION);
        tmp_saved = *str_end;
        *str_end = '\0';
        strscpy(url_str, str_start, sizeof(url_str));
        *str_end = tmp_saved;
        tc_info("[%hhu] Redirect New URL: %s\n", stream_idx, url_str);

        /* skip first spaces */
        str_tmp = url_str;
        while (*str_tmp == ' ')
            str_tmp++;

        if (strlen(str_tmp) < SPDT_OTHER_STAT_MAX_LEN)
        {
            strscpy(g_spd_report[stream_idx].msg.other, str_tmp, SPDT_OTHER_STAT_MAX_LEN);
            g_spd_report[stream_idx].status = TCPSPDTEST_GENL_CMD_STATUS_REDIRECT;
            tcpspd_genl_send_event(stream_idx, &(g_spd_report[stream_idx]), g_spd_report[stream_idx].status);
        }
        else
        {
            tc_err("[%hhu] Redirect New URL too long! <%s>\n", stream_idx, str_tmp);
        }
    }
    else
    {
        strscpy(g_spd_report[stream_idx].msg.other, payload, SPDT_OTHER_STAT_MAX_LEN);
        g_spd_report[stream_idx].status = TCPSPDTEST_GENL_CMD_STATUS_OTHER;
        tcpspd_genl_send_event(stream_idx, &(g_spd_report[stream_idx]), g_spd_report[stream_idx].status);
    }

exit:
    payload[payload_len - 1] = payload_saved_last_byte;
}

static void tcpspd_prtcl_init_timers(uint8_t stream_idx)
{
    _time_rom[stream_idx] = (struct timespec64){0};
    _time_bom[stream_idx] = (struct timespec64){0};
    _time_eom[stream_idx] = (struct timespec64){0};
}

static void tcpspd_prtcl_update_rom_time(uint8_t stream_idx)
{
    ktime_get_real_ts64(&_time_rom[stream_idx]);
}

static void tcpspd_prtcl_update_bom_time(uint8_t stream_idx)
{
    ktime_get_real_ts64(&_time_bom[stream_idx]);
}

/*
 * the server may send the response immediately after last data, 
 * which cause most of the time to the "response" get into the runner because the flow isn't deleted yet,
 * so the most accurate solution is catch it in disconnect
 */ 
static void tcpspd_prtcl_update_eom_time(uint8_t stream_idx, struct timespec64 time_end)
{
    _time_eom[stream_idx] = time_end;
}

static void send_report(uint8_t stream_idx, uint64_t bytes, uint8_t is_upload)
{
    uint32_t delay_ms;
    uint32_t delay_us;
    uint64_t rate_Mbps;
    struct rtnl_link_stats64 dev_stats;

    if (!is_upload)
        tcpspd_engine_print_last_spdsts(stream_idx);

    if ((g_tcpspd[stream_idx].mode == TCPSPD_MODE_HTTP) && is_upload)
        atomic_set(&prtcl_info[stream_idx].state, HTTP_UP_STATE_DATA_TRANSFER_DONE);

    delay_ms = (_time_eom[stream_idx].tv_sec - _time_bom[stream_idx].tv_sec) * 1000;
    delay_ms += (_time_eom[stream_idx].tv_nsec - _time_bom[stream_idx].tv_nsec) / 1000000;

    rate_Mbps = bytes << 3;       /* bits */
    if (delay_ms != 0)
    {
        /* calculation in two stages to prevent wrap around */
        do_div(rate_Mbps, delay_ms);  /* bits/msec */
        do_div(rate_Mbps, 1000);      /* Mbits/sec */
    }
    else
    {
        delay_us = (_time_eom[stream_idx].tv_sec - _time_bom[stream_idx].tv_sec) * 1000000;
        delay_us += (_time_eom[stream_idx].tv_nsec - _time_bom[stream_idx].tv_nsec) / 1000;
        if (delay_us != 0)
            do_div(rate_Mbps, delay_us);  /* Mbits/sec */
        else
            rate_Mbps = 0;
    }

    g_spd_report[stream_idx].rate = rate_Mbps;
    g_spd_report[stream_idx].num_bytes = bytes;
    g_spd_report[stream_idx].expected_bytes = tcpspd_engine_get_expected_bytes(stream_idx);
    g_spd_report[stream_idx].time_ms = delay_ms;

    /* Prepare tr143 speed report */

    /* http set rom timer at kernel space, while ftp at userspace */
    if (g_tcpspd[stream_idx].mode == TCPSPD_MODE_HTTP)
    {
        g_spd_report[stream_idx].msg.tr143_ts[SPDT_TR143_TS_REPORT_ROM_TIME].tv_sec = _time_rom[stream_idx].tv_sec;
        g_spd_report[stream_idx].msg.tr143_ts[SPDT_TR143_TS_REPORT_ROM_TIME].tv_usec = _time_rom[stream_idx].tv_nsec/1000;
    }

    g_spd_report[stream_idx].msg.tr143_ts[SPDT_TR143_TS_REPORT_BOM_TIME].tv_sec = _time_bom[stream_idx].tv_sec;
    g_spd_report[stream_idx].msg.tr143_ts[SPDT_TR143_TS_REPORT_BOM_TIME].tv_usec = _time_bom[stream_idx].tv_nsec/1000;
    g_spd_report[stream_idx].msg.tr143_ts[SPDT_TR143_TS_REPORT_EOM_TIME].tv_sec = _time_eom[stream_idx].tv_sec;
    g_spd_report[stream_idx].msg.tr143_ts[SPDT_TR143_TS_REPORT_EOM_TIME].tv_usec = _time_eom[stream_idx].tv_nsec/1000;

    /* With Time Base the stop can happen before the stream has started, bytes, expected _bytes may be 0. check for 0 < bytes */
    g_spd_report[stream_idx].status = ((bytes && bytes >= g_spd_report[stream_idx].expected_bytes) ? TCPSPDTEST_GENL_CMD_STATUS_OK : TCPSPDTEST_GENL_CMD_STATUS_INTERRUPTED);

    if (0 == tcpspd_get_iface_stats_by_stream(stream_idx, &dev_stats))
    {
        g_spd_report[stream_idx].total_rx_bytes = dev_stats.rx_bytes - g_spd_iface_stats_start[stream_idx].rx_bytes;
        g_spd_report[stream_idx].total_tx_bytes = dev_stats.tx_bytes - g_spd_iface_stats_start[stream_idx].tx_bytes;
    }

    if (g_tcpspd[stream_idx].end_of_test_spd_report)
        tcpspd_genl_send_speed_report_msg(stream_idx, &(g_spd_report[stream_idx]), g_spd_report[stream_idx].status);

    tc_info("[%hhu] Kernel %s complete with %llu bytes at %u %s GoodPut=%u Mbps\n", stream_idx, is_upload ? "Upload" : "Download", bytes,
        delay_ms != 0 ? delay_ms : delay_us, delay_ms != 0 ? "ms" : "us" ,(uint32_t)rate_Mbps);
}

/* HTTP, FTP download complete callback */
static void tcpspd_prtcl_complete_cb(uint8_t stream_idx, void *data, uint16_t len, struct timespec64 time_end)
{
    uint64_t bytes = *(uint64_t *)data;

    tcpspd_prtcl_update_eom_time(stream_idx, time_end);

    send_report(stream_idx, bytes, g_tcpspd[stream_idx].action == SPDT_DIR_TX);
}

/* HTTP upload/download response callback */
static void http_response_cb(uint8_t stream_idx, void *data, uint16_t len)
{
    if (data && (len != 0))
    {
        http_handle_response(stream_idx, (uint8_t *)data, len);
    }
}

/*
    Send and Wait for send response, send again in case it failed
*/	
static int tcpspd_prtcl_send_and_wait_response(uint8_t stream_idx, uint8_t *reqstr, int len)
{
    int state;
    int i, j;
    int rc = -1;
    uint32_t delay = MAX(PRTCL_WAIT_MSEC, tcpspd_engine_get_rtt(stream_idx)/1000);

    if (atomic_read(&prtcl_info[stream_idx].state) == PRTCL_STATE_WAIT_ACK)
        prtcl_info[stream_idx].ack_seq = tcpspd_engine_get_expected_request_ack_seq(stream_idx, len);
    tcpspd_sock_mgr_set_nf_hook_prtcl(stream_idx, 1);

    for (i = 0; i < PRTCL_NUM_RETRIES; i++)
    {
        tc_debug("[%hhu] prtcl_send_and_wait_response send\n", stream_idx);
        /* stop sending request in case of socket disconnect */
        if (!g_tcpspd[stream_idx].srv_socket)
        {
            rc = -3;
            goto err;
        }

        if (tcpspd_engine_send_request(stream_idx, reqstr, len))
        {
            tc_err("[%hhu] failed to send prtcl request\n", stream_idx);
            goto err;
        }
        mdelay(delay);
        for (j = 0; j < PRTCL_WAIT_LOOP; j++)
        {
            if (!g_tcpspd[stream_idx].srv_socket)
            {
                rc = -3;
                goto err;
            }

            state = atomic_read(&prtcl_info[stream_idx].state);
            if ((HTTP_STATE_GET_RESP_DONE == state) ||
                (HTTP_UP_STATE_DATA_TRANSFER_START == state))
            {
                tc_debug("[%hhu] tcpspd_prtcl_send_and_wait_response finished succesfully\n", stream_idx);
                return 0;
            }
            else if (HTTP_STATE_GET_RESP_ERR == state)
            {
                rc = -2;
                goto err;
            }
            else if (PRTCL_STATE_ACK_RECEIVED == state)
            {
                tc_debug("[%hhu] tcpspd_prtcl_send_and_wait_response finished succesfully\n", stream_idx);
                return 0;
            }
        }
    }
    tc_err("[%hhu] getting response for prtcl request failed\n", stream_idx);
err:
    tcpspd_sock_mgr_set_nf_hook_prtcl(stream_idx, 0);

    return rc;
}

int tcpspd_prtcl_send_request_and_wait_ack(uint8_t stream_idx, uint8_t *reqstr, int len)
{
    atomic_set(&prtcl_info[stream_idx].state, PRTCL_STATE_WAIT_ACK);

    return tcpspd_prtcl_send_and_wait_response(stream_idx, reqstr, len);
}

/* Hijacked packet for HTTP processing, get content length */
static int http_nf_hook(uint8_t stream_idx, struct sk_buff *skb, unsigned int hooknum, int *nf_rc)
{
    uint8_t *str_start, *str_end, *payload, payload_saved_last_byte;
    uint16_t payload_len;
    int rc = 0;
    struct tcphdr *tcph = tcp_hdr(skb);

    tc_debug("%s, [%hhu] prtcl_http_state:%d\n", __func__, stream_idx, atomic_read(&prtcl_info[stream_idx].state));

    switch (atomic_read(&prtcl_info[stream_idx].state))
    {
    case HTTP_STATE_WAIT_GET_RESP:
        if (NF_INET_LOCAL_OUT == hooknum)
            break;

        if ((tcph->doff << 2) < sizeof(struct tcphdr) ||
            skb->len < skb_network_header_len(skb) + (tcph->doff << 2))
        {
            tc_err("[%hhu] invalid tcp header len in http response\n", stream_idx);
            break;
        }

        payload_len = skb->len - skb_network_header_len(skb) - (tcph->doff << 2);

        /* skip the ack for HTTP GET REQ */
        if (0 == payload_len)
            break;

        payload = (uint8_t *)tcph + (tcph->doff << 2);
        payload_saved_last_byte = payload[payload_len - 1];
        payload[payload_len - 1] = '\0';
        tc_debug("[%hhu] http payload: %s\n", stream_idx, payload);
        if (strstr(payload, HTTP_RESP_OK))
        {
            /* #ib#todo#: check with scanf */
            str_start = strstr(payload, HTTP_RESP_CONTENT_LEN);
            str_end = NULL;
            if (str_start)
                str_end = strstr(str_start, "\r\n");
            if (str_start && str_end)
            {
                uint64_t bytes = 0;
                str_start += strlen(HTTP_RESP_CONTENT_LEN);
                *str_end = '\0';
                if (kstrtou64(str_start, 10, &bytes))
                {
                    *str_end = '\r';
                    payload[payload_len - 1] = payload_saved_last_byte;
                    tc_err("[%hhu] Failed to parse %s as number of bytes\n", stream_idx, str_start);
                    break;
                }
                tcpspd_engine_set_expected_bytes(stream_idx, bytes);
                tcpspd_prtcl_update_bom_time(stream_idx);
                tc_debug("[%hhu] Get response context length: %s, expected: %lld\n", stream_idx, str_start, bytes); //#ib#todo#: server send more bytes than the expected. check with download complete.
                *str_end = '\r';
                atomic_set(&prtcl_info[stream_idx].state, HTTP_STATE_GET_RESP_DONE);
                tcpspd_sock_mgr_set_nf_hook_prtcl(stream_idx, 0);
                tcpspd_engine_cpu_flow_learn_set(stream_idx, 1);
            }
            else
                tc_err("Failed to find: '%s' in Http response\n", HTTP_RESP_CONTENT_LEN);
        }
        else if (strstr(payload, HTTP_RESP_LOCATION)) /* Redirects */
        {
            /* Note: don't call http_handle_response to handle redirect HTTP response here.
                    ** Because, if http_handle_response sends redirect msg into netlink queue too early,
                    ** will disturb msg sequence in queue.
                    */
            /* for redirect, the app will disconnect and reconnect again with the right file,
             * to avoid unexpected error due to transferred bytes size set it to '0' */
            tcpspd_engine_set_expected_bytes(stream_idx, 0);
            tcpspd_prtcl_update_bom_time(stream_idx);
            atomic_set(&prtcl_info[stream_idx].state, HTTP_STATE_GET_RESP_DONE); 
            http_handle_response(stream_idx, payload, payload_len);
            /* For redirect: return packet to Linux stack to handle session teardown */
            *nf_rc = NF_ACCEPT;
            rc = -EINVAL;
        }
        else if (strstr(payload, HTTP_RESP_CLIENT_ERR) || strstr(payload, HTTP_RESP_SERVER_ERR))
        {
            tc_err("[%hhu] err http payload: %s\n", stream_idx, payload);
            /* Should be: "HTTP/1.1 404 Not Found" or "HTTP/1.1 400 Bad Request" */
            atomic_set(&prtcl_info[stream_idx].state, HTTP_STATE_GET_RESP_ERR);
            http_handle_response(stream_idx, payload, payload_len);
        }
        payload[payload_len - 1] = payload_saved_last_byte;
        break;
    
    case HTTP_UP_STATE_WAIT_POST_RESP_ACK:
        atomic_set(&prtcl_info[stream_idx].state, HTTP_UP_STATE_DATA_TRANSFER_START);
        tcpspd_sock_mgr_set_nf_hook_prtcl(stream_idx, 0);
        break;
    }

    return rc;
}

/* Hijacked packet for ftp/iperf processing */
static int gen_prtcl_nf_hook(uint8_t stream_idx, struct sk_buff *skb, unsigned int hooknum)
{
    struct tcphdr *tcph;
    switch (atomic_read(&prtcl_info[stream_idx].state))
    {
    case PRTCL_STATE_WAIT_ACK:
        tcph = tcp_hdr(skb);

        tc_debug("[%hhu] ack flag %u expected ack seq %u got ack seq %u\n", stream_idx, tcph->ack, prtcl_info[stream_idx].ack_seq, ntohl(tcph->ack_seq));
        if (NF_INET_LOCAL_IN == hooknum && tcph && tcph->ack && prtcl_info[stream_idx].ack_seq == ntohl(tcph->ack_seq))
        {
            atomic_set(&prtcl_info[stream_idx].state, PRTCL_STATE_ACK_RECEIVED);
            /*
             * if port already up, it mean the sniffer is off and the received packet won't update the sequences
             * so solve it by updating the sequence number 
             */
            if (tcpspd_engine_is_state_up(stream_idx))
                tcpspd_engine_update_seq_for_request(stream_idx, tcph->ack_seq);
            tcpspd_sock_mgr_set_nf_hook_prtcl(stream_idx, 0);
        }
        break;
    case PRTCL_STATE_WAIT_FIRST_DOWN_DATA:
        if (NF_INET_LOCAL_OUT == hooknum)
            break;

        atomic_set(&prtcl_info[stream_idx].state, PRTCL_STATE_FIRST_DOWN_DATA_RECEIVED);
        tcpspd_prtcl_update_bom_time(stream_idx);
        tcpspd_sock_mgr_set_nf_hook_prtcl(stream_idx, 0);
        break;
    default:
        break;
    }
    return 0;
}

/* HTTP download request */
int tcpspd_prtcl_http_download_request(uint8_t stream_idx, unsigned char *host_str, unsigned char *filename)
{
    uint8_t reqstr[HTTP_STR_LEN];
    int rc, len;

    if (HTTP_STR_LEN <= (strlen(HTTP_REQ_GET) +  strlen(host_str) + strlen(filename) + INET6_ADDRSTRLEN))
    {
        tc_err("[%hhu] Http Get request too long! Max:%d\n", stream_idx, HTTP_STR_LEN);
        return -1;
    }

    tcpspd_prtcl_init_timers(stream_idx);
    tcpspd_engine_init_tcb(stream_idx, 0, http_response_cb, tcpspd_prtcl_complete_cb);
    tcpspd_engine_set_expected_bytes(stream_idx, 0);

    atomic_set(&prtcl_info[stream_idx].state, HTTP_STATE_WAIT_GET_RESP);

    /* Start hijack nf_hook out/in packets for prtcl processing */
    tcpspd_sock_mgr_set_nf_hook_prtcl(stream_idx, 1);

    /* Prepare HTTP get req */
    len = sprintf(reqstr, HTTP_REQ_GET, filename, host_str);

    if (STREAM_IS_HWACCEL(stream_idx))
    {
        rc = tcpspd_engine_init_rnr_download(stream_idx, len, 0);
        if (rc)
        {
            tc_err("[%hhu] Failed to init runner download, rc:%d\n", stream_idx, rc);
            return -1;
        } 
    }

    rc = tcpspd_engine_init_icmp(stream_idx);
    if (rc)
    {
        tc_err("[%hhu] Failed to init icmp, rc:%d\n", stream_idx, rc);
        return -1;
    } 

    tcpspd_engine_set_state_up(stream_idx);

    /* Url redirection is only supported for driver mode. Block firmware mode Url redirection that happens when driver download error correction code is activated */
    if (!STREAM_IS_HWACCEL(stream_idx))
        tcpspd_engine_set_resp_handle_token(stream_idx, HTTP_HANDLE_FIRST_RESP_TOKEN);

    tcpspd_get_iface_stats_by_stream(stream_idx, &(g_spd_iface_stats_start[stream_idx]));

    tcpspd_prtcl_update_rom_time(stream_idx);
    /* Send HTTP get req */
    if (tcpspd_engine_send_data(stream_idx, reqstr, len))
    {
        tc_err("[%hhu] Failed to send GET request to http server. http state: %d\n", stream_idx, atomic_read(&prtcl_info[stream_idx].state));
        tcpspd_sock_mgr_set_nf_hook_prtcl(stream_idx, 0);
        return -1;
    }

    return 0;
}

/* HTTP upload request */
int tcpspd_prtcl_http_upload_request(uint8_t stream_idx, unsigned char *uri, uint64_t upload_size)
{
    uint8_t reqstr[HTTP_STR_LEN];
    int rc, len;

    tcpspd_prtcl_init_timers(stream_idx);
    tcpspd_engine_init_tcb(stream_idx, 1, http_response_cb, tcpspd_prtcl_complete_cb);
    tcpspd_engine_set_expected_bytes(stream_idx, upload_size);

    len = snprintf(reqstr, HTTP_STR_LEN, HTTP_POST, uri, (struct sockaddr *)&g_tcpspd[stream_idx].stream_params.conn_params.server_addr, upload_size);

    if (STREAM_IS_HWACCEL(stream_idx))
    {
        rc = tcpspd_engine_init_rnr_upload(stream_idx, len);
        /* Firmware tx BNs are allocated on the first stream only and only if rc OK */
        if (rc)
        {
            tc_err("[%hhu] Failed to init runner upload, rc:%d\n", stream_idx, rc);
            return -1;
        }
    }

    rc = tcpspd_engine_init_rto_sack(stream_idx);
    if (rc)
        return -1;

    /* Url redirection is only supported for driver mode. Block firmware mode Url redirection that may happen if driver upload error correction code will be used */
    if (!STREAM_IS_HWACCEL(stream_idx))
        tcpspd_engine_set_resp_handle_token(stream_idx, HTTP_HANDLE_FIRST_RESP_TOKEN);

    atomic_set(&prtcl_info[stream_idx].state, HTTP_UP_STATE_WAIT_POST_RESP_ACK);

    tcpspd_get_iface_stats_by_stream(stream_idx, &(g_spd_iface_stats_start[stream_idx]));
    tcpspd_engine_cpu_flow_learn_set(stream_idx, 1);

    tcpspd_prtcl_update_rom_time(stream_idx);
    /* Send post request */
    if (tcpspd_prtcl_send_and_wait_response(stream_idx, reqstr, len))
    {
        tc_err("[%hhu] Failed to send UPLOAD POST request to http server. http state: %d\n", stream_idx, atomic_read(&prtcl_info[stream_idx].state));
        rc = -1;
        goto err;
    }
   
    tc_debug("[%hhu] HTTP start upload_size: %llu\n", stream_idx, upload_size);

    tcpspd_engine_set_state_up(stream_idx);

    /* this is the best place to set bom timer without trigger runner interrupt to the driver */
    tcpspd_prtcl_update_bom_time(stream_idx);

    /* On sucess, Update number of streams and start transmitting the actual data */
    rc = tcpspd_engine_start_tx(stream_idx, upload_size);
    if (rc)
    {
        tc_err("[%hhu] Failed to start tx, rc:%u\n", stream_idx, rc);
        if (STREAM_IS_HWACCEL(stream_idx))
            tcpspd_engine_uninit_rnr_upload(stream_idx); /* Free allocated firmware tx BNs if it's the first stream */

        tcpspd_engine_uninit_rto_sack(stream_idx);        
    }

err:
    return rc;
}

/* FTP download request */
int tcpspd_prtcl_ftp_download_request(uint8_t stream_idx, uint64_t download_size)
{
    int rc;

    tcpspd_prtcl_init_timers(stream_idx);
    tcpspd_engine_init_tcb(stream_idx, 0, NULL, tcpspd_prtcl_complete_cb);
    tcpspd_engine_set_expected_bytes(stream_idx, download_size);

    if (STREAM_IS_HWACCEL(stream_idx))
    {
        rc = tcpspd_engine_init_rnr_download(stream_idx, 0, 0);
        if (rc)
        {
            tc_err("[%hhu] Failed to init runner download, rc:%d\n", stream_idx, rc);
            return -1;
        }
    }
    
    rc = tcpspd_engine_init_icmp(stream_idx);
    if (rc)
    {
        tc_err("[%hhu] Failed to init icmp, rc:%d\n", stream_idx, rc);
        return -1;
    } 

    tcpspd_engine_cpu_flow_learn_set(stream_idx, 1);
    tcpspd_engine_set_state_up(stream_idx);

    tcpspd_get_iface_stats_by_stream(stream_idx, &(g_spd_iface_stats_start[stream_idx]));

    atomic_set(&prtcl_info[stream_idx].state, PRTCL_STATE_WAIT_FIRST_DOWN_DATA);
    tcpspd_sock_mgr_set_nf_hook_prtcl(stream_idx, 1);

    return 0;
}

/* FTP upload request */
int tcpspd_prtcl_ftp_upload_request(uint8_t stream_idx, uint64_t upload_size)
{
    int rc;

    tcpspd_prtcl_init_timers(stream_idx);
    tcpspd_engine_init_tcb(stream_idx, 1, NULL, tcpspd_prtcl_complete_cb);
    tcpspd_engine_set_expected_bytes(stream_idx, upload_size);

    tc_debug("[%hhu] upload_size: %llu\n", stream_idx, upload_size);

    if (STREAM_IS_HWACCEL(stream_idx))
    {
        rc = tcpspd_engine_init_rnr_upload(stream_idx, 0);
        if (rc)
        {
            tc_err("Failed to init runner upload, rc:%d\n", rc);
            return -1;
        }
    }

    rc = tcpspd_engine_init_rto_sack(stream_idx);
    if (rc)
        return -1;

    tcpspd_engine_cpu_flow_learn_set(stream_idx, 1);
    tcpspd_engine_set_state_up(stream_idx);

    tcpspd_get_iface_stats_by_stream(stream_idx, &(g_spd_iface_stats_start[stream_idx]));

    /*
     * for hw mode set the rto to send number of packets again,
     * so cause the server send one packet that will open the flow(as it already do)
     * and the rest will insert into the runner so the SW won't wait for rto occurred
     */
    if (STREAM_IS_HWACCEL(stream_idx))
        tcpspd_engine_pkt_retransmit_set(stream_idx, 1);

    /* this is the best place to set bom timer without trigger runner interrupt to the driver */
    tcpspd_prtcl_update_bom_time(stream_idx);

    /* Start transmitting the actual data */
    rc = tcpspd_engine_start_tx(stream_idx, upload_size);
    if (rc)
    {
        tc_err("[%hhu] Failed to start tx, rc:%u\n", stream_idx, rc);
        if (STREAM_IS_HWACCEL(stream_idx))
            tcpspd_engine_uninit_rnr_upload(stream_idx); /* Free allocated firmware tx BNs if it's the first stream */

        tcpspd_engine_uninit_rto_sack(stream_idx);
    }

    return 0;
}

/*
 * Process hijacked socket packet for protocol handling.
 *
 * Returns:
 *   0       - Continue netfilter processing (nf_rc not used)
 *   non-zero - Return immediately with verdict in *nf_rc
 */
int tcpspd_prtcl_nf_hook(uint8_t stream_idx, struct sk_buff *skb, unsigned int hooknum, int *nf_rc)
{
    int rc;

    switch (g_tcpspd[stream_idx].mode)
    {
    case TCPSPD_MODE_HTTP:
        rc = http_nf_hook(stream_idx, skb, hooknum, nf_rc);
        break;
    case TCPSPD_MODE_FTP:
        rc = gen_prtcl_nf_hook(stream_idx, skb, hooknum);
        break;
    default:
        /* Unknown protocol - let Linux stack handle it */
        *nf_rc = NF_ACCEPT;
        rc = -EINVAL;
        tc_err("[%hhu] Wrong protocol:%d hijacked packet\n", stream_idx, g_tcpspd[stream_idx].mode);
        break;
    }

    return rc;
}
