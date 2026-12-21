/***********************************************************************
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
 *
 ************************************************************************/

#define _GNU_SOURCE
#include <unistd.h>

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <json.h>

#include "beep_common.h"
#include "lcm.h"

#include "config.h"
#include "targets.h"
#include "protocol.h"
#include "log.h"
#include "client.h"
#include "util.h"
#include "beep_core.h"
#include "beepkg.h"

extern void *msgHandleTask;  /* defined in bbc_main.c */

#define MDMVS_ACTIVE         "Active"

/*Command parameter: key of JSON message*/
#define KEY_TEST_ITEM         "item"
#define KEY_START             "start"
#define KEY_DURATION          "duration"
#define KEY_CUREE             "beepEE"
#define KEY_OOM               "oom"

#define DEMO_INVALID          0
#define DEMO_FLASH            1
#define DEMO_CPU              2
#define DEMO_MEM              3
#define DEMO_PROGRAM          4

#define EU_MASTER             0
#define EU_ROBOT              1
#define EU_SPROBOT            2

#define HARDLIMIT_FLASH       (0)
#define HARDLIMIT_MEM         (4000)

#define MARGIN_MAXFLAH        (10)        /*10KB*/
#define MARGIN_MAXMEM         (2000)      /*4MB*/

#define GRANULARITY_FLASH     (7)         /*5KB*/
#define GRANULARITY_MEM       (3000)      /*1MB*/
#define GRANULARITY_CPU       (0)         /*one shot*/

/*Get current status of this tab
*  params: test item as JSON, for example {KEY_TEST_ITEM: DEMO_FLASH}  means flash demo
*  return: {"program": EU_STARTED, "suprogram": STOPPED, "flash0": 300, "flash1": 500} 
*     - unit of flash usage: KB; flash0: means flash usage of program; flash1: means flash usage of 
*         super user program
*     - "cpu0" and "cpu1". unit: %, 2 means 2%
*     - "mem0" and "mem1": unit: KB
*/
#define CMD_DEMO_GET          (0)

/*Start demo respectively:
*  First check if program is started or not, if no, start the program
*  param: duration: demo duration, say, 10 seconds. {KEY_START: 1, KEY_DURATION: 10}
*     KEY_START: 
*       0: stop this test; 
*       1: start this test. if program is not started, start these two programs first
*     KEY_DURATION:
*       unit of value: seconds
*  return: 
*     if failed to start program, return error message; if programs started, start test item. then 
*     return bit filed of test result: {"started": 3}
*/
#define CMD_DEMO_START_FDEMO  (CMD_DEMO_GET + 1)
#define CMD_DEMO_START_CDEMO  (CMD_DEMO_GET + 2)
#define CMD_DEMO_START_MDEMO  (CMD_DEMO_GET + 3)
/*Get core dump when program crashes*/
#define CMD_DEMO_GET_DUMP     (CMD_DEMO_GET + 4)
/*Check if package spTestSuite is installed or not;
*  if not, give error message; if yes, start these 3 EUs: master, spRobot, superRobot
*/
#define CMD_DEMO_PREREQ_CHK   (CMD_DEMO_GET + 5)
#define CMD_DEMO_STATUS_GET   (CMD_DEMO_GET + 6)

/*Start execution units again, especially EU crashes after memory demo. this command 
* just starts EUs and does not do prerequisite check
*/
#define CMD_DEMO_START_EUS    (CMD_DEMO_GET + 7)

#define SERVICE_NAME_MASTER   "com.broadcom.spMaster"
#define SERVICE_NAME_ROBOT    "com.broadcom.spRobot"
#define SERVICE_NAME_SPROBOT  "com.broadcom.spSuperRobot"
#define SERVICE_PATH          "/com/broadcom/spMaster"
#define SERVICE_INTERFACE     "com.broadcom.spMaster"
#define METHOD_CPU_DEMO       "StartCpuDemo"
#define METHOD_MEM_DEMO       "StealMemory"
#define METHOD_FLASH_DEMO     "StealFlashV2"
#define METHOD_RESET          "FreeResources"
#define METHOD_GET_FLASH      "GetStealFlashResult"
#define METHOD_GET_MEM        "GetStealMemoryResult"
#define METHOD_GET_CPU        "GetCpuDemoResult"

#define TIMEOUT_EUSTART    (1000000)  /*1000ms*/
#define MAX_WAIT           (15)

DemoContext demoCnxt; /* use in beep_demo.c, beep_core.c, openplat_core.c */

static CmsMsgHeader *build_msg
   (CmsModSwMsgType type, unsigned int granulity)
{
   CmsMsgHeader *msg = NULL;

   msg = (CmsMsgHeader *)cmsMem_alloc(sizeof(CmsMsgHeader), ALLOC_ZEROIZE);
   if (msg == NULL)
   {
      cmsLog_error("failed to allocate %d bytes for msg 0x%x",
                   sizeof(CmsMsgHeader), type);
      return msg;
   }

   msg->type = type;
   msg->src = MAKE_SPECIFIC_EID(gettid(), EID_BBCD);
   msg->dst = EID_LCMMASTER;
   msg->flags_request = 1;
   if (granulity > 0)
      msg->wordData = granulity;

   return msg;
}

/*Check if EE installed or not
*  Param:
*     status(OUTPUT): carried returned status, DU_INSTALLED or DU_UNINSTLD
*  return: result code: 
*/
unsigned int isEEInstalled(unsigned int eeIdx, unsigned int *status)
{
   unsigned int i = 0;
   CmsRet ret = CMSRET_SUCCESS;
   CmsMsgHeader *msg_send = NULL;
   CmsMsgHeader *msg_receive = NULL;
   lcm_ee_entry_t *entry = NULL;
   LcmGetTblFromDbResponse *msgBody = NULL;

   if ((NULL == status) ||(eeIdx > EE_MAX))
      return RESULT_EPRAM;

   *status = DU_UNINSTLD;

   msg_send = build_msg_get_tbl(LCM_TBL_NAME_EE);
   if (msg_send == NULL)
   {
      return RESULT_EINTERNAL;
   }

   ret = cmsMsg_sendAndGetReplyBufWithTimeout
      (msgHandleTask, msg_send, &msg_receive, TIMEOUT_MSG);

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg_send);

   if (ret != CMSRET_SUCCESS || msg_receive == NULL)
   {
      bbcLog_error("Request message 0x%x was failed, ret=%d",
                   CMS_MSG_LCM_GET_TBL_FROM_DB_REQUEST, ret);
      return RESULT_EINTERNAL;
   }

   msgBody = (LcmGetTblFromDbResponse *) (msg_receive+1);

   if (msgBody->numberOfEEentries == 0)
   {
      return ret;
   }

   entry = (lcm_ee_entry_t *)(msgBody+1);

   for (;
        entry != NULL && i < msgBody->numberOfEEentries;
        i++, entry++)
   {
      if (strcmp(eeName[eeIdx], entry->name) == 0)
      {
         *status = DU_INSTALLED;
         break;
      }
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg_receive);

   bbcLog_debug(" %s is %s\n", eeName[eeIdx], (DU_INSTALLED == *status)? "installed" : "uninstalled");

   return ret;
}

