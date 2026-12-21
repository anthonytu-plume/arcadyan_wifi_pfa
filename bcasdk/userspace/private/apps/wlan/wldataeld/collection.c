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
#include "timer_list.h"
#include "local_wl_access.h"
#include "notify_queue.h"
#include "history.h"
#include "appevent_access.h"
#include "database.h"
#include "wbd_access.h"
#include "nvram_api.h"
#include "security_ipc.h" // for EAPD_WKSP_WBD_TCP_MASTERCLI_PORT
#include "i5_dm_access.h"
#include <json-c/json.h>

/* ============  Global Var  ============ */

// pthread identifer for the callback thread.
static pthread_t Collection_Thread_tid = (pthread_t)-1;
TimerList *Collection_timerlist = NULL;
static int terminalSignalReceived = 0;
static Notify_Route *local_rt = NULL;

TimerElm* period_timer = NULL;
TimerElm* pre_collect_timer = NULL;

unsigned int period_collect_interval = (120000); // 120 sec
#define PERIOD_COLLECT_INTERVAL (period_collect_interval)

TimerElm* wbd_log_timer = NULL;
#define WBD_LOG_COLLECT_INTERVAL (30000) // 30 sec

#define TRIGGER_UPDATE_DEFFER (5000) // 5 sec
#define TRIGGER_DEFFER_MAX (8) //Max deffer (TRIGGER_MAX_DEFFER) x (TRIGGER_UPDATE_DEFFER)
static int trigger_differ = 0;
TimerElm* trigger_update_timer = NULL;

static int Mesh_controler = 0;
unsigned int scan_behavior = (TRIG_SCAN_ON_LAUNCH);

static void *Collect_cmsMsgHandle = NULL;

/* NVRAM DATAELM COLLECT_MODE  */
#define DATAELM_COLLECT_ACT_MODE              "dataelm_collect_mode"
#define DATAELM_COLLECT_INTERVAL              "dataelm_collect_interval"
#define DATAELM_COLLECT_SCAN_MODE             "dataelm_scan_mode"

#define COLLECT_ACT_NONE             (0) // Disallow all collect
#define COLLECT_ACT_BOOT          (1<<0) // Allow once on boot only
#define COLLECT_ACT_PERIODCALLY   (1<<1) // periodcally scan
#define COLLECT_ACT_TRIGGER       (1<<2) // Trigger

#define DATAELM_COLLECT_ACT_DEF (COLLECT_ACT_PERIODCALLY|COLLECT_ACT_TRIGGER)
static int boot_once_done = 0;

// defined in wbd.h
/* Loopback IP address */
#define WBD_LOOPBACK_IP			"127.0.0.1"

static int Check_Collect_Action_Permission(unsigned int curr_act);

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#include "cms_helper.h"
#endif

/* ============  Function    ============ */
static int send_and_receive_data(char *req, char *ip, int port, void **pBuf)
{
	int ret = 0, rcv_ret = 0;
	int sockfd = INVALID_SOCKET;
	char *read_buf = NULL;

	sockfd = util_connect_to_server(ip, port);

	if (sockfd != INVALID_SOCKET) {
		/* Send the data */
		if (util_socket_send_data(sockfd, req, strlen(req)+1) <= 0) {
			ret = -1;
			ERROR("%s: Failed to send\n", req);
			goto exit;
		}

		/* Get the response from the server */
		rcv_ret = util_socket_recv_data(sockfd, &read_buf);
		if ((rcv_ret <= 0) || (read_buf == NULL)) {
			ret = -1;
			ERROR("%s: Failed to recieve\n", req);
			goto exit;
		}

		*pBuf = (void*)read_buf;
	} else {
	        NOTICE("%s invalid socket\n", __FUNCTION__);
			ret = -1;
	}
exit:
	util_close_socket(&sockfd);
	return ret;
}

