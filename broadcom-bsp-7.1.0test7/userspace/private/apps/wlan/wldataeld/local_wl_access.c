/***********************************************************************
 *
 *  Copyright (c) 2018  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2018:proprietary:standard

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

/*
 * Local Wifi Access module
 */

#include <local_wl_access.h>
#include <local_wl_util.h>

#include <stdbool.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <time.h>
#include <errno.h>
#include <assert.h>
#include <netdb.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "bcmnvram.h"
#include "nvram_api.h"
#include "cms_version.h"
#include "cms_base64.h"
#include "cms_mem.h"

#include "util.h"
#include "apmld.h"
#include "genutil_bcmstdlib_s.h"

extern unsigned int  logLevel;

//socket link list
typedef struct drv_socket_intf
{
	struct list_head hook;
	char ifname[LEN_MIN];
	int type;
	int socket;
} DRV_SOCKET_INTF;

static DRV_SOCKET_INTF *g_drvsocket_intf = NULL;

static inline void timespec_diff(struct timespec *a, struct timespec *b,
	struct timespec *result) {
	result->tv_sec  = a->tv_sec  - b->tv_sec;
	result->tv_nsec = a->tv_nsec - b->tv_nsec;
	if (result->tv_nsec < 0) {
		--result->tv_sec;
		result->tv_nsec += 1000000000L;
	}
}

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
			ERROR("Create JSON val obj for key:%s fail!", key);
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
		if (json_object_object_add(parent_obj, key, val_obj))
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

int CreateCACStatusList(Local_wifi_context *lwifi_p, json_object* parent_obj, int num_of_radio,
		json_object** out_list_obj)
	{
	int ret = RET_OK;
	int i = 0;
	LCWL_CACSTATUS_ENTRY *cac_status = NULL;
	json_object* cac_status_array = NULL;
	json_object* cac_status_obj = NULL;

	cac_status_array  = Create_JSON_Array();
	if (cac_status_array)
	{
		json_object* avail_channel_array = NULL;
		json_object* non_occupancy_array = NULL;
		json_object* active_channel_array = NULL;
		json_object* avail_channel_object = NULL;
		json_object* non_occupancy_object = NULL;
		json_object* active_channel_object = NULL;

		cac_status_obj = Create_JSON_Object();

		for (i = 0; i < num_of_radio; i++)
		{
			char intf_name[LEN_MIN] = {0};

			snprintf(intf_name, LEN_MIN, "wl%d", i);
			DEBUG("@%s", intf_name);

			// Read the data of "per_chan_info" (WL IOVAR) and
			// then create the non_occupancy_channel_list in g_cac_status.
			// We do this once here if the list is not yet updated.
			if (!lcwl_is_cac_status_init(intf_name))
			{
				lcwl_set_inactive_dfs_chan(intf_name);
			}

			// get g_cac_status(internal data) for the given radio and
			// create the JSON objects
			lcwl_get_cac_status_by_ifname(intf_name, &cac_status);
			if (cac_status)
			{
				LCWL_CAC_CHANNEL_ENTRY *channel_entry;

				LIST_FOR_EACH_SAFE_POS(&(cac_status->avail_channel_list),
					channel_entry, LCWL_CAC_CHANNEL_ENTRY, hook)
				{
					if (!avail_channel_array)
					{
						if (!(avail_channel_array = Create_JSON_Array()))
						{
							ERROR("failed to create json array!");
							continue;
						}
					}

					avail_channel_object = Create_JSON_Object();
					if (avail_channel_object)
					{
						struct timespec end_time, diff_time;

						bcm_libc_clock_gettime(CLOCK_MONOTONIC, &end_time);
						timespec_diff(&end_time,
							&(channel_entry->Start_time), &diff_time);

						Append_JSON_Num_Int(avail_channel_object, "OpClass",
							channel_entry->OpClass);
						Append_JSON_Num_Int(avail_channel_object, "Channel",
							channel_entry->Channel);
						Append_JSON_Num_Int(avail_channel_object, "Minutes",
							diff_time.tv_sec/60);

						Add_JSON_Array(avail_channel_array,
							avail_channel_object);
					}

					DEBUG("[avail_channel_list] OpClass=%d, Channel=%d",
						channel_entry->OpClass, channel_entry->Channel);
				}

				LIST_FOR_EACH_SAFE_POS(&(cac_status->non_occupancy_channel_list),
					channel_entry, LCWL_CAC_CHANNEL_ENTRY, hook)
				{
					/* Snapshot before the entry can be freed below, so the
					 * DEBUG() print never dereferences freed memory.
					 */
					unsigned int dbg_OpClass = channel_entry->OpClass;
					unsigned int dbg_Channel = channel_entry->Channel;
					int dbg_Seconds = channel_entry->Seconds;

					if (!non_occupancy_array)
					{
						if (!(non_occupancy_array = Create_JSON_Array()))
						{
							ERROR("failed to create json array!");
							continue;
						}
					}

					non_occupancy_object = Create_JSON_Object();
					if (non_occupancy_object)
					{
						struct timespec end_time, diff_time;

						bcm_libc_clock_gettime(CLOCK_MONOTONIC, &end_time);
						timespec_diff(&end_time,
							&(channel_entry->Start_time), &diff_time);

						if ((channel_entry->Seconds - diff_time.tv_sec) > 0)
						{
							Append_JSON_Num_Int(non_occupancy_object,
								"OpClass", channel_entry->OpClass);
							Append_JSON_Num_Int(non_occupancy_object,
								"Channel", channel_entry->Channel);
							Append_JSON_Num_Int(non_occupancy_object,
								"Seconds",
								channel_entry->Seconds -
								diff_time.tv_sec);

							Add_JSON_Array(non_occupancy_array,
								non_occupancy_object);
						}
						else
						{
							// delete and free the entry
							// in non_occupancy_channel_list
							// if the "Seconds"(remaining time) is <= 0
							list_del(&(channel_entry->hook));
							free(channel_entry);
						}
					}
					DEBUG("[non_occupancy_channel_list] OpClass=%d,"
							"Channel=%d, seconds=%d",
							dbg_OpClass,
							dbg_Channel,
							dbg_Seconds);
				}

				LIST_FOR_EACH_SAFE_POS(&(cac_status->active_channel_list),
					channel_entry, LCWL_CAC_CHANNEL_ENTRY, hook)
				{
					if (!active_channel_array)
					{
						if (!(active_channel_array = Create_JSON_Array()))
						{
							ERROR("failed to create json array!");
							continue;
						}
					}

					active_channel_object = Create_JSON_Object();
					if (active_channel_object)
					{
						struct timespec end_time, diff_time;

						bcm_libc_clock_gettime(CLOCK_MONOTONIC, &end_time);
						timespec_diff(&end_time,
							&(channel_entry->Start_time), &diff_time);

						Append_JSON_Num_Int(active_channel_object,
							"OpClass", channel_entry->OpClass);
						Append_JSON_Num_Int(active_channel_object,
							"Channel", channel_entry->Channel);
						Append_JSON_Num_Int(active_channel_object,
							"Countdown", 60 - diff_time.tv_sec);

						Add_JSON_Array(active_channel_array,
							active_channel_object);
						}
						DEBUG("[active_channel_list]"
							"OpClass=%d, Channel=%d",
							channel_entry->OpClass,
							channel_entry->Channel);
				}
			}
		}

		if (avail_channel_array)
		{
			Append_JSON_Object(cac_status_obj,
				"AvailableChannelList", avail_channel_array);
		}
		if (non_occupancy_array)
		{
			Append_JSON_Object(cac_status_obj,
				"NonOccupancyChannelList", non_occupancy_array);
		}
		if (active_channel_array)
		{
			Append_JSON_Object(cac_status_obj,
				"ActiveChannelList", active_channel_array);
		}

		if (0 != json_object_object_length(cac_status_obj))
		{
			Append_JSON_String(cac_status_obj, "TimeStamp", lwifi_p->curr_timestamp);
			Add_JSON_Array(cac_status_array, cac_status_obj);
		}
		else
		{
			json_object_put(cac_status_obj);
		}
		*out_list_obj = cac_status_array;
	}

	return ret;
	}

