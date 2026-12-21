/***********************************************************************
   <:copyright-BRCM:2023:proprietary:standard

   Copyright (c) 2023 Broadcom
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
#include <stdbool.h>
#include <sys/wait.h>
#include <netdb.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <semaphore.h>
#include <sys/prctl.h>

#include "bcm_retcodes.h"
#include "sysutil.h"
#include "cms_msg.h"
#include "cms_util.h"
#include "bcm_ulog.h"
#include "bcm_fsutils.h"
#include "cms_msg_pubsub.h"
#include <sysutil_net.h>
#include "prctl.h"

#ifdef BRCM_BDK_BUILD
#include "bcm_zbus_intf.h"
#include "bdk_dbus.h"
#include "bcm_comp_md.h" // for CompMdProcessMsgConfig
#endif // #endif BRCM_BDK_BUILD

#define TIMEOUT_MSEC 1000      // 1 seconds 
static void *msgHandle = NULL; // This is the audio_md's msgHandle
static pthread_t nsTaskId = -1;// network status task id
static int nsTaskRunning = 1;  // network task running variable for while loop    
static int gNetworkStatus = 0; // global network status variable
static sem_t nsSignal;         // network status signalling semaphore   

#ifdef BRCM_BDK_BUILD // #ifdef BRCM_BDK_BUILD 

#define DEFAULT_WAN "eth0.1"
#define WIFI_0 "wl0" // wl0 uses the 2.4G 
#define WIFI_1 "wl1" // wl1 uses the 5G

// Used by daemonization code (!foreground)
static int parent_pid = -1;
static int parent_got_hup = 0;
static CompMdProcessMsgConfig msgConfig; /* passed to ZBus */
static void sighup_catcher(int sig_num);
static void compMd_initAudioNorth();
static void compMd_deInitAudioNorth();
static int audio_md_main();
static BcmRet init_zbus();
static void audioMd_processNotifyEvent(void *arg, CmsMsgHeader *msg);
static int audioMd_processSpecificCmsMessage(CmsMsgHeader *msg);
static int processSubscribe(bool subscribe, const char *intfName);

#else // #else BRCM_CMS_BUILD

static int proceed = 1;
static void init_cms(void);
static void deinit_cms(void);
static void signal_handle(int sig_num, siginfo_t *sig_info, void *arg);
void register_event(int event);
void deregister_event(int event);
static int processCmsMsg(void *arg);

#endif // #endif BRCM_BDK_BUILD

#ifdef BRCM_PIPEWIRE_BUILD
int pipewire_pid = CMS_INVALID_PID;
static int launch_pipewire_app();
static int stop_pipewire_app();
#endif

#ifdef BRCM_BDK_BUILD // #ifdef BRCM_BDK_BUILD

/*****************************************************************************
* FUNCTION:   sighup_catcher
*
* PURPOSE:    signal handler for hang up signal  
*
* PARAMETERS: sig_num
*
* RETURNS:    None
*
* NOTES:      None
*
*****************************************************************************/
static void sighup_catcher(int sig_num)
{
   (void)sig_num;
   parent_got_hup = 1;
}

/*****************************************************************************
* FUNCTION:   usage
*
* PURPOSE:    audio_md usage flags 
*
* PARAMETERS: None 
*
* RETURNS:    None
*
* NOTES:      None
*
*****************************************************************************/
static void usage()
{
   printf("usage: audio_md [-f] [-v num]\n");
   return;
}

#endif // #endif BRCM_BDK_BUILD

#ifdef BRCM_PIPEWIRE_BUILD
/*****************************************************************************
* FUNCTION:   launch_ffv_app
*
* PURPOSE:    launch ffv app 
*
* PARAMETERS: None 
*
* RETURNS:    on success, zero is returned
*             on error, -1 is returned
*
* NOTES:      None
*
*****************************************************************************/
static int launch_pipewire_app()
{
   BcmRet ret = BCMRET_SUCCESS;
   const char *prefix = "/bin";
   char appArgs[32];

   snprintf(appArgs, sizeof(appArgs), "start &");

   if (pipewire_pid == CMS_INVALID_PID)
   {
      bcmuLog_notice("Calling '%s/pipewire.sh %s'", prefix, appArgs);

      ret = prctl_launchApp(prefix, "pipewire.sh", appArgs, &pipewire_pid);
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("Could not launch pipewire app, ret=%d", ret);
         pipewire_pid = CMS_INVALID_PID;
         return ret;
      }

      bcmuLog_notice("init done! pipewire app pid=%d", pipewire_pid);
   }
   return ret;
}

