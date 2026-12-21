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
#include "beep_common.h"
#include "beep_pkg.h"
#endif
#include "beep_core.h"
#include "beepkg.h"
#include "notify.h"

/*Command code. make sure to sync with target.js in bbc client*/
typedef enum _BeepCmd
{
   BEEP_CMD_MIN = 0,
   BEEP_CMD_EULIST = BEEP_CMD_MIN,
   BEEP_CMD_EUSTRT,
   BEEP_CMD_EUSTOP, 
   BEEP_CMD_DULIST,
   BEEP_CMD_DURMV,
   BEEP_CMD_DUINST,  /*5*/
   BEEP_CMD_DUAVL,
   BEEP_CMD_EELIST,
   BEEP_CMD_EEAVL,
   BEEP_CMD_EEENBL,
   BEEP_CMD_EEINST,  /*10*/
   BEEP_CMD_EEUPG,
   BEEP_CMD_EERMV,
   BEEP_CMD_EESPT,
   BEEP_CMD_INIT,
   BEEP_CMD_UNINIT,
   /*Add new if any*/
   BEEP_CMD_MAX = BEEP_CMD_UNINIT,  /*Change this after new command added*/
   BEEP_CMD_NBR
}BeepCmd;

static guchar cmd_prmFlag[BEEP_CMD_NBR] = {
   [BEEP_CMD_EULIST] = 1,
   [BEEP_CMD_EUSTRT]  = 1,
   [BEEP_CMD_EUSTOP] = 1,
   [BEEP_CMD_DULIST] = 1,
   [BEEP_CMD_DURMV] = 1,
   [BEEP_CMD_DUINST] = 1,
   [BEEP_CMD_DUAVL]  = 1,
   [BEEP_CMD_EEAVL]    = 1,
   [BEEP_CMD_EEENBL]  =  1,
   [BEEP_CMD_EEINST]   = 1,
   [BEEP_CMD_EEUPG]   = 1,
   [BEEP_CMD_EERMV]  = 1,
};

typedef char *(*BeepHandler)(int cmd,  \
         const char *payload,   \
         int *res);

extern int get_eeIdxByName(char *name);

static char * handle_eu_operation(int cmd, const char *payload, int *res);
static char * handle_eu_list(int cmd __attribute__((unused)), const char *payload, int *res);
static char * handle_du_list(int cmd __attribute__((unused)), const char *payload, int *res __attribute__((unused)));
static char * handle_du_avllist(int cmd __attribute__((unused)), const char *payload, int *res);
static char * handle_du_remove(int cmd __attribute__((unused)), const char *payload, int *res);
static char * handle_du_install(int cmd __attribute__((unused)), const char *payload, int *res);
static char * handle_ee_list(int cmd __attribute__((unused)), const char *payload __attribute__((unused)), int *res);
static char * handle_ee_avllist(int cmd __attribute__((unused)), const char *payload, int *res);
static char * handle_ee_enable(int cmd __attribute__((unused)), const char *payload, int *res);
static char * handle_ee_lifecycle(int cmd, const char *payload, int *res);
static char * handle_ee_supported(int cmd, const char *payload, int *res);
static char * handle_beep_init(int cmd __attribute__((unused)), const char *payload __attribute__((unused)), int *res);
static char * handle_beep_uninit(int cmd __attribute__((unused)), const char *payload __attribute__((unused)), int *res __attribute__((unused)));

BeepHandler  beepHandler[BEEP_CMD_NBR] = 
{
   handle_eu_list,
   handle_eu_operation,
   handle_eu_operation,
   handle_du_list,
   handle_du_remove,
   handle_du_install,
   handle_du_avllist,
   handle_ee_list,
   handle_ee_avllist,
   handle_ee_enable,
   handle_ee_lifecycle,
   handle_ee_lifecycle,
   handle_ee_lifecycle,
   handle_ee_supported,
   handle_beep_init,
   handle_beep_uninit
};

#define REPO_PKG_INFO_MAGIC		"BRCMBEEP"

#ifdef RUN_SIMULATION
/*In simulation, below features are supported
* EE lifecycle management: 
*  BEE install, uninstall, update;
*  HOST EE enable, disable
* DU lifecycle management (only in BEE):
*  samba service and cwmp install, uninstall. 
*  EU start, stop (only in BE)
*/
static gboolean smb_installed = TRUE;
static gboolean cwmp_installed = TRUE;

static DU *du_samba = NULL;
static DU *du_cwmp = NULL;
static EU *eu_samba = NULL;
static EU *eu_cwmp = NULL;
static char ee_ver[BUFLEN_32] = {0};

static gboolean beeInstalled = FALSE;
static gboolean beeUpdated = FALSE;
static gboolean hostEEInstalled = TRUE;
static gboolean hostEEEnabled = TRUE;
#endif

static int beep_NotifyHandle = ID_INVALID;
static void *reqCxt = NULL;
static char *beep_lifeCycle[3] = {"install", "update", "uninstall"};

/*Notify BBC client to trigger refresh*/
static void event_handler (Event evt, Object obj,
         void *data __attribute__((unused)), 
         unsigned int ret)
{
   char *info = NULL;
   if((evt > EVTMAX) || (obj > OBJMAX))
   {
      notifDisable();
      return;
   }
   
   if(ID_INVALID != beep_NotifyHandle)
   {
      json_object *jsonObj = json_object_new_object(), *tmp;
      if(jsonObj)
      {
         tmp = json_object_new_string(objName[obj]);
         if(tmp)
            json_object_object_add(jsonObj, "object", tmp);
            
         tmp = json_object_new_string(eventName[evt]);
         if(tmp)
            json_object_object_add(jsonObj, "event", tmp);
            
         tmp = json_object_new_string((ret == 0)? "OK" : "time out");
         if(tmp)
            json_object_object_add(jsonObj, "result", tmp);
            
         info = g_strdup(json_object_to_json_string(jsonObj));
         json_object_put(jsonObj);
      }
      
      if(info)
      {
         if(0 != notify_set(beep_NotifyHandle, (unsigned char *)info, strlen(info),PAYLOAD_TEXT))
            bbcLog_debug("  E: Failed to send notificatioin to BBC client\n");
      }
   }
   else
      bbcLog_verbose(" No notifier registered\n");

   notifDisable();
}

