/*
 * Wlcsm library
 *
 * Copyright 2026 Broadcom
 *
 * This program is the proprietary software of Broadcom and/or
 * its licensors, and may only be used, duplicated, modified or distributed
 * pursuant to the terms and conditions of a separate, written license
 * agreement executed between you and Broadcom (an "Authorized License").
 * Except as set forth in an Authorized License, Broadcom grants no license
 * (express or implied), right to use, or waiver of any kind with respect to
 * the Software, and Broadcom expressly reserves all rights in and to the
 * Software and all intellectual property rights therein.  IF YOU HAVE NO
 * AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
 * WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
 * THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 * constitutes the valuable trade secrets of Broadcom, and you shall use
 * all reasonable efforts to protect the confidentiality thereof, and to
 * use this information only in connection with your use of Broadcom
 * integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
 * "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
 * REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
 * OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
 * DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
 * NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
 * ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
 * CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
 * OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
 * BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
 * SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
 * IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 * IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
 * ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
 * OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
 * NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
 *
 * $Id: $
 *
 */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <asm/types.h>
#include <sys/file.h>   /* For flock() */
#include <sys/types.h>
#include <sys/socket.h>
#include <linux/netlink.h>
#include <linux/in.h>
#include <linux/if.h>
#include <signal.h>
#include <errno.h>
#include "wlcsm_netlink.h"			/* Local netlink defs from mods/wlcsm_ext */
#include "wlcsm_lib_netlink.h"
#include "wlcsm_lib_nvram.h"
#include "wlcsm_lib_wl.h"

#include  <sys/prctl.h>

#include "wlcsm_defs.h"
#include <wlioctl.h>
#include <ctype.h>
#include <bcmendian.h>
#define ETHER_ADDR_STR_LEN     18
/** @file	 wlcsm_lib_netlink.c
 *	@brief	 wlcsm netlink and wlmgnr related functions
 *
 */

typedef struct t_wlcsm_agent {
    int            sock_nl;
    int            sock_nl_notify;
    int            mngr_sock_nl;
    char           running;
    unsigned int   vifiBits;
    pthread_t      listening_thread_id;
    int            uni_pid;
    int            mngr_pid;
    int            notify_pid;
} t_WLCSM_AGENT;

#define MAX_NAME_LEN         (15)
#define m_NETLINK_PORT       (NETLINK_WLCSM)

#define GBM_ISMNGR           (1)
#define GBM_NONE_MNGR        (0)

#define m_MNGR_RECV 2
#define m_MULTICAST_RECV 1
#define m_UNICAST_RECV 0

int g_WLCSM_IS_DAEMON= m_NOTAS_DAEMON;
#define NL_SOCK_IS_VALID(s)     (s >= 0)
#define NL_SOCK_INVALID         (-1)
#define WLCSM_NL_IS_INITED      (wlcsm_agent.sock_nl >= 0)
#define WLCSM_NL_NOT_INITED     (!(WLCSM_NL_IS_INITED))

t_WLCSM_AGENT wlcsm_agent = {
    .sock_nl = NL_SOCK_INVALID,
    .sock_nl_notify = NL_SOCK_INVALID,
    .mngr_sock_nl = NL_SOCK_INVALID,
    .running = 0,
    .vifiBits = 0,
    .listening_thread_id = 0,
    .uni_pid = 0,
    .mngr_pid = 0,
    .notify_pid = 0,
};

static void _valuepair_set(t_WLCSM_NAME_VALUEPAIR *v,char *name,char *value,int len)
{
    t_WLCSM_NAME_VALUEPAIR *vp=v;
    /* init to 0 */
    memset((void *)vp,0,_get_valuepair_total_len(name,value,len));
    /* set name first */
    vp->len=strlen(name)+1;
    strcpy(vp->value,name);

    /* move pointer to  */
    vp = _get_valuepair_value(v);
    if(value) {
        vp->len=(len?len:(strlen(value)+1));
        memcpy(&(vp->value),value,vp->len);
    } else
        vp->len=0;
}

void wlcsm_dump_buf(char *buf, int len)
{
    int i;
    printf("======================== wlcsm recive ===================================\n");
    for(i =0; i < len; i++) {
        printf("%02x", (unsigned char)buf[i]);
        if(!((i+1)%2))
            printf(" ");
        if(!((i+1)%16))
            printf("\n");
    }
    printf("\n");
    printf("=======================END====================================\n");
}

