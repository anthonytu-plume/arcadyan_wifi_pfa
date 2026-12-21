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
#ifndef _BNL_MON_H_
#define _BNL_MON_H_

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

#define MAX_SCORE_MON_PROFILES   SCORE_MAX_DCP_NUM
#define MAX_SCORE_MON_STREAMS    SCORE_NUM_OF_STREAM_IDS
#define PROFILE_ID_INVALID       SCORE_DCP_ID_INVALID
#define STREAM_ID_INVALID        SCORE_STREAM_ID_INVALID


#define LOG_ALERT   4
#define LOG_ERROR    3
#define LOG_NOTICE   2
#define LOG_DEBUG    1



extern uint16_t dbg_lvl;
extern uint8_t dcp_type;

struct bnl_daemon_args{
    uint8_t ctrl_events_print;
    uint8_t raw_data_enable;
    uint8_t raw_data_print_rl; /*print ratelimit per second*/
    uint8_t stream_stats_print;
    uint8_t stream_stats_intvl;
    uint32_t run_time;
};

extern int bnl_daemon_handler(struct bnl_daemon_args *d_args);
/* One "daemon summary" line: what the daemon consumed from each ring. */
extern void bnl_daemon_summary(void);

#define TRACE_LOG(lvl, fmt, args...)   \
        do {\
            if (lvl >= dbg_lvl)      \
                printf("bnl_mon: " fmt, ## args);\
        } while(0)


#endif /* _BNL_MON_H_ */
