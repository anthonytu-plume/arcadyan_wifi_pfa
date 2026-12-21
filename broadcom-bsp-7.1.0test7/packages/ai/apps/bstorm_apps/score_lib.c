/*
<:copyright-BRCM:2019:DUAL/GPL:standard

   Copyright (c) 2019 Broadcom 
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

#include <stdio.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <getopt.h>
#include <netinet/in.h>
#include <netdb.h>
#include <sys/time.h>
#include <time.h>
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>

#include <score_api.h>
#include <score_lib.h>

#define MAX_SCORE_MON_STREAMS    SCORE_NUM_OF_STREAM_IDS
#define PROFILE_ID_INVALID       SCORE_DCP_ID_INVALID
#define STREAM_ID_INVALID        SCORE_STREAM_ID_INVALID

#define LOG_ERROR    3
#define LOG_NOTICE   2
#define LOG_DEBUG    1

#define TRACE_LOG(lvl, fmt, args...)   \
        do {\
            if (lvl >= dbg_lvl)      \
                printf("ids_score: " fmt, ## args);\
        } while(0)

#define __print(lvl, fmt, args...)   \
        do {\
            if (lvl >= dbg_lvl)      \
                printf(fmt, ## args);\
        } while(0)

/* Command line macros */
#define INDENT   "   "
#define OPT_DATA_DELIMITER   ","
static score_profile_handle_t       profile_h;
static score_mon_start_data_t stream_db[MAX_SCORE_MON_STREAMS];
static score_handle_t score_h; // main score handle
static char nft_rule_key[64];

static uint16_t dbg_lvl = LOG_ERROR;
static const score_dcp_data_collection_t data_collect =
{
  {   
        .include_data1 = 1,
        .include_data2 = 1,
        .include_data3 = 1,
        .include_tos = 1,
        .include_ttl = 1,
        .include_tcp_fields = 1,
  },
   /* L2 length matches ENET_MAX_MTU_EXTRA_SIZE */
  /*data1*/
  {
     0, /*type*/
     0, /*offset*/
     32, /*length*/
  },
   /* L3 length matches IPv4 length, since IPv6 not supported */
  /*data2*/
  {
     1, /*type*/
     0, /*offset*/
     20, /*length*/
  },
   /* L4 length matches TCP length without option */
  /*data3*/
  {
     2, /*type*/
     0, /*offset*/
     20, /*length*/
  },
  1, /*length_type*/
  { .stats_disable_bitmask = 0 },
  { .filter_bitmask = 0 },
  { 0, 0}, /*latency_cfg_id*/
  { 0, 0}, /*jitter_cfg_id*/
};

static int score_mon_init(void)
{
   int i;

   memset(stream_db, 0, sizeof(score_mon_start_data_t));

   for (i = 0; i < MAX_SCORE_MON_STREAMS; i++)
   {
      stream_db[i].score_stream_id = STREAM_ID_INVALID;
   }

   return 0;
}

static inline void _print_tuple(score_stream_tuple_t *t)
{
   char src_ip_str[INET6_ADDRSTRLEN];
   char dst_ip_str[INET6_ADDRSTRLEN];

   switch (t->family) {
      case SCORE_FAMILY_IPV4:
         if ((inet_ntop(AF_INET, &t->source_ip_addr.ipv4, src_ip_str, INET_ADDRSTRLEN) != NULL) &&
            (inet_ntop(AF_INET, &t->dest_ip_addr.ipv4, dst_ip_str, INET_ADDRSTRLEN) != NULL))
         {
            TRACE_LOG(LOG_NOTICE, "tuple ipv4: %u %s:%hu -> %s:%hu\n",
                    t->proto,
                    src_ip_str, ntohs(t->source_port),
                    dst_ip_str, ntohs(t->dest_port));
         }
         else
         {
            TRACE_LOG(LOG_NOTICE, "Wrong ipv4 tuple\n");
         }
         break;
      case SCORE_FAMILY_IPV6:
         if ((inet_ntop(AF_INET6, &t->source_ip_addr.ipv6, src_ip_str, INET6_ADDRSTRLEN) != NULL) &&
            (inet_ntop(AF_INET6, &t->dest_ip_addr.ipv6, dst_ip_str, INET6_ADDRSTRLEN) != NULL))
         {
            TRACE_LOG(LOG_NOTICE, "tuple ipv6: %u %s:%hu -> %s:%hu\n",
                    t->proto,
                    src_ip_str, ntohs(t->source_port),
                    dst_ip_str, ntohs(t->dest_port));
         }
         else
         {
            TRACE_LOG(LOG_NOTICE, "Wrong ipv6 tuple\n");
         }
         break;

      default:
         TRACE_LOG(LOG_NOTICE, "Wrong tuple type\n");
    }
}