static void  _handle_notification (t_WLCSM_MSG_HDR *hdr )
{

    WLCSM_TRACE(WLCSM_TRACE_LOG,"---:%s:%d  msg hdr type:%d, len:%d \r\n",__FUNCTION__,__LINE__ , hdr->type,hdr->len );
    switch ( hdr->type ) {
    case WLCSM_MSG_NVRAM_SET: {
        char *name=VALUEPAIR_NAME((t_WLCSM_NAME_VALUEPAIR *)(hdr+1));
        char *value=VALUEPAIR_VALUE((t_WLCSM_NAME_VALUEPAIR *)(hdr+1));
        WLCSM_TRACE(WLCSM_TRACE_LOG,"---:%s:%d  name:%s, value:%s on process:%d\r\n",__FUNCTION__,__LINE__,name,value,getpid() );
        if(name && value) {
            wlcsm_nvram_local_update(name,value);
        }
    }
    break;
    case WLCSM_MSG_NVRAM_UNSET: {
        char *name=(char *)(hdr+1);
        if(name) {
            wlcsm_nvram_local_update(name,NULL);
        }
    }
    break;
    case WLCSM_MSG_NVRAM_COMMIT: {
        WLCSM_TRACE(WLCSM_TRACE_LOG,"---:%s:%d  NVRAM COMMIT NOTIFICATION RECEIVED \r\n",__FUNCTION__,__LINE__ );
        wlcsm_nvram_commit_update();
    }
    break;
    default:
        break;
    }
    return ;
}

static t_WLCSM_MSG_HDR    *_netlink_recv_mesg(int fromNotifier,char *to_buf)
{
    struct sockaddr_nl src_addr;
    struct iovec iov;
    struct msghdr msg;
    int len = 0;
    int fromsocket=0;
    struct nlmsghdr *nlh;
    t_WLCSM_MSG_HDR *hdr=NULL;

    if(fromNotifier==m_MULTICAST_RECV)
        fromsocket=wlcsm_agent.sock_nl_notify;
    else if(fromNotifier==m_MNGR_RECV)
        fromsocket=wlcsm_agent.mngr_sock_nl;
    else
        fromsocket=wlcsm_agent.sock_nl;

    if (!NL_SOCK_IS_VALID(fromsocket)) {
        fprintf(stderr,"JXUJXU:%s:%d  return NULL from rec, why socke is not initialized? \r\n",__FUNCTION__,__LINE__ );
        return NULL;
    }

    nlh= (struct nlmsghdr *)malloc(NLMSG_SPACE(m_MAX_BUF_SIZE));
    if(!nlh) {
        WLCSM_TRACE(WLCSM_TRACE_ERR, " RETURN NULLLL? \r\n" );
        to_buf[0]='\0';
        return NULL;
    }
    memset(nlh, 0, NLMSG_SPACE(m_MAX_BUF_SIZE));
    memset(&iov, 0, sizeof(struct iovec));
    memset(&msg, 0, sizeof(struct msghdr));
    iov.iov_base = (void *)nlh;
    iov.iov_len = m_MAX_BUF_SIZE;
    msg.msg_name = (void *)&src_addr;
    msg.msg_namelen = sizeof(src_addr);
    msg.msg_iov = &iov;
    msg.msg_iovlen = 1;
    /* Read message from kernel */
    if((len=recvmsg(fromsocket, &msg, 0)) >= sizeof(t_WLCSM_MSG_HDR)) {
        if (!(msg.msg_flags & MSG_TRUNC)) {
            hdr=(t_WLCSM_MSG_HDR *)NLMSG_DATA(nlh);
            if(hdr) {
                /* Check received len */
                if (((size_t)NLMSG_HDRLEN + sizeof(t_WLCSM_MSG_HDR) + hdr->len) > (size_t)len ||
                    (sizeof(t_WLCSM_MSG_HDR) + hdr->len) > (size_t)WLCSM_MNGR_VARVALUE_MAX) {
                    fprintf(stderr, "%s: Received %d with payload %u too long, ignored.\n",
                        __FUNCTION__, len, (unsigned)hdr->len);
                    to_buf[0]='\0';
                    free(nlh);
                    return NULL;
                }
                hdr->pid=nlh->nlmsg_pid;
                memcpy(to_buf,hdr,sizeof(t_WLCSM_MSG_HDR)+hdr->len);
                if(nlh) {
                    free(nlh);
                    nlh = NULL;
                }
                return (t_WLCSM_MSG_HDR *)to_buf;
            } else
                to_buf[0]='\0';
        } else {
            fprintf(stderr, "Message:%d too long.  Ignored.\n",len);
        }
    }
    if(nlh) {
        free(nlh);
        nlh = NULL;
    }
    return NULL;
}

