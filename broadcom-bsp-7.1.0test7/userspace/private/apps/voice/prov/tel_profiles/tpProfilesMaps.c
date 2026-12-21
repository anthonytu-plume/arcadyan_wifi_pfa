/****************************************************************************
*
* <:copyright-BRCM:2013:proprietary:voice 
* 
*    Copyright (c) 2013 Broadcom 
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
****************************************************************************
*    Filename: tpProfilesMaps.c
*
****************************************************************************
*    Description:
*
*     This file contains various mapping tables.
*     All the tag names, variable names and value strings in the profile file 
*     should match to the corresponding table listed in this file.
*     The locale profile parser is not case sensitive, however, some upper case 
*     letters should be used for readability. 
*
****************************************************************************/

/* ---- Include Files ---------------------------------------- */
#include "tpPrivate.h"
#include <stdlib.h>

/* ---- Private Function Prototypes -------------------------- */
extern void  provIntValueProc(char *tagName, const void *datap);
extern void  HighVringSupportProc(char *tagName, const void *datap);
extern void  countryTagProc(char *tagName, const void *datap);

extern void  noSteadyToneProc(char *tagName, const void *datap);
extern void  tonesProc(char *tagName, const void *datap);
extern void  profileRepetProc(char *tagName, const void *datap);
extern void  toneNameProc(char *tagName, const void *datap);

extern void  frequenciesProc(char *tagName, const void *datap);
extern void  modulatePercentProc(char *tagName, const void *datap);
extern void  modulateToneProc(char *tagName, const void *datap);
extern void  silenceDurationProc(char *tagName, const void *datap);
extern void  soundDurationProc(char *tagName, const void *datap);
extern void  toneRepetProc(char *tagName, const void *datap);

extern void  levelProc(char *tagName, const void *datap);
extern void  hertzProc(char *tagName, const void *datap);

extern void  ringNameProc(char *tagName, const void *datap);
extern void  patternTypeProc(char *tagName, const void *datap);
extern void  patternProc(char *tagName, const void *datap);

extern void  cidModeProc(char *tagName, const void *datap);
extern void  cidSigProtProc(char *tagName, const void *datap);
extern void  vmwiModeProc(char *tagName, const void *datap);
extern void  vmwiSigProtProc(char *tagName, const void *datap);
extern void  vmwiMsgFormatProc(char *tagName, const void *datap);
extern void  ringWaveformProc(char *tagName, const void *datap);
extern void  pteAdmProc(char *tagName, const void *datap);


extern const TAG_MAP frequencyTagMap[];
extern const TAG_MAP toneTagMap[];
extern const TAG_MAP toneProfileTagMap[];

extern void  CIDFskParmsNameProc(char *tagName, const void *datap);
extern void  amplitudeProc(char *tagName, const void *datap);
extern void  markFrequencyProc(char *tagName, const void *datap);
extern void  spaceFrequencyProc(char *tagName, const void *datap);
extern void  startNumSeizesProc(char *tagName, const void *datap);
extern void  startNumMarksProc(char *tagName, const void *datap);

extern void  CIDDtmfParmsNameProc(char *tagName, const void *datap);
extern void  dbLevelProc(char *tagName, const void *datap);
extern void  pulseTimeProc(char *tagName, const void *datap);
extern void  startCodeProc(char *tagName, const void *datap);
extern void  endCodeProc(char *tagName, const void *datap);
extern void  privateCodeProc(char *tagName, const void *datap);
extern void  unavailCodeProc(char *tagName, const void *datap);
extern void  errorCodeProc(char *tagName, const void *datap);
extern void  redirectingCodeProc(char *tagName, const void *datap);
extern void  informationCodeProc(char *tagName, const void *datap);
extern void  DTMFpauseTimeoutProc(char *tagName, const void *datap);
extern void  DTMFsessionTimeoutProc(char *tagName, const void *datap);
extern void  ringAfterClidTimeoutProc(char *tagName, const void *datap);


