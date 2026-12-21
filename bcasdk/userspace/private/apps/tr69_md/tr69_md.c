/***********************************************************************
 *
 *
<:copyright-BRCM:2020:proprietary:standard

   Copyright (c) 2020 Broadcom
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

#include <stdio.h>
#include <signal.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/select.h>
#include <sys/time.h>
#include <errno.h>
#include <sys/wait.h>

#include "bcm_retcodes.h"
#include "bcm_fsutils.h"
#include "sysutil_proc.h"
#include "prctl.h"
#include "cms_msg.h"
#include "cms_mdm.h"  // for UNINITIALIZED_SHM_ID
#include "cms_util.h"
#include "mdm_cli.h"
#include "mdm_validstrings.h"
#include "bcm_ulog.h"
#include "bcm_comp_md.h"
#include "bcm_zbus_intf.h"
#include "bdk.h"
#include "bdk_dbus.h"


// Helper functions in comp_tr69_md.c
extern BcmRet compMd_launchTr69c(SINT32 shmId, SINT32 bootLaunch, SINT32 *pid, SINT32 instance);
extern void compMd_collectChild(SINT32 pid, UINT32 timeoutMs);


SINT32 g_tr69Pid = 0;
#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
SINT32 g_tr69Pid_2 = 0;
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1

void *msgHandle=NULL;
SINT32 shmId=UNINITIALIZED_SHM_ID;
CompMdProcessMsgConfig msgConfig;
const char *myNamespaces[] = {"Device.ManagementServer.",
                              "Device.CWMPManagementServer.",
                              "Device.X_BROADCOM_COM_AppCfg.Tr69cCfg.",
                              "Device.X_BROADCOM_COM_AppCfg.Tr69MdCfg.",
#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
                              "Device.X_BROADCOM_COM_E2E_ManagementServer.",
                              "Device.X_BROADCOM_COM_E2E_CWMPManagementServer.",
                              "Device.X_BROADCOM_COM_AppCfg.X_BROADCOM_COM_E2E_Tr69cCfg.",
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1

#ifdef DMP_DEVICE2_XMPPBASIC_1
                              "Device.XMPP.",
                              "Device.X_BROADCOM_COM_AppCfg.XmppcCfg.",
#endif
                              ""};

int collectZombiesFunc(void *ctxData __attribute__((unused)));

static SINT32 tr69_cli_main();
static SINT32 tr69_md_main();
BcmRet init_zbus();


static void usage()
{
   printf("usage: tr69_md [-f] [-v num]\n");
   return;
}


// Used by daemonization code (!foreground)
static SINT32 parent_pid = -1;
static SINT32 parent_got_hup = 0;
void sighup_catcher(int sig __attribute__((unused)))
{
   parent_got_hup=1;
}


int main(int argc, char **argv)
{
   SINT32 r, c, logLevelNum;
   UBOOL8 useConfiguredLogLevel=TRUE;
   BcmuLogLevel logLevel=BCMULOG_DEFAULT_LEVEL;
   UBOOL8 foreground=FALSE;
   BcmRet ret;

   bcmuLog_notice("Entered: argv[0]=%s", argv[0]);

   /* parse command line args */
   while ((c = getopt(argc, argv, "fv:")) != -1)
   {
      switch(c)
      {
      case 'f':
         foreground = TRUE;
         break;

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
         useConfiguredLogLevel = FALSE;
         break;

      default:
         usage();
         printf("%s: bad arguments, exit\n", argv[0]);
         exit(-1);
      }
   }

   // if launched as CLI, always run in foreground.
   if (compMd_launchedAsCli(argv[0]))
   {
      foreground = TRUE;
   }

   /*
    * If not running in foreground, create a child that will run as the
    * daemon.  The parent will keep SYSV init from continuing until it gets
    * a signal from the child (SIGHUP) that everything is read.
    */
   if (!foreground)
   {
      SINT32 pid;

      parent_pid = getpid();
      pid = fork();
      if (pid < 0)
      {
         printf("%s: could not fork!  Startup failed.\n", argv[0]);
         exit(-1);
      }

      if (pid  > 0)
      {
         /* this is the parent */
         signal(SIGHUP, sighup_catcher);
         signal(SIGCHLD, sighup_catcher);  // in case child dies
         while (parent_got_hup == 0)
         {
            sleep(30);
         }
         if (!parent_got_hup)
         {
            printf("%s: child daemon process not initialized!\n", argv[0]);
            exit(-1);
         }
         exit(0);
      }

      // Child process calls this to cleanup and setup its environment.
      compMd_initDaemon();
   }

   if (useConfiguredLogLevel)
   {
      // TODO: read saved logLevel from MDM and set it.
   }
   else
   {
      bcmuLog_setLevel(logLevel);
   }

   if (compMd_launchedAsCli(argv[0]))
   {
      ret = compMd_initCli(TR69_KEY_OFFSET, (void *) MDM_SHM_ATTACH_ADDR_TR69,
                           TR69_MSG_BUS, &msgHandle, &shmId);
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("tr69_mdmcli init failed ret=%d", ret);
         exit(-1);
      }
      r = tr69_cli_main();
   }
   else
   {
      // This will launch the bcm_msgd, init MDM, launch tr69c, xmpp, tr69_proxy
      ret = compMd_initTr69(myNamespaces, &msgHandle, &shmId, &g_tr69Pid
#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
      , &g_tr69Pid_2
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
      );
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("tr69_md init failed ret=%d", ret);
         exit(-1);
      }

      ret = init_zbus();
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("init zbus failed ret=%d", ret);
         exit(-1);
      }
      if (parent_pid != -1)
      {
         // Let parent know iniialization is done.
         kill(parent_pid, SIGHUP);
      }

      r = tr69_md_main();
   }

    return r;
}


