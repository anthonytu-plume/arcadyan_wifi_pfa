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
#include "notify.h"
#include "util.h"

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
#endif

#include "beep_core.h"
#include "beepkg.h"
#include "genutil_validate.h"

typedef enum
{
   CMD_SPEEDTEST_MIN = 0,
   /*Prerequisite Check
   * Parameter: Execution Environment
   * Operation: check items: 
   *     EE status, EE package iPerf3 status
   *     register notifier
   * return: if OK, return none; if failed, return error description message  
   */
   CMD_SPEEDTEST_PREREQCHK = CMD_SPEEDTEST_MIN,
   /*Shutdown
   * Parameter: none(level = 0) or JSON string "{"level": level}". level(SpdStopLevel): 
   *  level(SpdStopLevel):  0: just stop notifier. 1: stop test
   * return: return none  
   */
   CMD_SPEEDTEST_SHUTDOWN,

   /*Start speed test: 
   * Parameter: carry parameter for iPerf3
   * Return:none
   */
   CMD_SPEEDTEST_START,
   
   /*resume test: 
   * during speed test, the user may switch to other beep demo, then switch back
   * if the test ongoing, it will be resumed.
   * Parameter: none
   * return: none
   */
   CMD_SPEEDTEST_RESUME,

   /*Get status: 
   * get value of spdTestPreChkPassed and spdTestOngoing
   * Parameter: none
   * return: JSON string
   */
   CMD_SPEEDTEST_GETSTATUS,

   CMD_SPEEDTEST_MAX = CMD_SPEEDTEST_GETSTATUS,
}CmdSpeedTest;

typedef struct
{
   /*this is must-have item: dec.dot format*/
   char server_ip[16];
   
   /*use default values if not specified*/
   guint server_port;
   guint streams;             //default 1
   gboolean revMode;          //default yes: server sends test packet
   gboolean tcpMode;          //default yes
   gboolean hwAcceleration;   //default no
   guint32 duration;
   gint32 window;
   guint32 reported;
}SpeedTestCfg;

typedef enum{
   SPDTEST_START = 0,
   SPDTEST_STOP,
   SPDTEST_RESUME,
   SPDTEST_MAX,
}SpeedTestAction;

typedef enum{
   SPDSTOP_PARTIAL = 0,
   SPDSTOP_COMPLETE,
   SPDSTOP_MAX,
}SpdStopLevel;

typedef enum
{
   IPERF3_STATUS_INTEST = 0,
   IPERF3_STATUS_ENDTEST,
   IPERF3_STATUS_STOPPED,
   IPERF3_STATUS_MAX
}Iperf3Status;

#ifdef RUN_SIMULATION
   #define DBUS_BUS_TYPE            G_BUS_TYPE_SESSION
#else
   #define DBUS_BUS_TYPE            G_BUS_TYPE_SYSTEM
#endif

#define PKG_NAME_IPERF3             "iPerf3"
#define EU_NAME_IPERF3              "iPerf3"   

#define BUS_NAME_IPERF              "com.broadcom.iperf3"
#define BUS_PATH_IPERF              "/com/broadcom/iperf3"
#define INTF_NAME_IPERF             BUS_NAME_IPERF
#define SIGNAL_NAME_IPERF           "Iper3fResults"
#define METHOD_NAME_IPERF           "RunWithArgs"

#define TIMEOUT_EUSTART             (2000000)  /*2s*/
#define MAX_WAIT                    (5)

static guint32  sigid_iperf3Service = 0;

static int notify_handle_spd = ID_INVALID;
static EU *eu_iperf3 = NULL;
static gboolean spdTestPreChkPassed = FALSE;
static gboolean spdTestOngoing = FALSE;
static unsigned int current_eeIdx = EE_HOSTEE;
static SpeedTestCfg test_cfg;

static GDBusConnection * get_busConnection(void);

static void * handle_checkCmd(void *request __attribute__((unused)), int *res, unsigned char *payload);
static void *handle_stopCmd(void *request __attribute__((unused)), int *res, unsigned char *payload);
static void *handle_startCmd(void *request, int *res, unsigned char *payload);
static void *handle_resumeCmd(void *request, int *res, unsigned char *payload __attribute__((unused)));
static void *handle_getStatusCmd(void *request __attribute__((unused)), int *res, unsigned char *payload __attribute__((unused)));


