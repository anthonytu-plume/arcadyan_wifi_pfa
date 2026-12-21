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


/* ---- Include Files ---------------------------------------------------- */

#include <xchgAssert.h>
#include <linkedList.h>
#include <stdlib.h>


/* ---- Public Variables ------------------------------------------------- */
/* ---- Private Constants and Types -------------------------------------- */
/* ---- Private Variables ------------------------------------------------ */
/* ---- Private Function Prototypes -------------------------------------- */
/* ---- Functions -------------------------------------------------------- */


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
void linkedListCreate( LINKED_LIST *list )
{
   XCHG_ASSERT( list != NULL );

   linkedListClear( list );
}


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
void linkedListDestroy( LINKED_LIST *list )
{
   XCHG_ASSERT( list != NULL );

   linkedListClear( list );
}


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
unsigned int linkedListGetSize( const LINKED_LIST *list )
{
   return ( list->numElements );
}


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
unsigned int linkedListIsEmpty( const LINKED_LIST *list )
{
   return ( linkedListGetSize( list ) == 0 );
}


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
void linkedListClear( LINKED_LIST *list )
{
   list->head           = NULL;
   list->tail           = NULL;
   list->numElements    = 0;
}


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
void linkedListAddToBack( LINKED_LIST *list, LINKED_LIST_ELEMENT *element )
{
   XCHG_ASSERT( ( list != NULL ) && ( element != NULL ) );

   /* Add to the tail */
   if ( list->tail != NULL )
   {
      list->tail->next = element;
   }
   else
   {
      list->head = element;
   }

   list->tail     = element;
   element->next  = NULL;

   list->numElements++;

}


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
void linkedListAddToFront( LINKED_LIST *list, LINKED_LIST_ELEMENT *element )
{
   XCHG_ASSERT( ( list != NULL ) && ( element != NULL ) );

   /* Add to the head */
   if ( list->head == NULL )
   {
      list->tail = element;
   }

   element->next  = list->head;
   list->head     = element;

   list->numElements++;
}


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
LINKED_LIST_ELEMENT* linkedListPeekBack( const LINKED_LIST *list )
{
   return( list->tail );
}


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
LINKED_LIST_ELEMENT* linkedListPeekFront( const LINKED_LIST *list )
{
   return ( list->head );
}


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
LINKED_LIST_ELEMENT *linkedListRemoveFromFront( LINKED_LIST *list )
{
   LINKED_LIST_ELEMENT *element;

   XCHG_ASSERT( list != NULL );

   element = list->head;
   if ( element != NULL )
   {
      list->head = element->next;

      if ( element == list->tail )
      {
         list->tail = list->head;
      }

      XCHG_ASSERT( list->numElements > 0 );
      list->numElements--;
   }

   return ( element );
}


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
LINKED_LIST_ELEMENT* linkedListRemoveFromBack( LINKED_LIST *list )
{
   LINKED_LIST_ELEMENT *element;
   LINKED_LIST_ELEMENT *prevElement;

   element     = list->head;
   prevElement = NULL;

   if ( list->head != NULL )
   {
      while ( element != list->tail )
      {
         prevElement = element;
         element     = element->next;
      }

      list->tail = prevElement;

      if ( prevElement != NULL )
      {
         prevElement->next = NULL;
      }
      else
      {
         list->head = NULL;
      }

      XCHG_ASSERT( list->numElements > 0 );
      list->numElements--;
   }

   return ( element );
}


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
LINKED_LIST_ELEMENT *linkedListRemoveElement( LINKED_LIST *list, const void *data )
{
   LINKED_LIST_ELEMENT *element;
   LINKED_LIST_ELEMENT *prevElement;

   XCHG_ASSERT( ( list != NULL ) && ( data != NULL ) );

   element = list->head;
   prevElement = NULL;
   while ( element != NULL )
   {
      if ( element->data == data )
      {
         if ( prevElement != NULL )
         {
            prevElement->next = element->next;
         }
         else
         {
            list->head = element->next;
         }

         if ( element == list->tail )
         {
            list->tail = prevElement;
         }

         XCHG_ASSERT( list->numElements > 0 );
         list->numElements--;
         return ( element );
      }

      prevElement = element;
      element = element->next;
   }

   return ( NULL );
}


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
)
{
   XCHG_ASSERT( ( list != NULL ) && ( newElement != NULL ) );

   if ( after == NULL )
   {
      /*
      ** Just enqueue the element if no 'after' element was specified
      */

     newElement->next = list->head;
     list->head = newElement;

     if ( list->tail == NULL )
     {
        list->tail = newElement;
     }
   }
   else
   {
      newElement->next = after->next;

      if ( newElement->next == NULL )
      {
         XCHG_ASSERT( list->tail == after );

         list->tail = newElement;
      }

      after->next = newElement;
   }

   list->numElements++;
}

/*
*****************************************************************************
** FUNCTION:   linkedListFindElementKey
**
** PURPOSE:    Get (but not remove) list element with the same key using the
**             provided compare function.
**
** PARAMETERS: list     (in) Linked list.
**             key      (in) The key for comparison.
**             compFunc (in) The compare function
**
** RETURNS:    List element with the same key, and NULL if no such element exists
**
** NOTE:
*****************************************************************************
*/
LINKED_LIST_ELEMENT* linkedListFindElementKey( const LINKED_LIST *list,
   void * key, COMPARE_FUNCTION compFunc )
{
   LINKED_LIST_ELEMENT *element;

   if ( list == NULL )
   {
      return NULL;
   }

   element = list->head;
   while ( element != NULL )
   {
      if (( compFunc == NULL && element->data == key ) ||
          ( compFunc && compFunc(key, element->data) == 0 ))
      {

         return element;
      }
      element = element->next;
   }
   return ( NULL );
}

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
  COMPARE_FUNCTION compFunc )
{

   LINKED_LIST_ELEMENT *element;
   LINKED_LIST_ELEMENT *prevElement;

   if ( list == NULL )
   {
      return NULL;
   }

   element = list->head;
   prevElement = NULL;
   while ( element != NULL )
   {
      if (( compFunc == NULL && element->data == key ) ||
          ( compFunc && compFunc(key, element->data) == 0 ))
      {
         if ( prevElement != NULL )
         {
            prevElement->next = element->next;
         }
         else
         {
            list->head = element->next;
         }

         if ( element == list->tail )
         {
            list->tail = prevElement;
         }

         XCHG_ASSERT( list->numElements > 0 );
         list->numElements--;
         return ( element );
      }

      prevElement = element;
      element = element->next;
   }

   return ( NULL );
}
