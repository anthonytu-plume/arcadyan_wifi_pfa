/***********************************************************************
 *
 * Copyright (c) 2024  Broadcom Corporation
 * All Rights Reserved
 *
 * <:label-BRCM:2024:DUAL/GPL:standard
 *
 * Unless you and Broadcom execute a separate written software license
 * agreement governing use of this software, this software is licensed
 * to you under the terms of the GNU General Public License version 2
 * (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
 * with the following added to such license:
 *
 *    As a special exception, the copyright holders of this software give
 *    you permission to link this software with independent modules, and
 *    to copy and distribute the resulting executable under terms of your
 *    choice, provided that you also meet, for each linked independent
 *    module, the terms and conditions of the license of that module.
 *    An independent module is a module which is not derived from this
 *    software.  The special exception does not apply to any modifications
 *    of the software.
 *
 * Not withstanding the above, under no circumstances may you combine
 * this software in any way with any other Broadcom software provided
 * under a license other than the GPL, without Broadcom's express prior
 * written consent.
 *
 * :>
 *
 ************************************************************************/

#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/epoll.h>
#include <sys/eventfd.h>
#include <sys/mman.h>
#include <ctype.h>
#include <net/if.h>
#include <arpa/inet.h>

#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <errno.h>
//#include "os_defs.h"

#include "bcm_bnl_api.h"

#define bnl_pr_error(fmt, arg...) printf("ERROR[%s.%u]: " fmt, __FUNCTION__, __LINE__, ##arg)

//#define CC_BNL_API_DEBUG
#if defined(CC_BNL_API_DEBUG)
#define bnl_pr_debug(fmt, arg...) printf("%s.%u: " fmt "\n", __FUNCTION__, __LINE__, ##arg)
#else
#define bnl_pr_debug(fmt, arg...)
#endif


double bnl_calc_stddev(double sum __attribute__((unused)), double sum_squares __attribute__((unused)), int count __attribute__((unused)))
{
    double sd = 0;
    double variance;
    double mean;

    if(count > 1) {
        mean = sum /count;
        variance = (sum_squares/count) - (mean * mean);
        if (variance > 0)
            sd = sqrt(variance);
    }
    return sd;
}

double bnl_calc_avg(double sum, int count)
{
    if (count <= 0)
        return 0;

    return sum / count;
}

static inline int __bnl_ioctl_cmd(int fd, bnl_ioctl_t ioctl_cmd,  void *arg_p)
{
    int ret;

    ret = ioctl(fd, ioctl_cmd, (void *)arg_p);
    if(ret)
    {
        ret = -errno;
        bnl_pr_debug("error = %d \n", ret);
    }

    return ret;
}

static inline int bnl_ioctl_cmd(bnl_ioctl_t ioctl_cmd,  void *arg_p)
{
    int ret;
    int fd;

    fd = open(BNL_DRV_DEV_NAME, O_RDWR);
    if(fd < 0)
    {
        bnl_pr_error("%s: %s\n", BNL_DRV_DEV_NAME, strerror(errno));
        return -EINVAL;
    }

    ret = __bnl_ioctl_cmd(fd, ioctl_cmd, (void *)arg_p);

    close(fd);

    return ret;
}

static int bcm_bnl_open(int *fd_p)
{
    int fd;
    /* state full open, allocates file->private_data
     *  will be used for clean up on close */ 
    fd = open(BNL_DRV_DEV_NAME, O_RDWR);
    if(fd < 0)
    {
        bnl_pr_error("%s: %s\n", BNL_DRV_DEV_NAME, strerror(errno));
        return -EINVAL;
    }

    *fd_p = fd;
    return 0;
}

static int bcm_bnl_close(int fd)
{
    close(fd);
    return 0;
}

int __setupEpoll(int epoll_fd, int fd)
{
    struct epoll_event event = {}; 
    event.data.u64 = (uintptr_t)fd;
    //event.events = EPOLLIN | EPOLLOUT | EPOLLET;
    event.events = EPOLLIN;
    if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, fd, &event) == -1) 
    {
        bnl_pr_error("EPOLL_CTL_ADD failure %s\n", strerror(errno));
        return -EINVAL;
    }   
    return 0;
}

