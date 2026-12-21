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
#include <inttypes.h>
#include <signal.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/select.h>
#include <sys/time.h>
#include <errno.h>
#include "bcm_retcodes.h"
#include "bcm_fsutils.h"
#include "cms_core.h"
#include "cms_msg.h"
#include "cms_mdm.h"  // for UNINITIALIZED_SHM_ID
#include "cms_util.h"
#include "mdm_cli.h"
#include "bcm_ulog.h"
#include "bcm_comp_md.h"
#include "bdk_dbus.h"
#include "bcm_zbus_intf.h"
#include "cms_msg_usp.h"
#include "cms_msg_modsw.h"
#ifdef SUPPORT_OPENPLAT
#include "openplat.h"
#include "usp_md_zbus.h"
#include "usp_md_dbus.h"
#endif
#ifdef CONFIG_BRCM_OPENWRT 
#include "libubus.h"
#include <libubox/blobmsg_json.h>
#include "bcm_ubus_intf.h"
#endif

void *msgHandle=NULL;
CmsMsgHeader eventMsg = EMPTY_MSG_HEADER;   
SINT32 shmId=UNINITIALIZED_SHM_ID;
CompMdProcessMsgConfig msgConfig;
const char *myNamespaces[] = {"Device.LocalAgent.",
                              "Device.USPAgent.",
                              "Device.STOMP.",
                              "Device.MQTT.",
                              "Device.UnixDomainSockets.",
                              "Device.USPServices.",
                              "Device.BulkData.",
                              "Device.X_BROADCOM_COM_AppCfg.UspMdCfg.",
                              "Device.X_BROADCOM_COM_AppCfg.ObuspaCfg.",
                              ""};


#ifdef CONFIG_BRCM_OPENWRT 
#define MAXIUM_UBUS_WAIT_SECONDS 120
#define MAXIUM_MD_NAMESPACE_NUM 128
#define WRTSYSMGMT_DM_DIR "/var/run/obuspa"
#define WRTSYSMGMT_DM_FILE WRTSYSMGMT_DM_DIR"/wrt_dm"
#define WRTSYSMGMT_DM_SUCCESS "0\n"
#define WRTSYSMGMT_DM_ERROR "1\n"


enum {
   USPD_GETSUPPORTEDDM_PARAMETERS,
   USPD_GETSUPPORTEDDM_MAX
};

enum {
   USPD_GETSUPPORTEDDM_PARAMETERS_PARAMETER,
   USPD_GETSUPPORTEDDM_PARAMETERS_WRITABLE,
   USPD_GETSUPPORTEDDM_PARAMETERS_TYPE,
   USPD_GETSUPPORTEDDM_PARAMETERS_CMD_TYPE,
   USPD_GETSUPPORTEDDM_PARAMETERS_UNIQUE_KEYS,
   USPD_GETSUPPORTEDDM_PARAMETERS_MAX
};

struct blob_buf blob_buffer;

static const struct blobmsg_policy uspd_getSupportedDm_policy[] = {
   [USPD_GETSUPPORTEDDM_PARAMETERS] = { .name = "parameters", .type = BLOBMSG_TYPE_ARRAY },
};

static const struct blobmsg_policy uspd_getSupportedDm_parameters_policy[] = {
   [USPD_GETSUPPORTEDDM_PARAMETERS_PARAMETER] = { .name = "parameter", .type = BLOBMSG_TYPE_STRING },
   [USPD_GETSUPPORTEDDM_PARAMETERS_WRITABLE] = { .name = "writable", .type = BLOBMSG_TYPE_STRING },
   [USPD_GETSUPPORTEDDM_PARAMETERS_TYPE] = { .name = "type", .type = BLOBMSG_TYPE_STRING },
   [USPD_GETSUPPORTEDDM_PARAMETERS_CMD_TYPE] = { .name = "cmd_type", .type = BLOBMSG_TYPE_STRING },
   [USPD_GETSUPPORTEDDM_PARAMETERS_UNIQUE_KEYS] = { .name = "unique_keys", .type = BLOBMSG_TYPE_ARRAY },
};


enum {
   SYSDIR_GETEVENTSTATUS_STRDATAOUT,
   SYSDIR_GETEVENTSTATUS_RESULT,
   SYSDIR_GETEVENTSTATUS_MAX
};


static const struct blobmsg_policy sysdir_getEventStatus_policy[] = {
   [SYSDIR_GETEVENTSTATUS_STRDATAOUT] = { .name = "strDataOut", .type = BLOBMSG_TYPE_STRING },
   [SYSDIR_GETEVENTSTATUS_RESULT] = { .name = "result", .type = BLOBMSG_TYPE_INT32 },
};

static void wrtSysMgmt_genDm_errOut(char *errStr);
static void wrtSysMgmt_getEventStatus(struct ubus_request *req, int type, struct blob_attr *msg);
static void wrtSysMgmt_getSupportedDm(struct ubus_request *req, int type, struct blob_attr *msg);
static void wrtSysMgmt_genDm();

#endif


static void processDumpSchema(char *cmdLine);
static void processDumpInstances(char *cmdLine);
static void processDumpDataModelNodeMap(char *cmdLine);
static void processTestDownload(char *cmdLine);
static void processTestActivate(char *cmdLine);
static void processTestRestore(char *cmdLine);
static void processTestBackup(char *cmdLine);
static void processProtocolTrace(char *cmdLine);

static CLI_CMD_ITEM cliCmdTableUsp[] = {
   { "dumpobschema", "dump the obuspa schema table",  processDumpSchema },
   { "dumpobinstances", "dump the obuspa data model instances",  processDumpInstances },
   { "dumpobnodemap", "dump the obuspa node map table",  processDumpDataModelNodeMap },
   { "testdownload",  "test firmware download",  processTestDownload },
   { "testactivate",  "test firmware activate",  processTestActivate },
   { "testrestore",  "test config file restore (download)",  processTestRestore },
   { "testbackup",   "test config file backup (upload)",  processTestBackup },
   { "prototrace",  "set protocol trace enable",  processProtocolTrace },
};

static SINT32 usp_cli_main();
static SINT32 usp_md_main();
BcmRet init_zbus();


