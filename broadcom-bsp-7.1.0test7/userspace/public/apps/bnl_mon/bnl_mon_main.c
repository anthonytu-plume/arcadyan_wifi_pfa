/*
<:copyright-BRCM:2024:DUAL/GPL:standard

   Copyright (c) 2024 Broadcom 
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
#include <math.h>
#include <inttypes.h>

#include <bcm_bnl_api.h>
#include <bnl_mon.h>


uint16_t dbg_lvl = 2;
uint8_t dcp_type = 0xff;

enum {
OP_MODE_CLI = 1,
OP_MODE_DAEMON,
OP_MODE_MAX
};

enum {
CLI_CMD_PROFILE = 1,
CLI_CMD_STREAM,
CLI_CMD_MAX
};

enum {
PROFILE_CMD_ADD = 1,
PROFILE_CMD_DELETE,
PROFILE_CMD_CONFIG_SET,
PROFILE_CMD_CONFIG_GET,
PROFILE_CMD_STATUS,
PROFILE_CMD_MAX
};

enum {
STREAM_CMD_START = 1,
STREAM_CMD_STOP,
STREAM_CMD_GET_STATS,
STREAM_CMD_GET_STATS_ALL,
STREAM_CMD_MAX
};

char source_ip_addr[NI_MAXHOST] = "";
char dest_ip_addr[NI_MAXHOST] = "";
score_ip_addr_t source_addr;
score_ip_addr_t dest_addr;
uint16_t sport = 0;
uint16_t dport = 0;
uint16_t proto = 0;
uint16_t group_id = 0;
uint8_t orig_bin = 0;
uint8_t reply_bin = 0;
uint8_t use_rtt_bin_id = 0;
uint32_t time_sec = 0;

int direct_api = 0;
int op_mode=OP_MODE_CLI;
int profile_cmd = 0;
int stream_cmd = 0;
int cli_command =0;
int profile_id = 0xFF;
int stream_id=0;
char *progname;
char proc_cmd[128];

uint8_t config_ignore_pureack=0;
uint8_t config_noreply_timeout=0;
uint8_t config_bin=0;

uint16_t ignore_pureack_val=0;
uint16_t noreply_timeout_val=0;
uint16_t bin_id_val=0;
int arg_count=0;

uint32_t bin_limits[BNL_MAX_BIN_LIMITS];

void bnl_mon_cleanup(void)
{
    if (op_mode == OP_MODE_DAEMON)
        bnl_daemon_summary();
}

static void sig_handler(int sig_num)
{
    TRACE_LOG(LOG_NOTICE, "Stop BNL sample application, signal %d\n", sig_num);
    bnl_mon_cleanup();
    exit(0);
}

static int sig_init(void)
{
    struct sigaction sa;
    int rc;

    memset(&sa, 0, sizeof(sa));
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
static int set_addr(char *ip_addr, uint16_t port __attribute__((unused)), score_ip_addr_t *addr)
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
       /* coverity[dont_call] */
       memcpy(addr->ipv4.u8, &addr_in->sin_addr, 4);  // Copy IPv4 address bytes

   } else if (res->ai_family == AF_INET6)
   {
       // IPv6
       addr->family = SCORE_FAMILY_IPV6; // Set the family enum for IPv6

       struct sockaddr_in6 *addr_in6 = (struct sockaddr_in6 *)res->ai_addr;
       /* coverity[dont_call] */
       memcpy(addr->ipv6.u8, &addr_in6->sin6_addr, 16);  // Copy IPv6 address bytes
   }

    freeaddrinfo(res);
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



