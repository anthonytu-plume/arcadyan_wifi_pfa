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
#include "cms_mdm.h"
#include "mdm_object.h"
#include "cms_lck.h"
#include "cms_obj.h"
#endif

#include "beep_core.h"

#define SPLITTER_CONTAINER_NAME    "&"

#define COMMAND_CONTAINER_LIST  (0)
#define COMMAND_CONTAINER_INFO (COMMAND_CONTAINER_LIST + 1)

#define LEN_128      128 
#define LEN_64       64
#define LEN_32       32   /*also used for cpu and memory use*/
#define LEN_16       16   /*also used for pid*/

#define KEY_ID                "id"
#define KEY_NAME        "name"
#define KEY_STATUS   "status"
#define KEY_PID            "pid"
#define KEY_CPU           "cpu"
#define KEY_MEM         "mem"
#define KEY_NFACE     "link"
#define KEY_IPV4         "ipv4"
#define KEY_IPV6         "ipv6"
#define KEY_PORT       "port"
#define KEY_TX             "tx"
#define KEY_RX             "rx"

#define CHECK_FOR_EMPTY_STRING(s)   ((s == NULL) || (*s == '\0'))

/*Define container info based on data module
<X_BROADCOM_COM_Container>
  <ContainerNumberOfEntries>1</ContainerNumberOfEntries>
  <ContainerInfo instance="1">
    <Standard>LXC</Standard>
    <ExecEnvRef>InternetGatewayDevice.SoftwareModules.ExecEnv.1</ExecEnvRef>
    <ReferencePath>InternetGatewayDevice.SoftwareModules.ExecutionUnit.1</ReferencePath>
    <State>
      <ID>BEEP::sambaservice::1</ID>
      <Name>BEEP::sambaservice::1</Name>
      <Status>Running</Status>
      <PID>1787</PID>
      <CpuUse>0.93 seconds</CpuUse>
      <MemoryUse>6.09 MiB</MemoryUse>
    </State>
    <Network>
      <Interface>vethN5QLMV</Interface>
      <IPv4Addresses>192.168.1.2</IPv4Addresses>
      <IPv6Addresses>(null)</IPv6Addresses>
      <Ports></Ports>
    </Network>
    <Stats>
      <BytesSent>1.66 KiB</BytesSent>
      <BytesReceived>21.98 KiB</BytesReceived>
    </Stats>
  </ContainerInfo>

*/

/*TBD: using json array*/
static char * get_container_list(int *res)
{
   FILE * fp;
   char * line = NULL;
   size_t len = 0;
   ssize_t read;
   char *container_list = NULL;
   json_object *jsonObj, *jsonArray, *entryObj, *tmp;
   int i;
   gboolean hasHostEU = FALSE;
   
   jsonObj = json_object_new_object();
   jsonArray = json_object_new_array();
   if((NULL == jsonObj) || (NULL == jsonArray))
   {
      *res = RESULT_EINTERNAL;
      return NULL;
   }
   
#ifdef RUN_SIMULATION
   if((fp = fopen("local/container_list", "r")) == NULL)
#else
   if (( fp = popen("lxc-ls", "r")) == NULL)
#endif
   {
      bbcLog_error("  Failed to retrieve container list\n");
      *res = RESULT_EINTERNAL;
      return g_strdup("Failed to execute container list command");
   }

   while((read = getline(&line, &len, fp)) != -1)
   {
      gboolean eeCont = FALSE;
      gboolean matched = FALSE;
      
      if(line[strlen(line)-1] == '\n')
         line[strlen(line)-1] = '\0';  
         
      line = g_strchomp(line);

      entryObj = json_object_new_object();
      if(entryObj)
      {
         /*Dirty work to handle the issue that container names do NOT
         * follow same naming convention*/
         for(i= EE_MIN; i <=EE_MAX; i++)
         {
            if (eeContainerName[i] && g_str_has_prefix(line, eeContainerName[i]))
            {
               eeCont = TRUE;
               matched = TRUE;
               break;           
            }
         }        

         if(!matched)
         {
            for(i= EE_MIN; i <=EE_MAX; i++)
            {
               if(euContainterPrefix[i] && g_str_has_prefix (line, euContainterPrefix[i]))
               {
                  eeCont = FALSE;
                  matched = TRUE;
                  if(EE_HOSTEE == i)
                     hasHostEU = TRUE;

                  break;            
               }
            }
         }

         if(matched)
         {
            if((tmp = json_object_new_string(line)))
               json_object_object_add(entryObj, "name", tmp);

            if((tmp = json_object_new_int(eeCont? 1: 0)))
                  json_object_object_add(entryObj, "isEE", tmp);
            
            if(eeCont)
            {
               if((tmp = json_object_new_int(eeContainerName[i]? 1 : 0)))
                  json_object_object_add(entryObj, "inContainer", tmp);               
            }

            if((tmp = json_object_new_int(i)))
               json_object_object_add(entryObj, "index", tmp);
               
            json_object_array_add(jsonArray, entryObj);
         }
         else
         json_object_put(entryObj);
      }
   }
   /*Add HOST_EE, the fake container to 'contain' host EU containers*/
   if(hasHostEU && (entryObj = json_object_new_object()))
   {
      if((tmp = json_object_new_string(euContainterPrefix[EE_HOSTEE])))
         json_object_object_add(entryObj, "name", tmp);

      if((tmp = json_object_new_int(1)))
         json_object_object_add(entryObj, "isEE", tmp);
         
      if((tmp = json_object_new_int(0)))
         json_object_object_add(entryObj, "inContainer", tmp);

      if((tmp = json_object_new_int(EE_HOSTEE)))
         json_object_object_add(entryObj, "index", tmp);

       json_object_array_add(jsonArray, entryObj);
   }

#ifdef RUN_SIMULATION
   fclose(fp);
#else
   pclose(fp);
#endif

   if(line)
      free(line);   

   json_object_object_add(jsonObj, "containers", jsonArray);
   container_list = g_strdup(json_object_to_json_string(jsonObj));
   json_object_put(jsonObj);
   bbcLog_verbose(" Container list: %s\n", container_list);
   
   return container_list;
}