static void usage()
{
   printf("usage: usp_md [-f] [-v num]\n");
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
      signal(SIGHUP, sighup_catcher);  // install handler before fork to avoid race condition
      pid = fork();
      if (pid < 0)
      {
         printf("%s: could not fork!  Startup failed.\n", argv[0]);
         exit(-1);
      }

      if (pid  > 0)
      {
         /* this is the parent */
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
      signal(SIGHUP, SIG_DFL);  // restore child's SIGHUP behavior to default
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
      ret = compMd_initCli(USP_KEY_OFFSET, (void *) MDM_SHM_ATTACH_ADDR_USP,
                           USP_MSG_BUS, &msgHandle, &shmId);
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("usp_cli init failed ret=%d", ret);
         exit(-1);
      }
      r = usp_cli_main();
   }
   else
   {
      if (parent_pid != -1)
      {
         // Let parent know we have launched, so it can continue with the
         // bootup sequence (note this is slightly different than other MD's).
         kill(parent_pid, SIGHUP);
      }

      // System is very busy right now, especially xPON systems.  So let things
      // calm down before attaching usp_md to the bus.
      bcmuLog_notice("launched, but sleep(20)");
      sleep(20);

      // Some test scripts shut down system soon after boot, detect this
      // condition and exit.
      if (bcmUtl_isShutdownInProgress())
      {
         exit(0);
      }

      bcmuLog_notice("really start usp_md init");

#ifdef CONFIG_BRCM_OPENWRT
      wrtSysMgmt_genDm();
#endif
   
      ret = compMd_initUsp(myNamespaces, &msgHandle, &shmId);
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("usp_md init failed ret=%d", ret);
         exit(-1);
      }
      ret = init_zbus();
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("init zbus failed ret=%d", ret);
         exit(-1);
      }

      r = usp_md_main();
   }

    return r;
}

/** This is the main loop of the USP CLI.
 */
SINT32 usp_cli_main()
{
   // fill in common parts of eventMsg.  It will be used in multiple places.
   eventMsg.type = (CmsMsgType) CMS_MSG_DUMP_DM_SCHEMA;
   eventMsg.src = EID_MDM_CLI;
   eventMsg.dst = EID_OBUSPA;
   eventMsg.flags_event = 1;

   // Register my local commands
   mdmCli_registerAppCmds(cliCmdTableUsp,
                          sizeof(cliCmdTableUsp)/sizeof(CLI_CMD_ITEM));

   
   printf("\n\nEntering USP CLI:\n");
   while (mdmCli_keepLooping())
   {
      mdmCli_processCliInput();
   }
   return 0;
}


// Send a simple (no data) event msg to obuspa.
static void sendSimpleMsg(CmsMsgType msgType)
{
   CmsMsgHeader msg;
   CmsRet ret;

   bcmuLog_notice("Entered: sending msg 0x%x", msgType);

   memset(&msg, 0, sizeof(msg));
   msg.src = EID_USP_MD;
   msg.dst = EID_OBUSPA;
   msg.type = msgType;
   msg.flags_event = 1;

   if ((ret = cmsMsg_send(msgHandle, &msg)) != CMSRET_SUCCESS)
   {
      bcmuLog_error("failed to send event msg 0x%x to tr69c, ret=%d",
                    msg.type, ret);
   }

   return;
}

#ifdef SUPPORT_OPENPLAT
static BcmRet processDuStateChangeRequest(CmsMsgHeader *msg)
{
   DUrequestStateChangedMsgBody *duChangeMsg;
   BcmRet ret = BCMRET_SUCCESS;

   if (msg == NULL || msg->dataLength < sizeof(DUrequestStateChangedMsgBody))
   {
      bcmuLog_error("invalid DU state change msg (dataLength=%u)", msg ? msg->dataLength : 0);
      return BCMRET_INVALID_ARGUMENTS;
   }
   duChangeMsg = (DUrequestStateChangedMsgBody *) (msg+1);

   /* Ensure null-termination to prevent out-of-bounds reads */
   duChangeMsg->operation[sizeof(duChangeMsg->operation) - 1] = '\0';
   duChangeMsg->URL[sizeof(duChangeMsg->URL) - 1] = '\0';
   duChangeMsg->UUID[sizeof(duChangeMsg->UUID) - 1] = '\0';
   duChangeMsg->username[sizeof(duChangeMsg->username) - 1] = '\0';
   duChangeMsg->password[sizeof(duChangeMsg->password) - 1] = '\0';
   duChangeMsg->execEnvFullPath[sizeof(duChangeMsg->execEnvFullPath) - 1] = '\0';
   duChangeMsg->version[sizeof(duChangeMsg->version) - 1] = '\0';
   duChangeMsg->requiredRoles[sizeof(duChangeMsg->requiredRoles) - 1] = '\0';
   duChangeMsg->optionalRoles[sizeof(duChangeMsg->optionalRoles) - 1] = '\0';
   duChangeMsg->registerTrustPaths[sizeof(duChangeMsg->registerTrustPaths) - 1] = '\0';

   bcmuLog_debug("operation<%s> UUID<%s> URL<%s>", duChangeMsg->operation,
                 duChangeMsg->UUID, duChangeMsg->URL);
   bcmuLog_debug("version<%s> username<%s> passwd<%s> eePath<%s>",
                 duChangeMsg->version, duChangeMsg->username,
                 duChangeMsg->password, duChangeMsg->execEnvFullPath);

   if (!cmsUtl_strcmp(duChangeMsg->operation, SW_MODULES_OPERATION_INSTALL) ||
       !cmsUtl_strcmp(duChangeMsg->operation, SW_MODULES_OPERATION_UNINSTALL) ||
       !cmsUtl_strcmp(duChangeMsg->operation, SW_MODULES_OPERATION_UPDATE))
   {
      ret = invoke_change_du_state(duChangeMsg);
   }
   else
   {
      bcmuLog_error("operation<%s> not supported", duChangeMsg->operation);
      ret = BCMRET_METHOD_NOT_SUPPORTED;
   }

   return ret;
}
#endif

#ifdef CONFIG_BRCM_OPENWRT
void wrtSysMgmt_genDm_errOut(char *errStr)
{
   FILE * fp;
   
   if ((fp = fopen(WRTSYSMGMT_DM_FILE, "w")) == NULL)
   {
      bcmuLog_error("fopen %s failed", WRTSYSMGMT_DM_FILE);
      return;
   }
   
   bcmuLog_error(errStr);
   
   fwrite(WRTSYSMGMT_DM_ERROR, strlen(WRTSYSMGMT_DM_ERROR), 1, fp);
   fwrite(errStr, strlen(errStr), 1, fp);
   
   fclose(fp);
}


