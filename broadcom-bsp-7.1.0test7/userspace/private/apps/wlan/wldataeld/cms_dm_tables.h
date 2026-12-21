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

#ifndef __CMS_DM_TABLES_H__
#define __CMS_DM_TABLES_H__


#include "cms.h"
#include "cms_msg.h"
#include "cms_mdm.h"
#include "cms_util.h"
#include "mdm_object.h"
#include "cms_core.h"
#include "cms_dm_access.h"


typedef struct
{
	int oid;
	char *paramName;
} pathdesc_entry;


typedef struct writeback_entry Writeback_entry;

typedef int (*fullpath_translate)(Writeback_entry* Entry, InstanceIdStack iidStack,
	PhlSetParamValue_t *Out);

struct writeback_entry
{
	MdmParamTypes  param_type; //Auto fill During Engage
	void*  priv_data;
	unsigned int  flag;
	pathdesc_entry  desc;
	fullpath_translate  translate_hook;
	Retrieve_param_fullpath_desc *Retrieve_handle[DM_TYPE_MAX];
};

#define TRANS_TYPE(retr_type, mdm_type) (((mdm_type)<<RETRIEVE_BIT)|(retr_type))

typedef struct
{
	char *type_str;
	MdmParamTypes paramType;
} StringToParamType_entry;

typedef struct
{
	unsigned int  flag;
	/* 0x0: "type0 object"
	 *         - It's a multiple instance object and
	               it is one of the "device/radio/bss/sta" objects, or
	 *         - It's a single instance object and it's the child
	               of the "device/radio/bss/sta" objects
	 *         For example:
	 *               "Device.WiFi.MultiAP.APDevice.{i}.Radio.{i}."
	 *               "Device.WiFi.DataElements.Network.Device.{i}.Radio.{i}.Capabilities."
	 * 0x1: "type1 object"
	 *         - It's a multiple instance object and it must be a descendant object
	               of the "device/radio/bss/sta" objects
	 *        For example:
	 *             "Device.WiFi.DataElements.Network.Device.{i}.Radio.{i}.
	                 CurrentOperatingClassProfile.{i}."
	 *             "Device.WiFi.DataElements.Network.Device.{i}.Radio.{i}.
	                 ScanResult.{i}.OpClassScan.{i}.ChannelScan.{i}.NeighborBSS.{i}."
	 */

	INSTANCE_TYPE type;
	char* fullpath;
} Instance_oid_related_entry;

typedef struct
{
	int oid;
	int parent_oid;
	Retrieve_obj_fullpath_desc  *Retrieve_handle[DM_TYPE_MAX];
} objs_relationship_entry;

//extern Writeback_entry writeback_table[];
//StringToParamType_entry STR_TO_MDMParamType[];
//pathdesc_entry INSTANCE_TYPE_2_IID_KEY [OBJ_CLASS_MAX][INSTANCE_TYPE_MAX];


#endif // __CMS_DM_TABLES_H__
