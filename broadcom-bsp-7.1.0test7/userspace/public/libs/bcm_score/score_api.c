/***********************************************************************
 *
 * Copyright (c) 2024  Broadcom Corporation
 * All Rights Reserved
 *
 * <:label-BRCM:2015:DUAL/GPL:standard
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
#include <ctype.h>
#include <net/if.h>

#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sys/mman.h>
#include <stddef.h>
#include "os_defs.h"

#include "score_api.h"
#include <sys/queue.h>
#include <sys/epoll.h>
#include <sys/time.h>
#include <time.h>
#include <sys/eventfd.h>

/*
 * Globals
 */

typedef struct score_object
{
    int handle;
    void *priv;
    uint32_t memmap_size; /* relevant for SDR, CTRL */
    uint16_t dcp_id;      /* relevant for SDR, not CTRL */
    uint16_t n_bound;     /* determines granularity of handling consecutive packets */

    score_data_callback_t cb;
    union {
       score_data_callback_ctxt_t datacb;
       score_callback_ctxt_t      scorecb;
    };
} score_object_t;

struct score_profile
{
    score_object_t profile;
    score_dcp_cfg_data_t cfg;
    score_report_field_db_t score_report_parser[SCORE_REPORT_FIELD_MAX];
    LIST_ENTRY(score_profile) entries;
};
typedef struct score_profile score_profile_t;

LIST_HEAD(score_profile_list, score_profile);

/* following struct keeps track of all data belonging to a client of the api, i.e. application */
typedef struct score_client
{
    int epoll_fd;
    struct epoll_event *events;
    uint16_t n_epoll_events;
    int break_event_fd;
    score_object_t ctrl;
    score_notifiers_t notif;
    struct score_profile_list profiles;
} score_client_t;


/*
 * Macros
 */

#define MAX_EVENT_LIMIT (SCORE_MAX_DCP_NUM + 1)

//#define CC_SCORE_API_DEBUG

#if defined(CC_SCORE_API_DEBUG)
#define scoreApi_debug(fmt, arg...) printf("%s.%u: " fmt "\n", __FUNCTION__, __LINE__, ##arg)
#else
#define scoreApi_debug(fmt, arg...)
#endif

#define scoreApi_error(fmt, arg...) printf("ERROR[%s.%u]: " fmt, __FUNCTION__, __LINE__, ##arg)

/*
 * Local fwd decls
 */

static int __openNewScoreObject(void);
static int __sendScoreObjectIoctl(int obj_fd, score_ioctl_t ioctlCmd, score_ioctl_data_t *arg_p);
static int __sendScoreIoctl(score_ioctl_t ioctlCmd, score_ioctl_data_t *arg_p);
static int __setupEpollRaw(int epoll_fd, uint64_t ctxt, int handle);
static int __setupEpoll(int epoll_fd, score_object_t *so);
static void __init_score_report_parser(score_dcp_cfg_data_t *dcp, score_report_field_db_t *parser);
static void __clear_score_report_parser(score_profile_t * profile);
static int __is_score_report_parser_initialized(score_profile_t * profile);
static void __score_unmmap_async_queue(score_object_t *so);
static int __score_mmap_async_queue(int obj_fd, uint32_t length, score_object_t *so);
static score_client_t *__alloc_client(score_info_t *cfg);
static int __score_process_score_ctrl_msg(score_data_iterator_t *_msg, uint16_t num, uint16_t msg_size, score_data_callback_ctxt_t *cb_ctxt);
int _score_profile_delete(score_profile_handle_t profile_h);

/*
 * Local functions
 */

static int __openNewScoreObject(void)
{
    int fd;

    fd = open(SCORE_DRV_DEVICE_NAME, O_RDWR);
    if(fd < 0)
    {
        scoreApi_error("%s: %s : %i\n", SCORE_DRV_DEVICE_NAME, strerror(errno), errno);

        return -EINVAL;
    }

    return fd;
}

static int __sendScoreObjectIoctl(int obj_fd, score_ioctl_t ioctlCmd, score_ioctl_data_t *arg_p)
{
    int ret;

    ret = ioctl(obj_fd, ioctlCmd, (void *)arg_p);
    if(ret)
    {
        scoreApi_debug("%s : %i\n", strerror(errno), errno);
        return errno;
    }

    return ret;
}

