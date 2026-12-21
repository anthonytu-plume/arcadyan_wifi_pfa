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
*  @file    media.h
*
*  @brief   Global definitions for media definitions.
*
****************************************************************************/
/**
*  @defgroup media
*
*  @brief   Defines generic media definitions
*
****************************************************************************/

#if !defined( MEDIA_H )
#define MEDIA_H

/* ---- Include Files ---------------------------------------------------- */

#if !defined( HAPI_TYPES_H )
#  include <hapi_types.h>
#endif

#if !defined( XCFG_HSF_H )
#  include <xcfg_hsf.h>
#endif

/**
 * @addtogroup media
 * @{
 */

/* ---- Constants and Types ---------------------------------------------- */

/**
* Defines the sampling rate left shift constant or the sampling rate
* log base 2 numbers.
*/
typedef enum
{
   MEDIA_8KHZ_RATE_SHIFT = 0,
   MEDIA_16KHZ_RATE_SHIFT = 1,
   MEDIA_MAX_RATE_SHIFTS

} MEDIA_RATE_SHIFT;

/**
* Macros to calculated number of samples based on the rate shift.
*/

#define MediaGetNumSamples( x, shift) ((x) << (shift))

/* MEDIA_IBD_xxKHZ_MASK specifies the in-band packet receive
 * mask of the HAL device.
 */
#define MEDIA_IBD_8KHZ_MASK   HSF_IBD_LOWBAND_MASK 
#define MEDIA_IBD_16KHZ_MASK  HSF_IBD_HIGHBAND_MASK

/* MEDIA_SYSTEM_RATE_SHIFT specifies the left shift constant
 * for the max sampling rate of the system.
 * MEDIA_SYSTEM_IBD_MASK specifies the in-band packet receive
 * mask for the max sampling rate of the system.
 */
#if XCFG_HSF_WIDEBAND_SUPPORT

#  define MEDIA_SYSTEM_RATE_SHIFT   MEDIA_16KHZ_RATE_SHIFT
#  define MEDIA_SYSTEM_IBD_MASK     MEDIA_IBD_16KHZ_MASK

#else

#  define MEDIA_SYSTEM_RATE_SHIFT   MEDIA_8KHZ_RATE_SHIFT
#  define MEDIA_SYSTEM_IBD_MASK     MEDIA_IBD_8KHZ_MASK

#endif /* HSF_WIDEBAND_SUPPORT */

/* ---- Variable Externs ------------------------------------------------- */

/* ---- Function Prototypes ---------------------------------------------- */

/** @} */

#endif /* MEDIA_H */

