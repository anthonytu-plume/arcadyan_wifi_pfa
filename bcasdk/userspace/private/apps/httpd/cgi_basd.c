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


#ifdef DMP_X_BROADCOM_COM_BASD_1

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>

#include "bcm_retcodes.h"
#include "cms_dal.h"

#include "cgi_main.h"
#include "httpd.h"

/* these defines below must match with what are defined in
 * /userspace/private/libs/mdm_cbk_sysmgmt/rut_basdcfg.h */
#define BAS_CLIENT_RG               "rgclient"
#define BAS_CLIENT_RG_BDK           "rg"

extern WEB_NTWK_VAR glbWebVar;   /* glbWebVar is defined in cgi_main.c */

/* Since strtok_r cannot parse string with empty values between delimeter
 * (such as "1,,,4,,6") as we expected, strtok_new is implemented to 
 * achieve this task. strtok_new does the samething as strtok_r, except
 * it returns empty token for empty value instead of skipping it.
 */
static char *strtok_new(char *string, char const *delimiter)
{
   static char *input = NULL;
   char *token = NULL;
   char *p = NULL;

   /* only set input when string is not NULL */
   if (string != NULL)
   {
      input = string;
   }

   /* return NULL if nothing more to parse */
   if (input == NULL)
   {
      return input;
   }

   /* set value for token */
   token = input;

   /* look for delimiter in input */
   p = strstr(input, delimiter);
   
   if (p != NULL)
   {
      /* set terminate character for token */
      *p = 0;
      /* set input for next parsing */
      input = p + strlen(delimiter);
   }
   else
   {
      /* no more delimter, set input to NULL to stop parsing */
      input = NULL;
   }

   return token;
}

#ifdef SUPPORT_BAS2

/* cgiGetBasdClntTable function is associated with basdGetClntTable
 * variable in WebVarTable[] in cgi_main.c for *.cgi file
 * return rows of basd client in table
 */
void cgiGetBasdClntTable
   (int argc __attribute__((unused)),
    char **argv __attribute__((unused)),
    char *varValue)
{
   char *p = varValue;
   char *limit = varValue + WEB_BUF_SIZE_MAX;
   char info[BUFLEN_1024]={0};
   BasClientObject *basClientObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;

   while (cmsObj_getNext(MDMOID_BAS_CLIENT,
                        &iidStack,
                        (void **)&basClientObj) == CMSRET_SUCCESS)
   {
      int n;

      /* Pre-check to ensure we have at least 1 byte for snprintf to write \0 */
      if (p >= limit) goto full;

      n = snprintf(p, limit - p, "        <tr align='center'>\n");
      if (n < 0 || n >= limit - p) goto full; else p += n;

      n = snprintf(p, limit - p, "          <td>%s</td>\n", (basClientObj->name ? basClientObj->name : ""));
      if (n < 0 || n >= limit - p) goto full; else p += n;

      n = snprintf(p, limit - p, "          <td>%s</td>\n", (basClientObj->status ? basClientObj->status : "Disabled"));
      if (n < 0 || n >= limit - p) goto full; else p += n;

      n = snprintf(p, limit - p, "          <td>%s</td>\n", (basClientObj->exeArgs ? basClientObj->exeArgs : ""));
      if (n < 0 || n >= limit - p) goto full; else p += n;

      snprintf(info, sizeof(info), "%s|%s",
               (basClientObj->name ? basClientObj->name : ""),
               (basClientObj->exeArgs ? basClientObj->exeArgs : ""));

      if (cmsUtl_strcmp(BAS_CLIENT_RG, basClientObj->name) != 0 &&
          cmsUtl_strcmp(BAS_CLIENT_RG_BDK, basClientObj->name) != 0)
      {
         n = snprintf(p, limit - p, "          <td><input type='button' onClick='editClick(\"%s\")' value='Edit'></td>\n",
                      info);
      }
      else
      {
         /* ID-16982: protected clients cannot be edited through Web UI. */
         n = snprintf(p, limit - p, "          <td><input type='button' disabled value='Edit'></td>\n");
      }
      if (n < 0 || n >= limit - p) goto full; else p += n;

      if (basClientObj->enable == FALSE)
      {
         if (cmsUtl_strcmp(BAS_CLIENT_RG, basClientObj->name) != 0 &&
             cmsUtl_strcmp(BAS_CLIENT_RG_BDK, basClientObj->name) != 0)
         {
            n = snprintf(p, limit - p, "          <td><input type='button' onClick='startClick(\"%s\")' value='Start'></td>\n",
                         (basClientObj->name ? basClientObj->name : ""));
         }
         else
         {
            /* SWBCACPE-64485: do not allow to start bas application rgclient or rg on WEB UI */
            n = snprintf(p, limit - p, "          <td><input type='button' disabled onClick='startClick(\"%s\")' value='Start'></td>\n",
                         (basClientObj->name ? basClientObj->name : ""));
         }
      }
      else
      {
         if (cmsUtl_strcmp(BAS_CLIENT_RG, basClientObj->name) != 0 &&
             cmsUtl_strcmp(BAS_CLIENT_RG_BDK, basClientObj->name) != 0)
         {
            n = snprintf(p, limit - p, "          <td><input type='button' onClick='stopClick(\"%s\")' value='Stop'></td>\n",
                         (basClientObj->name ? basClientObj->name : ""));
         }
         else
         {
            /* SWBCACPE-64485: do not allow to stop bas application rgclient or rg on WEB UI */
            n = snprintf(p, limit - p, "          <td><input type='button' disabled onClick='stopClick(\"%s\")' value='Stop'></td>\n",
                         (basClientObj->name ? basClientObj->name : ""));
         }
      }
      if (n < 0 || n >= limit - p) goto full; else p += n;

      if (cmsUtl_strcmp(BAS_CLIENT_RG, basClientObj->name) != 0 &&
          cmsUtl_strcmp(BAS_CLIENT_RG_BDK, basClientObj->name) != 0)
      {
         n = snprintf(p, limit - p, "          <td><input type='button' onClick='restartClick(\"%s\")' value='Restart'></td>\n",
                      (basClientObj->name ? basClientObj->name : ""));
      }
      else
      {
         /* SWBCACPE-64485: do not allow to restart bas application rgclient or rg on WEB UI */
         n = snprintf(p, limit - p, "          <td><input type='button' disabled onClick='restartClick(\"%s\")' value='Restart'></td>\n",
                      (basClientObj->name ? basClientObj->name : ""));
      }
      if (n < 0 || n >= limit - p) goto full; else p += n;

      n = snprintf(p, limit - p, "        </tr>\n");
      if (n < 0 || n >= limit - p) goto full; else p += n;

      cmsObj_free((void **) &basClientObj);
      basClientObj = NULL;
   }

   return;

full:
   cmsLog_error("cgiGetBasdClntTable: snprintf error or varValue full, stop processing");
   if (basClientObj != NULL)
   {
      cmsObj_free((void **) &basClientObj);
      basClientObj = NULL;
   }
}