static int __sendScoreIoctl(score_ioctl_t ioctlCmd, score_ioctl_data_t *arg_p)
{
    int ret;
    int fd;

    fd = __openNewScoreObject();
    if(fd < 0)
        return fd;

    ret = __sendScoreObjectIoctl(fd, ioctlCmd, arg_p);

    close(fd);

    return ret;
}

static int __setupEpollRaw(int epoll_fd, uint64_t ctxt, int handle)
{
    struct epoll_event event = {}; 
    event.data.u64 = ctxt;
    event.events = EPOLLIN | EPOLLOUT | EPOLLET;
    if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, handle, &event) == -1) 
    {
        scoreApi_error("EPOLL_CTL_ADD failure %s : %i\n", strerror(errno), errno);
        return -EINVAL;
    }
    return 0;
}

static int __setupEpoll(int epoll_fd, score_object_t *so)
{
    return __setupEpollRaw(epoll_fd, (uintptr_t)so, so->handle);
}

/* Initialize the SCORE Report Parser and return the size of the SCORE Report */
static void __init_score_report_parser(score_dcp_cfg_data_t *dcp, score_report_field_db_t *parser)
{
    uint32_t report_size = 0;
    uint32_t f_index;

    memset(parser, 0x00, sizeof(*parser));

    /* The following code must match the FW build process */

    /***** 32 bit aligned fields *****/

    /* The SCORE report header always present */
    f_index = SCORE_REPORT_HEADER;
    parser[f_index].valid = 1;
    parser[f_index].size = sizeof(score_report_header_t);
    parser[f_index].offset = report_size;
    report_size += parser[f_index].size;

    /* Variable sized data regions */
    if (dcp->collect.include_data1)
    {
        f_index = SCORE_REPORT_FIELD_REGION_1;
        parser[f_index].valid = 1;
        parser[f_index].size = dcp->collect.data1.length;
        parser[f_index].offset = report_size;
        report_size += parser[f_index].size;
    }

    if (dcp->collect.include_data2)
    {
        f_index = SCORE_REPORT_FIELD_REGION_2;
        parser[f_index].valid = 1;
        parser[f_index].size = dcp->collect.data2.length;
        parser[f_index].offset = report_size;
        report_size += parser[f_index].size;
    }

    if (dcp->collect.include_data3)
    {
        f_index = SCORE_REPORT_FIELD_REGION_3;
        parser[f_index].valid = 1;
        parser[f_index].size = dcp->collect.data3.length;
        parser[f_index].offset = report_size;
        report_size += parser[f_index].size;
    }

    if (dcp->collect.include_tcp_fields)
    {
        f_index = SCORE_REPORT_FIELD_TCP_FIELDS;
        parser[f_index].valid = 1;
        parser[f_index].size = sizeof(score_report_tcp_fields_t); /* The size of the FW field */
        parser[f_index].offset = report_size;
        report_size += parser[f_index].size;
    }

    /***** 16 bit aligned fields *****/

    /***** 8 bit aligned fields *****/

    if (dcp->collect.include_tos)
    {
        f_index = SCORE_REPORT_FIELD_TOS;
        parser[f_index].valid = 1;
        parser[f_index].size = sizeof(uint8_t); /* The size of the FW field */
        parser[f_index].offset = report_size;
        report_size += parser[f_index].size;
    }

    if (dcp->collect.include_ttl)
    {
        f_index = SCORE_REPORT_FIELD_TTL;
        parser[f_index].valid = 1;
        parser[f_index].size = sizeof(uint8_t); /* The size of the FW field */
        parser[f_index].offset = report_size;
        report_size += parser[f_index].size;
    }

    /* Configure parser DB as initialized */
    parser[SCORE_REPORT_INITIALIZED].valid = 1;
    
    dcp->info.report_size = report_size;
}

static void __clear_score_report_parser(score_profile_t * profile)
{
    /* The following also clears score_report_parser[dcp_index][SCORE_REPORT_INITIALIZED] which indicates the parser DB is invalid */
    memset(profile->score_report_parser, 0x00, sizeof(profile->score_report_parser[0]));
}

static int __is_score_report_parser_initialized(score_profile_t * profile)
{
    /* The last field is used as an "initialized" indicator */
    return  profile->score_report_parser[SCORE_REPORT_INITIALIZED].valid;
}

static void __score_unmmap_async_queue(score_object_t *so)
{
    if (so->priv)
    {
        bcm_async_queue_t *queue = (bcm_async_queue_t *)so->priv;

        scoreApi_debug("SCORE API: unmmap ptr: %p, size %i\n",
           (void *)queue->mmap_alloc_p, so->memmap_size);

        if (munmap((void *)queue->mmap_alloc_p, so->memmap_size) == -1)
            scoreApi_error("munmap failed");
        so->priv = 0;
    }
}

