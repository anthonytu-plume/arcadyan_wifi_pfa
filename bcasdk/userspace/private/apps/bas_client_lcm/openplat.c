/*****************************************************************************
 *
 *  Copyright (c) 2023  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2023:proprietary:standard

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
*********************************************************************/

#include <unistd.h>
#include <sys/stat.h>
#include <signal.h>
#include "bas_openplat.h"
#include "bas_debug_log.h"
#include "bcm_ulog.h"
#include "cms_msg.h"
#include "cms_msg_modsw.h"
#include "mdm_validstrings.h"
#include "beep_common.h"
#include "beep_pkg.h"
#include "cms_util.h"
#include "lcm.h"
#include "openplat.h"

static int g_req_id = 0;
extern void *openplatClientMsgHandle;
extern void *gLbMsg;
extern int gReqSequenceNumber;
extern BcmRet lcmdbSendRequest(char *tableName);

typedef struct
{
   char operation[BUFLEN_32];
   char URL[BUFLEN_1024];
   char UUID[BUFLEN_40];
   char username[BUFLEN_256];
   char password[BUFLEN_256];
   char eeRef[BUFLEN_256];
   char version[BUFLEN_32];
} DutStateChange_t;


static BAS_ClientHandle gClient = NULL;
static BAS_ServiceHandle gDataService = NULL;
static BAS_ServiceHandle gCmdService = NULL;
static BAS_ServiceHandle gStatsService = NULL;

static char downloadPackagesURL[BUFLEN_128] = {0};

/* parameters to record profile configuration for all events */
static UBOOL8 is_euCrash_event_enabled = 0;
static UBOOL8 is_euStopped_event_enabled = 0;
static UBOOL8 is_duExceed_event_enabled = 0;


/* 1. Before any operation is started, lcm client gets the tables of ee, du, eu from lcm_md
 * 2. The tables will be used for manipulation.   I do not think this is needed
 */
BcmRet lcmGetDbFromLcmMd()
{
   CmsMsgHeader *respMsg;
   BcmRet ret = BCMRET_SUCCESS;
    
   ret = lcmdbSendRequest((char*)LCM_TBL_NAME_ALL);

   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("Error sending lcbdb request for ALL tables, ret %d",ret);
   }
   else
   {
      int iteration= 0;
      int iterationPerSecond = 3000;
      respMsg = (CmsMsgHeader *)gLbMsg;
      
      /* bas-p allows 30 seconds before timing out.   But it should only take max 3 secs to
       * get the lb from lcm_md.
       */
      while (respMsg == NULL || (respMsg->sequenceNumber != gReqSequenceNumber))
      {
         if (iteration++ > (3*iterationPerSecond))
         {
            break;
         }
         usleep(1000); /*1 ms */
      }
   }
   return (ret);
}


static BcmRet lcmRestoreDefault()
{
   BcmRet bcmRet = BCMRET_SUCCESS;
   CmsMsgHeader reqMsg = EMPTY_MSG_HEADER;

   /* initialize header fields */
   reqMsg.src = EID_BAS_CLIENT_OPENPLAT;
   reqMsg.dst = EID_OPENPLAT_MD;
   reqMsg.flags_request = 1;
   reqMsg.type = CMS_MSG_LCM_RESTOREDEFAULT;
   
   bcmRet = cmsMsg_send(openplatClientMsgHandle, &reqMsg);
   if (bcmRet != BCMRET_SUCCESS)
   {
      cmsLog_error("Failed to send restore to default to lcm_md, ret %d\n", bcmRet);
   }
   return bcmRet;
}