/* cgiBasdClntConfig is called by do_cgi() in cgi_main.c after
 * basdInfo in glbWebVar are set with new values */
CmsRet cgiBasdClntConfig(void)
{
   CmsRet ret = CMSRET_SUCCESS;
   UBOOL8 found = FALSE;
   unsigned int num = 0;
   char name[BUFLEN_32]={0};
   char args[BUFLEN_256]={0};
   char info[BUFLEN_1024]={0};
   char *pToken = NULL;
   BasClientObject *basClientObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;

   cmsLog_debug("Basd Client Configuraton: info <%s>",
      glbWebVar.basdInfo);

   cmsUtl_strlcpy(info, glbWebVar.basdInfo, sizeof(info));

   for (pToken = strtok_new(info, "|");
        pToken != NULL;
        pToken = strtok_new(NULL, "|"))
   {
      switch (num)
      {
         // Name
         case 0:
            cmsUtl_strlcpy(name, pToken, sizeof(name));
            break;
         // Arguments
         case 1:
            cmsUtl_strlcpy(args, pToken, sizeof(args));
            break;
         default:
            break;
      }

      num++;
   }

   /* SWBCACPE-76970 / ID-16982: prevent web CGI from changing exeArgs
    * and triggering a restart for the protected rgclient/rg clients. */
   if (cmsUtl_strcmp(BAS_CLIENT_RG, name) == 0 ||
       cmsUtl_strcmp(BAS_CLIENT_RG_BDK, name) == 0)
   {
      cmsLog_error("Basd client name %s is not configurable via CGI.", name);
      return CMSRET_INVALID_ARGUMENTS;
   }

   /* get bas client that matches with its name */
   while (found == FALSE &&
          cmsObj_getNext(MDMOID_BAS_CLIENT, &iidStack,
                         (void **) &basClientObj) == CMSRET_SUCCESS)
   {
      if (cmsUtl_strcmp(name, basClientObj->name) == 0)
      {
         found = TRUE;

         /* set the ExeArgs would still trigger a restart
          * if the application's mode is enabled */
         if (cmsUtl_strcmp(basClientObj->exeArgs,args) != 0)
         {
            REPLACE_STRING_IF_NOT_EQUAL(basClientObj->exeArgs, args);
            basClientObj->restarting = TRUE;
         
            /* set the instance of bas client, restarting is a read only param */
            ret = cmsObj_setFlags(basClientObj, &iidStack, OSF_NO_ACCESSPERM_CHECK);
            if (ret != CMSRET_SUCCESS)
            {
               cmsLog_error("Cannot set ExeArgs for basd application name %s, ret %d.",
                            name, ret);
            }
         }
      }

      /* free the instance of bas client */
      cmsObj_free((void **) &basClientObj);
   }

   if (found == FALSE)
   {
      cmsLog_error("Basd client name %s cannot be found.", name);
      ret = CMSRET_OBJECT_NOT_FOUND;
   }

   cmsLog_debug("done, ret=%d", ret);

   return ret;
}