static void init_dueulist(void)
{
#ifdef RUN_SIMULATION
   du_samba = g_malloc0(sizeof(DU));
   if(du_samba)
   {
      snprintf(du_samba->name, BUFLEN_32 -1, "sambaservice");
      snprintf(du_samba->duid, BUFLEN_64 -1, "BEE-1.0-sambaservice-1");    /*TODO: convert back '-' to ':'*/
      snprintf(du_samba->uuid, BUFLEN_64 -1, "3083eb1f-563e-339c-9828-ed87bee403bd");
      snprintf(du_samba->status, BUFLEN_32 -1, "Installed");
      snprintf(du_samba->version, BUFLEN_32 -1, "1.0");
      snprintf(du_samba->vendor, BUFLEN_32 -1, "Broadcom Ltd.");
      du_samba->description = g_strdup("Providing Samba service via BEEP package");
   }
   
   du_cwmp = g_malloc0(sizeof(DU));
   if(du_cwmp)
   {      
      snprintf(du_cwmp->name, BUFLEN_32 -1, "cwmp");
      snprintf(du_cwmp->duid, BUFLEN_64 -1, "BEE-1.0-cwmp-2");
      snprintf(du_cwmp->uuid, BUFLEN_64 -1, "192254de-5230-3a54-9d1b-620d849c8685");
      snprintf(du_cwmp->status, BUFLEN_32 -1, "Installed");
      snprintf(du_cwmp->version, BUFLEN_32 -1, "1.0");
      snprintf(du_cwmp->vendor, BUFLEN_32 -1, "Broadcom Ltd.");
      du_cwmp->description = g_strdup("Common Wan Management Protocol provides TR69 services");
   }

   eu_samba = g_malloc0(sizeof(EU));
   if(eu_samba)
   {
      snprintf(eu_samba->name, BUFLEN_32 -1, "sambaservice");
      snprintf(eu_samba->euid, BUFLEN_64 -1, "BEE::sambaservice::1");
      snprintf(eu_samba->status, BUFLEN_32 -1, "Active");
      snprintf(eu_samba->version, BUFLEN_32 -1, "1.0");
      snprintf(eu_samba->service_name, BUFLEN_64 -1, "com.broadcom.samba");
      eu_samba->description = g_strdup("Samba service");
      eu_samba->object_path = g_strdup("/com/broadcom/samba");
   }

   eu_cwmp = g_malloc0(sizeof(EU));
   if(eu_cwmp)
   {      
      snprintf(eu_cwmp->name, BUFLEN_32 -1, "cwmpctl");
      snprintf(eu_cwmp->euid, BUFLEN_64 -1, "BEE::cwmpctl::2");
      snprintf(eu_cwmp->status, BUFLEN_32 -1, "Idle");
      snprintf(eu_cwmp->version, BUFLEN_32 -1, "1.0");
      snprintf(eu_cwmp->service_name, BUFLEN_64 -1, "com.broadcom.cwmpctl");
      eu_cwmp->description = g_strdup("Common WAN Management Protocol (CWMP) Client");
   }

   snprintf(ee_ver, BUFLEN_32 -1, "1.0");
#endif
}

/*Get list of EUs installed in EE specified by eeIdx
*  In simulation, we only return sambaservice, cwmp in BEE
*/
static GPtrArray * get_eu_list(unsigned int eeIdx, char *euName)
{
#ifdef RUN_SIMULATION
   EU *eu;
   GPtrArray * eu_array = g_ptr_array_new_full(1, euInfoDestroy);
   if(!eu_array)
      return NULL;

   if(EE_BEE == eeIdx)
   {
      if(smb_installed && (NULL != eu_samba))
      {
         if(eu = g_malloc0(sizeof(EU)))
         {
            memcpy(eu, eu_samba, sizeof(EU));
            eu->description = g_strdup(eu_samba->description);
            eu->object_path = g_strdup(eu_samba->object_path);
            g_ptr_array_add(eu_array, (gpointer)eu);
         }
      }
      
      if(cwmp_installed && (NULL != eu_cwmp))
      {
         if(eu = g_malloc0(sizeof(EU)))
         {      
            memcpy(eu, eu_cwmp, sizeof(EU));
            eu->description = g_strdup(eu_cwmp->description);
            eu->object_path = g_strdup(eu_cwmp->object_path);
            g_ptr_array_add(eu_array, (gpointer)eu);
         }
      }
   }
   return eu_array;
#else
   return (GPtrArray *)euInfoGet(eeIdx, euName);  
#endif
}

static GPtrArray * get_du_list(unsigned int eeIdx, char * name)
{
#ifdef RUN_SIMULATION
   DU *du;
   GPtrArray * du_array = g_ptr_array_new_full(1, duInfoDestroy);
   if(!du_array)
      return NULL;
   if(EE_BEE == eeIdx)
   {
      if(smb_installed && (NULL != du_samba))
      {
         du = g_malloc0(sizeof(DU));
         if(du)
         {
               memcpy(du, du_samba, sizeof(DU));
               du->description = g_strdup(du_samba->description);
               du->file = g_strdup(du_samba->file);
            g_ptr_array_add(du_array, (gpointer)du);
         }
      }
      
      if(cwmp_installed && (NULL != du_cwmp))
      {      
         du = g_malloc0(sizeof(DU));
         if(du)
         {      
               memcpy(du, du_cwmp, sizeof(DU));
               du->description = g_strdup(du_cwmp->description);
               du->file = g_strdup(du_cwmp->file);
            g_ptr_array_add(du_array, (gpointer)du);
         }
      }
   }
   
   return du_array;
#else
   return (GPtrArray *)duInfoGet(eeIdx, name);
#endif
}

static unsigned int operate_eu(int cmd, unsigned int eeIdx, EU *pEU)
{
   unsigned int ret = RESULT_OK;
   Event evt = (BEEP_CMD_EUSTRT == cmd)? START : STOP;
#ifdef RUN_SIMULATION
   if(EE_BEE == eeIdx)
   {
      if(g_strcmp0(pEU->name, "sambaservice") == 0)
      {
         snprintf(eu_samba->status, BUFLEN_32 -1, (BEEP_CMD_EUSTRT == cmd)? "Active" : "Idle");
      }
      else if(g_strcmp0(pEU->name, "cwmpctl") == 0)
      {
         snprintf(eu_cwmp->status, BUFLEN_32 -1, (BEEP_CMD_EUSTRT == cmd)? "Active" : "Idle");
      }
   }
#else
   ret = euStateChange(eeIdx, pEU->euid, pEU->name, pEU->version, evt);
#endif
   notifEnable(OBJEU, evt, (void *)pEU, sizeof(EU), event_handler);
   return ret;
}

static unsigned int enable_ee(EE *pE, int action)
{
   unsigned int ret = RESULT_OK;
#ifdef RUN_SIMULATION   
   if(g_strcmp0(pE->name, eeName[EE_HOSTEE]) == 0)
   {
      if(START == action)
         hostEEEnabled = TRUE;
      else
         hostEEEnabled = FALSE; 
   }
#else
   ret = eeEnable(pE, action);
#endif
   notifEnable(OBJEE, action, (void *)pE, sizeof(EE), event_handler);
   return ret;
}

static unsigned int operate_ee(EE *pE, const char *userName, const char *password, int action)
{
   unsigned int ret = RESULT_OK;
#ifdef RUN_SIMULATION   
   if(g_strcmp0(pE->name, "BEE") == 0)
   {
      if(INSTALL == action)
      beeInstalled = TRUE;
      else if(UNINSTALL== action)
      {
         beeInstalled = FALSE;
         beeUpdated = FALSE;
      }
      else if(beeInstalled)
         beeUpdated = TRUE;

      bbcLog_verbose("BEE has been %sed\n", beep_lifeCycle[action]);
   }
#else
   ret = eeStateChange(pE, userName, password, action);
#endif   
   notifEnable(OBJEE, action, (void *)pE, sizeof(EE), event_handler);
   return ret;
}

