/****************************************************************************
*
*     <:copyright-BRCM:2002:proprietary:voice
*     
*        Copyright (c) 2002 Broadcom 
*        All Rights Reserved
*     
*      This program is the proprietary software of Broadcom and/or its
*      licensors, and may only be used, duplicated, modified or distributed pursuant
*      to the terms and conditions of a separate, written license agreement executed
*      between you and Broadcom (an "Authorized License").  Except as set forth in
*      an Authorized License, Broadcom grants no license (express or implied), right
*      to use, or waiver of any kind with respect to the Software, and Broadcom
*      expressly reserves all rights in and to the Software and all intellectual
*      property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*      NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*      BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
*     
*      Except as expressly set forth in the Authorized License,
*     
*      1. This program, including its structure, sequence and organization,
*         constitutes the valuable trade secrets of Broadcom, and you shall use
*         all reasonable efforts to protect the confidentiality thereof, and to
*         use this information only in connection with your use of Broadcom
*         integrated circuit products.
*     
*      2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*         AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*         WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*         RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*         ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*         FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*         COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*         TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*         PERFORMANCE OF THE SOFTWARE.
*     
*      3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*         ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*         INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*         WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*         IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*         OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*         SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*         SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*         LIMITED REMEDY.
*     :>
*****************************************************************************
*
*  hapi_clidrx.h - HAUSWARE Definitions for CLIDRX
*
*  PURPOSE:
*
*     This file contains the CLIDRX API definitions.
*
*  NOTES:
*
****************************************************************************/

#ifndef  HAPI_CLIDRX_H
#define  HAPI_CLIDRX_H

/* ---- Include Files ---------------------------------------------------- */

#include <hapi_types.h>          /* Hausware environment.                  */
#include <hapi_net.h>            /* Net definitions                        */
#include <hapi_opcode.h>         /* Hausware generic cmds/events           */

/* ---- Constants and Types ---------------------------------------------- */

/*
 * CLID RX Commands
 */
#define HAPI_CLIDRX_ENABLE_CMD     (HSF_MKHDR(HAPI_CLIDRX_SRV, HAPI_OPC_ENABLE_CMD))
#define HAPI_CLIDRX_SETREGS_CMD    (HSF_MKHDR(HAPI_CLIDRX_SRV, HAPI_OPC_SETREGS_CMD))
#define HAPI_CLIDRX_SETREG1_CMD    (HSF_MKHDR(HAPI_CLIDRX_SRV, HAPI_OPC_SETREG1_CMD))

/*
 * CLID RX Responses
 */
#define HAPI_CLIDRX_ENABLE_RSP     (HSF_MKRSP_STD(HAPI_CLIDRX_ENABLE_CMD))
#define HAPI_CLIDRX_SETREGS_RSP    (HSF_MKRSP_STD(HAPI_CLIDRX_SETREGS_CMD))
#define HAPI_CLIDRX_SETREG1_RSP    (HSF_MKRSP_STD(HAPI_CLIDRX_SETREG1_CMD))

/*
 * CLID RX Events
 */
#define HAPI_CLIDRX_PKT_EVT        (HSF_MKEVT_EXT(HAPI_CLIDRX_SRV,0))

/*
 * CLID Message buffer size
 */
#define CLIDRXNETMSGBUFSIZE     8

/*
 * CLID RX Registers
 */
typedef struct
{
   HAPI_UINT16 hsxminseizurelen;  /* Min seizure bits for valid Class signal     */
   HAPI_UINT16 hsxminmarklen;     /* Min mark signal bits for valid Class signal */
   HAPI_UINT16 hsxmaxmsglen;      /* Maximum message length (bytes)              */
   HAPI_SINT16 hsxminrxthreshold; /* Minimum power threshold (dB)                */

}  HSZCLIDRXREGS;

/*
 * Default CLID RX register values
 *
 * North American standards specified in GR-30-CORE, Issue 1, Dec. 1994:
 *    Seizure length - 300
 *    Mark length    - 180
 *    Max msg length - 1-255 bytes
 */
#define CLIDRXSEIZURELEN        250  /* Min seizure length                */
#define CLIDRXMARKLEN           150  /* Min mark length                   */
#define CLIDRXMAXMSGLEN         255  /* Maximum message length (bytes)    */
#define CLIDRXMINTHRESHOLD      -35  /* Minimum power threshold (dB)      */

/*
 * Default CLID RX register
 */
#define HAPI_CLIDRX_DEF_REGS \
{ \
   CLIDRXSEIZURELEN, \
   CLIDRXMARKLEN, \
   CLIDRXMAXMSGLEN, \
   CLIDRXMINTHRESHOLD \
}

/*
 * CLIDRX Packet Codes
 */
typedef enum {
   CLIDRX_PKT_START = 0,        /* Start of CLIDRX message   */
   CLIDRX_PKT_BODY,             /* CLIDRX message            */
   CLIDRX_PKT_END               /* CLIDRX message terminator */
} CLIDRX_PKT_CODE;

/*
 * CLID RX Packet
 */
typedef struct
{
   HAPI_UINT16  hsxClassCode;                      /* CLIDRX Code      */
   HAPI_UINT16  hsxClassMsgWord0;                  /* Word 0           */
   HAPI_UINT16  hsxClassMsgWord1;                  /* Word 1           */
   HAPI_UINT16  hsxClassMsg[CLIDRXNETMSGBUFSIZE];  /* CLID data        */
} HSZCLIDRXPACKET;

/*
 * Binary FSK symbols
 */
typedef enum
{
   HSCLIDRXSMBLSPACE = 0,      /* Space         */
   HSCLIDRXSMBLMARK,           /* Mark          */
   HSCLIDRXSMBLSILENCE,        /* Silence       */
   HSCLIDRXSMBLNULL            /* Unknown       */

} HSECLIDRXSYMBOL;

#endif /* HAPI_CLIDRX_H */
