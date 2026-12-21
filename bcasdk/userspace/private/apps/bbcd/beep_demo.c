/***********************************************************************
 *
 *  Copyright (c) 2019  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2014:proprietary:standard 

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

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
    
#include <gio/gio.h>
#include <glib/gprintf.h>
#include "json.h"

#include "config.h"
#include "targets.h"
#include "protocol.h"
#include "log.h"
#include "client.h"

#ifndef RUN_SIMULATION
#include "cms.h"
#include "cms_msg.h"
#include "cms_msg_modsw.h"
#include "cms_obj.h"
#include "mdm_object.h"
#include "cms_mdm.h"
#include "cms_mem.h"
#include "cms_util.h"
#include "cms_lck.h"
#include "modsw.h"
#include "qdm_modsw_ee.h"
#include "beep_common.h"

extern void *bbcd_cmsMsgHandle;
#endif
#include "beep_core.h"
#include "beepkg.h"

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

#ifdef RUN_SIMULATION
   #define DBUS_BUS_TYPE      G_BUS_TYPE_SESSION
   #define MDMVS_ACTIVE         "Active"
#else
   #define DBUS_BUS_TYPE      G_BUS_TYPE_SYSTEM
#endif

DemoContext demoCnxt; /* use in beep_demo.c, beep_core.c, openplat_core.c */

#define TIMEOUT_EUSTART    (1000000)  /*1000ms*/
#define MAX_WAIT           (15)

#ifdef RUN_SIMULATION
#define VAL_CNT            (15)
static guint memDemoTrigger = VAL_CNT;

static guint fval[16] = {
   84, 77, 55, 34, 13, 0, 0, 0,
   0, 0, 0, 0, 0,0,0,0
};

static guint spfval[16] = {
   116, 109, 87, 66, 45, 24, 3, 0,
   0, 0, 0, 0, 0,0,0,0
};

static guint mval[16] = {
   768, 2168, 3568, 4968, 6368, 7768, 0, 0,
   0, 0, 0, 0, 0,0,0,0
};

static guint spmval[16] = {
   875, 2275, 3675, 5075, 6475, 7875, 9275, 10675,
   12075, 13475, 14875, 16275, 17675,19075,0,0
};


static guint64 cVal[16] = {
   23118, 45044, 66701, 88588, 109964, 
   133541, 153847, 177144, 201121, 222783,
   246804, 268066, 277390, 298390, 319390,
   341390
};

static guint64 sucVal[16] = {
   51557, 102782, 151631, 203045, 251632, 
   300615, 356460, 402847, 455759, 504334,
   551162, 603733, 618010, 688010, 748010,
   800010
};
#else
static GDBusConnection * get_connection(void)
{
   GDBusConnection * connection = g_bus_get_sync(DBUS_BUS_TYPE, 
               NULL,
               NULL);
   if(connection == NULL)
      bbcLog_error("Failed to get D-Bus connection");

   return connection;
}

/*Only for get flash and memory
*  Param:
*    @val: value of spRobot(consumed flash or memory)
*    @suval: value of spSuperRobot
*  return: bit map. for example if bit 1 is set, it means returned value in val is valid
*/
static guint get_computation_count(unsigned long *val, unsigned long *suval)
{
   guint valid_map = 0;
   GError	* err = NULL;
   GVariant * result = NULL;
   GDBusConnection * connection =  get_connection();
   if(NULL == connection)
   {
      bbcLog_error("Failed to get D-Bus connection\n");
      return 0;
   }

   result = g_dbus_connection_call_sync(connection,
         SERVICE_NAME_MASTER, 
         SERVICE_PATH, 
         SERVICE_INTERFACE, 
         METHOD_GET_CPU,
         NULL, 
         G_VARIANT_TYPE("(a(sti)su)"),
         G_DBUS_CALL_FLAGS_NONE, 
         -1, 
         NULL, 
         &err); 
   if(NULL != result)
   {
      guint demo_result = 0;
      char *msg = NULL;
      GVariantIter *name_val = NULL;
      
      char *printed = g_variant_print(result, FALSE);
      bbcLog_verbose("  result retrieved: %s\n", printed);
      g_free(printed);

      g_variant_get(result, "(a(sti)su)", &name_val,  &msg, &demo_result);      

      if(0 == demo_result)
      {
         const gchar *name = NULL;
         guint64 value = 0;
         gint32 status = 0;
         while(g_variant_iter_loop(name_val, "(&sti)", &name, &value, &status))
         {
            if(0 == g_strcmp0(name, SERVICE_NAME_SPROBOT))
            {
               valid_map |= BIT_SUPROGRAM;
               *suval = value;
            }
            else if(0 == g_strcmp0(name, SERVICE_NAME_ROBOT))
            {
               valid_map |= BIT_PROGRAM;
               *val = value;
            }
         }
      }
      else
      {  /*Even the CPU demo is not started, it is reasonable to return value 0*/
         *val = *suval = 0;
         valid_map = BIT_PROGRAM |BIT_SUPROGRAM;
      }
   }
   else if(err)
   {
      bbcLog_error("Failed to call method %s: %s\n", METHOD_GET_CPU, err->message);
      g_error_free(err);
   }

   return valid_map;
}

