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
#include "wbd_dataelms_i5dm.h"
#include "wbd_dataelms_dm_tables.h"
#include "wbd_dataelms_dm.h"
#include "wbd_dataelms_jsonc_utils.h"
#include "genutil_bcmstdlib_s.h"

#define WB_HASH_SIZE (32)
#define WB_CACHE_PARAM_SIZE (64)
#define MAC_DELIM_FMT    "%02hhX:%02hhX:%02hhX:%02hhX:%02hhX:%02hhX"

typedef struct wb_table_hash_item
{
	struct list_head hook;
	int oid;
	unsigned int param_cnt;
	unsigned int max_cnt;
	Writeback_entry* wb_entry[WB_CACHE_PARAM_SIZE];
} WB_TB_HASH_ITEM;

#define TRANS_TYPE(retr_type, wb_type) (((wb_type)<<RETRIEVE_BIT)|(retr_type))
#define TRANS_TYPE_2(wb_type, json_type) (((json_type)<<DATA_TYPE_BIT)|(wb_type))

extern const char *const WDE_OBJ_FULLPATH[];
extern i5Inst_wdeObj_entry i5Inst_wdeObj_map_table[];
extern obj_desc wde_obj_table[];
extern obj_desc* wde_objptr_table[];
extern Writeback_entry writeback_table[];
extern retrieve_param_desc i5_param_retrieve_table[];
struct list_head wde_obj_update_list[INSTANCE_TYPE_MAX];
static WB_TB_HASH_ITEM *wb_table_hash[WB_HASH_SIZE] = { NULL };
char collect_TS[WBD_MAX_BUF_64] = {0};
static int g_debug_oid = -1;

WB_TB_HASH_ITEM *wbd_dataelms_dm_WB_hash_get(unsigned int oid)
{
	WB_TB_HASH_ITEM *cache_item_cat = NULL;
	WB_TB_HASH_ITEM *hit_cache_item = NULL;
	WB_TB_HASH_ITEM *seek_cache_item = NULL;

	cache_item_cat = (wb_table_hash[(oid)%(WB_HASH_SIZE)]);
	if (!cache_item_cat)
	{
		cache_item_cat = calloc(1, sizeof(WB_TB_HASH_ITEM));
		if (!cache_item_cat)
		{
			WBD_ERROR("failed to allocate memory!!\n");
			return NULL;
		}
		INIT_LIST_HEAD(cache_item_cat->hook);
		wb_table_hash[(oid)%(WB_HASH_SIZE)] = cache_item_cat;
	}

	LIST_FOR_EACH_SAFE_POS(&(cache_item_cat->hook), seek_cache_item, WB_TB_HASH_ITEM, hook)
	{
		if (seek_cache_item->oid == oid)
		{
			hit_cache_item = seek_cache_item;
			//WBD_ERROR("#### %s:%d #### HIT ! oid:%d\n", __FUNCTION__, __LINE__, oid);
			break;
		}
	}

	if (!hit_cache_item) //New item
	{
		hit_cache_item = malloc(sizeof(WB_TB_HASH_ITEM));
		if (!hit_cache_item)
		{
			WBD_ERROR("failed to allocate memory!!\n");
			return NULL;
		}
		bzero(hit_cache_item, sizeof(WB_TB_HASH_ITEM));
		hit_cache_item->oid = oid;
		hit_cache_item->param_cnt = 0;
		hit_cache_item->max_cnt   = WB_CACHE_PARAM_SIZE;
		list_add(&(cache_item_cat->hook), &(hit_cache_item->hook));
		//WBD_ERROR("#### %s:%d #### ADD ! oid:%d\n", __FUNCTION__, __LINE__, oid);
	}

	return hit_cache_item;
}

int wbd_dataelms_dm_WB_hash_add(Writeback_entry *wb_item)
{
	int ret = RET_OK;
	WB_TB_HASH_ITEM *hash_item = NULL;

	if (wb_item)
	{
		hash_item = wbd_dataelms_dm_WB_hash_get(wb_item->oid);
		if (hash_item)
		{
			if (hash_item->param_cnt >= WB_CACHE_PARAM_SIZE)
			{
				//WBD_ERROR(" oid:%d hash_item->param_cnt:%d >= %d\n",
				//		(wb_item->oid),
				//		hash_item->param_cnt,
				//		WB_CACHE_PARAM_SIZE);
				ret = RET_FAIL;
			}
			else
			{
				hash_item->wb_entry[hash_item->param_cnt] = wb_item;
				hash_item->param_cnt++;
				ret = RET_OK;
				//WBD_ERROR("add item to hash for oid:%d, param_cnt=%d\n",
				//		wb_item->oid, hash_item->param_cnt);
			}
		}
	}

	return ret;
}


const char* wbd_dataelms_oid_2_fullpath(WDE_ObjectID oid)
{
	if (oid < WDE_OID_MAX)
	{
		if (WDE_OBJ_FULLPATH[oid])
			return WDE_OBJ_FULLPATH[oid];
	}

	return (char *) &("(NULL)");
}


