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
#include <arpa/inet.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <json-c/json.h>
#include <qoed.h>
#include <qoectl.h>
#include <tables.h>
#include <util.h>

/* --- constants and defines --- */
#define POLL_TIMEOUT_MS		100
#define RLEN_SIZE_INC		(4 * 4096)
#define DEBUG_JSON_RX		0

/* --- types --- */
struct ipc_client {
	int			fd;
	char			*buf;
	int			alloc_len;
	int			cur;
	struct list_head	write_queue;
	pthread_mutex_t		lock;
};

struct ipc_tx_msg {
	struct ipc_client	*client;
	void			*buf;
	unsigned int		buflen;
	unsigned int		cur;
	unsigned int		len;
	struct list_head	node;
};

/* --- variables --- */
static pthread_t ipc_tid;
static int epfd = -1;
static struct ipc_client *client;
static u32 global_request_ref;

static LIST_HEAD(requests);
static pthread_mutex_t req_lock = PTHREAD_MUTEX_INITIALIZER;

/* --- functions --- */
static struct ipc_tx_msg *ipc_tx_msg_alloc(struct ipc_client *client)
{
	struct ipc_tx_msg *m;

	m		= zalloc(sizeof(*m));
	m->client	= client;
	m->cur		= sizeof(struct qoed_cmd);
	m->buflen	= RLEN_SIZE_INC;
	m->buf		= zalloc(m->buflen);
	if (!m->buf) {
		perror("allocating ipc request buffer");
		goto err_free;
	}

	INIT_LIST_HEAD(&m->node);
	return m;

err_free:
	free(m);
	return NULL;
}

static int ipc_tx_msg_append(struct ipc_tx_msg *m, const void *data, int len)
{
	char *buf;
	int  ret;

	if (m->buflen < (m->cur + len)) {
		void *new;

		m->buflen += ((len / RLEN_SIZE_INC) + 1) * RLEN_SIZE_INC;
		new = realloc(m->buf, m->buflen);
		if (!new) {
			perror("reallocating ipc request buffer");
			return -ENOMEM;
		}
		m->buf = new;
	}

	buf = m->buf;

	ret = memcpy_s(&buf[m->cur], m->buflen - m->cur, data, len);
	m->cur += len;
	return ret;
}

static void ipc_tx_msg_complete(struct ipc_tx_msg *m)
{
	struct qoed_cmd *cmd = m->buf;

	cmd->len = m->cur - sizeof(*cmd);
	m->len = m->cur;
	m->cur = 0;

	pthread_mutex_lock(&client->lock);
	list_add_tail(&m->node, &m->client->write_queue);
	pthread_mutex_unlock(&client->lock);
}

static void ipc_tx_msg_cancel(struct ipc_tx_msg *m)
{
	free(m->buf);
	free(m);
}

int ipc_tx_msg(struct ipc_client *client, const char *msg)
{
	struct ipc_tx_msg *m;
	int ret;

	m = ipc_tx_msg_alloc(client);
	if (!m)
		return -ENOMEM;

	ret = ipc_tx_msg_append(m, msg, strlen(msg) + 1);
	if (ret)
		ipc_tx_msg_cancel(m);
	else
		ipc_tx_msg_complete(m);

	return ret;
}

void ipc_rx_msg(struct ipc_client *client, char *data)
{
	struct json_object *j, *ref_obj;
	struct ipc_request *req;
	u32 ref;

	j = json_tokener_parse(data);
	if (!j) {
		warn("failed to parse JSON response\n");
		return;
	}

	if (DEBUG_JSON_RX) {
		trace("%s\n",
		      json_object_to_json_string_ext(j, JSON_C_TO_STRING_PRETTY));
	}

	if (!json_object_object_get_ex(j, "ref", &ref_obj)) {
		warn("response missing reference ID\n");
		json_object_put(j);
		return;
	}

	ref = json_object_get_int(ref_obj);
	debug("received response for ref %u\n", ref);

	list_for_each_entry(req, &requests, node) {
		if (req->ref != ref)
			continue;

		if (req->cb)
			req->cb(j, req->user_data);

		/* note - the request condition is locked by the client lock */
		pthread_cond_signal(&req->cond);

		break;
	}

	json_object_put(j);
}