// Caller has to free the buffer
static int get_wbd_master_dataelms_data(void **pBuf)
{
	int ret = -1;
	void* buf = NULL;
	json_object *obj_wde = NULL;

	// Flags:2 means JSON format
	char *req = "{\"Cmd\":\"dataelms\", \"SubCmd\":\"de_tr-181\", \"MAC\":\"\", "
				"\"BSSID\":\"\", \"Band\":0, \"Flags\":2}";

	ret = send_and_receive_data(req, WBD_LOOPBACK_IP, EAPD_WKSP_WBD_TCP_MASTERCLI_PORT, &buf);
	if (ret == 0)
	{
		// print original data
		//ERROR("[%s]\n", (char*)buf);

		/* Parse the JSON formatted buf */
		obj_wde = json_tokener_parse(buf);
		if (obj_wde)
		{
			*pBuf = (void*)obj_wde;

#if 0
			// for debugging
			json_object_to_file_ext("/tmp/wbd_de.out", obj_wde,
					JSON_C_TO_STRING_NOSLASHESCAPE);
#endif
		}
		else
		{
			ERROR("json_tokener_parse() returns NULL!");
			ret = -1;
		}
	}

	if (buf)
		free(buf);
	return ret;
}

int Collect_NFM_Multi(void)
{
	int ret = 0;
	void* DM_buf = NULL;

	ret = get_wbd_master_dataelms_data(&DM_buf);

	if (ret == 0)
	{
		int snap_id = -1;
		snap_id = DB_Set_NFM_Buf(DM_buf);

		if (snap_id == -1)
		{
			DB_Free_NFM_Buf(DM_buf);
			return ret;
		}

		/* Generate Notify Queue Event */
		if (snap_id != -1)
		{
			Notify_Event ev;

			ev.type = NOTIFY_FULL_UPDATE;
			ev.snap_buf_id = snap_id;
			ev.buf_type = DM_TYPE_NFM;

			Send_Notify_Event(NULL, &ev, NOTIFY_HANDLE_ENCAP);
		}
	}

	return ret;
}

//#define COLLECT_LOCAL_WIFI_FROM_FILE 1
int Collect_NFM_Single(void)
{
	int ret = 0;
	void* DM_buf = NULL;

#if COLLECT_LOCAL_WIFI_FROM_FILE
	NFM_get_local_wifi_from_file(&DM_buf);
	if (!DM_buf)
	{
		ERROR("Failed to parse json file!");
		return -1;
	}
	ret = 1;
#else
	ret = Collect_Local_Wifi(&DM_buf);
#endif

	if (ret == 0)
	{
		ERROR("Failed to collect Local Wifi DM!");
	}
	else
	{
		int snap_id = -1;
		snap_id = DB_Set_NFM_Buf(DM_buf);

		if (snap_id == -1)
		{
			DB_Free_NFM_Buf(DM_buf);
			return ret;
		}

		/* Generate Notify Queue Event */
		if (snap_id != -1)
		{
			Notify_Event ev;

			ev.type = NOTIFY_FULL_UPDATE;
			ev.snap_buf_id = snap_id;
			ev.buf_type = DM_TYPE_NFM;

			Send_Notify_Event(NULL, &ev, NOTIFY_HANDLE_ENCAP);
		}
	}

	return ret;
}

//Collect NFM(Network Formation Model) DM which is a set of data with JSON format
//to represent Single/Multi AP network, basically it will comply with WFA DE JSON Schema.
int Collect_NFM(void)
{
	int ret = 0;

	if (Mesh_controler)
	{
		ret = Collect_NFM_Multi();
	}
	else
	{
		ret = Collect_NFM_Single();
	}

	return ret;
}


void Pre_Collect_timer_cb(void *data)
{
	if (!Mesh_controler)
	{
		if (scan_behavior & (TRIG_SCAN_PERIODCALLY | TRIG_SCAN_ON_LAUNCH))
		{
			if (Check_Collect_Action_Permission(COLLECT_ACT_PERIODCALLY))
			{
				Local_Wifi_Scan_trigger();
				scan_behavior &= ~(TRIG_SCAN_ON_LAUNCH); //Clean on launch bit
			}
		}
	}
}