static void usage(FILE *f)
{
    fprintf(f, "\nBNL sample application Usage:\n\n");

    if (op_mode == OP_MODE_CLI) {
        fprintf(f, "CLI Mode: \n");
        fprintf(f, "\t%s profile --add \n", progname);
        fprintf(f, "\t%s profile --delete <profile id> \n", progname);
        fprintf(f, "\t%s profile --status <profile id> \n", progname);
        fprintf(f, "\t%s profile --update <profile id> [--ignore_pureack_for_rtt <0 or 1>]"
                "\n\t\t[--noreply_timeout_ms <val>] [--bincfg <id> \"limit1 limit2 ... limit7\"]\n", progname);
        fprintf(f, "\n");

        fprintf(f, "\t%s stream --start --p_id <profile id> --s_ip <source IP address> --sport <source IP port>"
                "\n\t\t--d_ip=<dest IP address> --dport=<dest IP port> --proto=<proto>"
                "\n\t\t[--orig_bin <bin id>] [--reply_bin <bin id>] [--group_id <group id>] \n", progname);
        fprintf(f, "\t%s stream --stop --p_id <profile id> --stream_id <stream id>\n", progname);
        fprintf(f, "\t%s stream --stats --p_id <profile id> --stream_id <stream id> \n", progname);
        fprintf(f, "\t%s stream --stats_all --p_id <profile id> \n", progname);
    } else { 

        fprintf(f, "Deamon Mode: \n");

        fprintf(f, "\t%s  [--print_ctrl_events] [--raw_data_enable] [--raw_print_limit <limit/sec>]"
                "\n\t\t [--stream_report <intvl in seconds> [--run_time <seconds>\n", progname);

        fprintf(f, "\n legend:\n");
        fprintf(f, "\t print_ctrl_events : prints start/stop events of streams \n");
        fprintf(f, "\t raw_data_enable   : prints raw data records for streams \n");
        fprintf(f, "\t raw_print_limit   : rate limits raw record prints \n");
        fprintf(f, "\t stream_report     :  prints reports of active streams every interval seconds \n");
        fprintf(f, "\t run_time          :  Test run time otional, can be terminated by Ctrl+C at any time.\n\n");
    }
}

static struct option stream_long_options[] =
{
    {"start", no_argument, 0,  'S' },
    {"stop", no_argument, 0,  'E' },
    {"stats", no_argument, 0,  'T' },
    {"stats_all", no_argument, 0,  'A' },
    {"p_id", required_argument, 0,  'I'},
    {"stream_id", required_argument, 0,  'r'},
    {"s_ip", required_argument, 0, 's' },
    {"d_ip", required_argument, 0, 'd' },
    {"sport", required_argument, 0, 'p' },
    {"dport", required_argument, 0, 'P' },
    {"proto", required_argument, 0, 'o' },
    {"orig_bin", required_argument, 0, 'b' },
    {"reply_bin", required_argument, 0, 'B' },
    {"group_id", required_argument, 0, 'g' },
    {"time", required_argument, 0, 't' },
    {"intvl", required_argument, 0, 'i' },
    {0, 0, 0, 0 }
};

static struct option profile_long_options[] =
{
    {"add", no_argument, 0,  'a' },
    {"delete", required_argument, 0, 'd'},
    {"update", required_argument, 0,  'u' },
    {"status", required_argument, 0,  's' },
    {"bincfg", required_argument, 0, 'b' },
    {"ignore_pureack_for_rtt", required_argument, 0, 'p' },
    {"noreply_timeout", required_argument, 0, 't' },
    {0, 0, 0, 0 }
};

static struct option daemon_long_options[] =
{
    {"print_ctrl_events", no_argument, 0, 'c' },
    {"raw_data_enable", no_argument, 0, 'r' },
    {"raw_print_limit", required_argument, 0, 'l' },
    {"stream_report", required_argument, 0, 's' },
    {"run_time", required_argument, 0, 't' },
    {"dbg_lvl", required_argument, 0, 'D' },
    {0, 0, 0, 0 }
};