static unsigned int remove_du(unsigned int eeIdx, DU *pDU)
{ 
   unsigned int ret;
#ifdef RUN_SIMULATION
   if(EE_BEE == eeIdx)
   {
      if(g_strcmp0(pDU->name, "sambaservice") == 0)
      {
         smb_installed = FALSE;
      }
      else if((pDU->name, "cwmp") == 0)
      {
         cwmp_installed = FALSE;
      }
   }
   ret =  RESULT_OK;
#else
   ret = duUninstall(eeIdx, pDU->uuid, pDU->version);
#endif
   notifEnable(OBJDU, UNINSTALL, (void *)pDU, sizeof(DU), event_handler);
   return ret;
}

/*Get installed EEs*/
static GPtrArray * get_ee_list(void)
{
#ifdef RUN_SIMULATION
   EE *ee;
   GPtrArray * ee_array = g_ptr_array_new_full(1, eeInfoDestroy);
   if(!ee_array)
      return NULL;

   ee = g_malloc0(sizeof(EE));
   snprintf(ee->name, BUFLEN_32 -1, "BEEP_HOSTEE");
   snprintf(ee->status, BUFLEN_32 -1, hostEEEnabled? "Up" : "Disabled");
   snprintf(ee->version, BUFLEN_32 -1, "4.0");
   snprintf(ee->vendor, BUFLEN_32 -1, "Broadcom Ltd");
   ee->description= g_strdup("BEEP Host execution environment");
   ee->path = g_strdup("InternetGatewayDevice.SoftwareModules.ExecEnv.1");
   ee->capbility = eeCapability[EE_HOSTEE];
   g_ptr_array_add(ee_array, (gpointer)ee);   

   if(beeInstalled)
   {
      ee = g_malloc0(sizeof(EE));
      snprintf(ee->name, BUFLEN_32 -1, "BEE");
      snprintf(ee->status, BUFLEN_32 -1, "Disabled");  
      snprintf(ee->version, BUFLEN_32 -1, beeUpdated? "4.0" : "2.0");
      snprintf(ee->vendor, BUFLEN_32 -1, "Broadcom Ltd.");
      ee->description= g_strdup("Broadcom Execution Environment");
      ee->path = g_strdup("InternetGatewayDevice.SoftwareModules.ExecEnv.2");
      ee->capbility = eeCapability[EE_BEE];
      g_ptr_array_add(ee_array, (gpointer)ee);   
   }
   return ee_array;
#else
   return (GPtrArray *)eeInfoGet(NULL);
#endif
}


/*Check EE status: installed or not; if installed, check if active or not
*  return: error message; if not null, DU or EU operation is prohibited
*/
static char *check_ee_state(unsigned int eeIdx)
{
#ifndef RUN_SIMULATION
   unsigned int status;
   char errMsg[BUFLEN_256];
   if((RESULT_OK == isEEInstalled(eeIdx, &status)) &&(DU_INSTALLED != status))
   {
      snprintf(errMsg, BUFLEN_256 -1,  "%s %s", eeName[eeIdx], ERRMSG_EE_UNINSTALLED);
      return g_strdup(errMsg);
   }
   if((RESULT_OK == isEEActive(eeIdx, &status)) &&(EE_ACTIVE != status))
   {
      snprintf(errMsg, BUFLEN_256 -1,  "%s %s", eeName[eeIdx], ERRMSG_EE_INACTIVE);
      return g_strdup(errMsg);
   }
#endif
   return NULL;
}

static void update_du_status(GPtrArray * avl_dus, GPtrArray * instd_dus)
{
   unsigned int i, j;
   if(!avl_dus ||!instd_dus)
      return;

   for(i=0; i<avl_dus->len; i++)
   {
      DU *avl_du = g_ptr_array_index(avl_dus, i);
      for(j=0; j<instd_dus->len; j++)
      {
         /*This works for EE due to same field name and size of 
       *structure DU and EE
       */
         DU *instd_du = g_ptr_array_index(instd_dus, j);
         /*Using name and version as keys. BEEP has no special naming scheme for DU
      * there is possibility that name confliction happens
     */
         if(g_strcmp0(instd_du->name, avl_du->name) == 0)
         {
            if(util_vercmp(instd_du->version, avl_du->version) < 0)
               snprintf(avl_du->status, BUFLEN_32 -1, "update");
            else
               snprintf(avl_du->status, BUFLEN_32 -1, "installed");

            if(PKGTYPE_EE == avl_du->pkgType)
               avl_du->path = g_strdup(instd_du->path);
            break;
         }
      }
   }
}

/*There is a tool named "reposcan" to scan the repository and generate a file named Packages
*  this function reads this file and generates a list of available packages
*/
static GPtrArray * get_avldu_list(const char *server, char *name, char *pw, int mode)
{
   DU *du = NULL;
   FILE *fp;
   char * line = NULL;
   size_t len = 0;
   ssize_t read;
   char repoPkgInfoFile[BUFLEN_128] = {0};
   char eeName[BUFLEN_32] = {0};
   
   GPtrArray * du_array = g_ptr_array_new_full(1, duInfoDestroy);
   if(!du_array)
      return NULL;

   #ifdef RUN_SIMULATION
   sprintf(repoPkgInfoFile, "%sPackages", BBCD_WORK_DIR);
   #else
   {
      char file[BUFLEN_1024] = {0};
      char bbcdWorkDir[BUFLEN_128];
      const char *dataDirName;

      snprintf(file, BUFLEN_1024 - 1, "%s/%s", server, "Packages");
      bbcLog_verbose("  Package file URL=%s\n", file);

      beepParam_getPersistentDirName(&dataDirName);
      sprintf(bbcdWorkDir, "%s%s/", dataDirName, BBCD_DIR);
      sprintf(repoPkgInfoFile, "%s%s/Packages", dataDirName, BBCD_DIR);

      //downlod the file from server
      if(mode == 1)
      {
         if(beepPkg_startDownload(file,
                                  name,
                                  pw,
                                  bbcdWorkDir) != SPDRET_SUCCESS)
         {
            bbcLog_error("  E: Failed to download package info file\n");
            return du_array;
         }
      }
   }   
   #endif
   
   fp = fopen(repoPkgInfoFile, "r");
   if(!fp)
   {
      bbcLog_error("  E: No package info file found\n");
      return du_array;
   }
   
   read = getline(&line, &len, fp);
   if (!line) 
      goto exit;

   if(strncmp(line, REPO_PKG_INFO_MAGIC, strlen(REPO_PKG_INFO_MAGIC)) != 0)
   {
      bbcLog_error("  E: Invalid package info file\n");
      goto exit;
   }   
   while((read = getline(&line, &len, fp)) != -1)
   {   
      if((line[0] == 0x0A) ||(line[0] == 0x0D))
      {   
         if(du)
         {      
            if(du->name[0] != '\0')
               g_ptr_array_add(du_array, (gpointer)du);
            else
               g_free(du);
               
             du = NULL;
         }

         if(!du)
         {
            du = g_malloc0(sizeof(DU));
         }
      }  
      else
      {      
         line[strlen(line)-1] = '\0';
         char **entry = g_strsplit(line, ":", -1);
         char *val = entry[1];
         val = g_strchug(val);
         char *key = entry[0];

         if(du){
            if(g_strcmp0(key, "eeName") == 0)
            {
               strncpy(eeName, val, BUFLEN_32 -1);
               strncpy(du->eeName, val, BUFLEN_32 -1);
            }
            else if(g_strcmp0(key, "pkgName") == 0)
               strncpy(du->name, val, BUFLEN_32 -1);
            else if(g_strcmp0(key, "version") == 0)
               strncpy(du->version, val, BUFLEN_32 -1); 
            else if(g_strcmp0(key, "vendor") == 0)
               strncpy(du->vendor, val,BUFLEN_32 -1);            
            else if(g_strcmp0(key, "description") == 0)
               strncpy(du->description, val, BUFLEN_256 -1);
            else if(g_strcmp0(key, "file") == 0)
               du->file = g_strdup(val);        
            else if((g_strcmp0(key, "EEPkg") == 0) && (g_strcmp0(val, "yes") == 0))
            {
               du->pkgType = PKGTYPE_EE;
            }
         }
         g_strfreev(entry);
      }

   }   

   if(du)
   {      
      if(du->name[0] != '\0')
         g_ptr_array_add(du_array, (gpointer)du);
      else
         g_free(du);

      du = NULL;
   }

exit:
   if(line) 
      free(line);

   fclose(fp);

   return du_array;
}