/** This is the main loop of the tr69 MDM CLI.
 */
SINT32 tr69_cli_main()
{
   printf("\n\nEntering tr69 MDM CLI:\n");
   while (mdmCli_keepLooping())
   {
      mdmCli_processCliInput();
   }
   return 0;
}


/*************************************************************************
 *
 * Everything below this point is tr69_md specific operations.
 * maybe need to move to another file....
 *
 *************************************************************************/
static int isTr69cAlive(SINT32 instance)
{
   ProcThreadInfo info;
   SINT32 pid = 0;

   if (instance == 1)
   {
      pid = g_tr69Pid;
   }
#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
   else if (instance == 2)
   {
      pid = g_tr69Pid_2;
   }
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1

   if (sysUtl_getThreadInfoFromProc(pid, &info) == 0)
   {
      if (info.status != 'Z') // not a zombie process
         return 1;
   }
   return 0;
}


static void sendWanConnectionUpMsg(const char *intfName, CmsEntityId dstEid)
{
   CmsMsgHeader *msgHdr;
   char *dataPtr;
   UINT32 dataLen=0;
   CmsRet ret;

   if (IS_EMPTY_STRING(intfName))
   {
      bcmuLog_error("No intfName!");
      return;
   }

   bcmuLog_notice("Entered: intfName=%s", intfName);

   // Format of the data area is intfName<null>
   // Same as CMS classic.  See code in ssk (ssk2_connstatus.c)
   dataLen = strlen(intfName)+1;

   msgHdr = (CmsMsgHeader *) cmsMem_alloc(sizeof(CmsMsgHeader) + dataLen, ALLOC_ZEROIZE);
   if (msgHdr == NULL)
   {
      cmsLog_error("message header allocation of %d bytes failed", dataLen);
      return;
   }

   msgHdr->src = EID_TR69_MD;
   msgHdr->dst = dstEid;
   msgHdr->type = CMS_MSG_WAN_CONNECTION_UP;
   msgHdr->flags_event = 1;
   msgHdr->dataLength = dataLen;


   dataPtr = (char *) (msgHdr+1);
   sprintf(dataPtr, "%s", intfName);

   if ((ret = cmsMsg_send(msgHandle, msgHdr)) != CMSRET_SUCCESS)
   {
      cmsLog_error("failed to send event msg 0x%x to tr69c, ret=%d",
                   msgHdr->type, ret);
   }

   cmsMem_free(msgHdr);

   return;
}


