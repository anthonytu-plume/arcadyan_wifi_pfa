/***********************************************************************
 *
 *  Copyright (c) 2023  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2023:proprietary:standard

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
#include "wbd_dataelms_jsonc_utils.h"

json_object* Create_JSON_Obj(enum json_type o_type, void* val_ptr, unsigned int val_len)
{
	//int ret = RET_FAIL;

	json_object* val_obj = NULL;
	switch (o_type)
	{
		case json_type_boolean:
			val_obj = json_object_new_boolean(*(unsigned char *)val_ptr);
			break;
		case json_type_double:
			val_obj = json_object_new_double(*(double *)val_ptr);
			break;
		case json_type_int:
			if (val_len > sizeof(int32_t))
				val_obj = json_object_new_int64(*(int64_t *)val_ptr);
			else
				val_obj = json_object_new_int(*(int32_t *)val_ptr);
			break;

		case json_type_string:
			val_obj = json_object_new_string((const char *)val_ptr);
			break;
		case json_type_object:
			val_obj = json_object_new_object();
			break;
		case json_type_array:
			val_obj = json_object_new_array();
			break;
		case json_type_null:
//			val_obj = json_object_new_object();
//			if (val_obj)
//				val_obj->o_type = o_type;
			break;
	}

	return val_obj;
}

json_object* Create_JSON_Array(void)
{
	return Create_JSON_Obj(json_type_array, NULL, 0);
}

json_object* Create_JSON_Object(void)
{
	return Create_JSON_Obj(json_type_object, NULL, 0);
}

int Add_JSON_obj(struct json_object* parent_obj, enum json_type o_type,
		const char *key, void* val_ptr, unsigned int val_len, json_object** out_obj)
{
	int ret = RET_FAIL;
	json_object* val_obj = NULL;

	if (parent_obj && key)
	{
		val_obj = Create_JSON_Obj(o_type, val_ptr, val_len);

		if (val_obj || o_type == json_type_null)
		{
			//Bind key : val with parent
			//Append_JSON_Object(parent_obj, key, val_obj);
			json_object_object_add(parent_obj, key, val_obj);

			if (out_obj)
				*out_obj = val_obj;
		} else
		{
			printf("Create JSON val obj for key:%s fail!\n", key);
		}
	}

	return ret;
}

int Append_JSON_Null(struct json_object* parent_obj, const char *key)
{
	int ret = RET_FAIL;
	ret = Add_JSON_obj(parent_obj, json_type_null, key, NULL, -1, NULL);
	return ret;
}

int Append_JSON_Object(struct json_object* parent_obj, const char *key, json_object* val_obj)
{
	int ret = RET_FAIL;
	if (!val_obj)
	{
		ret = Append_JSON_Null(parent_obj, key);
	}
	else
	{
//		ret = Add_JSON_obj(parent_obj, json_type_object, key, NULL, -1, NULL);
		json_object_object_add(parent_obj, key, val_obj);
		ret = RET_OK;
	}
	return ret;
}

int Append_JSON_Bool(struct json_object* parent_obj, const char *key, bool val)
{
	int ret = RET_FAIL;
	ret = Add_JSON_obj(parent_obj, json_type_boolean, key, &val, sizeof(bool), NULL);
	return ret;
}

int Append_JSON_Num_Int(struct json_object* parent_obj, const char *key, int32_t val)
{
	int ret = RET_FAIL;
	ret = Add_JSON_obj(parent_obj, json_type_int, key, &val, sizeof(int32_t), NULL);
	return ret;
}

int Append_JSON_Num_Long(struct json_object* parent_obj, const char *key, int64_t val)
{
	int ret = RET_FAIL;
	ret = Add_JSON_obj(parent_obj, json_type_int, key, &val, sizeof(int64_t), NULL);
	return ret;
}

int Append_JSON_String(struct json_object* parent_obj, const char *key, char * val)
{
	int ret = RET_FAIL;
	ret = Add_JSON_obj(parent_obj, json_type_string, key, val, -1, NULL);
	return ret;
}

/* Add obj to array */
int Add_JSON_Array(struct json_object* array_obj, struct json_object* Append_obj)
{
	int ret = RET_FAIL;
	if (json_object_array_add(array_obj, Append_obj))
		ret = RET_OK;
	return ret;
}