/* Maps the ring and checks that its entries can hold entry_size bytes, which
 * catches a library and a driver built from different headers. */
static int __bnl_attach_ring(int obj_fd, unsigned long pgoff_base, uint32_t entry_size,
                             bcm_shmring_user_t *ring)
{
    int ret;

    ret = bcm_shmring_user_attach(ring, obj_fd, pgoff_base, 0, 0);
    if (ret)
    {
        bnl_pr_error("ring at pgoff 0x%lx not attached: %s\n", pgoff_base, strerror(-ret));
        return ret;
    }

    if (bcm_shmring_user_entry_size(ring) < entry_size)
    {
        bnl_pr_error("ring entries are %u bytes, need %u\n",
                     bcm_shmring_user_entry_size(ring), entry_size);
        bcm_shmring_user_detach(ring);
        return -EPROTO;
    }

    bnl_pr_debug("BNL API: ring at pgoff 0x%lx, entry_size %u depth %u\n", pgoff_base,
                 bcm_shmring_user_entry_size(ring), bcm_shmring_user_depth(ring));
    return 0;
}

static int __bnl_ring_attached(const bcm_shmring_user_t *ring)
{
    return ring->ctrl_map != NULL;
}

int __bnl_setup_epoll(bnlctl_profile_t *bnl_obj)
{
    int epoll_fd;
    epoll_fd = epoll_create1(0);
    if (epoll_fd < 0)
    {
        bnl_pr_error("Failed to create epoll event handler instance\n");
        return -EINVAL;
    }

    bnl_obj->epoll_fd = epoll_fd;
    return 0;
}

int __bnl_setup_queue(bnlctl_profile_t *bnl_obj, uint8_t q_type, unsigned long pgoff_base,
                      uint32_t entry_size, bcm_shmring_user_t *ring)
{
    bnlctl_queue_cfg_t queue_cfg;
    int event_fd;
    int ret = 0;

    //event_fd = eventfd(0,0);
    event_fd = eventfd(0,EFD_NONBLOCK);
    if (event_fd < 0) {
        bnl_pr_error("BNL eventfd creation failed errno=%d\n", errno);
        //perror( "eventfd creation failed");
        goto error_exit;
    }

    /*pass eventfd to driver to attach it to queue */
    queue_cfg.event_fd = event_fd;
    queue_cfg.queue_type = q_type;

    ret = __bnl_ioctl_cmd(bnl_obj->cmd_fd, BNL_IOCTL_PROFILE_QUEUE_SETUP, &queue_cfg);
    if(ret) {
        bnl_pr_error(" BNL queue setup fialed =%d\n", ret);
        goto error_exit;
    }

    ret = __bnl_attach_ring(bnl_obj->cmd_fd, pgoff_base, entry_size, ring);
    if(ret) {
        bnl_pr_error(" BNL queue creation failed ret=%d\n", ret);
        goto error_exit;
    }

    /*add event_fd to epoll */
    ret = __setupEpoll(bnl_obj->epoll_fd, event_fd);
    if (ret)
        goto error_exit;

    if (q_type == BNL_QUEUE_TYPE_CTRL) {
        bnl_obj->ctrl_event_fd = event_fd;
    } else if (q_type == BNL_QUEUE_TYPE_RAW_DATA) {
        bnl_obj->raw_data_event_fd = event_fd;
    }
    return 0;
error_exit:
    return -EINVAL;
}

