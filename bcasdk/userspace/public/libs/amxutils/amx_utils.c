/****************************************************************************
**
   <:copyright-BRCM:2025:DUAL/GPL:standard

      Copyright (c) 2025 Broadcom
      All Rights Reserved

   Unless you and Broadcom execute a separate written software license
   agreement governing use of this software, this software is licensed
   to you under the terms of the GNU General Public License version 2
   (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
   with the following added to such license:

      As a special exception, the copyright holders of this software give
      you permission to link this software with independent modules, and
      to copy and distribute the resulting executable under terms of your
      choice, provided that you also meet, for each linked independent
      module, the terms and conditions of the license of that module.
      An independent module is a module which is not derived from this
      software.  The special exception does not apply to any modifications
      of the software.

   Not withstanding the above, under no circumstances may you combine
   this software in any way with any other Broadcom software provided
   under a license other than the GPL, without Broadcom's express prior
   written consent.

   :>
**
****************************************************************************/
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <sys/sysinfo.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#include "amx_utils.h"
#include <debug/sahtrace.h>

/**
 * @brief Get the uint32 value of an object parameter
 * 
 * @param object The object to get the parameter value from
 * @param name The name of the parameter to get the value of
 * @param pval The pointer to store the value of the parameter
 * @return int The status of the operation: 0: success, -1: failure 
 */
int amxutil_object_get_uint32(const amxd_object_t* object, const char* name, uint32_t* pval)
{
	int ret = -1;
	const amxc_var_t* var = NULL;

	when_null(object, exit);
	when_str_empty(name, exit);
	when_null(pval, exit);

	var = amxd_object_get_param_value(object, name);
	if(var != NULL) {
		*pval = amxc_var_constcast(uint32_t, var);
		ret = 0;
	}

exit:
	return ret;
}

/**
 * @brief Get the int32 value of an object parameter
 * 
 * @param object The object to get the parameter value from
 * @param name The name of the parameter to get the value of
* @param pval The pointer to store the value of the parameter
 * @return int The status of the operation: 0: success, -1: failure 
 */
int amxutil_object_get_int32(const amxd_object_t* object, const char* name, int32_t* pval)
{
   int ret = -1;
   const amxc_var_t* var = NULL;

   when_null(object, exit);
   when_str_empty(name, exit);
   when_null(pval, exit);

   var = amxd_object_get_param_value(object, name);
   if(var != NULL) {
      *pval = amxc_var_constcast(int32_t, var);
      ret = 0;
   }

exit:
   return ret;
}

/**
 * @brief Get the string value of an object parameter
 * 
 * @param object The object to get the parameter value from
 * @param name The name of the parameter to get the value of
 * @return const char* The value of the parameter
 * The caller no need to free the returned string.
 */
const char* amxutil_object_get_string(const amxd_object_t* object, const char* name)
{
   const char* ret = NULL;
   const amxc_var_t* var = NULL;

   when_null(object, exit);
   when_str_empty(name, exit);

   var = amxd_object_get_param_value(object, name);
   if(var != NULL) {
      ret = amxc_var_constcast(cstring_t, var);
   }

exit:
   return ret;
}

/**
 * @brief Get the bool value of an object parameter
 * 
 * @param object The object to get the parameter value from
 * @param name The name of the parameter to get the value of
 * @param pval The pointer to store the value of the parameter
 * @return int The status of the operation: 0: success, -1: failure 
 */
int amxutil_object_get_bool(const amxd_object_t* object, const char* name, bool* pval)
{
   int ret = -1;
   const amxc_var_t* var = NULL;

   when_null(object, exit);
   when_str_empty(name, exit);
   when_null(pval, exit);

   var = amxd_object_get_param_value(object, name);
   if(var != NULL) {
      *pval = amxc_var_constcast(bool, var);
      ret = 0;
   }

exit:
   return ret;
}

int amxutil_object_set_bool(const amxd_object_t* object, const char* param, bool value, amxd_dm_t* const dm)
{
	amxd_trans_t transaction;
   int ret = -1;

   amxd_trans_init(&transaction);

	when_null(object, exit);
	when_null(param, exit);
	when_null(dm, exit);
	
	amxd_trans_set_attr(&transaction, amxd_tattr_change_ro, true);
	amxd_status_t rc = amxd_trans_select_object(&transaction, object);
	when_false(rc == amxd_status_ok, exit);

	amxd_trans_set_value(bool, &transaction, param, value);
	rc = amxd_trans_apply(&transaction, dm);
   when_false(rc == amxd_status_ok, exit);

   ret = 0;

exit:
	amxd_trans_clean(&transaction);
	return ret;
}

