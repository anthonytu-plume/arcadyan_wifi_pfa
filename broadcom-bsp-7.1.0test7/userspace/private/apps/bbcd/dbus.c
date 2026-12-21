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

#include <stdio.h>
#include <string.h>

#include <gio/gio.h>
#include "json.h"

#include "protocol.h"
#include "config.h"
#include "log.h"
#include "client.h"
#include "targets.h"

#ifdef RUN_SIMULATION
   #define DBUS_BUS_TYPE            G_BUS_TYPE_SESSION
#else
   #define DBUS_BUS_TYPE            G_BUS_TYPE_SYSTEM
#endif

/*
*1. common dbus command:
*list all services: 
*  dbus-send --system --dest=org.freedesktop.DBus 
*   --type=method_call --print-reply 
*   /org/freedesktop/DBus org.freedesktop.DBus.ListNames
*
*2. All dbus request should be method call (signal is not support)
*3. payload in the packet carries parameters to perform dbus request
*  command  parameters
*  ==============
*  list   srv=com.ctc.igd1, path=/com/ctc/igd1 
*  get   srv=com.ctc.igd1, path=/com/ctc/igd1/Info/Device, 
*         iface=com.ctc.igd1.DeviceInfo, prop=SWVersion
*         ->fixed: "props":"in-s-SWVersion-*". here * means dont care. 
*  set   srv=com.ctc.igd1, path=/com/ctc/igd1/Info/Device, 
*         iface=com.ctc.igd1.DeviceInfo, {prop=SWVersion, val=s|416L04}
*         ->fixed: "props":"in-s-SWVersion-416L04"
*  mc   {"srv":"com.ctc.igd1", "path":"/com/ctc/igd1/Debug", 
*         "iface":"com.ctc.igd1.Debug", "props":"in-s-com.ctc.igd1%in-s-ACLMode%out-v"}
*  
*/

#define DBUS_INAME_INTROSPECT          "org.freedesktop.DBus.Introspectable"
#define DBUS_INAME_PROPERTIES          "org.freedesktop.DBus.Properties"
#define DBUS_INAME_PEER                          "org.freedesktop.DBus.Peer"

#define DBUS_METHOD_INTROSPECT            "Introspect"
#define DBUS_METHOD_GET                                "Get"
#define DBUS_METHOD_GETALL                        "GetAll"
#define DBUS_METHOD_SET                                 "Set"
#define DBUS_METHOD_PING                              "Ping"
#define DBUS_METHOD_GETMID                       "GetMachineId"

#define KEY_CMD              "cmd"
#define KEY_SRV                "srv"
#define KEY_PATH            "path"
#define KEY_IFACE            "iface"   /*interface*/
#define KEY_PROP            "props"
#define KEY_METHOD     "method"


#define MAX_LEN_SRV              (128)  /*service name*/
#define MAX_LEN_PATH          (128)  /*path name*/
#define MAX_LEN_IFACE          (128)  /*interface name*/
#define MAX_LEN_METHOD   (128)  /*method name*/
#define MAX_LEN_PROP          (64)  /*property name*/
#define MAX_LEN_TYPE           (32)
#define MAX_LEN_VALUE        (1024)

#define COMMAND_DBUS_INTROSPECT   0
#define COMMAND_DBUS_METHOD (COMMAND_DBUS_INTROSPECT + 1)
#define COMMAND_DBUS_PROGET   (COMMAND_DBUS_INTROSPECT + 2)
#define COMMAND_DBUS_PROSET   (COMMAND_DBUS_INTROSPECT + 3)
#define COMMAND_DBUS_LIST           (COMMAND_DBUS_INTROSPECT + 4)


/* "b":"Bool", 
"d":"Double", 
"g":"Signature",
"i":"Int32", 
"n":"Int16", 
"o":"Object Path", 
"q":"UInt16", 
"s":"String", 
"t":"UInt64", 
"u":"UInt32", 
"x":"Int64", 
"y":"Byte", 
"v":"Variant",
"a":"Array"
"(":"Tuple",
"{":"dictionay entry",
*/
typedef struct _DBusParameter
{
   gboolean direction;    //0: in 1: out
   char type[MAX_LEN_TYPE];    //type, such as, s: string, a(sv): array of string/variant
   char name[MAX_LEN_PROP];
   gchar value[MAX_LEN_VALUE];
}DBusParameter;