static int ipc_client_write(struct ipc_client *client)
{
	struct ipc_tx_msg *m;
	char *buf;
	int ret;

	if (list_empty(&client->write_queue))
		return 0;

	m	= list_first_entry(&client->write_queue,
				   struct ipc_tx_msg, node);
	buf	= m->buf;
	ret	= write(client->fd, &buf[m->cur], m->len - m->cur);
	if (ret < 0) {
		if (errno == EWOULDBLOCK || errno == EAGAIN)
			return 0;
		return ret;
	}
	m->cur	+= ret;

	if (m->cur == m->len) {
		list_del(&m->node);
		free(m->buf);
		free(m);
	}
	return 0;
}

static int ipc_client_read(struct ipc_client *client)
{
	struct qoed_cmd *cmd;
	int ret;

	if (!client->buf) {
		client->alloc_len = sizeof(*cmd);
		client->buf = zalloc(client->alloc_len);
	}

	cmd = (void *)client->buf;

	ret = read(client->fd, &client->buf[client->cur],
		   client->alloc_len - client->cur);
	trace("client %d reading: %d\n", client->fd, ret);
	if (!ret)
		return -1;
	if (ret < 0) {
		if (errno == EWOULDBLOCK || errno == EAGAIN)
			return 0;
		perror("read");
		return ret;
	}

	client->cur += ret;
	trace("cur %d\n", client->cur);
	/* keep reading until we have received the whole message */
	if (client->cur < sizeof(*cmd))
		return 0;

	trace("cmd->len %d\n", cmd->len);
	if (client->alloc_len != (cmd->len + sizeof(*cmd))) {
		client->alloc_len = cmd->len + sizeof(*cmd);
		client->buf = realloc(client->buf, client->alloc_len);
	}
	if (client->cur < client->alloc_len)
		return 0;

	/* handle the command and free the buffers */
	ipc_rx_msg(client, cmd->data);

	free(client->buf);
	client->buf = NULL;
	client->alloc_len = 0;
	client->cur = 0;

	return 0;
}

static void *ipc_thread(void *d)
{
	struct epoll_event ev;
	int ret;

	while (!state.quit) {
		ret = epoll_wait(epfd, &ev, 1, POLL_TIMEOUT_MS);
		if (ret == 0)
			continue;
		if (ret < 0) {
			if (errno == EINTR)
				continue;
			printf("epoll wait failure errno %d ret %s\n", errno,
			       strerror(ret));
			break;
		}

		pthread_mutex_lock(&client->lock);

		if (ev.events & EPOLLOUT)
			ipc_client_write(client);
		if (ev.events & EPOLLIN)
			ipc_client_read(client);
		if (ev.events & EPOLLERR)
			printf("error on fd %d:", ev.data.fd);
		if (ev.events & EPOLLHUP) {
			debug("closing client socket %d\n", ev.data.fd);
			epoll_ctl(epfd, EPOLL_CTL_DEL, ev.data.fd, NULL);
			close(ev.data.fd);
		}

		pthread_mutex_unlock(&client->lock);
	}

	return NULL;
}

