/***********************************************************************
 *
 *  Copyright (c) 2007-2010  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2012:proprietary:standard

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

#include "cms_core.h"
#include "cms_dal.h"
#include "cms_util.h"

#ifdef BUILD_NEO_BDK
#include <amxc/amxc.h>
#include <amxp/amxp_signal.h>
#include <amxp/amxp_slot.h>
#include <amxd/amxd_types.h>
#include <amxb/amxb.h>
#include <amxb/amxb_connect.h>
#include <amxb/amxb_operators.h>

#include "dal_amxbridge.h"
#endif

/* local functions */
static CmsRet fillDDnsCfg(const char *fullyQualifiedDomainName, const char *userName, const char *password, const char *interface, unsigned short int providerName, DDnsCfgObject *ddnsCfg);

CmsRet dalDDns_addEntry(const char *fullyQualifiedDomainName, const char *userName, const char *password, const char *interface, unsigned short int providerName)
{
   CmsRet ret = CMSRET_SUCCESS;

   if (fullyQualifiedDomainName == NULL || userName == NULL ||
       password == NULL || interface == NULL)
   {
      cmsLog_error("NULL argument passed to dalDDns_addEntry");
      return CMSRET_INVALID_ARGUMENTS;
   }

#ifdef BUILD_NEO_BDK


   DAL_AMXBRIDGE_WITHAMXB
   {
      if (!bus_connected()) {
         cmsLog_error("AMXB Bus context is NULL. Cannot add DDNS entry.");
         DAL_AMXBRIDGE_FALLBACK();
      }

      int amxb_ret;
      amxc_var_t params;
      amxc_var_t amxb_result;
      char providerName_str[32] = {0};

      switch (providerName) {
      case 0:
         snprintf(providerName_str, sizeof(providerName_str), "tzo");   
         break;
      case 1:
         snprintf(providerName_str, sizeof(providerName_str), "dyndns");   
         break;
      case 2:
         snprintf(providerName_str, sizeof(providerName_str), "noip");   
         break;
      default:
         snprintf(providerName_str, sizeof(providerName_str), "dyndns");
         break;
      }

      amxc_var_init(&params);
      amxc_var_init(&amxb_result);

      amxc_var_set_type(&params, AMXC_VAR_ID_HTABLE);
      amxc_var_add_key(bool, &params, "Enable", true);
      amxc_var_add_key(cstring_t, &params, "Domain", fullyQualifiedDomainName);
      amxc_var_add_key(cstring_t, &params, "Username", userName);
      amxc_var_add_key(cstring_t, &params, "Password", password);
      amxc_var_add_key(cstring_t, &params, "Interface", interface);
      amxc_var_add_key(cstring_t, &params, "Server", providerName_str);

      cmsLog_debug("Attempting amxb_add for DynamicDNS.Client. with Domain=%s", fullyQualifiedDomainName);

      amxb_ret = amxb_add(g_bus_ctx, "DynamicDNS.Client.", 0, NULL, &params, &amxb_result, TIMEOUT);

      if (amxb_ret != AMXB_STATUS_OK) {
         cmsLog_error("amxb_add(\"DynamicDNS.Client.\") failed, ret=%d", amxb_ret);
         ret = CMSRET_INTERNAL_ERROR;
         amxc_var_clean(&params);
         amxc_var_clean(&amxb_result);
         DAL_AMXBRIDGE_FALLBACK();
      } else {
         cmsLog_debug("amxb_add for DDNS succeeded!");
      }

      amxc_var_clean(&params);
      amxc_var_clean(&amxb_result);
   }
   DAL_AMXBRIDGE_WITHOUTAMXB()
   {
      cmsLog_error("AMX exception in dalDDns_addEntry! Falling back to CMS...");
#endif
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   InstanceIdStack iidStack1 = EMPTY_INSTANCE_ID_STACK;
   DDnsCfgObject *ddnsCfg = NULL;
   DDnsCfgObject *ddnsCfg1 = NULL;

   /* adding a new dynamic dns entry */
   cmsLog_debug("Adding new dynamic dns entry with %s/%s/%s/%s/%u", fullyQualifiedDomainName, userName, password, interface, providerName);

   while((ret=cmsObj_getNext( MDMOID_D_DNS_CFG, &iidStack1, (void **) &ddnsCfg1))==CMSRET_SUCCESS){
	  if (!cmsUtl_strcmp(fullyQualifiedDomainName, ddnsCfg1->fullyQualifiedDomainName)){
	  ret=CMSRET_INVALID_ARGUMENTS;
	  cmsObj_free((void **) &ddnsCfg1);
	  return ret;
	  }	 
         cmsObj_free((void **) &ddnsCfg1);	
   }
   
   /* add new instance */
   if ((ret = cmsObj_addInstance(MDMOID_D_DNS_CFG, &iidStack)) != CMSRET_SUCCESS)
   {
      cmsLog_error("could not create new Forwarding, ret=%d", ret);
      return ret;
   }

   /* get the instance of dslLinkConfig in the newly created WanConnectionDevice sub-tree */
   if ((ret = cmsObj_get(MDMOID_D_DNS_CFG, &iidStack, 0, (void **) &ddnsCfg)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Failed to get DDnsCfgObject, ret=%d", ret);
      cmsObj_deleteInstance(MDMOID_D_DNS_CFG, &iidStack);
      return ret;
   }       
   if ((ret = fillDDnsCfg(fullyQualifiedDomainName, userName, password, interface, providerName, ddnsCfg)) != CMSRET_SUCCESS)
   {
      cmsObj_free((void **) &ddnsCfg);
      cmsObj_deleteInstance(MDMOID_D_DNS_CFG, &iidStack);
      return ret;
   }
   cmsLog_debug("in ddnsCfg, %s/%s/%s/%s/%s", ddnsCfg->fullyQualifiedDomainName, ddnsCfg->userName, ddnsCfg->password, ddnsCfg->ifName, ddnsCfg->providerName);


   /* set and activate DDnsCfgObject */
   ret = cmsObj_set(ddnsCfg, &iidStack);
   cmsObj_free((void **) &ddnsCfg);

   if (ret != CMSRET_SUCCESS)
   {
      CmsRet r2;
      cmsLog_error("Failed to set DDnsCfgObject, ret = %d", ret);
       
      r2 = cmsObj_deleteInstance(MDMOID_D_DNS_CFG, &iidStack);
      if (r2 != CMSRET_SUCCESS)
      {
         cmsLog_error("failed to delete created DDnsCfgObject, r2=%d", r2);
      }

      cmsLog_debug("Failed to set dynamic dns entry and successfully delete created DDnsCfgObject");

   }
#ifdef BUILD_NEO_BDK
   }
#endif
   return ret;
}

/* Fill the given ddnsCfg object with the input data */

CmsRet fillDDnsCfg(const char *fullyQualifiedDomainName, const char *userName, const char *password, const char *interface, unsigned short int providerName, DDnsCfgObject *ddnsCfg)
{
   char providerName_str[BUFLEN_32] = {0};
   CmsRet ret=CMSRET_SUCCESS;

   ddnsCfg->enable = TRUE;
   CMSMEM_REPLACE_STRING(ddnsCfg->fullyQualifiedDomainName, fullyQualifiedDomainName);
   CMSMEM_REPLACE_STRING(ddnsCfg->userName, userName);
   CMSMEM_REPLACE_STRING(ddnsCfg->password, password);
   CMSMEM_REPLACE_STRING(ddnsCfg->ifName, interface);

   switch ( providerName )
   {
   case 0:
      snprintf(providerName_str, sizeof(providerName_str), "%s", MDMVS_TZO);   
      break;
   case 1:
      snprintf(providerName_str, sizeof(providerName_str), "%s", MDMVS_DYNDNS);   
      break;
   case 2:
      snprintf(providerName_str, sizeof(providerName_str), "%s", MDMVS_NOIP);   
      break;
   }
   CMSMEM_REPLACE_STRING(ddnsCfg->providerName, providerName_str);

   if ((ddnsCfg->fullyQualifiedDomainName == NULL) ||(ddnsCfg->userName == NULL) ||
       (ddnsCfg->password == NULL) || (ddnsCfg->ifName == NULL) || (ddnsCfg->providerName == NULL))
   {
      cmsLog_error("malloc failed.");
      ret = CMSRET_RESOURCE_EXCEEDED;
   }
   return ret;
}

CmsRet dalDDns_deleteEntry(const char *fullyQualifiedDomainName)
{
   CmsRet ret = CMSRET_SUCCESS;
#ifdef BUILD_NEO_BDK

   DAL_AMXBRIDGE_WITHAMXB
   {
      if (!bus_connected()) {
         cmsLog_error("AMXB Bus context is NULL. Cannot delete DDNS entry.");
         DAL_AMXBRIDGE_FALLBACK();
      }

      int amxb_ret;
      amxc_var_t amxb_result;
      char search_path[256];

      amxc_var_init(&amxb_result);

      // Construct a search path to delete the matching DDNS client entry.
      // E.g., "DynamicDNS.Client.[Domain == 'hostname.com']."
      snprintf(search_path, sizeof(search_path), "DynamicDNS.Client.[Domain == '%s'].", fullyQualifiedDomainName);
      cmsLog_debug("Attempting amxb_del for %s", search_path);

      amxb_ret = amxb_del(g_bus_ctx, search_path, 0, NULL, &amxb_result, TIMEOUT);

      if (amxb_ret != AMXB_STATUS_OK) {
         cmsLog_error("amxb_del(\"%s\") failed, ret=%d", search_path, amxb_ret);
         ret = CMSRET_INTERNAL_ERROR;
         amxc_var_clean(&amxb_result);
         DAL_AMXBRIDGE_FALLBACK();
      } else {
         cmsLog_debug("amxb_del for DDNS succeeded!");
      }

      amxc_var_clean(&amxb_result);
   }
   DAL_AMXBRIDGE_WITHOUTAMXB()
   {
      cmsLog_error("AMX exception in dalDDns_deleteEntry! Falling back to CMS...");
#endif
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   DDnsCfgObject *ddnsCfg = NULL;
   UBOOL8 found = FALSE;

   /* deleting a dynamic dns entry */
   cmsLog_debug("Deleting a dynamic DNS entry with %s", fullyQualifiedDomainName);

   while (!found &&
          (ret = cmsObj_getNext(MDMOID_D_DNS_CFG, &iidStack, (void **) &ddnsCfg)) == CMSRET_SUCCESS)
   {
      found = (0 == cmsUtl_strcmp(fullyQualifiedDomainName, ddnsCfg->fullyQualifiedDomainName)); 
      cmsObj_free((void **) &ddnsCfg);
   }

   if(found == FALSE) 
   {
      cmsLog_debug("bad hostname (%s), no dynamic DNS entry found", fullyQualifiedDomainName);
      return CMSRET_INVALID_ARGUMENTS;
   }
   else 
   {
      ret = cmsObj_deleteInstance(MDMOID_D_DNS_CFG, &iidStack);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to delete DDNSCfgObject, ret = %d", ret);
         return ret;
      }
   }
#ifdef BUILD_NEO_BDK
   }
#endif

   return ret;

}

