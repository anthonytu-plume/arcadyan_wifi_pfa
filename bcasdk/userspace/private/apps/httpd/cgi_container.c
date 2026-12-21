/***********************************************************************
 *
 *  Copyright (c) 2017  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2017:proprietary:standard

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

#ifdef DMP_X_BROADCOM_COM_CONTAINER_1

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <errno.h>

#include "cms_util.h"
#include "cms_dal.h"
#include "cms_qdm.h"
#include "cms_params_modsw.h"
#include "openplat.h"
#include "cgi_main.h"


extern WEB_NTWK_VAR glbWebVar; // this global var is defined in cms_dal.h


void cgiGetContainerTable(int argc __attribute__((unused)),
                          char **argv __attribute__((unused)),
                          char *varValue)
{
   CmsRet ret = CMSRET_SUCCESS;
   char eeAlias[BUFLEN_64] = {0};
   char hostEEAlias[BUFLEN_64] = {0};
   char displayHostEEName[TR157_DESCRIPTION_STR_LEN+1]={0};
   UBOOL8 found = FALSE;
   UINT32 rootId = 0, containerId = 0;
   UINT32 numberOfEE = 0;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   InstanceIdStack iidStackEE = EMPTY_INSTANCE_ID_STACK;
   InstanceIdStack iidStackEU = EMPTY_INSTANCE_ID_STACK;
   ExecEnvObject *eeObj = NULL;
   EUObject *euObj = NULL;
   ContainerObject *containerObj = NULL;
   ContainerInfoObject *containerInfoObj = NULL;
   ContainerStateObject *containerStateObj = NULL;
   char *p = varValue;
   char * const limit = varValue + WEB_BUF_SIZE_MAX;

#define SAFE_APPEND(fmt, ...) do { \
   int _n; \
   if (p >= limit) goto full; \
   _n = snprintf(p, (size_t)(limit - p), fmt, ##__VA_ARGS__); \
   if (_n < 0 || (size_t)_n >= (size_t)(limit - p)) goto full; \
   p += _n; \
} while (0)

   /* Get container object to call stl_containerObject() implicitly
      for retrieving current container information  */
   ret = cmsObj_get(MDMOID_CONTAINER,
                    &iidStack,
                    0,
                    (void **) &containerObj);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not get container object, returned %d", ret);
      return;
   }

   cmsObj_free((void **) &containerObj);

   INIT_INSTANCE_ID_STACK(&iidStackEE);

   /* Loop through EE objects to add EE containers */
   while (cmsObj_getNextFlags(MDMOID_EXEC_ENV,
                              &iidStackEE,
                              OGF_NO_VALUE_UPDATE,
                              (void **)&eeObj) == CMSRET_SUCCESS)
   {
      INIT_INSTANCE_ID_STACK(&iidStack);
      found = FALSE;
      rootId = containerId;

      /* Get hostEE alias where hostEE is the first instance of EE */
      if (++numberOfEE == 1 && eeObj->alias != NULL)
      {
         cmsUtl_strncpy(hostEEAlias, eeObj->alias, sizeof(hostEEAlias)-1);
         snprintf(displayHostEEName, TR157_DESCRIPTION_STR_LEN, "HostEE:%s",
                  eeObj->version);
      }

      /* Add EE Container */
      /* Look for containerStateObj->name that matches with eeObj->X_BROADCOM_COM_ContainerName */
      while (found == FALSE &&
             cmsObj_getNextFlags(MDMOID_CONTAINER_INFO,
                                 &iidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **) &containerInfoObj) == CMSRET_SUCCESS)
      {
         if (cmsObj_get(MDMOID_CONTAINER_STATE,
                        &iidStack,
                        0,
                        (void **) &containerStateObj) == CMSRET_SUCCESS)
         {
            /* Look for only EE container */
            if (cmsUtl_strcmp(containerStateObj->name, eeObj->X_BROADCOM_COM_ContainerName) == 0 &&
                !IS_EMPTY_STRING(containerInfoObj->execEnvRef))
            {
               /* Get execution environment alias from its full path */
               qdmModsw_getExecEnvAliasByFullPathLocked(containerInfoObj->execEnvRef,
                                                        eeAlias, sizeof(eeAlias));
               rootId++;
               SAFE_APPEND("        <tr data-tt-id='%u' data-tt-parent-id='0'>\n", rootId);
               SAFE_APPEND("          <td>%s</td>\n", (containerStateObj->name? containerStateObj->name:""));
               SAFE_APPEND("          <td>%s</td>\n", (containerStateObj->ID? containerStateObj->ID:""));
               SAFE_APPEND("          <td>%s</td>\n", (containerStateObj->status? containerStateObj->status:""));
               SAFE_APPEND("          <td><input type='button' onClick='detailClick(\"%s\")' value='Show'></td>\n",
                            (containerStateObj->name? containerStateObj->name:""));
               SAFE_APPEND("          <td>%s</td>\n", (containerInfoObj->standard? containerInfoObj->standard:""));
               SAFE_APPEND("          <td>%s</td>\n", displayHostEEName);
               SAFE_APPEND("        </tr>\n");

               found = TRUE;
            }
         
            cmsObj_free((void **) &containerStateObj);
         }

         cmsObj_free((void **) &containerInfoObj);
      }

      if (found == TRUE)
      {
         INIT_INSTANCE_ID_STACK(&iidStack);
         containerId = rootId;
   
         /* Add EU Containers */
         /* Look for each container info object that has its eeAlias match with eeObj->alias */
         while (cmsObj_getNextFlags(MDMOID_CONTAINER_INFO,
                                    &iidStack,
                                    OGF_NO_VALUE_UPDATE,
                                    (void **) &containerInfoObj) == CMSRET_SUCCESS)
         {
            memset(eeAlias, 0, sizeof(eeAlias));

            if (cmsObj_get(MDMOID_CONTAINER_STATE,
                           &iidStack,
                           0,
                           (void **) &containerStateObj) == CMSRET_SUCCESS)
            {
               /* Look for only non EE container */
               if (cmsUtl_strcmp(containerStateObj->name, eeObj->X_BROADCOM_COM_ContainerName) != 0 &&
                   !IS_EMPTY_STRING(containerInfoObj->execEnvRef))
               {
                  /* Get execution environment alias from its full path */
                  qdmModsw_getExecEnvAliasByFullPathLocked(containerInfoObj->execEnvRef,
                                                           eeAlias, sizeof(eeAlias));
                  /* Only add EUs containers that has its alias match with eeObj->alias */
                  if (cmsUtl_strcmp(eeObj->alias, eeAlias) == 0)
                  {
                     char displayEEName[TR157_DESCRIPTION_STR_LEN+1]={0};

                     snprintf(displayEEName, TR157_DESCRIPTION_STR_LEN, "%s:%s",
                              eeObj->name, eeObj->version);

                     containerId++;
                     SAFE_APPEND("        <tr data-tt-id='%u' data-tt-parent-id='%u'>\n", containerId, rootId);
                     SAFE_APPEND("          <td>%s</td>\n", (containerStateObj->name? containerStateObj->name:""));
                     SAFE_APPEND("          <td>%s</td>\n", (containerStateObj->ID? containerStateObj->ID:""));
                     SAFE_APPEND("          <td>%s</td>\n", (containerStateObj->status? containerStateObj->status:""));
                     SAFE_APPEND("          <td><input type='button' onClick='detailClick(\"%s\")' value='Show'></td>\n",
                                  (containerStateObj->name? containerStateObj->name:""));
                     SAFE_APPEND("          <td>%s</td>\n", (containerInfoObj->standard? containerInfoObj->standard:""));
                     SAFE_APPEND("          <td>%s</td>\n", displayEEName);
                     SAFE_APPEND("        </tr>\n");
                  }
               }

               cmsObj_free((void **) &containerStateObj);
            }

            cmsObj_free((void **) &containerInfoObj);
         }
      }

      cmsObj_free((void **)&eeObj);
   }

   /* Look for host EE's EUs */
   INIT_INSTANCE_ID_STACK(&iidStack);
   while (cmsObj_getNextFlags(MDMOID_CONTAINER_INFO,
                              &iidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **) &containerInfoObj) == CMSRET_SUCCESS)
   {
      if (cmsObj_get(MDMOID_CONTAINER_STATE,
                     &iidStack,
                     0,
                     (void **) &containerStateObj) == CMSRET_SUCCESS)
      {
         /* Look for only non EE container */
         if (!IS_EMPTY_STRING(containerInfoObj->execEnvRef))
         {
            /* Get execution environment alias from its full path */
            qdmModsw_getExecEnvAliasByFullPathLocked(containerInfoObj->execEnvRef,
                                                     eeAlias, sizeof(eeAlias));
            /* Only add EUs containers that has its alias match with HOSTEE alias */
            if (cmsUtl_strcmp(eeAlias, hostEEAlias) == 0)
            {
               /* Look for EU object that has its EUID matched with the given name */
               found = FALSE;
               INIT_INSTANCE_ID_STACK(&iidStackEU);
               while (found == FALSE &&
                      cmsObj_getNextFlags(MDMOID_EU,
                                          &iidStackEU,
                                          OGF_NO_VALUE_UPDATE,
                                          (void **) &euObj) == CMSRET_SUCCESS)
               {
                  if (cmsUtl_strcmp(euObj->EUID, containerStateObj->name) == 0)
                  {
                     found = TRUE;
                  }

                  /* Free EUObject */
                  cmsObj_free((void **) &euObj);
               }
            
               if (found)
               {
                  containerId++;
                  SAFE_APPEND("        <tr data-tt-id='%u' data-tt-parent-id='0'>\n", containerId);
                  SAFE_APPEND("          <td>%s</td>\n", (containerStateObj->name? containerStateObj->name:""));
                  SAFE_APPEND("          <td>%s</td>\n", (containerStateObj->ID? containerStateObj->ID:""));
                  SAFE_APPEND("          <td>%s</td>\n", (containerStateObj->status? containerStateObj->status:""));
                  SAFE_APPEND("          <td><input type='button' onClick='detailClick(\"%s\")' value='Show'></td>\n",
                               (containerStateObj->name? containerStateObj->name:""));
                  SAFE_APPEND("          <td>%s</td>\n", (containerInfoObj->standard? containerInfoObj->standard:""));
                  SAFE_APPEND("          <td>%s</td>\n", displayHostEEName);
                  SAFE_APPEND("        </tr>\n");
               }
            }
         }

         cmsObj_free((void **) &containerStateObj);
      }

      cmsObj_free((void **) &containerInfoObj);
   }

   /* Look for containers that do not belong to any modsw EE.
    * i.e. containerInfoObj->execEnvRef is empty.
    */
   INIT_INSTANCE_ID_STACK(&iidStack);
   while (cmsObj_getNextFlags(MDMOID_CONTAINER_INFO,
                              &iidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **) &containerInfoObj) == CMSRET_SUCCESS)
   {
      if (cmsObj_get(MDMOID_CONTAINER_STATE,
                     &iidStack,
                     0,
                     (void **) &containerStateObj) == CMSRET_SUCCESS)
      {
         /* Container that does not belong to any modsw EE, has empty execEnvRef */
         if (IS_EMPTY_STRING(containerInfoObj->execEnvRef))
         {
            containerId++;
            SAFE_APPEND("        <tr data-tt-id='%u' data-tt-parent-id='0'>\n", containerId);
            SAFE_APPEND("          <td>%s</td>\n", (containerStateObj->name? containerStateObj->name:""));
            SAFE_APPEND("          <td>%s</td>\n", (containerStateObj->ID? containerStateObj->ID:""));
            SAFE_APPEND("          <td>%s</td>\n", (containerStateObj->status? containerStateObj->status:""));
            SAFE_APPEND("          <td><input type='button' onClick='detailClick(\"%s\")' value='Show'></td>\n",
                         (containerStateObj->name? containerStateObj->name:""));
            SAFE_APPEND("          <td>%s</td>\n", (containerInfoObj->standard? containerInfoObj->standard:""));
            SAFE_APPEND("          <td></td>\n");
            SAFE_APPEND("        </tr>\n");
         }

         cmsObj_free((void **) &containerStateObj);
      }

      cmsObj_free((void **) &containerInfoObj);
   }

   *p = 0;

   /* Buffer is WEB_BUF_SIZE_MAX bytes */
   cmsLog_debug("total bytes written=%zu", (size_t)(p-varValue+1));
   return;

