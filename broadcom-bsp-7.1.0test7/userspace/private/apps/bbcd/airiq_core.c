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

#include <string.h>

#include "config.h"
#include "airiq_core.h"
#include "log.h"
#include "util.h"

#ifdef RUN_SIMULATION
   #define DBUS_BUS_TYPE            G_BUS_TYPE_SESSION
#else
   #define DBUS_BUS_TYPE            G_BUS_TYPE_SYSTEM
#endif

/*D-Bus part*/
#define NAME_AIRIQC        "com.broadcom.airiq_client"
#define NAME_AIRIQD        "com.broadcom.airiq_server"
#define NAME_IFACE_AIRIQC       NAME_AIRIQC
#define NAME_IFACE_AIRIQD      NAME_AIRIQD

#define PATH_AIRIQC          "/com/broadcom/airiq_client"
#define PATH_AIRIQD         "/com/broadcom/airiq_server"

#define SIGNAL_SCANRESULT_CU        "ScanResult_CU_INT"
#define SIGNAL_SCANRESULT_FFT        "ScanResults_FFT"

#define MAX_WL_IFACE                (4)
#define WLIFACE_IDX_INVALID   (MAX_WL_IFACE)

typedef enum
{
   SCAN_STATE_STOPPED = 0,
   SCAN_STATE_RUNNING,
   SCAN_STATE_STOPPING,
   SCAN_STATE_MAX
}ScanState;

typedef struct
{
   /*Signals to check if client or server online or not*/
   guint  sigid_service;

   /*Scan*/
   ScanMode mode;
   ScanType   type;
   ScanBand  band;
   guint           sigid_scan_result;
   airiq_handler scan_handler;
   guint32 iface_index;

   gboolean client_online;
   gboolean server_online;
   gboolean service_started;

   airiq_handler state_change_handler;  
   
   gchar *wl_iface[MAX_WL_IFACE];
   guint32 endian;
}AiriqContext;

typedef void (*airiq_signal_handler)(GDBusConnection  *connection __attribute__((unused)), \
         const gchar      *sender_name,  \
         const gchar      *object_path __attribute__((unused)),  \
         const gchar      *interface_name __attribute__((unused)),  \
         const gchar      *signal_name,  \
         GVariant         *parameters,     \
         gpointer         user_data);


#define TIME_SECOND                         (1000)    /*mili seconds*/
#define SCAN_INTERVAL                     (2)        /*interval(second) per cycle. change this value to specify 
                                                   * how many seconds per cycle
                                                   */
#define TIMEOUT_SOURCE_INTERVAL  (SCAN_INTERVAL * TIME_SECOND)  /*setup value for source timer*/


static AiriqContext airiqContext;
static gboolean bContextedInited = FALSE;

#define AIRIQ_CHECK()  \
   do { \
      if((!airiqContext.client_online) || (!airiqContext.server_online)) \
         return AIRIQ_EOFFLINE; \
   } while (0)

static GDBusConnection * get_dbus_connection(void)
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

