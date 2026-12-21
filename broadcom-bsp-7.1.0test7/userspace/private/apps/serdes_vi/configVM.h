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
*
* Filename:     configVM.h
*
* Description: CONFIGVM  is the configuration virtual machine for PON serdes
*              it reads a text buffer of instructions and executes them.
*
*******************************************************************************/
//#define TRACE_PRINT 1

#ifndef _CONFIGVM_INCLUDED
#define _CONFIGVM_INCLUDED

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdarg.h>


// ----------------------------------------------------------------
// PRIVATE API AND SUBJECT TO CHANGE!
// ----------------------------------------------------------------

#define DISPATCH_OK 0
#define DISPATCH_ERR 1
#define DISPATCH_HALT 2
#define DISPATCH_JMP 3
#define DISPATCH_SKIP 4
#define DISPATCH_RTS 5
#define DISPATCH_ERR_STACK 20

//Status Register Bits
#define STAT_NEGATIVE 0x1
#define STAT_ZERO 0x2
#define STAT_OVR 0x4
#define STAT_EQUAL 0x8
#define STAT_LT 0x10
#define STAT_GT 0x20
#define STAT_TMO 0x40

#define DEFAULT_LONGOPTIMEOUT (1000000000L)

#define STACKSIZE 32
#define MAXLABELS 32
#define MAXLABELSIZE 32
#define MAXLINESIZE 255
#define MAXIDENTSIZE 128

//Specially interpreted registers
#define BASE_ADDR scratchpad[15].value
#define STATUS scratchpad[14].value
//#define STACKPTR scratchpad[13].value

/* Enum definitions */

/** Instruction Opcodes. There should be a corresponding parser token. */
typedef enum _Opcode {
  Opcode_EMPTY = 0,
  Opcode_MOV,
  Opcode_SLEEP,
  Opcode_WAITBITS,
  Opcode_CMP,
  Opcode_JMP,
  Opcode_JMPN,
  Opcode_JMPEQ,
  Opcode_JMPO,
  Opcode_JSR,
  Opcode_HALT,
  Opcode_ISZ,
  Opcode_DSZ,
  Opcode_ADD,
  Opcode_SUB,
  Opcode_LSL,
  Opcode_LSR,
  Opcode_AND,
  Opcode_OR,
  Opcode_INV,
  Opcode_XOR,
  Opcode_JNE,
  Opcode_JGT,
  Opcode_JLT,
  Opcode_RTS,
  Opcode_STMO,
  Opcode_JTMO,
  Opcode_SWPVM,
  Opcode_SWPVS,
  Opcode_TRAP,
  Opcode_SYNC,
  Opcode_OPTIMIZE
} Opcode;

#define _Opcode_MIN Opcode_MOV
#define _Opcode_MAX Opcode_OPTIMIZE
#define _Opcode_ARRAYSIZE ((Opcode)(_Opcode_MAX+1))

typedef enum _OprMode {
  OprMode_SR = 0,
  OprMode_M = 1,
  OprMode_I = 2,
  OprMode_IR = 3,		//indirect indexed register
  OprMode_L = 4
} OprMode;
#define _OprMode_MIN OprMode_SR
#define _OprMode_MAX OprMode_I
#define _OprMode_ARRAYSIZE ((OprMode)(OprMode_L+1))


typedef enum _ShiftDir {
  ShiftDir_None = 0,
  ShiftDir_Left,
  ShiftDir_Right
} ShiftDir;

/* Struct definitions */

/** Value. A Value is a uint32_t value plus an optional mask */
typedef struct _Value {
  uint32_t volatile value;
  bool has_mask;
  uint32_t mask;
  uint8_t *bufptr;
  ShiftDir shift_dir;
  uint32_t shift_cnt;
  bool is_ident;
  char ident[MAXIDENTSIZE];
} Value;

/** Operand. An operand has a mode, and Value or label string */
typedef struct _Operand {
  OprMode opmode;
  Value opvalue;
  char label[MAXLABELSIZE];
} Operand;

/** Instruction. Instructions have an optional label, opcode and 0,1,or 2 operands. */
typedef struct _Instruction {
  bool has_label;
  char label[MAXLABELSIZE];
  Opcode opcode;
  bool has_opA;
  Operand opA;
  bool has_opB;
  Operand opB;
} Instruction;

/* Default values for struct fields */

/* Initializer values for message structs */
#define Value_init_default                       {0, false, 0, NULL, ShiftDir_None, 0, false, ""}
#define Operand_init_default                     {_OprMode_MIN, Value_init_default}
#define Instruction_init_default                 {false, 0, _Opcode_MIN, false, Operand_init_default, false, Operand_init_default}
#define Value_init_zero                          {0, false, 0}
#define Operand_init_zero                        {_OprMode_MIN, Value_init_zero, ""}
#define Instruction_init_zero                    {false, "", _Opcode_MIN, false, Operand_init_zero, false, Operand_init_zero}

/** Symbol table entry. key is the symbol, value is a Value (usually just a label) */
typedef struct {
  char key[MAXLABELSIZE];
  Value value;
} symbolEntry;


