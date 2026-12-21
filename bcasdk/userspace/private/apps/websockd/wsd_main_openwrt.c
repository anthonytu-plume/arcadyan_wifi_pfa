/***********************************************************************
 *
 *  Copyright (c) 2021  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2021:proprietary:standard 

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
 *
 ************************************************************************/

#ifdef SUPPORT_WEB_SOCKETS
#ifdef CONFIG_BRCM_OPENWRT

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <getopt.h>
#include <string.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <assert.h>
#include <syslog.h>
#include <sys/time.h>
#include <unistd.h>
#include <sys/epoll.h>
#include <poll.h>

#include "libwebsockets.h"
#include "wsd_main.h"

#include "httpdshared.h"
#include "cms_util.h"

#include <libubox/blobmsg_json.h>
#include "libubus.h"
#include <libubox/uloop.h>

/*
 * global variables
 */

/* epoll fd */
int pfd;

static struct lws_context *context;
static struct ubus_context *ubus_ctx = NULL;
#define	UBUS_EVENT_NOTIFY_WSD   "spdsvcaction_done"


/* List of supported protocols and callbacks
 * The order of "struct lws_protocols
 * protocols" should match with the order of
 * "enum wsd_protocols" that is defined in
 * wsd_main.h
 */

static struct lws_protocols protocols[] = {
    /* first protocol must always be HTTP handler */
    {
        "http-only",    /* name */
        wsd_callback_http,  /* callback */
        0, /* per_session_data_size */
        0, /* max frame size / rx buffer */
        0,
        NULL,
        0
    },
    {
        "cpu-mem",
        wsd_callback_cpu_mem,
        sizeof(struct psd_session_key),
        0,
        0,
        NULL,
        0
    },
#ifdef SUPPORT_DPI
    {
        "dpi",
        wsd_callback_dpi,
        sizeof(struct wsd_cmn_state),
        4096,
        0,
        NULL,
        0
    },
#endif    // SUPPORT_DPI
#ifdef DMP_X_BROADCOM_COM_SPDSVC_1
    {
        "speed-service",
        wsd_callback_speed_service,
        sizeof(struct psd_speed_service),
        256,
        0,
        NULL,
        0
    },
#endif    // DMP_X_BROADCOM_COM_SPDSVC_1
#ifdef SUPPORT_FCCTL
    {
        "flowstats",
        wsd_callback_flowstats,
        sizeof(struct wsd_cmn_state),
        512,
        0,
        NULL,
        0
    },
#endif
    LWS_PROTOCOL_LIST_TERM /* terminator */
};


static int wsd_websocket_init(void)
{
    int ret = 0;
    int debug_level = LLL_ERR | LLL_WARN | LLL_NOTICE;
    //  int debug_level = LLL_ERR | LLL_WARN | LLL_NOTICE | LLL_INFO | LLL_DEBUG | LLL_PARSER | LLL_HEADER;
    int opts = 0; /* do not permit plaintext ws:// on the TLS port */
    char cert_path[BUFLEN_1024], key_path[BUFLEN_1024];
    const char *iface = "br-lan"; /* bind to LAN bridge only, not INADDR_ANY */
    struct lws_context_creation_info info;

    memset(&info, 0, sizeof(info));
    info.port = WSD_PORT;

    /* tell the library what debug level to emit and to send it to syslog */
    lws_set_log_level(debug_level, lwsl_emit_syslog);
    //  lws_set_log_level(debug_level, NULL);

    info.iface = iface;
    info.protocols = protocols;

    cmsUtl_getRunTimePath("/var/tmp/newkey.cert", cert_path, sizeof(cert_path));
    cmsUtl_getRunTimePath("/var/tmp/newkey", key_path, sizeof(key_path));
    info.ssl_cert_filepath = cert_path;
    info.ssl_private_key_filepath = key_path;

    info.gid = -1;
    info.uid = -1;
    info.options = opts;

    context = lws_create_context(&info);
    if (context == NULL)
    {
        lwsl_err("Websockets server initialization failed\n");
        ret = -1;
    }
    else
    {
        lwsl_notice("%s: init successfully\n", __FUNCTION__);
    }

    return ret;
}