int bcm_bnl_init(bnlctl_profile_t *bnl_obj, bnlctl_profile_cfg_t *cfg)
{
    int ret = 0;

    /* A ring that is not enabled stays unattached, whatever the caller left here. */
    memset(&bnl_obj->ctrl_ring, 0, sizeof(bnl_obj->ctrl_ring));
    memset(&bnl_obj->raw_data_ring, 0, sizeof(bnl_obj->raw_data_ring));

    ret = bcm_bnl_open(&bnl_obj->cmd_fd);
    if(ret != 0)
        return ret;

    /* send INIT cmd to mainatian state */
    ret = __bnl_ioctl_cmd(bnl_obj->cmd_fd, BNL_IOCTL_CTRL_INIT, cfg);
    if(ret) {
        bnl_pr_error(" BNL State Init failed ret=%d\n", ret);
        goto error_exit;
    }

    /* add a profile */
    ret = __bnl_ioctl_cmd(bnl_obj->cmd_fd, BNL_IOCTL_PROFILE_ADD, cfg);
    if(ret) {
        bnl_pr_error(" BNL Profile creation failed ret=%d\n", ret);
        goto error_exit;
    }

    bnl_obj->profile_id = cfg->profile_id;
    bnl_obj->ctrl_queue_mmap_size = cfg->ctrl_queue_mmap_size;
    bnl_obj->raw_data_queue_mmap_size = cfg->raw_data_queue_mmap_size;

    if (cfg->ctrl_queue_enable || cfg->raw_data_queue_enable) {
        /* setup epoll */ 
        ret = __bnl_setup_epoll(bnl_obj);
        if(ret) 
            goto error_exit;
    }

    /* add ctrl event ring */
    if(cfg->ctrl_queue_enable) {
       ret = __bnl_setup_queue(bnl_obj, BNL_QUEUE_TYPE_CTRL, BNL_MMAP_PGOFF_CTRL,
                sizeof(bnlctl_ctrl_msg_t), &bnl_obj->ctrl_ring);
       if(ret) {
           bnl_pr_error(" BNL ctrl queue creation failed ret=%d\n", ret);
           goto error_exit;
       }
    }

    /* add raw_data ring */
    if (cfg->raw_data_queue_enable) {
       ret = __bnl_setup_queue(bnl_obj, BNL_QUEUE_TYPE_RAW_DATA, BNL_MMAP_PGOFF_RAW_DATA,
                sizeof(score_bnl_data_t), &bnl_obj->raw_data_ring);

       if(ret) {
           bnl_pr_error(" BNL raw data queue creation failed ret=%d\n", ret);
           goto error_exit;
       }
    }

    return ret;
error_exit:
    if (__bnl_ring_attached(&bnl_obj->ctrl_ring))
        bcm_shmring_user_detach(&bnl_obj->ctrl_ring);
    if (__bnl_ring_attached(&bnl_obj->raw_data_ring))
        bcm_shmring_user_detach(&bnl_obj->raw_data_ring);
    if(bnl_obj->cmd_fd)
        bcm_bnl_close(bnl_obj->cmd_fd);
    return ret;
}

int bcm_bnl_uninit(bnlctl_profile_t *bnl_obj)
{
    if (__bnl_ring_attached(&bnl_obj->ctrl_ring))
        bcm_shmring_user_detach(&bnl_obj->ctrl_ring);

    if (__bnl_ring_attached(&bnl_obj->raw_data_ring))
        bcm_shmring_user_detach(&bnl_obj->raw_data_ring);

    if(bnl_obj->cmd_fd)
        close(bnl_obj->cmd_fd);
    return 0;
}

uint16_t bcm_bnl_ctrl_msg_avail(bnlctl_profile_t *bnl_obj)
{
    if (!__bnl_ring_attached(&bnl_obj->ctrl_ring))
        return 0;

    return bcm_shmring_user_avail(&bnl_obj->ctrl_ring);
}

const bnlctl_ctrl_msg_t *bcm_bnl_ctrl_msg_peek(bnlctl_profile_t *bnl_obj, uint16_t i)
{
    if (!__bnl_ring_attached(&bnl_obj->ctrl_ring))
        return NULL;

    return (const bnlctl_ctrl_msg_t *)bcm_shmring_user_peek_at(&bnl_obj->ctrl_ring, i);
}

int bcm_bnl_ctrl_msg_release(bnlctl_profile_t *bnl_obj, uint16_t n)
{
    if (!__bnl_ring_attached(&bnl_obj->ctrl_ring))
        return -EINVAL;

    return bcm_shmring_user_release(&bnl_obj->ctrl_ring, n);
}