/*****************************************************************************
* FUNCTION:   stop_pipewire_app
*
* PURPOSE:    stop pipewire app 
*
* PARAMETERS: None 
*
* RETURNS:    on success, zero is returned
*             on error, -1 is returned
*
* NOTES:      None
*
*****************************************************************************/
static int stop_pipewire_app()
{
   int ret = 0;

   if (pipewire_pid != CMS_INVALID_PID)
   {
      // SIGKILL kills the child processes (and SIGTERM doesn't kill the child processes).
      ret = kill(pipewire_pid, SIGKILL);
      if (ret < 0)
      {
         bcmuLog_error("Could not stop pipewire app, error=%d", -errno);
      }
      else 
      {
         pipewire_pid = CMS_INVALID_PID;
         bcmuLog_notice("pipewire stop!");
      }
   }

   return ret;
}
#endif /* BRCM_PIPEWIRE_BUILD */

/***************************************************************************
* FUNCTION:   networkStatus
*
* PURPOSE:    check the internet status and start/stop applications  
*
* PARAMETERS: void pointer
*
* RETURNS:    void (NULL) pointer
*
* NOTES:      networkStatus thread start routine. 
*
 ****************************************************************************/
static void *networkStatus(void *arg)
{
   struct hostent *host;
   char hostname[] = "www.google.com";
   struct sockaddr_in addr;
   struct timeval timeout;
   timeout.tv_sec = 1;
   timeout.tv_usec = 0;
   int port = 443, i, checkPass=0;

   bcmuLog_notice("%s: starting networkStatus task...", __func__);
   prctl(PR_SET_NAME, "networkStatus", 0, 0, 0);

#ifdef BRCM_PIPEWIRE_BUILD
   launch_pipewire_app();
#endif

   while (nsTaskRunning)
   {
      // wait for network status
      sem_wait(&nsSignal);

      // if network is up check the internet connectivity
      if (gNetworkStatus)
      {
         if ((host = gethostbyname(hostname)) != NULL)
         {
            // We can trigger the network interface event by pluging in/out the
            // WAN side ethernet cable or Wifi command like 'wl up/down'.
            // Currently, we are doing few tries to check internet connectivity.
            // In future, independent internet heart beat mechanishm can be added.
            for (i = 0; i < 3; i++)
            {
               int fd = socket(AF_INET, SOCK_STREAM, 0);

               setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, (char *)&timeout, sizeof(timeout));
               setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, (char *)&timeout, sizeof(timeout));

               addr.sin_family = AF_INET;
               addr.sin_port = htons(port);
               memcpy(&addr.sin_addr.s_addr, host->h_addr, 4);

               if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) == 0)
               {
                  checkPass++;
                  bcmuLog_notice("connect: checkPass:%d", checkPass);
               }
               close(fd);

               if (checkPass)
               {
                  bcmuLog_notice("internet up.starting the apps...!");

                  /* start the apps 
                   * Call launch_xxx_app(); function here
                   */
                  break;
               }
            }
            checkPass = 0;
   
         }
         else
         {
            bcmuLog_error("internet is not up. check the DNS settings!");
         }
      }
      else
      {
         bcmuLog_notice("network down.shutting down the apps...");
      }
   }

#ifdef BRCM_PIPEWIRE_BUILD
   stop_pipewire_app();
#endif

   return NULL;
}

#ifdef BRCM_BDK_BUILD // #ifdef BRCM_BDK_BUILD

