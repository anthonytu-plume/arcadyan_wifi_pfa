/*
* <:copyright-BRCM:2011:proprietary:standard
* 
*    Copyright (c) 2011 Broadcom 
*    All Rights Reserved
* 
*  This program is the proprietary software of Broadcom and/or its
*  licensors, and may only be used, duplicated, modified or distributed pursuant
*  to the terms and conditions of a separate, written license agreement executed
*  between you and Broadcom (an "Authorized License").  Except as set forth in
*  an Authorized License, Broadcom grants no license (express or implied), right
*  to use, or waiver of any kind with respect to the Software, and Broadcom
*  expressly reserves all rights in and to the Software and all intellectual
*  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
* 
*  Except as expressly set forth in the Authorized License,
* 
*  1. This program, including its structure, sequence and organization,
*     constitutes the valuable trade secrets of Broadcom, and you shall use
*     all reasonable efforts to protect the confidentiality thereof, and to
*     use this information only in connection with your use of Broadcom
*     integrated circuit products.
* 
*  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*     PERFORMANCE OF THE SOFTWARE.
* 
*  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*     LIMITED REMEDY.
* :>
*
*****************************************************************************/


/****************************************************************************
*
*  cgi_voice.c
*
*  PURPOSE:
*
*  NOTES:
*
****************************************************************************/

/* ---- Include Files ---------------------------------------------------- */

#ifdef BRCM_VOICE_SUPPORT
#ifdef DMP_VOICE_SERVICE_1

#include <cms_log.h>
#include <cms_mem.h>
#include <cms_msg.h>

#include <cgi_main.h>
#include <cgi_voice.h>

#include <httpd.h>

/* ---- Public Variables ------------------------------------------------- */

/* ---- Constants and Types ---------------------------------------------- */

#define VIEW_CURRENT          "currentview"
#define VIEW_BASIC            "basic"
#define VIEW_ADVANCED         "advanced"
#define VIEW_DEBUG            "debug"
#define VIEW_CCTK             "cctk"
#define MAX_VIEW_LEN          128

#ifdef SIPLOAD
#  define HTMLPAGE_BASIC        "voicesip_basic.html"
#  define HTMLPAGE_ADVANCED     "voicesip_advanced.html"
#  define HTMLPAGE_DEBUG        "voicesip_debug.html"
#  define HTMLPAGE_CCTK         "voicesip_cctk.html"
#else
#  define HTMLPAGE_BASIC        ""
#  define HTMLPAGE_ADVANCED     ""
#  define HTMLPAGE_DEBUG        ""
#  define HTMLPAGE_CCTK         ""
#endif /* SIPLOAD */

#if defined( DMP_X_BROADCOM_COM_NTR_1 )
#  define VIEW_NTR            "ntr"
#  define HTMLPAGE_NTR        "voicentr.html"
#endif /* DMP_X_BROADCOM_COM_NTR_1 */

#define TEMP_CHARBUF_SIZE     64
#define MAX_WEBVAR_NAME_LEN   40
#define SLEEP_100mSEC         100*1000
#define SLEEP_300mSEC         300*1000
#define SLEEP_1SEC            1000*1000
#define SLEEP_2SEC            2000*1000
#define SLEEP_3SEC            3500*1000

/* ---- Private Variables ------------------------------------------------ */
static CmsRet getVoiceSipImpl(DAL_VOICE_PARMS *parms, char *sipImpl, unsigned int length );
static CmsRet getEptAppStatus(DAL_VOICE_PARMS *parms, char *data, unsigned int length );
static CmsRet getVoiceProvImpl(DAL_VOICE_PARMS *parms, char *provImpl, unsigned int length );