#endif

static gboolean _isEEInstalled(unsigned int eeIdx)
{
   gboolean ret = FALSE;
#ifdef RUN_SIMULATION
   if(EE_BEE == eeIdx)
      ret = TRUE;
#else
   guint status;
   if((RESULT_OK == isEEInstalled(eeIdx, &status)) && (DU_INSTALLED == status))
      ret = TRUE;
#endif
   return ret;
}

static gboolean _isEEActive(unsigned int eeIdx)
{
    gboolean ret = FALSE;
#ifdef RUN_SIMULATION
   if(EE_BEE == eeIdx)
      ret = TRUE;
#else
   guint status;
   if((RESULT_OK == isEEActive(eeIdx, &status)) && (EE_ACTIVE == status))
      ret = TRUE;
#endif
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
#ifdef RUN_SIMULATION   
   memDemoTrigger = VAL_CNT;
#endif
}

/*it is necessary to free allocated memory, occupied flash in previous demo*/
static guint demo_reset(void)
{
#ifdef RUN_SIMULATION
   return RESULT_OK;
#else
   guint ret = RESULT_EINTERNAL;
   GError	* err = NULL;
   GVariant * result = NULL;
   GDBusConnection * connection =  get_connection();
   if(NULL == connection)
   {
      bbcLog_error("Failed to get D-Bus connection\n");
      return ret;
   }
   result = g_dbus_connection_call_sync(connection,
         SERVICE_NAME_MASTER, 
         SERVICE_PATH, 
         SERVICE_INTERFACE, 
         METHOD_RESET,
         NULL, 
         G_VARIANT_TYPE("(u)"),
         G_DBUS_CALL_FLAGS_NONE, 
         -1, 
         NULL, 
         &err); 
   if(NULL != result)
   {
      guint reset_result;
      g_variant_get(result, "(u)", &reset_result);
      if(0 == reset_result)         
         ret = RESULT_OK;
      else
         bbcLog_error("Failed to free demo resource\n");
   }
   else
   {
      bbcLog_error("Failed to call method of  %s\n", METHOD_RESET);
   }

   return ret;
#endif
}

/*check if spTestSuite package has been installed or not
*  return DU_INSTALLED or DU_UNINSTLD
*/
static guint get_package_status(unsigned int eeIdx, guint *status)
{
   *status = DU_UNINSTLD;
#ifdef RUN_SIMULATION
   if(EE_BEE == eeIdx)
      *status = DU_INSTALLED;
   return RESULT_OK;
#else
   return isPkgInstalled(eeIdx, NAME_PACKAGE, status);
#endif
}

/*Check if demo program(EU) started or not)
*  Param:
*     @program(INPUT): EU ID
*  return EU_STARTED or EU_STOPPED
*/
static guint get_program_status(guint program)
{
#ifdef RUN_SIMULATION
   if(EE_BEE != demoCnxt.curEE)
      return EU_STOPPED;
   else if((EU_ROBOT == program) && (demoCnxt.current_cycle >= memDemoTrigger))
      return EU_STOPPED;
   else
      return EU_STARTED;
#else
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
#endif
}