int wbd_dataelms_dm_init_obj_update_list(void)
{
	/* Create maping to know how to generate IID per OID and
	 * which OID should be touch when traverse Instance
	 */
	i5Inst_wdeObj_entry *mapping_entry_ptr = NULL;
	wdeObj_update_entry *update_inst = NULL;
	obj_desc *obj_ptr;
	int ret = RET_OK;
	int i = 0;
	//MdmObjectId oid = 0;

	for (i = 0; i < INSTANCE_TYPE_MAX; i++)
	{
		INIT_LIST_HEAD((wde_obj_update_list[i]));
	}


	obj_ptr = wde_obj_table;
	while (obj_ptr && obj_ptr->oid < WDE_OID_MAX)
	{
		wde_objptr_table[obj_ptr->oid] = obj_ptr;
		obj_ptr++;
	}

	mapping_entry_ptr = i5Inst_wdeObj_map_table;

	while (mapping_entry_ptr && mapping_entry_ptr->inst_type < INSTANCE_TYPE_MAX)
	{
		obj_ptr = wde_objptr_table[mapping_entry_ptr->oid];
		if (obj_ptr != NULL)
		{
			update_inst = calloc(1, sizeof(wdeObj_update_entry));
			if (!update_inst)
			{
				WBD_ERROR("failed to allocate memory!!\n");
				ret = RET_FAIL;
				break;
			}
			update_inst->obj = obj_ptr;
			update_inst->get_i5inst_special = mapping_entry_ptr->get_i5inst_special;
			//WBD_ERROR("Make relation : Inst. Type:%d  oid:%s\n",
			//mapping_entry_ptr->inst_type, WDE_OBJ_FULLPATH[update_inst->obj->oid]);
			list_add_tail(&(wde_obj_update_list[mapping_entry_ptr->inst_type]),
			&(update_inst->hook));
		}
		else
		{
			ERROR("oid:%d invaild wde_objptr_table : %s",
				mapping_entry_ptr->oid,
				wbd_dataelms_oid_2_fullpath(mapping_entry_ptr->oid));
		}
		mapping_entry_ptr++;
	}

	return ret;
}

static int wbd_dataelms_dm_conv_to_json
(WDE_DATA_TYPE src_type, JSON_DATA_TYPE dst_type, void *src_val, void **output_val)
{
	int ret = RET_OK;

	if (!output_val)
	{
		WBD_ERROR("invalid input parameters!\n");
		return RET_FAIL;
	}

	//WBD_ERROR("src_type=[%s] --> dst_type=[%s] \n",
	//       WDE_DATA_TYPE_STR[src_type], JSON_DATA_TYPE_STR[dst_type]);
	switch (TRANS_TYPE_2(src_type, dst_type))
	{
		case TRANS_TYPE_2(WDE_TYPE_STRING, JSON_TYPE_STRING):
		case TRANS_TYPE_2(WDE_TYPE_INTEGER, JSON_TYPE_STRING):
		case TRANS_TYPE_2(WDE_TYPE_UNSIGNED_INTEGER, JSON_TYPE_STRING):
		case TRANS_TYPE_2(WDE_TYPE_BOOLEAN, JSON_TYPE_STRING):
		case TRANS_TYPE_2(WDE_TYPE_BASE64, JSON_TYPE_STRING):
		case TRANS_TYPE_2(WDE_TYPE_MAC_ADDR, JSON_TYPE_STRING):
		{
			if (!src_val)
			{
#if 0
				// give a default value since src_val is NULL
				if (src_type == WDE_TYPE_MAC_ADDR)
				{
					*output_val =
						(void*)json_object_new_string("00:00:00:00:00:00");
				}
				else
				{
					*output_val = (void*)json_object_new_string("");
				}
#else
				// give a default value since src_val is NULL
				if (src_type == WDE_TYPE_MAC_ADDR)
				{
					*output_val = NULL;
				}
				else
				{
					*output_val = (void*)json_object_new_string("");
				}
#endif /* 0 */
			}
			else
			{
				*output_val = (void*)json_object_new_string((char*)src_val);
			}
			break;
		}
		case TRANS_TYPE_2(WDE_TYPE_DATE_TIME, JSON_TYPE_STRING):
		{
			char *time_str = NULL;
			char *p;

			if (!src_val || strlen(src_val) == 0)
			{
				time_str = collect_TS;
			}
			else
			{
				time_str = (char*)src_val;
			}

			/* Dealing with a case that the datetime string looks like
			 * "2023-11-30T23:15:16.0Z+00:00", in that case,
			 * the literal 'Z' and "+00:00" should be exclusive.
			 * So we do a simple adjustment to ignore the time-numoffset
			 * (like "+00:00") at the end of string in order to fullfill the RFC3339.
			 */
			if ((p = strchr(time_str, 'Z')))
			{
				p++;
				if ((*p == '+') || (*p == '-'))
				{
					*p = '\0';
				}
			}
			*output_val = (void*)json_object_new_string(time_str);
			break;
		}
		case TRANS_TYPE_2(WDE_TYPE_INTEGER, JSON_TYPE_INTEGER):
		case TRANS_TYPE_2(WDE_TYPE_UNSIGNED_INTEGER, JSON_TYPE_INTEGER):
		case TRANS_TYPE_2(WDE_TYPE_BOOLEAN, JSON_TYPE_INTEGER):
		{
			int64_t val_int64;
			char *endptr;

			if (!src_val)
			{
				// give a default value since src_val is NULL
				*output_val = (void*)json_object_new_int64(0);
			}
			else
			{
				val_int64 =  strtoll((char*)src_val, &endptr, 10);
				*output_val = (void*)json_object_new_int64(val_int64);
			}
			break;
		}
		case TRANS_TYPE_2(WDE_TYPE_BOOLEAN, JSON_TYPE_BOOLEAN):
		{
			if (!src_val)
			{
				break;
			}
			if (strncmp((char*)src_val, "1", 1) == 0)
			{
				*output_val = (void*)json_object_new_boolean(1);
			}
			else
			{
				*output_val = (void*)json_object_new_boolean(0);
			}
			break;
		}
		case TRANS_TYPE_2(WDE_TYPE_LIST, JSON_TYPE_STR_ARRAY):
		case TRANS_TYPE_2(WDE_TYPE_LIST, JSON_TYPE_INT_ARRAY):
		{
			char *saveptr = NULL;
			char *substr = NULL;
			const char *delim = ",";
			json_object *val_array = NULL;

			if (!src_val)
			{
				// give a default value since src_val is NULL
				val_array = json_object_new_array();
				*output_val = (void*)val_array;
				break;
			}

			substr = strtok_r((char*)src_val, delim, &saveptr);

			while (substr != NULL)
			{
				if (!val_array)
				{
					val_array = json_object_new_array();
				}
				if (dst_type == JSON_TYPE_STR_ARRAY)
				{
					json_object_array_add(val_array,
						json_object_new_string(substr));
				}
				else
				{
					int64_t val_int64;
					char *endptr;

					val_int64 =  strtoll(substr, &endptr, 10);
					json_object_array_add(val_array,
						json_object_new_int64(val_int64));
				}
				substr = strtok_r(NULL, delim, &saveptr);
			}
			*output_val = (void*)val_array;
			break;
		}
		default:
			WBD_ERROR("UNKNOWN translation!! src_type=[%s] --> dst_type=[%s] \n",
					WDE_DATA_TYPE_STR[src_type], JSON_DATA_TYPE_STR[dst_type]);
		break;
	}
	return ret;
}