static void wsd_stack_task(struct uloop_timeout *t)
{
    struct epoll_event evts[WSD_EPOLL_NUM_EVTS];
    int rv, i;
    rv = epoll_wait(pfd, evts, WSD_EPOLL_NUM_EVTS, WSD_TIMEOUT_MSEC * 1000);
    bcmuLog_debug("%s: ready events (%d)\n", __FUNCTION__, rv);

    /* Iterate through all events */
    for (i = 0; i < rv; i++)
    {
        struct pollfd fd = {0, 0, 0};

        /* setup the pollfd data for lws */
        fd.fd = evts[i].data.fd;
        if (evts[i].events & EPOLLIN)  fd.events |= LWS_POLLIN;
        if (evts[i].events & EPOLLOUT) fd.events |= LWS_POLLOUT;
        if (evts[i].events & EPOLLHUP) fd.events |= LWS_POLLHUP;
        fd.revents = fd.events;

        /* Let libwebsockets try to handle the socket event. If it sets the
         * revents field to 0, it means the event was handled and we can safely skip it. 
         */
        rv = lws_service_fd(context, &fd);
        if (!fd.revents)
            continue;
    }

    bcmuLog_debug("%s: EXITING (%d)\n\n", __FUNCTION__, rv);
    uloop_timeout_set(t, 1000);
    return;
}


static struct uloop_timeout wsd_timer = {
    .cb = wsd_stack_task,
};


static void wsd_websocket_cleanup(void)
{
    if (context != NULL)
    {
        lws_context_destroy(context);
    }

    lwsl_notice("Websockets server exited cleanly\n");
}


static int wsd_init()
{
    int rv = 0;

    /* Ignore broken pipes */
    signal(SIGPIPE, SIG_IGN);

    /* configure epoll */
    pfd = epoll_create1(0);
    if (pfd < 0)
    {
        printf("%s: unable to create epoll fd - %s\n", __FUNCTION__, strerror(errno));
        return -1;
    }

    /* initialize websocket context */
    if ((rv = wsd_websocket_init()) < 0)
    {
        bcmuLog_error("Websockets server initialization failed (%d), exit.", rv);
    }

    return rv;
}


static void wsd_exit(void)
{
    /* clean websocket resources */
    wsd_websocket_cleanup();

    /* cleanup epoll */
    close(pfd);
}


void usage(char *progName)
{
    printf("usage: websockd_bdk [-v num]\n");
    printf("       v: set verbosity, where num==0 is LOG_ERROR, 1 is LOG_NOTICE, all others is LOG_DEBUG\n");
    return;
}


/* UBUS part begin */
static void probe_spdsvc_event(struct ubus_context *ctx, struct ubus_event_handler *ev, const char *type, struct blob_attr *msg)
{
    bcmuLog_debug("type = %s\n",type);
    if (strcmp(type, UBUS_EVENT_NOTIFY_WSD) == 0)
    {
#ifdef DMP_X_BROADCOM_COM_SPDSVC_1
        lws_callback_on_writable_all_protocol(context, &protocols[WSD_PROTOCOL_SPEED_SERVICE]);
#endif
    }
#if 0
    // Action to do after receiving event which passes parameters in msg
    char *str;
    if (!msg)
        return;

    str = blobmsg_format_json(msg, true);
    printf("{ \"%s\": %s }\n", type, str);
    free(str);
#endif
}

static int wsd_ubus_register_events()
{
    int ret = 0;
    static struct ubus_event_handler listener;

    memset(&listener, 0, sizeof(listener));
    listener.cb = probe_spdsvc_event;

    ret = ubus_register_event_handler(ubus_ctx, &listener, UBUS_EVENT_NOTIFY_WSD);
    if (ret)
    {
        bcmuLog_error("register event failed.\n");
        return -1;
    }

    return 0;
}

static int wsd_ubus_init(const char *path)
{
    uloop_init();

    ubus_ctx = ubus_connect(path);
    if (!ubus_ctx)
    {
        bcmuLog_error("ubus connect failed\n");
        return -1;
    }

    bcmuLog_debug("connected ubus as %08x\n", ubus_ctx->local_id);
    ubus_add_uloop(ubus_ctx);

    return 0;
}

static void wsd_ubus_done(void)
{
    if (ubus_ctx)
        ubus_free(ubus_ctx);

    uloop_done();
}
/* UBUS part End */