int ipc_init(void)
{
	struct sockaddr_un addr = {0};
	struct epoll_event ev;
	int err = -ENOMEM;

	client = zalloc(sizeof(*client));
	if (!client)
		goto err;
	INIT_LIST_HEAD(&client->write_queue);
	pthread_mutex_init(&client->lock, NULL);

	client->fd = socket(AF_UNIX, SOCK_STREAM, 0);
	if (client->fd < 0) {
		perror("socket");
		err = client->fd;
		goto err_free_client;
	}

	strcpy(addr.sun_path, QOED_SERVER_PATH);
	addr.sun_family = AF_UNIX;
	err = connect(client->fd, &addr, sizeof(addr));
	if (err < 0) {
		if (errno == ECONNREFUSED) {
			printf("Cannot connect to qoed. Is it running?\n");
		} else {
			printf("Failed to connect to qoed: %s\n",
			       strerror(errno));
		}
		goto err_disconnect;
	}

	epfd = epoll_create1(0);
	if (epfd == -1) {
		printf("epoll_create errno %d\n", errno);
		err = -1;
		goto err_disconnect;
	}

	/* register with epoll */
	ev.events = EPOLLIN | EPOLLOUT;
	ev.data.ptr = client;

	err = epoll_ctl(epfd, EPOLL_CTL_ADD, client->fd, &ev);
	if (err) {
		err("unable to add JSON server socket to epoll\n");
		goto err_disconnect;
	}

	err = pthread_create(&ipc_tid, NULL, &ipc_thread, NULL);
	if (err) {
		perror("pthread_create");
		goto err_clean_epoll;
	}

	return 0;

err_clean_epoll:
	epoll_ctl(epfd, EPOLL_CTL_DEL, client->fd, NULL);
	close(epfd);
	epfd = -1;
err_disconnect:
	close(client->fd);
err_free_client:
	free(client);
err:
	return err;
}

void ipc_exit(void)
{
	struct ipc_request *req, *tmp;

	debug("waiting for ipc...\n");
	if (ipc_tid)
		pthread_join(ipc_tid, NULL);

	pthread_mutex_lock(&req_lock);
	list_for_each_entry_safe(req, tmp, &requests, node) {
		list_del(&req->node);
		free(req);
	}
	pthread_mutex_unlock(&req_lock);
}

/* requests */
int ipc_send_request_async(const char *cmd, struct json_object *data,
			   int (*cb)(struct json_object *ob, void *user_data),
			   void *user_data)
{
	struct ipc_request *req;
	const char *msg;
	int ret;

	if (!client) {
		warn("IPC client not initialized\n");
		return -EPERM;
	}

	req = zalloc(sizeof(*req));
	if (!req) {
		warn("failed to create pending request\n");
		return -ENOMEM;
	}
	req->cmd = cmd;
	req->ref = global_request_ref++;
	req->cb = cb;
	req->user_data = user_data;

	/* create JSON request */
	req->root = json_object_new_object();
	json_object_object_add(req->root, "cmd",
			       json_object_new_string(cmd));
	json_object_object_add(req->root, "ref",
			       json_object_new_int(req->ref));
	if (data)
		json_object_object_add(req->root, "data", data);

	/* append request to tx queue */
	pthread_mutex_lock(&req_lock);
	list_add_tail(&req->node, &requests);
	pthread_mutex_unlock(&req_lock);

	msg = json_object_to_json_string(req->root);
	ret = ipc_tx_msg(client, msg);
	if (ret) {
		warn("failed to send request\n");
		goto cancel_request;
	}

	json_object_put(req->root);

	return 0;

cancel_request:
	pthread_mutex_lock(&req_lock);
	list_del(&req->node);
	pthread_mutex_unlock(&req_lock);

	json_object_put(req->root);
	free(req);

	return ret;
}

/* JSON parsing helpers */
static int parse_stats_dir(struct json_object *obj, struct stats_dir *stats)
{
	struct json_object *val;

	if (!obj || !stats)
		return -EINVAL;

	if (json_object_object_get_ex(obj, "b", &val))
		stats->bytes = json_object_get_int64(val);
	if (json_object_object_get_ex(obj, "p", &val))
		stats->pkts = json_object_get_int64(val);

	return 0;
}

static void parse_stats(struct json_object *obj, struct stats *stats)
{
	struct json_object *val;

	if (!obj || !stats)
		return;

	if (json_object_object_get_ex(obj, "us", &val))
		parse_stats_dir(val, &stats->us);
	if (json_object_object_get_ex(obj, "ds", &val))
		parse_stats_dir(val, &stats->ds);
	if (json_object_object_get_ex(obj, "orig", &val))
		parse_stats_dir(val, &stats->orig);
	if (json_object_object_get_ex(obj, "repl", &val))
		parse_stats_dir(val, &stats->repl);
}

static void parse_classification(const char *classifier,
				 struct json_object *obj,
				 struct list_head *list)
{
	struct classification *ct;