static int wbd_dataelms_dm_conv_from_i5dm(RETRIEVE_TYPE retriv_type, WDE_DATA_TYPE wb_type,
	void* orig_val, unsigned int orig_val_len, void **out_ptr)
{
	int ret = RET_OK;
	char databuf[WBD_MAX_BUF_128] = "";

	//WBD_ERROR("retv_type:%-8s --> wb_type:%-8s  out:%p\n",
	//		RETRIEVE_TYPE_STRING[retriv_type],
	//		WDE_DATA_TYPE_STR[wb_type], out_ptr);
	if (!out_ptr)
		return RET_FAIL;
	if (!orig_val)
		return RET_OK;

	switch (TRANS_TYPE(retriv_type, wb_type))
	{
		case TRANS_TYPE(RETRIEVE_MACSTR, WDE_TYPE_MAC_ADDR):
		case TRANS_TYPE(RETRIEVE_MACSTR, WDE_TYPE_STRING):
		case TRANS_TYPE(RETRIEVE_STR, WDE_TYPE_STRING):
		case TRANS_TYPE(RETRIEVE_STR, WDE_TYPE_DATE_TIME):
		case TRANS_TYPE(RETRIEVE_BASE64STR, WDE_TYPE_BASE64):
			*out_ptr = strdup((char*)(orig_val));
			//WBD_ERROR("val:%s\n", (unsigned char *)(*out_ptr));
			break;

		case TRANS_TYPE(RETRIEVE_STR, WDE_TYPE_INTEGER):
		case TRANS_TYPE(RETRIEVE_STR, WDE_TYPE_UNSIGNED_INTEGER):
		//case TRANS_TYPE(RETRIEVE_STR, MPT_LONG64):
		//case TRANS_TYPE(RETRIEVE_STR, MPT_UNSIGNED_LONG64):
			*out_ptr = strdup((char*)(orig_val));
			//WBD_ERROR("val:%s\n", (char *)(*out_ptr));
			break;

		case TRANS_TYPE(RETRIEVE_BOOLEANSTR, WDE_TYPE_BOOLEAN):
		{
			snprintf(databuf, sizeof(databuf), "%d",
				(strcasecmp((char*)(orig_val), "true") == 0) ? 1 : 0);
			*out_ptr = strdup(databuf);
			//WBD_ERROR("val:%s\n", (char *)(*out_ptr));
		}
		break;

		case TRANS_TYPE(RETRIEVE_UCHAR, WDE_TYPE_INTEGER):
		case TRANS_TYPE(RETRIEVE_UCHAR, WDE_TYPE_UNSIGNED_INTEGER):
		//case TRANS_TYPE(RETRIEVE_UCHAR, MPT_LONG64):
		//case TRANS_TYPE(RETRIEVE_UCHAR, MPT_UNSIGNED_LONG64):
		case TRANS_TYPE(RETRIEVE_UCHAR, WDE_TYPE_STRING):
			snprintf(databuf, sizeof(databuf), "%u",
					(unsigned int)(((unsigned char*)orig_val)[0]));
			*out_ptr = strdup(databuf);
			//WBD_ERROR("val:%s\n", (char *)(*out_ptr));
			break;

		case TRANS_TYPE(RETRIEVE_UCHAR, WDE_TYPE_BOOLEAN):
		{
			snprintf(databuf, sizeof(databuf), "%u",
				(((unsigned int)(((unsigned char*)orig_val)[0])) != 0) ? 1 : 0);
			*out_ptr = strdup(databuf);
			//WBD_ERROR("val:%s\n", (char *)(*out_ptr));
			break;
		}

		case TRANS_TYPE(RETRIEVE_USHORT, WDE_TYPE_BOOLEAN):
		case TRANS_TYPE(RETRIEVE_INT32, WDE_TYPE_BOOLEAN):
		case TRANS_TYPE(RETRIEVE_UINT32, WDE_TYPE_BOOLEAN):
		{
			snprintf(databuf, sizeof(databuf), "%d",
					((*((unsigned int*)(orig_val))) != 0) ? 1 : 0);
			*out_ptr = strdup(databuf);
			//WBD_ERROR("val:%s\n", (char *)(*out_ptr));
		}
		break;

		case TRANS_TYPE(RETRIEVE_USHORT, WDE_TYPE_INTEGER):
		case TRANS_TYPE(RETRIEVE_USHORT, WDE_TYPE_UNSIGNED_INTEGER):
		//case TRANS_TYPE(RETRIEVE_USHORT, MPT_UNSIGNED_LONG64):
		case TRANS_TYPE(RETRIEVE_USHORT, WDE_TYPE_STRING):
		{
			snprintf(databuf, sizeof(databuf), "%d", (*((unsigned short*)(orig_val))));
			*out_ptr = strdup(databuf);
			//WBD_ERROR("val:%s\n", (char *)(*out_ptr));
		}
		break;

		case TRANS_TYPE(RETRIEVE_INT16, WDE_TYPE_UNSIGNED_INTEGER):
		case TRANS_TYPE(RETRIEVE_UINT16, WDE_TYPE_UNSIGNED_INTEGER):
		case TRANS_TYPE(RETRIEVE_INT16, WDE_TYPE_STRING):
		case TRANS_TYPE(RETRIEVE_UINT16, WDE_TYPE_STRING):
		{
			if ((retriv_type == RETRIEVE_UINT16))
			{
				snprintf(databuf, sizeof(databuf), "%hu",
						*((unsigned short int*)orig_val));
			}
			else
			{
				snprintf(databuf, sizeof(databuf), "%hd", *((short int*)orig_val));
			}
			*out_ptr = strdup(databuf);
			//WBD_ERROR("val:%s\n", (char *)(*out_ptr));
		}
		break;

		case TRANS_TYPE(RETRIEVE_INT32, WDE_TYPE_INTEGER):
		case TRANS_TYPE(RETRIEVE_UINT32, WDE_TYPE_INTEGER):
		case TRANS_TYPE(RETRIEVE_INT32, WDE_TYPE_UNSIGNED_INTEGER):
		case TRANS_TYPE(RETRIEVE_UINT32, WDE_TYPE_UNSIGNED_INTEGER):
		case TRANS_TYPE(RETRIEVE_UINT64, WDE_TYPE_INTEGER):
		case TRANS_TYPE(RETRIEVE_UINT64, WDE_TYPE_UNSIGNED_INTEGER):
		//case TRANS_TYPE(RETRIEVE_INT32, MPT_LONG64):
		//case TRANS_TYPE(RETRIEVE_UINT32, MPT_LONG64):
		//case TRANS_TYPE(RETRIEVE_INT32, MPT_UNSIGNED_LONG64):
		//case TRANS_TYPE(RETRIEVE_UINT32, MPT_UNSIGNED_LONG64):

		//case TRANS_TYPE(RETRIEVE_INT64, MPT_LONG64):
		//case TRANS_TYPE(RETRIEVE_UINT64, MPT_LONG64):
		//case TRANS_TYPE(RETRIEVE_INT64, MPT_UNSIGNED_LONG64):
		//case TRANS_TYPE(RETRIEVE_UINT64, MPT_UNSIGNED_LONG64):

		case TRANS_TYPE(RETRIEVE_INT32, WDE_TYPE_STRING):
		case TRANS_TYPE(RETRIEVE_UINT32, WDE_TYPE_STRING):
		{
			if (retriv_type == RETRIEVE_UINT32)
			{
				snprintf(databuf, sizeof(databuf), "%u",
						*((unsigned int*)orig_val));
			}
			else if ((retriv_type == RETRIEVE_UINT64))
			{
				snprintf(databuf, sizeof(databuf), "%"PRIu64,
						*((uint64_t*)orig_val));
			}
			else
			{
				switch (wb_type)
				{
					case WDE_TYPE_UNSIGNED_INTEGER:
						snprintf(databuf, sizeof(databuf), "%u",
								*((int*)orig_val));
						break;
					default:
						snprintf(databuf, sizeof(databuf), "%d",
								*((int*)orig_val));
						break;
				}
			}
			*out_ptr = strdup(databuf);
			//WBD_ERROR("ori:0x%"PRIx64" val:%s\n", (retriv_type == (RETRIEVE_UINT32)) ?
			//	*((unsigned int*)orig_val) : (retriv_type == (RETRIEVE_UINT64) ?
			//	*((uint64_t*)orig_val) : *((int*)orig_val)), (char *)(*out_ptr));
		}
		break;

		case TRANS_TYPE(RETRIEVE_MACBYTE, WDE_TYPE_MAC_ADDR):
		case TRANS_TYPE(RETRIEVE_MACBYTE, WDE_TYPE_STRING):

			snprintf(databuf, sizeof(databuf), MAC_DELIM_FMT,
				((unsigned char *)(orig_val))[0],
				((unsigned char *)(orig_val))[1],
				((unsigned char *)(orig_val))[2],
				((unsigned char *)(orig_val))[3],
				((unsigned char *)(orig_val))[4],
				((unsigned char *)(orig_val))[5]);

			*out_ptr = strdup(databuf);
			//WBD_ERROR("val:%s\n", (char *)(*out_ptr));
			break;

		case TRANS_TYPE(RETRIEVE_UCHAR, WDE_TYPE_BASE64):
		case TRANS_TYPE(RETRIEVE_MACSTR, WDE_TYPE_BASE64):
		case TRANS_TYPE(RETRIEVE_MACBYTE, WDE_TYPE_BASE64):
		case TRANS_TYPE(RETRIEVE_OUI, WDE_TYPE_BASE64):
		{
			char *b64_ptr = NULL;
			unsigned char  b64_buf[64] = "";
			size_t len = 0;
			size_t out_len = 0;

			if (retriv_type == RETRIEVE_MACSTR)
			{
				unsigned char mac_byte[MAC_LEN] = {0};
				sscanf(orig_val, MAC_DELIM_FMT,
					(unsigned char *)&(mac_byte[0]),
					(unsigned char *)&(mac_byte[1]),
					(unsigned char *)&(mac_byte[2]),
					(unsigned char *)&(mac_byte[3]),
					(unsigned char *)&(mac_byte[4]),
					(unsigned char *)&(mac_byte[5]));
#if 0
				WBD_ERROR("%s -->" MAC_DELIM_FMT "\n",
					(const char *) orig_val,
					(mac_byte)[0],
					(mac_byte)[1],
					(mac_byte)[2],
					(mac_byte)[3],
					(mac_byte)[4],
					(mac_byte)[5]);
#endif
				len = MAC_LEN;
				(void)memcpy_s(b64_buf, sizeof(b64_buf), mac_byte, len);
				b64_ptr = wbd_dataelms_utils_base64_enc((const char*)b64_buf,
					len, &out_len);
			}
			else
			{
				len = orig_val_len;
				// get the length by type if the orig_val_len is not specified
				if (len == 0)
				{
				    if (retriv_type == RETRIEVE_UCHAR)
						len = 1;
					else if (retriv_type == RETRIEVE_MACBYTE)
						len = MAC_LEN;
					else if (retriv_type == RETRIEVE_OUI)
						len = WFA_OUI_LEN;
				}
				b64_ptr = wbd_dataelms_utils_base64_enc((const char*)orig_val,
					len, &out_len);
			}

			if (b64_ptr == NULL) {
				WBD_ERROR("Failed to get base64 encoded buffer\n");
				ret = RET_FAIL;
			}
			else
			{
				*out_ptr = b64_ptr;
				//WBD_ERROR("val:%s, len=%d\n", (char *)*out_ptr, out_len);
			}
		}
		break;

		case TRANS_TYPE(RETRIEVE_UCHAR, WDE_TYPE_LIST):
		case TRANS_TYPE(RETRIEVE_USHORT, WDE_TYPE_LIST):
		case TRANS_TYPE(RETRIEVE_UINT16, WDE_TYPE_LIST):
		case TRANS_TYPE(RETRIEVE_UINT32, WDE_TYPE_LIST):
		case TRANS_TYPE(RETRIEVE_MACBYTE, WDE_TYPE_LIST):
		{
			// no need to do any conversion here since the input data
			// has already beed converted in its retrieve function,
			// so just pass it to out_ptr
			*out_ptr = strdup((char*)(orig_val));
			//WBD_ERROR("val:%s\n", (unsigned char *)(*out_ptr));
		}
		break;

		default:
			ERROR("UNKNOWN translation!! retv_type:%-8s --> wde_type:%-8s \n",
				RETRIEVE_TYPE_STRING[retriv_type],
				WDE_DATA_TYPE_STR[wb_type]);
			ret = RET_FAIL;
			break;
	}

	return ret;
}