static char * handle_eu_operation(int cmd, const char *payload, int *res)
{
   json_object* jsonObj = NULL;
   json_object * idObj = NULL;
   json_object * nameObj = NULL;
   json_object * verObj = NULL;
   json_object *eeObj = NULL;

   EU eu, *pEU = &eu;
   unsigned int eeIdx = EE_BEE;

   jsonObj = json_tokener_parse(payload);
   if(NULL == jsonObj)
   {
      bbcLog_error("  E: Invalid content of JSON command\n");
      *res = RESULT_EPKT;
      return NULL;
   }

   memset(pEU, 0, sizeof(EU));

   if(!json_object_object_get_ex(jsonObj, "id", &idObj)
      || !json_object_object_get_ex(jsonObj, "name", &nameObj)
      || !json_object_object_get_ex(jsonObj, "version", &verObj)
      || !json_object_object_get_ex(jsonObj, "beepEE", &eeObj))
   {
      *res = RESULT_EPKT;
      json_object_put(jsonObj);
      bbcLog_error("  E: Missing parameter(s). EUID, name, version and EE should be carried as parameters\n");
      return NULL;
   }

   eeIdx = json_object_get_int(eeObj);
   if(eeIdx > EE_MAX)
   {
      *res = RESULT_EPKT;
      json_object_put(jsonObj);
      return g_strdup("Invalid EE index\n");
   }

   char *errMsg = check_ee_state(eeIdx);
   if(errMsg)
   {
      *res = RESULT_EINTERNAL;
      json_object_put(jsonObj);
      return errMsg;
   }    

   strncpy(pEU->euid, json_object_get_string(idObj), BUFLEN_64 - 1);
   strncpy(pEU->name, json_object_get_string(nameObj), BUFLEN_32 -1);
   strncpy(pEU->version, json_object_get_string(verObj), BUFLEN_32 -1);
   pEU->eeIdx = eeIdx;

   bbcLog_debug(" EU opereration: id=%s, name=%s, ver=%s on %s\n", pEU->euid, pEU->name, pEU->version, eeName[eeIdx]);
   
   json_object_put(jsonObj);
   *res = operate_eu(cmd, eeIdx, pEU);
   
   return NULL;
   }

static char * handle_eu_list(int cmd __attribute__((unused)), 
      const char *payload,
      int *res)
   {
   char *pStr, *json = NULL;
   json_object* jsonObj = NULL;
   json_object *eeObj;
   GPtrArray * eu_array;
   unsigned int eeIdx;
   guint i;
   
   jsonObj = json_tokener_parse(payload);
   if(!jsonObj)
   {
      *res = RESULT_EPKT;
      bbcLog_error("  E: Failed to parse payload: %s\n", payload);
      return NULL;
   }

   if(!json_object_object_get_ex(jsonObj, "beepEE", &eeObj))
   {
      *res = RESULT_EPKT;
      json_object_put(jsonObj);
      return g_strdup("Not specified EE\n");
   }

   eeIdx = json_object_get_int(eeObj);
   if(eeIdx > EE_MAX)
   {
      *res = RESULT_EPKT;
      json_object_put(jsonObj);
      return g_strdup("Invalid EE index\n");
   }

   bbcLog_verbose(" Get EU list on %s\n", eeName[eeIdx]);   
   
   eu_array = get_eu_list(eeIdx, NULL);
   if(eu_array)
   {
      json = g_strdup("{\"BeepEUs\":[");
      for(i=0; i<eu_array->len; i++)
      {
         EU *eu = g_ptr_array_index(eu_array, i);
         pStr = g_strconcat(json, "{\"name\":\"", eu->name, "\"",
                                  ", \"euid\":\"", eu->euid, "\"",
                                  ", \"status\":\"", eu->status, "\"",
                                  ", \"version\":\"", eu->version, "\"",
                                  ", \"desc\":\"", eu->description, "\"", NULL);
         g_free(json);
         json = pStr;

         if('\0' != eu->service_name[0])
         {
            pStr = g_strconcat(json, ", \"service\":\"", eu->service_name, "\"", NULL);
            g_free(json);
            json = pStr;
         }

         pStr = g_strconcat(json, ", \"path\":\"", eu->object_path, "\"","},", NULL);
         g_free(json);
         json = pStr;
      }
      if(eu_array->len > 0)
         json[strlen(json)-1] = '\0';  /*remove the last ','*/
         
      pStr = g_strconcat(json, "]}", NULL);
      g_free(json);
      json = pStr;

      g_ptr_array_free(eu_array, TRUE);      
   }
   else
      *res = RESULT_EINTERNAL;
      
   json_object_put(jsonObj);
   bbcLog_verbose("JSON string of EU list: %s\n", json);
   
   return json;
}

static char * handle_du_list(int cmd __attribute__((unused)), 
      const char *payload,
      int *res __attribute__((unused)))
{
   char *pStr, *json = NULL;
   json_object* jsonObj = NULL;
   json_object *eeObj;
   GPtrArray * du_array;
   guint i;
   unsigned int eeIdx;

   jsonObj = json_tokener_parse(payload);
   if(!jsonObj)
   {
      *res = RESULT_EPKT;
      bbcLog_error("Failed to parse payload: %s\n", payload);
      return NULL;
   } 

   if(!json_object_object_get_ex(jsonObj, "beepEE", &eeObj))
   {
      *res = RESULT_EPKT;
      json_object_put(jsonObj);
      return g_strdup("Not specified EE\n");
   }

   eeIdx = json_object_get_int(eeObj);
   if(eeIdx > EE_MAX)
   {
      *res = RESULT_EPKT;
      json_object_put(jsonObj);
      return g_strdup("Invalid EE index\n");
   }

   bbcLog_debug("Get DU list installed on %s\n", eeName[eeIdx]);
   
   du_array = get_du_list(eeIdx, NULL);
   if(du_array &&(du_array->len > 0))
   {
      json = g_strdup("{\"BeepDUs\":[");
      
      for(i=0; i<du_array->len; i++)
      {
         DU *du = g_ptr_array_index(du_array, i);
         pStr = g_strconcat(json, "{\"name\":\"", du->name, "\"",
                            ", \"uuid\":\"", du->uuid, "\"",
                            ", \"duid\":\"", du->duid, "\"",
                            ", \"status\":\"", du->status, "\"",
                            ", \"version\":\"", du->version, "\"",
                            ", \"desc\":\"", du->description, "\"",
                            ", \"vendor\":\"", du->vendor, "\"",
                            "},", NULL);  
         g_free(json);
         json = pStr;
      }
      json[strlen(json)-1] = '\0'; /*remove the last ','*/
      pStr = g_strconcat(json, "]}", NULL);
      g_free(json);
      json = pStr;
   }
   else
      json = g_strdup("{\"BeepDUs\":[]}");

   if(du_array)
      g_ptr_array_free(du_array, TRUE); 
      
   bbcLog_verbose("JSON string of DU list: %s\n", json);
   json_object_put(jsonObj);
   
   return json;
}