static SIP_PARM_TABLE sipParmTable[] =
{
   /*paramName        numArgs perLine   perSP     JSvarname  GET function                                SET function                       */
   { "voiceProtocol",   0,    FALSE,    FALSE,      "",      dalVoice_GetSignalingProtocol,               NULL                                },
   { "voiceProvImpl",   0,    FALSE,    FALSE,      "",      getVoiceProvImpl,                            NULL                                },
   { "voiceSipImpl",    0,    FALSE,    FALSE,      "",      getVoiceSipImpl,                             NULL                                },
   { "voiceStatus",     0,    FALSE,    FALSE,      "",      dalVoice_GetStatus,                          NULL                                },
   { "modlogLvl",       0,    FALSE,    FALSE,      "",      dalVoice_GetModuleLoggingLevels,             dalVoice_SetModuleLoggingLevels      },
   { "voiceLogDest",    0,    FALSE,    FALSE,      "",      dalVoice_GetLoggingDestination,              dalVoice_SetLoggingDestination      },
   { "maxSp",           0,    FALSE,    FALSE,      "",      dalVoice_GetNumVoiceProfiles,                NULL                                },
   { "numFxo",          0,    FALSE,    FALSE,      "",      dalVoice_GetNumPhysFxoEndptStr,              NULL                                },
   { "numFxs",          0,    FALSE,    FALSE,      "",      dalVoice_GetNumPhysFxsEndptStr,              NULL                                },
   { "ifName",          0,    FALSE,    FALSE,      "",      dalVoice_GetBoundIfName,                     dalVoice_SetBoundIfName             },
   { "voiceDnsEnable",  0,    FALSE,    FALSE,      "",      dalVoice_GetVoiceDnsEnable,                  dalVoice_SetVoiceDnsEnable          },
   { "voiceDnsAddrPri", 0,    FALSE,    FALSE,      "",      dalVoice_GetDnsServerAddrPri,                dalVoice_SetDnsServerAddrPri        },
   { "voiceDnsAddrSec", 0,    FALSE,    FALSE,      "",      dalVoice_GetDnsServerAddrSec,                dalVoice_SetDnsServerAddrSec        },
   { "ifList",          0,    FALSE,    FALSE,      "",      dalVoice_GetNetworkIntfList,                 NULL                                },
   { "ipAddrFamily",    0,    FALSE,    FALSE,      "",      dalVoice_GetIpFamily,                        dalVoice_SetIpFamily                },
   { "ipFamilyList",    0,    FALSE,    FALSE,      "",      dalVoice_GetIpFamilyList,                    NULL                                },
   { "transportList",   0,    FALSE,    FALSE,      "",      dalVoice_GetSupportedTransports,             NULL                                },
   { "backToPrimList",  0,    FALSE,    FALSE,      "",      dalVoice_GetSupportedBackToPrimOptions,      NULL                                },
   { "srtpOptionList",  0,    FALSE,    FALSE,      "",      dalVoice_GetSupportedSrtpOptions,            NULL                                },
   { "redOptionList",   0,    FALSE,    FALSE,      "",      dalVoice_GetSupportedRedOptions,             NULL                                },
   { "confOptionList",  0,    FALSE,    FALSE,      "",      dalVoice_GetSupportedConfOptions,            NULL                                },
   { "localeList",      0,    FALSE,    FALSE,      "",      dalVoice_GetRegionSuppString,                NULL                                },
   { "maxLines",        1,    FALSE,    TRUE,       "ml",    dalVoice_GetNumLinesPerVoiceProfile,         NULL                                },
   { "localeName",      1,    FALSE,    TRUE,       "sl",    dalVoice_GetRegion,                          dalVoice_SetRegion                  },
   { "flexTerms",       0,    FALSE,    FALSE,      "",      dalVoice_GetFlexTermSupport,                 NULL                                },

#if defined( DMP_X_BROADCOM_COM_NTR_1 )
   { "ntrEnabled",      1,    FALSE,    FALSE,      "",      dalVoice_GetNtrEnable,                       dalVoice_SetNtrEnable               },
   { "ntrAuto",         1,    FALSE,    FALSE,      "",      dalVoice_GetNtrAutoModeEnable,               dalVoice_SetNtrAutoModeEnable       },
   { "ntrAutoOffset",   1,    FALSE,    FALSE,      "",      dalVoice_GetNtrAutoOffset,                   NULL                                },
   { "ntrAutoPpm",      1,    FALSE,    FALSE,      "",      dalVoice_GetNtrAutoPpm,                      NULL                                },
   { "ntrManualOffset", 1,    FALSE,    FALSE,      "",      dalVoice_GetNtrManualOffset,                 dalVoice_SetNtrManualOffset         },
   { "ntrManualPpm",    1,    FALSE,    FALSE,      "",      dalVoice_GetNtrManualPpm,                    NULL                                },
   { "ntrManualSteps",  1,    FALSE,    FALSE,      "",      dalVoice_GetNtrManualSteps,                  NULL                                },
   { "ntrDebug",        1,    FALSE,    FALSE,      "",      dalVoice_GetNtrDebugEnable,                  dalVoice_SetNtrDebugEnable          },
   { "ntrPcmMipsCurr",  1,    FALSE,    FALSE,      "",      dalVoice_GetNtrPcmMipsTallyCurrent,          NULL                                },
   { "ntrPcmMipsPrev",  1,    FALSE,    FALSE,      "",      dalVoice_GetNtrPcmMipsTallyPrevious,         NULL                                },
   { "ntrPcmNtrCurr",   1,    FALSE,    FALSE,      "",      dalVoice_GetNtrPcmNtrTallyCurrent,           NULL                                },
   { "ntrPcmNtrPrev",   1,    FALSE,    FALSE,      "",      dalVoice_GetNtrPcmNtrTallyPrevious,          NULL                                },
   { "ntrDslMipsCurr",  1,    FALSE,    FALSE,      "",      dalVoice_GetNtrDslMipsTallyCurrent,          NULL                                },
   { "ntrDslMipsPrev",  1,    FALSE,    FALSE,      "",      dalVoice_GetNtrDslMipsTallyPrevious,         NULL                                },
   { "ntrDslNtrCurr",   1,    FALSE,    FALSE,      "",      dalVoice_GetNtrDslNtrTallyCurrent,           NULL                                },
   { "ntrDslNtrPrev",   1,    FALSE,    FALSE,      "",      dalVoice_GetNtrDslNtrTallyPrevious,          NULL                                },
   { "ntrSampleRate",   1,    FALSE,    FALSE,      "",      dalVoice_GetNtrSampleRate,                   dalVoice_SetNtrSampleRate           },
   { "ntrPllBandwidth", 1,    FALSE,    FALSE,      "",      dalVoice_GetNtrPllBandwidth,                 dalVoice_SetNtrPllBandwidth         },
   { "ntrDampingFactor",1,    FALSE,    FALSE,      "",      dalVoice_GetNtrDampingFactor,                dalVoice_SetNtrDampingFactor        },
   { "ntrAutoOffsetHistory",1,FALSE,    FALSE,      "",      dalVoice_GetNtrAutoOffsetHistory,            NULL                                },
   { "ntrAutoPpmHistory",1,   FALSE,    FALSE,      "",      dalVoice_GetNtrAutoPpmHistory,               NULL                                },
   { "ntrAutoStepsHistory",1, FALSE,    FALSE,      "",      dalVoice_GetNtrAutoStepsHistory,             NULL                                },
   { "ntrAutoPhaseErrorHistory",1, FALSE, FALSE,    "",      dalVoice_GetNtrAutoPhaseErrorHistory,        NULL                                },
#else /* !DMP_X_BROADCOM_COM_NTR_1 */
/* Used even if NTR support is off to find out if NTR webpage should be displayed */
   { "ntrEnabled",      1,    FALSE,    FALSE,      "",      dalVoice_GetNtrEnable,                       NULL                                },
#endif /* DMP_X_BROADCOM_COM_NTR_1 */
   { "eptAppStatus",    1,    FALSE,    FALSE,      "",      getEptAppStatus,                             NULL                                },

#ifdef SIPLOAD
   { "sipMode",         1,    FALSE,    TRUE,       "smode", dalVoice_GetSipMode,                         dalVoice_SetSipMode                 },
   { "maxPrefCodecs",   0,    FALSE,    FALSE,      "",      dalVoice_GetMaxPrefCodecs,                   NULL                                },
   { "suppCodecList",   0,    FALSE,    FALSE,      "",      dalVoice_GetSuppCodecsString,                NULL                                },
   { "proxyAddr",       1,    FALSE,    TRUE,       "pa",    dalVoice_GetSipProxyServer,                  dalVoice_SetSipProxyServer          },
   { "proxyPort",       1,    FALSE,    TRUE,       "pp",    dalVoice_GetSipProxyServerPort,              dalVoice_SetSipProxyServerPort      },
   { "obProxyAddr",     1,    FALSE,    TRUE,       "oa",    dalVoice_GetSipOutboundProxy,                dalVoice_SetSipOutboundProxy        },
   { "obProxyPort",     1,    FALSE,    TRUE,       "op",    dalVoice_GetSipOutboundProxyPort,            dalVoice_SetSipOutboundProxyPort    },
   { "regAddr",         1,    FALSE,    TRUE,       "ra",    dalVoice_GetSipRegistrarServer,              dalVoice_SetSipRegistrarServer      },
   { "regPort",         1,    FALSE,    TRUE,       "rp",    dalVoice_GetSipRegistrarServerPort,          dalVoice_SetSipRegistrarServerPort  },
   { "digiMap",         1,    FALSE,    FALSE,      "",      dalVoice_GetDigitMap,                        dalVoice_SetDigitMap                },
   { "domainName",      1,    FALSE,    TRUE,       "de",    dalVoice_GetSipUserAgentDomain,              dalVoice_SetSipUserAgentDomain      },

   { "extension",       2,    TRUE,     TRUE,       "ex",    dalVoice_GetVlSipURI,                        dalVoice_SetVlSipURI                },
   { "dispName",        2,    TRUE,     TRUE,       "dn",    dalVoice_GetVlCFCallerIDName,                dalVoice_SetVlCFCallerIDName        },
   { "authName",        2,    TRUE,     TRUE,       "an",    dalVoice_GetVlSipAuthUserName,               dalVoice_SetVlSipAuthUserName       },
   { "password",        2,    TRUE,     TRUE,       "pw",    dalVoice_GetVlSipAuthPassword,               dalVoice_SetVlSipAuthPassword       },
   { "physEndpt",       2,    TRUE,     TRUE,       "pe",    dalVoice_GetVlPhyReferenceList,              dalVoice_SetVlPhyReferenceList      },
   { "physFxoEndpt",    2,    TRUE,     TRUE,       "pfxoe", dalVoice_GetVlFxoPhyReferenceList,           dalVoice_SetVlFxoPhyReferenceList   },
   { "codecList",       2,    TRUE,     TRUE,       "cl",    dalVoice_GetVlCLCodecList,                   dalVoice_SetVlCLCodecList           },
   { "voicePtime",      2,    TRUE,     TRUE,       "vp",    dalVoice_GetVlCLPacketizationPeriod,         dalVoice_SetVlCLPacketizationPeriod },
   { "lineEnabled",     2,    TRUE,     TRUE,       "le",    dalVoice_GetVlEnable,                        dalVoice_SetVlEnable                },
   { "lineStatus",      2,    TRUE,     TRUE,       "ls",    dalVoice_GetVlVoipStatus,                    NULL                                },
   { "vadEnable",       2,    TRUE,     TRUE,       "ve",    dalVoice_GetVlCLSilenceSuppression,          dalVoice_SetVlCLSilenceSuppression  },
   { "ingressGain",     2,    TRUE,     TRUE,       "ig",    dalVoice_GetVlVPTransmitGain,                dalVoice_SetVlVPTransmitGain        },
   { "egressGain",      2,    TRUE,     TRUE,       "eg",    dalVoice_GetVlVPRecieveGain,                 dalVoice_SetVlVPReceiveGain         },
   { "sipLogAddr",      1,    FALSE,    TRUE,       "la",    dalVoice_GetLogServer,                       dalVoice_SetLogServer               },
   { "sipLogPort",      1,    FALSE,    TRUE,       "lp",    dalVoice_GetLogServerPort,                   dalVoice_SetLogServerPort           },

   { "mwi",             2,    TRUE,     TRUE,       "mw",    dalVoice_GetVlCFMWIEnable,                   dalVoice_SetVlCFMWIEnable           },
   { "fwdNum",          2,    TRUE,     TRUE,       "cfnum", dalVoice_GetVlCFCallFwdNum,                  dalVoice_SetVlCFCallFwdNum          },
   { "fwdAll",          2,    TRUE,     TRUE,       "cfall", dalVoice_GetVlCFCallFwdAll,                  dalVoice_SetVlCFCallFwdAll          },
   { "fwdBusy",         2,    TRUE,     TRUE,       "cfbus", dalVoice_GetVlCFCallFwdBusy,                 dalVoice_SetVlCFCallFwdBusy         },
   { "fwdNoAns",        2,    TRUE,     TRUE,       "cfnoa", dalVoice_GetVlCFCallFwdNoAns,                dalVoice_SetVlCFCallFwdNoAns        },
   { "callIdNumber",    2,    TRUE,     TRUE,       "cidnum",dalVoice_GetVlCFCallId,                      dalVoice_SetVlCFCallId              },
   { "callIdName",      2,    TRUE,     TRUE,       "cidname",dalVoice_GetVlCFCallIdName,                 dalVoice_SetVlCFCallIdName          },
   { "callwait",        2,    TRUE,     TRUE,       "cw",    dalVoice_GetVlCFCallWaiting,                 dalVoice_SetVlCFCallWaiting         },
   { "barEnabled",      2,    TRUE,     TRUE,       "be",    dalVoice_GetVlCFCallBarring,                 dalVoice_SetVlCFCallBarring         },
   { "barPin",          2,    TRUE,     TRUE,       "bpin",  dalVoice_GetVlCFCallBarringPin,              dalVoice_SetVlCFCallBarringPin      },
   { "barDmap",         2,    TRUE,     TRUE,       "bdmp",  dalVoice_GetVlCFCallBarringDigitMap,         dalVoice_SetVlCFCallBarringDigitMap },
   { "wlEnabled",       2,    TRUE,     TRUE,       "wle",   dalVoice_GetVlCFWarmLine,                    dalVoice_SetVlCFWarmLine            },
   { "wlNum",           2,    TRUE,     TRUE,       "wln",   dalVoice_GetVlCFWarmLineNum,                 dalVoice_SetVlCFWarmLineNum         },
   { "anonBlock",       2,    TRUE,     TRUE,       "acb",   dalVoice_GetVlCFAnonCallBlck,                dalVoice_SetVlCFAnonCallBlck        },
   { "anonCall",        2,    TRUE,     TRUE,       "anc",   dalVoice_GetVlCFAnonymousCalling,            dalVoice_SetVlCFAnonymousCalling    },
   { "doNotDisturb",    2,    TRUE,     TRUE,       "dnd",   dalVoice_GetVlCFDoNotDisturb,                dalVoice_SetVlCFDoNotDisturb        },

   { "euFlashEn",       1,    FALSE,    TRUE,      "euflen", dalVoice_GetEuroFlashEnable,                 dalVoice_SetEuroFlashEnable         },
   { "musicServerAddr", 1,    FALSE,    TRUE,      "mss",    dalVoice_GetSipMusicServer,                  dalVoice_SetSipMusicServer          },
   { "musicServerPort", 1,    FALSE,    TRUE,      "msp",    dalVoice_GetSipMusicServerPort,              dalVoice_SetSipMusicServerPort      },
   { "confUri",         1,    FALSE,    TRUE,      "confuri",dalVoice_GetSipConferencingURI,              dalVoice_SetSipConferencingURI      },
   { "confOption",      1,    FALSE,    TRUE,      "confopt",dalVoice_GetSipConferencingOption,           dalVoice_SetSipConferencingOption   },
   { "secDomainName",   1,    FALSE,    TRUE,      "sdn",    dalVoice_GetSipSecDomainName,                dalVoice_SetSipSecDomainName        },
   { "secProxyAddr",    1,    FALSE,    TRUE,      "spa",    dalVoice_GetSipSecProxyAddr,                 dalVoice_SetSipSecProxyAddr         },
   { "secProxyPort",    1,    FALSE,    TRUE,      "spp",    dalVoice_GetSipSecProxyPort,                 dalVoice_SetSipSecProxyPort         },
   { "secObProxyAddr",  1,    FALSE,    TRUE,      "sopa",   dalVoice_GetSipSecOutboundProxyAddr,         dalVoice_SetSipSecOutboundProxyAddr },
   { "secObProxyPort",  1,    FALSE,    TRUE,      "sopp",   dalVoice_GetSipSecOutboundProxyPort,         dalVoice_SetSipSecOutboundProxyPort },
   { "secRegistrarAddr",1,    FALSE,    TRUE,      "sra",    dalVoice_GetSipSecRegistrarAddr,             dalVoice_SetSipSecRegistrarAddr     },
   { "secRegistrarPort",1,    FALSE,    TRUE,      "srp",    dalVoice_GetSipSecRegistrarPort,             dalVoice_SetSipSecRegistrarPort     },
   { "regExpTmr",       1,    FALSE,    TRUE,      "rt",     dalVoice_GetSipRegisterExpires,              dalVoice_SetSipRegisterExpires      },
   { "regRetryInt",     1,    FALSE,    TRUE,      "rrt",    dalVoice_GetSipRegisterRetryInterval,        dalVoice_SetSipRegisterRetryInterval},
   { "transport",       1,    FALSE,    TRUE,      "trp",    dalVoice_GetSipTransportString,              dalVoice_SetSipTransport            },
   { "backToPrim",      1,    FALSE,    TRUE,      "toprim", dalVoice_GetSipBackToPrimOptionString,       dalVoice_SetSipBackToPrimOption     },
   { "dialPlan",        1,    FALSE,    TRUE,      "dm",     dalVoice_GetDigitMap,                        dalVoice_SetDigitMap                },
   { "CctkDigitMap",    1,    FALSE,    TRUE,      "cctkdm", dalVoice_GetCCTKDigitMap,                    dalVoice_SetCCTKDigitMap            },
   { "vbdEnabled",      1,    FALSE,    TRUE,      "vbd",    dalVoice_GetVBDEnable,                       NULL                                },
   { "t38Enable",       1,    FALSE,    TRUE,      "",       NULL,                                        dalVoice_SetT38Enable               },
   { "v18Enable",       1,    FALSE,    TRUE,      "vet",    dalVoice_GetV18Enable,                       dalVoice_SetV18Enable               },
   { "dtmfRelay",       1,    FALSE,    TRUE,      "dr",     dalVoice_GetDTMFMethod,                      dalVoice_SetDTMFMethod              },
   { "hookFlashRelay",  1,    FALSE,    TRUE,      "hr",     dalVoice_GetHookFlashMethod,                 dalVoice_SetHookFlashMethod         },
   { "tosByteSip",      1,    FALSE,    TRUE,      "tosSip", dalVoice_GetSipDSCPMark,                     dalVoice_SetSipDSCPMark             },
   { "tosByteRtp",      1,    FALSE,    TRUE,      "tosRtp", dalVoice_GetRtpDSCPMark,                     dalVoice_SetRtpDSCPMark             },
   { "enblTagMat",      1,    FALSE,    TRUE,      "tagMatch", dalVoice_GetSipToTagMatching,              dalVoice_SetSipToTagMatching        },
   { "enblSipUriForTls",1,    FALSE,    TRUE,      "sipUriTls", dalVoice_GetSipUriForTls,                 dalVoice_SetSipUriForTls            },
   { "enblFailover",    1,    FALSE,    TRUE,      "failen", dalVoice_GetSipFailoverEnable,               dalVoice_SetSipFailoverEnable       },
   { "enblSipOptions",  1,    FALSE,    TRUE,      "sipopt", dalVoice_GetSipOptionsEnable,                dalVoice_SetSipOptionsEnable        },
#endif /* SIPLOAD */
   { "srtpOption",      1,    FALSE,    TRUE,      "srtp",   dalVoice_GetSrtpOptionString,                dalVoice_SetSrtpOption              },
   { "redOption",       1,    FALSE,    TRUE,       "red",   dalVoice_GetRedOptionString,                 dalVoice_SetRedOption               },
#if DMP_X_BROADCOM_COM_PSTNENDPOINT_1
   { "pstnDialPlan",    1,    FALSE,    FALSE,      "",      dalVoice_GetPstnDialPlan,                    dalVoice_SetPstnDialPlan            },
   { "pstnRouteRule",   1,    FALSE,    FALSE,      "",      dalVoice_GetPstnRouteRule,                   dalVoice_SetPstnRouteRule           },
   { "pstnRouteData",   1,    FALSE,    FALSE,      "",      dalVoice_GetPstnRouteData,                   dalVoice_SetPstnRouteData           },
#endif /* DMP_X_BROADCOM_COM_PSTNENDPOINT_1 */

#ifdef STUN_CLIENT
   { "stunSrvAddr",     1,    FALSE,    FALSE,      "",      dalVoice_GetSTUNServer,                      NULL                                },
   { "stunSrvPort",     1,    FALSE,    FALSE,      "",      dalVoice_GetSTUNServerPort,                  NULL                                },
#endif /* STUN_CLIENT */

   { NULL,              0,    FALSE,    FALSE,      "",      NULL,                                        NULL                                }
};

