/*****************************************************************************
 *
 *  Copyright (c) 2022  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:standard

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

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <assert.h>
#include <signal.h>
#include <stdarg.h>

#include "bas.h"
#include "bas_client.h"
#include "bas_debug_log.h"
#include "bas_tr471.h"


#define TR471_RESULT_FILE_MAX               5
#define TR471_RESULT_FILENAME_PATTERN       "/var/bas/udpstDiagResult%02d.json"
#define TR471_RUNNING_FILENAME              "/var/bas/udpstDiagRunning.json"

#define TR471_KEY_HISTORY               "history"
#define TR471_KEY_INCREMENTALRESULT     "incrementalResult"
#define TR471_KEY_MODALRESULT           "modalResult"
#define TR471_KEY_STATUS                "status"
#define TR471_KEY_STATUS_ERR_MSG        "status_err_msg"

#define TR471_STATUS_COMPLETE "complete"
#define TR471_STATUS_IDLE     "idle"
#define TR471_STATUS_STOPPED  "stopped"
#define TR471_STATUS_RUNNING  "running"
#define TR471_STATUS_ERROR    "error"

#define TR471_ERROR_MSG_SIZE  512

/* if ptr equals NULL, print error and return */
#define TR471_CHECK_PTR_ERROR_RETURN(err_str, ptr)        \
    do {                                                  \
       if ((ptr) == 0) {                                 \
          BAS_LOG_ERROR(err_str"\n");                   \
          return;                                       \
       }                                                 \
    } while (0)


static char *tr471_status = TR471_STATUS_IDLE;
static char tr471_status_err_msg[64];
static char tr471_buf[102400] = {0};

static void tr471_file_save_history()
{
   int i;
   
   for (i = TR471_RESULT_FILE_MAX - 1; i >= 1; i--)
   {
      snprintf(tr471_buf, sizeof(tr471_buf), "cp /var/bas/udpstDiagResult%02d.json /var/bas/udpstDiagResult%02d.json 2>/dev/null", i, i+1);
      system(tr471_buf);
   } 
   
   snprintf(tr471_buf, sizeof(tr471_buf), "cp %s /var/bas/udpstDiagResult01.json 2>/dev/null", TR471_RUNNING_FILENAME);
   system(tr471_buf);
}


#if 0
static void tr471_json_dbgPrint(cJSON *jsonObject)
{
    char *pstr;
    
    pstr = cJSON_Print(jsonObject);
    BAS_LOG_MSG(("%s\n", pstr));
    cJSON_free(pstr);
}
#endif

static char *tr471_json_getString(cJSON *jsonObject, int numArgs, ...)
{
   va_list argList;
   cJSON *objectItem = jsonObject;
   const char *args;
   int i;
    
   va_start(argList, numArgs);

   for (i = 0; i < numArgs; i++)
   {
      args = va_arg(argList, const char *);
      objectItem = cJSON_GetObjectItem(objectItem, args);
      if (objectItem == NULL)
      {
         va_end(argList);
         return NULL;
      }
   }
   va_end(argList);

   return cJSON_GetStringValue(objectItem);
}

static double tr471_json_getNumber(cJSON *jsonObject, char *key)
{
    cJSON *objectItem = NULL;

    objectItem = cJSON_GetObjectItem(jsonObject, key);
    if (objectItem != NULL)
    {
        return cJSON_GetNumberValue(objectItem);
    }

    return 0;
}


static cJSON *tr471_json_getObject(cJSON *jsonObject, int numArgs, ...)
{
    va_list argList;
    cJSON *objectItem = jsonObject;
    const char *args;
    int i;

    va_start(argList, numArgs);
    
    for (i = 0; i < numArgs; i++)
    {
       args = va_arg(argList, const char *);
       objectItem = cJSON_GetObjectItem(objectItem, args);
       if (objectItem == NULL)
       {
          va_end(argList);
          return NULL;
       }
    }
    va_end(argList);

    return objectItem;
}