static int wbd_dataelms_dm_param_type_conv
(RETRIEVE_TYPE data_type, WDE_DATA_TYPE param_type, JSON_DATA_TYPE out_json_type,
void *orig_val, unsigned int orig_val_len, void **output_val)
{
	int ret = RET_OK;
	void *conv_val = NULL;

	//WBD_ERROR("retv_type:%-8s --> wb_type:%-8s\n",
	//	RETRIEVE_TYPE_STRING[data_type], WDE_DATA_TYPE_STR[param_type]);

	/* 1. data type conversion from i5dm to DE.
	 * Note: the converted value will be formatted to
	 * a string buffer (conv_val) to represent
	 */
	if (RET_OK != (wbd_dataelms_dm_conv_from_i5dm(data_type, param_type,
		orig_val, orig_val_len, (void*)&conv_val)))
	{
		//WBD_ERROR("Fail: retv_type:0x%04X wb_type:0x%04X",
		//	data_type, param_type);
		ret = RET_FAIL;
		goto exit;
	}
	else
	{
		// 2. data type conversion from DE to JSON
		ret = wbd_dataelms_dm_conv_to_json(param_type, out_json_type, conv_val, output_val);
	}

exit:
	if (conv_val)
	{
		free(conv_val);
	}

	return ret;
}