static int CreateCacMethodList(Local_wifi_context *lwifi_p, json_object* parent_obj,
        json_object** out_list_obj)
{
	int ret = RET_OK;
	LCWL_RADIO_INFO* radioinfo = NULL;
	int i, j, k;

	radioinfo = lwifi_p->curr_radio_wlif->radio_info;

	if (radioinfo->Cac_Capability.num_of_cac_methods)
	{
	   json_object* cac_method_array = Create_JSON_Array();
	   int num_of_cac_methods = radioinfo->Cac_Capability.num_of_cac_methods;

	   DEBUG("radioinfo->Cac_Capability.num_of_cac_methods=%d", num_of_cac_methods);

	   for (i = 0; i < num_of_cac_methods; i++)
	   {
	      LCWL_CAC_METHOD cac_method = radioinfo->Cac_Capability.cac_method[i];
	      json_object* cac_method_obj = Create_JSON_Object();

	      if (cac_method.num_of_op_class_channel > 0)
	      {
	         json_object* op_class_channels_array = Create_JSON_Array();

	         DEBUG("cac_method.num_of_op_class_channel=%d", cac_method.num_of_op_class_channel);
	         for (j = 0; j < cac_method.num_of_op_class_channel; j++)
	         {
	            json_object* op_class_channel_obj = NULL;
	            json_object* channel_array = NULL;
	            LCWL_CAC_METHOD_OP_CLASS OpClassChannels =
	            cac_method.OpClassChannels[j];

	            if (OpClassChannels.op_class <= 0) //slot not used
	            {
	               continue;
	            }
	            op_class_channel_obj = Create_JSON_Object();
	            channel_array = Create_JSON_Array();
	            DEBUG("cac_method.OpClassChannels[%d].op_class=%d",
	                  j, OpClassChannels.op_class);

	            Append_JSON_Num_Int(op_class_channel_obj, "OpClass", OpClassChannels.op_class);

	            for (k = 0; k < OpClassChannels.num_of_opChannels; k++)
	            {
	                json_object* ch_obj = json_object_new_int(OpClassChannels.channels[k]);
	                Add_JSON_Array(channel_array, ch_obj);
	            }
	            Append_JSON_Object(op_class_channel_obj, "ChannelList", channel_array);

	            Add_JSON_Array(op_class_channels_array, op_class_channel_obj);
	         }

	         if (0 != json_object_array_length(op_class_channels_array))
	         {
	            DEBUG("i=%d, cac_method.Method=%d, cac_method.NumberOfSeconds=%d",
	               i, cac_method.Method, cac_method.NumberOfSeconds);

	            Append_JSON_Num_Int(cac_method_obj, "Method",
	               cac_method.Method);
	            Append_JSON_Num_Int(cac_method_obj, "NumberOfSeconds",
	               cac_method.NumberOfSeconds);
	            Append_JSON_Object(cac_method_obj, "OpClassList",
	               op_class_channels_array);
	         }
	         else
	         {
	            json_object_put(op_class_channels_array);
	         }
	      }

	      if (0 != json_object_object_length(cac_method_obj))
	      {
	         Add_JSON_Array(cac_method_array, cac_method_obj);
	      }
	      else
	      {
	         json_object_put(cac_method_obj);
	      }
	   }
	   *out_list_obj = cac_method_array;
	}
	return ret;
}

int CreateScanResultList(Local_wifi_context *lwifi_p, json_object* parent_obj,
	json_object** out_list_obj)
{
	int ret = RET_FAIL;
	int json_array_len = 0;
	LCWL_SCANRESULT_ENTRY *scanresult = NULL;
	json_object* scan_res_array = NULL;
	json_object* scan_res_obj = NULL;

	if (RET_OK == lcwl_Get_Scan_result(lwifi_p->curr_radio_ifname, &scanresult))
	{
		LCWL_OPCLASSSCAN_ENTRY* op_scan_seek = NULL;
		json_object* op_scan_array = NULL;
		json_object* op_scan_obj = NULL;

		/* Deref Scan_result, will free in this func */
		lcwl_Set_Scan_result(lwifi_p->curr_radio_ifname, NULL);

		scan_res_array = Create_JSON_Array();

		/* OpClassScanList */
		op_scan_array = Create_JSON_Array();

		LIST_FOR_EACH_SAFE_POS((&(scanresult->next_lv_list)), op_scan_seek,
			LCWL_OPCLASSSCAN_ENTRY, hook)
		{
			LCWL_CHANNELSCAN_ENTRY* chan_scan_seek = NULL;
			json_object* chan_scan_array = NULL;
			json_object* chan_scan_obj = NULL;

			op_scan_obj = Create_JSON_Object();
			Add_JSON_Array(op_scan_array, op_scan_obj);
			Append_JSON_Num_Int(op_scan_obj, "OperatingClass",
				op_scan_seek->OperationClass);

			/* ChannelScanList */
			chan_scan_array = Create_JSON_Array();

			LIST_FOR_EACH_SAFE_POS((&(op_scan_seek->next_lv_list)), chan_scan_seek,
				LCWL_CHANNELSCAN_ENTRY, hook)
			{
				LCWL_NEIGHBORBSS_ENTRY* neig_bss_seek = NULL;
				json_object* neig_bss_array = NULL;
				json_object* neig_bss_obj = NULL;

				chan_scan_obj = Create_JSON_Object();
				Add_JSON_Array(chan_scan_array, chan_scan_obj);

				Append_JSON_String(chan_scan_obj, "TimeStamp",
					chan_scan_seek->TimeStamp);
				Append_JSON_Num_Int(chan_scan_obj, "Channel",
					chan_scan_seek->Channel);
				Append_JSON_Num_Int(chan_scan_obj, "Utilization",
					chan_scan_seek->Utilization);
				Append_JSON_Num_Int(chan_scan_obj, "Noise",
					chan_scan_seek->Noise);

				/* NeighborList */
				neig_bss_array = Create_JSON_Array();

				LIST_FOR_EACH_SAFE_POS((&(chan_scan_seek->next_lv_list)),
					neig_bss_seek, LCWL_NEIGHBORBSS_ENTRY, hook)
				{
					neig_bss_obj = Create_JSON_Object();
					Add_JSON_Array(neig_bss_array, neig_bss_obj);

					Append_JSON_String(neig_bss_obj, "SSID",
						neig_bss_seek->SSID);
					Append_JSON_String(neig_bss_obj, "BSSID",
						neig_bss_seek->BSSID);
					Append_JSON_Num_Int(neig_bss_obj, "SignalStrength",
						neig_bss_seek->SignalStrength);
					Append_JSON_String(neig_bss_obj, "ChannelBandwidth",
						neig_bss_seek->ChannelBandwidth);
					Append_JSON_Num_Int(neig_bss_obj, "ChannelUtilization",
						neig_bss_seek->ChannelUtilization);
					Append_JSON_Num_Int(neig_bss_obj, "StationCount",
						neig_bss_seek->StationCount);

					free(neig_bss_seek);
				}

				/* Append list to obj */
				json_array_len = json_object_array_length(neig_bss_array);
				Append_JSON_Num_Int(chan_scan_obj, "NumberOfNeighbors",
					json_array_len);
				Append_JSON_Object(chan_scan_obj, "NeighborList", neig_bss_array);

				free(chan_scan_seek);
			}

			/* Append list to obj */
			json_array_len = json_object_array_length(chan_scan_array);
			Append_JSON_Num_Int(op_scan_obj, "NumberOfChannelScans", json_array_len);
			Append_JSON_Object(op_scan_obj, "ChannelScanList", chan_scan_array);
			free(op_scan_seek);
		}

		if (0 != json_object_array_length(op_scan_array))
		{
			scan_res_obj = Create_JSON_Object();
			Append_JSON_String(scan_res_obj, "TimeStamp", lwifi_p->curr_timestamp);
			/* Append list to obj */
			Append_JSON_Object(scan_res_obj, "OpClassScanList", op_scan_array);
			Add_JSON_Array(scan_res_array, scan_res_obj);
		}
		else
		{
			json_object_put(op_scan_array);
		}
		free(scanresult);
		*out_list_obj = scan_res_array;
		ret = RET_OK;

	}

	return ret;
}