/*Check if EE is active or not
*  Param:
*     status(OUTPUT): carried returned status, PRGM_ACTIVE or PRGM_INACTIVE
*  return: result code
*/
unsigned int isEEActive(unsigned int eeIdx, unsigned int *status)
{
   unsigned int i = 0;
   CmsRet ret = CMSRET_SUCCESS;
   CmsMsgHeader *msg_send = NULL;
   CmsMsgHeader *msg_receive = NULL;
   lcm_ee_entry_t *entry = NULL;
   LcmGetTblFromDbResponse *msgBody = NULL;

   if ((NULL == status) ||(eeIdx > EE_MAX))
      return RESULT_EPRAM;

   *status = EE_INACTIVE;

   msg_send = build_msg_get_tbl(LCM_TBL_NAME_EE);
   if (msg_send == NULL)
   {
      return RESULT_EINTERNAL;
   }

   ret = cmsMsg_sendAndGetReplyBufWithTimeout
      (msgHandleTask, msg_send, &msg_receive, TIMEOUT_MSG);

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg_send);

   if (ret != CMSRET_SUCCESS || msg_receive == NULL)
   {
      bbcLog_error("Request message 0x%x was failed, ret=%d",
                   CMS_MSG_LCM_GET_TBL_FROM_DB_REQUEST, ret);
      return RESULT_EINTERNAL;
   }

   msgBody = (LcmGetTblFromDbResponse *) (msg_receive+1);

   if (msgBody->numberOfEEentries == 0)
   {
      return ret;
   }

   entry = (lcm_ee_entry_t *)(msgBody+1);

   for (;
        entry != NULL && i < msgBody->numberOfEEentries;
        i++, entry++)
   {
      if (strcmp(eeName[eeIdx], entry->name) == 0)
      {
         if (strcmp(entry->status, MDMVS_ACTIVE) == 0)
            *status = EE_ACTIVE;
         break;
      }
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg_receive);

   bbcLog_debug(" %s is %s\n", eeName[eeIdx], (EE_ACTIVE == *status)? "active" : "inactive");

   return ret;
}

/*Check if a package is installed or not
*  Param:
*     eeIdx(INPUT): index of EE, 0 for EE_HOSTEE
*     pkgName(INPUT): name of  package. only package name as a key to specify the package
*     status(OUTPUT): DU_INSTALLED or DU_UNINSTLD
*  return: result code
*/
unsigned int isPkgInstalled
   (unsigned int eeIdx, const char *pkgName, unsigned int *status)
{
   unsigned int i = 0, j = 0;
   unsigned int eeTableSize = 0;
   char *tableEE = NULL;
   CmsRet ret = CMSRET_SUCCESS;
   CmsMsgHeader *msg_send = NULL;
   CmsMsgHeader *msg_receive = NULL;
   lcm_du_entry_t *entryDU = NULL;
   lcm_ee_entry_t *entryEE = NULL;
   LcmGetTblFromDbResponse *msgBody = NULL;

   if ((NULL == status) || (NULL == pkgName) || (eeIdx > EE_MAX))
      return RESULT_EPRAM;

   *status = DU_UNINSTLD;

   msg_send = build_msg_get_tbl(LCM_TBL_NAME_ALL);
   if (msg_send == NULL)
   {
      return RESULT_EINTERNAL;
   }

   ret = cmsMsg_sendAndGetReplyBufWithTimeout
      (msgHandleTask, msg_send, &msg_receive, TIMEOUT_MSG);

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg_send);

   if (ret != CMSRET_SUCCESS || msg_receive == NULL)
   {
      bbcLog_error("Request message 0x%x was failed, ret=%d",
                   CMS_MSG_LCM_GET_TBL_FROM_DB_REQUEST, ret);
      return RESULT_EINTERNAL;
   }

   msgBody = (LcmGetTblFromDbResponse *) (msg_receive+1);

   if (msgBody->numberOfDUentries == 0)
   {
      return ret;
   }

   /* skip over the EE table to the DU table */
   eeTableSize = sizeof(lcm_ee_entry_t) * msgBody->numberOfEEentries;
   tableEE = (char *)(msgBody+1);
   entryEE = (lcm_ee_entry_t *) tableEE;
   entryDU = (lcm_du_entry_t *) (tableEE + eeTableSize);

   for (;
        entryDU != NULL && i < msgBody->numberOfDUentries;
        i++, entryDU++)
   {
      if (strcmp(pkgName, entryDU->name) == 0)
      {
         for (;
              entryEE != NULL && j < msgBody->numberOfEEentries;
              j++, entryEE++)
         {
            if (strcmp(entryEE->name, eeName[eeIdx]) == 0 &&
                entryEE->rowIdx == entryDU->execEnvRef &&
                entryEE->enable != FALSE)
            {
               *status = DU_INSTALLED;
               break;
            }                
         }
         break;
      }
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg_receive);
   
   bbcLog_debug(" %s is %s\n", pkgName, (DU_INSTALLED == *status)? "installed" : "uninstalled");

   return ret;
}

static bool _isEEInstalled(unsigned int eeIdx)
{
   bool ret = FALSE;
   unsigned int status;

   if((RESULT_OK == isEEInstalled(eeIdx, &status)) && (DU_INSTALLED == status))
      ret = TRUE;

   return ret;
}

static bool _isEEActive(unsigned int eeIdx)
{
   bool ret = FALSE;
   unsigned int status;

   if((RESULT_OK == isEEActive(eeIdx, &status)) && (EE_ACTIVE == status))
      ret = TRUE;

   return ret;
}

static void context_reset(void)
{
   demoCnxt.current_cycle = 0;
   demoCnxt.current_demo = DEMO_INVALID;
   demoCnxt.duration = 0;
   demoCnxt.granularity = 0;
   demoCnxt.get_result = NULL;
   demoCnxt.do_demo =  NULL;
   demoCnxt.demo_method = NULL;
   demoCnxt.val = 0;
   demoCnxt.spval = 0;
}

/*it is necessary to free allocated memory, occupied flash in previous demo*/
static unsigned int demo_reset(void)
{
   unsigned int ret = RESULT_EINTERNAL;
   CmsMsgHeader *msg_send = NULL;
   CmsModSwMsgType type = CMS_MSG_LCM_TEST_METHOD_FREERESOURCE;
   CmsRet cms_ret = CMSRET_SUCCESS;

   msg_send = build_msg(type, 0);
   if (msg_send == NULL)
      return ret;
 
   cms_ret = cmsMsg_send(msgHandleTask, msg_send);
   CMSMEM_FREE_BUF_AND_NULL_PTR(msg_send);

   if (cms_ret == CMSRET_SUCCESS)
   {
      ret = RESULT_OK;
   }
   else
   {
      bbcLog_error("Request to send message 0x%x was denied, ret=%d",
            type, cms_ret);
   }

   return ret;
}