/*Get DU list in BEEP package repository
*  payload(INPUT): parameter as JSON string which carries server IP, user
*     name and password of user account
*  res(OUTPUT): result code
*  return: JSON string of DU list
*/
static char * handle_du_avllist(int cmd __attribute__((unused)), const char *payload, int *res)
{
   char *json = NULL;
   guint i;
   json_object* jsonObj = NULL;
   json_object * serverURL = NULL;
   json_object * modeObj = NULL;
   json_object * eeObj = NULL;
   json_object * nameObj = NULL;
   json_object * pwObj = NULL;
   json_object * dulObj, *jsonArray;
   char fileUrl[BUFLEN_1024];
   char name[BUFLEN_64] = {0};
   char passwd[BUFLEN_64] = {0};
   int mode = 0;
   unsigned int eeIdx;  /*1: force mode*/
   GPtrArray * instd_du_array = NULL;
   GPtrArray * du_array = NULL;

   jsonObj = json_tokener_parse(payload);
   if(!jsonObj)
   {
      *res = RESULT_EPKT;
      bbcLog_error("  Invalid packet: %s\n", payload);
      return NULL;
   }
   
   if(!json_object_object_get_ex(jsonObj, "server", &serverURL)
      || !json_object_object_get_ex(jsonObj, "mode", &modeObj)
      ||!json_object_object_get_ex(jsonObj, "beepEE", &eeObj))
   {
      *res = RESULT_EPKT;
      json_object_put(jsonObj);
      return NULL;
   }

   strncpy(fileUrl, json_object_get_string(serverURL), BUFLEN_1024 - 1);
   mode = json_object_get_int(modeObj);
   eeIdx = json_object_get_int(eeObj);
   if(eeIdx > EE_MAX)
   {
      *res = RESULT_EPKT;
      json_object_put(jsonObj);
      return g_strdup("Invalid EE index\n");
   }

   if(json_object_object_get_ex(jsonObj, "name", &nameObj))
   {
      const char * n = json_object_get_string(nameObj);
      strncpy(name, n, BUFLEN_64 - 1);
   }

   if(json_object_object_get_ex(jsonObj, "passwd", &pwObj))
   {
      const char * pw = json_object_get_string(pwObj);
      strncpy(passwd, pw, BUFLEN_64 - 1);
   }

   bbcLog_verbose("Get list available packages for %s on server=%s. name=%s. passwd=%s. mode=%d\n", eeName[eeIdx], fileUrl, name, passwd, mode);
   
   instd_du_array = get_du_list(eeIdx, NULL);
   du_array = get_avldu_list(fileUrl, name, passwd, mode);
   update_du_status(du_array, instd_du_array);

   if((dulObj = json_object_new_object()))
   {
      if((jsonArray = json_object_new_array()))
      {
         if(du_array &&(du_array->len > 0))
         {
            for(i=0; i<du_array->len; i++)
            {
               DU *du = g_ptr_array_index(du_array, i);
               json_object *duEntry;

               if(PKGTYPE_EE == du->pkgType)
                  continue;
               if(g_strcmp0(eeName[eeIdx], du->eeName) != 0)
                  continue;

               duEntry = json_object_new_object();
               if(duEntry)
               {
                  json_object *tmp;
                  int state = 0;
                  
                  if((tmp = json_object_new_string(du->name)))
                     json_object_object_add(duEntry, "name", tmp);
                     
                  if((tmp = json_object_new_string(du->version)))
                     json_object_object_add(duEntry, "version", tmp);
                     
                  /*0: uninstalled. next to install this DU
            * 1: already uninstalled. install button is greyed out
            * 2: installed. higher version of DU available. "update" this DU
            */
                  if(du->status[0] != '\0')
                     state = (g_strcmp0(du->status, "installed") == 0)?  1: 2;             
                  if((tmp = json_object_new_int(state)))
                     json_object_object_add(duEntry, "state", tmp);
                     
                  if((tmp = json_object_new_string(du->description)))
                     json_object_object_add(duEntry, "desc", tmp);

                  if((du->file) && (tmp = json_object_new_string(du->file)))
                        json_object_object_add(duEntry, "file", tmp);    

                  if((tmp = json_object_new_string(du->vendor)))
                        json_object_object_add(duEntry, "vendor", tmp);

                  json_object_array_add(jsonArray, duEntry);
               }
            }
         }

         json_object_object_add(dulObj, "BeepAvlDUs", jsonArray);
      }
      json = g_strdup(json_object_to_json_string(dulObj));
      json_object_put(dulObj);
   }

   if(du_array)
      g_ptr_array_free (du_array, TRUE);
   if(instd_du_array)
      g_ptr_array_free(instd_du_array, TRUE); 

   json_object_put(jsonObj);   
   bbcLog_verbose("JSON string of available DUs list: %s\n", json);
   
   return json;   
}

static char * handle_du_remove(int cmd __attribute__((unused)), const char *payload, int *res)
{
   json_object* jsonObj = NULL;
   json_object * uuidObj = NULL;
   json_object * duidObj = NULL;
   json_object * verObj = NULL;
   json_object * nameObj = NULL;
   json_object *eeObj = NULL;
   DU du ;

   char *errMsg;
   unsigned int eeIdx = EE_BEE;

   memset(&du, 0, sizeof(DU));

   jsonObj = json_tokener_parse(payload);
   if(NULL == jsonObj)
   {
      bbcLog_error("  E: Invalid content of JSON command: %s\n", payload);
      *res = RESULT_EPKT;
      return NULL;
   }

   if(!json_object_object_get_ex(jsonObj, "duid", &duidObj)
         || !json_object_object_get_ex(jsonObj, "uuid", &uuidObj)
         || !json_object_object_get_ex(jsonObj, "version", &verObj)
         || !json_object_object_get_ex(jsonObj, "beepEE", &eeObj)
         || !json_object_object_get_ex(jsonObj, "name", &nameObj))
   {
      *res = RESULT_EPKT;
      json_object_put(jsonObj);
      bbcLog_error("  E: Missing parameters\n");
      return NULL;
   }
   
   strncpy(du.duid, json_object_get_string(duidObj), BUFLEN_64 -1);
   strncpy(du.uuid, json_object_get_string(uuidObj), BUFLEN_64 -1);
   strncpy(du.version, json_object_get_string(verObj), BUFLEN_32 -1);
   strncpy(du.name, json_object_get_string(nameObj), BUFLEN_32 -1);
   du.eeIdx = eeIdx = json_object_get_int(eeObj);

   if(eeIdx > EE_MAX)
   {
      bbcLog_error("  E: Invalid EE index\n");
      *res = RESULT_EPKT;
      json_object_put(jsonObj);
      return NULL;
   }

   errMsg = check_ee_state(eeIdx);
   if(errMsg)
   {
      *res = RESULT_EINTERNAL;
      json_object_put(jsonObj);
      return errMsg;
   }
   
   bbcLog_verbose(" Remove DU in EE %s: uuid=%s, duID=%s, ver=%s.\n", eeName[eeIdx],  du.uuid, du.duid, du.version);     
      
   json_object_put(jsonObj);   
   *res = remove_du(eeIdx, &du);

   return NULL;
}