CmsRet dalDDns_getNextEntry(UINT32 *index, DDnsCfgObject **ddnsCfg)
{
   if (!index || !ddnsCfg)
      return CMSRET_INVALID_ARGUMENTS;

   *ddnsCfg = NULL;

#ifdef BUILD_NEO_BDK

   DAL_AMXBRIDGE_WITHAMXB
   {
      if (!bus_connected()) {
         cmsLog_error("AMXB Bus context is NULL. Cannot iterate DDNS entries.");
         DAL_AMXBRIDGE_FALLBACK();
      }

      UINT32 pos = *index;
      int amxb_ret;
      amxc_var_t amxb_result;
      DDnsCfgObject *obj = NULL;

      amxc_var_init(&amxb_result);

      /* depth=1 returns all Client instances with all their parameters */
      amxb_ret = amxb_get(g_bus_ctx, "DynamicDNS.Client.", 1, &amxb_result, TIMEOUT);

      if (amxb_ret != AMXB_STATUS_OK) {
         cmsLog_error("amxb_get(\"DynamicDNS.Client.\") failed, ret=%d", amxb_ret);
         amxc_var_clean(&amxb_result);
         DAL_AMXBRIDGE_FALLBACK();
      }

      /* result: [ { "DynamicDNS.Client.": {}, "DynamicDNS.Client.1.": {p1}, "DynamicDNS.Client.2.": {p2}, ... } ]
       * All instances are keys in a single htable at list index 0.
       * Use pos as the Nth real instance (skip template which has no "Domain" key). */
      const amxc_var_t *obj_map = amxc_var_get_index(&amxb_result, 0, AMXC_VAR_FLAG_DEFAULT);
      if (!obj_map) {
         amxc_var_clean(&amxb_result);
         return CMSRET_NO_MORE_INSTANCES;
      }

      amxc_var_t *params = NULL;
      UINT32 current = 0;
      amxc_htable_for_each(it, amxc_var_constcast(amxc_htable_t, obj_map)) {
         amxc_var_t *val = amxc_htable_it_get_data(it, amxc_var_t, hit);
         /* skip template object - it has no "Domain" parameter */
         if (!amxc_var_get_key(val, "Domain", AMXC_VAR_FLAG_DEFAULT)) continue;
         if (current == pos) {
            params = val;
            break;
         }
         current++;
      }

      if (!params) {
         amxc_var_clean(&amxb_result);
         return CMSRET_NO_MORE_INSTANCES;
      }

      obj = cmsMem_alloc(sizeof(DDnsCfgObject), ALLOC_ZEROIZE);
      if (!obj) {
         amxc_var_clean(&amxb_result);
         return CMSRET_RESOURCE_EXCEEDED;
      }

      /* required so cmsObj_free() can look up the param table for this object */
      obj->_oid = MDMOID_D_DNS_CFG;

      const amxc_var_t *var;

      var = amxc_var_get_key(params, "Enable", AMXC_VAR_FLAG_DEFAULT);
      if (var) obj->enable = (UBOOL8)amxc_var_constcast(bool, var);

      var = amxc_var_get_key(params, "Domain", AMXC_VAR_FLAG_DEFAULT);
      if (var) obj->fullyQualifiedDomainName = cmsMem_strdup(amxc_var_constcast(cstring_t, var));

      var = amxc_var_get_key(params, "Username", AMXC_VAR_FLAG_DEFAULT);
      if (var) obj->userName = cmsMem_strdup(amxc_var_constcast(cstring_t, var));

      var = amxc_var_get_key(params, "Password", AMXC_VAR_FLAG_DEFAULT);
      if (var) obj->password = cmsMem_strdup(amxc_var_constcast(cstring_t, var));

      var = amxc_var_get_key(params, "Interface", AMXC_VAR_FLAG_DEFAULT);
      if (var) obj->ifName = cmsMem_strdup(amxc_var_constcast(cstring_t, var));

      var = amxc_var_get_key(params, "Server", AMXC_VAR_FLAG_DEFAULT);
      if (var) obj->providerName = cmsMem_strdup(amxc_var_constcast(cstring_t, var));

      amxc_var_clean(&amxb_result);
      *ddnsCfg = obj;
      *index = pos + 1;
      return CMSRET_SUCCESS;
   }
   DAL_AMXBRIDGE_WITHOUTAMXB()
   {
      cmsLog_error("AMX exception in dalDDns_getNextEntry! Falling back to CMS...");
#endif
      InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
      DDnsCfgObject *tmp = NULL;
      UINT32 i = 0;
      while (cmsObj_getNext(MDMOID_D_DNS_CFG, &iidStack, (void **)&tmp) == CMSRET_SUCCESS) {
         if (i == *index) {
            *ddnsCfg = tmp;
            (*index)++;
            return CMSRET_SUCCESS;
         }
         cmsObj_free((void **)&tmp);
         i++;
      }
      return CMSRET_NO_MORE_INSTANCES;
#ifdef BUILD_NEO_BDK
   }
   abort();
#endif
}