/*Keep the sequence same as command value*/
static target_handler spdtest_handler_table[] =
{
   [CMD_SPEEDTEST_PREREQCHK]  = handle_checkCmd,
   [CMD_SPEEDTEST_SHUTDOWN]   = handle_stopCmd,
   [CMD_SPEEDTEST_START]      = handle_startCmd,
   [CMD_SPEEDTEST_RESUME]     = handle_resumeCmd,
   [CMD_SPEEDTEST_GETSTATUS]  = handle_getStatusCmd,
   NULL,
};

static const char *test_action[SPDTEST_MAX] =
{
   "start",
   "stop",
   "resume"
};

/*The following three method will be moved to beep_core.h*/
static gboolean _isEEInstalled(unsigned int eeIdx)
{
   gboolean ret = FALSE;
#ifdef RUN_SIMULATION
   if(EE_HOSTEE == eeIdx)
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
   if(EE_HOSTEE == eeIdx)
      ret = TRUE;
#else
   guint status;
   if((RESULT_OK == isEEActive(eeIdx, &status)) && (EE_ACTIVE == status))
      ret = TRUE;
#endif
   return ret;
}

/*check if spTestSuite package has been installed or not
*  return DU_INSTALLED or DU_UNINSTLD
*/
static guint get_pkgStatus(unsigned int eeIdx, const char *name, guint *status)
{
   *status = DU_UNINSTLD;
#ifdef RUN_SIMULATION
   if(EE_HOSTEE == eeIdx)
      *status = DU_INSTALLED;

   return RESULT_OK;
#else
   return isPkgInstalled(eeIdx, name, status);
#endif
}