/*****************************************************************************
* FUNCTION:   processSubscribe
*
* PURPOSE:    subscribe/unsubscribe interface events  
*
* PARAMETERS: bool subscirbe=true (or unsubscribe=false) 
*             interface name. 
*
* RETURNS:    return 0
*
* NOTES:      for south-side bus extensibility
*
*****************************************************************************/
static int processSubscribe(bool subscribe, const char *intfName)
{
   BcmRet ret;
   char msgBuf[sizeof(CmsMsgHeader) + sizeof(PubSubInterfaceMsgBody)] = {0};
   CmsMsgHeader *msg = (CmsMsgHeader *)msgBuf;
   CmsMsgHeader *msgResp = NULL;
   PubSubInterfaceMsgBody *body = (PubSubInterfaceMsgBody *)(msg + 1);
   char *compName = BDK_COMP_AUDIO;

   // Fill out the parts of the msg structure needed by zbus_out_publishEvent.
   msg->type = (subscribe ? CMS_MSG_SUBSCRIBE_EVENT : CMS_MSG_UNSUBSCRIBE_EVENT);
   msg->flags_request = (subscribe ? 1 : 0); // subscribe is a request/response
   msg->flags_event = (subscribe ? 0 : 1);   // unsubscribe is an event
   msg->wordData = PUBSUB_EVENT_INTERFACE;
   msg->dataLength = sizeof(PubSubInterfaceMsgBody);

   // When we send out the request, we only need to fill in the intfName.
   strncpy(body->intfName, intfName, sizeof(body->intfName) - 1);
   body->intfName[sizeof(body->intfName) - 1] = '\0';

   ret = zbus_out_subscribeEvent(compName, msg, &msgResp);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("subscribeEvent failed, ret=%d", ret);
      return -1;
   }

   if (msgResp->dataLength != sizeof(PubSubInterfaceMsgBody))
   {
      bcmuLog_error("Unexpected length in response, got %d, expected %zu\n",
                    msgResp->dataLength, sizeof(PubSubInterfaceMsgBody));
      CMSMEM_FREE_BUF_AND_NULL_PTR(msgResp);
      return -1;
   }

   // pointer to the returned data
   body = (PubSubInterfaceMsgBody *)(msgResp + 1);
   bcmuLog_notice("pubCompName %s, intfName=%s, isUpstream=%d, isLayer3=%d, isLayer2=%d, isLinkUp=%d, fullpath=%s, addDataLen(%d)=%s ",
                 body->pubCompName,
                 body->intfName, body->isUpstream,
                 body->isLayer3, body->isLayer2,
                 body->isLinkUp, body->fullpath,
                 body->additionalDataLen,
                 body->additionalDataLen > 0 ? (char *)(body + 1) : "NULL");

   CMSMEM_FREE_BUF_AND_NULL_PTR(msgResp);
   return 0;
}

/*****************************************************************************
* FUNCTION:   audioMd_processSpecificCmsMessage
*
* PURPOSE:    process handler for specific CMS messages 
*
* PARAMETERS: msg - CmsMsgHeader pointer
*
* RETURNS:    return 1
*
* NOTES:      for south-side bus extensibility
*
*****************************************************************************/
static int audioMd_processSpecificCmsMessage(CmsMsgHeader *msg)
{
   bcmuLog_notice("got msg type=0x%x src=%d dst=%d",
                  msg->type, msg->src, msg->dst);
   return 1; 
}