/* cgiBasdClntConfigState is called by do_cgi() in cgi_main.c after
 * basdInfo in glbWebVar are set with new values */
CmsRet cgiBasdClntConfigState(void)
{
   CmsRet ret = CMSRET_SUCCESS;
   UBOOL8 found = FALSE;
   unsigned int num = 0;
   char name[BUFLEN_32]={0};
   char info[BUFLEN_1024]={0};
   char *pToken = NULL;
   BasClientObject *basClientObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;

   cmsLog_debug("Basd Client: action <%s> name <%s>",
      glbWebVar.basdAction, glbWebVar.basdInfo);

   cmsUtl_strlcpy(info, glbWebVar.basdInfo, sizeof(info));

   for (pToken = strtok_new(info, "|");
        pToken != NULL;
        pToken = strtok_new(NULL, "|"))
   {
      switch (num)
      {
         // Name
         case 0:
            cmsUtl_strlcpy(name, pToken, sizeof(name));
            break;
         default:
            break;
      }

      num++;
   }

   /* get bas client that matches with its name */
   while (found == FALSE &&
          cmsObj_getNext(MDMOID_BAS_CLIENT, &iidStack,
                         (void **) &basClientObj) == CMSRET_SUCCESS)
   {
      if (cmsUtl_strcmp(name, basClientObj->name) == 0)
      {
         found = TRUE;

         if (strncmp(glbWebVar.basdAction, "start", sizeof(glbWebVar.basdAction)) == 0)
         {
            if (cmsUtl_strcmp(BAS_CLIENT_RG, name) != 0 &&
                cmsUtl_strcmp(BAS_CLIENT_RG_BDK, name) != 0)
            {
               /* Start client if it is stopped */
               if (basClientObj->enable == FALSE)
               {
                  basClientObj->restarting = FALSE;
                  basClientObj->enable = TRUE;

                  ret = cmsObj_setFlags(basClientObj, &iidStack, OSF_NO_ACCESSPERM_CHECK);
               }
            }
            else
            {
               /* SWBCACPE-64485: do not allow to start bas application rgclient and rg on WEB UI */
               cmsLog_error("Basd client name %s cannot be started.", name);
               ret = CMSRET_INVALID_ARGUMENTS;
            }
         }
         else if (strncmp(glbWebVar.basdAction, "stop", sizeof(glbWebVar.basdAction)) == 0)
         {
            if (cmsUtl_strcmp(BAS_CLIENT_RG, name) != 0 &&
                cmsUtl_strcmp(BAS_CLIENT_RG_BDK, name) != 0)
            {
               /* Stop client if it is running */
               if (basClientObj->enable == TRUE)
               {
                  basClientObj->restarting = FALSE;
                  basClientObj->enable = FALSE;

                  ret = cmsObj_setFlags(basClientObj, &iidStack, OSF_NO_ACCESSPERM_CHECK);
               }
            }
            else
            {
               /* SWBCACPE-64485: do not allow to stop bas application rgclient and rg on WEB UI */
               cmsLog_error("Basd client name %s cannot be stopped.", name);
               ret = CMSRET_INVALID_ARGUMENTS;
            }
         }
         else if (strncmp(glbWebVar.basdAction, "restart", sizeof(glbWebVar.basdAction)) == 0)
         {
            if (cmsUtl_strcmp(BAS_CLIENT_RG, name) != 0 &&
                cmsUtl_strcmp(BAS_CLIENT_RG_BDK, name) != 0)
            {
               basClientObj->restarting = TRUE;
               /* restart means the client is already running- restarting is a read-only param */
               ret = cmsObj_setFlags(basClientObj, &iidStack, OSF_NO_ACCESSPERM_CHECK);
            }
            else
            {
               /* SWBCACPE-64485: do not allow to restart bas application rgclient and rg on WEB UI */
               cmsLog_error("Basd client name %s cannot be restarted.", name);
               ret = CMSRET_INVALID_ARGUMENTS;
            }
         }
      }

      /* free the instance of bas client */
      cmsObj_free((void **) &basClientObj);
   }

   if (found == FALSE)
   {
      cmsLog_error("Basd client name %s cannot be found.", name);
      ret = CMSRET_OBJECT_NOT_FOUND;
   }

   cmsLog_debug("done, ret=%d", ret);

   return ret;
}

#endif   /* SUPPORT_BAS2 */

#endif   /* DMP_X_BROADCOM_COM_BASD_1 */
