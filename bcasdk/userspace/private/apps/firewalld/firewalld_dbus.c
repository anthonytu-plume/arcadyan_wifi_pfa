/***********************************************************************
 *
 *  Copyright (c) 2022  Broadcom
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
 *
 ************************************************************************/


#include "firewalld.h"
#include "bcm_dbus_intf.h"
#include "cms_util.h"
#include <gio/gio.h>
#include <glib/gprintf.h>

static const gchar introspection_xml[] =
  "<node>"
  "  <interface name='com.broadcom.FirewallService'>"
  "    <method name='bcm_setIptablesRule'>"
  "      <arg direction='in' type='s' name='rule'>"
  "        <doc:doc><doc:summary>iptables rule string </doc:summary></doc:doc>"
  "      </arg>"
  "      <arg direction='out' type='u' name='result'>"
  "        <doc:doc><doc:summary>Operation result code as defined SpdRet enum in beep.h</doc:summary></doc:doc>"
  "      </arg>"
  "      <arg direction='out' type='s' name='errorStr'>"
  "        <doc:doc><doc:summary>Detailed error information</doc:summary></doc:doc>"
  "      </arg>"
  "      <doc:doc>"
  "        <doc:description>This method executes 1 IPTables rule. If an option in the rule is not supported, error is returned</doc:description>"
  "      </doc:doc>"
  "    </method>"
  "    <method name='bcm_setHostIptablesRule'>"
  "      <arg direction='in' type='s' name='name'>"
  "        <doc:doc><doc:summary>the name of the component who sets the rule</doc:summary></doc:doc>"
  "      </arg>"
  "      <arg direction='in' type='s' name='rule'>"
  "        <doc:doc><doc:summary>iptables rule string </doc:summary></doc:doc>"
  "      </arg>"
  "      <arg direction='out' type='u' name='result'>"
  "        <doc:doc><doc:summary>Operation result code as defined SpdRet enum in beep.h</doc:summary></doc:doc>"
  "      </arg>"
  "      <arg direction='out' type='s' name='errorStr'>"
  "        <doc:doc><doc:summary>Detailed error information</doc:summary></doc:doc>"
  "      </arg>"
  "      <doc:doc>"
  "        <doc:description>This method executes 1 IPTables rule. If an option in the rule is not supported, error is returned</doc:description>"
  "      </doc:doc>"
  "    </method>"
  "    <method name='bcm_dumpIptablesRules'>"
  "      <arg direction='out' type='as' name='rules'>"
  "        <doc:doc><doc:summary>This method only returns iptables rules in standard netfilter chains (e.g. INPUT/OUTPUT/FORWARD/...)</doc:summary></doc:doc>"
  "      </arg>"
  "      <doc:doc>"
  "        <doc:description>Display iptables rules in standard netfilter chains</doc:description>"
  "      </doc:doc>"
  "    </method>"
  "    <method name='bcm_setIpsetRule'>"
  "      <arg direction='in' type='s' name='rule'>"
  "        <doc:doc><doc:summary>ipset rule string </doc:summary></doc:doc>"
  "      </arg>"
  "      <arg direction='out' type='u' name='result'>"
  "        <doc:doc><doc:summary>Operation result code as defined SpdRet enum in beep.h</doc:summary></doc:doc>"
  "      </arg>"
  "      <arg direction='out' type='s' name='errorStr'>"
  "        <doc:doc><doc:summary>Detailed error information</doc:summary></doc:doc>"
  "      </arg>"
  "      <doc:doc>"
  "        <doc:description>This method executes 1 IPSet rule, and returns error if there is syntax error or unsupported option in the rule</doc:description>"
  "      </doc:doc>"
  "    </method>"
  "  </interface>"
  "</node>";

static guint subscription_id = 0;
static GDBusProxy *dbus_proxy = NULL;

extern CmsRet fwsIptables_containerDown(const char *containerName);
extern SpdRet fwsIptables_set(const char *rule, const char *container);

static void setIptablesRule(GVariant *parameters,
                            GDBusMethodInvocation *invocation,
                            const gchar *sender);
static void setHostIptablesRule(GVariant *parameters,
                                GDBusMethodInvocation *invocation,
                                const gchar *sender);
static void dumpIptablesRules(GVariant *parameters,
                              GDBusMethodInvocation *invocation,
                              const gchar *sender);