static void scan_result_fft_handler (GDBusConnection  *connection __attribute__((unused)),
         const gchar      *sender_name __attribute__((unused)),
         const gchar      *object_path __attribute__((unused)),
         const gchar      *interface_name __attribute__((unused)),
         const gchar      *signal_name __attribute__((unused)),
         GVariant         *parameters,
         gpointer         user_data)
{
   AiriqContext *context = user_data;
   AirIQFFTData *fftData = NULL;
   gint32 status = 0;
   gchar *message = NULL;
   guint32 type;
   GVariant *fft= NULL;
   GVariantIter *binIter = NULL;
   guint32 subType, timeStamp, binCount, startFreq, stopFreq, band, fftRes;
   guint32 i = 0;
   guint32 totalLen;
   if (!g_variant_is_of_type (parameters, G_VARIANT_TYPE ("((is)(uv))")))
   {
      bbcLog_error(" Invalid data format: %s\n", g_variant_get_type_string(parameters));
      return;
   }

   g_variant_get(parameters, "((is)(uv))", &status, &message, &type, &fft);
   if(( 0 != status)  || !g_variant_is_of_type (fft, G_VARIANT_TYPE ("(uuuuuuua(yy))")))
   {
      bbcLog_error("Invalid data: %s\n", message);
      g_variant_unref(fft);
      return;
   }

   g_variant_get (fft, "(uuuuuuua(yy))", &subType, &timeStamp, &binCount, 
         &startFreq, &stopFreq, &band, &fftRes, &binIter);
   bbcLog_verbose("sub type=%d. time stamp=%d. bin count=%d. start freq=%d. stop freq=%d. band=%d. fft resolution=%d\n",
         subType, timeStamp,
         binCount, startFreq,
         stopFreq, band,
         fftRes);

   totalLen = sizeof(AirIQFFTData) + binCount * sizeof(AirIQFFTBin);
   fftData = g_malloc0(totalLen);
   if(fftData == NULL)
   {
      bbcLog_error("No enough memory\n");
      goto FFT_EXIT;
   }
   
   fftData->endian = context->endian;
   fftData->totalLen  = totalLen;
   fftData->offset = sizeof(AirIQFFTData);
   fftData->timeStamp     = timeStamp;
   fftData->binCount        = binCount;
   fftData->startFreqKhz = startFreq;
   fftData->stopFreqKhz = stopFreq;
   fftData->band               = band;
   fftData->fftResHz        = fftRes;
   AirIQFFTBin*bins =  (AirIQFFTBin*)(fftData + 1);
   
   while(i < binCount && g_variant_iter_loop(binIter, "(yy)", &(bins[i].peakDb), &bins[i].magDb))
   {
      i++;
   }

   if(context->scan_handler)
      context->scan_handler(AIRIQ_EVENT_DATA_RECEIVED,type, (void*)fftData);

   g_free(fftData);

FFT_EXIT:
   g_variant_iter_free (binIter); 
   g_variant_unref(fft);
}

