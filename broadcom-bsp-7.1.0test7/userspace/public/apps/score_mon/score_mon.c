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

#define MAX_SCORE_MON_PROFILES   SCORE_MAX_DCP_NUM
#define MAX_SCORE_MON_STREAMS    SCORE_NUM_OF_STREAM_IDS
#define STREAM_ID_INVALID        SCORE_STREAM_ID_INVALID
#define QSTAT_MAX_BINS           QSTAT_MAX_BIN_LIMITS

#define N_BOUND 50
#define CHECK_PARSER

#define LOG_ERROR    3
#define LOG_NOTICE   2
#define LOG_DEBUG    1

#define TRACE_LOG(lvl, fmt, args...)   \
        do {\
            if (lvl >= dbg_lvl) {     \
               if (file_handle != NULL) {\
                  fprintf(file_handle, "score_mon: " fmt, ## args);\
                  fflush(file_handle);\
               }\
               else\
                  printf("score_mon: " fmt, ## args);\
            }\
        } while(0)

#define __print(lvl, fmt, args...)   \
        do {\
            if (lvl >= dbg_lvl) {     \
               if (file_handle != NULL) {\
                  fprintf(file_handle, fmt, ## args);\
                  fflush(file_handle);\
               }\
               else\
                  printf(fmt, ## args);\
            }\
        } while(0)

/* Command line macros */
#define INDENT   "   "
#define OPT_DATA_DELIMITER   ","

score_mon_start_data_t stream_db[MAX_SCORE_MON_STREAMS];

score_handle_t score_h = NULL; // main score handle

enum {
   OPT_TTL = 256,  /* begin above highest char */
   OPT_TOS,
   OPT_TCP_FIELDS,
   OPT_LENGTH_TYPE,
   OPT_DATA1,
   OPT_DATA2,
   OPT_DATA3,
   OPT_IGNORE_NO_PAYLOAD
};

static struct option long_options[] =
{
    {"help", no_argument, 0, 'h' },
    {"dbg_lvl", required_argument, 0, 'l' },
    {"type", required_argument, 0,  'T' },
    {"data", required_argument, 0,  'c' },
    {"s_ip", required_argument, 0, 's' },
    {"d_ip", required_argument, 0, 'd' },
    {"sport", required_argument, 0, 'p' },
    {"dport", required_argument, 0, 'P' },
    {"proto", required_argument, 0, 'o' },
    {"time", required_argument, 0, 't' },
    {"prl", required_argument, 0, 'i' },
    {"bins", required_argument, 0, 'b' },
    {"rst_read", required_argument, 0, 'r' },
    {"ttl", no_argument, 0, OPT_TTL },
    {"tos", no_argument, 0, OPT_TOS },
    {"tcp-fields", no_argument, 0, OPT_TCP_FIELDS },
    {"ignore-no-payload", no_argument, 0, OPT_IGNORE_NO_PAYLOAD },
    {"length-type", required_argument, 0, OPT_LENGTH_TYPE },
    {"data1", required_argument, 0, OPT_DATA1 },
    {"data2", required_argument, 0, OPT_DATA2 },
    {"data3", required_argument, 0, OPT_DATA3 },
    {"out", required_argument, 0, 'O' },
    {0, 0, 0, 0 }
};

int direct_api = 0, rst_read = 0;
char source_ip_addr[NI_MAXHOST] = "";
char dest_ip_addr[NI_MAXHOST] = "";
uint16_t sport = 0;
uint16_t dport = 0;
uint16_t proto = 0;
uint32_t data_collect_bitmask = 0;
uint8_t data_type = 0xff;
uint16_t dbg_lvl = 3;
uint32_t time_sec = 0;
uint32_t print_rl = 0;
uint32_t period_reports_cnt = 0;
uint32_t bins[QSTAT_MAX_BIN_LIMITS] = {1, 2, 3, 5, 10, 15, 30, 45, 60, 75, 100, 200, 300, 400, 500};
int bins_count = QSTAT_MAX_BIN_LIMITS;
int user_bins = 0;

score_dcp_data_collection_t data_collect;
struct timespec start_time, last_report_time;

FILE *file_handle = NULL;
char *out_filename = NULL;

score_ip_addr_t source_addr;
score_ip_addr_t dest_addr;

static void usage(char *prog)
{
    fprintf(stderr, "\nUsage:\n");

    fprintf(stderr, "\t%s -type=<profile type> [optional parameters]\n", prog);
    fprintf(stderr, "stream to monitor:\n");
    fprintf(stderr, "\t--s_ip=<source IP address>\n");
    fprintf(stderr, "\t--sport=<source IP port>\n");
    fprintf(stderr, "\t--d_ip=<dest IP address>\n");
    fprintf(stderr, "\t--dport=<dest IP port>\n");
    fprintf(stderr, "\t--proto=<proto>\n");
    fprintf(stderr, "data collect options\n");
    fprintf(stderr, "\t--length-type=<packet length type>\n");
    fprintf(stderr, "optional parsing parameters:\n");
    fprintf(stderr, "\t--ttl\n");
    fprintf(stderr, "\t--tos\n");
    fprintf(stderr, "\t--data<1|2|3> <offset_type>,<offset>,<size>\n");
    fprintf(stderr, "\t--tcp-fields\n");
    fprintf(stderr, "\t--ignore-no-payload\n");
    fprintf(stderr, "data collect options bitmap\n");
    fprintf(stderr, "qstat options:\n");
    fprintf(stderr, "\t--bins=\"bin0 bin1 .. binN\" rst_read=<0/1>]\n");
    fprintf(stderr, "other parameters:\n");
    fprintf(stderr, "\t--dbg_lvl=<lvl>\n");
    fprintf(stderr, "\t--prl=<amount>\n");
    fprintf(stderr, "\t--out=<\"filename\">\n");
    fprintf(stderr, "\t--time=<sec>\n");
    fprintf(stderr, "legend:\n");
    fprintf(stderr, "\t\t type:     score - raw packet info, qstat - queue statistics, wmt - wifi mac telemetry\n");
    fprintf(stderr, "\t\t data:     bitmask of required data to collect\n");
    fprintf(stderr, "\t\t length-type: l2(default), l3, l4, l5\n");
    fprintf(stderr, "\t\t offset_type: l2(default), l3, l4\n");
    fprintf(stderr, "\t\t ignore-no-payload:     do not report packets that have 0 payload (e.g. TCP pure ACK)\n");
    fprintf(stderr, "\t\t dbg_lvl:  debug level prints, debug, notice, error(default)\n");
    fprintf(stderr, "\t\t bins:     qstat bins histogram limits, up to %d bins\n", QSTAT_MAX_BINS);
    fprintf(stderr, "\t\t rst_read: reset qstat results on read, default = 0\n");
    fprintf(stderr, "\t\t prl:      print rate limit, score:max number of prints per sec, qstat:print period in sec\n");
    fprintf(stderr, "\t\t time:     time in seconds, test can be terminated by Ctrl+C at any time.\n\n");  
}

static int score_mon_init(void)
{
   int i;

   memset(stream_db, 0, MAX_SCORE_MON_STREAMS*sizeof(score_mon_start_data_t));

   for (i = 0; i < MAX_SCORE_MON_STREAMS; i++)
   {
      stream_db[i].score_stream_id = STREAM_ID_INVALID;
   }

   return 0;
}

static void parse_array(char *input, uint32_t *bins, int *count)
{
    char *token;
    char *endptr;
    char *saveptr=NULL;

    *count = 0;
    token = strtok_r(input, " ", &saveptr); /* Split input by spaces */
    while (token != NULL && *count < QSTAT_MAX_BINS)
    {
        endptr = NULL;
        bins[*count] = (int)strtol(token, &endptr, 10);
        if (*endptr != '\0')
        { /* Check for invalid characters */
            fprintf(stderr, "parse_array: Invalid number: %s\n", token);
            *count = 0;
            return;
        }
        (*count)++;
        token = strtok_r(NULL, " ", &saveptr);
    }

    if (token != NULL)
    {
        fprintf(stderr, "parse_array: too many bins: Maximum allowed is %d\n", QSTAT_MAX_BINS);
        *count = 0;
    }
}

static int set_addr(char *ip_addr, score_ip_addr_t *addr)
{
    struct addrinfo *res = NULL, hints = {.ai_family = AF_UNSPEC, .ai_flags = AI_NUMERICHOST};
    int rc;

    rc = getaddrinfo(ip_addr, NULL, &hints, &res);
    if (rc)
    {
        fprintf(stderr, "%s: Failed to parse IP address from %s, error %d\n", __FUNCTION__, ip_addr, rc);
        return -1;
    }

    memset(addr, 0, sizeof(score_ip_addr_t));

    // Set the IP family
   if (res->ai_family == AF_INET)
   {
       // IPv4
       addr->family = SCORE_FAMILY_IPV4;

       struct sockaddr_in *addr_in = (struct sockaddr_in *)res->ai_addr;
       memcpy(addr->ipv4.u8, &addr_in->sin_addr, 4);  // Copy IPv4 address bytes

   } else if (res->ai_family == AF_INET6)
   {
       // IPv6
       addr->family = SCORE_FAMILY_IPV6; // Set the family enum for IPv6

       struct sockaddr_in6 *addr_in6 = (struct sockaddr_in6 *)res->ai_addr;
       memcpy(addr->ipv6.u8, &addr_in6->sin6_addr, 16);  // Copy IPv6 address bytes
   }
   else
   {
       fprintf(stderr, "%s: Unsupported address family %d\n", __FUNCTION__, res->ai_family);
       freeaddrinfo(res);
       return -1;
   }

    freeaddrinfo(res);
    return 0;
}

static inline void _print_tuple(score_mon_start_data_t *start_data)
{
   score_stream_tuple_t *t = &start_data->stream_tuple;
   const char *dir_str = (start_data->mon_info & SCORE_MON_INFO_REPLY_DIR) ? "REPLY dir" : "ORIG dir";
   char src_ip_str[INET6_ADDRSTRLEN];
   char dst_ip_str[INET6_ADDRSTRLEN];

   switch (t->family) {
      case SCORE_FAMILY_IPV4:
         if ((inet_ntop(AF_INET, &t->source_ip_addr.ipv4, src_ip_str, INET_ADDRSTRLEN) != NULL) &&
            (inet_ntop(AF_INET, &t->dest_ip_addr.ipv4, dst_ip_str, INET_ADDRSTRLEN) != NULL))
         {
            __print(LOG_NOTICE, INDENT "tuple ipv4: %u %s:%hu -> %s:%hu (%s)\n",
                    t->proto,
                    src_ip_str, ntohs(t->source_port),
                    dst_ip_str, ntohs(t->dest_port),
                    dir_str);
         }
         else
         {
            __print(LOG_NOTICE, "Wrong ipv4 tuple\n");
         }
         break;
      case SCORE_FAMILY_IPV6:
         if ((inet_ntop(AF_INET6, &t->source_ip_addr.ipv6, src_ip_str, INET6_ADDRSTRLEN) != NULL) &&
            (inet_ntop(AF_INET6, &t->dest_ip_addr.ipv6, dst_ip_str, INET6_ADDRSTRLEN) != NULL))
         {
            __print(LOG_NOTICE, INDENT "tuple ipv6: %u %s:%hu -> %s:%hu (%s)\n",
                    t->proto,
                    src_ip_str, ntohs(t->source_port),
                    dst_ip_str, ntohs(t->dest_port),
                    dir_str);
         }
         else
         {
            __print(LOG_NOTICE, "Wrong ipv6 tuple\n");
         }
         break;

      default:
         __print(LOG_NOTICE, "Wrong tuple type\n");
    }
}

static int process_stream_start(score_mon_start_data_t *score_mon_start_data, score_callback_ctxt_t *ctxt __attribute__ ((__unused__)))
{
   if (score_mon_start_data->score_stream_id >= MAX_SCORE_MON_STREAMS)
   {
      TRACE_LOG(LOG_ERROR, "Stream start notification: invalid stream id: %d\n", score_mon_start_data->score_stream_id);
      return -1;
   }
   stream_db[score_mon_start_data->score_stream_id] = *score_mon_start_data;
   TRACE_LOG(LOG_NOTICE, "score monitor stream started, score_stream_id: %d, dcp_id: %d\n",
          score_mon_start_data->score_stream_id, score_mon_start_data->dcp_id);
   _print_tuple(score_mon_start_data);

   return 0;
}

static int process_stream_stop(score_mon_stop_data_t *score_mon_stop, score_callback_ctxt_t *ctxt __attribute__ ((__unused__)))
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

static int score_mon_cleanup_score(void)
{
   int i;
   score_mon_stop_data_t score_mon_stop;
   score_profile_handle_t curr_prof, next_prof;

   if (!score_h)
       return 0;

   for (i = 0; i < MAX_SCORE_MON_STREAMS; i++)
   {
      if (stream_db[i].score_stream_id != STREAM_ID_INVALID)
      {
         int rc;
         score_mon_stop.score_stream_id = stream_db[i].score_stream_id;
         score_profile_handle_t profile_h = score_get_profile_for_dcp_id(score_h, stream_db[i].dcp_id);
         /* coverity[uninit_use_in_call] dcp_id is set inside score_monitor_stop */
         rc = score_monitor_stop(&score_mon_stop, profile_h);
         if (!rc)
         {
            memset(&stream_db[i], 0, sizeof(score_mon_start_data_t));
            score_callback_ctxt_t ctxt = { 0, score_h };
            process_stream_stop(&score_mon_stop, &ctxt);
         }
         else
         {
            TRACE_LOG(LOG_ERROR,"score stop stream failed, rc = %d\n", rc);
         }
      }
   }

   /* delete application profiles
      this code is not needed, as a cleanup of all profle related data is also performed by score_uninit
      put here for score_api demo purpose only */
   curr_prof = score_get_first_profile(score_h);
   next_prof = score_get_next_profile(curr_prof);
   while (curr_prof)
   {
      score_dcp_cfg_data_t *cfg = score_profile_get_cfg(curr_prof);

      if (cfg->info.dcp_type == DCP_TYPE_QSTAT && cfg->collect.latency_cfg_id[0])
          score_qstat_delete_report(cfg->collect.latency_cfg_id[0]);

      score_profile_delete(curr_prof);

      curr_prof = next_prof;
      next_prof = score_get_next_profile(curr_prof);
   }

   score_uninit(score_h);

   return 0;
}

static int score_mon_cleanup(void)
{

   score_mon_cleanup_score();

   if (file_handle)
      fclose(file_handle);

   if (out_filename)
       free(out_filename);

   return 0;
}

static void sig_handler(int sig_num)
{
    TRACE_LOG(LOG_NOTICE, "Stop Score Test sample application, signal %d\n", sig_num);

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
    if(rc)
        return rc;

    return rc;
}

/* Verify that the command line data regions comply to the structure:
 *     <offset type><delimiter><offset><delimiter><size>
 * and that the values are valid.
 */
int parse_opt_data(score_region_t *data)
{
   score_report_offset_t offset_type;
   uint16_t offset;
   uint16_t size;
   char *ptr;
   char *saveptr = NULL;

   ptr = strtok_r(optarg, OPT_DATA_DELIMITER, &saveptr);
   if (ptr == NULL)
   {
      fprintf(stderr, "Must specify offset type\n\n");
      return -1;
   }

   if (!strncmp(ptr, "l2", 2) || (!strncmp(ptr, "0", 1)))
   {
      offset_type = 0;
   }
   else if ((!strncmp(ptr, "l3", 2)) || (!strncmp(ptr, "1", 1)))
   {
      offset_type = 1;
   }
   else if ((!strncmp(ptr, "l4", 2)) || (!strncmp(ptr, "2", 1)))
   {
      offset_type = 2;
   }
   else
   {
      fprintf(stderr, "Invalid offset type\n\n");
      return -1;
   }

   ptr = strtok_r(NULL, OPT_DATA_DELIMITER, &saveptr);
   if (ptr == NULL)
   {
      fprintf(stderr, "Must specify byte offset\n\n");
      return -1;
   }
   offset = atoi(ptr);
   if ((offset % 4) || (offset > SCORE_REPORT_MAX_REGION_OFFSET))
   {
      fprintf(stderr, "Offset is %d but it must be a multiple of 4 bytes and smaller or equal to %d\n\n",
              offset, SCORE_REPORT_MAX_REGION_OFFSET);
      return -1;
   }

   ptr = strtok_r(NULL, OPT_DATA_DELIMITER, &saveptr);
   if (ptr == NULL)
   {
      fprintf(stderr, "Must specify byte size\n\n");
      return -1;
   }
   size = atoi(ptr);
   if ((!size) || (size % 4) || (size > SCORE_REPORT_MAX_REGION_LENGTH))
   {
      fprintf(stderr, "Size is %d but it must be a non-zero multiple of 4 bytes smaller or equal to %d\n\n",
              size, SCORE_REPORT_MAX_REGION_LENGTH);
      return -1;
   }

   data->offset = offset;
   data->type = offset_type;
   data->length = size;

   return 0;
}

void parse_args(int argc, char *argv[])
{
   int long_index = 0, opt;

   data_collect_bitmask = 0;
   memset(&data_collect, 0x00, sizeof(data_collect));

   while ((opt = getopt_long_only(argc, argv, "", long_options, &long_index)) != -1)
   {
      switch (opt) {
      case 'T':
         if ((!strncmp(optarg, "score", 3)) || (!strncmp(optarg, "0", 1)))
         {
            data_type = 0;
         } else if ((!strncmp(optarg, "qstat", 5)) || (!strncmp(optarg, "1", 1)))
         {
            data_type = 1;
         } else if ((!strncmp(optarg, "wmt", 3)) || (!strncmp(optarg, "3", 1)))
         {
            data_type = 3;
         } else
         {
            fprintf(stderr, "Unsupported data type: %s\n", optarg);
            goto exit;
         }
         break;
      case 'c':
         data_collect_bitmask = atoi(optarg);
         break;
      case 's':
         /* coverity[dont_call] */
         strncpy(source_ip_addr, optarg, NI_MAXHOST-1);
         source_ip_addr[NI_MAXHOST-1] = '\0';
         break;
      case 'p':
         sport = strtol(optarg, NULL, 0);
         break;
      case 'd':
         /* coverity[dont_call] */
         strncpy(dest_ip_addr, optarg, NI_MAXHOST-1);
         dest_ip_addr[NI_MAXHOST-1] = '\0';
         break;
      case 'P':
         dport = strtol(optarg, NULL, 0);
         break;
      case 'o':
         proto = strtol(optarg, NULL, 0);
         break;
      case 'l':
         if ((!strncmp(optarg, "error", 5)) || (!strncmp(optarg, "3", 1)))
         {
            dbg_lvl = 3;
         }
         else if ((!strncmp(optarg, "notice", 6)) || (!strncmp(optarg, "2", 1)))
         {
            dbg_lvl = 2;
         }
         else if ((!strncmp(optarg, "debug", 5)) || (!strncmp(optarg, "1", 1)))
         {
            dbg_lvl = 1;
         }
         else
         {
            fprintf(stderr, "Unsupported debug level: %s\n", optarg);
            goto exit;
         }
         break;
      case 't':
         time_sec = atoi(optarg);
         break;
      case 'i':
         print_rl = atoi(optarg);
         break;
      case 'O':
        if (out_filename)
        {
            fprintf(stderr, "Err attempting to set out parameter twice\n");
            goto exit;
        }
        out_filename = strdup(optarg);
        break;
      case 'b':
         user_bins = 1;
         parse_array(optarg, bins, &bins_count);
         break;
      case 'r':
         rst_read = atoi(optarg);
         break;
      case OPT_TTL:
         data_collect.include_ttl = 1;
         break;
      case OPT_TOS:
         data_collect.include_tos = 1;
         break;
      case OPT_DATA1:
         if (parse_opt_data(&data_collect.data1))
         {
            goto exit;
         }
         data_collect.include_data1 = 1;
         break;
      case OPT_DATA2:
         if (parse_opt_data(&data_collect.data2))
         {
            goto exit;
         }
         data_collect.include_data2 = 1;
         break;
      case OPT_DATA3:
         if (parse_opt_data(&data_collect.data3))
         {
            goto exit;
         }
         data_collect.include_data3 = 1;
         break;
      case OPT_TCP_FIELDS:
         data_collect.include_tcp_fields = 1;
         break;
      case OPT_LENGTH_TYPE:
         if (!strncmp(optarg, "l2", 2) || (!strncmp(optarg, "0", 1)))
         {
            data_collect.length_type = 0;
         }
         else if ((!strncmp(optarg, "l3", 2)) || (!strncmp(optarg, "1", 1)))
         {
            data_collect.length_type = 1;
         }
         else if ((!strncmp(optarg, "l4", 2)) || (!strncmp(optarg, "2", 1)))
         {
            data_collect.length_type = 2;
         }
         else if ((!strncmp(optarg, "l5", 2)) || (!strncmp(optarg, "3", 1)))
         {
            data_collect.length_type = 3;
         }
         else
         {
            fprintf(stderr, "Unsupported length type: %s\n", optarg);
            goto exit;
         }
         break;
      case OPT_IGNORE_NO_PAYLOAD:
         data_collect.ignore_no_payload = 1;
         break;
      case 'h':
      default:
         usage(argv[0]);
         exit(0);
      }
   }
   if (data_type == 0xff)
   {
      fprintf(stderr, "Must specify data type\n\n");
      goto exit;
   }
   if (data_type == 0)
   {
      if (data_collect_bitmask && data_collect.report_bitmask)
      {
         fprintf(stderr, "Must specify specific fields collect, or supply a bitmap, not both\n\n");
         goto exit;
      }
      if(!data_collect_bitmask)
      {
         data_collect_bitmask = data_collect.report_bitmask;
      }
   }
   if ((strlen(source_ip_addr)) || (strlen(dest_ip_addr)) ||
      (sport) || (dport) || (proto))
   {
      direct_api = 1;
   }

   if ((!strlen(source_ip_addr)) && direct_api)
   {
     fprintf(stderr, "Must set source IP address to start stream monitor\n");
     goto exit;
   }
   if ((!strlen(dest_ip_addr)) && direct_api)
   {
     fprintf(stderr, "Must set dest IP address to start stream monitor\n");
     goto exit;
   }
   if ((!proto) && direct_api)
   {
      fprintf(stderr, "Must specify proto to start stream monitor\n");
      goto exit;
   }
   if (data_collect.length_type >= SCORE_REPORT_LENGTH_TYPE_MAX)
   {
      fprintf(stderr, "Invalid Length type %d\n", data_collect.length_type);
      goto exit;
   }

   if ((direct_api) && (set_addr(source_ip_addr, &source_addr)))
     goto exit;

   if ((direct_api) && (set_addr(dest_ip_addr, &dest_addr)))
     goto exit;

   if (out_filename)
   {
      file_handle = fopen(out_filename, "w");
      if (file_handle == NULL)
      {
         fprintf(stderr, "Error: Cannot open file for writing: %s\n", out_filename);
         goto exit;
      }
    }

    return;

exit:
    if (out_filename)
        free(out_filename);
    usage(argv[0]);
    exit(-1);
}

static void _hexdump(void *data, uint32_t size, int col_num, const char *prefix)
{
   uint8_t *data8 = (uint8_t *) data;
   uint32_t max_line = (size + col_num - 1) / col_num;
   uint32_t line, i, ind = 0;

   for (line = 0; line < max_line; line++)
   {
      __print(LOG_NOTICE, "%s", prefix);
      for (i = 0; i < (uint32_t)col_num && ind < size; i++)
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
      __print(LOG_NOTICE, INDENT "data%d missing\n", num);   
   }
   else
   {
      if (actual_length != requested_length)
         __print(LOG_NOTICE, INDENT "data%d (%d bytes instead of %d):\n", num, actual_length, requested_length);
      else
         __print(LOG_NOTICE, INDENT "data%d (%d bytes):\n", num, actual_length);

      _hexdump(data, actual_length, 16, INDENT INDENT);
   }
}

static void _print_parsed_data_entry(score_profile_handle_t profile_h, const volatile void *data)
{
   score_report_header_t *report_header = (score_report_header_t *)data;
   score_report_parsed_t parsed_report;
   score_mon_start_data_t *score_mon_start_data;
   score_stream_key_t stream_key;
   uint16_t inline_value;
   score_dcp_cfg_data_t *cfg = score_profile_get_cfg(profile_h);

#ifdef CHECK_PARSER
   int rc = score_report_parse(profile_h, (void *)data, &parsed_report);
   if (rc)
   {
      TRACE_LOG(LOG_NOTICE, "parsing failed rc=%d\n", rc);
      return;
   }
#endif

   assert(!!cfg);
   stream_key.val = report_header->stream_key; 
   __print(LOG_NOTICE, INDENT "stream id             0x%04x\n", stream_key.id);

   score_mon_start_data = &stream_db[stream_key.id];
   _print_tuple(score_mon_start_data);

   __print(LOG_NOTICE, INDENT "direction:            %s\n", stream_key.direction ? "REPLY":"ORIG");
   __print(LOG_NOTICE, INDENT "timestamp             0x%08x\n", report_header->timestamp);
   if (report_header->parsing_error)
      __print(LOG_NOTICE, INDENT "parsing error!\n");
   if (report_header->ip_checksum_error)
      __print(LOG_NOTICE, INDENT "IP checksum error!\n");
   if (report_header->reports_dropped)
      __print(LOG_NOTICE, INDENT "Some reports were dropped!\n");

   __print(LOG_NOTICE, INDENT "L%d packet length      %u\n",
           data_collect.length_type + 2, report_header->length);

   if(cfg->collect.include_tos)
   {
      inline_value = score_report_get_tos((score_report_t *) data, cfg->collect);
      __print(LOG_NOTICE, INDENT "tos                   0x%02x\n", inline_value);
#ifdef CHECK_PARSER
      if (parsed_report.tos != inline_value)
         __print(LOG_NOTICE, INDENT "Warning: inline value of %d is different\n", inline_value);   
#endif
   }
   if(cfg->collect.include_ttl)
   {
      inline_value = score_report_get_ttl((score_report_t *) data, cfg->collect);
      __print(LOG_NOTICE, INDENT "ttl                   %u\n", inline_value);
#ifdef CHECK_PARSER
      if (parsed_report.ttl != inline_value)
         __print(LOG_NOTICE, INDENT "Warning: inline value of %d is different\n", inline_value);
#endif
   }
   if(cfg->collect.include_tcp_fields)
   {
      score_report_tcp_fields_t* tcp = score_report_get_tcp_fields((score_report_t *) data, cfg->collect);
      __print(LOG_NOTICE, INDENT "tcp sequence number   %u\n", tcp->sequence_number);
      __print(LOG_NOTICE, INDENT "tcp window            %u\n", tcp->window);
      __print(LOG_NOTICE, INDENT "tcp flags             0x%02x\n", tcp->flags);
#ifdef CHECK_PARSER
      if (parsed_report.tcp_seq_num != tcp->sequence_number)
          __print(LOG_NOTICE, INDENT "Warning: inline value of %d is different\n", parsed_report.tcp_seq_num);
      if (parsed_report.tcp_window_size != tcp->window)
          __print(LOG_NOTICE, INDENT "Warning: inline value of %d is different\n", parsed_report.tcp_window_size);
      if (parsed_report.tcp_flags != tcp->flags)
          __print(LOG_NOTICE, INDENT "Warning: inline value of %d is different\n", parsed_report.tcp_flags);
#endif
   }
   if (cfg->collect.include_data1)
   {
      _print_parsed_region((void *)score_report_get_data_1_region((score_report_t *) data, cfg->collect),
                            data_collect.data1.length, report_header->data1_length, 1);
   }
   if (cfg->collect.include_data2)
   {
      _print_parsed_region((void *)score_report_get_data_2_region((score_report_t *) data, cfg->collect),
                            data_collect.data2.length, report_header->data2_length, 2);
   }
   if (cfg->collect.include_data3)
   {
      _print_parsed_region((void *)score_report_get_data_3_region((score_report_t *) data, cfg->collect),
                            data_collect.data3.length, report_header->data3_length, 3);
   }
   __print(LOG_NOTICE,"\n");
}

static void _print_data_entry(volatile void * data, uint16_t data_size)
{
   /* print raw report */
   if (dbg_lvl <= LOG_DEBUG)
   {
      TRACE_LOG(LOG_DEBUG, "raw dump\n");
      _hexdump((void *)data, data_size, 4, INDENT);
   }
}


static int process_score_data(score_data_iterator_t *msg, uint16_t num, uint16_t data_size, score_data_callback_ctxt_t *ctxt)
{
   while (num)
   {
      if (!print_rl || (period_reports_cnt < print_rl))
      {
         _print_data_entry(msg->data, data_size);
         /* print parsed report*/
         _print_parsed_data_entry(ctxt->profile_h, msg->data);
         period_reports_cnt++;
      }
      score_get_next(msg);
      num--;
   }

   return 0;
}

static void print_vector_uint32(uint32_t *vec, int num)
{
   int i;

   for (i = 0; i < num; i++)
   {
      __print(LOG_NOTICE, "%5u ", *vec++);
   }
}

/* Calculate P99 (99th percentile) from histogram data */
static uint32_t calc_percentile(qstat_hist_t *hist, uint32_t *bin_limits,
                              int bin_count, float percentile)
{
   int i;
   uint32_t total_samples = 0;
   uint32_t target_position;
   uint32_t cumulative_count = 0;
   uint32_t samples_before_bin, position_in_bin, bin_range;

   if (percentile < 0.0 || percentile > 100.0)
      return 0;

   /* Calculate total sample count */
   for (i = 0; i <= bin_count; i++)
   {
      total_samples += hist->val[i];
   }

   if (total_samples == 0)
      return 0;

   /* Find percentile position */
   target_position = (uint32_t)((total_samples * percentile) / 100.0);

   /* Find the bin containing the target percentile */
   for (i = 0; i <= bin_count; i++)
   {
      cumulative_count += hist->val[i];
      if (cumulative_count >= target_position)
      {
         /* Found the target bin */
         if (i == 0)
         {
            /* First bin: return upper limit */
            return bin_limits[0];
         }
         else if (i == bin_count)
         {
            /* Last bin: return upper bound estimate */
            return bin_limits[bin_count-1] * 2;  /* Reasonable upper bound */
         }
         else
         {
            /* Interpolate within the bin */
            samples_before_bin = cumulative_count - hist->val[i];
            position_in_bin = target_position - samples_before_bin;
            bin_range = bin_limits[i] - bin_limits[i-1];

            if (hist->val[i] > 0)
            {
               return bin_limits[i-1] + (position_in_bin * bin_range) / hist->val[i];
            }
            else
            {
               return bin_limits[i-1];
            }
         }
      }
   }

   /* Fallback: return maximum bin limit */
   return bin_limits[bin_count-1];
}

static void print_telemetry_data(qstat_telemetry_data_t *tlm_data, qstat_hist_t *tlm_hist)
{
   double mean = 0, mean_sq = 0, var = 0;
   uint32_t p5, p50, p90, p95, p99;

   if (tlm_data->reports_num)
   {
      mean = (double)tlm_data->acc_value/tlm_data->reports_num;
      mean_sq = (double)tlm_data->acc_sq_value/tlm_data->reports_num;

      var = (double)mean_sq - (mean * mean);

      /* Calculate percentiles from histogram */
      p5 = calc_percentile(tlm_hist, bins, bins_count, 5.0);
      p50 = calc_percentile(tlm_hist, bins, bins_count, 50.0);
      p90 = calc_percentile(tlm_hist, bins, bins_count, 90.0);
      p95 = calc_percentile(tlm_hist, bins, bins_count, 95.0);
      p99 = calc_percentile(tlm_hist, bins, bins_count, 99.0);

      __print(LOG_NOTICE,"\t\tReports_num: %u\n", tlm_data->reports_num);
      __print(LOG_NOTICE,"\t\tmax: %u, min: %u, average: %.1f, variance: %.1f\n",
               tlm_data->max_value, tlm_data->min_value, mean, var);
      __print(LOG_NOTICE,"\t\tPercentiles: P5: %u, P50: %u, P90: %u, P95: %u, P99: %u\n",
               p5, p50, p90, p95, p99);
      __print(LOG_NOTICE,"\t\tHistogram bins: [ ");
      print_vector_uint32(bins, bins_count);
      __print(LOG_NOTICE, "  >%u ", bins[bins_count-1]);
      __print(LOG_NOTICE, "]\n");
      __print(LOG_NOTICE,"\t\tHistogram data: [ ");
      print_vector_uint32(tlm_hist->val, bins_count+1);
      __print(LOG_NOTICE, " ]\n");
   }
}

static void print_qstat_result(qstat_streamkey_result_t *rslt, qstat_if_type_t qstat_type)
{
   qstat_telemetry_data_t *latency_data;
   qstat_hist_t *latency_hist;

   if (qstat_type == IF_INVALID)
      return;

   if (qstat_type == IF_WIRED)
   {
      qstat_counters_t *transmitted = &rslt->wired_stats.transmitted;
      qstat_counters_t *aqm_dropped = &rslt->wired_stats.aqm_dropped;
      qstat_counters_t *cq_latency_remark = &rslt->wired_stats.cq_latency_remark;
      qstat_counters_t *lq_latency_remark = &rslt->wired_stats.lq_latency_remark;
      qstat_counters_t *lq = &rslt->wired_stats.lq;
      latency_data = &rslt->wired_stats.latency;
      latency_hist = &rslt->wired_stats.latency_hist;

      __print(LOG_NOTICE, "\t\tWired statistics\n");
      __print(LOG_NOTICE, "\t\ttransmitted packets / bytes                = %" PRId64 " / %" PRId64 "\n", transmitted->packets, transmitted->bytes);

      if (lq->packets && transmitted->packets)
      {
         double p1 = (100.0 * lq->packets) / transmitted->packets;
         __print(LOG_NOTICE, "\t\ttransmitted LQ packets / bytes             = %" PRId64 " / %" PRId64 " (%.0f%% of transmitted packets)\n",lq->packets, lq->bytes, p1);
      }

      __print(LOG_NOTICE, "\t\taqm dropped packets / bytes                = %" PRId64 " / %" PRId64 "\n", aqm_dropped->packets, aqm_dropped->bytes);
      __print(LOG_NOTICE, "\t\tECN remarked due to CQ / LQ congestion     = %" PRId64 " / %" PRId64 "\n", cq_latency_remark->packets, lq_latency_remark->packets);
   }
   else
   {
      if (qstat_type == IF_WLAN_DHD)
      {
         __print(LOG_NOTICE, "\t\tWLAN DHD statistics\n");
      }
      else if (qstat_type == IF_WLAN_NIC)
      {
         __print(LOG_NOTICE, "\t\tWLAN NIC statistics\n");
      }

      latency_data = &rslt->wlan_stats.pkt_latency;
      latency_hist = &rslt->wlan_stats.pkt_latency_hist;
   }

   if (latency_data->reports_num)
   {
      __print(LOG_NOTICE, "\t\t-- TX Latency stats (msec)--\n");
      print_telemetry_data(latency_data, latency_hist);
   }

   if (rslt->pkt_ingress_jitter.reports_num)
   {
      __print(LOG_NOTICE, "\t\t-- Ingress jitter stats (msec)--\n");
      print_telemetry_data(&rslt->pkt_ingress_jitter, &rslt->pkt_ingress_jitter_hist);
   }

   if (rslt->pkt_egress_jitter.reports_num)
   {
      __print(LOG_NOTICE, "\t\t-- Egress jitter stats (msec)--\n");
      print_telemetry_data(&rslt->pkt_egress_jitter, &rslt->pkt_egress_jitter_hist);
   }
}

static void print_wmt_stat(char *stat_str, wmt_stat_hist_t *stat)
{
    double mean = 0, mean_sq = 0, var = 0;

    if (!stat->stat.reports_num) {
        return;
    }

    __print(LOG_NOTICE, "\t\t-- %s stats (usec)--  Reports_num: %u\n", stat_str, stat->stat.reports_num);

    mean = (double)stat->stat.acc_value/stat->stat.reports_num;
    mean_sq = (double)stat->stat.acc_sq_value/stat->stat.reports_num;
    var = (double)mean_sq - (mean * mean);

    __print(LOG_NOTICE,"\t\tmax: %u, min: %u, average: %.1f, variance: %.1f\n",
              stat->stat.max_value, stat->stat.min_value, mean*WMT_STAT_ACC_FACTOR, var*WMT_STAT_ACC_FACTOR*WMT_STAT_ACC_FACTOR);
    __print(LOG_NOTICE,"\t\tHistogram data: [ ");
    print_vector_uint32(stat->hist.val, WMT_MAX_BINS);
    __print(LOG_NOTICE, "]\n");
}

char *band_str[] = {"2G", "6G", "--", "5G"};

/* Generate the string array using WMT_STAT-macro from bcm_score_defs.h */
char *wmt_stat_type_str[] = {
#define WMT_STAT(name, dir, str, ...) str,
    WMT_STAT_GLOBAL_TYPE_LIST
    WMT_STAT_LINK_TYPE_LIST
#undef WMT_STAT
};


static void print_wmt_result(wmt_mactid_stats_t *data)
{
    int link_idx, stype_idx;
    int has_stats;

    //global stats
    has_stats = 0;
    for (stype_idx = 0; stype_idx < WMT_STAT_GLOBAL_TYPE_MAX; stype_idx++) {
        if (data->global_stats.wmt_stat_hist[stype_idx].stat.reports_num > 0) {
            has_stats = 1;
            break;
        }
    }
    
    if (has_stats)
    {
        __print(LOG_NOTICE, "\t     global WMT statistics (ts=%" PRIu64 "us)\n", data->global_stats.timestamp);
        for (stype_idx = 0; stype_idx < WMT_STAT_GLOBAL_TYPE_MAX; stype_idx++)
        {
            print_wmt_stat(wmt_stat_type_str[stype_idx], &(data->global_stats.wmt_stat_hist[stype_idx]));
        }
    }

    // per link stats
    for (link_idx = 0; link_idx < data->link_cnt; link_idx++)
    {
        wmt_mactid_link_stats_t *link_stat = &(data->link_stats[link_idx]);
        
        has_stats = 0;
        for (stype_idx = 0; stype_idx < WMT_STAT_LINK_TYPE_MAX; stype_idx++) {
            if (link_stat->wmt_stat_hist[stype_idx].stat.reports_num > 0) {
                has_stats = 1;
                break;
            }
        }
        
        if (has_stats)
        {
            __print(LOG_NOTICE, "\t     %s band WMT statistics (ts=%" PRIu64 "us)\n", band_str[WMT_BAND(link_stat->chanspec)], link_stat->timestamp);
            for (stype_idx = 0; stype_idx < WMT_STAT_LINK_TYPE_MAX; stype_idx++)
                print_wmt_stat(wmt_stat_type_str[WMT_STAT_GLOBAL_TYPE_MAX+stype_idx], &(link_stat->wmt_stat_hist[stype_idx]));
        }
    }
}

static void process_wmt_stream_data(int i)
{
    score_wmt_result_t stream_result;
    score_stream_key_t stream_key;
    int dir, rc;

    TRACE_LOG(LOG_NOTICE,"\n======== Wifi MAC Telemetry (WMT) results for stream: %d, profile: %d ========\n",
             stream_db[i].score_stream_id, stream_db[i].dcp_id);

    stream_key.val = 0;
    stream_key.id = stream_db[i].score_stream_id;

    for (dir = 0; dir < 2; dir++)
    {
        stream_key.direction = dir;
        rc = score_wmt_get_streamkey_result(&stream_result, stream_key, rst_read);
        if (rc)
        {
            __print(LOG_NOTICE,"\n\tNo results available for direction: %s\n\n", dir ? "REPLY":"ORIG");
        }
        else
        {
            __print(LOG_NOTICE,"\t   direction: %s results [%02x:%02x:%02x:%02x:%02x:%02x-%d]\n", dir ? "REPLY":"ORIG", 
                stream_result.mac[0],stream_result.mac[1],stream_result.mac[2],
                stream_result.mac[3],stream_result.mac[4],stream_result.mac[5], stream_result.tid);
            print_wmt_result(&stream_result.data);
        }
    }
}

static void process_qstat_data(void)
{
   int i, rc, dir;
   uint8_t dcp_id;

   score_qstat_result_t qstat_result = {};

   for (i = 0; i < MAX_SCORE_MON_STREAMS; i++)
   {
      if (stream_db[i].score_stream_id != STREAM_ID_INVALID)
      {
         dcp_id = stream_db[i].dcp_id;
         score_profile_handle_t profile_h = score_get_profile_for_dcp_id(score_h, dcp_id);
         assert(profile_h != INVALID_PROFILE);
         score_dcp_cfg_data_t * cfg = score_profile_get_cfg(profile_h);
         if (cfg->info.dcp_type == DCP_TYPE_QSTAT)
         {
            qstat_result.score_stream_id = stream_db[i].score_stream_id;
            if (rst_read)
               qstat_result.reset_on_read = 1;

            rc = score_qstat_get_result(&qstat_result, profile_h);
            if (!rc)
            {
               TRACE_LOG(LOG_NOTICE,"\n======== Qstat results for stream: %d, profile: %d ========\n",
                         qstat_result.score_stream_id, dcp_id);

               /* get results for orig and reply directions */
               for (dir = 0; dir < 2; dir++)
               {
                  if (qstat_result.dir_type[dir] == IF_INVALID)
                  {
                     __print(LOG_NOTICE,"\n\tNo results available for direction: %s\n\n", dir ? "REPLY":"ORIG");
                  }
                  else
                  {
                     __print(LOG_NOTICE,"\t   direction: %s results\n", dir ? "REPLY":"ORIG");
                     print_qstat_result(&qstat_result.dir_results[dir], qstat_result.dir_type[dir]);
                  }
               }
            }
            else
            {
               TRACE_LOG(LOG_ERROR,"score qstat get result failed, rc = %d\n", rc);
            }
         }
         if (cfg->info.dcp_type == DCP_TYPE_WMT)
         {
            process_wmt_stream_data(i);
         }
      }
   }
}

#define PERIOD_1SEC 1

static int timer_functions(void)
{
   struct timespec now;
   double elapsed_total_sec, elapsed_report_sec, report_period;

   // Check elapsed time
   clock_gettime(CLOCK_MONOTONIC, &now);
   elapsed_total_sec = (now.tv_sec - start_time.tv_sec) + (now.tv_nsec - start_time.tv_nsec) / 1e9;
   elapsed_report_sec = (now.tv_sec - last_report_time.tv_sec) + (now.tv_nsec - last_report_time.tv_nsec) / 1e9;

   if ((print_rl != 0) && (data_type == DCP_TYPE_QSTAT))
   {
      /* for QSTAT print_rl is a reportng period */
      report_period = print_rl;
   }
   else
   {
      report_period = PERIOD_1SEC;
   }

   if (elapsed_report_sec >= report_period)
   {
      period_reports_cnt = 0;

      // pull qstat results every report_periodicity_msec
      last_report_time = now;
      process_qstat_data();
   }

   if (time_sec)
   {
      if (elapsed_total_sec >= time_sec)
      {
         TRACE_LOG(LOG_NOTICE,"Exiting loop after %d seconds\n", time_sec);
         return 1;
      }
   }

   return 0;
}

int main(int argc, char *argv[])
{
   int rc;
   score_dcp_cfg_data_t score_dcp_cfg;
   score_mon_start_data_t score_mon_start_data;
   score_profile_handle_t profile;
   score_qstat_cfg_report_t qstat_cfg_rpt;
   uint8_t qstat_cfg_id = 0; /* default */

   memset(&score_dcp_cfg, 0, sizeof(score_dcp_cfg));
   memset(&score_mon_start_data, 0, sizeof(score_mon_start_data));
   memset(&qstat_cfg_rpt, 0, sizeof(qstat_cfg_rpt));

   score_mon_init();

   sig_init();

   parse_args(argc, argv);

   score_notifiers_t notifiers = { process_stream_start, process_stream_stop };
   score_info_t cfg_info = { { }, &notifiers, 0, };
   rc = score_init(&cfg_info, &score_h);
   if (rc)
   {
       TRACE_LOG(LOG_ERROR,"score_init failure %i\n", rc);
       goto cleanup_exit;
   }

   score_dcp_cfg.info.dcp_type = data_type;
   score_dcp_cfg.info.tuple_type = SCORE_FIVE_TUPLE;
   score_dcp_cfg.info.ring_type = 0;
   score_dcp_cfg.queue_info.num_entries = 1024;
   score_dcp_cfg.collect.report_bitmask = data_collect_bitmask;
   score_dcp_cfg.collect.data1 = data_collect.data1;
   score_dcp_cfg.collect.data2 = data_collect.data2;
   score_dcp_cfg.collect.data3 = data_collect.data3;
   score_dcp_cfg.collect.length_type = data_collect.length_type;
   score_dcp_cfg.collect.filter_bitmask = data_collect.filter_bitmask;

   if (data_type == DCP_TYPE_QSTAT)
   {
      if (user_bins)
      {
         int i;
         for (i = 0; i < bins_count; i++)
         {
            qstat_cfg_rpt.bin_cfg.limits[i] = bins[i];
         }
         rc = score_qstat_config_report(&qstat_cfg_rpt);
         if (rc)
         {
            TRACE_LOG(LOG_ERROR,"failed on bin configuration with %d\n", rc);
            goto cleanup_exit;
         }
   
         qstat_cfg_id = qstat_cfg_rpt.qstat_cfg_id;
         TRACE_LOG(LOG_NOTICE, "qstat configuration created, id = %d\n",
               qstat_cfg_rpt.qstat_cfg_id);
   
         /* use same for both directions */
         score_dcp_cfg.collect.latency_cfg_id[0] = qstat_cfg_id;
         score_dcp_cfg.collect.latency_cfg_id[1] = qstat_cfg_id;
         score_dcp_cfg.collect.jitter_cfg_id[0]  = qstat_cfg_id;
         score_dcp_cfg.collect.jitter_cfg_id[1]  = qstat_cfg_id;
      }

       score_qstat_info_t cfg = { score_dcp_cfg };
       rc = score_qstat_profile_add(score_h, &cfg, &profile);
   }
   else
   {
       score_profile_info_t cfg = { score_dcp_cfg, process_score_data, 0, N_BOUND};
       rc = score_profile_add(score_h, &cfg, &profile);
   }

   if (!rc)
   {
      TRACE_LOG(LOG_NOTICE, "score profile created, type: %d, id = %d\n",
             score_dcp_cfg.info.dcp_type, score_dcp_cfg.info.dcp_id);
   }
   else
   {
      TRACE_LOG(LOG_ERROR, "score profile add failed, rc = %d\n", rc);
      goto cleanup_exit;
   }

   if (direct_api)
   {
      score_mon_start_data.stream_tuple.family = source_addr.family;
      if (source_addr.family == SCORE_FAMILY_IPV4)
      {
         score_mon_start_data.stream_tuple.source_ip_addr.ipv4 = source_addr.ipv4;
         score_mon_start_data.stream_tuple.dest_ip_addr.ipv4 = dest_addr.ipv4;
      }
      else
      {
         score_mon_start_data.stream_tuple.source_ip_addr.ipv6 = source_addr.ipv6;
         score_mon_start_data.stream_tuple.dest_ip_addr.ipv6 = dest_addr.ipv6;
      }
      score_mon_start_data.stream_tuple.source_port = htons(sport);
      score_mon_start_data.stream_tuple.dest_port = htons(dport);
      score_mon_start_data.stream_tuple.proto = proto;

      rc = score_monitor_start(&score_mon_start_data, profile);
      if (!rc)
      {
         score_callback_ctxt_t ctxt = { 0, score_h };
         rc = process_stream_start(&score_mon_start_data, &ctxt);
      }
      else
      {
         TRACE_LOG(LOG_ERROR,"score monitor stream failed, rc = %d\n", rc);
         goto cleanup_exit;
      }
   }

   if (!rc)
   {
      clock_gettime(CLOCK_MONOTONIC, &start_time);        // Record the start time
      last_report_time = start_time;
      while (1)
      {
          int stop = score_event_loop(score_h, 1000);
          if (stop == -1)
              break;
          stop = timer_functions();
          if (stop)
              break;
      }
   }

cleanup_exit:
   score_mon_cleanup();
   exit(-1);
}