// Send a simple (no data) event msg to tr69c.
static void sendSimpleMsg(CmsMsgType msgType, CmsEntityId dstEid)
{
   CmsMsgHeader msg;
   CmsRet ret;

   bcmuLog_notice("Entered: sending msg 0x%x", msgType);

   memset(&msg, 0, sizeof(msg));
   msg.src = EID_TR69_MD;
   msg.dst = dstEid;
   msg.type = msgType;
   msg.flags_event = 1;

   if ((ret = cmsMsg_send(msgHandle, &msg)) != CMSRET_SUCCESS)
   {
      cmsLog_error("failed to send event msg 0x%x to tr69c, ret=%d",
                   msg.type, ret);
   }

   return;
}


PubSubInterfaceMsgBody defaultLanInterfaceMsgBody;
PubSubInterfaceMsgBody defaultWanInterfaceMsgBody;

static void processNotifyEventMsg(CmsMsgHeader *msg)
{
   cmsLog_notice("Entered: eventType=%d", msg->wordData);

   if (msg->wordData == PUBSUB_EVENT_INTERFACE)
   {
       PubSubInterfaceMsgBody *intfData = (PubSubInterfaceMsgBody*)(msg + 1);

       cmsLog_notice("pubCompName %s, intfName=%s, isUpstream=%d, isLayer3=%d, isLayer2=%d, isLinkUp=%d, fullpath=%s, tags=%s",
                   intfData->pubCompName,
                   intfData->intfName, intfData->isUpstream,
                   intfData->isLayer3, intfData->isLayer2,
                   intfData->isLinkUp, intfData->fullpath,
                   intfData->tags);

       // Look at the tags and save the Default_LAN and Default_WAN intf data
       // for later use.
       if (strstr(intfData->tags, PUBSUB_INTF_TAG_DEFAULT_LAN))
       {
          cmsLog_debug("Detected a Default_LAN intf, copy");
          memcpy(&defaultLanInterfaceMsgBody, intfData, sizeof(defaultLanInterfaceMsgBody));
          if (intfData->isIpv4Up &&
              !cmsUtl_isZeroIpvxAddress(CMS_AF_SELECT_IPVX, intfData->ipv4Addr))
          {
             // tr69c uses this msg for LAN up as well.
             sendWanConnectionUpMsg(intfData->intfName, EID_TR69C);
          }
       }
       else if (strstr(intfData->tags, PUBSUB_INTF_TAG_DEFAULT_WAN))
       {
          cmsLog_debug("Detected a Default_WAN intf, copy");
          memcpy(&defaultWanInterfaceMsgBody, intfData, sizeof(defaultWanInterfaceMsgBody));
       }

       if (intfData->isUpstream &&
           intfData->isLayer3 &&
           (intfData->isIpv4Up || intfData->isIpv6Up))
       {
          // This case covers ANY_WAN or a specific wan intfName.
          sendWanConnectionUpMsg(intfData->intfName, EID_TR69C);
#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
          sendWanConnectionUpMsg(intfData->intfName, EID_TR69C_2);
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
#ifdef DMP_DEVICE2_XMPPBASIC_1
          sendWanConnectionUpMsg(intfData->intfName, EID_XMPPC);
#endif
       }
   }
   else if (msg->wordData == PUBSUB_EVENT_KEY_VALUE)
   {
      PubSubKeyValueMsgBody *data = (PubSubKeyValueMsgBody*)(msg + 1);
      if (!strncmp(data->key, PUBSUB_KEY_MDM_NOTIFICATION_PREFIX,
                       strlen(PUBSUB_KEY_MDM_NOTIFICATION_PREFIX)))
      {
         sendSimpleMsg(CMS_MSG_TR69_ACTIVE_NOTIFICATION, EID_TR69C);
#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
         sendSimpleMsg(CMS_MSG_TR69_ACTIVE_NOTIFICATION, EID_TR69C_2);
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
      }
      else if (!cmsUtl_strcmp(data->key, PUBSUB_KEY_ATM_OAM_DIAG_COMPLETE))
      {
         sendSimpleMsg(CMS_MSG_ATM_OAM_DIAG_COMPLETE, EID_TR69C);
      }
      else if (!cmsUtl_strcmp(data->key, PUBSUB_KEY_DSL_LOOP_DIAG_COMPLETE))
      {
         sendSimpleMsg(CMS_MSG_DSL_LOOP_DIAG_COMPLETE, EID_TR69C);
      }
      else if (!cmsUtl_strcmp(data->key, PUBSUB_KEY_DSL_SELT_DIAG_COMPLETE))
      {
         sendSimpleMsg(CMS_MSG_DSL_SELT_DIAG_COMPLETE, EID_TR69C);
      }
      else if (!cmsUtl_strcmp(data->key, PUBSUB_KEY_PING_DIAG_COMPLETE))
      {
         sendSimpleMsg(CMS_MSG_PING_STATE_CHANGED, EID_TR69C);
#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
         sendSimpleMsg(CMS_MSG_PING_STATE_CHANGED, EID_TR69C_2);
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
      }
      else if (!cmsUtl_strcmp(data->key, PUBSUB_KEY_TRACERT_DIAG_COMPLETE))
      {
         sendSimpleMsg(CMS_MSG_TRACERT_STATE_CHANGED, EID_TR69C);
#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
         sendSimpleMsg(CMS_MSG_TRACERT_STATE_CHANGED, EID_TR69C_2);
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
      }
      else if (!cmsUtl_strcmp(data->key, PUBSUB_KEY_UPLOAD_DIAG_COMPLETE))
      {
         sendSimpleMsg(CMS_MSG_UPLOAD_DIAG_COMPLETE, EID_TR69C);
#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
         sendSimpleMsg(CMS_MSG_UPLOAD_DIAG_COMPLETE, EID_TR69C_2);
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
      }
      else if (!cmsUtl_strcmp(data->key, PUBSUB_KEY_DOWNLOAD_DIAG_COMPLETE))
      {
         sendSimpleMsg(CMS_MSG_DOWNLOAD_DIAG_COMPLETE, EID_TR69C);
#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
         sendSimpleMsg(CMS_MSG_DOWNLOAD_DIAG_COMPLETE, EID_TR69C_2);
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
      }
      else if (!cmsUtl_strcmp(data->key, PUBSUB_KEY_UDPECHO_DIAG_COMPLETE))
      {
         sendSimpleMsg(CMS_MSG_UDPECHO_DIAG_COMPLETE, EID_TR69C);
      }
      else if (!cmsUtl_strcmp(data->key, PUBSUB_KEY_OBUDPST_DIAG_COMPLETE))
      {
         sendSimpleMsg(CMS_MSG_OBUDPST_DIAG_COMPLETE, EID_TR69C);
      }
      else if (!cmsUtl_strcmp(data->key, PUBSUB_KEY_ETHCABLE_DIAG_COMPLETE))
      {
         sendSimpleMsg(CMS_MSG_ETHCABLE_DIAG_COMPLETE, EID_TR69C);
      }
      else if (!cmsUtl_strcmp(data->key, PUBSUB_KEY_SERVERSELECTION_DIAG_COMPLETE))
      {
         sendSimpleMsg(CMS_MSG_SERVERSELECTION_DIAG_COMPLETE, EID_TR69C);
      }
      else if (!cmsUtl_strcmp(data->key, PUBSUB_KEY_WL_DIAG_COMPLETE))
      {
         sendSimpleMsg(CMS_MSG_WL_DIAG_COMPLETE, EID_TR69C);
      }
      else
      {
         cmsLog_error("got notified of unsupported key value change (key=%s)", data->key);
      }
   }
   else
   {
      cmsLog_error("got notified of unsupported change, wordData=%d", msg->wordData);
   }

   return;
}