/*Get EU info
*  return: number of EU info. 
*/
static guint get_eu_info(unsigned int eeIdx)
{
   guint nbr = 0;

   if((NULL == demoCnxt.spMaster) || (NULL == demoCnxt.spRobot) || (NULL == demoCnxt.spSuperRobot)){
      bbcLog_error("Empty buffer to hold EU info\n");
      return 0;
   }

#ifdef RUN_SIMULATION
   if(EE_BEE == eeIdx)
   {
      snprintf(demoCnxt.spMaster->name, BUFLEN_32 -1, NAME_MASTER);
      snprintf(demoCnxt.spMaster->version, BUFLEN_32 -1, "1.0");
      snprintf(demoCnxt.spMaster->euid, BUFLEN_64 -1, "BEE::spMaster::6");
      demoCnxt.spMaster->maxFlash = 32;
      demoCnxt.spMaster->maxMem = 4000;
      demoCnxt.spMaster->maxCPU = 5;

      snprintf(demoCnxt.spRobot->name, BUFLEN_32 -1, NAME_ROBOT);
      snprintf(demoCnxt.spRobot->version, BUFLEN_32 -1, "1.0");
      snprintf(demoCnxt.spRobot->euid, BUFLEN_64 -1, "BEE::spRobot::7");
      demoCnxt.spRobot->maxFlash = 32;
      demoCnxt.spRobot->maxMem = 4000;
      demoCnxt.spRobot->maxCPU = 5;

      snprintf(demoCnxt.spSuperRobot->name, BUFLEN_32 -1, NAME_SPROBOT);
      snprintf(demoCnxt.spSuperRobot->version, BUFLEN_32 -1, "1.0");
      snprintf(demoCnxt.spSuperRobot->euid, BUFLEN_64 -1, "BEE::spSuperRobot::8");
      demoCnxt.spSuperRobot->maxFlash = 64;
      demoCnxt.spSuperRobot->maxMem = 16000;
      demoCnxt.spSuperRobot->maxCPU = 20;
      nbr = 3;
   }
#else
   char nameList[BUFLEN_128];
   GPtrArray *euinfoArray = NULL;
   snprintf(nameList, BUFLEN_128 -1, "%s|%s|%s", NAME_MASTER, NAME_ROBOT, NAME_SPROBOT);
   euinfoArray = euInfoGet(eeIdx, (const char *)nameList);
   if(euinfoArray && euinfoArray->len > 0)
   {
      guint i,  len = euinfoArray->len;
      EU *buf = NULL;
      for(i=0; i<len; i++)
      {
         EU *eu = g_ptr_array_index(euinfoArray, i);
         buf = NULL;
         if(g_strcmp0(eu->name, NAME_MASTER) == 0)
         {
            buf = demoCnxt.spMaster;
            buf->maxCPU = 5;
            nbr++;
         }
         else if(g_strcmp0(eu->name, NAME_ROBOT) == 0)
         {
            buf = demoCnxt.spRobot;
            buf->maxCPU = 10;
            nbr++;
         }
         else if(g_strcmp0(eu->name, NAME_SPROBOT) == 0)
         {
            buf = demoCnxt.spSuperRobot;
            buf->maxCPU = 20;
            nbr++;
         }

         if (NULL != buf)
         {
            strncpy(buf->name, eu->name, BUFLEN_32 - 1);
            strncpy(buf->version, eu->version, BUFLEN_32 - 1);
            strncpy(buf->euid, eu->euid, BUFLEN_64 - 1);
            strncpy(buf->status, eu->status, BUFLEN_32 - 1);
            strncpy(buf->description, eu->description, BUFLEN_256 - 1);
            buf->maxFlash = eu->maxFlash;
            buf->maxMem = eu->maxMem;
         }
      }
   }

   if(euinfoArray)
   {
      g_ptr_array_free(euinfoArray, TRUE);
   }
#endif
   return nbr;
}

/*start demo program. 
*  Param:
*     @item(INPUT): EU ID
*  return: RESULT_OK: program started; others: Failed to start program
*/
static guint start_program(unsigned int eeIdx, guint item)
{
   guint ret = RESULT_OK;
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
#ifndef RUN_SIMULATION
   ret = euStateChange(eeIdx, eu_info->euid, eu_info->name, eu_info->version, START);
#endif

   return ret;
}


/*Start demo item
*  param: 
*     duration(INPUT): how long the demo runs
*  return: bit map of start
*     1: started; 0: failed to start
*/
static guint start_demo(guint granulity)
{
   guint started = 0;
#ifdef RUN_SIMULATION   
   started = 1;
#else
   GError	* err = NULL;
   GVariant * result = NULL;
   GDBusConnection * connection =  get_connection();
   if(connection == NULL)
      return 0;

   bbcLog_debug("Call demo method %s(granulity=%d)\n", demoCnxt.demo_method, granulity);
   result = g_dbus_connection_call_sync(connection,
         SERVICE_NAME_MASTER, 
         SERVICE_PATH, 
         SERVICE_INTERFACE, 
         demoCnxt.demo_method,
         g_variant_new("(u)",  granulity), 
         G_VARIANT_TYPE("(u)"),
         G_DBUS_CALL_FLAGS_NONE, 
         -1, 
         NULL, 
         &err); 
   if(NULL != result)
   {
      guint demo_result;
      g_variant_get(result, "(u)", &demo_result);
      if(0 == demo_result)         
         started = 1;
      else
         bbcLog_error("Failed to start demo\n");
   }
   else if(err)
   {
      bbcLog_error("Failed to call method of flash demo: %s\n", err->message);
      g_error_free(err);
   }
#endif
   return started;
}

