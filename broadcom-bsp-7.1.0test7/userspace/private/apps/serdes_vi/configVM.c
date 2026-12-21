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

//#define TRACE_PRINT 1
#include "configVM.h"
#include "portErrors.h"
#include "portHW.h"
#include <stdlib.h>
#include <errno.h>
#include <ctype.h>
#include <stdarg.h>
#include "configVM_parse.tab.h"
#include "configVM_parse.yy.h"
#include "symTable.h"


#ifdef NO_HOOKS
#define HOOK_CALL(HOOK_NAME, VM)
#else
#define HOOK_CALL(HOOK_NAME, VM) do { if ((VM)->hookTable != NULL) {    \
      if ((VM)->hookTable[HOOK_NAME] != NULL) {                         \
        (*((VM)->hookTable[HOOK_NAME]))((void *)(VM));                  \
      }                                                                 \
    }                                                                   \
  } while(0)
#endif

void flush_transaction(machineState *vm);

/* Run the configuration VM with VM state in provided storage.
 * argc is number of arguments, va_args are Value *
 *
 */
int configVMexecuteBuf(uint8_t * buffer, uint32_t buflen,
		       machineState * configVM, uint32_t baseReg,
                       void *extraData,
                       int argc, ...)
{
  yyscan_t scanner;
  bool run = true;
  YY_BUFFER_STATE bufstate;
  va_list argp;
  Value argcount = Value_init_default;

  yydebug = 0;

  if (baseReg) {
    configVM->BASE_ADDR = baseReg;
  }
  configVM->STATUS = 0;
  configVM->bytesRemaining = buflen;
  configVM->bol = buffer;
  configVM->extraData=extraData;
  configVM->noTransactions=true;

  //Always define the __ARGC var
  if (argc >= 0) {
    argcount.value=argc;
    stabSet("__ARGC", configVM, &argcount);
  }

  //If we have arguments, preload them in the symbol table as __ARG0, __ARG1, __ARG2 ....
  if (argc>0) {
    va_start(argp, argc);
    for (int j=0; j<argc; j++) {
      Value *argument = va_arg(argp, Value *);
      char varname[8];
      snprintf(varname, 8, "__ARG%d", j % 100);
      stabSet(varname, configVM, argument);
    }
    va_end(argp);
  }


  HOOK_CALL(HOOK_MACHINE_START, configVM);

  yylex_init(&scanner);		//calls yyalloc (malloc)
  while (run) {
    bzero(&(configVM->currentInstr), sizeof(Instruction));

    configVM->eol = (uint8_t *)memchr(configVM->bol, '\n', configVM->bytesRemaining);
    if (configVM->eol == NULL) {
      configVM->eol = buffer + buflen;
    }
    if ((size_t)(configVM->eol - configVM->bol) >= sizeof(configVM->line)) {
      yylex_destroy(scanner);
      return (-1);
    }
    bufstate = yy_scan_bytes((char *) configVM->bol, configVM->eol - configVM->bol, scanner);	//use the buffer. makes a copy!
    strncpy(configVM->line, (char *) configVM->bol,
	    configVM->eol - configVM->bol);
    configVM->line[configVM->eol - configVM->bol] = 0;
    //printf("Scanning %s\n", configVM->line);

    configVM->curbuf = configVM->bol;
    HOOK_CALL(HOOK_PRE_PARSE, configVM);
    configVM->parseRet = yyparse(configVM, scanner);
    if (configVM->parseRet != 0) {
      yylex_destroy(scanner);
      return (-1);
    }
    yy_delete_buffer(bufstate, scanner);

    if (configVM->skip || configVM->skipToLabel) {
      configVM->skip = false;
      configVM->rval = DISPATCH_OK;
      if (configVM->skipToLabel) {
	if (configVM->currentInstr.has_label
	    && (0 ==
		strncmp(configVM->skipLabel, configVM->currentInstr.label,
			MAXLABELSIZE))) {
	  configVM->skipToLabel = false;
          HOOK_CALL(HOOK_PRE_DISPATCH,configVM);
	  configVM->rval = dispatch(configVM);
          HOOK_CALL(HOOK_POST_DISPATCH,configVM);
	}
      }
    } else {
      HOOK_CALL(HOOK_PRE_DISPATCH,configVM);
      configVM->rval = dispatch(configVM);
      HOOK_CALL(HOOK_POST_DISPATCH,configVM);
    }

    if (configVM->rval == DISPATCH_ERR) {
      HOOK_CALL(HOOK_MACHINE_RETURN, configVM);
      yylex_destroy(scanner);
      return (-1);
    }

    if (configVM->rval == DISPATCH_RTS) {
      //Jump back to our stacked instruction, but configVM->skip it this time
      int r = stack_pop(configVM, &(configVM->bol));
      if (r == DISPATCH_OK) {
	configVM->bytesRemaining = buflen - (configVM->bol - buffer);
	configVM->skip = true;
	continue;
      } else {
	HOOK_CALL(HOOK_MACHINE_RETURN, configVM);
        yylex_destroy(scanner);
	return (-1);
      }
    }

    if (configVM->rval == DISPATCH_SKIP) {
      configVM->skip = true;
    }

    if (configVM->rval == DISPATCH_HALT) {
      uint32_t returnval = configVM->tempValue.value;
      if (configVM->tempValue.has_mask) {
	returnval &= configVM->tempValue.mask;
      }
      flush_transaction(configVM);
      HOOK_CALL(HOOK_MACHINE_RETURN, configVM);
      yylex_destroy(scanner);
      return (returnval);
    }

    if (configVM->rval == DISPATCH_JMP) {
      if (!stabDefined(configVM->currentInstr.opA.label, configVM)) {
	strncpy(configVM->skipLabel, configVM->currentInstr.opA.label,
		MAXLABELSIZE);
	configVM->skipToLabel = true;
      } else {
	stabGet(configVM->currentInstr.opA.label, configVM,
		&(configVM->tempValue));
	configVM->bol = configVM->tempValue.bufptr;
	configVM->bytesRemaining = buflen - (configVM->bol - buffer);
	continue;
      }
    }

    configVM->bytesRemaining -= (configVM->eol - configVM->bol + 1);
    configVM->bol = configVM->eol + 1;
    if ((configVM->bytesRemaining <= 0)
	|| (configVM->eol >= (buffer + buflen)))
      run = false;
  }
  yylex_destroy(scanner);

  if (configVM->skipToLabel) { //We got here looking for jump target
    ERROR_LU(ERR_ILLEGAL_JMP,configVM->skipLabel);
    return(-1);
  } else {
#ifdef HALT_WARNING
    ERROR(ERR_FELL_OFF_END);
#endif
  }

  flush_transaction(configVM);
  HOOK_CALL(HOOK_MACHINE_RETURN, configVM);
  return (0);
}

