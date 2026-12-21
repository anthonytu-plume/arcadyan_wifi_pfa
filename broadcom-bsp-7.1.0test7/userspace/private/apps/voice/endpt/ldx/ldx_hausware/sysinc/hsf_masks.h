/***************************************************************************
*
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
****************************************************************************/
#ifndef HSF_MASKS_H
#define HSF_MASKS_H

/* ---- Include Files ---------------------------------------- */
#include <hapi_types.h>

/* ---- Constants and Types ---------------------------------- */

/*
 * These #define's used to be part of an enum, but it wouldn't compile under
 * some 16 bit processors so I changed everything to #define's
 */

#define HSF_IBD_NONE_MASK     0x0000uL    /* Do Not Use                 */
#define HSF_IBD_INTERNAL_MASK 0x0001uL    /* Internal Control           */
#define HSF_IBD_PACKET_MASK   0x0002uL    /* HAPI_PKT_HDR packet        */
#define HSF_IBD_IDLEP_MASK    0x0004uL    /* Idle Pattern MASK          */
#define HSF_IBD_TONE_MASK     0x0008uL    /* Tone MASK                  */

#define HSF_IBD_MODEM_MASK    0x0010uL    /* Fax/Modem Data Pump Mask   */
#define HSF_IBD_V8_MASK       0x0020uL    /* V.8 Mask                   */
#define HSF_IBD_CIRCUIT_MASK  0x0040uL    /* Circuit packet             */
#define HSF_IBD_DEBUG_MASK    0x0080uL    /* Debug Mask                 */
#define HSF_IBD_FAX_MASK      0x0100uL    /* Fax MASK                   */
#define HSF_IBD_LOWBAND_MASK  0x0200uL    /* lowband data packet        */
#define HSF_IBD_HIGHBAND_MASK 0x0400uL    /* high band data packet      */
#define HSF_IBD_RTP_MASK      0x0800uL    /* RTP packet                 */
#define HSF_IBD_RTCP_MASK     0x1000uL    /* RTCP packet                */
#define HSF_IBD_STATS_MASK    0x2000uL    /* Internal statistics        */

/*
 * When a BM Buffer is allocated for inband data, this bit
 * must also be set to indicate that the buffer must at some
 * point be freed if it doesn't go off the end of the stack.
 */

#define HSF_IBD_BMALLOC_MASK  0x8000uL    /* BM Buffer Allocated packet */

typedef  HAPI_UINT32   HSF_IBD_MASK;

/* ---- Variable Externs ------------------------------------- */
/* ---- Function Prototypes ---------------------------------- */

#endif