/*Install a new package or update an existing package
*  payload(INPUT): carries parameter in JSON string. 
*     to install, parameter includes file url, name and password of user account
*     to update, parameter includes file url, package name and version(not used) of existing package, user name and pw
*     mode: 1=install; 2=update
*     EEpkg: flag to show to install BEE or normal package
*  return: file url if successful
*/
static char * handle_du_install(int cmd __attribute__((unused)), const char *payload, int *res)
{
   json_object* jsonObj = NULL;
   json_object * urlObj = NULL;
   json_object * eeObj = NULL;
   json_object * nameObj = NULL;
   json_object * pwObj = NULL;
   json_object * modeObj = NULL;
   char name[BUFLEN_64] = {0};
   char passwd[BUFLEN_64] = {0};
   json_object * pkgNameObj = NULL;
   json_object * verObj = NULL;
   DU du, *pDU = &du;
   int mode = 0, evt;
   unsigned int eeIdx = EE_BEE;

   jsonObj = json_tokener_parse(payload);
   if(!jsonObj)
   {
      *res = RESULT_EPKT;
      bbcLog_error("  E:invalid content of json command: %s\n", payload);
      return NULL;
   }

   if(!json_object_object_get_ex(jsonObj, "url", &urlObj)
      ||!json_object_object_get_ex(jsonObj, "mode", &modeObj)
      || !json_object_object_get_ex(jsonObj, "pkgname", &pkgNameObj)
      || !json_object_object_get_ex(jsonObj, "version", &verObj)
      || !json_object_object_get_ex(jsonObj, "beepEE", &eeObj))
   {
      *res = RESULT_EPKT;
      bbcLog_error("  E: missing parameter(s)\n");
      json_object_put(jsonObj);
      return NULL;
   }

   memset(pDU, 0, sizeof(DU));

   eeIdx =  json_object_get_int(eeObj);
   if(eeIdx > EE_MAX)
   {
      *res = RESULT_EPKT;
      json_object_put(jsonObj);
      return NULL;
   }

   mode = json_object_get_int(modeObj);
   evt = (1 == mode)? INSTALL : UPDATE;
   strncpy(pDU->name, json_object_get_string(pkgNameObj), BUFLEN_32 -1);
   strncpy(pDU->version, json_object_get_string(verObj), BUFLEN_32 -1);
   pDU->file = g_strdup(json_object_get_string(urlObj));
   pDU->eeIdx = eeIdx;

   if(json_object_object_get_ex(jsonObj, "user", &nameObj))
   {
      const char * n = json_object_get_string(nameObj);
      strncpy(name, n, BUFLEN_64 - 1);
   }

   if(json_object_object_get_ex(jsonObj, "passwd", &pwObj))
   {
      const char * pw = json_object_get_string(pwObj);
      strncpy(passwd, pw, BUFLEN_64 - 1);
   }

   bbcLog_verbose("  %s %s(ver: %s) on %s\n", (INSTALL== evt)? "Install":"Update", pDU->name, pDU->version, eeName[eeIdx]);
   bbcLog_verbose("  user=%s. password=%s.\n", name, passwd);    

#ifndef RUN_SIMULATION
   char *errMsg = check_ee_state(eeIdx);
   if(errMsg)
   {
      json_object_put(jsonObj);
      *res = RESULT_EINTERNAL;
      return errMsg;
   }
   if(INSTALL== evt)
      *res = duInstall(eeIdx, pDU->file, name, passwd);
   else if(UPDATE== evt)
      *res = duUpdate(eeIdx, pDU->file, name, passwd, pDU->name); 
#else
   if(g_strcmp0(pDU->name, "sambaservice") == 0)
      smb_installed = TRUE;
   else if(g_strcmp0(pDU->name, "cwmp") == 0)
      cwmp_installed = TRUE;
#endif 

   json_object_put(jsonObj);
   if(pDU->file)
      g_free(pDU->file);
      
   notifEnable(OBJDU, evt, pDU, sizeof(DU), event_handler);
   return NULL;
}

/*Get list of info of installed EE
* return JSON string: array of EE info
*  EE info: name, version, status, 
*/
static char * handle_ee_list(int cmd __attribute__((unused)), const char *payload __attribute__((unused)), int *res)
{
   char *jsEE = NULL;
   json_object *jsonObj = NULL;
   json_object *jsonArray = NULL;
   json_object *eeEntry;
   json_object *tmp;
   EE *eeInfo;
   unsigned int i;
   
   GPtrArray * infoArray;
   if(NULL == (jsonObj = json_object_new_object()))
   {
      *res = RESULT_EPKT;
      return NULL;
   }
   if(NULL == (infoArray  = get_ee_list()))
   {
      *res = RESULT_EINTERNAL;
      json_object_put(jsonObj);
      return NULL;
   }
   
   jsonArray  = json_object_new_array();
   for(i=0; i<infoArray->len; i++)
   {
      eeInfo = g_ptr_array_index(infoArray, i);
      eeEntry = json_object_new_object();
      if(eeEntry)
      {
         tmp = json_object_new_string(eeInfo->name);
         if(tmp)
            json_object_object_add(eeEntry, "name", tmp);
            
         tmp = json_object_new_string(eeInfo->version);
         if(tmp)
            json_object_object_add(eeEntry, "version", tmp);
            
         tmp = json_object_new_string(eeInfo->status);
         if(tmp)
            json_object_object_add(eeEntry, "status", tmp);

         tmp = json_object_new_string(eeInfo->vendor);
         if(tmp)
            json_object_object_add(eeEntry, "vendor", tmp);

         if(eeInfo->path)
         {
            tmp = json_object_new_string(eeInfo->path);
            if(tmp)
               json_object_object_add(eeEntry, "path", tmp);
         }

         tmp = json_object_new_int(eeInfo->capbility);
         if(tmp)
            json_object_object_add(eeEntry, "capbility", tmp);
         
         json_object_array_add(jsonArray, eeEntry);
      }      
   }
   json_object_object_add(jsonObj, "eelist", jsonArray);
   g_ptr_array_free(infoArray, TRUE);

   jsEE = g_strdup(json_object_to_json_string(jsonObj));
   json_object_put(jsonObj);
   
   bbcLog_verbose("JSON string of EE list: %s\n", jsEE);
   
   return jsEE;
}

