/***********************************************************************
 *
 *  Copyright (c) 2020  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2020:proprietary:standard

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
#include <unistd.h>
#include <uci.h>

#include "bcm_ulog.h"

struct uci_context *uci_ctx = NULL;

int uci_cfg_init(struct uci_package **pkg, char *pkg_name)
{
   int ret = 0;

   bcmuLog_debug("Enter----> \n");

   if (!pkg_name)
   {
      return -1;
   }

   if (!uci_ctx)
   {
      uci_ctx = uci_alloc_context();
   }
   else
   {
      bcmuLog_error("uci_ctx is initialized, you probably need to call config_deinit() first!\n");
      return -1;
   }

   if (UCI_OK != uci_load(uci_ctx, pkg_name, pkg))
   {
      uci_perror(uci_ctx, "uci_load() returns error");
      uci_free_context(uci_ctx);
      uci_ctx = NULL;
      ret = -1;
   }

   return ret;
}

void uci_cfg_deinit(struct uci_package *pkg)
{
   bcmuLog_debug("Enter----> \n");

   if (uci_ctx)
   {
      if (pkg)
      {
         int ret;
         // release pkg
         ret = uci_unload(uci_ctx, pkg);
         bcmuLog_debug("#### uci_unload() return %d ####\n", ret);
      }
      uci_free_context(uci_ctx);
      uci_ctx = NULL;
   }
}

int uci_cfg_get(struct uci_package *pkg, char *section, char *option, char *value, int len)
{
   int ret = 0;
   struct uci_ptr ptr = {0};

   bcmuLog_debug("Enter----> \n");

   if (!value)
   {
      bcmuLog_error("value buffer is NULL!\n");
      return -1;
   }

   if (!pkg)
   {
      bcmuLog_error("pkg is not initialized!\n");
      return -1;
   }
   ptr.package = pkg->e.name;

   if (!section)
   {
      bcmuLog_error("section is NULL!\n");
      return -1;
   }
   ptr.section = section;

   if (!option)
   {
      bcmuLog_error("option is NULL!\n");
      return -1;
   }
   ptr.option = option;

   ret = uci_lookup_ptr(uci_ctx, &ptr, NULL, true);

   if(ret != UCI_OK || !(ptr.flags & UCI_LOOKUP_COMPLETE))
   {
      bcmuLog_error("uci_lookup_ptr(): Not found!, package=%s, section=%s, option=%s, "
        "flags=0x%x, ret=%d\n",
        ptr.package, ptr.section, ptr.option, ptr.flags, ret);
      return -1;
   }

   switch (ptr.last->type)
   {
      case UCI_TYPE_PACKAGE:
            bcmuLog_error("couldn't find section!\n");
            break;

      case UCI_TYPE_SECTION:
            bcmuLog_error("couldn't find option!\n");
            break;

      case UCI_TYPE_OPTION:
            // only handle sting type now
            if (ptr.o && ptr.o->type == UCI_TYPE_STRING)
            {
               strncpy(value, ptr.o->v.string, len);
               value[len-1] = '\0';
            }
            break;

      default:
            break;
   }
   return ret;
}

int uci_cfg_set(struct uci_package *pkg, char *section, char *option, char *value)
{
   struct uci_ptr ptr = {0};

   bcmuLog_debug("Enter----> \n");

   if (!pkg)
   {
      bcmuLog_error("pkg is not initialized!\n");
      return -1;
   }
   ptr.package = pkg->e.name;

   if (!section)
   {
      bcmuLog_error("section is NULL!\n");
      return -1;
   }
   ptr.section = section;

   if (!option)
   {
      bcmuLog_error("option is NULL!\n");
      return -1;
   }
   ptr.option = option;

   if (value != NULL)
   {
      ptr.value = value;
      if (uci_set(uci_ctx, &ptr) != UCI_OK)
      {
         uci_perror(uci_ctx, "uci_set() returns error");
         return -1;
      }
      bcmuLog_debug("successful to uci_set!\n");
   }

   return 0;
}

int uci_cfg_check_and_add_section(struct uci_package *pkg, char *section)
{
   int ret = 0;
   struct uci_ptr ptr = {0};

   bcmuLog_debug("Enter----> \n");

   if (!pkg)
   {
      bcmuLog_error("pkg is not initialized!\n");
      return -1;
   }

   if (!section)
   {
      bcmuLog_error("section is NULL!\n");
      return -1;
   }

   ptr.package = pkg->e.name;
   ptr.section = section;
   ptr.value = section;

   ret = uci_lookup_ptr(uci_ctx, &ptr, NULL, true);
   if ((ret == UCI_OK) && (ptr.flags & UCI_LOOKUP_COMPLETE))
   {
      // Do not add the section if it already exists.
      bcmuLog_notice("Found section %s\n", section);
      return 0;
   }

   ret = uci_set(uci_ctx, &ptr);
   if (ret != UCI_OK)
   {
      uci_perror(uci_ctx, "uci_set() returns error");
      return -1;
   }

   return ret;
}

int uci_cfg_commit(struct uci_package **pkg)
{
   int ret = 0;

   bcmuLog_debug("Enter----> \n");

   if (!*pkg)
   {
      bcmuLog_error("pkg is not initialized!\n");
      return -1;
   }

   ret = uci_commit(uci_ctx, pkg, false);
   if (ret != UCI_OK)
   {
      uci_perror(uci_ctx, "uci_commit() returns error");
      ret = -1;
   }

   bcmuLog_debug("commited!!\n");

   return ret;
}

static void print_option(struct uci_option *o)
{
   switch(o->type)
   {
      case UCI_TYPE_STRING:
         printf("%s : %s\n", o->e.name,o->v.string);
         break;

      case UCI_TYPE_LIST:
         printf("Not yet handled!!\n");
         break;

      default:
         printf("\n");
         break;
   }
}

/* display uci config for a specified package */
void show_pkg_config(char *pkg_name)
{
   struct uci_package *pkg = NULL;
   struct uci_element *e = NULL;

   if (!pkg_name)
   {
      return;
   }

   uci_ctx = uci_alloc_context();

   if (UCI_OK != uci_load(uci_ctx, pkg_name, &pkg))
       goto cleanup;

   // go through each section
   uci_foreach_element(&pkg->sections, e)
   {
      struct uci_section *s = uci_to_section(e);
      struct uci_element *e1 = NULL;

      printf("==========================================\n");
      printf("Section \"%s\", (type=%s)\n", s->e.name, s->type);
      printf("==========================================\n");

      // go through each option
      uci_foreach_element(&s->options, e1)
      {
         print_option(uci_to_option(e1));
      }
      printf("==========================================\n\n");
   }

   // release pkg
   uci_unload(uci_ctx, pkg);

cleanup:
   uci_free_context(uci_ctx);
   uci_ctx = NULL;
}