int CreateUnassocSTAList(Local_wifi_context *lwifi_p, json_object* parent_obj,
		json_object** out_list_obj)
{
	int ret = RET_FAIL;
	LCWL_UNASSOSTA_ENTRY *unassosta_list = NULL;

	if (RET_OK == lcwl_Get_Unassoc_list(lwifi_p->curr_radio_ifname, &unassosta_list))
	{
		LCWL_UNASSOSTA_ENTRY *unassosta_seek = NULL;
		json_object* unassosta_array = NULL;
		json_object* unassosta_obj = NULL;

		/* Deref, will free in this func */
		lcwl_Set_Unassoc_list(lwifi_p->curr_radio_ifname, NULL);

		/* UnassociateSTAList */
		unassosta_array = Create_JSON_Array();
		LIST_FOR_EACH_SAFE_POS((&(unassosta_list->hook)), unassosta_seek,
			LCWL_UNASSOSTA_ENTRY, hook)
		{
			unassosta_obj = Create_JSON_Object();

			Append_JSON_String(unassosta_obj, "MACAddress", unassosta_seek->MACAddress);
			Append_JSON_Num_Int(unassosta_obj, "SignalStrength",
				unassosta_seek->SignalStrength);
			Add_JSON_Array(unassosta_array, unassosta_obj);

			free(unassosta_seek);
		}

		free(unassosta_list);

		*out_list_obj = unassosta_array;
		ret = RET_OK;
	}

	return ret;
}


int CreateSTAList(Local_wifi_context *lwifi_p, json_object* parent_obj, json_object** out_list_obj)
{
	int ret = RET_FAIL;

	if (out_list_obj)
	{
		json_object* sta_array = NULL;
		json_object* sta_obj = NULL;
		LCWL_STA_INFO *sta_info = NULL;

		lcwl_get_sta_list(lwifi_p, lwifi_p->curr_bss_wlif);

		if (!LIST_IS_EMPTY((&(lwifi_p->curr_bss_wlif->sta_list))))
		{
			sta_array  = Create_JSON_Array();

			DEBUG("####");

			LIST_FOR_EACH_SAFE_POS((&(lwifi_p->curr_bss_wlif->sta_list)),
				sta_info, LCWL_STA_INFO, bss_hook)
			{
				sta_obj = Create_JSON_Object();
				if (sta_array)
				{
					DEBUG("####");

					Append_JSON_String(sta_obj, "MACAddress",
						sta_info->MACAddress);
					Append_JSON_String(sta_obj, "TimeStamp",
						lwifi_p->curr_timestamp);

					Append_JSON_String(sta_obj, "HTCapabilities",
						sta_info->HTCapabilities);
					Append_JSON_String(sta_obj, "VHTCapabilities",
						sta_info->VHTCapabilities);
					Append_JSON_String(sta_obj, "HECapabilities",
						sta_info->HECapabilities);

					Append_JSON_Num_Int(sta_obj, "LastDataDownlinkRate",
						sta_info->LastDataDownlinkRate);
					Append_JSON_Num_Int(sta_obj, "LastDataUplinkRate",
						sta_info->LastDataUplinkRate);

					Append_JSON_Num_Int(sta_obj, "UtilizationReceive",
						sta_info->UtilizationReceive);
					Append_JSON_Num_Int(sta_obj, "UtilizationTransmit",
						sta_info->UtilizationTransmit);

					Append_JSON_Num_Int(sta_obj, "EstMACDataRateDownlink",
						sta_info->EstMACDataRateDownlink);
					Append_JSON_Num_Int(sta_obj, "EstMACDataRateUplink",
						sta_info->EstMACDataRateUplink);

					Append_JSON_Num_Int(sta_obj, "SignalStrength",
						sta_info->SignalStrength);
					Append_JSON_Num_Int(sta_obj, "LastConnectTime",
						sta_info->LastConnectTime);

					Append_JSON_Num_Long(sta_obj, "BytesSent",
						sta_info->BytesSent);
					Append_JSON_Num_Long(sta_obj, "BytesReceived",
						sta_info->BytesReceived);

					Append_JSON_Num_Long(sta_obj, "PacketsSent",
						sta_info->PacketsSent);
					Append_JSON_Num_Long(sta_obj, "PacketsReceived",
						sta_info->PacketsReceived);
					Append_JSON_Num_Long(sta_obj, "ErrorsSent",
						sta_info->ErrorsSent);
					Append_JSON_Num_Long(sta_obj, "ErrorsReceived",
						sta_info->ErrorsReceived);
					Append_JSON_Num_Long(sta_obj, "RetransCount",
						sta_info->RetransCount);

					Append_JSON_Num_Int(sta_obj, "NumberOfMeasurementReports",
						0);

					Append_JSON_Null(sta_obj, "HostName");
					Append_JSON_Null(sta_obj, "IPV4Address");
					Append_JSON_Null(sta_obj, "IPV6Address");
					Append_JSON_Object(sta_obj, "MeasurementReport",
						Create_JSON_Array());

					Add_JSON_Array(sta_array, sta_obj);
					list_del(&(sta_info->bss_hook));
				}
			}

			*out_list_obj = sta_array;
		}
	}

	return ret;
}


