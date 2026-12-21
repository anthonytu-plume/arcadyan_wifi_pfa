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
*****************************************************************************/
/**
*
*  @file    LDX_Hpi.h
*
*  @brief   Global definitions for the HPI message layer implementation.
*
****************************************************************************/
/**
*  @defgroup HPI_Message   HPI Message Layer
*
*  @brief   HPI message layer translates message between the Stack and
*           the HPI.
*
*  The HPI message layer translates LDX Stack messages into HPI
*  messages and vice versa. This provides the high-level API functions
*  to transport LDX messages across the HPI.
****************************************************************************/

#if !defined( LDX_HPI_H )
#define LDX_HPI_H

/* ---- Include Files ---------------------------------------------------- */

#if !defined( HAPI_TYPES_H )
#  include <hapi_types.h>
#endif

#if !defined( LDX_SOCKETMSG_H )
#  include "ldx_socketmsg.h"
#endif

#if !defined( LDX_HAPI_H )
#  include "ldx_hapi.h"      /* Needed for LDX_Handle */
#endif

/**
 * @addtogroup LDX
 * @{
 */

/**
*  Following describes the LDX message that is written to the HPI.
*
*  It is important that its members are defined with 16-bit
*  words to ensure correct packing of data to be transported
*  between the DSP and host processors.
*
*  It is also important that the size of this structure is multiples
*  of 32-bits to avoid load exceptions on 32-bit machines.
*
*/
typedef struct
{
   HAPI_UINT16 handle;                /**< handle */
   HAPI_UINT16 header;                /**< data header */
   HAPI_UINT16 op1;                   /**< traditional op1 */
   HAPI_UINT16 op2;                   /**< traditional op2 */
   HAPI_UINT16 id_h;                  /**< message id high */
   HAPI_UINT16 id_l;                  /**< message id low */
   HAPI_UINT16 flags;                 /**< message flags */
   HAPI_UINT16 usertag;               /**< message user tag */

} LDX_ExternalMsg;

/**
 *  This structure describes a reduced form of the LDX_ExternalMsg.
 *
 *  This structure is currently used with hapiMultiIOctl function which
 *  only needs a sub-set of LDX_ExernalMsg.  The members have to be
 *  16-bit values because the message may be written to the HPI.
 */
typedef struct
{
   HAPI_UINT16 handle;                /**< handle */
   HAPI_UINT16 header;                /**< data header */
   HAPI_UINT16 op1;                   /**< traditional op1 */
   HAPI_UINT16 op2;                   /**< traditional op2 */

} LDX_ExternalSubMsg;

/* ---- Constants and Types ---------------------------------------------- */

/* ---- Variable Externs ------------------------------------------------- */

/* ---- Function Prototypes ---------------------------------------------- */

void LDX_ExternalMsgReadAll( void *ipcId );
void LDX_ExternalMsgFreeAll( void *ipcId );

int LDX_ExternalMsgWrite
(
   LDX_Handle handle,
   LDX_SocketMsg *msgp
);


/** @} */

#endif /* LDX_HPI_H */