static void setIpsetRule(GVariant *parameters,
                         GDBusMethodInvocation *invocation,
                         const gchar *sender);

typedef void (*FN_METHOD_HANDLER)(GVariant *parameters,
                                  GDBusMethodInvocation *invocation,
                                  const gchar *sender);

typedef struct
{
    char method_name[BEEP_MEMBER_LEN_MAX+1];
    FN_METHOD_HANDLER method_handler;
} METHOD_INFO, *PMETHOD_INFO;

METHOD_INFO firewalld_methods[] =
{
   {
      "bcm_setIptablesRule",
      setIptablesRule,
   },
   {
      "bcm_setHostIptablesRule",
      setHostIptablesRule,
   },
   {
      "bcm_dumpIptablesRules",
      dumpIptablesRules,
   },
   {
      "bcm_setIpsetRule",
      setIpsetRule,
   },
};

SpdRet getContainerByBusName(const char *busname, char *container, int len)
{
   GVariant *result = NULL;
   GError *error  = NULL;
   ZbusAddr dest;
   GDBusProxy *spd_proxy = NULL;
   SpdRet ret = SPDRET_SUCCESS;

   cmsLog_debug("BusName<%s>", busname);

   snprintf(dest.busName, sizeof(dest.busName), "%s", SPD_BUS_NAME);
   snprintf(dest.objPath, sizeof(dest.objPath), "%s", SPD_OBJECT_PATH);
   snprintf(dest.intfName, sizeof(dest.intfName), "%s", SPD_INTERFACE);

   spd_proxy = dbusIntf_getOutboundHandle(&dest);

   if (spd_proxy == NULL)
   {
      cmsLog_error("NULL spd_proxy");
      return SPDRET_INTERNAL_ERROR;
   }

   result = g_dbus_proxy_call_sync(spd_proxy,
                                   "GetNameByBusname",
                                   g_variant_new ("(s)", busname),
                                   G_DBUS_CALL_FLAGS_NO_AUTO_START,
                                   -1,
                                   NULL,
                                   &error);

   if (error != NULL)
   {
      cmsLog_error("g_dbus_proxy_call_sync error: %s", error->message);
      ret = SPDRET_INTERNAL_ERROR;
      g_clear_error(&error);

      if (result != NULL)
      {
         g_variant_unref(result);
      }
   }
   else if (result != NULL)
   {
      gchar *response;

      g_variant_get(result, "(us)", &ret, &response);

      if ((ret == SPDRET_SUCCESS) && response)
      {
         strncpy(container, response, len-1);
      }

      g_free(response);
      g_variant_unref(result);
   }

   dbusIntf_freeOutboundHandle(spd_proxy);

   cmsLog_debug("ret<%d> container<%s>", ret, container);
   return ret;
}

static void setIptablesRule(GVariant *parameters,
                            GDBusMethodInvocation *invocation,
                            const gchar *sender)
{
   gchar *rule = NULL;
   SpdRet ret = SPDRET_SUCCESS;
   char container[BEEP_CONTNAME_LEN_MAX]={0};
   char errStr[BUFLEN_1024]={0};

   g_variant_get(parameters, "&s", &rule);

   ret = getContainerByBusName(sender, container, sizeof(container));
   if (ret != SPDRET_SUCCESS)
   {
      cmsLog_error("fail to get container name by bus addr<%s>", sender);
      snprintf(errStr, sizeof(errStr)-1, "fail to execute<%s>", rule);
      goto out;
   }
   ret = fwsIptables_set(rule, container);

   if (ret != SPDRET_SUCCESS)
   {
      snprintf(errStr, sizeof(errStr)-1, "fail to execute<%s>", rule);
   }

out:
   g_dbus_method_invocation_return_value(invocation, g_variant_new ("(us)",
                                         ret, errStr));
}  

static void setHostIptablesRule(GVariant *parameters,
                                GDBusMethodInvocation *invocation,
                                const gchar *sender  __attribute__((unused)))
{
   gchar *rule = NULL;
   SpdRet ret = SPDRET_SUCCESS;
   gchar *name = NULL;
   char errStr[BUFLEN_1024]={0};

   g_variant_get(parameters, "(&s&s)", &name, &rule);

   ret = fwsIptables_set(rule, name);

   if (ret != SPDRET_SUCCESS)
   {
      snprintf(errStr, sizeof(errStr)-1, "fail to execute<%s> for <%s>",
               name, rule);
   }

   g_dbus_method_invocation_return_value(invocation, g_variant_new ("(us)",
                                         ret, errStr));
}  