static char *cctk_upload = NULL;
static int   upload_size = 0;

/* ---- Private Function Prototypes -------------------------------------- */

static void formatCodecList( char* varObj );
static void setMdmParameters( char* query );
static void prepareGetSetParms( int numArgs, int spIndex, int lineIndex, int vpIndex, DAL_VOICE_PARMS* parms );
static void reDisplayPage( char* query, FILE* fs );
static int  getNumLinesPerSp( int spNum );
static int  getNumSp( void );

char hexToDecimal(char c);
unsigned char hexCharToChar (char * str );

/* ---- Function implementations ----------------------------------------- */


/****************************************************************************
* FUNCTION:    cgiGetVarVoice
*
* PURPOSE:     Get the value of a voice variable
*
* PARAMETERS:  varName  [IN]  -  voice variable string
*              varValue [OUT] -  value of the voice variable indicated by
*                                the voice variable string
*
* RETURNS:
*
* NOTE:        The function assumes that memory for varValue is allocated by the caller.
*              Function needs to change when multiple voice profiles are supported
****************************************************************************/
void cgiGetVarVoice(char *varName, char *varValue)
{
   void* varObj = NULL;
   UBOOL8 varFound = FALSE;
   SIP_PARM_TABLE* pSipParmTable = sipParmTable;
   UBOOL8 varRet = FALSE;
   char *tmp;
   CmsRet ret;

   /* Allocate memory for the object to be obtained through the DAL layer. */
   varObj = malloc(WEB_BUF_SIZE_MAX);
   if ( varObj == NULL )
   {
      cmsLog_error( "Could not get allocate memory for object for variable %s. \n", varName );
      return;
   }

   tmp = malloc(WEB_BUF_SIZE_MAX);
   if ( tmp == NULL )
   {
      cmsLog_error( "Could not get allocate memory for object for variable %s. \n", varName );
      free( varObj );
      return;
   }

   /* Compare the passed web variable with the one in the SIP parameters table.
   ** If match is found, get the value for that variable through the DAL layer */
   while ( pSipParmTable->webVarName != NULL )
   {
      if ( cmsUtl_strcmp( varName, pSipParmTable->webVarName ) == 0 )
      {
         int acnt, line, sp, vp;
         int numLines, numSp;
         DAL_VOICE_PARMS parms;

         varFound = TRUE;

         /* Get the parameter/object value from DAL */
         if ( pSipParmTable->dalVoice_getFunc == NULL )
            break;

         numSp = (pSipParmTable->perSP == TRUE) ? getNumSp() : 1;

         for ( sp = 0; sp < numSp ; sp++ )
         {
            numLines = (pSipParmTable->perLine == TRUE) ? getNumLinesPerSp(sp) : 1;

            /* If there are no FXO endpoints on the board, then make sure the
             ** dal functions are NULL for each pstn lookup. */
            if( cmsUtl_strcmp( varName, "numFxo" ) )
            {
               char* numFxo = malloc(3);
               dalVoice_GetNumPhysFxoEndptStr( NULL, numFxo, 3 );
               if( numFxo[0] == '0' )
               {
                  SIP_PARM_TABLE* pSPT = sipParmTable;
                  while(pSPT->webVarName != NULL)
                  {
                     if( cmsUtl_strcmp("pstnDialPlan", pSPT->webVarName) == 0
                           || cmsUtl_strcmp("pstnRouteRule", pSPT->webVarName) == 0
                           || cmsUtl_strcmp("pstnRouteData", pSPT->webVarName) == 0 )
                     {
                        pSPT->dalVoice_getFunc = NULL;
                        pSPT->dalVoice_setFunc = NULL;
                     }
                     pSPT++;
                  }
               }
               free(numFxo);
            }

            /* Map spNum to vpInst */
            ret = dalVoice_mapSpNumToVpInst( sp, &vp );
            if ( ret != CMSRET_SUCCESS )
            {
               cmsLog_error( "Cannot map spNum to vpInst for sp: %d, using vp of 1!\n", sp );
               vp = 1;
            }

            /* Get the values for all the lines for the requested variable.
             ** For example, if "extension" is requested, get the values
             ** for the extensions of all lines. */
            for ( acnt = 0; acnt < numLines; acnt++ )
            {
               {
                  /* Map acnt */
                  ret = dalVoice_mapAcntNumToLineInst( vp, acnt, &line );
                  if ( ret != CMSRET_SUCCESS )
                  {
                     cmsLog_error( "Cannot map acnt %d to line for sp: %d, using line of 1!\n", acnt, sp );
                     line = 1;
                  }
               }

               prepareGetSetParms( pSipParmTable->numArgs, sp, line, vp, &parms );
               cmsLog_debug( "DAL GET using buffer at %p\n", varObj);
               memset(varObj, 0, WEB_BUF_SIZE_MAX);

               ret = pSipParmTable->dalVoice_getFunc( &parms, varObj, WEB_BUF_SIZE_MAX );
               if ( ret == CMSRET_SUCCESS )
               {
                  cmsLog_debug( "DAL GET for variable %s = %s. for line %d, vp %d\n", varName, (char*)varObj, line, vp );
                  varRet = TRUE;
               }
               else
               {
                  cmsLog_error( "ERROR: Could not get object for variable %s for line %d, vp %d. \n", varName, line, vp );
               }

               if( (!cmsUtl_strcmp( pSipParmTable->webVarName, "codecList" )) && varRet )
               {
                  formatCodecList( (char*)varObj );
               }

               if( (!cmsUtl_strcmp( pSipParmTable->webVarName, "suppCodecList" )) && varRet )
               {
                  formatCodecList( (char*)varObj );
               }

               memset(tmp, 0, WEB_BUF_SIZE_MAX);
               if ( pSipParmTable->perSP )
               {
                  if ( strlen( (char*)varObj ) > 0 )
                  {
                     if ( pSipParmTable->perLine )
                        sprintf(tmp, "%s%d_%d = \"%s\";", pSipParmTable->perLineJsVarString, sp, acnt, (char*)varObj );
                     else
                        sprintf(tmp, "%s%d = \"%s\";", pSipParmTable->perLineJsVarString, sp, (char*)varObj );
                     strncat(varValue, " ", WEB_BUF_SIZE_MAX);
                     strncat(varValue, tmp, WEB_BUF_SIZE_MAX);
                  }
               }
               else
               {
                  if ( pSipParmTable->perLine )
                  {
                     if ( strlen( (char*)varObj ) > 0 )
                     {
                        sprintf(tmp, "%s%d = \"%s\";", pSipParmTable->perLineJsVarString, acnt, (char*)varObj );
                        strncat(varValue, " ", WEB_BUF_SIZE_MAX);
                        strncat(varValue, tmp, WEB_BUF_SIZE_MAX);
                     }
                  }
                  else
                  {
                     strncpy( varValue, (char*)varObj, WEB_BUF_SIZE_MAX );
                  }
               }
               varRet = FALSE;

               /* Reset varObj */
               *(char*)varObj = '\0';
            }
         }

         break;
      }

      /* Reset varObj */
      *(char*)varObj = '\0';

      pSipParmTable++;
   }

   free( varObj );
   free( tmp );

   /* Report error if the requested variable was not found in the table */
   if ( !varFound )
   {
      cmsLog_notice("Var %s NOT found in the var table. \n", varName );
   }
}