int Compare_JSON_obj(json_object *obj_1, json_object *obj_2)
{
	json_type type;
	int ret = 0;

	//One of obj is NULL
	if (!obj_1 || !obj_2)
		return 0;

	//Same pointer
	if (obj_1 == obj_2)
		return 1;

	type = json_object_get_type(obj_1);

	if (type != json_object_get_type(obj_2))
		return 0;

	switch (type)
	{

		case json_type_null:
			ret = 1;
		break;
		case json_type_boolean:
			if (json_object_get_boolean(obj_1) ==
				json_object_get_boolean(obj_2))
				ret = 1;
		break;

		case json_type_double:
			if (json_object_get_double(obj_1) ==
				json_object_get_double(obj_2))
				ret = 1;
		break;
		case json_type_int:
			if (json_object_get_int(obj_1) ==
				json_object_get_int(obj_2))
				ret = 1;
		break;
		case json_type_string:
			if (json_object_get_string_len(obj_1) ==
				json_object_get_string_len(obj_2))
				ret = (memcmp(json_object_get_string(obj_1),
				              json_object_get_string(obj_2),
				              json_object_get_string_len(obj_1)) == 0);
		break;

		case json_type_array:
		case json_type_object:
			//Not support yet ....
				ret = 0;
		break;
	}
	return ret;
}

int Get_JSON_Obj_by_key_member(json_object *parent_obj, const char *key, void *val,
	json_type type, json_object **found_obj)
{
	int ret = 0;
	json_object *obj = NULL;
	json_object *val_obj = NULL;
	json_object *target_obj = NULL;
	json_type parent_type;

	if (type == json_type_array)
	{//Not support use array as key member
		return -1;
	}

	parent_type = json_object_get_type(parent_obj);

	//Create tmp obj with value pair for comapre.
	val_obj = Create_JSON_Obj(type, val, sizeof(int32_t));

	switch (parent_type)
	{
		case json_type_object:
			if (json_object_object_get_ex(parent_obj, key, &obj))
			{
				if (json_object_equal(obj, val_obj))
				{ //Value match, found target_obj.
					//json_object_get(parent_obj);
					target_obj = parent_obj;
					ret = 1;
				}
			}
		break;

		case json_type_array: //Parent obj is Array, iterate each one.
		{
			int array_len, ii;
			array_len = json_object_array_length(parent_obj);
			for (ii = 0; ii < array_len; ii++)
			{
				struct json_object *jso1 =
				       json_object_array_get_idx(parent_obj, ii);
				/* This handles the `json_type_null` case */

				if (json_object_object_get_ex(jso1, key, &obj))
				{
					if (json_object_equal(jso1, val_obj))
					{ //Value match, found target_obj.
						target_obj = jso1;
						ret = 1;
					}
				}

				//Found, stop iterate
				if (target_obj != NULL)
					break;
			}
		}
		break;

		default:
		break;
	}

	if (val_obj)
		json_object_put(val_obj);

	*found_obj = target_obj;

	return ret;
}


int Get_JSON_Obj_by_key_jobj(json_object *parent_obj, const char *key,
	json_object *val_obj, json_object **found_obj)
{
	int ret = 0;
	json_object *obj = NULL;
	json_object *target_obj = NULL;
	json_type parent_type, val_type;

	val_type = json_object_get_type(val_obj);

	if (val_type == json_type_array)
	{//Not support use array as key
		return -1;
	}

	parent_type = json_object_get_type(parent_obj);

	switch (parent_type)
	{
		case json_type_object:
			if (json_object_object_get_ex(parent_obj, key, &obj))
			{
				if (Compare_JSON_obj(obj, val_obj))
				{ //Value match, found target_obj.
					//json_object_get(parent_obj);
					target_obj = parent_obj;
					ret = 1;
				}
			}
		break;

		case json_type_array: //Parent obj is Array, iterate each one.
		{
			int array_len, ii;
			array_len = json_object_array_length(parent_obj);
			for (ii = 0; ii < array_len; ii++)
			{
				struct json_object *jso1 =
					json_object_array_get_idx(parent_obj, ii);
				/* This handles the `json_type_null` case */
				if (json_object_object_get_ex(jso1, key, &obj))
				{
					if (Compare_JSON_obj(obj, val_obj))
					{ //Value match, found target_obj.
						target_obj = jso1;
						ret = 1;
					}
				}

				//Found, stop iterate
				if (target_obj != NULL)
					break;
			}
		}
		break;
		default:
		break;
	}

	*found_obj = target_obj;

	return ret;
}

int Get_JSON_Obj_by_key_val(json_object *parent_obj, const char *key,
	void *val, json_type type, json_object **found_obj)
{
	json_object *compare_jobj = NULL;
	int ret = 0;

	//Create tmp obj with value pair for comapre.
	compare_jobj = Create_JSON_Obj(type, val, sizeof(int32_t));

	ret = Get_JSON_Obj_by_key_jobj(parent_obj, key, compare_jobj, found_obj);

	//release tmp obj
	if (compare_jobj)
		json_object_put(compare_jobj);

	return ret;
}