void wrtSysMgmt_getEventStatus(struct ubus_request *req, int type, struct blob_attr *msg)
{
   char **nsTable = req->priv, *p1, *p2, *p3, *p4;
   struct blob_attr *gesAttr[SYSDIR_GETEVENTSTATUS_MAX];
   int i = 0, len, ret = -1;
   
   /* 
      Reponse format of getNamespaces:
      { "Namespaces": [ { "CompName": "wrtsysmgmt", "Namespace": "Device." }, { "CompName": "usp", "Namespace": "Device.BulkData." }, 
      { "CompName": "devinfo", "Namespace": "Device.DeviceInfo." }, { "CompName": "diag", "Namespace": "Device.IP.Diagnostics." },...
      { "CompName": "usp", "Namespace": "Device.STOMP." } ], "MdmOwners": [ "devinfo", "diag", "wrtsysmgmt", "usp", "tr69" ] }
   */

   blobmsg_parse(sysdir_getEventStatus_policy, ARRAY_SIZE(sysdir_getEventStatus_policy), gesAttr, blob_data(msg), blob_len(msg));
   if(!gesAttr[SYSDIR_GETEVENTSTATUS_RESULT] || 
       (ret = blobmsg_get_u32(gesAttr[SYSDIR_GETEVENTSTATUS_RESULT])) != 0 ||
      !gesAttr[SYSDIR_GETEVENTSTATUS_STRDATAOUT])
   {
      wrtSysMgmt_genDm_errOut("invalid getNamespaces response");
      return;
   }

   /* Save Namespace to nsTable: Device.BulkData. Device.DeviceInfo. Device.IP.Diagnostics. (...) Device.STOMP. */
   p1 = blobmsg_get_string(gesAttr[SYSDIR_GETEVENTSTATUS_STRDATAOUT]);
   i = 0;
   while ((p2 = strstr(p1, "\"Namespace\"")) != NULL)
   { 
      if ((p3 = strchr(p2+11, '"')) == NULL) break;
      if ((p4 = strchr(p3+1, '"')) == NULL) break;

      //skip wrtsysmgmt namespace
      if (strncmp(p3+1, "Device.\"", 8))
      {
         len = p4 - p3;
         if (i < MAXIUM_MD_NAMESPACE_NUM)
         {
            if ((nsTable[i] = malloc(len)) == NULL)
            {
               bcmuLog_error("out of memory, skip all the rest from %s", p3+1);
               break;
            }
            else
            {
               strncpy(nsTable[i], p3+1, len-1);
               nsTable[i][len-1] = '\0';
               i++;
            }
         }
         else
         {
            bcmuLog_error("nsTable out of range %d", MAXIUM_MD_NAMESPACE_NUM);
            break;
         }
      }
      
      p1 = p4 + 1;
   }
}


void wrtSysMgmt_getSupportedDm(struct ubus_request *req, int type, struct blob_attr *msg)
{
   char **nsTable = req->priv, *p;
   struct blob_attr *gsdAttr[USPD_GETSUPPORTEDDM_MAX], *gsdpAttr[USPD_GETSUPPORTEDDM_PARAMETERS_MAX];
   void *attr, *attr2;   
   int len, i, skip;
   FILE * fp;

   /*
      Reponse format of get_supported_dm:
         {
         "parameters": [
            {
               "parameter": "Device.InterfaceStackNumberOfEntries",
               "writable": "0",
               "type": "xsd:unsignedInt"
            },
            {
               "parameter": "Device.RootDataModelVersion",
               "writable": "0",
               "type": "xsd:string"
            }, ...
        ]
        }                
   */

   for (i = 0; nsTable[i]; i++)
   {
      bcmuLog_debug("nsTable[%d]: %s", i, nsTable[i]);
   }
      
   blobmsg_parse(uspd_getSupportedDm_policy, ARRAY_SIZE(uspd_getSupportedDm_policy), gsdAttr, blob_data(msg), blob_len(msg));
   if(!gsdAttr[USPD_GETSUPPORTEDDM_PARAMETERS] || blobmsg_type(gsdAttr[USPD_GETSUPPORTEDDM_PARAMETERS]) != BLOBMSG_TYPE_ARRAY)
   {
      wrtSysMgmt_genDm_errOut("invalid getSupportedDm blobmsg");
      return;
   }

   if ((fp = fopen(WRTSYSMGMT_DM_FILE, "w")) == NULL)
   {
      bcmuLog_error("fopen %s failed", WRTSYSMGMT_DM_FILE);
      return;
   }
   fwrite(WRTSYSMGMT_DM_SUCCESS, strlen(WRTSYSMGMT_DM_SUCCESS), 1, fp);

   /* 
      /var/run/obuspa/wrt_dm file format:
      status [0|1]
      parameter|writable|type|cmd_type|unique_keys
   */
   len = blobmsg_data_len(gsdAttr[USPD_GETSUPPORTEDDM_PARAMETERS]);
   __blob_for_each_attr(attr, blobmsg_data(gsdAttr[USPD_GETSUPPORTEDDM_PARAMETERS]), len)
   if (blobmsg_type(attr) == BLOBMSG_TYPE_TABLE)
   {
 	  blobmsg_parse(uspd_getSupportedDm_parameters_policy, ARRAY_SIZE(uspd_getSupportedDm_parameters_policy), 
 	               gsdpAttr, blobmsg_data(attr), blobmsg_data_len(attr));

      skip = 0;
      
      if (gsdpAttr[USPD_GETSUPPORTEDDM_PARAMETERS_PARAMETER])
      {
         p = blobmsg_get_string(gsdpAttr[USPD_GETSUPPORTEDDM_PARAMETERS_PARAMETER]);
         //skip all xxx_md namespaces
         for (i = 0; nsTable[i]; i++)
         {
            if (!strncmp(nsTable[i],p,strlen(nsTable[i])))
            {
               bcmuLog_debug("skip %s", p);
               skip = 1;
               break;
	    }
         }
         
         if (!skip)
         {
            fwrite(p, strlen(p), 1, fp);
            fwrite("|", 1, 1, fp);
            if (gsdpAttr[USPD_GETSUPPORTEDDM_PARAMETERS_WRITABLE])
            {
               p = blobmsg_get_string(gsdpAttr[USPD_GETSUPPORTEDDM_PARAMETERS_WRITABLE]);
               fwrite(p, strlen(p), 1, fp);
            }
            fwrite("|", 1, 1, fp);
            if (gsdpAttr[USPD_GETSUPPORTEDDM_PARAMETERS_TYPE])
            {
               p = blobmsg_get_string(gsdpAttr[USPD_GETSUPPORTEDDM_PARAMETERS_TYPE]);
               fwrite(p, strlen(p), 1, fp);
            }
            fwrite("|", 1, 1, fp);
            if (gsdpAttr[USPD_GETSUPPORTEDDM_PARAMETERS_CMD_TYPE])
            {
               p = blobmsg_get_string(gsdpAttr[USPD_GETSUPPORTEDDM_PARAMETERS_CMD_TYPE]);
               fwrite(p, strlen(p), 1, fp);
            }
            fwrite("|", 1, 1, fp);
            if(gsdpAttr[USPD_GETSUPPORTEDDM_PARAMETERS_UNIQUE_KEYS] && 
               blobmsg_type(gsdpAttr[USPD_GETSUPPORTEDDM_PARAMETERS_UNIQUE_KEYS]) == BLOBMSG_TYPE_ARRAY)
            {
               len = blobmsg_data_len(gsdpAttr[USPD_GETSUPPORTEDDM_PARAMETERS_UNIQUE_KEYS]);
               i = 0;
               __blob_for_each_attr(attr2, blobmsg_data(gsdpAttr[USPD_GETSUPPORTEDDM_PARAMETERS_UNIQUE_KEYS]), len)
               if (blobmsg_type(attr2) == BLOBMSG_TYPE_STRING)
               {
                  p = blobmsg_get_string(attr2);
                  if (i == 0)
                  {
                     i = 1;
                  }
                  else
                  {
                     fwrite(",", 1, 1, fp);
                  }
                  fwrite(p, strlen(p), 1, fp);
               }
            }
            fwrite("\n", 1, 1, fp);
         }
      }
   }

   fclose(fp);
}