static int __score_mmap_async_queue(int obj_fd, uint32_t length, score_object_t *so)
{
    uint8_t *mapped;

    scoreApi_debug("\n\tSCORE API: mmap %i\n", length);
    mapped = mmap(0, length, PROT_READ | PROT_WRITE, MAP_SHARED, obj_fd, 0);

    if (mapped == MAP_FAILED)
    {
        so->priv = NULL;
        scoreApi_error("mmap fail\n");
        return -EINVAL;
    }

    bcm_async_queue_t *q = ((bcm_async_queue_t *)((uint8_t *)mapped + length)) - 1;
    q->mmap_alloc_p = (uint8_t *)mapped;
    scoreApi_debug("SCORE API: mmap ptr: %p, entry_size %i depth %i\n",
                   (void *)q->mmap_alloc_p, q->entry_size, q->depth);
    so->priv = (void *)q;
    return 0;
}


static score_client_t *__alloc_client(score_info_t *cfg)
{
    score_client_t *client = malloc(sizeof(score_client_t));
    if (!client)
        return 0;
    memset(client, 0, sizeof(score_client_t));
    client->n_epoll_events = 1; /* 1 event dedicated to ctrl */
    client->events = malloc(sizeof(struct epoll_event) * MAX_EVENT_LIMIT);
    if (!client->events)
    {
        free(client);
        return 0;
    }
    LIST_INIT(&client->profiles);
    client->epoll_fd = epoll_create1(0);
    client->notif = *cfg->notif;
    return client;
}

static int __score_process_score_ctrl_msg(score_data_iterator_t *_msg, uint16_t num, uint16_t msg_size __attribute__ ((__unused__)), score_data_callback_ctxt_t *cb_ctxt)
{
   score_callback_ctxt_t *score_ctx = (score_callback_ctxt_t *) cb_ctxt;
   score_client_t *client = (score_client_t *) score_ctx->score_h;
   while (num)
   {
      uint32_t *data32 = (uint32_t *) _msg->data;

      score_ctrl_msg_t *msg = (score_ctrl_msg_t *)&data32[0];
      switch (msg->msg_type)
      {    
         case SCORE_MONITOR_START_NOTIF:
         {
             if (client->notif.start)
             {
                 score_mon_start_data_t *start = &msg->start;
                 client->notif.start(start, score_ctx);
             }
             break;
         }
         case SCORE_MONITOR_STOP_NOTIF:
         {
             if (client->notif.stop)
             {
                 score_mon_stop_data_t *stop = &msg->stop;
                 client->notif.stop(stop, score_ctx);
             }
             break;
         }
         default:
             scoreApi_error("score_mon got unknown message:\n");
      }    
      score_get_next(_msg);
      num--;
   }

   return 0;
}

int _score_profile_delete(score_profile_handle_t profile_h)
{
    score_profile_t *profile = (score_profile_t*)profile_h;
    if (!profile)
        return -1;

    score_dcp_cfg_data_t * cfg = &profile->cfg;
    if (cfg->info.dcp_id != SCORE_DCP_ID_INVALID)
    {
        if ((cfg->info.dcp_type == DCP_TYPE_QSTAT) &&
        (cfg->collect.latency_cfg_id[0] != 0))
        {
            score_qstat_delete_report(cfg->collect.latency_cfg_id[0]);
        }
    }

    __clear_score_report_parser(profile);

    score_object_t *so = &profile->profile;

    __score_unmmap_async_queue(so);

    if (so->handle > 0)
    {
        fsync(so->handle);
        close(so->handle);
    }

    free(profile);

    return 0;
}

/*
 * Public functions
 */

