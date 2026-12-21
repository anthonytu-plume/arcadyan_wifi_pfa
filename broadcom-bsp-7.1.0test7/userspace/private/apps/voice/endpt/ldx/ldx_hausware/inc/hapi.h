/***************************************************************************
*
*  <:copyright-BRCM:2000:proprietary:voice
*  
*     Copyright (c) 2000 Broadcom 
*     All Rights Reserved
*  
*   This program is the proprietary software of Broadcom and/or its
*   licensors, and may only be used, duplicated, modified or distributed pursuant
*   to the terms and conditions of a separate, written license agreement executed
*   between you and Broadcom (an "Authorized License").  Except as set forth in
*   an Authorized License, Broadcom grants no license (express or implied), right
*   to use, or waiver of any kind with respect to the Software, and Broadcom
*   expressly reserves all rights in and to the Software and all intellectual
*   property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*   NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*   BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
*  
*   Except as expressly set forth in the Authorized License,
*  
*   1. This program, including its structure, sequence and organization,
*      constitutes the valuable trade secrets of Broadcom, and you shall use
*      all reasonable efforts to protect the confidentiality thereof, and to
*      use this information only in connection with your use of Broadcom
*      integrated circuit products.
*  
*   2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*      AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*      WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*      RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*      ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*      FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*      COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*      TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*      PERFORMANCE OF THE SOFTWARE.
*  
*   3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*      ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*      INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*      WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*      IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*      OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*      SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*      SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*      LIMITED REMEDY.
*  :>
****************************************************************************
*
*  Description:
*     HAPI Interface Definitions
*
****************************************************************************/

#ifndef HAPI_H
#define HAPI_H

#ifndef HAPI_TYPES_H
#include <hapi_types.h>
#endif
#ifndef HAPIGDEF_H
#include <hapigdef.h>
#endif
#ifndef HAUS_CMD_H
#include <haus_cmd.h>
#endif

/****************************************************************************
*  DEFINITIONS
****************************************************************************/
/*
** Resource Manager identifier
*/
#define HAPIRESMAN            0x30 

/* Resource manager handle used for distributed host portion */
#define HAPI_HOST_RESMAN      0x2F 

/*
** Custom cmd/evt identifier
*/
#define HAPICUSTOM            0x2f

/* Type of stacks */

enum
{
   HAPI_GATEWAY_VHD = 0x00,
   HAPI_PHONE_VHD,
   HAPI_TONE_VHD,
   HAPI_CONFERENCE_VHD,       /* voice only, G.711 + similar rate capable */
   HAPI_HALF_INGRESS_VHD,
   HAPI_HALF_EGRESS_VHD,
   HAPI_PSTN_VHD,
   HAPI_LINE_ECAN_VHD,
   HAPI_LINE_AEC_VHD,
   HAPI_DATA_ACCESS_POINT

};

/* VHD levels */

enum 
{
   HAPI_VHD_LEVEL_0 = 0x00,
   HAPI_VHD_LEVEL_1,
   HAPI_VHD_LEVEL_2,
   HAPI_VHD_LEVEL_3,
   HAPI_VHD_LEVEL_4,
   HAPI_VHD_LEVEL_MAX = 0x7D  /* Chosen to be 7D since we add 1 to level while
                                 calculating the priority. And we reserve 
                                 level 0x7E for the Resource Manager.
                                 We could also start the levels from 1 
                                 instead of zero and then HAPI_VHD_LEVEL_MAX 
                                 can be set to 0x7E */
};


/* Object call-back task ptr for host processor callbacks */
typedef void   ( *HAPICALLBKP )( HSZEVT *, HAPI_UINT16 );

#if defined(__cplusplus)
extern "C"
{
#endif

/*
** Initalizes Hausware
*/
HAPIRESULT hapiInit( HAPICALLBKP callbackp, HAPI_UINT16 dspNum );

/* Open a channel
** All out of band events from the resource manager and PXDs are forwarded to the client via the callbackp ptr
*/
HAPI_UINT16 hapiOpen( HAPI_UINT16 vhdType, HAPICALLBKP callbackp, HAPI_UINT16 dspNum );

/*
**  Close a channel
*/
HAPIRESULT hapiClose( HAPI_UINT16 vhdHdl, HAPI_UINT16 dspNum );

/* Send a blocking HAPI command
** Blocking command only applies to out of band control commands
*/
HAPIRESULT hapiIOctl( HSZCMD *cmdp, HAPI_UINT16 dspNum );

/*
** Send a nonblocking HAPI command
** Note that all data messages (network packets) should ALWAYS be send using
** hapiAsyncIOctl since it shouldn't be blocking. Blocking commands
** ONLY refer to out of band control commands
*/
HAPIRESULT hapiAsyncIOctl( HSZCMD *cmdp, HAPI_UINT16 dspNum );

/*
** Send a blocking HAPI command with multiple commands in the payload
**
** The payload is to be an array of HSZCMD.  Extended payloads
** follow it's respective HSZCMD.
*/
HAPIRESULT hapiMultiIOctl( HSZCMD *cmdp, HAPI_UINT16 dspNum );


#if defined(__cplusplus)
}
#endif
#endif