/*****************************************************************************
* FUNCTION:   audioMd_processNotifyEvent
*
* PURPOSE:    process event notifier for hal 
*
* PARAMETERS: arg - arguments
*             msg - CmsMsgHeader pointer
*
* RETURNS:    None
*
* NOTES:      None
*
*****************************************************************************/
static void audioMd_processNotifyEvent(void *arg, CmsMsgHeader *msg)
{
   if (msg == NULL)
   {
      bcmuLog_error("msg is NULL");
      return;
   }

   bcmuLog_notice("Entered: msg type=0x%x wordData=%d len=%d dst=%d",
                  msg->type, msg->wordData, msg->dataLength, msg->dst);

   if (msg->type == CMS_MSG_NOTIFY_EVENT && msg->wordData == PUBSUB_EVENT_INTERFACE)
   {
      PubSubInterfaceMsgBody *intfData = (PubSubInterfaceMsgBody *)(msg + 1);
      bcmuLog_notice("pubCompName %s, intfName=%s, isUpstream=%d, isLayer3=%d, isLayer2=%d, isLinkUp=%d, fullpath=%s, tags=%s, addDataLen(%d)=%s",
                    intfData->pubCompName,
                    intfData->intfName, intfData->isUpstream,
                    intfData->isLayer3, intfData->isLayer2,
                    intfData->isLinkUp, intfData->fullpath,
                    intfData->tags, intfData->additionalDataLen,
                    intfData->additionalDataLen > 0 ? (char *)(intfData + 1) : "NULL");
      if (intfData->isLayer3)
      {
         bcmuLog_notice("dnsServers=%s\n", intfData->dnsServers);
      }

      if (!cmsUtl_strcmp(intfData->intfName, DEFAULT_WAN))
      {
         if (intfData->isUpstream &&
             intfData->isLayer3 &&
             (intfData->isIpv4Up || intfData->isIpv6Up))
         {
            bcmuLog_notice("WAN is up");
            gNetworkStatus = 1;
            sem_post(&nsSignal);
         }
         else
         {
            bcmuLog_notice("WAN is down");
            gNetworkStatus = 0;
            sem_post(&nsSignal);
         }
      }

      if ((!cmsUtl_strcmp(intfData->intfName, WIFI_0)) || (!cmsUtl_strcmp(intfData->intfName, WIFI_1)))
      {
         if (intfData->isLinkUp)
         {
            bcmuLog_notice("Wi-Fi link status is up");
            gNetworkStatus = 1;
            sem_post(&nsSignal);
         }
         else
         {
            bcmuLog_notice("Wi-Fi link status is donw");
            gNetworkStatus = 0;
            sem_post(&nsSignal);
         }
      }
   }
   CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
   return;
}

/*****************************************************************************
* FUNCTION:   init_zbus
*
* PURPOSE:    initialize the generic zbus
*
* PARAMETERS: None
*
* RETURNS:    None
*
* NOTES:      None
*
*****************************************************************************/
static BcmRet init_zbus()
{
   int msgFd = 0;
   ZbusConfig busConfig;
   ZbusMethodContext *methodCtx = NULL;

   /* initialize the generic zbus */
   bcmuLog_notice("Entered:");

   memset(&msgConfig, 0, sizeof(msgConfig));
   cmsMsg_getEventHandle(msgHandle, &msgFd);
   msgConfig.msgHandle = msgHandle;
   msgConfig.processSpecificCmsMessageFp = audioMd_processSpecificCmsMessage;
   msgConfig.zbusConfig.processPublishEventFp = zbus_out_publishEvent;
   msgConfig.zbusConfig.processSubscribeEventFp = zbus_out_subscribeEvent;
   msgConfig.zbusConfig.processGetEventStatusFp = zbus_out_getEventStatus;

   memset(&busConfig, 0, sizeof(busConfig));
   busConfig.msgFd = msgFd;
   busConfig.msgData = &msgConfig;
   busConfig.processNotifyEventFp = audioMd_processNotifyEvent;
   snprintf(busConfig.busName, sizeof(busConfig.busName), "%s", AUDIO_MD_BUS_NAME);
   snprintf(busConfig.objPath, sizeof(busConfig.objPath), "%s", AUDIO_MD_INTERFACE_NAME);
   snprintf(busConfig.intfName, sizeof(busConfig.intfName), "%s", AUDIO_MD_OBJECT_PATH);

   zbusIntf_getMethodBuilder(&methodCtx);
   zbusIntf_addNotifyMethod(methodCtx);
   zbusIntf_init(&busConfig, methodCtx);

   return BCMRET_SUCCESS;
}