void Period_Collect_Timer_cb(void *data)
{
	Mesh_controler = (wbd_is_multiap_controler() == RET_OK);

	if (RET_OK == Check_Collect_Action_Permission(COLLECT_ACT_PERIODCALLY))
	{
		if (Mesh_controler)
		{
			//Multi AP mode
			//Send "i5ctl -m sendAPMetricQuery" by per Radio/BSS.
			i5Ctl_APMetricQuery_Send();

			wbd_log_collect();

			NOTICE("Collect_NFM_Multi");
			Collect_NFM();
		} else
		{
			//Single AP mode
			Collect_NFM();
		}
	}

	boot_once_done = 1;

	if (RET_OK != add_timer(Collection_timerlist, period_timer, PERIOD_COLLECT_INTERVAL))
	{
		free(period_timer);
		period_timer = NULL;
	}

	/* Set trigger scan timer before perform period collect [3/4 period]. */
	if (RET_OK != add_timer(Collection_timerlist, pre_collect_timer,
			(PERIOD_COLLECT_INTERVAL - (PERIOD_COLLECT_INTERVAL >> 2))))
	{
		free(pre_collect_timer);
		pre_collect_timer = NULL;
	}
}

void Wbd_Log_Timer_cb(void *data)
{
	if (Mesh_controler)
	{
		//Multi AP mode
		wbd_log_collect();
	}

	if (RET_OK != add_timer(Collection_timerlist, wbd_log_timer, WBD_LOG_COLLECT_INTERVAL))
	{
		free(wbd_log_timer);
		wbd_log_timer = NULL;
	}
}


int Get_last_mesh_mode()
{
	return Mesh_controler;
}


void Trigger_Collect_Timer_cb(void *data)
{
	trigger_differ = 0; //allow new differ

	if (RET_OK == Check_Collect_Action_Permission(COLLECT_ACT_TRIGGER))
	{
		if (Mesh_controler)
		{
			//Multi AP mode
			//Send "i5ctl -m sendAPMetricQuery" by per Radio/BSS.
			i5Ctl_APMetricQuery_Send();

			wbd_log_collect();

			NOTICE("Collect_NFM_Multi");
			Collect_NFM();
		} else
		{
			//Single AP mode
			Collect_NFM();
		}
	}
}


int Check_Collect_Action_Permission(unsigned int curr_act)
{
	int act_mode = 0;
	int ret = RET_FAIL;
	char *mode = NULL;

	mode = nvram_unf_get(DATAELM_COLLECT_ACT_MODE);

	if (mode)
	{
		act_mode = atoi(mode);
		free(mode);
	} else
	{
		char defmode[32] = "";
		act_mode = DATAELM_COLLECT_ACT_DEF;
		snprintf(defmode, sizeof(defmode), "%d", act_mode);
		nvram_set(DATAELM_COLLECT_ACT_MODE, defmode);

		NOTICE("No nvram, set : %s:0x%X ", DATAELM_COLLECT_ACT_MODE, act_mode);
	}

	NOTICE("nvram = %s:0x%X ", DATAELM_COLLECT_ACT_MODE, act_mode);

	if (act_mode & COLLECT_ACT_BOOT)
	{
		if (boot_once_done)
		{ //Not first time, Clear boot once bit.
			NOTICE("Clear bit : %s:0x%X ", DATAELM_COLLECT_ACT_MODE, act_mode);
			act_mode &= ~(COLLECT_ACT_BOOT|COLLECT_ACT_PERIODCALLY|COLLECT_ACT_TRIGGER);
		}
	}

	if (((act_mode) & curr_act) != curr_act)
	{//disallow action
		ret = RET_FAIL;
	} else
	{//allow action
		ret = RET_OK;
	}

	NOTICE("curr:0x%x AND 0x%x = 0x%x, ret=%d", curr_act, act_mode,
			((act_mode) & curr_act), ret);
	return ret;
}


void Postpone_Trigger_update()
{
	if (trigger_update_timer && trigger_differ < TRIGGER_DEFFER_MAX)
	{
		trigger_differ++;
		del_timer(Collection_timerlist, trigger_update_timer);
		if (RET_OK != add_timer(Collection_timerlist, trigger_update_timer,
				TRIGGER_UPDATE_DEFFER))
		{
		}
	}
}

