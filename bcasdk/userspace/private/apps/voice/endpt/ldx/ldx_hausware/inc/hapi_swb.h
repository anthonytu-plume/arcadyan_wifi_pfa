/***************************************************************************
*
* <:copyright-BRCM:2003:proprietary:voice
* 
*    Copyright (c) 2003 Broadcom 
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
****************************************************************************
*
*    Description:
*
*      Switchboard API
*
****************************************************************************/

#ifndef HAPI_SWB_H
#define HAPI_SWB_H

/* ---- Include Files ---------------------------------------- */

#ifndef HAPI_TYPES_H
#include <hapi_types.h>    /* HAPI environment definitions     */
#endif

#ifndef HAPIIDS_H
#include <hapiids.h>       /* Hausware API object ids          */
#endif

#ifndef HAPI_OPCODE_H
#include <hapi_opcode.h>   /* Hausware generic cmds/events     */
#endif

/* ---- Constants and Types ---------------------------------- */

/*
** HAPI_SWB_INTERFACE defines the interfaces of a device
*/
typedef enum 
{
   HAPI_SWB_TOS = 0,  /* Top-Of-Stack    */
   HAPI_SWB_BOS,      /* Bottom-Of_Stack */

} HAPI_SWB_INTERFACE;

/*
** HAPI_SWB_TYPE defines the connection type
*/
typedef enum 
{
   HAPI_SWB_SIMPLEX = 0,  /* Simplex connection   */
   HAPI_SWB_DUPLEX,       /* Duplex connection    */

} HAPI_SWB_TYPE;

/*
** HAPI_SWB_PARAMS defines 
*  This structure is passed as OP2 for connect/disconnect commands.
*/
typedef struct
{
  HAPI_UINT16 srcHandle;    /* Source handle      */
  HAPI_UINT16 srcInterface; /* HAPI_SWB_INTERFACE */
  HAPI_UINT16 dstHandle;    /* Destination handle */
  HAPI_UINT16 dstInterface; /* HAPI_SWB_INTERFACE */
  HAPI_UINT16 type;         /* HAPI_SWB_TYPE      */

} HAPI_SWB_PARAMS;

/***************************************************************************
** Switchboard Commands
****************************************************************************/

/* Make switchboard connection from source to destination */
#define HAPI_SWB_CONNECT_CMD          (HSF_MKCMD_EXT(HAPI_SWB_SRV, 0))
#define HAPI_SWB_CONNECT_RSP          (HSF_MKRSP_STD(HAPI_SWB_CONNECT_CMD))
      /* OP1: length of HAPI_SWB_PARAMS */
      /* OP2: ptr to HAPI_SWB_PARAMS*/

/* Disconnect switchboard connection between source and destination */
#define HAPI_SWB_DISCONNECT_CMD          (HSF_MKCMD_EXT(HAPI_SWB_SRV, 1))
#define HAPI_SWB_DISCONNECT_RSP          (HSF_MKRSP_STD(HAPI_SWB_DISCONNECT_CMD))
      /* OP1: length of HAPI_SWB_PARAMS */
      /* OP2: ptr to HAPI_SWB_PARAMS*/

/* End of call command */
#define HAPI_SWB_CALL_END_CMD            (HSF_MKCMD_STD(HAPI_SWB_SRV, 2))
#define HAPI_SWB_CALL_END_RSP            (HSF_MKRSP_STD(HAPI_SWB_CALL_END_CMD))
      /* OP1: line VHD handle */
      /* OP2: Reserved*/
#endif /* HAPI_SWB_H */
