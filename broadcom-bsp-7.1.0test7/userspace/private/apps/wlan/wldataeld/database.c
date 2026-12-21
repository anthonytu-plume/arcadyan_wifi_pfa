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

#include <string.h>
#include <stdlib.h>
#include <pthread.h>
#include <json-c/json.h>

#include "notify_queue.h"
#include "database.h"

#include "demap.h"

/* ============  Global Var  ============ */

#define DM_SNAPSHOT_MAX (8)


static int last_snap_id = 0;

static void* g_NFM_buf = NULL;
Lock_Container g_DB_buf_lock;

//static Snap_Buf *snapshot_pool[DM_SNAPSHOT_MAX] = {NULL};

extern void *gNotify_Listen_handle;

/* ============  Function    ============ */


int DB_Set_NFM_Buf(void* DM_buf)
{
	int id = -1;

	ACQ_LOCK(&(g_DB_buf_lock));

	if (g_NFM_buf)
		DB_Free_NFM_Buf(g_NFM_buf);

	g_NFM_buf = DM_buf;

	// assign snap buf ver;
	id = ++last_snap_id;

	REL_LOCK(&(g_DB_buf_lock));

	return id;
}

int DB_Get_NFM_Buf(unsigned int snap_buf_ver, void** DM_buf)
{
	int ret = RET_FAIL;

	if (DM_buf)
	{
		if (g_NFM_buf)
			ACQ_LOCK(&(g_DB_buf_lock));

		*DM_buf = g_NFM_buf;
	}

	return ret;
}

int DB_Put_NFM_Buf(unsigned int snap_buf_ver)
{
	int ret = RET_FAIL;

	//Release lock or reduce reference count or release buf.
	REL_LOCK(&(g_DB_buf_lock));

	return ret;
}

int DB_Free_NFM_Buf(void *pBuf)
{
	int ret = RET_FAIL;

	if (pBuf)
	{
		json_object_put((json_object*)pBuf);
	}
	return ret;
}

int DB_Update_DM_Buf(unsigned int snap_buf_id, unsigned int buf_type)
{
	int ret = RET_FAIL;
	void* DM_buf = NULL;

	switch (buf_type)
	{
		case DM_TYPE_NFM:
			DB_Get_NFM_Buf(snap_buf_id, &DM_buf);
			if (DM_buf)
			{
				demap_nfm_to_mdm(DM_buf);
			} else
			{
				ERROR("DM_buf:%p", DM_buf);
			}
			if (DM_buf)
				DB_Put_NFM_Buf(snap_buf_id);
			break;

		default:
			ERROR("UNKNOWN buf type:%d", buf_type);
			break;
	}

	return ret;
}

int DB_Update(void)
{
	int ret = RET_FAIL;

	//void* DM_buf = NULL;

	return ret;
}


int Database_Init(void)
{
	int ret = RET_FAIL;

	/*
	 * Initial Notify Queue
	 */
	ret = Init_Notify_Queue();

	return ret;
}

int Database_Deinit(void)
{
	int ret = RET_FAIL;

	DEBUG("");
	INIT_LOCK(&(g_DB_buf_lock));

	return ret;
}