/* get this directly from sqlite */
static BcmRet eeEnable(const char *name, int isStart)
{
   BcmRet bcmRet = BCMRET_SUCCESS;
   CmsMsgHeader *reqMsg = NULL;
   unsigned char *body = NULL;
   EErequestStartMsgBody *msgPayload = NULL;

   reqMsg = cmsMem_alloc(sizeof(CmsMsgHeader) + sizeof(EErequestStartMsgBody),
                         ALLOC_ZEROIZE);
   if (reqMsg == NULL)
   {
      cmsLog_error("alloc memory error!");
      return CMSRET_INTERNAL_ERROR;
   }

   /* initialize header fields */
   reqMsg->src = EID_BAS_CLIENT_OPENPLAT;
   reqMsg->dst = EID_OPENPLAT_MD;
   reqMsg->flags_request = 1;
   reqMsg->dataLength = sizeof(EErequestStartMsgBody);

   body = (unsigned char *)(reqMsg + 1);
   msgPayload = (EErequestStartMsgBody*)body;

   /* name of EE to start/stop */
   cmsUtl_strncpy(msgPayload->fullPath, name, sizeof(msgPayload->fullPath));

   if (isStart)
   {
      reqMsg->type = CMS_MSG_START_EE;

   }
   else
   {
      reqMsg->type = CMS_MSG_STOP_EE;      
   }
   
   bcmRet = cmsMsg_send(openplatClientMsgHandle, reqMsg);
   if (bcmRet != BCMRET_SUCCESS)
   {
      cmsLog_error("Failed to send EU State change message to %d (ret=%d)",
                    EID_OPENPLAT_MD, bcmRet);
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(reqMsg);

   return bcmRet;
}

static BcmRet euStateChange(const char *euid, int isStart)
{
   BcmRet bcmRet = BCMRET_SUCCESS;
   CmsMsgHeader *reqMsg = NULL;
   unsigned char *body = NULL;
   EUrequestStateChangedMsgBody *msgPayload = NULL;

   reqMsg = cmsMem_alloc(sizeof(CmsMsgHeader) + sizeof(EUrequestStateChangedMsgBody),
                         ALLOC_ZEROIZE);
   if (reqMsg == NULL)
   {
      cmsLog_error("alloc memory error!");
      return CMSRET_INTERNAL_ERROR;
   }

   /* initialize header fields */
   reqMsg->type = CMS_MSG_REQUEST_EU_STATE_CHANGE;
   reqMsg->src = EID_BAS_CLIENT_OPENPLAT;
   reqMsg->dst = EID_OPENPLAT_MD;   
   reqMsg->flags_request = 1;
   reqMsg->dataLength = sizeof(EUrequestStateChangedMsgBody);

   /* copy file into the payload and send message */
   body = (unsigned char *)(reqMsg + 1);
   msgPayload = (EUrequestStateChangedMsgBody*)body;

   cmsUtl_strncpy(msgPayload->euid, euid, sizeof(msgPayload->euid));

   if (isStart)
   {
      cmsUtl_strncpy(msgPayload->operation, SW_MODULES_OPERATION_START, sizeof(msgPayload->operation));
   }
   else
   {
      cmsUtl_strncpy(msgPayload->operation, SW_MODULES_OPERATION_STOP, sizeof(msgPayload->operation));      
   }

   bcmRet = cmsMsg_send(openplatClientMsgHandle, reqMsg);
   if (bcmRet != BCMRET_SUCCESS)
   {
      cmsLog_error("Failed to send message to lcm_md %d (ret=%d)",
                    EID_OPENPLAT_MD, bcmRet);
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(reqMsg);

   return bcmRet;
}

/* send cms_msg to lcm_md to do ChangeDuState operation */
static BcmRet invokeDuStateChange(DutStateChange_t arg)
{
   BcmRet ret = BCMRET_SUCCESS;
   CmsMsgHeader *reqMsg = NULL;
   DUrequestStateChangedMsgBody *msgPayload = NULL;

   reqMsg = cmsMem_alloc(sizeof(CmsMsgHeader) + sizeof(DUrequestStateChangedMsgBody),
         ALLOC_ZEROIZE);
   if(reqMsg == NULL)
   {
      return CMSRET_RESOURCE_EXCEEDED;
   }

   /* initialize header fields */
   reqMsg->type = CMS_MSG_REQUEST_DU_STATE_CHANGE;
   reqMsg->src = cmsMsg_getHandleEid(openplatClientMsgHandle);
   reqMsg->dst = EID_OPENPLAT_MD;
   reqMsg->flags_event = 1;
   reqMsg->flags_bounceIfNotRunning = 1;
   reqMsg->dataLength = sizeof(DUrequestStateChangedMsgBody);

   /* copy file into the payload and send message */
   msgPayload = (DUrequestStateChangedMsgBody*)(reqMsg + 1);

   msgPayload->reqId = ++g_req_id;
   cmsUtl_strncpy(msgPayload->operation,arg.operation,sizeof(msgPayload->operation));
   cmsUtl_strncpy(msgPayload->UUID,arg.UUID,sizeof(msgPayload->UUID));
   
   /* executionEnvRef is expected to be empty with lcm_md now */   
   cmsUtl_strncpy(msgPayload->execEnvFullPath,arg.eeRef,sizeof(msgPayload->execEnvFullPath));
   if (cmsUtl_strcmp(arg.operation, SW_MODULES_OPERATION_INSTALL) == 0)
   {
      /* usp install input: URL, UUID, username, password and eeref */
      cmsUtl_strncpy(msgPayload->URL,arg.URL,sizeof(msgPayload->URL));
      cmsUtl_strncpy(msgPayload->username,arg.username,sizeof(msgPayload->username));
      cmsUtl_strncpy(msgPayload->password,arg.password,sizeof(msgPayload->password));
   }
   else if (cmsUtl_strcmp(arg.operation, SW_MODULES_OPERATION_UNINSTALL) == 0)
   {
      /* version, eeref, uuid */
      cmsUtl_strncpy(msgPayload->version,arg.version,sizeof(msgPayload->version));        
   }
   else if (cmsUtl_strcmp(arg.operation, SW_MODULES_OPERATION_UPDATE) == 0)
   {
      /* uuid, version, url, username, password */
      cmsUtl_strncpy(msgPayload->version,arg.version,sizeof(msgPayload->version));        
      cmsUtl_strncpy(msgPayload->URL,arg.URL,sizeof(msgPayload->URL));
      cmsUtl_strncpy(msgPayload->username,arg.username,sizeof(msgPayload->username));
      cmsUtl_strncpy(msgPayload->password,arg.password,sizeof(msgPayload->password));
   }

   if((ret = cmsMsg_send(openplatClientMsgHandle, reqMsg)) != BCMRET_SUCCESS)
   {
      printf("Failed to send CMS_MSG_REQUEST_DU_STATE_CHANGE message to lcm_md (ret=%d)", ret);
   }

   return ret;
}

/* command to install DU package. Its format should be:
 * request LCM InstallDU url='url' user='username' passwd='password' ee='name of ee'
 * where url is mandatory, but user, passwd, and ee is optional
 * if ee is empty then package is installed on HOST EE by default
 * ex: request LCM InstallDU url=http://192.168.1.102/pkg_OPS_HOSTEE_1.0_spTestSuite_2.3.tar.gz
 */
void cmdService_install(BAS_MessageHandle req, BAS_MessageHandle resp, void *context)
{
    char *url = NULL, *user = NULL, *passwd = NULL, *ee = NULL;
    char msg[BUFLEN_1024] = {0};
    // Read input
    BAS_ObjectHandle input = BAS_Message_GetData(req);
    // MetadataHandle is the actual data that goes up to portal
    BAS_ObjectHandle root = BAS_Object_Create();

    // Do start
    BAS_LOG_MSG(("Openplat InstallDU service is requested.\n"));

    if (!input)
    {
        cmsUtl_strncpy(msg, "Error: InstallDU is requested without input.\n",
                sizeof(msg)-1);
        goto out;
    }

    url = BAS_Object_GetString(input, "url");
    if (url == NULL || url[0] == '\0')
    {
        cmsUtl_strncpy(msg, "Error: cannot InstallDU without URL information.\n",
                sizeof(msg)-1);
        goto out;
    }

    BcmRet ret = BCMRET_SUCCESS;
    DutStateChange_t arg;

    memset(&arg, 0, sizeof(DutStateChange_t));
    cmsUtl_strncpy(arg.operation, "install", sizeof(arg.operation));
    cmsUtl_strncpy(arg.URL, url, sizeof(arg.URL));

    user = BAS_Object_GetString(input, "user");
    if (user != NULL)
    {
        cmsUtl_strncpy(arg.username, user, sizeof(arg.username));
    }

    passwd = BAS_Object_GetString(input, "passwd");
    if (passwd != NULL)
    {
        cmsUtl_strncpy(arg.password, passwd, sizeof(arg.password));
    }

    ee = BAS_Object_GetString(input, "ee");
    if (ee != NULL)
    {
        /* just pass the name over to lcm_md.   But right now, it expects the name to be an empty string 
         * because it assumes only HOST_EE exists
         */
        if (ret == BCMRET_SUCCESS)
        {
            cmsUtl_strncpy(arg.eeRef, ee, sizeof(arg.eeRef));
        }
    }

    ret = invokeDuStateChange(arg);

    if (ret == BCMRET_SUCCESS)
    {
        snprintf(msg, sizeof(msg)-1, "Package with URL %s is installed successfully.\n",
                 url);
    }
    else
    {
        snprintf(msg, sizeof(msg)-1, "Error: failed to InstallDU package with URL %s.\n",
                 url);
    }

out:

    BAS_LOG_MSG(("%s", msg));
    BAS_Object_AddString(root, OPENPLAT_SERVICE_LCM_INSTALL, msg);
    BAS_Message_SetData(resp, root);
}

/* command to uninstall DU package. Its format should be:
 * request LCM Uninstall uuid='uuid' version='version' ee='name of ee'
 * where uuid is mandatory, but version, and ee is optional
 * if ee is empty then package is installed on HOST EE by default
 * ex: request LCM Uninstall uuid="9752de00-aec0-3c8f-aa2d-3c0c42190e7f" version="1.2"
 */
void cmdService_uninstall(BAS_MessageHandle req, BAS_MessageHandle resp, void *context)
{
    char *uuid = NULL, *version = NULL, *ee = NULL;
    char msg[BUFLEN_1024] = {0};
    // Read input
    BAS_ObjectHandle input = BAS_Message_GetData(req);
    // MetadataHandle is the actual data that goes up to portal
    BAS_ObjectHandle root = BAS_Object_Create();

    // Do start
    BAS_LOG_MSG(("Openplat Uninstall service is requested.\n"));

    if (!input)
    {
        cmsUtl_strncpy(msg, "Error: Uninstall is requested without input.\n",
                sizeof(msg)-1);
        goto out;
    }

    uuid = BAS_Object_GetString(input, "uuid");
    if (uuid == NULL || uuid[0] == '\0')
    {
        cmsUtl_strncpy(msg, "Error: cannot Uninstall without UUID information.\n",
                sizeof(msg)-1);
        goto out;
    }

    BcmRet ret = BCMRET_SUCCESS;
    DutStateChange_t arg;

    memset(&arg, 0, sizeof(DutStateChange_t));
    cmsUtl_strncpy(arg.operation, "uninstall", sizeof(arg.operation));
    cmsUtl_strncpy(arg.UUID, uuid, sizeof(arg.UUID));

    version = BAS_Object_GetString(input, "version");
    if (version != NULL)
    {
        cmsUtl_strncpy(arg.version, version, sizeof(arg.version));
    }

    ee = BAS_Object_GetString(input, "ee");
    cmsUtl_strncpy(arg.eeRef, ee, sizeof(arg.eeRef));    

    ret = invokeDuStateChange(arg);

    if (ret == BCMRET_SUCCESS)
    {
        snprintf(msg, sizeof(msg)-1, "Package with UUID %s is uninstalled successfully.\n",
                 uuid);
    }
    else if (ret == BCMRET_UNINSTALL_IN_PROCESS)
    {
        snprintf(msg, sizeof(msg)-1, "Uninstalling package with UUID %s.\n",
                 uuid);
    }
    else
    {
        snprintf(msg, sizeof(msg)-1, "Error %d: failed to uninstall package with UUID %s.\n",
                 ret, uuid);
    }

out:

    BAS_LOG_MSG(("%s", msg));
    BAS_Object_AddString(root, OPENPLAT_SERVICE_LCM_UNINSTALL, msg);
    BAS_Message_SetData(resp, root);
}

/* command to update DU package. Its format should be:
 * request LCM Update uuid='uuid' version=<version> url='url' user='username' passwd='password' ee='name of ee'
 * where uuid and url are mandatory, but version, user, passwd, and ee is optional
 * if ee is empty then package is installed on HOST EE by default
 * ex: request LCM Update uuid='055a88d3-3287-3559-92ca-c8229200c43a' url='http://192.168.1.102/pkg_ops_ExampleEE3_1.0.tar.gz'
 */
void cmdService_update(BAS_MessageHandle req, BAS_MessageHandle resp, void *context)
{
    char *uuid = NULL, *version = NULL;
    char *url = NULL, *user = NULL, *passwd = NULL, *ee = NULL;
    char msg[BUFLEN_1024] = {0};
    // Read input
    BAS_ObjectHandle input = BAS_Message_GetData(req);
    // MetadataHandle is the actual data that goes up to portal
    BAS_ObjectHandle root = BAS_Object_Create();

    // Do start
    BAS_LOG_MSG(("Openplat Update service is requested.\n"));

    if (!input)
    {
        cmsUtl_strncpy(msg, "Error: Update is requested without input.\n",
                sizeof(msg)-1);
        goto out;
    }

    uuid = BAS_Object_GetString(input, "uuid");
    if (uuid == NULL || uuid[0] == '\0')
    {
        cmsUtl_strncpy(msg, "Error: cannot Update without UUID information.\n",
                sizeof(msg)-1);
        goto out;
    }

    url = BAS_Object_GetString(input, "url");
    if (url == NULL || url[0] == '\0')
    {
        cmsUtl_strncpy(msg, "Error: cannot Update without URL information.\n",
                sizeof(msg)-1);
        goto out;
    }

    BcmRet ret = BCMRET_SUCCESS;
    DutStateChange_t arg;

    memset(&arg, 0, sizeof(DutStateChange_t));
    cmsUtl_strncpy(arg.operation, "update", sizeof(arg.operation));
    cmsUtl_strncpy(arg.UUID, uuid, sizeof(arg.UUID));
    cmsUtl_strncpy(arg.URL, url, sizeof(arg.URL));

    version = BAS_Object_GetString(input, "version");
    if (version != NULL)
    {
        cmsUtl_strncpy(arg.version, version, sizeof(arg.version));
    }

    user = BAS_Object_GetString(input, "user");
    if (user != NULL)
    {
        cmsUtl_strncpy(arg.username, user, sizeof(arg.username));
    }

    passwd = BAS_Object_GetString(input, "passwd");
    if (passwd != NULL)
    {
        cmsUtl_strncpy(arg.password, passwd, sizeof(arg.password));
    }

    ee = BAS_Object_GetString(input, "ee");
    cmsUtl_strncpy(arg.eeRef, ee, sizeof(arg.eeRef));

    ret = invokeDuStateChange(arg);

    if (ret == BCMRET_SUCCESS)
    {
        snprintf(msg, sizeof(msg)-1,
                 "Package with UUID %s URL %s is updated successfully.\n",
                 uuid, url);
    }
    else if (ret == BCMRET_UPGRADE_IN_PROCESS)
    {
        snprintf(msg, sizeof(msg)-1, "Updating package with UUID %s.\n",
                 uuid);
    }
    else
    {
        snprintf(msg, sizeof(msg)-1,
                 "Error %d: failed to update package with UUID %s URL %s.\n",
                 ret, uuid, url);
    }

out:

    BAS_LOG_MSG(("%s", msg));
    BAS_Object_AddString(root, OPENPLAT_SERVICE_LCM_UPDATE, msg);
    BAS_Message_SetData(resp, root);
}

/* command to start/stop eu or ee. Its format should be:
 * request LCM SetRequestedState euid='euid' (or name='name of ee') state='[Idle|Active]'\n"
 * where state is mandatory, euid is mandatory for eu configuration, name is mandatory for ee configuration\n"
 * ex: request LCM SetRequestedState euid='OPS_HOSTEE_spMaster_2.2' state='Active'\n"
 *     request LCM SetRequestedState euid='OPS_HOSTEE_spMaster_2.2' state='Idle'\n"
 *     request LCM SetRequestedState name='ExampleEE3' state='Active'\n"
 *     request LCM SetRequestedState name='ExampleEE3' state='Idle'\n"
 */
void cmdService_setRequestedState(BAS_MessageHandle req, BAS_MessageHandle resp, void *context)
{
    BcmRet ret = BCMRET_SUCCESS;
    UBOOL8 euidExist = FALSE, nameExist = FALSE;
    char *euid = NULL, *name = NULL, *state = NULL;
    char msg[BUFLEN_1024] = {0};
    // Read input
    BAS_ObjectHandle input = BAS_Message_GetData(req);
    // MetadataHandle is the actual data that goes up to portal
    BAS_ObjectHandle root = BAS_Object_Create();

    // Do start
    BAS_LOG_MSG(("Openplat SetRequestedState service is requested.\n"));

    if (!input)
    {
        cmsUtl_strncpy(msg, "Error: SetRequestedState is requested without input.\n",
                sizeof(msg)-1);
        goto out;
    }

    state = BAS_Object_GetString(input, "state");
    if (state == NULL || state[0] == '\0')
    {
        cmsUtl_strncpy(msg, "Error: cannot SetRequestedState without state information.\n",
                sizeof(msg)-1);
        goto out;
    }
    if (strcmp(state, "Idle") != 0 && strcmp(state, "Active") != 0)
    {
        snprintf(msg, sizeof(msg)-1, "Error: State %s must be either Active or Idle.\n",
                 state);
        goto out;
    }

    euid = BAS_Object_GetString(input, "euid");
    if (euid != NULL && euid[0] != '\0')
    {
        euidExist = TRUE;
    }
    name = BAS_Object_GetString(input, "name");
    if (name != NULL && name[0] != '\0')
    {
        nameExist = TRUE;
    }
    if (euidExist == FALSE && nameExist == FALSE)
    {
        cmsUtl_strncpy(msg, "Error: cannot SetRequestedState without euid and name information.\n",
                sizeof(msg)-1);
        goto out;
    }
    if (euidExist == TRUE && nameExist == TRUE)
    {
        cmsUtl_strncpy(msg, "Error: cannot SetRequestedState with both euid and name information.\n",
                sizeof(msg)-1);
        goto out;
    }
    if (euidExist == TRUE)
    {
        if (strcmp(state, "Idle") == 0)
        {
            ret = euStateChange(euid, FALSE);
        }
        else if (strcmp(state, "Active") == 0)
        {
            ret = euStateChange(euid, TRUE);
        }

        if (ret == BCMRET_SUCCESS)
        {
            snprintf(msg, sizeof(msg)-1, "%s is set to %s successfully.\n",
                     euid, state);
        }
        else
        {
            snprintf(msg, sizeof(msg)-1, "Error: failed to set %s to %s.\n",
                     euid, state);
        }
    }
    if (nameExist == TRUE)
    {
        if (strcmp(state, "Idle") == 0)
        {
            ret = eeEnable(name, FALSE);
        }
        else if (strcmp(state, "Active") == 0)
        {
            ret = eeEnable(name, TRUE);
        }

        if (ret == BCMRET_SUCCESS)
        {
            snprintf(msg, sizeof(msg)-1, "%s is set to %s successfully.\n",
                     name, state);
        }
        else
        {
            snprintf(msg, sizeof(msg)-1, "Error: failed to set %s to %s.\n",
                     name, state);
        }
    }

out:

    BAS_LOG_MSG(("%s", msg));
    BAS_Object_AddString(root, OPENPLAT_SERVICE_LCM_SET_REQUESTED_STATE, msg);
    BAS_Message_SetData(resp, root);
}

/* command to restore to default. Its format should be:
 * request lcm RestoreDefault
 */
void cmdService_restoreDefault(BAS_MessageHandle req, BAS_MessageHandle resp, void *context)
{
    BcmRet ret = BCMRET_SUCCESS;
    char msg[BUFLEN_1024] = {0};
    
    // MetadataHandle is the actual data that goes up to portal
    BAS_ObjectHandle root = BAS_Object_Create();

    BAS_LOG_MSG(("Openplat RestoreDefault service is requested.\n"));

    ret = lcmRestoreDefault();
    if (ret == BCMRET_SUCCESS)
    {
       snprintf(msg, sizeof(msg)-1, "lcm restore to default operation requested sucessfully\n");
    }
    else
    {
       snprintf(msg, sizeof(msg)-1, "Error: failed to request lcm restore to default, ret %d.\n",
                ret);
    }
    BAS_LOG_MSG(("%s", msg));
    BAS_Object_AddString(root, OPENPLAT_SERVICE_LCM_RESTOREDEFAULT, msg);
    BAS_Message_SetData(resp, root);
}

/* In addition to the downloadable packages (software modules),
 * there is a Packages file that has special formatted info of
 * all the downloadable packages. */
static BcmRet downloadPackagesFile
    (const char *url, const char *user, const char *passwd)
{
    BcmRet ret = BCMRET_SUCCESS;
    char repoPkgInfoFile[BUFLEN_128] = {0};
    char file[BUFLEN_1024] = {0};
    char bbcdWorkDir[BUFLEN_128] = {0};
    const char *dataDirName = NULL;
    struct stat statbuf;

    beepParam_getPersistentDirName(&dataDirName);
    snprintf(repoPkgInfoFile, sizeof(repoPkgInfoFile)-1,
             "%s%s/Packages", dataDirName, BBCD_DIR);

    /* always download package file regardless the
     * current url is the same with the previous url */

    /* delete the old package file if it's present */
    if (stat(repoPkgInfoFile, &statbuf) == 0)
        unlink(repoPkgInfoFile);

    if (strcmp(downloadPackagesURL, url) != 0)
    {
        cmsUtl_strncpy(downloadPackagesURL, url, sizeof(downloadPackagesURL)-1);
    }

    snprintf(file, sizeof(file)-1, "%s/%s", url, "Packages");

    snprintf(bbcdWorkDir, sizeof(bbcdWorkDir)-1,
             "%s%s/", dataDirName, BBCD_DIR);

    /* download the file from server */
    if (beepPkg_startDownload(file,
                              user,
                              passwd,
                              bbcdWorkDir) != SPDRET_SUCCESS)
    {
        ret = BCMRET_DOWNLOAD_FAILURE;
    }

    return ret;
}

/* given the DU on the repo with  attributes: eeName, eeVersion, vendor, version, check against the device's 
 * database to see if this DU qualify for an install or upgrade 
 */
static void isDUInstalledOrUpdatable
    (const char *eeName, const char *eeVersion,
     const char *duName, const char *vendor, const char *version,
     bool *installed, bool *updatable, 
     char *uuid, int uuidLen, char *prevVersion, int prevVersionLen)
{   
   /* Before calling this routine, the local database has been updated */
   LcmGetTblFromDbResponse *msgBody;
   UINT32 numberOfEEentries = 0;
   UINT32 numberOfDUentries = 0;
   CmsMsgHeader *respMsg = (CmsMsgHeader *)gLbMsg;
   
   msgBody = (LcmGetTblFromDbResponse *) (respMsg+1);
   numberOfEEentries = msgBody->numberOfEEentries; 
   numberOfDUentries = msgBody->numberOfDUentries;

   *installed = false;
   *updatable = false;

   if (numberOfDUentries > 0)
   {
      lcm_du_entry_t *pDuTable, *duTable;
      void *table;
      lcm_ee_entry_t *pEeTable;      
      int eeTableSize;
      int i, y;
      bool found = false;
         
      /* skip over the EE table to the DU table */
      table = (char*) (msgBody+1);
      eeTableSize = sizeof(lcm_ee_entry_t) * numberOfEEentries;
      duTable = (lcm_du_entry_t *) (table + eeTableSize);

      for (i = 0, pDuTable=duTable; i < numberOfDUentries; i++, pDuTable++)
      {
         if (found)
         {
            break;
         }
         for (y=0, pEeTable=(lcm_ee_entry_t *)table; y < numberOfEEentries; y++, pEeTable++)
         {
            if (pDuTable->execEnvRef == pEeTable->rowIdx)
            {
               /* found the EE entry */
               break;
            }
         }
         if (y == numberOfEEentries)
         {
            /* when EE is not found, assume it's the hostEE */
            pEeTable=(lcm_ee_entry_t *)table;
         }
         
         /* is this the DU? */
         if (cmsUtl_strcmp(eeName, duName) == 0)
         {
            /* EE package has eeName == duName */
            if (cmsUtl_strcmp(duName, pDuTable->name) == 0 &&
                beepUtil_strverscmp(eeVersion, pEeTable->version) <= 0 &&
                cmsUtl_strcmp(vendor, pDuTable->vendor) == 0)
            {
               if (beepUtil_strverscmp(version, pDuTable->version) == 0)
               {
                  *installed = true;
                  cmsUtl_strncpy(uuid, pDuTable->uuid, uuidLen);
                  found = true;
               }
               else if (beepUtil_strverscmp(version, pDuTable->version) > 0)
               {
                  *updatable = true;
                  cmsUtl_strncpy(uuid, pDuTable->uuid, uuidLen);
                  cmsUtl_strncpy(prevVersion, pDuTable->version, prevVersionLen);
                  found = true;
               }
            }
         } /* ee package type */
         else
         {
            /* DU package */
            if (cmsUtl_strcmp(eeName, pEeTable->name) == 0 &&
                beepUtil_strverscmp(eeVersion, pEeTable->version) <= 0 &&
                cmsUtl_strcmp(duName, pDuTable->name) == 0 &&
                cmsUtl_strcmp(vendor, pDuTable->vendor) == 0)
            {
               if (beepUtil_strverscmp(version, pDuTable->version) == 0)
               {
                  *installed = true;
                  strncpy(uuid, pDuTable->uuid, uuidLen);
                  found = true;
               }
               else if (beepUtil_strverscmp(version, pDuTable->version) > 0)
               {
                  *updatable = true;
                  strncpy(uuid, pDuTable->uuid, uuidLen);
                  strncpy(prevVersion, pDuTable->version, prevVersionLen);
                  found = true;
               }
            }
         }
      } /* loop through all the DU installed in the device */
   } /* number of DU > 0 */
}

#define PKG_INFO_MAGIC		"BRCMBEEP"

static BcmRet parsePackagesFile(BAS_ObjectHandle root)
{
    BcmRet ret = BCMRET_INVALID_PACKAGE_FILE;
    bool addObj = false;
    size_t len = 0;
    ssize_t read = 0;
    const char *dataDirName = NULL;
    char *line = NULL;
    char repoPkgInfoFile[BUFLEN_128] = {0};
    char eeName[BUFLEN_32] = {0};
    char eeVersion[BUFLEN_32] = {0};
    char eeAlias[BUFLEN_128] = {0};
    char duName[BUFLEN_32] = {0};
    char vendor[BUFLEN_32] = {0};
    char version[BUFLEN_32] = {0};
    char uuid[BUFLEN_64] = {0};
    char prevVersion[BUFLEN_32] = {0};
    FILE *fp = NULL;
    BAS_ObjectHandle obj = NULL;

    beepParam_getPersistentDirName(&dataDirName);
    snprintf(repoPkgInfoFile, sizeof(repoPkgInfoFile)-1,
             "%s%s/Packages", dataDirName, BBCD_DIR);

    fp = fopen(repoPkgInfoFile, "r");
    if(!fp)
    {
        BAS_LOG_ERROR(("  Error: No package info file found\n"));
        goto out;
    }
   
    read = getline(&line, &len, fp);
    if (!line)
    {
        goto out;
    }
    
    if (strncmp(line, PKG_INFO_MAGIC, strlen(PKG_INFO_MAGIC)) != 0)
    {
        BAS_LOG_ERROR(("  Error: Invalid package info file\n"));
        goto out;
    }   

    /* This API creates the array package and add it to the root object handle. */
    BAS_ArrayHandle packages = BAS_Object_AddArray(root, OPENPLAT_REPO_KEY_FILTER);
    if (packages == NULL)
    {
        BAS_LOG_ERROR(("  BAS_Object_AddArray for packages fail\n"));
        goto out;
    }

    /* get the latest device lcmdb from lcm_md */
    lcmGetDbFromLcmMd();

    while((read = getline(&line, &len, fp)) != -1)
    {
       /* this file contains section of key: value lines for each package.   Each package is separated 
        * by an empty line.    Now that this package's keys: eeName, eeVersion,.. are processed, 
        * check these info against the device to decide if the package is installed or not, if yes, can it be used 
        * for upgrade?    This info helps BAS-P in displaying the repo with install and update button.
        */
        if((line[0] == 0x0A) || (line[0] == 0x0D))
        {
            /* Add installed or updatable parameter to previous obj */
            if (obj != NULL)
            {

                bool installed = false;
                bool updatable = false;

                isDUInstalledOrUpdatable
                    (eeName, eeVersion, duName, vendor, version,
                     &installed, &updatable,
                     uuid, sizeof(uuid)-1,
                     prevVersion, sizeof(prevVersion)-1);
                BAS_Object_AddString(obj, "eeAlias", eeAlias);
                BAS_Object_AddBool(obj, "installed", installed);
                if (installed == true)
                {
                    BAS_Object_AddString(obj, "uuid", uuid);
                }
                else
                {
                    BAS_Object_AddBool(obj, "updatable", updatable);
                    if (updatable == true)
                    {
                        BAS_Object_AddString(obj, "uuid", uuid);
                        BAS_Object_AddString(obj, "prevVersion", prevVersion);
                    }
                }

                /* Add EE Alias */
                if (cmsUtl_strcmp(eeName, duName) == 0)
                {
                    /* EE package has its parent as default Host EE */
                    snprintf(eeAlias, sizeof(eeAlias)-1, "%s:%s", OPS_HOSTEE_ALIAS, OPS_VERSION);
                }
                else					
                {
                    if (cmsUtl_strcmp(eeName, OPS_HOSTEE_NAME) == 0)
                        snprintf(eeAlias, sizeof(eeAlias)-1, "%s:%s", OPS_HOSTEE_ALIAS, eeVersion);
                    else
                        snprintf(eeAlias, sizeof(eeAlias)-1, "%s:%s", eeName, eeVersion);
                }
                BAS_Object_AddString(obj, "eeAlias", eeAlias);
            }

            addObj = true;
        }  
        else
        {      
            line[strlen(line)-1] = '\0';
            int keyLen = 0;
            char *key = line;
            char *val = NULL;
            int i = 0;
            int n = 0;

            /* this file contains lines of
             * key : value
             */
            val = strstr(line, ":");
            if (val == NULL)
            {
               continue;
            }
            keyLen = val - key;
            if (keyLen == 0)
            {
               continue;
            }
            key[keyLen] = '\0';
            /* advance pass the ':" */
            val = val + 1;
            
            n = strlen(val);
            while ((i < (n-1)) && isspace(val[i]))
            {
               i++;
            }
            val = &val[i];

            if (addObj == true)
            {
                /* Add obj to packages */
                obj = BAS_Array_AddObject(packages);
                if (obj == NULL)
                {
                    BAS_LOG_ERROR(("Cannot add obj to packages"));
                    ret = BCMRET_INTERNAL_ERROR;
                    goto out;
                }
                addObj = false;
            }
            if (cmsUtl_strcmp(key, "eeName") == 0)
            {
               cmsUtl_strncpy(eeName, val, sizeof(eeName)-1);
               BAS_Object_AddString(obj, "eeName", val);
            }
            else if (cmsUtl_strcmp(key, "eeVersion") == 0)
            {
               cmsUtl_strncpy(eeVersion, val, sizeof(eeVersion)-1);
               BAS_Object_AddString(obj, "eeVersion", val);
            }
            else if (cmsUtl_strcmp(key, "pkgName") == 0)
            {
               cmsUtl_strncpy(duName, val, sizeof(duName) -1);
               BAS_Object_AddString(obj, "duName", val);
            }
            else if (cmsUtl_strcmp(key, "vendor") == 0)
            {
               cmsUtl_strncpy(vendor, val, sizeof(vendor)-1);
               BAS_Object_AddString(obj, "vendor", val);
            }
            else if (cmsUtl_strcmp(key, "version") == 0)
            {
               cmsUtl_strncpy(version, val, sizeof(version)-1);
               BAS_Object_AddString(obj, "version", val);
            }
            else if (cmsUtl_strcmp(key, "description") == 0)
            {
               BAS_Object_AddString(obj, "description", val);
            }
            else if (cmsUtl_strcmp(key, "file") == 0)
            {
               BAS_Object_AddString(obj, "pkgFile", val);
            }
            else if (cmsUtl_strcmp(key, "EEPkg") == 0)
            {
                if (cmsUtl_strcmp(val, "yes") == 0)
                {
                    BAS_Object_AddString(obj, "pkgType", "EE");
                    /* EE package. overwrite package name with ee name */
                    BAS_Object_AddString(obj, "duName", eeName);
                }
                else
                    BAS_Object_AddString(obj, "pkgType", "DU");
            }
        }
    }   

    ret = BCMRET_SUCCESS;

out:
    if (line) 
        free(line);
    if (fp)
        fclose(fp);

    return ret;
}

static BcmRet getRepoStatsFromRepoDevice
    (BAS_MessageHandle req, BAS_ObjectHandle root)
{
    BcmRet ret = BCMRET_SUCCESS;
    char msg[BUFLEN_1024] = {0};
    char username[BUFLEN_32] = {0};
    char password[BUFLEN_32] = {0};
    char *url = NULL, *user = NULL, *passwd = NULL;
    // Read input
    BAS_ObjectHandle input = BAS_Message_GetData(req);

    if (!input)
    {
        cmsUtl_strncpy(msg, "Error: GetPackages is requested without input.\n",
                sizeof(msg)-1);
        ret = BCMRET_INVALID_ARGUMENTS;
        goto out;
    }

    url = BAS_Object_GetString(input, "url");
    if (url == NULL || url[0] == '\0')
    {
        cmsUtl_strncpy(msg, "Error: cannot GetPackages without URL information.\n",
                sizeof(msg)-1);
        ret = BCMRET_INVALID_ARGUMENTS;
        goto out;
    }

    user = BAS_Object_GetString(input, "user");
    if (user != NULL)
        cmsUtl_strncpy(username, user, sizeof(username)-1);

    passwd = BAS_Object_GetString(input, "passwd");
    if (passwd != NULL)
        cmsUtl_strncpy(password, passwd, sizeof(password)-1);

    ret = downloadPackagesFile(url, username, password);
    if (ret != BCMRET_SUCCESS)
    {
        snprintf(msg, sizeof(msg)-1,
                 "Error: Failed to download packages file from %s.\n", url);
        ret = BCMRET_DOWNLOAD_FAILURE;
        goto out;
    }

    ret = parsePackagesFile(root);
    if (ret != BCMRET_SUCCESS)
    {
        snprintf(msg, sizeof(msg)-1,
                 "Error: Failed to parse packages file.\n");
        goto out;
    }

out:
    if (msg[0] != '\0')
    {
        BAS_LOG_MSG(("%s", msg));
        BAS_Object_AddString(root, "reposError", msg);
    }

    return ret;
}

/* This routine is the same as the get DU telemetry, but it also returns the EE Ref's info.
 * The EE info would include eeName, eeAlias and also eeVersion
 */
static void getDUStatsFromDevice(BAS_ObjectHandle root, CmsMsgHeader *respMsg)
{
   char msg[BUFLEN_1024] = {0};
   LcmGetTblFromDbResponse *msgBody;
   UINT32 numberOfEEentries = 0;
   UINT32 numberOfDUentries = 0;
   
   BAS_ArrayHandle duList = BAS_Object_AddArray(root, OPENPLAT_DU_KEY_FILTER);
   if (duList == NULL)
   {
      cmsUtl_strncpy(msg, "Error: BAS_Object_AddArray for duList fail.",
              sizeof(msg)-1);
      BAS_LOG_ERROR((msg));
      goto out;
   }

   msgBody = (LcmGetTblFromDbResponse *) (respMsg+1);
   numberOfEEentries = msgBody->numberOfEEentries; 
   numberOfDUentries = msgBody->numberOfDUentries;
   
   if (numberOfDUentries > 0)
   {
      lcm_du_entry_t *pDuTable, *duTable;
      void *table;
      lcm_ee_entry_t *pEeTable;      
      int eeTableSize;
      int i, y;
      
      /* skip over the EE table to the DU table */
      table = (char*) (msgBody+1);
      eeTableSize = sizeof(lcm_ee_entry_t) * numberOfEEentries;
      duTable = (lcm_du_entry_t *) (table + eeTableSize);

      for (i = 0, pDuTable=duTable; i < numberOfDUentries; i++, pDuTable++)
      {
         /* Add obj to duList */
         BAS_ObjectHandle obj = BAS_Array_AddObject(duList);
         if (obj == NULL)
         {
            cmsUtl_strncpy(msg, "Error: Cannot add obj to duList.",
                           sizeof(msg)-1);
            BAS_LOG_ERROR((msg));
            goto out;
         }

         for (y=0, pEeTable = (lcm_ee_entry_t*)table; y < numberOfEEentries; y++, pEeTable++)
         {
            if (pDuTable->execEnvRef == pEeTable->rowIdx)
            {
               char eeAlias[BUFLEN_128] = {0};

               BAS_Object_AddString(obj, "eeName", pEeTable->name);
               if (cmsUtl_strcmp(pEeTable->name, OPS_HOSTEE_NAME) == 0)
                  snprintf(eeAlias, sizeof(eeAlias)-1, "%s:%s", OPS_HOSTEE_ALIAS, pEeTable->version);
               else
                  snprintf(eeAlias, sizeof(eeAlias)-1, "%s:%s", pEeTable->name, pEeTable->version);
               BAS_Object_AddString(obj, "eeAlias", pEeTable->alias);
               BAS_Object_AddString(obj, "eeVersion", pEeTable->version);
               break;
            }
         }
         BAS_Object_AddString(obj, "duName", pDuTable->name);
         BAS_Object_AddBool(obj, "resolved", pDuTable->resolved);
         BAS_Object_AddString(obj, "version", pDuTable->version);
         BAS_Object_AddString(obj, "vendor", pDuTable->vendor);
         BAS_Object_AddString(obj, "description", pDuTable->description);
         /* but this is hardcoding...    the status should be checked instead */
         BAS_Object_AddBool(obj, "installed", true);
         BAS_Object_AddString(obj, "uuid", pDuTable->uuid);
         BAS_Object_AddString(obj, "executionUnitList", pDuTable->euList);
      } /* loop */
   } /* du entries > 0 */
 out:
    if (msg[0] != '\0')
    {
       BAS_LOG_MSG(("%s", msg));
       BAS_Object_AddString(root, OPENPLAT_DU_KEY_FILTER, msg);
    }
}

/* this routine would just sends a cms message to lcm_md to get the EEstats-- exactly the same as EE telemetry */
/* except the EEstats only contains Enable, name and alias */
static void getEEStatsFromDevice(BAS_ObjectHandle root, CmsMsgHeader *respMsg)
{
   char msg[BUFLEN_1024] = {0};
   LcmGetTblFromDbResponse *msgBody;
   UINT32 numberOfEEentries = 0;

    BAS_ArrayHandle eeList = BAS_Object_AddArray(root, OPENPLAT_EE_KEY_FILTER);
    if (eeList == NULL)
    {
        cmsUtl_strncpy(msg, "Error: BAS_Object_AddArray for eeList fail.",
                sizeof(msg)-1);
        BAS_LOG_ERROR((msg));
        goto out;
    }

   msgBody = (LcmGetTblFromDbResponse *) (respMsg+1);
   numberOfEEentries = msgBody->numberOfEEentries; 
   if (numberOfEEentries > 0)
   {
      lcm_ee_entry_t *eeTable, *pEeTable;
      int i;
      eeTable = (lcm_ee_entry_t*) (msgBody+1);

      for (i = 0, pEeTable=eeTable; i < numberOfEEentries; i++, pEeTable++)
      {
         char eeAlias[BUFLEN_128] = {0};

         /* Add obj to eeList */
         BAS_ObjectHandle obj = BAS_Array_AddObject(eeList);
         if (obj == NULL)
         {
            cmsUtl_strncpy(msg, "Error: Cannot add obj to eeList.",
                           sizeof(msg)-1);
            BAS_LOG_ERROR((msg));
            goto out;
         }
         BAS_Object_AddBool(obj, "enable", (bool)pEeTable->enable);
         BAS_Object_AddString(obj, "name", pEeTable->name);
         if (cmsUtl_strcmp(pEeTable->name, OPS_HOSTEE_NAME) == 0)
            snprintf(eeAlias, sizeof(eeAlias)-1, "%s:%s", OPS_HOSTEE_ALIAS, pEeTable->version);
         else
            snprintf(eeAlias, sizeof(eeAlias)-1, "%s:%s", pEeTable->name, pEeTable->version);
         BAS_Object_AddString(obj, "alias", eeAlias);
         BAS_Object_AddString(obj, "version", pEeTable->version);
         BAS_Object_AddString(obj, "vendor", pEeTable->vendor);
         BAS_Object_AddString(obj, "description", pEeTable->type);
      }
   }/* number of EE > 0 */
 out:
    if (msg[0] != '\0')
    {
       BAS_LOG_MSG(("%s", msg));
       BAS_Object_AddString(root, OPENPLAT_EE_KEY_FILTER, msg);
    }   
}

/* this routine just returns a subset of the EU object plus EE Name, eeAlias and eeVersion */
static void getEUStatsFromDevice(BAS_ObjectHandle root, CmsMsgHeader *respMsg)
{
   char msg[BUFLEN_1024] = {0};
   LcmGetTblFromDbResponse *msgBody;
   UINT32 numberOfEEentries = 0;
   UINT32 numberOfDUentries = 0;
   UINT32 numberOfEUentries = 0;
   
   msgBody = (LcmGetTblFromDbResponse *) (respMsg+1);
   numberOfEEentries = msgBody->numberOfEEentries; 
   numberOfDUentries = msgBody->numberOfDUentries;
   numberOfEUentries = msgBody->numberOfEUentries;
    
   /* This API creates the EU list and add it to the root object handle. */
   BAS_ArrayHandle euList = BAS_Object_AddArray(root, OPENPLAT_EU_KEY_FILTER);
   if (euList == NULL)
   {
      cmsUtl_strncpy(msg, "Error: BAS_Object_AddArray for euList fail.",
                     sizeof(msg)-1);
      BAS_LOG_ERROR((msg));
      goto out;
   }

   if (numberOfEUentries > 0)
   {
      UINT32 eeTableSize = 0;
      UINT32 duTableSize = 0;
      lcm_eu_entry_t *euTable = NULL;
      lcm_eu_entry_t *pEuTable = NULL;
      lcm_ee_entry_t *pEeTable;
      char *table = NULL;
      char identifier[32] = {0};
      int i, y;

      /* skip over the EE table and DU tables to the EU table */
      table = (char*) (msgBody+1);
      pEeTable = (lcm_ee_entry_t*)table;
      eeTableSize = sizeof(lcm_ee_entry_t) * numberOfEEentries;
      duTableSize = sizeof(lcm_du_entry_t) * numberOfDUentries;
      euTable = (lcm_eu_entry_t*) (table + eeTableSize + duTableSize);

      for (i = 0, pEuTable=euTable; i < numberOfEUentries; i++, pEuTable++)
      {

         /* Add obj to euList */
         BAS_ObjectHandle obj = BAS_Array_AddObject(euList);
         if (obj == NULL)
         {
            cmsUtl_strncpy(msg, "Error: Cannot add obj to euList.",
                           sizeof(msg)-1);
            BAS_LOG_ERROR((msg));
            goto out;
         }
         snprintf(identifier, sizeof(identifier), "%d", pEuTable->rowIdx);
         BAS_Object_AddString(obj, "identifier", identifier);
         BAS_Object_AddString(obj, "euid", pEuTable->euid);
         BAS_Object_AddString(obj, "name", pEuTable->name);
         BAS_Object_AddString(obj, "status", pEuTable->status);
         BAS_Object_AddBool(obj, "autoStart", pEuTable->autoStart);
         BAS_Object_AddString(obj, "vendor", pEuTable->vendor);
         BAS_Object_AddString(obj, "version", pEuTable->version);
         BAS_Object_AddString(obj, "description", pEuTable->description);

         for (y=0, pEeTable = (lcm_ee_entry_t*)table; y < numberOfEEentries; y++, pEeTable++)
         {
            if (pEuTable->execEnvRef == pEeTable->rowIdx)
            {
               char eeAlias[BUFLEN_128] = {0};

               BAS_Object_AddString(obj, "eeName", pEuTable->name);
               if (cmsUtl_strcmp(pEeTable->name, OPS_HOSTEE_NAME) == 0)
                  snprintf(eeAlias, sizeof(eeAlias)-1, "%s:%s", OPS_HOSTEE_ALIAS, pEeTable->version);
               else
                  snprintf(eeAlias, sizeof(eeAlias)-1, "%s:%s", pEeTable->name, pEeTable->version);
               BAS_Object_AddString(obj, "eeAlias", eeAlias);
               BAS_Object_AddString(obj, "eeVersion", pEeTable->version);
               break;
            }
         } /* ee table loop */
      }
   }
 out:
   if (msg[0] != '\0')
   {
      BAS_LOG_MSG(("%s", msg));
      BAS_Object_AddString(root, OPENPLAT_EU_KEY_FILTER, msg);
   }
}

void opsClient_sendEUStateChangeEvent(const char *name, const char *reason,
                                      const char *time)
{
   if (!is_euCrash_event_enabled && !is_euStopped_event_enabled)
   {
      return;
   }

   if (cmsUtl_strstr(reason, "Crash"))
   {
      if (!cmsUtl_strcmp(reason, "Terminated Crash") ||
          !cmsUtl_strcmp(reason, "Killed Crash"))
      {
         if (is_euStopped_event_enabled)
         {
            char type[BUFLEN_32] = {0};
            char *ptr;

            /* change description from Crash to Stopped */
            cmsUtl_strncpy(type, reason, sizeof(type));
            ptr = cmsUtl_strstr(type, "Crash");
            cmsUtl_strcpy(ptr, "Stopped");
            BAS_ObjectHandle obj = BAS_Object_Create();
            BAS_MessageHandle message = BAS_Message_Create();

            BAS_Object_AddString(obj, "type", type);
            BAS_Object_AddString(obj, "euName", name);
            BAS_Object_AddString(obj, "time", time);

            BAS_Message_SetVersion(message, OPENPLAT_EVENT_VERSION);
            BAS_Message_SetName(message, OPENPLAT_EU_STOPPED_EVENT);
            BAS_Message_SetData(message, obj);
            BAS_Service_SendEvent(gClient, gCmdService, message);
         }
      }
      else if (is_euCrash_event_enabled)
      {
         BAS_ObjectHandle obj = BAS_Object_Create();
         BAS_MessageHandle message = BAS_Message_Create();

         BAS_Object_AddString(obj, "type", reason);
         BAS_Object_AddString(obj, "euName", name);
         BAS_Object_AddString(obj, "time", time);

         BAS_Message_SetVersion(message, OPENPLAT_EVENT_VERSION);
         BAS_Message_SetName(message, OPENPLAT_EU_CRASH_EVENT);
         BAS_Message_SetData(message, obj);
         BAS_Service_SendEvent(gClient, gCmdService, message);
      }
   }

   return;
}

void opsClient_sendDUExceedEvent(int duNum)
{
   if (!is_duExceed_event_enabled)
   {
      return;
   }

   BAS_ObjectHandle obj = BAS_Object_Create();
   BAS_MessageHandle message = BAS_Message_Create();

   BAS_Object_AddInt32(obj, "duMax", duNum);

   BAS_Message_SetVersion(message, OPENPLAT_EVENT_VERSION);
   BAS_Message_SetName(message, OPENPLAT_DUEXCEED_EVENT);
   BAS_Message_SetData(message, obj);
   BAS_Service_SendEvent(gClient, gCmdService, message);

   return;
}

/* command to download DU packages file from given URL, username, password,
 * then parse it and return the available Repo packages
 * Its format should be:
 * request OPENPLAT_SERVICE_STATS OPENPLAT_SERVICE_STATS_REPO
 *    url='url of server', user='username', passwd='password'
 * where url is mandatory, user, and passwd are optional.
 * ex: request openplatStats GetStatsRepo url=http://192.168.1.102
 */
void statsService_getStatsRepo
    (BAS_MessageHandle req, BAS_MessageHandle resp, void *context)
{
    CmsMsgHeader *theDb=(CmsMsgHeader *)gLbMsg;
    
    BAS_ObjectHandle root = BAS_Object_Create();

    /* this routine will just get take the url, username/passwd and get the 
     * Packages file, parse line by line and decide if the package is Installed or Updatable
     * by looking at what is installed on the device already
     */
    getRepoStatsFromRepoDevice(req, root);

    /* this is to help bas-p in filtering the repo data by EE list */
    /* to use this function, I have the pass in the current lcmDb */
    getEEStatsFromDevice(root,theDb);

    BAS_Message_SetData(resp, root);
}

/* command to get DU, or EU information with the list of EE aliases
 * Its format should be:
 * request OPENPLAT_SERVICE_STATS OPENPLAT_SERVICE_STATS_DEVICE
 *    type='du or eu'
 * where type is optional, and can be either du or eu. When type
 * is obmitted both du and eu information are retrieved.
 * when type is DU the following information is returned:
 *    - DU List for showing DU information
 *    - EE List for filter display
 * when type is EU the following information is returned:
 *    - DU List for retrieving the resolve flag
 *    - EU List for showing EU information
 *    - EE List for filter display
 * ex: request openplatStats GetStatsDevice
 * ex: request openplatStats GetStatsDevice du
 * ex: request openplatStats GetStatsDevice eu
 */
/* It looks like statsService is called after telemetry is called looking at bas-p code.
 * This statsService is created to just do the work for bas-p disecting the data to display.
 * I will just use the existing data retrieved from lcm_db to make sure the data is the same 
 * as openplat/ee, openplat/du and eu displaying on the bas-p tabs
 */
void statsService_getStatsDevice
    (BAS_MessageHandle req, BAS_MessageHandle resp, void *context)
{
    char *type = NULL;
    BcmRet ret = BCMRET_SUCCESS;
    BAS_ObjectHandle input = BAS_Message_GetData(req);
    BAS_ObjectHandle root = BAS_Object_Create();
    CmsMsgHeader *respMsg=(CmsMsgHeader *)gLbMsg;
    char msg[BUFLEN_1024] = {0};

    /* just in case lb has never been retrieved, unlikely because of comment above */    
    if (gLbMsg == NULL)
    {
       ret = lcmGetDbFromLcmMd();
       if (ret != BCMRET_SUCCESS)
       {
          bcmuLog_error("Error getting lcbdb from lcm_md %d",ret);
       }
    }
    if (gLbMsg == NULL)
    {
       /* if it's still NULL, go send a NULL response */
       snprintf(msg, sizeof(msg)-1,"Error: GetStatsDevice failed.");
       BAS_LOG_ERROR((msg));
       BAS_Object_AddString(root, "errMsg", msg);
    }
    else
    {
       respMsg = (CmsMsgHeader *)gLbMsg;
       type = BAS_Object_GetString(input, "type");

       if (type == NULL || type[0] == '\0')
       {
          getDUStatsFromDevice(root,respMsg);
          getEUStatsFromDevice(root,respMsg);
          getEEStatsFromDevice(root,respMsg);
       }
       else if (strstr(type, OPENPLAT_EE_KEY_FILTER))
       {
          getEEStatsFromDevice(root,respMsg);
       }
       else if (strstr(type, OPENPLAT_DU_KEY_FILTER))
       {
          getDUStatsFromDevice(root,respMsg);
          getEEStatsFromDevice(root,respMsg);
       }
       else if (strstr(type, OPENPLAT_EU_KEY_FILTER))
       {
          getDUStatsFromDevice(root,respMsg);
          getEUStatsFromDevice(root,respMsg);
          getEEStatsFromDevice(root,respMsg);
       }
       else
       {
          snprintf(msg, sizeof(msg)-1,
                   "Error: GetStatsDevice failed: invalid type <%s>. \
Type can be either empty, du, eu.", type );
          BAS_LOG_ERROR(("%s", msg));
          BAS_Object_AddString(root, "errMsg", msg);
       }
    }
 
    BAS_Message_SetData(resp, root);
}

/* what is this for? */
void trimTailedSpaceOrNewline(char *str)
{
   char *end;

   if (str == NULL)
      return;

   end = str + strlen(str) - 1;

   while(end > str && (isspace((unsigned char)*end) || *end == '\n'))
      end--;

   end[1] = '\0';

   return;
}


static void get_log(const char *logfile, BAS_ObjectHandle root)
{
   FILE *fp = NULL;
   BAS_ArrayHandle array;

   if (!strncmp(logfile, BEEP_DEBUG_EE_LOG, sizeof(BEEP_DEBUG_EE_LOG)))
   {
      array = BAS_Object_AddArray(root, OPENPLAT_EE_KEY_FILTER);
   }
   else if (!strncmp(logfile, BEEP_DEBUG_DU_LOG, sizeof(BEEP_DEBUG_DU_LOG)))
   {
      array = BAS_Object_AddArray(root, OPENPLAT_DU_KEY_FILTER);
   }
   else
   {
      array = BAS_Object_AddArray(root, OPENPLAT_EU_KEY_FILTER);
   }

   if (array == NULL)
   {
      bcmuLog_error("BAS_Object_AddArray for log fails");
      goto out;
   }

   if ((fp = fopen(logfile, "r")) == NULL)
   {
      bcmuLog_debug("%s not found (may be empty?)", logfile);
   }
   else
   {
      int reqId = 0;
      char line[BUFLEN_256];
      char dateTime[BUFLEN_64];
      char nameStr[BUFLEN_64];
      char operStr[BUFLEN_32];
      char logMsg[BUFLEN_128], *log;

      while (fgets(line, sizeof(line), fp) != NULL)
      {
         BAS_ObjectHandle obj = NULL;

         memset(dateTime, 0, sizeof(dateTime));
         memset(nameStr, 0, sizeof(nameStr));
         memset(operStr, 0, sizeof(operStr));
         memset(logMsg, 0, sizeof(logMsg));

         sscanf(line, "%63[^|]%*c %d | %63[^|]%*c %31[^|]%*c", dateTime,
                &reqId, nameStr, operStr);

         log = strrchr(line,'|');
         if(log != NULL)
         {
            log += 2;
            cmsUtl_strncpy(logMsg, log, sizeof(logMsg));
         }

         obj = BAS_Array_AddObject(array);
         if (obj == NULL)
         {
            bcmuLog_error("Cannot add obj to array");
            break;
         }

         trimTailedSpaceOrNewline(dateTime);
         trimTailedSpaceOrNewline(nameStr);
         trimTailedSpaceOrNewline(operStr);
         trimTailedSpaceOrNewline(logMsg);

         BAS_Object_AddString(obj, "dateTime", dateTime);
         BAS_Object_AddString(obj, "name", nameStr);
         BAS_Object_AddString(obj, "operation", operStr);
         BAS_Object_AddString(obj, "message", logMsg);
      }

      fclose(fp);
   }

out:
   return;
}

void statsService_getLog(BAS_MessageHandle req, BAS_MessageHandle resp,
                         void *context)
{
    char* type = NULL;

    // Read input
    BAS_ObjectHandle input = BAS_Message_GetData(req);
    // MetadataHandle is the actual data that goes up to portal
    BAS_ObjectHandle root = BAS_Object_Create();

    // Do start
    BAS_LOG_MSG(("Openplat GetLog service is requested.\n"));

    type = BAS_Object_GetString(input, "type");
    if (type == NULL || type[0] == '\0')
    {
       get_log(BEEP_DEBUG_EE_LOG, root);
       get_log(BEEP_DEBUG_DU_LOG, root);
       get_log(BEEP_DEBUG_EU_LOG, root);
    }
    else if (strstr(type, OPENPLAT_DU_KEY_FILTER))
    {
       get_log(BEEP_DEBUG_DU_LOG, root);
    }
    else if (strstr(type, OPENPLAT_EU_KEY_FILTER))
    {
       get_log(BEEP_DEBUG_EU_LOG, root);
    }
    else if (strstr(type, OPENPLAT_EE_KEY_FILTER))
    {
       get_log(BEEP_DEBUG_EE_LOG, root);
    }

    BAS_Message_SetData(resp, root);
}

static void openplat_sigHandler(int sig)
{
    BAS_LOG_ERROR(("bas_openplat: Caught signal %d\n", sig));

    BAS_Client_Stop(gClient);
    BAS_Client_Destroy(gClient);

    /* if a program exits due to signal, the convention of the exit
     * code is the signal number plus 128
     */
    exit(128+sig);
}

static void openplat_printUsage(void)
{
    printf(
    "usage: bas_openplat [options]\n"
    "\n"
    "  -h, --help\n"
    "  -d, --debug\t Specifies the debug level (0 all - 6 crit)\n"
    "\n"
    "telemetry:\n"
    "  request telemetry getData name=openplat include='[ee|du|eu|help]'\n"
    "    where filter is optional and the filtervalue can be either ee, du, eu, or help\n"
    "\n"
    "commands:\n"
    "  request lcm InstallDU url=url user=username passwd=password ee=name of ee\n"
    "    where url is mandatory, user, passwd, and ee are optional.\n"
    "    ex: request lcm InstallDU url=http://192.168.1.102/pkg_OPS_HOSTEE_1.0_spTestSuite_2.3.tar.gz\n"
    "  request lcm Uninstall uuid=uuid version=version ee=name of ee\n"
    "    where uuid is mandatory, version, and ee are optional\n"
    "    ex: request lcm Uninstall uuid=0a6d4df9-da79-393d-a07e-9f3c7623485c version=1.0 ee=ExampleEE3\n"
    "  request lcm Update uuid=uuid version=version url=url user=username passwd=password ee=name of ee\n"
    "    where uuid and url are mandatory, but version, user, passwd, and ee is optional\n"
    "    ex: request lcm Update uuid=055a88d3-3287-3559-92ca-c8229200c43a url=http://192.168.1.102/pkg_ops_ExampleEE3_1.0.tar.gz\n"
    "  request lcm SetRequestedState euid=euid (or name=name of ee) state=[Idle|Active]\n"
    "    where state is mandatory, euid is mandatory for eu configuration, name is mandatory for ee configuration\n"
    "    ex: request lcm SetRequestedState euid=OPS_HOSTEE_spMaster_2.2 state=Active\n"
    "        request lcm SetRequestedState euid=OPS_HOSTEE_spMaster_2.2 state=Idle\n"
    "        request lcm SetRequestedState name=ExampleEE3 state=Active\n"
    "        request lcm SetRequestedState name=ExampleEE3 state=Idle\n"
    "  request lcm RestoreDefault\n"
    "  request openplatStats GetAllStatsFromRepoDevice url=url user=username passwd=password\n"
    "    where url is mandatory, user, and passwd are optional.\n"
    "    ex: request openplatStats GetAllStatsFromRepoDevice url=http://192.168.1.102\n"
    "  request openplatStats GetOperationLogFromDevice  type=ee|du|eu\n"
    "    where type is optional.\n"
    "    ex: request openplatStats GetOperationLogFromDevice type=eu\n"
    "\n");
}

void openplat_disconnect(void* context, void* param)
{
   BAS_LOG_MSG(("Disconnect callback indicates %s service is disconnected\n",
      OPENPLAT_TELEMETRY_NAME));
   return;
}

void openplat_connect(void* context, void* param)
{
   is_euCrash_event_enabled = BAS_Events_GetEnabled(gClient,
                                                    OPENPLAT_EU_CRASH_EVENT);
   is_euStopped_event_enabled = BAS_Events_GetEnabled(gClient,
                                                     OPENPLAT_EU_STOPPED_EVENT);
   is_duExceed_event_enabled = BAS_Events_GetEnabled(gClient,
                                                     OPENPLAT_DUEXCEED_EVENT);
   BAS_LOG_MSG(("Connect callback indicates openplat is connected to the basd server\n"));
   return;
}

void openplat_configChanged(void* context, void* param)
{
   is_euCrash_event_enabled = BAS_Events_GetEnabled(gClient,
                                                    OPENPLAT_EU_CRASH_EVENT);
   is_euStopped_event_enabled = BAS_Events_GetEnabled(gClient,
                                                     OPENPLAT_EU_STOPPED_EVENT);
   is_duExceed_event_enabled = BAS_Events_GetEnabled(gClient,
                                                     OPENPLAT_DUEXCEED_EVENT);
   BAS_LOG_MSG(("Openplat config changed callback entry\n"));
   return;
}

void opsClient_stop(void)
{
    BAS_Client_Stop(gClient);
    BAS_Client_Destroy(gClient);
}

int main(int argc, char** argv)
{
    int curarg = 1;
    int debug = Bas_DebugError;
    struct sigaction sigIntHandler;
    BAS_ClientOptions options;

    // SigHandler Init
    sigIntHandler.sa_handler = openplat_sigHandler;
    sigemptyset(&sigIntHandler.sa_mask);
    sigIntHandler.sa_flags = 0;

    sigaction(SIGINT, &sigIntHandler, NULL);
    sigaction(SIGQUIT, &sigIntHandler, NULL);
    sigaction(SIGTERM, &sigIntHandler, NULL);
    sigaction(SIGILL, &sigIntHandler, NULL);
    sigaction(SIGABRT, &sigIntHandler, NULL);
    sigaction(SIGFPE, &sigIntHandler, NULL);
    sigaction(SIGSEGV, &sigIntHandler, NULL);
    sigaction(SIGPIPE, &sigIntHandler, NULL);        
    sigaction(SIGBUS, &sigIntHandler, NULL);
    sigaction(SIGXCPU, &sigIntHandler, NULL);
    sigaction(SIGXFSZ, &sigIntHandler, NULL);
    
    // Args Parse
    while (argc > curarg)
    {
        if (!strcmp(argv[curarg], "--help") || !strcmp(argv[curarg], "-h"))
        {
            openplat_printUsage();
            return 0;
        }
        else if ((!strcmp(argv[curarg], "--debug") || !strcmp(argv[curarg], "-d"))
                && argc > curarg+1)
        {
            debug = atoi(argv[++curarg]);            
        }
        curarg++;
    }

    // Set BAS log level
    BAS_Log_SetLevel(debug);

    // Init, create, and start client
    BAS_Client_GetDefaultOptions(&options);
    gClient = BAS_Client_Create(&options);
    BAS_Client_AddConnectCallback(gClient,openplat_connect,NULL);
    BAS_Client_AddDisconnectCallback(gClient,openplat_disconnect,NULL);
    BAS_Client_AddConfigurationChangeCallback(gClient,openplat_configChanged,NULL);

    // Register datasets that is supported by openplat
    gDataService = BAS_TelemetryService_Create();
    BAS_TelemetryService_AddDataset(gDataService, OPENPLAT_TELEMETRY_NAME, openplat_handler);

    // Create lcm service that is supported by openplat
    gCmdService = BAS_Service_Create(OPENPLAT_SERVICE_LCM);
    BAS_Service_AddMethod(gCmdService,
                          OPENPLAT_SERVICE_LCM_INSTALL,
                          cmdService_install,NULL);
    BAS_Service_AddMethod(gCmdService,
                          OPENPLAT_SERVICE_LCM_UNINSTALL,
                          cmdService_uninstall,NULL);
    BAS_Service_AddMethod(gCmdService,
                          OPENPLAT_SERVICE_LCM_UPDATE,
                          cmdService_update,NULL);
    BAS_Service_AddMethod(gCmdService,
                          OPENPLAT_SERVICE_LCM_SET_REQUESTED_STATE,
                          cmdService_setRequestedState,NULL);
    BAS_Service_AddMethod(gCmdService,
                          OPENPLAT_SERVICE_LCM_RESTOREDEFAULT,
                          cmdService_restoreDefault,NULL);

    // Create stats service that is supported by openplat
    gStatsService = BAS_Service_Create(OPENPLAT_SERVICE_STATS);
    BAS_Service_AddMethod(gStatsService,
                          OPENPLAT_SERVICE_STATS_REPO,
                          statsService_getStatsRepo,NULL);
    BAS_Service_AddMethod(gStatsService,
                          OPENPLAT_SERVICE_STATS_DEVICE,
                          statsService_getStatsDevice,NULL);
    BAS_Service_AddMethod(gStatsService,
                          OPENPLAT_SERVICE_STATS_GET_LOG,
                          statsService_getLog,NULL);
    BAS_Client_AddService(gClient, gDataService);      
    BAS_Client_AddService(gClient, gCmdService);
    BAS_Client_AddService(gClient, gStatsService);
    BAS_Client_Start(gClient);


    if (opsClient_sys_init(argc, argv) == BCMRET_SUCCESS)
    {
       /* this main loop receive events from openplat_md, or whoever sends to it */
       opsClient_sys_main();
    }

    opsClient_stop();
}