//sarah: caller need to do cJSON_Delete
static cJSON *tr471_json_getFile(char *fileName)
{
    FILE *fp = NULL;
    char logFilename[64];
    int fileSize;
    cJSON *cjson = NULL;
    
    BAS_LOG_MSG(("fileName:%s\n", fileName));
    
    snprintf(logFilename, sizeof(logFilename), "%s.log", fileName);
    snprintf(tr471_buf, sizeof(tr471_buf), "cp -f %s %s 2>/dev/null", fileName, logFilename);
    system(tr471_buf);
    
    fp = fopen(logFilename, "r");
    if (fp)
    {
       memset(tr471_buf, 0, sizeof(tr471_buf));

       /* read the first line of the file */
       fileSize = fread(tr471_buf, 1, sizeof(tr471_buf)-1, fp);
       if (fileSize > 0 )
       {
          cjson = cJSON_Parse(tr471_buf);
       }
       fclose(fp);
    }

    return cjson;
}



void tr471_obj_add_history(BAS_ObjectHandle root)
{
    BAS_ObjectHandle objectAtMax = NULL, objectHistoryItem = NULL, objectItem = NULL, objectOutput = NULL;
    BAS_ArrayHandle objectHistory = NULL, objectIncResult = NULL, objectModalResult = NULL;
    cJSON *objFile, *objAtMax, *objModalResult, *objIncResult;
    char filename[32];
    int i;

    objectHistory = BAS_Object_AddArray(root, TR471_KEY_HISTORY);
    TR471_CHECK_PTR_ERROR_RETURN(("Unable to create JSON object history"), objectHistory);
    
    for (i = 1; i <= TR471_RESULT_FILE_MAX; i++)
    {
       snprintf(filename, sizeof(filename), TR471_RESULT_FILENAME_PATTERN, i);
       if ((objFile = tr471_json_getFile(filename)) == NULL)
       {
          BAS_LOG_MSG(("tr471_json_getFile skip %s\n", filename));
          continue;
       }
       
       BAS_LOG_MSG(("tr471_json_getFile %s\n", filename));
       objectHistoryItem = BAS_Array_AddObject(objectHistory);
       TR471_CHECK_PTR_ERROR_RETURN(("Unable to create JSON object history element"), objectHistoryItem);
       objectOutput = BAS_Object_AddObject(objectHistoryItem, "output");
       TR471_CHECK_PTR_ERROR_RETURN(("Unable to create JSON object Output"), objectOutput);

       objectIncResult = BAS_Object_AddArray(objectOutput, TR471_KEY_INCREMENTALRESULT);
       TR471_CHECK_PTR_ERROR_RETURN(("Unable to create JSON object"), objectIncResult);
       cJSON_ArrayForEach(objIncResult, tr471_json_getObject(objFile, 2, "Output", "IncrementalResult")) 
       {
          objectItem = BAS_Array_AddObject(objectIncResult);
          TR471_CHECK_PTR_ERROR_RETURN(("Unable to create JSON object ModalResult element"), objectItem);
 
          BAS_Object_AddUint32(objectItem, "interval", tr471_json_getNumber(objIncResult, "Interval"));
          BAS_Object_AddUint32(objectItem, "seconds", tr471_json_getNumber(objIncResult, "Seconds"));
          BAS_Object_AddString(objectItem, "timeOfSubInterval", tr471_json_getString(objIncResult, 1, "TimeOfSubInterval"));
          BAS_Object_AddDouble(objectItem, "deliveredPercent", tr471_json_getNumber(objIncResult, "DeliveredPercent"));
          BAS_Object_AddDouble(objectItem, "lossRatio", tr471_json_getNumber(objIncResult, "LossRatio"));
          BAS_Object_AddDouble(objectItem, "reorderedRatio", tr471_json_getNumber(objIncResult, "ReorderedRatio"));
          BAS_Object_AddDouble(objectItem, "replicatedRatio", tr471_json_getNumber(objIncResult, "ReplicatedRatio"));
          BAS_Object_AddDouble(objectItem, "lossCount", tr471_json_getNumber(objIncResult, "LossCount"));
          BAS_Object_AddDouble(objectItem, "reorderedCount", tr471_json_getNumber(objIncResult, "ReorderedCount"));
          BAS_Object_AddDouble(objectItem, "replicatedCount", tr471_json_getNumber(objIncResult, "ReplicatedCount"));
          BAS_Object_AddDouble(objectItem, "pdvMin", tr471_json_getNumber(objIncResult, "PDVMin"));
          BAS_Object_AddDouble(objectItem, "pdvAvg", tr471_json_getNumber(objIncResult, "PDVAvg"));
          BAS_Object_AddDouble(objectItem, "pdvMax", tr471_json_getNumber(objIncResult, "PDVMax"));
          BAS_Object_AddDouble(objectItem, "pdvRange", tr471_json_getNumber(objIncResult, "PDVRange"));
          BAS_Object_AddDouble(objectItem, "rttMin", tr471_json_getNumber(objIncResult, "RTTMin"));
          BAS_Object_AddDouble(objectItem, "rttMax", tr471_json_getNumber(objIncResult, "RTTMax"));
          BAS_Object_AddDouble(objectItem, "rttRange", tr471_json_getNumber(objIncResult, "RTTRange"));
          BAS_Object_AddDouble(objectItem, "ipLayerCapacity", tr471_json_getNumber(objIncResult, "IPLayerCapacity"));
          BAS_Object_AddDouble(objectItem, "interfaceEthMbps", tr471_json_getNumber(objIncResult, "InterfaceEthMbps"));
          BAS_Object_AddDouble(objectItem, "minOnewayDelayAtMax",  tr471_json_getNumber(objIncResult, "MinOnewayDelayAtMax"));
       }

       objectAtMax = BAS_Object_AddObject(objectOutput, "atMax");
       TR471_CHECK_PTR_ERROR_RETURN(("Unable to create JSON object atMax"), objectAtMax);              
       if ((objAtMax = tr471_json_getObject(objFile, 2, "Output", "AtMax")))
       {
          BAS_Object_AddUint32(objectAtMax, "mode", tr471_json_getNumber(objAtMax, "Mode"));
          BAS_Object_AddUint32(objectAtMax, "intervals", tr471_json_getNumber(objAtMax, "Intervals"));
          BAS_Object_AddString(objectAtMax, "timeOfMax", tr471_json_getString(objAtMax, 1, "TimeOfMax"));
          BAS_Object_AddDouble(objectAtMax, "deliveredPercent", tr471_json_getNumber(objAtMax, "DeliveredPercent"));
          BAS_Object_AddDouble(objectAtMax, "lossRatioAtMax", tr471_json_getNumber(objAtMax, "LossRatioAtMax"));
          BAS_Object_AddDouble(objectAtMax, "reorderedRatioAtMax", tr471_json_getNumber(objAtMax, "ReorderedRatioAtMax"));
          BAS_Object_AddDouble(objectAtMax, "replicatedRatioAtMax", tr471_json_getNumber(objAtMax, "ReplicatedRatioAtMax"));
          BAS_Object_AddDouble(objectAtMax, "lossCount", tr471_json_getNumber(objAtMax, "LossCount"));
          BAS_Object_AddDouble(objectAtMax, "reorderedCount", tr471_json_getNumber(objAtMax, "ReorderedCount"));
          BAS_Object_AddDouble(objectAtMax, "replicatedCount", tr471_json_getNumber(objAtMax, "ReplicatedCount"));
          BAS_Object_AddDouble(objectAtMax, "pdvMin", tr471_json_getNumber(objAtMax, "PDVMin"));
          BAS_Object_AddDouble(objectAtMax, "pdvAvg", tr471_json_getNumber(objAtMax, "PDVAvg"));
          BAS_Object_AddDouble(objectAtMax, "pdvMax", tr471_json_getNumber(objAtMax, "PDVMax"));
          BAS_Object_AddDouble(objectAtMax, "pdvRangeAtMax", tr471_json_getNumber(objAtMax, "PDVRangeAtMax"));
          BAS_Object_AddDouble(objectAtMax, "rttMin", tr471_json_getNumber(objAtMax, "RTTMin"));
          BAS_Object_AddDouble(objectAtMax, "rttMax", tr471_json_getNumber(objAtMax, "RTTMax"));
          BAS_Object_AddDouble(objectAtMax, "rttRangeAtMax", tr471_json_getNumber(objAtMax, "RTTRangeAtMax"));
          BAS_Object_AddDouble(objectAtMax, "maxIpLayerCapacity", tr471_json_getNumber(objAtMax, "MaxIPLayerCapacity"));
          BAS_Object_AddDouble(objectAtMax, "interfaceEthMbpsAtMax", tr471_json_getNumber(objAtMax, "InterfaceEthMbps"));
          BAS_Object_AddDouble(objectAtMax, "maxEthCapacityNoFcs", tr471_json_getNumber(objAtMax, "MaxETHCapacityNoFCS"));
          BAS_Object_AddDouble(objectAtMax, "maxEthCapacityWithFcs", tr471_json_getNumber(objAtMax, "MaxETHCapacityWithFCS"));
          BAS_Object_AddDouble(objectAtMax, "maxEthCapacityWithFcsVlan", tr471_json_getNumber(objAtMax, "MaxETHCapacityWithFCSVLAN"));
          BAS_Object_AddDouble(objectAtMax, "minOnewayDelayAtMax",  tr471_json_getNumber(objAtMax, "MinOnewayDelayAtMax"));
       }
 
       objectModalResult = BAS_Object_AddArray(objectOutput, TR471_KEY_MODALRESULT);
       TR471_CHECK_PTR_ERROR_RETURN(("Unable to create JSON object ModalResult"), objectHistory);
       cJSON_ArrayForEach(objModalResult, tr471_json_getObject(objFile, 2, "Output", "ModalResult")) 
       {
          objectItem = BAS_Array_AddObject(objectModalResult);
          TR471_CHECK_PTR_ERROR_RETURN(("Unable to create JSON object ModalResult element"), objectItem);
 
          BAS_Object_AddUint32(objectItem, "mode", tr471_json_getNumber(objModalResult, "Mode"));
          BAS_Object_AddUint32(objectItem, "intervals", tr471_json_getNumber(objModalResult, "Intervals"));
          BAS_Object_AddString(objectItem, "timeOfMax", tr471_json_getString(objModalResult, 1, "TimeOfMax"));
          BAS_Object_AddDouble(objectItem, "deliveredPercent", tr471_json_getNumber(objModalResult, "DeliveredPercent"));
          BAS_Object_AddDouble(objectItem, "lossRatioAtMax", tr471_json_getNumber(objModalResult, "LossRatioAtMax"));
          BAS_Object_AddDouble(objectItem, "reorderedRatioAtMax", tr471_json_getNumber(objModalResult, "ReorderedRatioAtMax"));
          BAS_Object_AddDouble(objectItem, "replicatedRatioAtMax", tr471_json_getNumber(objModalResult, "ReplicatedRatioAtMax"));
          BAS_Object_AddDouble(objectItem, "lossCount", tr471_json_getNumber(objModalResult, "LossCount"));
          BAS_Object_AddDouble(objectItem, "reorderedCount", tr471_json_getNumber(objModalResult, "ReorderedCount"));
          BAS_Object_AddDouble(objectItem, "replicatedCount", tr471_json_getNumber(objModalResult, "ReplicatedCount"));
          BAS_Object_AddDouble(objectItem, "pdvMin", tr471_json_getNumber(objModalResult, "PDVMin"));
          BAS_Object_AddDouble(objectItem, "pdvAvg", tr471_json_getNumber(objModalResult, "PDVAvg"));
          BAS_Object_AddDouble(objectItem, "pdvMax", tr471_json_getNumber(objModalResult, "PDVMax"));
          BAS_Object_AddDouble(objectItem, "pdvRangeAtMax", tr471_json_getNumber(objModalResult, "PDVRangeAtMax"));
          BAS_Object_AddDouble(objectItem, "rttMin", tr471_json_getNumber(objModalResult, "RTTMin"));
          BAS_Object_AddDouble(objectItem, "rttMax", tr471_json_getNumber(objModalResult, "RTTMax"));
          BAS_Object_AddDouble(objectItem, "rttRangeAtMax", tr471_json_getNumber(objModalResult, "RTTRangeAtMax"));
          BAS_Object_AddDouble(objectItem, "maxIpLayerCapacity", tr471_json_getNumber(objModalResult, "MaxIPLayerCapacity"));
          BAS_Object_AddDouble(objectItem, "interfaceEthMbps", tr471_json_getNumber(objModalResult, "InterfaceEthMbps"));
          BAS_Object_AddDouble(objectItem, "maxEthCapacityNoFcs", tr471_json_getNumber(objModalResult, "MaxETHCapacityNoFCS"));
          BAS_Object_AddDouble(objectItem, "maxEthCapacityWithFcs", tr471_json_getNumber(objModalResult, "MaxETHCapacityWithFCS"));
          BAS_Object_AddDouble(objectItem, "maxEthCapacityWithFcsVlan", tr471_json_getNumber(objModalResult, "MaxETHCapacityWithFCSVLAN"));
          BAS_Object_AddDouble(objectItem, "minOnewayDelayAtMax",  tr471_json_getNumber(objModalResult, "MinOnewayDelayAtMax"));
       }
 
       cJSON_Delete(objFile);
    }
}


