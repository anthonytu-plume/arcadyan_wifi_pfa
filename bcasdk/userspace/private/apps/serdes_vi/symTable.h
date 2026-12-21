/*
  <:copyright-BRCM:2021:proprietary:standard
  
     Copyright (c) 2021 Broadcom 
     All Rights Reserved
  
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
*/

/*******************************************************************************
* Copyright (C) 2019 Broadcom Ltd, All rights reserved.
*
*
* Filename:     symTable.h
*
* Description: SYMTABLE  The author neglected to write a description.
*
*******************************************************************************/
//#define TRACE_PRINT 1

#ifndef _SYMTABLE_INCLUDED
#define _SYMTABLE_INCLUDED

#include "configVM.h"
#include <stdio.h>
#include <stddef.h>
#include <assert.h>
#include <string.h>
#include "robinhoodhash.h"

#ifdef GLOBAL_SYMTABLE
#define SYMTABLEGLOBAL
#define SYMTABLEPRESET(A) = (A)
#else
#define SYMTABLEPRESET(A)
#define SYMTABLEGLOBAL extern
#endif				/*GLOBAL_SYMTABLE */

// ----------------------------------------------------------------
// PRIVATE API AND SUBJECT TO CHANGE!
// ----------------------------------------------------------------
unsigned short int simplehash(const char *x);

#define STAB_SIZE 8192


// ----------------------------------------------------------------
// PUBLIC API definition
// ----------------------------------------------------------------

#define strk_setvalue(u, index, key_, val_) \
        snprintf((u)->stab[index].key, MAXLABELSIZE, "%s", key_); \
        (u)->stab[index].value=val_;
#define strk_setnil(u, index)   \
        u->stab[index].key[0]='\0'; (u)->stab[index].value=(Value)Value_init_zero;
#define strk_swap(u, index1, index2) \
        symbolEntry tmp = u->stab[index1]; \
        u->stab[index1] = u->stab[index2]; \
        u->stab[index2] = tmp;

#define strk_nilvalue(u)          (Value)Value_init_zero
#define strk_getvalue(u,index)    u->stab[index].value
#define strk_getkey(u,index)      u->stab[index].key
#define strk_keysequal(u,key1,key2) !strncmp(key1, key2, 10)
#define strk_isnil(u,index)       u->stab[index].key[0] == '\0'
#define strk_n_elem(u)            (u->stab_size / sizeof(symbolEntry))
#define strk_getbucket(u,key)     simplehash(key)%(strk_n_elem(u) - 1) + 1
#define strk_overflow(u)          {}
#define strk_removefailed(u,key)  {}

void stabSet(const char *key, machineState * state, const Value * value);
void stabGet(const char *key, machineState * state, Value * value);
void stabDel(const char *key, machineState * state);
bool stabDefined(const char *key, machineState * state);

#endif				//_SYMTABLE_INCLUDED