int CreateBSSList(Local_wifi_context *lwifi_p, json_object* parent_obj, json_object** out_list_obj)
{
	int ret = RET_FAIL;

	if (out_list_obj)
	{
		json_object* bss_array = NULL;
		json_object* bss_obj = NULL;
		int json_array_len = 0;

		LCWL_INTF_ENTRY *intf = NULL;
		struct list_head *pos = NULL;

		if (!LIST_IS_EMPTY((&(lwifi_p->intf_list))))
		{
			bss_array  = Create_JSON_Array();

			LIST_FOR_EACH((&(lwifi_p->intf_list)), pos)
			{
				intf = bcontainer_of(pos, LCWL_INTF_ENTRY, hook);

				if (strstr(intf->devname, lwifi_p->curr_radio_ifname) != NULL)
				{
					json_object* sta_array = NULL;
					LCWL_BSS_INFO* bssinfo = NULL;
					int is_ap = 0;

					lcwl_is_ap_checked_by_nvram(intf->devname, &is_ap);
					if (!is_ap)
					{
						// go through the next one if the mode
						// is non-ap or undetermined
						continue;
					}

					lwifi_p->curr_bss_wlif = intf;
					lwifi_p->curr_bss_ifname = intf->devname;

					lcwl_bss_info(lwifi_p, intf);
					bssinfo = intf->bss_info;

					if (!bssinfo)
						continue;

					bss_obj = Create_JSON_Object();

					if (bss_obj)
					{
						Append_JSON_String(bss_obj, "BSSID",
							bssinfo->BSSID);
						Append_JSON_String(bss_obj, "SSID",
							bssinfo->SSID);

						Append_JSON_Bool(bss_obj, "Enabled",
							(bssinfo->Enabled > 0) ? true : false);
						Append_JSON_Num_Int(bss_obj, "LastChange", 0);
						Append_JSON_String(bss_obj, "TimeStamp",
							lwifi_p->curr_timestamp);

						Append_JSON_Num_Long(bss_obj,
							"UnicastBytesReceived",
							bssinfo->UnicastBytesReceived);
						Append_JSON_Num_Long(bss_obj, "UnicastBytesSent",
							bssinfo->UnicastBytesSent);
						Append_JSON_Num_Long(bss_obj,
							"MulticastBytesReceived",
							bssinfo->MulticastBytesReceived);
						Append_JSON_Num_Long(bss_obj,
							"MulticastBytesSent",
							bssinfo->MulticastBytesSent);
						Append_JSON_Num_Long(bss_obj,
							"BroadcastBytesReceived",
							bssinfo->BroadcastBytesReceived);
						Append_JSON_Num_Long(bss_obj, "BroadcastBytesSent",
							bssinfo->BroadcastBytesSent);

						Append_JSON_String(bss_obj,
							"EstServiceParametersBE",
							bssinfo->EstServiceParametersBE);
						Append_JSON_String(bss_obj,
							"EstServiceParametersBK",
							bssinfo->EstServiceParametersBK);
						Append_JSON_String(bss_obj,
							"EstServiceParametersVI",
							bssinfo->EstServiceParametersVI);
						Append_JSON_String(bss_obj,
							"EstServiceParametersVO",
							bssinfo->EstServiceParametersVO);

						CreateSTAList(lwifi_p, bss_obj, &sta_array);

						json_array_len = (sta_array) ?
							json_object_array_length(sta_array) : 0;
						Append_JSON_Num_Int(bss_obj, "NumberOfSTA",
							json_array_len);
						Append_JSON_Object(bss_obj, "STAList", sta_array);

						Append_JSON_Num_Int(bss_obj, "NumberOfOpClass", 0);
						Add_JSON_Array(bss_array, bss_obj);
					}
				}
			}

			*out_list_obj = bss_array;
		}
	}

	return ret;
}

