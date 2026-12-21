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
#include "wbd_dataelms_jsonc_utils.h"
#include "wbd_dataelms_list.h"
#include "ieee1905_utils.h"
#include "wbd_shared.h"
#include "genutil_bcmstdlib_s.h"

/* Include association frame parser */
#include "assoc_frame_parser.h"

typedef struct chscan_group_item
{
	struct list_head hook;
	unsigned char opclass;
	void* ptr; //ieee1905_chscan_result_item ptr
} _chscan_item;

typedef struct chscan_opclass_group
{
	struct list_head hook;
	_OpClassScan_t opclass_wb;
	struct list_head chan_list;
} _chscan_group;

#define VHTCAP_BUFF_LEN 6
static unsigned short auth_type_support[] =
{
	IEEE1905_AUTH_WPAPSK,
	IEEE1905_AUTH_WPA2PSK,
	IEEE1905_AUTH_SAE,
	IEEE1905_AUTH_DPP,
	IEEE1905_AUTH_SAE_EXT
};

static const char i5MediaTypeStrings[][20] =
{
	"IEEE 802.3u",
	"IEEE 802.3ab",
	"IEEE 802.11b",
	"IEEE 802.11g",
	"IEEE 802.11a",
	"IEEE 802.11n 2.4",
	"IEEE 802.11n 5.0",
	"IEEE 802.11ac",
	"IEEE 802.11ad",
	"IEEE 802.11af",
	"IEEE 802.11ax",
	"IEEE 802.11be",
	"IEEE 1901 Wavelet",
	"IEEE 1901 FFT",
	"MoCAv1.1",
	"Generic PHY"
};


/* ===================== local utility functions ===================== */
static i5_dm_1905_neighbor_type *i5DmGetNeigByPeerAlMac(i5_dm_device_type *pdmdev,
unsigned char *neighbor1905_al_mac_address)
{
	i5_dm_1905_neighbor_type *neighbor = NULL;
	i5_dm_1905_neighbor_type *target_neighbor = NULL;

	/* For all 1905 Neighbors */
	for (neighbor = pdmdev->neighbor1905_list.ll.next;
		 neighbor; neighbor = neighbor->ll.next)
	{
		if ((memcmp(neighbor->Ieee1905Id,
				neighbor1905_al_mac_address, MAC_ADDR_LEN) == 0))
		{
			target_neighbor = neighbor;
			break;
		}
	}

	return target_neighbor;
}

static i5_dm_device_type *i5DmGetParentDev(i5_dm_device_type *pdmdev)
{
	//Or just call i5DmFindNeighborsParentDevice();
	if (pdmdev) {
		return pdmdev->parentDevice;
	}
	return NULL;
}

static __attribute__ ((unused)) i5_dm_device_type *i5DmGetCtrlAgentDev()
{
	i5_dm_device_type *pCtrlAgent = NULL;
	i5_dm_device_type *iter_agt = NULL;
	/* Traverse Network Topology's Each Agent */
	foreach_i5glist_item(iter_agt, i5_dm_device_type,
		i5_dm_network_topology.device_list) {

		if (I5_IS_CTRLAGENT(iter_agt->flags)) {
			pCtrlAgent = iter_agt;
		}
	}
	return pCtrlAgent;
}

static i5_dm_1905_neighbor_type *i5DmGetBHNeighborByDev(i5_dm_device_type *pdmdev)
{
	i5_dm_device_type *pParentDev = NULL;
	i5_dm_1905_neighbor_type *neighbor = NULL;

	if (pdmdev)
	{
		if (I5_IS_MULTIAP_CONTROLLER(pdmdev->flags) || I5_IS_CTRLAGENT(pdmdev->flags))
		{//Current dev is Controller or CtrlAgent
			return NULL;
		}
	}

	pParentDev = i5DmGetParentDev(pdmdev);

	if (pParentDev)
	{
		neighbor = i5DmGetNeigByPeerAlMac(pdmdev, pParentDev->DeviceId);
	}

	return neighbor;
}

/* Assume active backhaul is the link that direction to Controller Agent */
static i5_dm_interface_type *i5DmFindActiveBHIntfFromDevice(i5_dm_device_type *pdmdev)
{
	i5_dm_interface_type *ret_pdmif = NULL;

	if (pdmdev)
	{
		i5_dm_1905_neighbor_type *neighbor = NULL;

		neighbor = i5DmGetBHNeighborByDev(pdmdev);

		if (neighbor)
		{
			ret_pdmif = i5DmInterfaceFind(pdmdev, neighbor->LocalInterfaceId);
		} else
		{
#if 0
			ERROR("#### dev["I5_MAC_DELIM_FMT"] no bh neig ...\n",
				I5_MAC_PRM(pdmdev->DeviceId));
#endif
		}

	}

	return ret_pdmif;
}

/* Find bSTA interface in a device */
#define i5DmFindBStaFromDevice i5DmFindActiveBHIntfFromDevice

static char const* i5GetNameForMediaType(unsigned short mediaType)
{
	switch (mediaType) {
		case I5_MEDIA_TYPE_FAST_ETH:
			return i5MediaTypeStrings[0];
		case I5_MEDIA_TYPE_GIGA_ETH:
			return i5MediaTypeStrings[1];
		case I5_MEDIA_TYPE_WIFI_B:
			return i5MediaTypeStrings[2];
		case I5_MEDIA_TYPE_WIFI_G:
			return i5MediaTypeStrings[3];
		case I5_MEDIA_TYPE_WIFI_A:
			return i5MediaTypeStrings[4];
		case I5_MEDIA_TYPE_WIFI_N24:
			return i5MediaTypeStrings[5];
		case I5_MEDIA_TYPE_WIFI_N5:
			return i5MediaTypeStrings[6];
		case I5_MEDIA_TYPE_WIFI_AC:
			return i5MediaTypeStrings[7];
		case I5_MEDIA_TYPE_WIFI_AD:
			return i5MediaTypeStrings[8];
		case I5_MEDIA_TYPE_WIFI_AF:
			return i5MediaTypeStrings[9];
		case I5_MEDIA_TYPE_WIFI_AX:
			return i5MediaTypeStrings[10];
		case I5_MEDIA_TYPE_WIFI_BE:
			return i5MediaTypeStrings[11];
		case I5_MEDIA_TYPE_1901_WAVELET:
			return i5MediaTypeStrings[12];
		case I5_MEDIA_TYPE_1901_FFT:
			return i5MediaTypeStrings[13];
		case I5_MEDIA_TYPE_MOCA_V11:
			return i5MediaTypeStrings[14];
		default:
		 return i5MediaTypeStrings[15];
		}
}

/* =========================================================== */

/* ===================== Common retrieve functions ===================== */
int wbd_dataelms_i5dm_retrieve
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
 void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;

	if (src_data_ptr && priv_data && hint && out)
	{
		if (hint->type != HINT_NONE)
		{
			*out = (void *)((src_data_ptr) + (hint->offset));
			ret = RET_OK;
		}
	}
	return ret;
}

/* retrieve src_data_ptr from intf_stack i5dm_inst_ptr with specific inst_type */
int wbd_dataelms_i5dm_retrieve_inst_type
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
 void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;
	traversal_stack *curr_stack = NULL;

	if (priv_data)
		curr_stack = &(((instance_walk_data *)priv_data)->curr_stack);

	if (curr_stack)
	{
		//replace i5 struct point src_data_ptr by hint->inst_type
		src_data_ptr = (curr_stack->i5dm_inst_ptr[hint->inst_type]);
	} else
	{
		return ret;
	}

	return wbd_dataelms_i5dm_retrieve(inst_type, src_data_ptr,
	             priv_data, hint, out, out_len, out_flag);
}


int wbd_dataelms_i5dm_retrieve_none
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
 void** out, unsigned int *out_len, unsigned int *out_flag)
{
	return RET_OK;
}

int wbd_dataelms_i5dm_retrieve_curr_timestamp
(INSTANCE_TYPE inst_type, void* src_data_ptr, void* priv_data, hint_data *hint,
 void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;
	char *curr_timestamp = NULL;

	if (collect_TS[0] != 0)
	{
		*out = collect_TS;
		ret = RET_OK;
	}
	else if ((curr_timestamp = malloc(64)))
	{
		wbd_dataelms_utils_get_curr_timestamp(curr_timestamp, 64);
		*out = curr_timestamp;
		*out_flag = RETR_FLAG_MEMREL;
		ret = RET_OK;
	}
	return ret;
}

// Note: the src should be the type of "time_t"
int wbd_dataelms_i5dm_retrieve_timestamp
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
 void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;

	if (src_data_ptr && priv_data && hint && out)
	{
		if (hint->type != HINT_NONE)
		{
			char *buff = NULL;
			size_t buff_sz = WBD_MAX_BUF_64;
			if ((buff = calloc(1, buff_sz)))
			{
				size_t len = 0;
				time_t *tt = (void *)((src_data_ptr) + (hint->offset));
				struct tm *tm = gmtime(tt);

				len = strftime(buff, buff_sz, "%Y-%m-%dT%H:%M:%S", tm);
				if (len < buff_sz)
				{
					// time_t doesn't have microsec. info
					snprintf(buff+len, buff_sz-len, ".00000Z");
				}
				*out = buff;
				*out_flag = RETR_FLAG_MEMREL;
				ret = RET_OK;
			}
		}
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_constant
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
 void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;
	int alloc_len = 0;

	if (hint && out)
	{
		if (hint->type == HINT_CONSTANT_STR)
		{
			char *strbuf = NULL;

			if (!hint->str)
			{
				return ret;
			}

			alloc_len = strlen(hint->str);
			if (alloc_len && (strbuf = malloc(alloc_len+1)))
			{
				snprintf(strbuf, alloc_len+1, "%s", (hint->str));
				*out = strbuf;
				*out_flag = RETR_FLAG_MEMREL;
				ret = RET_OK;
			}
		}
		else if (hint->type == HINT_CONSTANT_INT)
		{
			int *intbuf = NULL;

			if ((intbuf = malloc(sizeof(int))))
			{
				*intbuf = hint->val;
				*out = (void *) intbuf;
				*out_flag = RETR_FLAG_MEMREL;
				ret = RET_OK;
			}
		}
	}
	return ret;
}

// Check if a bit is set or not.
//  - return 1: set and 0: not set, if hint type is HINT_OFFSET_BIT
//  - return 1: not set and 0: set, if hint type is HINT_OFFSET_BIT_INV
int wbd_dataelms_i5dm_retrieve_bit_is_set
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
 void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;
	unsigned int *buf = NULL;

	if (src_data_ptr && priv_data && hint && out)
	{
		unsigned int val = 0x00;
		void* ptr = NULL;

		ptr = (src_data_ptr) + (hint->offset);

		switch (hint->sz)
		{
			case sizeof(unsigned char) :
				val = *((unsigned char *)(ptr));
			break;

			case sizeof(unsigned short):
				val = *((unsigned short *)(ptr));
			break;

			case sizeof(unsigned int)  :
				val = *((unsigned int *)(ptr));
			break;

#if 0
			case sizeof(unsigned long) :
				val = *((unsigned long *)(ptr));
			break;
#endif
			default:
				ptr = NULL;
				ret = RET_FAIL;
			break;
		}


		if (ptr && (buf = malloc(sizeof(unsigned int))))
		{
			if (hint->type == HINT_OFFSET_BIT_INV) // is not set
				*buf = ((val & (hint->mask)) == 0);
			else // is set
				*buf = ((val & (hint->mask)) != 0);
			*out = (void *) buf;
			*out_flag = RETR_FLAG_MEMREL;
			ret = RET_OK;
		}
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_bit_is_set_inst_type
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
 void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;
	traversal_stack *curr_stack = NULL;

	if (priv_data)
		curr_stack = &(((instance_walk_data *)priv_data)->curr_stack);

	if (curr_stack)
	{
		//replace i5 struct point src_data_ptr by hint->inst_type
		src_data_ptr = (curr_stack->i5dm_inst_ptr[hint->inst_type]);
	} else
	{
		return ret;
	}

	return wbd_dataelms_i5dm_retrieve_bit_is_set(inst_type, src_data_ptr,
	             priv_data, hint, out, out_len, out_flag);

}

int wbd_dataelms_i5dm_retrieve_bit_val
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
 void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;
	unsigned int *buf = NULL;

	if (src_data_ptr && priv_data && hint && out)
	{
		unsigned int val = 0x00;
		void* ptr = NULL;

		ptr = (src_data_ptr) + (hint->offset);

		switch (hint->sz)
		{
			case sizeof(unsigned char) :
				val = *((unsigned char *)(ptr));
			break;

			case sizeof(unsigned short):
				val = *((unsigned short *)(ptr));
			break;

			case sizeof(unsigned int)  :
				val = *((unsigned int *)(ptr));
			break;

#if 0
			case sizeof(unsigned long) :
				val = *((unsigned long *)(ptr));
			break;
#endif
			default:
				ptr = NULL;
				ret = RET_FAIL;
			break;
		}


		if (ptr && (buf = malloc(sizeof(unsigned int))))
		{
			*buf = ((val & (hint->mask)) >> (hint->shift));
			*out = (void *)buf;
			*out_flag = RETR_FLAG_MEMREL;
			ret = RET_OK;
		}
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_ether_addr
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
 void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;

	if (src_data_ptr && priv_data && hint && out)
	{
		char mac_str[MAC_STR_LEN + 1] = {0};
		struct ether_addr *mac = ((src_data_ptr) + (hint->offset));

		snprintf(mac_str, MAC_STR_LEN + 1, MACF, ETHERP_TO_MACF(mac));
		*out = (void *) strdup(mac_str);
		*out_flag = RETR_FLAG_MEMREL;
		ret = RET_OK;
	}
	return ret;
}

/* =========================================================== */