void Collect_handle_callback(void* handle_p, void *data)
{
	Notify_Event ev;
	int ret = RET_FAIL;
	Notify_Handle* handle = handle_p;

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
			default:
				break;
		}
	} else {
		/* read event fail, fd closed  ? */
	}

	return;
}

/*
 *   Sync nvram related setting to global var when collect_thread init
 */

void Collection_Thread_Nvram_Setting_Sync(void)
{
	int sec = 0;
	char *intv_sec = NULL;
	char *mode = NULL;
	int act_mode = 0;

	intv_sec = nvram_unf_get(DATAELM_COLLECT_INTERVAL);
	if (intv_sec)
	{
		sec = atoi(intv_sec);
		if (sec > 0)
			period_collect_interval = sec * 1000;
		free(intv_sec);
		intv_sec = NULL;
	}

	NOTICE("nvram sync : %s:%d sec ", "period_collect_interval",
		(period_collect_interval/1000));

	mode = nvram_unf_get(DATAELM_COLLECT_SCAN_MODE);
	if (mode)
	{
		act_mode = atoi(mode);
		free(mode);
	} else
	{
		char defmode[32] = "";
		act_mode = TRIG_SCAN_ON_LAUNCH;
		snprintf(defmode, sizeof(defmode), "%d", act_mode);
		nvram_set(DATAELM_COLLECT_SCAN_MODE, defmode);

		NOTICE("No nvram, set : %s:0x%X ", DATAELM_COLLECT_SCAN_MODE, act_mode);
	}
	scan_behavior = act_mode;
	NOTICE("nvram sync : %s:%d\n", "scan_behavior", act_mode);

	return;
}


/*
 *   Periodcally 1905DM Polling
 *   Polling AP_METRIC per BSS
 *   Polling WBD LOG
 *   Handle APP_EVENT
 */