int score_init(score_info_t *cfg, score_handle_t *score_h)
{
    int rc;
    score_ioctl_data_t score = {};
    score_client_t *client = __alloc_client(cfg);
    if (!client)
        return -1;

    score_object_t *so = &client->ctrl;
    so->handle = -1;
    so->priv = NULL;
    so->dcp_id = SCORE_MAX_DCP_NUM;  /* will always be invalid, as this isn't an SDR */

    if (client->epoll_fd < 0)
    {
        scoreApi_error("Failed to create epoll event handler instance\n");
        rc = client->epoll_fd;
        goto score_init_error;
    }

    client->break_event_fd = eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
    if (client->break_event_fd < 0)
    {
        scoreApi_error("Failed to create epoll event handler instance\n");
        rc = client->break_event_fd;
        goto score_init_error;
    }

    rc = __setupEpollRaw(client->epoll_fd, (uintptr_t) &client->break_event_fd, client->break_event_fd);
    if (rc < 0)
        goto score_init_error;

    // clear dummy eopll event resulting from registration of break_event_fd
    rc = epoll_wait(client->epoll_fd, client->events, MAX_EVENT_LIMIT, -1);
    if (rc < 0)
    {
        scoreApi_error("Failed to clear epoll\n");
        goto score_init_error;
    }

    so->cb        = __score_process_score_ctrl_msg;
    so->scorecb.cb_ctxt = cfg->cb_ctxt;
    so->scorecb.score_h = (score_handle_t) client;
    so->n_bound   = 0xffff; // handle with high priority

    so->handle = __openNewScoreObject();
    if (so->handle < 0)
    {
        rc = so->handle;
        goto score_init_error;
    }

    score.cfg = cfg->cfg;

    scoreApi_debug("\n\tSCORE API: score_init\n");

    rc = __sendScoreObjectIoctl(so->handle, SCORE_IOCTL_SCORE_CTRL_INIT, &score);
    if (rc)
        goto score_init_error;

    rc = __score_mmap_async_queue(so->handle, score.cfg.queue_info.alloc_size, so);
    if (rc)
        goto score_init_error;

    so->memmap_size = score.cfg.queue_info.alloc_size;

    if (client->epoll_fd)
    {
        rc = __setupEpoll(client->epoll_fd, so);
        if (rc)
            goto score_init_error;
    }

    *score_h = (score_handle_t)client;
    return 0;

score_init_error:
    score_uninit((score_handle_t)client);
    return rc;
}

int score_uninit(score_handle_t score_h)
{
    int rc = 0;

    score_client_t *client = (score_client_t *)score_h;
    if (client  == NULL)
        return -1;

    score_profile_t *profile = LIST_FIRST(&client->profiles);
    while (profile != NULL)
    {
        score_profile_t *next_profile = LIST_NEXT(profile, entries);
        score_profile_delete((score_profile_handle_t)profile);
        profile = next_profile;
    }
    LIST_INIT(&client->profiles);

    score_object_t *so = &client->ctrl;

    __score_unmmap_async_queue(so);

    if (so->handle > 0)
    {

        fsync(so->handle);
        rc = close(so->handle);
        if (rc)
        {
            scoreApi_error("file close failed: rc=%d\n", rc);
        }
        so->handle = -1;  // Prevent accidental reuse
    }

    if (client->break_event_fd >= 0)
    {
        if (epoll_ctl(client->epoll_fd, EPOLL_CTL_DEL, client->break_event_fd, NULL) == -1)
        {
            scoreApi_error("EPOLL_CTL_DEL\n");
        }
        close(client->break_event_fd);
        client->break_event_fd = -1;
    }

    if (client->epoll_fd >= 0)
        close(client->epoll_fd);

    if (client->events)
        free(client->events);

    free(client);
    return rc;
}

