/***************************************************************************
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
*    Filename: hdspRm.h
*
****************************************************************************
*    Description:
*
*     This file contains an interface for the resource manager API.
*
****************************************************************************/

#ifndef HDSP_RM_H
#define HDSP_RM_H

/* ---- Include Files ---------------------------------------------------- */

#include <env.h>
#include <hapi_rm.h>
#include <hapi_swb.h>


/* ---- Constants and Types ---------------------------------------------- */
/* ---- Variable Externs ------------------------------------------------- */
/* ---- Function Prototypes ---------------------------------------------- */

SINT32  hdspRmGetTotalMips( void );
void    hdspRmQueryDspBuffers( int dsp );

SINT16  hdspRmSwitchBoardConnect
(
   UINT16               srcHandle,
   HAPI_SWB_INTERFACE   srcInterface,
   UINT16               dstHandle,
   HAPI_SWB_INTERFACE   dstInterface,
   HAPI_SWB_TYPE        type,
   BOOL                 bConnect
);

SINT16 hdspRmSetFramesizeAndMode
(
   UINT16               vhdHandle,
   UINT16               frameSize,
   HAPI_RM_VHD_MODE     mode
);

SINT16 hdspRmSetVhdProcessing
(
   UINT16               vhdHandle,
   HAPI_RM_DIRECTION    direction,
   UINT16               state
);

#ifdef BRCM_VOICE_DPR_ENABLED

#include <hapi_dpr.h>

void hdspRmResetDprCounters
(
   UINT16               vhdHandle
);

void hdspRmStartDprProfiler
(
   UINT16               enable
);

SINT16 hdspRmGetDprRegs
(
   UINT16               vhdHandle,
   HAPI_DPR_REGS       *regs
);

SINT16 hdspRmGetDprStats
(
   UINT16               vhdHandle,
   HAPI_DPR_STATS      *stats
);

SINT16 hdspRmSetDprRegs
(
   UINT16               vhdHandle,
   HAPI_DPR_REG        *regs,
   UINT16               size
);
#endif  /*BRCM_VOICE_DPR_ENABLED */
#endif  /* HDSP_RM_H  */
