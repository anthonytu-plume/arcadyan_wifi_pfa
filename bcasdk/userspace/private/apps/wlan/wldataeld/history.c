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

#include "history.h"
#include "util.h"
#include "genutil_bcmstdlib_s.h"

HistoryList *g_history_log = NULL;

void history_node_show(const HistoryNode *node)
{
	char buff[20];
	struct tm * timeinfo;
	timeinfo = localtime(&node->timestamp);

	strftime(buff, sizeof(buff), "%b %d %H:%M:%S", timeinfo);

	NOTICE("type:%s", LOG_TYPE_STRING[node->type]);
	NOTICE("timestamp:%s", buff);
	if (node->type == LOG_TYPE_ASSO || node->type == LOG_TYPE_DISASSO)
	{
		NOTICE("sta_mac=[%s]", node->sta_info.sta_mac);
		NOTICE("bss_mac=[%s]", node->sta_info.bss_mac);
	}
	else
	{
		NOTICE("duration=[%d]", node->steer_info.duration);
		NOTICE("sta_mac=[%s]", node->steer_info.sta_mac);
		NOTICE("src_bss_mac=[%s]", node->steer_info.src_bss_mac);
		NOTICE("dst_bss_mac=[%s]", node->steer_info.dst_bss_mac);
	}

	NOTICE("\n");
}

#if 0
/* get the last node with the specified mac address in the list  */
static int history_get_last_by_mac(HistoryList *list, unsigned char *mac_addr, HistoryNode **h_node)
{
	struct list_head *pos = NULL;
	HistoryNode *pos_node = NULL;

	if (mac_addr == NULL)
	{
		return RET_FAIL;
	}

	ACQ_LOCK(&(list->lock));

	ERROR("############ history_get_last_by_mac #############");
	// walk through the list starting from the tail
	_LIST_FOR_EACH_REV((&(list->_list_head)), (&(list->_list_tail)), pos)
	{
		pos_node = bcontainer_of(pos, HistoryNode, hook);
		//if (strcmp((char*)pos_node->mac_addr, (char*)mac_addr) == 0)
		if (memcmp((char*)pos_node->mac_addr, (char*)mac_addr, MAC_ADDR_LEN) == 0)
		{
			*h_node = pos_node;
			break;
			//history_node_show(pos_node);
		}
	}

	REL_LOCK(&(list->lock));
	ERROR("##############################");

	return RET_OK;
}
/* get the first node with the specified mac address in the list  */
int history_get_first_by_mac(HistoryList *list, unsigned char *mac_addr, HistoryNode **h_node)
{
	struct list_head *pos = NULL;
	HistoryNode *pos_node = NULL;

	if (mac_addr == NULL)
	{
		return RET_FAIL;
	}

	ACQ_LOCK(&(list->lock));

	ERROR("############ history_get_first_by_mac #############");
	_LIST_FOR_EACH((&(list->_list_head)), (&(list->_list_tail)), pos)
	{
		pos_node = bcontainer_of(pos, HistoryNode, hook);
		ERROR("############ mac:[%s] #############", pos_node->mac_addr);
		//if (strcmp((char*)pos_node->mac_addr, (char*)mac_addr) == 0)
		if (memcmp((char*)pos_node->mac_addr, (char*)mac_addr, MAC_ADDR_LEN) == 0)
		{
			(*h_node) = pos_node;
			//history_node_show(*h_node);
			break;
		}
	}

	REL_LOCK(&(list->lock));
	ERROR("##############################");

	return RET_OK;
}

// dump all nodes in history list with specified mac address
// i.e., history_dump_by_mac(g_history_log, &(mac_addr[0]));
void history_dump_by_mac(HistoryList *list, unsigned char *mac_addr)
{
	HistoryNode *target_h_node = NULL;

	ERROR("############ (%s) #############", __func__);
	history_get_first_by_mac(list, mac_addr, &target_h_node);
	if (target_h_node) // list head node
	{
		struct list_head *pos = NULL;
		HistoryNode *pos_node = NULL;
		ERROR("############ dump by mac #############");

		history_node_show(target_h_node); // print head node

		for (pos = LIST_GETNEXT(&(target_h_node->hook2)); pos; pos = LIST_GETNEXT(pos))
		{
			pos_node = bcontainer_of(pos, HistoryNode, hook2);
			history_node_show(pos_node);
		}
		ERROR("############# END #################");
	}
}

#endif /* 0 */