int cgiVoiceCctkDigitMapUpload(FILE *fs, int cl)
{
   int ret = WEB_STS_OK, boundSize = 0;
   char buf[BUFLEN_1024]={0}, bound[BUFLEN_256]={0};
   char *pdest = NULL;
   UBOOL8 isTerminated = FALSE;

   cmsLog_debug("%s() #####", __FUNCTION__);
   // Read the first UPLOAD_BOUND_SIZE(256) bytes of the image.
   httpd_gets(bound, sizeof(bound));

   boundSize = cmsMem_strnlen(bound, sizeof(bound), &isTerminated) - 2;
   if (!isTerminated || boundSize <= 0)
   {
      cmsLog_error("Failed to find bound within the first %d bytes", sizeof(bound));
      return WEB_STS_ERROR;
   }
   bound[boundSize] = '\0';

   // get Content-Disposition: form-data; name="filename"; filename="test"
   // check filename, if "", user click no filename and report
   httpd_gets(buf, sizeof(buf));

   if ((pdest = strstr(buf, "filename=")) == NULL)
   {
      cmsLog_error("could not find filename within the first %d bytes", sizeof(buf));
      cgiWriteMessagePage(fs, "Message", "Invalid file name, please try again", 0);
      return WEB_STS_ERROR;
   }
   pdest += (strlen("filename=") - 1);
   if (*pdest == '"' && *(pdest + 1) == '"')
   {
      cmsLog_error("No filename selected");
      cgiWriteMessagePage(fs, "Message", "Invalid file name, please try again", 0);
      return WEB_STS_ERROR;
   }
   else
   {
      cmsLog_debug("filename %s", pdest);
   }

   // get [Content-Type: text/plain] and NL (cr/lf) and discard them
   httpd_gets(buf, sizeof(buf));
   if ((pdest = strstr(buf, "text/plain")) == NULL)
   {
      cmsLog_error("cctk digit map should be plain text format");
      cgiWriteMessagePage(fs, "Message", "Invalid format, must be plain text file, please try again", 0);
      return WEB_STS_ERROR;
   }

   httpd_gets(buf, sizeof(buf));

   cctk_upload = (char *)cmsMem_alloc( cl+1, ALLOC_ZEROIZE );
   if ( cctk_upload == NULL )
   {
      cmsLog_error( "cgiVoiceCctkDigitMapUpload: could not allocate memory. \n");
      return WEB_STS_ERROR;
   }
   else
   {
      upload_size = cl;

      // read the CCTK digitmap from file and write them to memory
      while (!feof(fs))
      {
         // initialize line buffer
         memset(buf, 0, BUFLEN_1024);

         if (httpd_gets(buf, BUFLEN_1024) == TRUE)
         {
            // if it reaches the last upload bound then stop
            if (strstr(buf, "-----") != NULL)
               break;

            if(strlen(cctk_upload)+strlen(buf) <= cl)
            {
               strncat(cctk_upload, buf, strlen(buf));
            }
            else
            {
               cmsLog_error("The digit map size is over the content length %d, trunked", cl);
            }
         }
      }

      // read pass the last upload bound
      while (httpd_gets(buf, BUFLEN_1024) == TRUE);
   }

   return ret;
}


