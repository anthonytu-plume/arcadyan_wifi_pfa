/***********************************************************************
<:copyright-BRCM:2020:proprietary:voice

   Copyright (c) 2020 Broadcom 
   All Rights Reserved

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
************************************************************************/

#ifndef __UCIMDM_MAPPING_H__
#define __UCIMDM_MAPPING_H__

#include "ucimdm.h"

#define TR104_VOICE_SERVICE_PATH     "Device.Services.VoiceService.{i}."
#define TR104_SIP_SERVICE_PATH       "Device.Services.VoiceService.{i}.SIP."
#define TR104_CAPABILITIES_PATH      "Device.Services.VoiceService.{i}.Capabilities."
#define TR104_CALLCONTROL_PATH       "Device.Services.VoiceService.{i}.CallControl."
#define TR104_POTS_PATH              "Device.Services.VoiceService.{i}.POTS."
#define TR104_SIP_NETWORK_PATH       "Device.Services.VoiceService.{i}.SIP.Network.{i}."
#define TR104_SIP_CLIENT_PATH        "Device.Services.VoiceService.{i}.SIP.Client.{i}."
#define TR104_VOIP_PROFILE_PATH      "Device.Services.VoiceService.{i}.VoIPProfile.{i}."
#define TR104_CODEC_PROFILE_PATH     "Device.Services.VoiceService.{i}.CodecProfile.{i}."
#define TR104_CODEC_PATH             "Device.Services.VoiceService.{i}.Capabilities.Codec.{i}."
#define TR104_NUM_SIP_NETWORK_PARM   "Device.Services.VoiceService.{i}.SIP.NetworkNumberOfEntries"
#define TR104_NUM_SIP_CLIENT_PARM    "Device.Services.VoiceService.{i}.SIP.ClientNumberOfEntries"
#define TR104_NUM_VOIP_PROFILE_PARM  "Device.Services.VoiceService.{i}.VoIPProfileNumberOfEntries"
#define TR104_NUM_CODEC_PROFILE_PARM "Device.Services.VoiceService.{i}.CodecProfileNumberOfEntries"
#define TR104_NUM_CODEC_PARM         "Device.Services.VoiceService.{i}.Capabilities.CodecNumberOfEntries"
#define TR104_CAP_CODEC_NAME_PARM    "Device.Services.VoiceService.{i}.Capabilities.Codec.{i}.Codec"
#define TR104_CODECPROF_CODEC_PARM   "Device.Services.VoiceService.{i}.CodecProfile.{i}.Codec"

extern UciMdmParamMapping uci_mdmparam_mapping_table[];
extern const unsigned int uci_mdmparam_mapping_table_size;

#define UV(i) uci_mdmparam_mapping_table[i].uv
#define PV(i) uci_mdmparam_mapping_table[i].pv

#endif