typedef struct _DBusCmd
{
   int cmd;
   char service[MAX_LEN_SRV];
   char path[MAX_LEN_PATH];
   char iface[MAX_LEN_IFACE];
   char method[MAX_LEN_METHOD];
   GPtrArray * params_array;
   GVariant * input_variant;
   gchar * iparams_type;    //input parameters type string
   gchar * oparams_type;
}DBusCmd;

static void _dump_params(GPtrArray * params_array)
{
   if((NULL != params_array) && params_array->len)   
   {
      unsigned int i;
      bbc_log(BBC_LOG_VERBOSE, "%d parameters in the array\n", params_array->len);
      for(i = 0; i < params_array->len; i++)
      {
         DBusParameter * param = g_ptr_array_index(params_array, i);
         if(param->direction == 0)
            bbc_log(BBC_LOG_VERBOSE, "%d: dir: in. type: %s. %s=%s\n", i, param->type, param->name, param->value);
         else
            bbc_log(BBC_LOG_VERBOSE, "%d: dir: out. type: %s\n", i, param->type);
      }
   }
   else
      bbc_log(BBC_LOG_VERBOSE, "no parameters in the array\n");
}

static gboolean _has_input_param(GPtrArray * params_array)
{
   if(0 < params_array->len)
   {
      gsize i;
      for(i = 0; i < params_array->len; i++)
      {
         DBusParameter * param = g_ptr_array_index(params_array, i);
         if(0 == param->direction)
            return TRUE;
      }
   }

   return FALSE;
}

static gboolean _has_output_param(GPtrArray * params_array)
{
   if(0 < params_array->len)
   {
      gint i;
      for(i = (params_array->len -1); i >= 0; i--)
      {
         DBusParameter * param = g_ptr_array_index(params_array, i);
         if(1 == param->direction)
            return TRUE;
      }
   }

   return FALSE;
}


static gchar * _get_input_param_val(GPtrArray * params_array, gsize index)
{
   if(NULL == params_array)
      return NULL;

   if(index < params_array->len)
   {
      DBusParameter * parameter = g_ptr_array_index(params_array, index);
      if(0 == parameter->direction)
         return parameter->value;
   }

   return NULL;
}

static gchar * _get_ptypes_string(GPtrArray * params_array, 
      gboolean bInputParam, 
      gboolean bNeedTupleSymble)
{
   gsize i;
   GString * param_type = NULL;
   
   if(NULL == params_array)
      return NULL;

   if(bInputParam && (!_has_input_param(params_array)))
      return NULL;

   if(!bInputParam && (!_has_output_param(params_array)))
      return NULL;
      
   param_type = g_string_new(NULL);

   if(bNeedTupleSymble)
      g_string_append(param_type,"(");
      
   for(i=0; i<params_array->len; i++)
   {
      DBusParameter * parameter = g_ptr_array_index(params_array, i);

      if(bInputParam && (0 == parameter->direction))
      {
            g_string_append(param_type, parameter->type);
      }

      if(!bInputParam && (1 == parameter->direction))
      {
            g_string_append(param_type, parameter->type);
      }      
   }

   if(bNeedTupleSymble)
      g_string_append(param_type, ")");  

   return g_string_free(param_type, FALSE);
}