static void *_nl_listening_routine(void *arg)
{
    t_WLCSM_MSG_HDR *hdr;
    int stat=PTHREAD_CANCEL_ENABLE;
    pthread_setcancelstate(stat,&stat);
    wlcsm_agent.running=1;
    char temp_buff[WLCSM_MNGR_VARVALUE_MAX];

    while(wlcsm_agent.running) {
        hdr=_netlink_recv_mesg(m_MULTICAST_RECV,temp_buff);
        if(hdr==NULL) {
        } else if(hdr->pid!=wlcsm_agent.uni_pid) {
            _handle_notification(hdr);
        }
    }

    pthread_exit((void *)0);
}

static int  _wlcsm_create_nl_socket(int *sock, int *pid, int mlcast_id)
{

    struct sockaddr_nl src_addr;
    int ret = WLCSM_GEN_ERR;
    int req_pid = *pid;
    socklen_t addrlen = sizeof(src_addr);

    *sock = socket(PF_NETLINK, SOCK_RAW, m_NETLINK_PORT);
    if (*sock < 0)
        return ret;

    memset(&src_addr, 0, sizeof(src_addr));
    src_addr.nl_family = AF_NETLINK;
    src_addr.nl_pid = req_pid;
    src_addr.nl_groups = mlcast_id;

    if (bind(*sock, (struct sockaddr*)&src_addr, sizeof(src_addr)) < 0) {
        WLCSM_TRACE(WLCSM_TRACE_LOG, "bind failed \n");
    } else if (0 == getsockname(*sock, (struct sockaddr*)&src_addr, &addrlen)) {
        *pid = src_addr.nl_pid;
        ret = WLCSM_SUCCESS;
    }

    if (ret != WLCSM_SUCCESS) {
        WLCSM_TRACE(WLCSM_TRACE_ERR, " Failed to create nl socket \n");
        close(*sock);
        *sock = 0;
    }

    return ret;
}

static int _wlcsm_init(int isdaemon)
{
    g_WLCSM_IS_DAEMON=isdaemon;

    if(WLCSM_NL_NOT_INITED) {
        /* wlcsm_agent.uni_pid is initialized as 0 */
        if (_wlcsm_create_nl_socket(&wlcsm_agent.sock_nl, &wlcsm_agent.uni_pid, 0) != WLCSM_SUCCESS) {
            WLCSM_TRACE(WLCSM_TRACE_DBG, "create sock_nl error \n");
            return WLCSM_GEN_ERR;
        }
    }

    /* wlcsm_agent.mngr_pid is initialized as 0 */
    if ((!NL_SOCK_IS_VALID(wlcsm_agent.mngr_sock_nl)) \
        && (_wlcsm_create_nl_socket(&wlcsm_agent.mngr_sock_nl, &wlcsm_agent.mngr_pid, 0) != WLCSM_SUCCESS)) {
        WLCSM_TRACE(WLCSM_TRACE_DBG, "create mngr_sock_nl error \n");
        close(wlcsm_agent.sock_nl);
        wlcsm_agent.sock_nl = NL_SOCK_INVALID;
        return WLCSM_GEN_ERR;
    } else
        WLCSM_TRACE(WLCSM_TRACE_LOG, " ____REGistered:%x socket for mngr \r\n", wlcsm_agent.mngr_pid);

    if (isdaemon == m_AS_DAEMON && !NL_SOCK_IS_VALID(wlcsm_agent.sock_nl_notify)) {
        //wlcsm_nvram_release_all();
        /* wlcsm_agent.notify_pid is initialized as 0 */
        if (_wlcsm_create_nl_socket(&wlcsm_agent.sock_nl_notify, &wlcsm_agent.notify_pid, 1) != WLCSM_SUCCESS) {
            close(wlcsm_agent.sock_nl);
            close(wlcsm_agent.mngr_sock_nl);
            wlcsm_agent.sock_nl = NL_SOCK_INVALID;
            wlcsm_agent.mngr_sock_nl = NL_SOCK_INVALID;
            WLCSM_TRACE(WLCSM_TRACE_DBG, "create sock_nl_mutlicast error \n");
            return WLCSM_GEN_ERR;
        }
        /* create the pthread to listening to the netlink socket */
        if((!wlcsm_agent.listening_thread_id) && (!pthread_create(&(wlcsm_agent.listening_thread_id),NULL,_nl_listening_routine,NULL))) {
            WLCSM_TRACE(WLCSM_TRACE_DBG, "Pthread is created from process:%d     .......... \n",getpid());
        }
    }
    return WLCSM_SUCCESS;
}

