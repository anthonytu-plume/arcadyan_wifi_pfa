/***********************************************************************
 *
 * Copyright (c) 2026  Broadcom
 * All Rights Reserved
 *
 * <:label-BRCM:2026:DUAL/GPL:standard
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

/*!\file bcm_classify_api.h
 * \brief Header file for Traffic Categorization messaging APIs.
 *
 * Provides generic IPC functions for publishing and receiving Broadcom Netlink
 * Classification messages (bcm-classification).
 */

#ifndef __BCM_CLASSIFY_API_H__
#define __BCM_CLASSIFY_API_H__

#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#include <netinet/in.h>
#include <linux/bcm_classify.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef union
{
    struct in_addr v4;
    struct in6_addr v6;
} bcm_classify_ip;

/* Ports are in host byte order here; the library converts to/from network
 * byte order on the wire (htons()/ntohs()), as netlink convention expects. */
struct bcm_classify_tuple
{
    bcm_classify_ip src_ip;
    bcm_classify_ip dst_ip;
    uint16_t src_port;
    uint16_t dst_port;
    uint8_t family;     /* AF_INET or AF_INET6, selects the bcm_classify_ip member */
    uint8_t proto;      /* IPPROTO_TCP or IPPROTO_UDP */
};

struct bcm_classify_dev_addr
{
    uint8_t family;     /* AF_INET or AF_INET6, selects the bcm_classify_ip member */
    bcm_classify_ip ip;
};

struct bcm_classify_dev
{
    uint64_t *device_id; /* Optional, NULL if not present */
    uint8_t *mac;        /* Optional, NULL if not present (6 bytes) */
    struct bcm_classify_dev_addr *addrs;
    size_t num_addrs;
};

struct bcm_classify_cdata
{
    const char *name;
    const void *payload;
    size_t payload_len;
};

struct bcm_db_entry
{
    const char *classifier;
    uint16_t type;
    uint32_t id;
    const char *name;
};

enum bcm_classify_msg_type {
    BCM_CLASSIFY_MSG_UNSPEC,
    BCM_CLASSIFY_MSG_TRAFFIC,
    BCM_CLASSIFY_MSG_DEV,
    BCM_CLASSIFY_MSG_DB
};

struct bcm_classify_msg
{
    enum cl_cmd cmd;
    enum bcm_classify_msg_type type;
    union {
        struct {
            struct bcm_classify_tuple tuple;
            struct bcm_classify_cdata cdata;
        } traffic;
        struct {
            struct bcm_classify_dev dev;
            struct bcm_classify_cdata cdata;
        } device;
        struct bcm_db_entry db;
    } data;
};

typedef void * bcm_classify_handle;

/* Callback function for receiving classification messages */
typedef void (*bcm_classify_receiver_cb_t)(struct bcm_classify_msg *msg, void *arg);

/* bcm-classify multicast groups, see bcm_cl_mcgrps[] in bcm_classify.c */
enum bcm_classify_grp {
    BCM_CLASSIFY_GRP_TRAFFIC,
    BCM_CLASSIFY_GRP_DEVICE,
    BCM_CLASSIFY_GRP_DB,
    BCM_CLASSIFY_GRP_MAX
};

/* Bit for group `grp` in the `groups` bitmask bcm_classify_receiver_init() takes,
 * e.g. BCM_CLASSIFY_GRP_BIT(BCM_CLASSIFY_GRP_TRAFFIC) | BCM_CLASSIFY_GRP_BIT(BCM_CLASSIFY_GRP_DB). */
#define BCM_CLASSIFY_GRP_BIT(grp) (1u << (grp))

/*
 * Receiver IPC APIs
 *
 * Only messages from the kernel or delivered through a joined bcm-classify
 * multicast group are passed to cb (publishing to a group needs CAP_NET_ADMIN).
 *
 * The receiver does not depend on any publisher being present: publishers
 * may start, stop or restart at any time. Socket failures are recovered
 * internally.
 *
 * bcm_classify_process_msg() blocks, dispatching messages to cb, and returns only
 * after bcm_classify_receiver_stop(). When it runs in a worker thread, call stop,
 * join the thread, then bcm_classify_receiver_disconnect() to free the handle.
 *
 * Handles are independent: bcm_classify_process_msg() may run concurrently on
 * different handles (e.g. one per classifier), each on its own thread, and
 * each handle's callback runs on that handle's thread. It must not be called
 * concurrently on the same handle, and state shared between callbacks is the
 * caller's to protect.
 */
bcm_classify_handle bcm_classify_receiver_init(unsigned int groups, bcm_classify_receiver_cb_t cb, void *cb_arg);
void bcm_classify_process_msg(bcm_classify_handle handle);
void bcm_classify_receiver_stop(bcm_classify_handle handle);
void bcm_classify_receiver_disconnect(bcm_classify_handle handle);

/*
 * Ask whichever publisher owns `classifier` to resend its db entries (a
 * CL_CMD_DB_GET request on the db group, filtered by classifier and type).
 * Publishing to a group needs CAP_NET_ADMIN, same as any other
 * bcm-classify send.
 *
 * db entries are only ever pushed once, when a publisher first connects,
 * so a listener that starts or reconnects afterwards has no other way to
 * learn them. A publisher answers this by resending its own db entries,
 * provided it also runs a receiver listening for it (groups includes
 * BCM_CLASSIFY_GRP_BIT(BCM_CLASSIFY_GRP_DB)) and checks incoming messages for
 * msg->cmd == CL_CMD_DB_GET.
 *
 * `handle` must be a receiver handle (from bcm_classify_receiver_init() with
 * BCM_CLASSIFY_GRP_BIT(BCM_CLASSIFY_GRP_DB) in `groups`) that has not yet started
 * bcm_classify_process_msg() in another thread: this reuses the receiver's own
 * socket to send, which is only safe while nothing else is concurrently
 * using it.
 */
int bcm_classify_request_db_resync(bcm_classify_handle handle, const char *classifier, uint16_t type);

/* Sender IPC APIs */
bcm_classify_handle bcm_classify_sender_init(void);
int bcm_classify_send_traffic_class(bcm_classify_handle handle, struct bcm_classify_tuple *tuple, struct bcm_classify_cdata *cdata);
int bcm_classify_send_dev_class(bcm_classify_handle handle, struct bcm_classify_dev *dev, struct bcm_classify_cdata *cdata);
int bcm_classify_send_db_entry(bcm_classify_handle handle, struct bcm_db_entry *entry);
void bcm_classify_sender_disconnect(bcm_classify_handle handle);

#ifdef __cplusplus
}
#endif

#endif /* __BCM_CLASSIFY_API_H__ */
