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
#include <string.h>
#include <libwebsockets.h>
#include <qoed_local.h>

#define WS_PORT			7682
#define WS_QUEUE_LIMIT		128
#define WS_PING_INTERVAL_SECS	10
#define WS_HANGUP_SECS		15

/* --- types --- */
struct ws_msg {
	u8			*buf;
	size_t			len;
	struct list_head	node;
};

struct ws_client {
	struct ipc_client	*ipc;
	struct lws		*wsi;
	pthread_mutex_t		lock;
	struct list_head	tx_queue;
	unsigned int		tx_queue_len;
};

/* --- variables --- */
static pthread_t ws_tid;
static struct lws_context *context;

/* -- functions --- */
int ws_tx_message(struct ipc_client *client, const char *msg)
{
	struct ws_client *ws = client->ws_data;
	struct ws_msg *tx_msg;

	tx_msg = zalloc(sizeof(*tx_msg));
	if (!tx_msg)
		goto err;

	INIT_LIST_HEAD(&tx_msg->node);
	tx_msg->len = strlen(msg);
	tx_msg->buf = malloc(LWS_PRE + tx_msg->len);
	if (!tx_msg->buf)
		goto err_free_msg;

	memcpy(&tx_msg->buf[LWS_PRE], msg, tx_msg->len);

	pthread_mutex_lock(&ws->lock);
	if (ws->tx_queue_len >= WS_QUEUE_LIMIT)
		goto err_unlock_ws;
	list_add_tail(&tx_msg->node, &ws->tx_queue);
	ws->tx_queue_len++;
	pthread_mutex_unlock(&ws->lock);

	/* notify LWS of write availability */
	lws_callback_on_writable(ws->wsi);

	return 0;

err_unlock_ws:
	pthread_mutex_unlock(&ws->lock);

	free(tx_msg->buf);
err_free_msg:
	free(tx_msg);
err:
	return -ENOMEM;
}

static int ws_qoe_callback(struct lws *wsi, enum lws_callback_reasons reason,
			   void *user, void *in, size_t len)
{
	struct ws_client *client = user;
	struct ws_msg *tx_msg, *tx_tmp;
	struct sockaddr addr;
	socklen_t addrlen = 0;
	void *tmp;
	int fd, ret, empty;

	switch (reason) {
	case LWS_CALLBACK_ESTABLISHED:
		fd = lws_get_socket_fd(wsi);
		ret = getpeername(fd, &addr, &addrlen);
		if (ret) {
			err("ws client %d failed getpeername: %d (%s)\n", fd,
			    errno, strerror(errno));
			return ret;
		}

		info("ws client %d connected\n", fd);
		pthread_mutex_init(&client->lock, NULL);
		INIT_LIST_HEAD(&client->tx_queue);
		client->wsi = wsi;
		client->ipc = alloc_ipc_client(fd, &addr, addrlen);
		client->ipc->ws_data = client;
		break;
	case LWS_CALLBACK_CLOSED:
		fd = lws_get_socket_fd(wsi);
		info("ws client %d disconnected\n", fd);
		if (!client->ipc) {
			err("no ipc client associated with websocket\n");
			break;
		}

		/* First, prevent any new messages from being queued to this
		 * websocket by clearing ws_data under the ipc_client lock
		 */
		pthread_mutex_lock(&client->ipc->lock);
		client->ipc->ws_data = NULL;
		pthread_mutex_unlock(&client->ipc->lock);

		/* Now cleanup the websocket's tx queue */
		pthread_mutex_lock(&client->lock);
		list_for_each_entry_safe(tx_msg, tx_tmp, &client->tx_queue,
					 node) {
			list_del(&tx_msg->node);
			free(tx_msg->buf);
			free(tx_msg);
		}
		client->tx_queue_len = 0;
		pthread_mutex_unlock(&client->lock);
		/* Note: Don't destroy ws_client->lock - libwebsockets will
		 * free the ws_client structure when this callback returns
		 */

		delete_ipc_client(client->ipc);
		client->ipc = NULL;
		break;
	case LWS_CALLBACK_SERVER_WRITEABLE:
		pthread_mutex_lock(&client->lock);
		tx_msg = list_first_entry_or_null(&client->tx_queue,
						  struct ws_msg, node);
		pthread_mutex_unlock(&client->lock);

		if (!tx_msg)
			break;

		ret = lws_write(wsi, &tx_msg->buf[LWS_PRE],
				tx_msg->len, LWS_WRITE_TEXT);
		if (ret < 0) {
			err("ws client %d lws_write() returned %d\n",
			    client->ipc->fd, ret);
			return ret;
		}

		/* clear the msg on successful transmission */
		pthread_mutex_lock(&client->lock);
		list_del(&tx_msg->node);
		client->tx_queue_len--;
		empty = list_empty(&client->tx_queue);
		pthread_mutex_unlock(&client->lock);
		free(tx_msg->buf);
		free(tx_msg);

		if (!empty)
			lws_callback_on_writable(wsi);
		break;
	case LWS_CALLBACK_RECEIVE:
		if (client->ipc->cur + len > WS_MAX_JSON_BUFFER) {
			err("ws client %d rx msg exceeds max buffer size (64K), dropping\n",
			    client->ipc->fd);
			return -EMSGSIZE;
		}
		tmp = realloc(client->ipc->buf, client->ipc->cur + len + 1);
		if (!tmp) {
			err("realloc failed!\n");
			return -ENOMEM;
		}
		debug("received %zu bytes\n", len);
		client->ipc->buf = tmp;
		memcpy(&client->ipc->buf[client->ipc->cur], in, len);
		client->ipc->cur += len;
		client->ipc->buf[client->ipc->cur] = '\0';

		if (lws_is_final_fragment(wsi)) {
			ipc_rx_msg(client->ipc, client->ipc->buf);

			free(client->ipc->buf);
			client->ipc->buf = 0;
			client->ipc->cur = 0;
		}
		break;
	default:
		break;
	}
	return 0;
}

