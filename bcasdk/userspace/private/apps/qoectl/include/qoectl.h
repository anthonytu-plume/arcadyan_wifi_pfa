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
#ifndef __QOECTL_H
#define __QOECTL_H

#include <pthread.h>
#include <types.h>
#include <list.h>

struct action;
struct global_state {
	int		argc;
	char		**argv;
	struct action	*action;
	int		cmd_argc;
	char		**cmd_argv;
	int		quit;
	/* flags */
	int		active;
	int		with_connections;
	int		verbose;
};

struct json_object;
struct ipc_request {
	const char		*cmd;
	u32			ref;
	struct json_object	*root;
	int			(*cb)(struct json_object *data, void *user);
	void			*user_data;
	pthread_cond_t		cond;
	struct list_head	node;
};

int ipc_init(void);
void ipc_exit(void);
void ipc_request_tables(void);

#define error(fmt, ...)		fprintf(stderr, "%s [%d]: " fmt, __func__, __LINE__, ##__VA_ARGS__)
#define err(fmt, ...)		error(fmt, ##__VA_ARGS__)
#define warn(fmt, ...)		//fprintf(stderr, "%s [%d]: " fmt, __func__, __LINE__, ##__VA_ARGS__)
#define notice(fmt, ...)	//fprintf(stderr, "%s [%d]: " fmt, __func__, __LINE__, ##__VA_ARGS__)
#define debug(fmt, ...)		//fprintf(stderr, "%s [%d]: " fmt, __func__, __LINE__, ##__VA_ARGS__)
#define trace(fmt, ...)		//fprintf(stderr, "%s [%d]: " fmt, __func__, __LINE__, ##__VA_ARGS__)

extern struct global_state state;

#endif /* __QOECTL_H */