static int process_stream_start(score_mon_start_data_t *score_mon_start_data, score_callback_ctxt_t *ctxt)
{
   if (score_mon_start_data->score_stream_id >= MAX_SCORE_MON_STREAMS)
   {
      TRACE_LOG(LOG_ERROR, "Stream start notification: invalid stream id: %d\n", score_mon_start_data->score_stream_id);
      return -1;
   }
   stream_db[score_mon_start_data->score_stream_id] = *score_mon_start_data;
   TRACE_LOG(LOG_NOTICE, "score monitor stream started, score_stream_id: %d, dcp_id: %d\n",
          score_mon_start_data->score_stream_id, score_mon_start_data->dcp_id);
   _print_tuple(&score_mon_start_data->stream_tuple);

   return 0;
}

static int process_stream_stop(score_mon_stop_data_t *score_mon_stop, score_callback_ctxt_t *ctxt)
{
   if (score_mon_stop->score_stream_id >= MAX_SCORE_MON_STREAMS)
   {
      TRACE_LOG(LOG_ERROR, "Stream stop notification: invalid stream id: %d\n", score_mon_stop->score_stream_id);
      return 0;
   }
   memset(&stream_db[score_mon_stop->score_stream_id], 0, sizeof(score_mon_start_data_t));
   TRACE_LOG(LOG_NOTICE, "score stream stopped, score_stream_id: %d, dcp_id: %d\n",
          score_mon_stop->score_stream_id, score_mon_stop->dcp_id);

   return 0;
}

static int score_mon_cleanup(void)
{
   int i, rc;
   score_mon_stop_data_t score_mon_stop;

   for (i = 0; i < MAX_SCORE_MON_STREAMS; i++)
   {
      if (stream_db[i].score_stream_id)
      {
         score_mon_stop.score_stream_id = stream_db[i].score_stream_id;
         score_profile_handle_t profile_h = score_get_profile_for_dcp_id(score_h, stream_db[i].dcp_id);
         rc = score_monitor_stop(&score_mon_stop, profile_h);
         if (!rc)
         {
            memset(&stream_db[i], 0, sizeof(score_mon_start_data_t));
            process_stream_stop(&score_mon_stop, 0);
         }
         else
         {
            TRACE_LOG(LOG_ERROR,"score stop stream failed, rc = %d\n", rc);
         }
      }
   }

   score_uninit(score_h);

   return 0;
}

void score_rule_cleanup()
{
    char cmd[256];
    char buf[64];
    FILE *stream;
    char *c_str[] = {"Prerouting", "Postrouting"};
    int i = 0;

    for (i=0; i<(sizeof(c_str)/sizeof(c_str[0])); i++) {
        sprintf(cmd, "nft -a list chain ip_mangle %s | grep '%s' | awk '/handle/ {print $19}'", 
            c_str[i], nft_rule_key);
        
        stream = popen(cmd, "r");
        if (stream != NULL) {
            while (fgets(buf, sizeof(buf), stream) != NULL) {
                int handle;
                sscanf(buf, "%d", &handle);
                sprintf(cmd, "nft delete rule ip_mangle %s handle %d", c_str[i], handle);
                system(cmd);
            }
            pclose(stream);
        }
    }
    sprintf(cmd, "nft delete table bridge ids_table");
    system(cmd);
}

static void sig_handler(int sig_num)
{
    TRACE_LOG(LOG_DEBUG, "Stop Score Lib, signal %d\n", sig_num);
    
    score_rule_cleanup();
    score_mon_cleanup();
    exit(0);
}

static int sig_init(void)
{
    struct sigaction sa = {};
    int rc;

    sa.sa_handler = sig_handler;
    sa.sa_flags = SA_RESETHAND;

    rc = sigaction(SIGTERM, &sa, NULL);
    if(rc)
        return rc;

    rc = sigaction(SIGINT, &sa, NULL);

    return rc;
}