/** Push a return location onto the VM's return stack
 *
 */
__attribute__((warn_unused_result))  inline int stack_push(machineState * vm, uint8_t * value)
{
  if (vm->stackPtr < STACKSIZE - 1) {
    vm->stackPtr++;
    vm->stack[vm->stackPtr] = value;
  } else {
    ERROR(ERR_STACK_EXHAUSTED);
    return (DISPATCH_ERR_STACK);
  }
  return (DISPATCH_OK);
}

/** Pop a return location from the VM's return stack
 *
 */
__attribute__((warn_unused_result))  inline int stack_pop(machineState * vm, uint8_t ** value)
{
  if (vm->stackPtr == 0) {
    ERROR(ERR_STACK_EMPTY);
    return (DISPATCH_ERR_STACK);
  } else {
    *value = vm->stack[vm->stackPtr];
    vm->stackPtr--;
  }
  return (DISPATCH_OK);
}

/** Get a Value from symbol table
 *
 */
__attribute__((warn_unused_result))  inline int retrieveStabValue(machineState * vm, char *ident,
                                                                  Value * v)
{
  char savstr[MAXIDENTSIZE];
  /* printf(">>>>>>>>> Itzik looking for `%s` <<<<<<<<\n", ident); */
  strncpy(savstr,ident,MAXIDENTSIZE-1);
  if (stabDefined(ident, vm)) {
    stabGet(ident, vm, v);
    return (DISPATCH_OK);
  }
  ERROR_LU(ERR_UNDEFINED_VAR,savstr);
  return (DISPATCH_ERR);
}

/** Put a Value into symbol table
 *
 */
inline void storeStabValue(machineState * vm, char *ident,
                           Value * v)
{
  stabSet(ident, vm, v);
  return;
}

static uint32_t transactional_mem_read32(machineState *vm, uint32_t address)
{
  uint32_t val;
  //printf("trans read of: 0x%x\n",address);
  if (!vm->noTransactions) {
    if (vm->transactionalCandidate) {
      if (vm->transactionActive) {
        if (address != vm->transactionAddress) {
          //flush and read-fill cache
          flush_transaction(vm);
          val=port_mem_read32(vm,address);
          vm->transactionAddress=address;
          vm->transactionValue=val;
          vm->transactionActive=true;
          return(val);
        } else { //Address is cache address
          //return straight from cache
          return(vm->transactionValue);
        }
      } else {
        //Transactional candidate, but first instr (not active)
        val=port_mem_read32(vm,address);
        vm->transactionAddress=address;
        vm->transactionValue=val;
        vm->transactionActive=true;
        return(val);
      }
    }
    //not a transactional candidate
    if (vm->transactionActive) {
      //flush, then read and return
      flush_transaction(vm);
    }
    //read and return
    val=port_mem_read32(vm,address);
    return(val);
  }
  return(port_mem_read32(vm,address));
}

static void transactional_mem_write32(machineState *vm, uint32_t address, uint32_t data)
{
  //printf("trans write of: 0x%x->0x%x\n",data,address);
  if (!vm->noTransactions) {
    if (vm->transactionalCandidate) {
      if (vm->transactionActive && vm->transactionAddress==address) {
        vm->transactionValue=data;
        return;
      }
      if (vm->transactionActive && vm->transactionAddress!=address) {
        flush_transaction(vm);
        vm->transactionAddress=address;
        vm->transactionValue=data;
        vm->transactionActive=true;
        return;
      }
    } else {
      if (vm->transactionActive) {
        flush_transaction(vm);
        //Fall through to write
      }
    }
  }
  port_mem_write32(vm,address,data);
  return;
}

