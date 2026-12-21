/***********************************************************************
 *
 *  Copyright (c) 2013  Broadcom Corporation
 *  All Rights Reserved
 *
 * <:label-BRCM:2013:proprietary:standard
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
 * $Change: 111969 $
 ***********************************************************************/

/*
 * IEEE1905 Netlink
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <linux/socket.h>
#include <linux/if.h>
#include <sys/ioctl.h>
#include <errno.h>
#include <linux/rtnetlink.h>
#include <linux/genetlink.h>
#include "ieee1905_socket.h"
#include "ieee1905_security.h"
#include "ieee1905_netlink.h"
#include "ieee1905_trace.h"
#include "ieee1905_interface.h"
#include "ieee1905_flowmanager.h"
#include "ieee1905_brutil.h"
#include "ieee1905_message.h"
#include "ieee1905_datamodel_priv.h"
#include "ieee1905_glue.h"
#include "ieee1905_ethstat.h"

#define I5_TRACE_MODULE i5TraceNetlink

static int i5NetlinkParseAttr(struct rtattr *tb[], int max, struct rtattr *rta, int len)
{
  bzero(tb, sizeof(struct rtattr *) * (max + 1));
  while (RTA_OK(rta, len))
  {
    if (rta->rta_type <= max)
    {
      tb[rta->rta_type] = rta;
    }
    rta = RTA_NEXT(rta,len);
  }

  if (len)
  {
    printf("!!!Deficit %d, rta_len=%d\n", len, rta->rta_len);
  }
  return 0;
}

/* Process Netlink Event timeout */
void i5NetLinkProcessEventTimeout(void *arg)
{
  i5_socket_type *pif = (i5_socket_type *)arg;
  int ret;
  unsigned char mac_addr[MAC_ADDR_LEN];
  char *if_name = &pif->u.sll.ifname[0];
  unsigned char oper_status = pif->u.sll.oper_status;
  int ifi_index = pif->u.sll.ifi_index;

  /* check if interface informatin has changed - delete/create the socket if it has */
  i5TimerFree(pif->u.sll.pProcessNetLinkEventTmr);
  pif->u.sll.pProcessNetLinkEventTmr = NULL;

  ret = i5InterfaceInfoGet(if_name, &mac_addr[0]);

  /* When the timer fires and the interface is already gone (ret==-1), the ret!=-1
   * check below is skipped. In NIC mode IF_OPER_DOWN is delivered via netif_carrier_off
   * and the IF_OPER_DOWN check at the bottom closes the socket - but only if the
   * interface still exists at timer fire time. In DHD mode unregister_netdevice is
   * called without netif_carrier_off, so oper_status is IF_OPER_UNKNOWN and that check
   * never fires. In both cases, if the interface has already disappeared (ret==-1), the
   * socket is left stale, blocking i5InterfaceAdd on the next RTM_NEWLINK. Close it
   * immediately.
   */
  if (ret == -1) {
    i5TraceError("ifname[%s] no longer exists oper_status[%u], closing stale socket\n",
      if_name, oper_status);
    if (pif->u.sll.notify) {
      pif->u.sll.notify(pif, IF_OPER_DOWN);
    }
#if defined(SUPPORT_IEEE1905_FM)
    i5FlowManagerDeactivateInterface(pif);
#endif
    i5MessageCancel(pif);
    i5SocketClose(pif);
    pif = NULL;
    return;
  }

  /* Compare against ret (current OS ifindex from i5InterfaceInfoGet), not ifi_index
   * (the ifindex from the last received netlink event). When the netlink socket buffer
   * overflows (ENOBUFS), delayed events keep arriving with the old ifindex, making
   * sa.sll_ifindex == ifi_index - the stale socket goes undetected. Using ret provides
   * ground-truth: it detects a stale socket (sa=old != ret=new) while also protecting
   * the new socket after the stale one is closed (sa=new != ret=new is FALSE, so the
   * new socket is not incorrectly torn down by the still-draining old-ifindex events).
   */
  if ((pif->u.sll.sa.sll_ifindex != ret) ||
       (0 != memcmp(&mac_addr[0], &pif->u.sll.mac_address[0], MAC_ADDR_LEN))) {
    /* if index or mac changed treat as if_down */
    i5TraceInfo("Interface info change for %s. socket-ifi %d event-ifi %d os-ifi %d "
      "Current MAC "I5_MAC_DELIM_FMT" New "I5_MAC_DELIM_FMT"\n",
      if_name, pif->u.sll.sa.sll_ifindex, ifi_index, ret, I5_MAC_PRM(pif->u.sll.mac_address),
      I5_MAC_PRM(mac_addr));
    if (pif->u.sll.notify) {
      pif->u.sll.notify(pif, IF_OPER_DOWN);
    }
#if defined(SUPPORT_IEEE1905_FM)
    i5FlowManagerDeactivateInterface(pif);
#endif
    i5MessageCancel(pif);
    /* Free Ethernet statistics context before closing socket to prevent memory leak */
    if (pif->u.sll.pInterfaceCtx != NULL) {
      i5EthStatFreeCtx(pif->u.sll.pInterfaceCtx);
      pif->u.sll.pInterfaceCtx = NULL;
    }
    i5SocketClose(pif);
    pif = NULL;
    return;
  }

  /* Remove STP state change timer so that we can recreate if it is only in blocking mode */
  if (pif->u.sll.pSTPStateChangeTmr) {
    i5TimerFree(pif->u.sll.pSTPStateChangeTmr);
    pif->u.sll.pSTPStateChangeTmr = NULL;
  }

  if (i5BrUtilGetPortStpState(pif->u.sll.ifname) == 0) {
    pif->flags |= I5_SOCKET_FLAG_BLOCKING;
    if (pif->u.sll.pLldpProtoSock) {
      pif->u.sll.pLldpProtoSock->flags |= I5_SOCKET_FLAG_BLOCKING;
    }
    /* Create STP state change timer. This is to prevent frequent state toggling. Just
     * giving some more time to settle down
     */
    pif->u.sll.pSTPStateChangeTmr = i5TimerNew(
      I5_INTERFACE_STP_BLOCK_TIMEOUT_MSEC, i5InterfaceStpBlockingStateTimeout, pif);
  } else {
    pif->flags &= ~I5_SOCKET_FLAG_BLOCKING;
    if (pif->u.sll.pLldpProtoSock) {
      pif->u.sll.pLldpProtoSock->flags &= ~I5_SOCKET_FLAG_BLOCKING;
    }
  }
  if (pif->u.sll.notify) {
    pif->u.sll.notify(pif, oper_status);
  }
  /* interface socket only exists if interface was operational so only IF_OPER_DOWN matters here */
  if (IF_OPER_DOWN == oper_status) {
#if defined(SUPPORT_IEEE1905_FM)
    i5FlowManagerDeactivateInterface(pif);
#endif
    i5MessageCancel(pif);
    /* Free Ethernet statistics context before closing socket to prevent memory leak */
    if (pif->u.sll.pInterfaceCtx != NULL) {
      i5EthStatFreeCtx(pif->u.sll.pInterfaceCtx);
      pif->u.sll.pInterfaceCtx = NULL;
    }
    i5SocketClose(pif);
  }
}