/*****************************************************************************
* FUNCTION:   compMd_initAudioNorth
*
* PURPOSE:    initialize the messaging system  
*
* PARAMETERS: None
*
* RETURNS:    None
*
* NOTES:      None
*
*****************************************************************************/
static void compMd_initAudioNorth(void)
{
   int ret;

   /* connect to message bus */
   if ((ret = cmsMsg_initOnBusWithTimeout(EID_AUDIO_MD, 0, SYSMGMT_MSG_BUS, TIMEOUT_MSEC, &msgHandle)) != CMSRET_SUCCESS)
   {
      bcmuLog_error("cmsMsg_initOnBus failed, ret=%d", ret);
      return;
   }

   /* subscribe events for WLAN and Wi-Fi link status. 
    * either WLAN or Wi-fi interface is used at a time.  
    */
   processSubscribe(TRUE, DEFAULT_WAN); // eth0.1 default WAN interface
   processSubscribe(TRUE, WIFI_0);      // wl0 for Wi-Fi link status
   processSubscribe(TRUE, WIFI_1);      // wl1 for Wi-Fi link status

   /* init the northbound interface for zbus */
   ret = init_zbus();
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("init zbus failed ret=%d", ret);
      exit(-1);
   }

   /* network status task */
   if (pthread_create(&nsTaskId, NULL, networkStatus, NULL) != 0)
   {
      bcmuLog_error("failed to create networkStatus task");
      return;
   }
   sem_init(&nsSignal, 0, 0);
}

/*****************************************************************************
* FUNCTION:   compMd_deInitAudioNorth
*
* PURPOSE:    deregister the registered events  
*
* PARAMETERS: None
*
* RETURNS:    None
*
* NOTES:      None
*
*****************************************************************************/
static void compMd_deInitAudioNorth(void)
{
   /* un-subscribe events for WLAN and Wi-Fi link status */
   processSubscribe(FALSE, DEFAULT_WAN); // eth0.1 default WAN interface
   processSubscribe(FALSE, WIFI_0);    // wl0 for Wi-Fi link status
   processSubscribe(FALSE, WIFI_1);    // wl1 for Wi-Fi link status

   nsTaskRunning = 0;
   sem_post(&nsSignal);
   pthread_join(nsTaskId, NULL);
   sem_destroy(&nsSignal);
}

#else // #else BRCM_CMS_BUILD