void cgiVoiceStart(char *query, FILE *fs)
{

   /*
    * Protect against cross site forgery attacks
    * Note: this check is skipped for voice in do_cgi_cmd() as voice
    * commands does not have an action parameter to differentiate
    * between View/Set.
    */
   if (1)
   {
      char tmpBuf[BUFLEN_64];

      cgiGetValueByName(query, "sessionKey", tmpBuf);
      cgiUrlDecode(tmpBuf);
      cgiSetVar("sessionKey", tmpBuf);

      if(cgiValidateSessionKey(fs, NULL) != CMSRET_SUCCESS)
      {
         /*sessionkey validation failed*/
         return;
      }

   }

   /* Set parameters in MDM */
   setMdmParameters( query );

#ifdef BRCM_CMS_BUILD
   /* Write datamodel to flash */
   dalVoice_Save();
#endif /* BRCM_CMS_BUILD */

#ifdef BRCM_BDK_BUILD
   /* Write datamodel to flash - do not lock, may take a long time */
   cmsMgm_saveConfigToFlash();
#endif /* BRCM_BDK_BUILD */

   /* Start Voice */
   DAL_VOICE_PARMS parms = { 0 }; /* Used for dal functions */
   dalVoice_mapSpNumToVpInst( 0, &parms.op[0] );
   dalVoice_SetVoiceMsgReq( &parms, CMS_MSG_VOICE_START );

   /* Sleep a bit before redrawing the page
    ** in order to read current status of the voice app (up or down)*/
   usleep( SLEEP_2SEC  );

   reDisplayPage( query, fs );
}