uint16_t bcm_bnl_raw_data_avail(bnlctl_profile_t *bnl_obj)
{
    if (!__bnl_ring_attached(&bnl_obj->raw_data_ring))
        return 0;

    return bcm_shmring_user_avail(&bnl_obj->raw_data_ring);
}

const score_bnl_data_t *bcm_bnl_raw_data_peek(bnlctl_profile_t *bnl_obj, uint16_t i)
{
    if (!__bnl_ring_attached(&bnl_obj->raw_data_ring))
        return NULL;

    return (const score_bnl_data_t *)bcm_shmring_user_peek_at(&bnl_obj->raw_data_ring, i);
}

int bcm_bnl_raw_data_release(bnlctl_profile_t *bnl_obj, uint16_t n)
{
    if (!__bnl_ring_attached(&bnl_obj->raw_data_ring))
        return -EINVAL;

    return bcm_shmring_user_release(&bnl_obj->raw_data_ring, n);
}

/* profile_add used for CLI mode */
int bcm_bnl_profile_add(bnlctl_profile_cfg_t *cfg)
{
    int ret = 0;
    ret = bnl_ioctl_cmd(BNL_IOCTL_PROFILE_ADD, cfg);
    return ret;
}

/* profile_delete used for CLI mode */
int bcm_bnl_profile_delete(bnlctl_profile_cfg_t *cfg)
{
    int ret = 0;
    ret = bnl_ioctl_cmd(BNL_IOCTL_PROFILE_DELETE, cfg);
    return ret;
}

int bcm_bnl_profile_config_set(bnlctl_profile_cfg_t *cfg)
{
    int ret = 0;
    ret = bnl_ioctl_cmd(BNL_IOCTL_PROFILE_CONFIG_SET, cfg);
    return ret;
}

int bcm_bnl_profile_config_get(bnlctl_profile_cfg_t *cfg)
{
    int ret = 0;
    ret = bnl_ioctl_cmd(BNL_IOCTL_PROFILE_CONFIG_GET, cfg);
    return ret;
}

int bcm_bnl_profile_status(bnlctl_profile_t *bnl_obj, bnlctl_profile_stats_t *stats)
{
    int ret = 0;
    if(bnl_obj->cmd_fd) {
        stats->profile_id = bnl_obj->profile_id;
        ret = __bnl_ioctl_cmd(bnl_obj->cmd_fd, BNL_IOCTL_PROFILE_STATUS, stats);
    }
    else
        ret = bnl_ioctl_cmd(BNL_IOCTL_PROFILE_STATUS, stats);
    return ret;
}

int bcm_bnl_stream_monitor_start(bnlctl_profile_t *bnl_obj, bnlctl_stream_start_cfg_t *cfg)
{
    int ret = 0;

    if(bnl_obj->cmd_fd)
        ret = __bnl_ioctl_cmd(bnl_obj->cmd_fd, BNL_IOCTL_STREAM_MON_START, cfg);
    else
        ret = bnl_ioctl_cmd(BNL_IOCTL_STREAM_MON_START, cfg);
    return ret;
}

int bcm_bnl_stream_monitor_stop(bnlctl_profile_t *bnl_obj, bnlctl_stream_stop_cfg_t *cfg)
{
    int ret = 0;

    if(bnl_obj->cmd_fd)
        ret = __bnl_ioctl_cmd(bnl_obj->cmd_fd, BNL_IOCTL_STREAM_MON_STOP, cfg);
    else
        ret = bnl_ioctl_cmd(BNL_IOCTL_STREAM_MON_STOP, cfg);

    return ret;
}

int bcm_bnl_stream_stats_get(bnlctl_profile_t *bnl_obj, bnlctl_stream_stats_t *stats)
{
    int ret = 0;
    
    stats->profile_id = bnl_obj->profile_id;

    if(bnl_obj->cmd_fd) {
        ret = __bnl_ioctl_cmd(bnl_obj->cmd_fd, BNL_IOCTL_STREAM_STATS_GET, stats);
    }
    else
        ret = bnl_ioctl_cmd(BNL_IOCTL_STREAM_STATS_GET, stats);

    return ret;
}