int CreateRadioList(Local_wifi_context *lwifi_p, json_object* parent_obj,
		json_object** out_list_obj)
{
	int ret = RET_FAIL;

	/* RadioList */
	if (out_list_obj)
	{
	    json_object* radio_array = NULL;
	    json_object* radio_obj = NULL;
	    int json_array_len = 0;
	    int i = 0, j = 0;

	    LCWL_INTF_ENTRY *intf = NULL;
	    struct list_head *pos = NULL;

	    radio_array = Create_JSON_Array();

	    LIST_FOR_EACH((&(lwifi_p->intf_list)), pos)
	    {
	        intf = bcontainer_of(pos, LCWL_INTF_ENTRY, hook);

	        if (strstr(intf->devname, ".") == NULL) //Primary wl intf
	        {
	            radio_obj = Create_JSON_Object();
	            if (radio_obj)
	            {
	                LCWL_RADIO_INFO* radioinfo = NULL;
	                json_object* bss_array = NULL;
	                char radio_mac[MAC_STR_LEN+1] = "";

	                lwifi_p->curr_radio_wlif = intf;
	                lwifi_p->curr_radio_ifname = intf->devname;

	                if (RET_FAIL != lcwl_radio_info(lwifi_p, intf))
	                {
	                    char *b64_radio_mac = NULL;
	                    radioinfo = (LCWL_RADIO_INFO*)intf->radio_info;

	                    lcwl_get_macAddrStr(lwifi_p->curr_radio_ifname, radio_mac);
	                    lcwl_macAddrStrToB64Encoded(radio_mac, (void**)&b64_radio_mac);

	                    if (b64_radio_mac)
	                    {
	                        Append_JSON_String(radio_obj, "ID", b64_radio_mac);
	                        CMSMEM_FREE_BUF_AND_NULL_PTR(b64_radio_mac);
	                    }
	                    Append_JSON_Bool(radio_obj, "Enabled",
	                        (radioinfo->Enabled > 0) ? true : false);

	                    {
	                        LCWL_CHANNEL_STATS chanim_stat = radioinfo->Chanim_stat;
	                        Append_JSON_Num_Int(radio_obj, "Noise",
	                                                      dBm2rcpi(chanim_stat.bgnoise));
	                        Append_JSON_Num_Int(radio_obj, "Utilization",
	                                                      chanim_stat.chan_idle);
	                        Append_JSON_Num_Int(radio_obj, "Transmit", chanim_stat.tx);
	                        Append_JSON_Num_Int(radio_obj, "ReceiveSelf", chanim_stat.ibss);
	                        Append_JSON_Num_Int(radio_obj, "ReceiveOther", chanim_stat.obss);
	                    }

	                    Append_JSON_String(radio_obj, "ChipsetVendor", "Broadcom");

	                    CreateBSSList(lwifi_p, radio_obj, &bss_array);
	                    json_array_len = (bss_array) ?  json_object_array_length(bss_array) : 0;
	                    Append_JSON_Num_Int(radio_obj, "NumberOfBSS", json_array_len);
	                    Append_JSON_Object(radio_obj, "BSSList", bss_array);
	                    {
	                        json_object* currOpClass_obj = NULL;
	                        LCWL_CURR_OP_CLASS Curr_opClass = radioinfo->Curr_opClass;

	                        currOpClass_obj = Create_JSON_Object();
	                        Append_JSON_Num_Int(currOpClass_obj, "Channel",
	                                                            Curr_opClass.channel);
	                        Append_JSON_Num_Int(currOpClass_obj, "Class",
	                                                            Curr_opClass.opClass);
	                        Append_JSON_Num_Int(currOpClass_obj, "TxPower",
	                                                            Curr_opClass.txPower);
	                        Append_JSON_String(currOpClass_obj, "TimeStamp",
	                        lwifi_p->curr_timestamp);

	                        Append_JSON_Object(radio_obj, "CurrentOperatingClasses",
	                            currOpClass_obj);
	                    }

	                    {
	                        json_object* Capabilty_obj = NULL;
	                        Capabilty_obj = Create_JSON_Object();

	                    {
	                        LCWL_DEV_CAPS caps = radioinfo->Capabilities;
	                        Append_JSON_String(Capabilty_obj, "HTCapabilities",
	                            caps.HTCapabilities);
	                        Append_JSON_String(Capabilty_obj, "VHTCapabilities",
	                            caps.VHTCapabilities);

	                        //WiFi6APRole
	                        {
	                            json_object* WiFi6APRole_obj = NULL;
	                            LCWL_DEV_WIFI6CAPS *wifi6caps = &(caps.WiFi6APRole);
	                            char *b64_ptr = NULL;

	                            WiFi6APRole_obj = Create_JSON_Object();

	                            Append_JSON_Bool(WiFi6APRole_obj, "HE160", wifi6caps->HE160);
	                            Append_JSON_Bool(WiFi6APRole_obj, "HE8080", wifi6caps->HE8080);

	                            cmsB64_encode((unsigned char*)&(wifi6caps->MCSNSS),
	                                          (4*sizeof(uint16_t)), &b64_ptr);

	                            Append_JSON_String(WiFi6APRole_obj, "MCSNSS", b64_ptr);
	                            cmsMem_free(b64_ptr);

	                            Append_JSON_Bool(WiFi6APRole_obj, "SUBeamformer",
	                                             wifi6caps->SUBeamformer);
	                            Append_JSON_Bool(WiFi6APRole_obj, "SUBeamformee",
	                                             wifi6caps->SUBeamformee);
	                            Append_JSON_Bool(WiFi6APRole_obj, "MUBeamformer",
	                                             wifi6caps->MUBeamformer);
	                            Append_JSON_Bool(WiFi6APRole_obj, "Beamformee80orLess",
	                                             wifi6caps->Beamformee80orLess);
	                            Append_JSON_Bool(WiFi6APRole_obj, "BeamformeeAbove80",
	                                             wifi6caps->BeamformeeAbove80);
	                            Append_JSON_Bool(WiFi6APRole_obj, "ULMUMIMO",
	                                             wifi6caps->ULMUMIMO);
	                            Append_JSON_Bool(WiFi6APRole_obj, "ULOFDMA",
	                                             wifi6caps->ULOFDMA);
	                            Append_JSON_Num_Int(WiFi6APRole_obj, "MaxDLMUMIMO",
	                                                              wifi6caps->MaxDLMUMIMO);
	                            Append_JSON_Num_Int(WiFi6APRole_obj, "MaxULMUMIMO",
	                                                              wifi6caps->MaxULMUMIMO);
	                            Append_JSON_Num_Int(WiFi6APRole_obj, "MaxDLOFDMA",
	                                                              wifi6caps->MaxDLOFDMA);
	                            Append_JSON_Num_Int(WiFi6APRole_obj, "MaxULOFDMA",
	                                                              wifi6caps->MaxULOFDMA);
	                            Append_JSON_Bool(WiFi6APRole_obj, "RTS", wifi6caps->RTS);
	                            Append_JSON_Bool(WiFi6APRole_obj, "MURTS", wifi6caps->MURTS);
	                            Append_JSON_Bool(WiFi6APRole_obj, "MultiBSSID",
	                                             wifi6caps->MultiBSSID);
	                            Append_JSON_Bool(WiFi6APRole_obj, "MUEDCA", wifi6caps->MUEDCA);
	                            Append_JSON_Bool(WiFi6APRole_obj, "TWTRequestor",
	                                             wifi6caps->TWTRequestor);
	                            Append_JSON_Bool(WiFi6APRole_obj, "TWTResponder",
	                                             wifi6caps->TWTResponder);
	                            Append_JSON_Bool(WiFi6APRole_obj, "SpatialReuse",
	                                             wifi6caps->SpatialReuse);
	                            Append_JSON_Bool(WiFi6APRole_obj, "AnticipatedChannelUsage",
	                                             wifi6caps->AnticipatedChannelUsage);
	                            Append_JSON_Object(Capabilty_obj, "WiFi6APRole",
	                                             WiFi6APRole_obj);
	                        }
	                    }

	                    if (radioinfo->Capable_opClasses.num_of_op_class > 0)
	                    {
	                        json_object* op_classes_obj = Create_JSON_Array();

	                        for (i = 0; i < radioinfo->Capable_opClasses.num_of_op_class; i++)
	                        {
	                            json_object* op_class_obj = Create_JSON_Object();
	                            json_object* nonOpChan_array = Create_JSON_Array();

	                            LCWL_OP_CLASS *op_classes =
	                                radioinfo->Capable_opClasses.op_classes;

	                            Append_JSON_Num_Int(op_class_obj, "Class",
	                                op_classes[i].op_class);
	                            Append_JSON_Num_Int(op_class_obj, "MaxTxPower",
	                                op_classes[i].max_txPower);
	                            Append_JSON_Num_Int(op_class_obj, "NumberOfNonOperChan",
	                                op_classes[i].num_of_non_opChannels);

	                            for (j = 0; j < op_classes[i].num_of_non_opChannels; j++)
	                            {
	                                json_object* ch_obj =
	                                    json_object_new_int(op_classes[i].non_opChannels[j]);
	                                Add_JSON_Array(nonOpChan_array, ch_obj);
	                            }
	                            Append_JSON_Object(op_class_obj, "NonOperable",
	                                nonOpChan_array);
	                            Add_JSON_Array(op_classes_obj, op_class_obj);
	                        }

	                        Append_JSON_Object(Capabilty_obj, "OperatingClasses",
	                            op_classes_obj);
	                    }
	                    Append_JSON_Object(radio_obj, "Capabilities", Capabilty_obj);
	                    }
	                    {
	                        json_object* cac_method_array = NULL;

	                        CreateCacMethodList(lwifi_p, radio_obj, &cac_method_array);
	                        if (cac_method_array)
	                        {
	                           Append_JSON_Object(radio_obj, "CACCapability",
	                                              cac_method_array);
	                        }
	                    }
	                }

// ScanResultList
	                {
	                    json_object* scanresult_array = NULL;
	                    if (RET_OK == CreateScanResultList(lwifi_p, radio_obj,
	                                    &scanresult_array))
	                    {
	                        Append_JSON_Object(radio_obj, "ScanResultList", scanresult_array);
	                    }
	                }

//UnassociatedStaList
	                {
	                    json_object* unassosta_array = NULL;
	                    if (RET_OK == CreateUnassocSTAList(lwifi_p, radio_obj,
	                                    &unassosta_array))
	                    {
	                        Append_JSON_Object(radio_obj, "UnassociatedSTAList",
	                                            unassosta_array);
	                    }
	                }
	                Add_JSON_Array(radio_array, radio_obj);
	            }
	        }
	    }
	    *out_list_obj = radio_array;
	}

	return ret;
}