void tr471_obj_add_result(BAS_ObjectHandle root)
{
    BAS_ObjectHandle objectItem = NULL;
    BAS_ArrayHandle objectInc = NULL, objectModal = NULL;
    cJSON *objFile = NULL, *objArrayItem = NULL;
    char *status = NULL;

    if (strcmp(tr471_status, TR471_STATUS_RUNNING) ||
       ((objFile = tr471_json_getFile(TR471_RUNNING_FILENAME)) == NULL))
    {
       BAS_LOG_MSG(("do nothing return, tr471_status:%s\n", tr471_status));
       return;
    }
    
    //running or complete or error
    if ((status = tr471_json_getString(objFile, 2, "Output", "Status")) &&
         !strcasestr(status, "error"))
    {
       tr471_status = strstr(status, "Complete") ? TR471_STATUS_COMPLETE : TR471_STATUS_RUNNING;
    }
    else
    {
       tr471_status = TR471_STATUS_ERROR;
       strncpy(tr471_status_err_msg, tr471_json_getString(objFile, 1, "ErrorMessage"), sizeof(tr471_status_err_msg));
    }

    if (!strcmp(tr471_status, TR471_STATUS_COMPLETE))
    {
       tr471_file_save_history();
    }
    
    if ((objectInc = BAS_Object_AddArray(root, TR471_KEY_INCREMENTALRESULT)) == NULL)
    {
       BAS_LOG_MSG(("BAS_Object_AddArray TR471_KEY_INCREMENTALRESULT failed\n"));
       return;
    }

    cJSON_ArrayForEach(objArrayItem, tr471_json_getObject(objFile, 2, "Output", "IncrementalResult")) 
    {
       objectItem = BAS_Array_AddObject(objectInc);
       TR471_CHECK_PTR_ERROR_RETURN(("Unable to create JSON object"), objectItem);
       BAS_Object_AddUint32(objectItem, "interval", tr471_json_getNumber(objArrayItem, "Interval"));
       BAS_Object_AddUint32(objectItem, "seconds", tr471_json_getNumber(objArrayItem, "Seconds"));
       BAS_Object_AddString(objectItem, "timeOfSubInterval", tr471_json_getString(objArrayItem, 1, "TimeOfSubInterval"));
       BAS_Object_AddDouble(objectItem, "deliveredPercent", tr471_json_getNumber(objArrayItem, "DeliveredPercent"));
       BAS_Object_AddDouble(objectItem, "lossRatio", tr471_json_getNumber(objArrayItem, "LossRatio"));
       BAS_Object_AddDouble(objectItem, "reorderedRatio", tr471_json_getNumber(objArrayItem, "ReorderedRatio"));
       BAS_Object_AddDouble(objectItem, "replicatedRatio", tr471_json_getNumber(objArrayItem, "ReplicatedRatio"));
       BAS_Object_AddDouble(objectItem, "lossCount", tr471_json_getNumber(objArrayItem, "LossCount"));
       BAS_Object_AddDouble(objectItem, "reorderedCount", tr471_json_getNumber(objArrayItem, "ReorderedCount"));
       BAS_Object_AddDouble(objectItem, "replicatedCount", tr471_json_getNumber(objArrayItem, "ReplicatedCount"));
       BAS_Object_AddDouble(objectItem, "pdvMin", tr471_json_getNumber(objArrayItem, "PDVMin"));
       BAS_Object_AddDouble(objectItem, "pdvAvg", tr471_json_getNumber(objArrayItem, "PDVAvg"));
       BAS_Object_AddDouble(objectItem, "pdvMax", tr471_json_getNumber(objArrayItem, "PDVMax"));
       BAS_Object_AddDouble(objectItem, "pdvRange", tr471_json_getNumber(objArrayItem, "PDVRange"));
       BAS_Object_AddDouble(objectItem, "rttMin", tr471_json_getNumber(objArrayItem, "RTTMin"));
       BAS_Object_AddDouble(objectItem, "rttMax", tr471_json_getNumber(objArrayItem, "RTTMax"));
       BAS_Object_AddDouble(objectItem, "rttRange", tr471_json_getNumber(objArrayItem, "RTTRange"));
       BAS_Object_AddDouble(objectItem, "ipLayerCapacity", tr471_json_getNumber(objArrayItem, "IPLayerCapacity"));
       BAS_Object_AddDouble(objectItem, "interfaceEthMbps", tr471_json_getNumber(objArrayItem, "InterfaceEthMbps"));
       BAS_Object_AddDouble(objectItem, "minOnewayDelay", tr471_json_getNumber(objArrayItem, "MinOnewayDelay"));
    }
    
    objectModal = BAS_Object_AddArray(root, TR471_KEY_MODALRESULT);
    cJSON_ArrayForEach(objArrayItem, cJSON_GetObjectItem(objFile, "ModalResult")) 
    {
       objectItem = BAS_Array_AddObject(objectModal);
       TR471_CHECK_PTR_ERROR_RETURN(("Unable to create JSON object"), objectItem);
       BAS_Object_AddUint32(objectItem, "intervals", tr471_json_getNumber(objArrayItem, "Intervals"));
       BAS_Object_AddString(objectItem, "timeOfMax", tr471_json_getString(objArrayItem, 1, "TimeOfMax"));
       BAS_Object_AddDouble(objectItem, "maxIpLayerCapacity", tr471_json_getNumber(objArrayItem, "MaxIPLayerCapacity"));
    }

    cJSON_Delete(objFile);        
}