/* ---- Private Constants -------------------------- */

/* This stucture maps the tag name to the endpoint provision item
defined in EPPROV in endpt.h */
const TAG_PROV_MAP tagProvItemMap[] = {
{ "generalRing",         EPPROV_RGCadence           },
{ "splashRing",          EPPROV_RSCadence           },
{ "ring0",               EPPROV_R0Cadence           },
{ "ring1",               EPPROV_R1Cadence           },  
{ "ring2",               EPPROV_R2Cadence           },
{ "ring3",               EPPROV_R3Cadence           }, 
{ "ring4",               EPPROV_R4Cadence           },
{ "ring5",               EPPROV_R5Cadence           },
{ "ring6",               EPPROV_R6Cadence           }, 
{ "ring7",               EPPROV_R7Cadence           },

{ "ToneBusy",            EPPROV_ToneBusy            },   
{ "ToneConfirmation",    EPPROV_ToneConfirmation    }, 
{ "ToneDial",            EPPROV_ToneDial            }, 
{ "ToneMessageWaiting",  EPPROV_ToneMessageWaiting  },
{ "ToneOffHookWarning",  EPPROV_ToneOffHookWarning  },
{ "ToneRingBack",        EPPROV_ToneRingBack        },
{ "ToneReOrder",         EPPROV_ToneReOrder         },
{ "ToneStutterdial",     EPPROV_ToneStutterdial     }, 
{ "ToneCallWaiting",     EPPROV_ToneCallWaiting     },
{ "ToneCallWaiting1",    EPPROV_ToneCallWaiting1    },
{ "ToneCallWaiting2",    EPPROV_ToneCallWaiting2    },
{ "ToneCallWaiting3",    EPPROV_ToneCallWaiting3    },
{ "ToneCallWaiting4",    EPPROV_ToneCallWaiting4    }, 
{ "ToneAlertingSignal",  EPPROV_ToneAlertingSignal  },
{ "ToneSpecialDial",     EPPROV_ToneSpecialDial     },
{ "ToneSpecialInfo",     EPPROV_ToneSpecialInfo     },
{ "ToneRelease",         EPPROV_ToneRelease         }, 
{ "ToneCongestion",      EPPROV_ToneCongestion      }, 
{ "ToneCongestion1",      EPPROV_ToneCongestion1    }, 
{ "ToneUserDefined1",    EPPROV_ToneUserDefined1    },
{ "ToneUserDefined2",    EPPROV_ToneUserDefined2    },
{ "ToneUserDefined3",    EPPROV_ToneUserDefined3    },
{ "ToneUserDefined4",    EPPROV_ToneUserDefined4    },
{ "ToneUserDefined5",    EPPROV_ToneUserDefined5    },
{ "ToneUserDefined6",    EPPROV_ToneUserDefined6    },
{ "ToneCallingCard",     EPPROV_CallingCard         },

{ "MinHookFlash",        EPPROV_MinHookFlash        },
{ "MaxHookFlash",        EPPROV_MaxHookFlash        },
{ "PlsDlInterdigitTime", EPPROV_PlsDlInterdigitTime },
{ "PlsDlMinMakeTime",    EPPROV_PlsDlMinMakeTime    },
{ "PlsDlMaxMakeTime",    EPPROV_PlsDlMaxMakeTime    },
{ "PlsDlMinBreakTime",   EPPROV_PlsDlMinBreakTime   },
{ "PlsDlMaxBreakTime",   EPPROV_PlsDlMaxBreakTime   },
{ "MinConnect",          EPPROV_MinConnect          },
{ "MinDisconnect",       EPPROV_MinDisconnect       },
{ "CIDMode",             EPPROV_CIDMode             },    
{ "CIDFskAfterRing",     EPPROV_CIDFskAfterRing     },
{ "CIDFskAfterDTAS",     EPPROV_CIDFskAfterDTAS     },
{ "CIDFskAfterRPAS",     EPPROV_CIDFskAfterRPAS     }, 
{ "CIDRingAfterFSK",     EPPROV_CIDRingAfterFSK     },
{ "CIDDTASAfterLR",      EPPROV_CIDDTASAfterLR      },
{ "CIDSigProtocol",      EPPROV_CIDSigProtocol      },
{ "VMWIMode",            EPPROV_VMWIMode            },
{ "VMWIFskAfterDTAS",    EPPROV_VMWIFskAfterDTAS    },
{ "VMWIFskAfterRPAS",    EPPROV_VMWIFskAfterRPAS    },
{ "VMWIDTASAfterLR",     EPPROV_VMWIDTASAfterLR     },
{ "VMWISigProtocol",     EPPROV_VMWISigProtocol     },
{ "VMWIMsgFormat",       EPPROV_VMWIMsgFormat       },
{ "DtmfDbLevel",         EPPROV_DtmfDbLevel         },  
{ "DtmfPulseTime",       EPPROV_DtmfPulseTime       },
{ "PowerRingFrequency",  EPPROV_PowerRingFrequency  }, 
{ "RingWaveform",        EPPROV_RingWaveform        },
{ "RingVoltage",         EPPROV_RingVoltage         }, 
{ "RingDCOffset",        EPPROV_RingDCOffset        }, 
{ "PteDetectAdmin",      EPPROV_PteDetectAdmin      },
{ "PteMinDetectPower",   EPPROV_PteMinDetectPower   },    
{ "PveEgressVolume",     EPPROV_PveEgressVolume     },
{ "CallWtgDelay",        EPPROV_CallWtgDelay        }, 
{ "CallWtgMaxRep",       EPPROV_CallWtgMaxRep       },
{ "HighVoltageRingSupport",EPPROV_HighVring         },
{ "CIDFskParms",         EPPROV_CIDFskParms         },
{ "CIDDtmfParms",        EPPROV_CIDDtmfParms        },
{ NULL,                  EPPROV_LastItem            }};