/*check if spTestSuite package has been installed or not
*  return DU_INSTALLED or DU_UNINSTLD
*/
static unsigned int get_package_status(unsigned int eeIdx, unsigned int *status)
{
   *status = DU_UNINSTLD;
   return isPkgInstalled(eeIdx, NAME_PACKAGE, status);
}

/*Check if demo program(EU) started or not)
*  Param:
*     @program(INPUT): EU ID
*  return EU_STARTED or EU_STOPPED
*/
static unsigned int get_program_status(unsigned int program)
{
   char cmd[BUFLEN_256];
   char *euName = NULL;

   if(EU_MASTER == program)
   {
      euName = NAME_MASTER;
   }
   else if(EU_ROBOT == program)
   {
      euName = NAME_ROBOT;
   }
   else
   {
      euName = NAME_SPROBOT;
   }

   snprintf(cmd, BUFLEN_256 -1, "ps | grep %s | grep -v grep | grep -v lxc-start >/dev/null", euName);
   if(0 == system(cmd))
      return EU_STARTED;
   else
      return EU_STOPPED;
}

/*Get EU info
*  return: number of EU info. 
*/
static unsigned int get_eu_info(unsigned int eeIdx)
{
   unsigned int nbr = 0;
   unsigned int i = 0, j = 0;
   unsigned int eeTableSize = 0;
   unsigned int duTableSize = 0;
   char *table = NULL;
   CmsRet ret = CMSRET_SUCCESS;
   CmsMsgHeader *msg_send = NULL;
   CmsMsgHeader *msg_receive = NULL;
   lcm_eu_entry_t *entryEU = NULL;
   lcm_ee_entry_t *entryEE = NULL;
   LcmGetTblFromDbResponse *msgBody = NULL;
   EU *buf = NULL;

   if((NULL == demoCnxt.spMaster) || (NULL == demoCnxt.spRobot) || (NULL == demoCnxt.spSuperRobot)){
      bbcLog_error("Empty buffer to hold EU info\n");
      return 0;
   }

   msg_send = build_msg_get_tbl(LCM_TBL_NAME_ALL);
   if (msg_send == NULL)
   {
      return RESULT_EINTERNAL;
   }

   ret = cmsMsg_sendAndGetReplyBufWithTimeout
      (msgHandleTask, msg_send, &msg_receive, TIMEOUT_MSG);

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg_send);

   if (ret != CMSRET_SUCCESS || msg_receive == NULL)
   {
      bbcLog_error("Request message 0x%x was failed, ret=%d",
                   CMS_MSG_LCM_GET_TBL_FROM_DB_REQUEST, ret);
      return RESULT_EINTERNAL;
   }

   msgBody = (LcmGetTblFromDbResponse *) (msg_receive+1);

   if (msgBody->numberOfDUentries == 0)
   {
      return ret;
   }

   /* skip over the EE table and DU table to the EU table */
   eeTableSize = sizeof(lcm_ee_entry_t) * msgBody->numberOfEEentries;
   duTableSize = sizeof(lcm_du_entry_t) * msgBody->numberOfDUentries;
   table = (char *)(msgBody+1);
   entryEE = (lcm_ee_entry_t *) table;
   entryEU = (lcm_eu_entry_t *) (table + eeTableSize + duTableSize);

   for (;
        entryEU != NULL && i < msgBody->numberOfEUentries;
        i++, entryEU++)
   {
      buf = NULL;

      if (strcmp(entryEU->name, NAME_MASTER) == 0)
      {
         for (j = 0, entryEE = (lcm_ee_entry_t *) table;
              entryEE != NULL && j < msgBody->numberOfEEentries;
              j++, entryEE++)
         {
            if (strcmp(entryEE->name, eeName[eeIdx]) == 0 &&
                entryEE->rowIdx == entryEU->execEnvRef &&
                entryEE->enable != FALSE)
            {
               buf = demoCnxt.spMaster;
               buf->maxCPU = 5;
               nbr++;
            }                
         }
      }
      else if (strcmp(entryEU->name, NAME_ROBOT) == 0)
      {
         for (j = 0, entryEE = (lcm_ee_entry_t *) table;
              entryEE != NULL && j < msgBody->numberOfEEentries;
              j++, entryEE++)
         {
            if (strcmp(entryEE->name, eeName[eeIdx]) == 0 &&
                entryEE->rowIdx == entryEU->execEnvRef &&
                entryEE->enable != FALSE)
            {
               buf = demoCnxt.spRobot;
               buf->maxCPU = 10;
               nbr++;
            }                
         }
      }
      else if (strcmp(entryEU->name, NAME_SPROBOT) == 0)
      {
         for (j = 0, entryEE = (lcm_ee_entry_t *) table;
              entryEE != NULL && j < msgBody->numberOfEEentries;
              j++, entryEE++)
         {
            if (strcmp(entryEE->name, eeName[eeIdx]) == 0 &&
                entryEE->rowIdx == entryEU->execEnvRef &&
                entryEE->enable != FALSE)
            {
               buf = demoCnxt.spSuperRobot;
               buf->maxCPU = 20;
               nbr++;
            }                
         }
      }

      if (buf != NULL)
      {
         strncpy(buf->name, entryEU->name, BUFLEN_32 - 1);
         strncpy(buf->version, entryEU->version, BUFLEN_32 - 1);
         strncpy(buf->euid, entryEU->euid, BUFLEN_64 - 1);
         strncpy(buf->status, entryEU->status, BUFLEN_32 - 1);
         strncpy(buf->description, entryEU->description, BUFLEN_256 - 1);
         buf->maxFlash = entryEU->maxFlashSize;
         buf->maxMem = entryEU->maxMemory;
      }
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg_receive);

   return nbr;
}

/*start demo program. 
*  Param:
*     @item(INPUT): EU ID
*  return: RESULT_OK: program started; others: Failed to start program
*/
static unsigned int start_program(unsigned int eeIdx, unsigned int item)
{
   unsigned int ret = RESULT_OK;
   EU * eu_info = NULL;
   
   if(EU_MASTER == item)
      eu_info = demoCnxt.spMaster;
   else if(EU_ROBOT == item)
      eu_info = demoCnxt.spRobot;
   else if(EU_SPROBOT == item)
      eu_info = demoCnxt.spSuperRobot;

   if(NULL == eu_info)
   {
      bbcLog_error("No such program to start(%d)\n", item);
      return RESULT_EINTERNAL;
   }
   
   if(EU_STARTED == get_program_status(item))
      return RESULT_OK;

   bbcLog_verbose("Start program %s\n", eu_info->name);
   ret = euStateChange(eeIdx, eu_info->euid, eu_info->name, eu_info->version, START);

   return ret;
}

