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
****************************************************************************/
#ifndef HSF_MSG_H                        /* support nested includes */
#define HSF_MSG_H

#include <hapi_opcode.h>

/*************************************************************************
**             HSF Messaging interface structures                      **
*************************************************************************/

typedef struct
{
   /*
   ** Message header contains following information:
   **
   **   15   14   13   12   11   10    9    8    7    6    5    4    3    2    1    0
   ** +----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+
   ** |Reserved |    |    |    |    |    |    |Std | Evt|    |    |    |    |    |    |
   ** +----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+
   ** |         |     Service ID              |  1 | 1/0| Message opcode(srv specific)|
   ** +---------+-----------------------------+---------------------------------------+
   **
   **  Std:  1 = Standard Fixed size message (op1 and op2 and values)
   **        0 = Extended data message - see HSFMSGEXT(op1 = length, op2 = *bufp )
   **  Evt:  1 = Asynchronous Event
   **        0 = Command/Response to a command
   */
   HAPI_UINT16 header;
   HAPI_UINT16 op1;     /* fixed values used instead of variable size buffer */
   HAPI_UINT16 op2;     /* fixed values used instead of variable size buffer */
} HSFMSGSTD;

typedef struct
{
   /*
   ** Message header contains following information:
   **
   **   15   14   13   12   11   10    9    8    7    6    5    4    3    2    1    0
   ** +----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+
   ** |Reserved |    |    |    |    |    |    |Std | Evt|    |    |    |    |    |    |
   ** +----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+
   ** |         |     Service ID              |  0 | 1/0| Message opcode(srv specific)|
   ** +---------+-----------------------------+---------------------------------------+
   **
   **  Std:  1 = Standard Fixed size message (op1 and op2 and values)
   **        0 = Extended data message - see HSFMSGEXT(op1 = length, op2 = *bufp )
   **  Evt:  1 = Asynchronous Event
   **        0 = Command/Response to a command
   */
   HAPI_UINT16 header;
   HAPI_UINT16 length;  /* length(in bytes) of data pointed to by bufp */
   void   *bufp;   /* pointer to a variable length buffer */
} HSFMSGEXT;

typedef union
{
   HSFMSGSTD std;
   HSFMSGEXT ext;

} HSFMSG;

#define HSFSTD_MASK     HAPI_OPCODE_STD_MASK
#define HSFEXT_MASK     HAPI_OPCODE_EXT_MASK
#define HSFSRV_MASK     HAPI_OPCODE_SRVID_MASK
#define HSFEVT_MASK     HAPI_OPCODE_EVT_MASK

#define HSF_IS_STD(header)          (header & HSFSTD_MASK)
#define HSF_IS_EXT(header)          (!(HSF_IS_STD(header)))
#define HSF_IS_EVT(header)          (header & HSFEVT_MASK)

/*
** These macros work in the following types.
** HSFMSG.std.header
** HSZCMD.hsxcmd
** LDX_ExternalSubMsg.header
*/
#define HSFMKSRVID(srvid)           (srvid << 8)
#define HSFGETSRVID(header)         ((HAPISRVID)((header) >> 8))
#define HSFCLRSRVID(header)         (header & (~HSFSRV_MASK))


#endif