/* get a node in the specified type of the list starting from "head" */
static int history_get_first_by_type(HistoryList *list, LOG_TYPE log_type, HistoryNode **h_node)
{
	struct list_head *pos = NULL;
	HistoryNode *pos_node = NULL;

	if (list == NULL)
	{
		return RET_FAIL;
	}

	if (log_type >= LOG_TYPE_MAX)
	{
		return RET_FAIL;
	}

	history_lock(list);

	// walk through the list starting from the head
	_LIST_FOR_EACH((&(list->_list_head)), (&(list->_list_tail)), pos)
	{
		pos_node = bcontainer_of(pos, HistoryNode, list_hook[0]);
		//if (memcmp((char*)pos_node->mac_addr, (char*)mac_addr, MAC_ADDR_LEN) == 0)
		if (pos_node->type == log_type)
		{
			*h_node = pos_node;
			//history_node_show(pos_node);
			break;
		}
	}

	history_unlock(list);

	return RET_OK;
}

/* get a node in the specified type of the list starting from "tail" */
static int history_get_last_by_type(HistoryList *list, LOG_TYPE log_type, HistoryNode **h_node)
{
	struct list_head *pos = NULL;
	HistoryNode *pos_node = NULL;

	if (list == NULL)
	{
		return RET_FAIL;
	}

	if (log_type >= LOG_TYPE_MAX)
	{
		return RET_FAIL;
	}

	history_lock(list);

	// walk through the list starting from the tail
	_LIST_FOR_EACH_REV((&(list->_list_head)), (&(list->_list_tail)), pos)
	{
		pos_node = bcontainer_of(pos, HistoryNode, list_hook[0]);
		//if (memcmp((char*)pos_node->mac_addr, (char*)mac_addr, MAC_ADDR_LEN) == 0)
		if (pos_node->type == log_type)
		{
			*h_node = pos_node;
			//history_node_show(pos_node);
			break;
		}
	}

	history_unlock(list);

	return RET_OK;
}

// dump all nodes in default history list, i.e., history_dump(g_history_log);
void history_dump_list(HistoryList *list)
{
	struct list_head *pos = NULL;
	HistoryNode *pos_node = NULL;

	if (list == NULL)
	{
		return;
	}

	history_lock(list);
	NOTICE("############ Default List #############");
	_LIST_FOR_EACH((&(list->_list_head)), (&(list->_list_tail)), pos)
	{
		pos_node = bcontainer_of(pos, HistoryNode, list_hook[0]);
		history_node_show(pos_node);
	}

	history_unlock(list);
	NOTICE("############# END #################\n");
}

// dump all nodes in the specified type of history list
void history_dump_list_by_type(HistoryList *list, LOG_TYPE log_type)
{
	HistoryNode *head_node = NULL;

	if (list == NULL)
	{
		return;
	}

	history_lock(list);
	history_get_first_by_type(list, log_type, &head_node);
	if (head_node) // list head node
	{
		struct list_head *pos = NULL;
		HistoryNode *pos_node = NULL;

		NOTICE("############ %s List #############", LOG_TYPE_STRING[log_type]);

		history_node_show(head_node); // print head node

		//for (pos = LIST_GETNEXT(&(target_node->list_hook[log_type+1])); pos;
		//		pos = LIST_GETNEXT(pos))
		history_for_each_next_by_type(list, head_node, log_type, pos)
		{
			pos_node = bcontainer_of(pos, HistoryNode, list_hook[log_type+1]);
			history_node_show(pos_node);
		}
		NOTICE("############# END #################\n");
	}
	history_unlock(list);
}

// dump all nodes in the specified type of history list in reverse order
void history_rev_dump_list_by_type(HistoryList *list, LOG_TYPE log_type)
{
	HistoryNode *tail_node = NULL;

	if (list == NULL)
	{
		return;
	}

	history_lock(list);
	history_get_last_by_type(list, log_type, &tail_node);
	if (tail_node) // list tail node
	{
		struct list_head *pos = NULL;
		HistoryNode *pos_node = NULL;

		NOTICE("############ %s List #############", LOG_TYPE_STRING[log_type]);

		history_node_show(tail_node); // print head node

		//for (pos = LIST_GETNEXT(&(target_node->list_hook[log_type+1])); pos;
		//		pos = LIST_GETNEXT(pos))
		history_for_each_prev_by_type(list, tail_node, log_type, pos)
		{
			pos_node = bcontainer_of(pos, HistoryNode, list_hook[log_type+1]);
			history_node_show(pos_node);
		}
		NOTICE("############# END #################\n");
	}
	history_unlock(list);
}


