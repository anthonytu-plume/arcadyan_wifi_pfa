/***********************************************************************
 *
 *
<:copyright-BRCM:2019:proprietary:standard

   Copyright (c) 2019 Broadcom 
   All Rights Reserved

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

/*!\file ethsw_thread.c
 * \brief Functions used by the ethsw callback thread.
 */

#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <linux/if_addr.h>
#include <linux/netlink.h>
#include <linux/rtnetlink.h>

#include "bcm_ulog.h"
#include "sysutil.h"
#include "sysutil_net.h"
#include "ccsp_hal_ethsw.h"  // from RDK
#include "ethsw_private.h"


void ethwan_callbackStateMachine(const char *ifname, EthLinkState newState)
{

   bcmuLog_notice("ifname=%s currState=%d newState=%d",
                  ifname, ethWanLinkState, newState);

   switch(ethWanLinkState)
   {
   case ETHWAN_STATE_UNKNOWN:
      if (newState == ETHWAN_STATE_LINK_UP)
      {
         // Unknown -> Up
         bcmuLog_notice("calling ethwan linkup callback on %s", ifname);
         ethWanCallbacks.pGWP_act_EthWanLinkUP();
         ethWanLinkState = newState;
      }
      else if (newState == ETHWAN_STATE_LINK_DOWN)
      {
         // Unknown -> Down
         bcmuLog_notice("calling ethwan linkdown callback on %s", ifname);
         ethWanCallbacks.pGWP_act_EthWanLinkDown();
         ethWanLinkState = newState;
      }
      break;

   case ETHWAN_STATE_LINK_UP:
      if (newState == ETHWAN_STATE_LINK_DOWN)
      {
         // Up -> Down
         bcmuLog_notice("calling ethwan linkdown callback on %s", ifname);
         ethWanCallbacks.pGWP_act_EthWanLinkDown();
         ethWanLinkState = newState;
      }
      break;

   case ETHWAN_STATE_LINK_DOWN:
      if (newState == ETHWAN_STATE_LINK_UP)
      {
         // Down -> Up
         bcmuLog_notice("calling ethwan linkup callback on %s", ifname);
         ethWanCallbacks.pGWP_act_EthWanLinkUP();
         ethWanLinkState = newState;
      }
      break;

   default:
      bcmuLog_error("Unknown current state %d", ethWanLinkState);
      break;
   }

   return;
}

static int isWanPort(const char *ifname)
{
   char kernelIfname[ETHSW_IFNAME_LEN]={0};

   if(_get_wan_port(kernelIfname, sizeof(kernelIfname)) != 0)
      return 0;

   if (!strcmp(kernelIfname, ifname))
      return 1;

   return 0;
}

static int getItfLinkStateIndex(const char *ifname)
{
   CCSP_HAL_ETHSW_PORT port;

   port = ethsw_hal_name_to_port_id((char *)ifname);

   if (isPortIdValid(port))
      return port - 1;

   return ETHSW_MAX_IF_NUM;
}

void ethsw_callbackStateMachine(const char *ifname, EthLinkState newState)
{
   unsigned int index;
   EthLinkState *pLinkState = NULL;

   if (ifname == NULL)
      return;

   if (isWanPort(ifname) &&
       (ethWanCallbacks.pGWP_act_EthWanLinkUP != NULL) &&
       (ethWanCallbacks.pGWP_act_EthWanLinkDown != NULL))
   {
      // This interface is the ethWan port.
      ethwan_callbackStateMachine(ifname, newState);
   }

   if (linkEventCallback == NULL)
      return;

   index = getItfLinkStateIndex(ifname);

   if (index >= ETHSW_MAX_IF_NUM)
      return;

   pLinkState = &(ethLinkState[index]);
   bcmuLog_notice("ifname=%s index %d currState=%d newState=%d",
                   ifname, index, *pLinkState, newState);

   // If the status of current interface is changed
   if(*pLinkState != newState)
   {
      /* The newState can be only UP or DOWN
	      Unknown can only be the initial state */
      linkEventCallback((char *)ifname,
         (newState == ETHWAN_STATE_LINK_UP)?UP:DOWN);
      *pLinkState = newState;
   }

   return;
}