void flush_transaction(machineState *vm)
{
  //printf("trans flush\n");
  if (!vm->noTransactions) {
    if (vm->transactionActive) {
      port_mem_write32(vm,vm->transactionAddress,vm->transactionValue);
      vm->transactionActive=false;
    }
  }
  return;
}

/** Load an operand into VM's temporary value
 *
 */
__attribute__((warn_unused_result))  int operandGetValue(machineState * vm, Operand * op)
{
  bzero(&(vm->tempValue), sizeof(Value));

  //Register
  if (op->opmode == OprMode_SR) {
    int reg = op->opvalue.value;
    if (reg < 0 || reg > 15) {
      ERROR(ERR_REG_RANGE);
      return (-1);
    }
    vm->tempValue = vm->scratchpad[reg];
    return (DISPATCH_OK);
  }
  //Register indirect. Mask indicates field in memory transaction
  if (op->opmode == OprMode_IR) {
    int reg = op->opvalue.value;
    if (reg < 0 || reg > 15) {
      ERROR(ERR_REG_RANGE);
      return (-1);
    }
    uint32_t address = vm->scratchpad[reg].value + vm->BASE_ADDR;
    uint32_t value = transactional_mem_read32(vm,address);
    if (vm->scratchpad[reg].has_mask) {
      if (vm->tempValue.shift_dir == ShiftDir_Left) {	//Shift the mask left and apply
	value =
          value & (vm->scratchpad[reg].mask) << vm->tempValue.shift_cnt;
	value = value >> vm->tempValue.shift_cnt;	//right justify the value
      } else {
	value = value & vm->scratchpad[reg].mask;
      }
      vm->tempValue.has_mask = 1;	// Copy mask in case we need it later
      vm->tempValue.mask = vm->scratchpad[reg].mask;
      vm->tempValue.shift_dir = vm->scratchpad[reg].shift_dir;
      vm->tempValue.shift_cnt = vm->scratchpad[reg].shift_cnt;
    }
    vm->tempValue.value = value;
    return (DISPATCH_OK);
  }
  //Immediate
  if (op->opmode == OprMode_I) {
    if (!op->opvalue.is_ident) {
      vm->tempValue = op->opvalue;
    } else {
      if (retrieveStabValue(vm, op->opvalue.ident, &(vm->tempValue))) {
	return (DISPATCH_ERR);
      }
    }
    return (DISPATCH_OK);
  }
  //Memory
  if (op->opmode == OprMode_M) {
    if (op->opvalue.is_ident) {
      if (retrieveStabValue(vm, op->opvalue.ident, &(vm->tempValue))) {
	return (DISPATCH_ERR);
      }
      op->opvalue = vm->tempValue;	//replace Ident with it's value and continue
    }
    uint32_t address = op->opvalue.value + vm->BASE_ADDR;
    uint32_t value = transactional_mem_read32(vm,address);
    if (op->opvalue.has_mask) {
      if (op->opvalue.shift_dir == ShiftDir_Left) {	//Shift the mask left and apply
	value = value & ((op->opvalue.mask) << op->opvalue.shift_cnt);
	value = value >> op->opvalue.shift_cnt;	//right justify the value
      } else {
	value = value & op->opvalue.mask;
      }
      vm->tempValue.has_mask = 1;	// Copy mask in case we need it later
      vm->tempValue.mask = op->opvalue.mask;
      vm->tempValue.shift_dir = op->opvalue.shift_dir;
      vm->tempValue.shift_cnt = op->opvalue.shift_cnt;
    }
    vm->tempValue.value = value;
    return (DISPATCH_OK);
  }
  return (DISPATCH_OK);
}

/** Store VM's temporary value into (or as directed by) operand
 *
 */