int main(int argc, char **argv)
{
    int c, logLevelNum = 0;
    int rv = 0;
    char * path = NULL;
    BcmuLogLevel logLevel=BCMULOG_LEVEL_ERR;

    /* parse command line args */
    while ((c = getopt(argc, argv, "v:")) != -1)
    {
        switch(c)
        {
            case 'v':
                logLevelNum = atoi(optarg);
                if (logLevelNum == 0)
                {
                    logLevel = BCMULOG_LEVEL_ERR;
                }
                else if (logLevelNum == 1)
                {
                    logLevel = BCMULOG_LEVEL_NOTICE;
                }
                else
                {
                    logLevel = BCMULOG_LEVEL_DEBUG;
                }
                break;

            default:
                bcmuLog_error("bad arguments, exit");
                usage(argv[0]);
                exit(-1);
        }
    }

    bcmuLog_debug("initializing %s...", *argv);

    /* initialize bcm logging */
    bcmuLog_setLevel(logLevel);

    if(0 != wsd_init())
    {
        bcmuLog_error("wsd_init() failed, exit");
        return -1;
    }  

    if (UBUS_STATUS_OK != wsd_ubus_init(path))
    {
        bcmuLog_error("Failed to connect to ubus!\n");
        return -1;
    }

    /* register events */
    wsd_ubus_register_events();

    uloop_timeout_set(&wsd_timer, 1000);

    uloop_run();
    wsd_exit();
    wsd_ubus_done();

    bcmuLog_notice("exiting with code %d", rv);

    return rv;
}


/*
 * this is just an example of parsing handshake headers, you don't need this
 * in your code unless you will filter allowing connections by the header
 * content
 */

void dump_handshake_info(struct lws *wsi)
{
    unsigned int n;
    static const char *token_names[] = {
        /*[WSI_TOKEN_GET_URI]		=*/ "GET URI",
        /*[WSI_TOKEN_POST_URI]		=*/ "POST URI",
        /*[WSI_TOKEN_HOST]		=*/ "Host",
        /*[WSI_TOKEN_CONNECTION]	=*/ "Connection",
        /*[WSI_TOKEN_KEY1]		=*/ "key 1",
        /*[WSI_TOKEN_KEY2]		=*/ "key 2",
        /*[WSI_TOKEN_PROTOCOL]		=*/ "Protocol",
        /*[WSI_TOKEN_UPGRADE]		=*/ "Upgrade",
        /*[WSI_TOKEN_ORIGIN]		=*/ "Origin",
        /*[WSI_TOKEN_DRAFT]		=*/ "Draft",
        /*[WSI_TOKEN_CHALLENGE]		=*/ "Challenge",

        /* new for 04 */
        /*[WSI_TOKEN_KEY]		=*/ "Key",
        /*[WSI_TOKEN_VERSION]		=*/ "Version",
        /*[WSI_TOKEN_SWORIGIN]		=*/ "Sworigin",

        /* new for 05 */
        /*[WSI_TOKEN_EXTENSIONS]	=*/ "Extensions",

        /* client receives these */
        /*[WSI_TOKEN_ACCEPT]		=*/ "Accept",
        /*[WSI_TOKEN_NONCE]		=*/ "Nonce",
        /*[WSI_TOKEN_HTTP]		=*/ "Http",

        "Accept:",
        "If-Modified-Since:",
        "Accept-Encoding:",
        "Accept-Language:",
        "Pragma:",
        "Cache-Control:",
        "Authorization:",
        "Cookie:",
        "Content-Length:",
        "Content-Type:",
        "Date:",
        "Range:",
        "Referer:",
        "Uri-Args:",

        /*[WSI_TOKEN_MUXURL]	=*/ "MuxURL",
    };

    char buf[256];

    for (n = 0; n < sizeof(token_names) / sizeof(token_names[0]); n++)
    {
        if (!lws_hdr_total_length(wsi, n))
            continue;

        lws_hdr_copy(wsi, buf, sizeof buf, n);

        fprintf(stderr, "    %s = %s\n", token_names[n], buf);
    }
}


UBOOL8 wsd_validate_session_key(int sessionKey)
{
   UBOOL8 result = FALSE;

   result = hsl_checkSessionKey(sessionKey);

   return result;
}