/*param_str looks like:
*  dir-type-value%dir-type-value...
*/
static gboolean _parse_param_string(const gchar * param_str, DBusCmd * dbus_cmd)
{
   gchar ** params;
   guint i;   

   if((NULL == param_str) || (NULL == dbus_cmd))
      return FALSE; 
      
   dbus_cmd->params_array = g_ptr_array_new();

   params = g_strsplit (param_str, "%", -1);
   bbcLog_verbose("parsing pram string: \n");
   for (i = 0; params[i] != NULL; i++)
   {
      gchar **param;
      bbcLog_verbose("  %s\n", params[i]);  
      g_strchomp(g_strchug(params[i]));

      DBusParameter * dbus_param = g_malloc0(sizeof(DBusParameter));
      if(NULL == dbus_param)
      {
         g_ptr_array_free(dbus_cmd->params_array, TRUE);
         g_strfreev(params);
         return FALSE;
      }

      /* The params string has the format of: direction-type-name-value
       * We want to split the params string into max 4 tokens delimited by "-"
       * to get the values of direction, type, name and value.
       */
      param = g_strsplit (params[i], "-", 4);

      if (param[0])
      {
         bbcLog_verbose("    %s\n", param[0]);
         if (0 == g_strcmp0(param[0], "in"))
         {
            if (param[1] && param[2] && param[3])
            {
               dbus_param->direction= 0;
               snprintf(dbus_param->type, sizeof(dbus_param->type), "%s", param[1]);
               snprintf(dbus_param->name, sizeof(dbus_param->name), "%s", param[2]);
               snprintf(dbus_param->value, sizeof(dbus_param->value), "%s", param[3]);
            }
         }
         else
         {
            if (param[1])
            {
               dbus_param->direction = 1;
               snprintf(dbus_param->type, sizeof(dbus_param->type), "%s", param[1]);
            }
         }
      }
      g_ptr_array_add(dbus_cmd->params_array , (gpointer)dbus_param);
      g_strfreev(param);
   }     
    
   dbus_cmd->iparams_type = _get_ptypes_string(dbus_cmd->params_array, TRUE, TRUE);
   dbus_cmd->oparams_type = _get_ptypes_string(dbus_cmd->params_array, FALSE, TRUE);

   bbcLog_verbose("  input params type string: %s. output parameter string: %s\n", 
               dbus_cmd->iparams_type, 
               dbus_cmd->oparams_type);

   _dump_params(dbus_cmd->params_array);
   g_strfreev(params);

   return TRUE;   
}


/*convert input parameters into a variant*/
static gboolean _compose_input_parameters(DBusCmd * dbus_cmd)
{
   gboolean result = TRUE;
   GVariantBuilder builder;
   guint32 i;
   char *endptr;

   if((NULL == dbus_cmd) ||(NULL == dbus_cmd->params_array))
      return FALSE;
   if(!_has_input_param(dbus_cmd->params_array))
   {
      dbus_cmd->input_variant = NULL;
      return TRUE;
   }

   g_variant_builder_init (&builder, G_VARIANT_TYPE (dbus_cmd->iparams_type));
   
   for(i = 0; i < dbus_cmd->params_array->len; i++)
   {
      DBusParameter * param = g_ptr_array_index(dbus_cmd->params_array, i);
      if(0 == param->direction)
      {
         /*for boolean, it is OK user inputs "true", or "false" or "1" for true
      * or "0" for false
      */
         if(0 == g_strcmp0(param->type, "b"))
         {
            gboolean b;
            if(g_strcmp0(param->value, "true") == 0)
               b = TRUE;
            else if(g_strcmp0(param->value, "false") == 0)
               b = FALSE;
            else
         {
            guint32 val = atoi(param->value);
               if(val == 1)
                  b = TRUE;
               else if(val == 0)
                  b = FALSE;
               else
               {
                  result = FALSE;
                  break;
               }                
         }
            g_variant_builder_add (&builder, "b", b);
         }
         else if((0 == g_strcmp0(param->type, "y"))
            || (0 == g_strcmp0(param->type, "n"))
            || (0 == g_strcmp0(param->type, "q"))
            || (0 == g_strcmp0(param->type, "i"))
            || (0 == g_strcmp0(param->type, "u")))
         {
            gint val = atoi(param->value);
            g_variant_builder_add (&builder, param->type, val);
         }
         else if(0 == g_strcmp0(param->type, "x"))
         {
            gint64 val =  strtoll(param->value, &endptr, 10);
            g_variant_builder_add (&builder, "x", val);
         }
         else if(0 == g_strcmp0(param->type, "t"))
         {
            gint64 val =  strtoll(param->value, &endptr, 10);
            g_variant_builder_add (&builder, "t", val);
         }
         else if(0 == g_strcmp0(param->type, "s"))
         {
            g_variant_builder_add (&builder, "s", param->value);
         }
         else if(0 == g_strcmp0(param->type, "as"))
         {
            GVariantBuilder *builderAS = NULL;
            char *pToken = NULL, *pLast = NULL;

            /* generate array of string */
            builderAS = g_variant_builder_new (G_VARIANT_TYPE ("as"));
            /* parse param value that has the expected format:
             * "item1,item2,..." with MAX_LEN_VALUE (1024) */
            pToken = strtok_r(param->value, ",", &pLast);
            while (pToken != NULL)
            {
               /* strip item, and add it to array of string */
               g_variant_builder_add (builderAS, "s", g_strstrip(pToken));
               pToken = strtok_r(NULL, ",", &pLast);
            }
            /* add array of string to builder */
            g_variant_builder_add (&builder, "as", builderAS);
            /* unreference array of string */
            g_variant_builder_unref (builderAS);
         }
         else
         {
            bbcLog_error("  !Error: not support this type yet=%s.\n", param->type);
            result = FALSE;
            break;
         }
      }
   }

   dbus_cmd->input_variant = g_variant_builder_end (&builder);
   char *printed = g_variant_print(dbus_cmd->input_variant, FALSE);
   bbcLog_verbose("  variant composed: %s\n", printed);
   g_free(printed);
   
   return result;
}