void wrtSysMgmt_genDm()
{
   struct ubus_context *ubusCtx;
   //new dependency need added to last
   char *ubus_dep_obj[3] = {"com.broadcom.sys_directory", "usp", "neutron.wrtsysmgmt_md"};
   uint32_t objectId[3] = {0, 0};
   int i, waitSec = 0, uRet = 0;
   char *nsTable[MAXIUM_MD_NAMESPACE_NUM+1];
   
   /* if openwrt uspd not exist, don't anything */
   if (access("/usr/sbin/uspd", F_OK) != 0)
   {
      return;
   }

   mkdir(WRTSYSMGMT_DM_DIR, 0755); 
   memset(nsTable, 0, sizeof(nsTable));
   
   if ((ubusCtx = ubus_connect(NULL)) == NULL)
   {
      bcmuLog_error("ubus_connect");
      wrtSysMgmt_genDm_errOut("ubus_connect failed");
      return;
   }
   
   /* wait for sys_directory and uspd ubus object ready */
   for (i = 0; i < 3; i++)
   {
      while (waitSec < MAXIUM_UBUS_WAIT_SECONDS)
      {
         if((uRet = ubus_lookup_id(ubusCtx, ubus_dep_obj[i], &objectId[i])) != 0)
         {
            waitSec++;
            sleep(1);
         }
         else
         {
            bcmuLog_debug("ubus_lookup_id %s ok", ubus_dep_obj[i]);
            break;
         }
      }

      if (uRet)
      {
          bcmuLog_error("ubus_lookup_id %s failed: %s", ubus_dep_obj[i], ubus_strerror(uRet));
          wrtSysMgmt_genDm_errOut("ubus dependancy object lookup failed");
          goto errOut;
      }
   }

   /* ubus call com.broadcom.sys_directory getEventStatus '{"eventType":2,"flags":0,"strDataIn":""}' */
   blob_buf_init(&blob_buffer, 0);
   blobmsg_add_u32(&blob_buffer, "eventType", PUBSUB_EVENT_NAMESPACE);
   blobmsg_add_u32(&blob_buffer, "flags", 0);
   blobmsg_add_string(&blob_buffer, "strDataIn", "");
   
   uRet = ubus_invoke(ubusCtx, objectId[0], "getEventStatus", blob_buffer.head, wrtSysMgmt_getEventStatus, nsTable, TIMEOUT_DEFAULT_METHOD_CALL);
   
   blob_buf_free(&blob_buffer);
   
   if(uRet)
   {
      bcmuLog_error("ubus_invoke getNamespaces failed: %s", ubus_strerror(uRet));
      wrtSysMgmt_genDm_errOut("sys_directory getNamespaces failed");
      goto errOut;
   }

   /* ubus call usp get_supported_dm */
   if (nsTable[0])
   {
      uRet = ubus_invoke(ubusCtx, objectId[1], "get_supported_dm", NULL, wrtSysMgmt_getSupportedDm, nsTable, TIMEOUT_DEFAULT_METHOD_CALL);
      if(uRet)
      {
        bcmuLog_error("ubus_invoke get_supported_dm failed: %s", ubus_strerror(uRet));
        wrtSysMgmt_genDm_errOut("uspd get_supported_dm failed");
        goto errOut;
      }
   }
   else
   {
      bcmuLog_error("invalid empty nsTable");
   }

errOut:
   if (ubusCtx)
   {
      ubus_free(ubusCtx);
   }
   
   for (i = 0; nsTable[i]; i++)
   {
      free(nsTable[i]);
   }   
}
#endif


static BcmRet sendCertificateChangeMsg(CmsMsgHeader *msg)
{
   BcmRet ret = BCMRET_SUCCESS;
   char *value = NULL;
   char fileName[BUFLEN_256]={0};
   int isDelete = 0;
   CmsMsgHeader *reqMsg = NULL;
   PubSubKeyValueMsgBody *body = NULL;
   UspCertificateChangedMsgBody *msgPayload = NULL;

   reqMsg = cmsMem_alloc(sizeof(CmsMsgHeader)+sizeof(UspCertificateChangedMsgBody),
                         ALLOC_ZEROIZE);
   if (reqMsg == NULL)
   {
      bcmuLog_error("alloc memory error!");
      return BCMRET_INTERNAL_ERROR;
   }

   body = (PubSubKeyValueMsgBody *) (msg+1);
   value = (char *) (body+1);
   sscanf(value, "%255[^|]|%d", fileName, &isDelete);

   /* initialize header fields */
   reqMsg->type = (CmsMsgType) CMS_MSG_CERTIFICATE_CHANGE;
   reqMsg->src = EID_USP_MD;
   reqMsg->dst = EID_OBUSPA;
   reqMsg->flags_event = 1;
   reqMsg->dataLength = sizeof(UspCertificateChangedMsgBody);

   /* copy info from payload to msgPayload and send message */
   msgPayload = (UspCertificateChangedMsgBody*)(reqMsg + 1);
   cmsUtl_strcpy(msgPayload->fileName, fileName);
   msgPayload->isDelete = (UBOOL8) isDelete;

   ret = (BcmRet) cmsMsg_send(msgHandle, reqMsg);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("Failed to send message to obuspa (ret=%d)", ret);
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(reqMsg);

   return ret;
}

#ifdef DMP_DEVICE2_WIFIDATAELEMENTS_1

static BcmRet sendAPClientAssocEventMsg(CmsMsgHeader *msg)
{
   BcmRet ret = BCMRET_SUCCESS;
   int instance = 0;
   CmsMsgHeader *eventMsg = NULL;
   PubSubKeyValueMsgBody *body = NULL;
   WiFiAPClientAssocEventMsgBody pubPayload;
   WiFiAPClientAssocEventMsgBody *msgPayload=NULL;

   memset(&pubPayload, 0, sizeof(pubPayload));
   eventMsg = cmsMem_alloc(sizeof(CmsMsgHeader)+sizeof(WiFiAPClientAssocEventMsgBody),
                         ALLOC_ZEROIZE);
   if (eventMsg == NULL)
   {
      bcmuLog_error("alloc memory error!");
      return BCMRET_INTERNAL_ERROR;
   }

   body = (PubSubKeyValueMsgBody *) (msg+1);
   char *p = (char *)(body->key + strlen(BDK_KEY_AP_CLIENT_ASSOC_CHANGED_PREFIX));
   if (strlen(p) > 2 && *p == ':')
   {
      strlcpy(pubPayload.ifName, p+1, sizeof(pubPayload.ifName));

      char *str, *saveptr, *token;
      char *value = (char *)(body+1);
      for (str = value; ; str = NULL)
      {
         token = strtok_r(str, ",", &saveptr);
         if (token == NULL)
            break;
         sscanf(token, "%u:%u:%31s",
                &instance, &(pubPayload.op), pubPayload.macAddress);
      }
   }

   /* initialize header fields */
   eventMsg->type = (CmsMsgType)CMS_MSG_AP_CLIENT_ASSOC_EVENT;
   eventMsg->src = EID_USP_MD;
   eventMsg->dst = EID_OBUSPA;
   eventMsg->flags_event = 1;
   eventMsg->dataLength = sizeof(WiFiAPClientAssocEventMsgBody);

   /* copy info from payload to msgPayload and send message */
   msgPayload = (WiFiAPClientAssocEventMsgBody*)(eventMsg + 1);
   memcpy((void *)msgPayload, &pubPayload, sizeof(WiFiAPClientAssocEventMsgBody));

   ret = (BcmRet) cmsMsg_send(msgHandle, eventMsg);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("Failed to send message to obuspa (ret=%d)", ret);
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(eventMsg);

   return ret;
}