void cgiVoiceStop(char *query, FILE *fs)
{
   /*
    * Protect against cross site forgery attacks
    * Note: this check is skipped for voice in do_cgi_cmd() as voice
    * commands does not have an action parameter to differentiate
    * between View/Set.
    */
   if (1)
   {
      char tmpBuf[BUFLEN_64];

      cgiGetValueByName(query, "sessionKey", tmpBuf);
      cgiUrlDecode(tmpBuf);
      cgiSetVar("sessionKey", tmpBuf);

      if(cgiValidateSessionKey(fs, NULL) != CMSRET_SUCCESS)
      {
         /*sessionkey validation failed*/
         return;
      }

   }
   /* Set parameters in MDM */
   setMdmParameters( query );

#ifdef BRCM_CMS_BUILD
   /* Write datamodel to flash */
   dalVoice_Save();
#endif /* BRCM_CMS_BUILD */

#ifdef BRCM_BDK_BUILD
   /* Write datamodel to flash - do not lock, may take a long time */
   cmsMgm_saveConfigToFlash();
#endif /* BRCM_BDK_BUILD */

   /* Stop Voice */
   DAL_VOICE_PARMS parms = { 0 }; /* Used for dal functions */
   dalVoice_mapSpNumToVpInst( 0, &parms.op[0] );
   dalVoice_SetVoiceMsgReq( &parms, CMS_MSG_VOICE_STOP );

   /* Sleep a bit before redrawing the page
   ** in order to read current status of the voice app (up or down)*/
   usleep( SLEEP_3SEC  );

   /* Redraw page */
   reDisplayPage( query, fs );
}

void cgiVoiceApply(char *query, FILE *fs)
{
   /*
    * Protect against cross site forgery attacks
    * Note: this check is skipped for voice in do_cgi_cmd() as voice
    * commands does not have an action parameter to differentiate
    * between View/Set.
    */
   if (1)
   {
      char tmpBuf[BUFLEN_64];

      cgiGetValueByName(query, "sessionKey", tmpBuf);
      cgiUrlDecode(tmpBuf);
      cgiSetVar("sessionKey", tmpBuf);

      if(cgiValidateSessionKey(fs, NULL) != CMSRET_SUCCESS)
      {
         /*sessionkey validation failed*/
         return;
      }

   }
   /* Set parameters in MDM */
   setMdmParameters( query );

#ifdef BRCM_CMS_BUILD
   /* Write datamodel to flash */
   dalVoice_Save();
#endif /* BRCM_CMS_BUILD */

#ifdef BRCM_BDK_BUILD
   /* Write datamodel to flash - do not lock, may take a long time */
   cmsMgm_saveConfigToFlash();
#endif /* BRCM_BDK_BUILD */

   /* Sleep a bit before redrawing the page
   ** in order to read current status of the voice app (up or down)*/
   usleep( SLEEP_100mSEC  );

   /* Redraw page */
   reDisplayPage( query, fs );
}

void cgiVoiceCctkUpload(char *query, FILE *fs)
{
   /*
    * Protect against cross site forgery attacks 
    * Note: this check is skipped for voice in do_cgi_cmd() as voice 
    * commands does not have an action parameter to differentiate
    * between View/Set.
    */
   if (1) 
   {
      char tmpBuf[BUFLEN_64];

      cgiGetValueByName(query, "sessionKey", tmpBuf);
      cgiUrlDecode(tmpBuf);
      cgiSetVar("sessionKey", tmpBuf);

      if(cgiValidateSessionKey(fs, NULL) != CMSRET_SUCCESS)
      {
         /*sessionkey validation failed*/
         return;
      }

   }
   /* Set parameters in MDM */
   setMdmParameters( query );

#ifdef BRCM_CMS_BUILD
   /* Write datamodel to flash */
   dalVoice_Save();
#endif /* BRCM_CMS_BUILD */
   
#ifdef BRCM_BDK_BUILD
   /* Write datamodel to flash - do not lock, may take a long time */
   cmsMgm_saveConfigToFlash();
#endif /* BRCM_BDK_BUILD */

   /* Sleep a bit before redrawing the page
   ** in order to read current status of the voice app (up or down)*/
   usleep( SLEEP_100mSEC  );

   /* Redraw page */
   reDisplayPage( query, fs );
}


void cgiVoiceRefresh(char *query, FILE *fs)
{
   reDisplayPage( query, fs );
}

#if defined( DMP_X_BROADCOM_COM_NTR_1 )
void cgiVoiceRestore(char *query, FILE *fs)
{
   dalVoice_SetNtrDefaults(NULL, NULL);

   reDisplayPage( query, fs );
}
#endif

void cgiVoiceSetDefault(char *query, FILE *fs)
{
   /*
    * Protect against cross site forgery attacks
    * Note: this check is skipped for voice in do_cgi_cmd() as voice
    * commands does not have an action parameter to differentiate
    * between View/Set.
    */
   if (1)
   {
      char tmpBuf[BUFLEN_64];

      cgiGetValueByName(query, "sessionKey", tmpBuf);
      cgiUrlDecode(tmpBuf);
      cgiSetVar("sessionKey", tmpBuf);

      if(cgiValidateSessionKey(fs, NULL) != CMSRET_SUCCESS)
      {
         /*sessionkey validation failed*/
         return;
      }

   }

   /* Write datamodel to flash */
   DAL_VOICE_PARMS parms = { 0 }; /* Used for dal functions */
   dalVoice_mapSpNumToVpInst( 0, &parms.op[0] );
   dalVoice_SetVoiceDefaults( &parms, MDMVS_ON );

#ifdef BRCM_CMS_BUILD
   /* Write datamodel to flash */
   dalVoice_Save();
#endif /* BRCM_CMS_BUILD */

#ifdef BRCM_BDK_BUILD
   /* Write datamodel to flash - do not lock, may take a long time */
   cmsMgm_saveConfigToFlash();
#endif /* BRCM_BDK_BUILD */

   /* Sleep a bit before redrawing the page
   ** in order to read current status of the voice app (up or down)*/
   usleep( SLEEP_2SEC  );

   /* Redraw page */
   reDisplayPage( query, fs );
}

