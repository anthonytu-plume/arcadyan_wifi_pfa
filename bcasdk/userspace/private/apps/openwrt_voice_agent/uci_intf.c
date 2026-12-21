/***********************************************************************
<:copyright-BRCM:2020:proprietary:voice

   Copyright (c) 2020 Broadcom 
   All Rights Reserved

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
************************************************************************/
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>

#include <bcm_zbus_intf.h>
#include <uci.h>

#include "bcm_ulog.h"
#include "ucimdm.h"
#include "ucimdm_mapping.h"
#include "uci_intf.h"

extern struct voice_info *g_metadata;

struct uci_section_type_list {
	unsigned int idx;
	const char *type;
	struct uci_section_type_list *next;
};

static struct uci_section_type_list *type_list = NULL;
static char *typestr = NULL;
const char *cur_section_ref = NULL;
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
      bcmuLog_error("uci_lookup_ptr(): Not found!\n");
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

   bcmuLog_notice("uci commited!\n");
   return ret;
}

int uci_cfg_import( struct uci_package *pkg )
{
    int ret = 0;
    char tmp[256];
    char path[1024];
    char *value = NULL;
    char *p = NULL;
    struct uci_ptr ptr;
    struct uci_mdm_mapping_table *map_table;
    struct uci_section *s;

    if( pkg == NULL )
    {
        bcmuLog_error("pkg is NULL");
        return -1;
    }
    else if( g_metadata== NULL || g_metadata->uci_mdm_table == NULL ||
            g_metadata->numParams <= 0 )
    {
        bcmuLog_error("uci_mdm_mapping_table is empty");
        return -1;
    }
    else if( uci_ctx == NULL)
    {
        bcmuLog_error("uci_ctx is NULL");
        return -1;
    }
    else
    {
        bcmuLog_debug("Enter ====>");
    }

    /*
     * create global section
     */
    if(uci_add_section(uci_ctx, pkg, "global", &s))
    {
        bcmuLog_error("add global section error");
    }

    /*
     * create service section
     */
    for( int i = 0; i < g_metadata->numSipNetwork; i++ )
    {
        if(uci_add_section(uci_ctx, pkg, "service", &s))
        {
            bcmuLog_error("add @service[%d] section error", i);
        }
    }

    /*
     * create account section
     */
    for( int i = 0; i < g_metadata->numSipClient; i++ )
    {
        if(uci_add_section(uci_ctx, pkg, "account", &s))
        {
            bcmuLog_error("add @account[%d] section error", i);
        }
    }

    for( int i = 0; i < g_metadata->numParams; i++ )
    {
        map_table = &(g_metadata->uci_mdm_table[i]);
        if(map_table->uci_path != NULL)
        {
            /* create tmp string because parsing will modify it */
            memset(tmp, 0, sizeof(tmp));
            strcpy(tmp, (const char *)map_table->uci_value);

            if( strlen(tmp) == 0 ) /* empty is valid value*/
            {
                snprintf(tmp, sizeof(tmp), " ");
            }

            value = tmp;

            /* special dealing with value string contains ','; this
             * indicates that we need to add_list
             */
            bool islist = false;
            p = strchr( value, ',');
            while(p != NULL)
            {
                *p = 0;
                /* uci_parse_str() will modifiy path string, so we
                 * can't use uci_path directly
                 */
                memset(path, 0, sizeof(path));
                snprintf(path,sizeof(path), "%s=%s", map_table->uci_path, value);
                bcmuLog_debug( "adding list option(%s)", path);
                if( uci_parse_ptr( uci_ctx, &ptr, path ) || 
                        uci_add_list( uci_ctx, &ptr ))
                {
                    bcmuLog_error(" add option (%s) error", path );
                }
                value = p+1;
                p = strchr( value, ',');
                islist = true;
            }

            memset(path, 0, sizeof(path));
            snprintf(path, sizeof(path), "%s=%s", map_table->uci_path, value);
            bcmuLog_debug( "adding option (%s)", path);
            if( uci_parse_ptr(uci_ctx, &ptr, path ) ||
                   (islist ? uci_add_list( uci_ctx, &ptr ) : uci_set(uci_ctx, &ptr)))
            {
                bcmuLog_error(" adding option (%s) error", path );
            }
        }
    }
    return ret;
}

