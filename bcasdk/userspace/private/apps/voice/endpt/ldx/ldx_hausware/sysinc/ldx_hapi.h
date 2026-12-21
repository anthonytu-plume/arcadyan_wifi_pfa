/****************************************************************************
*
*     <:copyright-BRCM:2001:proprietary:voice
*     
*        Copyright (c) 2001 Broadcom 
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
*  ldx_hapi.h
*
*  PURPOSE:
*     This file defines the interface which is analagous to the "HAPI"
*     interface. It implements the required functionality, but only allows
*     for the newer style asynchronous only API.
*
*     It is expected that both the older style API (synchronous hapiIOctl),
*     and the newer style APIs could be built on top of this.
****************************************************************************/

#if !defined( LDX_HAPI_H )
#define  LDX_HAPI_H

/* ---- Include Files ---------------------------------------------------- */

#if !defined( HAPI_TYPES_H )
#  include <hapi_types.h>
#endif

#include <inline_ldx.h>  /* Needed for INLINE */

#if defined( __cplusplus )
extern "C" {
#endif

/* ---- Constants and Types ---------------------------------------------- */

#define  LDX_INVALID_HANDLE   0xFFFFu

typedef  HAPI_UINT16   LDX_ChannelType;
typedef  HAPI_UINT16   LDX_StackType;
typedef  HAPI_UINT16   LDX_Handle;
typedef  HAPI_UINT16   LDX_ChannelLevel;

struct LDX_SocketMsg;

/*---------------------------------------------------------------------------
*
* LDX_MsgCallback
*
* This callback is called to deliver host bound messages from a socket.
* hndl will be the handle that was returned from LDX_HapiOpen (or possibly
* the constant HAPIRESMAN) and msg will be a buffer containing an
* LDX_SocketMsg. It is the callback's responsibility to release 'msg' back
* into the message pool, and to also release any extended data.
*/

typedef  void (*LDX_MsgCallback)
(
   LDX_Handle              handle,
   struct LDX_SocketMsg   *msg
);


/*
** Internal use only, provided here because we have inlined the LDX_Handle functions
*/
#define LDX_HANDLE_DSPNUM_MASK  0xff00u
#define LDX_MAX_INTERNAL_HANDLE 0x0030u

/*---------------------------------------------------------------------------
* These are very simple "functions".  For now implement them as macros.
*
* LDX_HandleCreate      - Creates and LDX_Handle
* LDX_HandleGetInternal - Gets the "internal" handle from the LDX_Handle
* LDX_HandleGetDspnum   - Gets the dsp number from the LDX_Handle
* LDX_IsInternalHandle  - Determines if a given handle is "internal".
*/
#define LDX_HandleCreate( index, dspNum )    ((LDX_Handle)(((dspNum) << 8) | (index)))
#define LDX_HandleGetInternal( handle )      ( (handle) & ~LDX_HANDLE_DSPNUM_MASK )
#define LDX_HandleGetDspnum( handle )        ( (handle) >> 8 )
#define LDX_HandleIsInternal( handle )       ( LDX_HandleGetInternal( (handle) ) <= LDX_MAX_INTERNAL_HANDLE )

/* ---- Variable Externs ------------------------------------------------- */
/* ---- Function Prototypes ---------------------------------------------- */

/*---------------------------------------------------------------------------
* LDX_HapiInit
*
* Initializes the LDX_Hapi interface. Events will be directed to the
* callbacks provided.
*/
void LDX_HapiInit
(
   LDX_MsgCallback      hostMsgCallback,
   LDX_MsgCallback      dspMsgCallback
);


#if defined( __cplusplus )
}
#endif

#endif   /* LDX_HAPI_H  */