json_object* CreateAAPList(const struct list_head *aap_list)
{
	json_object *aap_jarray = NULL;
	json_object *aap_jobj = NULL;
	struct list_head *pos = NULL;
	LCWL_AAP_ENTRY *aap_entry;

	aap_jarray = Create_JSON_Array();
	if (aap_jarray == NULL)
	{
		ERROR("Failed to allocate memory!");
		return NULL;
	}

	LIST_FOR_EACH(aap_list, pos)
	{
		aap_entry = bcontainer_of(pos, LCWL_AAP_ENTRY, hook);
		aap_jobj = Create_JSON_Object();
		if (aap_jobj)
		{
			char mac_addr[LEN_MIN] = {0};
			util_etoa((char *)mac_addr, (unsigned char *)&aap_entry->link_addr);
			Append_JSON_String(aap_jobj, "BSSID", (char *)&mac_addr);
			Append_JSON_Num_Int(aap_jobj, "LinkID", (int32_t)aap_entry->link_id);
			Add_JSON_Array(aap_jarray, aap_jobj);
		}
	}
	return aap_jarray;
}

json_object* CreateAffiliatedSTAList(const struct list_head *asta_list)
{
	json_object *asta_jarray = NULL;
	json_object *asta_jobj = NULL;
	struct list_head *pos = NULL;
	LCWL_ASTA_ENTRY *asta_entry;

	asta_jarray = Create_JSON_Array();
	if (asta_jarray == NULL)
	{
		ERROR("Failed to allocate memory!");
		return NULL;
	}

	LIST_FOR_EACH(asta_list, pos)
	{
		asta_entry = bcontainer_of(pos, LCWL_ASTA_ENTRY, hook);
		asta_jobj = Create_JSON_Object();
		if (asta_jobj)
		{
			char mac_addr[32] = {0};
			util_etoa((char *)&mac_addr, (unsigned char *)&asta_entry->addr);
			Append_JSON_String(asta_jobj, "MACAddress", (char *)&mac_addr);
			Add_JSON_Array(asta_jarray, asta_jobj);
		}
	}
	return asta_jarray;
}

json_object* CreateSTAMLDList(const struct list_head *stamld_list)
{
	json_object *stamld_jarray = NULL;
	json_object *stamld_jobj = NULL;
	struct list_head *pos = NULL;
	LCWL_STAMLD_ENTRY *stamld_entry;

	stamld_jarray = Create_JSON_Array();
	if (stamld_jarray == NULL)
	{
		ERROR("Failed to allocate memory!");
		return NULL;
	}

	LIST_FOR_EACH(stamld_list, pos)
	{
		stamld_entry = bcontainer_of(pos, LCWL_STAMLD_ENTRY, hook);
		stamld_jobj = Create_JSON_Object();
		if (stamld_jobj)
		{
			char mac_addr[32] = {0};
			json_object *asta_jarray = NULL;

			util_etoa((char *)&mac_addr, (unsigned char *)&stamld_entry->mld_addr);
			Append_JSON_String(stamld_jobj, "MLDMACAddress", (char *)&mac_addr);
			asta_jarray = CreateAffiliatedSTAList(&stamld_entry->asta_list);
			if (asta_jarray)
			{
				Append_JSON_Object(stamld_jobj, "AffiliatedSTA", asta_jarray);
			}
			Add_JSON_Array(stamld_jarray, stamld_jobj);
		}
	}
	return stamld_jarray;
}

json_object* CreateAPMLDList(const struct list_head *apmld_list)
{
	json_object *apmld_jarray = NULL;
	json_object *apmld_jobj = NULL;
	const LCWL_APMLD_ENTRY *apmld_entry = NULL;
	struct list_head *pos = NULL;

	apmld_jarray = Create_JSON_Array();
	if (apmld_jarray == NULL)
	{
		ERROR("Failed to allocate memory!");
		return NULL;
	}

	LIST_FOR_EACH(apmld_list, pos)
	{
		apmld_entry = bcontainer_of(pos, LCWL_APMLD_ENTRY, hook);
		apmld_jobj = Create_JSON_Object();
		if (apmld_jobj)
		{
			char mac_addr[LEN_MIN] = {0};
			json_object *aap_jarray = NULL;
			json_object *stamld_jarray = NULL;

			util_etoa((char *)mac_addr, (unsigned char *)&apmld_entry->mld_addr);
			Append_JSON_String(apmld_jobj, "MLDMACAddress", (char *)&mac_addr);

			aap_jarray = CreateAAPList(&apmld_entry->aap_list);
			Append_JSON_Object(apmld_jobj, "AffiliatedAP", aap_jarray);

			stamld_jarray = CreateSTAMLDList(&apmld_entry->stamld_list);
			Append_JSON_Object(apmld_jobj, "STAMLDList", stamld_jarray);

			Add_JSON_Array(apmld_jarray, apmld_jobj);
		}
	}
	return apmld_jarray;
}

json_object* CreatebSTAMLDObject(const struct lcwl_bstamld *bstamld)
{
	json_object *bstamld_jobj = NULL;
	json_object *absta_jarray = NULL;
	struct list_head *pos = NULL;
	char mac_addr[LEN_MIN] = {0};

	bstamld_jobj = Create_JSON_Object();
	if (bstamld_jobj == NULL)
	{
		ERROR("Failed to allocate memory!");
		return NULL;
	}

	util_etoa((char *)mac_addr, (unsigned char *)&bstamld->mld_addr);
	Append_JSON_String(bstamld_jobj, "MLDMACAddress", (char *)&mac_addr);

	util_etoa((char *)mac_addr, (unsigned char *)&bstamld->bssid);
	Append_JSON_String(bstamld_jobj, "BSSID", (char *)&mac_addr);

	absta_jarray = Create_JSON_Array();
	if (absta_jarray == NULL)
	{
		ERROR("Failed to allocate memory!");
		json_object_put(bstamld_jobj);
		return NULL;
	}

	LIST_FOR_EACH(&bstamld->affiliated_bsta_list, pos)
	{
		struct lcwl_affiliated_bsta_entry *absta_entry;
		char link_addr[LEN_MIN] = {0};
		json_object *link_addr_jobj;

		absta_entry = bcontainer_of(pos, LCWL_AFFILIATED_BSTA_ENTRY, hook);
		util_etoa((char *)link_addr, (unsigned char *)&absta_entry->link_addr);
		link_addr_jobj = json_object_new_string((const char *)&link_addr);
		Add_JSON_Array(absta_jarray, link_addr_jobj);
	}
	Append_JSON_Object(bstamld_jobj, "AffiliatedbSTAList", absta_jarray);
	return bstamld_jobj;
}