void processAnyLanWanIntfStatus(CmsMsgHeader *msg)
{
   CmsEntityId tmpSrc;
   PubSubInterfaceMsgBody *body = (PubSubInterfaceMsgBody *)(msg+1);

   // make sure that by default, the reply body says ipv4 and ipv6 are not up.
   body->isIpv4Up = FALSE;
   body->isIpv6Up = FALSE;

   if (!cmsUtl_strcmp(body->intfName, MDMVS_LAN))
   {
      if (!IS_EMPTY_STRING(defaultLanInterfaceMsgBody.intfName))
      {
         bcmuLog_debug("send back my copy of default_LAN");
         memcpy(body, &defaultLanInterfaceMsgBody, sizeof(PubSubInterfaceMsgBody));
      }
   }
   else if (!cmsUtl_strcmp(body->intfName, MDMVS_ANY_WAN))
   {
      if (!IS_EMPTY_STRING(defaultWanInterfaceMsgBody.intfName))
      {
         bcmuLog_debug("send back my copy default_WAN");
         memcpy(body, &defaultWanInterfaceMsgBody, sizeof(PubSubInterfaceMsgBody));
      }
   }
   else
   {
      cmsLog_error("Wrong intf name %s", body->intfName);
   }

   // Send the reply
   tmpSrc = msg->src;
   msg->src = msg->dst;
   msg->dst = tmpSrc;
   msg->flags_request = 0;
   msg->flags_response = 1;
   cmsMsg_send(msgHandle, msg);

   return;
}