int score_profile_add(score_handle_t score_h, score_profile_info_t *cfg, score_profile_handle_t *profile_h)
{
    score_report_field_db_t tmp_parser[SCORE_REPORT_FIELD_MAX];
    int rc;

    scoreApi_debug("\n\tSCORE API: score_profile_add, type:%d \n", cfg->cfg.info.dcp_type);

    score_client_t *client = (score_client_t *)score_h;
    if (!client)
        return -1;

    score_profile_t *profile = malloc(sizeof(score_profile_t));
    if (!profile)
        return -1;

    profile->cfg.info.dcp_id = SCORE_DCP_ID_INVALID;
    score_object_t *so = &profile->profile;

    so->priv = NULL;
    so->cb = cfg->data_callback;
    so->datacb.cb_ctxt = cfg->cb_ctxt;
    so->datacb.profile_h = (score_profile_handle_t)profile;
    so->n_bound = cfg->n_bound;
    so->dcp_id = SCORE_MAX_DCP_NUM;

    so->handle = __openNewScoreObject();
    if (so->handle < 0)
    {
        rc = so->handle;
        goto profile_add_error;
    }

    /* Initialize parser DB here to derive the entry size, before calling SCORE_IOCTL_SCORE_DCP_ADD */
    __init_score_report_parser(&cfg->cfg, tmp_parser);

    rc = __sendScoreObjectIoctl(so->handle, SCORE_IOCTL_SCORE_DCP_ADD, (score_ioctl_data_t *)&cfg->cfg);
    if (rc)
    {
        goto profile_add_error;
    }

    /* Once dcp_id is succesffuly allocated, update the correct parser DB location */
    memcpy(profile->score_report_parser, tmp_parser, sizeof(tmp_parser));
    memcpy(&profile->cfg, &cfg->cfg, sizeof(cfg->cfg));

    so->dcp_id = cfg->cfg.info.dcp_id;

    rc = __score_mmap_async_queue(so->handle, cfg->cfg.queue_info.alloc_size, so);
    if (rc)
    {
        goto profile_add_error;
    }

    so->memmap_size = cfg->cfg.queue_info.alloc_size;

    if (client->epoll_fd)
    {
        if (client->n_epoll_events >= MAX_EVENT_LIMIT)
        {
            rc = -EINVAL;
            goto profile_add_error;
        }
         
        rc = __setupEpoll(client->epoll_fd, so);
        if (rc)
        {
            goto profile_add_error;
        }

        client->n_epoll_events++;
    }

    *profile_h = (score_profile_handle_t)profile;
    LIST_INSERT_HEAD(&client->profiles, profile, entries);

    return 0;

profile_add_error:
    /* calling the _ version prevents removing from the list as it has not been added yet */
    _score_profile_delete((score_profile_handle_t)profile);

    return rc;
}

int score_qstat_profile_add(score_handle_t score_h, score_qstat_info_t *cfg, score_profile_handle_t *profile_h)
{
    int rc;

    scoreApi_debug("\n\tSCORE API: score_qstat_profile_add\n");

    score_client_t *client = (score_client_t *)score_h;
    if (!client)
        return -1;

    score_profile_t *profile = malloc(sizeof(score_profile_t));
    if (!profile)
        return -1;

    profile->cfg.info.dcp_id = SCORE_DCP_ID_INVALID;
    score_object_t *so = &profile->profile;

    so->priv = NULL;
    so->cb = 0;
    so->dcp_id = SCORE_MAX_DCP_NUM;

    so->handle = __openNewScoreObject();
    if (so->handle < 0)
    {
        rc = so->handle;
        goto qstat_add_error;
    }

    rc = __sendScoreObjectIoctl(so->handle, SCORE_IOCTL_SCORE_DCP_ADD, (score_ioctl_data_t *)&cfg->cfg);
    if (rc)
        goto qstat_add_error;

    memcpy(&profile->cfg, &cfg->cfg, sizeof(cfg->cfg));

    so->dcp_id = cfg->cfg.info.dcp_id;

    *profile_h = (score_profile_handle_t)profile;
    LIST_INSERT_HEAD(&client->profiles, profile, entries);

    return 0;

qstat_add_error:
    /* calling the _ version prevents removing from the list as it has not been added yet */
    _score_profile_delete((score_profile_handle_t)profile);

    return rc;
}

int score_profile_delete(score_profile_handle_t profile_h)
{
    score_profile_t *profile = (score_profile_t*)profile_h;
    if (!profile)
        return -1;

   LIST_REMOVE(profile, entries);
   return _score_profile_delete(profile_h);
}

int score_profile_get_dcp_id(score_profile_handle_t profile_h)
{
    score_profile_t *profile = (score_profile_t*)profile_h;
    if (!profile)
        return SCORE_MAX_DCP_NUM;
    return profile->profile.dcp_id;
}

score_dcp_cfg_data_t *score_profile_get_cfg(score_profile_handle_t profile_h)
{
    score_profile_t *profile = (score_profile_t*)profile_h;
    if (!profile)
        return 0;
    return &profile->cfg;
}

score_profile_handle_t score_get_profile_for_dcp_id(score_handle_t score_h, int dcp_id)
{
    score_client_t *client = (score_client_t *)score_h;
    if (!client)
        return INVALID_PROFILE;

    // lookup complexity is O(n)
    // this can be further optimized if we keep a map from dcp_id to profile handle
    // in general its not expected that we need to maintain tons of profiles

    score_profile_t *profile = LIST_FIRST(&client->profiles);
    while (profile != NULL)
    {
        score_profile_t *next_profile = LIST_NEXT(profile, entries);
        if (profile->profile.dcp_id == dcp_id)
            return (score_profile_handle_t) profile;
        profile = next_profile;
    }

    return INVALID_PROFILE;
}