static char * handle_container_info(char *container_name, int *res)
{
   char *buff = NULL;
   LinuxContainerInfo *info;

   info = malloc(sizeof(LinuxContainerInfo));
   if(info)
      memset(info, 0, sizeof(LinuxContainerInfo));
   else
   {
      bbcLog_error("Not enough memory to hold container info\n");
      *res = RESULT_EMEM;
      return NULL;
   }
   
   *res = get_container_info(container_name, info);
   if(RESULT_OK == *res)
   {
      char *info_json = g_strdup("{\"");      
      buff = g_strconcat(info_json, KEY_ID, "\": \"", info->id, "\",\"", NULL);
      g_free(info_json);
      info_json = buff;
      
      if(0 == g_strcmp0(info->status, "RUNNING"))
      {
         /*Only more detailed info is available when container is running*/
         buff = g_strconcat(info_json, KEY_STATUS, "\": \"", info->status, "\", \"",         
                     KEY_PID, "\": \"", info->pid, "\", \"",
                     KEY_MEM, "\": \"", info->mem, "\", \"",
                     KEY_CPU, "\": \"", info->cpu, "\", \"",
                     KEY_NFACE, "\": \"", info->nface, "\", \"",
                     KEY_IPV4, "\": \"", info->ipv4, "\", \"",
                     KEY_IPV6, "\": \"", info->ipv6, "\", \"",
                     KEY_PORT, "\": \"", info->ports, "\", \"",
                     KEY_RX, "\": \"", info->rx, "\", \"",
                     KEY_TX, "\": \"", info->tx, "\"}", NULL);
      }
      else
      {
         buff = g_strconcat(info_json, KEY_STATUS, "\": \"", info->status, "\"}", NULL);
      }
      g_free(info_json);
   }
   free(info);
   if(buff)
      bbcLog_verbose("  Info of container %s: %s\n", container_name, buff);
   else
      bbcLog_verbose("  No info of container %s\n", container_name);
   return buff;
}


static int container_cmd_handler(int command, unsigned char *payload, void *request)
{
   int result = RESULT_OK;
   char *reply = NULL;
   int len = 0;


   if(COMMAND_CONTAINER_LIST == command)
      reply = get_container_list(&result);
   else if(COMMAND_CONTAINER_INFO == command)
      reply = handle_container_info((char *)payload, &result);

   if(reply)
      len = strlen(reply);
      
   protocol_reply_set(request, result, (unsigned char *)reply, len, PAYLOAD_TEXT);
   if(reply)
      g_free(reply);

   return 0;
}

static int container_request_checker(int command,  unsigned char *payload)
{
   if((COMMAND_CONTAINER_LIST != command) && (COMMAND_CONTAINER_INFO != command))
   {
      bbcLog_error(" Invalid container command: %d\n",  command);
      return  RESULT_ECMD;
   }

   if(COMMAND_CONTAINER_INFO == command)
   {
      if(NULL == payload)
      {
         bbcLog_error("  Not specify container name: %d\n", command);
         return RESULT_EPKT;
      }
   }
   return RESULT_OK;
}

/*
* Init target container: register command handler of container
* to protocol layer
* Paramerter: none
* Return: none
*/
void container_init(void)
{
   protocol_target_register(PACKET_TARGET_CONTAINER, 
            "container",
            container_cmd_handler, 
            container_request_checker);
}