#endif  /* DMP_DEVICE2_WIFIDATAELEMENTS_1 */

static BcmRet sendEeRestartedEventMsg(CmsMsgHeader *msg)
{
   BcmRet ret = BCMRET_SUCCESS;
   char *value = NULL;
   CmsMsgHeader *reqMsg = NULL;
   PubSubKeyValueMsgBody *body = NULL;
   EERestartedEventBody pubPayload;
   EERestartedEventBody *msgPayload=NULL;

   memset(&pubPayload, 0, sizeof(pubPayload));
   reqMsg = cmsMem_alloc(sizeof(CmsMsgHeader)+sizeof(EERestartedEventBody),
                         ALLOC_ZEROIZE);
   if (reqMsg == NULL)
   {
      bcmuLog_error("alloc memory error!");
      return BCMRET_INTERNAL_ERROR;
   }

   body = (PubSubKeyValueMsgBody *) (msg+1);
   value = (char *)(body+1);
   sscanf(value, "%255[^|]|%63[^|]|%255[^|]", pubPayload.fullPath,
          pubPayload.restartTime, pubPayload.restartReason);

   /* initialize header fields */
   reqMsg->type = (CmsMsgType)CMS_MSG_EE_RESTARTED_EVENT;
   reqMsg->src = EID_USP_MD;
   reqMsg->dst = EID_OBUSPA;
   reqMsg->flags_event = 1;
   reqMsg->dataLength = sizeof(EERestartedEventBody);

   /* copy info from payload to msgPayload and send message */
   msgPayload = (EERestartedEventBody*)(reqMsg + 1);
   memcpy((void *)msgPayload, &pubPayload, sizeof(EERestartedEventBody));

   ret = (BcmRet) cmsMsg_send(msgHandle, reqMsg);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("Failed to send message to obuspa (ret=%d)", ret);
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(reqMsg);

   return ret;
}

static BcmRet sendMemoryCriticalStateEventMsg(CmsMsgHeader *msg)
{
   BcmRet ret = BCMRET_SUCCESS;
   char *value = NULL;
   CmsMsgHeader *reqMsg = NULL;
   PubSubKeyValueMsgBody *body = NULL;
   MemoryCriticalStateEventBody pubPayload;
   MemoryCriticalStateEventBody *msgPayload=NULL;

   memset(&pubPayload, 0, sizeof(pubPayload));
   reqMsg = cmsMem_alloc(sizeof(CmsMsgHeader)+sizeof(MemoryCriticalStateEventBody),
                         ALLOC_ZEROIZE);
   if (reqMsg == NULL)
   {
      bcmuLog_error("alloc memory error!");
      return BCMRET_INTERNAL_ERROR;
   }

   body = (PubSubKeyValueMsgBody *) (msg+1);
   value = (char *)(body+1);
   sscanf(value, "%u", &pubPayload.memUtilization);

   /* initialize header fields */
   reqMsg->type = (CmsMsgType)CMS_MSG_MEMORY_CRITICAL_STATE_EVENT;
   reqMsg->src = EID_USP_MD;
   reqMsg->dst = EID_OBUSPA;
   reqMsg->flags_event = 1;
   reqMsg->dataLength = sizeof(MemoryCriticalStateEventBody);

   /* copy info from payload to msgPayload and send message */
   msgPayload = (MemoryCriticalStateEventBody*)(reqMsg + 1);
   memcpy((void *)msgPayload, &pubPayload, sizeof(MemoryCriticalStateEventBody));

   ret = (BcmRet) cmsMsg_send(msgHandle, reqMsg);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("Failed to send message to obuspa (ret=%d)", ret);
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(reqMsg);

   return ret;
}

static void processNotifyEventMsg(CmsMsgHeader *msg)
{
   bcmuLog_notice("Entered: eventType=%d", msg->wordData);

   if (msg->wordData == PUBSUB_EVENT_KEY_VALUE)
   {
      PubSubKeyValueMsgBody *data = (PubSubKeyValueMsgBody*)(msg + 1);

      if (!strcmp(data->key, PUBSUB_KEY_ATM_OAM_DIAG_COMPLETE))
      {
         sendSimpleMsg(CMS_MSG_ATM_OAM_DIAG_COMPLETE);
      }
      else if (!strcmp(data->key, PUBSUB_KEY_DSL_LOOP_DIAG_COMPLETE))
      {
         sendSimpleMsg(CMS_MSG_DSL_LOOP_DIAG_COMPLETE);
      }
      else if (!strcmp(data->key, PUBSUB_KEY_DSL_SELT_DIAG_COMPLETE))
      {
         sendSimpleMsg(CMS_MSG_DSL_SELT_DIAG_COMPLETE);
      }
      else if (!strcmp(data->key, PUBSUB_KEY_PING_DIAG_COMPLETE))
      {
         sendSimpleMsg(CMS_MSG_PING_STATE_CHANGED);
      }
      else if (!strcmp(data->key, PUBSUB_KEY_TRACERT_DIAG_COMPLETE))
      {
         sendSimpleMsg(CMS_MSG_TRACERT_STATE_CHANGED);
      }
      else if (!strcmp(data->key, PUBSUB_KEY_UPLOAD_DIAG_COMPLETE))
      {
         sendSimpleMsg(CMS_MSG_UPLOAD_DIAG_COMPLETE);
      }
      else if (!strcmp(data->key, PUBSUB_KEY_DOWNLOAD_DIAG_COMPLETE))
      {
         sendSimpleMsg(CMS_MSG_DOWNLOAD_DIAG_COMPLETE);
      }
      else if (!strcmp(data->key, PUBSUB_KEY_UDPECHO_DIAG_COMPLETE))
      {
         sendSimpleMsg(CMS_MSG_UDPECHO_DIAG_COMPLETE);
      }
      else if (!strcmp(data->key, PUBSUB_KEY_OBUDPST_DIAG_COMPLETE))
      {
         sendSimpleMsg(CMS_MSG_OBUDPST_DIAG_COMPLETE);
      }
      else if (!strcmp(data->key, PUBSUB_KEY_SERVERSELECTION_DIAG_COMPLETE))
      {
         sendSimpleMsg(CMS_MSG_SERVERSELECTION_DIAG_COMPLETE);
      }
      else if (!strcmp(data->key, PUBSUB_KEY_WL_DIAG_COMPLETE))
      {
         sendSimpleMsg(CMS_MSG_WL_DIAG_COMPLETE);
      }
      else if (!strcmp(data->key, PUBSUB_KEY_ETHCABLE_DIAG_COMPLETE))
      {
         sendSimpleMsg(CMS_MSG_ETHCABLE_DIAG_COMPLETE);
      }
      else if (!strcmp(data->key, PUBSUB_KEY_CERTIFICATE_CHANGE))
      {
         sendCertificateChangeMsg(msg);
      }
#ifdef DMP_DEVICE2_WIFIDATAELEMENTS_1
      else if (!strncmp(data->key, BDK_KEY_AP_CLIENT_ASSOC_CHANGED_PREFIX,
                        strlen(BDK_KEY_AP_CLIENT_ASSOC_CHANGED_PREFIX)))
      {
         sendAPClientAssocEventMsg(msg);
      }
#endif  /* DMP_DEVICE2_WIFIDATAELEMENTS_1 */
      else if (!strcmp(data->key, PUBSUB_KEY_EE_RESTARTED_COMPLETE))
      {
         sendEeRestartedEventMsg(msg);
      }
      else if (!strcmp(data->key, PUBSUB_KEY_MEMORY_CRITICAL_STATE))
      {
         sendMemoryCriticalStateEventMsg(msg);
      }
      else
      {
         bcmuLog_error("got notified of unsupported key value change (key=%s)", data->key);
      }
   }
   else
   {
      bcmuLog_error("got notified of unsupported change, wordData=%d", msg->wordData);
   }

   return;
}