score_profile_handle_t score_get_first_profile(score_handle_t score_h)
{
    score_client_t *client = (score_client_t *)score_h;
    if (!client)
        return INVALID_PROFILE;

    return (score_profile_handle_t)LIST_FIRST(&client->profiles);
}

score_profile_handle_t score_get_next_profile(score_profile_handle_t profile_h)
{
    score_profile_t *profile = (score_profile_t*)profile_h;
    if (!profile)
        return INVALID_PROFILE;

    return (score_profile_handle_t)LIST_NEXT(profile, entries);
}

int score_monitor_start(score_mon_start_data_t *score_mon_start_data, score_profile_handle_t profile_h)
{
    int rc;
    score_ioctl_data_t score = {};

    score_mon_start_data->dcp_id = score_profile_get_dcp_id(profile_h);
    score.mon_start = *score_mon_start_data;

    scoreApi_debug("\n\tSCORE API: score_monitor_start\n");

    rc = __sendScoreIoctl(SCORE_IOCTL_SCORE_MONITOR_START, &score);
    if (!rc)
        *score_mon_start_data = score.mon_start;

    return rc;
}

int score_monitor_stop(score_mon_stop_data_t *score_dcp_stop, score_profile_handle_t profile_h)
{
    int rc;
    score_ioctl_data_t score = {};

    score_dcp_stop->dcp_id = score_profile_get_dcp_id(profile_h);
    score.mon_stop = *score_dcp_stop;

    scoreApi_debug("\n\tSCORE API: score_monitor_stop, stream_id: %d \n", score_dcp_stop->score_stream_id);

    rc = __sendScoreIoctl(SCORE_IOCTL_SCORE_MONITOR_STOP, &score);

    return rc;
}

int score_qstat_config_report(score_qstat_cfg_report_t *qstat_cfg_rpt)
{
    int rc;
    score_ioctl_data_t score = {};

    score.qstat_cfg = *qstat_cfg_rpt;

    scoreApi_debug("\n\tSCORE API: score_qstat_add_report\n");

    rc = __sendScoreIoctl(SCORE_IOCTL_SCORE_QSTAT_REPORT_CFG, &score);
    if (!rc)
        *qstat_cfg_rpt = score.qstat_cfg;

    return rc;
}

int score_qstat_delete_report(uint8_t cfg_id)
{
    int rc;
    score_ioctl_data_t score = {};

    score.qstat_cfg_id = cfg_id;

    scoreApi_debug("\n\tSCORE API: score_qstat_delete_report, cfg_id: %d \n", cfg_id);

    rc = __sendScoreIoctl(SCORE_IOCTL_SCORE_QSTAT_REPORT_DEL, &score);

    return rc;
}

int score_qstat_get_result(score_qstat_result_t *score_qstat_result, score_profile_handle_t profile_h)
{
    int rc;
    score_ioctl_data_t score = {};

    score_qstat_result->dcp_id = score_profile_get_dcp_id(profile_h);
    score.qstat_result = *score_qstat_result;

    scoreApi_debug("\n\tSCORE API: score_qstat_get_result\n");

    rc = __sendScoreIoctl(SCORE_IOCTL_SCORE_QSTAT_RESULT, &score);
    if (!rc)
        *score_qstat_result = score.qstat_result;

    return rc;
}

int score_wmt_get_stream_map(score_wmt_map_t *wmt_map, score_stream_key_t stream_key)
{
    int rc;
    score_ioctl_data_t score = {};

    score.wmt_map.stream_key.val = stream_key.val;

    scoreApi_debug("\n\tSCORE API: score_wmt_get_stream_map\n");

    rc = __sendScoreIoctl(SCORE_IOCTL_SCORE_WMT_MAP, &score);
    if (!rc)
        *wmt_map = score.wmt_map;

    return rc;
}

int score_wmt_get_bin_cfg(wmt_param_bin_cfg_t *wmt_bin_cfg)
{
    int rc;
    score_ioctl_data_t score = {};

    score.wmt_bin_cfg.op = WMT_BIN_CFG_GET;

    scoreApi_debug("\n\tSCORE API: score_wmt_get_bin_cfg\n");

    rc = __sendScoreIoctl(SCORE_IOCTL_SCORE_WMT_BIN_CFG, &score);
    if (!rc)
        *wmt_bin_cfg = score.wmt_bin_cfg;

    return rc;
}

