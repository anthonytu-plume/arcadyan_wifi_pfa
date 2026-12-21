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

#ifndef __HISTORY_H__
#define __HISTORY_H__

#include <time.h>
#include "list.h"
#include "lock.h"
#include "sysutil_net.h"

#define HISTORY_LOG_COUNT_MAX 512

typedef enum
{
	LOG_TYPE_ASSO,
	LOG_TYPE_DISASSO,
	LOG_TYPE_STEER,
	LOG_TYPE_MAX
} LOG_TYPE;

static char* LOG_TYPE_STRING[LOG_TYPE_MAX+1] __attribute__ ((unused)) =
{
	ENUM_TO_SPECFIC_STR(LOG_TYPE_ASSO,	"ASSO"),
	ENUM_TO_SPECFIC_STR(LOG_TYPE_DISASSO,	"DISASSO"),
	ENUM_TO_SPECFIC_STR(LOG_TYPE_STEER,	"STEER"),
	ENUM_TO_SPECFIC_STR(LOG_TYPE_MAX,	"MAX")
};

typedef struct
{
	LOG_TYPE      type;
	time_t        timestamp;
	struct list_head list_hook[LOG_TYPE_MAX+1];
	union {

		//ASSO/DIASSO
		struct
		{
			char sta_mac[MAC_STR_LEN+1];
			char bss_mac[MAC_STR_LEN+1];
			char htCaps[16+1];
			char vhtCaps[16+1];
			char heCaps [16+1];
			unsigned long long bytesSent;
			unsigned long long bytesReceived;
			unsigned long long packetsSent;
			unsigned long long packetsReceived;
			unsigned long long errorsSent;
			unsigned long long errorsReceived;

		} sta_info;

		//STEER
		struct
		{
			unsigned int  duration; //Steer duration, Fail steer will be 0
			char sta_mac[MAC_STR_LEN+1];
			char src_bss_mac[MAC_STR_LEN+1];
			char dst_bss_mac[MAC_STR_LEN+1]; // Fail steer will be empty
		} steer_info;
	};
} HistoryNode;

typedef enum
{
	ROAM_EVENT_ASSO,
	ROAM_EVENT_STEER,
	ROAM_EVENT_MAX
} ROAM_EVENT_TYPE;

static char* ROAM_EVENT_TYPE_STRING[ROAM_EVENT_MAX+1] __attribute__ ((unused)) =
{
	ENUM_TO_SPECFIC_STR(ROAM_EVENT_ASSO,	"ASSO"),
	ENUM_TO_SPECFIC_STR(ROAM_EVENT_STEER,	"STEER"),
	ENUM_TO_SPECFIC_STR(ROAM_EVENT_MAX,	"MAX")
};

typedef struct roam_log_event
{
	ROAM_EVENT_TYPE type;
	time_t timestamp;
	union {
		//ASSO/DIASSO
		struct
		{
			int  assoc; // 1: Associate, 0: Disassociate
			char sta_mac[MAC_STR_LEN+1];
			char bss_mac[MAC_STR_LEN+1];
			char htCaps[16+1];
			char vhtCaps[16+1];
			char heCaps [16+1];
			unsigned long long bytesSent;
			unsigned long long bytesReceived;
			unsigned long long packetsSent;
			unsigned long long packetsReceived;
			unsigned long long errorsSent;
			unsigned long long errorsReceived;
		} sta_info;

		//STEER
		struct
		{
			int result;   //Steer OK or Fail
			int duration; //Steer duration, Fail steer will be 0
			int trigger;  //Reserve for Trigger(weak channel / unilization / unknown)
			char sta_mac[MAC_STR_LEN+1];
			char src_bss_mac[MAC_STR_LEN+1];
			char dst_bss_mac[MAC_STR_LEN+1]; //Fail steer will be meaningless.
		} steer_info;
	};

} ROAM_LOG_EVENT;

typedef struct
{
	uint64_t entry_count;
	struct list_head _list_head;
	struct list_head _list_tail;
	struct list_head *updated;
	Lock_Container lock;
} HistoryList;

void history_node_show(const HistoryNode *node);
void history_dump_list(HistoryList *list);
void history_dump_list_by_type(HistoryList *list, LOG_TYPE log_type);
void history_rev_dump_list_by_type(HistoryList *list, LOG_TYPE log_type);
int history_add_node(HistoryList *list, ROAM_LOG_EVENT *ev);
int history_delete_node(HistoryList *list, int count);
HistoryList * history_init(void);
int history_deinit(void);
HistoryList* history_get_list(void);
int history_lock(HistoryList* list);
int history_unlock(HistoryList* list);
int history_mark_updated(HistoryList *list);

void roam_log_genarate_event(ROAM_LOG_EVENT *ev);

#define history_for_each_next_by_type(list, head, type, pos) \
	for (pos = LIST_GETNEXT(&(head->list_hook[type+1])); pos; pos = LIST_GETNEXT(pos))

#define history_for_each_prev_by_type(list, tail, type, pos) \
	for (pos = LIST_GETPREV(&(tail->list_hook[type+1])); pos; pos = LIST_GETPREV(pos))

#endif /* __HISTORY_H__ */