static void runCmd(const char *cmd, GVariantBuilder *lines)
{
   char buf[BUFLEN_1024]={0};
   FILE *fp;
   int rc;

   fp = popen(cmd, "r");

   if (fp == NULL)
   {
      cmsLog_error("cmd<%s> failed", cmd);
      return;
   }

   memset(buf, 0, sizeof(buf));
   while (fgets(buf, sizeof(buf), fp) != NULL)
   {
      if (strlen(buf) > 0)
      {
         cmsLog_debug("%s", buf);
         g_variant_builder_add(lines, "s", buf);
      }
   }

   rc = pclose(fp);

   if (WEXITSTATUS(rc) != 0)
   {
      cmsLog_error("exit: cmd<%s> failed", cmd);
   }
}

static void dumpIptablesRules(GVariant *parameters __attribute__((unused)),
                              GDBusMethodInvocation *invocation,
                              const gchar *sender __attribute__((unused)))
{
   GVariantBuilder *lines = NULL;

   lines = g_variant_builder_new(G_VARIANT_TYPE ("as"));

#ifndef SUPPORT_NF_TABLES
   runCmd("iptables -t filter -L INPUT -n", lines);
   runCmd("iptables -t filter -L FORWARD -n", lines);
   runCmd("iptables -t filter -L OUTPUT -n", lines);
   runCmd("iptables -t nat -L PREROUTING -n", lines);
   runCmd("iptables -t nat -L INPUT -n", lines);
   runCmd("iptables -t nat -L OUTPUT -n", lines);
   runCmd("iptables -t nat -L POSTROUTING -n", lines);
   runCmd("iptables -t mangle -L PREROUTING -n", lines);
   runCmd("iptables -t mangle -L INPUT -n", lines);
   runCmd("iptables -t mangle -L FORWARD -n", lines);
   runCmd("iptables -t mangle -L OUTPUT -n", lines);
   runCmd("iptables -t mangle -L POSTROUTING -n", lines);
#else
   runCmd("nft list chains", lines);
#endif
   
   g_dbus_method_invocation_return_value(invocation, g_variant_new ("(as)",
                                         lines));
   g_variant_builder_unref(lines);
}  

static SpdRet executeIpsetCmd(const char *rule)
{
   char buf[BUFLEN_1024];
   FILE *fp;
   int rc;
   SpdRet ret = SPDRET_SUCCESS;

   if (!rule)
   {
      ret = SPDRET_INVALID_ARGUMENT;
      goto out;
   }

   if (strncmp(rule, "ipset ", 6) != 0 ||
       strlen(rule) >= BUFLEN_1024 ||
       strpbrk(rule, ";&|`$()<>\\\"'\n\r") != NULL)
   {
      cmsLog_error("reject unsafe ipset rule<%s>", rule);
      ret = SPDRET_INVALID_ARGUMENT;
      goto out;
   }

   fp = popen(rule, "r");

   if (fp == NULL)
   {
      ret = SPDRET_INTERNAL_ERROR;
      goto out;
   }

   memset(buf, 0, sizeof(buf));
   while (fgets(buf, sizeof(buf), fp) != NULL)
   {
      if (strlen(buf) > 0)
      {
         cmsLog_debug("%s", buf);
      }
   }

   rc = pclose(fp);

   if (WEXITSTATUS(rc) != 0)
   {
      cmsLog_error("fail cmd<%s> rc<%d>", rule, rc);
      ret = SPDRET_INTERNAL_ERROR;
   }

out:
   return ret;
}

static void setIpsetRule(GVariant *parameters,
                            GDBusMethodInvocation *invocation,
                            const gchar *sender __attribute__((unused)))
{
   gchar *rule = NULL;
   SpdRet ret = SPDRET_SUCCESS;
   char errStr[BUFLEN_1024]={0};

   g_variant_get(parameters, "&s", &rule);

   cmsLog_debug("rule<%s>", rule);
   /* execute the ipset rule without updating any mdm */
   ret = executeIpsetCmd(rule);
   if (ret != SPDRET_SUCCESS)
   {
      snprintf(errStr, sizeof(errStr)-1, "ipset rule<%s> failed", rule);
   }

   g_dbus_method_invocation_return_value(invocation, g_variant_new ("(us)",
                                         ret, errStr));
}  