/*Start demo item
*  param: 
*     duration(INPUT): how long the demo runs
*  return: bit map of start
*     1: started; 0: failed to start
*/
static unsigned int start_demo(unsigned int granulity)
{
   unsigned int started = 0;
   CmsMsgHeader *msg = NULL;
   CmsModSwMsgType type = 0;
   CmsRet ret = CMSRET_SUCCESS;

   if (strcmp(demoCnxt.demo_method, METHOD_CPU_DEMO) == 0)
   {
      type = CMS_MSG_LCM_TEST_METHOD_STARTCPUDEMO;
      msg = build_msg(type, granulity);
   }
   else if (strcmp(demoCnxt.demo_method, METHOD_MEM_DEMO) == 0)
   {
      type = CMS_MSG_LCM_TEST_METHOD_MEMORY;
      msg = build_msg(type, granulity);
   }
   else if (strcmp(demoCnxt.demo_method, METHOD_FLASH_DEMO) == 0)
   {
      type = CMS_MSG_LCM_TEST_METHOD_FLASH2;
      msg = build_msg(type, granulity);
   }

   if (msg == NULL)
   {
      bbcLog_error("Failed to allocate mesage 0x%x to start demo\n", type);
      return started;
   }
 
   ret = cmsMsg_send(msgHandleTask, msg);
   CMSMEM_FREE_BUF_AND_NULL_PTR(msg);

   if (ret != CMSRET_SUCCESS)
   {
      bbcLog_error("Failed to send message 0x%x to start demo, ret = %d\n",
                   type, ret);
   }
   else
   {
      started = 1;
   }

   return started;
}

/*Get current value of flash usage
*  return: 
*     0: no invalid value returned
*     1: *val carries flash usage of program
*     2: *suval carries flash usage of super user program
*     3: both carry valid flash usage
*/
static unsigned int get_flash(unsigned long *val, unsigned long *suval)
{
   unsigned int valid_map = BIT_PROGRAM | BIT_SUPROGRAM;
   BcmRet ret = BCMRET_SUCCESS;
   unsigned int i = 0, j = 0;
   unsigned int eeTableSize = 0;
   unsigned int duTableSize = 0;
   char *table = NULL;
   CmsRet cmsRet = CMSRET_SUCCESS;
   CmsMsgHeader *msg_send = NULL;
   CmsMsgHeader *msg_receive = NULL;
   lcm_ee_entry_t *entryEE = NULL;
   lcm_eu_entry_t *entryEU = NULL;
   LcmGetTblFromDbResponse *msgBody = NULL;

   if (demoCnxt.curEE > EE_MAX)
      return BCMRET_INVALID_ARGUMENTS;

   msg_send = build_msg_get_tbl(LCM_TBL_NAME_ALL);
   if (msg_send == NULL)
   {
      return BCMRET_RESOURCE_EXCEEDED;
   }

   cmsRet = cmsMsg_sendAndGetReplyBufWithTimeout
      (msgHandleTask, msg_send, &msg_receive, TIMEOUT_MSG);

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg_send);

   if (cmsRet != CMSRET_SUCCESS || msg_receive == NULL)
   {
      bbcLog_error("Request message 0x%x was failed, ret=%d",
                   CMS_MSG_LCM_GET_TBL_FROM_DB_REQUEST, ret);
      return BCMRET_INTERNAL_ERROR;
   }

   msgBody = (LcmGetTblFromDbResponse *) (msg_receive+1);

   if (msgBody->numberOfEUentries == 0)
   {
      return BCMRET_OBJECT_NOT_FOUND;
   }

   *val = *suval = 0;

   /* skip over the EE table and DU table to the EU table */
   eeTableSize = sizeof(lcm_ee_entry_t) * msgBody->numberOfEEentries;
   duTableSize = sizeof(lcm_du_entry_t) * msgBody->numberOfDUentries;
   table = (char *)(msgBody+1);
   entryEE = (lcm_ee_entry_t *) table;
   entryEU = (lcm_eu_entry_t *) (table + eeTableSize + duTableSize);

   for (i = 0, entryEU = (lcm_eu_entry_t *) (table + eeTableSize + duTableSize);
        entryEU != NULL && i < msgBody->numberOfEUentries;
        i++, entryEU++)
   {
      if (strcmp(entryEU->name, NAME_ROBOT) == 0)
      {
         for (j = 0, entryEE = (lcm_ee_entry_t *) table;
              entryEE != NULL && j < msgBody->numberOfEEentries;
              j++, entryEE++)
         {
            if (strcmp(entryEE->name, eeName[demoCnxt.curEE]) == 0 &&
                entryEE->rowIdx == entryEU->execEnvRef &&
                entryEE->enable != FALSE)
            {
               if (entryEU->availableDiskSpace > 0)
                  *val = (unsigned long)entryEU->availableDiskSpace;
               break;   /* entryEE loop */
            }
         }
      }
      else if (strcmp(entryEU->name, NAME_SPROBOT) == 0)
      {
         for (j = 0, entryEE = (lcm_ee_entry_t *) table;
              entryEE != NULL && j < msgBody->numberOfEEentries;
              j++, entryEE++)
         {
            if (strcmp(entryEE->name, eeName[demoCnxt.curEE]) == 0 &&
                entryEE->rowIdx == entryEU->execEnvRef &&
                entryEE->enable != FALSE)
            {
               if (entryEU->availableDiskSpace > 0)
                  *suval = (unsigned long)entryEU->availableDiskSpace;
               break;   /* entryEE loop */
            }
         }
      }
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg_receive);

   /*No matter the EU is running or not, the value of consumed flash is valid*/
   return valid_map;
}