json_object* CreatebSTAMLDCfgObject(const struct lcwl_bstamld_config *bstamld_config)
{
	json_object *bstamld_config_jobj = NULL;

	bstamld_config_jobj = Create_JSON_Object();
	if (bstamld_config_jobj == NULL)
	{
		ERROR("Failed to allocate memory!");
		return NULL;
	}

	Append_JSON_Bool(bstamld_config_jobj, "EMLMREnabled", bstamld_config->EMLMREnabled);
	Append_JSON_Bool(bstamld_config_jobj, "EMLSREnabled", bstamld_config->EMLSREnabled);
	Append_JSON_Bool(bstamld_config_jobj, "STREnabled", bstamld_config->STREnabled);
	Append_JSON_Bool(bstamld_config_jobj, "NSTREnabled", bstamld_config->NSTREnabled);
	Append_JSON_Bool(bstamld_config_jobj, "TIDLinkMapNegotiation",
			bstamld_config->TIDLinkMapNegotiation);

	return bstamld_config_jobj;
}

int CreateDeviceList(Local_wifi_context *lwifi_p, json_object* parent_obj,
		json_object** out_list_obj)
{
	int ret = RET_FAIL;

	/* DeviceList */
	if (out_list_obj)
	{
		json_object* device_array = NULL;
		json_object* device_obj = NULL;
		json_object* radio_array = NULL;
		json_object* cac_status_array = NULL;
		int json_array_len = 0;
		int num_of_instance = 1; //Always be one in Single AP mode for now
		int i = 0;

		device_array  = Create_JSON_Array();

		for (i = 0; i < num_of_instance; i++)
		{
			device_obj = Create_JSON_Object();
			if (device_obj)
			{
				char manufacturer[BUFLEN_64] = {0};
				char boardid[BUFLEN_64] = {0};
				char serial_number[BUFLEN_64] = {0};
				char country[3] = {0};
				char *b64_ptr = NULL;

				lcwlu_get_intf_list(lwifi_p);

				CreateRadioList(lwifi_p, device_obj, &radio_array);

				Append_JSON_Num_Int(device_obj, "ID", i);

				json_array_len = (radio_array) ?
					json_object_array_length(radio_array) : 0;

				Append_JSON_Num_Int(device_obj, "NumberOfRadios", json_array_len);
				Append_JSON_Object(device_obj, "RadioList", radio_array);

				cmsB64_encode((unsigned char*)&"0", 1, &b64_ptr);
				Append_JSON_String(device_obj, "MultiAPCapabilities", b64_ptr);
				cmsMem_free(b64_ptr);

				Append_JSON_Num_Int(device_obj, "CollectionInterval", 0);

				lcwl_get_manufacturer(manufacturer, BUFLEN_64);
				lcwl_get_manufacturer_model(boardid, BUFLEN_64);
				lcwl_get_serial_number(serial_number, BUFLEN_64);
				Append_JSON_String(device_obj, "Manufacturer", manufacturer);
				Append_JSON_String(device_obj, "SoftwareVersion",
					CMS_RELEASE_VERSION);
				Append_JSON_String(device_obj, "ManufacturerModel", boardid);
				Append_JSON_String(device_obj, "SerialNumber", serial_number);

				if (json_array_len > 0)
				{
					lcwl_get_country("wl0", country, sizeof(country));
					Append_JSON_String(device_obj, "CountryCode", country);
				}

				Append_JSON_Bool(device_obj, "DFSEnable", true);

				CreateCACStatusList(lwifi_p, device_obj,
					json_array_len, &cac_status_array);
				Append_JSON_Object(device_obj, "CACStatus", cac_status_array);

				Add_JSON_Array(device_array, device_obj);

#ifdef BUILD_BCM_WLMLO
				json_object* apmld_jarray = NULL;
				json_object* bstamld_jobj = NULL;
				json_object* bstamld_cfg_jobj = NULL;

				/* APMLDList creation */
				INIT_LIST_HEAD(lwifi_p->apmld_list);
				lcwl_get_apmld_list(&lwifi_p->intf_list, &lwifi_p->apmld_list);

				/* Fill in bstamld data */
				INIT_LIST_HEAD(lwifi_p->bstamld.affiliated_bsta_list);
				lwifi_p->bstamld_max_links = MAX_MLO_LINKS;
				lcwl_get_bstamld(&lwifi_p->intf_list, &lwifi_p->bstamld,
						&lwifi_p->bstamld_config);

				/* Create json object for APMLD. */
				apmld_jarray = CreateAPMLDList(&lwifi_p->apmld_list);
				if (apmld_jarray != NULL)
				{
					Append_JSON_Object(device_obj, "APMLD", apmld_jarray);
				}

				/* Create json objects for bSTAMLD. */
				Append_JSON_Num_Int(device_obj, "bSTAMLDMaxLinks",
						lwifi_p->bstamld_max_links);

				bstamld_jobj = CreatebSTAMLDObject(&lwifi_p->bstamld);
				if (bstamld_jobj != NULL)
				{
					Append_JSON_Object(device_obj, "bSTAMLD", bstamld_jobj);
				}

				bstamld_cfg_jobj = CreatebSTAMLDCfgObject(&lwifi_p->bstamld_config);
				if (bstamld_cfg_jobj != NULL)
				{
					Append_JSON_Object(device_obj, "bSTAMLDConfig",
							bstamld_cfg_jobj);
				}
#endif /* BUILD_BCM_WLMLO */
			}
		}

		*out_list_obj = device_array;
	}

	return ret;
}

void dump_jobj(const char* func, unsigned int line, json_object* jlist)
{
	const char* str = NULL;
	if (jlist)
	{
		str = json_object_to_json_string(jlist);
		if (logLevel >= PRIV_LOGLEVEL_DEF)
		{
			printf("#### %s:%d ####\n", func, line);
			printf("%s\n", str ? str : "fail!!");
		}
	}
}

Local_wifi_context * init_Local_wifi_context()
{
	Local_wifi_context *lwifi_p = NULL;

	if ((lwifi_p = malloc(sizeof(Local_wifi_context))))
	{
		bzero(lwifi_p, sizeof(Local_wifi_context));
		INIT_LIST_HEAD(lwifi_p->intf_list);
	}

	return lwifi_p;
}