__attribute__((warn_unused_result))  int operandStoreValue(machineState * vm, Operand * op)
{
  Value addrV;
  //Register
  if (op->opmode == OprMode_SR) {
    int reg = op->opvalue.value;
    if (reg < 0 || reg > 15) {
      ERROR(ERR_REG_RANGE);
      return (DISPATCH_ERR);
    }

    vm->scratchpad[reg] = vm->tempValue;
    return (DISPATCH_OK);
  }
  //Register indirect, mask indicates field operation on memory
  if (op->opmode == OprMode_IR) {
    int reg = op->opvalue.value;
    if (reg < 0 || reg > 15) {
      ERROR(ERR_REG_RANGE);
      return (DISPATCH_ERR);
    }

    op->opvalue = vm->scratchpad[reg];
    op->opmode = OprMode_M;
    //continue on to OprMode_M
  }
  //Immediate destination is nonsense
  if (op->opmode == OprMode_I) {
    if (op->opvalue.is_ident) {
      storeStabValue(vm, op->opvalue.ident, &(vm->tempValue));
    } else {
      ERROR(ERR_IMM_READONLY);
      return (DISPATCH_ERR);
    }
  }
  //Memory ... write tempValue to address spec'd by operand
  if (op->opmode == OprMode_M) {
    if (op->opvalue.is_ident) {	//Get the operand from symbol table
      if (retrieveStabValue(vm, op->opvalue.ident, &addrV)) {
	return (DISPATCH_ERR);
      }
      op->opvalue = addrV;
    }
    uint32_t address = op->opvalue.value + vm->BASE_ADDR;
    //Mask and shift on the destination has priority, but,
    //If there's no mask/shift on the dest but there IS on
    //source then use it.
    if (vm->tempValue.has_mask && !op->opvalue.has_mask) {
      op->opvalue.mask = vm->tempValue.mask;
      op->opvalue.has_mask = true;
      op->opvalue.shift_cnt = vm->tempValue.shift_cnt;
      op->opvalue.shift_dir = vm->tempValue.shift_dir;
    }

    if (op->opvalue.has_mask) {	//RMW
      uint32_t value = transactional_mem_read32(vm,address);
      if (op->opvalue.shift_dir == ShiftDir_Left) {	//shift up value and mask
	vm->tempValue.value = vm->tempValue.value << op->opvalue.shift_cnt;
	op->opvalue.mask = op->opvalue.mask << op->opvalue.shift_cnt;
      }
      value = value & ~(op->opvalue.mask);
      value |= (vm->tempValue.value & op->opvalue.mask);
      transactional_mem_write32(vm, address, value);
    } else {			//Just whole word write
      port_mem_write32(vm, address, vm->tempValue.value);
    }
    return (DISPATCH_OK);
  }
  return (DISPATCH_OK);
}


/** Update VM's status word. Compare against 0.
 *
 */
int updateStat(machineState * vm, Value * v)
{
  if (v->value == 0) {
    vm->STATUS |= STAT_ZERO | STAT_EQUAL;
  }
  if (v->value > 0) {
    vm->STATUS |= STAT_GT;
  }
  if ((int32_t) v->value < 0) {
    vm->STATUS |= STAT_NEGATIVE | STAT_LT;
  }
  return (DISPATCH_OK);
}

/** MOV instruction. Move value from OpA to OpB.
 *
 */
__attribute__((warn_unused_result)) int doMOV(machineState * vm, Instruction * inst)
{
  vm->STATUS = 0;
  if (inst->has_opA && inst->has_opB) {
    if (operandGetValue(vm, &(inst->opA))) return(DISPATCH_ERR);
    if (operandStoreValue(vm, &(inst->opB))) return(DISPATCH_ERR);
    updateStat(vm, &(vm->tempValue));
  } else {
    ERROR(ERR_OP_ERR);
    return (DISPATCH_ERR);
  }
  return (DISPATCH_OK);
}

/** SWPVM instruction. Swap mask and value for OpA
 *
 */
__attribute__((warn_unused_result))  int doSWPVM(machineState * vm, Instruction * inst)
{
  vm->STATUS = 0;
  if (inst->has_opA && !inst->has_opB) {
    if (inst->opA.opmode == OprMode_M) {
      ERROR(ERR_OP_ERR);
      return(DISPATCH_ERR);
    }
    if (operandGetValue(vm, &(inst->opA))) return(DISPATCH_ERR);
    uint32_t t = vm->tempValue.value;
    vm->tempValue.value = vm->tempValue.mask;
    vm->tempValue.mask = t;
    if (t == 0 || t == 0xffffffff) {
      vm->tempValue.has_mask=false;
    }
    if (operandStoreValue(vm, &(inst->opA))) return(DISPATCH_ERR);
    updateStat(vm, &(vm->tempValue));
  } else {
    ERROR(ERR_OP_ERR);
    return (DISPATCH_ERR);
  }
  return (DISPATCH_OK);
}

/** SWPVS instruction. Swap shift_cnt and value for OpA
 *
 */
__attribute__((warn_unused_result))  int doSWPVS(machineState * vm, Instruction * inst)
{
  vm->STATUS = 0;
  if (inst->has_opA && !inst->has_opB) {
    if (inst->opA.opmode == OprMode_M) {
      ERROR(ERR_OP_ERR);
      return(DISPATCH_ERR);
    }
    if (operandGetValue(vm, &(inst->opA))) return(DISPATCH_ERR);
    uint32_t t = vm->tempValue.value;
    vm->tempValue.value = vm->tempValue.shift_cnt;
    vm->tempValue.shift_cnt = t;
    if (t) {
      vm->tempValue.shift_dir = ShiftDir_Left;
    } else {
      vm->tempValue.shift_dir = ShiftDir_None;
    }
    if (operandStoreValue(vm, &(inst->opA))) return(DISPATCH_ERR);
    updateStat(vm, &(vm->tempValue));
  } else {
    ERROR(ERR_OP_ERR);
    return (DISPATCH_ERR);
  }
  return (DISPATCH_OK);
}

/** SLEEP instruction. Sleep OpA nanoseconds.
 *
 */
__attribute__((warn_unused_result))  int doSLEEP(machineState * vm, Instruction * inst)
{
  vm->STATUS = 0;
  if (inst->has_opA && !(inst->has_opB)) {
    if (operandGetValue(vm, &(inst->opA))) return(DISPATCH_ERR);
    port_nanosleep(vm, vm->tempValue.value);
  } else {
    ERROR(ERR_OP_ERR);
    return (DISPATCH_ERR);
  }
  return (DISPATCH_OK);
}