/** CMS messages sent to usp_md or has unknown destination will first come
 *  here.  If we do not process it here (msgProcessed = 0), then
 *  compMd_processMsgWithTimeout() will attempt to process it.
  */
int uspMd_processSpecificCmsMessage(CmsMsgHeader *msg)
{
   int msgProcessed = 0;

   bcmuLog_notice("got msg type=0x%x src=%d dst=%d",
                  msg->type, msg->src, msg->dst);

   /* These are addressed to obuspa (EID_OBUSPA), sent by MDM's boot-time sync of
    * pre-existing UnixDomainSockets.Authentication/USPServices.Trust rows or AP client
    * assoc/disassoc events (CMS_MSG_AP_CLIENT_ASSOC_EVENT) triggered by WiFi state changes.
    * if obuspa isn't launched yet (see comp_usp_md.c's 10s pre-launch delay) or is not running,
    * bcm_msgd bounces them back here as unknown-destination events. It is safe to just drop these.
    * (Checked here, not as switch cases, since their message-type enum is CmsUspMsgType,
    * not CmsMsgType, and gcc's -Werror=switch rejects cross-enum case labels even when cast.) */
   if ((msg->type == (CmsMsgType) CMS_MSG_UNIXDOMAINSOCKET_AUTH_CHANGE) ||
       (msg->type == (CmsMsgType) CMS_MSG_USPSERVICES_TRUST_CHANGE) ||
       (msg->type == (CmsMsgType) CMS_MSG_AP_CLIENT_ASSOC_EVENT))
   {
      msgProcessed = 1;
      return msgProcessed;
   }

   switch(msg->type)
   {
      case CMS_MSG_REGISTER_EVENT_INTEREST:
         bcmuLog_debug("register interest in 0x%x from %d (0x%d)",
                       msg->wordData, msg->src, msg->src);

         compMd_sendReply(msgHandle, msg, CMSRET_SUCCESS);
         msgProcessed = 1;
         break;

      case CMS_MSG_UNREGISTER_EVENT_INTEREST:
         compMd_sendReply(msgHandle, msg, CMSRET_SUCCESS);
         msgProcessed = 1;
         break;

      case CMS_MSG_NOTIFY_EVENT:
         // sys_directory (actually sysdir_notifier) sends us this msg to
         // notify us that an intf or key we (auto) subscribed to has changed.
         processNotifyEventMsg(msg);
         msgProcessed = 1;
         break;

#ifdef SUPPORT_OPENPLAT
      case CMS_MSG_REQUEST_DU_STATE_CHANGE:
         /* Only accept DU state change requests from obuspa. */
         if (GENERIC_EID(msg->src) == EID_OBUSPA)
         {
            processDuStateChangeRequest(msg);
         }
         else
         {
            bcmuLog_error("ignore CMS_MSG_REQUEST_DU_STATE_CHANGE from unauthorized src=0x%" PRIx64,
                          msg->src);
            if (msg->flags_request)
            {
               compMd_sendReply(msgHandle, msg, CMSRET_REQUEST_DENIED);
            }
         }
         msgProcessed = 1;
         break;
#endif

      default:
         // Leave msgProcessed at 0 so the common message processing function
         // will try to process this message.
         break;
   }

   // compMd_processMsg will free the msg buf, so don't do it here.
   bcmuLog_debug("Exit: msgProcessed=%d", msgProcessed);
   return msgProcessed;
}

/** Initialize the generic zbus, must do it here instead of compMd_initDsl
  * because bus init is only needed by the BDK management daemon and not by
  * RDK HAL.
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
   msgConfig.processSpecificCmsMessageFp = uspMd_processSpecificCmsMessage;
   msgConfig.zbusConfig.processPublishEventFp = zbus_out_publishEvent;
   msgConfig.zbusConfig.processSubscribeEventFp = zbus_out_subscribeEvent;
   msgConfig.zbusConfig.processGetEventStatusFp = zbus_out_getEventStatus;

   memset(&busConfig, 0, sizeof(busConfig));
   busConfig.msgFd = msgFd;
   busConfig.processBcmMsgFp = compMd_processMsgWith35msTimeout;  //common compMd msg handler
   busConfig.msgData = &msgConfig;
   busConfig.processNotifyEventFp = compMd_processNotifyEvent;
   snprintf(busConfig.busName, sizeof(busConfig.busName), "%s",
            USP_MD_BUS_NAME);
   snprintf(busConfig.objPath, sizeof(busConfig.objPath), "%s",
            USP_MD_OBJECT_PATH);
   snprintf(busConfig.intfName, sizeof(busConfig.intfName), "%s",
            USP_MD_INTERFACE_NAME);

   zbusIntf_getMethodBuilder(&methodCtx);
   zbusIntf_addCompMdMethods(methodCtx);

#ifdef SUPPORT_OPENPLAT
   {
      // add custom inbound methods.
      ZbusMethodInfo customMethod;

      memset(&customMethod, 0, sizeof(customMethod));
      snprintf(customMethod.objPath, sizeof(customMethod.objPath),
               USP_MD_MODSW_OBJECT_PATH);
      snprintf(customMethod.name, sizeof(customMethod.name),
               USP_MD_MODSW_INTERFACE_NAME);
      customMethod.intfHandler = modsw_process_method_call;
      customMethod.introspection = modsw_introspection_xml;
      zbusIntf_addMethod(methodCtx, &customMethod);
   }
#endif

   zbusIntf_init(&busConfig, methodCtx);

   return BCMRET_SUCCESS;
}


/** This is the main loop of USP management daemon.
 */