/* This table maps the elements of VRG_RING_PROFILE defined 
in vrgRing.h.  For how to create the short or long ring pattern, 
Please refer to vrgRing.h. */
const TAG_MAP ringProfileTagMap[] = {
{ "name",                        NULL,    ringNameProc    },   
{ "longPattern",                 NULL,    patternTypeProc },
{ "pattern",                     NULL,    patternProc    },
{ NULL,                          NULL,    NULL            }};

const TAG_MAP frequencyTagMap[] = {
{ "hertz",                       NULL,   hertzProc        },
{ "level",                       NULL,   levelProc        },
{ NULL,                          NULL,   NULL             }};

const TAG_MAP toneTagMap[] = {
{ "repetitions",                 NULL,   toneRepetProc       }, 
{ "soundDuration",               NULL,   soundDurationProc   },
{ "silenceDuration",             NULL,   silenceDurationProc },
{ "modulateTone",                NULL,   modulateToneProc    },
{ "modulatePercent",             NULL,   modulatePercentProc },
{ "frequencies",                 NULL,   frequenciesProc     },
{ "frequency",        frequencyTagMap,   NULL                },
{ NULL,                          NULL,   NULL                }};

/* This table maps the elements of VRG_TONE_SPEC defined
in vrgTone.h.  Please check the explanation of the meaning of
each element in vrgTone.h */
const TAG_MAP toneProfileTagMap[] = {
{ "toneName",                    NULL,   toneNameProc     }, 
{ "repetitions",                 NULL,   profileRepetProc },
{ "tones",                       NULL,   tonesProc        },
{ "noSteadyTone",                NULL,   noSteadyToneProc }, 
{ "tone",                  toneTagMap,   NULL             },
{ NULL,                          NULL,   NULL             }};


