/****************************************************************************
*
* <:copyright-BRCM:2020:proprietary:voice
* 
*    Copyright (c) 2020 Broadcom 
*    All Rights Reserved
* 
*  This program is the proprietary software of Broadcom and/or its
*  licensors, and may only be used, duplicated, modified or distributed pursuant
*  to the terms and conditions of a separate, written license agreement executed
*  between you and Broadcom (an "Authorized License").  Except as set forth in
*  an Authorized License, Broadcom grants no license (express or implied), right
*  to use, or waiver of any kind with respect to the Software, and Broadcom
*  expressly reserves all rights in and to the Software and all intellectual
*  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
* 
*  Except as expressly set forth in the Authorized License,
* 
*  1. This program, including its structure, sequence and organization,
*     constitutes the valuable trade secrets of Broadcom, and you shall use
*     all reasonable efforts to protect the confidentiality thereof, and to
*     use this information only in connection with your use of Broadcom
*     integrated circuit products.
* 
*  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*     PERFORMANCE OF THE SOFTWARE.
* 
*  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*     LIMITED REMEDY.
* :>
*
****************************************************************************
*
*    Filename: linkedList.h
*
****************************************************************************
*    Description:
*
*     Interface for a linked list.  The implementation is not thread-safe,
*     it is the client's responsibility to provide any necessary critical
*     section protection.
*
****************************************************************************/


#ifndef LINKED_LIST_H
#define LINKED_LIST_H