static void tr471_obj_add_status(BAS_ObjectHandle root)
{
   BAS_LOG_MSG(("tr471_obj_add_status\n"));
   
   BAS_Object_AddString(root, TR471_KEY_STATUS, tr471_status);
   
   if (!strcmp(tr471_status, TR471_STATUS_ERROR))
   {
      BAS_Object_AddString(root, TR471_KEY_STATUS_ERR_MSG, tr471_status_err_msg);
   }
}


static void tr471_obj_add_all(BAS_ObjectHandle root)
{
    BAS_LOG_MSG(("tr471_obj_add_all\n"));
    
    tr471_obj_add_result(root);
    tr471_obj_add_history(root);
    tr471_obj_add_status(root);
}


static void tr471_cmd_start(BAS_ObjectHandle root, BAS_ObjectHandle input)
{
   char *server, *role, *testSubInterval, *numberTestSubIntervals;
   int testSubIntervalInt = 1, numberTestSubIntervalsInt = 10;
   char *options, *jumbo;
   
   BAS_LOG_MSG(("tr471_cmd_start\n"));
   
   unlink(TR471_RUNNING_FILENAME);
   unlink(TR471_RUNNING_FILENAME".log");
   
   if ((server = BAS_Object_GetString(input, "server")))
   {
       role = BAS_Object_GetString(input, "role");
       if ((testSubInterval = BAS_Object_GetString(input, "testSubInterval")))
       {
          testSubIntervalInt = atoi(testSubInterval);
       }
       if ((numberTestSubIntervals = BAS_Object_GetString(input, "numberTestSubIntervals")))
       {
          numberTestSubIntervalsInt = atoi(numberTestSubIntervals);
       }
       jumbo = BAS_Object_GetString(input, "jumboFramesPermitted");
       options = BAS_Object_GetString(input, "options");
       
       snprintf(tr471_buf, sizeof(tr471_buf), "udpst %s -P %d -t %d %s %s -f %s %s &",
               (role && strcmp(role, "Receiver")) ? "-u" : "-d", 
               testSubIntervalInt, //-P
               testSubIntervalInt * numberTestSubIntervalsInt, //-t
               (jumbo && atoi(jumbo)) ? "" : "-j", 
               options ? options : "", //all the rest options
               TR471_RUNNING_FILENAME, //-f
               server);
   
       BAS_LOG_MSG(("tr471_cmd_start: %s\n", tr471_buf));
       system(tr471_buf);
       tr471_status = TR471_STATUS_RUNNING;
   }
   else
   {
       BAS_LOG_ERROR(("invalid parameter input: no server\n"));
   }
   
   BAS_Object_AddString(root, TR471_KEY_STATUS, tr471_status);
}


