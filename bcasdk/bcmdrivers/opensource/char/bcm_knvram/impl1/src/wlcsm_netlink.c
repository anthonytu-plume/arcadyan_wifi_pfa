/*
<:copyright-BRCM:2020:DUAL/GPL:standard

   Copyright (c) 2020 Broadcom 
   All Rights Reserved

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

/**
 *  @file wlcsm_netlink.c
 *  @brief handling netlink socket packets
 *
 *  As the hooking point, user space APP and kernel space use netlink socket
 *  to communicate with each other.User APP sends/receives packets on netlink
 *  socket.
 *
 * */
#include <linux/socket.h>
#include <linux/kernel.h>
#include <linux/version.h>
#include <linux/module.h>
#include <linux/rtnetlink.h>
#include <linux/netlink.h>
#include <net/sock.h>
#include <linux/in.h>
#include <linux/if.h>
#include <linux/if_vlan.h>
#include "wlcsm_linux.h"
#include "wlcsm_nvram.h"
#include <linux/ctype.h>
#ifndef NETLINK_WLCSM
#include <linux/bcm_netlink.h>
#endif

#ifdef WLCSM_DEBUG
#include <stdarg.h>
#endif

static int wlcsm_sendup_response(t_WLCSM_MSGTYPES type,char *pData, int len,int topid,int frompid);
static int wlcsm_sendup_notification(t_WLCSM_MSGTYPES type,u8 *pData, int len,u32 frompid);
int wlcsm_module_init(void);
void wlcsm_module_exit(void);

static struct sock *nl_sk = NULL;
static PROCESS_REG_LIST g_process_list;
static unsigned  int g_mngr_pid=0;

/* kernel verified sender portid, unlike nlh->nlmsg_pid/msg_hdr->pid which are
 * filled in by the sender */
#if LINUX_VERSION_CODE >= KERNEL_VERSION(3, 14, 0)
#define WLCSM_SKB_PORTID(skb) (NETLINK_CB(skb).portid)
#else
#define WLCSM_SKB_PORTID(skb) (NETLINK_CB(skb).pid)
#endif

/******************************************************************//**
 *@brief sending message to App
 *
 * ###here is an example #
 *
 *~~~~{.c}
 *	wlcsm_sendup_response(msg_hdr->type,msg_hdr+1,msg_hdr->len,nlh->nlmsg_pid);
 *~~~~
 *
 * @param[in] type 	message type
 * @param[in] pData 	pointer to the real carrying data
 * @param[in] len  	len of carraying data.
 * @param[in] len  	len of carraying data.
 *
 **************************************************************************/
int WLCSM_NOINSTR_FUNC
wlcsm_sendup_response(t_WLCSM_MSGTYPES type,char *pData, int len,int topid,int frompid)
{
    struct nlmsghdr *nlh;
    char *ptr = NULL;
    struct sk_buff *new_skb;
    int buf_size;

    if (len < 0 || (unsigned int)len > NLMSG_GOODSIZE - NLMSG_HDRLEN - sizeof(t_WLCSM_MSG_HDR)) {
        printk("br_netlink_wlcsm.c:%d %s() invalid len %d\n", __LINE__, __FUNCTION__, len);
        return 0;
    }
    buf_size = sizeof(t_WLCSM_MSG_HDR) + len;
    /*  new_skb buffer=netlinkHeader +wlcsmmsgHeader+ pData */
    new_skb  = alloc_skb(NLMSG_SPACE(buf_size), GFP_ATOMIC);

    if(!new_skb) {
        printk("br_netlink_wlcsm.c:%d %s() errr no mem\n", __LINE__, __FUNCTION__);
        return 0;
    } else
        skb_put(new_skb, NLMSG_SPACE(buf_size));

    /* fill in header */
    nlh = (struct nlmsghdr *)new_skb->data;
    nlh->nlmsg_len = NLMSG_SPACE(buf_size);
    nlh->nlmsg_pid = frompid;
    nlh->nlmsg_flags = 0;

    /* fill in msg header */
    ptr = NLMSG_DATA(nlh);
    ((t_WLCSM_MSG_HDR *)ptr)->type = type;
    ((t_WLCSM_MSG_HDR *)ptr)->len = len;

    /* fill in data */
    ptr += sizeof(t_WLCSM_MSG_HDR);
    if(len)
        memcpy(ptr, pData, len);
#if LINUX_VERSION_CODE >= KERNEL_VERSION(3, 14, 0)
    NETLINK_CB(new_skb).portid = topid;
#else
    NETLINK_CB(new_skb).pid = topid;
#endif
    NETLINK_CB(new_skb).dst_group = (topid==0);

    if(topid==0)
        netlink_broadcast(nl_sk, new_skb,0 ,1, GFP_KERNEL);
    else
        netlink_unicast(nl_sk, new_skb, topid, MSG_DONTWAIT);

    return 1;
} /* wlcsm_sendup_notification */

