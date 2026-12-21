/*
   Copyright (c) 2025 Broadcom Corporation
   All Rights Reserved

<:label-BRCM:2025:DUAL/GPL:standard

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

#ifndef _LINUX_SERDES_VI_COMM_H
#define _LINUX_SERDES_VI_COMM_H

#include <linux/types.h>

#define SERDES_MAX_ARGS 8
#define SERDES_MAX_RET_VALS 8
#define SERDES_JOB_NAME_LEN 64

/* Netlink groups */
#define NETLINK_SERDES_VI_GROUP 29

/* Flags for serdes_vi_msg */
#define SERDES_FLAG_ASYNC (1 << 0)  /* Message is asynchronous, no reply expected */
#define SERDES_FLAG_DRAIN (1 << 1)  /* Drain/barrier message - ACK immediately without running job */

/**
 * struct serdes_vi_msg - Structured message for SerDes VI communication
 * @job_name: Name of the job file (e.g., "init_sgb_reset.job")
 * @seq_num: Sequence number to match requests with responses
 * @flags: Message flags (SERDES_FLAG_ASYNC, etc.)
 * @status: Return status (0 = success, negative = error)
 * @args: Arguments for the job (up to 8 u32 values)
 * @ret_vals: Return values from the job (up to 8 u32 values)
 */
struct serdes_vi_msg {
	char job_name[SERDES_JOB_NAME_LEN];
	__u32 seq_num;
	__u32 flags;
	__u32 status;
	__u32 args[SERDES_MAX_ARGS];
	__u32 ret_vals[SERDES_MAX_RET_VALS];
};

#ifdef __KERNEL__
/* Kernel API for SerDes VI communication */

/* Synchronous API - blocks until completion. MUST be called from process context only. */
int serdes_vi_call_sync(struct serdes_vi_msg *msg, struct serdes_vi_msg *response);
/* Asynchronous API - fire-and-forget, safe from ANY context (ISR/tasklet/process). */
int serdes_vi_call_async(struct serdes_vi_msg *msg);


void serdes_vi_start(void);
int serdes_vi_stop(void);
#endif /* __KERNEL__ */

#endif /* _LINUX_SERDES_VI_COMM_H */