/*Get current value of flash usage
*  return: 
*     0: no invalid value returned
*     1: *val carries flash usage of program
*     2: *suval carries flash usage of super user program
*     3: both carry valid flash usage
*/
static guint get_flash(unsigned long *val, unsigned long *suval)
{   
#ifdef RUN_SIMULATION
   if(demoCnxt.current_cycle >= VAL_CNT)
      return   0; 

   *val = fval[demoCnxt.current_cycle];
   *suval = spfval[demoCnxt.current_cycle];

   return BIT_PROGRAM | BIT_SUPROGRAM;
#else
   get_avl_flash(val, suval);
   bbcLog_verbose("avl flash: %lu. %lu\n", *val, *suval);

   /*No matter the EU is running or not, the value of consumed flash is valid*/
   return BIT_PROGRAM | BIT_SUPROGRAM; 
#endif
}

static guint get_cpu(unsigned long *val, unsigned long *suval)
{
#ifdef RUN_SIMULATION
   if(demoCnxt.current_cycle >= VAL_CNT)
      return 0;
      
   *val = cVal[demoCnxt.current_cycle];
   *suval = sucVal[demoCnxt.current_cycle];

   return BIT_PROGRAM | BIT_SUPROGRAM;
#else
   return get_computation_count(val, suval);
#endif
}

