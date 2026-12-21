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
#include "airiq_core.h"

typedef enum
{
   CMD_AIRIQ_MIN = 0,
   /*Prerequisite Check
   * Parameter: none
   * Operation: check items: 
   *     BEE status, BEEP package Air-IQ status; start EU of the package
   *     register notifier, init airiq_core module
   *     TBD: driver/hardware capbility: support Air-IQ feature
   * return: if OK, return none; if failed, return error description message  
   */
   CMD_AIRIQ_PREREQ_CHK = CMD_AIRIQ_MIN,
   /*Shutdown
   * Parameter: none
   * Operation: stop all operations 
   *     unregister notifier
   *     uninit airiq_core module
   * return: if OK, return none; if failed, return error description message  
   */
   CMD_AIRIQ_PREREQ_SHUTDOWN,

   /*List available Wireless Interface: 
   * Parameter: none
   * Return:JSON string as below
   *     {"wliface": "wl0|wl1"}, "|" as splitter
   */
   CMD_AIRIQ_REG_IFACE_LIST,

   /*Start scan
   * Parameter: JSON string as below(mode: scan continuously or only once;
   *     type: channel utilization or spectrogram..
   *     {"mode": 1, "iface":"wl0", "type": 1}
   */
   CMD_AIRIQ_START_SCAN,
   CMD_AIRIQ_STOP_SCAN,
   CMD_AIRIQ_MAX,
}CmdAiriq;

#define NAME_AIRIQ_PACKAGE  "airiq"
#define NAME_AIRIQ_CLIENT       "airiqc"
#define NAME_AIRIQ_SERVER      "airiqd"
#ifdef RUN_SIMULATION
#define VER_AIRIQ_CLIENT            "1.0"
#define VER_AIRIQ_SERVER          "1.0"
#define EUID_AIRIQ_CLIENT          "BEE::airiqc::15"
#define EUID_AIRIQ_SERVER         "BEE::airiqd::14"
#endif

#define TIMEOUT_EUSTART_AIRIQ      (1000000)  /*1000ms*/
#define MAX_WAIT_AIRIQ                      (10)

typedef enum
{
   EU_INDEX_CLIENT = 0,
   EU_INDEX_SERVER,
   EU_INDEX_MAX
}EuIndex;

static int notify_handle = ID_INVALID;
static EU *beepEU_client; 
static EU *beepEU_server;
static gboolean airiqPreChkPassed;

static void * check_prereq(void *request, int *res, unsigned char *payload);
static void *shutdown_airiq(void *request, int *res, unsigned char *payload);
static void * get_wifi_iface_list(void *request, int *res, unsigned char *payload);
static void * start_scan(void *request, int *res, unsigned char *payload);
static void * stop_scan(void *request, int *res, unsigned char *payload);

/*Keep the sequence same as command value*/
static target_handler airiq_handler_table[] =
{
   check_prereq,
   shutdown_airiq,
   get_wifi_iface_list,
   start_scan,
   stop_scan,
   NULL,
};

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
   return isPkgInstalled(eeIdx, NAME_AIRIQ_PACKAGE, status);
#endif
}

