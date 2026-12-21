#include <sys/epoll.h>

#include "bnl_mon.h"
#include <bcm_bnl_api.h>

#define MAX_BNL_EVENTS 2
#define BNL_CTRL_BUDGET 64
#define BNL_DATA_BUDGET 64

bnlctl_profile_t bnl_obj_g;
bnlctl_stream_start_msg_t stream_db[MAX_SCORE_MON_STREAMS];

struct timespec start_time, last_stream_report_time;
struct timespec start_time, last_raw_data_report_time;
uint32_t runtime_sec = 0;
uint32_t print_rl = 0;
uint32_t period_raw_data_reports_cnt = 0;

uint32_t stream_stats_intvl_sec = 1;
uint32_t raw_data_rate_intvl_sec = 1;
uint8_t stream_stats_print_en = 0;

/* Everything released back to each ring, printed or not. */
static uint64_t ctrl_msgs_total;
static uint64_t raw_records_total;

void bnl_daemon_summary(void)
{
    printf("bnl_mon: daemon summary: profile_id=%u ctrl_msgs=%" PRIu64
           " raw_records=%" PRIu64 "\n",
           bnl_obj_g.profile_id, ctrl_msgs_total, raw_records_total);
    fflush(stdout);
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


static inline void  bnl_print_stream_stats(bnlctl_stream_start_msg_t *cfg, bnlctl_stream_stats_t *stats, uint8_t print_hdr)
{
    double rtt_avg=0, rtt_sd=0;
    bnl_stream_rtt_stats_t *rtt_s;
    FILE *f=stdout;

    if(print_hdr)
        fprintf(f, "%-10s %-8s %-8s %8s %8s %8s %10s %s\n\n", 
                "DIRECTION", "MIN_RTT", "MAX_RTT", "AVG_RTT", "SD_RTT", "COUNT", "TIMEOUT_CNT", "NOSLOT_CNT");
	//fprintf(f, "stream_id=%u profile_id=%u ", stats->stream_id, stats->profile_id);
    if(cfg)
        _print_tuple(&cfg->orig_tuple);
    fprintf(f, "\n");

    rtt_s = &stats->rtt_orig;

    rtt_avg = bnl_calc_avg(rtt_s->sum, rtt_s->count);
    rtt_sd = bnl_calc_stddev(rtt_s->sum, rtt_s->square_sum, rtt_s->count);
     fprintf(f, "%-10s %-8u %-8u %-8u %-8u %-8u %-8u %-8u ",
            "Orig", rtt_s->min, rtt_s->max, (unsigned int)(rtt_avg + 0.5), (unsigned int)(rtt_sd + 0.5), rtt_s->count,
            rtt_s->timeout_cnt, rtt_s->no_slot_cnt);
    fprintf(f, "\n");

	/* dump other direction */
    rtt_s = &stats->rtt_reply;
    rtt_avg = bnl_calc_avg(rtt_s->sum, rtt_s->count);
    rtt_sd = bnl_calc_stddev(rtt_s->sum, rtt_s->square_sum, rtt_s->count);
     fprintf(f, "%-10s %-8u %-8u %-8u %-8u %-8u %-8u %-8u ",
            "Reply", rtt_s->min, rtt_s->max, (unsigned int)(rtt_avg + 0.5), (unsigned int)(rtt_sd + 0.5), rtt_s->count,
            rtt_s->timeout_cnt, rtt_s->no_slot_cnt);
    fprintf(f, "\n");
	fprintf(f, "\n");
}

void print_bnl_stats(bnlctl_profile_t *bnl_obj)
{
    uint8_t print_hdr = 1;
    int idx;
    int rc;
    bnlctl_stream_stats_t stats;

    for (idx=0; idx < MAX_SCORE_MON_STREAMS; idx++)
    {
        if(stream_db[idx].stream_id != STREAM_ID_INVALID) {

            memset(&stats, 0, sizeof(stats));
            stats.stream_id = stream_db[idx].stream_id;

            rc = bcm_bnl_stream_stats_get(bnl_obj, &stats);
            if (!rc)
            {
                TRACE_LOG(LOG_DEBUG,"stream stats successful stream_id=%u\n", stats.stream_id);
                bnl_print_stream_stats(&stream_db[idx], &stats, print_hdr);
                print_hdr = 0;
            }
            else
            {
                TRACE_LOG(LOG_ERROR,"stream stats failed: %s (rc = %d) stream_id=%u profile_id=%u\n", score_strerror(rc), rc, stats.stream_id, bnl_obj->profile_id);
            }
        }
    }
}

static int timer_functions(void)
{
   struct timespec now;
   double elapsed_total_sec, elapsed_stream_report_sec, elapsed_raw_data_report_sec;

   // Check elapsed time
   clock_gettime(CLOCK_MONOTONIC, &now);
   elapsed_total_sec = (now.tv_sec - start_time.tv_sec) + (now.tv_nsec - start_time.tv_nsec) / 1e9;
   elapsed_stream_report_sec = (now.tv_sec - last_stream_report_time.tv_sec) + (now.tv_nsec - last_stream_report_time.tv_nsec) / 1e9;
   elapsed_raw_data_report_sec = (now.tv_sec - last_raw_data_report_time.tv_sec) + (now.tv_nsec - last_raw_data_report_time.tv_nsec) / 1e9;

   if (stream_stats_print_en && (elapsed_stream_report_sec >= stream_stats_intvl_sec))
   {
      last_stream_report_time = now;
      print_bnl_stats(&bnl_obj_g);
   }

   if ((elapsed_raw_data_report_sec >= raw_data_rate_intvl_sec))
   {
      period_raw_data_reports_cnt = 0;
      last_raw_data_report_time = now;
   }

   if (runtime_sec)
   {
      if (elapsed_total_sec >= runtime_sec)
      {
         TRACE_LOG(LOG_NOTICE,"Exiting loop after %d seconds\n", runtime_sec);
         return 1;
      }
   }

   return 0;
}

static int process_stream_start(const bnlctl_stream_start_msg_t *start_msg)
{
   if (start_msg->stream_id >= MAX_SCORE_MON_STREAMS)
   {
      TRACE_LOG(LOG_ERROR, "Stream start notification: invalid stream id: %d\n", start_msg->stream_id);
      return -1;
   }

   stream_db[start_msg->stream_id] = *start_msg;
   TRACE_LOG(LOG_NOTICE, "stream started, stream_id: %d, profile_id: %d\n",
          start_msg->stream_id, start_msg->profile_id);
   _print_tuple(&stream_db[start_msg->stream_id].orig_tuple);
   return 0;
}

static void process_stream_stop(const bnlctl_stream_stop_msg_t *stop_msg)
{
   if (stop_msg->stream_id >= MAX_SCORE_MON_STREAMS)
   {
      TRACE_LOG(LOG_ERROR, "Stream stop notification: invalid stream id: %d\n", stop_msg->stream_id);
      return;
   }
   memset(&stream_db[stop_msg->stream_id], 0, sizeof(bnlctl_stream_start_msg_t));
   TRACE_LOG(LOG_NOTICE, "stream stopped, stream_id: %d, profile_id: %d\n",
          stop_msg->stream_id, stop_msg->profile_id);
}

/* Returns 1 once the ring is empty, 0 after a batch of up to bound (0: all). */
static int process_bnl_ctrl_msg(bnlctl_profile_t *bnl_obj, uint32_t bound)
{
   uint16_t n = bcm_bnl_ctrl_msg_avail(bnl_obj);
   uint16_t i;

   if (!n)
      return 1;

   if (bound && n > bound)
      n = bound;

   for (i = 0; i < n; i++)
   {
      const bnlctl_ctrl_msg_t *msg = bcm_bnl_ctrl_msg_peek(bnl_obj, i);

      switch (msg->msg_type)
      {
         case BNL_MONITOR_START_NOTIF:
         {
             process_stream_start(&msg->start);
             break;
         }
         case BNL_MONITOR_STOP_NOTIF:
         {
             process_stream_stop(&msg->stop);
             break;
         }
         default:
             printf("unknown message type =%u:\n", msg->msg_type);
      }
   }

   if (bcm_bnl_ctrl_msg_release(bnl_obj, n) == 0)
      ctrl_msgs_total += n;

   return 0;
}

static void _print_data_entry(const score_bnl_data_t *ent)
{
    score_stream_key_t key;
    key.val =0;

    /*TODO cuurently strem_db is maintained based on id , bettr to use idx, and validate incarn
     *  to reduce memory usage 
     *  */
    key.idx = ent->score_stream_idx;
    key.incarn = ent->score_stream_incarn;
    if (stream_db[key.id].stream_id == STREAM_ID_INVALID) {
        TRACE_LOG(LOG_DEBUG,"stream data out of sync id=%u \n", key.id);
        return;
    }

    printf("stream_id:%u (idx:%u incarn=%u) direction=%u timestamp=%"PRIu64"\n",  stream_db[key.id].stream_id, ent->score_stream_idx, ent->score_stream_incarn,
    ent->score_stream_dir, ent->timestamp);

    if(ent->protocol_is_tcp) {
        printf("\tTCP seq=%u ack=%u tsval=%u tsecr=%u pure_ack=%u\n", ent->tcp_seq, ent->tcp_ack,
                ent->tcp_tsval, ent->tcp_tsecr, ent->tcp_pure_ack);
    } else {
        printf("\tUDP QUIC spinbit =%u \n", ent->udp_spin_bit);
    }
}

/* Returns 1 once the ring is empty, 0 after a batch of up to bound (0: all). */
static int process_bnl_raw_data(bnlctl_profile_t *bnl_obj, uint32_t bound)
{
   uint16_t n = bcm_bnl_raw_data_avail(bnl_obj);
   uint16_t i;

   if (!n)
      return 1;

   if (bound && n > bound)
      n = bound;

   for (i = 0; i < n; i++)
   {
      if (!print_rl || (period_raw_data_reports_cnt < print_rl))
      {
         _print_data_entry(bcm_bnl_raw_data_peek(bnl_obj, i));
         period_raw_data_reports_cnt++;
      }
   }

   if (bcm_bnl_raw_data_release(bnl_obj, n) == 0)
      raw_records_total += n;

   return 0;
}

int read_rc;

static void process_bnl_events(bnlctl_profile_t *bnl_obj)
{
    struct epoll_event epoll_events[MAX_BNL_EVENTS];
    int done;
    int e;
    uint64_t counter;

    clock_gettime(CLOCK_MONOTONIC, &start_time);        // Record the start time
    last_stream_report_time = start_time;
    last_raw_data_report_time = start_time;

    printf("BNL sample event loop Starting Profile_id = %u\n", bnl_obj->profile_id);
    while (1)
    {
        int ready_fds = epoll_wait(bnl_obj->epoll_fd, epoll_events, MAX_BNL_EVENTS, 1000);
        if (ready_fds == -1)
            break;

        //printf("epoll wakeup \n");

        for (e = 0; e < ready_fds; e++)
        {
            if (epoll_events[e].events & EPOLLIN)
            {
                done = 0;

                /*we dont care about return value*/
                read_rc = read(epoll_events[e].data.fd, &counter, sizeof(counter));

                while (!done)
                {
                    if (epoll_events[e].data.fd == bnl_obj->ctrl_event_fd)
                        done = process_bnl_ctrl_msg(bnl_obj, BNL_CTRL_BUDGET);
                    else if (epoll_events[e].data.fd == bnl_obj->raw_data_event_fd)
                        done = process_bnl_raw_data(bnl_obj, BNL_DATA_BUDGET);
                    else { 
                        printf("%s: Unknown fd \n", __FUNCTION__);
                    }

                    if (timer_functions())
                        return;
                }
            }
        }

        if (timer_functions())
            return;
    }
}


static int bnl_mon_db_init(void)
{
   int i;

   memset(stream_db, 0, MAX_SCORE_MON_STREAMS*sizeof(bnlctl_stream_start_msg_t));

   for (i = 0; i < MAX_SCORE_MON_STREAMS; i++)
   {
      stream_db[i].stream_id = STREAM_ID_INVALID;
   }

   return 0;
}

int bnl_daemon_handler(struct bnl_daemon_args *d_args)
{
    int ret = 0;
    bnlctl_profile_t *bnl_obj = &bnl_obj_g;
    bnlctl_profile_cfg_t cfg;

    memset(&cfg, 0, sizeof(cfg));
    memset(bnl_obj, 0, sizeof(bnlctl_profile_t));
    /* setup DB to maintian stream info in application */
    bnl_mon_db_init();
    /* create and initialize a BNL profile */
    cfg.profile_id = 0xFF;
    cfg.ctrl_queue_enable =1;
    if(d_args->raw_data_enable)
        cfg.raw_data_queue_enable =1;
    
    ret = bcm_bnl_init(bnl_obj, &cfg);
    if(ret) {
        goto clean_exit;
    }

    print_rl=d_args->raw_data_print_rl;

    stream_stats_print_en = d_args->stream_stats_print;
    stream_stats_intvl_sec = d_args->stream_stats_intvl;
    runtime_sec = d_args->run_time;

    process_bnl_events(bnl_obj);

    return ret;
clean_exit:
    return ret;
}
