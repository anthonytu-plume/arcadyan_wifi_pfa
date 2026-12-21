/***************************************************************************
*    <:copyright-BRCM:2000:proprietary:voice
*    
*       Copyright (c) 2000 Broadcom 
*       All Rights Reserved
*    
*     This program is the proprietary software of Broadcom and/or its
*     licensors, and may only be used, duplicated, modified or distributed pursuant
*     to the terms and conditions of a separate, written license agreement executed
*     between you and Broadcom (an "Authorized License").  Except as set forth in
*     an Authorized License, Broadcom grants no license (express or implied), right
*     to use, or waiver of any kind with respect to the Software, and Broadcom
*     expressly reserves all rights in and to the Software and all intellectual
*     property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*     NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*     BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
*    
*     Except as expressly set forth in the Authorized License,
*    
*     1. This program, including its structure, sequence and organization,
*        constitutes the valuable trade secrets of Broadcom, and you shall use
*        all reasonable efforts to protect the confidentiality thereof, and to
*        use this information only in connection with your use of Broadcom
*        integrated circuit products.
*    
*     2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*        AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*        WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*        RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*        ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*        FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*        COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*        TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*        PERFORMANCE OF THE SOFTWARE.
*    
*     3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*        ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*        INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*        WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*        IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*        OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*        SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*        SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*        LIMITED REMEDY.
*    :>
****************************************************************************
*
*    Description:
*
*      Generic opcodes.
*
****************************************************************************/

#ifndef HAPI_OPCODE_H
#define HAPI_OPCODE_H

/* ---- Include Files ---------------------------------------- */
#ifndef HAPI_TYPES_H
#include <hapi_types.h>                   /* Hausware environment definitions */
#endif
#ifndef HAPIGDEF_H
#include <hapigdef.h>                  /* Hausware API Global definitions */
#endif
#ifndef HAPIIDS_H
#include <hapiids.h>
#endif

/* ---- Constants and Types ---------------------------------- */
/*
** each opcode contains the following information:
**
**   15   14   13   12   11   10    9    8    7    6    5    4    3    2    1    0
** +----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+
** |Reserved |    |    |    |    |    |    |Std | Evt|    |    |    |    |    |    |
** +----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+
** |         |     Service ID              |  1 | 1/0| Message opcode(srv specific)|
** +---------+-----------------------------+---------------------------------------+
**
**  Std:  1 = Standard Fixed size message (op1 and op2 and values)
**        0 = Extended data message - see (op1 = length, op2 = *bufp )
**  Evt:  1 = Asynchronous Event
**        0 = Command/Response to a command
*/

/*
** 0x00-0x2f      Service-specific commands (overlapped with other services)
** 0x30-0x3f      Generic commands (non-overlapped)
** 0x40-0x6f      Service-specific events (overlapped with other services)
** 0x70-0x7f      Generic events (non-overlapped)
**
*/
/* Opcode Range Conventions */
#define HAPI_CMD_BASE            0x0000u
#define HAPI_GENERIC_CMD_BASE    0x0030u
#define HAPI_EVT_BASE            0x0040u        /* EVT or RSP types */
#define HAPI_GENERIC_EVT_BASE    0x0070u        /* EVT or RSP types */

#define HAPI_OPCODE_SRVID_MASK   0xff00u
#define HAPI_OPCODE_EVT_MASK     0x0040u
#define HAPI_OPCODE_STD_MASK     0x0080u
#define HAPI_OPCODE_EXT_MASK     0x0000u
#define HAPI_OPCODE_OPC_MASK     0x003fu

#define HAPI_OPCODE_IS_STD(header)     (header & HAPI_OPCODE_STD_MASK)
#define HAPI_OPCODE_IS_EXT(header)     (!(HAPI_OPCODE_IS_STD(header)))

#define HAPI_OPCODE_GET_OPC(header)    (header & HAPI_OPCODE_OPC_MASK)

/* Macros to put service id in upper byte with std/ext or unknown format */

/* Use this for generic cmds/evts - hap_codes.h specifies the STD/EXT bit. */
#define HSF_MKHDR(srvid, opcode)     ((srvid << 8) + opcode)

/* Use this for non-generic cmds/evts */
#define HSF_MKCMD_STD(srvid, opcode) (HAPI_OPCODE_STD_MASK + HSF_MKHDR(srvid, HAPI_CMD_BASE + opcode))
#define HSF_MKCMD_EXT(srvid, opcode) (HAPI_OPCODE_EXT_MASK + HSF_MKHDR(srvid, HAPI_CMD_BASE + opcode))
#define HSF_MKRSP_STD(command)       (command | HAPI_OPCODE_STD_MASK)
#define HSF_MKRSP_EXT(command)       (command &~ HAPI_OPCODE_STD_MASK)
#define HSF_MKEVT_STD(srvid, opcode) (HAPI_OPCODE_STD_MASK + HSF_MKHDR(srvid, HAPI_EVT_BASE + opcode))
#define HSF_MKEVT_EXT(srvid, opcode) (HAPI_OPCODE_EXT_MASK + HSF_MKHDR(srvid, HAPI_EVT_BASE + opcode))