static void firewalld_process_method_call(const void *arg1, const void *arg2,
                                          void *arg3, void *arg4)
{
   const gchar *method_name = NULL;
   const gchar *sender = NULL;
   GVariant *parameters = NULL;
   GDBusMethodInvocation *invocation = NULL;

   method_name = arg1;
   sender = arg2;
   parameters = arg3;
   invocation = arg4;

   guint32 i = 0, num_methods = 0;

   num_methods = sizeof(firewalld_methods) / sizeof(METHOD_INFO);

   for (i = 0; i < num_methods; i++)
   {
      if (g_strcmp0 (method_name, firewalld_methods[i].method_name) == 0)
      {
         (*firewalld_methods[i].method_handler)(parameters, invocation, sender);
         break;
      }
   }
}

void bus_addCustomMethod(const void *methodCtx)
{
   ZbusMethodContext *mctx = (ZbusMethodContext *)methodCtx;
   ZbusMethodInfo customMethod;

   memset(&customMethod, 0, sizeof(customMethod));

   snprintf(customMethod.objPath, sizeof(customMethod.objPath),
            FIREWALLD_OBJECT_PATH);
   snprintf(customMethod.name, sizeof(customMethod.name),
            FIREWALLD_INTERFACE);
   customMethod.intfHandler = firewalld_process_method_call;
   customMethod.introspection = introspection_xml;

   zbusIntf_addMethod(mctx, &customMethod);
}

void spd_signal_handler(GDBusConnection  *connection __attribute__((unused)),
                        const gchar   *sender_name __attribute__((unused)),
                        const gchar   *object_path __attribute__((unused)),
                        const gchar   *interface_name __attribute__((unused)),
                        const gchar   *signal_name,
                        GVariant      *parameters,
                        gpointer      user_data __attribute__((unused)))
{
   if (!cmsUtl_strcmp(object_path, SPD_OBJECT_PATH) &&
       !cmsUtl_strcmp(interface_name, SPD_INTERFACE) &&
       !cmsUtl_strcmp(signal_name, BEEP_SIGNAL_CONTAINER_STATUS_CHANGE))
   {
      gchar *containerName  = NULL;
      int status;

      g_variant_get(parameters, "(si)", &containerName, &status);

      cmsLog_debug("signal<%s> containerName<%s> status<%d>",
                   signal_name, containerName, status);

      if (status == BEEP_UNIT_STATUS_DOWN)
      {
         fwsIptables_containerDown(containerName);
      }
      
      g_free(containerName);
   }
}

void bus_addCustomHandler(void)
{
   ZbusAddr dest;

   snprintf(dest.busName, sizeof(dest.busName), "%s", DBUS_BUS_NAME);
   snprintf(dest.objPath, sizeof(dest.objPath), "%s", DBUS_OBJECT_PATH);
   snprintf(dest.intfName, sizeof(dest.intfName), "%s", DBUS_INTERFACE);

   dbus_proxy = dbusIntf_getOutboundHandle(&dest);
   if (dbus_proxy == NULL)
   {
      cmsLog_error("could not get proxy handle to <%s>", dest.busName);
      return;
   }

   subscription_id = g_dbus_connection_signal_subscribe(
                                    g_dbus_proxy_get_connection (dbus_proxy),
                                    SPD_BUS_NAME,
                                    SPD_INTERFACE,
                                    BEEP_SIGNAL_CONTAINER_STATUS_CHANGE,
                                    SPD_OBJECT_PATH,
                                    NULL,
                                    G_DBUS_SIGNAL_FLAGS_NONE,
                                    spd_signal_handler,
                                    NULL,
                                    NULL);
}

void bus_cleanupCustomHandler(void)
{
   /* There is no need to clean up because by the time it gets here,
    * dbus is already cleared.   There will be warning messages from glib at reboot.
    */
#if 0   
   if ((dbus_proxy != NULL) && (g_dbus_proxy_get_connection(dbus_proxy) != NULL))
   {
      g_dbus_connection_signal_unsubscribe(
                                    g_dbus_proxy_get_connection (dbus_proxy),
                                    subscription_id);

      dbusIntf_freeOutboundHandle(dbus_proxy);
   }
#endif   
}