static void scan_result_cu_handler (GDBusConnection  *connection __attribute__((unused)),
         const gchar      *sender_name __attribute__((unused)),
         const gchar      *object_path __attribute__((unused)),
         const gchar      *interface_name __attribute__((unused)),
         const gchar      *signal_name __attribute__((unused)),
         GVariant         *parameters,
         gpointer         user_data)
{
   /*TBD: parse result. send result back via scan_handler*/
   GVariant *chUtilData= NULL;
   GVariant *chInterData= NULL;
   GVariantIter *utilIter = NULL;
   GVariantIter *utilChIntIter = NULL;
   GVariantIter *interfererIter = NULL;
   gint32 status = 0;
   gchar *message = NULL;
   guint32 type;
   guint32 eventID;
   guint32 count, i = 0, j;
   guint32 intCnt = 0;
   GPtrArray *int_events;
   ChUtilWIntData chUtilIntData;
   ScanResultChUtil scanResult_chUtil;
   const gchar *impactedChs = NULL;

   AiriqContext *context = user_data;

   bbcLog_verbose(" Got scan result: %s\n", g_variant_get_type_string(parameters));

   if (!g_variant_is_of_type (parameters, G_VARIANT_TYPE ("((is)(uvv))")))
    return;

   memset(&chUtilIntData, 0, sizeof(ChUtilWIntData));   
   int_events = g_ptr_array_new();
   
   g_variant_get(parameters, "((is)(uvv))", &status, &message, &type, &chUtilData, &chInterData);
   bbcLog_verbose(" type of cu: %s. type of interferer: %s\n", g_variant_get_type_string(chUtilData), g_variant_get_type_string(chInterData));

   if(( 0 != status)  || !g_variant_is_of_type (chUtilData, G_VARIANT_TYPE ("(uuua(uuua(uu)))"))
         || !g_variant_is_of_type (chInterData, G_VARIANT_TYPE ("(ua(uuuuiuus))")))
   {
      bbcLog_debug("Invalid data. status=%d\n",status);
      g_variant_unref(chUtilData);
      g_variant_unref(chInterData);
      return;
   }

   /*Parsing channel uitilization data*/
   g_variant_get (chUtilData, "(uuua(uuua(uu)))", &eventID, &chUtilIntData.time_stamp, &chUtilIntData.seq_number, &utilIter);
   count = g_variant_iter_n_children(utilIter);
   if(count > MAX_CHANNELS)
      count = MAX_CHANNELS;
   chUtilIntData.ch_entries = count;

   if(count > 0)
   {
      /* g_variant_iter_loop is really only useful when unpacking into #GVariant or
      * #GVariantIter in order to allow you to skip the call to g_variant_unref() or 
      * g_variant_iter_free(). but For most cases you should use g_variant_iter_next()
      */
      while(i < count && g_variant_iter_next(utilIter, "(uuua(uu))", &(chUtilIntData.cu_array[i].channel_num), 
               &(chUtilIntData.cu_array[i].non_wlan_util),
               &(chUtilIntData.cu_array[i].total_util),&utilChIntIter))
      {
         guint32 chIntEntries = g_variant_iter_n_children(utilChIntIter); 
         if(chIntEntries > INT_PER_CHANNEL)
            chIntEntries = INT_PER_CHANNEL;

         j = 0;
         while(j < chIntEntries && g_variant_iter_loop(utilChIntIter, "(uu)", 
               &(chUtilIntData.cu_array[i].channel_int[j].int_type),
               &(chUtilIntData.cu_array[i].channel_int[j].channel_util)))
         {
            j++;
         }
         g_variant_iter_free (utilChIntIter);
         
         i++;         
      }
   }
   g_variant_iter_free (utilIter);
   
   /*Parsing interference data*/
   g_variant_get (chInterData, "(ua(uuuuiuus))", &eventID, &interfererIter);
   intCnt = g_variant_iter_n_children(interfererIter); 
   if(intCnt > 0)
   {
      IntEvent *intEntry = g_malloc0(sizeof(IntEvent));
      while(g_variant_iter_loop(interfererIter, "(uuuuiuu&s)", &intEntry->Timestamp,
         &intEntry->InterfererType,
         &intEntry->InterfererId,
         &intEntry->ChanUtil,
         &intEntry->RssiDbm,
         &intEntry->FreqKhz,
         &intEntry->ImpactedChannelCount,
         &impactedChs))
      {
         strncpy(intEntry->ImpactedChannels, impactedChs, BUFLEN_256 - 1);
         g_ptr_array_add(int_events, (gpointer)intEntry);
         intEntry = g_malloc0(sizeof(IntEvent));
      }
   }
   g_variant_iter_free (interfererIter);

   scanResult_chUtil.channel_util = &chUtilIntData;
   scanResult_chUtil.int_event      = int_events;
   
   if(context->scan_handler)
      context->scan_handler(AIRIQ_EVENT_DATA_RECEIVED,type, &scanResult_chUtil);

   g_variant_unref(chUtilData);
   g_variant_unref(chInterData);
}

static guint32 start_scan(ScanType type)
{
   GVariant *result = NULL;
   GError *err = NULL;
   result = g_dbus_connection_call_sync(get_dbus_connection(),
            NAME_AIRIQC, 
            PATH_AIRIQC, 
            NAME_IFACE_AIRIQC, 
            "StartAnalysis",
            g_variant_new ("(u)", type),
            G_VARIANT_TYPE("(is)"), 
            G_DBUS_CALL_FLAGS_NONE, 
            -1, 
            NULL, 
            &err); 
   if(NULL == result)
   {
      if(err)
      {
         bbcLog_error("DBus internal error: %s\n", err->message);
         g_error_free(err);
         return AIRIQ_EDBUS;
      }
   }
   else
   {
      gint32 retcode = 0;
      char *desc;
      g_variant_get(result, "(is)", &retcode, &desc);   
      bbcLog_debug("  startscan: result=%d.description:%s.\n", retcode, desc);
      g_variant_unref(result);
      if(retcode != 0)
         return AIRIQ_ERROR;
   }

   return AIRIQ_OK;
}