/*parsing parameters carried in JSON
* Parameters:
*  payload (IN): JSON string. it should carry 
*     service name, object path, interface name, method name and properties.*     
*  dbus_cmd (OUT): structure to hold parsing result
*/
static int _parse_payload(int command, char * payload, DBusCmd * dbus_cmd)
{
   int result = RESULT_OK;
   
   json_object* jsonobj = NULL;
   json_object * srvobj = NULL;
   json_object * pathobj = NULL;
   json_object * propsobj = NULL;

   if(command == COMMAND_DBUS_LIST)
      return RESULT_OK;

   bbcLog_verbose("dbus payload to parse: %s\n", payload);
   jsonobj = json_tokener_parse(payload);
   if(NULL == jsonobj)
   {
      bbcLog_error("  Invalid content of JSON command\n");
      return RESULT_EPKT;
   }

   if(!json_object_object_get_ex(jsonobj, KEY_SRV, &srvobj))
   {
      bbcLog_error("  no service object\n");
      if(COMMAND_DBUS_LIST != dbus_cmd->cmd)
      {
         result = RESULT_EPKT;
         goto DBUS_PARSE_EXIT;
      }
   }
   else
   {
      const char * service = json_object_get_string(srvobj);
      bbcLog_debug("  dbus service: %s\n", service);
      strncpy(dbus_cmd->service, service, MAX_LEN_SRV-1);
   }

   if(!json_object_object_get_ex(jsonobj, KEY_PATH, &pathobj))
   {
       bbcLog_error("  E:no path object\n");
       if(COMMAND_DBUS_LIST != dbus_cmd->cmd)
       {
          result = RESULT_EPKT;
          goto DBUS_PARSE_EXIT;
       }
   }
   else
   {
      const  char * path = json_object_get_string(pathobj);
      bbcLog_debug("  dbus path: %s\n", path);
      strncpy(dbus_cmd->path, path, MAX_LEN_PATH-1);
      if(!g_variant_is_object_path(dbus_cmd->path))
      {
         result = RESULT_EPRAM;
         goto DBUS_PARSE_EXIT;
      }
   }

   json_object * ifaceobj = NULL;
   if(json_object_object_get_ex(jsonobj, KEY_IFACE, &ifaceobj))
   {
      const  char * iface = json_object_get_string(ifaceobj);
      bbcLog_debug("  dbus interface: %s\n", iface);
      strncpy(dbus_cmd->iface, iface, MAX_LEN_IFACE-1);
   }

   json_object * methodObj = NULL;
   if(json_object_object_get_ex(jsonobj, KEY_METHOD, &methodObj))
   {
      const char * method = json_object_get_string(methodObj);
      bbcLog_debug("  dbus method: %s\n", method);
      strncpy(dbus_cmd->method, method, MAX_LEN_METHOD-1);
   }

   if(json_object_object_get_ex(jsonobj, KEY_PROP, &propsobj))
   {
      const  char * prop = json_object_get_string(propsobj);
      bbcLog_debug("  dbus properties: %s\n", prop);
      if(!_parse_param_string(prop, dbus_cmd))
         result = RESULT_EPRAM;
   }
   
DBUS_PARSE_EXIT:   
   json_object_put(jsonobj);
   return result;
}

