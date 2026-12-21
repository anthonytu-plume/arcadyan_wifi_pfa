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

#include "util.h"

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#include "cms.h"
#include "cms_eid.h"
#include "cms_core.h"
#include "cms_helper.h"
#include "cms_history.h"
#endif

#include "history.h"
#include "notify_queue.h"
#include "database.h"

/* ============  Global Var  ============ */
// pthread identifer for the callback thread.
static pthread_t Encap_Thread_tid = (pthread_t)-1;
void *Encap_msgHandle = NULL;
TimerList *Encap_timerlist = NULL;
static int terminalSignalReceived = 0;
static Notify_Route *local_rt = NULL;


/* ============  Function    ============ */
#ifdef DE_VER_2_15
static void update_SteerHistory()
{
	HistoryList *historyList = history_get_list();
	struct list_head *pos = NULL;
	HistoryNode *pos_node = NULL;

	if (historyList == NULL || history_lock(historyList) != RET_OK)
		return;

	cms_clean_object(MDMOID_APSTA_STEER_HISTORY);

	_LIST_FOR_EACH((&(historyList->_list_head)), (&(historyList->_list_tail)), pos)
	{
		pos_node = bcontainer_of(pos, HistoryNode, list_hook[0]);
		if (pos_node->type == LOG_TYPE_STEER)
		{
			CmsDM_Add_SteeringHistory(pos_node->timestamp,
				pos_node->steer_info.sta_mac,
				pos_node->steer_info.src_bss_mac,
				pos_node->steer_info.dst_bss_mac,
				pos_node->steer_info.duration);
		}
	}

	history_unlock(historyList);
}

static void update_EventData()
{
	HistoryList *historyList = history_get_list();
	struct list_head *updatedHead = NULL;
	struct list_head *pos = NULL;
	HistoryNode *pos_node = NULL;

	if (historyList == NULL || history_lock(historyList) != RET_OK)
		return;

	updatedHead = historyList->updated ? historyList->updated : (&(historyList->_list_head));

	_LIST_FOR_EACH((updatedHead), (&(historyList->_list_tail)), pos)
	{
		pos_node = bcontainer_of(pos, HistoryNode, list_hook[0]);
		if (pos_node->type == LOG_TYPE_ASSO)
		{
			CmsDM_Add_AssocEventData(pos_node);
		}
		else if (pos_node->type == LOG_TYPE_DISASSO)
		{
			CmsDM_Add_DisassocEventData(pos_node);
		}
	}

	history_unlock(historyList);
}
#endif /* DE_VER_2_15 */

void Encap_handle_callback(void* handle_p, void *data)
{
	Notify_Event ev;
	int ret = RET_FAIL;
	Notify_Handle* handle = handle_p;
	HistoryList *historyList = history_get_list();

	if (!handle)
	{
		ERROR("Invalid handle pointer");
		return;
	}

	if ((ret = Recv_Notify_Event(handle, &ev)) == RET_OK)
	{
		if ((ev.type >= NOTIFY_MAX) || (ev.type < 0))
		{
			ERROR("Invalid notify event type: %d", ev.type);
			return;
		}
		NOTICE("Get Notify ev : %s", NOTIFY_TYPE_STRING[(ev.type)]);
		switch (ev.type)
		{
		case NOTIFY_FULL_UPDATE:
			if (cms_allow_mdm_update())
			{
				DEBUG("SNAP VER:%d", ev.snap_buf_id);
				DEBUG("DB TYPE:%d", ev.buf_type);
				DB_Update_DM_Buf(ev.snap_buf_id, ev.buf_type);
#ifdef DE_VER_2_15
				if (history_lock(historyList) == RET_OK)
				{
					/*
					 * Last Update is NULL, imply history may be shark
					 * due to too much history.
					 * Clear all EventData CMS Obj to avoid occupy too much
					 * MDM share memory
					 */
					if (!historyList->updated)
					{
						CmsDM_Clean_History_Objects();
					}

					update_SteerHistory();
					update_EventData();
					history_mark_updated(historyList);
					history_unlock(historyList);
				}
#endif /* DE_VER_2_15 */
			}
			else
			{
				NOTICE("Not Allow MDM Update, defer CMS Update to Next Round!!");
			}
			break;

		case NOTIFY_DEBUG_ACTION:
		{
#if 0
			if (1)
			{
				extern int Collect_Local_Wifi(void);
				ERROR("Get Notify ev : %s", NOTIFY_TYPE_STRING[(ev.type)]);
				Collect_Local_Wifi();
			}
#endif
		}
		break;

		default:
			break;
		}
	} else {
		/* read event fail, fd closed  ? */
	}

	return;
}

