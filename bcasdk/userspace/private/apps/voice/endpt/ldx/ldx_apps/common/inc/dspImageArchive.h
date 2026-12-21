/***************************************************************************
*  <:copyright-BRCM:2015:proprietary:voice
*  
*     Copyright (c) 2015 Broadcom 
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
*    Filename: dspImageArchive
*
****************************************************************************
*    Description:
*
*     Interface for ...
*
****************************************************************************/

#ifndef DSP_IMAGE_ARCHIVE_H
#define DSP_IMAGE_ARCHIVE_H

#ifdef __cplusplus
extern "C" {
#endif

/* ---- Include Files ---------------------------------------------------- */
/* ---- Constants and Types ---------------------------------------------- */


typedef struct DSP_IMAGES
{
   /* Image to be loaded into DSP internal memory. */
   const unsigned short   *internalMemoryImage;

   /* Paged program overlay image. May be NULL. */
   const unsigned short   *prgOverlayImage;

   /* Size of paged program overlay in 16-bit words. */
   unsigned int            prgOverlaySizeWords;

   /* Paged instance memory overlay image. May be NULL. */
   const unsigned short   *instOverlayImage;

   /* Size of paged instance memory overlay in 16-bit words. */
   unsigned int            instOverlaySizeWords;

} DSP_IMAGES;


/*
** This structure defines the capabilities of a DSP image.
*/
typedef struct DSP_CAPABILITIES
{
   /* VHD capabilities. */
   unsigned int   numGatewayVhds;
   unsigned int   numPhoneVhds;
   unsigned int   numToneVhds;
   unsigned int   numConferenceVhds;
   unsigned int   numHalfVhds;
   unsigned int   numPstnVhds;
   unsigned int   numLineVhds;

   /* Vocoder capabilities. */
   unsigned int   g711Support;
   unsigned int   g722Support;
   unsigned int   g729Support;
   unsigned int   g729ASupport;
   unsigned int   g729ABSupport;
   unsigned int   g729ESupport;
   unsigned int   g7231Support;
   unsigned int   g7231ASupport;
   unsigned int   g728Support;
   unsigned int   g726Support;
   unsigned int   bv16Support;
   unsigned int   bv32Support;
   unsigned int   lpcm64Support;
   unsigned int   lpcm128Support;
   unsigned int   lpcm256Support;
   unsigned int   iLbcSupport;
   unsigned int   gsmamrSupport;
   unsigned int   gsmefrSupport;
   unsigned int   gsmfrSupport;
   unsigned int   gsmhrSupport;
   unsigned int   amrwbSupport;
   unsigned int   evsSupport;

   unsigned int   faxSupport;

   unsigned int   gplcSupport;
   unsigned int   bvcSupport;
   unsigned int   g711Apx1Support;

   /* Idle CPU profiler. */
   unsigned int   icpSupport;

   /* Software equalizer. */
   unsigned int   equSupport;

} DSP_CAPABILITIES;


/*
** DSP image configuration info.
*/
typedef struct DSP_CONFIG
{
   /*
   ** Resampler coefficient data addresses and length parameters. These can be
   ** used by the host to download new coefficients at DSP boot-time.
   */
   unsigned int   resamplerInternationalSupport;
   unsigned int   resamplerCoeffInDataMem;
   unsigned int   resamplerInterpFilterLen;
   unsigned short resamplerInterpFilterAddr;
   unsigned int   resamplerDecimFilterLen;
   unsigned short resamplerDecimFilterAddr;

   /* Boolean parameter indicating whether distributed hausware is used. */
   unsigned int   isHauswareDistributed;


   /* Boolean indicating whether wideband (16kHz) is used (0 means narrowbannd - 8kHz) */
   unsigned int   isWidebandEnabled;

   /* DSP frame sync rate (number of 8kHz samples that are processed each time the hausware runs) */
   unsigned int   frameSyncSamples;

} DSP_CONFIG;

/*
** Composite DSP "image-archive" that contains images to be loaded, image
** capabilities, config info, etc...
*/
typedef struct DSP_IMAGE_ARCHIVE
{
   DSP_IMAGES        images;
   DSP_CAPABILITIES  caps;
   DSP_CONFIG        config;

} DSP_IMAGE_ARCHIVE;


/* ---- Variable Externs ------------------------------------------------- */
/* ---- Function Prototypes ---------------------------------------------- */

const DSP_IMAGE_ARCHIVE *dspImageArchiveGet( void );



#ifdef __cplusplus
    }
#endif

#endif  /* DSP_IMAGE_ARCHIVE_H  */