int wlcsm_init()
{
    return _wlcsm_init(m_AS_DAEMON);
}

int wlcsm_shutdown()
{
    int ret=0;
    wlcsm_agent.running=0;

    WLCSM_TRACE(WLCSM_TRACE_DBG, " WLcsm shutdown is getting called \r\n" );

    if (NL_SOCK_IS_VALID(wlcsm_agent.sock_nl_notify)) {
        shutdown(wlcsm_agent.sock_nl_notify,SHUT_RDWR);
        close(wlcsm_agent.sock_nl_notify);
        WLCSM_TRACE(WLCSM_TRACE_DBG, " close notify  \r\n" );
        wlcsm_agent.sock_nl_notify = NL_SOCK_INVALID;
    }

    if (wlcsm_agent.listening_thread_id) {
        ret=pthread_cancel(wlcsm_agent.listening_thread_id);
        //    wlcsm_agent.listening_thread_id=0;
    }

    if (NL_SOCK_IS_VALID(wlcsm_agent.sock_nl)) {
        shutdown(wlcsm_agent.sock_nl,SHUT_RDWR);
        WLCSM_TRACE(WLCSM_TRACE_DBG, " close notify  \r\n" );
        close(wlcsm_agent.sock_nl);
        wlcsm_agent.sock_nl = NL_SOCK_INVALID;
    }
    if (NL_SOCK_IS_VALID(wlcsm_agent.mngr_sock_nl)) {
        shutdown(wlcsm_agent.mngr_sock_nl,SHUT_RDWR);
        WLCSM_TRACE(WLCSM_TRACE_DBG, " close notify  \r\n" );
        close(wlcsm_agent.mngr_sock_nl);
        wlcsm_agent.mngr_sock_nl = NL_SOCK_INVALID;
    }

    return ret;
}

t_WLCSM_MSG_HDR    *wlcsm_unicast_recv_mesg(char *buf)
{
    return  _netlink_recv_mesg(m_UNICAST_RECV,buf);
}

t_WLCSM_MSG_HDR    *wlcsm_mngr_recv_mesg(char *buf)
{
    return  _netlink_recv_mesg(m_MNGR_RECV,buf);
}