static char *get_core_dump(char *name, int *res)
{
   char *dump = NULL;
   FILE *fp = NULL;
   gchar * line = NULL;
   size_t len = 0;
   ssize_t read;
   char *contents = NULL;
   size_t index = 0; 

   *res = RESULT_OK;

   contents = g_malloc0(BUFLEN_20K);
   if (!contents)
   {
      *res = RESULT_EINTERNAL;
      return NULL;
   }
      
#ifdef RUN_SIMULATION
   fp = fopen(BBCD_WORK_DIR"dump.txt", "r");
   if(fp)
   {
      while((read = getline(&line, &len, fp)) != -1)
      {         
         snprintf(contents + index, BUFLEN_20K - 1 -index, "%s", line);
         index += strlen(line);
         if(index >=BUFLEN_20K)
            break;
      }
      fclose(fp);
   }
   else
      *res = RESULT_EINTERNAL;
#else
   gboolean bStart = FALSE;        

   if (( fp = popen("dmesg", "r")) != NULL)
   {
      while((read = getline(&line, &len, fp)) != -1)
      {
         if(NULL != g_strstr_len(line, strlen(line), name))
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
#endif      
   if(line) 
      free(line);
         
   if(RESULT_OK == *res)
   {
      char key[BUFLEN_64];
      sprintf(key,"%s invoked oom-killer", name);
      char *newpoint = g_strrstr(contents, key);
      if(NULL != newpoint)
         dump = g_strdup(newpoint);
   }

   g_free(contents);
   
   return dump;
}

/*Get values of demo
*  considering performance, get demo value of last time and trigger demo of next cycle
*/
static char * handle_demo_get(int *res, char *payload)
{
   json_object *jsonObj = NULL;
   json_object * itemObj = NULL;
   guint programStarted = 0;
   guint suprogramStarted = 0;   
   guint item      = 0;
   unsigned long value1 = 0;
   unsigned long value2 = 0;
   guint validMap = 0;

   char tmpBuf[BUFLEN_256];  /*256*/

   guint index = 0;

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
      gboolean hasFirstValue = FALSE;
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
   
   return g_strdup(tmpBuf);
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
   guint started = 0;
   guint duration = 0;
   json_object* jsonObj = NULL;
   json_object * durationObj = NULL;
   char tmpBuf[BUFLEN_256];
   char *retBuf = NULL;
   unsigned long val = 0, spval = 0;
   guint index = 0;

   if(!demoCnxt.bPreChkPassed)
   {
      *res = RESULT_EINTERNAL;
      return g_strdup("Please run Prerequisite check at lease once");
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
   
#ifdef RUN_SIMULATION
   if((CMD_DEMO_START_MDEMO == command) && (duration > 0))
      memDemoTrigger =  duration -1;
#endif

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
   
   retBuf = g_strdup(tmpBuf);
   json_object_put(jsonObj);
   bbcLog_verbose("Return %s\n", retBuf);
   
   return retBuf;
}

static char * handle_dump_get(char *payload, int *res)
{   
   json_object* jsonObj = NULL;
   json_object * oomObj = NULL;
   guint oom = 0;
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
static char * handle_eus_start(gboolean fromPreCheck, unsigned char *payload __attribute__((unused)), int *res)
{
   guint i, euIndex = EU_MASTER;
   unsigned int eeIdx = demoCnxt.curEE;  /*this is valid after prerequisite check*/
   unsigned long rFlash = 0;
   unsigned long sFlash = 0;
   char *retBuf = NULL;
   guint tmp;
   
   *res = RESULT_EINTERNAL;

   /*basically this will not happen because 'restart EU' button is 
   *grayed before performing prerequisite check
   */
   if(!(fromPreCheck || demoCnxt.bPreChkPassed))
      return g_strdup("Please do prerequisite check first");     

   if(3 != get_eu_info(eeIdx))
   {
      return g_strdup("Failed to get all info of demo programs");
   }   
   
   if((g_strcmp0(demoCnxt.spMaster->status, MDMVS_ACTIVE) != 0)
      && (RESULT_OK != (tmp = start_program(eeIdx, EU_MASTER))))
   {
      return g_strdup("Failed to start demo program(spMaster)");
   }
   
   if((g_strcmp0(demoCnxt.spRobot->status, MDMVS_ACTIVE) != 0)
      && (RESULT_OK != (tmp = start_program(eeIdx, EU_ROBOT))))
   {
      return g_strdup("Failed to start demo program(spRobot)");
   }
   
   if((g_strcmp0(demoCnxt.spSuperRobot->status, MDMVS_ACTIVE) != 0)
      && (RESULT_OK != (tmp = start_program(eeIdx, EU_SPROBOT))))
   {
      return g_strdup("Failed to start demo program(spSuperRobot)");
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
      return g_strdup("Not all demo programs have been started\n");
   }

   if(RESULT_OK !=(tmp = demo_reset()))
   {
      return g_strdup("Failed to free resources allocated in previous demo\n");
   }
   if((BIT_PROGRAM | BIT_SUPROGRAM) == get_flash(&rFlash, &sFlash))
   {
      char tmpBuf[BUFLEN_64];
      demoCnxt.spRobot->maxFlash            = rFlash;
      demoCnxt.spSuperRobot->maxFlash = sFlash;
      bbcLog_verbose("Max available flash: %luKB, %luKB\n", demoCnxt.spRobot->maxFlash, demoCnxt.spSuperRobot->maxFlash);
      snprintf(tmpBuf, BUFLEN_64, "{\"flash0\": %lu, \"flash1\": %lu}", rFlash, sFlash);
      retBuf = g_strdup(tmpBuf);
   }
   else
   {
      return g_strdup("Failed to get max available flash\n");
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
   guint status = DU_UNINSTLD;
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
      retBuf =  g_strdup(errMsg);
      goto PRECHEK_EXIT;
   }
   if(!_isEEActive(eeIdx))
   {
      snprintf(errMsg, BUFLEN_256 -1,  "%s %s", eeName[eeIdx], ERRMSG_EE_INACTIVE);
      retBuf = g_strdup(errMsg);
      goto PRECHEK_EXIT;
   }
   
   if(RESULT_OK != get_package_status(eeIdx, &status))
   {
      bbcLog_debug("Failed to get package status");
      retBuf = g_strdup("Failed to get status of spTestSuite package\n");
      goto PRECHEK_EXIT;
   }
   else if(DU_UNINSTLD == status)
   {
      bbcLog_debug("spTestSuite is not installed");
      retBuf = g_strdup("spTestSuite not installed. Please go to OpenPlat/DU&EU LCM/Repository tab to install it");
      goto PRECHEK_EXIT;
   }

   bbcLog_debug("spTestSuite has been installed");
   
   if(NULL == demoCnxt.spMaster)
      demoCnxt.spMaster = g_malloc0 (sizeof(EU));
   if(NULL == demoCnxt.spRobot)
      demoCnxt.spRobot = g_malloc0 (sizeof(EU));
   if(NULL == demoCnxt.spSuperRobot)
      demoCnxt.spSuperRobot = g_malloc0 (sizeof(EU));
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
   guint status = DU_UNINSTLD;
   guint robotStarted, spRobotStarted;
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

      retBuf = g_strdup(json_object_to_json_string(payloadObj));
      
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
      g_free(retBuf);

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