static unsigned int get_cpu(unsigned long *val, unsigned long *suval)
{
   unsigned int valid_map = 0;
   CmsMsgHeader *msg_send = NULL;
   CmsMsgHeader *msg_receive = NULL;
   CmsModSwMsgType type = CMS_MSG_LCM_TEST_METHOD_GETCPUDEMO;
   CmsRet ret = CMSRET_SUCCESS;

   if((NULL == val) ||(NULL == suval))
      return valid_map;

   *val = *suval = 0;

   msg_send = build_msg(type, 0);
   if (msg_send == NULL)
      return valid_map;
 
   ret = cmsMsg_sendAndGetReplyBufWithTimeout
      (msgHandleTask, msg_send, &msg_receive, TIMEOUT_MSG);
   CMSMEM_FREE_BUF_AND_NULL_PTR(msg_send);

   if (ret != CMSRET_SUCCESS)
   {
      bbcLog_error("cmsMsg_sendAndGetReplyBufWithTimeout message 0x%x was failed, ret=%d",
                   type, ret);
      return valid_map;
   }

   type = msg_receive->type;
   if (type == CMS_MSG_LCM_TEST_METHOD_GETCPUDEMO)
   {
      unsigned long long *cnt = (unsigned long long *)(msg_receive+1);
      valid_map |= BIT_PROGRAM;
      *val = *cnt;

      if (*(cnt+1) > 0)
      {
         valid_map |= BIT_SUPROGRAM;
         *suval = *(cnt+1);
      }
   }
   else
   {  /*Even the CPU demo is not started, it is reasonable to return value 0*/
      valid_map = BIT_PROGRAM | BIT_SUPROGRAM;
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg_receive);

   return valid_map;
}

static BcmRet get_eu_stats(unsigned int eeIdx, DemoEuStats *eu_stats, int num_eus)
{
   BcmRet ret = BCMRET_SUCCESS;
   unsigned int i = 0, j = 0, k = 0;
   unsigned int eeTableSize = 0;
   unsigned int duTableSize = 0;
   char *table = NULL;
   CmsRet cmsRet = CMSRET_SUCCESS;
   CmsMsgHeader *msg_send = NULL;
   CmsMsgHeader *msg_receive = NULL;
   lcm_ee_entry_t *entryEE = NULL;
   lcm_eu_entry_t *entryEU = NULL;
   LcmGetTblFromDbResponse *msgBody = NULL;

   if (num_eus <= 0)
      return BCMRET_INVALID_ARGUMENTS;

   for (i = 0; i < num_eus; i++)
   {
      eu_stats[i].diskSpaceInUse = -1;
      eu_stats[i].memoryInUse = -1;
   }

   if (eeIdx > EE_MAX)
      return BCMRET_INVALID_ARGUMENTS;

   msg_send = build_msg_get_tbl(LCM_TBL_NAME_ALL);
   if (msg_send == NULL)
   {
      return BCMRET_RESOURCE_EXCEEDED;
   }

   cmsRet = cmsMsg_sendAndGetReplyBufWithTimeout
      (msgHandleTask, msg_send, &msg_receive, TIMEOUT_MSG);

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg_send);

   if (cmsRet != CMSRET_SUCCESS || msg_receive == NULL)
   {
      bbcLog_error("Request message 0x%x was failed, ret=%d",
                   CMS_MSG_LCM_GET_TBL_FROM_DB_REQUEST, ret);
      return BCMRET_INTERNAL_ERROR;
   }

   msgBody = (LcmGetTblFromDbResponse *) (msg_receive+1);

   if (msgBody->numberOfEUentries == 0)
   {
      return BCMRET_OBJECT_NOT_FOUND;
   }

   /* skip over the EE table and DU table to the EU table */
   eeTableSize = sizeof(lcm_ee_entry_t) * msgBody->numberOfEEentries;
   duTableSize = sizeof(lcm_du_entry_t) * msgBody->numberOfDUentries;
   table = (char *)(msgBody+1);
   entryEE = (lcm_ee_entry_t *) table;
   entryEU = (lcm_eu_entry_t *) (table + eeTableSize + duTableSize);

   for (i = 0; i < num_eus; i++)
   {
      for (j = 0, entryEU = (lcm_eu_entry_t *) (table + eeTableSize + duTableSize);
           entryEU != NULL && j < msgBody->numberOfEUentries;
           j++, entryEU++)
      {
         if (strcmp(entryEU->euid, eu_stats[i].euid) == 0)
         {
            for (k = 0, entryEE = (lcm_ee_entry_t *) table;
                 entryEE != NULL && k < msgBody->numberOfEEentries;
                 k++, entryEE++)
            {
               if (strcmp(entryEE->name, eeName[eeIdx]) == 0 &&
                   entryEE->rowIdx == entryEU->execEnvRef &&
                   entryEE->enable != FALSE)
               {
                  eu_stats[i].diskSpaceInUse = entryEU->diskSpaceInUse;
                  eu_stats[i].memoryInUse = entryEU->memoryInUse;
                  break;   /* entryEE loop */
               }
            }

            break;   /* entryEU loop */
         }
      }
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg_receive);

   return ret;
}

/* Get memory consumed by EU (Unit: KiB)
 * if EU is started, return the real value; else return 0
 */
unsigned int get_mem(unsigned long *val, unsigned long *suval)
{
   unsigned int valid = 0;
   if((NULL == val) ||(NULL == suval))
      return valid;

   /*Get memory consumed by EU (Unit: KiB)
   * if EU is started, return the real value; else return 0
   */
   *val = *suval = 0;

   if (EE_HOSTEE == demoCnxt.curEE || EE_EXAMPLE3 == demoCnxt.curEE)
   {
      DemoEuStats eu_stats[2];

      strcpy(eu_stats[0].euid, demoCnxt.spRobot->euid);
      eu_stats[0].diskSpaceInUse = -1;
      eu_stats[0].memoryInUse = -1;

      strcpy(eu_stats[1].euid, demoCnxt.spSuperRobot->euid);
      eu_stats[1].diskSpaceInUse = -1;
      eu_stats[1].memoryInUse = -1;

      get_eu_stats(demoCnxt.curEE, &(eu_stats[0]), 2);

      if (eu_stats[0].memoryInUse > -1)
      {
         *val = (unsigned long)(eu_stats[0].memoryInUse);
         valid |= BIT_PROGRAM;
      }
      if (eu_stats[1].memoryInUse > -1)
      {
         *suval = (unsigned long)(eu_stats[1].memoryInUse);
         valid |= BIT_SUPROGRAM;
      }
   }

   return valid;
}

static char *get_core_dump(char *name, int *res)
{
   char *dump = NULL;
   FILE *fp = NULL;
   char *line = NULL;
   size_t len = 0;
   ssize_t read;
   char *contents = NULL;
   size_t index = 0; 

   *res = RESULT_OK;

   contents = calloc(1, BUFLEN_20K);
   if (!contents)
   {
      *res = RESULT_EINTERNAL;
      return NULL;
   }
      
   bool bStart = FALSE;        

   if (( fp = popen("dmesg", "r")) != NULL)
   {
      while((read = getline(&line, &len, fp)) != -1)
      {
         if(NULL != strstr(line, name))
         {
            *res = RESULT_OK;
            bStart = TRUE;
         }
         if(bStart)
         {
            snprintf(contents + index, BUFLEN_20K - 1 -index, "%s", line);
            index += strlen(line);
            if(index >=BUFLEN_20K)
               break;
         }
      }
      pclose(fp);
   }   

   if(line) 
      free(line);
         
   if(RESULT_OK == *res)
   {
      char key[BUFLEN_64];
      sprintf(key,"%s invoked oom-killer", name);
      char *newpoint = strstr(contents, key);
      if(NULL != newpoint)
         dump = strdup(newpoint);
   }

   free((void *)contents);
   
   return dump;
}