/** WAITBITS instruction. Wait for opA to equal opB. Use for bit or field testing.
 *
 */
#ifdef __clang__
#define NO_OPT __attribute__((optnone))
#else
#define NO_OPT __attribute__((optimize("O0")))
#endif

__attribute__((warn_unused_result)) NO_OPT int doWAITBITS(machineState * vm, Instruction * inst)
{
  Value myOp;
  int tmo = 0;
  vm->STATUS = 0;
  if (inst->has_opA && inst->has_opB) {
    port_markTimeStart(vm);
    do {
      port_nanosleep(vm,1000); //1us
      if (operandGetValue(vm, &(inst->opA))) return(DISPATCH_ERR);
      myOp = vm->tempValue;
      if (operandGetValue(vm, &(inst->opB))) return(DISPATCH_ERR);
      __sync_synchronize();
      tmo = port_checkForTimeout(vm);
      if (tmo) {
	vm->STATUS |= STAT_TMO;
	return (DISPATCH_OK);
      }
    } while (!(vm->tempValue.value == myOp.value));
  } else {
    ERROR(ERR_OP_ERR);
    return (DISPATCH_ERR);
  }
  return (DISPATCH_OK);
}
//#pragma GCC pop_options

/** CMP instruction. Compare opA and opB
 *
 */
__attribute__((warn_unused_result))  int doCMP(machineState * vm, Instruction * inst)
{
  vm->STATUS = 0;
  if (inst->has_opA && inst->has_opB) {
    Value temp;
    if (operandGetValue(vm, &(inst->opA))) return(DISPATCH_ERR);
    temp = vm->tempValue;
    if (operandGetValue(vm, &(inst->opB))) return(DISPATCH_ERR);
    if (temp.value == vm->tempValue.value) {
      vm->STATUS |= STAT_EQUAL;
    }
    if ((int32_t) temp.value < (int32_t) vm->tempValue.value) {
      vm->STATUS |= STAT_LT;
    }
    if ((int32_t) temp.value > (int32_t) vm->tempValue.value) {
      vm->STATUS |= STAT_GT;
    }
  } else {
    ERROR(ERR_OP_ERR);
    return (DISPATCH_ERR);
  }
  return (DISPATCH_OK);
}

/** JMP instruction. Unconditional jump to label.
 *
 */
__attribute__((warn_unused_result))  int doJMP(machineState * vm, Instruction * inst)
{
  vm->STATUS = 0;
  if (inst->has_opA && !inst->has_opB) {
    return (DISPATCH_JMP);
  } else {
    ERROR(ERR_OP_ERR);
    return (DISPATCH_ERR);
  }

  return (DISPATCH_OK);
}

/** JMPN instruction. Jump if negative.
 *
 */
__attribute__((warn_unused_result))  int doJMPN(machineState * vm, Instruction * inst)
{
  if (inst->has_opA && !inst->has_opB) {
    if (vm->STATUS & STAT_NEGATIVE) {
      return (DISPATCH_JMP);
    }
  } else {
    ERROR(ERR_OP_ERR);
    return (DISPATCH_ERR);
  }

  return (DISPATCH_OK);
}

/** JMPEQ instruction. Jump if equal.
 *
 */
__attribute__((warn_unused_result))  int doJMPEQ(machineState * vm, Instruction * inst)
{
  if (inst->has_opA && !inst->has_opB) {
    if (vm->STATUS & STAT_EQUAL) {
      return (DISPATCH_JMP);
    }
  } else {
    ERROR(ERR_OP_ERR);
    return (DISPATCH_ERR);
  }

  return (DISPATCH_OK);
}

/** JMPO instruction. Jump if overflow.
 *
 */
__attribute__((warn_unused_result))  int doJMPO(machineState * vm, Instruction * inst)
{
  if (inst->has_opA && !inst->has_opB) {
    if (vm->STATUS & STAT_OVR) {
      return (DISPATCH_JMP);
    }
  } else {
    ERROR(ERR_OP_ERR);
    return (DISPATCH_ERR);
  }

  return (DISPATCH_OK);
}

/** JSR instruction. Jump unconditionally. Stack return address.
 *
 */
__attribute__((warn_unused_result))  int doJSR(machineState * vm, Instruction * inst)
{
  if (inst->has_opA && !inst->has_opB) {
    if (stack_push(vm, vm->curbuf)) return(DISPATCH_ERR);
    return (DISPATCH_JMP);
  } else {
    ERROR(ERR_OP_ERR);
    return (DISPATCH_ERR);
  }

  return (DISPATCH_OK);
}

/** HALT instruction. Return value in opA.
 *
 */
__attribute__((warn_unused_result))  int doHALT(machineState * vm, Instruction * inst)
{
  bzero(&(vm->tempValue), sizeof(Value));
  if (inst->has_opB) {
    ERROR(ERR_OP_ERR);
    return (DISPATCH_ERR);
  }
  if (inst->has_opA) {
    if (operandGetValue(vm, &(inst->opA))) return(DISPATCH_ERR);
  }

  return (DISPATCH_HALT);
}