static void parse_array(const char *input, uint32_t *val_arr, int *count, int max_args)
{
    char *token;
    char *endptr;
    char *saveptr=NULL;

    *count = 0;
    token = strtok_r((char *)input, " ", &saveptr); /* Split input by spaces */
    while (token != NULL && *count < max_args)
    {
        endptr = '\0';
        val_arr[*count] = (int)strtol(token, &endptr, 10);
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
        fprintf(stderr, "parse_array: too many values: Maximum allowed is %d\n", max_args);
        //*count = 0;
    }
}

void parse_profile_args(int argc, char **argv)
{
   int long_index = 0, opt;

    if( argc < 1) {
        goto error_exit;
    }

    while ((opt = getopt_long_only(argc, argv, "", profile_long_options, &long_index)) != -1)
    {
        switch (opt) {
            case 'a':
                profile_cmd = PROFILE_CMD_ADD;
                break;
            case 'd':
                profile_cmd = PROFILE_CMD_DELETE;
                profile_id = atoi(optarg);
                break;
            case 's':
                profile_cmd = PROFILE_CMD_STATUS;
                profile_id = atoi(optarg);
                break;
            case 'u':
                profile_cmd = PROFILE_CMD_CONFIG_SET;
                profile_id = atoi(optarg);
                break;
            case 'p':
                config_ignore_pureack =1;
                ignore_pureack_val = atoi(optarg);
                break;
            case 't':
                config_noreply_timeout = 1;
                noreply_timeout_val = atoi(optarg);
                break;
            case 'b':
                config_bin=1;
                bin_id_val = atoi(optarg);
                if (bin_id_val >= BNL_MAX_BIN_CFGS) {
                    fprintf(stderr, "Invalid bin_id value %u. Valid range is 0-%u\n", 
                            bin_id_val, BNL_MAX_BIN_CFGS - 1);
                    goto error_exit;
                }
                arg_count = 0;
                parse_array(argv[optind], bin_limits, &arg_count, BNL_MAX_BIN_LIMITS);
                if(arg_count != BNL_MAX_BIN_LIMITS) {
                    fprintf(stderr, "nargs =%d need to specify bin_id and %d bin_limits\n", arg_count, BNL_MAX_BIN_LIMITS);
                    goto error_exit;
                }
                optind++;
                break;
            default:
                goto error_exit;
        }
    }
    return;
error_exit:
    usage(stderr);
    exit(1);
}

