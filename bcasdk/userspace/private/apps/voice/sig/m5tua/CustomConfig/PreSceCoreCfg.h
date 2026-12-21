/**********************************************************************************
** <:copyright-BRCM:2010:proprietary:sip
** 
**    Copyright (c) 2010 Broadcom 
**    All Rights Reserved
** 
**  This program is the proprietary software of Broadcom and/or its
**  licensors, and may only be used, duplicated, modified or distributed pursuant
**  to the terms and conditions of a separate, written license agreement executed
**  between you and Broadcom (an "Authorized License").  Except as set forth in
**  an Authorized License, Broadcom grants no license (express or implied), right
**  to use, or waiver of any kind with respect to the Software, and Broadcom
**  expressly reserves all rights in and to the Software and all intellectual
**  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
**  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
**  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
** 
**  Except as expressly set forth in the Authorized License,
** 
**  1. This program, including its structure, sequence and organization,
**     constitutes the valuable trade secrets of Broadcom, and you shall use
**     all reasonable efforts to protect the confidentiality thereof, and to
**     use this information only in connection with your use of Broadcom
**     integrated circuit products.
** 
**  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
**     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
**     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
**     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
**     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
**     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
**     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
**     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
**     PERFORMANCE OF THE SOFTWARE.
** 
**  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
**     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
**     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
**     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
**     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
**     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
**     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
**     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
**     LIMITED REMEDY.
** :>
***********************************************************************************/

/***********************************************************************************
**
**    Description:
**
**      This file contains the pre SCE core configuration definitions.
**
***********************************************************************************/

#ifndef MXG_PRESCECORECFG_H
#define MXG_PRESCECORECFG_H

#include <cctkCfg.h>

/* SIP option tags override */
#define MXD_OVERRIDE_TYPE_OPTION_TAG                                               \
enum ESipOptionTag                                                                 \
{                                                                                  \
   eOPTIONTAG_FIRST              = 0x00000001,                                     \
   eOPTIONTAG_100REL             = 0x00000001,                                     \
   eOPTIONTAG_ANSWERMODE         = 0x00000002, /* draft-ietf-sip-answermode-06 */  \
   eOPTIONTAG_EARLY_SESSION      = 0x00000004,                                     \
   eOPTIONTAG_EVENTLIST          = 0x00000008,                                     \
   eOPTIONTAG_FROM_CHANGE        = 0x00000010,                                     \
   eOPTIONTAG_GRUU               = 0x00000020,                                     \
   eOPTIONTAG_HISTINFO           = 0x00000040,                                     \
   eOPTIONTAG_JOIN               = 0x00000080,                                     \
   eOPTIONTAG_NOREFERSUB         = 0x00000100,                                     \
   eOPTIONTAG_OUTBOUND           = 0x00000200, /* draft-ietf-sip-outbound */       \
   eOPTIONTAG_PATH               = 0x00000400,                                     \
   eOPTIONTAG_PRECONDITION       = 0x00000800,                                     \
   eOPTIONTAG_PREF               = 0x00001000,                                     \
   eOPTIONTAG_PRIVACY            = 0x00002000,                                     \
   eOPTIONTAG_REPLACES           = 0x00004000,                                     \
   eOPTIONTAG_RESOURCE_PRIORITY  = 0x00008000,                                     \
   eOPTIONTAG_SDP_ANAT           = 0x00010000,                                     \
   eOPTIONTAG_SEC_AGREE          = 0x00020000,                                     \
   eOPTIONTAG_TDIALOG            = 0x00040000,                                     \
   eOPTIONTAG_TIMER              = 0x00080000,                                     \
   eOPTIONTAG_LAST               = 0x00100000                                      \
};

#define MXD_OVERRIDE_TYPE_OPTION_TAG_STRINGS                                       \
const char* const g_aszSIPOPTIONTAG[] =                                            \
{                                                                                  \
   "100rel",                                                                       \
   "answermode",                                                                   \
   "early-session",                                                                \
   "eventlist",                                                                    \
   "from-change",                                                                  \
   "gruu",                                                                         \
   "histinfo",                                                                     \
   "join",                                                                         \
   "norefersub",                                                                   \
   "outbound",                                                                     \
   "path",                                                                         \
   "precondition",                                                                 \
   "pref",                                                                         \
   "privacy",                                                                      \
   "replaces",                                                                     \
   "resource-priority",                                                            \
   "sdp-anat",                                                                     \
   "sec-agree",                                                                    \
   "tdialog",                                                                      \
   "timer",                                                                        \
   ""                                                                              \
}; 