int score_wmt_set_bin_cfg(int stat_type, uint8_t bin_count, uint32_t limits[])
{
    int rc;
    score_ioctl_data_t score = {};

    // read existing threshold first
    rc = score_wmt_get_bin_cfg(&score.wmt_bin_cfg);
    if (rc) return rc;  // If GET fails, return the error

    // set appropriate stat_type
    score.wmt_bin_cfg.op = WMT_BIN_CFG_SET;
    score.wmt_bin_cfg.cfg[stat_type].bin_count = bin_count;
    if (bin_count > WMT_MAX_BINS)
        return SCORE_ERR_CFG_INVALID;
    memcpy(score.wmt_bin_cfg.cfg[stat_type].bin_threshold, limits, (bin_count-1) * sizeof(uint32_t));

    scoreApi_debug("\n\tSCORE API: score_wmt_set_bin_cfg\n");

    rc = __sendScoreIoctl(SCORE_IOCTL_SCORE_WMT_BIN_CFG, &score);

    return rc;
}

int score_wmt_get_mactid_result(wmt_param_mon_ops_t *wmt_mactid_result, uint8_t mac[], uint8_t tid)
{
    int rc;
    score_ioctl_data_t score = {};

    score.wmt_mactid_result.op = WMT_MON_GET_STATS;
    score.wmt_mactid_result.tid = tid;
    memcpy(score.wmt_mactid_result.mac, mac, 6);

    scoreApi_debug("\n\tSCORE API: score_wmt_get_mactid_result\n");

    rc = __sendScoreIoctl(SCORE_IOCTL_SCORE_WMT_MACTID_RESULT, &score);
    if (!rc)
        *wmt_mactid_result = score.wmt_mactid_result;

    return rc;
}

int score_wmt_get_streamkey_result(score_wmt_result_t *wmt_result, score_stream_key_t stream_key, int reset_on_read)
{
    int rc;
    score_ioctl_data_t score = {};

    score.wmt_result.stream_key = stream_key;
    score.wmt_result.reset_on_read = reset_on_read;

    scoreApi_debug("\n\tSCORE API: score_wmt_get_streamkey_result\n");

    rc = __sendScoreIoctl(SCORE_IOCTL_SCORE_WMT_RESULT, &score);
    if (!rc)
        *wmt_result = score.wmt_result;

    return rc;
}

int score_event_loop(score_handle_t score_h, int32_t timeoutms)
{
   int i;
   score_client_t *client = (score_client_t *)score_h;
   int break_event = 0;
   struct timespec start_time;
   int32_t remaining_timeout = timeoutms;

   if (timeoutms != -1)
       clock_gettime(CLOCK_MONOTONIC, &start_time);        // Record the start time

   while (1)
   {
      int rerun;
      int ready_fds = epoll_wait(client->epoll_fd, client->events, MAX_EVENT_LIMIT, (int)remaining_timeout);
      if (ready_fds <= 0)
         return ready_fds;

      do 
      {
          rerun = 0;
          /* pass over all read_fds, and alternate between ctrl and input from epoll 
           * for even i : => check message queue
           * for odd  i : => check input from epoll
           */
          for (i = 0; i < ready_fds*2; i++)
          {
             void *ctxt;
             unsigned int e = i >> 1;
             unsigned int check_ctrl = !(i & 1);
             // alternate between checking data sdr and polling ctrl msg queue which has priority.
             if (check_ctrl)
             {
                 ctxt = &client->ctrl;
             }
             else
             {
                 if (!(client->events[e].events & EPOLLIN))
                     continue;

                 ctxt = (void *)(uintptr_t)client->events[e].data.u64;
                 if (ctxt == (void*)&client->break_event_fd)
                 {
                     uint64_t c;
                     /* Consume the break request. The result is deliberately ignored, a failed read
                      * only leaves the counter set and does not affect the break. "(void)!" is there
                      * to silence the "ignoring return value of 'read'" (warn_unused_result) warning,
                      * a plain "(void)" cast does not do that with glibc's fortified read(). */
                     (void)!read(client->break_event_fd, &c, sizeof(c));
                     break_event = 1; // epoll_wait cancelled by application request
                     continue;
                 }
    
             }

             score_object_t *so = (score_object_t*)ctxt;
             if (so->cb)
             {
                 bcm_async_queue_t *q = (bcm_async_queue_t *)so->priv;
                 int num_available = bcm_async_queue_avail_entries(q);
                 if (num_available == 0)
                 {
                     if (!check_ctrl)
                         client->events[e].events = 0;
                     continue;
                 }
                 if (num_available > so->n_bound)
                 {
                     rerun = 1;
                     num_available = so->n_bound;
                 }
                 /* If available entries wrap around the buffer, call the callbacks
                    in 2 steps so we can hide the wrap.
                    In fact this is not strictly necessary as we provide an iterator
                    which could hide the wrap to user application as well, but that would
                    be less efficient as the iterator would need to check end-of-buffer 
                    each time.
                    An alternative optimization would be to double-map the buffer in 2
                    address-wise consecutive regions, such that wrapping is eliminated
                  */
                 int num_available_no_wrap = bcm_async_queue_avail_entries_no_wrap(q);
                 if (num_available > num_available_no_wrap)
                 {
                     rerun = 1;
                     num_available = num_available_no_wrap;
                 }
                 q->stats.reads += num_available;
                 score_data_iterator_t it = { bcm_async_queue_entry_read(q), q->entry_size };
                 so->cb(&it, num_available, q->entry_size, &so->datacb);
                 bcm_async_queue_entry_dequeue_n(q, num_available);
             }
         }
      }
      while (rerun);

      if (break_event)
          return 0;

      if (timeoutms != -1)
      {
          int32_t elapsed_total;
          struct timespec now;
          clock_gettime(CLOCK_MONOTONIC, &now);
          elapsed_total = (int32_t) ((now.tv_sec - start_time.tv_sec) * 1e3 + (now.tv_nsec - start_time.tv_nsec) / 1e6);
          remaining_timeout = timeoutms - elapsed_total;
          if (remaining_timeout <= 0)
              return 0;
      }
   }
}