void *Collection_thread(void *context __attribute__ ((unused)))
{
	int i = 0;
	int max_fd = -1;
	int app_fd = -1;
	fd_set readFds;
	SINT32 rc;
	void *Listen_handle = NULL;

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
	init_local_cmsMsgHandle(0, &Collect_cmsMsgHandle);
#endif

	Create_Notify_Route(&(local_rt));
	local_rt->local_type = NOTIFY_HANDLE_COLLECT;

	/* Register FD handler */
	Register_Notify_handle(local_rt, NOTIFY_HANDLE_UNKNOWN, Unknown_handle_callback, local_rt);
	Register_Notify_handle(local_rt, NOTIFY_HANDLE_CLI, Empty_handle_callback, local_rt);
	Register_Notify_handle(local_rt, NOTIFY_HANDLE_ENCAP, Collect_handle_callback, local_rt);

	Listen_handle = Register_Notify_handle(local_rt, NOTIFY_HANDLE_LISTEN,
			Listen_handle_callback, local_rt);
	Create_Listen_FD(Listen_handle);

	Collection_Thread_Nvram_Setting_Sync();

	// Setup period collect timer
	period_timer = new_timer(Collection_timerlist, "Period Collect", Period_Collect_Timer_cb,
			NULL, 100);
	//wbd_log_timer = new_timer(Collection_timerlist, "WBD LOG Collect", Wbd_Log_Timer_cb,
	//		NULL, 1);

	pre_collect_timer = new_timer(Collection_timerlist, "Pre Collect", Pre_Collect_timer_cb,
			NULL, 1);

	trigger_update_timer = new_timer(Collection_timerlist, "Trigger Update",
			Trigger_Collect_Timer_cb, NULL, 0);

	if (history_init() == NULL)
	{
		ERROR("## failed to init. history list! ##");
	}

	Local_Wifi_Socket_init();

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
		if (GET_TIMER_FD(Collection_timerlist) != -1)
		{
			FD_SET(GET_TIMER_FD(Collection_timerlist), &readFds);
			//ERROR("#### timer_fd:%d", GET_TIMER_FD(Collection_timerlist));
			max_fd = MAX(max_fd, GET_TIMER_FD(Collection_timerlist));
		}

		//include appevent fd
		if (Get_Appevent_fd(&app_fd) == RET_OK)
		{
			FD_SET(app_fd, &readFds);
			max_fd = MAX(max_fd, app_fd);
		}

#if 1 //Local Wifi
		if (!Mesh_controler)
		{
			int local_max = -1;
			local_max = Local_Wifi_Socket_Set(&readFds);
			max_fd = MAX(max_fd, local_max);
			//DEBUG("%s: Local Wifi max_fd:%d", __FUNCTION__, max_fd);
		}
#endif

		rc = select(max_fd+1, &readFds, NULL, NULL, NULL);

		if (rc > 0)
		{
			/* Dispatch to FD handler */

			for (i = max_fd+1; i >= 0 && rc > 0; i--)
			{
				if (!FD_ISSET(i, &readFds))
				{
					continue;
				}

				/* Dispatch to Timer handler */
				if (i == GET_TIMER_FD(Collection_timerlist))
				{ //Handle Timer event

					DEBUG("#### i:%d", i);

					Handle_TimerList(Collection_timerlist);
					FD_CLR(GET_TIMER_FD(Collection_timerlist), &readFds);
					rc--;
				} else if (i == app_fd)
				{
					DEBUG("APPEVENT FD:%d !!! ", app_fd);
					AppEvent_handle();
					FD_CLR(app_fd, &readFds);
					rc--;
				}
			}

#if 1 //Local Wifi
			if (rc > 0)
			{
				int local_rc = 0;
				local_rc = Local_Wifi_Socket_handler(&readFds);
				rc -= local_rc;
			}
#endif
			/* Dispatch to Notify Queue handler */
			if (rc > 0 && local_rt)
			{
				Notify_FD_check(local_rt, &readFds);
			}
		} else if (rc == 0)
		{ /* Timeout ? */

		} else // (rc < 0) something wrong ...
		{

		}

		//DEBUG("Main loop");
	}

	Local_Wifi_Socket_Deinit();
	history_deinit();

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
	uninit_local_cmsMsgHandle(&Collect_cmsMsgHandle);
#endif

	DEBUG("exit");

	return NULL;
}


int Collection_Thread_Init(void)
{
	int ret = RET_OK;

	init_timer_list(&(Collection_timerlist));
	DEBUG(" Collection_timerlist:%p", Collection_timerlist);

	ret = pthread_create(&Collection_Thread_tid, NULL, Collection_thread, NULL);
	return ret;
}

static void deinit_timer_cb(void *data)
{
	DEBUG("COLLECT data:%p", data);
	terminalSignalReceived = 1;

	if (data)
		free(data);
}

int Collection_Thread_Deinit(void)
{
	int ret = RET_OK;

	if (Collection_Thread_tid != (pthread_t)-1)
	{
		TimerElm* deinit_timer = NULL;

		//Trigger Select by timer
		deinit_timer = new_timer(Collection_timerlist, "deinit", deinit_timer_cb, NULL, 0);
		deinit_timer->data = deinit_timer;
		add_timer(Collection_timerlist, deinit_timer, 0);

		pthread_join(Collection_Thread_tid, NULL);

		DEBUG("");
	}

	return ret;
}

static void Debug_action(void *data)
{
	Send_Notify_Simple_Event(NULL, NOTIFY_DEBUG_ACTION, NOTIFY_HANDLE_ENCAP);

	if (data)
		free(data);
}


int Collection_Thread_Debug_action(void)
{
	int ret = RET_OK;

	if (Collection_Thread_tid != (pthread_t)-1)
	{
		TimerElm* dbg_timer = NULL;

		//Trigger Select by timer
		dbg_timer = new_timer(Collection_timerlist, "debug", Debug_action, NULL, 0);
		dbg_timer->data = dbg_timer;
		add_timer(Collection_timerlist, dbg_timer, 0);
	}

	return ret;
}