int free_Local_wifi_context(Local_wifi_context *lwifi_p)
{
	int ret = RET_FAIL;

	if (lwifi_p)
	{
		LCWL_INTF_ENTRY *intf_seek = NULL;

		LIST_FOR_EACH_SAFE_POS((&(lwifi_p->intf_list)), intf_seek, LCWL_INTF_ENTRY, hook)
		{
			if (intf_seek->radio_info)
			{
				LCWL_RADIO_INFO* radio_info =
					(LCWL_RADIO_INFO*)intf_seek->radio_info;
				if (radio_info->Capable_opClasses.op_classes)
				{
					free(radio_info->Capable_opClasses.op_classes);
				}
				free(radio_info);
			}
			if (intf_seek->bss_info)
			{
				free(intf_seek->bss_info);
			}
			free(intf_seek);
		}
#ifdef BUILD_BCM_WLMLO
		lcwl_free_apmld_list(&lwifi_p->apmld_list);
		lcwl_free_affiliated_bsta_list(&lwifi_p->bstamld.affiliated_bsta_list);
#endif /* BUILD_BCM_WLMLO */
		free(lwifi_p);
		ret = RET_OK;
	}
	return ret;
}


int Collect_Local_Wifi(void **pBuf)
{
	int ret = RET_OK;
	Local_wifi_context *lwifi_p = NULL;
	json_object* parent_obj = NULL;
	json_object* Network_Obj = NULL;

	if ((lwifi_p = init_Local_wifi_context()))
	{
		lwifi_p->jobj = (void *) Create_JSON_Object();

		if (1)
		{
			parent_obj = lwifi_p->jobj;
			Network_Obj = Create_JSON_Object();
			Append_JSON_Object(parent_obj, "wfa-dataelements:Network", Network_Obj);
		}

		{
		util_get_curr_timestamp(lwifi_p->curr_timestamp, LEN_MID);
		DEBUG("time:%s", lwifi_p->curr_timestamp);
		}

		if (Network_Obj)
		{
			json_object* device_array = NULL;
			int json_array_len = 0;
			parent_obj = Network_Obj;

			Append_JSON_String(parent_obj, "ID", "Local Wireless");
			Append_JSON_String(parent_obj, "TimeStamp", lwifi_p->curr_timestamp);

			Append_JSON_String(parent_obj, "ControllerID", "");

			/* DeviceList */
			CreateDeviceList(lwifi_p, parent_obj, &device_array);

			json_array_len = (device_array) ?
				json_object_array_length(device_array) : 0;

			Append_JSON_Num_Int(parent_obj, "NumberOfDevices", json_array_len);
			Append_JSON_Object(parent_obj, "DeviceList", device_array);

		}

		dump_jobj(__FUNCTION__, __LINE__, (json_object*)lwifi_p->jobj);

		/* Send lwifi_p->jobj to Encaplation thread for Update */
		*pBuf = (void*)lwifi_p->jobj;

		/* Deinit Local_wifi_context *lwifi_p, but keep JSON : lwifi_p->jobj, */
		free_Local_wifi_context(lwifi_p);

	}

	return ret;
}

void Local_Wifi_Socket_init()
{
	int i = 0;
	int socket = -1;
	char ifname[LEN_MIN] = "";
//	lcwlu_get_intf_list(lwifi_p);
//per physical intf

	/* Only wlX gets a PF_PACKET/ETHER_TYPE_BRCM socket. Never open one on
	 * the LAN bridge: frames received there come from wired LAN hosts and
	 * are forgeable.
	 */
	for (i = 0; i < MAX_LOCAL_RADIO_NUM; i++)
	{
		snprintf(ifname, sizeof(ifname), "wl%d", i);
		socket = -1;

		if (RET_OK == lcwl_exist_netdev(ifname))
		{
			lcwl_drvsocket_init(ifname, &(socket));
			DEBUG("%s: ifname:%s fd:%d", __FUNCTION__, ifname, socket);
		}

		if (socket != -1)
		{
			DRV_SOCKET_INTF* drvsocket_intf = NULL;
			drvsocket_intf = calloc(1, sizeof(DRV_SOCKET_INTF));
			INIT_LIST_HEAD(drvsocket_intf->hook);
			drvsocket_intf->socket = socket;
			(void)strlcpy(drvsocket_intf->ifname, ifname,
					sizeof(drvsocket_intf->ifname));

			// wifi:1
			drvsocket_intf->type = 1;

			if (!g_drvsocket_intf)
			{
				g_drvsocket_intf = calloc(1, sizeof(DRV_SOCKET_INTF));
				INIT_LIST_HEAD(g_drvsocket_intf->hook);
				g_drvsocket_intf->socket = -1;
			}

			list_add(&(g_drvsocket_intf->hook), &(drvsocket_intf->hook));
		}
	}
}


void Local_Wifi_Socket_Deinit()
{
	DRV_SOCKET_INTF* drvsocket_seek = NULL;

	LIST_FOR_EACH_SAFE_POS(&(g_drvsocket_intf->hook), drvsocket_seek,
		DRV_SOCKET_INTF, hook)
	{
		if (drvsocket_seek->socket >= 0)
		{
			close(drvsocket_seek->socket);
		}
	}
}


int Local_Wifi_Socket_Set(fd_set *readFds)
{
	int max_fd = -1;
	DRV_SOCKET_INTF* drvsocket_seek = NULL;

	//per physical intf
	LIST_FOR_EACH_SAFE_POS(&(g_drvsocket_intf->hook), drvsocket_seek,
		DRV_SOCKET_INTF, hook)
	{
		if (drvsocket_seek->socket >= 0)
		{
			FD_SET(drvsocket_seek->socket, readFds);
			max_fd = (max_fd > drvsocket_seek->socket) ?
				max_fd : drvsocket_seek->socket;

			//DEBUG("%s: fd:%d", __FUNCTION__, drvsocket_seek->socket);
		}
	}
	return max_fd;
}

void Local_Wifi_Socket_recv(int fd, const char *sock_ifname)
{ //RECV EVENT ...
	lcwl_drvsocket_recv(fd, sock_ifname);
}


int Local_Wifi_Socket_handler(fd_set *readFds)
{
	int handled = 0;
	int socket = -1;
	DRV_SOCKET_INTF* drvsocket_seek = NULL;

	//per physical intf
	LIST_FOR_EACH_SAFE_POS(&(g_drvsocket_intf->hook), drvsocket_seek,
		DRV_SOCKET_INTF, hook)
	{
		socket = drvsocket_seek->socket;

		if (socket >= 0)
		{
			if (!FD_ISSET(socket, readFds))
			{
				continue;
			}

			Local_Wifi_Socket_recv(socket, drvsocket_seek->ifname);
			FD_CLR(socket, readFds);
			handled++;
		}
	}
	return handled;
}


void Local_Wifi_Scan_trigger(void)
{
	DRV_SOCKET_INTF* drvsocket_seek = NULL;

	//per physical intf
	LIST_FOR_EACH_SAFE_POS(&(g_drvsocket_intf->hook), drvsocket_seek,
		DRV_SOCKET_INTF, hook)
	{
		if (drvsocket_seek->type == 1)
			lcwl_trigger_scan(drvsocket_seek->ifname);
	}
}