void score_break_event_loop(score_handle_t score_h)
{
    /* An eventfd only becomes readable when its counter is non-zero, a write of 0 never
     * wakes epoll with EPOLLIN */
    uint64_t c = 1;
    score_client_t *client = (score_client_t *)score_h;
    if (client  == NULL)
        return;

    if (write(client->break_event_fd, &c, sizeof(c)) != sizeof(c))
        scoreApi_error("Failed to write\n");
}

/* Parse the compact raw report into a parsed report the user can use.
 * Note that in the name of performance parsed_report isn't zeroed.
 * It is the caller's responsability to ignore irrelevant fields.
 * Assumes the raw_report is indeed associated with the given DCP.
 */
int score_report_parse(score_profile_handle_t profile_h, const score_report_t *raw_report, score_report_parsed_t *parsed_report)
{
    score_report_field_db_t *field;
    uint32_t f_index;

    score_profile_t *profile = (score_profile_t*)profile_h;
    if (!profile)
        return -1;

    if (!__is_score_report_parser_initialized(profile))
        return -1;

    for (f_index = SCORE_REPORT_FIELD_FIRST; f_index <= SCORE_REPORT_FIELD_LAST; f_index++)
    {
        field = &profile->score_report_parser[f_index];

        if (!field->valid)
            continue;

        switch (f_index)
        {
            /* 32 bit fields */
            case SCORE_REPORT_HEADER:
                parsed_report->header = *(score_report_header_t *)(raw_report + field->offset);
                break;

            /* The actual data can be smaller or none, but we copy none the less */
            case SCORE_REPORT_FIELD_REGION_1:
                memcpy(parsed_report->data1, raw_report + field->offset, field->size);
                break;

            case SCORE_REPORT_FIELD_REGION_2:
                memcpy(parsed_report->data2, raw_report + field->offset, field->size);
                break;

            case SCORE_REPORT_FIELD_REGION_3:
                memcpy(parsed_report->data3, raw_report + field->offset, field->size);
                break;

            case SCORE_REPORT_FIELD_TCP_FIELDS:
                parsed_report->tcp_seq_num = *(uint32_t *)(raw_report + field->offset);
                parsed_report->tcp_window_size = *(uint16_t *)(raw_report + field->offset + offsetof(score_report_tcp_fields_t, window));
                parsed_report->tcp_flags = *(uint8_t *)(raw_report + field->offset + offsetof(score_report_tcp_fields_t, flags));
                break;

            /* 16xN bit fields */

            /* 8 bit fields */
            case SCORE_REPORT_FIELD_TTL:
                parsed_report->ttl = *(uint8_t *)(raw_report + field->offset);
                break;

            case SCORE_REPORT_FIELD_TOS:
                parsed_report->tos = *(uint8_t *)(raw_report + field->offset);
                break;

            default:
                return -1;
        }
    }

    return 0;
}