void parse_stream_args(int argc, char *argv[])
{
   int long_index = 0, opt;

    if( argc < 1) {
        goto error_exit;
    }

    while ((opt = getopt_long_only(argc, argv, "", stream_long_options, &long_index)) != -1)
    {
        switch (opt) {
            case 's':
                /* coverity[dont_call] */
                strncpy(source_ip_addr, optarg, NI_MAXHOST-1);
                break;
            case 'p':
                sport = atoi(optarg);
                break;
            case 'd':
                /* coverity[dont_call] */
                strncpy(dest_ip_addr, optarg, NI_MAXHOST-1);
                break;
            case 'P':
                dport = atoi(optarg);
                break;
            case 'o':
                proto = atoi(optarg);
                break;
            case 't':
                time_sec = atoi(optarg);
                break;
            case 'b':
                orig_bin = atoi(optarg);
                if (orig_bin >= BNL_MAX_BIN_CFGS) {
                    fprintf(stderr, "Invalid orig_bin value %u. Valid range is 0-%u\n", 
                            orig_bin, BNL_MAX_BIN_CFGS - 1);
                    goto error_exit;
                }
                use_rtt_bin_id = 1;
                break;
            case 'B':
                reply_bin = atoi(optarg);
                if (reply_bin >= BNL_MAX_BIN_CFGS) {
                    fprintf(stderr, "Invalid reply_bin value %u. Valid range is 0-%u\n", 
                            reply_bin, BNL_MAX_BIN_CFGS - 1);
                    goto error_exit;
                }
                use_rtt_bin_id = 1;
                break;
            case 'g':
                group_id = atoi(optarg);
                break;
            case 'S':
                stream_cmd = STREAM_CMD_START;
                break;
            case 'E':
                stream_cmd = STREAM_CMD_STOP;
                break;
            case 'T':
                stream_cmd = STREAM_CMD_GET_STATS;
                break;
            case 'A':
                stream_cmd = STREAM_CMD_GET_STATS_ALL;
                break;
            case 'I':
                profile_id = atoi(optarg);
                break;
            case 'r':
                stream_id = atoi(optarg);
                break;
            default:
                goto error_exit;
        }
    }

    if (profile_id == 0xff)
    {
        fprintf(stderr, "Must specify profile_id\n\n");
        goto error_exit;
    }

    if ((strlen(source_ip_addr)) || (strlen(dest_ip_addr)) ||
            (sport) || (dport) || (proto))
    {
        direct_api = 1;
    }

    if (stream_cmd == STREAM_CMD_START) {

        if ((!strlen(source_ip_addr)) && direct_api)
        {
            fprintf(stderr, "Must set source IP address to start stream monitor\n");
            goto error_exit;
        }
        if ((!sport) && direct_api)
        {
            fprintf(stderr, "Must set source port to start stream monitor\n");
            goto error_exit;
        }
        if ((!strlen(dest_ip_addr)) && direct_api)
        {
            fprintf(stderr, "Must set dest IP address to start stream monitor\n");
            goto error_exit;
        }
        if ((!dport) && direct_api)
        {
            fprintf(stderr, "Must set dest port to start stream monitor\n");
            goto error_exit;
        }
        if ((!proto) && direct_api)
        {
            fprintf(stderr, "Must specify proto to start stream monitor");
            goto error_exit;
        }

        if ((direct_api) && (set_addr(source_ip_addr, sport, &source_addr)))
            goto error_exit;

        if ((direct_api) && (set_addr(dest_ip_addr, dport, &dest_addr)))
            goto error_exit;
    }
    return;
error_exit:
    usage(stderr);
    exit(1);
}

struct bnl_daemon_args d_args;

void parse_daemon_args(int argc, char *argv[])
{
   int long_index = 0, opt;

    if( argc < 2) {
        goto error_exit;
    }

    while ((opt = getopt_long_only(argc, argv, "", daemon_long_options, &long_index)) != -1)
    {
        switch (opt) {
            case 'c':
                d_args.ctrl_events_print = 1;
                break;
            case 'r':
                d_args.raw_data_enable = 1;
                break;
            case 'l':
                d_args.raw_data_print_rl = atoi(optarg);
                break;
            case 's':
                d_args.stream_stats_print = 1;
                d_args.stream_stats_intvl = atoi(optarg);
                break;
            case 't':
                d_args.run_time = atoi(optarg);
                break;
            case 'D':
                dbg_lvl = atoi(optarg);
                break;
            default:
                goto error_exit;
        }
    }

    return;
error_exit:
    usage(stderr);
    exit(1);
}

void parse_args(int argc, char **argv)
{
    char *subsys = argv[1];

    if (argc < 2)
        goto exit;

    if (strcmp(subsys, "profile") == 0) {
        cli_command = CLI_CMD_PROFILE;
        parse_profile_args(argc-1, argv+1);
    } else if (strcmp(subsys, "stream") == 0) {
        cli_command = CLI_CMD_STREAM;
        parse_stream_args(argc-1, argv+1);
    } else {
        goto exit;
    }
    return;
exit:
    usage(stderr);
    exit(1);
}

#if 0
static void print_bnl_record(void  *record)
{
    return;
}
#endif