/*Get EU info
*  return: number of EU info. 
*/
static guint get_euInfo(unsigned int eeIdx)
{
   guint nbr = 0;

   if(NULL == eu_iperf3){
      bbcLog_error("Empty buffer to hold EU info\n");
      return nbr;
   }

#ifdef RUN_SIMULATION
   if(EE_HOSTEE == eeIdx)
   {
      snprintf(eu_iperf3->name, BUFLEN_32 -1, EU_NAME_IPERF3);
      snprintf(eu_iperf3->version, BUFLEN_32 -1, "1.0");
      snprintf(eu_iperf3->euid, BUFLEN_64 -1, "BEEP_HOSTEE_iPerf3_1.0");
   }
   nbr = 1;
#else
   char nameList[BUFLEN_128];
   GPtrArray *euinfoArray = NULL;
   snprintf(nameList, BUFLEN_128 -1, "%s", EU_NAME_IPERF3);
   euinfoArray = euInfoGet(eeIdx, (const char *)nameList);
   if(euinfoArray && euinfoArray->len > 0)
   {
      guint i,  len = euinfoArray->len;
      EU *buf = NULL;
      for(i=0; i<len; i++)
      {
         EU *eu = g_ptr_array_index(euinfoArray, i);
         if(g_strcmp0(eu->name, EU_NAME_IPERF3) == 0)
         {
            buf = eu_iperf3;
            nbr++;
            strncpy(buf->name, eu->name, BUFLEN_32 -1);
            strncpy(buf->version, eu->version, BUFLEN_32 -1);
            strncpy(buf->euid, eu->euid, BUFLEN_64 -1);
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

/*Check if iPerf3 program(EU) started or not)
*  Param:
*     @program(INPUT): EU ID
*  return EU_STARTED or EU_STOPPED
*/
static guint get_euStatus(void)
{
   GError *err = NULL;
   g_dbus_connection_call_sync(get_busConnection(),
               BUS_NAME_IPERF, 
               "/org/freedesktop/DBus", 
               "org.freedesktop.DBus.Peer", 
               "Ping",
               NULL,
               NULL, 
               G_DBUS_CALL_FLAGS_NONE, 
               -1, 
               NULL, 
               &err);
   if(err)
   {
      bbcLog_verbose("  D-Bus internal error: %s\n", err->message);
      g_error_free(err);
      return EU_STOPPED;
   }
   return EU_STARTED;
}

/*start iperf3 program. 
*  Param:
*     @item(INPUT): EU ID
*  return: RESULT_OK: program started; others: Failed to start program
*/
static gboolean start_eu(unsigned int eeIdx)
{
   gboolean ret = FALSE;
   ResultCode retVal;
   int i;
   EU * eu_info = eu_iperf3;   
   
   if(EU_STARTED == get_euStatus())
   {
      return TRUE;
   }

   bbcLog_verbose("Start program %s\n", eu_info->name);
#ifndef RUN_SIMULATION
   retVal = euStateChange(eeIdx, eu_info->euid, eu_info->name, eu_info->version, START);
   if(RESULT_OK == retVal)
   {
      util_sleep(TIMEOUT_EUSTART);
      for(i = 0; i < MAX_WAIT; i++)
      { 
         if(EU_STARTED == get_euStatus())
         {
            ret = TRUE;
            break;
         }
      }

      if(i >= MAX_WAIT)
      {
         bbcLog_verbose("  start eu: timeout\n");
         ret = FALSE;
      }
   }
   else
   {
      ret = FALSE;
   }
#endif

   return ret;
}

/*D-Bus related
* signal handler
*/
static void signal_handler (GDBusConnection  *connection __attribute__((unused)),
         const gchar      *sender_name __attribute__((unused)),
         const gchar      *object_path __attribute__((unused)),
         const gchar      *interface_name __attribute__((unused)),
         const gchar      *signal_name __attribute__((unused)),
         GVariant         *parameters,
         gpointer         user_data)
{
   gint32 type;
   GVariant *data= NULL;
   json_object *payloadObj = NULL;
   json_object *tmpObj;
   SpeedTestCfg *cfg = (SpeedTestCfg *)user_data;
   
   gdouble senderBW, receiverBW, byteSent, byteReceived, jitter, lostPktPercent;
   guint32 lostPkt, totalPkt;
   gint32 retry;

   bbcLog_verbose("speedtest config: streams=%d. packet sender: %s. protocol: %s.\nparameter: %s.\n", 
         cfg->streams,
         cfg->revMode? EU_NAME_IPERF3" server" : "gateway",
         cfg->tcpMode? "TCP":"UDP",
         g_variant_print(parameters, FALSE));
      
   cfg->reported++;
   
   if (!g_variant_is_of_type (parameters, G_VARIANT_TYPE ("(iv)")))
   {
      bbcLog_error("Invalid data format: %s\n", g_variant_get_type_string(parameters));
      return;
   }
   
   payloadObj = json_object_new_object();
   if(!payloadObj)
   {
      return;
   }

   /*Type
   * 0: report during test
   * 1: statistics after test stops
   */
   g_variant_get(parameters, "(iv)", &type, &data);
 
   tmpObj = json_object_new_int(type);
   if(NULL != tmpObj)
      json_object_object_add(payloadObj, "type", tmpObj);
            
   /*This part is bounding to iperf3 BEEP package. data format 
   * is specified by the EU in that package
   */ 
   if(IPERF3_STATUS_INTEST == type)
   {
      /*During the test*/
      if(!spdTestOngoing)
         spdTestOngoing = TRUE;
         
      if(!cfg->tcpMode && cfg->revMode)
      {
         if(!g_variant_is_of_type(data, G_VARIANT_TYPE("(dddiid)")))
         {
            bbcLog_error("speedtest(udp and reverse mode): invalid bandwidth data: format=%s\n", g_variant_get_type_string(data));
            goto HANDLER_EXIT;
         }

         g_variant_get(data, "(dddiid)", &senderBW, &byteSent, &jitter,  &lostPkt, &totalPkt, &lostPktPercent);
         bbcLog_verbose("sender bandwidth: %lfMbps. bytes sent: %lfMBytes. total packet: %d. lost packet: %d\n", 
               senderBW, 
               byteSent,
               totalPkt,
               lostPkt);
               
         tmpObj = json_object_new_double(senderBW);
         if(NULL != tmpObj)
            json_object_object_add(payloadObj, "senderBW", tmpObj);

         tmpObj = json_object_new_double(byteSent);
         if(NULL != tmpObj)
            json_object_object_add(payloadObj, "byteSent", tmpObj);

         tmpObj = json_object_new_int(lostPkt);
         if(NULL != tmpObj)
            json_object_object_add(payloadObj, "lostPacket", tmpObj);
            
         tmpObj = json_object_new_int(totalPkt);
         if(NULL != tmpObj)
            json_object_object_add(payloadObj, "totalPacket", tmpObj);
      }
      else
      {
         if(!g_variant_is_of_type(data, G_VARIANT_TYPE("(ddi)")))
         { 
            bbcLog_error("speedtest(tcp or udp and client as packet sender mode): invalid bandwidth data: format=%s\n", g_variant_get_type_string(data));
            goto HANDLER_EXIT;
         }
      
         g_variant_get(data, "(ddi)", &senderBW, &byteSent, &retry);
         bbcLog_verbose("sender bandwidth: %lfMbps. byte sent %lfMByte. retyr: %d\n", senderBW, byteSent, retry);

         tmpObj = json_object_new_double(senderBW);
         if(NULL != tmpObj)
            json_object_object_add(payloadObj, "senderBW", tmpObj);

         tmpObj = json_object_new_double(byteSent);
         if(NULL != tmpObj)
            json_object_object_add(payloadObj, "byteSent", tmpObj);

         tmpObj = json_object_new_int(retry);
         if(NULL != tmpObj)
            json_object_object_add(payloadObj, "retry", tmpObj);
      }
   }
   else if( IPERF3_STATUS_ENDTEST == type)
   {
      spdTestOngoing = FALSE;
      /*Speed test is done. report the statistics*/
      if(cfg->tcpMode)
      {
         if(!g_variant_is_of_type(data, G_VARIANT_TYPE("(ddddi)")))
         {
            bbcLog_error("speedtest statistics(tcp mode): invalid bandwidth data: format=%s\n", g_variant_get_type_string(data));
            goto HANDLER_EXIT;
         }
         
         g_variant_get(data, "(ddddi)", &senderBW, &receiverBW, &byteSent, &byteReceived, &retry);
         bbcLog_verbose("sender bandwidth: %lfMbps. byte sent %lfMByte. receiver bandwidth: %lfMbps. byte received %lfMByte.retyr: %d\n", 
               senderBW, 
               byteSent,
               receiverBW, 
               byteReceived,
               retry);

         tmpObj = json_object_new_double(senderBW);
         if(NULL != tmpObj)
            json_object_object_add(payloadObj, "senderBW", tmpObj);

         tmpObj = json_object_new_double(receiverBW);
         if(NULL != tmpObj)
            json_object_object_add(payloadObj, "receiverBW", tmpObj);
            
         tmpObj = json_object_new_double(byteSent);
         if(NULL != tmpObj)
            json_object_object_add(payloadObj, "byteSent", tmpObj);

         tmpObj = json_object_new_double(byteReceived);
         if(NULL != tmpObj)
            json_object_object_add(payloadObj, "byteReceived", tmpObj);

         tmpObj = json_object_new_int(retry);
         if(NULL != tmpObj)
            json_object_object_add(payloadObj, "retry", tmpObj);  
      }
      else
      {
         if(!g_variant_is_of_type(data, G_VARIANT_TYPE("(dddddiid)")))
         {
            bbcLog_error("speedtest statistics(non tcp mode): invalid bandwidth data: format=%s\n", g_variant_get_type_string(data));
            goto HANDLER_EXIT;
         }

         g_variant_get(data, "(dddddiid)", &senderBW, &receiverBW, &byteSent, &byteReceived, &jitter, &lostPkt, &totalPkt, &lostPktPercent);
         bbcLog_verbose("  sender bandwidth: %lfMbps. byte sent %lfMByte. receiver bandwidth: %lfMbps. byte received %lfMByte. lost packet: %d. total packet: %d\n", 
               senderBW, 
               byteSent,
               receiverBW,
               byteReceived,
               lostPkt, 
               totalPkt);

         tmpObj = json_object_new_double(senderBW);
         if(NULL != tmpObj)
            json_object_object_add(payloadObj, "senderBW", tmpObj);

         tmpObj = json_object_new_double(byteSent);
         if(NULL != tmpObj)
            json_object_object_add(payloadObj, "byteSent", tmpObj);

         tmpObj = json_object_new_double(receiverBW);
         if(NULL != tmpObj)
            json_object_object_add(payloadObj, "receiverBW", tmpObj);

         tmpObj = json_object_new_double(byteReceived);
         if(NULL != tmpObj)
            json_object_object_add(payloadObj, "byteReceived", tmpObj);
            
         tmpObj = json_object_new_int(lostPkt);
         if(NULL != tmpObj)
            json_object_object_add(payloadObj, "lostPacket", tmpObj);

         tmpObj = json_object_new_int(totalPkt);
         if(NULL != tmpObj)
            json_object_object_add(payloadObj, "totalPacket", tmpObj);
      }
   }

   if(ID_INVALID != notify_handle_spd)
   {
      const char *buf = json_object_to_json_string(payloadObj);
      if(0 != notify_set(notify_handle_spd, (unsigned char *)buf, strlen(buf),PAYLOAD_TEXT))
         bbcLog_debug("  failed to send scan result to client\n");
   }
   else
   {
      bbcLog_verbose("  no notifier registered\n");
   }
 
HANDLER_EXIT:
   json_object_put(payloadObj);
   g_variant_unref(data);
}

static GDBusConnection * get_busConnection(void)
{
   static GDBusConnection * dbus_connection_volatile = NULL;
   if(g_once_init_enter(&dbus_connection_volatile))
   {
      GError * err = NULL;
      GDBusConnection * dbus_connection =  g_bus_get_sync(DBUS_BUS_TYPE, 
               NULL,
               &err);
      if(NULL == dbus_connection)
      {
         bbcLog_error("Failed to get dbus connection[%d](reason: %s)\n", DBUS_BUS_TYPE, err->message);
         g_error_free(err);
      }
      g_once_init_leave(&dbus_connection_volatile, dbus_connection);
   }

   return dbus_connection_volatile;
}

static int start_test(SpeedTestCfg *cfg, SpeedTestAction action)
{
   static guint signal_id = 0;
   GError *err = NULL;
   GDBusConnection *connection = get_busConnection();
   
   bbcLog_verbose("%s "EU_NAME_IPERF3"..\n", test_action[action]);
   
   if(SPDTEST_STOP == action)
   {
      if(signal_id > 0)
      {
         g_dbus_connection_signal_unsubscribe(connection, signal_id);
         bbcLog_verbose("unregister signal %d before start\n", signal_id);
         signal_id = 0;
      }

      g_dbus_connection_call_sync(connection,
               BUS_NAME_IPERF, 
               BUS_PATH_IPERF, 
               INTF_NAME_IPERF, 
               "Stop",
               NULL,
               NULL, 
               G_DBUS_CALL_FLAGS_NONE, 
               500, 
               NULL, 
               NULL);

      return 0;  
   }

   if(NULL == cfg)
   {
      bbcLog_error("  Invalid config\n");
      return -1;
   }
      
   if(0 == signal_id){
      signal_id = g_dbus_connection_signal_subscribe(connection,
               BUS_NAME_IPERF,
               INTF_NAME_IPERF,
               SIGNAL_NAME_IPERF,
               BUS_PATH_IPERF,
               NULL,
               G_DBUS_SIGNAL_FLAGS_NONE,
               signal_handler,
               (gpointer)cfg,
               NULL);
      bbcLog_verbose("  sinal registered=%d\n", signal_id);
   }

   if(SPDTEST_START == action)
   {
      char cmdBuf[BUFLEN_128] = {0};
      char cmdWin[BUFLEN_32] = {0};

      if(cfg->window > 0)
         snprintf(cmdWin, BUFLEN_32 -1, "-w %d", cfg->window);

      snprintf(cmdBuf, BUFLEN_128 -1, "iperf3 -c %s -p %d -t %d -P %d %s %s %s %s", 
               cfg->server_ip,
               cfg->server_port,
               cfg->duration,
               cfg->streams,
               cfg->revMode? "-R" : "",
               cfg->tcpMode? "": "-u",
               cfg->hwAcceleration? "-H":"",
               (cfg->window > 0)? cmdWin : "");
      bbcLog_verbose("cmdbuf: [%s]\n", cmdBuf);

      g_dbus_connection_call_sync(connection,
               BUS_NAME_IPERF, 
               BUS_PATH_IPERF, 
               INTF_NAME_IPERF, 
               METHOD_NAME_IPERF,
               g_variant_new ("(s)", cmdBuf),
               NULL, 
               G_DBUS_CALL_FLAGS_NONE, 
               -1, 
               NULL, 
               &err);
      if(err)
      {
         bbcLog_error("  D-Bus internal error: %s\n", err->message);
         g_error_free(err);
         return -1;
      }
   }
   
   return 0;
}

/*notifier is registered when checking prerequist or resuming test. 
* and is unregistered when stoping test
*/
static gboolean regster_notifier(void *request)
{
   if(0 != notify_valid_check(notify_handle_spd, request))
   {
      notify_handle_spd = notify_register(request);
      if(ID_INVALID == notify_handle_spd)
      {
         return FALSE;
      }
   }

   return TRUE;
}

static void spdservice_signalHandler (GDBusConnection  *connection __attribute__((unused)),
         const gchar      *sender_name __attribute__((unused)),
         const gchar      *object_path __attribute__((unused)),
         const gchar      *interface_name __attribute__((unused)),
         const gchar      *signal_name __attribute__((unused)),
         GVariant         *parameters,
         gpointer         user_data __attribute__((unused)))
{
   gchar *busname  = NULL;
   gchar *oldowner = NULL;
   gchar *newowner = NULL;

   g_variant_get (parameters, "(sss)", &busname, &oldowner, &newowner);
   if(g_strcmp0(busname, BUS_NAME_IPERF) == 0)
   {
      if(newowner[0] == '\0')
      {
         /*iPerf3 stopped*/
         bbcLog_verbose("  reported=%d. duration=%d\n", test_cfg.reported , test_cfg.duration);
         if(test_cfg.reported < (test_cfg.duration +1))
         {
            /*obnormal stopped: 
             *a)if ip address of iperf3 server is not reachable, iperf3 EU will stop
             *b)if iperf3 server stops, iperf3 EU will stop as well
            */
            json_object *payloadObj = NULL;
            json_object *tmpObj;
              
            bbcLog_verbose("service "BUS_NAME_IPERF" stopped\n");

            payloadObj = json_object_new_object();
            if(payloadObj)
            {
               tmpObj = json_object_new_int(IPERF3_STATUS_STOPPED);
               if(NULL != tmpObj)
                  json_object_object_add(payloadObj, "type", tmpObj);

               if(!spdTestOngoing)
                  tmpObj = json_object_new_string(EU_NAME_IPERF3" stopped, please check "EU_NAME_IPERF3" server[port] is reachable or not");
               else
                  tmpObj = json_object_new_string(EU_NAME_IPERF3" stopped, please check connection between broadcom device and "EU_NAME_IPERF3" server");
                  
               if(NULL != tmpObj)
                  json_object_object_add(payloadObj, "message", tmpObj);

               if(ID_INVALID != notify_handle_spd)
               {
                  const char *buf = g_strdup(json_object_to_json_string(payloadObj));
                  if(0 != notify_set(notify_handle_spd, (unsigned char *)buf, strlen(buf),PAYLOAD_TEXT))
                     bbcLog_debug("  failed to send scan result to client\n");
               }
               else
               {
                  bbcLog_verbose("  no notifier registered\n");
               }
 
               json_object_put(payloadObj);
            }
         }
         
         spdTestOngoing = FALSE;
      }
      else
      {
         bbcLog_verbose("service "BUS_NAME_IPERF" started\n");
      }
   }
}

static void register_serviceSignal(gboolean reg)
{
   if(reg)
   {
      if(0 == sigid_iperf3Service)
      {
         sigid_iperf3Service = g_dbus_connection_signal_subscribe(get_busConnection(),
              "org.freedesktop.DBus",
              "org.freedesktop.DBus",
              "NameOwnerChanged",
              "/org/freedesktop/DBus",
              NULL,
              G_DBUS_SIGNAL_FLAGS_NONE,
              spdservice_signalHandler,
              NULL,
              NULL);
      }
   }
   else if(sigid_iperf3Service > 0)
   {
      g_dbus_connection_signal_unsubscribe(get_busConnection(), sigid_iperf3Service);
   }
}
   

/*Do prerequisite check
* payload: JSON message to carry eeindex
* Items to check
*   EE check: installed, enabled?
*   DU check: installed
*   EU status: start it if EU not active
* return: null (res = RESULT_OK); or error message with res != RESULT_OK)
*/
static void * handle_checkCmd(void *request __attribute__((unused)), int *res, unsigned char *payload)
{
   guint status = DU_UNINSTLD;
   json_object *jsonObj = NULL, *eeObj;
   char *retBuf = NULL;   
   char errMsg[BUFLEN_256];   
  
   *res = RESULT_EINTERNAL;

   bbcLog_verbose("Prerequisite check: payload: %s\n", payload);

   jsonObj = json_tokener_parse((const char *)payload);
   if((NULL == jsonObj) || (!json_object_object_get_ex(jsonObj, "beepEE", &eeObj)))
   {
      bbcLog_error("  Invalid content of json command=%s\n", payload);
      *res = RESULT_EPKT;
      if(jsonObj)
         json_object_put(jsonObj);

      return NULL;
   }
   
   current_eeIdx =  json_object_get_int(eeObj); 
   if(current_eeIdx > EE_MAX)
   {
      bbcLog_error("  Invalid EE index: %d\n", current_eeIdx);
      *res = RESULT_EPKT;
      goto PRECHEK_EXIT;
   }

   if(!_isEEInstalled(current_eeIdx))
   {
      snprintf(errMsg, BUFLEN_256 -1,  "%s %s", eeName[current_eeIdx], ERRMSG_EE_UNINSTALLED);
      retBuf =  g_strdup(errMsg);
      goto PRECHEK_EXIT;
   }
   if(!_isEEActive(current_eeIdx))
   {
      snprintf(errMsg, BUFLEN_256 -1,  "%s %s", eeName[current_eeIdx], ERRMSG_EE_INACTIVE);
      retBuf =  g_strdup(errMsg);
      goto PRECHEK_EXIT;
   }

   if(RESULT_OK != get_pkgStatus(current_eeIdx, PKG_NAME_IPERF3, &status))
   {
      retBuf = g_strdup("Failed to get status of "PKG_NAME_IPERF3" package\n");
      goto PRECHEK_EXIT;
   }
   else if(DU_UNINSTLD == status)
   {
      retBuf = g_strdup(PKG_NAME_IPERF3" not installed. Please go to OpenPlat/DU&EU LCM/Repository tab to install it");
      goto PRECHEK_EXIT;
   }

   bbcLog_debug("%s package has been installed\n", PKG_NAME_IPERF3);

   if(NULL == eu_iperf3)
   {
      eu_iperf3 = g_malloc0 (sizeof(EU));
      if(NULL == eu_iperf3)
      {
         *res = RESULT_EMEM;
         goto PRECHEK_EXIT;
      }
   }

   if(0 == get_euInfo(current_eeIdx))
   {
      retBuf = g_strdup("Failed to get all information of "PKG_NAME_IPERF3" execution units");
      goto PRECHEK_EXIT;
   }

   *res = RESULT_OK;
   register_serviceSignal(TRUE);
   
   spdTestPreChkPassed = TRUE;  /*only here it is enabled*/

PRECHEK_EXIT:
   json_object_put(jsonObj);
   return retBuf;
}

static void *handle_getStatusCmd(void *request __attribute__((unused)), int *res, unsigned char *payload __attribute__((unused)))
{
   *res = RESULT_EMEM;
   json_object *jsonObj = NULL;
   json_object *tmpObj;
   char *retBuf;

   jsonObj = json_object_new_object();
   if(!jsonObj)
   {
      return NULL;
   }
   
   tmpObj = json_object_new_boolean(spdTestPreChkPassed);
   if(NULL != tmpObj)
      json_object_object_add(jsonObj, "precheckPassed", tmpObj);

   tmpObj = json_object_new_boolean(spdTestOngoing);
   if(NULL != tmpObj)
      json_object_object_add(jsonObj, "testOngoing", tmpObj);

   tmpObj = json_object_new_int(current_eeIdx);
   if(NULL != tmpObj)
      json_object_object_add(jsonObj, "currentEE", tmpObj);

   retBuf = g_strdup(json_object_to_json_string(jsonObj));   
   json_object_put(jsonObj);
   *res = RESULT_OK;
   
   bbcLog_verbose("status: %s\n", retBuf);
   return retBuf;
}

static void *handle_resumeCmd(void *request, int *res, unsigned char *payload __attribute__((unused)))
{
   *res = RESULT_OK;
    if(regster_notifier(request))
    {
      start_test(&test_cfg, SPDTEST_RESUME);
    }

    return NULL;
}


static void *handle_stopCmd(void *request __attribute__((unused)),
         int *res,
         unsigned char *payload)
{
   *res = RESULT_OK;
   
   if(payload)
   {
      json_object *levelObj;
      json_object *jsonObj = json_tokener_parse((const char *)payload);
      if((NULL == jsonObj) || (!json_object_object_get_ex(jsonObj, "level", &levelObj)))
      {
         bbcLog_error("  Invalid content of json command=%s\n", payload);
         *res = RESULT_EPKT;
         if(jsonObj)
            json_object_put(jsonObj);

         return NULL;
      }

      gint32 level = json_object_get_int(levelObj);
      if(SPDSTOP_COMPLETE == level)
      {
         start_test(NULL, SPDTEST_STOP); 
      }
      
      json_object_put(jsonObj);
   }
   else if(ID_INVALID != notify_handle_spd)
   {
      notify_unregister(notify_handle_spd);
      notify_handle_spd =  ID_INVALID;
   }

   return NULL;
}

/*payload carries configuration info in JSON foramt 
* Here is an example {"serverIp":"192.168.1.3", "port": 5201, "streams": 8, 
*   "reverse":true, "protocol":true, "hwacc":true}
* "serverIp" is a must-have item. default value for other items will be used if 
* corresponding item does not appear in payload
*/
static void *handle_startCmd(void *request, int *res, unsigned char *payload)
{
   json_object *jsonObj = NULL, *tmpObj;
   char *retBuf = NULL;
   
   *res = RESULT_EINTERNAL;

   if(!spdTestPreChkPassed)
   {
      bbcLog_error("  SpeedTest: prerequisite check not run/passed\n");
      return g_strdup("Please run Prerequisite check first");
   }

   bbcLog_verbose("payload: %s\n", payload);

   jsonObj = json_tokener_parse((const char *)payload);
   if((NULL == jsonObj)|| (!json_object_object_get_ex(jsonObj, "serverIp", &tmpObj)))
   {
      bbcLog_error("  Invalid content of JSON command=%s\n", payload);
      *res = RESULT_EPKT;
      if(jsonObj)
         json_object_put(jsonObj);

      return NULL;
   }
   
   memset(&test_cfg, 0, sizeof(test_cfg));
   /*default setting: reverse mode (server sends packet);
   * number of streams 1 (without parallel mode); without
   * hardware acceleration; use TCP.
   */
   test_cfg.revMode = TRUE;
   test_cfg.hwAcceleration = FALSE;
   test_cfg.streams = 1;
   test_cfg.tcpMode = TRUE;
   test_cfg.server_port =  5201;
   test_cfg.duration = 10;
   test_cfg.window = -1;
   
   /*TODO: check server IP is reachable. now the user is supposed to make sure
   * everything is OK, iPerf3 beep EU does not return any error info
   */
   snprintf(test_cfg.server_ip, sizeof(test_cfg.server_ip),  "%s", json_object_get_string(tmpObj));
   if (!genutil_validateIpAddress(test_cfg.server_ip))
   {
      bbcLog_error("  invalid server_ip\n");
      *res = RESULT_EPRAM;
      json_object_put(jsonObj);
      return g_strdup("Invalid server IP");
   }

   /*get other values to overwrite its default*/
   if(json_object_object_get_ex(jsonObj, "port", &tmpObj))
   {
      test_cfg.server_port =  json_object_get_int(tmpObj); 
   }
   if(json_object_object_get_ex(jsonObj, "streams", &tmpObj))
   {
      test_cfg.streams = json_object_get_int(tmpObj);
   }
   if(json_object_object_get_ex(jsonObj, "reverse", &tmpObj))
   {
      test_cfg.revMode = json_object_get_boolean(tmpObj); 
   }
   if(json_object_object_get_ex(jsonObj, "protocol", &tmpObj))
   {
      test_cfg.tcpMode = json_object_get_boolean(tmpObj); 
   }
   if(json_object_object_get_ex(jsonObj, "hwacc", &tmpObj))
   {
      test_cfg.hwAcceleration = json_object_get_boolean(tmpObj); 
   }
   if(json_object_object_get_ex(jsonObj, "duration", &tmpObj))
   {
      test_cfg.duration = json_object_get_int(tmpObj); 
   }
   if(json_object_object_get_ex(jsonObj, "window", &tmpObj))
   {
      test_cfg.window = json_object_get_int(tmpObj); 
   }

   if(start_eu(current_eeIdx))
   {
      if(0 == start_test(&test_cfg, SPDTEST_START))
      {
         if(!regster_notifier(request))
         {
            *res = RESULT_EINTERNAL;
            bbcLog_verbose("  failed to register notifier\n");
            retBuf =  g_strdup("Failed to register notifier");
         }
         else
         {
            *res = RESULT_OK;
         }
      }
      else
      {
         bbcLog_error("  failed to start iperf3(issue D-Bus command)\n");
         retBuf = g_strdup("Failed to start speed test");
      }
   }
   else
   {
      bbcLog_error("  Failed to start execution unit\n");
      retBuf = g_strdup("Failed to start speed test EU");
   }

   json_object_put(jsonObj);
   return retBuf;
}


static int spdTest_handler(int command, unsigned char *payload, void *request)
{
   int res = RESULT_ECMD;
   char *retBuf = NULL;

   target_handler handler = spdtest_handler_table[command];
   if(handler)
   {
      retBuf = (char *)handler(request, &res, (unsigned char *)payload);      
      if(RESULT_OK != res)
         bbcLog_error("Speedtest command %d has been executed [result code = %d]\n", command, res);
   }
   protocol_reply_set(request, res, (unsigned char *)retBuf, retBuf? strlen(retBuf): 0, PAYLOAD_TEXT);
   if(retBuf)
   {
      g_free(retBuf);
   }

   return RESULT_OK;
}

static int spdTest_prechecker(int command,  unsigned char *payload)
{
   if((command < CMD_SPEEDTEST_MIN) || (command > CMD_SPEEDTEST_MAX))
   {
      bbcLog_error("  SpeedTest: not supported command=0x%4x\n", command);
      return RESULT_ECMD;
   }

   if(((CMD_SPEEDTEST_PREREQCHK ==command) ||(CMD_SPEEDTEST_START ==command))
      && (!payload))
   {
      bbcLog_error("  SpeedTest: missing payload\n");
      return RESULT_EPKT;
   }
   
   return RESULT_OK;
}

void spdTest_init(void)
{
   protocol_target_register(PACKET_TARGET_SPEEDTEST, "speedtest", 
         spdTest_handler, 
         spdTest_prechecker);
}