/* This function distributes message to tr69c instances(tr69c_1/tr69c_2).
** Although each tr69c instance only registers the interest in events, e.g. CMS_MSG_ACS_CONFIG_CHANGED.
** pls see registerInterestInEvent(CMS_MSG_ACS_CONFIG_CHANGED, TRUE, interestedConfigId, strlen(interestedConfigId)+1);
** however, this mechanism may not work in BDK if the message is triggered from remote data-model, 
** instead, all message come to tr69_md in this case.
** So, tr69_md needs to distribute them properly, like smd did via distributeEventMessage() with matchData.
*/
void distributeMessageToTr69c(CmsMsgHeader *msg, UBOOL8 checkShutdown)
{
   SINT32 instance = 1;
   CmsEntityId dstEid = EID_TR69C;

   bcmuLog_debug("Enter: msg 0x%x, data=%s", msg->type, msg->dataLength ? ((char *)(msg+1)) : "");

#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
   if ((msg->dataLength > 0) && !cmsUtl_strcmp((char *)(msg+1), MULTI_TR69C_CONFIG_INDEX_2))
   {
      instance = 2;
      dstEid = EID_TR69C_2;
   }
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1

   if (checkShutdown)
   {
      if (!bcmUtl_isShutdownInProgress())
      {
         if (isTr69cAlive(instance))
         {
            goto forward;
         }
         else // re-launch tr69c
         {
            BcmRet ret;
            SINT32 tr69Pid;

            collectZombiesFunc(NULL);
            ret = compMd_launchTr69c(shmId, 0, &tr69Pid, instance);
            if (ret != BCMRET_SUCCESS)
            {
               bcmuLog_error("Launch of tr69c(%d) failed!, ret=%d", ret, instance);
               return;
            }

#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
            if (instance == 2)
            {
               g_tr69Pid_2 = tr69Pid;
            }
            else
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
            {
               g_tr69Pid = tr69Pid;
            }
         }
      }
   }
   else if (isTr69cAlive(instance))
   {
      // just forward to tr69c.
      goto forward;
   }

   return;

forward:
   bcmuLog_debug("Forwarding msg 0x%x to tr69c(%d)", msg->type, instance);
   msg->dst = dstEid;
   cmsMsg_send(msgHandle, msg);
}


/** CMS messages sent to tr69_md or has unknown destination will first come
 *  here.  If we do not process it here (msgProcessed = 0), then
 *  compMd_processMsgWithTimeout() will attempt to process it.
  */