/** ISZ instruction. Increment and skip if zero.
 *
 */
__attribute__((warn_unused_result))  int doISZ(machineState * vm, Instruction * inst)
{
  if (inst->has_opA && !inst->has_opB) {
    if (operandGetValue(vm, &(inst->opA))) return(DISPATCH_ERR);
    vm->tempValue.value = (uint32_t) ((int32_t) vm->tempValue.value + 1);
    if (operandStoreValue(vm, &(inst->opA))) return(DISPATCH_ERR);
    if (vm->tempValue.value == 0) {
      return (DISPATCH_SKIP);
    }
  } else {
    ERROR(ERR_OP_ERR);
    return (DISPATCH_ERR);
  }

  return (DISPATCH_OK);
}

/** DSZ instruction. Decrement and skip if zero.
 *
 */
__attribute__((warn_unused_result))  int doDSZ(machineState * vm, Instruction * inst)
{
  if (inst->has_opA && !inst->has_opB) {
    if (operandGetValue(vm, &(inst->opA))) return(DISPATCH_ERR);
    vm->tempValue.value = (uint32_t) ((int32_t) vm->tempValue.value - 1);
    if (operandStoreValue(vm, &(inst->opA))) return(DISPATCH_ERR);
    if (vm->tempValue.value == 0) {
      return (DISPATCH_SKIP);
    }
  } else {
    ERROR(ERR_OP_ERR);
    return (DISPATCH_ERR);
  }

  return (DISPATCH_OK);
}

/** ADD instruction. opB = opA + opB (will set overflow)
 *
 */
__attribute__((warn_unused_result))  int doADD(machineState * vm, Instruction * inst)
{				// opB <- opB + opA
  Value temp;

  vm->STATUS = 0;
  if (inst->has_opA && inst->has_opB) {
    if (operandGetValue(vm, &(inst->opA))) return(DISPATCH_ERR);
    temp = vm->tempValue;
    if (operandGetValue(vm, &(inst->opB))) return(DISPATCH_ERR);

    //Check for overflow
    int32_t tempA = (int32_t) temp.value;
    int32_t tempB = (int32_t) vm->tempValue.value;
    if (((tempA < 0) && (tempB > (INT32_MAX - tempA))) ||
	((tempA > 0) && (tempB < (INT32_MIN - tempA)))) {
      vm->STATUS |= STAT_OVR;
    }
    int32_t sum = tempA + tempB;
    vm->tempValue.value = (uint32_t) sum;
    updateStat(vm, &(vm->tempValue));
    if (operandStoreValue(vm, &(inst->opB))) return(DISPATCH_ERR);
  } else {
    ERROR(ERR_OP_ERR);
    return (DISPATCH_ERR);
  }
  return (DISPATCH_OK);
}

/** SUB instruction. opB = opB - opA (sets overflow )
 *
 */
__attribute__((warn_unused_result))  int doSUB(machineState * vm, Instruction * inst)
{				//opB <- opB - opA
  Value temp;

  vm->STATUS = 0;
  if (inst->has_opA && inst->has_opB) {
    if (operandGetValue(vm, &(inst->opA))) return(DISPATCH_ERR);
    temp = vm->tempValue;
    if (operandGetValue(vm, &(inst->opB))) return(DISPATCH_ERR);

    //Check for overflow
    int32_t tempA = (int32_t) temp.value;
    int32_t tempB = (int32_t) vm->tempValue.value;
    if (((tempA < 0) && (tempB > (INT32_MAX + tempA))) ||
	((tempA > 0) && (tempB < (INT32_MIN + tempA)))) {
      vm->STATUS |= STAT_OVR;
    }

    vm->tempValue.value = (uint32_t) tempB - tempA;
    updateStat(vm, &(vm->tempValue));
    if (operandStoreValue(vm, &(inst->opB))) return(DISPATCH_ERR);
  } else {
    ERROR(ERR_OP_ERR);
    return (DISPATCH_ERR);
  }
  return (DISPATCH_OK);
  ERROR(ERR_NOT_IMPL);
  return (DISPATCH_OK);
}

/** ASL instruction. Arithmetic shift Left. opB = opB<<opA with overflow.
 *
 */
__attribute__((warn_unused_result))  int doLSL(machineState * vm, Instruction * inst)
{				//shift count in opA, data in opB
  uint32_t shiftCount;
  vm->STATUS = 0;

  if (inst->has_opA && inst->has_opB) {
    if (operandGetValue(vm, &(inst->opA))) return(DISPATCH_ERR);
    shiftCount = vm->tempValue.value;
    if (shiftCount > 31) {
      ERROR(ERR_RANGE_ERR);
      return (DISPATCH_ERR);
    }
    if (operandGetValue(vm, &(inst->opB))) return(DISPATCH_ERR);
    vm->tempValue.value = vm->tempValue.value << shiftCount;
    vm->tempValue.mask = vm->tempValue.mask << shiftCount;
    updateStat(vm, &(vm->tempValue));
    if (operandStoreValue(vm, &(inst->opB))) return(DISPATCH_ERR);
  } else {
    ERROR(ERR_OP_ERR);
    return (DISPATCH_ERR);
  }

  return (DISPATCH_OK);
}