static inline void bnl_print_tuple(FILE *f, score_stream_tuple_t *t, uint8_t print_l4_proto)
{
    char src_ip_str[INET6_ADDRSTRLEN];
    char dst_ip_str[INET6_ADDRSTRLEN];

    switch (t->family) {
        case SCORE_FAMILY_IPV4:
            if ((inet_ntop(AF_INET, &t->source_ip_addr.ipv4, src_ip_str, INET_ADDRSTRLEN) != NULL) &&
                    (inet_ntop(AF_INET, &t->dest_ip_addr.ipv4, dst_ip_str, INET_ADDRSTRLEN) != NULL))
            {
                fprintf(f, "src=%s dst=%s ", src_ip_str, dst_ip_str);
            }
            break;
        case SCORE_FAMILY_IPV6:
            if ((inet_ntop(AF_INET6, &t->source_ip_addr.ipv6, src_ip_str, INET6_ADDRSTRLEN) != NULL) &&
                    (inet_ntop(AF_INET6, &t->dest_ip_addr.ipv6, dst_ip_str, INET6_ADDRSTRLEN) != NULL))
            {
                fprintf(f, "src=%s dst=%s ", src_ip_str, dst_ip_str);
            }
            break;
        default:
            fprintf(f,  "Wrong tuple type\n");
    }
    fprintf(f, "sport=%hu dport=%hu ",
            ntohs(t->source_port),
            ntohs(t->dest_port));

    if(print_l4_proto)
        fprintf(f, "l4_proto=%u ", t->proto);
}

static inline void bnl_covert_ip_to_str(unsigned char *ip_addr,
        uint16_t ip_family, char *ip_str)
{

    switch (ip_family) {
        case SCORE_FAMILY_IPV4:
            if ((inet_ntop(AF_INET, ip_addr, ip_str, INET_ADDRSTRLEN) != NULL))
            {
                return;
            }
            break;
        case SCORE_FAMILY_IPV6:
            if ((inet_ntop(AF_INET6, ip_addr, ip_str, INET6_ADDRSTRLEN) != NULL))
            {
                return;
            }
            break;
        default:
            fprintf(stderr,  "Wrong tuple type\n");
    }
    
    /*error*/
    sprintf(ip_str, "Bad Addr");
}