/** Hook table definitions */
typedef void (*hookExec_t)(void *);
#define HOOK_MACHINE_START 0
#define HOOK_PRE_PARSE 1
#define HOOK_PRE_DISPATCH 2
#define HOOK_POST_DISPATCH 3
#define HOOK_MACHINE_RETURN 4
#define _HOOK_TABLE_ENTRIES (HOOK_MACHINE_RETURN + 1)

/** machineState holds the virtual machine's current state */
typedef struct {
  char line[MAXLINESIZE]; /**< The current text line being run. */
  Value tempValue;	  /**< tempValue holds an operand's Value. */
  Value scratchpad[16];	  /**< The scratchpad registers. */
  Instruction currentInstr; /**< The current instruction data structure. */
  uint32_t stackPtr;	    /**< Current index into stack. */
  uint8_t *stack[STACKSIZE]; /**< The subroutine return "address" stack. Where "address" is a text buffer pointer. */
  uint8_t *curbuf;	     /**< Location of current instruction in buffer. */
  symbolEntry *stab;	     /**< Pointer to symbol table. */
  uint32_t stab_size;	     /**< Symbol table size in bytes. */
  hookExec_t *hookTable;     /**< Pointer to hook table. Can be NULL. */
  bool skip;		     /**< Should we skip execution of the next instruction? */
  bool skipToLabel;	     /**< Should we skip forward until we find a label? */
  uint8_t *eol;		     /**< Current statement end-of-line buffer pointer. */
  uint8_t *bol;		     /**< Current statement beginning-of-line buffer pointer. */
  uint32_t bytesRemaining;   /**< Number of bytes remaining in the instruction buffer. */
  int rval;		     /**< Return value from instruction dispatch. */
  int parseRet;		     /**< Parser return value. */
  char skipLabel[MAXLABELSIZE];	/**< Label to skip forward to if skipToLabel is true. */
  uint32_t longOpTimeout;	/**< Long operation timeout in nanoseconds. */
  void *timeStarted;		/**< Time of last long operation start. Opaque. Target dependent */
  void *extraData;
  bool noTransactions;       /** Should we ever do RMW collapsing */
  bool transactionalCandidate;  /** For RMW write collapsing. This instruction is a candidate */
  bool transactionActive;       /** We're currently in the middle of collapsing a series of writes. */
  uint32_t transactionAddress;  /** The memory address that the transaction is active for. */
  uint32_t transactionValue;    /** The current write value */
} machineState;


// ----------------------------------------------------------------
// PUBLIC API definition
// ----------------------------------------------------------------

int configVMexecuteBuf(uint8_t * buffer, uint32_t buflen,
				      machineState * configVM,
				      uint32_t baseReg,
              void *extraData,
              int argc, ...);

// ----------------------------------------------------------------
// PRIVATE API definition -- may be used by TRAP extensions
// ----------------------------------------------------------------

int stack_push(machineState * vm, uint8_t * value);
int stack_pop(machineState * vm, uint8_t ** value);
int retrieveStabValue(machineState * vm, char *ident, Value *v);
void storeStabValue(machineState * vm, char *ident, Value * v);
int operandGetValue(machineState * vm, Operand * op);
int operandStoreValue(machineState * vm, Operand * op);
int updateStat(machineState * vm, Value * v);
int doMOV(machineState * vm, Instruction * inst);
int doSWPVM(machineState * vm, Instruction * inst);
int doSWPVS(machineState * vm, Instruction * inst);
int doSLEEP(machineState * vm, Instruction * inst);
int doWAITBITS(machineState * vm, Instruction * inst);
int doCMP(machineState * vm, Instruction * inst);
int doJMP(machineState * vm, Instruction * inst);
int doJMPN(machineState * vm, Instruction * inst);
int doJMPEQ(machineState * vm, Instruction * inst);
int doJMPO(machineState * vm, Instruction * inst);
int doJSR(machineState * vm, Instruction * inst);
int doHALT(machineState * vm, Instruction * inst);
int doISZ(machineState * vm, Instruction * inst);
int doDSZ(machineState * vm, Instruction * inst);
int doADD(machineState * vm, Instruction * inst);
int doSUB(machineState * vm, Instruction * inst);
int doLSL(machineState * vm, Instruction * inst);
int doLSR(machineState * vm, Instruction * inst);
int doAND(machineState * vm, Instruction * inst);
int doOR(machineState * vm, Instruction * inst);
int doINV(machineState * vm, Instruction * inst);
int doXOR(machineState * vm, Instruction * inst);
int doJNE(machineState * vm, Instruction * inst);
int doJGT(machineState * vm, Instruction * inst);
int doJLT(machineState * vm, Instruction * inst);
int doNULL(machineState * vm, Instruction * inst);
int doRTS(machineState * vm, Instruction * inst);
int doSTMO(machineState * vm, Instruction * inst);
int doJTMO(machineState * vm, Instruction * inst);
int doTRAP(machineState * vm, Instruction * inst);
int doSYNC(machineState * vm, Instruction * inst);
int doOPTIMIZE(machineState * vm, Instruction * inst);
int dispatch(machineState * vm);

#endif				//_CONFIGVM_INCLUDED