/** LSR instruction. Logical shift right. opB = opB>>opA (no overflow)
 *
 */
__attribute__((warn_unused_result))  int doLSR(machineState * vm, Instruction * inst)
{
  //shift count in opA, data in opB
  uint32_t shiftCount;
  vm->STATUS = 0;

  if (inst->has_opA && inst->has_opB) {
    if (operandGetValue(vm, &(inst->opA))) return(DISPATCH_ERR);
    shiftCount = vm->tempValue.value;
    if (shiftCount > 31) {
      ERROR(ERR_RANGE_ERR);
      return (DISPATCH_ERR);
    }
    if (operandGetValue(vm, &(inst->opB))) return(DISPATCH_ERR);
    vm->tempValue.value = vm->tempValue.value >> shiftCount;
    vm->tempValue.mask = vm->tempValue.mask >> shiftCount;
    updateStat(vm, &(vm->tempValue));
    if (operandStoreValue(vm, &(inst->opB))) return(DISPATCH_ERR);
  } else {
    ERROR(ERR_OP_ERR);
    return (DISPATCH_ERR);
  }

  return (DISPATCH_OK);
}

/** AND instruction. opB = opA & opB
 *
 */
__attribute__((warn_unused_result))  int doAND(machineState * vm, Instruction * inst)
{				//opB <- opA & opB
  Value temp;
  vm->STATUS = 0;

  if (inst->has_opA && inst->has_opB) {
    if (operandGetValue(vm, &(inst->opA))) return(DISPATCH_ERR);
    temp = vm->tempValue;
    if (operandGetValue(vm, &(inst->opB))) return(DISPATCH_ERR);
    vm->tempValue.value = temp.value & vm->tempValue.value;
    updateStat(vm, &(vm->tempValue));
    if (operandStoreValue(vm, &(inst->opB))) return(DISPATCH_ERR);
  } else {
    ERROR(ERR_OP_ERR);
    return (DISPATCH_ERR);
  }
  return (DISPATCH_OK);
}

/** OR instruction. opB = opA | opB
 *
 */
__attribute__((warn_unused_result))  int doOR(machineState * vm, Instruction * inst)
{
  //opB <- opA | opB
  Value temp;
  vm->STATUS = 0;

  if (inst->has_opA && inst->has_opB) {
    if (operandGetValue(vm, &(inst->opA))) return(DISPATCH_ERR);
    temp = vm->tempValue;
    if (operandGetValue(vm, &(inst->opB))) return(DISPATCH_ERR);
    vm->tempValue.value = temp.value | vm->tempValue.value;
    updateStat(vm, &(vm->tempValue));
    if (operandStoreValue(vm, &(inst->opB))) return(DISPATCH_ERR);
  } else {
    ERROR(ERR_OP_ERR);
    return (DISPATCH_ERR);
  }
  return (DISPATCH_OK);
}

/** INV instruction. opA = ~opA
 *
 */
__attribute__((warn_unused_result))  int doINV(machineState * vm, Instruction * inst)
{
  //opA <- ~opA
  vm->STATUS = 0;

  if (inst->has_opA && !inst->has_opB) {
    if (operandGetValue(vm, &(inst->opA))) return(DISPATCH_ERR);
    vm->tempValue.value = ~vm->tempValue.value;
    updateStat(vm, &(vm->tempValue));
    if (operandStoreValue(vm, &(inst->opA))) return(DISPATCH_ERR);
  } else {
    ERROR(ERR_OP_ERR);
    return (DISPATCH_ERR);
  }
  return (DISPATCH_OK);
}

/** XOR instruction. opB = opA .xor. opB
 *
 */
__attribute__((warn_unused_result))  int doXOR(machineState * vm, Instruction * inst)
{
  //opB <- opA ^ opB
  Value temp;
  vm->STATUS = 0;

  if (inst->has_opA && inst->has_opB) {
    if (operandGetValue(vm, &(inst->opA))) return(DISPATCH_ERR);
    temp = vm->tempValue;
    if (operandGetValue(vm, &(inst->opB))) return(DISPATCH_ERR);
    vm->tempValue.value = temp.value ^ vm->tempValue.value;
    updateStat(vm, &(vm->tempValue));
    if (operandStoreValue(vm, &(inst->opB))) return(DISPATCH_ERR);
  } else {
    ERROR(ERR_OP_ERR);
    return (DISPATCH_ERR);
  }
  return (DISPATCH_OK);
}

/** JNE instruction. Jump if NOT equal.
 *
 */
__attribute__((warn_unused_result))  int doJNE(machineState * vm, Instruction * inst)
{
  if (inst->has_opA && !inst->has_opB) {
    if (!((vm->STATUS) & STAT_EQUAL)) {
      return (DISPATCH_JMP);
    }
  } else {
    ERROR(ERR_OP_ERR);
    return (DISPATCH_ERR);
  }

  return (DISPATCH_OK);
}

/** JGT instruction. Jump if greater-than.
 *
 */