int tr69Md_processSpecificCmsMessage(CmsMsgHeader *msg)
{
   int msgProcessed = 0;

   bcmuLog_notice("got msg type=0x%x src=%d dst=%d",
                  msg->type, msg->src, msg->dst);

   switch(msg->type)
   {
      case CMS_MSG_REGISTER_EVENT_INTEREST:
         bcmuLog_debug("register interest in 0x%x from %d (0x%d)",
                       msg->wordData, msg->src, msg->src);
         if (msg->wordData == CMS_MSG_WAN_CONNECTION_UP)
         {
            // tr69c is already auto-subscribed to all interface events in
            // sys_directory, so we don't have to tell sys_directory anything.
         }
         else if ((msg->wordData == CMS_MSG_TR69_ACTIVE_NOTIFICATION) ||
                  (msg->wordData == CMS_MSG_DSL_LOOP_DIAG_COMPLETE) ||
                  (msg->wordData == CMS_MSG_DSL_SELT_DIAG_COMPLETE))
         {
            // sys_directory has already auto-subscribed us to these keys,
            // so no need to do anything (see isTr69AutoSubscribedKey() in
            // sysdir.c
         }

         compMd_sendReply(msgHandle, msg, (CmsRet) BCMRET_SUCCESS);
         msgProcessed = 1;
         break;

      case CMS_MSG_UNREGISTER_EVENT_INTEREST:
         // In BDK mode, we don't keep track whether tr69c is subscribed or
         // unsubscribed to various messages.  So just reply success here.
         compMd_sendReply(msgHandle, msg, (CmsRet) BCMRET_SUCCESS);
         msgProcessed = 1;
         break;

      case CMS_MSG_NOTIFY_EVENT:
         // sys_directory (actually sysdir_notifier) sends us this msg
         // when any interface status has changed.
         processNotifyEventMsg(msg);
         msgProcessed = 1;
         break;

      case CMS_MSG_GET_EVENT_STATUS:
      {
         if ((msg->flags_request == 1) &&
             (msg->wordData == PUBSUB_EVENT_INTERFACE))
         {
            PubSubInterfaceMsgBody *body = (PubSubInterfaceMsgBody *)(msg+1);
            // tr69_md will "intercept" GET_EVENT_STATUS messages for
            // intfName of LAN and ANY_WAN because sys_directory does not
            // know how to handle those.  Normal interface names are not
            // processed here, allow to pass through to common message handler
            // which will forward it to sys_directory.
            if (!cmsUtl_strcmp(body->intfName, MDMVS_LAN) ||
                !cmsUtl_strcmp(body->intfName, MDMVS_ANY_WAN))
            {
               processAnyLanWanIntfStatus(msg);
               // Tell bcm_comp_md that we already handled this message.
               msgProcessed = 1;
            }
         }
         break;
      }

      case CMS_MSG_ACS_CONFIG_CHANGED:
      case CMS_MSG_TR69C_CONFIG_CHANGED:
      case CMS_MSG_STUN_CONFIG_CHANGED:
      case CMS_MSG_MANAGEABLE_DEVICE_NOTIFICATION_LIMIT_CHANGED:
         // The RCL handler function sends to smd, but in BDK, it will 
         // come to tr69_md.  Just forward to tr69c.
         // For some reason, during system shutdown, one of these msgs is sent
         // to tr69_md (probably ACS_CONFIG_CHANGED or TR69C_CONFIG_CHANGED).
         // If shutdown is in progress, do not forward the message or try
         // to launch/re-launch tr69c.
         distributeMessageToTr69c(msg, TRUE);
         msgProcessed = 1;
         break;

      case CMS_MSG_TR69_GETRPCMETHODS_DIAG:
         distributeMessageToTr69c(msg, FALSE);
         msgProcessed = 1;
         break;

      case CMS_MSG_TERMINATE:
      {
         cmsLog_notice("got CMS_MSG_TERMINATE, shutdownInProgress=%d", bcmUtl_isShutdownInProgress());
         compMd_cleanupTr69();

         // Even though we handled the message here, leave msgProcessed = 0
         // so that the common handler for CMS_MSG_TERMINATE in bcm_comp_md.c
         // will get executed.
         msgProcessed = 0;
         break;
      }

      default:
         // Leave msgProcessed at 0 so the common message processing function
         // will try to process this message.
         break;
   }

   // compMd_processMsg will free the msg buf, so don't do it here.
   cmsLog_debug("Exit: msgProcessed=%d", msgProcessed);
   return msgProcessed;
}


