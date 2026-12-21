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

#ifndef __DATABASE_H__
#define __DATABASE_H__

#include "util.h"
#include "list.h"
#include "lock.h"

typedef enum
{
	DM_TYPE_I5,
	DM_TYPE_NFM,
	DM_TYPE_MAX
} DM_TYPE;

typedef enum
{
	INSTANCE_NETWORK,
	INSTANCE_DEVICE,
	INSTANCE_INTERFACE,
	INSTANCE_BSS,
	INSTANCE_STATION,
	INSTANCE_NEIGHBOR,
	INSTANCE_LEGACY_NEIGHBOR,
	INSTANCE_BRIDGE_ENTRY,
	INSTANCE_UNSPECIFIED,
	INSTANCE_TYPE_MAX
} INSTANCE_TYPE;


static char *INSTANCE_TYPE_STRING[INSTANCE_TYPE_MAX] __attribute__ ((unused)) =
{
	ENUM_TO_SPECFIC_STR(INSTANCE_NETWORK,	"Network"),
	ENUM_TO_SPECFIC_STR(INSTANCE_DEVICE,	"Device"),
	ENUM_TO_SPECFIC_STR(INSTANCE_INTERFACE,	"Interface"),
	ENUM_TO_SPECFIC_STR(INSTANCE_BSS,	"BSS"),
	ENUM_TO_SPECFIC_STR(INSTANCE_STATION,	"Station"),
	ENUM_TO_SPECFIC_STR(INSTANCE_NEIGHBOR,	"Neighbor"),
	ENUM_TO_SPECFIC_STR(INSTANCE_LEGACY_NEIGHBOR,	"LegacyNeighbor"),
	ENUM_TO_SPECFIC_STR(INSTANCE_BRIDGE_ENTRY,	"BridgeEntry")
};


#define INSTANCE_ALLTYPE_MASK ((1<<INSTANCE_DEVICE) \
				| (1<<INSTANCE_INTERFACE) \
				| (1<<INSTANCE_BSS) \
				| (1<<INSTANCE_STATION) \
				| (1<<INSTANCE_NEIGHBOR) \
				| (1<<INSTANCE_LEGACY_NEIGHBOR) \
				| (1<<INSTANCE_BRIDGE_ENTRY))

typedef int (*Instance_Walk_Hook)(INSTANCE_TYPE type, void *instance_data, void *priv_data);

typedef struct snap_buf
{
	struct list_head   hook;
	unsigned int   update_time;
	unsigned int   version;
	unsigned int   ref_cnt;
	Lock_Container   lock;
	void   *DM_buf;
} Snap_Buf;


int Database_Init(void);
int Database_Deinit(void);

extern int DB_Set_I1905DM_Buf(void* DM_buf);
extern int DB_Get_I1905DM_Buf(int snap_buf_id, void** DM_buf);
extern int DB_Put_I1905DM_Buf(int snap_buf_id);
extern int DB_Set_NFM_Buf(void* DM_buf);
extern int DB_Get_NFM_Buf(unsigned int snap_buf_ver, void** DM_buf);
extern int DB_Put_NFM_Buf(unsigned int snap_buf_ver);
extern int DB_Update_DM_Buf(unsigned int snap_buf_id, unsigned int buf_type);
extern int DB_Free_NFM_Buf(void *pBuf);

#endif /* __DATABASE_H__ */