full:
   cmsLog_error("cgiGetContainerTable: varValue full (%d bytes), stop processing", WEB_BUF_SIZE_MAX);
   if (p < limit)
      *p = 0;
   else
      varValue[WEB_BUF_SIZE_MAX - 1] = 0;
   cmsObj_free((void **) &containerStateObj);
   cmsObj_free((void **) &containerInfoObj);
   cmsObj_free((void **) &eeObj);
   cmsObj_free((void **) &euObj);
#undef SAFE_APPEND
}


void cgiGetContainerDetail(int argc __attribute__((unused)),
                           char **argv __attribute__((unused)),
                           char *varValue)
{
   UBOOL8 found = FALSE;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   ContainerInfoObject *containerInfoObj = NULL;
   ContainerStateObject *containerStateObj = NULL;
   ContainerNetworkObject *containerNetworkObj = NULL;
   ContainerStatsObject *containerStatsObj = NULL;
   char *p = varValue;
   char * const limit = varValue + WEB_BUF_SIZE_MAX;

#define SAFE_APPEND(fmt, ...) do { \
   int _n; \
   if (p >= limit) goto full; \
   _n = snprintf(p, (size_t)(limit - p), fmt, ##__VA_ARGS__); \
   if (_n < 0 || (size_t)_n >= (size_t)(limit - p)) goto full; \
   p += _n; \
} while (0)

   /* Look for each container info object */
   while (found == FALSE &&
          cmsObj_getNextFlags(MDMOID_CONTAINER_INFO,
                              &iidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **) &containerInfoObj) == CMSRET_SUCCESS)
   {
      /* Get container state object */
      if (cmsObj_get(MDMOID_CONTAINER_STATE,
                     &iidStack,
                     0,
                     (void **) &containerStateObj) == CMSRET_SUCCESS)
      {
         /* Find container state object that has its name matched with container name */
         if (cmsUtl_strcmp(containerStateObj->name, glbWebVar.containerName) == 0)
         {
            found = TRUE;

            /* Get container network object */
            if (cmsObj_get(MDMOID_CONTAINER_NETWORK,
                           &iidStack,
                           0,
                           (void **) &containerNetworkObj) == CMSRET_SUCCESS)
            {
               /* Get container stats object */
               if (cmsObj_get(MDMOID_CONTAINER_STATS,
                              &iidStack,
                              0,
                              (void **) &containerStatsObj) == CMSRET_SUCCESS)
               {
                  SAFE_APPEND("      <div id='state' class='tabcontent'><center>\n");
                  SAFE_APPEND("        <table border='1' cellpadding='4' cellspacing='0'>\n");
                  SAFE_APPEND("          <tr align='center'>\n");
                  SAFE_APPEND("            <td class='hd' align='center' width='150'>Name</td>\n");
                  SAFE_APPEND("            <td align='center' width='200'>%s</td>\n", (containerStateObj->name? containerStateObj->name:""));
                  SAFE_APPEND("          </tr>\n");
                  SAFE_APPEND("          <tr align='center'>\n");
                  SAFE_APPEND("            <td class='hd' align='center'>ID</td>\n");
                  SAFE_APPEND("            <td align='center'>%s</td>\n", (containerStateObj->ID? containerStateObj->ID:""));
                  SAFE_APPEND("          </tr>\n");
                  SAFE_APPEND("          <tr align='center'>\n");
                  SAFE_APPEND("            <td class='hd' align='center'>Status</td>\n");
                  SAFE_APPEND("            <td align='center'>%s</td>\n", (containerStateObj->status? containerStateObj->status:""));
                  SAFE_APPEND("          </tr>\n");
                  SAFE_APPEND("          <tr align='center'>\n");
                  SAFE_APPEND("            <td class='hd' align='center'>PID</td>\n");
                  SAFE_APPEND("            <td align='center'>%s</td>\n", (containerStateObj->PID? containerStateObj->PID:""));
                  SAFE_APPEND("          </tr>\n");
                  SAFE_APPEND("          <tr align='center'>\n");
                  SAFE_APPEND("            <td class='hd' align='center'>CPU Use</td>\n");
                  SAFE_APPEND("            <td align='center'>%s</td>\n", (containerStateObj->cpuUse? containerStateObj->cpuUse:""));
                  SAFE_APPEND("          </tr>\n");
                  SAFE_APPEND("          <tr align='center'>\n");
                  SAFE_APPEND("            <td class='hd' align='center'>Memory Use</td>\n");
                  SAFE_APPEND("            <td align='center'>%s</td>\n", (containerStateObj->memoryUse? containerStateObj->memoryUse:""));
                  SAFE_APPEND("          </tr>\n");
                  SAFE_APPEND("        </table>\n");
                  SAFE_APPEND("      </div>\n");

                  SAFE_APPEND("      <div id='network' class='tabcontent'><center>\n");
                  SAFE_APPEND("        <table border='1' cellpadding='4' cellspacing='0'>\n");
                  SAFE_APPEND("          <tr align='center'>\n");
                  SAFE_APPEND("            <td class='hd' align='center' width='150'>Interface</td>\n");
                  SAFE_APPEND("            <td align='center' width='200'>%s</td>\n", (containerNetworkObj->interface? containerNetworkObj->interface:""));
                  SAFE_APPEND("          </tr>\n");
                  SAFE_APPEND("          <tr align='center'>\n");
                  SAFE_APPEND("            <td class='hd' align='center'>IPv4 Addresses</td>\n");
                  SAFE_APPEND("            <td align='center'>%s</td>\n", (containerNetworkObj->IPv4Addresses? containerNetworkObj->IPv4Addresses:""));
                  SAFE_APPEND("          </tr>\n");
                  SAFE_APPEND("          <tr align='center'>\n");
                  SAFE_APPEND("            <td class='hd' align='center'>IPv6 Addresses</td>\n");
                  SAFE_APPEND("            <td align='center'>%s</td>\n", (containerNetworkObj->IPv6Addresses? containerNetworkObj->IPv6Addresses:""));
                  SAFE_APPEND("          </tr>\n");
                  SAFE_APPEND("          <tr align='center'>\n");
                  SAFE_APPEND("            <td class='hd' align='center'>Ports</td>\n");
                  SAFE_APPEND("            <td align='center'>%s</td>\n", (containerNetworkObj->ports? containerNetworkObj->ports:""));
                  SAFE_APPEND("          </tr>\n");
                  SAFE_APPEND("        </table>\n");
                  SAFE_APPEND("      </div>\n");

                  SAFE_APPEND("      <div id='stats' class='tabcontent'><center>\n");
                  SAFE_APPEND("        <table border='1' cellpadding='4' cellspacing='0'>\n");
                  SAFE_APPEND("          <tr align='center'>\n");
                  SAFE_APPEND("            <td class='hd' align='center' width='150'>Transmitted Bytes</td>\n");
                  SAFE_APPEND("            <td align='center' width='200'>%s</td>\n", (containerStatsObj->bytesSent? containerStatsObj->bytesSent:""));
                  SAFE_APPEND("          </tr>\n");
                  SAFE_APPEND("          <tr align='center'>\n");
                  SAFE_APPEND("            <td class='hd' align='center'>Received Bytes</td>\n");
                  SAFE_APPEND("            <td align='center'>%s</td>\n", (containerStatsObj->bytesReceived? containerStatsObj->bytesReceived:""));
                  SAFE_APPEND("          </tr>\n");
                  SAFE_APPEND("        </table>\n");
                  SAFE_APPEND("      </div>\n");

                  /* Get container stats object */
                  cmsObj_free((void **) &containerStatsObj);
               }

               /* Free container network object */
               cmsObj_free((void **) &containerNetworkObj);
            }
         }

         /* Free container state object */
         cmsObj_free((void **) &containerStateObj);
      }

      /* Free container info object */
      cmsObj_free((void **) &containerInfoObj);
   }
   
   *p = 0;

   /* Buffer is WEB_BUF_SIZE_MAX bytes */
   cmsLog_debug("total bytes written=%zu", (size_t)(p-varValue+1));
   return;

full:
   cmsLog_error("cgiGetContainerDetail: varValue full (%d bytes), stop processing", WEB_BUF_SIZE_MAX);
   if (p < limit)
      *p = 0;
   else
      varValue[WEB_BUF_SIZE_MAX - 1] = 0;
   cmsObj_free((void **) &containerStatsObj);
   cmsObj_free((void **) &containerNetworkObj);
   cmsObj_free((void **) &containerStateObj);
   cmsObj_free((void **) &containerInfoObj);
#undef SAFE_APPEND
}


#endif /* DMP_X_BROADCOM_COM_CONTAINER_1 */