static void i5NetlinkProcess(i5_socket_type *psock)
{
  int                   recvLen;
  char                  buf[4096];
  struct iovec          iov = { buf, sizeof(buf)};
  struct msghdr         msg;
  struct nlmsghdr      *nl_msgHdr;
  int                   len;
  struct rtattr        *rta;
  unsigned char         oper_status = 0;
  struct sockaddr_nl    sa;
  i5_socket_type       *pif;
  char *                if_name;

  i5TraceInfo("\n");
  bzero(&msg, sizeof(struct msghdr));
  msg.msg_name    = (void*)&sa;
  msg.msg_namelen = sizeof(sa);
  msg.msg_iov     = &iov;
  msg.msg_iovlen  = 1 ;

  recvLen = recvmsg(psock->sd, &msg, 0);
  if(recvLen <= 0) {
    i5TraceError("not able to recieve msg from netlink errno = [%d]\n", errno);
    return;
  }

  for(nl_msgHdr = (struct nlmsghdr *) buf;
      NLMSG_OK(nl_msgHdr, (unsigned int)recvLen);
      nl_msgHdr = NLMSG_NEXT(nl_msgHdr, recvLen))
  {
    if (nl_msgHdr->nlmsg_type == NLMSG_DONE)
    {
      return;
    }

    if (nl_msgHdr->nlmsg_type == NLMSG_ERROR)
    {
      continue;
    }

    if ( i5_socket_type_netlink == psock->type )
    {
      struct rtattr    *tb[IFLA_MAX + 1];
      struct ifinfomsg *ifi;

      if ((RTM_NEWLINK == nl_msgHdr->nlmsg_type) ||
          (RTM_DELLINK == nl_msgHdr->nlmsg_type) )
      {
        if (nl_msgHdr->nlmsg_pid !=0)
        {
          continue;
        }

        ifi = NLMSG_DATA (nl_msgHdr);
        len = nl_msgHdr->nlmsg_len - NLMSG_LENGTH (sizeof (struct ifinfomsg));
        if (len < 0)
        {
          continue;
        }

        rta = IFLA_RTA(ifi);
        i5NetlinkParseAttr(tb, IFLA_MAX, rta, len);

        if (tb[IFLA_IFNAME] == NULL || tb[IFLA_OPERSTATE] == NULL)
        {
          continue;
        }

        if (tb[IFLA_MASTER] != NULL) {
          int   mstIndex;
          char  ifname[I5_MAX_IFNAME];

          mstIndex= *(__u32 *)RTA_DATA(tb[IFLA_MASTER]);
          if ( if_indextoname(mstIndex, &ifname[0]) != NULL ) {
            if ( i5BrUtilDevIsBridge(&ifname[0]) ) {
              pif = i5SocketFindDevSocketByIndex(mstIndex);
              if ( pif ) {
                if (pif->u.sll.notify) {
                  pif->u.sll.notify(pif, IF_OPER_UNKNOWN);
                }
              }
            }
          }
        }

        if_name = (char *)RTA_DATA(tb[IFLA_IFNAME]);
        oper_status = *(__u8 *)RTA_DATA(tb[IFLA_OPERSTATE]);
        pif = i5SocketFindDevSocketByName(if_name);
        i5TraceInfo("Event for interface %s, ifi %d, pif %p, operstatus %d\n", if_name, ifi->ifi_index, pif, oper_status);

        /* Due to STP, netlink events comes so many times and it will be more if there is VLAN
         * and due to this VLAN creation/deletion happens multiple times. So, the idea is to
         * delay the netlink state change processing. Here creating the timer and storing the values
         * reaquired for processing in socket structure. Whenever any event comes, it will first
         * remove the old timer if present and create a new one.
         */
        if (pif) {
          if (pif->u.sll.pProcessNetLinkEventTmr) {
            i5TimerFree(pif->u.sll.pProcessNetLinkEventTmr);
            pif->u.sll.pProcessNetLinkEventTmr = NULL;
          }
          pif->u.sll.pProcessNetLinkEventTmr = i5TimerNew(i5_config.process_netlink_event_timeout,
            i5NetLinkProcessEventTimeout, pif);
          pif->u.sll.oper_status = oper_status;
          pif->u.sll.ifi_index = ifi->ifi_index;
          continue;
        }
        if ((IF_OPER_UP == oper_status) || (IF_OPER_UNKNOWN == oper_status)) {
          /* Remove primary vlan add interface timer if any before adding interface */
          i5GlueRemovePrimVlanIfrAddTimer(if_name);
          i5InterfaceAdd(if_name, I5_MATCH_MEDIA_TYPE_ANY, TRUE);
        }
      }
    }
  }
}

static void i5NetlinkRouteRegister(void)
{
  i5_socket_type  *psock;
  int sd;

  sd = socket(AF_NETLINK, SOCK_RAW, NETLINK_ROUTE);
  if ( sd < 0 ) {
    printf("unable to create netlink socket - errno=%d", errno);
    return;
  }

  psock = i5SocketNew(sd, i5_socket_type_netlink, i5NetlinkProcess);
  if ( psock == NULL ) {
    close(sd);
    return;
  }
  psock->u.snl.sa.nl_family = AF_NETLINK;
  psock->u.snl.sa.nl_groups = RTMGRP_LINK;

  if((bind(sd, (struct sockaddr *)&(psock->u.snl.sa), sizeof(struct sockaddr_nl))) < 0)
  {
    i5SocketClose(psock);
  }
}

void i5NetlinkInit( void )
{
   i5NetlinkRouteRegister();
}