static guint32 stop_scan(void)
{
   GVariant *result = NULL;
   GError *err = NULL;
   result = g_dbus_connection_call_sync(get_dbus_connection(),
            NAME_AIRIQC, 
            PATH_AIRIQC, 
            NAME_IFACE_AIRIQC, 
            "StopAnalysis",
            NULL, 
            NULL,
            G_DBUS_CALL_FLAGS_NONE, 
            -1, 
            NULL, 
            &err); 

   if(err)
   {
      bbcLog_error("DBus internal error: %s\n", err->message);
      g_error_free(err);
      return AIRIQ_EDBUS;
   }else if(result)
      g_variant_unref(result);

   return AIRIQ_OK;
}




static void service_signal_handler (GDBusConnection  *connection __attribute__((unused)),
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
   gboolean online = TRUE;
   gboolean report = FALSE;
   AiriqContext *context = &airiqContext;   

   g_variant_get (parameters, "(sss)", &busname, &oldowner, &newowner);
   if(g_strcmp0(busname, NAME_AIRIQC) == 0)
   {
      g_variant_get (parameters, "(sss)", &busname, &oldowner, &newowner);
      online= (newowner[0] != '\0')? TRUE:FALSE;
      if(context->client_online != online)
      {
         context->client_online = online;
         report = TRUE;
         bbcLog_debug("%s %s\n", NAME_AIRIQC, airiqContext.client_online? "online":"offline"); 
      }      
   }
   else if(g_strcmp0(busname, NAME_AIRIQD) == 0)
   {
      g_variant_get (parameters, "(sss)", &busname, &oldowner, &newowner);
      online = (newowner[0] != '\0')? TRUE:FALSE;
      if(context->server_online != online)
      {
         context->server_online = online;
         report = TRUE;
         bbcLog_debug("%s %s\n", NAME_AIRIQD, context->server_online? "online":"offline"); 
      }
      if(!online)
         context->service_started = FALSE;
   }

   if(report && (NULL != context->state_change_handler))
   {
      guint32 status = (context->server_online? 2: 0) + (context->client_online? 1: 0);
      context->state_change_handler(AIRIQ_EVENT_ONLINE_CHANGE, 0, &status);
   }
}

static guint32 check_wliface_status(char *wl_name, gboolean *bUp)
{
   GVariant *result = NULL;
   guint32 retCode = AIRIQ_OK;
   GError *err = NULL;
   result = g_dbus_connection_call_sync(get_dbus_connection(),
            NAME_AIRIQD, 
            PATH_AIRIQD, 
            NAME_IFACE_AIRIQD, 
            "GetWlanCardStatus",
            NULL,
            G_VARIANT_TYPE("(a(si))"), 
            G_DBUS_CALL_FLAGS_NONE, 
            -1, 
            NULL, 
            &err); 

   if(err)
   {
      bbcLog_error("DBus internal error: %s\n", err->message);
      g_error_free(err);
      retCode = AIRIQ_EDBUS; 
   }
   else
   {
      GVariantIter *ifaceIter = NULL;
      g_variant_get(result, "(a(si))", &ifaceIter);
      const gchar *name = NULL;
      gint32 status = 0;
      while(g_variant_iter_loop(ifaceIter, "(&si)", &name, &status))
      {
         bbcLog_verbose(" WL interface %s: %d\n", name, status);
         *bUp = (status == 1)? TRUE:FALSE;
         strncpy(wl_name, name, BUFLEN_32 -1);
         break;  /*only one entry*/
      }
      g_variant_iter_free(ifaceIter);
      g_variant_unref(result);
   }

   return retCode;  
}