int profile_cmd_handler(void)
{
    bnlctl_profile_cfg_t profile_cfg;
    int i, rc = 0;

    memset(&profile_cfg, 0, sizeof(profile_cfg));

    if (profile_cmd == PROFILE_CMD_STATUS) {
        snprintf(proc_cmd, sizeof(proc_cmd), "cat /proc/bnl/profile_%u/status", profile_id);
        if (system(proc_cmd) == -1 )
            TRACE_LOG(LOG_ERROR, "Failed to system call cmd: %s", proc_cmd);
    } else if (profile_cmd == PROFILE_CMD_CONFIG_SET) {

        profile_cfg.profile_id = profile_id;
        if(config_ignore_pureack) {
            profile_cfg.config_ignore_pure_ack_for_rtt = 1;
            profile_cfg.ignore_pure_ack_for_rtt_val = ignore_pureack_val;
        } 

        if(config_noreply_timeout) {
            profile_cfg.config_noreply_timeout = 1;
            profile_cfg.noreply_timeout_val = noreply_timeout_val;
        } 

        if (config_bin) {
            profile_cfg.config_bin = 1;
            profile_cfg.bin_id =  bin_id_val;
            for(i=0; i<BNL_MAX_BIN_LIMITS; i++)
                profile_cfg.bin_limits[i] =  bin_limits[i];
        }

        rc = bcm_bnl_profile_config_set(&profile_cfg);

        if (rc == 0)
        {
            TRACE_LOG(LOG_ALERT, " BNL profile updated successfully, profile_id = %d\n", profile_id);
        }
        else
        {
            TRACE_LOG(LOG_ERROR, "BNL profile update failed: %s (rc = %d) profile_id =%d \n", score_strerror(rc), rc, profile_id);
        }
        return 0;
    } else if (profile_cmd == PROFILE_CMD_ADD) {

        profile_cfg.profile_id = 0xFF;

        rc = bcm_bnl_profile_add(&profile_cfg);

        if (rc == 0)
        {
            TRACE_LOG(LOG_ALERT, " BNL profile created successfully, profile_id = %d\n",
                    profile_cfg.profile_id);
        }
        else
        {
            TRACE_LOG(LOG_ERROR, "BNL profile add failed: %s (rc = %d) profile_id =%d \n", score_strerror(rc), rc, profile_id);
        }

    } else if (profile_cmd == PROFILE_CMD_DELETE) {
        profile_cfg.profile_id = profile_id;
        rc = bcm_bnl_profile_delete(&profile_cfg);
        if (rc == 0)
        {
            TRACE_LOG(LOG_ALERT, " BNL profile deleted successfully, profile_id = %d\n", profile_id);
        }
        else
        {
            TRACE_LOG(LOG_ERROR, "BNL profile deletion failed: %s (rc = %d) profile_id =%d \n", score_strerror(rc), rc, profile_id);
        }
    } else {
        TRACE_LOG(LOG_ERROR, "BNL unknown profile_cmd = %d\n", profile_cmd);
        rc = -1;
    }
    return rc;
}