static int wbd_dataelms_dm_fill_obj_by_param_grp
(INSTANCE_TYPE inst_type, int oid, void* src_data_ptr, json_object* wde_jobj,
void* priv_data, WB_TB_HASH_ITEM *param_group)
{
	int ret = RET_FAIL;
	char fullpath[1024] = "";
	Writeback_entry *wb_item = NULL;
	retrieve_param_desc *i5dm_param = NULL;
	void *orig_val = NULL;
	unsigned int orig_val_len = 0;
	unsigned int orig_val_flag = 0;
	json_object *output_val = NULL;
	void *_src_data_ptr = NULL;
	int output_standard = ((instance_walk_data*)priv_data)->output_standard;
	int debug_oid = g_debug_oid;

	if (!param_group)
	{
		return ret;
	}

	// walk through each param. represented by writeback item
	for (int i = 0; i < param_group->param_cnt; i++)
	{
		wb_item = param_group->wb_entry[i];

		if (wb_item && wb_item->i5dm_param)
		{
			if (!(wb_item->source & output_standard))
			{
				continue;
			}

			if (debug_oid != -1 && ((debug_oid == oid) || (debug_oid == WDE_OID_MAX)))
				WBD_ERROR("[index=%d: param=%s] std:%d\n",
				          i, wb_item->wde_param.name, output_standard);

			i5dm_param = wb_item->i5dm_param;

			(void)strlcat(fullpath, wbd_dataelms_oid_2_fullpath(wb_item->oid),
				sizeof(fullpath));
			(void)strlcat(fullpath, wb_item->wde_param.name,
				sizeof(fullpath));

			orig_val = NULL;
			orig_val_flag = 0x00;

			/* The "src_data_ptr" argument will point to a data structure as source data
			 * needed by a parameter, by default it will be an i5dm object
			 * for most of parameters.
			 * However, for a few parameters, the data they need is in i5 config,
			 * so we will specially specify the "src_data_ptr" of hint data in its
			 * retrieve_param_desc entry for this case, i.e.,
			 * "src_data_ptr:(uintptr_t)&i5_config".
			 * So we checks if the field is specified here, if it is set, then use
			 * the specified ptr instead of the argument passed in.
			 */
			_src_data_ptr = src_data_ptr;

			if ((i5dm_param->hint).src_data_ptr)
			{
				_src_data_ptr = (uintptr_t*)((i5dm_param->hint).src_data_ptr);
			}

			// invoke retrieve callback to retrieve the value data for the param
			ret = i5dm_param->retrieve_func(inst_type, _src_data_ptr, priv_data,
			 &(i5dm_param->hint), (void*)&orig_val,
			 &orig_val_len, &orig_val_flag);
			if (ret == RET_FAIL)
			{
				WBD_ERROR("failed to retrieve value for [%s]!\n", fullpath);
			}
			else if (ret == RET_OK)
			{
				ret = wbd_dataelms_dm_param_type_conv(i5dm_param->data_type,
					wb_item->wde_param.type, wb_item->out_json_type, orig_val,
					orig_val_len, (void**)&(output_val));
				json_object_object_add(wde_jobj,
					wb_item->wde_param.name, output_val);

			if ((debug_oid != -1) &&
				((debug_oid == oid) || (debug_oid == WDE_OID_MAX)))
				WBD_ERROR("json apppend [%s]\n", fullpath);
			}
			else //RET_NOT_FOUND
			{
				// do nothing, this parameter will not be shown
			}

			if (orig_val && (orig_val_flag & RETR_FLAG_MEMREL))
			{
				free(orig_val);
			}
		}
		fullpath[0] = '\0';
		output_val = NULL;
	}

	return RET_OK;
}