/* This table maps the elements of VRG_CLASS_FSK defined
in endpt.h. Please check the explanation of the meaning of
each element in endpt.h  */
const TAG_MAP CIDFskParmsTagMap[] = {
{ "CIDFskParmsName",             NULL,   CIDFskParmsNameProc     }, 
{ "amplitude",                   NULL,   amplitudeProc     }, 
{ "markFrequency",               NULL,   markFrequencyProc },
{ "spaceFrequency",              NULL,   spaceFrequencyProc},
{ "startNumSeizes",              NULL,   startNumSeizesProc}, 
{ "startNumMarks",               NULL,   startNumMarksProc },
{ NULL,                          NULL,   NULL             }};


/* This table maps the elements of VRG_CLASS_DTMF defined
in endpt.h. Please check the explanation of the meaning of
each element in endpt.h  */
const TAG_MAP CIDDtmfParmsTagMap[] = {
{ "CIDDtmfParmsName",     NULL,        CIDDtmfParmsNameProc}, 
{ "dbLevel",              NULL,            dbLevelProc     }, 
{ "pulseTime",            NULL,              pulseTimeProc },
{ "startCode",            NULL,               startCodeProc},
{ "endCode",              NULL,                 endCodeProc}, 
{ "privateCode",          NULL,            privateCodeProc },
{ "unavailCode",          NULL,            unavailCodeProc },
{ "errorCode",            NULL,              errorCodeProc },
{ "redirectingCode",      NULL,        redirectingCodeProc },
{ "informationCode",      NULL,        informationCodeProc },
{ "DTMFpauseTimeout",     NULL,       DTMFpauseTimeoutProc },
{ "DTMFsessionTimeout",   NULL,     DTMFsessionTimeoutProc },
{ "ringAfterClidTimeout", NULL,   ringAfterClidTimeoutProc },
{ NULL,                   NULL,          NULL             }};

/* This table contains all the locale parameters. For multi-level
parameters such as tone profile, further tag mapping is needed. 
For single-level parameters such as CIDMode, a process function 
is provided for the particular parameters */
const TAG_MAP rootTagMap[] = {
{ "country",                     NULL,    countryTagProc   },
{ "toneProfile",    toneProfileTagMap,    NULL             },
{ "ringProfile",    ringProfileTagMap,    NULL             },
{ "MinHookFlash",                NULL,    provIntValueProc },
{ "MaxHookFlash",                NULL,    provIntValueProc },
{ "PlsDlInterdigitTime",         NULL,    provIntValueProc },
{ "PlsDlMinMakeTime",            NULL,    provIntValueProc },
{ "PlsDlMaxMakeTime",            NULL,    provIntValueProc },
{ "PlsDlMinBreakTime",           NULL,    provIntValueProc },
{ "PlsDlMaxBreakTime",           NULL,    provIntValueProc },
{ "MinConnect",                  NULL,    provIntValueProc },
{ "MinDisconnect",               NULL,    provIntValueProc },
{ "CIDMode",                     NULL,    cidModeProc      },    // CLASSSTM_TYPE_ONHOOK_RING_CLID
{ "CIDFskAfterRing",             NULL,    provIntValueProc },
{ "CIDFskAfterDTAS",             NULL,    provIntValueProc },
{ "CIDFskAfterRPAS",             NULL,    provIntValueProc }, 
{ "CIDRingAfterFSK",             NULL,    provIntValueProc },
{ "CIDDTASAfterLR",              NULL,    provIntValueProc },
{ "CallWtgDelay",                NULL,    provIntValueProc },
{ "HighVoltageRingSupport",      NULL,    HighVringSupportProc },    
{ "CIDSigProtocol",              NULL,    cidSigProtProc   },    //CLASS_SIG_TYPE_FSK_CLID
{ "VMWIMode",                    NULL,    vmwiModeProc     },    //CLASSSTM_TYPE_OSI_VMWI
{ "VMWIFskAfterDTAS",            NULL,    provIntValueProc },
{ "VMWIFskAfterRPAS",            NULL,    provIntValueProc },
{ "VMWIDTASAfterLR",             NULL,    provIntValueProc },
{ "VMWISigProtocol",             NULL,    vmwiSigProtProc  },    //CLSS_SIG_TYPE_FSK_VMWI
{ "VMWIMsgFormat",               NULL,    vmwiMsgFormatProc},    //VMWI_MODE_SDMF
{ "DtmfDbLevel",                 NULL,    provIntValueProc },  
{ "DtmfPulseTime",               NULL,    provIntValueProc },
{ "PowerRingFrequency",          NULL,    provIntValueProc }, 
{ "RingWaveform",                NULL,    ringWaveformProc },    //XDRV_RINGWAVEFORM_SINE
{ "RingVoltage",                 NULL,    provIntValueProc }, 
{ "RingDCOffset",                NULL,    provIntValueProc }, 
{ "PteDetectAdmin",              NULL,    pteAdmProc       },    //HAPI_PTE_ADM_N_AMERICA
{ "PteMinDetectPower",           NULL,    provIntValueProc },    
{ "PveEgressVolume",             NULL,    provIntValueProc },
{ "CIDFskParmsProfile",  CIDFskParmsTagMap,  NULL          },
{ "CIDDtmfParmsProfile", CIDDtmfParmsTagMap, NULL          },
{ NULL,                          NULL,       NULL          }};