static gboolean check_service_status(const char *service_name)
{
   GVariant * result = NULL;
   GError	* err = NULL; 
   gboolean bOnline = FALSE;
   
   GDBusConnection * connection = get_dbus_connection();
   if(NULL == connection)
   {
      return bOnline;
   }

   result = g_dbus_connection_call_sync(connection,
               "org.freedesktop.DBus", 
               "/org/freedesktop/DBus", 
               "org.freedesktop.DBus", 
               "NameHasOwner",
               g_variant_new("(s)", service_name), 
               G_VARIANT_TYPE("(b)"), 
               G_DBUS_CALL_FLAGS_NONE, 
               -1, 
               NULL, 
               &err); 

   if(NULL == result)
   {
      bbcLog_error("DBus internal error: %s\n", err->message);
      g_error_free(err);  
   }
   else
   {      
      g_variant_get (result, "(b)", &bOnline);
      bbcLog_debug("service %s %s\n", service_name, bOnline? "online":"offline");
      g_variant_unref(result);
   }

   return bOnline;
}

static guint32 register_service_status_notifier(gboolean toRegister)
{
   AiriqContext *context = &airiqContext;
   if(toRegister)
   {
      if(0 == context->sigid_service)
      {
      context->sigid_service = g_dbus_connection_signal_subscribe (get_dbus_connection(),
              "org.freedesktop.DBus",
              "org.freedesktop.DBus",
              "NameOwnerChanged",
              "/org/freedesktop/DBus",
              NULL,
              G_DBUS_SIGNAL_FLAGS_NONE,
              service_signal_handler,
              context,
              NULL);
      }
      bbcLog_debug("Signal NameOwnerChanged registered: id = %d\n", context->sigid_service);
   }
   else if(context->sigid_service > 0)
   {
      g_dbus_connection_signal_unsubscribe(get_dbus_connection(), context->sigid_service);
      context->sigid_service = 0;
   }

   return 0;
}

guint32 start_airiq_service(void)
{
   GVariant *result;
   GError *err = NULL;

   result = g_dbus_connection_call_sync(get_dbus_connection(),
               NAME_AIRIQD, 
               PATH_AIRIQD, 
               NAME_IFACE_AIRIQD, 
               "StartServiceDaemon",
               NULL, 
               NULL, 
               G_DBUS_CALL_FLAGS_NONE, 
               -1, 
               NULL, 
               &err); 
   if(NULL == result)
   {
      if(err)
      {
         bbcLog_error("DBus internal error: %s\n", err->message);
         g_error_free(err);
         return AIRIQ_EDBUS;
      }
   }
   else
      g_variant_unref(result);

   return AIRIQ_OK;
}

static guint32 set_scan_iface(const char *iface)
{
   GVariant *result;
   GError *err = NULL;
   char * parameter = g_strconcat("-i ", iface, NULL);
   if(NULL == parameter)
      return AIRIQ_ERROR;
    
   result = g_dbus_connection_call_sync(get_dbus_connection(),
               NAME_AIRIQD, 
               PATH_AIRIQD, 
               NAME_IFACE_AIRIQD, 
               "SetScanReq",
               g_variant_new ("(s)", parameter),
               NULL, 
               G_DBUS_CALL_FLAGS_NONE, 
               -1, 
               NULL, 
               &err); 
   g_free(parameter);
   if(NULL == result)
   {
      if(err)
      {
         bbcLog_error("DBus internal error: %s\n", err->message);
         g_error_free(err);
         return AIRIQ_EDBUS;
      }
   }
   else
      g_variant_unref(result);

   return AIRIQ_OK;   
}

/*Not used now*/
GPtrArray *airiq_core_wliface_get(void)
{
   GPtrArray * wliface_array = g_ptr_array_new();
   /*TBD: now hardcoded*/
   if(wliface_array)
   {
      g_ptr_array_add(wliface_array, (gpointer)g_strdup("wl0"));
      airiqContext.wl_iface[0] = g_strdup("wl0");
   }
   return wliface_array;
}

