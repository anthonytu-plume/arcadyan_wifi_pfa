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
#ifndef __AMX_UTILS_H__
#define __AMX_UTILS_H__

#include <amxc/amxc.h>
#include <amxc/amxc_macros.h>
#include <amxp/amxp.h>
#include <amxd/amxd_dm.h>
#include <amxd/amxd_object.h>
#include <amxd/amxd_transaction.h>

#ifndef ARRAY_SIZE
#define ARRAY_SIZE(arr) (sizeof(arr) / sizeof((arr)[0]))
#endif

/**
 * @brief Get the uint32 value of an object parameter
 * 
 * @param object The object to get the parameter value from
 * @param name The name of the parameter to get the value of
 * @param pval The pointer to store the value of the parameter
 * @return int The status of the operation: 0: success, -1: failure 
 */
int amxutil_object_get_uint32(const amxd_object_t* object, const char* name, uint32_t* pval);

/**
 * @brief Get the int32 value of an object parameter
 * 
 * @param object The object to get the parameter value from
 * @param name The name of the parameter to get the value of
* @param pval The pointer to store the value of the parameter
 * @return int The status of the operation: 0: success, -1: failure 
 */
int amxutil_object_get_int32(const amxd_object_t* object, const char* name, int32_t* pval);

/**
 * @brief Get the string value of an object parameter
 * 
 * @param object The object to get the parameter value from
 * @param name The name of the parameter to get the value of
 * @return const char* The value of the parameter
 * The caller no need to free the returned string.
 */
const char* amxutil_object_get_string(const amxd_object_t* object, const char* name);

/**
 * @brief Get the bool value of an object parameter
 * 
 * @param object The object to get the parameter value from
 * @param name The name of the parameter to get the value of
 * @param pval The pointer to store the value of the parameter
 * @return int The status of the operation: 0: success, -1: failure 
 */
int amxutil_object_get_bool(const amxd_object_t* object, const char* name, bool* pval);

int amxutil_object_set_bool(const amxd_object_t* object, const char* param, bool value, amxd_dm_t* const dm);

int amxutil_object_set_string(const amxd_object_t* object, const char* param, const char* value, amxd_dm_t* const dm);

/**
 * @brief Update an object by the transaction with a set of parameters
 * 
 * @param object The object to update
 * @param params The parameters to update the object with
 * @param dm The data model to update the object in
 * @return amxd_status_t The status of the update
 */
amxd_status_t amxutil_object_update(const amxd_object_t* object, const amxc_var_t* params, amxd_dm_t* const dm);

/**
 * @brief Add an instance to a template object
 * 
 * @param template_object The template object to add the instance to
 * @param instance_index The index of the instance to add. it is 0-based index.
 *                        if it is 0, the instance will be added to the end of the template.
 * @param params The parameters to add to the new instance
 * @param dm The data model to add the new instance to
 * @return amxd_status_t The status of the add new instance
 */
amxd_status_t amxutil_object_add_instance(amxd_object_t* template_object, uint32_t instance_index, const amxc_var_t* params, amxd_dm_t* const dm);

/**
 * @brief Delete an instance from a template object
 * 
 * @param instance_object The instance object to delete
 * @param dm The data model to delete the instance from
 * @return amxd_status_t The status of the delete operation
 */
amxd_status_t amxutil_object_delete_instance(const amxd_object_t* instance_object, amxd_dm_t* const dm);

 /**
 * @brief Convert a fullpath such as "Device.WiFi.AccessPoint.1.AssociatedDevice.2." to 
 * a generic path "Device.WiFi.AccessPoint.x.AssociatedDevice."
 * 
 * @param fullpath The fullpath to convert
 * @param generic_path The generic path to store the result
 * @return amxd_status_t The status of the conversion
 */
amxd_status_t amxutil_fullpath_to_genericpath(const char* fullpath, amxc_string_t* generic_path);

/**
 * @brief Get the number of keys in a variable with type of AMXC_VAR_ID_HTABLE or AMXC_VAR_ID_LIST
 * 
 * @param vars The variable to get the number of keys from
 * @return uint32_t The number of keys
 */
uint32_t amxutil_get_number_of_keys(const amxc_var_t* vars);

/**
 * @brief Check if a key is in a string list
 * 
 * @param key The key to check
 * @param string_list The string list to check the key in
 * @return bool True if the key is in the list, false otherwise
 */
bool amxutil_is_key_in_string_list(const char* key, const amxc_var_t* string_list);

/**
 * @brief Get the system uptime in seconds
 * 
 * @return uint32_t The system uptime in seconds
 */
uint32_t amxutil_get_system_uptime(void);

/**
 * @brief Dump a variable to the trace log
 * 
 * @param var The variable to dump
 * @param ME The module name
 */
void amxutil_dump_var(const amxc_var_t* var, const char* me);


/**
 * @brief Remove all configuration in /data/config
 *
 */
void amxutil_restore_default(void);

/* utility macros */
#ifndef string_is_empty
#define string_is_empty(s) (!s || !*s)
#endif

 #endif