static void *ws_thread(void *d)
{
	struct lws_context *context = d;

	lws_service_adjust_timeout(context, POLL_TIMEOUT_MS, 0);
	while (!qoedrt.quit)
		lws_service(context, 0);

	return NULL;
}

static struct lws_protocols protocols[] = {
	{ "http", lws_callback_http_dummy, 0, 0 },
	{
		"qoe",
		ws_qoe_callback,
		sizeof(struct ws_client),
		4096,
		0, NULL, 0
	},
	LWS_PROTOCOL_LIST_TERM
};

#if defined(LWS_WITH_PLUGINS)
/* if plugins enabled, only protocols explicitly named in pvo bind to vhost */
static struct lws_protocol_vhost_options pvo = { NULL, NULL, "qoe", "" };
#endif

//static const struct lws_extension extensions[] = {
//	{
//		"permessage-deflate",
//		lws_extension_callback_pm_deflate,
//		"permessage-deflate"
//		"; client_no_context_takeover"
//		"; client_max_window_bits"
//	},
//	{ NULL, NULL, NULL /* terminator */ }
//};

static const lws_retry_bo_t ws_retry_policy = {
	.secs_since_valid_ping = WS_PING_INTERVAL_SECS,
	.secs_since_valid_hangup = WS_HANGUP_SECS,
};

static const struct lws_http_mount mount = {
	.mountpoint		= "/",		/* mountpoint URL */
	.origin			= "./mount-origin",  /* serve from dir */
	.def			= "index.html",	/* default filename */
	.origin_protocol	= LWSMPRO_FILE,	/* files in a dir */
	.mountpoint_len		= 1,		/* char count */
};

int ws_init(void)
{
	struct lws_context_creation_info info = {};
	pthread_attr_t attr;
	int loglevel, err;

	info.port = WS_PORT;
	info.options = LWS_SERVER_OPTION_DO_SSL_GLOBAL_INIT |
		       LWS_SERVER_OPTION_ALLOW_NON_SSL_ON_SSL_PORT |
		       LWS_SERVER_OPTION_DISABLE_OS_CA_CERTS |
		       LWS_SERVER_OPTION_PEER_CERT_NOT_REQUIRED |
		      LWS_SERVER_OPTION_HTTP_HEADERS_SECURITY_BEST_PRACTICES_ENFORCE;
	info.protocols = protocols;
	//info.extensions = extensions;
#if defined(LWS_WITH_PLUGINS)
	info.pvo = &pvo;
#endif
	info.mounts = &mount;
	info.pt_serv_buf_size = 32 * 1024;
	info.retry_and_idle_policy = &ws_retry_policy;

	/* Enable TCP keepalives as additional protection */
	info.ka_time = 60;
	info.ka_interval = 10;
	info.ka_probes = 3;

	loglevel = LLL_USER | LLL_ERR | LLL_WARN | LLL_NOTICE;
	lws_set_log_level(loglevel, NULL);

	context = lws_create_context(&info);
	if (!context) {
		lwsl_err("lws init failed\n");
		return 1;
	}

	err = pthread_attr_init(&attr);
	if (err) {
		perror("pthread_attr_init");
		return err;
	}
	err = pthread_create(&ws_tid, &attr, &ws_thread, context);
	if (err) {
		perror("pthread_create");
		return err;
	}

	return 0;
}

void ws_exit(void)
{
	debug("waiting for ws...\n");
	lws_cancel_service(context);
	pthread_join(ws_tid, NULL);

	debug("ws finished, destroying context...\n");
	lws_context_destroy(context);

	debug("ws exited\n");
}
