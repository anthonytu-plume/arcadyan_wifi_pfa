/***************************************************************************
*    <:copyright-BRCM:2007:proprietary:voice
*    
*       Copyright (c) 2007 Broadcom 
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
*    Filename: hdspVhd.h
*
****************************************************************************
*    Description:
*
*     This file contains the common definitions used by the ... interface.
*
****************************************************************************/

#ifndef HDSP_VHD_H
#define HDSP_VHD_H

/* ---- Include Files ---------------------------------------------------- */

#include <env.h>
#include <bcm_country.h>
#include <cmtdCtl.h>
#include <hapi.h>
#include <hapi_pte.h>
#include <hapi_hec.h>

/* ---- Constants and Types ---------------------------------------------- */

#define hdspVhdAddService     hapiAddService
#define hdspVhdRemoveService  hapiRemoveService

/* Minimum and maximum gain settings (dB) */
#define HDSPVHD_MIN_GAIN  -16
#define HDSPVHD_MAX_GAIN   16
#define HDSPVHD_MUTE_GAIN -96

/* ---- Variable Externs ------------------------------------------------- */
/* ---- Function Prototypes ---------------------------------------------- */

SINT16 hdspVhdOpen( UINT16 vhdType, HAPICALLBKP callbackp, UINT16 dspNum,
                    HAPI_PTE_ADM pteDetectAdmin, UINT16 pteMinDetectPower,
                    UINT16 pveEgressVolume, UINT16 *vhdhdl, UINT32 ept_id );
SINT16 hdspVhdClose( UINT16 vhdHdl, UINT16 dspNum );
SINT16 hdspVhdSetMode( UINT16 vhdHdl, UINT16 mode, UINT16 initMode );
SINT16 hdspVhdSetVoiceCodec( UINT16 vhdHdl, UINT16 codec, UINT16 vad,
                             UINT16 frames, BOOL bInitialChange );
SINT16 hdspVhdSetVBDCodec( UINT16 vhdHdl, UINT16 codec, UINT16 vad );
SINT16 hdspVhdSetVadCngPlc( UINT16 vhdHdl, UINT16 vad, UINT16 cng, UINT16 plc );
SINT16 hdspVhdGetVoiceStats( UINT16 vhdhdl, HSZNETVOICESTATS *netvoicestats );
void hdspVhdDisplayVoiceStatsRaw( UINT16 vhdhdl, HSZNETVOICESTATS *netvoicestats );
void hdspVhdFormatVoiceStats( HSZNETVOICESTATS *netvoicestats, char *strBuffer,
                              unsigned int bufSize );
void hdspVhdDisplayPveState( UINT16 vhdhdl );
void hdspVhdDisplayEndptStats( UINT16 vhdhdl );
void hdspVhdDisplayFaxrStats( UINT16 vhdhdl );
SINT16 hdspVhdSetJitterBuffer( UINT16 vhdhdl, BOOL fixed, UINT16 voiceMin,
                               UINT16 voiceMax, UINT16 voiceTarget,
                               UINT16 dataTarget, UINT16 ajcCustomReg );
SINT16 hdspVhdGetJitterBuffer( UINT16 vhdhdl, BOOL *fixed, UINT16 *voiceMin,
                               UINT16 *voiceMax, UINT16 *voiceTarget,
                               UINT16 *dataTarget, UINT16 *ajcCustomReg );
SINT16 hdspVhdGetAvgJBDelay( UINT16 vhdhdl, UINT16 *delay );
SINT16 hdspVhdSetAmrSettings( UINT16 vhdhdl, UINT16 modeSet, BOOL modeChangeNeighbor,
                              BOOL modeChangePeriod, UINT16 ptime, UINT16 red );
UINT16 hdspVhdAdjustIngressPowerLevel( UINT32 ept_id, UINT16 powerLevel );
SINT16 hdspVhdGetCmtdPowerLevel( UINT16 vhdhdl, UINT32 *pPower );
SINT16 hdspVhdEnableCmtd( UINT16 lineVhdHdl, VRG_COUNTRY country );
SINT16 hdspVhdDisableCmtd( UINT16 lineVhdHdl );
SINT16 hdspVhdSetSSRC( UINT16 vhdHdl, UINT32 localSsrc );
SINT16 hdspVhdLineEquEnable( UINT16 vhdhdl, BOOL enable );
SINT16 hdspVhdSetEgressGain( UINT16 vhdhdl, int gaindB );
SINT16 hdspVhdSetIngressGain( UINT16 vhdhdl, int gaindB );
SINT16 hdspVhdSetPVEEgressVolume( UINT16 vhdhdl, int volumedB );
SINT16 hdspVhdSetPVEIngressVolume( UINT16 vhdhdl, int volumedB );
SINT16 hdspVhdSetEvsSettings( UINT16 vhdhdl, UINT16 ptime, UINT16 mode, UINT16 vbr );
#endif  /* HDSP_VHD_H  */