// This complicated piece of logic is copied from ssk.  Difficult to create
// a common version of this, so whatever bug fixes are done there must be
// reflected here.
void processStdNetlinkMonitor(int netlinkFd)
{
   int recvLen;
   char buf[4096]={0};
   struct iovec iov = { buf, sizeof(buf) };
   struct sockaddr_nl nl_srcAddr;
   struct msghdr msg ;
   struct nlmsghdr *nl_msgHdr;

   memset(&msg,0,  sizeof(struct msghdr));

   msg.msg_name = (void*)&nl_srcAddr;
   msg.msg_namelen = sizeof(nl_srcAddr);
   msg.msg_iov = &iov;
   msg.msg_iovlen = 1 ;


   bcmuLog_debug("Enter");

   recvLen = recvmsg(netlinkFd, &msg, 0);

   bcmuLog_debug("recvLen=%d", recvLen);

   if (recvLen <= 0)
   {
      return;
   }

   /* There can be  more than one message per recvmsg */
   for(nl_msgHdr = (struct nlmsghdr *) buf;
       NLMSG_OK (nl_msgHdr, (unsigned int)recvLen);
       nl_msgHdr = NLMSG_NEXT (nl_msgHdr, recvLen))
   {
      char intfNameBuf[ETHSW_IFNAME_LEN];

      memset(intfNameBuf, 0, sizeof(intfNameBuf));

      /* Finish reading */
      if (nl_msgHdr->nlmsg_type == NLMSG_DONE)
      {
         bcmuLog_debug("got DONE msg");
         return ;
      }

      /* Message is some kind of error */
      if (nl_msgHdr->nlmsg_type == NLMSG_ERROR)
      {
         bcmuLog_error("read_netlink: Message is an error \n");
         return ; // Error
      }

      switch (nl_msgHdr->nlmsg_type)
      {
         case RTM_NEWLINK:
         {
            struct ifinfomsg *info = (struct ifinfomsg *) NLMSG_DATA(nl_msgHdr);
            // bcmuLog_debug("got NEWLINK! (len=%d)", nl_msgHdr->nlmsg_len);
            if (sysUtl_getIfnameByIndex(info->ifi_index, intfNameBuf) == 0)
            {
               bcmuLog_debug("NEWLINK index=%d %s(flags=0x%x %s)",
                            info->ifi_index, intfNameBuf,
                            info->ifi_flags,
                     ((info->ifi_flags & IFF_RUNNING) ? "IFF_RUNNING" : ""));
               ethsw_callbackStateMachine(
                  intfNameBuf,
                  (info->ifi_flags & IFF_RUNNING) ? ETHWAN_STATE_LINK_UP : ETHWAN_STATE_LINK_DOWN);
            }
            // Do not log error if index not found, sometimes interfaces disappear.
            break;
         }

         case RTM_DELLINK:
         {
            struct ifinfomsg *info = (struct ifinfomsg *) NLMSG_DATA(nl_msgHdr);
            // bcmuLog_debug("got DELLINK! (len=%d)", nl_msgHdr->nlmsg_len);
            if (sysUtl_getIfnameByIndex(info->ifi_index, intfNameBuf) == 0)
            {
               bcmuLog_debug("DELLINK index=%d %s (flags=0x%x)",
                            info->ifi_index, intfNameBuf, info->ifi_flags);
               ethsw_callbackStateMachine(intfNameBuf, ETHWAN_STATE_LINK_DOWN);
            }
            // Do not log error if index not found, sometimes interfaces disappear.
            break;
         }

         default:
            bcmuLog_debug("got %d (len=%d)", nl_msgHdr->nlmsg_type, nl_msgHdr->nlmsg_len);
            break;
      }
   }
}


/************************************************************************
 *
 * Functions for Associated Ethernet Devices
 *
 ************************************************************************/

// Buf must be at least ASSOCIATED_DEVICE_KEY_LEN bytes
void formatAssocEthDevKey(INT port, const UCHAR *macAddr, char *buf)
{
   sprintf(buf, "%d:%02x:%02x:%02x:%02x:%02x:%02x",
           port,
           macAddr[0], macAddr[1], macAddr[2],
           macAddr[3], macAddr[4], macAddr[5]);
}

static AssocEthDevNode *newEthDevNode(const eth_device_t *ethDev)
{
   AssocEthDevNode *node;

   node = calloc(1, sizeof(AssocEthDevNode));
   if (node == NULL)
   {
      bcmuLog_error("Could not allocate AssocEthDevNode");
      return NULL;
   }

   // Fill in the key
   node->rbnode.key = node->key;
   formatAssocEthDevKey(ethDev->eth_port, ethDev->eth_devMacAddress, node->key);
   // fill in data
   memcpy(&(node->eth_dev_info), ethDev, sizeof(eth_device_t));
   return node;
}

static void _clearActiveFlag(rbnode_t *rbnode,
                             void *arg __attribute__((unused)))
{
   AssocEthDevNode *node = (AssocEthDevNode *) rbnode;
   node->eth_dev_info.eth_Active = FALSE;
}

#define DELETE_ARRAY_LEN 16
static char _deleteArray[DELETE_ARRAY_LEN][ASSOCIATED_DEVICE_KEY_LEN];
static ULONG _deleteIndex;

static void _notifyInactive(rbnode_t *rbnode,
                            void *arg __attribute__((unused)))
{
   AssocEthDevNode *node = (AssocEthDevNode *) rbnode;
   if (node->eth_dev_info.eth_Active == FALSE)
   {
      if (associatedEthCbFunc != NULL)
      {
         (*associatedEthCbFunc)(&(node->eth_dev_info));
      }

      // Save this key to be deleted later
      if (_deleteIndex < DELETE_ARRAY_LEN)
      {
         char *key = _deleteArray[_deleteIndex];
         formatAssocEthDevKey(node->eth_dev_info.eth_port,
                              node->eth_dev_info.eth_devMacAddress,
                              key);
         _deleteIndex++;
      }
   }
}