int WLCSM_NOINSTR_FUNC
wlcsm_sendup_notification(t_WLCSM_MSGTYPES type,u8 *pData, int len,u32 frompid)
{
    return wlcsm_sendup_response(type,pData,len,0,frompid);
} /* wlcsm_sendup_notification */

#ifdef WLCSM_DEBUG
u32 g_debugdaemon_pid=0;

void  WLCSM_NOINSTR_FUNC
wlcsm_print(const char *fmt, ...)
{
    char msg[512]= {'\0'};
    va_list ap;
    int n=0;
    va_start(ap,fmt);
    n=vsnprintf(msg,512,fmt,ap);
    va_end(ap);
    if(n>0 && n<512) {
        if( g_debugdaemon_pid) {
            wlcsm_sendup_response(WLCSM_MSG_DEBUG_LOGMESSAGE,msg,n+1,g_debugdaemon_pid,0);
        } else
            printk("%s",msg);
    }
}

static void WLCSM_INLINE
inter_print(char *msg)
{
    if( g_debugdaemon_pid) {
        wlcsm_sendup_response(WLCSM_MSG_DEBUG_LOGMESSAGE,msg,strlen(msg)+1,g_debugdaemon_pid,0);
    } else
        printk("%s",msg);
    msg[0]='\0';
}

static void WLCSM_INLINE
print_banner(char *msg,unsigned char c, int length,int isHeader)
{
    int i=0;
    for (i=0 ; i<3; i++ )
        if(isHeader)
            msg[i]='[';
        else
            msg[i]=']';
    for (i=3 ; i<length; i++ )
        msg[i]=c;
    msg[length]='\n';
    msg[length+1]='\0';
    inter_print(msg);
}

void WLCSM_NOINSTR_FUNC
wlcsm_hexdump_ascii(const char *title,unsigned char c, const unsigned char *buf, u32 len)
{
    int i, llen;
    const unsigned char *pos = buf;
    const int line_len = 16;
    char msg[512]= {'\0'};
    snprintf(msg, sizeof(msg), "\n%s - (data len=%lu):\n", title, (unsigned long) len);
    inter_print(msg);
    print_banner(msg,c,20,1);

    while (len) {
        msg[0]='\0';
        int offset = 0;
        llen = len > line_len ? line_len : len;
        offset = snprintf(msg, sizeof(msg), "     ");
        for (i = 0; i < llen && offset < sizeof(msg) - 4; i++)
            offset += snprintf(msg+offset, sizeof(msg)-offset, "%02x ", pos[i]);
        for (i = llen; i < line_len && offset < sizeof(msg) - 4; i++)
            offset += snprintf(msg+offset, sizeof(msg)-offset, "   ");
        offset += snprintf(msg+offset, sizeof(msg)-offset, "|   ");
        for (i = 0; i < llen && offset < sizeof(msg) - 2; i++) {
            if (isprint(pos[i]))
                offset += snprintf(msg+offset, sizeof(msg)-offset, "%c", pos[i]);
            else
                offset += snprintf(msg+offset, sizeof(msg)-offset, "*");
        }
        for (i = llen; i < line_len && offset < sizeof(msg) - 2; i++)
            offset += snprintf(msg+offset, sizeof(msg)-offset, " ");
        snprintf(msg+offset, sizeof(msg)-offset, "\n");
        inter_print(msg);
        pos += llen;
        len -= llen;
    }
    print_banner(msg,c,30,0);
}