static int wbd_dataelms_dm_fill_object(INSTANCE_TYPE inst_type, int oid, void* src_data_ptr,
json_object* wde_jobj, void* priv_data)
{
	WB_TB_HASH_ITEM *oid_param_group = NULL;
	int ret = RET_FAIL;

	oid_param_group = wbd_dataelms_dm_WB_hash_get(oid);

	if (!oid_param_group)
	{
		return ret;
	}

	return wbd_dataelms_dm_fill_obj_by_param_grp(inst_type, oid, src_data_ptr,
		wde_jobj, priv_data, oid_param_group);
}

static int wbd_dataelms_dm_append_object
(INSTANCE_TYPE inst_type, obj_desc *objdesc, json_object* curr_obj, void* priv_data)
{
	traversal_stack *curr_stack  = NULL;
	curr_stack = &(((instance_walk_data *)priv_data)->curr_stack);
	WDE_ObjectID curr_oid = objdesc->oid;
	WDE_ObjectID parent_oid = objdesc->parent_oid;
	int isArray = (objdesc->flag == FLAG_OBJ_ARRAY) ? 1 : 0;
	int debug_oid = g_debug_oid;

	if (debug_oid != -1 && ((debug_oid == curr_oid) || (debug_oid == WDE_OID_MAX)))
		WBD_ERROR("isArray=%d\n", isArray);

	if (curr_stack->wde_json_ptr[curr_oid] == NULL)
	{
		json_object* parent_index_obj = NULL;

		//update json obj ptr for the current wde object by oid
		curr_stack->wde_json_ptr[curr_oid] = (void*)curr_obj;

		if (debug_oid != -1 && ((debug_oid == curr_oid) || (debug_oid == WDE_OID_MAX)))
			WBD_ERROR("[1] set wde_json_ptr[%d]=[%p]\n", curr_oid, (void*)curr_obj);

		// get the parent jobject
		if (curr_oid == WDE_OID_NETWORK)
		{
			// for netwrok, its parent index obj will be the root json object
			parent_index_obj = ((instance_walk_data *)priv_data)->output_data;
		}
		else
		{
			parent_index_obj = curr_stack->wde_json_ptr[parent_oid];
		}

		if ((debug_oid != -1) &&
			((debug_oid == curr_oid) || (debug_oid == WDE_OID_MAX)))
			WBD_ERROR("[1] parent index[%d] obj=[%p]\n",
			          parent_oid, (void*)parent_index_obj);

		if (parent_index_obj)
		{
			if (isArray) // for array
			{
				json_object* array_obj = NULL;

				if ((debug_oid != -1) &&
				    ((debug_oid == curr_oid) || (debug_oid == WDE_OID_MAX)))
					WBD_ERROR("[1] objdesc->name=[%s]\n", objdesc->name);

				if (!json_object_object_get_ex(parent_index_obj,
					objdesc->name, &array_obj))
				{
					array_obj = Create_JSON_Array();
					Append_JSON_Object(parent_index_obj,
						objdesc->name, array_obj);
					if ((debug_oid != -1) &&
					    ((debug_oid == curr_oid) || (debug_oid == WDE_OID_MAX)))
						WBD_ERROR("[1] created new array and append\n");
				}

				/* If curr_obj is NULL, we just only create an empty array and
				 * append it to its parent jobj. No need to add a "NULL" jobj
				 * (as an element) into the newly created array.
				 * For example: "NonOccupancyChannelList": []
				 */
				if (curr_obj)
				{
					Add_JSON_Array(array_obj, curr_obj);
					if ((debug_oid != -1) &&
						((debug_oid == curr_oid) ||
						(debug_oid == WDE_OID_MAX)))
						WBD_ERROR("[1] add curr_obj into array\n");
				}
				if (objdesc->numOfEntries_name)
				{
					int array_length = json_object_array_length(array_obj);

					// update the parameter that represents the
					// number of instances from its parent
					json_object_object_add(parent_index_obj,
							objdesc->numOfEntries_name,
							json_object_new_int64(array_length));
				}
			}
			else // for single object
			{
				/* It's no problem that we append a "NULL" jobj when
				 * the curr_obj is NULL. For example: "ScanResultList": null
				 */
				Append_JSON_Object(parent_index_obj, objdesc->name, curr_obj);
				if ((debug_oid != -1) &&
					((debug_oid == curr_oid) || (debug_oid == WDE_OID_MAX)))
					WBD_ERROR("[1] append curr_obj to the parent jobj\n");
			}
		}
		else
		{
			NOTICE("failed to get the parent index jobj: [poid=%d][oid=%d]\n",
				parent_oid, curr_oid);
		}
	}
	else
	{
		//update json obj ptr for the current wde object by oid
		curr_stack->wde_json_ptr[curr_oid] = (void*)curr_obj;

		if ((debug_oid != -1) &&
			((debug_oid == curr_oid) || (debug_oid == WDE_OID_MAX)))
			WBD_ERROR("[2] set wde_json_ptr[%d]=[%p]\n", curr_oid, (void*)curr_obj);

		// get the parent jobject
		json_object* parent_index_obj = curr_stack->wde_json_ptr[parent_oid];

		if ((debug_oid != -1) &&
			((debug_oid == curr_oid) || (debug_oid == WDE_OID_MAX)))
			WBD_ERROR("[2] parent index[%d] obj=[%p]\n",
			     parent_oid, (void*)parent_index_obj);

		if (parent_index_obj)
		{
			if (isArray) // for array
			{
				json_object* array_obj = NULL;

				//DEBUG("[2] objdesc->name=[%s]", objdesc->name);
				if (!json_object_object_get_ex(parent_index_obj,
					objdesc->name, &array_obj))
				{
					WBD_ERROR("Can't find an array with index [%s],"
							"but SHOULD NOT!!\n", objdesc->name);
				}

				// do not add a NULL as an instance(or element) into an array
				if (array_obj && curr_obj)
				{
					Add_JSON_Array(array_obj, curr_obj);

					if ((debug_oid != -1) &&
						((debug_oid == curr_oid) ||
						(debug_oid == WDE_OID_MAX)))
						WBD_ERROR("[2] add curr_obj into array\n");

					if (objdesc->numOfEntries_name)
					{
						int array_length =
							json_object_array_length(array_obj);

						// update the parameter that represents the
						// number of instances from its parent
						json_object_object_add(parent_index_obj,
							objdesc->numOfEntries_name,
							json_object_new_int64(array_length));
					}
				}
			}
			else // for single object
			{
				// if curr_obj is NULL, we allow to append a NULL as a single object
				// (not an instance of an array)
				Append_JSON_Object(parent_index_obj, objdesc->name, curr_obj);

				if ((debug_oid != -1) &&
					((debug_oid == curr_oid) || (debug_oid == WDE_OID_MAX)))
					WBD_ERROR("[1] append curr_obj to the parent jobj\n");
			}
		}
		else
		{
			NOTICE("failed to get the parent index jobj: [poid=%d][oid=%d]\n",
				parent_oid, curr_oid);
		}
	}
	return RET_OK;
}