int stream_cmd_handler(void)
{
    bnlctl_profile_t bnl_obj;
    int rc = 0;
    memset(&bnl_obj, 0, sizeof(bnl_obj));

    if (stream_cmd == STREAM_CMD_START)
    {
        bnlctl_stream_start_cfg_t start_cfg;
        memset(&start_cfg, 0, sizeof(start_cfg));

        bnl_obj.profile_id = profile_id;

        start_cfg.tuple.family = source_addr.family;
        start_cfg.tuple.source_ip_addr.ipv4 = source_addr.ipv4;
        start_cfg.tuple.dest_ip_addr.ipv4 = dest_addr.ipv4;
        start_cfg.tuple.source_port = htons(sport);
        start_cfg.tuple.dest_port = htons(dport);
        start_cfg.tuple.proto = proto;
        start_cfg.profile_id = profile_id;
        start_cfg.bnl_cfg.app_group_id = group_id;
        if(use_rtt_bin_id) {
            start_cfg.bnl_cfg.rtt_orig_bincfg_id = orig_bin;
            start_cfg.bnl_cfg.rtt_reply_bincfg_id = reply_bin;
            start_cfg.bnl_cfg.use_bincfg_ids = 1;
        }

        rc = bcm_bnl_stream_monitor_start(&bnl_obj, &start_cfg);

        if (!rc)
        {
            TRACE_LOG(LOG_ALERT,"start monitor stream successful stream_id=%u\n", start_cfg.stream_id);
        }
        else
        {
            TRACE_LOG(LOG_ERROR,"monitor stream failed: %s (rc = %d)\n", score_strerror(rc), rc);
        }
    } else if (stream_cmd == STREAM_CMD_STOP) {
        bnlctl_stream_stop_cfg_t stop_cfg;
        bnl_obj.profile_id = profile_id;

        memset(&stop_cfg, 0, sizeof(stop_cfg));

        if (stream_id)
        {
            stop_cfg.stream_id = stream_id;
            stop_cfg.profile_id = profile_id;
            rc = bcm_bnl_stream_monitor_stop(&bnl_obj, &stop_cfg);
            if (!rc)
            {
                TRACE_LOG(LOG_ALERT,"stop monitor stream successful stream_id=%u\n", stop_cfg.stream_id);
            }
            else
            {
                TRACE_LOG(LOG_ERROR,"stop monitor stream failed: %s (rc = %d)\n", score_strerror(rc), rc);
            }
        }
    } else if (stream_cmd == STREAM_CMD_GET_STATS) {
#if 0
        bnlctl_stream_stats_t stats;
        bnl_obj.profile_id = profile_id;

        memset(&stats, 0, sizeof(stats));
        stats.stream_id = stream_id;
        rc = bcm_bnl_stream_stats_get(&bnl_obj, &stats);
        if (!rc)
        {
            TRACE_LOG(LOG_DEBUG,"stream stats successful stream_id=%u\n", stream_id);
            bnl_print_stream_stats(NULL, &stats);
        }
        else
        {
            TRACE_LOG(LOG_ERROR,"stream stats failed: %s (rc = %d) stream_id=%u profile_id=%u\n", score_strerror(rc), rc, stream_id, profile_id);
        }
#else
        bnl_obj.profile_id = profile_id;
        rc = bcm_bnl_stream_dump(&bnl_obj, stream_id);
        if (rc)
        {
            TRACE_LOG(LOG_ERROR,"stream stats failed: %s (rc = %d) stream_id=%u profile_id=%u\n", score_strerror(rc), rc, stream_id, profile_id);
        }
#endif

    } else if (stream_cmd == STREAM_CMD_GET_STATS_ALL) {
        bnl_obj.profile_id = profile_id;
        bcm_bnl_stream_table_dump(&bnl_obj);
    } else {
        TRACE_LOG(LOG_ERROR,"unknown command = %d\n", stream_cmd);
        rc = -1;
    }

    return rc;
}

int main(int argc, char *argv[])
{
    int rc = 0;
    bnlctl_profile_t bnl_obj;
    bnlctl_profile_cfg_t profile_cfg;

    progname = argv[0];

    memset(&d_args, 0, sizeof(d_args));
    memset(&bnl_obj, 0, sizeof(bnl_obj));
    memset(&profile_cfg, 0, sizeof(profile_cfg));


    sig_init();

    if(strcmp(progname, "bnlmond") == 0) 
    {
        op_mode = OP_MODE_DAEMON;
    }

        /* perform actions */
    if (op_mode == OP_MODE_CLI) {

        parse_args(argc, argv);

        if (cli_command == CLI_CMD_PROFILE) {
            profile_cmd_handler();
        } else if(cli_command == CLI_CMD_STREAM) { 
            stream_cmd_handler();
        } 

    } else if (op_mode == OP_MODE_DAEMON) {
        /* Line-buffered even into a file or pipe, so a log can be followed
         * while the daemon runs. */
        setvbuf(stdout, NULL, _IOLBF, 0);
        parse_daemon_args(argc, argv);
        printf("BNL sample app Daemon mode start \n");
        bnl_daemon_handler(&d_args);
        bnl_daemon_summary();
    } else {

        TRACE_LOG(LOG_ERROR,"unknown operation = %d\n", op_mode);
         usage(stderr);
    }

    return rc;
}