/*Get available EE packages in repository
* take EE package as DU package
*/
static char * handle_ee_avllist(int cmd __attribute__((unused)), const char *payload, int *res)
{
   char *avlEEList = NULL;  
   json_object* jsonObj = NULL;
   json_object * serverURL = NULL;   
   json_object * nameObj = NULL;
   json_object * pwObj = NULL;
   json_object * modeObj = NULL;
   json_object * jsonArray, *entry, *tmp;
   
   char server[BUFLEN_128];
   char name[BUFLEN_64] = {0};
   char passwd[BUFLEN_64] = {0};
   int mode = 0;  /*1: force mode*/
   GPtrArray * instdEE_array = NULL;
   GPtrArray * avlDU_array = NULL;
   DU *duInfo;
   guint i, state;

   jsonObj = json_tokener_parse(payload);
   if(!jsonObj)
   {
      *res = RESULT_EPKT;
      return NULL;
   }
   if(!json_object_object_get_ex(jsonObj, "server", &serverURL))
   {
      *res = RESULT_EPKT;
      json_object_put(jsonObj);
      return NULL;
   }
   else
   {
      const char * url = json_object_get_string(serverURL);
      strncpy(server, url, BUFLEN_128 - 1);
   }

   if(json_object_object_get_ex(jsonObj, "name", &nameObj))
   {
      const char * n = json_object_get_string(nameObj);
      strncpy(name, n, BUFLEN_64 - 1);
   }

   if(json_object_object_get_ex(jsonObj, "passwd", &pwObj))
   {
      const char * pw = json_object_get_string(pwObj);
      strncpy(passwd, pw, BUFLEN_64 - 1);
   }

   if(!json_object_object_get_ex(jsonObj, "mode", &modeObj))
   {
      *res = RESULT_EPKT;
      json_object_put(jsonObj);
      return NULL;
   }
   else
   {
      mode = json_object_get_int(modeObj);
   }
   json_object_put(jsonObj);

   bbcLog_verbose("server=%s. name=%s. passwd=%s. mode=%d\n", server, name, passwd, mode);
   
   jsonObj = json_object_new_object();
   jsonArray  = json_object_new_array();
   if((NULL == jsonObj) || (NULL == jsonArray))
   {
      *res =  RESULT_EINTERNAL;
      if(jsonObj) json_object_put(jsonObj);
      if(jsonArray) json_object_put(jsonArray);
      return NULL;
   }

   avlDU_array = get_avldu_list(server, name, passwd, mode);
   if (!avlDU_array)
      return NULL;

   instdEE_array = get_ee_list();
   update_du_status(avlDU_array, instdEE_array); 

   for(i=0; i<avlDU_array->len; i++)
   {
      duInfo = g_ptr_array_index(avlDU_array, i);
      if(PKGTYPE_EE != duInfo->pkgType)
         continue;

      entry = json_object_new_object();
      if(entry)
      {
         tmp = json_object_new_string(duInfo->name);
         if(tmp) json_object_object_add(entry, "name", tmp);

         tmp = json_object_new_string(duInfo->version);
         if(tmp) json_object_object_add(entry, "version", tmp);

         tmp = json_object_new_string(duInfo->description);
         if(tmp) json_object_object_add(entry, "desc", tmp);
         
         if(duInfo->file)
         {
            tmp = json_object_new_string(duInfo->file);
            if(tmp) json_object_object_add(entry, "file", tmp);
         }

         tmp = json_object_new_string(duInfo->vendor);
         if(tmp) json_object_object_add(entry, "vendor", tmp);

         if(duInfo->status[0] != '\0')
            state = (g_strcmp0(duInfo->status, "installed") == 0)? 1 : 2;
         else
            state = 0;
            
         tmp = json_object_new_int(state);
         if(tmp) json_object_object_add(entry, "state", tmp);

         if(duInfo->path)
         {
            tmp = json_object_new_string(duInfo->path);
            if(tmp) json_object_object_add(entry, "path", tmp);
         }
         
         json_object_array_add(jsonArray, entry);
      }
   }
   json_object_object_add(jsonObj, "BeepAvlEEs", jsonArray);

   if(avlDU_array)
      g_ptr_array_free (avlDU_array, TRUE);
   if(instdEE_array)
      g_ptr_array_free(instdEE_array, TRUE); 

   avlEEList = g_strdup(json_object_to_json_string(jsonObj));
   json_object_put(jsonObj);
      
   bbcLog_verbose("JSON string of Avl DUs list: %s\n", avlEEList);

   return avlEEList;
}

/*start/stop EE. this is time consuming opertion. the final result is notified by BBC notification mechanism
* return: result code
* after lower handler execution, notification will be registered if result is OK
*/
static char * handle_ee_enable(int cmd __attribute__((unused)), const char *payload, int *res)
{
   json_object *jsonObj;
   json_object *nameObj, *pathObj, *enableObj, *verObj, *venObj;
   EE eeInfo, *pE = &eeInfo;
   int action;

   jsonObj = json_tokener_parse(payload);
   if(!jsonObj)
   {
      *res = RESULT_EPKT;
      return NULL;
   }

   memset(pE, 0, sizeof(EE));

    if(!json_object_object_get_ex(jsonObj, "name", &nameObj)
         || !json_object_object_get_ex(jsonObj, "path", &pathObj)
         || !json_object_object_get_ex(jsonObj, "enable", &enableObj)
         || !json_object_object_get_ex(jsonObj, "version", &verObj)
         || !json_object_object_get_ex(jsonObj, "vendor", &venObj))
    {
      *res = RESULT_EPKT;
      bbcLog_error("  E: missing parameter(s)\n");
      json_object_put(jsonObj);
      return NULL;
    }
   
   strncpy(pE->name, json_object_get_string(nameObj), BUFLEN_32 - 1);
   pE->path = g_strdup(json_object_get_string(pathObj));
   action = json_object_get_int(enableObj);
   strncpy(pE->version, json_object_get_string(verObj), BUFLEN_32 - 1);
   strncpy(pE->vendor, json_object_get_string(venObj), BUFLEN_32 - 1);
   if(0 == action)
      action = STOP;
   else
      action = START;

   bbcLog_debug("Enable EE: name=%s; version=%s; vendor=%s; path=%s; action=%d\n", pE->name,
         pE->version, pE->vendor, pE->path, action);

   *res = enable_ee(pE, action);

   g_free(pE->path);
   json_object_put(jsonObj);
   
   return NULL;
}