static int wbd_dataelms_dm_flush_json_ptr_by_instance(INSTANCE_TYPE inst_type, void* priv_data)
{
	struct list_head *pos = NULL;
	wdeObj_update_entry *update_inst = NULL;
	traversal_stack *curr_stack  = NULL;

	curr_stack = &(((instance_walk_data *)priv_data)->curr_stack);

	LIST_FOR_EACH(&(wde_obj_update_list[inst_type]), pos)
	{
		update_inst = bcontainer_of(pos, wdeObj_update_entry, hook);
		curr_stack->wde_json_ptr[update_inst->obj->oid] = NULL;
	}

	return RET_OK;
}

int wbd_dataelms_dm_update_object
(INSTANCE_TYPE inst_type, WDE_ObjectID oid, void* src_data_ptr, void* priv_data,
WDE_JSON_OBJ_ACTION action, void* jobj_ptr)
{
	int ret = RET_FAIL;
	json_object* wde_jobj = NULL;
	obj_desc *objdesc = wde_objptr_table[oid];

	//DEBUG("=> [Type:%d] [%-2d:%s] ", inst_type, oid,
	//	wbd_dataelms_oid_2_fullpath(oid));

	switch (action)
	{
		//ADD_NULL :no filling object stuff and append jobj with wde_jobj = NULL
		case WDE_JOBJ_ADD_NULL:
		{
			// append the wde obj to its parrent obj
			wbd_dataelms_dm_append_object(inst_type, objdesc, wde_jobj, priv_data);
		}
		break;

		//Add new jobj
		case WDE_JOBJ_ADD_NEW:
		{
			// new a json obj for each wde object
			wde_jobj = Create_JSON_Object();

			//DEBUG("OID:%d \n", objdesc->oid);

			//fill each element under this wde obj
			ret = wbd_dataelms_dm_fill_object(inst_type, objdesc->oid,
			src_data_ptr, wde_jobj, priv_data);

			//DEBUG("OID:%d fill=%d\n", objdesc->oid, ret);

			if (ret == RET_OK)
			{
				// append the wde obj to its parrent obj
				wbd_dataelms_dm_append_object(inst_type, objdesc,
				                              wde_jobj, priv_data);
			}
			else
			{
				json_object_put(wde_jobj);
			}
		}
		break;

		//UPDATE_EXIST : jobj already exist, just filling object stuff
		case WDE_JOBJ_UPDATE_EXIST:
		{
			wde_jobj = (json_object*) jobj_ptr;
			if (wde_jobj)
			{ //jobj already exist, just fill it.
				ret = wbd_dataelms_dm_fill_object(inst_type, objdesc->oid,
				src_data_ptr, wde_jobj, priv_data);
			}
		}
		break;

		default:
		break;
	}

	return ret;
}

