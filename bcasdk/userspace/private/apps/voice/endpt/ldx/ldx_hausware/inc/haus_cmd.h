/****************************************************************************
* <:copyright-BRCM:2000:proprietary:voice
* 
*    Copyright (c) 2000 Broadcom 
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
******************************************************************************
*
*  haus_cmd.h
*
*  PURPOSE:
*     Defines the structures used to define Commands and Events used
*     by the "old style" Hausware model.
*
*     These definitions were extracted from hapigdef.h so that the old and
*     new could coexist at the same time.
*
*  NOTES:
*
***************************************************************************/

#if !defined( HAUS_CMD_H )
#define  HAUS_CMD_H

#if !defined( HAPI_TYPES_H )
#  include <hapi_types.h>
#endif

/*
* A response is generated if hapiIOctl used
* No response generated if hapiAsyncIOctl used
*/
#define  HSCMDDATA               0xff00   /* standard command op1=value1, op2=value2 */
#define  HSCMDEXTDATA            0xfe00   /* extended command op1=len, op2=pointer   */

#define  HSEVTDATA               0xfb00   /* standard event op1=value1, op2=value2 */
#define  HSEVTEXTDATA            0xfa00   /* extended event op1=len, op2=pointer   */

/* obsolete but maintained for legacy. */
#define  HSCMDEXTDATA_ASYNC      HSCMDEXTDATA
#define  HSCMDEXTDATA_SYNC       HSCMDEXTDATA
#define  HSCMDRESP               HSCMDEXTDATA

typedef struct HSZCMD HSZCMD;
typedef struct HSZEVT HSZEVT;

typedef union
{
   HAPI_UINT16  val;                          /* Op2 is a value */
   void*        ref;                          /* Op2 is a pointer */

}  HSUOP2;

struct HSZCMD                         /* HAPI command interface */
{
   HAPI_UINT16 hsxdevhdl;                /* device handle */
   HAPI_UINT16 hsxcmd;                   /* command (refer to hapi_opcode.h) */
   HAPI_UINT16 hsxreqid;                 /* request ID */
   HAPI_UINT16 hsxop1;                   /* operand 1 */
   HSUOP2      hsxop2;                   /* operand 2 */
};

struct HSZEVT                         /* HAPI event interface */
{
   HAPI_UINT16 hsxdevhdl;                /* device handle */
   HAPI_UINT16 hsxevt;                   /* event (refer to hapi_opcode.h) */
   HAPI_UINT16 hsxreqid;                 /* request ID */
   HAPI_UINT16 hsxop1;                   /* operand 1 */
   HSUOP2      hsxop2;                   /* operand 2 */
};

#endif   /* HAUS_CMD_H  */