guint32 airiq_core_start_scan(const char *iface, ScanMode mode, 
         ScanType type,
         airiq_handler scan_handler)
{
   AiriqContext *context = &airiqContext;
   
   AIRIQ_CHECK();

   if(!iface)
      return AIRIQ_EPARAM;

   if(type <= SCAN_TYPE_INVALID || type >=SCAN_TYPE_MAX)
      return AIRIQ_EPARAM;
      
   context->mode = mode;
   context->scan_handler = scan_handler;

   /*In case scan is not stopped before start*/
   if((context->type != type) && (0 != context->sigid_scan_result))
   {
      airiq_core_stop_scan();
   }
   if(0 == context->sigid_scan_result)
   {
      char *signame = NULL;
      airiq_signal_handler handler = NULL;
      if(SCAN_TYPE_CHQ == type){
         signame = SIGNAL_SCANRESULT_CU;
         handler = scan_result_cu_handler;
      }
      else{
         signame = SIGNAL_SCANRESULT_FFT;
         handler = scan_result_fft_handler;
      }
      context->sigid_scan_result = g_dbus_connection_signal_subscribe (get_dbus_connection(),
               NAME_AIRIQC,
               NAME_IFACE_AIRIQC,
               signame,
               PATH_AIRIQC,
               NULL,
               G_DBUS_SIGNAL_FLAGS_NONE,
               handler,
               context,
               NULL);      
      bbcLog_verbose("Signal %s registered: id = %d\n", signame, context->sigid_scan_result);          
   }
   context->type  = type;
   
   if(AIRIQ_OK != start_scan(type))
      return AIRIQ_ERROR;
   else
   return AIRIQ_OK;
}

guint32 airiq_core_stop_scan(void)
{
   AiriqContext *context = &airiqContext;

   if(context->sigid_scan_result > 0)
   {
      g_dbus_connection_signal_unsubscribe (get_dbus_connection(),context->sigid_scan_result);
      context->sigid_scan_result = 0;
   }

   if(context->client_online)
   {
      stop_scan();               
      bbcLog_verbose(" Scan task stopped\n");
   }   

   return AIRIQ_OK;
}

guint32 airiq_core_init(airiq_handler state_handler)
{
   AiriqContext *context = &airiqContext;
   gboolean wl0Up = FALSE;
   char ifaceName[BUFLEN_32];
   
   if(!bContextedInited)
   {
      memset(context, 0, sizeof(AiriqContext));
      airiqContext.wl_iface[0] = g_strdup("wl0");
      bContextedInited = TRUE;
   }

   context->endian = util_endian();

   context->state_change_handler = state_handler;
   
   if((AIRIQ_OK != check_wliface_status(ifaceName, &wl0Up)) || (!wl0Up))
      return AIRIQ_EUP;
   
   airiqContext.wl_iface[0] = g_strdup(ifaceName);
   context->client_online = check_service_status(NAME_AIRIQC);
   context->server_online = check_service_status(NAME_AIRIQD);

   register_service_status_notifier(TRUE);

   if(!context->service_started && (AIRIQ_OK == start_airiq_service()))
      context->service_started = TRUE;

   if(!context->service_started)
   {
      bbcLog_error("  Error: failed to start airiq service\n");
      return AIRIQ_EDBUS;
   }
   else
   {
       set_scan_iface(airiqContext.wl_iface[0]);
   }
   
   return AIRIQ_OK;
}

guint32 airiq_core_uninit(void)
{
   AiriqContext *context = &airiqContext;
   if(!bContextedInited)
      return AIRIQ_OK;

   /*TBD:*/
   /*register_service_status_notifier(FALSE);
   *  Stop airiq_service? no need
   */

   airiq_core_stop_scan();

   context->scan_handler = NULL;
   context->state_change_handler = NULL;
      
   return AIRIQ_OK;
}