#ifdef __cplusplus
extern "C" {
#endif

/* ---- Include Files ---------------------------------------------------- */
/* ---- Constants and Types ---------------------------------------------- */

typedef struct LINKED_LIST_ELEMENT
{
   void                         *data;
   struct LINKED_LIST_ELEMENT   *next;

} LINKED_LIST_ELEMENT;


typedef struct LINKED_LIST
{
   LINKED_LIST_ELEMENT    *head;
   LINKED_LIST_ELEMENT    *tail;
   unsigned int            numElements;

} LINKED_LIST;

/* COMPARE_FUNCTION returns 0 if data has the same key */
typedef int (*COMPARE_FUNCTION)(void * key, void * data);

/* ---- Variable Externs ------------------------------------------------- */
/* ---- Function Prototypes ---------------------------------------------- */

/*
*****************************************************************************
** FUNCTION:   linkedListCreate
**
** PURPOSE:    To create a linked-list container object
**
** PARAMETERS: list  (out) List object to initialize
**
** RETURNS:    void
**
** NOTE:
*****************************************************************************
*/
void linkedListCreate( LINKED_LIST *list );


/*
*****************************************************************************
** FUNCTION:   linkedListDestroy
**
** PURPOSE:    To destroy a previously create linked-list
**
** PARAMETERS: list  (mod) List to de-allocate
**
** RETURNS:    void
**
** NOTE:
*****************************************************************************
*/
void linkedListDestroy( LINKED_LIST *list );


/*
*****************************************************************************
** FUNCTION:   linkedListGetSize
**
** PURPOSE:    Return current size of list.
**
** PARAMETERS: list  (in)  Linked list.
**
** RETURNS:    Size of list.
**
** NOTE:
*****************************************************************************
*/
unsigned int linkedListGetSize( const LINKED_LIST *list );


/*
*****************************************************************************
** FUNCTION:   linkedListIsEmpty
**
** PURPOSE:    Determine is list is empty.
**
** PARAMETERS: list  (in)  Linked list.
**
** RETURNS:    1 if empty, 0 if no empty.
**
** NOTE:
*****************************************************************************
*/
unsigned int linkedListIsEmpty( const LINKED_LIST *list );


/*
*****************************************************************************
** FUNCTION:   ListReset
**
** PURPOSE:    Reset the state of a linked-link object
**
** PARAMETERS: list  (mod) List to reset
**
** RETURNS:    void
**
** NOTE:
*****************************************************************************
*/
void linkedListClear( LINKED_LIST *list );


/*
*****************************************************************************
** FUNCTION:   linkedListAddToBack
**
** PURPOSE:    Add a list element to the back of the specified list.
**
** PARAMETERS: list     (mod) List to add element to
**             element  (mod) List element to add
**
** RETURNS:    void
**
** NOTE:
*****************************************************************************
*/
void linkedListAddToBack( LINKED_LIST *list, LINKED_LIST_ELEMENT *element );


/*
*****************************************************************************
** FUNCTION:   linkedListAddToFront
**
** PURPOSE:    Add a list element to the front of the specified list.
**
** PARAMETERS: list     (mod) List to add element to
**             element  (mod) List element to add
**
** RETURNS:    void
**
** NOTE:
*****************************************************************************
*/
void linkedListAddToFront( LINKED_LIST *list, LINKED_LIST_ELEMENT *element );


/*
*****************************************************************************
** FUNCTION:   linkedListPeekBack
**
** PURPOSE:    Get (but not remove) list element at the back of the specified list.
**
** PARAMETERS: list     (in) Linked list.
**
** RETURNS:    void
**
** NOTE:
*****************************************************************************
*/
LINKED_LIST_ELEMENT* linkedListPeekBack( const LINKED_LIST *list );


/*
*****************************************************************************
** FUNCTION:   linkedListPeekBack
**
** PURPOSE:    Get (but not remove) list element at the front of the specified list.
**
** PARAMETERS: list     (in) Linked list.
**
** RETURNS:    void
**
** NOTE:
*****************************************************************************
*/
LINKED_LIST_ELEMENT* linkedListPeekFront( const LINKED_LIST *list );


/*
*****************************************************************************
** FUNCTION:   linkedListRemoveFromFront
**
** PURPOSE:    Remove a list element from the front of the specified list.
**
** PARAMETERS: list  (mod) List to remove from
**
** RETURNS:    List element that was removed from the list. NULL if there are
**             no elements to remove.
**
** NOTE:
*****************************************************************************
*/
LINKED_LIST_ELEMENT* linkedListRemoveFromFront( LINKED_LIST *list );


/*
*****************************************************************************
** FUNCTION:   linkedListRemoveFromBack
**
** PURPOSE:    Remove a list element from the back of the specified list.
**
** PARAMETERS: list  (mod) List to remove from
**
** RETURNS:    List element that was removed from the list. NULL if there are
**             no elements to remove.
**
** NOTE:
*****************************************************************************
*/
LINKED_LIST_ELEMENT* linkedListRemoveFromBack( LINKED_LIST *list );


/*
*****************************************************************************
** FUNCTION:   linkedListRemoveElement
**
** PURPOSE:    To remove a specific list element from the queue
**
** PARAMETERS: list  (mod) List to remove element from
**             data  (in)  Pointer to list element data to remove
**
** RETURNS:    List element that was removed from the list. NULL if element does
**             not exist in list.
**
**
** NOTE:
*****************************************************************************
*/
LINKED_LIST_ELEMENT* linkedListRemoveElement( LINKED_LIST *list, const void *data );


/*
*****************************************************************************
** FUNCTION:   linkedListInsertAfter
**
** PURPOSE:    Add a list element to the back of the specified list.
**
** PARAMETERS: list        (mod) List to add element to
**             after       (mod) List element to insert after
**             newElement  (mod) List element to insert
**
** RETURNS:    void
**
** NOTE:
*****************************************************************************
*/
void linkedListInsertAfter
(
   LINKED_LIST         *list,
   LINKED_LIST_ELEMENT *after,
   LINKED_LIST_ELEMENT *newElement
);

/*
*****************************************************************************
** FUNCTION:   linkedListFindElementKey
**
** PURPOSE:    Get (but not remove) list element with the same key using the
**             provided compare function.
**
** PARAMETERS: list     (in) Linked list.
**             key      (in) key for comparison.
**             compFunc (in) compare function
**
** RETURNS:    List element with the same key, and NULL if no such element exists
**
** NOTE:
*****************************************************************************
*/
LINKED_LIST_ELEMENT* linkedListFindElementKey( const LINKED_LIST *list,
   void * key, COMPARE_FUNCTION compFunc);

/*
*****************************************************************************
** FUNCTION:   linkedListRemoveElementKey
**
** PURPOSE:    To remove a specific list element from the queue with the same key
**             comparing using the provided compare function
**
** PARAMETERS: list     (mod) List to remove element from
**             key      (in)  key for comparison
**             compFunc (in)  compare function
**
** RETURNS:    List element that was removed from the list. NULL if element does
**             not exist in list.
**
** NOTE:
*****************************************************************************
*/
LINKED_LIST_ELEMENT* linkedListRemoveElementKey( LINKED_LIST *list, void * key,
   COMPARE_FUNCTION compFunc);

#ifdef __cplusplus
    }
#endif

#endif  /* LINKED_LIST_H  */