SINT32 usp_md_main()
{
   int rv = 0;

   bcmuLog_notice("Entered:");

   bcmuLog_notice("going into Z-Bus mainLoop with shmId %d", shmId);
   rv = zbusIntf_mainLoop();

#ifdef SUPPORT_OPENPLAT
   bus_freeOutboundHandle();
#endif

   cmsMdm_cleanup();
   cmsMsg_cleanup(&msgHandle);
   cmsLog_cleanup();

   bcmuLog_notice("exiting with rv=%d", rv);
   return rv;
}

void processDumpSchema(char *cmdLine __attribute__((unused)))
{
   // Tell obuspa to dump the data model schema
   eventMsg.type = (CmsMsgType) CMS_MSG_DUMP_DM_SCHEMA;
   cmsMsg_send(msgHandle, &eventMsg);
}

void processDumpInstances(char *cmdLine __attribute__((unused)))
{
   // Tell obuspa to dump the data model instances
   eventMsg.type = (CmsMsgType) CMS_MSG_DUMP_DM_INSTANCES;
   cmsMsg_send(msgHandle, &eventMsg);
}

void processDumpDataModelNodeMap(char *cmdLine __attribute__((unused)))
{
   // Tell obuspa to dump the data model Node Map
   eventMsg.type = (CmsMsgType) CMS_MSG_DUMP_DM_NODE_MAP;
   cmsMsg_send(msgHandle, &eventMsg);
}

void processTestDownload_usage()
{
   printf("usage: testdownload url autoActivate(0/1) username password filesize [checksumalgo checksum]\n");
}

void processTestDownload(char *cmdLine)
{
   char msgBuf[sizeof(CmsMsgHeader) + sizeof(UspTestDownloadMsgBody)] = {0};
   CmsMsgHeader *msg = (CmsMsgHeader *) msgBuf;
   UspTestDownloadMsgBody *body = (UspTestDownloadMsgBody *) (msg+1);
   char tmpBuf[256] = {0};
   UINT32 i=0;
   UINT32 j=0;

   if (!strcasecmp(cmdLine, "help") || !strcasecmp(cmdLine, "-h") || !strcasecmp(cmdLine, "--help"))
   {
      processTestDownload_usage();
      return;
   }

   // extract params from comand line
   while ((cmdLine[i] != ' ') && (cmdLine[i] != '\0'))
      body->url[j++] = cmdLine[i++];

   // advance past spaces
   while (cmdLine[i] == ' ')
      i++;

   if (cmdLine[i] == '0')
      body->autoActivate = FALSE;
   else if (cmdLine[i] == '1')
      body->autoActivate = TRUE;
   else
   {
      printf("autoActivate must be either 0 or 1\n");
      processTestDownload_usage();
      return;
   }
   i++;

   // advance past spaces
   while (cmdLine[i] == ' ')
      i++;

   j = 0;
   while ((cmdLine[i] != ' ') && (cmdLine[i] != '\0'))
      body->username[j++] = cmdLine[i++];

   if (cmdLine[i] == '\0')
   {
      printf("Not enough args, got username need password\n");
      processTestDownload_usage();
      return;
   }

   // advance past spaces
   while (cmdLine[i] == ' ')
      i++;

   j = 0;
   while ((cmdLine[i] != ' ') && (cmdLine[i] != '\0'))
      body->password[j++] = cmdLine[i++];

   if (cmdLine[i] == '\0')
   {
      printf("Not enough args, got password need filesize\n");
      processTestDownload_usage();
      return;
   }

   // advance past spaces
   while (cmdLine[i] == ' ')
      i++;

   j = 0;
   while ((cmdLine[i] != ' ') && (cmdLine[i] != '\0') && (j < sizeof(tmpBuf)))
      tmpBuf[j++] = cmdLine[i++];

   body->fileSize = atoi(tmpBuf);

   // checksumalgo and checksum are optional
   // advance past spaces
   while (cmdLine[i] == ' ')
      i++;

   j = 0;
   while ((cmdLine[i] != ' ') && (cmdLine[i] != '\0'))
      body->checkSumAlgorithm[j++] = cmdLine[i++];

   while (cmdLine[i] == ' ')
      i++;

   j = 0;
   while ((cmdLine[i] != ' ') && (cmdLine[i] != '\0'))
      body->expectedCheckSum[j++] = cmdLine[i++];

   msg->src = EID_USP_MD;
   msg->dst = EID_OBUSPA;
   msg->type = (CmsMsgType) CMS_MSG_USP_TEST_DOWNLOAD;
   msg->flags_event = 1;
   msg->dataLength = sizeof(UspTestDownloadMsgBody);

   cmsMsg_send(msgHandle, msg);
}

void processTestActivate_usage()
{
   printf("usage: testactivate start end maxRetries mode\n");
   printf("   where mode is: AnyTime, Immediately, WhenIdle, UserConfirmation\n");
}

void processTestActivate(char *cmdLine)
{
   char msgBuf[sizeof(CmsMsgHeader) + sizeof(UspTestActivateMsgBody)] = {0};
   CmsMsgHeader *msg = (CmsMsgHeader *) msgBuf;
   UspTestActivateMsgBody *body = (UspTestActivateMsgBody *) (msg+1);
   char tmpBuf[256] = {0};
   UINT32 i=0;
   UINT32 j=0;

   if (!strcasecmp(cmdLine, "help") || !strcasecmp(cmdLine, "-h") || !strcasecmp(cmdLine, "--help"))
   {
      processTestActivate_usage();
      return;
   }

   // extract params from comand line
   while ((cmdLine[i] != ' ') && (cmdLine[i] != '\0') && (j < sizeof(tmpBuf)))
      tmpBuf[j++] = cmdLine[i++];

   body->start = atoi(tmpBuf);

   // advance past spaces
   while (cmdLine[i] == ' ')
      i++;

   j = 0;
   memset(tmpBuf, 0, sizeof(tmpBuf));
   while ((cmdLine[i] != ' ') && (cmdLine[i] != '\0') && (j < sizeof(tmpBuf)))
      tmpBuf[j++] = cmdLine[i++];

   body->end = atoi(tmpBuf);

   // advance past spaces
   while (cmdLine[i] == ' ')
      i++;

   j = 0;
   memset(tmpBuf, 0, sizeof(tmpBuf));
   while ((cmdLine[i] != ' ') && (cmdLine[i] != '\0') && (j < sizeof(tmpBuf)))
      tmpBuf[j++] = cmdLine[i++];

   body->maxRetries = atoi(tmpBuf);

   // advance past spaces
   while (cmdLine[i] == ' ')
      i++;

   j = 0;
   while ((cmdLine[i] != ' ') && (cmdLine[i] != '\0') && (j < sizeof(body->mode)))
      body->mode[j++] = cmdLine[i++];

   bcmuLog_debug("got %d %d %d %s", body->start, body->end, body->maxRetries, body->mode);

   msg->src = EID_USP_MD;
   msg->dst = EID_OBUSPA;
   msg->type = (CmsMsgType) CMS_MSG_USP_TEST_ACTIVATE;
   msg->flags_event = 1;
   msg->dataLength = sizeof(UspTestActivateMsgBody);

   cmsMsg_send(msgHandle, msg);
}