/*****************************************************************************
* FUNCTION:   processCmsMsg
*
* PURPOSE:    process handler for CMS messages
*
* PARAMETERS: arg - void pointer 
*
* RETURNS:    BCMRET_SUCCESS
*
* NOTES:      None
*
*****************************************************************************/
static int processCmsMsg(void *arg)
{
   int ret;
   CmsMsgHeader *msgHdr = NULL;

   ret = cmsMsg_receiveWithTimeout(msgHandle, &msgHdr, 1000);
   if (ret == CMSRET_SUCCESS)
   {
      switch (msgHdr->type)
      {
         
      case CMS_MSG_WIFI_LINK_UP:
      {
         cmsLog_notice("CMS_MSG_WIFI_LINK_UP");
         gNetworkStatus = 1;
         sem_post(&nsSignal);
         break;
      }

      case CMS_MSG_WIFI_LINK_DOWN:
      {
         cmsLog_notice("CMS_MSG_WIFI_LINK_DOWN");
         gNetworkStatus = 0;
         sem_post(&nsSignal);
         break;
      }

      case CMS_MSG_WAN_CONNECTION_UP:
      {
         cmsLog_notice("CMS_MSG_WAN_CONNECTION_UP");
         gNetworkStatus = 1;
         sem_post(&nsSignal);
         break;
      }

      case CMS_MSG_WAN_CONNECTION_DOWN:
      {
         cmsLog_notice("CMS_MSG_WAN_CONNECTION_DOWN");
         gNetworkStatus = 0;
         sem_post(&nsSignal);
         break;
      }

      default:
         break;
      }
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(msgHdr);
   return BCMRET_SUCCESS;
}

/*****************************************************************************
* FUNCTION:   init_cms
*
* PURPOSE:    CMS message interface initialization  
*
* PARAMETERS: None
*
* RETURNS:    None
*
* NOTES:      None
*
*****************************************************************************/
static void init_cms(void)
{
   CmsRet ret;

   /* initialize messaging for audio */
   if ((ret = cmsMsg_init(EID_AUDIO_MD, &msgHandle)) != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsMsg_init failed, ret=%d", ret);
      return;
   }

   /* network status task */
   if (pthread_create(&nsTaskId, NULL, networkStatus, NULL) != 0)
   {
      cmsLog_error("failed to create networkStatus task");
      return;
   }
   sem_init(&nsSignal, 0, 0); 

}

/*****************************************************************************
* FUNCTION:   deinit_cms
*
* PURPOSE:    deregister the registered events and CMS cleanup  
*
* PARAMETERS: None
*
* RETURNS:    None
*
* NOTES:      None
*
*****************************************************************************/
static void deinit_cms(void)
{
   deregister_event(CMS_MSG_WIFI_LINK_UP);
   deregister_event(CMS_MSG_WIFI_LINK_DOWN);
   deregister_event(CMS_MSG_WAN_CONNECTION_UP);
   deregister_event(CMS_MSG_WAN_CONNECTION_DOWN);
   
   nsTaskRunning = 0;
   sem_post(&nsSignal);
   pthread_join(nsTaskId, NULL);
   sem_destroy(&nsSignal);

   cmsMsg_cleanup(&msgHandle);
}

/*****************************************************************************
* FUNCTION:   siganl_handle
*
* PURPOSE:    sanitize/deinitialization 
*
* PARAMETERS: sig_num  - signal number
*             sig_info - signal info pointer 
*             arg      - argument pointer 
*
* RETURNS:    None
*
* NOTES:      None
*
*****************************************************************************/
static void signal_handle(int sig_num, siginfo_t *sig_info, void *arg)
{
   cmsLog_error("signal number:%d code:%d, fault addr:%p", sig_num,
                sig_info->si_code, sig_info->si_addr);

   // stop proceeding
   proceed = 0;

   /* deinitialize the cms */
   deinit_cms();
}

/*****************************************************************************
* FUNCTION:   register_event
*
* PURPOSE:    register the event of interest
*
* PARAMETERS: event - enum value of event type
*
* RETURNS:    None
*
* NOTES:      None
*
*****************************************************************************/
void register_event(int event)
{
   void *msgBuf = NULL;
   CmsMsgHeader *msg = NULL;
   CmsRet ret;

   msgBuf = cmsMem_alloc(sizeof(CmsMsgHeader), ALLOC_ZEROIZE);
   msg = (CmsMsgHeader *)msgBuf;

   msg->type = CMS_MSG_REGISTER_EVENT_INTEREST;
   msg->src = EID_AUDIO_MD;
   msg->dst = EID_SMD;
   msg->flags_request = 1;
   msg->wordData = event;

   ret = cmsMsg_sendAndGetReply(msgHandle, msg);
   CMSMEM_FREE_BUF_AND_NULL_PTR(msgBuf);

   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("event registration failed!, ret=%d", ret);
      return;
   }
   else
   {
      cmsLog_notice("event registered!, ret=%d", ret);
      return;
   }
}

/*****************************************************************************
* FUNCTION:   deregister_event
*
* PURPOSE:    Un/de-register the event of interest
*
* PARAMETERS: event - enum value of event type
*
* RETURNS:    None
*
* NOTES:      None
*
*****************************************************************************/
void deregister_event(int event)
{
   void *msgBuf = NULL;
   CmsMsgHeader *msg = NULL;
   CmsRet ret;

   msgBuf = cmsMem_alloc(sizeof(CmsMsgHeader), ALLOC_ZEROIZE);
   msg = (CmsMsgHeader *)msgBuf;

   msg->type = CMS_MSG_UNREGISTER_EVENT_INTEREST;
   msg->src = EID_AUDIO_MD;
   msg->dst = EID_SMD;
   msg->flags_request = 1;
   msg->wordData = event;

   ret = cmsMsg_sendAndGetReply(msgHandle, msg);
   CMSMEM_FREE_BUF_AND_NULL_PTR(msgBuf);

   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("event de-registration failed!, ret=%d", ret);
      return;
   }
   else
   {
      cmsLog_notice("event de-registered!, ret=%d", ret);
      return;
   }
}

#endif // #endif BRCM_BDK_BUILD