int _wlcsm_netlink_send_mesg(int msg_type, char *buf, int len,unsigned int to_pid)
{
    struct sockaddr_nl dest_addr;
    struct nlmsghdr *nlh;
    struct iovec iov;
    struct msghdr msg;
    char *ptr;
    int buf_size;
    int link_socket;

    if (WLCSM_NL_NOT_INITED) {
        if (_wlcsm_init(g_WLCSM_IS_DAEMON) != WLCSM_SUCCESS)
            return WLCSM_GEN_ERR;
    }

    memset(&dest_addr, 0, sizeof(dest_addr));
    dest_addr.nl_family = AF_NETLINK;
    dest_addr.nl_pid = 0;   /* For Linux Kernel */
    dest_addr.nl_groups = 0; /* unicast */

    buf_size = sizeof(t_WLCSM_MSG_HDR) + len;
    buf_size = NLMSG_SPACE(buf_size);

    nlh = (struct nlmsghdr *)malloc(buf_size);

    if(!nlh)  {

        fprintf(stderr,"%s:%d  !!!!! could not allocate memroy \r\n",__FUNCTION__,__LINE__ );
        return WLCSM_GEN_ERR;
    }

    memset(nlh, 0, buf_size);

    /* Fill the netlink message header */
    nlh->nlmsg_len = buf_size;
    nlh->nlmsg_type = 5;
    nlh->nlmsg_flags = 0;
    nlh->nlmsg_seq = 1;
    /* use the parent's first pid number which stored first time it use nvram.work for both NPTL and linux
     * thread, LinuxThread has different PID for thread, especially when process daemoned
     */
    if(to_pid)
        nlh->nlmsg_pid = wlcsm_agent.mngr_pid;
    else
        nlh->nlmsg_pid = wlcsm_agent.uni_pid;

    /* Fill in the netlink message payload */
    /* send registration */
    ptr = NLMSG_DATA(nlh);

    WLCSM_SET_TYPE(ptr, msg_type);
    WLCSM_SET_LEN(ptr, len);
    WLCSM_SET_PID(ptr, to_pid);

    ptr += sizeof(t_WLCSM_MSG_HDR);

    if(len)
        memcpy(ptr, buf, len);

    memset(&iov, 0, sizeof(struct iovec));
    memset(&msg, 0, sizeof(struct msghdr));
    iov.iov_base = (void *)nlh;
    iov.iov_len = nlh->nlmsg_len;
    msg.msg_name = (void *)&dest_addr;
    msg.msg_namelen = sizeof(dest_addr);
    msg.msg_iov = &iov;
    msg.msg_iovlen = 1;
    msg.msg_control = NULL;
    msg.msg_controllen = 0;
    msg.msg_flags = 0;

    if(to_pid)
        link_socket= wlcsm_agent.mngr_sock_nl;
    else
        link_socket=wlcsm_agent.sock_nl;
    if (NL_SOCK_IS_VALID(link_socket)) {
        if(sendmsg(link_socket, &msg, 0) < 0) {
            WLCSM_TRACE(WLCSM_TRACE_DBG, "wlcsm_netlink_send_mesg: socket = %d error %d: %s\n",
                        link_socket, errno, strerror(errno));
            perror("can't send message \n");
        }
    } else
        WLCSM_TRACE(WLCSM_TRACE_DBG, "---:%s:%d  !!!pid:%d has no socket setup yet!!! \r\n",__FUNCTION__,__LINE__,getpid() );

    if (nlh) {
        free(nlh);
        nlh = NULL;
    }

    return WLCSM_SUCCESS;
} /* wlcsm_netlink_send_mesg */

int wlcsm_netlink_send_mesg(int msg_type, char *buf, int len)
{
    return _wlcsm_netlink_send_mesg(msg_type,buf,len,0);
}

t_WLCSM_NAME_VALUEPAIR *wlcsm_get_namevalue_buf(char *name,char *value,int len)
{
    t_WLCSM_NAME_VALUEPAIR *buf=NULL;
    int buflen=_get_valuepair_total_len(name,value,len);
    buf=(t_WLCSM_NAME_VALUEPAIR *)malloc(buflen);
    if(buf!=NULL)
        _valuepair_set(buf,name,value,len);
    return buf;
}

int wlcsm_mngr_response(t_WLCSM_MSGTYPES type,char * name,char *value,int len,unsigned int to_pid)
{
    if(value!=NULL) {
        if(_wlcsm_netlink_send_mesg(type,value,len,to_pid)== WLCSM_SUCCESS) {
            return WLCSM_SUCCESS;
        }
    }
    return WLCSM_GEN_ERR;
}

int wlcsm_register_process (char *process_name)
{
    t_WLCSM_MSG_REGISTER *reg;
    char temp_buf[WLCSM_MNGR_VARVALUE_MAX];
    int len=2*sizeof(int)+strlen(process_name)+1;

    if (WLCSM_NL_NOT_INITED) {
        if (_wlcsm_init(g_WLCSM_IS_DAEMON) != WLCSM_SUCCESS)
            return -1;
    }

    reg=malloc(len);
    if (reg == NULL)
        return -1;
    reg->pid = wlcsm_agent.mngr_pid;
    reg->len=strlen(process_name)+1;
    memcpy(reg->process,process_name,reg->len);

    if(wlcsm_netlink_send_mesg(WLCSM_MSG_REGISTER,(char *)reg,len)== WLCSM_SUCCESS) {
        t_WLCSM_MSG_HDR *hdr=wlcsm_unicast_recv_mesg(temp_buf);
        if (hdr != NULL && hdr->type == WLCSM_MSG_REGISTER) {
            free(reg);
            return wlcsm_agent.mngr_sock_nl;
        }
    }

    free(reg);
    return -1;
}