	if (!obj || !list)
		return;

	json_object_object_foreach(obj, key, val) {
		ct = zalloc(sizeof(*ct));
		if (!ct)
			continue;

		ct->classifier = strdup(classifier);
		ct->key = strdup(key);
		ct->id = json_object_get_int64(val);
		INIT_LIST_HEAD(&ct->node);
		list_add_tail(&ct->node, list);
	}
}

static void parse_device_dpi(struct json_object *obj, struct device_dpi *dpi)
{
	struct json_object *val;

	if (!obj || !dpi)
		return;

	if (json_object_object_get_ex(obj, "id", &val))
		dpi->id = (u32)json_object_get_int(val);
	if (json_object_object_get_ex(obj, "category", &val))
		dpi->category = (u16)json_object_get_int(val);
	if (json_object_object_get_ex(obj, "family", &val))
		dpi->family = (u16)json_object_get_int(val);
	if (json_object_object_get_ex(obj, "os", &val))
		dpi->os = (u16)json_object_get_int(val);
	if (json_object_object_get_ex(obj, "os_class", &val))
		dpi->os_class = (u16)json_object_get_int(val);
	if (json_object_object_get_ex(obj, "vendor", &val))
		dpi->vendor = (u16)json_object_get_int(val);
}

static void parse_mac_address(const char *str, u8 *mac)
{
	if (!str)
		return;

	if (ptomac(str, mac)) {
		warn("could not parse mac: %s\n", str);
		return;
	}
}

static void parse_device(struct json_object *obj)
{
	struct json_object *val;
	struct device *dev;
	const char *str;

	if (!obj)
		return;

	if (!json_object_object_get_ex(obj, "id", &val)) {
		warn("device object has no id\n");
		return;
	}

	dev = find_or_alloc_device(json_object_get_int64(val));
	if (!dev)
		return;

	if (json_object_object_get_ex(obj, "mac", &val))
		parse_mac_address(json_object_get_string(val), dev->mac);

	if (json_object_object_get_ex(obj, "intf", &val)) {
		str = json_object_get_string(val);
		if (str) {
			free(dev->intf);
			dev->intf = strdup(str);
		}
	}

	if (json_object_object_get_ex(obj, "hostname", &val)) {
		str = json_object_get_string(val);
		if (str) {
			free(dev->hostname);
			dev->hostname = strdup(str);
		}
	}

	if (json_object_object_get_ex(obj, "dpi", &val))
		parse_device_dpi(val, &dev->dpi);

	if (json_object_object_get_ex(obj, "stats", &val))
		parse_stats(val, &dev->stats);
}

static void parse_traffic_qos(struct json_object *obj, struct traffic_qos *qos)
{
	struct json_object *val;

	if (!obj || !qos)
		return;

	if (json_object_object_get_ex(obj, "ds_queue", &val))
		qos->queue = json_object_get_int(val);
	if (json_object_object_get_ex(obj, "eg_prio", &val))
		qos->eg_prio = json_object_get_int(val);
	if (json_object_object_get_ex(obj, "dscp", &val))
		qos->dscp = json_object_get_int(val);
	if (json_object_object_get_ex(obj, "svc_interval", &val))
		qos->svc_interval = json_object_get_int(val);
	if (json_object_object_get_ex(obj, "data_rate", &val))
		qos->data_rate = json_object_get_int(val);
}

static void parse_dpi_app(struct json_object *obj, struct dpi_app *dpi)
{
	struct json_object *val;

	if (!obj || !dpi)
		return;

	if (json_object_object_get_ex(obj, "app_id", &val))
		dpi->id = (u32)json_object_get_int(val);
	if (json_object_object_get_ex(obj, "app_cat", &val))
		dpi->category = (u16)json_object_get_int(val);
}

static void parse_tcaml(struct json_object *obj, struct tcaml *tcaml)
{
	struct json_object *val;

	if (!obj || !tcaml)
		return;

	if (json_object_object_get_ex(obj, "category", &val))
		tcaml->cat_id = json_object_get_int(val);
}