static char * _convert_variant_to_str(GPtrArray * params_array, GVariant * result)
{
   guint i, totalLen;
   char value[512] = {0}; 
   char *vptr = value;
   char *next = vptr;
   char *endPtr;
   char *reply = NULL;
   gboolean firstParam = TRUE;
   char *printed = g_variant_print(result, FALSE);

   if(strlen(printed) > 511)
      return printed;
   
   snprintf(value, 511, "%s", printed);
   bbcLog_verbose("  returned raw result: %s\n",value);
   if((value[0] = '(') && (value[strlen(value) - 1] ==')' )){
      value[strlen(value) - 1] = '\0';
      vptr = &value[1];
   }  

   totalLen = strlen(value);
   endPtr = vptr + totalLen;

   for(i=0; i<params_array->len; i++)
   {
      DBusParameter * param = g_ptr_array_index(params_array, i);
      if(1 == param->direction && vptr != NULL)
      {
         GVariantType * type = (GVariantType *)(param->type);
         if(g_variant_type_is_basic(type) ||g_variant_type_is_variant(type))
         {
            next = strchr(vptr, ',');
            if(!next)
               next = endPtr;
            strncpy(param->value, vptr, (size_t)(next-vptr));
            vptr = next + 1;
         }
         else if(g_variant_type_is_array(type))
         {
            next = strchr(vptr, '[');
            if(next)
            {
               char *next2 = strchr(next, ']');
               if(next2)
               {
                  strncpy(param->value, next, (size_t)(next2-next + 1));
                  next2 = strchr(next2, ',');
                  if(next2)
                     next2 +=1;
                  vptr = next2;
               }
            }
         }
         else if(g_variant_type_is_tuple(type))
         {
            next = strchr(vptr, '(');
            if(next)
            {
               char *next2 = strchr(next, ')');
               if(next2)
               {
                  strncpy(param->value, next, (size_t)(next2-next + 1));
                  next2 = strchr(next2, ',');
                  if(next2)
                     next2 +=1;
                  vptr = next2;
               }
            }
         }

         if(firstParam)
         {
            reply = g_strdup(param->value);
            firstParam = FALSE;
         }
         else
         {
            char *_str = g_strconcat(reply, "&", param->value, NULL);
            g_free(reply);
            reply = _str;
         }

         bbcLog_verbose("  value %d=%s.\n", i, param->value);
      }

      if((vptr - value) > (int) totalLen)
         break;
   }

   if(reply)
   {
      totalLen = strlen(reply);
      if(reply[totalLen-1] == '&')
         reply[totalLen-1] = '\0';

      g_free(printed);
   }
   else
      reply = printed;

   bbcLog_verbose("  reply parameter string=%s\n",reply);
   return reply;
}

GDBusConnection * _get_connection(void)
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

static int _introspect_service(char *service_name, char *path, char **last_path)
{
   int ret = 1;
   GVariant * result = NULL;
   gchar * xml_data = NULL;
   GError	* err = NULL;
   int node_cnt = 0;
   GDBusNodeInfo * node_info;
   char next_path[128] = {0};

   //g_printf("  service: %s. path: %s\n", service_name, path);
   
   GDBusConnection * connection = _get_connection();
   if(connection ==  NULL)
   {
      return 1;
   }

   result = g_dbus_connection_call_sync(connection,
                 service_name, 
                 (NULL != path)? path: "/", 
                 "org.freedesktop.DBus.Introspectable", 
                 "Introspect",
                 NULL, 
                 G_VARIANT_TYPE("(s)"), 
                 G_DBUS_CALL_FLAGS_NONE, 
                 -1, 
                 NULL, 
                 &err); 
   
   if(NULL != result)
   {
      g_variant_get (result, "(&s)", &xml_data);
      //g_printf("  xml data: %s\n", xml_data);
      node_info = g_dbus_node_info_new_for_xml(xml_data, &err);
      if(node_info != NULL)
      {         
         while(node_info->nodes[node_cnt] != NULL)
         {
            node_cnt++;
         }

         if((node_cnt > 1) || (node_info->interfaces[0] != NULL))
         {
            *last_path = g_strdup(path);
            ret = 0;
         }
         else
         {
            int path_len = 0;
            if(NULL != path)
            {
               path_len = strlen(path);
               strncpy(next_path, path, sizeof(next_path)-1);
            }
            if (path_len < (int)sizeof(next_path)-1)
               next_path[path_len] = '/';
            if(node_cnt > 0 && path_len < (int)sizeof(next_path)-1)
            {
               strncpy(&next_path[path_len+1], node_info->nodes[0]->path, sizeof(next_path)-(path_len+2));
               //g_printf("next path: %s\n", next_path);
               ret = _introspect_service(service_name, next_path, last_path);
            }
         }
      }
      g_variant_unref(result);
   } 
   else if(err)
   {
      bbcLog_debug("DBus internal error: %s\n", err->message);
      g_error_free(err);
   }   

   return ret;
}

