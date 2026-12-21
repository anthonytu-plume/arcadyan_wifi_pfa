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
* Copyright (C) 2019 Broadcom Ltd., All rights reserved.
*
*
* Filename:     symTable.c
*
* Description: SYMTABLE The author neglected to write a description.
*
*******************************************************************************/
//#define TRACE_PRINT 1

#include <stdbool.h>

#define GLOBAL_SYMTABLE
#include "symTable.h"


unsigned short int simplehash(const char *x)
{
  unsigned short int q = 0x1665;
  while (*x) {
    q = (unsigned short)(q * 37);
    q ^= (unsigned short) (unsigned char) (*x);
    ++x;
  }
  return q;
}

void stabSet(const char *key, machineState * state, const Value *value)
{
  ROBINHOOD_HASH_SET(strk, state, key, (*value));
}

void stabGet(const char *key, machineState * state, Value * value)
{
  Value Return;
  ROBINHOOD_HASH_GET(strk, state, key, Return);
  *value = Return;
}

void stabDel(const char *key, machineState * state)
{
  ROBINHOOD_HASH_DEL(strk, state, key);
}

bool stabDefined(const char *key, machineState * state)
{
  Value assignme;

  (void) assignme;
  _ROBINHOOD_HASH_TYPICAL_INIT(state, key, strk_getbucket);
  for (;;) {
    if (strk_isnil(state, _rh_i)) {
      return (false);
    } else {
      if (strk_keysequal(state, strk_getkey(state, _rh_i), key)) {
	return (true);
      }
      _ROBINHOOD_HASH_TYPICAL_INCREMENT( {
					assignme = strk_nilvalue(state);}
					, strk_n_elem(state));
    }
  }
  return (false);
}