static void parse_traffic_instance(struct json_object *obj)
{
	struct json_object *id;
	struct traffic_inst *ti;

	if (!obj)
		return;

	if (!json_object_object_get_ex(obj, "id", &id)) {
		warn("traffic instance has no id\n");
		return;
	}

	ti = find_or_alloc_traffic_inst(json_object_get_int64(id));
	if (!ti)
		return;

	json_object_object_foreach(obj, key, val) {
		if (!strcmp_nulls(key, "device")) {
			ti->dev = json_object_get_int64(val);
		} else if (!strcmp_nulls(key, "interface")) {
			ti->intf = json_object_get_int64(val);
		} else if (!strcmp_nulls(key, "is_active")) {
			/* ignore */
		} else if (!strcmp_nulls(key, "llapi")) {
			/* ignore */
		} else if (!strcmp_nulls(key, "qos")) {
			parse_traffic_qos(val, &ti->qos);
		} else if (!strcmp_nulls(key, "stats")) {
			parse_stats(val, &ti->stats);
		} else if (json_object_object_get_ex(obj, "dpi", &val)) {
			parse_dpi_app(val, &ti->dpi);
		} else if (json_object_object_get_ex(obj, "tcaml", &val)) {
			parse_tcaml(val, &ti->tcaml);
		} else {
			/* assume everything else is a classifier */
			parse_classification(key, val, &ti->classifications);
		}
	}
}

static int parse_ct_tuple(struct json_object *obj, struct ct_tuple *tuple)
{
	struct json_object *l3, *l4, *val;

	if (!obj || !tuple)
		return -EINVAL;

	if (json_object_object_get_ex(obj, "l3", &l3)) {
		int version = 0;
		const char *str;

		if (json_object_object_get_ex(l3, "version", &val))
			version = json_object_get_int(val);

		/* note - for backwards compatibility, the family was passed as
		 * version. Eventually this needs to unify, but for now we can
		 * assume the value will be either AF_INET/AF_INET6, or 4 or 6.
		 */
		if (version == 4 || version == 2) {
			tuple->family = AF_INET;
		} else if (version == 6 || version == 10) {
			tuple->family = AF_INET6;
		} else {
			warn("l3 tuple version is neither 4 nor 6: %s\n",
			     json_object_to_json_string(obj));
			return 1;
		}

		if (json_object_object_get_ex(l3, "src", &val)) {
			str = json_object_get_string(val);
			if (inet_pton(tuple->family, str, &tuple->src.ip) <= 0)
				warn("invalid src ip: %s\n", str);
		}
		if (json_object_object_get_ex(l3, "dst", &val)) {
			str = json_object_get_string(val);
			if (inet_pton(tuple->family, str, &tuple->dst.ip) <= 0)
				warn("invalid dst ip: %s\n", str);
		}
	}

	if (json_object_object_get_ex(obj, "l4", &l4)) {
		if (json_object_object_get_ex(l4, "proto", &val))
			tuple->proto = (u8)json_object_get_int(val);
		if (json_object_object_get_ex(l4, "src", &val))
			tuple->src.port = (u16)json_object_get_int(val);
		if (json_object_object_get_ex(l4, "dst", &val))
			tuple->dst.port = (u16)json_object_get_int(val);
	}

	return 0;
}

static int parse_ct_qos(struct json_object *obj, struct ct_qos *qos)
{
	struct json_object *val;

	if (!obj || !qos)
		return -EINVAL;

	if (json_object_object_get_ex(obj, "queue", &val)) {
		qos->queue = json_object_get_int(val);
		if (qos->queue == ((u16)-1))
			qos->queue = -1;
	}
	if (json_object_object_get_ex(obj, "eg_prio", &val))
		qos->eg_prio = (u8)json_object_get_int(val);
	if (json_object_object_get_ex(obj, "dscp", &val))
		qos->dscp = (u8)json_object_get_int(val);
	if (json_object_object_get_ex(obj, "in_tid", &val))
		qos->in_tid = (u8)json_object_get_int(val);
	if (json_object_object_get_ex(obj, "eg_tid", &val))
		qos->eg_tid = (u8)json_object_get_int(val);

	return 0;
}