/*****************************************************************************
* FUNCTION:   main()
*
* PURPOSE:    audio daemon main
*
* PARAMETERS: f - foreground (if want to run in daemon mode)
*             v - log verbosity level 
*
* RETURNS:    exit with -1 in case of failure
*
* NOTES:      audio daemon main
*
*****************************************************************************/
int main(int argc, char *argv[])
{
#ifdef BRCM_CMS_BUILD // #ifdef BRCM_CMS_BUILD 

   CmsRet ret = CMSRET_SUCCESS;

#else // #else BRCM_BDK_BUILD

   BcmRet ret;

#endif // #endif BRCM_CMS_BUILD

#ifdef BRCM_BDK_BUILD // #ifdef BRCM_BDK_BUILD

   BcmuLogLevel logLevel = BCMULOG_DEFAULT_LEVEL;
   int c, logLevelNum;
   bool foreground = FALSE;

   bcmuLog_notice("Entered: argv[0]=%s", argv[0]);

   /* parse command line args */
   while ((c = getopt(argc, argv, "fv:")) != -1)
   {
      switch (c)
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
         break;

      default:
         usage();
         printf("%s: bad arguments, exit\n", argv[0]);
         exit(-1);
      }
   }

   /*
    * If not running in foreground, create a child that will run as the
    * daemon.  The parent will keep SYSV init from continuing until it gets
    * a signal from the child (SIGHUP) that everything is read.
    */
   if (!foreground)
   {
      int pid;

      parent_pid = getpid();
      pid = fork();
      if (pid < 0)
      {
         printf("%s: could not fork!  Startup failed.\n", argv[0]);
         exit(-1);
      }

      if (pid > 0)
      {
         /* this is the parent */
         signal(SIGHUP, sighup_catcher);
         signal(SIGCHLD, sighup_catcher); // in case child dies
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
      prctl_initDaemon();
   }

   bcmuLog_setLevelEx(logLevel, sysUtl_getThreadId(), EID_AUDIO_MD);

   /* initialize audio north */
   compMd_initAudioNorth();

   if (parent_pid != -1)
   {
      /* let the parent know initialization is done */
      kill(parent_pid, SIGHUP);
   }
   ret = audio_md_main();

#else // #else for BRCM_CMS_BUILD

   struct sigaction sa, sa_ign;
   
   /* register signal handle */
   memset(&sa, 0, sizeof(sa));
   sa.sa_sigaction = &signal_handle;
   sa.sa_flags = SA_SIGINFO;

   sigemptyset(&sa.sa_mask);
   sigaction(SIGABRT, &sa, NULL);
   sigaction(SIGBUS, &sa, NULL);
   sigaction(SIGSEGV, &sa, NULL);
   sigaction(SIGTERM, &sa, NULL);

   sa_ign.sa_handler = SIG_IGN;
   sa_ign.sa_flags = 0;
   sigemptyset(&sa_ign.sa_mask);
   sigaction(SIGCHLD, &sa_ign, NULL);

   /* initialize the cms */
   init_cms();

   /* register the Wi-Fi link up/down events */
   register_event(CMS_MSG_WIFI_LINK_UP);
   register_event(CMS_MSG_WIFI_LINK_DOWN);

   /* register the WAN connection up/down events */
   register_event(CMS_MSG_WAN_CONNECTION_UP);
   register_event(CMS_MSG_WAN_CONNECTION_DOWN);

   while (proceed)
   {
      processCmsMsg(NULL);
   }

#endif // #endif BRCM_BDK_BUILD

   return ret;
}

#ifdef BRCM_BDK_BUILD

/*****************************************************************************
* FUNCTION:   audio_md_main
*
* PURPOSE:    This is the main loop of the audio_md daemon
*
* PARAMETERS: None 
*
* RETURNS:    None
*
* NOTES:      audio_md main
*
*****************************************************************************/
static int audio_md_main()
{
   int ret = 0;

   cmsLog_notice("==>Entered:");

   ret = zbusIntf_mainLoop();

   compMd_deInitAudioNorth();
   cmsMsg_cleanup(&msgHandle);
   cmsLog_cleanup();

   cmsLog_notice("exiting with ret=%d", ret);
   return ret;
}
#endif // #endif BRCM_BDK_BUILD