static char * _list_services(DBusCmd *dbus_cmd __attribute__((unused)), int *res)
{
   GVariant * result = NULL;
   gchar * xml_data = NULL;
   GError	* err = NULL;
   char *valid_path;
   char *services = g_strdup("{\"services\": [");
   int len;
   char *output = NULL;
   
   GDBusConnection * connection = _get_connection();
   if(NULL == connection)
   {
      *res = RESULT_EINTERNAL;
      return g_strdup("Failed to connect to D-Bus\n");
   }

   result = g_dbus_connection_call_sync(connection,
               "org.freedesktop.DBus", 
               "/org/freedesktop/DBus", 
               "org.freedesktop.DBus", 
               "ListNames",
               NULL, 
               G_VARIANT_TYPE("(as)"), 
               G_DBUS_CALL_FLAGS_NONE, 
               -1, 
               NULL, 
               &err); 

   if(NULL == result)
   {
      if(err)
      {
         bbcLog_error("DBus internal error: %s\n", err->message);
         output = g_strdup(err->message); 
         g_error_free(err);
         g_free(services);
         *res = RESULT_EINTERNAL;
      }         
   }
   else
   {
      GVariantIter *iter;
      g_variant_get (result, "(as)", &iter);
      char *_str = NULL;

      while (g_variant_iter_loop (iter, "&s", &xml_data))
      {
         valid_path = NULL;
         bbcLog_verbose("  %s\n", xml_data);
         if(xml_data[0] != ':')  /*TBD: skip services whose name starts with ":"*/
         {
            _introspect_service(xml_data, NULL, &valid_path);
            if(valid_path != NULL)
            {
               _str = g_strconcat(services, "{\"name\":\"", xml_data, "\", \"path\":\"", valid_path, "\"},", NULL);
               g_free(services);
               services = _str;
            }
         }
      }
      len = strlen(services);
      if(services[len - 1] == ',')
         services[len-1] = '\0';
      _str = g_strconcat(services, "]}", NULL);
      g_free(services);
      services = _str;

      g_variant_iter_free (iter);
      g_variant_unref(result);

      output = services;
   }
   return output;
}

static char * _introspect(DBusCmd *dbus_cmd, int *res)
{
   GError	* err = NULL;
   GVariant * result = NULL;
   gchar * xml_data = NULL;
   char *output = NULL;
   
   GDBusConnection * connection = _get_connection();
   
   if(NULL == connection)
   {
      *res = RESULT_EINTERNAL;
      return g_strdup("Failed to connect to D-Bus\n");
   }
   result = g_dbus_connection_call_sync(connection,
               dbus_cmd->service, 
               dbus_cmd->path, 
               DBUS_INAME_INTROSPECT, 
               DBUS_METHOD_INTROSPECT,
               NULL, 
               G_VARIANT_TYPE("(s)"), 
               G_DBUS_CALL_FLAGS_NONE, 
               -1, 
               NULL, 
               &err); 
   if(NULL == result)
   {
      if(err)
      {
         bbcLog_error("DBus internal error: %s\n", err->message);
         output = g_strdup(err->message); 
         g_error_free(err);
         *res = RESULT_EINTERNAL;
      }
   }
   else
   {   
      g_variant_get (result, "(&s)", &xml_data);
      //output = g_strdup(xml_data);
      output = xml_data;
   }   

   return output;
}

static char * _get(DBusCmd *dbus_cmd, int *res)
{
   GError	* err = NULL;
   GVariant * result = NULL;  
   char *output = NULL;

   bbcLog_verbose("  Get property(service: %s. path: %s)\n", dbus_cmd->service, dbus_cmd->path);

   GDBusConnection * connection = _get_connection();
      
   if(NULL == connection)
   {
      *res = RESULT_EINTERNAL;
      return g_strdup("Failed to connect to D-Bus\n");
   }

   result = g_dbus_connection_call_sync(connection,
            dbus_cmd->service, 
            dbus_cmd->path, 
            DBUS_INAME_PROPERTIES, 
            DBUS_METHOD_GET,
            g_variant_new("(ss)",  _get_input_param_val(dbus_cmd->params_array, 0), _get_input_param_val(dbus_cmd->params_array, 1)), 
            G_VARIANT_TYPE ("(v)"), 
            G_DBUS_CALL_FLAGS_NONE, 
            -1, 
            NULL, 
            &err); 

   if(NULL == result)
   {
      if(err)
      {
         bbcLog_error("DBus internal error: %s\n", err->message);
         output = g_strdup(err->message); 
         g_error_free(err);
         *res = RESULT_EINTERNAL;
      }
   }
   else
   {
      char value[128] = {0};
      GVariant *property_value;
      char *printed;
      g_variant_get (result, "(v)", &property_value);
      printed = g_variant_print(property_value, FALSE);
      snprintf(value, sizeof(value), "%s", printed);
      bbcLog_verbose("  Get property value=%s\n", value);
      g_variant_unref(result);
      g_free(printed);
      output = g_strdup(value);
   }

   return output;
}

