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
****************************************************************************/

#if !defined( LDX_SOCKETCONFIG_H )
#define LDX_SOCKETCONFIG_H

/* ---- Include Files ---------------------------------------------------- */

#include <stddef.h>            /* Needed for size_t */

#if !defined( HAPI_TYPES_H )
#  include <hapi_types.h>
#endif

#if !defined( LDX_STACKARCHIVE_H )
#  include <ldx_stackarchive.h>
#endif

#if !defined( HSF_MASKS_H )
#  include <hsf_masks.h>
#endif

/* ---- Constants and Types ---------------------------------------------- */

/*
 * VHD Options
 *    These options are used in the VHD archive.
 */
typedef enum
{
   HAPI_VHDOPT_NONE                   = 0x0000u,  /* No options selected               */
   HAPI_VHDOPT_DISABLE_INGRESS_THREAD = 0x0001u,  /* Disable the ingress thread        */
   HAPI_VHDOPT_DISABLE_EGRESS_THREAD  = 0x0002u,  /* Disable the egress thread         */
   HAPI_VHDOPT_DEFAULT_WIDEBAND       = 0x0004u,  /* Wideband by default               */
   HAPI_VHDOPT_DEFAULT_NARROWBAND     = 0x0008u,  /* Narrowband by default             */
   HAPI_VHDOPT_DSP_ONLY               = 0x0010u,  /* Indicates DSP only                */
   HAPI_VHDOPT_HOST_ONLY              = 0x0020u,  /* Indicates HOST only               */
} HAPI_VHDOPT;

/****************************************************************************
*
* LDX_SocketConfig contains configuration data which used when instantiating
* a socket.
*/

typedef struct
{
   size_t               socketScratchSize;
   size_t               socketHeapSize;
   LDX_StackArchive     *archive;
   HAPI_UINT16          numStackTypes;
   HAPI_UINT16          defaultStackId;   /* default ID */

   HAPI_VHDOPT          vhdOpt;

   HSF_IBD_MASK         tosRecvMask;
   HSF_IBD_MASK         bosRecvMask;


   /*
    * Narrowband history requirements used by the VHD frame change
    * logic to determine the amount of memory to allocate. Currently,
    * wideband services do not require history and thus they are not
    * declared here.
    */
   size_t               ingressNarrowbandMedqHist;
   size_t               egressNarrowbandMedqHist;

   /*
    * The following media queue sizes are the maximum media queue buffer
    * size requirements including history.
    */
   size_t               ingressMediaQSize;
   size_t               egressMediaQSize;

} LDX_SocketConfig;

#endif   /* LDX_SOCKETCONFIG_H */
