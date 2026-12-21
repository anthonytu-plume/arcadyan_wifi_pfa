/****************************************************************************
*  
*  <:copyright-BRCM:2016:proprietary:voice
*  
*     Copyright (c) 2016 Broadcom 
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
****************************************************************************/
#include <stdlib.h>
#include <env.h>
#include <voiceCfg.h>
#include <hapi_pkt.h>

/* References to the DSP vocoder structs */
extern int vocoder_g711_NB;
extern int vocoder_g726;
extern int vocoder_g729;
extern int vocoder_g7231;
extern int vocoder_g728;
extern int vocoder_bv16;
extern int vocoder_linPCM_NB;
extern int vocoder_g711_WB;
extern int vocoder_linPCM_WB;
extern int vocoder_bv32;
extern int vocoder_g722;
extern int vocoder_g7221;
extern int vocoder_ilbc20;
extern int vocoder_ilbc30;
extern int vocoder_gsmamr;
extern int vocoder_gsmefr;
extern int vocoder_gsmfr;
extern int vocoder_gsmhr;
extern int vocoder_amrwb;
extern int vocoder_linPCM_64;
extern int vocoder_opus;
extern int vocoder_isac;
extern int vocoder_evs;

/* List of vocoder structs used by the DSP */
void *hsgvocoders[ HAPI_PKT_ALG_MAX ] =
{
   /* ITU-T G.711 PCM */
#if XCFG_G711_SUPPORT
   &vocoder_g711_NB,
#else
   NULL,
#endif

   /* ITU-T G.726 ADPCM */
#if XCFG_G726_SUPPORT
   &vocoder_g726,
#else
   NULL,
#endif

   /* ITU-T G.729 CS-ACELP */
#if XCFG_G729_SUPPORT
   &vocoder_g729,
#else
   NULL,
#endif

   /* ITU-T G.723.1 ACELP and MP-MLQ */
#if XCFG_G7231_SUPPORT
   &vocoder_g7231,
#else
   NULL,
#endif

   /* ITU-T G.728 (Annex G) LD-CELP */
#if XCFG_G728_SUPPORT
   &vocoder_g728,
#else
   NULL,
#endif

   /* Broadcom standard BroadVoice16 vocoder */
#if XCFG_BV16_SUPPORT
   &vocoder_bv16,
#else
   NULL,
#endif

   /* Linear PCM (128 kbps) */
#if XCFG_LPCMNB_SUPPORT
   &vocoder_linPCM_NB,
#else
   NULL,
#endif

   /* G.711 PCM wideband (128 kbps) */
#if XCFG_G711_WIDEBAND_SUPPORT
   &vocoder_g711_WB,
#else
   NULL,
#endif

   /* Linear PCM wideband (256 kbps) */
#if XCFG_LPCMWB_SUPPORT
   &vocoder_linPCM_WB,
#else
   NULL,
#endif

   /* Broadcom standard BroadVoice32 vocoder */
#if XCFG_BV32_SUPPORT
   &vocoder_bv32,
#else
   NULL,
#endif

   /* ITU-T G.722 wideband ADPCM */
#if XCFG_G722_SUPPORT
   &vocoder_g722,
#else
   NULL,
#endif

   /* ITU-T G.722.1 wideband 7 kHz RMLT */
#if XCFG_G7221_SUPPORT
   &vocoder_g7221,
#else
   NULL,
#endif

   /* iLBC 15.2 kbps speech coder */
   /* iLBC 13.3 kbps speech coder */
#if XCFG_ILBC_SUPPORT
   &vocoder_ilbc20,
   &vocoder_ilbc30,
#else
   NULL,
   NULL,
#endif

   /* GSM AMR narrowband */
#if XCFG_GSMAMR_SUPPORT
   &vocoder_gsmamr,
#else
   NULL,
#endif

   /* GSM EFR */
#if XCFG_GSMEFR_SUPPORT
   &vocoder_gsmefr,
#else
   NULL,
#endif

   /* GSM FR */
#if XCFG_GSMFR_SUPPORT
   &vocoder_gsmfr,
#else
   NULL,
#endif

   /* GSM HR */
#if XCFG_GSMHR_SUPPORT
   &vocoder_gsmhr,
#else
   NULL,
#endif

   /* AMR-WB */
#if XCFG_AMRWB_SUPPORT
   &vocoder_amrwb,
#else
   NULL,
#endif

   /* Linear PCM (64 kbps) */
#if XCFG_LINPCM64_SUPPORT
   &vocoder_linPCM_64,
#else
   NULL,
#endif

#if XCFG_OPUS_SUPPORT
   &vocoder_opus,
#else
   NULL,
#endif

#if XCFG_ISAC_SUPPORT
   &vocoder_isac,
#else
   NULL,
#endif

/* EVS */
#if XCFG_EVS_SUPPORT
   &vocoder_evs,
#else
   NULL,
#endif
};