/* This table maps the enum CLASSSTM_TYPE to the value strings
used in the profile file */
const CLASSSTM_MAP clidModeMap[] = {
{ "onhook_ring",    CLASSSTM_TYPE_ONHOOK_RING_CLID    },
{ "onhook_LRDTMF",  CLASSSTM_TYPE_ONHOOK_LRDTMF_CLID  },
{ "onhook_LRCARIR", CLASSSTM_TYPE_ONHOOK_LRCARIR_CLID },
{ "onhook_DTAS",    CLASSSTM_TYPE_ONHOOK_DTAS_CLID    },
{ "onhook_RPAS",    CLASSSTM_TYPE_ONHOOK_RPAS_CLID    },
{ "onhook_LRAS",    CLASSSTM_TYPE_ONHOOK_LRAS_CLID    },
{ "onhook_NOAS",    CLASSSTM_TYPE_ONHOOK_NOAS_CLID    },
{ "offhook",        CLASSSTM_TYPE_OFFHOOK_CLID        },
{ NULL,             0                                 }};

/* This table maps the enum CLASSSTM_TYPE to the value strings
used in the profile file */
const CLASSSTM_MAP vmwiModeMap[] = {
{ "OSI",     CLASSSTM_TYPE_OSI_VMWI  },
{ "DTAS",    CLASSSTM_TYPE_DTAS_VMWI },
{ "RPAS",    CLASSSTM_TYPE_RPAS_VMWI },
{ "LRAS",    CLASSSTM_TYPE_LRAS_VMWI },
{ NULL,      0                       }};

/* This table maps enum CLASS_SIG_TYPE in hdspClass.h to the 
value strings used in the profile file */ 
const CLASSSIG_MAP clidSigTypeMap[] = {
{ "FSK",     CLASS_SIG_TYPE_FSK_CLID  },
{ "DTMF",    CLASS_SIG_TYPE_DTMF_CLID },
{ NULL,      0                        }};

/* This table maps enum CLASS_SIG_TYPE in hdspClass.h to the 
value strings used in the profile file */ 
const CLASSSIG_MAP vmwiSigTypeMap[] = {
{ "FSK",     CLASS_SIG_TYPE_FSK_VMWI  },
{ "DTMF",    CLASS_SIG_TYPE_DTMF_VMWI },
{ NULL,      0                        }};

