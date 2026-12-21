/******************************************************************************
 *
 * <:copyright-BRCM:2025:proprietary:standard
 *
 *    Copyright (c) 2025 Broadcom
 *    All Rights Reserved
 *
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 *  Except as expressly set forth in the Authorized License,
 *
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 *
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 *
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 *
 *****************************************************************************/
#ifndef _LOG_H
#define _LOG_H

#include <sys/time.h>

struct log_file {
	int		enabled;
	int		level;
	unsigned int	max_size;
	char		*path;
	FILE		*fp;
};

struct log_cfg {
	struct log_file	main;
};

/* logs */
void log_start(struct log_file *log);
void log_stop(struct log_file *log);
int log_init(void);
void log_exit(void);
void log_print(struct log_file *log, const char *fmt, ...);

#define print(fmt, ...)		__printf(0, fmt, ##__VA_ARGS__)
#define error(fmt, ...)		__printf(1, fmt, ##__VA_ARGS__)
#define warning(fmt, ...)	__printf(2, fmt, ##__VA_ARGS__)
#define notice(fmt, ...)	__printf(3, fmt, ##__VA_ARGS__)
#define info(fmt, ...)		__printf(4, fmt, ##__VA_ARGS__)
#define debug(fmt, ...)		__printf(5, fmt, ##__VA_ARGS__)
#define trace(fmt, ...)		__printf(6, fmt, ##__VA_ARGS__)
#define err(...)		error(__VA_ARGS__)
#define warn(...)		warning(__VA_ARGS__)
#define dbg(...)		debug(__VA_ARGS__)
#define print_cont(fmt, ...)	__printf_cont(0, fmt, ##__VA_ARGS__)
#define error_cont(fmt, ...)	__printf_cont(1, fmt, ##__VA_ARGS__)
#define warning_cont(fmt, ...)	__printf_cont(2, fmt, ##__VA_ARGS__)
#define notice_cont(fmt, ...)	__printf_cont(3, fmt, ##__VA_ARGS__)
#define info_cont(fmt, ...)	__printf_cont(4, fmt, ##__VA_ARGS__)
#define debug_cont(fmt, ...)	__printf_cont(5, fmt, ##__VA_ARGS__)
#define trace_cont(fmt, ...)	__printf_cont(6, fmt, ##__VA_ARGS__)
#define err_cont(...)		error_cont(__VA_ARGS__)
#define warn_cont(...)		warning_cont(__VA_ARGS__)
#define dbg_cont(...)		debug_cont(__VA_ARGS__)

#define __printf_cont(lvl, fmt, ...) \
	do { \
		if ((lvl) <= qoedcfg.log.main.level) \
			log_print(&qoedcfg.log.main, fmt, ##__VA_ARGS__); \
	} while (0)
#define __printf(lvl, fmt, ...) \
	do { \
		struct tm __tm_storage; \
		struct tm *__tm_info; \
		struct timeval __tv; \
		char __buf[256]; \
		\
		if ((lvl) > qoedcfg.log.main.level) \
			break; \
		gettimeofday(&__tv, NULL); \
		__tm_info = localtime_r(&__tv.tv_sec, &__tm_storage); \
		strftime(__buf, sizeof(__buf), "%T", __tm_info); \
		__printf_cont(lvl, "%s.%03ld|%s [%d]: " fmt, __buf, \
			      __tv.tv_usec / 1000, __func__, __LINE__, \
			      ##__VA_ARGS__); \
	} while (0)

#endif /* _LOG_H */