CmsRet dalDDns_getEntry(const char *fullyQualifiedDomainName, DDnsCfgObject **ddnsCfg)
{
   if (!fullyQualifiedDomainName || !ddnsCfg)
      return CMSRET_INVALID_ARGUMENTS;

   *ddnsCfg = NULL;

#ifdef BUILD_NEO_BDK

   DAL_AMXBRIDGE_WITHAMXB
   {
      if (!bus_connected()) {
         cmsLog_error("AMXB Bus context is NULL. Cannot get DDNS entry.");
         DAL_AMXBRIDGE_FALLBACK();
      }

      int amxb_ret;
      amxc_var_t amxb_result;
      char search_path[256];
      DDnsCfgObject *obj = NULL;

      amxc_var_init(&amxb_result);

      snprintf(search_path, sizeof(search_path),
               "DynamicDNS.Client.[Domain == '%s'].", fullyQualifiedDomainName);
      cmsLog_debug("Attempting amxb_get for %s", search_path);

      amxb_ret = amxb_get(g_bus_ctx, search_path, 0, &amxb_result, TIMEOUT);

      if (amxb_ret != AMXB_STATUS_OK) {
         cmsLog_error("amxb_get(\"%s\") failed, ret=%d", search_path, amxb_ret);
         amxc_var_clean(&amxb_result);
         DAL_AMXBRIDGE_FALLBACK();
      }

      /* result: [ { "DynamicDNS.Client.N.": { params } } ] */
      const amxc_var_t *obj_map = amxc_var_get_index(&amxb_result, 0, AMXC_VAR_FLAG_DEFAULT);
      if (!obj_map) {
         amxc_var_clean(&amxb_result);
         return CMSRET_OBJECT_NOT_FOUND;
      }

      /* the key name is the resolved instance path (e.g. "DynamicDNS.Client.1."),
       * unknown at compile time — iterate the first htable entry to get params */
      amxc_var_t *params = NULL;
      amxc_htable_for_each(it, amxc_var_constcast(amxc_htable_t, obj_map)) {
         params = amxc_htable_it_get_data(it, amxc_var_t, hit);
         break;
      }

      if (!params) {
         amxc_var_clean(&amxb_result);
         return CMSRET_OBJECT_NOT_FOUND;
      }

      obj = cmsMem_alloc(sizeof(DDnsCfgObject), ALLOC_ZEROIZE);
      if (!obj) {
         amxc_var_clean(&amxb_result);
         return CMSRET_RESOURCE_EXCEEDED;
      }

      /* required so cmsObj_free() can look up the param table for this object */
      obj->_oid = MDMOID_D_DNS_CFG;

      const amxc_var_t *var;

      var = amxc_var_get_key(params, "Enable", AMXC_VAR_FLAG_DEFAULT);
      if (var) obj->enable = (UBOOL8)amxc_var_constcast(bool, var);

      var = amxc_var_get_key(params, "Domain", AMXC_VAR_FLAG_DEFAULT);
      if (var) obj->fullyQualifiedDomainName = cmsMem_strdup(amxc_var_constcast(cstring_t, var));

      var = amxc_var_get_key(params, "Username", AMXC_VAR_FLAG_DEFAULT);
      if (var) obj->userName = cmsMem_strdup(amxc_var_constcast(cstring_t, var));

      var = amxc_var_get_key(params, "Password", AMXC_VAR_FLAG_DEFAULT);
      if (var) obj->password = cmsMem_strdup(amxc_var_constcast(cstring_t, var));

      var = amxc_var_get_key(params, "Interface", AMXC_VAR_FLAG_DEFAULT);
      if (var) obj->ifName = cmsMem_strdup(amxc_var_constcast(cstring_t, var));

      var = amxc_var_get_key(params, "Server", AMXC_VAR_FLAG_DEFAULT);
      if (var) obj->providerName = cmsMem_strdup(amxc_var_constcast(cstring_t, var));

      amxc_var_clean(&amxb_result);
      *ddnsCfg = obj;
      cmsLog_debug("amxb_get for DDNS entry '%s' succeeded", fullyQualifiedDomainName);
      return CMSRET_SUCCESS;
   }
   DAL_AMXBRIDGE_WITHOUTAMXB()
   {
      cmsLog_error("AMX exception in dalDDns_getEntry! Falling back to CMS...");
#endif
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   DDnsCfgObject *tmp = NULL;
   CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

   while (cmsObj_getNext(MDMOID_D_DNS_CFG, &iidStack, (void **)&tmp) == CMSRET_SUCCESS) {
      if (cmsUtl_strcmp(fullyQualifiedDomainName, tmp->fullyQualifiedDomainName) == 0) {
         *ddnsCfg = tmp;
         return CMSRET_SUCCESS;
      }
      cmsObj_free((void **)&tmp);
   }

   cmsLog_debug("DDNS entry '%s' not found", fullyQualifiedDomainName);
   return ret;
#ifdef BUILD_NEO_BDK
   }
   abort();
#endif
}