void *Encap_thread(void *context __attribute__ ((unused)))
{
	int ret = 0;
	int i = 0;
	int max_fd = -1;
	fd_set readFds;
	SINT32 rc;

	/* CMS initial */
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
	if ((ret = cms_init(EID_WLDATAELD, &Encap_msgHandle)) != 0)
	{
		return NULL;
	}

	cmslog_init();
#endif

	Create_Notify_Route(&(local_rt));
	local_rt->local_type = NOTIFY_HANDLE_ENCAP;

	/* Register FD handler */
	Register_Notify_handle(local_rt, NOTIFY_HANDLE_UNKNOWN, Unknown_handle_callback, local_rt);
	Register_Notify_handle(local_rt, NOTIFY_HANDLE_COLLECT, Encap_handle_callback, local_rt);
	Register_Notify_handle(local_rt, NOTIFY_HANDLE_ENCAP, Empty_handle_callback, local_rt);

	//Try to get Notify sock
	if (Create_Client_FD(local_rt->handle_map[NOTIFY_HANDLE_UNKNOWN]) != RET_OK)
	{
		return NULL;
	}

	while (!terminalSignalReceived)
	{
		max_fd = -1;
		FD_ZERO(&readFds);

		if (local_rt)
		{
			int max_notify_fd = -1;
			max_notify_fd = Notify_FDSET(local_rt, (&readFds));
			max_fd = MAX(max_fd, max_notify_fd);
		}

		//include timer FD
		if (GET_TIMER_FD(Encap_timerlist) != -1)
		{
			FD_SET(GET_TIMER_FD(Encap_timerlist), &readFds);
			DEBUG("#### timer_fd:%d", GET_TIMER_FD(Encap_timerlist));
			max_fd = MAX(max_fd, GET_TIMER_FD(Encap_timerlist));
		}

		rc = select(max_fd+1, &readFds, NULL, NULL, NULL);

		if (rc > 0)
		{
			for (i = max_fd+1; i >= 0 && rc > 0; i--)
			{
				if (!FD_ISSET(i, &readFds))
				{
					continue;
				}

				if (i == GET_TIMER_FD(Encap_timerlist))
				{ //Handle Timer event

					DEBUG("#### i:%d", i);

					Handle_TimerList(Encap_timerlist);
					FD_CLR(GET_TIMER_FD(Encap_timerlist), &readFds);
					rc--;
				}
			}

			/* Dispatch to Notify Queue handler */
			if (rc > 0 && local_rt)
			{
				Notify_FD_check(local_rt, &readFds);
			}
		}

		DEBUG("Main loop :rc=%d", rc);
	}

#if (defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD))
	cmslog_cleanup();
	cms_cleanup(&Encap_msgHandle);
#endif
	DEBUG("Exit");
	return NULL;
}


int Encap_Thread_Init(void)
{
	int ret = 0;

	init_timer_list(&(Encap_timerlist));
	ret = pthread_create(&Encap_Thread_tid, NULL, Encap_thread, NULL);
	return ret;
}


static void deinit_timer_cb(void *data)
{
	DEBUG("ENCAP data:%p", data);

	terminalSignalReceived = 1;

	if (data)
		free(data);

}


int Encap_Thread_Deinit(void)
{
	int ret = RET_OK;

	if (Encap_Thread_tid != (pthread_t)-1)
	{
		TimerElm* deinit_timer = NULL;

		//Trigger Select by timer
		deinit_timer = new_timer(Encap_timerlist, "deinit", deinit_timer_cb, NULL, 0);
		deinit_timer->data = deinit_timer;
		add_timer(Encap_timerlist, deinit_timer, 0);

		pthread_join(Encap_Thread_tid, NULL);

		DEBUG("");
	}
	return ret;
}