/*Get EU info
*  return: number of EU info. 
*/
static guint get_airiq_eu_info(unsigned int eeIdx)
{
   guint nbr = 0;

   if((NULL == beepEU_client) || (NULL == beepEU_server)){
      bbcLog_error("Empty buffer to hold EU info\n");
      return nbr;
   }

#ifdef RUN_SIMULATION
   if(EE_BEE == eeIdx)
   {
      snprintf(beepEU_client->name, BUFLEN_32 -1,  "%s", NAME_AIRIQ_CLIENT);
      snprintf(beepEU_client->version, BUFLEN_32 -1,  "%s", VER_AIRIQ_CLIENT);
      snprintf(beepEU_client->euid, BUFLEN_64 -1,  "%s", EUID_AIRIQ_CLIENT);

      snprintf(beepEU_server->name, BUFLEN_32 -1,  "%s", NAME_AIRIQ_SERVER);
      snprintf(beepEU_server->version, BUFLEN_32 -1,  "%s", VER_AIRIQ_SERVER);
      snprintf(beepEU_server->euid, BUFLEN_64 -1,  "%s", EUID_AIRIQ_SERVER);
      nbr = 2;
   }
#else
   char nameList[BUFLEN_128];
   GPtrArray *euinfoArray = NULL;
   snprintf(nameList, BUFLEN_128 -1, "%s|%s", NAME_AIRIQ_CLIENT, NAME_AIRIQ_SERVER);
   euinfoArray = euInfoGet(eeIdx, (const char *)nameList);
   if(euinfoArray && euinfoArray->len > 0)
   {
      guint i,  len = euinfoArray->len;
      EU *buf = NULL;
      for(i=0; i<len; i++)
      {
         EU *eu = g_ptr_array_index(euinfoArray, i);
         if(g_strcmp0(eu->name, NAME_AIRIQ_CLIENT) == 0)
         {
            buf = beepEU_client;
            nbr++;
         }
         else if(g_strcmp0(eu->name, NAME_AIRIQ_SERVER) == 0)
         {
            buf = beepEU_server;
            nbr++;
         }

         if(buf)
         {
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

/*Check if demo program(EU) started or not)
*  Param:
*     @program(INPUT): EU ID
*  return EU_STARTED or EU_STOPPED
*/
static guint get_eu_status(guint eu_index)
{
#ifdef RUN_SIMULATION
   return EU_STARTED;
#else
   char cmd[BUFLEN_256];
   char *eu_name = NULL;
   
    if(EU_INDEX_CLIENT == eu_index)
       eu_name = NAME_AIRIQ_CLIENT;
    else if(EU_INDEX_SERVER == eu_index)
       eu_name = NAME_AIRIQ_SERVER;

   if(((g_strcmp0(eu_name, NAME_AIRIQ_CLIENT) != 0))
      && (g_strcmp0(eu_name, NAME_AIRIQ_SERVER) != 0))
   {
      bbcLog_error("Invalid EU name\n");
      return EU_STOPPED;
   }

   snprintf(cmd, BUFLEN_256 -1, "ps | grep %s | grep -v grep | grep -v lxc-execute >/dev/null", eu_name);
   if(0 == system(cmd))
      return EU_STARTED;
   else
      return EU_STOPPED;
#endif
}


/*start demo program. 
*  Param:
*     @item(INPUT): EU ID
*  return: RESULT_OK: program started; others: Failed to start program
*/
static guint start_airiq_eu(unsigned int eeIdx, guint32 euIndex)
{
   guint ret = RESULT_OK;
   EU * eu_info = NULL;
   
   if(EU_INDEX_CLIENT == euIndex)
      eu_info = beepEU_client;
   else if(EU_INDEX_SERVER == euIndex)
      eu_info = beepEU_server;
   else
      return RESULT_EINTERNAL;
   
   if(EU_STARTED == get_eu_status(euIndex))
      return RESULT_OK;

   bbcLog_verbose("Start program %s\n", eu_info->name);
#ifndef RUN_SIMULATION
   ret = euStateChange(eeIdx, eu_info->euid, eu_info->name, eu_info->version, START);
#endif

   return ret;
}

static gboolean handle_fft (guint32 type, guint32 subtype, void *data)
{
   if(NULL == data)
      return FALSE;
      
   if((AIRIQ_EVENT_DATA_RECEIVED == type) 
         && ((SCAN_TYPE_SPEC == subtype) ||(SCAN_TYPE_PER == subtype) || (SCAN_TYPE_EQU == subtype)))
   {
      AirIQFFTData *fftData = data;
      if(ID_INVALID != notify_handle)
      {
         if(0 != notify_set(notify_handle, (unsigned char *)fftData, fftData->totalLen,PAYLOAD_BINARY))
            bbcLog_debug("Failed to send fft data to client\n");
      }      
   }

   return TRUE;
}

static gboolean airiq_callback (guint32 type, guint32 subtype, void *data)
{
   json_object *ovl_payload = NULL;
   ScanResultChUtil *scan_result;
   ChUtilWIntData *chUtil;
   GPtrArray *intEvent = NULL;
   guint32 i;
   
   bbcLog_verbose(" AirIQ event received[type=%d]\n", type);
   if(NULL == data)
   {
      return FALSE;
   }

   ovl_payload = json_object_new_object();
   if(ovl_payload)
   {
      json_object* typeObj = json_object_new_int(type);
      if(NULL != typeObj)
         json_object_object_add(ovl_payload, "type", typeObj);
         
      json_object* payloadObj = json_object_new_int(subtype);
      if(NULL != payloadObj)
         json_object_object_add(ovl_payload, "payload", payloadObj);

      if(AIRIQ_EVENT_DATA_RECEIVED == type)
      {
         scan_result = data;
         chUtil = scan_result->channel_util;
         intEvent = scan_result->int_event;
         
         json_object *chutilsObj = json_object_new_object();
         if(NULL != chutilsObj)
         {            
            json_object *timeObj = json_object_new_int(chUtil->time_stamp);
            if(NULL != timeObj)
               json_object_object_add(chutilsObj, "timestamp", timeObj);

            json_object *seqObj = json_object_new_int(chUtil->seq_number);
            if(NULL != seqObj)
               json_object_object_add(chutilsObj, "sequence", seqObj);

            json_object *chutilObj  = json_object_new_array();
            if(NULL != chutilObj)
            {      
               for(i=0; i<chUtil->ch_entries; i++)
               {
                  json_object *chEntryObj = json_object_new_object();
                  if(NULL != chEntryObj)
                  {               
                     json_object *nbrObj = json_object_new_int(chUtil->cu_array[i].channel_num);
                     if(NULL != nbrObj)
                        json_object_object_add(chEntryObj, "number", nbrObj);

                     json_object *nwlanutilObj = json_object_new_int(chUtil->cu_array[i].non_wlan_util);
                     if(NULL != nwlanutilObj)
                        json_object_object_add(chEntryObj, "nwlanutil", nwlanutilObj);

                     json_object *totalutilObj = json_object_new_int(chUtil->cu_array[i].total_util);
                     if(NULL != totalutilObj)
                        json_object_object_add(chEntryObj, "totalutil", totalutilObj);  

                     json_object *intChUtilObj  = json_object_new_array();
                     guint32 j;
                     if(NULL != intChUtilObj)
                     {
                        for(j=0; j<INT_PER_CHANNEL; j++)
                        {
                           json_object *intChEntryObj = json_object_new_object();
                           if(NULL != intChEntryObj)
                           {
                              json_object *intTypeObj = json_object_new_int(chUtil->cu_array[i].channel_int[j].int_type);
                               if(NULL != intTypeObj)
                                 json_object_object_add(intChEntryObj, "inttype", intTypeObj);

                              json_object *intChUtilObj2 = json_object_new_int(chUtil->cu_array[i].channel_int[j].channel_util);
                               if(NULL != intChUtilObj2)
                                 json_object_object_add(intChEntryObj, "chutil", intChUtilObj2);

                              json_object_array_add(intChUtilObj, intChEntryObj);
                           }                        
                        }
 
                        json_object_object_add(chEntryObj, "intchutil", intChUtilObj);
                     }
                    json_object_array_add(chutilObj, chEntryObj);
                  }               
               }        
               json_object_object_add(chutilsObj, "chutil", chutilObj);
            }
            json_object_object_add(ovl_payload, "chutils", chutilsObj);
         }

         json_object *interferenceObj = json_object_new_array();
         if(NULL != interferenceObj)
         {
            if(intEvent && intEvent->len > 0)
            {
               bbcLog_debug("  interferer count: %d\n", intEvent->len);
               json_object *intEntryObj, *timestamp, *inttype, *intID, *chutil, *rssi,*freq, *impchCnt, *impchs;               
               for(i = 0; i < intEvent->len; i++)
               {
                  IntEvent *entry = g_ptr_array_index(intEvent, i);
                  intEntryObj = json_object_new_object();
                  if(NULL != intEntryObj)
                  {
                     timestamp = json_object_new_int(entry->Timestamp);
                     if(NULL != timestamp)
                        json_object_object_add(intEntryObj, "timestamp", timestamp);
                        
                     inttype = json_object_new_int(entry->InterfererType);
                     if(NULL != inttype)
                        json_object_object_add(intEntryObj, "inttype", inttype);
                        
                     intID = json_object_new_int(entry->InterfererId);
                     if(NULL != intID)
                        json_object_object_add(intEntryObj, "intid", intID);
                        
                     chutil = json_object_new_int(entry->ChanUtil);
                     if(NULL != chutil)
                        json_object_object_add(intEntryObj, "chutil", chutil);
                        
                     rssi = json_object_new_int(entry->RssiDbm);                     
                     if(NULL != rssi)
                        json_object_object_add(intEntryObj, "rssidm", rssi);
                        
                     freq = json_object_new_int(entry->FreqKhz);
                     if(NULL != freq)
                        json_object_object_add(intEntryObj, "freqKhz", freq);
                        
                     impchCnt = json_object_new_int(entry->ImpactedChannelCount);
                     if(NULL != impchCnt)
                        json_object_object_add(intEntryObj, "impkchcnt", impchCnt);
                        
                     impchs = json_object_new_string(entry->ImpactedChannels);
                     if(NULL != impchs)
                        json_object_object_add(intEntryObj, "impkchs", impchs);

                     json_object_array_add(interferenceObj, intEntryObj);
                  }                  
               }               
            }
            json_object_object_add(ovl_payload, "interference", interferenceObj);

            if(intEvent)
               g_ptr_array_free(intEvent, TRUE);
         }
      }
      else if(AIRIQ_EVENT_ONLINE_CHANGE == type)
      {
         json_object* onlineObj = json_object_new_int(*(guint32 *)data);
         if(NULL != onlineObj)
            json_object_object_add(ovl_payload, "online", onlineObj);
      }else if(AIRIQ_EVENT_SCAN_COMPLETE == type)
      {
         json_object* completeObj = json_object_new_int(*(guint32 *)data);
         if(NULL != completeObj)
            json_object_object_add(ovl_payload, "complete", completeObj);
      }
   }
   else
      return FALSE;

   if(ID_INVALID != notify_handle)
   {
      const char *buf = json_object_to_json_string(ovl_payload);
      if(0 != notify_set(notify_handle, (unsigned char *)buf, strlen(buf),PAYLOAD_TEXT))
         bbcLog_debug("Failed to send scan result to client\n");
   }
   else
      bbcLog_verbose("  No notifier registered\n");

   json_object_put(ovl_payload);
   return TRUE;
}

static void * check_prereq(void *request, int *res, unsigned char *payload)
{
   guint status = DU_UNINSTLD;
   guint i, euIndex = EU_INDEX_CLIENT;
   json_object *jsonObj = NULL, *eeObj;
   *res = RESULT_EINTERNAL;
   char errMsg[BUFLEN_256];

   unsigned int eeIdx = EE_BEE;

   jsonObj = json_tokener_parse((const char *)payload);
   if((NULL == jsonObj) || (!json_object_object_get_ex(jsonObj, "beepEE", &eeObj)))
   {
      bbcLog_error("  Invalid content of json command=%s\n", payload);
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
      json_object_put(jsonObj);
      return NULL;
   }

   if(!_isEEInstalled(eeIdx))
   {
      snprintf(errMsg, BUFLEN_256 -1,  "%s %s", eeName[eeIdx], ERRMSG_EE_UNINSTALLED);
      json_object_put(jsonObj);
      return g_strdup(errMsg);
   }
   if(!_isEEActive(eeIdx))
   {
      snprintf(errMsg, BUFLEN_256 -1,  "%s %s", eeName[eeIdx], ERRMSG_EE_INACTIVE);
      json_object_put(jsonObj);
      return g_strdup(errMsg);
   }

   if(RESULT_OK != get_package_status(eeIdx, &status))
   {
      json_object_put(jsonObj);
      return g_strdup("Failed to get status of "NAME_AIRIQ_PACKAGE" package\n");
   }
   else if(DU_UNINSTLD == status)
   {
      json_object_put(jsonObj);
      return g_strdup(NAME_AIRIQ_PACKAGE" not installed. Please go to OpenPlat/DU&EU LCM/Repository tab to install it");
   }

   bbcLog_debug("%s package has been installed\n", NAME_AIRIQ_PACKAGE);

   if(NULL == beepEU_client)
      beepEU_client = g_malloc0 (sizeof(EU));
   if(NULL == beepEU_server)
      beepEU_server = g_malloc0 (sizeof(EU));
   if((NULL == beepEU_client) ||(NULL == beepEU_server))
   {
      bbcLog_error("Not enough memory to hold EU info\n");
      *res = RESULT_EMEM;
      json_object_put(jsonObj);
      return NULL;
   }

   if(2 != get_airiq_eu_info(eeIdx))
   {
      json_object_put(jsonObj);
      return g_strdup("Failed to get all information of Airiq execution units");
   } 
   
   if(RESULT_OK != (*res = start_airiq_eu(eeIdx, EU_INDEX_CLIENT)))
   {
      json_object_put(jsonObj);
      return g_strdup("Failed to start program(airiqc)");
   }
   if(RESULT_OK != (*res = start_airiq_eu(eeIdx, EU_INDEX_SERVER)))
   {
      json_object_put(jsonObj);
      return g_strdup("Failed to start program(airiqd)");
   }
   for(i=0; i<MAX_WAIT_AIRIQ; i++)
   { 
      if(EU_STARTED == get_eu_status(euIndex))
      {
         euIndex += 1;
         if(euIndex >= EU_INDEX_MAX)
         {
            bbcLog_debug("All airiq programs have been started (%d)\n", i);
            break;
         }
      }
      util_sleep(TIMEOUT_EUSTART_AIRIQ);
   }
   if(euIndex < EU_INDEX_MAX)
   {
      *res = RESULT_EINTERNAL;
      json_object_put(jsonObj);
      return g_strdup("Not all airiq programs have been started\n");
   }

   if(0 != notify_valid_check(notify_handle, request))
   {
      notify_handle = notify_register(request);
      if(ID_INVALID == notify_handle)
      {
         *res = RESULT_EINTERNAL;
         json_object_put(jsonObj);
         return g_strdup("Failed to register notifier");
      }
   }
   else
      bbcLog_verbose("Notifier: no action. It has been registered already\n");

   if(AIRIQ_OK != airiq_core_init(airiq_callback))
   {
      *res = RESULT_EINTERNAL;
      json_object_put(jsonObj);
      return g_strdup("Failed to initialize airiq");
   }
   airiqPreChkPassed = TRUE;  /*only here it is enabled*/
   json_object_put(jsonObj);
   
   return NULL;
}

static void *shutdown_airiq(void *request __attribute__((unused)),
                            int *res __attribute__((unused)),
                            unsigned char *payload __attribute__((unused)))
{
   if(ID_INVALID != notify_handle)
   {
      notify_unregister(notify_handle);
      notify_handle =  ID_INVALID;
   }

   airiq_core_uninit();
   airiqPreChkPassed = FALSE;
   return NULL;
}


static void * get_wifi_iface_list(void *request __attribute__((unused)), int *res, unsigned char *payload __attribute__((unused)))
{
   char *pStr, *iface_buf = NULL;
   GPtrArray *wliface_array = airiq_core_wliface_get();
   if(wliface_array)
   {
      guint i;
      char buf[BUFLEN_128] = {0};
      guint len = 0;

      for(i=0; i<wliface_array->len; i++)
      {
         char *name = g_ptr_array_index(wliface_array, i);
         if(0 == i)
            snprintf(buf, BUFLEN_128 -1, "%s", name);
         else
            snprintf(buf + len, BUFLEN_128 -len -1, "|%s", name);
         len = strlen(buf);
      }      

      iface_buf = g_strdup("{\"wliface\":\"");
      if(wliface_array->len > 0)
         pStr = g_strconcat(iface_buf, buf, "\"}", NULL);
      else
         pStr = g_strconcat(iface_buf, "\"}", NULL);

      g_free(iface_buf);
      iface_buf = pStr;

      g_ptr_array_free(wliface_array, TRUE);
   }
   else
      *res = RESULT_EINTERNAL;

   bbcLog_verbose("  JSON string of wifi interface list=%s.\n", iface_buf);
   return (void *)iface_buf;
}

/*Payload example: {"mode": 1, "iface":"wl0", "type": 1}*/
static void * start_scan(void *request __attribute__((unused)), int *res, unsigned char *payload)
{
   json_object *jsonObj = NULL;
   json_object * modeObj = NULL;
   json_object * typeObj = NULL;
   json_object * ifaceObj = NULL;
   char *retBuf = NULL;

   ScanMode mode;
   ScanType type;
   const char *iface;
   airiq_handler scan_handler = NULL;

   bbcLog_verbose("  Parameter of start scan: %s\n", (char *)payload);

   jsonObj = json_tokener_parse((char *)payload);
   if(!jsonObj)
   {
      *res = RESULT_EPKT;
      bbcLog_error("  Invalid JSON string\n");
      return NULL;
   }

   if(!json_object_object_get_ex(jsonObj, "mode", &modeObj)
         || !json_object_object_get_ex(jsonObj, "type", &typeObj)
         || !json_object_object_get_ex(jsonObj, "iface", &ifaceObj))
   {
      *res = RESULT_EPKT;
      bbcLog_error("  Missing parameter\n");
      json_object_put(jsonObj);
      return NULL;
   }

   mode = (ScanMode)json_object_get_int(modeObj);
   type   = (ScanType)json_object_get_int(typeObj);
   iface  =  json_object_get_string(ifaceObj);
   if(SCAN_TYPE_CHQ == type)
      scan_handler =  airiq_callback;
   else
      scan_handler = handle_fft;

   /*check if prestarted scan is running*/
   guint32 startResult = airiq_core_start_scan((const char *)iface, mode, type, scan_handler);
   if(AIRIQ_OK != startResult)
   {
      if(AIRIQ_EMSTART == startResult)
         retBuf = g_strdup("Please stop previous scan first\n");
      else if(AIRIQ_EOFFLINE == startResult)
         retBuf = g_strdup("Airiq EU not running");
      else
         retBuf = g_strdup("Failed to start scan\n");
      *res = RESULT_EINTERNAL;
   }

   json_object_put(jsonObj);
   return (void *)retBuf;
}

static void * stop_scan(void *request __attribute__((unused)),
                        int *res __attribute__((unused)),
                        unsigned char *payload __attribute__((unused)))
{
   airiq_core_stop_scan();

   return NULL;
}


static int airiq_request_handler(int command, unsigned char *payload, void *request)
{
   int res = RESULT_OK;
   char *retBuf = NULL;

   target_handler handler = airiq_handler_table[command];
   if(handler)
      retBuf = (char *)handler(request, &res, (unsigned char *)payload);
   bbcLog_verbose("airiq command %d has been executed [%d]\n", command, res);
   protocol_reply_set(request, res, (unsigned char *)retBuf, retBuf? strlen(retBuf): 0, PAYLOAD_TEXT);
   if(retBuf)
      g_free(retBuf);

   return RESULT_OK;
}

static int airiq_request_checker(int command,  unsigned char *payload)
{
   if((command < CMD_AIRIQ_MIN) || (command >= CMD_AIRIQ_MAX))
   {
      bbcLog_error("  Airiq: Not supported command=0x%4x\n", command);
      return RESULT_ECMD;
   }

   if(((CMD_AIRIQ_START_SCAN ==command) ||(CMD_AIRIQ_PREREQ_CHK ==command))
      && (!payload))
   {
      bbcLog_error("  Airiq: Invalid parameter\n");
      return RESULT_EPKT;
   }
   
   return RESULT_OK;
}

void airiq_init(void)
{
   protocol_target_register(PACKET_TARGET_AIRIQ, "airiq", 
         airiq_request_handler, 
         airiq_request_checker);
}