HistoryList * history_init(void)
{
	HistoryList *list = NULL;

	if (g_history_log)
	{
		NOTICE("History has been initialized already!");
		return list;
	}

	list = malloc(sizeof(HistoryList));
	if (list == NULL)
	{
		return list;
	}
	bzero((void*)list, sizeof(sizeof(HistoryList)));
	INIT_LOCK(&(list->lock));

	//INIT_LIST_HEAD(list->_list_head);
	//INIT_LIST_HEAD(list->_list_tail);
	//init. list head and tail
	list->_list_head.next = &(list->_list_tail);
	//list->_list_head.prev = &(list->_list_head);
	list->_list_head.prev = NULL;

	//list->_list_tail.next = &(list->_list_tail);
	list->_list_tail.next = NULL;
	list->_list_tail.prev = &(list->_list_head);
	list->entry_count = 0;

	list->updated =  &(list->_list_head);

	//DEBUG("list:%p head:%p next:%p", list, &(list->_list_head), (&(list->_list_head))->next);

	g_history_log = list;
	return list;
}

int history_deinit(void)
{
	if (!g_history_log)
	{
		NOTICE("History is not initialized!");
		return RET_FAIL;
	}

	history_lock(g_history_log);

	history_delete_node(g_history_log, g_history_log->entry_count);
	free(g_history_log);
	g_history_log = NULL;

	history_unlock(g_history_log);

	return RET_OK;
}

HistoryList* history_get_list(void)
{
	return g_history_log;
}

int history_lock(HistoryList* list)
{
	if (list == NULL)
	{
		return RET_FAIL;
	}
	return ACQ_LOCK(&(list->lock));
}

int history_unlock(HistoryList* list)
{
	if (list == NULL)
	{
		return RET_FAIL;
	}
	return REL_LOCK(&(list->lock));
}

int history_add_node(HistoryList *list, ROAM_LOG_EVENT *ev)
{
	HistoryNode *new_node = NULL;
	HistoryNode *target_node = NULL;

	if (list == NULL || ev == NULL)
	{
		return RET_FAIL;
	}

	if (ev->type >= ROAM_EVENT_MAX)
	{
		return RET_FAIL;
	}

	// check if the total log count will exceed the maximum log count
	if (list->entry_count+1 > HISTORY_LOG_COUNT_MAX)
	{
		// delete 128 entries every time
		history_delete_node(list, 128);
	}

	new_node = (HistoryNode*) malloc(sizeof(HistoryNode));
	bzero((void*)new_node, sizeof(HistoryNode));

	new_node->timestamp = ev->timestamp;

	switch (ev->type)
	{
		case ROAM_EVENT_ASSO:
			new_node->type = (ev->sta_info.assoc) ? LOG_TYPE_ASSO : LOG_TYPE_DISASSO;
			(void)strlcpy(new_node->sta_info.sta_mac, ev->sta_info.sta_mac,
					sizeof(new_node->sta_info.sta_mac));
			(void)strlcpy(new_node->sta_info.bss_mac, ev->sta_info.bss_mac,
					sizeof(new_node->sta_info.bss_mac));
			(void)strlcpy(new_node->sta_info.htCaps, ev->sta_info.htCaps,
					sizeof(new_node->sta_info.htCaps));
			(void)strlcpy(new_node->sta_info.vhtCaps, ev->sta_info.vhtCaps,
					sizeof(new_node->sta_info.vhtCaps));
			(void)strlcpy(new_node->sta_info.heCaps, ev->sta_info.heCaps,
					sizeof(new_node->sta_info.heCaps));
			new_node->sta_info.bytesSent = ev->sta_info.bytesSent;
			new_node->sta_info.bytesReceived = ev->sta_info.bytesReceived;
			new_node->sta_info.packetsSent = ev->sta_info.packetsSent;
			new_node->sta_info.packetsReceived = ev->sta_info.packetsReceived;
			new_node->sta_info.errorsSent = ev->sta_info.errorsSent;
			new_node->sta_info.errorsReceived = ev->sta_info.errorsReceived;
			break;

		case ROAM_EVENT_STEER:
			new_node->type = LOG_TYPE_STEER;
			new_node->steer_info.duration = ev->steer_info.duration;
			(void)strlcpy(new_node->steer_info.sta_mac, ev->steer_info.sta_mac,
					sizeof(new_node->steer_info.sta_mac));
			(void)strlcpy(new_node->steer_info.src_bss_mac, ev->steer_info.src_bss_mac,
					sizeof(new_node->steer_info.src_bss_mac));
			if (ev->steer_info.result)
			{
				(void)strlcpy(new_node->steer_info.dst_bss_mac,
					ev->steer_info.dst_bss_mac,
					sizeof(new_node->steer_info.dst_bss_mac));
			}
			break;

		default:
			break;
	}

	history_lock(list);

	/* 1. maintain corresponding type of lists according to log type:
	 * operate the hooks (node->list_hook[log type]) to pointer to the tail of
	 * the corresponding list in sequence
	 */
	// get the last node
	history_get_last_by_type(list, new_node->type, &target_node);
	if (target_node) //list tail node
	{
		//history_node_show(target_node);
		(&(new_node->list_hook[new_node->type+1]))->next = NULL;
		(&(target_node->list_hook[new_node->type+1]))->next =
			&(new_node->list_hook[new_node->type+1]);
		(&(new_node->list_hook[new_node->type+1]))->prev =
			&(target_node->list_hook[new_node->type+1]);
	}

	/* 2. maintain "default type" list: operate the default type of hook(node->list_hook[0])
	 * to pointer to the tail of the list in sequence
	 */
	list_add_tail(&(list->_list_tail), &(new_node->list_hook[0]));

	++list->entry_count;
	DEBUG("list->entry_count:%lu", list->entry_count);

	history_unlock(list);
	/* CID 70100 coverity msg : Variable new_node going out of scope leaks the
	   storage it points to.
	   False positive. new_node hand over to "list" by list_add_tail() for keep using.
	 */
	/* coverity[leaked_storage] */
	return RET_OK;
}