const VMWIDMF_MAP vmwiDMFMap[] = {
{ "SDMF", VMWI_MODE_SDMF },
{ "MDMF", VMWI_MODE_MDMF },
{ NULL,     0            }};

const RINGWAVE_MAP ringWaveMap[] = {
{ "sine",       RING_WAVEFORM_SINE       },
{ "trapezoid",  RING_WAVEFORM_TRAPEZOID  },
{ NULL,         0                        }};

/* This table maps enum HAPI_PTE_ADM in hapi_pte.h */
const PTEADM_MAP pteAdmMap[] = {
{ "n_america",  HAPI_PTE_ADM_N_AMERICA },
{ "general",    HAPI_PTE_ADM_GENERAL   },
{ "japan",      HAPI_PTE_ADM_JAPAN     },
{ "europe",     HAPI_PTE_ADM_EUROPE    },
{ "australia",  HAPI_PTE_ADM_AUSTRALIA },
{ "brazil",     HAPI_PTE_ADM_BRAZIL    },
{ NULL,         HAPI_PTE_ADM_MAXADM    }};

/* This table maps enum HAPI_PTE_DTMFDDGT in hapi_pte.h */
const PTE_DTMFDDGT_MAP pteDTMFDDGTMap[] = {
{ "DTMFERROR",   HAPI_PTE_DTMFDDGTERROR  },
{ "DTMF0",       HAPI_PTE_DTMFDDGT0  },
{ "DTMF1",       HAPI_PTE_DTMFDDGT1  },
{ "DTMF2",       HAPI_PTE_DTMFDDGT2  },
{ "DTMF3",       HAPI_PTE_DTMFDDGT3  },
{ "DTMF4",       HAPI_PTE_DTMFDDGT4  },
{ "DTMF5",       HAPI_PTE_DTMFDDGT5  },
{ "DTMF6",       HAPI_PTE_DTMFDDGT6  },
{ "DTMF7",       HAPI_PTE_DTMFDDGT7  },
{ "DTMF8",       HAPI_PTE_DTMFDDGT8  },
{ "DTMF9",       HAPI_PTE_DTMFDDGT9  },
{ "DTMFSTR",     HAPI_PTE_DTMFDDGTSTR},
{ "DTMFPND",     HAPI_PTE_DTMFDDGTPND},
{ "DTMFA",       HAPI_PTE_DTMFDDGTA  },
{ "DTMFB",       HAPI_PTE_DTMFDDGTB  },
{ "DTMFC",       HAPI_PTE_DTMFDDGTC  },
{ "DTMFD",       HAPI_PTE_DTMFDDGTD  },
{ NULL,             HAPI_PTE_DTMFDMAXDGT }};

