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
* Copyright (C) 2018 Broadcom Ltd., All rights reserved.
*
*                       Santa Rosa, CA 95404
*                       Tel:(707)536-1330
*
* Filename:     portErrors.h
*
* Description: The author didn't care to disclose what this does.
*
*******************************************************************************/
//#define TRACE_PRINT 1

#ifndef _PORTERRORS_INCLUDED
#define _PORTERRORS_INCLUDED

// ----------------------------------------------------------------
// PRIVATE API AND SUBJECT TO CHANGE!
// ----------------------------------------------------------------

// ----------------------------------------------------------------
// PUBLIC API definition
// ----------------------------------------------------------------

typedef enum _port_errcode {
  ERR_OK = 0,
  ERR_INSTR_DECODE,
  ERR_REG_RANGE,
  ERR_IMM_READONLY,
  ERR_OP_ERR,
  ERR_RANGE_ERR,
  ERR_ILLEGAL_JMP,
  ERR_NOT_IMPL,
  ERR_STACK_EXHAUSTED,
  ERR_STACK_EMPTY,
  ERR_UNDEFINED_VAR,
  ERR_FELL_OFF_END,
  ERR_LAST
} port_errcode;

#define _port_errcode_size ((port_errcode)(ERR_LAST+1))

const char *ERR_Msg[_port_errcode_size] = {
  "OK",
  "Instruction decode error",
  "Register number out of range",
  "Immediate values are read-only",
  "Operand mismatch",
  "Operand range error",
  "Illegal jump outside instruction stream",
  "Instruction not implemented",
  "VM Stack exhausted",
  "VM attempt to pop empty stack",
  "Attempt to reference an undefined variable",
  "Warning. Fell off end of script. Did you forget a HALT?",
};

// Build with gcc -DUSERERRORS=\"myPortErrors.h\" to switch includes.
#ifdef USERERRORS
#include USERERRORS
#else

#define ERROR(code) fprintf(stderr,"%s\n",ERR_Msg[code])
#define ERROR_LU(code,str) fprintf(stderr,"%s: \"%s\"\n",ERR_Msg[code],str)
#endif //USERERRORS

#endif				//_PORTERRORS_INCLUDED