static void tr471_cmd_stop(BAS_ObjectHandle root)
{
 
    BAS_LOG_MSG(("tr471_cmd_stop udpst\n"));
    system("killall udpst");
     
    tr471_status = TR471_STATUS_STOPPED;
    BAS_Object_AddString(root, TR471_KEY_STATUS, tr471_status);
}


void tr471_telemetry_handler(BAS_MessageHandle req, BAS_MessageHandle resp)
{
   const char *filter = BAS_Message_GetFilter(req);

   //example: filter:?include=status
   BAS_LOG_MSG(("tr471_telemetry_handler:filter:%s\n", filter));
    
   BAS_ObjectHandle root = BAS_TelemetryObject_Create(req);

   if (filter == NULL || filter[0] == '\0')
   {
      tr471_obj_add_all(root);
   }
   else if (strstr(filter, "help"))
   {
      char * helpStr = "\n\
TR471 data model query:\n\
  request telemetry getData name=tr471 for all information \n\
  request telemetry getData name=tr471 include=help for commands usage \n\
  request telemetry getData name=tr471 include=status for current status \n\
  request telemetry getData name=tr471 include=incrementalResult for current incremental result \n\
  request telemetry getData name=tr471 include=history for history result\n\
TR471 service commands:\n\
  request tr471 service cmd=start|stop server=\"serverIP\" role=Receiver|Transmiter testSubInterval=int\n\
                    numberTestSubIntervals=int jumboFramesPermitted=0|1 options=\"optString\"\n\
    ex: request tr471 service cmd=start server=\"192.168.1.77\"\n\
  request tr471 service cmd=\"stop\"\n\
    ex: request tr471 service cmd=stop\n";
                        
      BAS_Object_AddString( root, "help", helpStr);
   }
   else
   {
      if (strstr(filter, TR471_KEY_HISTORY))
      {
         tr471_obj_add_history(root);
      }

      if (strstr(filter, TR471_KEY_INCREMENTALRESULT))
      {
         tr471_obj_add_result(root);
      }

      //status need be last one as could be updated by tr471_obj_add_result
      if (strstr(filter, TR471_KEY_STATUS))
      {
         tr471_obj_add_status(root);
      }
   }
   
   BAS_Message_SetVersion(resp, TR471_VERSION);    
   BAS_Message_SetData(resp, root);
}


void tr471_service_handler(BAS_MessageHandle req, BAS_MessageHandle resp, void *context)
{
    BAS_ObjectHandle input = BAS_Message_GetData(req);
    // MetadataHandle is the actual data that goes up to portal
    BAS_ObjectHandle root = BAS_Object_Create();
    char *cmd = NULL;

    cmd = BAS_Object_GetString(input, "cmd");
    if (cmd != NULL)
    {
       BAS_LOG_MSG(("cmd %s\n", cmd));
        
       if (!strcmp(cmd, "start"))
       {
          tr471_cmd_start(root, input);
       }
       else if (!strcmp(cmd, "stop"))
       {
          tr471_cmd_stop(root);
       }
       else
       {
          BAS_LOG_ERROR(("cmd %s not support\n", cmd));
       }
    }
    else
    {
       BAS_LOG_ERROR(("cmd is null\n"));
    }
    
    // passes ownership to caller so no need to close
    BAS_Message_SetData(resp, root);
}