/* This table maps the country code in ISO alpha-3 code to
the country enum defined in vrgCountry.h.
The country code is used as the prefix for the locale profile
file name e.g. USA_profile.xml */
const COUNTRY_MAP countryMap[] = {
#if VRG_COUNTRY_CFG_AUSTRALIA
{ VRG_COUNTRY_AUSTRALIA,             "AUS" },
#endif
#if VRG_COUNTRY_CFG_BELGIUM
{ VRG_COUNTRY_BELGIUM,               "BEL" },
#endif
#if VRG_COUNTRY_CFG_BRAZIL
{ VRG_COUNTRY_BRAZIL,                "BRA" },
#endif
#if VRG_COUNTRY_CFG_CHILE
{ VRG_COUNTRY_CHILE,                 "CHL" },
#endif
#if VRG_COUNTRY_CFG_CHINA
{ VRG_COUNTRY_CHINA,                 "CHN" },
#endif
#if VRG_COUNTRY_CFG_CZECH
{ VRG_COUNTRY_CZECH,                 "CZH" },
#endif
#if VRG_COUNTRY_CFG_DENMARK
{ VRG_COUNTRY_DENMARK,               "DNK" },
#endif
#if VRG_COUNTRY_CFG_ETSI
{ VRG_COUNTRY_ETSI,                  "ETS" },
#endif
#if VRG_COUNTRY_CFG_FINLAND
{ VRG_COUNTRY_FINLAND,               "FIN" },
#endif
#if VRG_COUNTRY_CFG_FRANCE
{ VRG_COUNTRY_FRANCE,                "FRA" },
#endif
#if VRG_COUNTRY_CFG_GERMANY
{ VRG_COUNTRY_GERMANY,               "DEU" },
#endif
#if VRG_COUNTRY_CFG_HUNGARY
{ VRG_COUNTRY_HUNGARY,               "HUN" },
#endif
#if VRG_COUNTRY_CFG_INDIA
{ VRG_COUNTRY_INDIA,                 "IND" },
#endif
#if VRG_COUNTRY_CFG_ITALY
{ VRG_COUNTRY_ITALY,                 "ITA" },
#endif
#if VRG_COUNTRY_CFG_JAPAN
{ VRG_COUNTRY_JAPAN,                 "JPN" },
#endif
#if VRG_COUNTRY_CFG_MEXICO
{ VRG_COUNTRY_MEXICO,                "MEX" },
#endif
#if VRG_COUNTRY_CFG_NETHERLANDS
{ VRG_COUNTRY_NETHERLANDS,           "NLD" },
#endif
#if VRG_COUNTRY_CFG_NEW_ZEALAND
{ VRG_COUNTRY_NEW_ZEALAND,           "NZL" },
#endif
#if VRG_COUNTRY_CFG_NORTH_AMERICA
{ VRG_COUNTRY_NORTH_AMERICA,         "USA" },
#endif
#if VRG_COUNTRY_CFG_POLAND
{ VRG_COUNTRY_POLAND,                "POL" },
#endif
#if VRG_COUNTRY_CFG_SPAIN
{ VRG_COUNTRY_SPAIN,                 "ESP" },
#endif
#if VRG_COUNTRY_CFG_SWEDEN
{ VRG_COUNTRY_SWEDEN,                "SWE" },
#endif
#if VRG_COUNTRY_CFG_NORWAY
{ VRG_COUNTRY_NORWAY,                "NOR" },
#endif
#if VRG_COUNTRY_CFG_SWITZERLAND
{ VRG_COUNTRY_SWITZERLAND,           "CHE" },
#endif
#if VRG_COUNTRY_CFG_TR57
{ VRG_COUNTRY_TR57,                  "T57" },
#endif
#if VRG_COUNTRY_CFG_UK
{ VRG_COUNTRY_UK,                    "GBR" },
#endif
#if VRG_COUNTRY_CFG_TAIWAN
{ VRG_COUNTRY_TAIWAN,                "TWN" },
#endif
#if VRG_COUNTRY_CFG_AUSTRIA
{ VRG_COUNTRY_AUSTRIA,               "AUT" },
#endif
#if VRG_COUNTRY_CFG_IRELAND
{ VRG_COUNTRY_IRELAND,               "IRL" },
#endif
#if VRG_COUNTRY_CFG_SLOVAKIA
{ VRG_COUNTRY_SLOVAKIA,              "SVK" },
#endif
#if VRG_COUNTRY_CFG_ROMANIA
{ VRG_COUNTRY_ROMANIA,               "ROU" },
#endif
#if VRG_COUNTRY_CFG_SLOVENIA
{ VRG_COUNTRY_SLOVENIA,              "SVN" },
#endif
#if VRG_COUNTRY_CFG_UNITED_ARAB_EMIRATES
{ VRG_COUNTRY_UNITED_ARAB_EMIRATES,  "UAE" },
#endif
#if VRG_COUNTRY_CFG_CYPRUS
{ VRG_COUNTRY_CYPRUS,                "CYP" },
#endif
{ VRG_COUNTRY_MAX,                   NULL }};


/* ---- Private Types -------------------------- */

/* ---- Private Variables ------------------------------------ */