/* SIP event tags override */
#define MXD_OVERRIDE_TYPE_EVENT_TYPE                                               \
enum ESipEventType                                                                 \
{                                                                                  \
    eEVENTTYPE_FIRST              = 0x00000001,                                    \
    eEVENTTYPE_CONFERENCE         = 0x00000001,                                    \
    eEVENTTYPE_DIALOG             = 0x00000002,                                    \
    eEVENTTYPE_KPML               = 0x00000004,                                    \
    eEVENTTYPE_MESSAGE_SUMMARY    = 0x00000008,                                    \
    eEVENTTYPE_NTWK_REDIRECTION   = 0x00000010,                                    \
    eEVENTTYPE_POC_SETTINGS       = 0x00000020,                                    \
    eEVENTTYPE_PRESENCE           = 0x00000040,                                    \
    eEVENTTYPE_PRESENCE_WINFO     = 0x00000080,                                    \
    eEVENTTYPE_REFER              = 0x00000100,                                    \
    eEVENTTYPE_REG                = 0x00000200,                                    \
    eEVENTTYPE_SIEMENS_RTP_STATS  = 0x00000400,                                    \
    eEVENTTYPE_SPIRITS_INDPS      = 0x00000800,                                    \
    eEVENTTYPE_SPIRITS_USER_PROF  = 0x00001000,                                    \
    eEVENTTYPE_WINFO              = 0x00002000,                                    \
    eEVENTTYPE_XCAP_DIFF          = 0x00004000,                                    \
    eEVENTTYPE_USR_AGT_PROF       = 0x00008000,                                    \
    eEVENTTYPE_VQ_RTCPXR          = 0x00010000,                                    \
    eEVENTTYPE_LAST               = 0x00020000                                     \
};

#define MXD_OVERRIDE_TYPE_EVENT_TYPE_STRINGS                                       \
const char* const g_aszSIPEVENTTYPE[] =                                            \
{                                                                                  \
    "conference",                                                                  \
    "dialog",                                                                      \
    "kpml",                                                                        \
    "message-summary",                                                             \
    "network-redirection-reminder",                                                \
    "poc-settings",                                                                \
    "presence",                                                                    \
    "presence.winfo",                                                              \
    "refer",                                                                       \
    "reg",                                                                         \
    "Siemens-RTP-Stats",                                                           \
    "spirits-INDPs",                                                               \
    "spirits-user-prof",                                                           \
    "winfo",                                                                       \
    "xcap-diff",                                                                   \
    "ua-profile",                                                                  \
    "vq-rtcpxr",                                                                   \
    ""                                                                             \
};


/* SIP media tags override */
#define MXD_OVERRIDE_TYPE_MEDIA_TYPE                                   \
enum ESipMediaType                                                     \
{                                                                      \
    eMEDIATYPE_NONE                               , /* INTERNAL */     \
                                                                       \
    eMEDIATYPE_APPLICATION_CONFERENCE_INFO_XML    ,                    \
    eMEDIATYPE_APPLICATION_CPL_XML                ,                    \
    eMEDIATYPE_APPLICATION_DIALOG_INFO_XML        ,                    \
    eMEDIATYPE_APPLICATION_IM_ISCOMPOSING_XML     ,                    \
    eMEDIATYPE_APPLICATION_NETWORK_REDIRECTION    ,                    \
    eMEDIATYPE_APPLICATION_KPML_REQUEST_XML       ,                    \
    eMEDIATYPE_APPLICATION_KPML_RESPONSE_XML      ,                    \
    eMEDIATYPE_APPLICATION_PIDF_XML               ,                    \
    eMEDIATYPE_APPLICATION_PIDF_DIFF_XML          ,                    \
    eMEDIATYPE_APPLICATION_PKCS10                 ,                    \
    eMEDIATYPE_APPLICATION_PKCS7_MIME             ,                    \
    eMEDIATYPE_APPLICATION_PKCS7_SIGNATURE        ,                    \
    eMEDIATYPE_APPLICATION_POC_SETTINGS_XML       ,                    \
    eMEDIATYPE_APPLICATION_REGINFO_XML            ,                    \
    eMEDIATYPE_APPLICATION_RESOURCE_LISTS_XML     ,                    \
    eMEDIATYPE_APPLICATION_RLMI_XML               ,                    \
    eMEDIATYPE_APPLICATION_RLS_SERVICES_XML       ,                    \
    eMEDIATYPE_APPLICATION_SDP                    ,                    \
    eMEDIATYPE_APPLICATION_SERVER_CALL_FEAT_XML   ,                    \
    eMEDIATYPE_APPLICATION_SIMPLE_FILTER_XML      ,                    \
    eMEDIATYPE_APPLICATION_SIMPLE_MESSAGE_SUMMARY ,                    \
    eMEDIATYPE_APPLICATION_WATCHERINFO_XML        ,                    \
    eMEDIATYPE_APPLICATION_XCAP_DIFF_XML          ,                    \
    eMEDIATYPE_MESSAGE_CPIM                       ,                    \
    eMEDIATYPE_MESSAGE_SIP                        ,                    \
    eMEDIATYPE_MESSAGE_SIPFRAG                    ,                    \
    eMEDIATYPE_MULTIPART_ALTERNATIVE              ,                    \
    eMEDIATYPE_MULTIPART_MIXED                    ,                    \
    eMEDIATYPE_MULTIPART_RELATED                  ,                    \
    eMEDIATYPE_MULTIPART_SIGNED                   ,                    \
    eMEDIATYPE_APPLICATION_XML                    ,                    \
    eMEDIATYPE_TEXT_XML_SMML                      ,                    \
    eMEDIATYPE_AUDIO_TELEPHONE_EVENT              ,                    \
    eMEDIATYPE_APPLICATION_SIMSERVS_XML           ,                    \
    eMEDIATYPE_APPLICATION_DTMF_RELAY             ,                    \
    eMEDIATYPE_APPLICATION_VND_ETSI_AOC_XML       ,                    \
};

// This is defined by the application
#define MXD_OVERRIDE_TYPE_MEDIA_TYPE_STRINGS                                       \
extern const SSipMediaType g_astSIPMEDIATYPE[];

#endif /* MXG_PRESCECORECFG_H */

