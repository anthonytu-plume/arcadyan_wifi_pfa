/******************************************************************************
 *
 * <:copyright-BRCM:2024:proprietary:standard
 *
 *    Copyright (c) 2024 Broadcom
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
#ifndef __QOED_LOCAL_H
#define __QOED_LOCAL_H

#include <pthread.h>
#include <signal.h>
#include <string.h>
#include <linux/kqoe.h>
#include <list.h>
#include <tables.h>
#include <log.h>
#include <locks.h>
#include <refcount.h>

#define POLL_TIMEOUT_MS		100
#define PID_FILE_PATH		"/var/run/qoed.pid"

#define CT_RCV_BUF_SIZE		(8  * 1024 * 1024)
#define CT_SND_BUF_SIZE		(32 * 1024)
#define IPC_LISTEN_LIMIT	4
#define NDI_RCV_BUF_SIZE	(1024 * 1024)
#define NDI_SND_BUF_SIZE	(32 * 1024)
#define WS_MAX_JSON_BUFFER	65536

#define MIN_SVC_INTERVAL_MS	5
#define MAX_SVC_INTERVAL_MS	50

struct qoed_config {
	int			ds_qos_enabled;
	int			foreground;
	struct log_cfg		log;
	unsigned int		test_classifier;   /* --test-classifier: synthetic dst_port classifier */
};

struct qoed_runtime {
	char			*mlo_force_intf;
	unsigned int		boot_id;
	volatile sig_atomic_t	quit;
};

struct qos_group {
	int			id;
	struct qos_rule		*rule;
	struct qos_queue	*queue;
	struct bw		bw;
	int			type;
};

struct qos_queue {
	u8		dir;
	u16		id;
	struct bw	bw;
	u32		status;
	int		needs_update;
};

struct qos_cfg_dir {
	u8			dir;
	u8			num_queues;
	u32			def;
	u32			bypass;
	struct qos_queue	*queues;
	struct bw		bw;
	struct qos_group	*groups;
	int			needs_update;
};

enum qoscfg_bits {
	QOSCFG_BW_AVAILABLE_BIT,
	QOSCFG_BW_DEFAULT_BIT,
	QOSCFG_RULES_TABLE_BIT,
};

struct qos_config {
	u64			bw_available;
	u64			bw_default;
	char			*rules_table;

	struct qos_cfg_dir	us;
	struct qos_cfg_dir	ds;

	unsigned long		__set_mask;
};

enum qos_event_id {
	EVT_TI_MATCH,
	EVT_TI_MATCH_ALL,
	EVT_TI_RESORT,
	EVT_TI_REGROUP,
	EVT_TI_PROGRAM,
	EVT_CT_PROGRAM,

	EVT_MAX
};

struct event_inst {
	int			fd;
	int			(*handler)(struct event_inst *inst);
	void			*data;
	unsigned int		flags;
	struct list_head	node;
	struct refcount		refcount;
};

enum event_flags {
	EVENT_READ_ON_WAKE = (1 << 0),
};

extern pthread_mutex_t qos_lock;
extern struct qoed_config qoedcfg;
extern struct qoed_runtime qoedrt;
extern struct qos_config qoscfg;
extern struct qos_rule *catchall;

/* events */
int events_init(void);
void events_exit(void);
struct event_inst *event_create_interval(int clockid, int clockflags,
					 u64 sec, long nsec,
					 int (*cb)(struct event_inst *inst),
					 void *data);
struct event_inst *event_alloc(int fd, int (*cb)(struct event_inst *inst),
			       void *data, unsigned int flags);
void event_free(struct event_inst *inst);
int event_register(struct event_inst *inst);
int event_deregister(struct event_inst *inst);
DECLARE_OB_REFCOUNT(event_inst, struct event_inst);

/* ipc */
struct ipc_tx_msg;
struct ipc_client;
struct json_object;
struct timespec;

extern u64 stats_epoch;

int ipc_init(void);
void ipc_exit(void);
void ipc_rx_msg(struct ipc_client *client, char *data);
int ipc_tx_msg(struct ipc_client *c, const char *msg);
struct ipc_tx_msg *ipc_tx_msg_alloc(struct ipc_client *c);
int ipc_tx_msg_append(struct ipc_tx_msg *m, const void *data, size_t len);
void ipc_tx_msg_complete(struct ipc_tx_msg *r);
void ipc_tx_msg_cancel(struct ipc_tx_msg *r);
struct json_object *init_event(const char *name, struct timespec *ts);
void publish_subscription_event(struct ipc_client *client);
void publish_notification(struct ipc_client *client, int duration,
			  char *title, char *group, struct json_object *ref,
			  char *fmt, ...);
void publish_event_rule_event(struct ipc_client *client, int type, int action,
			      void *data, struct event_rule_matcher *m);
void broadcast_event(struct json_object *ob);

/* ws */
int ws_tx_message(struct ipc_client *client, const char *msg);
int ws_init(void);
void ws_exit(void);

/* telemetry */
struct histogram;

void client_add_telemetry_item(struct ipc_client *client, int type,
			       void *data);
void client_delete_telemetry_item(struct ipc_client *client,
				  struct telemetry_item *item);
void telemetry_add_conntrack(struct conntrack *ct);
void client_delete_telemetry(struct ipc_client *client);
struct json_object *json_object_new_histogram(struct histogram *hist);
int telemetry_init(void);
void telemetry_exit(void);

/* wl */
void llapi_ti_updated(struct traffic_inst *ti);
int llapi_add_conntrack(struct conntrack *ct);
void llapi_update_conntrack(struct conntrack *ct);
void llapi_delete_conntrack(struct conntrack *ct);
int wl_set_mlo(struct interface *intf);
int wl_get_band(struct interface *intf);
const char *wl_get_band_name(int band);
struct json_object *json_object_new_wifi_interface_ids(void);
struct json_object *json_object_new_wl_intf_info(struct interface *intf);

/* interfaces */
int interfaces_init(void);
void interfaces_exit(void);

/* qos */
struct qoed_event;

void qos_print_help(void);
int qos_queue_event(unsigned int evt, void *data);
int qos_init(int argc, char *argv[]);
void qos_exit(void);

int qos_parse_rules(char *filename);

int conntrack_resync(void);
int conntrack_refill(void);
int conntrack_program(struct conntrack *ct);
int conntrack_init(void);
void conntrack_exit(void);

int ndi_init(void);
void ndi_exit(void);

int kqoe_set_queue(struct qos_queue *q);
int kqoe_set_config(struct qos_cfg_dir *c);
int kqoe_init(void);
void kqoe_exit(void);

int netlink_init(void);
void netlink_exit(void);

#endif /* __QOED_LOCAL_H */