void wlcsm_dump_pkt(char *prompt,void* pktdata,int pktlen,u32 match_destlast4,u32 match_srclast4)
{
    if(g_WLCSM_TRACE_LEVEL & WLCSM_TRACE_PKT)  {
        int srcmatch=(match_srclast4==0||(match_srclast4 && ntohl(*(u32 *)(pktdata+8))==match_srclast4));
        int dstmatch=(match_destlast4==0|| (match_destlast4 && ntohl(*(u32 *)(pktdata+2))==match_destlast4));
        if(srcmatch && dstmatch)
            wlcsm_hexdump_ascii(prompt,'-',pktdata,pktlen);
    }
}

#endif


static inline void WLCSM_NOINSTR_FUNC
wlcsm_nl_rcv_skb(struct sk_buff *skb)
{
    struct nlmsghdr *nlh = (struct nlmsghdr *)skb->data;
    //char *ptr  = NULL;
    t_WLCSM_MSG_HDR *msg_hdr;
    char buffer[WLCSM_NAMEVALUEPAIR_MAX];

    if (skb->len >= NLMSG_SPACE(0)) {
        if (nlh->nlmsg_len < sizeof(*nlh) || skb->len < nlh->nlmsg_len)
            return;

        /* the wlcsm header and its payload must be fully inside the received
         * netlink message: msg_hdr->len is sender controlled */
        if (nlh->nlmsg_len < NLMSG_LENGTH(sizeof(t_WLCSM_MSG_HDR))) {
            WLCSM_TRACE(WLCSM_TRACE_ERR,"--:%s:%d  drop short msg from pid:%d, nlmsg_len:%u \r\n",__FUNCTION__,__LINE__,nlh->nlmsg_pid,nlh->nlmsg_len);
            return;
        }
        msg_hdr = (t_WLCSM_MSG_HDR *)NLMSG_DATA(nlh);
        if (msg_hdr->len > nlh->nlmsg_len - NLMSG_LENGTH(sizeof(t_WLCSM_MSG_HDR))) {
            WLCSM_TRACE(WLCSM_TRACE_ERR,"--:%s:%d  drop msg type:%d from pid:%d, len:%d exceeds payload \r\n",__FUNCTION__,__LINE__,msg_hdr->type,nlh->nlmsg_pid,msg_hdr->len);
            return;
        }

        switch(msg_hdr->type) {

        case WLCSM_MSG_GETWL_VAR: {
            if(g_mngr_pid)
                wlcsm_sendup_response(msg_hdr->type,(char *)(msg_hdr+1),msg_hdr->len,g_mngr_pid,nlh->nlmsg_pid);
            else
                wlcsm_sendup_response(msg_hdr->type,(char *)(msg_hdr+1),msg_hdr->len,nlh->nlmsg_pid,0);
            break;
        }
        case WLCSM_MSG_GETWL_VAR_RESP:
        case WLCSM_MSG_GETWL_VAR_RESP_DONE: {
            /* only the registered manager may relay a response to the
             * destination it names in msg_hdr->pid */
            if(g_mngr_pid && WLCSM_SKB_PORTID(skb)==g_mngr_pid) {
                WLCSM_TRACE(WLCSM_TRACE_LOG," g_mngr_pid is:%d, to pid:%d,from pid:%d \r\n",g_mngr_pid,msg_hdr->pid,nlh->nlmsg_pid);
                wlcsm_sendup_response(msg_hdr->type,(char *)(msg_hdr+1),msg_hdr->len,msg_hdr->pid,nlh->nlmsg_pid);
            }
            break;
        }
        case WLCSM_MSG_SETWL_VAR: {
            if(g_mngr_pid)
                wlcsm_sendup_response(msg_hdr->type,(char *)(msg_hdr+1),msg_hdr->len,g_mngr_pid,nlh->nlmsg_pid);
            else
                wlcsm_sendup_response(msg_hdr->type,(char *)(msg_hdr+1),msg_hdr->len,nlh->nlmsg_pid,0);
            break;
        }

        case WLCSM_MSG_SETWL_VAR_RESP: {
            if(g_mngr_pid && WLCSM_SKB_PORTID(skb)==g_mngr_pid) {
                wlcsm_sendup_response(msg_hdr->type,(char *)(msg_hdr+1),msg_hdr->len,msg_hdr->pid,nlh->nlmsg_pid);
            }
            break;
        }

        case WLCSM_MSG_REGISTER: {
            t_WLCSM_MSG_REGISTER *reg=(t_WLCSM_MSG_REGISTER *)(msg_hdr+1);
            PROCESS_REG_LIST *process;

#if LINUX_VERSION_CODE >= KERNEL_VERSION(3, 15, 0)
            if (!netlink_capable(skb, CAP_NET_ADMIN) || reg->pid != NETLINK_CB(skb).portid) {
#elif LINUX_VERSION_CODE >= KERNEL_VERSION(3, 14, 0)
            if (!capable(CAP_NET_ADMIN) || reg->pid != NETLINK_CB(skb).portid) {
#else
            if (!capable(CAP_NET_ADMIN) || reg->pid != NETLINK_CB(skb).pid) {
#endif
                WLCSM_TRACE(WLCSM_TRACE_ERR,"--:%s:%d  WLCSM_MSG_REGISTER denied \r\n",__FUNCTION__,__LINE__ );
                break;
            }

            process=kmalloc(sizeof(PROCESS_REG_LIST),GFP_KERNEL);
            if(process) {
                unsigned int copy_len = reg->len;
                process->pid= reg->pid;
                /* Prevent buffer overflow - limit copy to destination size minus null terminator */
                if (copy_len >= sizeof(process->name))
                   copy_len = sizeof(process->name) - 1;
                memcpy(process->name,reg->process,copy_len);
                process->name[copy_len] = '\0';
                if(!strcmp(reg->process,"wlmngr"))  g_mngr_pid=reg->pid;
#ifdef WLCSM_DEBUG
                else if(!strcmp(reg->process,"wldebug")) {
                    printk("JXUJXU:%s:%d   set debug to %d \r\n",__FUNCTION__,__LINE__,reg->pid );
                    g_debugdaemon_pid=reg->pid;
                } else if(!strcmp(reg->process,"wlnodebug")) {
                    printk("JXUJXU:%s:%d   set debug to 0 \r\n",__FUNCTION__,__LINE__ );
                    g_debugdaemon_pid=0;
                }
#endif
                list_add(&(process->list),&(g_process_list.list));
            }
            wlcsm_sendup_response(msg_hdr->type,(char *)(msg_hdr+1),msg_hdr->len,nlh->nlmsg_pid,0);
            break;
        }

#ifdef WLCSM_DEBUG
        case WLCSM_MSG_NVRAM_SETTRACE: {
            u32 level= *(u32 *)(msg_hdr+1);
            u32 action= (level>>30)&0x3;
            if(action==2)
                g_WLCSM_TRACE_LEVEL|=level;
            else if(action==1)
                g_WLCSM_TRACE_LEVEL &= (~level);
            else
                g_WLCSM_TRACE_LEVEL=level;
            printk("---:%s:%d  kernel DEBUG:%08x \r\n",__FUNCTION__,__LINE__,g_WLCSM_TRACE_LEVEL);
            wlcsm_sendup_response(msg_hdr->type,(char *)(msg_hdr+1),msg_hdr->len,nlh->nlmsg_pid,0);
        }
        break;

        /* userpace debug daemon which is repsonsible for forwarding message to network log */
        case WLCSM_MSG_DEBUGPID_REG: {
            g_debugdaemon_pid= *(u32 *)(msg_hdr+1);
            wlcsm_sendup_response(msg_hdr->type,(char *)(msg_hdr+1),msg_hdr->len,nlh->nlmsg_pid,0);
        }
        break;

        case WLCSM_MSG_DEBUG_LOGMESSAGE: {
            if(g_debugdaemon_pid) {
                wlcsm_sendup_response(msg_hdr->type,(char *)(msg_hdr+1),msg_hdr->len,g_debugdaemon_pid,0);
                wlcsm_sendup_response(msg_hdr->type,(char *)(msg_hdr+1),2,nlh->nlmsg_pid,0);
            } else
                wlcsm_sendup_response(msg_hdr->type,(char *)(msg_hdr+1),1,nlh->nlmsg_pid,0);
        }
        break;
#endif
        case WLCSM_MSG_NVRAM_SET:
            if(wlcsm_nvram_set((char *)(msg_hdr+1),msg_hdr->len)==WLCSM_SUCCESS) {
                wlcsm_sendup_response(msg_hdr->type,(char *)(msg_hdr+1),msg_hdr->len,nlh->nlmsg_pid,0);
                wlcsm_sendup_notification(msg_hdr->type,(char *)(msg_hdr+1),msg_hdr->len,nlh->nlmsg_pid);
            } else
                /* sender blocks on the response: always answer, but never
                 * propagate a rejected buffer to the other listeners */
                wlcsm_sendup_response(msg_hdr->type,(char *)(msg_hdr+1),0,nlh->nlmsg_pid,0);
            break;
        case WLCSM_MSG_NVRAM_UNSET:
            if(wlcsm_nvram_unset((char *)(msg_hdr+1),msg_hdr->len)==WLCSM_SUCCESS) {
                wlcsm_sendup_response(msg_hdr->type,(char *)(msg_hdr+1),msg_hdr->len,nlh->nlmsg_pid,0);
                wlcsm_sendup_notification(msg_hdr->type,(char *)(msg_hdr+1),msg_hdr->len,nlh->nlmsg_pid);
            } else
                wlcsm_sendup_response(msg_hdr->type,(char *)(msg_hdr+1),0,nlh->nlmsg_pid,0);
            break;
        case WLCSM_MSG_NVRAM_COMMIT:
            wlcsm_sendup_response(msg_hdr->type,(char *)(msg_hdr+1),msg_hdr->len,nlh->nlmsg_pid,0);
            wlcsm_sendup_notification(msg_hdr->type,(char *)(msg_hdr+1),msg_hdr->len,nlh->nlmsg_pid);
            break;
        case WLCSM_MSG_NVRAM_GET: {
            /* payload is a plain name string: it must be NULL terminated within msg_hdr->len */
            int len=0;
            if(msg_hdr->len>0 && memchr((char *)(msg_hdr+1),'\0',msg_hdr->len))
                len=wlcsm_nvram_get((char *)(msg_hdr+1),buffer);
            if(len) {
                wlcsm_sendup_response(msg_hdr->type,buffer,len,nlh->nlmsg_pid,0);
            } else
                wlcsm_sendup_response(msg_hdr->type,(char *)(msg_hdr+1),0,nlh->nlmsg_pid,0);
        }
        break;
        case WLCSM_MSG_NVRAM_GETALL: {
            int retlen=0,maxAllowedSize=0,index=0;
            char *bigbuffer=NULL;
            maxAllowedSize=NL_PACKET_SIZE-sizeof(struct nlmsghdr)- sizeof(t_WLCSM_MSG_HDR);
            /* payload is two ints: count and chunk index */
            if(msg_hdr->len<(int)(2*sizeof(int))) {
                wlcsm_sendup_response(WLCSM_MSG_NVRAM_GETALL_DONE,(char *)(msg_hdr+1),0,nlh->nlmsg_pid,0);
                break;
            }
            index=((int *)(msg_hdr+1))[1];
            /* index is sender controlled: negative or huge values would make
             * the pos passed to wlcsm_nvram_getall_pos negative or overflow */
            if(index<0 || index>INT_MAX/maxAllowedSize) {
                wlcsm_sendup_response(WLCSM_MSG_NVRAM_GETALL_DONE,(char *)(msg_hdr+1),0,nlh->nlmsg_pid,0);
                break;
            }
            /* getall_pos may start a full entry (< WLCSM_NAMEVALUEPAIR_MAX)
             * right before maxAllowedSize, size the buffer for it */
            bigbuffer=kmalloc(maxAllowedSize+WLCSM_NAMEVALUEPAIR_MAX,GFP_KERNEL);
            if(bigbuffer) {
                retlen=wlcsm_nvram_getall_pos(bigbuffer,maxAllowedSize,index*maxAllowedSize);
                if(retlen<maxAllowedSize) {
                    wlcsm_sendup_response(WLCSM_MSG_NVRAM_GETALL_DONE,bigbuffer,retlen,nlh->nlmsg_pid,0);
                    } else {
                    wlcsm_sendup_response(WLCSM_MSG_NVRAM_GETALL,bigbuffer,maxAllowedSize,nlh->nlmsg_pid,0);
                    }
                kfree(bigbuffer);
            } else
                wlcsm_sendup_response(WLCSM_MSG_NVRAM_GETALL_DONE,(char *)(msg_hdr+1),0,nlh->nlmsg_pid,0);
        }
        break;
        default:
            WLCSM_TRACE(WLCSM_TRACE_ERR,"--:%s:%d  UNKNOWN COMMAND \r\n",__FUNCTION__,__LINE__ );
            break;
        }
    }
    return;
} /* wlcsm_nl_rcv_skb */



int wlcsm_module_init(void)
{
    struct socket *sock;
    /* first to try to detect if netlink socket already exists as
     * now we probably have two wireless drivers,one is wl and the
     * other is DHD
     */
#if LINUX_VERSION_CODE >= KERNEL_VERSION(3, 14, 0)
    struct netlink_kernel_cfg cfg = {
        .input  = wlcsm_nl_rcv_skb,
    };
#endif


    int ret=sock_create(AF_NETLINK,SOCK_RAW,NETLINK_WLCSM,&sock);
    if(ret<0) {
        printk(KERN_INFO "Initializing WLCSM Module\n");
#if LINUX_VERSION_CODE >= KERNEL_VERSION(3, 14, 0)
        nl_sk = netlink_kernel_create(&init_net, NETLINK_WLCSM, &cfg);
#else
        nl_sk = netlink_kernel_create(&init_net, NETLINK_WLCSM, 0,
                                      wlcsm_nl_rcv_skb, NULL, THIS_MODULE);
#endif
        if(nl_sk == NULL) {
            printk("WLCSM: failure to create kernel netlink socket\n");
            return -ENOMEM;
        }
    } else {
        sock_release(sock);
        printk(KERN_INFO "WLCSM Module has already benn loaded\n");
        return 0;
    }
    INIT_LIST_HEAD(&(g_process_list.list));
    printk(KERN_INFO "WLCSM Module loaded successfully \n");
    return 0;

} /* wlcsm_module_init */

void wlcsm_module_exit(void)
{
    PROCESS_REG_LIST *tmp;
    struct list_head *pos, *n;

    /* Free all registered processes */
    list_for_each_safe(pos, n, &g_process_list.list) {
        tmp = list_entry(pos, PROCESS_REG_LIST, list);
        list_del(pos);
        kfree(tmp);
    }

    if(nl_sk) {
        sock_release(nl_sk->sk_socket);
        WLCSM_TRACE(WLCSM_TRACE_LOG,"---:%s:%d remove WLCSM  \r\n",__FUNCTION__,__LINE__ );
    }

} /* wlcsm_module_exit */



void WLCSM_NOINSTR_FUNC
__cyg_profile_func_enter(void *this_fn, void *call_site)
{
    WLCSM_TRACE(WLCSM_TRACE_FUNC,"  enter:%px	from:%px\r\n",this_fn,call_site );
}

void WLCSM_NOINSTR_FUNC
__cyg_profile_func_exit(void *this_fn, void *call_site)
{
    WLCSM_TRACE(WLCSM_TRACE_FUNC,"  exit:%px	from:%px\r\n",this_fn,call_site );
}




EXPORT_SYMBOL(wlcsm_nvram_k_set);
EXPORT_SYMBOL(wlcsm_nvram_k_get);
EXPORT_SYMBOL(wlcsm_nvram_getall);


#ifdef WLCSM_DEBUG
EXPORT_SYMBOL(wlcsm_print);
EXPORT_SYMBOL(__cyg_profile_func_exit);
EXPORT_SYMBOL(__cyg_profile_func_enter);
EXPORT_SYMBOL(wlcsm_dump_pkt);
EXPORT_SYMBOL(wlcsm_hexdump_ascii);
EXPORT_SYMBOL(g_WLCSM_TRACE_LEVEL);
#endif