/*
** Define a structure suitable for extracting srvid.
*/
typedef struct
{
   HAPI_UINT16 srvid;
   HAPI_UINT16 reserved; /* remove when compiler support 16-bit aligned structures */
   HAPI_UINT16 buf[1];
}
HAPI_SRVID_HDR;

/*
** Define a structure suitable for declaring REGS, STATS, or STATE prepended by srvid.
** Note that the reserved field is required because the compiler starts structures
** on 32-bit boundaries, and without the reserved field, a host which doesn't do
** the same will get misaligned.
** Example: HAPI_SRVID_STRUCT(PTE_REGS, regs)
*/
#define HAPI_SRVID_STRUCT(name, member) \
                                        typedef struct \
                                        { \
                                        HAPI_UINT16 srvid; \
                                        HAPI_UINT16 reserved; /* remove when compiler support 16-bit aligned structures */ \
                                        HAPI_##name member; \
                                        } \
                                        HAPI_##name##_SRVID;

/***************************************************************************
**        SERVICE COMMANDS
****************************************************************************/

#define HAPI_OPC_ENABLE_CMD          (HAPI_OPCODE_STD_MASK + HAPI_GENERIC_CMD_BASE + 0)  /* enable/disable ecan */
      /* OP1: enable=1, disable=0 */
      /* OP2: reserved = 0 */

#define HAPI_OPC_GETREGS_CMD         (HAPI_OPCODE_STD_MASK + HAPI_GENERIC_CMD_BASE + 1)
      /* OP1: reserved = 0 */
      /* OP2: reserved = 0 */

#define HAPI_OPC_SETREGS_CMD         (HAPI_OPCODE_EXT_MASK + HAPI_GENERIC_CMD_BASE + 2)
      /* OP1: length */
      /* OP2: regp */

#define HAPI_OPC_RESETREGS_CMD       (HAPI_OPCODE_EXT_MASK + HAPI_GENERIC_CMD_BASE + 3)
      /* OP1: length */
      /* OP2: regp */

#define HAPI_OPC_SETREG1_CMD         (HAPI_OPCODE_STD_MASK + HAPI_GENERIC_CMD_BASE + 4)
      /* OP1: offset  i.e. use offsetof(STRUCT,member) macro */
      /* OP2: value (HAPI_UINT16 only) */

#define HAPI_OPC_GETSTATS_CMD        (HAPI_OPCODE_STD_MASK + HAPI_GENERIC_CMD_BASE + 5)
      /* OP1: 0 = accumulate ( don't clear next frame time) */
      /*      1 = clear stats next frame time */
      /* OP2: reserved = 0 */

#define HAPI_OPC_GETSTATE_CMD        (HAPI_OPCODE_STD_MASK + HAPI_GENERIC_CMD_BASE + 6)
      /* OP1: reserved = 0 */
      /* OP2: reserved = 0 */
/*
 * NET is telling service that a register has changed and must act accordingly.
 * e.g. error checking, reconfiguration.
 */
#define HAPI_OPC_REG_UPDATE_CMD      (HAPI_OPCODE_STD_MASK + HAPI_GENERIC_CMD_BASE + 7)
      /* OP1: enable=1, disable=0 */
      /* OP2: reserved = 0 */

/*
 * NET is telling service to reset its statistics.
 */
#define HAPI_OPC_RESET_STATS_CMD     (HAPI_OPCODE_STD_MASK + HAPI_GENERIC_CMD_BASE + 8)
      /* OP1: reserved = 0 */
      /* OP2: reserved = 0 */

#define HAPI_OPC_SYNC_UP_CMD         (HAPI_OPCODE_STD_MASK + HAPI_GENERIC_CMD_BASE + 9)
      /* OP1: vhdhandle */
      /* OP2: reserved = 0 */

#define HAPI_OPC_STACK_SWITCH_CMD    (HAPI_OPCODE_STD_MASK + HAPI_GENERIC_CMD_BASE + 10)
      /* OP1: vhdhandle */
      /* OP2: reserved = 0 */

/***************************************************************************
**        SERVICE COMMAND RESPONSES
****************************************************************************/

#define HAPI_OPC_GETREGS_RSP     (HSF_MKRSP_EXT(HAPI_OPC_GETREGS_CMD))
      /* OP1: length */
      /* OP2: regp */

#define HAPI_OPC_GETSTATS_RSP    (HSF_MKRSP_EXT(HAPI_OPC_GETSTATS_CMD))
      /* OP1: length */
      /* OP2: statsp */

#define HAPI_OPC_GETSTATE_RSP    (HSF_MKRSP_EXT(HAPI_OPC_GETSTATE_CMD))
      /* OP1: length */
      /* OP2: statep */

#define HAPI_OPC_SYNC_UP_EVT      (HAPI_OPCODE_STD_MASK + HAPI_GENERIC_EVT_BASE + 0)
      /* OP1: vhdhandle */
      /* OP2: reserved = 0 */
#define HAPI_OPC_STACK_SWITCH_EVT (HAPI_OPCODE_STD_MASK + HAPI_GENERIC_EVT_BASE + 1)
      /* OP1: vhdhandle */
      /* OP2: reserved = 0 */
/* ---- Variable Externs ------------------------------------- */
/* ---- Function Prototypes ---------------------------------- */

#endif  /* HAPI_OPCODE_H */
