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

#ifndef __WBD_DATAELMS_LIST_H__
#define __WBD_DATAELMS_LIST_H__

#include <stddef.h>

#ifndef bcontainer_of
#define bcontainer_of(ptr, type, member)				\
	({								\
		const typeof(((type *) NULL)->member) *__mptr = (ptr);	\
		(type *) ((char *) __mptr - offsetof(type, member));	\
	})
#endif

typedef struct list_head
{
	struct list_head *next;
	struct list_head *prev;
} LISTHEAD, *LISTHEAD_P;

#define INIT_LIST_HEAD(name) do { (name).next = &(name); (name).prev = &(name); } while (0)
#define LIST_HEAD_INIT(name) { &(name), &(name) }

#undef LIST_HEAD
#define LIST_HEAD(name) struct list_head name = LIST_HEAD_INIT(name)

/*
* check if current list is empty
* @Return: 1: empty. 0: not empty
*/
//unsigned int list_is_empty(struct list_head *head);

void list_add(struct list_head *new_entry, struct list_head *head);
void list_add_tail(struct list_head *tail, struct list_head *new_entry);
void list_del(struct list_head *entry);

int list_count(struct list_head *list);


#define LIST_IS_EMPTY(head) (((head)->next == (head)) ? 1 : 0)

#define LIST_GETNEXT(entry) ((entry != NULL) ? ((entry)->next) : NULL)
#define LIST_GETPREV(entry) ((entry != NULL) ? ((entry)->prev) : NULL)

#define LIST_IS_1ST_ENTRY(head, entry) ((LIST_GETNEXT(head) == (entry)) ?  1 : 0)

#define	_LIST_FOR_EACH(head, tail, p) \
	for ((p) = LIST_GETNEXT(head); (p) != ((tail) ? tail : head); (p) = LIST_GETNEXT(p))

#define	LIST_FOR_EACH(head, p) _LIST_FOR_EACH(head, NULL, p)

#define	_LIST_FOR_EACH_REV(head, tail, p) \
	for ((p) = LIST_GETPREV(tail); (p) != ((head) ? head : tail); (p) = LIST_GETPREV(p))

#define	LIST_FOR_EACH_REV(tail, p) _LIST_FOR_EACH_REV(NULL, tail, p)

#define	_LIST_FOR_EACH_SAFE(head, tail, p, p_next) \
	for ((p) = LIST_GETNEXT(head), (p_next) = LIST_GETNEXT(p); \
		(p) != ((tail) ? tail : head); (p) = (p_next), (p_next) = LIST_GETNEXT(p_next))

#define	LIST_FOR_EACH_SAFE(head, p, p_next) _LIST_FOR_EACH_SAFE(head, NULL, p, p_next)

#define	LIST_FOR_EACH_SAFE_POS(head, entry, struct_name, hook_name) \
	for (LISTHEAD_P tail = NULL, p = LIST_GETNEXT(head), p_next = LIST_GETNEXT(p); \
	(entry = (bcontainer_of(p, struct_name, hook_name))) && (p != ((tail) ? tail : head)); \
	p = (p_next), (p_next) = LIST_GETNEXT(p_next))
#endif /* __WBD_DATAELMS_LIST_H__ */