static void _hexdump(void *data, uint32_t size, int col_num, const char *prefix)
{
   uint8_t *data8 = (uint8_t *) data;
   uint32_t max_line = (size + col_num - 1) / col_num;
   int line, i, ind = 0;

   for (line = 0; line < max_line; line++)
   {
      __print(LOG_NOTICE, "%s", prefix);
      for (i = 0; i < col_num && ind < size; i++)
      {
         __print(LOG_NOTICE, "%02x ", data8[ind++]);
      }
      __print(LOG_NOTICE, "\n");
   }
}

static void _print_parsed_region(void *data, uint32_t requested_length, uint32_t actual_length, int num)
{
   if (actual_length == 0)
   {
      TRACE_LOG(LOG_NOTICE, INDENT "data%d missing\n", num);
   }
   else
   {
      if (actual_length != requested_length)
         TRACE_LOG(LOG_NOTICE, INDENT "data%d (%d bytes instead of %d):\n", num, actual_length, requested_length);
      else
         TRACE_LOG(LOG_NOTICE, INDENT "data%d (%d bytes):\n", num, actual_length);

      _hexdump(data, actual_length, 16, INDENT INDENT);
   }
}

static void _print_parsed_data_entry(score_report_parsed_t *parsed_report, score_dcp_cfg_data_t *cfg, const volatile void *data)
{
   score_report_header_t *report_header = (score_report_header_t *)data;
   score_mon_start_data_t *score_mon_start_data;
   score_stream_key_t stream_key;
   uint16_t inline_value;

   stream_key.val = report_header->stream_key;
   TRACE_LOG(LOG_NOTICE, INDENT "stream id             0x%04x\n", stream_key.id);

   score_mon_start_data = &stream_db[stream_key.id];
   _print_tuple(&score_mon_start_data->stream_tuple);

   TRACE_LOG(LOG_NOTICE, INDENT "direction:            %s\n", stream_key.direction ? "REPLY":"ORIG");
   TRACE_LOG(LOG_NOTICE, INDENT "timestamp             0x%08x\n", report_header->timestamp);
   if (report_header->parsing_error)
      TRACE_LOG(LOG_NOTICE, INDENT "parsing error!\n");
   if (report_header->ip_checksum_error)
      TRACE_LOG(LOG_NOTICE, INDENT "IP checksum error!\n");
   if (report_header->reports_dropped)
      TRACE_LOG(LOG_NOTICE, INDENT "Some reports were dropped!\n");

   TRACE_LOG(LOG_NOTICE, INDENT "L%d packet length      0x%04x\n",
           data_collect.length_type + 2, report_header->length);

   if(cfg->collect.include_tos)
   {
      TRACE_LOG(LOG_NOTICE, INDENT "tos 0x%02x\n", parsed_report->tos);

      inline_value = score_report_get_tos((score_report_t *) data, cfg->collect);
      if (parsed_report->tos != inline_value)
         TRACE_LOG(LOG_NOTICE, INDENT "Warning: inline value of %d is different\n", inline_value);
   }
   if(cfg->collect.include_ttl)
   {
      TRACE_LOG(LOG_NOTICE, INDENT "ttl 0x%02x\n", parsed_report->ttl);

      inline_value = score_report_get_ttl((score_report_t *) data, cfg->collect);
      if (parsed_report->ttl != inline_value)
         TRACE_LOG(LOG_NOTICE, INDENT "Warning: inline value of %d is different\n", inline_value);
   }
   if(cfg->collect.include_tcp_fields)
   {
      TRACE_LOG(LOG_NOTICE, INDENT "tcp sequence number %d\n", parsed_report->tcp_seq_num);
      TRACE_LOG(LOG_NOTICE, INDENT "tcp window            %d\n", parsed_report->tcp_window_size);
      TRACE_LOG(LOG_NOTICE, INDENT "tcp flags 0x%02x\n", parsed_report->tcp_flags);
   }
   if (cfg->collect.include_data1)
   {
      _print_parsed_region((void *)&parsed_report->data1, data_collect.data1.length, report_header->data1_length, 1);
   }
   if (cfg->collect.include_data2)
   {
      _print_parsed_region((void *)&parsed_report->data2, data_collect.data2.length, report_header->data2_length, 2);
   }
   if (cfg->collect.include_data3)
   {
      _print_parsed_region((void *)&parsed_report->data3, data_collect.data3.length, report_header->data3_length, 3);
   }
}