__attribute__((warn_unused_result))  int doJGT(machineState * vm, Instruction * inst)
{
  if (inst->has_opA && !inst->has_opB) {
    if (((vm->STATUS) & STAT_GT)) {
      return (DISPATCH_JMP);
    }
  } else {
    ERROR(ERR_OP_ERR);
    return (DISPATCH_ERR);
  }

  return (DISPATCH_OK);
}

/** JLT instruction. Jump if less-than.
 *
 */
__attribute__((warn_unused_result))  int doJLT(machineState * vm, Instruction * inst)
{
  if (inst->has_opA && !inst->has_opB) {
    if (((vm->STATUS) & STAT_LT)) {
      return (DISPATCH_JMP);
    }
  } else {
    ERROR(ERR_OP_ERR);
    return (DISPATCH_ERR);
  }

  return (DISPATCH_OK);
}

/** Null pseudo-instruction. Do nothing, continue processing.
 *
 */
__attribute__((warn_unused_result))  int doNULL(machineState * vm, Instruction * inst)
{
  return (DISPATCH_OK);
}

/** RTS instruction. Return from subroutine.
 *
 */
__attribute__((warn_unused_result))  int doRTS(machineState * vm, Instruction * inst)
{
  if (!inst->has_opA && !inst->has_opB) {
    return (DISPATCH_RTS);
  } else {
    ERROR(ERR_OP_ERR);
    return (DISPATCH_ERR);
  }
  return (DISPATCH_OK);
}

/** SYNC instruction. Flush pending write
 *
 */
__attribute__((warn_unused_result))  int doSYNC(machineState * vm, Instruction * inst)
{
  if (!inst->has_opA && !inst->has_opB) {
    flush_transaction(vm);
    return (DISPATCH_OK);
  } else {
    ERROR(ERR_OP_ERR);
    return (DISPATCH_ERR);
  }
  return (DISPATCH_OK);
}

/** OPTIMIZE instruction. Turn on/off optimizations.
 *  Operand is bitfield. 0x1 bit is RMW optimize on/off
 */
__attribute__((warn_unused_result))  int doOPTIMIZE(machineState * vm, Instruction * inst)
{
  if (inst->has_opA && !inst->has_opB) {
    if (operandGetValue(vm, &(inst->opA))) return(DISPATCH_ERR);
    if ((vm->tempValue.value & 0x1) == 0) {
      vm->noTransactions=true;
      flush_transaction(vm);
    }
    if ((vm->tempValue.value & 0x1) == 1) {
      vm->noTransactions=false;
    }
    return (DISPATCH_OK);
  } else {
    ERROR(ERR_OP_ERR);
    return (DISPATCH_ERR);
  }
  return (DISPATCH_OK);
}


/** STMO instruction. Set long-op timeout to opA nanoseconds.
 *
 */
__attribute__((warn_unused_result))  int doSTMO(machineState * vm, Instruction * inst)
{
  if (inst->has_opA && !inst->has_opB) {
    if (operandGetValue(vm, &(inst->opA))) return(DISPATCH_ERR);
    vm->longOpTimeout = vm->tempValue.value;
  } else {
    ERROR(ERR_OP_ERR);
    return (DISPATCH_ERR);
  }
  return (DISPATCH_OK);
}


/** JTMO instruction. Jump if timeout occured.
 *
 */
__attribute__((warn_unused_result))  int doJTMO(machineState * vm, Instruction * inst)
{
  if (inst->has_opA && !inst->has_opB) {
    if (vm->STATUS & STAT_TMO) {
      return (DISPATCH_JMP);
    }
  } else {
    ERROR(ERR_OP_ERR);
    return (DISPATCH_ERR);
  }

  return (DISPATCH_OK);
}

/** TRAP instruction. Escape to native code.
 *  silently do nothing if this platform doesn't implement TRAP
 */
__attribute__((warn_unused_result)) __attribute__((weak)) int doTRAP(machineState * vm, Instruction * inst)
{
  return(DISPATCH_OK);
}

/** Instruction dispatcher. Calls the right sub to execute an instruction.
 *
 */
__attribute__((warn_unused_result))  int dispatch(machineState * vm)
{
  Instruction *inst = &(vm->currentInstr);
  typedef int OpcodeExec(machineState *, Instruction *);
  OpcodeExec *dispatchTable[_Opcode_ARRAYSIZE] = {
                                                  doNULL, doMOV,
                                                  doSLEEP, doWAITBITS,
                                                  doCMP, doJMP, doJMPN, doJMPEQ,
                                                  doJMPO, doJSR, doHALT, doISZ, doDSZ,
                                                  doADD, doSUB, doLSL, doLSR, doAND, doOR,
                                                  doINV, doXOR, doJNE, doJGT, doJLT, doRTS,
                                                  doSTMO, doJTMO, doSWPVM, doSWPVS, doTRAP,
                                                  doSYNC, doOPTIMIZE
  };

  if (inst->opcode == Opcode_MOV) { //MOV is the only transactional candidate so far
    vm->transactionalCandidate=true;
  } else {
    vm->transactionalCandidate=false;
    flush_transaction(vm);   // Flush if needed
  }

  int status = (*dispatchTable[inst->opcode]) (vm, inst);
  return (status);
}