static int parse_ct_dir(struct json_object *obj, struct ct_dir *cd)
{
	struct json_object *val;
	int ret = 0;

	if (!obj || !cd)
		return -EINVAL;

	if (json_object_object_get_ex(obj, "tuple", &val))
		ret |= parse_ct_tuple(val, &cd->tuple);
	if (json_object_object_get_ex(obj, "interface", &val))
		cd->interface = json_object_get_int64(val);
	if (json_object_object_get_ex(obj, "qos", &val))
		ret |= parse_ct_qos(val, &cd->qos);
	if (json_object_object_get_ex(obj, "stats", &val))
		ret |= parse_stats_dir(val, &cd->stats);

	return ret;
}

static void parse_connection(struct json_object *obj)
{
	struct json_object *val;
	struct connection *ct;
	int ret = 0;

	if (!obj)
		return;

	if (!json_object_object_get_ex(obj, "id", &val)) {
		warn("connection has no id\n");
		return;
	}

	ct = find_or_alloc_connection(json_object_get_int64(val));
	if (!ct)
		return;

	if (json_object_object_get_ex(obj, "device", &val))
		ct->device = json_object_get_int64(val);
	if (json_object_object_get_ex(obj, "traffic_instance", &val))
		ct->traffic_instance = json_object_get_int64(val);
	if (json_object_object_get_ex(obj, "flags", &val))
		ct->flags = json_object_get_int(val);
	if (json_object_object_get_ex(obj, "orig", &val))
		ret |= parse_ct_dir(val, &ct->orig);
	if (json_object_object_get_ex(obj, "repl", &val))
		ret |= parse_ct_dir(val, &ct->repl);

	if (ret)
		delete_connection(ct);
}

static void parse_system_cfg_response(struct json_object *response)
{
	struct json_object *data;

	if (!json_object_object_get_ex(response, "data", &data)) {
		warn("no data found in system object!\n");
		return;
	}

	if (!json_object_object_get_ex(data, "support", &data)) {
		warn("no support found in data object\n");
		return;
	}

	json_object_object_foreach(data, classifier, val) {
		struct classifier *entry;

		trace("classifier %s, val %s\n", classifier,
		      json_object_to_json_string(val));

		if (!json_object_get_boolean(val))
			continue;

		entry = zalloc(sizeof(*entry));
		entry->name = strdup(classifier);
		INIT_LIST_HEAD(&entry->node);
		list_add_tail(&entry->node, &system_cfg.supported_classifiers);

		/* legacy */
		if (strcmp_nulls(classifier, "dpi") == 0)
			system_cfg.dpi_supported = true;
		else if (strcmp_nulls(classifier, "tcaml") == 0)
			system_cfg.tcaml_supported = true;
	}
}

static void parse_db_entry(const char *classifier, const char *key,
			   struct json_object *entry)
{
	struct json_object *val;
	const char *name;
	u64 id;

	if (!json_object_object_get_ex(entry, "id", &val)) {
		warn("object \"%s\" has no id\n",
		     json_object_to_json_string(entry));
		return;
	}
	id = json_object_get_int64(val);

	if (!json_object_object_get_ex(entry, "name", &val)) {
		warn("object \"%s\" has no name\n",
		     json_object_to_json_string(entry));
		return;
	}
	name = json_object_get_string(val);

	/* add db entry */
	find_or_alloc_db_entry(classifier, key, id, name);
}

static void parse_db_response(struct json_object *response)
{
	struct json_object *data;

	if (!json_object_object_get_ex(response, "data", &data)) {
		warn("get_db: no data in response\n");
		return;
	}

	json_object_object_foreach(data, classifier, db) {
		trace("classifier %s\n", classifier);
		json_object_object_foreach(db, key, list) {
			int i;

			if (!json_object_is_type(list, json_type_array)) {
				warn("classifier %s key %s \"%s\" is not an array!\n",
				     classifier, key,
				     json_object_to_json_string(list));
				continue;
			}

			for (i = 0; i < json_object_array_length(list); i++) {
				struct json_object *entry =
					json_object_array_get_idx(list, i);

				if (!entry)
					continue;

				parse_db_entry(classifier, key, entry);
			}
		}
	}
}