/*Get values of demo
*  considering performance, get demo value of last time and trigger demo of next cycle
*/
static char * handle_demo_get(int *res, char *payload)
{
   json_object *jsonObj = NULL;
   json_object * itemObj = NULL;
   unsigned int programStarted = 0;
   unsigned int suprogramStarted = 0;   
   unsigned int item      = 0;
   unsigned long value1 = 0;
   unsigned long value2 = 0;
   unsigned int validMap = 0;

   char tmpBuf[BUFLEN_256];  /*256*/

   unsigned int index = 0;

   jsonObj = json_tokener_parse(payload);
   if(!jsonObj)
   {
      *res = RESULT_EPKT;
      return NULL;
   }

   if(!json_object_object_get_ex(jsonObj, KEY_TEST_ITEM, &itemObj))
   {
      *res = RESULT_EPKT;
      json_object_put(jsonObj);
      return NULL;
   }
   else
   {
      item = json_object_get_int(itemObj);
   }

   bbcLog_verbose("-->cycle %d\n", demoCnxt.current_cycle);

   /*The bbc client uses these values to check if program crashes or not*/
   programStarted      = get_program_status(EU_ROBOT);      
   suprogramStarted = get_program_status(EU_SPROBOT);

   snprintf(tmpBuf, BUFLEN_256 -1-index, "{");
   index =strlen(tmpBuf);

   if(demoCnxt.get_result != NULL)
      validMap = demoCnxt.get_result(&value1, &value2);

   bbcLog_verbose("value valid: %d[%lu, %lu]\n", validMap, value1, value2);
   
   if(DEMO_FLASH == item)
   {
      /*For flash demo, returned value: 0: successfully; 1: failed*/
      if(validMap & BIT_PROGRAM)
      {
         snprintf(tmpBuf + index, BUFLEN_256 -1-index, "\"flash0\": %lu", value1);
         index =strlen(tmpBuf);
      } 
      if(validMap & BIT_SUPROGRAM)
      {
         snprintf(tmpBuf + index, BUFLEN_256 -1-index, ",\"flash1\": %lu", value2);
         index =strlen(tmpBuf);
      }
   }
   else if(DEMO_CPU == item)
   {
      bool hasFirstValue = FALSE;
      if(validMap & BIT_PROGRAM)
      {
         snprintf(tmpBuf + index, BUFLEN_256 -1-index, "\"cpu0\": %lu", value1);
         index =strlen(tmpBuf);
         hasFirstValue =  TRUE;
      }

      if(validMap & BIT_SUPROGRAM)
      {
         snprintf(tmpBuf + index, BUFLEN_256 -1-index, hasFirstValue? ",\"cpu1\": %lu" : "\"cpu1\": %lu", value2);
         index =strlen(tmpBuf);
      }
   }
   else if(DEMO_MEM == item)
   {
      if(0 == (validMap & BIT_PROGRAM))
         programStarted =  0;
      snprintf(tmpBuf + index, BUFLEN_256 -1-index, "\"mem0\": %lu", value1);
      index =strlen(tmpBuf);

      if(0 == (validMap & BIT_SUPROGRAM))
         suprogramStarted = 0;
      snprintf(tmpBuf + index, BUFLEN_256 -1-index, ",\"mem1\": %lu", value2);
      index =strlen(tmpBuf);    
   }
   snprintf(tmpBuf + index, BUFLEN_256 -1-index, ",\"program\": %d, \"suprogram\": %d}", programStarted, suprogramStarted);
   
   bbcLog_verbose("  JSON string returned:%s.\n",tmpBuf);

   demoCnxt.current_cycle++;     

   /*trigger again*/
   if(NULL != demoCnxt.do_demo)
      demoCnxt.do_demo(demoCnxt.granularity);
   json_object_put(jsonObj);
   
   return strdup(tmpBuf);
}

/*start demo. It is NOT required that two EU are both running. 
*  Param: 
*    res(OUTPUT): result of demo start
*    payload(INPUT): JSON string of parameter: duration (seconds)
*    command: specify which demo to start
*  return: return error message if failed to start
*/
static char * handle_demo_start(int *res, char *payload, int command)
{
   unsigned int started = 0;
   unsigned int duration = 0;
   json_object* jsonObj = NULL;
   json_object * durationObj = NULL;
   char tmpBuf[BUFLEN_256];
   char *retBuf = NULL;
   unsigned long val = 0, spval = 0;
   unsigned int index = 0;

   if(!demoCnxt.bPreChkPassed)
   {
      *res = RESULT_EINTERNAL;
      return strdup("Please run Prerequisite check at lease once");
   }

   jsonObj = json_tokener_parse(payload);
   if(NULL == jsonObj)
   {
      bbcLog_error("  Invalid content of JSON command\n");
      *res = RESULT_EPKT;
      return NULL;
   }

   if(!json_object_object_get_ex(jsonObj, KEY_DURATION, &durationObj))
   {
      *res = RESULT_EPKT;
      json_object_put(jsonObj);
      return NULL;
   }

   duration = json_object_get_int(durationObj);
   bbcLog_verbose("Start demo on EE %s: duration=%d.\n", eeName[demoCnxt.curEE], duration);

   context_reset();

   demoCnxt.duration = duration;

   demoCnxt.do_demo = start_demo;
   if(CMD_DEMO_START_FDEMO == command)
   {
      demoCnxt.current_demo = DEMO_FLASH;
      demoCnxt.get_result = get_flash;
      demoCnxt.granularity = GRANULARITY_FLASH;
      demoCnxt.demo_method = METHOD_FLASH_DEMO;
      demoCnxt.val = demoCnxt.spval= 4;
   }
   else if(CMD_DEMO_START_CDEMO == command)
   {
      demoCnxt.current_demo = DEMO_CPU;
      demoCnxt.get_result = get_cpu;
      demoCnxt.granularity = demoCnxt.duration;
      demoCnxt.demo_method = METHOD_CPU_DEMO;
   }
   else if(CMD_DEMO_START_MDEMO == command)
   {
      demoCnxt.current_demo = DEMO_MEM;
      demoCnxt.get_result = get_mem;
      demoCnxt.granularity = GRANULARITY_MEM;
      demoCnxt.demo_method = METHOD_MEM_DEMO;
   }

   bbcLog_debug("Duration of demo=%d seconds. granularity=%d\n", duration, demoCnxt.granularity);

   /*Get result as initial values. for CPU demo, just return 0*/
   if(DEMO_CPU != demoCnxt.current_demo)
      demoCnxt.get_result(&val, &spval);
   
   if(demoCnxt.do_demo != NULL)
   {
      started = demoCnxt.do_demo(demoCnxt.granularity);
      if(CMD_DEMO_START_CDEMO == command)  /*For CPU demo, just trigger it once*/
         demoCnxt.do_demo = NULL;
   }
      
   snprintf(tmpBuf, BUFLEN_256 -1, "{\"started\": %d", started);
   index = strlen(tmpBuf);
   if(DEMO_FLASH == demoCnxt.current_demo)
   {
      snprintf(tmpBuf + index, BUFLEN_256 -1-index, ",\"flash0\": %lu, \"flash1\":%lu", val, spval);
      demoCnxt.granularity = val/(5-1);  /*make it visiable in the minimum demo cycles*/
      index = strlen(tmpBuf);
   }
   else if(DEMO_MEM == demoCnxt.current_demo)
   {
      snprintf(tmpBuf + index, BUFLEN_256 -1-index, ",\"mem0\": %lu, \"mem1\":%lu", val, spval);
      index = strlen(tmpBuf);
   }
   else if(DEMO_CPU == demoCnxt.current_demo)
   {
      snprintf(tmpBuf + index, BUFLEN_256 -1-index, ",\"cpu0\": %lu, \"cpu1\":%lu", (unsigned long)0, (unsigned long)0);
      index = strlen(tmpBuf);
   }

   snprintf(tmpBuf + index, BUFLEN_256 -1-index, "}");
   demoCnxt.current_cycle++;
   
   retBuf = strdup(tmpBuf);
   json_object_put(jsonObj);
   bbcLog_verbose("Return %s\n", retBuf);
   
   return retBuf;
}

