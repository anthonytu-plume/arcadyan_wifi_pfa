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

#ifndef __DM_ACCESS_H__
#define __DM_ACCESS_H__

#include "util.h"
#include "list.h"
#include "database.h"

typedef struct
{
	char  macStr[INSTANCE_TYPE_MAX][MAC_STR_LEN+1];
	void    *instance_ptr[INSTANCE_TYPE_MAX];
} Mac_Interface_Stack;


typedef struct
{
	unsigned int  filter_mask;
	Mac_Interface_Stack  curr_stack;
} Instance_Walk_Filter_data;


typedef struct
{
	unsigned int  filter_mask;
	Mac_Interface_Stack  curr_stack;
	DM_TYPE  dm_type;
} Instance_Walk_FullUpdate_data;


typedef struct instance_mapping_data
{
	struct instance_mapping_data *next;
	char  mac[MAC_LEN];
	INSTANCE_TYPE  type;
	Mac_Interface_Stack  curr_stack;
} Instance_Mapping_data;


typedef struct
{
	unsigned int  filter_mask;
	Mac_Interface_Stack  curr_stack;
	Instance_Mapping_data  *list;
} Instance_Walk_Mapping_data;


typedef enum
{
	HINT_NONE,
	HINT_OFFSET,
	HINT_OFFSET_BIT,
	HINT_CONSTANT_STR,
	HINT_STRING,
	HINT_NVRAM,
	HINT_SPECIAL
} HINT_TYPE;

#define RETRIEVE_BIT (4)

typedef enum
{
	RETRIEVE_UCHAR,
	RETRIEVE_USHORT,
	RETRIEVE_INT16,
	RETRIEVE_UINT16,
	RETRIEVE_INT32,
	RETRIEVE_UINT32,
	RETRIEVE_INT64,
	RETRIEVE_UINT64,
	RETRIEVE_STR,
	RETRIEVE_MACBYTE,
	RETRIEVE_MACSTR,
	RETRIEVE_BOOLEANSTR,
	RETRIEVE_BASE64STR,
	RETRIEVE_ARRAY,
	RETRIEVE_MAX = ((1<<(RETRIEVE_BIT))-1)
} RETRIEVE_TYPE;

static char* RETRIEVE_TYPE_STRING[RETRIEVE_MAX+1] __attribute__ ((unused)) =
{
	ENUM_TO_SPECFIC_STR(RETRIEVE_UCHAR,	"UCHAR"),
	ENUM_TO_SPECFIC_STR(RETRIEVE_USHORT,	"USHORT"),
	ENUM_TO_SPECFIC_STR(RETRIEVE_INT16,	"INT16"),
	ENUM_TO_SPECFIC_STR(RETRIEVE_UINT16,	"UINT16"),
	ENUM_TO_SPECFIC_STR(RETRIEVE_INT32,	"INT32"),
	ENUM_TO_SPECFIC_STR(RETRIEVE_UINT32,	"UINT32"),
	ENUM_TO_SPECFIC_STR(RETRIEVE_INT64,	"INT64"),
	ENUM_TO_SPECFIC_STR(RETRIEVE_UINT64,	"UINT64"),
	ENUM_TO_SPECFIC_STR(RETRIEVE_STR,	"STR"),
	ENUM_TO_SPECFIC_STR(RETRIEVE_MACBYTE,	"MACBYTE"),
	ENUM_TO_SPECFIC_STR(RETRIEVE_MACSTR,	"MACSTR"),
	ENUM_TO_SPECFIC_STR(RETRIEVE_BOOLEANSTR, "BOOLEANSTR"),
	ENUM_TO_SPECFIC_STR(RETRIEVE_BASE64STR,	"BASE64STR"),
	ENUM_TO_SPECFIC_STR(RETRIEVE_MAX,	"MAX")
};

typedef struct
{
	HINT_TYPE type;
	union {
		//For HINT_OFFSET_BIT
		struct {
			//For HINT_OFFSET
		struct {
			uintptr_t offset;
		};
			unsigned short sz;
			unsigned int mask;
			unsigned short shift;
		};
		//For HINT_STRING
		char*        str;
		//For HINT_NVRAM
		struct {
			char* name;
		         /* wlX.X index level :
			    0:non_idx_nvram  1:wlX_yyyy  2:wlX.X_yyyy
		         */
			unsigned short idx_lv;
		};
	};
} hint_data, *hint_data_p;

#define RETR_FLAG_MEMREL (0x01)  //Indicate the buf should be release by caller

typedef int (*Retrieve_Hook)(INSTANCE_TYPE instance_type, void* instance_ptr, hint_data *hint,
	RETRIEVE_TYPE data_type, void** out, unsigned int *out_flag);

typedef struct
{
	char *fullpath;
	RETRIEVE_TYPE  data_type;
	Retrieve_Hook  retrieve_func;
	hint_data  hint;
} Retrieve_param_fullpath_desc;

typedef struct
{
	char *fullpath;
	hint_data  hint;
} Retrieve_obj_fullpath_desc;

typedef struct
{
	struct list_head hook;
	char device_mac[MAC_STR_LEN+1];
	char    bss_mac[MAC_STR_LEN+1];
} BSS_Monitor_item;

#endif /* __DM_ACCESS_H__ */