// Scan the switch for clients.  Inform RDK if new ethernet client is detected,
// or if an existing Ethernet client has left.
void updateAssociatedDevices()
{
   eth_device_t *ethDevs = NULL; 
   ULONG ethDevsCount = 0;
   ULONG i;
   int rc;

   if (associatedEthCbFunc == NULL)
   {
      bcmuLog_notice("No associated device callback func, skip this func");
      return;
   }

   // Get list of ethernet clients
   rc = CcspHalExtSw_getAssociatedDevice(&ethDevsCount, &ethDevs);
   if (rc != RETURN_OK)
   {
      bcmuLog_error("Could not getAssociatedDevices");
      return;
   }

   // First pass: detect any newly associated ethernet clients
   for (i=0; i < ethDevsCount; i++)
   {
      char key[ASSOCIATED_DEVICE_KEY_LEN]={0};
      AssocEthDevNode *node;
      eth_device_t *ethDevPtr;

      // formulate key and search for it in the rbt
      ethDevPtr = &(ethDevs[i]);
      formatAssocEthDevKey(ethDevPtr->eth_port, ethDevPtr->eth_devMacAddress,
                           key);
      node = (AssocEthDevNode *) rbtree_search(&rbtAssocDevices, key);
      if (node == NULL)
      {
         // create new node, insert in rbt, and notify
         node = newEthDevNode(ethDevPtr);
         if (node)
         {
            bcmuLog_debug("insert key %s", node->key);
            rbtree_insert(&rbtAssocDevices, (rbnode_t *) node);
            (*associatedEthCbFunc)(&(node->eth_dev_info));
         }
      }
   }

   // For second pass, first mark all nodes in rbt as "inactive".
   // Then re-mark all entries from ethDevs as "active".
   // Finally, through rbt again and notify on any entry which is "inactive".
   traverse_postorder(&rbtAssocDevices, _clearActiveFlag, NULL);

   for (i=0; i < ethDevsCount; i++)
   {
      char key[ASSOCIATED_DEVICE_KEY_LEN]={0};
      AssocEthDevNode *node;
      eth_device_t *ethDevPtr;

      // formulate key and search for it in the rbt
      ethDevPtr = &(ethDevs[i]);
      formatAssocEthDevKey(ethDevPtr->eth_port, ethDevPtr->eth_devMacAddress,
                           key);
      node = (AssocEthDevNode *) rbtree_search(&rbtAssocDevices, key);
      if (node != NULL)
      {
         // mark this node as "active" again.
         bcmuLog_debug("re-mark %s as Active", key);
         node->eth_dev_info.eth_Active = TRUE;
      }
      else
      {
         bcmuLog_error("Strange, could not find key %s for re-mark", key);
      }
   }

   // Clear these global variables before _notifyInactive uses them
   memset(_deleteArray, 0, sizeof(_deleteArray));
   _deleteIndex = 0;

   traverse_postorder(&rbtAssocDevices, _notifyInactive, NULL);

   // Delete all inactive nodes so the rbtree does not grow infinitely
   if (_deleteIndex > 0)
   {
      for (i=0; i < _deleteIndex; i++)
      {
         AssocEthDevNode *node;
         node = (AssocEthDevNode *) rbtree_delete(&rbtAssocDevices,
                                                  _deleteArray[i]);
         if (node != NULL)
         {
            bcmuLog_debug("delete key %s", _deleteArray[i]);
            free(node);
         }
         else
         {
            bcmuLog_error("Strange, could not find key %s for delete",
                          _deleteArray[i]);
         }
      }
   }

   free(ethDevs);
   return;
}


/************************************************************************
 *
 * Ethsw thread main loop.
 *
 ************************************************************************/

/** main function of the ethsw callback thread. */
void *ethsw_thread_main(void *context __attribute__((unused)))
{
   bcmuLog_notice("Entered!");
   int netlinkFd;

   netlinkFd = sysUtl_openNetlinkSocket(NETLINK_ROUTE,
                                        (unsigned int) sysUtl_gettid(),
                                        RTMGRP_LINK);
   if (netlinkFd < 0)
   {
      bcmuLog_error("Could not create netlink socket!");
      return NULL;
   }

   while (1)
   {
      int rc;
      fd_set readFds;
      struct timeval tv;

      FD_ZERO(&readFds);
      FD_SET(netlinkFd, &readFds);
      // Force wakeup every CHECK_INTERVAL seconds to update associated devices.
      tv.tv_sec = ASSOCIATED_DEVICE_CHECK_INTERVAL;
      tv.tv_usec = 0;
      rc = select(netlinkFd+1, &readFds, NULL, NULL, &tv);
      if (rc > 0)
      {
         if (FD_ISSET(netlinkFd, &readFds))
         {
            processStdNetlinkMonitor(netlinkFd);
         }
      }

      updateAssociatedDevices();
   }

   return NULL;
}


