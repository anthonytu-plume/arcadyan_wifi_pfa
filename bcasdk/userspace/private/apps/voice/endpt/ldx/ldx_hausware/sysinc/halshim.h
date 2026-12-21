/****************************************************************************
*
*     <:copyright-BRCM:2003:proprietary:voice
*     
*        Copyright (c) 2003 Broadcom 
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
*  halshim.h
*
*  PURPOSE:
*
*     This file contains public definitions for the HAL Shim layer.
*
*  NOTES:
*
****************************************************************************/

#ifndef HALSHIM_H
#define HALSHIM_H

/* ---- Include Files ---------------------------------------------------- */

#if !defined( HAPI_TYPES_H )
#  include "hapi_types.h"
#endif

#if !defined( HSF_MASKS_H )
#  include "hsf_masks.h"
#endif

#if !defined( INLINE_LDX_H )
#  include "inline_ldx.h"
#endif

#if !defined( MEDIA_H )
#  include <media.h>
#endif

#include <ldx_hapi.h>
#include <lhapi.h>


/* HALSHIM_CONFIG is used to configure the specifics of each
 * HAL Shim device.
 */
typedef struct
{
   /*
   ** This store the ldxHandle of this hal data access point.
   ** That is,  ((dspNum << 8) | index).  For single dsp systems the index
   ** and the handle will be the same.
   */
   unsigned    halShimLdxHandle;

   /* Enabled/Disabled by default
    */
   int         isEnabled;

   /* HAL Device in-band receive mask
    *   MEDIA_IBD_8KHZ_MASK specifies 8 kHz HAL
    *   MEDIA_IBD_16KHZ_MASK specifies 16 kHz HAL
    *   MEDIA_SYSTEM_IBD_MASK specifies system configured max sampling rate
    */
   HSF_IBD_MASK mask;

   /* Specifies number of samples received per frame
    */
   unsigned int frameSamples;

} HALSHIM_CONFIG;

/* ---- Variable Externs ------------------------------------------------- */

/* Global structure containing information for each HAL device
 */
extern HALSHIM_CONFIG gHalShimConfigs[];

/* ---- Function Prototypes ---------------------------------------------- */

/****************************************************************************
*  halShimIsEnabled
*
*  PURPOSE:
*     Indicates whether a HAL device is enabled.
*
*  PARAMETERS:
*     handle     (in) Handle of HAL device
*
*  RETURNS:
*     TRUE if HAL is enabled
*     FALSE if HAL is disabled
****************************************************************************/
INLINE int halShimIsEnabled( unsigned halShimIndex )
{
   return gHalShimConfigs[ LDX_HandleGetInternal((LDX_Handle)halShimIndex) ].isEnabled;

} /* halShimIsEnabled */

/****************************************************************************
*  halShimIsWideband
*
*  PURPOSE:
*     Indicates whether a HAL device is running in wideband mode.
*
*  PARAMETERS:
*     handle     (in) Handle of HAL device
*
*  RETURNS:
*     TRUE if HAL is wideband
*     FALSE if HAL is narrowband
****************************************************************************/
INLINE int halShimIsWideband( unsigned halShimIndex )
{
   return (gHalShimConfigs[ LDX_HandleGetInternal((LDX_Handle)halShimIndex) ].mask == MEDIA_IBD_16KHZ_MASK);

} /* halShimIsEnabled */

/*****************************************************************************
*  FUNCTION:   halShimGetMask
*
*  PURPOSE:    Gets the HAL Shim in-band receive mask
*
*  PARAMETERS:
*     halShimIndex (in)  Index of the HAL Device
*
*  RETURNS:    In-band receive mask
*****************************************************************************/
INLINE HSF_IBD_MASK halShimGetMask( unsigned halShimIndex )
{
   return gHalShimConfigs[ LDX_HandleGetInternal((LDX_Handle)halShimIndex) ].mask;

} /* halShimGetMask */

/****************************************************************************
* halShimIngress
*     halShimIndex (in)  Index of the HAL Device
*
*/
void halShimIngress( void* bufp, unsigned halShimIndex );

/****************************************************************************
* halShimEgress
*     halShimIndex (in)  Index of the HAL Device
*
*/
void halShimEgress( void* bufp, unsigned halShimIndex );

/*****************************************************************************
*  FUNCTION:   halShimCfgDevice
*
*  PURPOSE:    Configures a HAL shim device
*
*  PARAMETERS:
*     handle      (in) Index into halshim struct
*     enable      (in) 1 to enable, 0 to disable
*     wideband    (in) Whether this runs in wideband or narrowband mode
*
*  RETURNS:    0 if successful.  Negative value if failure
*****************************************************************************/
int halShimCfgDevice( unsigned int handle, unsigned int enable, unsigned int wideband );

#endif /* HALSHIM_H */