static void _print_data_entry(volatile void * data, uint16_t data_size)
{
   TRACE_LOG(LOG_DEBUG,"_print_data_entry\n");
   /* print raw report */
   if (dbg_lvl >= LOG_DEBUG)
   {
      TRACE_LOG(LOG_DEBUG, "raw dump\n");
      _hexdump((void *)data, data_size, 4, INDENT);
   }
}

static int process_score_data(score_data_iterator_t *msg, uint16_t num, uint16_t data_size, score_data_callback_ctxt_t *ctxt)
{
   int rc;
   score_ids_cb_t pkt_func = (score_ids_cb_t)ctxt->cb_ctxt;
   score_dcp_cfg_data_t *cfg = score_profile_get_cfg(ctxt->profile_h);
   while (num)
   {
      score_stream_key_t stream_key;
      volatile void *data = msg->data;
      volatile score_report_header_t *report_header;
      score_report_parsed_t parsed_report;

      score_get_next(msg);
      num--;

      TRACE_LOG(LOG_DEBUG, "received data message\n");

      report_header = (score_report_header_t *)data;
      stream_key.val = report_header->stream_key;

      TRACE_LOG(LOG_DEBUG, "received key id %d\n", stream_key.id);

      /* use stream key get stream tuple */
      score_stream_tuple_t * score_tuple = &stream_db[stream_key.id].stream_tuple;
      score_ids_entry_t entry;

      rc = score_report_parse(ctxt->profile_h, (void *)data, &parsed_report);
      if (rc)
          continue;

      if (dbg_lvl == LOG_DEBUG)
      {
         _print_data_entry(data, data_size);
         _print_parsed_data_entry(&parsed_report, cfg, data);
      }

      memset(&entry, 0, sizeof(score_ids_entry_t));
      //default is L3 pkt len
      entry.common_info.pkt_len = report_header->length;
      entry.common_info.dst_ip.family = score_tuple->family;
      entry.common_info.src_ip.family = score_tuple->family;
      if (score_tuple->family == SCORE_FAMILY_IPV4)
      {
          uint32_t dest = score_tuple->dest_ip_addr.ipv4.u32;
          uint32_t src = score_tuple->source_ip_addr.ipv4.u32;

          //do not use ntohl(), original ipv4 always put at src addr
          entry.common_info.dst_ip.address.ipv4.s_addr = dest;
          entry.common_info.src_ip.address.ipv4.s_addr = src;

          entry.more_info.l3_proto = ETHERTYPE_IP;
      }
      else if (score_tuple->family == SCORE_FAMILY_IPV6)
      {
          //original ipv6 always put at source_ip_addr
          memcpy(&entry.common_info.dst_ip.address.ipv6, 
              &score_tuple->dest_ip_addr.ipv6, sizeof(struct in6_addr));
          memcpy(&entry.common_info.src_ip.address.ipv6, 
              &score_tuple->source_ip_addr.ipv6, sizeof(struct in6_addr));

          entry.more_info.l3_proto = ETHERTYPE_IPV6;
      }
      else
      {
          TRACE_LOG(LOG_DEBUG, "unsupported address family %d\n",score_tuple->family);
          continue;
      }

      entry.common_info.dst_port = ntohs(score_tuple->dest_port);
      entry.common_info.src_port = ntohs(score_tuple->source_port);

      //L4 protocol, UDP, TCP and others, TBD for the usage
      entry.common_info.proto = score_tuple->proto;
      entry.common_info.dir = stream_key.dir;

      if (cfg->collect.include_tos)
          entry.common_info.tos = parsed_report.tos;

      if (cfg->collect.include_ttl)
          entry.more_info.ttl = parsed_report.ttl;

      if (cfg->collect.include_tcp_fields)
      {
          memcpy(&entry.more_info.tcp_flags, &parsed_report.tcp_flags, 
              sizeof(uint8_t));
      }

      //note: region has SCORE_REPORT_MAX_REGION_LENGTH(64) limit
      if (cfg->collect.include_data1)
      {
          entry.more_info.mac_ptr = &parsed_report.data1;
      }
      if (cfg->collect.include_data2)
      {
          entry.more_info.iph_ptr = &parsed_report.data2;
      }
      if (cfg->collect.include_data3)
      {
          entry.more_info.tlh_ptr = &parsed_report.data3;
      }
      entry.common_info.tv.tv_sec = report_header->timestamp/1000000;
      entry.common_info.tv.tv_usec = report_header->timestamp%1000000;
      /* pack score_ids_entry_t then invoke pkt_func() */
      if (pkt_func)
          pkt_func(&entry);
   }

   return 0;
}