void processTestRestore_usage()
{
   printf("usage: testrestore url targetFileName [username password filesize checksumalgo checksum]\n");
   printf("       if no username or password, then no authentication.\n");
   printf("       filesize is ignored by BCM code, so can be 0 or any value\n");
}

void processTestRestore(char *cmdLine)
{
   // The VendorConfigFile.Restore() command uses the same msg struct as Download
   // Only 1 difference in args (targetFileName instead of autoActivate)
   char msgBuf[sizeof(CmsMsgHeader) + sizeof(UspTestDownloadMsgBody)] = {0};
   CmsMsgHeader *msg = (CmsMsgHeader *) msgBuf;
   UspTestDownloadMsgBody *body = (UspTestDownloadMsgBody *) (msg+1);
   char tmpBuf[256] = {0};
   UINT32 i=0;
   UINT32 j=0;

   if (!strcasecmp(cmdLine, "help") || !strcasecmp(cmdLine, "-h") || !strcasecmp(cmdLine, "--help"))
   {
      processTestRestore_usage();
      return;
   }

   // extract params from comand line
   while ((cmdLine[i] != ' ') && (cmdLine[i] != '\0'))
      body->url[j++] = cmdLine[i++];

   // advance past spaces
   while (cmdLine[i] == ' ')
      i++;

   // grab targetFileName (this arg is unique to Restore)
   j = 0;
   while ((cmdLine[i] != ' ') && (cmdLine[i] != '\0'))
      body->targetFileName[j++] = cmdLine[i++];

   // All args after targetFileName is optional

   // advance past spaces
   while ((cmdLine[i] == ' ') && (cmdLine[i] != '\0'))
      i++;

   j = 0;
   while ((cmdLine[i] != ' ') && (cmdLine[i] != '\0'))
      body->username[j++] = cmdLine[i++];

   // advance past spaces
   while ((cmdLine[i] == ' ') && (cmdLine[i] != '\0'))
      i++;

   j = 0;
   while ((cmdLine[i] != ' ') && (cmdLine[i] != '\0'))
      body->password[j++] = cmdLine[i++];

   // advance past spaces
   while ((cmdLine[i] == ' ') && (cmdLine[i] != '\0'))
      i++;

   j = 0;
   while ((cmdLine[i] != ' ') && (cmdLine[i] != '\0') && (j < sizeof(tmpBuf)))
      tmpBuf[j++] = cmdLine[i++];

   if (j > 0)
      body->fileSize = atoi(tmpBuf);

   // advance past spaces
   while ((cmdLine[i] == ' ') && (cmdLine[i] != '\0'))
      i++;

   j = 0;
   while ((cmdLine[i] != ' ') && (cmdLine[i] != '\0'))
      body->checkSumAlgorithm[j++] = cmdLine[i++];

   while ((cmdLine[i] == ' ') && (cmdLine[i] != '\0'))
      i++;

   j = 0;
   while ((cmdLine[i] != ' ') && (cmdLine[i] != '\0'))
      body->expectedCheckSum[j++] = cmdLine[i++];

   printf("got: url=%s targetFileName=%s username=%s password=%s fileSize=%d checkSumAlg=%s expectedCheckSum=%s\n",
                 body->url, body->targetFileName,
                 body->username, body->password,
                 body->fileSize,
                 body->checkSumAlgorithm, body->expectedCheckSum);

   msg->src = EID_USP_MD;
   msg->dst = EID_OBUSPA;
   msg->type = (CmsMsgType) CMS_MSG_USP_TEST_RESTORE;
   msg->flags_event = 1;
   msg->dataLength = sizeof(UspTestDownloadMsgBody);

   cmsMsg_send(msgHandle, msg);
}

void processTestBackup_usage()
{
   printf("usage: testbackup url [username password]\n");
   printf("       username and password are optional.  if not provided, then no authentication\n");
}

void processTestBackup(char *cmdLine)
{
   char msgBuf[sizeof(CmsMsgHeader) + sizeof(UspTestUploadMsgBody)] = {0};
   CmsMsgHeader *msg = (CmsMsgHeader *) msgBuf;
   UspTestUploadMsgBody *body = (UspTestUploadMsgBody *) (msg+1);
   UINT32 i=0;
   UINT32 j=0;

   if (!strcasecmp(cmdLine, "help") || !strcasecmp(cmdLine, "-h") || !strcasecmp(cmdLine, "--help"))
   {
      processTestBackup_usage();
      return;
   }

   // extract params from comand line
   while ((cmdLine[i] != ' ') && (cmdLine[i] != '\0'))
      body->url[j++] = cmdLine[i++];

   // advance past spaces
   while (cmdLine[i] == ' ')
      i++;

   j = 0;
   while ((cmdLine[i] != ' ') && (cmdLine[i] != '\0'))
      body->username[j++] = cmdLine[i++];

   // advance past spaces
   while ((cmdLine[i] == ' ') && (cmdLine[i] != '\0'))
      i++;

   j = 0;
   while ((cmdLine[i] != ' ') && (cmdLine[i] != '\0'))
      body->password[j++] = cmdLine[i++];

   printf("got: url=%s username=%s password=%s\n",
          body->url, body->username, body->password);

   msg->src = EID_USP_MD;
   msg->dst = EID_OBUSPA;
   msg->type = (CmsMsgType) CMS_MSG_USP_TEST_BACKUP;
   msg->flags_event = 1;
   msg->dataLength = sizeof(UspTestUploadMsgBody);

   cmsMsg_send(msgHandle, msg);
}


void processProtocolTrace(char *cmdLine)
{
   CmsRet ret=CMSRET_SUCCESS;
   InstanceIdStack iidStack=EMPTY_INSTANCE_ID_STACK;
   ObuspaCfgObject *obj=NULL;

   if ((ret = cmsObj_get(MDMOID_OBUSPA_CFG, &iidStack, 0, (void **) &obj)) != CMSRET_SUCCESS)
   {
      bcmuLog_error("Get OBUSPA_CFG object failed, ret=%d", ret);
   }
   else
   {
      if (IS_EMPTY_STRING(cmdLine))
      {
         printf("usage: protocolTrace <1|0> to enable(1) or disable(0) obuspa protocol trace\n");
         printf("current protocol trace is %d\n", obj->protocolTrace);
      }
      else
      {
         obj->protocolTrace = atoi(cmdLine);
         if ((ret = cmsObj_set(obj, &iidStack)) != CMSRET_SUCCESS)
         {
            bcmuLog_error("Set OBUSPA_CFG object failed, ret=%d", ret);
         }
         else
         {
            printf("protocol trace %s\n", obj->protocolTrace? "enabled" : "disabled");
         }
      }

      cmsObj_free((void **) &obj);
   }
}