int history_delete_node(HistoryList *list, int count)
{
	struct list_head *pos = NULL;
	struct list_head *pos_tmp = NULL;
	HistoryNode *pos_node = NULL;
	int del_count = 0;

	if (list == NULL)
	{
		return RET_FAIL;
	}

	history_lock(list);
	NOTICE("############# Delete ##############");
	_LIST_FOR_EACH_SAFE((&(list->_list_head)), (&(list->_list_tail)), pos, pos_tmp)
	{
		pos_node = bcontainer_of(pos, HistoryNode, list_hook[0]);
		history_node_show(pos_node);

		if (list->updated == (&(pos_node->list_hook[0])))
		{ //deleted some history that not get updated yet, clean last updated pointer
			list->updated = NULL;
		}

		list_del(&(pos_node->list_hook[0]));
		if ((&(pos_node->list_hook[pos_node->type+1]))->next)
		{
			list_del(&(pos_node->list_hook[pos_node->type+1]));
		}
		free(pos_node);
		--list->entry_count;
		if (++del_count == count)
			break;
	}

	//For indicate force History related Obj Clean at the same time
	if (del_count > 1)
		list->updated = NULL;

	history_unlock(list);
	NOTICE("############# END #################\n");

	return RET_OK;
}


int history_mark_updated(HistoryList *list)
{
	if (list == NULL)
	{
		return RET_FAIL;
	}

	history_lock(list);

	list->updated = list->_list_tail.prev;

	history_unlock(list);
	NOTICE("############# END #################\n");

	return RET_OK;
}


void roam_log_genarate_event(ROAM_LOG_EVENT *ev)
{
	if (ev)
	{
		void *history_log_p = history_get_list();
		char buff[20];
		struct tm * timeinfo;
		timeinfo = localtime(&ev->timestamp);
		strftime(buff, sizeof(buff), "%b %d %H:%M:%S", timeinfo);

		NOTICE("type:%s on %s", ROAM_EVENT_TYPE_STRING[ev->type], buff);

		switch (ev->type)
		{
			case ROAM_EVENT_ASSO:
				NOTICE(" %s, STA:%s BSS:%s", ev->sta_info.assoc ? "ASSO" : "DIASSO",
					ev->sta_info.sta_mac, ev->sta_info.bss_mac);
				break;
			case ROAM_EVENT_STEER:
				NOTICE(" %s, dur:%d STA:%s BSS:%s TBSS:%s",
					ev->steer_info.result ? "STEER_OK" : "STEER_FAIL",
					ev->steer_info.duration,
					ev->steer_info.sta_mac,
					ev->steer_info.src_bss_mac,
					ev->steer_info.result ? ev->steer_info.dst_bss_mac :
					"FAIL");
				break;
			default:
				NOTICE("not supported ROAM_EVENT_TYPE\n");
				break;
		}
		// add a log entry into history storage
		history_add_node(history_log_p, ev);
//		history_dump_list(history_log_p);
	}
}