/*Lifecycle management for EE: Install(1), update(2) or uninstall(3) EE
* JSON keys: 
*  install: file, [user, passwd]
*  update: path, file, name, vendor, version, [user, passwd]
*  uninstall: name, version, vendor, path
* Note:
*  path: full path in MDM when uninstall; package file when install
*  action: define OPMODE_INSTALL OPMODE_UPDATE  OPMODE_REMOVE
*/
static char * handle_ee_lifecycle(int cmd, const char *payload, int *res)
{
   json_object* jsonObj = NULL;
   json_object * nameObj, *verObj, *vendorObj;
   json_object *pathObj, *fileObj;
   json_object *userObj, *pwObj;
   EE ee, *pEE = &ee;
   char user[BUFLEN_64] = {0};
   char pw[BUFLEN_64]= {0};
   int action = INSTALL;

   jsonObj = json_tokener_parse(payload);
   if(!jsonObj)
   {
      *res = RESULT_EPKT;
      bbcLog_error("  E: Failed to parse payload: %s\n", payload);
      return NULL;
   }   

   if((cmd > BEEP_CMD_EERMV) || (cmd < BEEP_CMD_EEINST))
   {
      *res = RESULT_EPKT;
      bbcLog_error("  E: Not supported action=%d\n", cmd);
      json_object_put(jsonObj);
      return NULL;
   }

   memset(pEE, 0, sizeof(EE));

   if((BEEP_CMD_EERMV == cmd) || (BEEP_CMD_EEUPG == cmd))
   {

      if(!json_object_object_get_ex(jsonObj, "name", &nameObj)
         || !json_object_object_get_ex(jsonObj, "version", &verObj)
         || !json_object_object_get_ex(jsonObj, "vendor", &vendorObj)
         || !json_object_object_get_ex(jsonObj, "path", &pathObj))
      {
         *res = RESULT_EPKT;
         bbcLog_error("  Missing parameter\n");
         goto EE_LC_EXIT;
      }

      strncpy(pEE->name, json_object_get_string(nameObj), BUFLEN_32 - 1);
      strncpy(pEE->version, json_object_get_string(verObj), BUFLEN_32 - 1);
      strncpy(pEE->vendor, json_object_get_string(vendorObj), BUFLEN_32 - 1);
      pEE->path = g_strdup(json_object_get_string(pathObj));
   }

   if((BEEP_CMD_EEINST == cmd) || (BEEP_CMD_EEUPG == cmd))
   {
      if(!json_object_object_get_ex(jsonObj, "file", &fileObj))
      {
         *res = RESULT_EPKT;
         bbcLog_error("  Missing file of package\n");
         goto EE_LC_EXIT;
      }
      else
         pEE->file =  g_strdup(json_object_get_string(fileObj));
   }

   if(BEEP_CMD_EEINST== cmd)
   {
      if(!json_object_object_get_ex(jsonObj, "name", &nameObj))
      {
         *res = RESULT_EPKT;
         goto EE_LC_EXIT;
      }
      else
         strncpy(pEE->name, json_object_get_string(nameObj), BUFLEN_32 - 1);
   }
   
   if(json_object_object_get_ex(jsonObj, "user", &userObj))
      strncpy(user, json_object_get_string(userObj), BUFLEN_64 - 1);   

   if(json_object_object_get_ex(jsonObj, "passwd", &pwObj))
      strncpy(pw, json_object_get_string(pwObj), BUFLEN_64 - 1);

   if(BEEP_CMD_EEUPG == cmd)
      action = UPDATE;
   else if(BEEP_CMD_EERMV == cmd)
      action = UNINSTALL;
      
   bbcLog_verbose("%s name=%s: \n  version=%s; vendor=%s; path=%s.\n   file=%s; user=%s; password=%s.\n", 
         beep_lifeCycle[action], pEE->name, pEE->version, pEE->vendor, pEE->path, pEE->file, user, pw);

   *res = operate_ee(pEE, user, pw, action);

EE_LC_EXIT:
   json_object_put(jsonObj);
   if(pEE->path)
      g_free(pEE->path);
   if(pEE->file)
      g_free(pEE->file);
      
   return NULL;
}

static char * handle_ee_supported(int cmd __attribute__((unused)), const char *payload __attribute__((unused)), int *res)
{
   json_object *jsonObj = NULL;
   json_object *jsonArray = NULL;
   json_object *eeEntry;
   json_object *tmp;
   char *jsEE = NULL;
   unsigned int i;

   jsonObj = json_object_new_object();
   jsonArray  = json_object_new_array();
   if(!jsonObj || !jsonArray) 
   {
      *res = RESULT_EINTERNAL;
      return NULL;
   }

   for(i = 0; i < EE_NBR; i++)
   {
      eeEntry = json_object_new_object();
      if (eeEntry && eeName[i])
      {
         tmp = json_object_new_int(i);
         if(tmp)
            json_object_object_add(eeEntry, "index", tmp);
            
         tmp = json_object_new_string(eeName[i]);
         if(tmp)
            json_object_object_add(eeEntry, "name", tmp);
      }

      json_object_array_add(jsonArray, eeEntry);
   }
   json_object_object_add(jsonObj, "SupportedEE", jsonArray);

   jsEE = g_strdup(json_object_to_json_string(jsonObj));
   json_object_put(jsonObj);

   bbcLog_verbose("List of supported EE: %s\n", jsEE);

   return jsEE;
}


static char * handle_beep_init(int cmd __attribute__((unused)), const char *payload __attribute__((unused)), int *res)
{
   bbcLog_verbose("BEEP Init\n");
   if(0 != notify_valid_check(beep_NotifyHandle, reqCxt))
   {
      beep_NotifyHandle = notify_register(reqCxt);
      if(ID_INVALID == beep_NotifyHandle)
      {
         *res = RESULT_EINTERNAL;
         return g_strdup("Failed to register notifier");
      }
   }
   else
      bbcLog_verbose("Notifier: no action. It has been registered already\n");
      
   return NULL;
}

static char * handle_beep_uninit(int cmd __attribute__((unused)), const char *payload __attribute__((unused)), int *res __attribute__((unused)))
{
   bbcLog_verbose("BEEP Uninit\n");
   if(ID_INVALID != beep_NotifyHandle)
   {
      notify_unregister(beep_NotifyHandle);
      beep_NotifyHandle =  ID_INVALID;
   }
   return NULL;
}


/*
* Handle beep command: COMMAND_BEEP_EU_LIST 
*  - COMMAND_BEEP_EU_LIST: list installed EU
*/
static int beep_request_handler(int command, unsigned char *payload, void *request)
{
   int res = RESULT_OK;
   char *euBuf = NULL;
   BeepHandler handler;

   reqCxt = request;
   if((handler = beepHandler[command]) != NULL)
      euBuf = handler(command, (char *)payload, &res);

   if((BEEP_CMD_INIT != command) && (BEEP_CMD_UNINIT != command))
      protocol_reply_set(request, res, (unsigned char *)euBuf, euBuf? strlen(euBuf): 0, PAYLOAD_TEXT);
   if(euBuf)
      g_free(euBuf);
   
   return 0;
}

static int beep_request_checker(int command,  unsigned char *payload)
{
   if((command < BEEP_CMD_MIN) || (command > BEEP_CMD_MAX))
   {
      bbcLog_error("  BEEP: Not supported command=0x%4x\n", command);
      return RESULT_ECMD;
   }

   if((cmd_prmFlag[command]) && (!payload))
   {
      bbcLog_error("  BEEP: Missing parameter\n");
      return RESULT_EPKT;
   }

   return RESULT_OK;
}

void beep_init(void)
{
   init_dueulist();
   
   protocol_target_register(PACKET_TARGET_BEEP, "beep", 
         beep_request_handler, 
         beep_request_checker);
}