int uci_cfg_clear( void )
{
    FILE *fd = NULL;

    fd = fopen(VOICE_CONFIG_PATH, "w");
    if( fd == NULL )
    {
        bcmuLog_error("can not open /etc/config/voice file");
        return -1;
    }

    /* set voice package without sections */
    fprintf( fd, "package voice\n");

    fclose(fd);

    return 0;
}

#ifdef VOICE_AGENT_DEBUG
void print_option(struct uci_option *o)
{
   bool sep = false;
   char tmp[256];
   int  i = 0;
   struct uci_element *e = NULL;
   char *space;

   switch(o->type)
   {
      case UCI_TYPE_STRING:
         printf("%s : %s\n", o->e.name,o->v.string);
         break;

      case UCI_TYPE_LIST:
         memset(tmp, 0, sizeof(tmp));
		 uci_foreach_element(&o->v.list, e) {
			snprintf(&tmp[i], sizeof(tmp) - i, "%s", (sep ? "," : ""));
            i = strlen(tmp);
			space = strpbrk(e->name, " \t\r\n");
			if (!space)
				snprintf(&tmp[i], (sizeof(tmp)-i), "%s", e->name);

			sep = true;
            i = strlen(tmp);
		 }
		 bcmuLog_error("%s\n", tmp);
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
   //struct uci_element *e1 = NULL;
   //char *tmp;
   //const char *value;

   if (!pkg_name)
   {
      return;
   }

   uci_ctx = uci_alloc_context();
   
   if (UCI_OK != uci_load(uci_ctx, pkg_name, &pkg))
       goto cleanup;

   //if(pkg->path)
   //   printf("pkg->path is %s.\n", pkg->path);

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
#endif

void uci_reset_section_list(void)
{
	struct uci_section_type_list *ti;

	while (type_list != NULL) {
			ti = type_list;
			type_list = type_list->next;
			free(ti);
	}
	if (typestr) {
		free(typestr);
		typestr = NULL;
	}
	cur_section_ref = NULL;
}

char *uci_section_to_string(struct uci_section *s)
{
	struct uci_section_type_list *ti = type_list;
	char *ret;
	int maxlen;

	/* look up in section type list */
	while (ti) {
		if (strcmp(ti->type, s->type) == 0)
			break;
		ti = ti->next;
	}
	if (!ti) {
		ti = malloc(sizeof(struct uci_section_type_list));
		if (!ti)
			return NULL;
		memset(ti, 0, sizeof(struct uci_section_type_list));
		ti->next = type_list;
		type_list = ti;
		ti->type = s->type;
	}

	if (s->anonymous) {
		maxlen = strlen(s->type) + 1 + 2 + 10 + 1;
		if (!typestr) {
			typestr = malloc(maxlen);
			if (!typestr)
				return NULL;
		} else {
			void *p = realloc(typestr, maxlen);
			if (!p) {
				free(typestr);
				return NULL;
			}

			typestr = p;
		}

		if (typestr)
			sprintf(typestr, "@%s[%d]", ti->type, ti->idx);

		ret = typestr;
	} else {
		ret = s->e.name;
	}

	ti->idx++;

	return ret;
}

static void uci_option_value_to_string(struct uci_option *o, char *value)
{
	struct uci_element *e;
	bool sep = false;
	char *space;
    char tmp[128];
    char delimiter[] = ",";

    memset(tmp, 0, sizeof(tmp));

	switch(o->type) {
	case UCI_TYPE_STRING:
        sprintf(value, "%s", o->v.string);
		break;
	case UCI_TYPE_LIST:
		uci_foreach_element(&o->v.list, e) {
			strcat( value, (sep ? delimiter : ""));
			space = strpbrk(e->name, " \t\r\n");
			if (!space)
            {
				snprintf(tmp, sizeof(tmp), "%s", e->name);
                strcat(value, tmp);
            }

			sep = true;
		}
		break;
	default:
		bcmuLog_error("unknown option type");
		break;
	}
}

int uci_option_to_name_value(struct uci_option *o, char *name, char *value)
{
    sprintf(name, "%s.%s.%s", o->section->package->e.name,
            (cur_section_ref ? cur_section_ref : o->section->e.name),
            o->e.name);

    uci_option_value_to_string( o, value );

    bcmuLog_debug("uci option (%s=%s)", name, value);

    return 0;
}