void bnl_bin_print(FILE *f,  uint32_t *bin_limits, uint32_t *bin_data)
{
    int idx;
    for(idx=0; idx<BNL_MAX_BIN_LIMITS; idx++)
        fprintf(f,"[<%u] %u  ", bin_limits[idx], bin_data[idx]);

    /* last overflow range*/
    fprintf(f,"[>=%u] %u ", bin_limits[idx-1], bin_data[idx]);
    fprintf(f, "\n");
}
static void  __bcm_bnl_print_stream_dump(bnlctl_stream_dump_t *stream_dump)
{
    double rtt_avg=0, rtt_sd=0;
    bnl_stream_rtt_stats_t *rtt_s;
    FILE *f=stdout;
    char ip_str[INET6_ADDRSTRLEN];

    fprintf(f, "%-24s %-8s %-8s %-8s %-8s %-8s %-10s %-10s\n\n",
            "DIRECTION", "MIN_RTT", "MAX_RTT", "AVG_RTT", "SD_RTT", "COUNT", "TIMEOUT_CNT", "NOSLOT_CNT");
    fprintf(f, "stream_id=%u group_id=%u ", stream_dump->stream_id, stream_dump->app_group_id);
    bnl_print_tuple(f, &stream_dump->orig_tuple, 0);
    bnl_print_tuple(f, &stream_dump->reply_tuple, 1);
    fprintf(f, "\n");

    rtt_s = &stream_dump->rtt_orig;

    rtt_avg = bnl_calc_avg(rtt_s->sum, rtt_s->count);
    rtt_sd = bnl_calc_stddev(rtt_s->sum, rtt_s->square_sum, rtt_s->count);

    bnl_covert_ip_to_str((void *)&stream_dump->orig_tuple.source_ip_addr.ipv4,
            stream_dump->orig_tuple.family, ip_str);
    fprintf(f, "GW<=>%-20s %-8u %-8u %-8u %-8u %-8u %-10u %-10u ",
            ip_str, rtt_s->min, rtt_s->max, (unsigned int)(rtt_avg + 0.5), (unsigned int)(rtt_sd + 0.5), rtt_s->count,
            rtt_s->timeout_cnt, rtt_s->no_slot_cnt);
    fprintf(f, "\n");

    bnl_bin_print(f, stream_dump->rtt_orig_bin_limits, stream_dump->rtt_orig.bin_data);
    /* dump other direction */
    rtt_s = &stream_dump->rtt_reply;
    rtt_avg = bnl_calc_avg(rtt_s->sum, rtt_s->count);
    rtt_sd = bnl_calc_stddev(rtt_s->sum, rtt_s->square_sum, rtt_s->count);
    bnl_covert_ip_to_str((void *)&stream_dump->reply_tuple.source_ip_addr.ipv4,
            stream_dump->reply_tuple.family, ip_str);
    fprintf(f, "GW<=>%-20s %-8u %-8u %-8u %-8u %-8u %-10u %-10u ",
            ip_str, rtt_s->min, rtt_s->max, (unsigned int)(rtt_avg + 0.5), (unsigned int)(rtt_sd + 0.5), rtt_s->count,
            rtt_s->timeout_cnt, rtt_s->no_slot_cnt);
    fprintf(f, "\n");
    bnl_bin_print(f, stream_dump->rtt_reply_bin_limits, stream_dump->rtt_reply.bin_data);
    fprintf(f, "\n");
}

int bcm_bnl_stream_dump(bnlctl_profile_t *bnl_obj, uint16_t stream_id)
{
    int ret = 0;
    bnlctl_stream_dump_t stream_dump;

    stream_dump.profile_id = bnl_obj->profile_id;
    stream_dump.stream_id = stream_id;

    if(bnl_obj->cmd_fd) 
        ret = __bnl_ioctl_cmd(bnl_obj->cmd_fd, BNL_IOCTL_STREAM_DUMP, &stream_dump);
    else
        ret = bnl_ioctl_cmd(BNL_IOCTL_STREAM_DUMP, &stream_dump);

    if(ret == BNL_SUCCESS)  {
        /*print */
        __bcm_bnl_print_stream_dump(&stream_dump);
    }

    return ret;
}

int bcm_bnl_stream_table_dump(bnlctl_profile_t *bnl_obj)
{
    int ret = 0;
    bnlctl_stream_dump_t stream_dump;
    int next_idx =1;
    int cmd_fd=0;
    int own_cmd_fd = 0;

    if(bnl_obj->cmd_fd) 
        cmd_fd = bnl_obj->cmd_fd;
    else {
        ret = bcm_bnl_open(&cmd_fd);
        if(ret != 0)
            return ret;
        own_cmd_fd = 1;
    }

    do {
        stream_dump.profile_id = bnl_obj->profile_id;
        stream_dump.stream_id = BNL_STREAM_ID_INVALID;
        stream_dump.cur_idx = next_idx;
        stream_dump.next_idx = BCM_MAX_BNL_STREAMS; /* just for safety */

        ret = __bnl_ioctl_cmd(cmd_fd, BNL_IOCTL_STREAM_TABLE_DUMP, &stream_dump);

        bnl_pr_debug("cur_idx=%d next_idx=%d \n", stream_dump.cur_idx, stream_dump.next_idx);
        if((ret != BNL_SUCCESS) || (stream_dump.stream_id == BNL_STREAM_ID_INVALID) )
            break;

        __bcm_bnl_print_stream_dump(&stream_dump);

        next_idx = stream_dump.next_idx;

    } while (next_idx < BCM_MAX_BNL_STREAMS); 

    if (own_cmd_fd)
        bcm_bnl_close(cmd_fd);

    return ret;
}