static char * handle_dump_get(char *payload, int *res)
{   
   json_object* jsonObj = NULL;
   json_object * oomObj = NULL;
   unsigned int oom = 0;
   char *name = NULL;

   jsonObj = json_tokener_parse(payload);
   if(NULL == jsonObj)
   {
      bbcLog_error("  Invalid content of JSON command\n");
      *res = RESULT_EPKT;
      return NULL;
   }

   if(!json_object_object_get_ex(jsonObj, KEY_OOM, &oomObj))
   {
      *res = RESULT_EPKT;
      json_object_put(jsonObj);
      return NULL;
   }
   else
   {
      oom = json_object_get_int(oomObj);
   }
   /*Now hardcoded here*/
   if((1 == oom) || (3 == oom))
      name = NAME_ROBOT;
   else
      name = NAME_SPROBOT;
      
   json_object_put(jsonObj);
   
   return get_core_dump(name, res);
}

/*Just start EUs and reset */
static char * handle_eus_start(bool fromPreCheck, unsigned char *payload __attribute__((unused)), int *res)
{
   unsigned int i, euIndex = EU_MASTER;
   unsigned int eeIdx = demoCnxt.curEE;  /*this is valid after prerequisite check*/
   unsigned long rFlash = 0;
   unsigned long sFlash = 0;
   char *retBuf = NULL;
   unsigned int tmp;
   
   *res = RESULT_EINTERNAL;

   /*basically this will not happen because 'restart EU' button is 
   *grayed before performing prerequisite check
   */
   if(!(fromPreCheck || demoCnxt.bPreChkPassed))
      return strdup("Please do prerequisite check first");     

   if(3 != get_eu_info(eeIdx))
   {
      return strdup("Failed to get all info of demo programs");
   }   
   
   if((strcmp(demoCnxt.spMaster->status, MDMVS_ACTIVE) != 0)
      && (RESULT_OK != (tmp = start_program(eeIdx, EU_MASTER))))
   {
      return strdup("Failed to start demo program(spMaster)");
   }
   
   if((strcmp(demoCnxt.spRobot->status, MDMVS_ACTIVE) != 0)
      && (RESULT_OK != (tmp = start_program(eeIdx, EU_ROBOT))))
   {
      return strdup("Failed to start demo program(spRobot)");
   }
   
   if((strcmp(demoCnxt.spSuperRobot->status, MDMVS_ACTIVE) != 0)
      && (RESULT_OK != (tmp = start_program(eeIdx, EU_SPROBOT))))
   {
      return strdup("Failed to start demo program(spSuperRobot)");
   }
   
   for(i=0; i<MAX_WAIT; i++)
   {
      usleep(TIMEOUT_EUSTART);
      if(EU_STARTED == get_program_status(euIndex))
      {
         euIndex += 1;
         if(euIndex > EU_SPROBOT)
         {
            bbcLog_verbose("All demo programs have been started (%d)\n", i);
            break;
         }
      }
   }

   if(euIndex <= EU_SPROBOT)
   {
      return strdup("Not all demo programs have been started\n");
   }

   if(RESULT_OK !=(tmp = demo_reset()))
   {
      return strdup("Failed to free resources allocated in previous demo\n");
   }
   if((BIT_PROGRAM | BIT_SUPROGRAM) == get_flash(&rFlash, &sFlash))
   {
      char tmpBuf[BUFLEN_64];
      demoCnxt.spRobot->maxFlash            = rFlash;
      demoCnxt.spSuperRobot->maxFlash = sFlash;
      bbcLog_verbose("Max available flash: %luKB, %luKB\n", demoCnxt.spRobot->maxFlash, demoCnxt.spSuperRobot->maxFlash);
      snprintf(tmpBuf, BUFLEN_64, "{\"flash0\": %lu, \"flash1\": %lu}", rFlash, sFlash);
      retBuf = strdup(tmpBuf);
   }
   else
   {
      return strdup("Failed to get max available flash\n");
   }

   *res = RESULT_OK;   
   return retBuf;
}