/****************************************************************************
* FUNCTION:    formatCodecList
*
* PURPOSE:     Remove X_BROADCOM_COM_ prefix from codecs that contain it for display
*              purposes.
*
* PARAMETERS:  varObj [IN/OUT] -  codec list to be reformatted
*
* RETURNS:
*
* NOTE:
*
****************************************************************************/
static void formatCodecList( char* varObj )
{
   char  delim[2] = ",";
   char *pToken = NULL, *pLast = NULL, *pPrefix = NULL;;
   char  tempBuf[TEMP_CHARBUF_SIZE];
   char  tempCodecList[strlen(varObj)+ 1]; /* The redone list can only be smaller */

   memset( tempBuf, 0, TEMP_CHARBUF_SIZE );

   /* Redo the codec list, one codec at a time */
   pToken = strtok_r( varObj, delim, &pLast );
   if ( pToken != NULL )
   {
      /* Check for X_BROADCOM_COM_ prefix, remove, print 1st codec */
      if( (pPrefix = strstr( pToken, "X_BROADCOM_COM_" )) != NULL )
      {      
         strncpy(tempBuf, (pPrefix + strlen( "X_BROADCOM_COM_" )), sizeof(tempBuf)-1);
         tempBuf[sizeof(tempBuf)-1] = '\0';       
         sprintf(tempCodecList, "%s", tempBuf);
         /* Reset buffer */
         memset( tempBuf, 0, TEMP_CHARBUF_SIZE );
      }
      else
      {
         sprintf(tempCodecList, "%s", pToken);
      }
   }

   while ( pToken != NULL )
   {
      /* Find next Codec in list */
      pToken = strtok_r( NULL, delim, &pLast );
      if ( pToken != NULL )
      {
         /* If found, check for X_BROADCOM_COM_ prefix, remove, reprint Codec */
         cmsUtl_strcat(tempCodecList, ",");
         if( (pPrefix = strstr( pToken, "X_BROADCOM_COM_" )) != NULL )
         {
            strncpy(tempBuf, (pPrefix + strlen( "X_BROADCOM_COM_" )), sizeof(tempBuf)-1);
            tempBuf[sizeof(tempBuf)-1] = '\0'; 
            cmsUtl_strcat(tempCodecList, tempBuf);
            /* Reset buffer */
            memset( tempBuf, 0, TEMP_CHARBUF_SIZE );
         }
         else
         {
            cmsUtl_strcat(tempCodecList, pToken);
         }
      }
   }
   varObj[0] = '\0';
   cmsUtl_strcpy( varObj, tempCodecList );
}

/****************************************************************************
* FUNCTION:    setMdmParameters
*
* PURPOSE:     Set the parameters in MDM based on the query given by the Web page.
*
* PARAMETERS:  query    [IN]  -  query given by the Web page
*
* RETURNS:
*
* NOTE:
*
****************************************************************************/
static void setMdmParameters( char* query )
{
   void* webVarValue;
   char  newWebVarName[MAX_WEBVAR_NAME_LEN];
   SIP_PARM_TABLE* pSipParmTable;
   int numLines, numSP;

   /* Allocate memory for the parameter to be obtained from the Web GUI query. */
   webVarValue = cmsMem_alloc( WEB_MEGA_BUF_SIZE_MAX, ALLOC_ZEROIZE );
   if ( webVarValue == NULL )
   {
      cmsLog_error( "Could not get allocate memory for parameter. \n");
      return;
   }

   /* Iterate through the table to read the parameters passed through the query */
   pSipParmTable = sipParmTable;
   while ( pSipParmTable->webVarName != NULL )
   {
      DAL_VOICE_PARMS parms;
      int line, vp, acnt, sp;

      numSP = (pSipParmTable->perSP == TRUE) ? getNumSp() : 1;

      for ( sp = 0; sp < numSP; sp++ )
      {
         numLines = (pSipParmTable->perLine == TRUE) ? getNumLinesPerSp(sp) : 1;

         /* Map spNum to vpInst */
         if ( (dalVoice_mapSpNumToVpInst( sp, &vp)) != CMSRET_SUCCESS )
         {
            cmsLog_error( "Cannot map spNum to vpInst for sp: %d, using vp of 1!\n", sp );
            vp = 1;
         }

         /* Set the values in MDM for all lines (if the parameter is per line). */
         for ( acnt = 0; acnt < numLines; acnt++ )
         {
            /* Map acnt */
            if ( (dalVoice_mapAcntNumToLineInst( vp, acnt, &line)) != CMSRET_SUCCESS )
            {
               cmsLog_error( "Cannot map spNum to vpInst for sp: %d, using vp of 1!\n", sp );
               vp = 1;
            }

            if ( pSipParmTable->perSP == TRUE )
            {
               if ( pSipParmTable->perLine == TRUE )
               {
                  /* Append the service provider id and line id to the name in the table if the parameter is per
                  ** service provider and per line id.  For example, "extension" (name in table) becomes extension0_0
                  ** extension0_1, extension1_0, etc. so that it matches the names passed through the query and thus
                  ** cgiGetValueByName succeeds. */
                  snprintf( newWebVarName, MAX_WEBVAR_NAME_LEN, "%s%d_%d", pSipParmTable->webVarName, sp, acnt );
               }
               else
               {
                  /* Append the service provider id to the name in the table if the parameter is per service provider
                  ** For example, "proxyAddr" (name in table) becomes proxyAddr0, proxyAddr1, etc.
                  ** so that it matches the names passed through the query and thus cgiGetValueByName succeeds. */
                  snprintf( newWebVarName, MAX_WEBVAR_NAME_LEN, "%s%d", pSipParmTable->webVarName, sp);
               }
            }
            else
            {
               /* Use the same name from the table if the parameter is not per service provider and per line .*/
               snprintf( newWebVarName, MAX_WEBVAR_NAME_LEN, "%s", pSipParmTable->webVarName);
            }

            /* Get the parameter from the Web query */
            if( cgiGetValueByNameSafe(query, newWebVarName, NULL, (char*)webVarValue, WEB_BUF_SIZE_MAX) == CGI_STS_OK )
            {
               prepareGetSetParms( pSipParmTable->numArgs, sp, line, vp, &parms );

               /* handle upload cctk digitmap */
               if( !cmsUtl_strcmp( pSipParmTable->webVarName, "CctkDigitMap" ) && cctk_upload != NULL && upload_size > 0 )
               {
               cmsLog_debug(" replace variable %s for sp %d acnt %d with upload content\n", newWebVarName, sp, acnt);
                  memcpy(webVarValue, cctk_upload, (upload_size >= WEB_MEGA_BUF_SIZE_MAX)?WEB_MEGA_BUF_SIZE_MAX-1:upload_size);
                  cmsMem_free( cctk_upload );
                  upload_size = 0;
               }

               /* Set the values in MDM */
               if ( pSipParmTable->dalVoice_setFunc != NULL )
               {
                  pSipParmTable->dalVoice_setFunc( &parms, webVarValue );
               }
               memset( &parms, 0, sizeof(DAL_VOICE_PARMS) );
            }
            else
            {
               cmsLog_debug("Cannot get the parameter from the web query for variable %s for sp %d acnt %d\n", newWebVarName, sp, acnt);
            }
         }
      }
      pSipParmTable++;
   }

   cmsMem_free( webVarValue );
}