int amxutil_object_set_string(const amxd_object_t* object, const char* param, const char* value, amxd_dm_t* const dm)
{
	amxd_trans_t transaction;
   int ret = -1;

   amxd_trans_init(&transaction);

	when_null(object, exit);
	when_null(param, exit);
   when_null(value, exit);
	when_null(dm, exit);
	
	amxd_trans_set_attr(&transaction, amxd_tattr_change_ro, true);
	amxd_status_t rc = amxd_trans_select_object(&transaction, object);
	when_false(rc == amxd_status_ok, exit);

	amxd_trans_set_value(cstring_t, &transaction, param, value);
	rc = amxd_trans_apply(&transaction, dm);
   when_false(rc == amxd_status_ok, exit);

   ret = 0;

exit:
	amxd_trans_clean(&transaction);
	return ret;
}

/**
 * @brief Update an object by the transaction with a set of parameters
 * 
 * @param object The object to update
 * @param params The parameters to update the object with
 * @param dm The data model to update the object in
 * @return amxd_status_t The status of the update
 */
amxd_status_t amxutil_object_update(const amxd_object_t* object, const amxc_var_t* params, amxd_dm_t* const dm)
{
   amxd_status_t ret = amxd_status_invalid_arg;
   amxd_trans_t transaction;

   amxd_trans_init(&transaction);

   when_null(object, exit);
   when_null(params, exit);
   when_null(dm, exit);
   if (amxc_var_type_of(params) != AMXC_VAR_ID_HTABLE) {
      ret = amxd_status_invalid_type;
      goto exit;
   }

   amxd_trans_set_attr(&transaction, amxd_tattr_change_ro, true);
   ret = amxd_trans_select_object(&transaction, object);
   when_false(ret == amxd_status_ok, exit);

   const char* key;
   amxc_var_for_each(var, params) {
      key = amxc_var_key(var);
      if (amxd_object_get_param_value(object, key)) {
         ret = amxd_trans_set_param(&transaction, key, var);
         if (ret != amxd_status_ok) {
            goto exit;
         }
      }
   }

   ret = amxd_trans_apply(&transaction, dm);

exit:
   amxd_trans_clean(&transaction);
   return ret;
}

/**
 * @brief Add an instance to a template object
 * 
 * @param template_object The template object to add the instance to
 * @param instance_index The index of the instance to add. it is 0-based index.
 *                        if it is not 0, the instance will be added to the end of the template.
 * @param params The parameters to add to the new instance
 * @param dm The data model to add the new instance to
 * @return amxd_status_t The status of the add new instance
 */
amxd_status_t amxutil_object_add_instance(amxd_object_t* template_object, uint32_t instance_index, const amxc_var_t* params, amxd_dm_t* const dm)
{
   amxd_status_t ret = amxd_status_invalid_arg;
   amxd_trans_t transaction;

   amxd_trans_init(&transaction);

   when_null(template_object, exit);
   when_false(amxd_object_get_type(template_object) == amxd_object_template, exit);
   when_null(params, exit);
   when_false(amxc_var_type_of(params) == AMXC_VAR_ID_HTABLE, exit);
   when_null(dm, exit);

   amxd_trans_set_attr(&transaction, amxd_tattr_change_ro, true);
   ret = amxd_trans_select_object(&transaction, template_object);
   when_failed(ret, exit);
   ret = amxd_trans_add_inst(&transaction, instance_index, NULL);
   when_failed(ret, exit);

   amxc_var_for_each(var, params) {
      const char* key = amxc_var_key(var);
      ret = amxd_trans_set_param(&transaction, key, var);
      when_false(ret == amxd_status_ok, exit);
   }

   ret = amxd_trans_apply(&transaction, dm);


exit:
   amxd_trans_clean(&transaction);
   return ret;
}

/**
 * @brief Delete an instance from a template object by a transaction
 * 
 * @param instance_object The instance object to delete
 * @param dm The data model to delete the instance from
 * @return amxd_status_t The status of the delete operation
 * It is not recommended to use this function in amxd_object_iterate loop
 */
amxd_status_t amxutil_object_delete_instance(const amxd_object_t* instance_object, amxd_dm_t* const dm)
{
   amxd_status_t status = amxd_status_invalid_arg;
   amxd_trans_t transaction;
   amxd_object_t* template_object = NULL;
   uint32_t instance_index = 0;

   amxd_trans_init(&transaction);

   when_null(instance_object, exit);
   when_false(amxd_object_get_type(instance_object) == amxd_object_instance, exit);
   when_null(dm, exit);

   template_object = amxd_object_get_parent(instance_object);
   when_null(template_object, exit);

   amxd_trans_set_attr(&transaction, amxd_tattr_change_ro, true);
   status = amxd_trans_select_object(&transaction, template_object);
   when_false(status == amxd_status_ok, exit);

   instance_index = amxd_object_get_index(instance_object);
   status = amxd_trans_del_inst(&transaction, instance_index, NULL);
   when_false(status == amxd_status_ok, exit);

   status = amxd_trans_apply(&transaction, dm);

exit:
   amxd_trans_clean(&transaction);
   return status;
}

/**
 * @brief Convert a fullpath such as "Device.WiFi.AccessPoint.1.AssociatedDevice.2." to 
 * a generic path "Device.WiFi.AccessPoint.x.AssociatedDevice."
 * 
 * @param fullpath The fullpath to convert
 * @param generic_path The generic path to store the result
 * @return amxd_status_t The status of the conversion
 */