/*Prerequisite check:
* - check if program installed, if not, return warning message
* - allocate memory to hold info of demo programs
* - check if three EU started, else start the programs
* - reset demo program: free resouece of programs during demo, such as memory, flash
* return: if failed, return error message
*/
static char * handle_prereq_check(unsigned char *payload, int *res)
{
   unsigned int status = DU_UNINSTLD;
   char *retBuf = NULL;
   json_object *jsonObj = NULL, *eeObj;
   unsigned int eeIdx = EE_BEE;
   char errMsg[BUFLEN_256];
   
   *res = RESULT_EINTERNAL;

   context_reset();      
   
   jsonObj = json_tokener_parse((const char *)payload);
   if((NULL == jsonObj)|| (!json_object_object_get_ex(jsonObj, "beepEE", &eeObj)))
   {
      bbcLog_error("  Invalid content of JSON command=%s\n", payload);
      *res = RESULT_EPKT;
      if(jsonObj)
         json_object_put(jsonObj);
      return NULL;
   }

   eeIdx =  json_object_get_int(eeObj); 
   if(eeIdx > EE_MAX)
   {
      bbcLog_error("  Invalid EE index\n");
      *res = RESULT_EPKT;
      goto PRECHEK_EXIT;
   }
   demoCnxt.curEE = eeIdx;
   
   if(!_isEEInstalled(eeIdx))
   {
      snprintf(errMsg, BUFLEN_256 -1,  "%s %s", eeName[eeIdx], ERRMSG_EE_UNINSTALLED);
      retBuf =  strdup(errMsg);
      goto PRECHEK_EXIT;
   }
   if(!_isEEActive(eeIdx))
   {
      snprintf(errMsg, BUFLEN_256 -1,  "%s %s", eeName[eeIdx], ERRMSG_EE_INACTIVE);
      retBuf = strdup(errMsg);
      goto PRECHEK_EXIT;
   }
   
   if(RESULT_OK != get_package_status(eeIdx, &status))
   {
      bbcLog_debug("Failed to get package status");
      retBuf = strdup("Failed to get status of spTestSuite package\n");
      goto PRECHEK_EXIT;
   }
   else if(DU_UNINSTLD == status)
   {
      bbcLog_debug("spTestSuite is not installed");
      retBuf = strdup("spTestSuite not installed. Please go to BEEP/DU/EU Life-cycle/Repository tab to install it");
      goto PRECHEK_EXIT;
   }

   bbcLog_debug("spTestSuite has been installed");
   
   if(NULL == demoCnxt.spMaster)
      demoCnxt.spMaster = calloc (1, sizeof(EU));
   if(NULL == demoCnxt.spRobot)
      demoCnxt.spRobot = calloc (1, sizeof(EU));
   if(NULL == demoCnxt.spSuperRobot)
      demoCnxt.spSuperRobot = calloc (1, sizeof(EU));
   if((NULL == demoCnxt.spMaster) ||(NULL == demoCnxt.spRobot) ||(NULL == demoCnxt.spSuperRobot))
   {
      bbcLog_error("Not enough memory to hold EU info\n");
      *res = RESULT_EMEM;
      goto PRECHEK_EXIT;
   }

   retBuf = handle_eus_start(TRUE, payload, res);
   if(*res == RESULT_OK)
      demoCnxt.bPreChkPassed = TRUE;  /*only here it is enabled*/

PRECHEK_EXIT:      
   json_object_put(jsonObj);
   return retBuf;
}

static char * handle_status_get(unsigned char *payload, int *res)
{
   unsigned int status = DU_UNINSTLD;
   unsigned int robotStarted, spRobotStarted;
   char *retBuf = NULL;
   json_object *jsonObj = NULL, *eeObj;
   json_object *payloadObj = NULL, *tmpObj;
   unsigned int eeIdx;

   *res = RESULT_EPKT;

   jsonObj = json_tokener_parse((const char *)payload);
   if((NULL == jsonObj)|| (!json_object_object_get_ex(jsonObj, "beepEE", &eeObj)))
   {
      bbcLog_error("  Invalid content of JSON command=%s\n", payload);
      goto STATUS_GET_EXIT;
   }

   eeIdx =  json_object_get_int(eeObj); 
   if(eeIdx > EE_MAX)
   {
      bbcLog_error("  Invalid EE index: %d\n", eeIdx);
      goto STATUS_GET_EXIT;
   }
   
   get_package_status(eeIdx, &status);
   if(DU_INSTALLED == status)
   {
      robotStarted = get_program_status(EU_ROBOT);
      spRobotStarted = get_program_status(EU_SPROBOT);
   }
   else
   {
      robotStarted = EU_STOPPED;
      spRobotStarted = EU_STOPPED;
   }

   payloadObj = json_object_new_object();
   if(payloadObj)
   {
      tmpObj = json_object_new_boolean((eeIdx == demoCnxt.curEE)? demoCnxt.bPreChkPassed : 0);
      if(NULL != tmpObj)
         json_object_object_add(payloadObj, "precheckPassed", tmpObj);   

      tmpObj = json_object_new_int(demoCnxt.curEE);
      if(NULL != tmpObj)
         json_object_object_add(payloadObj, "currentEE", tmpObj);

      tmpObj = json_object_new_int(robotStarted);
      if(NULL != tmpObj)
         json_object_object_add(payloadObj, "program", tmpObj);

      tmpObj = json_object_new_int(spRobotStarted);
      if(NULL != tmpObj)
         json_object_object_add(payloadObj, "suprogram", tmpObj);

      retBuf = strdup(json_object_to_json_string(payloadObj));
      
      json_object_put(payloadObj);
      *res = RESULT_OK;
   }
   else
      *res = RESULT_EMEM;  

STATUS_GET_EXIT:  
   json_object_put(jsonObj);
   return retBuf;
}

static int demo_request_handler(int command, unsigned char *payload, void *request)
{
   int res = RESULT_OK;
   char *retBuf = NULL;

   if(CMD_DEMO_GET == command)
      retBuf = handle_demo_get(&res, (char *)payload);
   else if((CMD_DEMO_START_FDEMO == command)
         ||(CMD_DEMO_START_CDEMO == command)
         ||(CMD_DEMO_START_MDEMO == command))
      retBuf = handle_demo_start(&res, (char *)payload, command);   
   else if(CMD_DEMO_GET_DUMP == command)
      retBuf = handle_dump_get((char *)payload, &res);
   else if(CMD_DEMO_PREREQ_CHK== command)
      retBuf = handle_prereq_check(payload, &res);
   else if(CMD_DEMO_STATUS_GET == command)
      retBuf = handle_status_get(payload, &res);
   else if(CMD_DEMO_START_EUS == command)
      retBuf = handle_eus_start(FALSE, payload, &res);

   protocol_reply_set(request, res, (unsigned char *)retBuf, retBuf? strlen(retBuf): 0, PAYLOAD_TEXT);
   if(retBuf)
      free((void *)retBuf);

   return RESULT_OK;
}

static int demo_request_checker(int command,  unsigned char *payload)
{
   if((command < CMD_DEMO_GET)  || (command > CMD_DEMO_START_EUS))
   {
      bbcLog_error("  beep: Not supported command=0x%4x\n", command);
      return RESULT_ECMD;
   }

   if(((CMD_DEMO_GET ==command) || (CMD_DEMO_START_FDEMO ==command)
      || (CMD_DEMO_START_CDEMO==command)
      || (CMD_DEMO_START_MDEMO==command)
      || (CMD_DEMO_GET_DUMP == command))
      && (!payload))
   {
      bbcLog_error("  beep: Invalid parameter\n");
      return RESULT_EPKT;
   }
   
   return RESULT_OK;
}

void beep_demo_init(void)
{
   memset(&demoCnxt, 0, sizeof(DemoContext));
   
   protocol_target_register(PACKET_TARGET_BEEP_DEMO, "beep_demo", 
         demo_request_handler, 
         demo_request_checker);
}