/****************************************************************************
* FUNCTION:    reDisplayPage
*
* PURPOSE:     Re-display the page based on the query submitted by the Web page.
*              This function will re-display the view from which the query
*              was submitted, For example, if the Web page submitted a form from a
*              basic view, this function will redisplay the basic view.
*
* PARAMETERS:  query    [IN]  -  query given by the Web page
*              fs       [IN]  -  pointer to the web file stream
*
* RETURNS:
*
* NOTE:
*
****************************************************************************/
static void reDisplayPage( char* query, FILE* fs )
{
   char currentView[MAX_VIEW_LEN];
   char path[BUFLEN_1024];

   memset( currentView, 0, sizeof(currentView) );

   /* Get the current view (it's passed through the query by the HTML/Javascript code) */
   if ( cgiGetValueByName( query, VIEW_CURRENT, currentView ) != CGI_STS_OK )
   {
      cmsLog_error( "Could not extract value for parameter from the query. \n" );
   }

   /* Re-display the page based on the current view */
   if ( strncmp( currentView, VIEW_ADVANCED, MAX_VIEW_LEN ) == 0 )
   {
      makePathToWebPage( path, HTTPD_BUFLEN_10K, HTMLPAGE_ADVANCED );
   }
   else
   if ( strncmp( currentView, VIEW_DEBUG, MAX_VIEW_LEN ) == 0 )
   {
      makePathToWebPage( path, HTTPD_BUFLEN_10K, HTMLPAGE_DEBUG );
   }
#if defined( DMP_X_BROADCOM_COM_NTR_1 )
   else
   if ( strncmp( currentView, VIEW_NTR, MAX_VIEW_LEN ) == 0 )
   {
      makePathToWebPage( path, HTTPD_BUFLEN_10K, HTMLPAGE_NTR );
   }
#endif /* DMP_X_BROADCOM_COM_NTR_1 */
   else
   if ( strncmp( currentView, VIEW_CCTK, MAX_VIEW_LEN ) == 0 )
   {
      makePathToWebPage( path, HTTPD_BUFLEN_10K, HTMLPAGE_CCTK );
   }
   else
   {
      /* Default view is basic */
      makePathToWebPage( path, HTTPD_BUFLEN_10K, HTMLPAGE_BASIC );
   }

   do_ej( path, fs );
}


/****************************************************************************
* FUNCTION:    prepareGetSetParms
*
* PURPOSE:     Prepare the parameter structure before getting/setting a value.
*
* PARAMETERS:  numArgs  [IN]  -  number of arguments for the specific get/set
*              spIndex  [IN]  -  index of the service provider for the specific get/set
*              lineIndex[IN]  -  index of the line for the specific get/set (1-based)
*              parms    [OUT] -  parameter structure used for get/set
*
* RETURNS:
*
* NOTE: THIS FUNCTION MUST BE CHANGED WHEN MULTIPLE VOICE PROFILE/ADD/DELETE LINE IS SUPPORTED
*
****************************************************************************/
static void prepareGetSetParms( int numArgs, int spIndex, int lineIndex, int vpIndex, DAL_VOICE_PARMS* parms )
{

   memset((void *)parms, 0, sizeof(DAL_VOICE_PARMS));

   /* Use HTTPD's message handle */
   parms->msgHandle = msgHandle;

   /* Check if we need to provide a voiceprofile instance number */
   if ( numArgs > 0 )
   {
      /* Hard code voice profile instance to 1 */
      if (vpIndex >= 0)
      {
         parms->op[0] = vpIndex;
      }
      else{
         parms->op[0] = 1;
      }
   }
   else
   {
      /* Map spIndex to service instance number */
      dalVoice_mapSpNumToSvcInst( spIndex, &parms->op[0] );
   }

   /* Check if we need to provide a line instance number */
   if ( numArgs > 1 )
   {
      /* Assign line instance number */
      parms->op[1] = lineIndex;
   }
}

/****************************************************************************
* FUNCTION:    getNumLinesPerSp
*
* PURPOSE:     Get number of configured service providers
*
* PARAMETERS:
*
* RETURNS:     number of configured service providers
*
* NOTE: Function needs to change if multiple voice profiles are supported
*
****************************************************************************/
static int getNumSp( void )
{
   int numSp;

   if ( dalVoice_GetNumSrvProv( &numSp ) != CMSRET_SUCCESS )
   {
      cmsLog_error( "Could not get max service provider value Hard-coding to 1 sp! \n" );
      return 1;
   }
   else
   {
      return numSp;
   }
}


/****************************************************************************
* FUNCTION:    getNumLinesPerSp
*
* PURPOSE:     Get the number of configured lines per service provider
*
* PARAMETERS:
*
* RETURNS:     number of configured lines
*
* NOTE: Function needs to change if multiple voice profiles are supported
*
****************************************************************************/
static int getNumLinesPerSp( int spNum )
{
   int numAcc;

   if ( dalVoice_GetNumAccPerSrvProv( spNum, &numAcc ) != CMSRET_SUCCESS )
   {
      cmsLog_error( "Could not get max line value for sp: %d. Hard-coding to 0 lines! \n", spNum );
      return 0;
   }
   else
   {
      return numAcc;
   }
}

/****************************************************************************
* FUNCTION:    getVoiceSipImpl
*
* PURPOSE:     Get whether SIP is enabled with CMGR/CCTK support.
*
* PARAMETERS:
*
**  RETURNS:   CMSRET_SUCCESS
*
* NOTE:
*
****************************************************************************/
static CmsRet getVoiceSipImpl(DAL_VOICE_PARMS *parms, char *sipImpl, unsigned int length )
{
   snprintf( (char*)sipImpl, length, "1" );
   return CMSRET_SUCCESS;
}

static CmsRet getEptAppStatus(DAL_VOICE_PARMS *parms, char *data, unsigned int length )
{
   snprintf(data, length, "0");
#ifdef EPTAPPLOAD
   snprintf(data, length, "1");
#endif
   return CMSRET_SUCCESS;
}

/****************************************************************************
* FUNCTION:    getVoiceProvImpl
*
* PURPOSE:     Get the voice provisioning implementation
*
* PARAMETERS:  provImpl - Writes "1" for TR-104v1, "2" for TR-104v2
*
**RETURNS:     CMSRET_SUCCESS
*
* NOTE:
*
****************************************************************************/
static CmsRet getVoiceProvImpl(DAL_VOICE_PARMS *parms, char *provImpl, unsigned int length )
{
   snprintf( (char*)provImpl, length, "1" );

   return CMSRET_SUCCESS;
}

#endif /* DMP_VOICE_SERVICE_1 */
#endif /* BRCM_VOICE_SUPPORT */