int wsd_validate_session(struct wsd_cmn_state *state, struct lws *wsi)
{
    char buf[256];
    int n = 0;
    int sessionKey = 0;

    while (lws_hdr_copy_fragment(wsi, buf, sizeof(buf), WSI_TOKEN_HTTP_URI_ARGS, n) > 0)
    {
        if (sscanf(buf, "sessionKey=%d", &sessionKey) == 1)
        {
            state->session.sessionKey = sessionKey;
            if (wsd_validate_session_key(sessionKey) == TRUE)
            {
                cmsLog_debug("flowstats: session key %d validated", sessionKey);
                return 0;
            }
            else
            {
                cmsLog_debug("flowstats: invalid session key %d", sessionKey);
                state->session.sessionKey = 0;
                return -1;
            }
        }
        n++;
    }

    cmsLog_debug("flowstats: no session key provided in URI");
    return -1;
}


int wsd_callback_http
    (struct lws *wsi,
     enum lws_callback_reasons reason,
     void *user __attribute__((unused)),
     void *in,
     size_t len __attribute__((unused)))
{
    struct lws_pollargs *pa = (struct lws_pollargs *)in;
    struct epoll_event evt = {0, {0}};

    switch(reason)
    {
      /* Handle external poll fd callbacks for all sockets */
      case LWS_CALLBACK_ADD_POLL_FD:
      case LWS_CALLBACK_CHANGE_MODE_POLL_FD:
          evt.data.fd = pa->fd;
          if(pa->events & LWS_POLLIN)  evt.events |= EPOLLIN;
          if(pa->events & LWS_POLLOUT) evt.events |= EPOLLOUT;
          return epoll_ctl(pfd, (reason == LWS_CALLBACK_ADD_POLL_FD) ?
                  EPOLL_CTL_ADD : EPOLL_CTL_MOD, pa->fd, &evt);

      case LWS_CALLBACK_DEL_POLL_FD:
          return epoll_ctl(pfd, EPOLL_CTL_DEL, pa->fd, NULL);

      case LWS_CALLBACK_FILTER_HTTP_CONNECTION:
          if (wsd_validate_origin(wsi) == FALSE)
          {
              lwsl_err("%s: Security check failed\n", __FUNCTION__);
              return -1;
          }
          break;

      default:
          break;
    }
    return 0;
}

/* Common append response function for DPI and flow stat. */
void wsd_append_response(struct wsd_cmn_state *state, char *data)
{
    struct wsd_cmn_response *el = state->responses;
    struct wsd_cmn_response *response;
 
    response = malloc(sizeof(*response));
    if (!response) {
        bcmuLog_error("couldn't allocate response");
        return;
    }
 
    memset(response, 0, sizeof(*response));
 
    /* Because libsockets, we have to make pre & post padding, so copy our
     * response into the newly padded buffer */
    response->size = strlen(data);
    response->data = malloc(response->size + LWS_SEND_BUFFER_PRE_PADDING +
      LWS_SEND_BUFFER_POST_PADDING);
    if (!response->data) {
        bcmuLog_error("unable to allocate buffer for sending to websocket");
        free(response);
        return;
    }
 
    bcmuLog_debug("rsp size %d", response->size);
 
    memcpy(&response->data[LWS_SEND_BUFFER_PRE_PADDING], data, response->size);
    response->pos   = LWS_SEND_BUFFER_PRE_PADDING;
    response->size += LWS_SEND_BUFFER_PRE_PADDING;
 
    /* Append the response to to end of the linked list */
    if (!state->responses) {
        state->responses = response;
        goto done;
    }
    while(el->next)
        el = el->next;
    el->next = response;
 
done:
    lws_callback_on_writable(state->wsi);
}

/* Common server writable callback function for DPI and flow stat. */
int wsd_callback_serverwritable(struct wsd_cmn_state *state, struct lws *wsi)
{
    struct wsd_cmn_response *resp = state->responses;
    int ret = 0;

    if (!resp)
        return 0;

    /* write as much as we can */
    bcmuLog_debug("write size %d", resp->size - resp->pos);
    ret = lws_write(wsi, &resp->data[resp->pos],
                    resp->size - resp->pos,
                    resp->send_count ? LWS_WRITE_CONTINUATION : LWS_WRITE_TEXT);
    if (ret < 0)
    {
        bcmuLog_error("error writing to websocket: %d", ret);
        return -1;
    }

    resp->pos += ret;
    resp->send_count++;
    /* move on to the next response if we are finished */
    if (resp->pos >= resp->size || ret < 0)
    {
        state->responses = resp->next;
        free(resp->data);
        free(resp);
    }

    lws_callback_on_writable(wsi);
    return 0;
}

#endif   // CONFIG_BRCM_OPENWRT
#endif   // SUPPORT_WEB_SOCKETS