static char * _method_call(DBusCmd *dbus_cmd, int *res)
{
   GError	* err = NULL;
   GVariant * result = NULL;
   char *output = NULL;

   GDBusConnection * connection = _get_connection();   
   if(NULL == connection)
   {
      *res = RESULT_EINTERNAL;
      return g_strdup("Failed to connect to D-Bus\n");
   }

   if(_compose_input_parameters(dbus_cmd))
   {    
      result = g_dbus_connection_call_sync(_get_connection(),
            dbus_cmd->service, 
            dbus_cmd->path, 
            dbus_cmd->iface, 
            dbus_cmd->method,
            dbus_cmd->input_variant, 
            (dbus_cmd->oparams_type == NULL)? NULL: G_VARIANT_TYPE (dbus_cmd->oparams_type), 
            G_DBUS_CALL_FLAGS_NONE, 
            G_MAXINT, 
            NULL, 
            &err);             
   }
   else
   {
      *res = RESULT_EPRAM;
      output = g_strdup("Failed to compose input paremters");
   }
   
   if(NULL == result)
   {
      if(err)
      {
         bbcLog_error("DBus internal error: %s\n", err->message);
         output = g_strdup(err->message); 
         g_error_free(err);
         *res = RESULT_EINTERNAL;
      }
   }
   else
   {
      if(NULL != dbus_cmd->oparams_type)
      {                     
         output = _convert_variant_to_str(dbus_cmd->params_array, result);
      } 
      g_variant_unref(result);
   }

   return output;
}

static int dbus_request_handle(int command, unsigned char *payload, void *request)
{
   DBusCmd dbus_cmd;
   int result = RESULT_OK;
   char *reply = NULL;

   memset(&dbus_cmd, 0, sizeof(DBusCmd));
   result = _parse_payload(command, (char *)payload, &dbus_cmd);
   if(RESULT_OK != result)
   {
      bbcLog_error("  Error command format=%s\n", payload);
      goto DBUS_CMD_EXIT;
   }
   
   if(COMMAND_DBUS_INTROSPECT == command)
      reply = _introspect(&dbus_cmd, &result);     
   else if(COMMAND_DBUS_PROGET == command)
      reply = _get(&dbus_cmd, &result);
   else if(COMMAND_DBUS_METHOD == command)
      reply = _method_call(&dbus_cmd, &result);
   else if(COMMAND_DBUS_LIST == command)
      reply = _list_services(&dbus_cmd, &result);

DBUS_CMD_EXIT:
   if(dbus_cmd.params_array)
      g_ptr_array_free(dbus_cmd.params_array, TRUE);
   if(dbus_cmd.iparams_type)
      g_free(dbus_cmd.iparams_type);
   if(dbus_cmd.oparams_type)
      g_free(dbus_cmd.oparams_type);
      
   protocol_reply_set(request, result, (unsigned char *)reply, reply? strlen(reply) : 0, PAYLOAD_TEXT);
   if(reply)
   g_free(reply);
   return 0;
}
      
static int dbus_request_check(int command,  unsigned char *payload)
{
   bbcLog_debug(" dbus request checker: command=%d; payload=%p\n", command, payload);
   if((COMMAND_DBUS_INTROSPECT != command) 
      && (COMMAND_DBUS_METHOD != command)
      && (COMMAND_DBUS_PROGET!= command)
      && (COMMAND_DBUS_PROSET!= command)
      && (COMMAND_DBUS_LIST!= command))
   {
      bbcLog_error(" Invalid D-Bus command: %d\n",  command);
      return  RESULT_ECMD;
   }

   if((COMMAND_DBUS_LIST!= command) &&(!payload))
   {
      bbcLog_debug(" error");
      return RESULT_EPKT;
   }
   return RESULT_OK;
}


void dbus_init(void)
{
   protocol_target_register(PACKET_TARGET_DBUS, "D-Bus",
         dbus_request_handle, 
         dbus_request_check);
}

