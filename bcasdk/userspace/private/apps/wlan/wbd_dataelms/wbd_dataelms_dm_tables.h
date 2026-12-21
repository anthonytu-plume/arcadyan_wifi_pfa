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

#ifndef __WBD_DATAELMS_DM_TABLES_H__
#define __WBD_DATAELMS_DM_TABLES_H__


#include "wbd_dataelms_list.h"
#include "wbd_dataelms_utils.h"
#include "wbd_dataelms_common.h"

#define DATA_TYPE_BIT (4)
#define FLAG_OBJ_SINGLE 0x0
#define FLAG_OBJ_ARRAY	0x1

#define SOURCE_WFA      0x1
#define SOURCE_TR181    0x2

typedef enum
{
	JSON_TYPE_STRING,
	JSON_TYPE_INTEGER,
	JSON_TYPE_OBJECT,
	JSON_TYPE_BOOLEAN,
	JSON_TYPE_STR_ARRAY,
	JSON_TYPE_INT_ARRAY,
	JSON_TYPE_MAX = ((1<<(DATA_TYPE_BIT))-1)
} JSON_DATA_TYPE;

static char* JSON_DATA_TYPE_STR[JSON_TYPE_MAX+1] __attribute__ ((unused)) =
{
	ENUM_TO_SPECFIC_STR(JSON_TYPE_STRING,       "STRING"),
	ENUM_TO_SPECFIC_STR(JSON_TYPE_INTEGER,      "INTEGER"),
	ENUM_TO_SPECFIC_STR(JSON_TYPE_OBJECT,       "OBJECT"),
	ENUM_TO_SPECFIC_STR(JSON_TYPE_BOOLEAN,      "BOOLEAN"),
	ENUM_TO_SPECFIC_STR(JSON_TYPE_STR_ARRAY,    "STR_ARRAY"),
	ENUM_TO_SPECFIC_STR(JSON_TYPE_INT_ARRAY,    "INT_ARRAY"),
	ENUM_TO_SPECFIC_STR(JSON_TYPE_MAX,          "MAX")
};

typedef enum
{
	WDE_TYPE_STRING,
	WDE_TYPE_INTEGER,
	WDE_TYPE_UNSIGNED_INTEGER,
	WDE_TYPE_BOOLEAN,
	WDE_TYPE_BASE64,
	WDE_TYPE_MAC_ADDR,
	WDE_TYPE_DATE_TIME,
	WDE_TYPE_ARRAY,
	WDE_TYPE_LIST, // List of enums
	WDE_TYPE_MAX = ((1<<(DATA_TYPE_BIT))-1)
} WDE_DATA_TYPE;

static char *WDE_DATA_TYPE_STR[JSON_TYPE_MAX+1] __attribute__ ((unused)) =
{
	ENUM_TO_SPECFIC_STR(WDE_TYPE_STRING,            "STRING"),
	ENUM_TO_SPECFIC_STR(WDE_TYPE_INTEGER,           "INTEGER"),
	ENUM_TO_SPECFIC_STR(WDE_TYPE_UNSIGNED_INTEGER,  "UNSIGNED_INTEGER"),
	ENUM_TO_SPECFIC_STR(WDE_TYPE_BOOLEAN,           "BOOLEAN"),
	ENUM_TO_SPECFIC_STR(WDE_TYPE_BASE64,            "BASE64"),
	ENUM_TO_SPECFIC_STR(WDE_TYPE_MAC_ADDR,          "MAC_ADDR"),
	ENUM_TO_SPECFIC_STR(WDE_TYPE_DATE_TIME,         "DATE"),
	ENUM_TO_SPECFIC_STR(WDE_TYPE_ARRAY,             "ARRAY"),
	ENUM_TO_SPECFIC_STR(WDE_TYPE_LIST,              "LIST"),
	ENUM_TO_SPECFIC_STR(WDE_TYPE_MAX,               "MAX")
};

/* struct to represent a WDE Parameter node */
typedef struct
{
	WDE_DATA_TYPE  type; // type of the parameter node
	char *name; // name of the parameter node
} param_desc;

/* struct to represent a WDE Object node */
typedef struct
{
	int  flag; // indicate single obejct(0) or array object(1)
	WDE_ObjectID parent_oid; // ID of the parent node of the object node
	WDE_ObjectID oid; // ID of the object node
	char *name; // name of the object node
	/* "source": to distinguish if the object is originally defined by WFA DE (most of them) or
	 *  is added by TR-181 DE additionally. See SOURCE_XXX
	 */
	int source;
	// the parameter name in the parent node to indicate where to update the number of instances
	char *numOfEntries_name;
} obj_desc;

typedef struct writeback_entry Writeback_entry;

struct writeback_entry
{
	WDE_ObjectID oid; // ID of the WDE object where this WDE parameter belongs
	param_desc  wde_param; // WDE parameter
	JSON_DATA_TYPE out_json_type; //data type specified in DE JSON Schema

	/* "source": to distinguish if the param is originally defined by WFA DE (most of them) or
	 *  is added by TR-181 DE additionally. See SOURCE_XXX
	 */
	int source;
	retrieve_param_desc *i5dm_param;
};

typedef struct
{
	INSTANCE_TYPE inst_type;
	WDE_ObjectID oid;
	inst_traverse_func get_i5inst_special;
} i5Inst_wdeObj_entry;

typedef struct
{
	struct list_head hook;
	obj_desc  *obj;
	inst_traverse_func get_i5inst_special;
} wdeObj_update_entry;

typedef struct
{
	char macStr[INSTANCE_TYPE_MAX][MAC_STR_LEN+1];
	void *i5dm_inst_ptr[INSTANCE_TYPE_MAX];
	void *wde_json_ptr[WDE_OID_MAX]; // json object
} traversal_stack;

typedef struct
{
	traversal_stack  curr_stack;
	obj_desc *curr_wde_obj;
	int output_standard;
	void *output_data; // WDE JSON
} instance_walk_data;

#endif // __WBD_DATAELMS_DM_TABLES_H__