static void collectZombiesTr69c(SINT32 tr69Pid)
{
   ProcThreadInfo procThreadInfo;

   bcmuLog_debug("Entered: tr69Pid=%d", tr69Pid);

   if (tr69Pid <= 0)
      return;

   if (sysUtl_getThreadInfoFromProc(tr69Pid, &procThreadInfo) < 0)
      return;

   if (procThreadInfo.status == 'Z') // zombie process
   {
      // We should be able to collect the child immediately since it is already
      // in Zombie state, but give it 20ms just in case.
      compMd_collectChild(tr69Pid, 20);
   }
}


// Always return TRUE to keep periodic zombie process collection
int collectZombiesFunc(void *ctxData __attribute__((unused)))
{
   collectZombiesTr69c(g_tr69Pid);

#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
   collectZombiesTr69c(g_tr69Pid_2);
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1

   return TRUE;
}



/** Initialize the BCM Z-Bus.  Must do it here instead of compMd_initTr69
  * because Z-Bus is only needed by the BDK management daemon.
  * bcm_comp_md is used in RDK environment and must not have any dependencies/
  * bindings to ZBus.
  */
BcmRet init_zbus()
{
   int msgFd=0;
   ZbusConfig busConfig;
   ZbusMethodContext *methodCtx=NULL;

   memset(&msgConfig, 0, sizeof(msgConfig));
   cmsMsg_getEventHandle(msgHandle, &msgFd);
   msgConfig.msgHandle = msgHandle;
   msgConfig.shmIdPtr = &shmId;
   msgConfig.processSpecificCmsMessageFp = tr69Md_processSpecificCmsMessage;
   msgConfig.zbusConfig.processPublishEventFp = zbus_out_publishEvent;
   msgConfig.zbusConfig.processSubscribeEventFp = zbus_out_subscribeEvent;
   msgConfig.zbusConfig.processGetEventStatusFp = zbus_out_getEventStatus;

   memset(&busConfig, 0, sizeof(busConfig));
   busConfig.msgFd = msgFd;
   busConfig.processBcmMsgFp = compMd_processMsgWith35msTimeout;  //common compMd msg handler
   busConfig.msgData = &msgConfig;
   busConfig.processNotifyEventFp = compMd_processNotifyEvent; // get notified of subscribed event changes

   // collect zombie process per 5 seconds.
   busConfig.periodicTimeoutMs = 5 * MSECS_IN_SEC;
   busConfig.periodicTimeoutFp = collectZombiesFunc;

   snprintf(busConfig.busName, sizeof(busConfig.busName), "%s", TR69_MD_BUS_NAME);
   snprintf(busConfig.objPath, sizeof(busConfig.objPath), "%s", TR69_MD_OBJECT_PATH);
   snprintf(busConfig.intfName, sizeof(busConfig.intfName), "%s", TR69_MD_INTERFACE_NAME);

   // Get the standard list of inbound methods.
   // We can also add our own methods to this list later.
   zbusIntf_getMethodBuilder(&methodCtx);
   zbusIntf_addCompMdMethods(methodCtx);
   zbusIntf_init(&busConfig, methodCtx);

   return BCMRET_SUCCESS;
}


/** This is the main loop of tr69 management daemon.
 */
SINT32 tr69_md_main()
{
   int rv = 0;

   bcmuLog_notice("Entered:");

   bcmuLog_notice("going into Z-Bus mainLoop with shmId %d", shmId);
   rv = zbusIntf_mainLoop();

   if (system("killall tr69_proxy 2>/dev/null") == -1)
   {
      bcmuLog_error("Failed to killall tr69_proxy");
   }

   cmsMdm_cleanup();
   cmsMsg_cleanup(&msgHandle);
   cmsLog_cleanup();

   cmsLog_notice("exiting with rv=%d", rv);
   return rv;
}