static void parse_devices_response(struct json_object *response)
{
	struct json_object *data;
	int i;

	if (!json_object_object_get_ex(response, "data", &data)) {
		warn("get_devices: no data in response\n");
		return;
	}

	if (!json_object_is_type(data, json_type_array)) {
		warn("get_devices: data is not an array\n");
		return;
	}

	for (i = 0; i < json_object_array_length(data); i++)
		parse_device(json_object_array_get_idx(data, i));
}

static void parse_traffic_instances_response(struct json_object *response)
{
	struct json_object *data;
	int i;

	if (!json_object_object_get_ex(response, "data", &data)) {
		warn("get_traffic_instances: no data in response\n");
		return;
	}

	if (!json_object_is_type(data, json_type_array)) {
		warn("get_traffic_instances: data is not an array\n");
		return;
	}

	for (i = 0; i < json_object_array_length(data); i++)
		parse_traffic_instance(json_object_array_get_idx(data, i));
}

static void parse_connections_response(struct json_object *response)
{
	struct json_object *data;
	int i;

	if (!json_object_object_get_ex(response, "data", &data)) {
		warn("get_connections: no data in response\n");
		return;
	}

	if (!json_object_is_type(data, json_type_array)) {
		warn("get_connections: data is not an array\n");
		return;
	}

	for (i = 0; i < json_object_array_length(data); i++)
		parse_connection(json_object_array_get_idx(data, i));
}

struct grouped_reqs {
	int		count;
	pthread_cond_t	cond;
	pthread_mutex_t	lock;
};

struct dump_req {
	struct grouped_reqs	*group;
	void			(*cb)(struct json_object *ob);
};

static int __dump_req_cb(struct json_object *ob, void *user_data)
{
	struct dump_req *req = user_data;

	trace("req calling cb...\n");
	if (req->cb)
		req->cb(ob);
	trace("req cb finished\n");

	/* signal global waiter */
	if (req->group) {
		trace("req group lock\n");
		pthread_mutex_lock(&req->group->lock);
		req->group->count--;
		debug("group req %d remaining\n", req->group->count);
		pthread_cond_signal(&req->group->cond);
		pthread_mutex_unlock(&req->group->lock);
		trace("req group unlock\n");
	}

	free(req);

	return 0;
}

static void __send_single_request(const char *cmd,
				  void (*cb)(struct json_object *ob),
				  struct grouped_reqs *group)
{
	struct dump_req *req;

	req = zalloc(sizeof(*req));
	if (!req)
		return;

	req->group = group;
	req->cb = cb;
	pthread_mutex_lock(&group->lock);
	group->count++;
	pthread_mutex_unlock(&group->lock);

	ipc_send_request_async(cmd, NULL, __dump_req_cb, req);
}

void ipc_request_tables(void)
{
	struct grouped_reqs group = {};

	pthread_cond_init(&group.cond, NULL);
	pthread_mutex_init(&group.lock, NULL);

	trace("group lock\n");
	/* send individual requests */
	trace("req 0 - get_system_cfg\n");
	__send_single_request("get_system_cfg", parse_system_cfg_response,
			      &group);
	trace("req 1 - get_db\n");
	__send_single_request("get_db", parse_db_response, &group);
	trace("req 2 - get_devices\n");
	__send_single_request("get_devices", parse_devices_response, &group);
	trace("req 3 - get_traffic_instances\n");
	__send_single_request("get_traffic_instances",
			      parse_traffic_instances_response, &group);
	trace("req 4 - get_connections\n");
	__send_single_request("get_connections", parse_connections_response,
			      &group);
	trace("reqs sent\n");

	pthread_mutex_lock(&group.lock);
	while (group.count > 0) {
		trace("count > 0\n");
		pthread_cond_wait(&group.cond, &group.lock);
	}
	pthread_mutex_unlock(&group.lock);
}