/* ===================== Specific retrieve functions ===================== */
int wbd_dataelms_i5dm_retrieve_radio_is_enabled
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;
	unsigned int *buf = NULL;

	if (src_data_ptr && priv_data && hint && out)
	{
		unsigned int ifr_status = 0x00;
		void* ptr = NULL;

		ptr = (void *)((src_data_ptr) + (hint->offset));
		ifr_status = *((unsigned int *)(ptr));

		if ((buf = malloc(sizeof(unsigned int))))
		{
			/* (interfaceType->Status == 2) means "DOWN", otherwise "UP" */
			*buf = (ifr_status == 2) ? 0 : 1;
			*out = (void *)buf;
			*out_flag = RETR_FLAG_MEMREL;
			ret = RET_OK;
		}
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_controllerID
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;

	if (src_data_ptr && priv_data && hint && out)
	{
		i5_dm_network_topology_type *network = (i5_dm_network_topology_type*)src_data_ptr;

		*out = (void *)&(network->selfDevice->DeviceId);
		ret = RET_OK;
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_colocatedAgentID
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;

	if (src_data_ptr && priv_data && hint && out)
	{
		i5_dm_network_topology_type *network = (i5_dm_network_topology_type*)src_data_ptr;
		i5_dm_device_type *device = NULL;

		foreach_i5glist_item(device, i5_dm_device_type, network->device_list) {
			if (I5_IS_CTRLAGENT(device->flags)) {
				*out = (void *)&(device->DeviceId);
				break;
			}
		}
		/* return RET_OK even if no any data collected */
		ret = RET_OK;
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_steeringConfig
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;

	if (src_data_ptr && priv_data && hint && out)
	{
		traversal_stack *curr_stack = &(((instance_walk_data *)priv_data)->curr_stack);
		i5_dm_device_type *device =
			(i5_dm_device_type *)(curr_stack->i5dm_inst_ptr[INSTANCE_DEVICE]);
		ieee1905_glist_t *list = &i5_config.policyConfig.steercfg_bss_list;
		dll_t *item_p, *next_p;

		if (list->count == 0)
		{
			// no entry, just return OK
			return RET_OK;
		}

		/* BSS radio id list. */
		for (item_p = dll_head_p(&list->head);
				!dll_end(&list->head, item_p);
				item_p = next_p)
		{
			ieee1905_bss_steer_config *bss;
			next_p = dll_next_p(item_p);
			bss = (ieee1905_bss_steer_config*)item_p;

			/* only for its interfaces */
			if (i5DmInterfaceFind(device, bss->mac))
			{
				//WBD_ERROR("policy=0x%x," I5_MAC_DELIM_FMT "\n",
				//bss->policy, I5_MAC_PRM(bss->mac));
				*out = (void *)((void*)(bss) + (hint->offset));
				break;
			}
		}
		ret = RET_OK;
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_metricReportConfig
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;

	if (src_data_ptr && priv_data && hint && out)
	{
		traversal_stack *curr_stack = &(((instance_walk_data *)priv_data)->curr_stack);
		i5_dm_device_type *device =
			(i5_dm_device_type *)(curr_stack->i5dm_inst_ptr[INSTANCE_DEVICE]);
		ieee1905_glist_t *list = &i5_config.policyConfig.metricrpt_config.ifr_list;
		dll_t *item_p, *next_p;

		/* BSS radio id list. */
		for (item_p = dll_head_p(&list->head);
				!dll_end(&list->head, item_p);
				item_p = next_p)
		{
			ieee1905_ifr_metricrpt *bss;
			next_p = dll_next_p(item_p);
			bss = (ieee1905_ifr_metricrpt*)item_p;

			/* only for its interfaces */
			if (i5DmInterfaceFind(device, bss->mac))
			{
				//WBD_ERROR("" I5_MAC_DELIM_FMT "\n", I5_MAC_PRM(bss->mac));
				//WBD_ERROR("sta_mtrc_rssi_thld=%d\n", bss->sta_mtrc_rssi_thld);
				//WBD_ERROR("sta_mtrc_rssi_hyst=%d\n", bss->sta_mtrc_rssi_hyst);
				//WBD_ERROR("ap_mtrc_chan_util=%d\n", bss->ap_mtrc_chan_util);
				//WBD_ERROR("sta_mtrc_policy_flag=%d\n", bss->sta_mtrc_policy_flag);
				if (hint->type == HINT_OFFSET)
				{
					*out = (void *)((void*)(bss) + (hint->offset));
					ret = RET_OK;
				}
				else if (hint->type == HINT_OFFSET_BIT)
				{
					ret = wbd_dataelms_i5dm_retrieve_bit_is_set(inst_type,
							(void*)bss, priv_data, hint,
							out, out_len, out_flag);
				}
				break;
			}
		}
		ret = RET_OK;
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_byteCounterUnits
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;

	if (src_data_ptr && priv_data && hint && out)
	{
		// Currently the src_data_ptr is pointing to an i5_dm_bss_type object(BSS),
		// but the data we want to collect is located at its Device object.
		// Here we are trying to get the pointer of its Device object recorded
		// from current traversal_stack.
		traversal_stack *curr_stack = &(((instance_walk_data *)priv_data)->curr_stack);
		i5_dm_device_type *device =
			(i5_dm_device_type *)(curr_stack->i5dm_inst_ptr[INSTANCE_DEVICE]);

		// not allowed to access your descendant inst ptr since it is not ready here yet.
		if ((inst_type > INSTANCE_DEVICE) && device)
		{
			*out = (void *)(((void*)device) + (hint->offset));
			ret = RET_OK;
		}
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_sta_lastConnectTime
(INSTANCE_TYPE inst_type, void* src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;
	unsigned int *buf = NULL;

	if (src_data_ptr && priv_data && hint && out)
	{
		struct timeval now;
		struct timeval  *assoc_tm = ((src_data_ptr) + (hint->offset));
		unsigned int time_elapsed;

		gettimeofday(&now, NULL);
		time_elapsed = (now.tv_sec - assoc_tm->tv_sec);
		if ((buf = malloc(sizeof(unsigned int))))
		{
			*buf = time_elapsed;
			*out = (void *)buf;
			*out_flag = RETR_FLAG_MEMREL;
			ret = RET_OK;
		}
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_bss_band_list
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;
	char *strbuf = NULL;

	if (src_data_ptr && priv_data && hint && out)
	{
		char band_list[WBD_MAX_BUF_128] = "";
		unsigned char *bands = ((src_data_ptr) + (hint->offset));

		/* the format of the output buff must be like
		  * "<band1>,<band2>,<band3>,...,<bandX>,"
		  */
		if (*bands & BAND_2G)
		{
			(void)strlcat(band_list, "2.4,", sizeof(band_list));
		}
		if (*bands & BAND_5GL) //(channel >= 36 && channel <= 64)
		{
			//36-48: UNII-1, 52-64: UNII-2a
			(void)strlcat(band_list, "5_UNII_1,5_UNII_2,", sizeof(band_list));
		}
		if (*bands & BAND_5GH) //(channel >= 100)
		{
			// > 100: UNII-2c and UNII-3
			if (*bands & BAND_5GL)
			{
				(void)strlcat(band_list, "5_UNII_3,", sizeof(band_list));
			}
			else
			{
				(void)strlcat(band_list, "5_UNII_2,5_UNII_3,", sizeof(band_list));
			}
		}
		if (*bands & BAND_6G)
		{
			(void)strlcat(band_list, "6_UNII_5,6_UNII_6,6_UNII_7,6_UNII_8,",
				sizeof(band_list));
		}

		if (strlen(band_list) > 0 && (strbuf = strdup(band_list)))
		{
			*out = strbuf;
			*out_flag = RETR_FLAG_MEMREL;
			ret = RET_OK;
		}
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_bss_akm_list
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;
	//int alloc_len = 0;
	char *strbuf = NULL;

	if (src_data_ptr && priv_data && hint && out)
	{
		int i;
		char akm_list[WBD_MAX_BUF_64] = "";
		unsigned short *akm_type = ((src_data_ptr) + (hint->offset));

		/* the format of the output buff must be like
		  * "<akm1>,<akm2>,<akm3>,...,<akmX>,"
		  */
		for (i = 0; i < sizeof(auth_type_support)/sizeof(unsigned short); i++)
		{
			switch (*akm_type & auth_type_support[i])
			{
				case IEEE1905_AUTH_WPAPSK:
				case IEEE1905_AUTH_WPA2PSK:
					(void)strlcat(akm_list, "psk,", sizeof(akm_list));
					break;
				case IEEE1905_AUTH_DPP:
					(void)strlcat(akm_list, "dpp,", sizeof(akm_list));
					break;
				case IEEE1905_AUTH_SAE:
				case IEEE1905_AUTH_SAE_EXT:
					(void)strlcat(akm_list, "sae,", sizeof(akm_list));
					break;
				default:
					break;
			}
		}
		if (strlen(akm_list))
		{
			(void)strlcat(akm_list, "SuiteSelector,", sizeof(akm_list));
			if ((strbuf = strdup(akm_list)))
			{
				*out = strbuf;
				*out_flag = RETR_FLAG_MEMREL;
				ret = RET_OK;
			}
		}
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_bss_akm_suite_selector
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;
	char *strbuf = NULL;
	int set = 0;

	if (src_data_ptr && priv_data && hint && out)
	{
		int i;
		char suite_selector[9] = ""; //4-octet hex-encoded value
		unsigned short *akm_type = ((src_data_ptr) + (hint->offset));

		for (i = 0; i < sizeof(auth_type_support)/sizeof(unsigned short); i++)
		{
			switch (*akm_type & auth_type_support[i])
			{
				case IEEE1905_AUTH_WPAPSK:
				case IEEE1905_AUTH_WPA2PSK:
					snprintf(suite_selector, sizeof(suite_selector),
							"000FAC02");
					set = 1;
					break;
				case IEEE1905_AUTH_DPP:
					snprintf(suite_selector, sizeof(suite_selector),
							"506F9A02");
					set = 1;
					break;
				case IEEE1905_AUTH_SAE:
				case IEEE1905_AUTH_SAE_EXT:
					snprintf(suite_selector, sizeof(suite_selector),
							"000FAC08");
					set = 1;
					break;
				default:
					break;
			}
			if (set)
			{
				break;
			}
		}
		if (set && (strbuf = strdup(suite_selector)))
		{
			*out = (void *)strbuf;
			*out_flag = RETR_FLAG_MEMREL;
			ret = RET_OK;
		}
	}
	return ret;
}


int wbd_dataelms_i5dm_retrieve_bss_hual_type_list
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;
	char *strbuf = NULL;

	if (src_data_ptr && priv_data && hint && out)
	{
		char hual_type_list[WBD_MAX_BUF_128] = "";
		unsigned char *map_flag = ((src_data_ptr) + (hint->offset));

		/* the format of the output buff must be like
		  * "<hual_type1>,<hual_type2>,<hual_type3>,...,<hual_typeX>,"
		  */

		if (*map_flag & IEEE1905_MAP_FLAG_FRONTHAUL)
		{
			(void)strlcat(hual_type_list, "Fronthaul,", sizeof(hual_type_list));
		}
		if (*map_flag & IEEE1905_MAP_FLAG_BACKHAUL)
		{
			(void)strlcat(hual_type_list, "Backhaul,", sizeof(hual_type_list));
		}
		if (strlen(hual_type_list) > 0 && (strbuf = strdup(hual_type_list)))
		{
			*out = strbuf;
			*out_flag = RETR_FLAG_MEMREL;
			ret = RET_OK;
		}
	}
	return ret;
}

//int wbd_dataelms_i5dm_retrieve_steeringDisallowedSTAList
/* return a comma-separated list of MAC Addresses */
int wbd_dataelms_i5dm_retrieve_maclist
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;
	int alloc_len = 0;
	char *strbuf = NULL;

	if (src_data_ptr && priv_data && hint && out)
	{
		ieee1905_glist_t *list = ((src_data_ptr) + (hint->offset));
		dll_t *item_p, *next_p;
		ieee1905_sta_list *sta;

		if (list->count == 0)
		{
			// no entry, just return OK
			return RET_OK;
		}
		//WBD_ERROR("list count=%d\n", list->count);

		// LEN(MAC string + ",") * (num. of MACs)
		alloc_len = (MAC_STR_LEN + 1) * list->count;
		if (alloc_len && (strbuf = calloc(1, alloc_len + 1)))
		{
			char mac_str[MAC_STR_LEN + 2] = {0};

			/* For each item in the list */
			for (item_p = dll_head_p(&list->head);
				!dll_end(&list->head, item_p);
				item_p = next_p)
			{
				next_p = dll_next_p(item_p);
				sta = (ieee1905_sta_list*)item_p;
				snprintf(mac_str, sizeof(mac_str),
						"%02hhX:%02hhX:%02hhX:%02hhX:%02hhX:%02hhX,",
						(sta->mac)[0], (sta->mac)[1], (sta->mac)[2],
						(sta->mac)[3], (sta->mac)[4], (sta->mac)[5]);
				(void)strlcat(strbuf, mac_str, alloc_len + 1);
			}
			/* the format of the output buff must be like
			  * "<MAC1>,<MAC2>,<MAC3>,...,<MACX>,"
			  */
			*out = strbuf;
			*out_flag = RETR_FLAG_MEMREL;
			ret = RET_OK;
		}
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_coordinatedCACAllowed
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;
	unsigned int *buf = NULL;

	if (src_data_ptr && priv_data && hint && out)
	{
		i5_dm_interface_type *pdmif = NULL;
		unsigned int allow = 0;

		foreach_i5glist_item(pdmif, i5_dm_interface_type,
			((i5_dm_device_type*)src_data_ptr)->interface_list)
		{
			if (!i5DmIsInterfaceWireless(pdmif->MediaType))
			{
				continue;
			}
			if (pdmif->ApCaps.cac_cap != NULL)
			{
				allow = 1;
				break;
			}
		}

		if ((buf = malloc(sizeof(unsigned int))))
		{
			*buf = allow;
			*out = (void *) buf;
			*out_flag = RETR_FLAG_MEMREL;
			ret = RET_OK;
		}
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_staSteeringState
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;
	unsigned int *buf = NULL;

	//Indicates if EasyMesh controller-initiated
	//station steering is disallowed or allowed on this device.

	/* SmartMesh Controller uses the Steering Mandate mechanism to
	 * mandate a SmartMesh Agent to attempt steering of associated STAs.
	 */
	unsigned int disallowed = 0;

	if (src_data_ptr && priv_data && hint && out)
	{
		if ((buf = malloc(sizeof(unsigned int))))
		{
			*buf = disallowed;
			*out = (void *) buf;
			*out_flag = RETR_FLAG_MEMREL;
			ret = RET_OK;
		}
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_estServiceParameters
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;

	if (src_data_ptr && priv_data && hint && out)
	{
		unsigned char include_bit_esp =
			((i5_dm_bss_type*)src_data_ptr)->APMetric.include_bit_esp;

		// check include bit first
		if (include_bit_esp & hint->mask)
		{
			*out = (void *)((src_data_ptr) + (hint->offset));
			//have to specify the length of the outbuf for later Base64 converting
			*out_len = IEEE1905_ESP_LEN;
		}

		/* return RET_OK even if no any data collected */
		ret = RET_OK;
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_VHTCapabilities
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;
	void *buf = NULL;

	if (src_data_ptr && priv_data && hint && out)
	{
		ieee1905_vht_caps_type *caps = ((src_data_ptr) + (hint->offset));
		unsigned char cap_buf[VHTCAP_BUFF_LEN] = {0};

		//WBD_ERROR("====> TxMCSMap = 0x%04x, RxMCSMap=0x%04x\n",
		//	caps->TxMCSMap, caps->RxMCSMap);
		//WBD_ERROR("====> CapsEx = 0x%02x, Caps=0x%02x\n",
		//	caps->CapsEx, caps->Caps);
		*((unsigned short *)&cap_buf[0]) = htons(caps->TxMCSMap);
		*((unsigned short *)&cap_buf[2]) = htons(caps->RxMCSMap);
		cap_buf[4] = caps->CapsEx;
		cap_buf[5] = caps->Caps;

		if ((buf = calloc(1, VHTCAP_BUFF_LEN)))
		{
			(void)memcpy_s(buf, VHTCAP_BUFF_LEN, (void*)cap_buf, VHTCAP_BUFF_LEN);
			*out = buf;
			//have to specify the length of the outbuf for later Base64 converting
			*out_len = VHTCAP_BUFF_LEN;
			*out_flag = RETR_FLAG_MEMREL;
			ret = RET_OK;
		}
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_WiFi6_MCSNSS
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	//void* i5dm_inst_ptr = NULL;
	int ret = RET_FAIL;
	void *buf = NULL;

	if (src_data_ptr && priv_data && hint && out)
	{
		ieee1905_wifi6_caps_type *caps = ((src_data_ptr) + (hint->offset));
		unsigned char cap_buf[12] = {0};
		int mcs_nss_len = 0;

		*((unsigned short *)&cap_buf[mcs_nss_len]) = htons(caps->TxBW80MCSMap);
		mcs_nss_len += 2;
		*((unsigned short *)&cap_buf[mcs_nss_len]) = htons(caps->RxBW80MCSMap);
		mcs_nss_len += 2;

		if (caps->Roleflag & IEEE1905_AP_WiFi6CAP_160MHZ)
		{
			*((unsigned short *)&cap_buf[mcs_nss_len]) = htons(caps->TxBW160MCSMap);
			mcs_nss_len += 2;
			*((unsigned short *)&cap_buf[mcs_nss_len]) = htons(caps->RxBW160MCSMap);
			mcs_nss_len += 2;
		}

		if (caps->Roleflag & IEEE1905_AP_WiFi6CAP_80P80MHZ)
		{
			*((unsigned short *)&cap_buf[mcs_nss_len]) = htons(caps->TxBW80p80MCSMap);
			mcs_nss_len += 2;
			*((unsigned short *)&cap_buf[mcs_nss_len]) = htons(caps->RxBW80p80MCSMap);
			mcs_nss_len += 2;
		}

		if ((buf = calloc(1, mcs_nss_len)))
		{
			(void)memcpy_s(buf, mcs_nss_len, (void*)cap_buf, mcs_nss_len);
			*out = buf;
			//have to specify the length of the outbuf for later Base64 converting
			*out_len = mcs_nss_len;
			*out_flag = RETR_FLAG_MEMREL;
			ret = RET_OK;
		}
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_clientCapabilities
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;
	i5_dm_clients_type *client = (i5_dm_clients_type *)src_data_ptr;

	if (client && out && client->assoc_frame && client->assoc_frame_len > 0)
	{
		*out = client->assoc_frame;
		//have to specify the length of the outbuf for later Base64 converting
		*out_len = client->assoc_frame_len;

		ret = RET_OK;
	}
	else
	{
		/* return RET_OK even if no any data collected */
		ret = RET_OK;
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_sta_HTCapabilities
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;
	i5_dm_clients_type *client = (i5_dm_clients_type *)src_data_ptr;

	if (client && out && client->assoc_frame && client->assoc_frame_len > 0)
	{
		const uint8_t *ie_data;
		uint16_t ie_len = 0;

		/* Find HT Capabilities IE in association frame */
		ie_data = find_ie_in_assoc_frame(client->assoc_frame, client->assoc_frame_len,
		                                  IE_ID_HT_CAPABILITIES, 0, &ie_len);

		if (ie_data && ie_len == HT_CAPABILITIES_IE_LEN)
		{
			/* TR-181 requires base64(1) = 1 byte for HTCapabilities
			 * EasyMesh TLV format (Section 17.2.8) - 1 byte:
			 * Bit 0: Reserved
			 * Bit 1: 40 MHz support (IEEE1905_AP_HTCAP_40MHZ)
			 * Bit 2: Short GI for 40 MHz (IEEE1905_AP_HTCAP_SGI_40MHZ)
			 * Bit 3: Short GI for 20 MHz (IEEE1905_AP_HTCAP_SGI_20MHZ)
			 * Bits 4-5: RX NSS (Number of Spatial Streams)
			 * Bits 6-7: TX NSS (Number of Spatial Streams)
			 */
			void *buf = calloc(1, 1);
			if (buf)
			{
				/* Parse HT Capabilities Info (first 2 bytes of HT Cap IE) */
				uint16_t ht_cap_info = (ie_data[0] | (ie_data[1] << 8));

				/* Parse Supported MCS Set (bytes 3-18 of HT Cap IE) */
				const uint8_t *mcs_set = &ie_data[3];
				uint8_t summary = 0;
				uint8_t rx_nss = 1, tx_nss = 1;

				/* Bit 0: Reserved */

				/* Bit 1: 40 MHz support (from HT Cap Info bit 1) */
				if (ht_cap_info & 0x0002) {
					summary |= 0x02;  /* IEEE1905_AP_HTCAP_40MHZ */
				}

				/* Bit 2: Short GI for 40 MHz (from HT Cap Info bit 6) */
				if (ht_cap_info & 0x0040) {
					summary |= 0x04;  /* IEEE1905_AP_HTCAP_SGI_40MHZ */
				}

				/* Bit 3: Short GI for 20 MHz (from HT Cap Info bit 5) */
				if (ht_cap_info & 0x0020) {
					summary |= 0x08;  /* IEEE1905_AP_HTCAP_SGI_20MHZ */
				}

				/* Bits 4-5: RX NSS - Calculate from MCS Set (bytes 0-3) */
				if (mcs_set[3] != 0) rx_nss = 4;
				else if (mcs_set[2] != 0) rx_nss = 3;
				else if (mcs_set[1] != 0) rx_nss = 2;
				else if (mcs_set[0] != 0) rx_nss = 1;

				switch (rx_nss) {
					/* IEEE1905_AP_HTCAP_RX_NSS_1 */
					case 1:  break;
					/* IEEE1905_AP_HTCAP_RX_NSS_2 */
					case 2: summary |= 0x10; break;
					/* IEEE1905_AP_HTCAP_RX_NSS_3 */
					case 3: summary |= 0x20; break;
					/* IEEE1905_AP_HTCAP_RX_NSS_4 */
					case 4: summary |= 0x30; break;
				}

				/* Bits 6-7: TX NSS
				    - Check MCS Set byte 12 bit 0 (Tx MCS Set Defined)
				*/
				if (mcs_set[12] & 0x01) {
					/* If Tx and Rx MCS Set Not Equal (byte 12 bit 1) */
					if (mcs_set[12] & 0x02) {
						/* Extract Tx Max NSS from bits 3-2 of byte 12 */
						tx_nss = ((mcs_set[12] >> 2) & 0x03) + 1;
					} else {
						tx_nss = rx_nss;  /* Tx and Rx are equal */
					}
				} else {
					/* Tx MCS set not defined, assume equal to Rx */
					tx_nss = rx_nss;
				}

				switch (tx_nss) {
					/* IEEE1905_AP_HTCAP_TX_NSS_1 */
					case 1:  break;
					/* IEEE1905_AP_HTCAP_TX_NSS_2 */
					case 2: summary |= 0x40; break;
					/* IEEE1905_AP_HTCAP_TX_NSS_3 */
					case 3: summary |= 0x80; break;
					/* IEEE1905_AP_HTCAP_TX_NSS_4 */
					case 4: summary |= 0xC0; break;
				}

				((uint8_t *)buf)[0] = summary;
				*out = buf;
				*out_len = 1;
				*out_flag = RETR_FLAG_MEMREL;
				ret = RET_OK;
			}
		}
		else
		{
			/* No HT capabilities, return OK with NULL */
			ret = RET_OK;
		}
	}
	else
	{
		/* No assoc frame, return OK */
		ret = RET_OK;
	}

	return ret;
}

int wbd_dataelms_i5dm_retrieve_sta_VHTCapabilities
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;
	i5_dm_clients_type *client = (i5_dm_clients_type *)src_data_ptr;

	if (client && out && client->assoc_frame && client->assoc_frame_len > 0)
	{
		const uint8_t *ie_data;
		uint16_t ie_len = 0;

		/* Find VHT Capabilities IE in association frame */
		ie_data = find_ie_in_assoc_frame(client->assoc_frame, client->assoc_frame_len,
		                                  IE_ID_VHT_CAPABILITIES, 0, &ie_len);

		if (ie_data && ie_len == VHT_CAPABILITIES_IE_LEN)
		{
			/* TR-181 requires base64(2:6) = 2-6 bytes for VHTCapabilities
			 * EasyMesh TLV format (Section 17.2.9) - 2 bytes:
			 * Byte 0:
			 *   Bits 0-3: Reserved
			 *   Bit 4: MU Beamformer (IEEE1905_AP_VHTCAP_MU_BEAMFMR)
			 *   Bit 5: SU Beamformer (IEEE1905_AP_VHTCAP_SU_BEAMFMR)
			 *   Bit 6: 160 MHz support (IEEE1905_AP_VHTCAP_160MHZ)
			 *   Bit 7: 80+80 MHz support (IEEE1905_AP_VHTCAP_80p80MHZ)
			 * Byte 1:
			 *   Bit 0: Short GI for 160 MHz (IEEE1905_AP_VHTCAP_SGI_160MHZ)
			 *   Bit 1: Short GI for 80 MHz (IEEE1905_AP_VHTCAP_SGI_80MHZ)
			 *   Bits 2-4: RX NSS (Number of Spatial Streams, 3 bits)
			 *   Bits 5-7: TX NSS (Number of Spatial Streams, 3 bits)
			 */
			void *buf = calloc(1, 2);
			if (buf)
			{
				/* Parse VHT Capabilities Info (first 4 bytes of VHT Cap IE) */
				uint32_t vht_cap_info = (ie_data[0] | (ie_data[1] << 8) |
				                         (ie_data[2] << 16) | (ie_data[3] << 24));

				/* Parse VHT Supported MCS Set (bytes 4-11 of VHT Cap IE) */
				const uint8_t *mcs_set = &ie_data[4];
				uint16_t rx_mcs_map = (mcs_set[0] | (mcs_set[1] << 8));
				uint16_t tx_mcs_map = (mcs_set[4] | (mcs_set[5] << 8));
				uint8_t byte0 = 0, byte1 = 0;
				uint8_t rx_nss = 1, tx_nss = 1;

				/* === BYTE 0 === */
				/* Bits 0-3: Reserved */
				/* Bit 4: MU Beamformer (from VHT Capabilities Info bit 19) */
				if (vht_cap_info & 0x00080000) {
					byte0 |= 0x10;  /* IEEE1905_AP_VHTCAP_MU_BEAMFMR */
				}

				/* Bit 5: SU Beamformer (from VHT Capabilities Info bit 11) */
				if (vht_cap_info & 0x00000800) {
					byte0 |= 0x20;  /* IEEE1905_AP_VHTCAP_SU_BEAMFMR */
				}

				/* Bit 6: 160 MHz support
				    (from VHT Cap Info bits 2-3, Channel Width Set)
				     Channel Width Set: 0=80MHz only, 1=160MHz, 2=160+80+80MHz
				*/
				if ((vht_cap_info & 0x0000000C) >= 0x00000004) {
					byte0 |= 0x40;  /* IEEE1905_AP_VHTCAP_160MHZ */
				}

				/* Bit 7: 80+80 MHz support (from VHT Capabilities Info bits 2-3) */
				if ((vht_cap_info & 0x0000000C) == 0x00000008) {
					byte0 |= 0x80;  /* IEEE1905_AP_VHTCAP_80p80MHZ */
				}

				/* === BYTE 1 === */

				/* Bit 0: Short GI for 160 MHz (from VHT Capabilities Info bit 6) */
				if (vht_cap_info & 0x00000040) {
					byte1 |= 0x01;  /* IEEE1905_AP_VHTCAP_SGI_160MHZ */
				}

				/* Bit 1: Short GI for 80 MHz (from VHT Cap Info bit 5) */
				if (vht_cap_info & 0x00000020) {
					byte1 |= 0x02;  /* IEEE1905_AP_VHTCAP_SGI_80MHZ */
				}

				/* Bits 2-4: RX NSS - Calculate from Rx VHT-MCS Map
				   Each SS uses 2 bits: 0=MCS0-7,1=MCS0-8, 2=MCS0-9,3=Not supported
				*/
				for (rx_nss = 8; rx_nss > 0; rx_nss--) {
					uint8_t mcs_support =
					     (rx_mcs_map >> ((rx_nss - 1) * 2)) & 0x03;
					if (mcs_support != 3)
						break;  /* Found supported NSS */
				}
				if (rx_nss == 0) rx_nss = 1;  /* Minimum 1 stream */

				switch (rx_nss) {
					/* IEEE1905_AP_VHTCAP_RX_NSS_1 */
					case 1:  break;
					/* IEEE1905_AP_VHTCAP_RX_NSS_2 */
					case 2: byte1 |= 0x04; break;
					/* IEEE1905_AP_VHTCAP_RX_NSS_3 */
					case 3: byte1 |= 0x08; break;
					/* IEEE1905_AP_VHTCAP_RX_NSS_4 */
					case 4: byte1 |= 0x0C; break;
					/* IEEE1905_AP_VHTCAP_RX_NSS_8 (5-8 streams) */
					default: byte1 |= 0x1C; break;
				}

				/* Bits 5-7: TX NSS - Calculate from Tx VHT-MCS Map */
				for (tx_nss = 8; tx_nss > 0; tx_nss--) {
					uint8_t mcs_support =
					    (tx_mcs_map >> ((tx_nss - 1) * 2)) & 0x03;
					if (mcs_support != 3)
						break;  /* Found supported NSS */
				}

				if (tx_nss == 0) tx_nss = 1;  /* Minimum 1 stream */

				switch (tx_nss) {
					/* IEEE1905_AP_VHTCAP_TX_NSS_1 */
					case 1: break;
					/* IEEE1905_AP_VHTCAP_TX_NSS_2 */
					case 2: byte1 |= 0x20; break;
					/* IEEE1905_AP_VHTCAP_TX_NSS_3 */
					case 3: byte1 |= 0x40; break;
					/* IEEE1905_AP_VHTCAP_TX_NSS_4 */
					case 4: byte1 |= 0x60; break;
					/* IEEE1905_AP_VHTCAP_TX_NSS_8 (5-8 streams) */
					default: byte1 |= 0xE0; break;
				}

				((uint8_t *)buf)[0] = byte0;
				((uint8_t *)buf)[1] = byte1;
				*out = buf;
				*out_len = 2;
				*out_flag = RETR_FLAG_MEMREL;
				ret = RET_OK;
			}
		}
		else
		{
			/* No VHT capabilities, return OK with NULL */
			ret = RET_OK;
		}
	}
	else
	{
		/* No assoc frame, return OK */
		ret = RET_OK;
	}

	return ret;
}

/* ==================== WiFi6Capabilities ==================== */
/* Parse HE Capabilities IE and Extended Capabilities IE once
 * Store results in _WiFi6Cap_t structure
 * Returns 0 on success, -1 on failure
 * Pattern: Parse once, retrieve many times with HINT_OFFSET
 */
static int
parse_wifi6_capabilities(i5_dm_clients_type *client, _WiFi6Cap_t *wifi6cap)
{
	const uint8_t *he_ie_data = NULL;
	const uint8_t *ext_ie_data = NULL;
	uint16_t he_ie_len = 0;
	uint16_t ext_ie_len = 0;

	if (!client || !wifi6cap) {
		WBD_ERROR("Invalid parameters\n");
		return -1;
	}

	/* Initialize structure to all zeros/false */
	bzero(wifi6cap, sizeof(_WiFi6Cap_t));

	/* Check if association frame exists */
	if (!client->assoc_frame || client->assoc_frame_len == 0) {
		wifi6cap->valid = 1;  /* Valid but empty (non-WiFi6 STA) */
		return 0;
	}

	/* Find HE Capabilities IE */
	he_ie_data = find_ie_in_assoc_frame(client->assoc_frame,
	                                     client->assoc_frame_len,
	                                     IE_ID_EXTENSION,
	                                     EXT_IE_ID_HE_CAPABILITIES,
	                                     &he_ie_len);

	/* Find Extended Capabilities IE (for MultiBSSID) */
	ext_ie_data = find_ie_in_assoc_frame(client->assoc_frame,
	                                      client->assoc_frame_len,
	                                      IE_ID_EXT_CAPABILITIES, 0,
	                                      &ext_ie_len);

	/* If no HE IE, STA is not WiFi6 capable */
	if (!he_ie_data || he_ie_len < HE_CAPABILITIES_IE_MIN_LEN) {
		wifi6cap->valid = 1;  /* Valid but empty (non-WiFi6 STA) */
		return 0;
	}

	/* Parse HE Capabilities */
	const uint8_t *he_mac_caps = he_ie_data;
	const uint8_t *he_phy_caps = &he_ie_data[6];

	/* Channel Width Support (PHY caps byte 0) */
	wifi6cap->he160 = (he_phy_caps[0] & 0x08) ? 1 : 0;   /* Bit 3 */
	wifi6cap->he8080 = (he_phy_caps[0] & 0x10) ? 1 : 0;  /* Bit 4 */

	/* Beamforming Capabilities */
	wifi6cap->su_beamformer = (he_phy_caps[3] & 0x80) ? 1 : 0;
	wifi6cap->su_beamformee = (he_phy_caps[4] & 0x01) ? 1 : 0;
	wifi6cap->mu_beamformer = (he_phy_caps[4] & 0x02) ? 1 : 0;
	wifi6cap->beamformee_80orless = (he_phy_caps[4] & 0x1c) ? 1 : 0;
	wifi6cap->beamformee_above80 = (he_phy_caps[4] & 0xe0) ? 1 : 0;

	/* MU-MIMO and OFDMA */
	wifi6cap->ul_mu_mimo = (he_phy_caps[2] & 0xc0) ? 1 : 0;
	wifi6cap->ul_ofdma = (he_mac_caps[2] & 0x18) ? 1 : 0;
	wifi6cap->dl_ofdma = 1;  /* Assumed for HE STAs */

	/* TWT Support */
	wifi6cap->twt_requestor = (he_mac_caps[0] & 0x02) ? 1 : 0;
	wifi6cap->twt_responder = (he_mac_caps[0] & 0x04) ? 1 : 0;

	/* MultiBSSID from Extended Capabilities IE */
	if (ext_ie_data && ext_ie_len >= EXT_CAPABILITIES_IE_LEN) {
		wifi6cap->multi_bssid = (ext_ie_data[2] & 0x02) ? 1 : 0;
	}

	/* MCS/NSS Set - Calculate length based on channel width support
	 * TR-181 requires base64(4:12) for MCSNSS
	 * - First 4 bytes (Rx/Tx MCS map for <=80MHz) are ALWAYS present
	 * - Additional 4 bytes added if 160MHz supported (bit 3)
	 * - Additional 4 bytes added if 80+80MHz supported (bit 4)
	 */
	wifi6cap->mcsnss_len = 4;  /* Base: always includes <=80MHz (4 bytes) */
	if (he_phy_caps[0] & 0x08) wifi6cap->mcsnss_len += 4;  /* +4 for 160MHz */
	if (he_phy_caps[0] & 0x10) wifi6cap->mcsnss_len += 4;  /* +4 for 80+80MHz */

	/* Copy MCS/NSS data if available */
	if (he_ie_len >= (17 + wifi6cap->mcsnss_len)) {
		(void)memcpy_s(wifi6cap->mcsnss, sizeof(wifi6cap->mcsnss),
		               &he_ie_data[17], wifi6cap->mcsnss_len);
	} else {
		/* Not enough data, zero fill */
		bzero(wifi6cap->mcsnss, wifi6cap->mcsnss_len);
	}

	/* Remaining capabilities default to 0 (not implemented) */
	wifi6cap->mu_edca = 0;
	wifi6cap->rts = 0;
	wifi6cap->mu_rts = 0;
	wifi6cap->spatial_reuse = 0;
	wifi6cap->anticipated_channel_usage = 0;
	wifi6cap->max_dl_mumimo = 0;
	wifi6cap->max_ul_mumimo = 0;
	wifi6cap->max_dl_ofdma = 0;
	wifi6cap->max_ul_ofdma = 0;

	wifi6cap->valid = 1;
	return 0;
}

/* Custom retrieve function for WiFi6Capabilities.MCSNSS
 * This is needed because MCSNSS has variable length (4-12 bytes)
 * stored in mcsnss_len field
 */
int wbd_dataelms_i5dm_retrieve_wifi6_mcsnss_asframe
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;
	_WiFi6Cap_t *wifi6cap = (_WiFi6Cap_t *)src_data_ptr;
	void *buf = NULL;

	if (wifi6cap && out)
	{
		/* Length is already validated in parse_wifi6_capabilities() */
		unsigned int len = wifi6cap->mcsnss_len;

		buf = malloc(len);
		if (buf)
		{
			(void)memcpy_s(buf, len, wifi6cap->mcsnss, len);
			*out = buf;
			*out_len = len;
			*out_flag = RETR_FLAG_MEMREL;
			ret = RET_OK;
		}
	}

	return ret;
}

int wbd_dataelms_i5dm_retrieve_measurementReport
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;

	if (src_data_ptr && priv_data && hint && out)
	{
		wbd_beacon_reports_t *wbd_bcn_rpt = NULL;
		unsigned char *sta_mac = (src_data_ptr) + (hint->offset);
		traversal_stack *curr_stack = &(((instance_walk_data *)priv_data)->curr_stack);
		i5_dm_device_type *device =
			(i5_dm_device_type *)(curr_stack->i5dm_inst_ptr[INSTANCE_DEVICE]);

		//WBD_ERROR("beacon_reports counts=%d\n", wbd_get_ginfo()->beacon_reports.count);
		wbd_bcn_rpt = wbd_ds_find_item_fm_beacon_reports(wbd_get_ginfo(),
			(struct ether_addr*)(sta_mac), &ret);

		if (wbd_bcn_rpt)
		{
			if (!eacmp(device->DeviceId, &(wbd_bcn_rpt->neighbor_al_mac)))
			{
				int i = 0, pos = 0;
				size_t b64_str_len = 0, elem_len = 0;
				char *b64_str = NULL;
				int outlen = WBD_MAX_BUF_1024, totlen = 0;
				char tmpline[WBD_MAX_BUF_512];
				char *outdata = calloc(1, outlen);

				if (!outdata)
				{
					WBD_ERROR("failed to allocate memory!!\n");
					return ret;
				}

				//WBD_ERROR("====> total len=%d\n",
				//	wbd_bcn_rpt->report_element_len);

				for (i = 0; i < wbd_bcn_rpt->report_element_count; i++)
				{
					if (pos >= wbd_bcn_rpt->report_element_len)
					{
						break;
					}
					// The 2nd octet of each element is length
					pos += 1;
					elem_len = wbd_bcn_rpt->report_element[pos];
					//WBD_ERROR("====> length of the element[%d]=%d\n",
					//	i, elem_len);

					// Verify that element body lies within buffer bounds
					if (pos + 1 + elem_len > wbd_bcn_rpt->report_element_len)
					{
						break;
					}

					// body is starting from next octet
					pos += 1;
					b64_str = wbd_dataelms_utils_base64_enc(
						(const char*)&wbd_bcn_rpt->report_element[pos],
						elem_len, &b64_str_len);
					if (b64_str)
					{
						snprintf(tmpline, WBD_MAX_BUF_512, "%s,", b64_str);
						wbd_strcat_with_realloc_buffer(&outdata, &outlen,
							&totlen, WBD_MAX_BUF_1024, tmpline);
						free(b64_str);
					}
					pos += elem_len;
				}
				*out = outdata;
				*out_flag = RETR_FLAG_MEMREL;
			}
		}

		/* return RET_OK even if no any data collected */
		ret = RET_OK;
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_numberOfMeasureReports
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	//void* i5dm_inst_ptr = NULL;
	int ret = RET_FAIL;

	if (src_data_ptr && priv_data && hint && out)
	{
		wbd_beacon_reports_t *wbd_bcn_rpt = NULL;
		unsigned char *sta_mac = (src_data_ptr) + (hint->offset);
		traversal_stack *curr_stack = &(((instance_walk_data *)priv_data)->curr_stack);
		i5_dm_device_type *device =
			(i5_dm_device_type *)(curr_stack->i5dm_inst_ptr[INSTANCE_DEVICE]);

		//WBD_ERROR("beacon_reports count=%d\n", wbd_get_ginfo()->beacon_reports.count);
		wbd_bcn_rpt = wbd_ds_find_item_fm_beacon_reports(wbd_get_ginfo(),
			(struct ether_addr*)(sta_mac), &ret);

		if (wbd_bcn_rpt)
		{
			if (!eacmp(device->DeviceId, &(wbd_bcn_rpt->neighbor_al_mac)))
			{
				//WBD_ERROR("====> report_element_count=%d\n",
				//	wbd_bcn_rpt->report_element_count);
				*out = (void*)&(wbd_bcn_rpt->report_element_count);
			}
		}

		/* return RET_OK even if no any data collected */
		ret = RET_OK;
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_operatingChannel
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;
	unsigned int *buf = NULL;

	if (src_data_ptr && priv_data && hint && out)
	{
		chanspec_t *chanspec = ((src_data_ptr) + (hint->offset));

		if ((buf = malloc(sizeof(unsigned int))))
		{
			*buf = wf_chspec_ctlchan(*chanspec);
			*out = (void *) buf;
			*out_flag = RETR_FLAG_MEMREL;
			ret = RET_OK;
		}
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_fronthaulAKMsAllowed
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;
	char *strbuf = NULL;

	/* default fronthaul akm suite capabilities synced with
	  * ieee1905.c::ieee1905_fill_dev_akm_suites()
	  */
	i5_dm_akm_suite_t def_fh_akm_suites[] = {
		{{0x00, 0x0f, 0xac}, 2},	/* PSK */
		{{0x00, 0x0f, 0xac}, 4},	/* FT using PSK */
		{{0x00, 0x0f, 0xac}, 6},	/* PSK with SHA256 */
		{{0x00, 0x0f, 0xac}, 8},	/* SAE with SHA256 */
		{{0x00, 0x0f, 0xac}, 9},	/* FT over SAE */
		{{0x50, 0x6f, 0x9a}, 2},	/* DPP */
	};

	if (src_data_ptr && priv_data && hint && out)
	{
		traversal_stack *curr_stack = &(((instance_walk_data *)priv_data)->curr_stack);
		i5_dm_device_type *device =
			(i5_dm_device_type *)(curr_stack->i5dm_inst_ptr[INSTANCE_DEVICE]);
		i5_dm_akm_suite_caps_t akm_suites = device->dev_akm_suites;
		i5_dm_bss_akm_suite_caps_t *bss_akm_suite = NULL;
		i5_dm_akm_suite_t *akm_suite = NULL;
		int cnt = akm_suites.fh_akm_suites.count;
		int cmp_len = sizeof(bss_akm_suite->akm_suite);
		int psk = 0, sae = 0, dpp = 0;
		char akm_list[WBD_MAX_BUF_64] = "";

		/* the format of the output buff must be like
		  * "<akm1>,<akm2>,<akm3>,...,<akmX>,"
		  */
		foreach_iglist_item(bss_akm_suite, i5_dm_bss_akm_suite_caps_t,
			akm_suites.fh_akm_suites)
		{
			if (cnt-- == 0)
			{
				break;
			}
			akm_suite = &(bss_akm_suite->akm_suite);
			if (!psk && (memcmp((void*)akm_suite,
					(void*)&(def_fh_akm_suites[0]), cmp_len) == 0 ||
				memcmp((void*)akm_suite,
					(void*)&(def_fh_akm_suites[1]), cmp_len) == 0 ||
				memcmp((void*)akm_suite,
					(void*)&(def_fh_akm_suites[2]), cmp_len) == 0))
			{
				(void)strlcat(akm_list, "psk,", sizeof(akm_list));
				psk = 1;
			}
			else if (!sae && (memcmp((void*)akm_suite,
					(void*)&(def_fh_akm_suites[3]), cmp_len) == 0 ||
				memcmp((void*)akm_suite,
					(void*)&(def_fh_akm_suites[4]), cmp_len) == 0))
			{
				(void)strlcat(akm_list, "sae,", sizeof(akm_list));
				sae = 1;
			}
			else if (!dpp && (memcmp((void*)akm_suite,
					(void*)&(def_fh_akm_suites[5]), cmp_len) == 0))
			{
				(void)strlcat(akm_list, "dpp,", sizeof(akm_list));
				dpp = 1;
			}
		}
		if (strlen(akm_list) > 0 && (strbuf = strdup(akm_list)))
		{
			*out = strbuf;
			*out_flag = RETR_FLAG_MEMREL;
		}
		/* return RET_OK even if no any data collected */
		ret = RET_OK;
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_fronthaulSuiteSelector
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;
	char *strbuf = NULL;

	if (src_data_ptr && priv_data && hint && out)
	{
		traversal_stack *curr_stack = &(((instance_walk_data *)priv_data)->curr_stack);
		i5_dm_device_type *device =
			(i5_dm_device_type *)(curr_stack->i5dm_inst_ptr[INSTANCE_DEVICE]);
		i5_dm_akm_suite_caps_t akm_suites = device->dev_akm_suites;
		i5_dm_bss_akm_suite_caps_t *bss_akm_suite = NULL;
		i5_dm_akm_suite_t *akm_suite = NULL;
		int cnt = akm_suites.fh_akm_suites.count;
		char suite_selector[9] = "";

		foreach_iglist_item(bss_akm_suite, i5_dm_bss_akm_suite_caps_t,
			akm_suites.fh_akm_suites)
		{
			if (cnt-- == 0)
			{
				break;
			}
			akm_suite = &(bss_akm_suite->akm_suite);
			snprintf(suite_selector, sizeof(suite_selector), "%02X%02X%02X%02X",
					akm_suite->oui[0], akm_suite->oui[1],
					akm_suite->oui[2], akm_suite->akm_suite_type);
			break;
		}
		if (strlen(suite_selector) == 0)
		{
			snprintf(suite_selector, sizeof(suite_selector), "00000000");
		}
		if ((strbuf = strdup(suite_selector)))
		{
			*out = strbuf;
			*out_flag = RETR_FLAG_MEMREL;
		}
		/* return RET_OK even if no any data collected */
		ret = RET_OK;
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_backhaulAKMsAllowed
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;
	char *strbuf = NULL;

	/* default backhaul akm suite capabilities synced with
	  * ieee1905.c::ieee1905_fill_dev_akm_suites()
	  */
	i5_dm_akm_suite_t def_bh_akm_suites[] = {
		{{0x00, 0x0f, 0xac}, 2},	/* PSK */
		{{0x00, 0x0f, 0xac}, 6},	/* PSK with SHA256 */
		{{0x00, 0x0f, 0xac}, 8},	/* SAE */
		{{0x50, 0x6f, 0x9a}, 2},	/* DPP */
	};

	if (src_data_ptr && priv_data && hint && out)
	{
		traversal_stack *curr_stack = &(((instance_walk_data *)priv_data)->curr_stack);
		i5_dm_device_type *device =
			(i5_dm_device_type *)(curr_stack->i5dm_inst_ptr[INSTANCE_DEVICE]);
		i5_dm_akm_suite_caps_t akm_suites = device->dev_akm_suites;
		i5_dm_bss_akm_suite_caps_t *bss_akm_suite = NULL;
		i5_dm_akm_suite_t *akm_suite = NULL;
		int cnt = akm_suites.bh_akm_suites.count;
		int cmp_len = sizeof(bss_akm_suite->akm_suite);
		int psk = 0, sae = 0, dpp = 0;
		char akm_list[WBD_MAX_BUF_64] = "";

		/* the format of the output buff must be like
		  * "<akm1>,<akm2>,<akm3>,...,<akmX>,"
		  */
		foreach_iglist_item(bss_akm_suite, i5_dm_bss_akm_suite_caps_t,
			akm_suites.bh_akm_suites)
		{
			if (cnt-- == 0)
			{
				break;
			}
			akm_suite = &(bss_akm_suite->akm_suite);
			if (!psk && (memcmp((void*)akm_suite,
					(void*)&(def_bh_akm_suites[0]), cmp_len) == 0 ||
				memcmp((void*)akm_suite,
					(void*)&(def_bh_akm_suites[1]), cmp_len) == 0))
			{
				(void)strlcat(akm_list, "psk,", sizeof(akm_list));
				psk = 1;
			}
			else if (!sae && (memcmp((void*)akm_suite,
					(void*)&(def_bh_akm_suites[2]), cmp_len) == 0))
			{
				(void)strlcat(akm_list, "sae,", sizeof(akm_list));
				sae = 1;
			}
			else if (!dpp && (memcmp((void*)akm_suite,
					(void*)&(def_bh_akm_suites[3]), cmp_len) == 0))
			{
				(void)strlcat(akm_list, "dpp,", sizeof(akm_list));
				dpp = 1;
			}
		}
		if (strlen(akm_list) > 0 && (strbuf = strdup(akm_list)))
		{
			*out = strbuf;
			*out_flag = RETR_FLAG_MEMREL;
		}
		/* return RET_OK even if no any data collected */
		ret = RET_OK;
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_backhaulSuiteSelector
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;
	char *strbuf = NULL;

	if (src_data_ptr && priv_data && hint && out)
	{
		traversal_stack *curr_stack = &(((instance_walk_data *)priv_data)->curr_stack);
		i5_dm_device_type *device =
			(i5_dm_device_type *)(curr_stack->i5dm_inst_ptr[INSTANCE_DEVICE]);
		i5_dm_akm_suite_caps_t akm_suites = device->dev_akm_suites;
		i5_dm_bss_akm_suite_caps_t *bss_akm_suite = NULL;
		i5_dm_akm_suite_t *akm_suite = NULL;
		int cnt = akm_suites.bh_akm_suites.count;
		char suite_selector[9] = "";

		foreach_iglist_item(bss_akm_suite, i5_dm_bss_akm_suite_caps_t,
			akm_suites.bh_akm_suites)
		{
			if (cnt-- == 0)
			{
				break;
			}
			akm_suite = &(bss_akm_suite->akm_suite);
			snprintf(suite_selector, sizeof(suite_selector), "%02X%02X%02X%02X",
					akm_suite->oui[0], akm_suite->oui[1],
					akm_suite->oui[2], akm_suite->akm_suite_type);
			break;
		}
		if (strlen(suite_selector) == 0)
		{
			snprintf(suite_selector, sizeof(suite_selector), "00000000");
		}
		if ((strbuf = strdup(suite_selector)))
		{
			*out = strbuf;
			*out_flag = RETR_FLAG_MEMREL;
		}
		/* return RET_OK even if no any data collected */
		ret = RET_OK;
	}
	return ret;
}

/* Note: We expected the src_data_ptr is pointing to the data of a struct _OpClassCh_t */
int wbd_dataelms_i5dm_retrieve_channelList
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;
	char *strbuf = NULL;

	if (src_data_ptr && priv_data && hint && out)
	{
		int i = 0;
		char list_str[WBD_MAX_BUF_512] = "", ch_str[5] = "";
		unsigned char *chanlist = ((_OpClassCh_t*)src_data_ptr)->chanlist;
		unsigned char num_of_chan = ((_OpClassCh_t*)src_data_ptr)->num_of_chan;

		//WBD_ERROR("num_of_chan=%d\n", num_of_chan);
		if (num_of_chan == 0)
		{
			// no entry, just return OK
			return RET_OK;
		}

		/* the format of the output buff must be like
		  * "<ch1>,<ch2>,<ch3>,...,<chX>,"
		  */
		for (i = 0; i < num_of_chan; i++)
		{
			snprintf(ch_str, sizeof(ch_str), "%u,", chanlist[i]);
			(void)strlcat(list_str, ch_str, sizeof(list_str));
		}
		if (strlen(list_str) > 0 && (strbuf = strdup(list_str)))
		{
			*out = strbuf;
			*out_flag = RETR_FLAG_MEMREL;
		}
		ret = RET_OK;
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_opclass_from_radioCaps
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;

	if (src_data_ptr && priv_data && hint && out)
	{
		i5_dm_interface_type *pdmif = (i5_dm_interface_type *)src_data_ptr;
		ieee1905_radio_caps_type *RadioCaps = &pdmif->ApCaps.RadioCaps;
		unsigned int idx_list = 0, idx_opclass = 0, chan_count = 0;
		unsigned char num_of_opclass = 0;
		unsigned char opclass;

		if (!RadioCaps->Valid)
		{
			// no valid data, return!
			return RET_OK;
		}

		/* Extract Number of operating classes supported for the radio:
		 *  value of 0th element
		 */
		num_of_opclass = RadioCaps->List[0];
		idx_list++;
		//WBD_ERROR("num_of_opclass=%d\n", num_of_opclass);

		/* Extract details of each Operating Class */
		for (idx_opclass = 0; idx_opclass < num_of_opclass; idx_opclass++)
		{
			/* Extract Operating class Octet */
			opclass = RadioCaps->List[idx_list];
			idx_list++;

			if (opclass == pdmif->opClass)
			{
				/* Extract Maximum transmit power Octet */
				*out = (void *)&RadioCaps->List[idx_list];
				break;
			}
			idx_list++;

			/* Extract  Unsupported chan count Octet */
			chan_count = RadioCaps->List[idx_list];
			idx_list++;

			/* move forward by octets of "chan_count" */
			idx_list += chan_count;
		}
		ret = RET_OK;
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_bstaMLD_afflist
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
 void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;
	if (src_data_ptr && priv_data && hint && out)
	{
		_bstaMLD_info_t *into;
		into = (_bstaMLD_info_t *)src_data_ptr;
		*out = (void*) into->affSTA_list;
		ret = RET_OK;
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_affsta_rcpi
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;
	i5_sta_mld_affiliated_sta_conf_t *aff_sta = NULL;
	i5_dm_clients_type *sta_mld = NULL;
	i5_dm_bss_type *pdmbss = NULL;
	i5_dm_device_type *pdevice = NULL;
	traversal_stack *curr_stack = NULL;
	unsigned char link_id = 0;

	if (src_data_ptr && priv_data && hint && out)
	{
		curr_stack = &(((instance_walk_data *)priv_data)->curr_stack);
		aff_sta = ((i5_sta_mld_affiliated_sta_conf_t*)src_data_ptr);

		if (curr_stack)
		{
			sta_mld = (i5_dm_clients_type*)
				(curr_stack->i5dm_inst_ptr[INSTANCE_STATION]);
			pdevice = (i5_dm_device_type*)
				(curr_stack->i5dm_inst_ptr[INSTANCE_DEVICE]);

			if (pdevice)
			    pdmbss = i5DmFindBSSFromDevice(pdevice, aff_sta->bssid);
		}

		if (aff_sta && pdmbss)
		{
			link_id = ((i5_dm_interface_type*)I5LL_PARENT(pdmbss))->link_id;
			if (link_id >= MLO_MAX_LINKS)
			{
				return RET_FAIL;
			}
			*out = (void*)&(sta_mld->link_metric.rcpi[link_id]);
			ret = RET_OK;
		}
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_sta_mldconf_bit
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;

	if (src_data_ptr && priv_data && hint && out)
	{
		if (inst_type == INSTANCE_STATION)
		{
			i5_dm_clients_type* i5_sta = NULL;
			i5_sta = (i5_dm_clients_type*)src_data_ptr;
			if (i5_sta->mld_conf)
			{
				ret = wbd_dataelms_i5dm_retrieve_bit_is_set(
					  inst_type, (void *)(i5_sta->mld_conf),
					  priv_data, hint, out, out_len, out_flag);
			}
		}
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_controller_operation_mode
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;
	char *strbuf = NULL;
	char *mode = NULL;

	if (src_data_ptr && priv_data && hint && out)
	{
		unsigned int *dev_flag = ((src_data_ptr) + (hint->offset));

		/* support agent */
		if (I5_IS_MULTIAP_AGENT(*dev_flag))
		{
			//strbuf = strdup("NotSupported");
			mode = "NotSupported";
		}

		/* support controller */
		if (I5_IS_MULTIAP_CONTROLLER(*dev_flag))
		{
			//strbuf = strdup("SupportedNotEnabled");
			mode = "SupportedNotEnabled";
		}

		/* both agent and controller are in the same device */
		if (I5_IS_CTRLAGENT(*dev_flag))
		{
			//strbuf = strdup("Running");
			mode = "Running";
		}
		if (mode && (strbuf = strdup(mode)))
		{
			*out = (void *) strbuf;
			*out_flag = RETR_FLAG_MEMREL;
			ret = RET_OK;
		}
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_agent_operation_mode
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;
	char *strbuf = NULL;
	char *mode = NULL;

	if (src_data_ptr && priv_data && hint && out)
	{
		unsigned int *dev_flag = ((src_data_ptr) + (hint->offset));

		/* support controller */
		if (I5_IS_MULTIAP_CONTROLLER(*dev_flag))
		{
			//strbuf = strdup("NotSupported");
			mode = "NotSupported";
		}

		/* support agent */
		if (I5_IS_MULTIAP_AGENT(*dev_flag))
		{
			//strbuf = strdup("Running");
			mode = "Running";
		}
		if (mode && (strbuf = strdup(mode)))
		{
			*out = (void *) strbuf;
			*out_flag = RETR_FLAG_MEMREL;
			ret = RET_OK;
		}
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_bSTA_peer_bssid
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;

	if (src_data_ptr && priv_data && hint && out)
	{
		i5_dm_device_type *device = (i5_dm_device_type *)src_data_ptr;
		i5_dm_1905_neighbor_type *neighbor = NULL;

		neighbor = i5DmGetBHNeighborByDev(device);

		if (neighbor)
		{
			*out = (void *) neighbor->LocalInterfaceId;

			/* return RET_OK even if no any data collected */
			ret = RET_OK;
		}
		else
		{
			/* if no bSTA, nothing to show */
			ret = RET_NOT_FOUND;
		}
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_bSTA_peer_al_mac
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;

	if (src_data_ptr && priv_data && hint && out)
	{
		i5_dm_device_type *device = (i5_dm_device_type *)src_data_ptr;
		i5_dm_1905_neighbor_type *neighbor = NULL;

		neighbor = i5DmGetBHNeighborByDev(device);

		if (neighbor)
		{
			*out = (void *) neighbor->Ieee1905Id;

			/* return RET_OK even if no any data collected */
			ret = RET_OK;
		}
		else
		{
			/* if no bSTA, nothing to show */
			ret = RET_NOT_FOUND;
		}
	}
	return ret;
}

/* All child's backhaul link interface ID */
int wbd_dataelms_i5dm_retrieve_backhaul_down_mac
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;
	char mac_str[MAC_STR_LEN + 2] = {0};
	unsigned char *mac;
	int outlen = WBD_MAX_BUF_128, totlen = 0;
	char *outdata = NULL;

	if (src_data_ptr && priv_data && hint && out)
	{
		i5_dm_device_type *device = (i5_dm_device_type *)src_data_ptr;
		i5_dm_1905_neighbor_type *neighbor = NULL;

		neighbor = i5DmGetBHNeighborByDev(device);

		if (neighbor)
		{
			mac = neighbor->NeighborInterfaceId;
			//TODO: handle MLO aff sta that may have multiple down mac

			if (!(outdata = calloc(1, outlen)))
			{
				WBD_ERROR("failed to allocate memory!!\n");
				return ret;
			}
			else
			{
				*out_flag = RETR_FLAG_MEMREL;
			}

			snprintf(mac_str, sizeof(mac_str),
				"%02hhX:%02hhX:%02hhX:%02hhX:%02hhX:%02hhX,",
				(mac)[0], (mac)[1], (mac)[2],
				(mac)[3], (mac)[4], (mac)[5]);
			wbd_strcat_with_realloc_buffer(&outdata, &outlen,
				&totlen, WBD_MAX_BUF_128, mac_str);

			*out = (void *) outdata;

			/* return RET_OK even if no any data collected */
			ret = RET_OK;
		}
		else
		{
			/* if no bSTA, nothing to show */
			ret = RET_NOT_FOUND;
		}
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_media_type
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;

	if (src_data_ptr && priv_data && hint && out)
	{
		i5_dm_device_type *device = (i5_dm_device_type *)src_data_ptr;
		i5_dm_interface_type *pdmif = NULL;

		pdmif = i5DmFindBStaFromDevice(device);
		if (pdmif)
		{
			*out = (void *) i5GetNameForMediaType(pdmif->MediaType);
			ret = RET_OK;
		}
		else
		{
			/* if no bSTA, nothing to show */
			ret = RET_NOT_FOUND;
		}
	}
	return ret;
}

int wbd_dataelms_i5dm_retrieve_bSTA_phy_rate
(INSTANCE_TYPE inst_type, void *src_data_ptr, void* priv_data, hint_data *hint,
void** out, unsigned int *out_len, unsigned int *out_flag)
{
	int ret = RET_FAIL;

	if (src_data_ptr && priv_data && hint && out)
	{
		i5_dm_device_type *pdevice = (i5_dm_device_type *)src_data_ptr;
		i5_dm_interface_type *pdmif = NULL;

		pdmif = i5DmFindBStaFromDevice(pdevice);
		if (pdmif)
		{
			unsigned char *bssid = NULL;
			unsigned char *peer_al_mac = NULL;

			if (pdmif->bsta_peer_mld[0] != 0) // MLO
			{
				bssid = pdmif->bsta_peer_mld;
			}
			else if (pdmif->bssid[0] != 0) // non-MLO
			{
				bssid = pdmif->bssid;
			}

			if (bssid)
			{
				/* Find the BSS from all the device in the network */
				i5_dm_device_type *dev =
				(i5_dm_device_type *)i5_dm_network_topology.device_list.ll.next;

				while (dev != NULL) {
					if (i5DmFindBSSFromDevice(dev, bssid) != NULL) {
						peer_al_mac = dev->DeviceId;
						break;
					}
					dev = dev->ll.next;
				}
				if (peer_al_mac)
				{
					i5_dm_1905_neighbor_type *neighbor;

					/* For all 1905 Neighbors */
				    for (neighbor = pdevice->neighbor1905_list.ll.next;
							neighbor; neighbor = neighbor->ll.next)
					{
						if ((memcmp(neighbor->Ieee1905Id,
								peer_al_mac, MAC_ADDR_LEN) == 0) &&
							(memcmp(neighbor->NeighborInterfaceId,
								bssid, MAC_ADDR_LEN) == 0))
						{
							*out = (void *) &neighbor->metric.phyRate;
							break;
						}
				    }
				}
			}
			/* return RET_OK even if no any data collected */
			ret = RET_OK;
		}
		else
		{
			/* if no bSTA, nothing to show */
			ret = RET_NOT_FOUND;
		}
	}
	return ret;
}
/* ========================================================== */


int wbd_dataelms_i5dm_get_macaddr_by_type
(INSTANCE_TYPE inst_type, void *i5dm_inst_ptr, void* key_databuf)
{
	int ret = RET_FAIL;

	if (i5dm_inst_ptr && key_databuf)
	{
		unsigned char *mac_ptr = NULL;

		/* Try to log curr stack */
		switch (inst_type)
		{
			case INSTANCE_DEVICE:
			{
				i5_dm_device_type *device = (i5_dm_device_type *)i5dm_inst_ptr;
				mac_ptr = (unsigned char *) device->DeviceId;
			}
			break;

			case INSTANCE_INTERFACE:
			{
				i5_dm_interface_type *interfaceType =
					(i5_dm_interface_type *)i5dm_inst_ptr;
				mac_ptr = (unsigned char *) interfaceType->InterfaceId;
			}
			break;
#ifdef MULTIAP
			case INSTANCE_BSS:
			{
				i5_dm_bss_type *bss = (i5_dm_bss_type*)i5dm_inst_ptr;
				mac_ptr = (unsigned char *) bss->BSSID;
			}
			break;

			case INSTANCE_STATION:
			{
				i5_dm_clients_type *clients = (i5_dm_clients_type*)i5dm_inst_ptr;
				mac_ptr = (unsigned char *) clients->mac;
			}
			break;
#endif
			/* Don't care */
			case INSTANCE_NEIGHBOR:
			{
				i5_dm_1905_neighbor_type *neighbor =
					(i5_dm_1905_neighbor_type *)i5dm_inst_ptr;
				mac_ptr = (unsigned char *) neighbor->NeighborInterfaceId;
			}
			break;

			case INSTANCE_LEGACY_NEIGHBOR:
			{
				i5_dm_legacy_neighbor_type *legacy =
					(i5_dm_legacy_neighbor_type *)i5dm_inst_ptr;
				mac_ptr = (unsigned char *) legacy->NeighborInterfaceId;
			}
			break;

			// TBD: No avaliable key for bridge entry for now
			case INSTANCE_NETWORK:
			case INSTANCE_BRIDGE_ENTRY:
			default:
				break;
		}

		if (mac_ptr)
		{
			(void)memcpy_s(key_databuf, MAC_STR_LEN + 1, mac_ptr, MAC_ADDR_LEN);
			ret = RET_OK;
		}
	}

	return ret;
}

int wbd_dataelms_i5dm_walk
(INSTANCE_TYPE inst_type, void *i5dm_inst_ptr, wde_dm_update_cb dm_update_cb, void* priv_data)
{
	if (priv_data)
	{
		instance_walk_data *walk_data =
				(instance_walk_data *)priv_data;
		traversal_stack *curr_stack  = NULL;

		curr_stack = &(walk_data->curr_stack);

		/* Construct current stack */
		switch (inst_type)
		{
			case INSTANCE_NETWORK:
			case INSTANCE_DEVICE:
			case INSTANCE_INTERFACE:
#ifdef MULTIAP
			case INSTANCE_BSS:
			case INSTANCE_STATION:
#endif
				// record i5dm_inst_ptr in current stack for each type
			    curr_stack->i5dm_inst_ptr[inst_type] = (void*)i5dm_inst_ptr;

				// record MAC(ID) in current stack for each type
			    wbd_dataelms_i5dm_get_macaddr_by_type(inst_type, i5dm_inst_ptr,
			        &(curr_stack->macStr[inst_type]));

				// dm_update_cb = wbd_dataelms_dm_update_by_instance
				dm_update_cb(inst_type, i5dm_inst_ptr, priv_data);
			    break;

			/* Don't care stack for now */
			case INSTANCE_NEIGHBOR:
			case INSTANCE_LEGACY_NEIGHBOR:
			case INSTANCE_BRIDGE_ENTRY:
			default:
				break;
		}
	}

	return RET_OK;
}

/* Deep first traverse */
int wbd_dataelms_i5dm_traverse
(wde_dm_update_cb dm_update_cb, void* priv_data)
{
	int ret = RET_OK;
	i5_dm_network_topology_type *network = ieee1905_get_datamodel();
	i5_dm_device_type *device;
	i5_dm_interface_type *ifr;
	i5_dm_bss_type *bss;
	i5_dm_clients_type *client;

	ret = wbd_dataelms_i5dm_walk(INSTANCE_NETWORK, network, dm_update_cb, priv_data);

	foreach_i5glist_item(device, i5_dm_device_type, network->device_list)
	{
		/* only go through Agent node for now */
		if (!I5_IS_MULTIAP_AGENT(device->flags))
		{
			continue;
		}

		ret = wbd_dataelms_i5dm_walk(INSTANCE_DEVICE, device, dm_update_cb, priv_data);

		foreach_i5glist_item(ifr, i5_dm_interface_type, device->interface_list)
		{
			if (!i5DmIsInterfaceWireless(ifr->MediaType) ||
				!ifr->BSSNumberOfEntries)
			{
				continue;
			}
			ret = wbd_dataelms_i5dm_walk(INSTANCE_INTERFACE, ifr,
					dm_update_cb, priv_data);
#ifdef MULTIAP
			foreach_i5glist_item(bss, i5_dm_bss_type, ifr->bss_list)
			{
				int is_sta_existed = 0;
				ret = wbd_dataelms_i5dm_walk(INSTANCE_BSS, bss,
						dm_update_cb, priv_data);

				foreach_i5glist_item(client, i5_dm_clients_type, bss->client_list)
				{
					ret = wbd_dataelms_i5dm_walk(INSTANCE_STATION, client,
							dm_update_cb, priv_data);
					is_sta_existed = 1;
				}
				if (!is_sta_existed)
				{
					// still need to update the station related objects even if
					// no any stations associated since "STAList" is required
					// by WFA DE JSON Schema.
					ret = wbd_dataelms_i5dm_walk(INSTANCE_STATION, NULL,
						dm_update_cb, priv_data);
				}
			}
#endif /* MULTIAP */
		}
	}

	return ret;
}

int wbd_dataelms_i5dm_traverse_ts_policy_list
(INSTANCE_TYPE inst_type, WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data)
{
	int ret = RET_OK;
	i5_config_type *i5_config_ptr = ieee1905_get_i5_config();
	ieee1905_ts_policy_t *iter_policy;
	ieee1905_ssid_list_type *iter_ssid;
	_SSIDtoVIDMapping_t mapping_inst = {0};

	/* For All VLANID's */
	foreach_iglist_item(iter_policy, ieee1905_ts_policy_t,
		i5_config_ptr->policyConfig.ts_policy_list)
	{
		//WBD_ERROR("For VLANID[%d]\n", iter_policy->vlan_id);
		bzero(&mapping_inst, sizeof(mapping_inst));
		mapping_inst.vlan_id = iter_policy->vlan_id;

		/* For all the SSID's in the VLAN ID */
		foreach_iglist_item(iter_ssid, ieee1905_ssid_list_type, iter_policy->ssid_list)
		{
			//WBD_ERROR("SSID[%s] Len[%d]\n", iter_ssid->ssid.SSID,
			//	iter_ssid->ssid.SSID_len);
			(void)memcpy_s(&(mapping_inst.ssid), sizeof(mapping_inst.ssid),
					&(iter_ssid->ssid), sizeof(iter_ssid->ssid));

			//wde_dm_update_obj_cb = wbd_dataelms_dm_update_object
			dm_update_obj_cb(inst_type, oid, (void*)&mapping_inst, priv_data, 0, NULL);
		}
	}

	return ret;
}

int wbd_dataelms_i5dm_traverse_client_bssinfo_list
(INSTANCE_TYPE inst_type, WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data)
{
	int ret = RET_OK;
	i5_config_type *i5_config_ptr = ieee1905_get_i5_config();
	ieee1905_client_bssinfo_type *bss;
	dll_t *item_p;

	//WBD_ERROR("====> client_bssinfo_list.count=%d\n",
	//	i5_config_ptr->client_bssinfo_list.count);
	for (item_p = dll_head_p(&i5_config_ptr->client_bssinfo_list.head);
			!dll_end(&i5_config_ptr->client_bssinfo_list.head, item_p);
			item_p = dll_next_p(item_p))
	{
		bss = (ieee1905_client_bssinfo_type*)item_p;
		if (I5_IS_BSS_FRONTHAUL(bss->map_flag) || I5_IS_BSS_BACKHAUL(bss->map_flag))
		{
			//WBD_ERROR("====> client_bss.SSID=%s\n", bss->ssid.SSID);
			//WBD_ERROR("====> client_bss.band_flag=0x%x\n", bss->band_flag);
			//WBD_ERROR("====> client_bss.bss_name=%s\n", bss->bss_name);
			//wde_dm_update_obj_cb = wbd_dataelms_dm_update_object
			dm_update_obj_cb(inst_type, oid, (void*)bss, priv_data, 0, NULL);
		}
	}

	return ret;
}

int wbd_dataelms_i5dm_traverse_fh_akm_suites
(INSTANCE_TYPE inst_type, WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data)
{
	int ret = RET_OK;
	traversal_stack *curr_stack = &(((instance_walk_data *)priv_data)->curr_stack);
	i5_dm_device_type *device =
		(i5_dm_device_type *)(curr_stack->i5dm_inst_ptr[INSTANCE_DEVICE]);

	if (device)
	{
		i5_dm_bss_akm_suite_caps_t *bss_akm_suite = NULL;
		i5_dm_akm_suite_caps_t akm_suites = device->dev_akm_suites;
		int cnt = akm_suites.fh_akm_suites.count;

		foreach_iglist_item(bss_akm_suite, i5_dm_bss_akm_suite_caps_t,
			akm_suites.fh_akm_suites)
		{
			if (cnt-- == 0)
			{
				break;
			}
			//wde_dm_update_obj_cb = wbd_dataelms_dm_update_object
			dm_update_obj_cb(inst_type, oid, (void*)&(bss_akm_suite->akm_suite),
				priv_data, 0, NULL);
		}
	}
	return ret;
}

int wbd_dataelms_i5dm_traverse_bh_akm_suites
(INSTANCE_TYPE inst_type, WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data)
{
	int ret = RET_OK;
	traversal_stack *curr_stack = &(((instance_walk_data *)priv_data)->curr_stack);
	i5_dm_device_type *device =
		(i5_dm_device_type *)(curr_stack->i5dm_inst_ptr[INSTANCE_DEVICE]);

	if (device)
	{
		i5_dm_bss_akm_suite_caps_t *bss_akm_suite = NULL;
		i5_dm_akm_suite_caps_t akm_suites = device->dev_akm_suites;
		int cnt = akm_suites.bh_akm_suites.count;

		foreach_iglist_item(bss_akm_suite, i5_dm_bss_akm_suite_caps_t,
			akm_suites.bh_akm_suites)
		{
			if (cnt-- == 0)
			{
				break;
			}
			//wde_dm_update_obj_cb = wbd_dataelms_dm_update_object
			dm_update_obj_cb(inst_type, oid, (void*)&(bss_akm_suite->akm_suite),
				priv_data, 0, NULL);
		}
	}
	return ret;
}

int wbd_dataelms_i5dm_traverse_wifi6_sta_status
(INSTANCE_TYPE inst_type, WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data)
{
	int ret = RET_OK;
	traversal_stack *curr_stack = &(((instance_walk_data *)priv_data)->curr_stack);
	i5_dm_clients_type *client = (i5_dm_clients_type *)(curr_stack->i5dm_inst_ptr[inst_type]);
	_TIDtoQSizeMapping_t mapping_inst = {0};

	//WBD_ERROR("====> number_of_tid=%d\n", client->wifi6_sta_status.number_of_tid);
	if (client)
	{
		int i = 0;
		ieee1905_wifi6_sta_status wifi6_sta_status = client->wifi6_sta_status;

		for (i = 0; i < wifi6_sta_status.number_of_tid; i++)
		{
			mapping_inst.tid = wifi6_sta_status.tid[i];
			mapping_inst.queue_size = wifi6_sta_status.queue_size[i];
			//WBD_ERROR("====> mapping_inst.tid=%u\n", mapping_inst.tid);
			//WBD_ERROR("====> mapping_inst.queue_size=%u\n", mapping_inst.queue_size);

			//wde_dm_update_obj_cb = wbd_dataelms_dm_update_object
			dm_update_obj_cb(inst_type, oid, (void*)&mapping_inst, priv_data, 0, NULL);
		}
	}
	return ret;
}

int wbd_dataelms_i5dm_traverse_ch_scan_caps
(INSTANCE_TYPE inst_type, WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data)
{
	int ret = RET_OK;
	traversal_stack *curr_stack = &(((instance_walk_data *)priv_data)->curr_stack);
	i5_dm_interface_type *pdmif =
		(i5_dm_interface_type *)(curr_stack->i5dm_inst_ptr[inst_type]);
	_OpClassCh_t mapping_inst = {0};

	if (pdmif)
	{
		int num_of_opclass = 0, num_of_chan = 0;
		int idx_opclass = 0, idx_list = 0;
		ieee1905_channel_scan_caps_type *ChScanCaps = &pdmif->ApCaps.ChScanCaps;
		i5_dm_rc_chan_map_type *rc_chan_map;
		unsigned char curr_opclass;
		uint8 per_opclass_chanlist[IEEE1905_80211_CHAN_PER_REGCLASS] = {0};

		if (!ChScanCaps->Valid)
		{
			// no valid data, return!
			return ret;
		}

		/* Extract Number of Operating Classes : value of 0th element */
		num_of_opclass = ChScanCaps->List[0];
		idx_list++;
		//WBD_ERROR("num_of_opclass=%d\n", num_of_opclass);

		/* Extract details of each Operating Class */
		for (idx_opclass = 0; idx_opclass < num_of_opclass; idx_opclass++)
		{
			num_of_chan = 0;

			/* Extract Currnet Operating class Octet */
			curr_opclass = ChScanCaps->List[idx_list];
			idx_list++;

			/* Extract Number of Channels Octet */
			num_of_chan = ChScanCaps->List[idx_list];
			idx_list++;

			/* If All Chanspecs in Current Operating class are present,
			 * Number of Channels Octet in ChScanCaps, will be = 0,
			 * and Channel List will be empty.
			 * We have to take Channel List from rc_map in this case.
			 */
			if (num_of_chan <= 0)
			{
				/* Extract Number of Channels and Channel List from rc_map
				 * for given Operating Class
				 */
				rc_chan_map = i5DmGetChannelListFmRCMap(curr_opclass);
				if (!rc_chan_map)
				{
					WBD_ERROR("Invalid regclass: %d\n", curr_opclass);
					continue;
				}
				(void)memcpy_s(per_opclass_chanlist, sizeof(per_opclass_chanlist),
						&(rc_chan_map->channel[0]), rc_chan_map->count);
				num_of_chan = rc_chan_map->count;
			}
			else
			{
				/* Extract Channel List Octets from Channel Scan Capabilities */
				(void)memcpy_s(per_opclass_chanlist, sizeof(per_opclass_chanlist),
						&(ChScanCaps->List[idx_list]), num_of_chan);
				idx_list += num_of_chan;
			}

			mapping_inst.opclass = curr_opclass;
			mapping_inst.num_of_chan = num_of_chan;
			mapping_inst.chanlist = per_opclass_chanlist;

			//wde_dm_update_obj_cb = wbd_dataelms_dm_update_object
			dm_update_obj_cb(inst_type, oid, (void*)&mapping_inst, priv_data, 0, NULL);
		}
	}
	return ret;
}

int wbd_dataelms_i5dm_traverse_cac_cap
(INSTANCE_TYPE inst_type, WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data)
{
	int ret = RET_OK;
	traversal_stack *curr_stack = &(((instance_walk_data *)priv_data)->curr_stack);
	i5_dm_interface_type *pdmif =
		(i5_dm_interface_type *)(curr_stack->i5dm_inst_ptr[inst_type]);
	_OpClassCh_t mapping_inst = {0};

	if (pdmif)
	{
		i5_dm_cac_capabilities_t *cac_cap = pdmif->ApCaps.cac_cap;
		int i = 0, j = 0;

		if (!cac_cap)
		{
			// no capabilities, just return OK
			return ret;
		}

		// update "CACCapability" obj and its sub-object "OpClassList" by each cac type.
		for (i = 0; i < cac_cap->n_types; i++)
		{
			//wde_dm_update_obj_cb = wbd_dataelms_dm_update_object
			dm_update_obj_cb(inst_type, oid, (void*)&(cac_cap->types[i]),
			                 priv_data, 0, NULL);

			for (j = 0; j < cac_cap->types[i].n_op_class; j++)
			{
				mapping_inst.num_of_chan = cac_cap->types[i].opclasses[j].n_chan;
				mapping_inst.opclass = cac_cap->types[i].opclasses[j].opclass;
				mapping_inst.chanlist = cac_cap->types[i].opclasses[j].chan;

				//update "OpClassList"
				dm_update_obj_cb(inst_type, WDE_OID_CAC_CAP_OP_CLASS_CH,
					(void*)&(mapping_inst), priv_data, 0, NULL);
			}

			// flush json ptr for cac_op_class_obj before updating next cac_cap
			curr_stack->wde_json_ptr[WDE_OID_CAC_CAP_OP_CLASS_CH] = NULL;
		}
	}
	return ret;
}

int wbd_dataelms_i5dm_traverse_radioCaps
(INSTANCE_TYPE inst_type, WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data)
{
	int ret = RET_OK;
	traversal_stack *curr_stack = &(((instance_walk_data *)priv_data)->curr_stack);
	i5_dm_interface_type *pdmif =
		(i5_dm_interface_type *)(curr_stack->i5dm_inst_ptr[inst_type]);
	_OpClassCh_t mapping_inst = {0};

	if (pdmif)
	{
		ieee1905_radio_caps_type *RadioCaps = &pdmif->ApCaps.RadioCaps;
		unsigned int idx_list = 0, idx_opclass = 0, chan_count = 0;
		unsigned char num_of_opclass = 0;
		unsigned char opclass, tx_power_limit;
		uint8 per_opclass_chanlist[IEEE1905_80211_CHAN_PER_REGCLASS] = {0};

		if (!RadioCaps->Valid)
		{
			// no valid data, return!
			return ret;
		}

		/* Extract Number of operating classes supported for the radio:
		 * value of 0th element
		 */
		num_of_opclass = RadioCaps->List[0];
		idx_list++;
		//WBD_ERROR("num_of_opclass=%d\n", num_of_opclass);

		/* Extract details of each Operating Class */
		for (idx_opclass = 0; idx_opclass < num_of_opclass; idx_opclass++)
		{
			/* Extract Operating class Octet */
			opclass = RadioCaps->List[idx_list];
			idx_list++;

			/* Extract Maximum transmit power Octet */
			tx_power_limit = RadioCaps->List[idx_list];
			idx_list++;

			/* Extract  Unsupported chan count Octet */
			chan_count = RadioCaps->List[idx_list];
			idx_list++;

			/* Extract Channel List Octets from Channel Scan Capabilities */
			(void)memcpy_s(per_opclass_chanlist, sizeof(per_opclass_chanlist),
					&(RadioCaps->List[idx_list]), chan_count);
			idx_list += chan_count;

			mapping_inst.opclass = opclass;
			mapping_inst.num_of_chan = chan_count;
			mapping_inst.chanlist = per_opclass_chanlist;
			mapping_inst.tx_power_limit = tx_power_limit;

			//wde_dm_update_obj_cb = wbd_dataelms_dm_update_object
			dm_update_obj_cb(inst_type, oid, (void*)&mapping_inst, priv_data, 0, NULL);
		}
	}
	return ret;
}

/* Traverse function for WiFi6Capabilities
 * Parses HE IE once and updates WiFi6Capabilities object
 * Pattern: Parse once, retrieve many times with HINT_OFFSET
 */
int wbd_dataelms_i5dm_traverse_sta_wifi6cap
(INSTANCE_TYPE inst_type, WDE_ObjectID oid,
 wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data)
{
	int ret = RET_OK;
	traversal_stack *curr_stack =
		&(((instance_walk_data *)priv_data)->curr_stack);
	i5_dm_clients_type *client =
		(i5_dm_clients_type *)(curr_stack->i5dm_inst_ptr[inst_type]);
	_WiFi6Cap_t wifi6cap = {0};

	if (!client) {
		return ret;
	}

	/* Parse HE capabilities once */
	if (parse_wifi6_capabilities(client, &wifi6cap) < 0) {
		/* Parse failed, but still return OK with empty object */
		wifi6cap.valid = 1;
	}

	/* Update WiFi6Capabilities object with parsed data */
	dm_update_obj_cb(inst_type, oid, (void*)&wifi6cap, priv_data, 0, NULL);

	return ret;
}

int wbd_dataelms_i5dm_traverse_cac_active_info
(INSTANCE_TYPE inst_type, WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data)
{
	int ret = RET_OK;
	traversal_stack *curr_stack = &(((instance_walk_data *)priv_data)->curr_stack);
	i5_dm_device_type *device = (i5_dm_device_type *)(curr_stack->i5dm_inst_ptr[inst_type]);

	if (device)
	{
		int i;
		uint8 n_chan;
		ieee1905_opclass_chan_info_list_t *active_info = device->active_info;

		if (!active_info)
		{
			// no active_info, but we still allow the object can be created since
			// it's required by WFA DE JSON Schema.
			dm_update_obj_cb(inst_type, oid, NULL, priv_data, 1, NULL);
			return ret;
		}

		n_chan = active_info->n_count;
		//WBD_ERROR("n_chan=%d\n", n_chan);

		for (i = 0; i < n_chan; i++)
		{
			//wde_dm_update_obj_cb = wbd_dataelms_dm_update_object
			dm_update_obj_cb(inst_type, oid, (void*)&(active_info->info[i]),
				priv_data, 0, NULL);
		}
	}
	return ret;
}

int wbd_dataelms_i5dm_traverse_cac_inactive_info
(INSTANCE_TYPE inst_type, WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data)
{
	int ret = RET_OK;
	traversal_stack *curr_stack = &(((instance_walk_data *)priv_data)->curr_stack);
	i5_dm_device_type *device = (i5_dm_device_type *)(curr_stack->i5dm_inst_ptr[inst_type]);

	if (device)
	{
		int i;
		uint8 n_chan;
		ieee1905_opclass_chan_info_list_t *inactive_info = device->inactive_info;

		if (!inactive_info)
		{
			// no active_info, but we still allow the object can be created since
			// it's required by WFA DE JSON Schema.
			dm_update_obj_cb(inst_type, oid, NULL, priv_data, 1, NULL);
			return ret;
		}

		n_chan = inactive_info->n_count;
		//WBD_ERROR("n_chan=%d\n", n_chan);

		for (i = 0; i < n_chan; i++)
		{
			//wde_dm_update_obj_cb = wbd_dataelms_dm_update_object
			dm_update_obj_cb(inst_type, oid, (void*)&(inactive_info->info[i]),
				priv_data, 0, NULL);
		}
	}
	return ret;
}

int wbd_dataelms_i5dm_traverse_cac_ongoing_info
(INSTANCE_TYPE inst_type, WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data)
{
	/* TODO: Currently the ongoing CAC channels it not stored at Controller */

	// no ongoing_info, but we still allow the object can be created since
	// it's required by WFA DE JSON Schema.
	dm_update_obj_cb(inst_type, oid, NULL, priv_data, 1, NULL);

	return RET_OK;
}

int wbd_dataelms_i5dm_traverse_multiap_backhaul
(INSTANCE_TYPE inst_type, WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data)
{
	/*  Find which i5 neighbor to controller Agent as backhaul neighbor
		Base on backhaul neighbor to get local i5 interface.
		If the interface is wifi , get peer i5 sta for
		CurrentOpClass and backhaul stats.
		TODO : handle MLO backhaul
	*/

	int ret = RET_OK;
	traversal_stack *curr_stack = &(((instance_walk_data *)priv_data)->curr_stack);
	i5_dm_device_type* curr_dev =
		(i5_dm_device_type *)(curr_stack->i5dm_inst_ptr[INSTANCE_DEVICE]);

	i5_dm_1905_neighbor_type *neighbor = NULL;
	i5_dm_interface_type *bh_pdmif = NULL;
	i5_dm_clients_type *bh_sta_peer = NULL;
	_MultiAPBackhaul_t multiap_bh = {0};

	//NOTICE("#### curr_dev: %p", curr_dev);

	if (!curr_dev) //current dev
		return RET_FAIL;

	if (I5_IS_MULTIAP_CONTROLLER(curr_dev->flags) || I5_IS_CTRLAGENT(curr_dev->flags))
	{
#if 0
		//curr dev is controllor/ctrlAgent, so no backhaul ? ...
		NOTICE("#### dev is controller :"I5_MAC_DELIM_FMT" CO:0x%x CA:0x%x\n",
		I5_MAC_PRM(curr_dev->DeviceId),
		I5_IS_MULTIAP_CONTROLLER(curr_dev->flags),
		I5_IS_CTRLAGENT(curr_dev->flags));
#endif
		//TODO: TR181 2.18 obsolete most of parameters in WDE_OID_MULTIAP_DEV_BH.
		dm_update_obj_cb(INSTANCE_DEVICE, WDE_OID_MULTIAP_DEV_BH,
		                (void*)&multiap_bh, priv_data, 0, NULL);
		return RET_OK;
	}

	neighbor = i5DmGetBHNeighborByDev(curr_dev);

	if (neighbor)
	{
		(void)memcpy_s(multiap_bh.peer_addr,  sizeof(multiap_bh.peer_addr),
				neighbor->NeighborInterfaceId, MAC_ADDR_LEN);
		(void)memcpy_s(multiap_bh.peer_devid, sizeof(multiap_bh.peer_devid),
				neighbor->Ieee1905Id, MAC_ADDR_LEN);
		(void)memcpy_s(multiap_bh.local_addr, sizeof(multiap_bh.local_addr),
				neighbor->LocalInterfaceId, MAC_ADDR_LEN);

		//get interface instance by local interface ID

		bh_pdmif = i5DmInterfaceFind(curr_dev, (neighbor->LocalInterfaceId));

		if (bh_pdmif)
		{
			snprintf((char*)multiap_bh.linktype, sizeof(multiap_bh.linktype), "%s",
				i5DmIsInterfaceWireless(bh_pdmif->MediaType)
				? "Wi-Fi":"Ethernet");

			if (i5DmIsInterfaceWireless(bh_pdmif->MediaType))
			{
				/* Find corresponding STA client from entire topology */
				i5_dm_clients_type* sta = NULL;
				sta = i5DmFindClientInTopology(bh_pdmif->InterfaceId);

				if (sta)
				{//Construct struct
					bh_sta_peer = sta;
				} else
				{
#if 0
					NOTICE("#### found bh on dev:"I5_MAC_DELIM_FMT
					    " intfID:"I5_MAC_DELIM_FMT"but No peer STA..\n",
					    I5_MAC_PRM(curr_dev->DeviceId),
					    I5_MAC_PRM(bh_pdmif->InterfaceId));
#endif
				}
			}
		}

		//TODO: TR181 2.18 obsolete most of parameters in WDE_OID_MULTIAP_DEV_BH.
		dm_update_obj_cb(INSTANCE_DEVICE, WDE_OID_MULTIAP_DEV_BH,
		                 (void*)&multiap_bh, priv_data, 0, NULL);

		curr_stack->wde_json_ptr[WDE_OID_MULTIAP_DEV_BH_STATS] = NULL;
		curr_stack->wde_json_ptr[WDE_OID_MULTIAP_DEV_BH_CUR_OPCLASS] = NULL;
		if (bh_sta_peer) //for wifi backhaul only
		{
			dm_update_obj_cb(INSTANCE_STATION, WDE_OID_MULTIAP_DEV_BH_STATS,
			                 (void*)bh_sta_peer, priv_data, 0, NULL);
			dm_update_obj_cb(INSTANCE_INTERFACE, WDE_OID_MULTIAP_DEV_BH_CUR_OPCLASS,
			                 (void*)bh_pdmif, priv_data, 0, NULL);
		} else
		{
			dm_update_obj_cb(INSTANCE_STATION, WDE_OID_MULTIAP_DEV_BH_STATS,
			                 (void*)NULL, priv_data, WDE_JOBJ_ADD_NULL, NULL);
			dm_update_obj_cb(INSTANCE_INTERFACE, WDE_OID_MULTIAP_DEV_BH_CUR_OPCLASS,
			                 (void*)NULL, priv_data, WDE_JOBJ_ADD_NULL, NULL);
		}
	} else
	{
		ERROR("#### no bh neigh on dev:"I5_MAC_DELIM_FMT"\n",
		      I5_MAC_PRM(curr_dev->DeviceId));
		ret = RET_FAIL;
	}

	return ret;
}

int wbd_dataelms_i5dm_traverse_bstamld
(INSTANCE_TYPE inst_type, WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data)
{
	int ret = RET_OK;
	traversal_stack *curr_stack = &(((instance_walk_data *)priv_data)->curr_stack);
	i5_dm_device_type* curr_dev =
		(i5_dm_device_type *)(curr_stack->i5dm_inst_ptr[INSTANCE_DEVICE]);
	i5_dm_interface_type *bstamld_pdmif = NULL;

	//NOTICE("#### curr_dev: %p", curr_dev);

	if (curr_dev) //current dev
	{
		i5_dm_interface_type *pdmif = NULL;
		/* For all the interfaces in this device get BSTA info */
		foreach_i5glist_item(pdmif, i5_dm_interface_type,
			curr_dev->interface_list)
		{
			if (!I5_IS_BSS_STA(pdmif->mapFlags))
				continue;
			//NOTICE("#### mapFlags:%01X flags:%04X", pdmif->mapFlags, pdmif->flags);

			if (I5_IS_IFR_MLO_ENAB(pdmif->flags))
				bstamld_pdmif = pdmif;

			break;
		}
	}

	if (bstamld_pdmif)
	{
		/* Find corresponding bstaMLD client from entire topology */
		i5_dm_clients_type* sta = NULL;

		/* NOTICE("#### found bstaMLD self:"I5_MAC_DELIM_FMT" peer:"I5_MAC_DELIM_FMT"",
		           I5_MAC_PRM(bstamld_pdmif->self_mld_addr),
		           I5_MAC_PRM(bstamld_pdmif->bsta_peer_mld));
		*/
		sta = i5DmFindClientInTopology(bstamld_pdmif->self_mld_addr);

		if (sta && sta->mld_conf)
		{//Construct struct
			_bstaMLD_info_t info;
			_bstaMLD_conf_t conf;
			char *strbuf = NULL;
			int strbuf_len = 64, totlen = 0;
			i5_sta_mld_affiliated_sta_conf_t *aff_sta = NULL;
			bzero(&info, sizeof(_bstaMLD_info_t));
			bzero(&conf, sizeof(_bstaMLD_conf_t));

			/* NOTICE("#### found sta:"I5_MAC_DELIM_FMT" bsta:%d",
			          I5_MAC_PRM(sta->sta_mld),
			          I5_CLIENT_IS_BSTA(sta));
			*/

			(void)memcpy_s(info.mld_addr, sizeof(info.mld_addr),
					bstamld_pdmif->self_mld_addr, MAC_ADDR_LEN);
			(void)memcpy_s(info.bssid, sizeof(info.bssid),
					bstamld_pdmif->bsta_peer_mld, MAC_ADDR_LEN);

			/* NOTICE("#### INFO mld_addr:"I5_MAC_DELIM_FMT" BSSID:"I5_MAC_DELIM_FMT"",
			           I5_MAC_PRM(info.mld_addr),
			           I5_MAC_PRM(info.bssid));
			*/

			strbuf = calloc(1, strbuf_len);

			if (strbuf)
			{
				char tmpline[64] = {0};

				foreach_iglist_item(aff_sta, i5_sta_mld_affiliated_sta_conf_t,
					sta->mld_conf->affiliated_stas)
				{
					snprintf(tmpline, 64, ""I5_MAC_DELIM_FMT",",
						I5_MAC_PRM(aff_sta->sta_mac));
					wbd_strcat_with_realloc_buffer(&strbuf, &strbuf_len,
						&totlen, 64, tmpline);
				}

				strbuf[totlen] = '\0';
			}

			info.affSTA_list = (unsigned char *)strbuf;

			curr_stack->wde_json_ptr[WDE_OID_bSTAMLD] = NULL;
			dm_update_obj_cb(inst_type, WDE_OID_bSTAMLD, (void*)&info,
			                 priv_data, 0, NULL);

			conf.mld_mode = sta->mld_conf->mld_mode;
			curr_stack->wde_json_ptr[WDE_OID_bSTAMLD_CONF] = NULL;
			dm_update_obj_cb(inst_type, WDE_OID_bSTAMLD_CONF, (void*)&conf,
			                 priv_data, 0, NULL);

			if (info.affSTA_list)
				free(info.affSTA_list);

			ret = RET_OK;
		}

	} else
	{
		DEBUG("#### No bstamld bss on curr_dev: %p", curr_dev);
	}

	return ret;
}

int wbd_dataelms_i5dm_traverse_bstamld_conf
(INSTANCE_TYPE inst_type, WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data)
{
	/* TODO: Find corresponding dm client on other device ? */

//	dm_update_obj_cb(inst_type, oid, NULL, priv_data, 1, NULL);

	return RET_OK;
}


int wbd_dataelms_i5dm_traverse_monitorlist
(INSTANCE_TYPE inst_type, WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data)
{
	int ret = RET_OK;
	traversal_stack *curr_stack = &(((instance_walk_data *)priv_data)->curr_stack);
	i5_dm_interface_type *pdmif =
		(i5_dm_interface_type *)(curr_stack->i5dm_inst_ptr[inst_type]);

	if (pdmif)
	{
		i5_dm_bss_type *i5_bss;
		wbd_bss_item_t *wbd_bss;
		wbd_monitor_sta_item_t *sta_item = NULL;
		dll_t *sta_item_p;

		foreach_i5glist_item(i5_bss, i5_dm_bss_type, pdmif->bss_list)
		{
			wbd_bss = (wbd_bss_item_t*)i5_bss->vndr_data;
			if (!wbd_bss)
			{
				continue;
			}

			foreach_glist_item(sta_item_p, wbd_bss->monitor_sta_list)
			{
				sta_item = (wbd_monitor_sta_item_t*)sta_item_p;
				//WBD_ERROR("sta["MACF"].\n", ETHERP_TO_MACF(&(sta_item->sta_mac)));
				//WBD_ERROR("rssi=%d\n", sta_item->rssi);

				//wde_dm_update_obj_cb = wbd_dataelms_dm_update_object
				dm_update_obj_cb(inst_type, oid, (void*)sta_item,
				                 priv_data, 0, NULL);
			}
		}
	}
	return ret;
}

int wbd_dataelms_i5dm_traverse_APMLD
(INSTANCE_TYPE inst_type, WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data)
{
	int ret = RET_OK;
	int new_entry = 0;
	traversal_stack *curr_stack = &(((instance_walk_data *)priv_data)->curr_stack);
	i5_dm_bss_type *bss =
		(i5_dm_bss_type *)(curr_stack->i5dm_inst_ptr[inst_type]);

	if (bss)
	{
		//Check curr bss have MLD enable or not.
		if (I5_BSS_IS_MLO_ENAB(bss))
		{
			json_object* APMLD_arr_obj = NULL;
			json_object* APMLD_obj = NULL;
			//Check APMLD created or not .... TODO: Traverse JSON ..
			if (curr_stack->wde_json_ptr[WDE_OID_DEVICE])
			{
				json_object* parent_index_obj = NULL;
				parent_index_obj = (curr_stack->wde_json_ptr[WDE_OID_DEVICE]);

				//Try to get/create Network.DeviceList.APMLD
				if (!json_object_object_get_ex(parent_index_obj, "APMLD",
					&APMLD_arr_obj))
				{
					//First one, create empty APMLD Array obj.
					APMLD_arr_obj = Create_JSON_Array();
					Append_JSON_Object(parent_index_obj,
						"APMLD", APMLD_arr_obj);
				}

				if (APMLD_arr_obj &&
					json_object_is_type(APMLD_arr_obj, json_type_array))
				{
					//Seek APMLD_arr_obj for match with current bss's MLD addr
					char mld_addr[64];
					snprintf(mld_addr, 64, I5_MAC_DELIM_FMT,
					         I5_MAC_PRM(bss->mld_addr));

					Get_JSON_Obj_by_key_val(APMLD_arr_obj, "MLDMACAddress",
					        (void*)mld_addr, json_type_string, &APMLD_obj);

					DEBUG("finding by ["I5_MAC_DELIM_FMT"]",
					       I5_MAC_PRM(bss->mld_addr));

					//not found, create APMLD JSON obj.
					if (APMLD_obj == NULL)
					{
						DEBUG("Not FOUND,create new one");
						APMLD_obj = Create_JSON_Object();
						new_entry = 1;
					}


					if (APMLD_obj)
					{
						dm_update_obj_cb(inst_type, WDE_OID_APMLD,
								(void*)bss, priv_data,
								WDE_JOBJ_UPDATE_EXIST, APMLD_obj);
					}

					if (new_entry)
						Add_JSON_Array(APMLD_arr_obj, APMLD_obj);
				}

			} else
			{
				DEBUG("found exsit entry.");
			}

			//Update JSON stack WDE_OID_APMLD for child use
			curr_stack->wde_json_ptr[WDE_OID_APMLD] = APMLD_obj;

			if (APMLD_arr_obj)
			{
				//json_object_put(APMLD_arr_obj);
				APMLD_arr_obj = NULL;
			}

			//Update APMLD JSON child obj...
			curr_stack->wde_json_ptr[WDE_OID_APMLD_CONF] = NULL;
			dm_update_obj_cb(inst_type, WDE_OID_APMLD_CONF, (void*)bss, priv_data,
					WDE_JOBJ_ADD_NEW, NULL);

			//TODO : Update WDE_OID_APMLD_TIDMAP
			dm_update_obj_cb(inst_type, WDE_OID_APMLD_TIDMAP, (void*)bss, priv_data,
					WDE_JOBJ_ADD_NULL, NULL);

			//Update AffAP JSON obj with curr bss.
			curr_stack->wde_json_ptr[WDE_OID_APMLD_AFFAP] = NULL;
			dm_update_obj_cb(inst_type, WDE_OID_APMLD_AFFAP, (void*)bss, priv_data,
					WDE_JOBJ_ADD_NEW, NULL);

			// Create empty Array obj for Network.DeviceList.APMLD.STAMLD
			if (APMLD_obj)
			{
				json_object* STAMLD_arr_obj = NULL;
				STAMLD_arr_obj = Create_JSON_Array();
				Append_JSON_Object(APMLD_obj,
					"STAMLD", STAMLD_arr_obj);
			}
		}

	}

	return ret;
}

int wbd_dataelms_i5dm_traverse_STAMLD
(INSTANCE_TYPE inst_type, WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data)
{
	int ret = RET_OK;
	int new_entry = 0;
	traversal_stack *curr_stack = &(((instance_walk_data *)priv_data)->curr_stack);
	i5_dm_clients_type* i5_sta =
		(i5_dm_clients_type *)(curr_stack->i5dm_inst_ptr[inst_type]);

	if (i5_sta)
	{
		//Check curr sta have MLD enable or not.
		if (I5_CLIENT_IS_MLO(i5_sta))
		{
			json_object* STAMLD_arr_obj = NULL;
			json_object* STAMLD_obj = NULL;
			//Check STAMLD created or not
			//get parent jobj from stack ? ..may not correct one.
			if (curr_stack->wde_json_ptr[WDE_OID_APMLD])
			{
				json_object* parent_index_obj = NULL;
				parent_index_obj = (curr_stack->wde_json_ptr[WDE_OID_APMLD]);

				//Try to get/create Network.DeviceList.STAMLD
				if (!json_object_object_get_ex(parent_index_obj,
				                               "STAMLD", &STAMLD_arr_obj))
				{
					//First one, may create empty APMLD Array obj.
					STAMLD_arr_obj = Create_JSON_Array();
					Append_JSON_Object(parent_index_obj,
						"STAMLD", STAMLD_arr_obj);
				}

				if (STAMLD_arr_obj &&
				    json_object_is_type(STAMLD_arr_obj, json_type_array))
				{
					//Seek STAMLD_arr_obj for match with current bss's MLD addr
					char mld_addr[64];
					snprintf(mld_addr, 64, I5_MAC_DELIM_FMT,
					         I5_MAC_PRM(i5_sta->sta_mld));

					Get_JSON_Obj_by_key_val(STAMLD_arr_obj, "MLDMACAddress",
					                       (void*)mld_addr, json_type_string,
					                       &STAMLD_obj);

					DEBUG("finding by ["I5_MAC_DELIM_FMT"]",
					       I5_MAC_PRM(i5_sta->sta_mld));

					//not found, create APMLD JSON obj.
					if (STAMLD_obj == NULL)
					{
						DEBUG("Not FOUND,create new one");
						STAMLD_obj = Create_JSON_Object();
						new_entry = 1;
					}

					if (STAMLD_obj)
					{
						dm_update_obj_cb(inst_type, WDE_OID_STAMLD,
								(void*)i5_sta, priv_data,
								WDE_JOBJ_UPDATE_EXIST, STAMLD_obj);
					}

					if (new_entry)
					{
						Add_JSON_Array(STAMLD_arr_obj, STAMLD_obj);
					} else
					{
						DEBUG("found exsit entry.");
					}
				}

				curr_stack->wde_json_ptr[WDE_OID_STAMLD] = STAMLD_obj;

				curr_stack->wde_json_ptr[WDE_OID_STAMLD_WIFI7CAP] = NULL;
				dm_update_obj_cb(inst_type, WDE_OID_STAMLD_WIFI7CAP,
				                 (void*)i5_sta, priv_data,
				                 WDE_JOBJ_ADD_NEW, NULL);

				curr_stack->wde_json_ptr[WDE_OID_STAMLD_CONF] = NULL;
				dm_update_obj_cb(inst_type, WDE_OID_STAMLD_CONF,
				                 (void*)i5_sta, priv_data,
				                 WDE_JOBJ_ADD_NEW, NULL);

				//Create Aff_AP JSON obj
				if (i5_sta->mld_conf)
				{
					i5_sta_mld_affiliated_sta_conf_t *affiliated_sta = NULL;

					/* one Affiliated STA Metrics TLV for
					   each Affiliated STA linked to an Affiliated AP
					 */

					foreach_iglist_item(affiliated_sta,
					                    i5_sta_mld_affiliated_sta_conf_t,
					                    i5_sta->mld_conf->affiliated_stas)
					{
						//Update AffAP JSON obj with curr bss.
						curr_stack->wde_json_ptr[WDE_OID_STAMLD_AFFSTA]
						                    = NULL;

						dm_update_obj_cb(inst_type, WDE_OID_STAMLD_AFFSTA,
						                 (void*)affiliated_sta, priv_data,
						                 WDE_JOBJ_ADD_NEW, NULL);
					}
				}
			}
		}
	}
	return ret;
}

_chscan_item* wbd_dataelms_i5dm_create_chscan_item
(ieee1905_chscan_result_item* ptr)
{
	_chscan_item* item = NULL;

	item = malloc(sizeof(_chscan_item));
	if (item)
	{
		INIT_LIST_HEAD(item->hook);
		item->opclass = ptr->opclass;
		item->ptr = ptr;
	}

	return item;
}

int wbd_dataelms_i5dm_append_opclass_list
(struct list_head* opclass_list, ieee1905_chscan_result_item* ptr)
{

	_chscan_item* item = NULL;

	item = wbd_dataelms_i5dm_create_chscan_item(ptr);

	if (item)
	{
		struct list_head *pos = NULL;
		_chscan_group* target_group = NULL;
		_chscan_group* group = NULL;

		LIST_FOR_EACH(opclass_list, pos)
		{
			group = bcontainer_of(pos, _chscan_group, hook);
			if (group->opclass_wb.opclass == item->opclass)
			{
				target_group = group;
				break;
			}
		}

		if (!target_group)
		{
			target_group = malloc(sizeof(_chscan_group));
			if (target_group)
			{
				INIT_LIST_HEAD(target_group->hook);
				INIT_LIST_HEAD(target_group->chan_list);
				target_group->opclass_wb.num_of_chan = 0;
				target_group->opclass_wb.opclass = item->opclass;
				list_add(opclass_list, &(target_group->hook));
			}
		}

		if (target_group)
		{
			target_group->opclass_wb.num_of_chan++;
			list_add(&(target_group->chan_list), &(item->hook));
		} else
		{
			free(item);
			item = NULL;
		}
	}

	return (item != NULL);
}

void wbd_dataelms_i5dm_destroy_opclass_list
(struct list_head* opclass_list)
{
	_chscan_group* group = NULL;
	_chscan_item* item = NULL;
	int free_cnt = 0;

	LIST_FOR_EACH_SAFE_POS(opclass_list, group, _chscan_group, hook)
	{
		//group = bcontainer_of(pos, CHSCAN_GROUP, hook);
		list_del(&group->hook);
		LIST_FOR_EACH_SAFE_POS(&(group->chan_list), item, _chscan_item, hook)
		{
			//item = bcontainer_of(pos, CHSCAN_GROUP, hook);
			list_del(&item->hook);
			++free_cnt;
			free(item);
		}
		free(group);
	}

	return;
}

int wbd_dataelms_i5dm_traverse_scan_result
(INSTANCE_TYPE inst_type, WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data)
{
	int ret = RET_OK;
	ieee1905_chscan_result_item* scan_result_item = NULL;
	traversal_stack *curr_stack = &(((instance_walk_data *)priv_data)->curr_stack);
	i5_dm_device_type *device =
		(i5_dm_device_type *)(curr_stack->i5dm_inst_ptr[INSTANCE_DEVICE]);
	i5_dm_interface_type *pdmif =
		(i5_dm_interface_type *)(curr_stack->i5dm_inst_ptr[INSTANCE_INTERFACE]);
	int alloc_cnt = 0;
	struct list_head opclass_list;
	_chscan_group *group = NULL;
	_chscan_item *item = NULL;
	unsigned char *scan_list_ts = NULL;
	unsigned int agg_scan_duration = 0;
	bool scan_type = FALSE;

	INIT_LIST_HEAD(opclass_list);

	/* For all chscan_report_msg in the device */ /* by opclass */
	/* Screen chscan_result_list for current radio and classify by opclass */
	foreach_iglist_item(scan_result_item, ieee1905_chscan_result_item,
		device->stored_chscan_results.chscan_result_list)
	{
		if (memcmp(pdmif->InterfaceId, scan_result_item->radio_mac, MAC_ADDR_LEN) == 0)
		{
			++alloc_cnt;
			wbd_dataelms_i5dm_append_opclass_list(&opclass_list, scan_result_item);
			if (!scan_list_ts && (scan_result_item->timestamp_length > 0))
				scan_list_ts = scan_result_item->timestamp;
			agg_scan_duration = scan_result_item->aggregate_scan_duration;
			scan_type = (scan_result_item->chscan_result_flag
						& MAP_CHSCAN_RES_SCANTYPE);
		}
	}

	/*
		[WDE_OID_SCAN_RESULT]	= "Network.DeviceList.RadioList.ScanResultList.",
	*/
	if (alloc_cnt)
	{
		_ScanResult_t scan_result = {0};
		scan_result.num_of_opclass = list_count(&opclass_list);
		scan_result.aggregate_scan_duration = agg_scan_duration;
		scan_result.scan_type = scan_type;

		//Get timestamp from opclass_list.
		if (scan_list_ts)
			snprintf((char *)scan_result.timestamp,
					sizeof(scan_result.timestamp), "%s", scan_list_ts);
		else
			(void)memcpy_s(&(scan_result.timestamp), sizeof(scan_result.timestamp),
					collect_TS, WBD_MAX_BUF_32-1);

		dm_update_obj_cb(inst_type, oid, (void*)&scan_result, priv_data, 0, NULL);
	} else
	{
		dm_update_obj_cb(inst_type, oid, (void*)NULL, priv_data, 1, NULL);
		return ret;
	}

	LIST_FOR_EACH_SAFE_POS(&opclass_list, group, _chscan_group, hook)
	{

		/* iterator opclass
		[WDE_OID_SCAN_RESULT_OP_CLASS] =
			"Network.DeviceList.RadioList.ScanResultList.OpClassScanList.",
			ieee1905_chscan_result_item->opclass
		*/
		dm_update_obj_cb(inst_type, WDE_OID_SCAN_RESULT_OP_CLASS,
			(void*)&(group->opclass_wb), priv_data, 0, NULL);

		LIST_FOR_EACH_SAFE_POS(&(group->chan_list), item, _chscan_item, hook)
		{
			ieee1905_chscan_result_item *emt_p = NULL;
			ieee1905_chscan_result_nbr_item *emt_nbr_p = NULL;

			/* iterator channel
			[WDE_OID_SCAN_RESULT_CH] =
				"Network.DeviceList.RadioList.ScanResultList.
					OpClassScanList.ChannelScanList.",
				ieee1905_chscan_result_item->channel
			*/
			dm_update_obj_cb(inst_type, WDE_OID_SCAN_RESULT_CH,
				(void*)item->ptr, priv_data, 0, NULL);

			/* iterator neighbor_list
			   [WDE_OID_SCAN_RESULT_NEIGHBOR] =
				"Network.DeviceList.RadioList.ScanResultList.
					OpClassScanList.ChannelScanList.NeighborList.",
				ieee1905_chscan_result_item->neighbor_list
			*/

			emt_p = (ieee1905_chscan_result_item*) item->ptr;
			/* Extract details for each Neighbor */
			foreach_iglist_item(emt_nbr_p, ieee1905_chscan_result_nbr_item,
				emt_p->neighbor_list) {
				dm_update_obj_cb(inst_type, WDE_OID_SCAN_RESULT_NEIGHBOR,
					(void*)emt_nbr_p, priv_data, 0, NULL);
			}

			if (curr_stack->wde_json_ptr[WDE_OID_SCAN_RESULT_NEIGHBOR] == NULL)
			{
				dm_update_obj_cb(inst_type, WDE_OID_SCAN_RESULT_NEIGHBOR,
					NULL, priv_data, 1, NULL);
			}

			curr_stack->wde_json_ptr[WDE_OID_SCAN_RESULT_NEIGHBOR] = NULL;
		}

		if (curr_stack->wde_json_ptr[WDE_OID_SCAN_RESULT_CH] == NULL)
		{
			dm_update_obj_cb(inst_type, WDE_OID_SCAN_RESULT_CH,
					NULL, priv_data, 1, NULL);
		}

		curr_stack->wde_json_ptr[WDE_OID_SCAN_RESULT_CH] = NULL;
	}
	curr_stack->wde_json_ptr[WDE_OID_SCAN_RESULT_OP_CLASS] = NULL;

	wbd_dataelms_i5dm_destroy_opclass_list(&opclass_list);
	return ret;
}

int wbd_dataelms_i5dm_traverse_ieee1905_sec_info
(INSTANCE_TYPE inst_type, WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data)
{
	int ret = RET_OK;
	traversal_stack *curr_stack = &(((instance_walk_data *)priv_data)->curr_stack);
	i5_dm_device_type *device =
		(i5_dm_device_type *)(curr_stack->i5dm_inst_ptr[INSTANCE_DEVICE]);
	_IEEE1905Sec_t sec_inst = {0};

	/* onboarding_proto: 0: 1905 Device Provisioning Protocol
	  * integrity_algo: 0: HMAC-SHA256
	  * encryption_algo: 0: AES-SIV
	  */

	if (device && I5_IS_P2_AP_CAP_DPP_ONBOARD(device->p2ApCap.flags))
	{
		//wde_dm_update_obj_cb = wbd_dataelms_dm_update_object
		dm_update_obj_cb(inst_type, oid, (void*)&sec_inst, priv_data, 0, NULL);
	}
	return ret;
}

int wbd_dataelms_i5dm_traverse_freq_sepa_list
(INSTANCE_TYPE inst_type, WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data)
{
	int ret = RET_OK;
	traversal_stack *curr_stack = &(((instance_walk_data *)priv_data)->curr_stack);
	i5_dm_interface_type *pdmif =
		(i5_dm_interface_type *)(curr_stack->i5dm_inst_ptr[inst_type]);

	if (pdmif)
	{
		int i, num = 0;
		mld_records_type *records = NULL;

		switch (oid)
		{
			case WDE_OID_CAP_WIFI7APROLE_STR_FS:
				num = pdmif->RadioMLDCaps.NumAPSTRRecords;
				records = pdmif->RadioMLDCaps.APSTRRecords;
				break;
			case WDE_OID_CAP_WIFI7bSTAROLE_STR_FS:
				num = pdmif->RadioMLDCaps.NumbSTASTRRecords;
				records = pdmif->RadioMLDCaps.bSTASTRRecords;
				break;
			/* current only the STR is supported */
			case WDE_OID_CAP_WIFI7APROLE_EMLMR_FS:
			case WDE_OID_CAP_WIFI7APROLE_EMLSR_FS:
			case WDE_OID_CAP_WIFI7APROLE_NSTR_FS:
			case WDE_OID_CAP_WIFI7bSTAROLE_EMLMR_FS:
			case WDE_OID_CAP_WIFI7bSTAROLE_EMLSR_FS:
			case WDE_OID_CAP_WIFI7bSTAROLE_NSTR_FS:
			default:
				break;
		}

		if (num == 0)
		{
			//since FreqSeparation is required in spec., add NULL if we don't have it
			dm_update_obj_cb(inst_type, oid, (void*)NULL, priv_data, 1, NULL);
			return ret;
		}

		for (i = 0; i < num; i++)
		{
			mld_records_type *tmp_rec = &(records[i]);

			//wde_dm_update_obj_cb = wbd_dataelms_dm_update_object
			dm_update_obj_cb(inst_type, oid, (void*)tmp_rec, priv_data, 0, NULL);
		}
	}
	return ret;
}

int wbd_dataelms_i5dm_traverse_bSTA_mac
(INSTANCE_TYPE inst_type, WDE_ObjectID oid, wde_dm_update_obj_cb dm_update_obj_cb, void* priv_data)
{
	int ret = RET_OK;
	traversal_stack *curr_stack = &(((instance_walk_data *)priv_data)->curr_stack);
	i5_dm_interface_type *pdmif =
		(i5_dm_interface_type *)(curr_stack->i5dm_inst_ptr[inst_type]);

	if (pdmif)
	{
		if (I5_IS_BSS_STA(pdmif->mapFlags))
		{
			//wde_dm_update_obj_cb = wbd_dataelms_dm_update_object
			dm_update_obj_cb(inst_type, oid, (void*)pdmif, priv_data, 0, NULL);
		}
		else
		{
			//since BackhaulSta is required in spec., add NULL if we don't have it
			dm_update_obj_cb(inst_type, oid, (void*)NULL, priv_data, 1, NULL);
		}
	}
	return ret;
}