// update DE datamodel by i5dm instance type
int wbd_dataelms_dm_update_by_instance
(INSTANCE_TYPE inst_type, void* i5dm_inst_ptr, void* priv_data)
{
	struct list_head *pos = NULL;
	wdeObj_update_entry *update_entry = NULL;
	int output_standard = ((instance_walk_data*)priv_data)->output_standard;

	// flush all the logged wde_json_ptr related to the previous instance before
	// starting to log for the new instance
	wbd_dataelms_dm_flush_json_ptr_by_instance(inst_type, priv_data);

	// update each of wde object related to this instance
	LIST_FOR_EACH(&(wde_obj_update_list[inst_type]), pos)
	{
		update_entry = bcontainer_of(pos, wdeObj_update_entry, hook);

		if ((update_entry->obj->oid < WDE_OID_MAX) &&
			(update_entry->obj->source & output_standard))
		{
			// if the wde object specifies a special instance traverse function,
			// then run it before updating the object
			if (update_entry->get_i5inst_special)
			{
				update_entry->get_i5inst_special(inst_type, update_entry->obj->oid,
						wbd_dataelms_dm_update_object, priv_data);
			}
			else // not specified, then ready to fill each element under the wde object
			{
				/* if i5dm_inst_ptr is NULL, then pass "1" for
				 *  the "add_null" argument to indicate adding
				 *  a NULL for this wde obejct
				 */
				wbd_dataelms_dm_update_object(inst_type, update_entry->obj->oid,
				i5dm_inst_ptr, priv_data, i5dm_inst_ptr ? 0 : 1, NULL);
			}
		}
	}

	return RET_OK;
}

int wbd_dataelms_dm_engage_WB_RT_table_item(retrieve_param_desc *table,
	Writeback_entry *wb_item)
{
	char fullpath[1024] = "";
	retrieve_param_desc *retri_entry = NULL;

	retri_entry = table;

	while (retri_entry->fullpath)
	{
		fullpath[0] = '\0';
		(void)strlcat(fullpath, wbd_dataelms_oid_2_fullpath(wb_item->oid),
			sizeof(fullpath));
		(void)strlcat(fullpath, wb_item->wde_param.name,
			sizeof(fullpath));

		if (!strncmp(fullpath, retri_entry->fullpath, sizeof(fullpath)))
		{
			wb_item->i5dm_param = retri_entry;
			break;
		}
		retri_entry++;
	}
#if 1
	if ((wb_item->i5dm_param))
	{
		DEBUG("O:path:%s type:%s JSON_type:%s",
			wb_item->i5dm_param->fullpath,
			WDE_DATA_TYPE_STR[wb_item->wde_param.type],
			JSON_DATA_TYPE_STR[wb_item->out_json_type]);
	} else
	{
		DEBUG("X:path:%s", fullpath);
	}
#endif
	return RET_OK;
}

int wbd_dataelms_dm_engage_WB_RT_table(void)
{
	Writeback_entry *wb_item = NULL;

	wb_item = writeback_table;
	while (wb_item->oid < WDE_OID_MAX)
	{
		wbd_dataelms_dm_engage_WB_RT_table_item(i5_param_retrieve_table, wb_item);
		wb_item++;
	}

	return RET_OK;
}

int wbd_dataelms_dm_init_WB_hash_table(void)
{
	Writeback_entry *wb_item = NULL;

	wb_item = writeback_table;
	while (wb_item->oid < WDE_OID_MAX)
	{
		wbd_dataelms_dm_WB_hash_add(wb_item);
		wb_item++;
	}

	return RET_OK;
}

int wbd_dataelms_dm(char **outdata, int *outlen, char* standard)
{
	int ret = WBDE_OK;
	instance_walk_data priv_data;
	bzero(&priv_data, sizeof(instance_walk_data));
	priv_data.output_data = (void *) Create_JSON_Object();
	char * out_string = NULL;

	wbd_dataelms_utils_get_curr_timestamp(collect_TS, sizeof(collect_TS));

	if (standard && strncmp(standard, "TR-181", strlen(standard)) == 0) //fix converity issue
	{
		//show the objs/params defined by WDA DE + TR-181
		priv_data.output_standard = SOURCE_WFA | SOURCE_TR181;
	}
	else
	{
		//default: show the objs/params defined by WDA DE only
		priv_data.output_standard = SOURCE_WFA;
	}

	wbd_dataelms_i5dm_traverse(wbd_dataelms_dm_update_by_instance, &priv_data);

	//out_string = (char *) json_object_to_json_string_ext(priv_data.output_data,
	//			JSON_C_TO_STRING_SPACED |
	//			JSON_C_TO_STRING_PRETTY |
	//			JSON_C_TO_STRING_NOSLASHESCAPE);
	out_string = (char *) json_object_to_json_string_ext(priv_data.output_data,
			JSON_C_TO_STRING_NOSLASHESCAPE);

	if (out_string)
	{
		char *tmp = NULL;
		int out_str_len = strlen(out_string);

		//WBD_ERROR("out_str_len=%d, out_buff_len=%d\n", out_str_len, *outlen);

		if ((out_str_len + 1) > *outlen)
		{
			*outlen = out_str_len + 1;
			tmp = (char*)realloc(*outdata, sizeof(char) * (*outlen));
			if (tmp == NULL) {
				WBD_ERROR("%s of %d\n", wbderrorstr(WBDE_REALLOC_FL), (*outlen));
				ret = WBDE_REALLOC_FL;
				goto end;
			}
			*outdata = tmp;
		}
		(void)strlcpy(*outdata, out_string, *outlen);
	}
	else
	{
		WBD_ERROR("JSON Output String is NULL!!\n");
		ret = WBDE_JSON_ERROR;
	}
end:
	json_object_put(priv_data.output_data);
	return ret;
}

void __attribute__ ((constructor)) _wbd_dataelms_dm_init(void)
{
	log_init();
	//Linking Writeback table with Retrieve Table
	wbd_dataelms_dm_engage_WB_RT_table();

	wbd_dataelms_dm_init_WB_hash_table();
	wbd_dataelms_dm_init_obj_update_list();
}