#define N_BOUND 100

void score_hw_uninit()
{
    score_rule_cleanup();
    score_mon_cleanup();
}

int score_hw_init(char* ifname, score_ids_cb_t pkt_func)
{
   int rc = 0;
   score_dcp_cfg_data_t score_dcp_cfg = {};
   score_notifiers_t notifiers = { process_stream_start, process_stream_stop };
   score_info_t cfg_info = { { }, &notifiers, 0 };
   char cmd[256];
   uint32_t dcp_id;

   rc = genutil_validateIfname(ifname);
   if (!rc)
   {
       TRACE_LOG(LOG_ERROR,"invalid ifname %s\n", ifname);
       goto clean_exit;
   }

   score_mon_init();

   sig_init();

   rc = score_init(&cfg_info, &score_h);
   if (rc)
   {
       TRACE_LOG(LOG_ERROR,"score_init failure %i\n", rc);
       goto clean_exit;
   }

   score_dcp_cfg.info.dcp_type = DCP_TYPE_SCORE;
   score_dcp_cfg.info.tuple_type = SCORE_FIVE_TUPLE;
   score_dcp_cfg.info.ring_type = 0;
   score_dcp_cfg.queue_info.num_entries = 32;
   score_dcp_cfg.collect = data_collect;

   score_profile_info_t cfg = { score_dcp_cfg, process_score_data, pkt_func, N_BOUND};
   rc = score_profile_add(score_h, &cfg, &profile_h);

   if (!rc)
   {
      dcp_id = cfg.cfg.info.dcp_id;
      TRACE_LOG(LOG_NOTICE, "score profile created, type: %d, id = %d\n",
             score_dcp_cfg.info.dcp_type, dcp_id);
   }
   else
   {
      TRACE_LOG(LOG_ERROR, "score profile add failed, rc = %d\n", rc);
      score_mon_cleanup();
      goto clean_exit;
   }
 

   sprintf(cmd, "nft add rule ip_mangle Prerouting iif \"%s\" score set-dcp %d counter", ifname, dcp_id);
   system(cmd);
   sprintf(cmd, "nft add rule ip_mangle Postrouting oif \"%s\" score set-dcp %d counter", ifname, dcp_id);
   system(cmd);
   sprintf(nft_rule_key, "score set-dcp 0x%d", dcp_id);

   system("nft add table bridge ids_table");
   system("nft add chain bridge ids_table ids_prerouting {type filter hook prerouting priority 0\\;}");
   system("nft add chain bridge ids_table ids_postrouting {type filter hook postrouting priority 0\\;}");
 
   sprintf(cmd, "nft add rule bridge ids_table ids_prerouting iif %s ct state new counter", ifname);
   system(cmd);
   sprintf(cmd, "nft add rule bridge ids_table ids_prerouting iif %s score set-dcp %d counter", ifname, dcp_id);
   system(cmd);

   sprintf(cmd, "nft add rule bridge ids_table ids_postrouting oif %s ct state new counter", ifname);
   system(cmd);
   sprintf(cmd, "nft add rule bridge ids_table ids_postrouting oif %s score set-dcp %d counter", ifname, dcp_id);
   system(cmd);

clean_exit:
   return rc;
}

int score_loop()
{
   return score_event_loop(score_h, -1);
}

void score_loglevel_set(uint16_t level)
{
    switch (level)
    {
        case Bas_DebugError:
            dbg_lvl = LOG_ERROR;
            break;
        case Bas_DebugWarning:
            dbg_lvl = LOG_NOTICE;
            break;
        default:
            dbg_lvl = LOG_DEBUG;
            break;
    }
    TRACE_LOG(LOG_NOTICE,"Debug level set to %d\n", dbg_lvl);
}

int score_breakloop()
{
    score_break_event_loop(score_h);
    return 0;
}