amxd_status_t amxutil_fullpath_to_genericpath(const char* fullpath, amxc_string_t* generic_path)
{
   amxd_status_t status = amxd_status_invalid_arg;
   amxc_llist_t list;
   amxc_string_t input;

   amxc_llist_init(&list);
   amxc_string_init(&input, 64);

   when_null(fullpath, exit);
   when_null(generic_path, exit);

   amxc_string_set(&input, fullpath);
   if(AMXC_STRING_SPLIT_OK != amxc_string_split_to_llist(&input, &list, '.')) {
      goto exit;
   }

   /* Remove the last elem from 'list' if it's numeric */
   amxc_llist_it_t* last_it = amxc_llist_get_last(&list);
   when_null(last_it, exit);
   amxc_string_t* const last_elem = amxc_string_from_llist_it(last_it);
   if(amxc_string_is_numeric(last_elem)) {
      amxc_llist_take_last(&list);
      amxc_string_list_it_free(last_it);
   }
   amxc_llist_iterate(it, &list) {
      amxc_string_t* part = amxc_string_from_llist_it(it);
      if(amxc_string_is_numeric(part)) {
         amxc_string_set(part, "x");
      }
   }

   if(amxc_string_join_llist(generic_path, &list, '.') != 0) {
      status = amxd_status_unknown_error;
      goto exit;
   }

   status = amxd_status_ok;

exit:
   amxc_llist_clean(&list, amxc_string_list_it_free);
   amxc_string_clean(&input);
   return status;
}

/**
 * @brief Get the number of keys in a composite variable with type of AMXC_VAR_ID_HTABLE or AMXC_VAR_ID_LIST
 * 
 * @param composite_var The variable to get the number of keys from
 * @return uint32_t The number of keys
 */
uint32_t amxutil_get_number_of_keys(const amxc_var_t* composite_var)
{
   uint32_t nbr = 0;

   if (composite_var && ((amxc_var_type_of(composite_var) == AMXC_VAR_ID_HTABLE) || (amxc_var_type_of(composite_var) == AMXC_VAR_ID_LIST))) {
      amxc_var_for_each(var, composite_var) {
         nbr++;
      }
   }

   return nbr;
}

/**
 * @brief Check if a key is in a string list
 * 
 * @param key The key to check
 * @param string_list The string list to check the key in
 * @return bool True if the key is in the list, false otherwise
 */
bool amxutil_is_key_in_string_list(const char* key, const amxc_var_t* string_list)
{
   if (!key || !string_list || (amxc_var_type_of(string_list) != AMXC_VAR_ID_LIST)) {
      return false;
   }

   amxc_var_for_each(var, string_list) {
      const char* k = amxc_var_constcast(cstring_t, var);
      if (k && (strcmp(k, key) == 0)) {
         return true;
      }
   }

   return false;
}

/**
 * @brief Dump a variable to the trace log
 * 
 * @param var The variable to dump
 * @param ME The module name
 */
void amxutil_dump_var(const amxc_var_t* var, const char* me)
{
   if (var && me) {
      if (sahTraceLevel() >= 450) {
         sah_trace_type type = sahTraceType();
         if (type == TRACE_TYPE_STDOUT || type == TRACE_TYPE_STDERR) {
            amxc_var_dump(var, 1);
         } else {
            const char* v_str = amxc_var_dyncast(cstring_t, var); 
            if (v_str) {
               SAH_TRACEZ_INFO(me, "%s", v_str);
               free((void*)v_str);
            }
         }
      }
   }
}

/**
 * @brief Get the system uptime in seconds
 * 
 * @return uint32_t The system uptime in seconds
 */
uint32_t amxutil_get_system_uptime(void)
{
   uint32_t uptime = 0;
   struct sysinfo sys_info;

   if (sysinfo(&sys_info) == 0) {
      uptime = sys_info.uptime;
   }

   return uptime;
}

#define CONFIG_ROOT "/data/config"

/**
 * @brief Get the system uptime in seconds
 * 
 */
void amxutil_restore_default(void)
{
   struct stat statbuf;

   /* Check if /data/config is a directory, if yes, delete all its subdirectories */
   if (stat(CONFIG_ROOT, &statbuf) == 0 && S_ISDIR(statbuf.st_mode))
   {
      DIR *dir = opendir(CONFIG_ROOT);
      if (dir != NULL)
      {
         struct dirent *entry;
         while ((entry = readdir(dir)) != NULL)
         {
            if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0)
            {
                char filePath[NAME_MAX+20] = {0};

                snprintf(filePath, sizeof(filePath), CONFIG_ROOT"/%s", entry->d_name);
                if (stat(filePath, &statbuf) == 0 && S_ISDIR(statbuf.st_mode))
                {
                   char cmd_buf[sizeof(filePath) + 16];
                   snprintf(cmd_buf, sizeof(cmd_buf), "rm -rf %s", filePath);
                   (void)system(cmd_buf);
                }
             }
          }
          closedir(dir);
       }
   }
}
