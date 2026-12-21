/****************************************************************************
*
* <:copyright-BRCM:2013:proprietary:sip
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
*    Filename: voiceCmInterface2.c
*
****************************************************************************
*    Description:
*
*     This file contains voice's interface functions for the callmanager
*
****************************************************************************/


/* ---- Include Files ---------------------------------------- */
#include <string.h>

#include <cms.h>
#include <cms_util.h>
#include <dal_voice.h>

#include <bosMutex.h>
#include <bosSleep.h>
#include <bosTask.h>

#include <endpt.h>
#include <eptTypes.h>
#include <cfgAccess.h>
#include <cmgrApi.h>
#include <cctkApi.h>
#include <cmMap.h>
#include <cmInc.h>  // for INT_MAX
#include <rtp.h>
#include <limits.h>  // for INT_MAX

#ifdef BRCM_VOICE_SRTP_SUPPORT
#include <secureMediaAPI.h>
#endif

#include <hapi_gvad_defs.h>

#include <voice.h>
#include <voiceCmInterfaceFeature.h>
#include <voiceCmInterface.h>
#include <voiceDispatch.h>
#include <voiceDispatchRouting2.h>
#include <voiceUtil.h>
#include <voiceCmSigLog.h>
#include <voiceAnnounce.h>
#include <voiceMsgProcess.h>
#include <voiceSysAccess.h>
#include <vasapi.h>

#ifdef BRCM_PKTCBL_SUPPORT
#include <voicePktcbl.h>
#include <voiceEventLog.h>
#endif /* BRCM_PKTCBL_SUPPORT */

/* ---- Private Constants -------------------------- */
/* ---- Private Macros ----------------------------- */

/* Note that buffer overrun is checked in the if-statement below for strcpy() */
#define COPY_AND_MOVE_FORWARD( x , y, dmap ) do {                       \
   if ( strlen((char*)dmap) + strlen( y ) >= MAX_DIGITMAP_SIZE )     \
   {                                                                    \
      CMINTFLOG_ERROR(( "Digitmap size exceeded (%u) when adding %s!", MAX_DIGITMAP_SIZE, y )); \
      return BOS_FALSE;                                                 \
   }                                                                    \
   strcpy( x, y );                                                      \
   x += strlen ( y );                                                   \
} while(0)

#define CLEAN_TIMERS( x ) do {               \
   while( strchr( (char*)x, 'T' ) != NULL )  \
   {                                         \
      *(char*)strchr( (char*)x, 'T' ) = 'S'; \
   }                                         \
   while( strchr( (char*)x, 't' ) != NULL )  \
   {                                         \
      *(char*)strchr( (char*)x, 't' ) = 'S'; \
   }                                         \
} while(0)

#define REPLACE_CHAR( str, x, y ) do {       \
   while( strchr( (char*)str, x ) != NULL )  \
   {                                         \
      *(char*)strchr( (char*)str, x ) = y;   \
   }                                         \
} while(0)

/*-------------------------------------------------------------------------
* SIZEOF_B is a macro which returns the size of a data object in bytes
* (read 8-bit octets).
*
* The expression 3 - sizeof( UINT16) will return 2 on platforms whose native
* unit is a 16-bit word, and will return 1 on platforms whose native
* unit is an 8-bit word.
*/

#define SIZE_IN_BYTES( size )   ( (size) * ( 3 - sizeof( UINT16 )))
#define SIZEOF_B( data_obj ) SIZE_IN_BYTES( sizeof( data_obj ))

#ifdef BRCM_VOICE_SRTP_SUPPORT
#define SRTP_BUF_MAX_SIZE 2048   /* send buffer is same as rtp socket read buffer size */
#define MAX_SMAPI_AUTH_LEN 32
#endif

typedef struct CMBACKTOPRIMMAP
{
   CCTKBRBACKTOPRIMMODE         cctkModePref;
   char *                       backToPrimModeStr;
} CMBACKTOPRIMMAP;

#define SUBSCRIBE_MIN_TIMER_SECS  60
#define SUBSCRIBE_MAX_TIMER_SECS  86400

/* ---- Private Variables ------------------------------------ */
static EPCLIDRX_DATA     vrgClidRxData;                   /* cached CLIDRX string */
static CMEVENTCBQ        cmCbMsgQ[CM_MSGQ_THREADDEPTH]; /* The queue for pending commands to execute on certain callbacks from Call Manager */
static CMGREPEVT         vrgCmCtl = NULL;               /* Callback that allows the endpoint to pass events to call manager */
static CMT38SESSIONMAP   cmT38SessionMap[T38_MAX_CNX];
static BOS_BOOL          fxoFirstRing = BOS_TRUE;       /* FXO first ring indicator */
static BOS_BOOL          fxoPlacedCall = BOS_FALSE;     /* FXO call placed on terminal indicator */

static BOS_MUTEX         cmT38SessMutex;
static BOS_MUTEX         cmCbMsgQMutex;

/* 
 * saved current connection structure here (active/muted ones).
 *
 * The structure contains all connection related parameters, includes
 * ptime, codec, silence, datarelay setting etc.
 *
 * it's used as part of ML engine input parameters array
 * Also used for one way call detection.
 */
static EPZCNXPARAM       epCnxParams[VOICE_MAX_CNX];
#ifdef BRCM_VOICE_SRTP_SUPPORT
#define SRTP_MUTEX_NAME  "SRTP_MUTEX"
static BOS_MUTEX         mapperMutex[VOICE_MAX_CNX];
static SMAPI_CTXHANDLE   secureCnxidCtxMapper[VOICE_MAX_CNX];
#endif /* BRCM_VOICE_SRTP_SUPPORT */

#define MAX_SIPCERT_LEN            4096
#define MAX_SIP_TLS_CIPHER_LEN     16
#define MAX_CERTIFICATE_CHAIN_LEN  4
#define DEFAULT_SIP_TLS_CIPHER     "aRSA"

#define MAX_CALLWAIT_LEN           8

#define FORCE_PCMUA_IN_CODECLIST          1

static CMMEDIAMODEMAP cmMediaModeMap[] =
{
   /*{ cctkIngressMode,              cctkEgressMode          },     vrgMode          } */
   { { eCCTKMEDMODE_ACTIVE,          eCCTKMEDMODE_INACTIVE   },     EPCNXMODE_SNDO   },
   { { eCCTKMEDMODE_INACTIVE,        eCCTKMEDMODE_ACTIVE     },     EPCNXMODE_RCVO   },
   { { eCCTKMEDMODE_ACTIVE,          eCCTKMEDMODE_ACTIVE     },     EPCNXMODE_SNDRX  },
   { { eCCTKMEDMODE_CONFERENCE,      eCCTKMEDMODE_CONFERENCE },     EPCNXMODE_CONF   },
   { { eCCTKMEDMODE_INACTIVE,        eCCTKMEDMODE_INACTIVE   },     EPCNXMODE_INACT  },
   { { eCCTKMEDMODE_LOOPBACK,        eCCTKMEDMODE_LOOPBACK   },     EPCNXMODE_LOOP   },
   { { eCCTKMEDMODE_INACTIVE,        eCCTKMEDMODE_CONFERENCE },     EPCNXMODE_INACT  },

   { { eCCTKMEDMODE_MAX,             eCCTKMEDMODE_MAX        },     EPCNXMODE_MAX    }
}; /* cmMediaModeMap[] */

static CMTEXTMAP cmCctkTraceLvlMap[] =
{
   {(CCTK_TRACELVL_ERROR),                                              MDMVS_ERROR },
   {(CCTK_TRACELVL_ERROR | CCTK_TRACELVL_INFO),                         MDMVS_INFO  },
   {(CCTK_TRACELVL_ERROR | CCTK_TRACELVL_INFO | CCTK_TRACELVL_DEBUG),   MDMVS_DEBUG },
   {(CCTK_TRACELVL_NONE),                                               MDMVS_OFF   },
   _STR( CMGR_INVALID_HANDLE )
};

static CMTEXTMAP cmCctkTraceGrpMap[] =
{
   { CCTK_TRACEGRP_CCTK,             "CCTK"      },
   { CCTK_TRACEGRP_SCE,              "SCE"       },
   { CCTK_TRACEGRP_TRANSPORT,        "Trans"     },
   { CCTK_TRACEGRP_SDP,              "SDP"       },
   { CCTK_TRACEGRP_SIP,              "SIP"       },
   { CCTK_TRACEGRP_MISC,             "Misc"      },
   { CCTK_TRACEGRP_ALL,              "All"       },
   { CCTK_TRACEGRP_NONE,             "None"      },
   _STR( CMGR_INVALID_HANDLE )
};

static CMTEXTMAP cmCodecNameList[] =
{
   { CODEC_PCMU,                     "G.711MuLaw"     },
   { CODEC_PCMA,                     "G.711ALaw"      },
   { CODEC_G722_MODE_1,              "G.722"          },
   { CODEC_G7231_53,                 "G.723.1"        },
   { CODEC_G7231_63,                 "G.723.1"        },
   { CODEC_G7231A_53,                "G.723.1a"       },
   { CODEC_G7231A_63,                "G.723.1a"       },
   { CODEC_G7231_53_VAR,             "G.723.1"        },
   { CODEC_G7231_63_VAR,             "G.723.1"        },
   { CODEC_G7231_VAR,                "G.723.1"        },
   { CODEC_G726_32,                  "G.726"          },  /* From TR-104v2 specification, map it to G726_32 to be consistent with rut2_voice.c */
   { CODEC_G726_16,                  "G.726_16"       },
   { CODEC_G726_24,                  "G.726_24"       },
   { CODEC_G726_32,                  "G.726_32"       },
   { CODEC_G726_40,                  "G.726_40"       },
   { CODEC_G728,                     "G.728"          },
   { CODEC_G729,                     "G.729"          },
   { CODEC_G729A,                    "G.729a"         },
   { CODEC_G729B,                    "G.729b"         },
   { CODEC_G729E,                    "G.729e"         },
   { CODEC_BV32,                     "BV32"           },
   { CODEC_LINPCM128,                "LPCMNB"         },
   { CODEC_LINPCM256,                "PCMWIDEBAND"    },
   { CODEC_T38,                      "T38"            },
   { CODEC_NTE,                      "NTE"            },
   { CODEC_RED,                      "RED"            },
   { CODEC_ILBC_30,                  "iLBC"           },  /* From TR-104v2 specification, map it to CODEC_ILBC_30 to be consistent with rut2_voice.c */
   { CODEC_GSMAMR_12K,               "AMR"            },  /* From TR-104v2 specification, map it to CODEC_GSMAMR_12K to be consistent with rut2_voice.c */
   { CODEC_GSMAMR_12K,               "GSM_AMR_12K"    },
   { CODEC_GSMAMR_10K,               "GSM_AMR_10K"    },
   { CODEC_GSMAMR_795,               "GSM_AMR_795"    },
   { CODEC_GSMAMR_740,               "GSM_AMR_740"    },
   { CODEC_GSMAMR_670,               "GSM_AMR_670"    },
   { CODEC_GSMAMR_590,               "GSM_AMR_590"    },
   { CODEC_GSMAMR_515,               "GSM_AMR_515"    },
   { CODEC_GSMAMR_475,               "GSM_AMR_475"    },
   { CODEC_GSMAMR_OA_12K,            "GSM_AMR_OA_12K" },
   { CODEC_GSMAMR_OA_10K,            "GSM_AMR_OA_10K" },
   { CODEC_GSMAMR_OA_795,            "GSM_AMR_OA_795" },
   { CODEC_GSMAMR_OA_740,            "GSM_AMR_OA_740" },
   { CODEC_GSMAMR_OA_670,            "GSM_AMR_OA_670" },
   { CODEC_GSMAMR_OA_590,            "GSM_AMR_OA_590" },
   { CODEC_GSMAMR_OA_515,            "GSM_AMR_OA_515" },
   { CODEC_GSMAMR_OA_475,            "GSM_AMR_OA_475" },
   { CODEC_GSMEFR,                   "GSM-EFR"        },
   { CODEC_AMRWB_2385,               "AMRWB"          },
   { CODEC_AMRWB_66,                 "AMR_WB_66"      },
   { CODEC_AMRWB_885,                "AMR_WB_885"     },
   { CODEC_AMRWB_1265,               "AMR_WB_1265"    },
   { CODEC_AMRWB_1425,               "AMR_WB_1425"    },
   { CODEC_AMRWB_1585,               "AMR_WB_1585"    },
   { CODEC_AMRWB_1825,               "AMR_WB_1825"    },
   { CODEC_AMRWB_1985,               "AMR_WB_1985"    },
   { CODEC_AMRWB_2305,               "AMR_WB_2305"    },
   { CODEC_AMRWB_2385,               "AMR_WB_2385"    },
   { CODEC_AMRWB_OA_66,              "AMR_WB_OA_66"   },
   { CODEC_AMRWB_OA_885,             "AMR_WB_OA_885"  },
   { CODEC_AMRWB_OA_1265,            "AMR_WB_OA_1265" },
   { CODEC_AMRWB_OA_1425,            "AMR_WB_OA_1425" },
   { CODEC_AMRWB_OA_1585,            "AMR_WB_OA_1585" },
   { CODEC_AMRWB_OA_1825,            "AMR_WB_OA_1825" },
   { CODEC_AMRWB_OA_1985,            "AMR_WB_OA_1985" },
   { CODEC_AMRWB_OA_2305,            "AMR_WB_OA_2305" },
   { CODEC_AMRWB_OA_2385,            "AMR_WB_OA_2385" },
   { CODEC_OPUS_NB_5,                "OPUS_NB_5"      },
   { CODEC_OPUS_NB_10,               "OPUS_NB_10"     },
   { CODEC_OPUS_NB_20,               "OPUS_NB_20"     },
   { CODEC_OPUS_NB_40,               "OPUS_NB_40"     },
   { CODEC_OPUS_NB_60,               "OPUS_NB_60"     },
   { CODEC_OPUS_WB_5,                "OPUS_WB_5"      },
   { CODEC_OPUS_WB_10,               "OPUS_WB_10"     },
   { CODEC_OPUS_WB_20,               "OPUS_WB_20"     },
   { CODEC_OPUS_WB_40,               "OPUS_WB_40"     },
   { CODEC_OPUS_WB_60,               "OPUS_WB_60"     },
   { CODEC_ISAC_30,                  "ISAC_30"        },
   { CODEC_ISAC_60,                  "ISAC_60"        },

   _STR( CMGR_INVALID_HANDLE )
};

static CMTEXTMAP cmLineStateMap[] =
{
   {eCMGREVT_ONHOOK,        MDMVS_IDLE },
   {eCMGREVT_OFFHOOK,       MDMVS_DIALING },
   {eCMGREVT_CALL_RINGBACK, MDMVS_DELIVERED },
   {eCMGREVT_CALL_NEW,      MDMVS_ALERTING },
   {eCMGREVT_CALL_CONNECT,  MDMVS_CONNECTED},
   {eCMGREVT_CALL_ENDED,    MDMVS_IDLE },
   _STR( CMGR_INVALID_HANDLE )
};

/* Endpoint <--> Call Manager signals map */
static CMMAP cmEpSigMap[] =
{
   { eEPTSIG_NULL,                   EPSIG_NULL                        },
   { eEPTSIG_BUSY,                   EPSIG_BUSY                        },
   { eEPTSIG_CONF,                   EPSIG_CONF                        },
   { eEPTSIG_DIAL,                   EPSIG_DIAL                        },
   { eEPTSIG_MSGW,                   EPSIG_MSGW                        },
   { eEPTSIG_OHWARN,                 EPSIG_OHWARN                      },
   { eEPTSIG_RINGING,                EPSIG_RINGING                     },
   { eEPTSIG_RINGINT,                EPSIG_RINGING                     },
   { eEPTSIG_RING0,                  EPSIG_RING0                       },
   { eEPTSIG_RING1,                  EPSIG_RING1                       },
   { eEPTSIG_RING2,                  EPSIG_RING2                       },
   { eEPTSIG_RING3,                  EPSIG_RING3                       },
   { eEPTSIG_RING4,                  EPSIG_RING4                       },
   { eEPTSIG_RING5,                  EPSIG_RING5                       },
   { eEPTSIG_RING6,                  EPSIG_RING6                       },
   { eEPTSIG_RING7,                  EPSIG_RING7                       },
   { eEPTSIG_CALLID_RINGING,         EPSIG_CALLID_RINGING              },
   { eEPTSIG_CALLID_RINGINT,         EPSIG_CALLID_RINGING              },
   { eEPTSIG_CALLID_RING0,           EPSIG_CALLID_RING0                },
   { eEPTSIG_CALLID_RING1,           EPSIG_CALLID_RING1                },
   { eEPTSIG_CALLID_RING2,           EPSIG_CALLID_RING2                },
   { eEPTSIG_CALLID_RING3,           EPSIG_CALLID_RING3                },
   { eEPTSIG_CALLID_RING4,           EPSIG_CALLID_RING4                },
   { eEPTSIG_CALLID_RING5,           EPSIG_CALLID_RING5                },
   { eEPTSIG_CALLID_RING6,           EPSIG_CALLID_RING6                },
   { eEPTSIG_CALLID_RING7,           EPSIG_CALLID_RING7                },
   { eEPTSIG_REORDER,                EPSIG_REORDER                     },
   { eEPTSIG_SPLASH,                 EPSIG_SPLASH                      },
   { eEPTSIG_RINGBACK,               EPSIG_RINGBACK                    },
   { eEPTSIG_STUTTER,                EPSIG_STUTTER                     },
   { eEPTSIG_CONF_STUTTER,           EPSIG_CONF                        }, /* No VRG Mapping - confirmation, stutter */
   { eEPTSIG_CALLW1,                 EPSIG_CALLW1                      },
   { eEPTSIG_CALLW2,                 EPSIG_CALLW2                      },
   { eEPTSIG_CALLW3,                 EPSIG_CALLW3                      },
   { eEPTSIG_CALLW4,                 EPSIG_CALLW4                      },
   { eEPTSIG_SAS_CAS1,               EPSIG_SAS_CAS1                    }, /* CM is missing normal EPSIG_SAS_CAS */
   { eEPTSIG_SAS_CAS2,               EPSIG_SAS_CAS2                    },
   { eEPTSIG_SAS_CAS3,               EPSIG_SAS_CAS3                    },
   { eEPTSIG_SAS_CAS4,               EPSIG_SAS_CAS4                    },
   { eEPTSIG_VMWI,                   EPSIG_VMWI                        },
   { eEPTSIG_REV,                    EPSIG_REV                         },
   { eEPTSIG_DTMF0,                  EPSIG_DTMF0                       },
   { eEPTSIG_DTMF1,                  EPSIG_DTMF1                       },
   { eEPTSIG_DTMF2,                  EPSIG_DTMF2                       },
   { eEPTSIG_DTMF3,                  EPSIG_DTMF3                       },
   { eEPTSIG_DTMF4,                  EPSIG_DTMF4                       },
   { eEPTSIG_DTMF5,                  EPSIG_DTMF5                       },
   { eEPTSIG_DTMF6,                  EPSIG_DTMF6                       },
   { eEPTSIG_DTMF7,                  EPSIG_DTMF7                       },
   { eEPTSIG_DTMF8,                  EPSIG_DTMF8                       },
   { eEPTSIG_DTMF9,                  EPSIG_DTMF9                       },
   { eEPTSIG_DTMFS,                  EPSIG_DTMFS                       },
   { eEPTSIG_DTMFH,                  EPSIG_DTMFH                       },
   { eEPTSIG_DTMFA,                  EPSIG_DTMFA                       },
   { eEPTSIG_DTMFB,                  EPSIG_DTMFB                       },
   { eEPTSIG_DTMFC,                  EPSIG_DTMFC                       },
   { eEPTSIG_DTMFD,                  EPSIG_DTMFD                       },
   { eEPTSIG_CALLID,                 EPSIG_CALLID                      },
   { eEPTSIG_CALLCARD,               EPSIG_CALLCARD                    },
   { eEPTSIG_NETBUSY,                EPSIG_NETBUSY                     },
   { eEPTSIG_OSI,                    EPSIG_OSI                         },
   { eEPTSIG_RINGBACK_CUST1,         EPSIG_RINGBACK_CUST1              },
   { eEPTSIG_SPECIAL_DIAL,           EPSIG_SPECIAL_DIAL                },
   { eEPTSIG_SB_DISCONNECT,          EPSIG_SB_DISCONNECT               },
   { eEPTSIG_INGRESS_DTMF,           EPSIG_INGRESS_DTMF                },
   { eEPTSIG_DENY,                   EPSIG_REORDER                     }, /* No VRG EPSIG_DENY (opposite of confirmation tone) */
   /* Pulsed signals encoding request */
   { eEPTSIG_INIT_RING,              EPSIG_INIT_RING                   },
   { eEPTSIG_LOOP_CLOSE,             EPSIG_LOOP_CLOSE                  },
   { eEPTSIG_LOOP_OPEN,              EPSIG_LOOP_OPEN                   },
   { eEPTSIG_ENABLE_METERING,        EPSIG_ENABLE_METERING             },
   { eEPTSIG_METERING_BURST,         EPSIG_METERING_BURST              },
   { eEPTSIG_NO_BATTERY,             EPSIG_NO_BATTERY                  },
   { eEPTSIG_NORMAL_POLARITY,        EPSIG_NORMAL_POLARITY             },
   { eEPTSIG_REDUCED_BATTERY,        EPSIG_REDUCED_BATTERY             },
   { eEPTSIG_REVERSE_POLARITY,       EPSIG_REVERSE_POLARITY            },
   /* Steady signals */
   { eEPTSIG_STEADY_FULL_BATTERY,       EPSIG_STEADY_FULL_BATTERY      },
   { eEPTSIG_STEADY_LOOP_CLOSE,         EPSIG_STEADY_LOOP_CLOSE        },
   { eEPTSIG_STEADY_LOOP_OPEN,          EPSIG_STEADY_LOOP_OPEN         },
   { eEPTSIG_STEADY_NO_BATTERY,         EPSIG_STEADY_NO_BATTERY        },
   { eEPTSIG_STEADY_NORMAL_POLARITY,    EPSIG_STEADY_NORMAL_POLARITY   },
   { eEPTSIG_STEADY_REDUCED_BATTERY,    EPSIG_STEADY_REDUCED_BATTERY   },
   { eEPTSIG_STEADY_REVERSED_POLARITY,  EPSIG_STEADY_REVERSED_POLARITY },
   /* Cadence Ringing base enum (i.e. cr(0)) */
   { eEPTSIG_CADENCE_RING_BASE,      EPSIG_CADENCE_RING_BASE           },
   { eEPTSIG_CADENCE_RING_MAX,       EPSIG_CADENCE_RING_MAX            },

   { CMGR_INVALID_HANDLE,            CMGR_INVALID_HANDLE               }
}; /* cmEpSigMap[] */

CMMAP vrgDigitsMap[] =
{
   { eEPTEVT_DTMF0,        '0'                 },
   { eEPTEVT_DTMF1,        '1'                 },
   { eEPTEVT_DTMF2,        '2'                 },
   { eEPTEVT_DTMF3,        '3'                 },
   { eEPTEVT_DTMF4,        '4'                 },
   { eEPTEVT_DTMF5,        '5'                 },
   { eEPTEVT_DTMF6,        '6'                 },
   { eEPTEVT_DTMF7,        '7'                 },
   { eEPTEVT_DTMF8,        '8'                 },
   { eEPTEVT_DTMF9,        '9'                 },
   { eEPTEVT_DTMFS,        '*'                 },
   { eEPTEVT_DTMFH,        '#'                 },
   { eEPTEVT_DTMFA,        'A'                 },
   { eEPTEVT_DTMFB,        'B'                 },
   { eEPTEVT_DTMFC,        'C'                 },
   { eEPTEVT_DTMFD,        'D'                 },

   { CMGR_INVALID_HANDLE,  CMGR_INVALID_HANDLE }
};

/* Endpoint <--> Call Manager events map */
static CMMAP cmEpEvtMap[] =
{
   { eEPTEVT_NULL,                   EPEVT_NULL           },
   { eEPTEVT_DTMF0,                  EPEVT_DTMF0          },
   { eEPTEVT_DTMF1,                  EPEVT_DTMF1          },
   { eEPTEVT_DTMF2,                  EPEVT_DTMF2          },
   { eEPTEVT_DTMF3,                  EPEVT_DTMF3          },
   { eEPTEVT_DTMF4,                  EPEVT_DTMF4          },
   { eEPTEVT_DTMF5,                  EPEVT_DTMF5          },
   { eEPTEVT_DTMF6,                  EPEVT_DTMF6          },
   { eEPTEVT_DTMF7,                  EPEVT_DTMF7          },
   { eEPTEVT_DTMF8,                  EPEVT_DTMF8          },
   { eEPTEVT_DTMF9,                  EPEVT_DTMF9          },
   { eEPTEVT_DTMFS,                  EPEVT_DTMFS          },
   { eEPTEVT_DTMFH,                  EPEVT_DTMFH          },
   { eEPTEVT_DTMFA,                  EPEVT_DTMFA          },
   { eEPTEVT_DTMFB,                  EPEVT_DTMFB          },
   { eEPTEVT_DTMFC,                  EPEVT_DTMFC          },
   { eEPTEVT_DTMFD,                  EPEVT_DTMFD          },
   { eEPTEVT_OFFHOOK,                EPEVT_OFFHOOK        },
   { eEPTEVT_ONHOOK,                 EPEVT_ONHOOK         },
   { eEPTEVT_FLASH,                  EPEVT_FLASH          },
   { eEPTEVT_FAX,                    EPEVT_FAX            },
   { eEPTEVT_MODEM,                  EPEVT_MODEM          },
   { eEPTEVT_LOWENERGY,              EPEVT_LOWENERGY      },
   { eEPTEVT_DTMFL,                  EPEVT_DTMFL          },
   { eEPTEVT_MEDIA_START,            EPEVT_MEDIA          },
   { eEPTEVT_MEDIA_END,              EPEVT_NULL           },  /* No EP Mapping */
   { eEPTEVT_TDD,                    EPEVT_TDD            },
   { eEPTEVT_T38_STOP,               EPEVT_T38_STOP       },
   { eEPTEVT_T38_FAILURE,            EPEVT_T38_FAILURE    },
   { eEPTEVT_RINGING_ON,             EPEVT_RINGING_ON     },
   { eEPTEVT_RINGING_OFF,            EPEVT_RINGING_OFF    },
   { eEPTEVT_VBD_STOP,               EPEVT_VBD_STOP       },
   { eEPTEVT_VBD_START,              EPEVT_VBD_START      },
   { eEPTEVT_CHATTER_LINE_BAD_DIGIT,           EPEVT_NULL },  /* No EP Mapping */
   { eEPTEVT_CHATTER_LINE_EXCESSIVE_DIALING,   EPEVT_NULL },  /* No EP Mapping */
   { eEPTEVT_CHATTER_LINE_PULSE_EVENT,         EPEVT_NULL },  /* No EP Mapping */
   { eEPTEVT_ENCODER_SWITCH,         EPEVT_ENCODER_SWITCH },
   { eEPTEVT_DECODER_SWITCH,         EPEVT_DECODER_SWITCH },
   { eEPTEVT_SES_STATUS,             EPEVT_NULL           },  /* No EP Mapping */
   { eEPTEVT_V18,                    EPEVT_NULL           },  /* No EP Mapping */
   { eEPTEVT_INGRESS_DTMF,           EPEVT_INGRESS_DTMF   },
   { eEPTEVT_NO_ING_CNX_ACTIVITY,    EPEVT_NULL           },  /* No EP Mapping */
   { eEPTEVT_NO_EG_CNX_ACTIVITY,     EPEVT_NULL           },  /* No EP Mapping */
   /* Map FXO-related events */
   { eEPTEVT_NULL,                   EPEVT_DTMF_CLIDRX    },
   { eEPTEVT_NULL,                   EPEVT_FSK_CLIDRX     },
   { eEPTEVT_NULL,                   EPEVT_OPCOMPLETE     },
   { eEPTEVT_NULL,                   EPEVT_CPTONETIMEOUT  },
   { eEPTEVT_NULL,                   EPEVT_RINGDET        },
   { eEPTEVT_NULL,                   EPEVT_RINGOFF        },
   { eEPTEVT_NULL,                   EPEVT_RINGEND        },
   { eEPTEVT_NULL,                   EPEVT_DIALTONE       },
   { eEPTEVT_NULL,                   EPEVT_DIALTONE_END   },
   { eEPTEVT_NULL,                   EPEVT_LT_RESULT      },  /* line test result */
   { eEPTEVT_HEC_GETSTATE,           EPEVT_HEC_GETSTATE   },

   { CMGR_INVALID_HANDLE,            CMGR_INVALID_HANDLE  }
}; /* cmEptEvtMap[] */

static CMMAP cctkCodecMap[] =
{
   { eCCTKCODEC_PCMU,                CODEC_PCMU         },
   { eCCTKCODEC_PCMA,                CODEC_PCMA         },
   { eCCTKCODEC_G7231,               CODEC_G7231A_63    },
   { eCCTKCODEC_G726_16,             CODEC_G726_16      },
   { eCCTKCODEC_G726_24,             CODEC_G726_24      },
   { eCCTKCODEC_G726_32,             CODEC_G726_32      },
   { eCCTKCODEC_G726_40,             CODEC_G726_40      },
   { eCCTKCODEC_G729,                CODEC_G729A        },
   { eCCTKCODEC_ILBC,                CODEC_ILBC_20      },
   { eCCTKCODEC_BV32,                CODEC_BV32         },
   { eCCTKCODEC_G722,                CODEC_G722_MODE_1  },
   { eCCTKCODEC_G7221,               CODEC_G722_MODE_1  },
   { eCCTKCODEC_AMRWB,               CODEC_AMRWB_2385   },
   { eCCTKCODEC_GSMAMR,              CODEC_GSMAMR_12K   },
   { eCCTKCODEC_GSMEFR,              CODEC_GSMEFR       },
   { eCCTKCODEC_LPCMNB,              CODEC_LINPCM128    },
   { eCCTKCODEC_LPCMWB,              CODEC_LINPCM256    },
   { eCCTKCODEC_OPUS,                CODEC_OPUS_WB_20   },
   { eCCTKCODEC_ISAC,                CODEC_ISAC_30      },
#if CCTKCFG_RED
   { eCCTKCODEC_RED,                 CODEC_RED,         },
#endif
   { eCCTKCODEC_MAX,                 CODEC_MAX_TYPES      },
   { CMGR_INVALID_HANDLE,            CMGR_INVALID_HANDLE  }
   /* Note #1: CCTK uses a "generic" codec type and specifies the packetization
               time elsewhere in the media connection info. The Endpoint currently has
               packetization-specific codecs (ie, iLBC_20ms and iLBC_30ms). These are
               handled individually inside mapStreamInfo(). */
}; /* cctkCodecMap[] */

static CMSRTPMAP cmSrtpMap[] =
{
   { CFG_SIP_SRTP_OPTIONAL, DAL_VOICE_SRTP_OPTIONAL  },
   { CFG_SIP_SRTP_MANDATORY, DAL_VOICE_SRTP_MANDATORY  },
   { CFG_SIP_SRTP_DISABLED, DAL_VOICE_SRTP_DISABLED   },
   { CFG_SIP_SRTP_MAX, DAL_VOICE_SRTP_MAX   }
};

static const CMBACKTOPRIMMAP cmBackToPrimMap[] =
{
   { eCCTKBRBACKTOPRIMMODE_DISABLED,     MDMVS_DISABLED  },
   { eCCTKBRBACKTOPRIMMODE_SILENT,       MDMVS_SILENT  },
   { eCCTKBRBACKTOPRIMMODE_DEREG,        MDMVS_DEREGISTRATION   },
   { eCCTKBRBACKTOPRIMMODE_SILENT_DEREG, MDMVS_SILENTDEREGISTRATION   },
   { eCCTKBRBACKTOPRIMMODE_DISABLED,     NULL }
};

static CMMAP cmCodecMap[] =
{
   { eCFG_CODECTYPE_PCMU,            CODEC_PCMU           },
   { eCFG_CODECTYPE_PCMA,            CODEC_PCMA           },
   { eCFG_CODECTYPE_G711_LINEAR,     CODEC_G711_LINEAR    },
   { eCFG_CODECTYPE_LINPCM,          CODEC_LINPCM128      }, /* see note #1 */
   { eCFG_CODECTYPE_LINPCMWB,        CODEC_LINPCM256      },
   /* g729 */
   { eCFG_CODECTYPE_G729,            CODEC_G729A          },
   { eCFG_CODECTYPE_G729,            CODEC_G729B          },

   { eCFG_CODECTYPE_G728,            CODEC_G728           },
   { eCFG_CODECTYPE_G726AT16,        CODEC_G726_16        },
   { eCFG_CODECTYPE_G726AT24,        CODEC_G726_24        },
   { eCFG_CODECTYPE_G726AT32,        CODEC_G726_32        },
   { eCFG_CODECTYPE_G726AT40,        CODEC_G726_40        },
   { eCFG_CODECTYPE_G722,            CODEC_G722_MODE_1    },
   /* g723 */
   { eCFG_CODECTYPE_G723,            CODEC_G7231_63,      },
   { eCFG_CODECTYPE_G723,            CODEC_G7231_53,      },
   { eCFG_CODECTYPE_G723,            CODEC_G7231A_53,     },
   { eCFG_CODECTYPE_G723,            CODEC_G7231A_63,     },
   { eCFG_CODECTYPE_G723,            CODEC_G7231_53_VAR,  },
   { eCFG_CODECTYPE_G723,            CODEC_G7231_63_VAR,  },
   { eCFG_CODECTYPE_G723,            CODEC_G7231_VAR      },

   { eCFG_CODECTYPE_ILBC,            CODEC_ILBC_20        }, /* see note #1 */
   { eCFG_CODECTYPE_ILBC,            CODEC_ILBC_30        }, /* see note #1 */
   /* BroadVoice */
   { eCFG_CODECTYPE_BV32,            CODEC_BV32           },
   /* GSM AMR */
   { eCFG_CODECTYPE_GSMAMR,          CODEC_GSMAMR_12K     }, /* see note #1 */
   { eCFG_CODECTYPE_GSMAMR,          CODEC_GSMAMR_10K     },
   { eCFG_CODECTYPE_GSMAMR,          CODEC_GSMAMR_795     },
   { eCFG_CODECTYPE_GSMAMR,          CODEC_GSMAMR_740     },
   { eCFG_CODECTYPE_GSMAMR,          CODEC_GSMAMR_670     },
   { eCFG_CODECTYPE_GSMAMR,          CODEC_GSMAMR_590     },
   { eCFG_CODECTYPE_GSMAMR,          CODEC_GSMAMR_515     },
   { eCFG_CODECTYPE_GSMAMR,          CODEC_GSMAMR_475     },
   { eCFG_CODECTYPE_GSMAMR,          CODEC_GSMAMR_OA_12K  },
   { eCFG_CODECTYPE_GSMAMR,          CODEC_GSMAMR_OA_10K  },
   { eCFG_CODECTYPE_GSMAMR,          CODEC_GSMAMR_OA_795  },
   { eCFG_CODECTYPE_GSMAMR,          CODEC_GSMAMR_OA_740  },
   { eCFG_CODECTYPE_GSMAMR,          CODEC_GSMAMR_OA_670  },
   { eCFG_CODECTYPE_GSMAMR,          CODEC_GSMAMR_OA_590  },
   { eCFG_CODECTYPE_GSMAMR,          CODEC_GSMAMR_OA_515  },
   { eCFG_CODECTYPE_GSMAMR,          CODEC_GSMAMR_OA_475  },
   /* GSM EFR */
   { eCFG_CODECTYPE_GSMEFR,          CODEC_GSMEFR         },
   /* AMR-WB */
   { eCFG_CODECTYPE_AMRWB,           CODEC_AMRWB_66       },
   { eCFG_CODECTYPE_AMRWB,           CODEC_AMRWB_885,     },
   { eCFG_CODECTYPE_AMRWB,           CODEC_AMRWB_1265,    },
   { eCFG_CODECTYPE_AMRWB,           CODEC_AMRWB_1425,    },
   { eCFG_CODECTYPE_AMRWB,           CODEC_AMRWB_1585,    },
   { eCFG_CODECTYPE_AMRWB,           CODEC_AMRWB_1825,    },
   { eCFG_CODECTYPE_AMRWB,           CODEC_AMRWB_1985,    },
   { eCFG_CODECTYPE_AMRWB,           CODEC_AMRWB_2305,    },
   { eCFG_CODECTYPE_AMRWB,           CODEC_AMRWB_2385,    },
   { eCFG_CODECTYPE_AMRWB,           CODEC_AMRWB_OA_66    },
   { eCFG_CODECTYPE_AMRWB,           CODEC_AMRWB_OA_885,  },
   { eCFG_CODECTYPE_AMRWB,           CODEC_AMRWB_OA_1265, },
   { eCFG_CODECTYPE_AMRWB,           CODEC_AMRWB_OA_1425, },
   { eCFG_CODECTYPE_AMRWB,           CODEC_AMRWB_OA_1585, },
   { eCFG_CODECTYPE_AMRWB,           CODEC_AMRWB_OA_1825, },
   { eCFG_CODECTYPE_AMRWB,           CODEC_AMRWB_OA_1985, },
   { eCFG_CODECTYPE_AMRWB,           CODEC_AMRWB_OA_2305, },
   { eCFG_CODECTYPE_AMRWB,           CODEC_AMRWB_OA_2385, },
   /* Opus */
   { eCFG_CODECTYPE_OPUS,            CODEC_OPUS_NB_5      },
   { eCFG_CODECTYPE_OPUS,            CODEC_OPUS_NB_10     },
   { eCFG_CODECTYPE_OPUS,            CODEC_OPUS_NB_20     },
   { eCFG_CODECTYPE_OPUS,            CODEC_OPUS_NB_40     },
   { eCFG_CODECTYPE_OPUS,            CODEC_OPUS_NB_60     },
   { eCFG_CODECTYPE_OPUS,            CODEC_OPUS_WB_5      },
   { eCFG_CODECTYPE_OPUS,            CODEC_OPUS_WB_10     },
   { eCFG_CODECTYPE_OPUS,            CODEC_OPUS_WB_20     },
   { eCFG_CODECTYPE_OPUS,            CODEC_OPUS_WB_40     },
   { eCFG_CODECTYPE_OPUS,            CODEC_OPUS_WB_60     },
   /* iSAC */
   { eCFG_CODECTYPE_ISAC,            CODEC_ISAC_30        },
   { eCFG_CODECTYPE_ISAC,            CODEC_ISAC_60        },

#if CCTKCFG_RED
   { eCFG_CODECTYPE_RED,             CODEC_RED,           },
#endif

   { eCFG_CODECTYPE_OTHER,           CODEC_NULL           },
   { eCFG_CODECTYPE_UNKNOWN,         CODEC_MAX_TYPES      },

   { CMGR_INVALID_HANDLE,            CMGR_INVALID_HANDLE  }
   /* Note #1: CMGR uses a "generic" codec type and specifies the packetization
               time elsewhere in the media connection info. The endpoint currently has
               packetization-specific codecs (ie, iLBC_20ms and iLBC_30ms). These are
               handled individually inside mapStreamInfo() and mapStreamConfig(). */
}; /* cmCodecMap[] */

/* AMR and AMR-WB Modes are listed in 3GPP TS 26.201 version 5.0.0 Release 5 */
static CMAMRMAP amrWbModeList[] =
{
   { CODEC_AMRWB_66,      CODEC_AMRWB_OA_66,    0 },
   { CODEC_AMRWB_885,     CODEC_AMRWB_OA_885,   1 },
   { CODEC_AMRWB_1265,    CODEC_AMRWB_OA_1265,  2 },
   { CODEC_AMRWB_1425,    CODEC_AMRWB_OA_1425,  3 },
   { CODEC_AMRWB_1585,    CODEC_AMRWB_OA_1585,  4 },
   { CODEC_AMRWB_1825,    CODEC_AMRWB_OA_1825,  5 },
   { CODEC_AMRWB_1985,    CODEC_AMRWB_OA_1985,  6 },
   { CODEC_AMRWB_2305,    CODEC_AMRWB_OA_2305,  7 },
   { CODEC_AMRWB_2385,    CODEC_AMRWB_OA_2385,  8 },
   { CMGR_INVALID_HANDLE, CMGR_INVALID_HANDLE,  0 },
};

static CMAMRMAP amrNbModeList[] =
{
   { CODEC_GSMAMR_12K,    CODEC_GSMAMR_OA_12K,  7 },
   { CODEC_GSMAMR_10K,    CODEC_GSMAMR_OA_10K,  6 },
   { CODEC_GSMAMR_795,    CODEC_GSMAMR_OA_795,  5 },
   { CODEC_GSMAMR_740,    CODEC_GSMAMR_OA_740,  4 },
   { CODEC_GSMAMR_670,    CODEC_GSMAMR_OA_670,  3 },
   { CODEC_GSMAMR_590,    CODEC_GSMAMR_OA_590,  2 },
   { CODEC_GSMAMR_515,    CODEC_GSMAMR_OA_515,  1 },
   { CODEC_GSMAMR_475,    CODEC_GSMAMR_OA_475,  0 },
   { CMGR_INVALID_HANDLE, CMGR_INVALID_HANDLE,  0 },
};

/* This text map should be identical to enum EPTEVT defined in eptTypes.h */
static CMTEXTMAP cmEpEvtTextMap[] =
{
   _STR( eEPTEVT_NULL          ),         /* internal use: Null event */
   _STR( eEPTEVT_DTMF0         ),         /* DTMF Tone 0 */
   _STR( eEPTEVT_DTMF1         ),         /* DTMF Tone 1 */
   _STR( eEPTEVT_DTMF2         ),         /* DTMF Tone 2 */
   _STR( eEPTEVT_DTMF3         ),         /* DTMF Tone 3 */
   _STR( eEPTEVT_DTMF4         ),         /* DTMF Tone 4 */
   _STR( eEPTEVT_DTMF5         ),         /* DTMF Tone 5 */
   _STR( eEPTEVT_DTMF6         ),         /* DTMF Tone 6 */
   _STR( eEPTEVT_DTMF7         ),         /* DTMF Tone 7 */
   _STR( eEPTEVT_DTMF8         ),         /* DTMF Tone 8 */
   _STR( eEPTEVT_DTMF9         ),         /* DTMF Tone 9 */
   _STR( eEPTEVT_DTMFS         ),         /* DTMF Tone * */
   _STR( eEPTEVT_DTMFH         ),         /* DTMF Tone # */
   _STR( eEPTEVT_DTMFA         ),         /* DTMF Tone A */
   _STR( eEPTEVT_DTMFB         ),         /* DTMF Tone B */
   _STR( eEPTEVT_DTMFC         ),         /* DTMF Tone C */
   _STR( eEPTEVT_DTMFD         ),         /* DTMF Tone D */
   _STR( eEPTEVT_OFFHOOK       ),         /* Off-hook event */
   _STR( eEPTEVT_ONHOOK        ),         /* On-hook event */
   _STR( eEPTEVT_FLASH         ),         /* Hook-flash event */
   _STR( eEPTEVT_FAX           ),         /* Fax tone detected */
   _STR( eEPTEVT_MODEM         ),         /* Modem detect event */
   _STR( eEPTEVT_LOWENERGY     ),         /* Low energy detect event */
   _STR( eEPTEVT_DTMFL         ),         /* DTMF long duration */
   _STR( eEPTEVT_MEDIA_START   ),         /* Media start */
   _STR( eEPTEVT_MEDIA_END     ),         /* Media end */
   _STR( eEPTEVT_TDD           ),         /* Telecom Devices for the Deaf */
   _STR( eEPTEVT_T38_STOP      ),         /* T.38 completion */
   _STR( eEPTEVT_T38_FAILURE   ),         /* T.38 failure */
   _STR( eEPTEVT_RINGING_ON    ),         /* Phones are currently ringing */
   _STR( eEPTEVT_RINGING_OFF   ),         /* Phones are currently not ringing  */
   _STR( eEPTEVT_VBD_STOP      ),         /* VBD stop event */
   _STR( eEPTEVT_VBD_START     ),         /* VBD start event */
   _STR( eEPTEVT_CHATTER_LINE_BAD_DIGIT         ),   /* Chattering line - bad digit event */
   _STR( eEPTEVT_CHATTER_LINE_EXCESSIVE_DIALING ),   /* Chattering line - excessive dialing event */
   _STR( eEPTEVT_CHATTER_LINE_PULSE_EVENT       ),   /* Chattering line - indicates a pulse event is comming */
   _STR( eEPTEVT_ENCODER_SWITCH ),         /* Encoder switch by DSP */
   _STR( eEPTEVT_DECODER_SWITCH ),         /* Decoder switch by DSP */
   _STR( eEPTEVT_SES_STATUS    ),
   _STR( eEPTEVT_V18           ),         /* V18 tone detected */
   _STR( eEPTEVT_INGRESS_DTMF  ),         /* Ingress DTMF generated */
   _STR( eEPTEVT_NO_ING_CNX_ACTIVITY ),   /* No ingress activity threshold reached */
   _STR( eEPTEVT_NO_EG_CNX_ACTIVITY  ),   /* No egress activity threshold reached */
   _STR( eEPTEVT_HEC_GETSTATE  ),         /* HEC getstate event */

   _STR( CMGR_INVALID_HANDLE )
};

/* This text map should be identical to enum EPEVT defined in endpoint_api.h */
static CMTEXTMAP vrgEpEvtTextMap[] =
{
   _STR( EPEVT_NULL                    ),
   _STR( EPEVT_DTMF0                   ),
   _STR( EPEVT_DTMF1                   ),
   _STR( EPEVT_DTMF2                   ),
   _STR( EPEVT_DTMF3                   ),
   _STR( EPEVT_DTMF4                   ),
   _STR( EPEVT_DTMF5                   ),
   _STR( EPEVT_DTMF6                   ),
   _STR( EPEVT_DTMF7                   ),
   _STR( EPEVT_DTMF8                   ),
   _STR( EPEVT_DTMF9                   ),
   _STR( EPEVT_DTMFS                   ),
   _STR( EPEVT_DTMFH                   ),
   _STR( EPEVT_DTMFA                   ),
   _STR( EPEVT_DTMFB                   ),
   _STR( EPEVT_DTMFC                   ),
   _STR( EPEVT_DTMFD                   ),
   _STR( EPEVT_OFFHOOK                 ),
   _STR( EPEVT_ONHOOK                  ),
   _STR( EPEVT_EARLY_OFFHOOK           ),
   _STR( EPEVT_EARLY_ONHOOK            ),
   _STR( EPEVT_FLASH                   ),
   _STR( EPEVT_FAX                     ),
   _STR( EPEVT_MODEM                   ),
   _STR( EPEVT_LOWENERGY               ),
   _STR( EPEVT_DTMFL                   ),
   _STR( EPEVT_MEDIA                   ),
   _STR( EPEVT_TDD                     ),
   _STR( EPEVT_T38_STOP                ),
   _STR( EPEVT_T38_FAILURE             ),
   _STR( EPEVT_RINGING_ON              ),
   _STR( EPEVT_RINGING_OFF             ),
   _STR( EPEVT_VBD_STOP                ),
   _STR( EPEVT_VBD_START               ),
   _STR( EPEVT_FSK_CLIDRX              ),
   _STR( EPEVT_DTMF_CLIDRX             ),
   _STR( EPEVT_OPCOMPLETE              ),
   _STR( EPEVT_CPTONETIMEOUT           ),
   _STR( EPEVT_RINGDET                 ),
   _STR( EPEVT_RINGOFF                 ),
   _STR( EPEVT_RINGEND                 ),
   _STR( EPEVT_ENCODER_SWITCH          ),
   _STR( EPEVT_DECODER_SWITCH          ),
   _STR( EPEVT_DIALTONE                ),
   _STR( EPEVT_DIALTONE_END            ),
   _STR( EPEVT_DTMF_LEVEL              ),
   _STR( EPEVT_INGRESS_DTMF            ),
   _STR( EPEVT_CUSTOMTONE              ),
   _STR( EPEVT_CHATTER_LINE_BAD_DIGIT  ),
   _STR( EPEVT_CHATTER_LINE_EXCESSIVE_DIALING ),
   _STR( EPEVT_CHATTER_LINE_PULSE_EVENT       ),
   _STR( EPEVT_V18                     ),
   _STR( EPEVT_LT_RESULT               ),
   _STR( EPEVT_HEC_GETSTATE            ),

   _STR( CMGR_INVALID_HANDLE           )
};

/* This text map should be identical to enum CFG_ACCESS_ACT defined in cfgAccess.h */
static CMTEXTMAP cmCfgItemActTextMap[] =
{
   _STR( CFG_ITEM_GET        ),
   _STR( CFG_ITEM_SET        ),
   _STR( CFG_ITEM_GET_CB     ),
   _STR( CFG_ITEM_DEL        ),
   _STR( CFG_ITEM_INIT       ),

   _STR( CMGR_INVALID_HANDLE )
};

/* This list should contain concepts defined in PROV_CFG_ITEM in cfgAccess.h */
static CMTEXTMAP cmCfgItemTextMap[] =
{
   _STR( CFGITEM(SIP,  DigitMapConcept)           ),
   _STR( CFGITEM(SIP,  DigitMapExtVarConcept)     ),
   _STR( CFGITEM(SIP,  BasicCallConcept)          ),
   _STR( CFGITEM(SIP,  InternalCallConcept)       ),
   _STR( CFGITEM(SIP,  AnnouncementConcept)       ),
   _STR( CFGITEM(SIP,  StatusChangeConcept)       ),
   _STR( CFGITEM(SIP,  NoAnsConcept)              ),
   _STR( CFGITEM(SIP,  CIDConcept)                ),
   _STR( CFGITEM(SIP,  CIDBlkConcept)             ),
   _STR( CFGITEM(SIP,  CIDDisplayConcept)         ),
   _STR( CFGITEM(SIP,  CallFwdConcept)            ),
   _STR( CFGITEM(SIP,  CallFwdBusyConcept)        ),
   _STR( CFGITEM(SIP,  CallFwdNoAnsConcept)       ),
   _STR( CFGITEM(SIP,  CallWaitConcept)           ),
   _STR( CFGITEM(SIP,  CallHoldConcept)           ),
   _STR( CFGITEM(SIP,  CallXfrConcept)            ),
   _STR( CFGITEM(SIP,  CallBarrConcept)           ),
   _STR( CFGITEM(SIP,  CIDDelConcept)             ),
   _STR( CFGITEM(SIP,  DNDConcept)                ),
   _STR( CFGITEM(SIP,  MWIConcept)                ),
   _STR( CFGITEM(SIP,  AutoRecallConcept)         ),
   _STR( CFGITEM(SIP,  AutoCallbackConcept)       ),
   _STR( CFGITEM(SIP,  BLVConcept)                ),
   _STR( CFGITEM(SIP,  EServicesConcept)          ),
   _STR( CFGITEM(SIP,  SCFConcept)                ),
   _STR( CFGITEM(SIP,  ThreeWayCallConcept)       ),
   _STR( CFGITEM(SIP,  SubscrProgPinConcept)      ),
   _STR( CFGITEM(SIP,  ACRConcept)                ),
   _STR( CFGITEM(SIP,  SolBlkConcept)             ),
   _STR( CFGITEM(SIP,  DisAlertConcept)           ),
   _STR( CFGITEM(SIP,  SpDialConcept)             ),
   _STR( CFGITEM(SIP,  COTConcept)                ),
   _STR( CFGITEM(SIP,  HeldMediaConcept)          ),
   _STR( CFGITEM(SIP,  LocalSpeedDialingConcept)  ),
   _STR( CFGITEM(SIP,  HotLineConcept)            ),
   _STR( CFGITEM(SIP,  UnsolicitedMWIConcept)     ),
   _STR( CFGITEM(SIP,  UnsolicitedUAProfileConcept) ),
   _STR( CFGITEM(SIP,  FeatureCfg)                ),
   _STR( CFGITEM(SIP,  FeatureAct)                ),
   _STR( CFGITEM(SIP,  ContactHdrConcept)         ),
   _STR( CFGITEM(SIP,  OperatorDomainConcept)     ),
   _STR( CFGITEM(SIP,  DNSConcept)                ),
   _STR( CFGITEM(SIP,  PCSCFConcept)              ),
   _STR( CFGITEM(SIP,  BSFConcept)                ),
   _STR( CFGITEM(SIP,  PCSCFCritEvtCB)            ),
   _STR( CFGITEM(SIP,  UserConcept)               ),
   _STR( CFGITEM(SIP,  RemoteUserSysConcept)      ),
   _STR( CFGITEM(SIP,  RemoteUserEntryConcept)    ),
   _STR( CFGITEM(SIP,  LineSettingsConcept)       ),
   _STR( CFGITEM(SIP,  RoutingConcept)            ),
   _STR( CFGITEM(SIP,  AlarmConcept)              ),
   _STR( CFGITEM(SIP,  PCSCFDiscoveryEvt)         ),
   _STR( CFGITEM(SIP,  DectStatusConcept)         ),
   _STR( CFGITEM(EPT,  CodecConcept)              ),
   _STR( CFGITEM(EPT,  CodecVidConcept)           ),
   _STR( CFGITEM(EPT,  LineConcept)               ),
   _STR( CFGITEM(EPT,  AnnounceConcept)           ),
   _STR( CFGITEM(EPT,  StatusConcept)             ),
   _STR( CFGITEM(EPT,  CritEvtCB)                 ),
   _STR( CFGITEM(EPT,  CodecList)                 ),
   _STR( CFGITEM(EPT,  CodecVidList)              ),
   _STR( CFGITEM(PRV,  DevConcept)                ),
   _STR( CFGITEM(PRV,  ServerConcept)             ),
   _STR( CFGITEM(PRV,  RealmConcept)              ),
   _STR( CFGITEM(PRV,  SecConcept)                ),
   _STR( CFGITEM(PRV,  Status)                    ),
   _STR( CFGITEM(PRV,  CfgFile)                   ),
   _STR( CFGITEM(PRV,  SysInfo)                   ),
   _STR( CFGITEM(PRV,  RingCadenceConcept)        ),
   _STR( CFGITEM(PRV,  DevInternationalConcept)   ),
   _STR( CFGITEM(PRV,  PulseSignalConcept)        ),
   _STR( CFGITEM(PRV,  ToneConcept)               ),
   _STR( CFGITEM(PRV,  DectFPConcept)             ),
   _STR( CFGITEM(PRV,  DectPPConcept)             ),
   _STR( CMGR_INVALID_HANDLE                      )
};

/* This list should contain concepts defined in enum EPSIG in endpoint_api.h */
static CMTEXTMAP vrgEpSigTextMap[] =
{
   _STR( EPSIG_NULL                      ),
   _STR( EPSIG_BUSY                      ),
   _STR( EPSIG_CONF                      ),
   _STR( EPSIG_DIAL                      ),
   _STR( EPSIG_MSGW                      ),
   _STR( EPSIG_OHWARN                    ),
   _STR( EPSIG_RINGING                   ),
   _STR( EPSIG_RING0                     ),
   _STR( EPSIG_RING1                     ),
   _STR( EPSIG_RING2                     ),
   _STR( EPSIG_RING3                     ),
   _STR( EPSIG_RING4                     ),
   _STR( EPSIG_RING5                     ),
   _STR( EPSIG_RING6                     ),
   _STR( EPSIG_RING7                     ),
   _STR( EPSIG_CALLID_RINGING            ),
   _STR( EPSIG_CALLID_RING0              ),
   _STR( EPSIG_CALLID_RING1              ),
   _STR( EPSIG_CALLID_RING2              ),
   _STR( EPSIG_CALLID_RING3              ),
   _STR( EPSIG_CALLID_RING4              ),
   _STR( EPSIG_CALLID_RING5              ),
   _STR( EPSIG_CALLID_RING6              ),
   _STR( EPSIG_CALLID_RING7              ),
   _STR( EPSIG_REORDER                   ),
   _STR( EPSIG_SPLASH                    ),
   _STR( EPSIG_RINGBACK                  ),
   _STR( EPSIG_STUTTER                   ),
   _STR( EPSIG_INTRUSION                 ),
   _STR( EPSIG_WARNING                   ),
   _STR( EPSIG_DIAL2                     ),
   _STR( EPSIG_CALLWT                    ),
   _STR( EPSIG_CALLW1                    ),
   _STR( EPSIG_CALLW2                    ),
   _STR( EPSIG_CALLW3                    ),
   _STR( EPSIG_CALLW4                    ),
   _STR( EPSIG_SAS_CAS                   ),
   _STR( EPSIG_SAS_CAS1                  ),
   _STR( EPSIG_SAS_CAS2                  ),
   _STR( EPSIG_SAS_CAS3                  ),
   _STR( EPSIG_SAS_CAS4                  ),
   _STR( EPSIG_VMWI                      ),
   _STR( EPSIG_REV                       ),
   _STR( EPSIG_DTMF0                     ),
   _STR( EPSIG_DTMF1                     ),
   _STR( EPSIG_DTMF2                     ),
   _STR( EPSIG_DTMF3                     ),
   _STR( EPSIG_DTMF4                     ),
   _STR( EPSIG_DTMF5                     ),
   _STR( EPSIG_DTMF6                     ),
   _STR( EPSIG_DTMF7                     ),
   _STR( EPSIG_DTMF8                     ),
   _STR( EPSIG_DTMF9                     ),
   _STR( EPSIG_DTMFS                     ),
   _STR( EPSIG_DTMFH                     ),
   _STR( EPSIG_DTMFA                     ),
   _STR( EPSIG_DTMFB                     ),
   _STR( EPSIG_DTMFC                     ),
   _STR( EPSIG_DTMFD                     ),
   _STR( EPSIG_CALLID                    ),
   _STR( EPSIG_CALLCARD                  ),
   _STR( EPSIG_NETBUSY                   ),
   _STR( EPSIG_NETBUSY1                  ),
   _STR( EPSIG_DISCONNECT                ),
   _STR( EPSIG_PAYPHONE_REC              ),
   _STR( EPSIG_OSI                       ),
   _STR( EPSIG_PSTNCALLSETUP             ),
   _STR( EPSIG_PSTNCALLSETUP_CONNECTONLY ),
   _STR( EPSIG_OFFHOOK                   ),
   _STR( EPSIG_ONHOOK                    ),
   _STR( EPSIG_ANSWER                    ),
   _STR( EPSIG_ANALOG_LOOPBACK           ),
   _STR( EPSIG_LINE_RESET                ),
   _STR( EPSIG_DIAGTESTS_PROV_START      ),
   _STR( EPSIG_DIAGTESTS_NOPROV_START    ),
   _STR( EPSIG_DIAGTESTS_PC15_START      ),
   _STR( EPSIG_DIAGTESTS_CALIBRATE_START ),
   _STR( EPSIG_UPDATE_DTMFPLAYOUT        ),
   _STR( EPSIG_TXGAIN                    ),
   _STR( EPSIG_RXGAIN                    ),
   _STR( EPSIG_RING_WITH_DC_OFFSET       ),
   _STR( EPSIG_BOOSTED_LOOP_CURRENT      ),
   _STR( EPSIG_ADMIN_STATUS              ),
   _STR( EPSIG_RING_WAVEFORM             ),
   _STR( EPSIG_RINGBACK_CUST1            ),
   _STR( EPSIG_SPECIAL_DIAL              ),
   _STR( EPSIG_SB_DISCONNECT             ),
   _STR( EPSIG_INGRESS_DTMF              ),
   _STR( EPSIG_LINE_MODE_CONTROL         ),
   _STR( EPSIG_FILL_INFO                 ),
   _STR( EPSIG_INIT_RING                 ),
   _STR( EPSIG_LOOP_CLOSE                ),
   _STR( EPSIG_LOOP_OPEN                 ),
   _STR( EPSIG_ENABLE_METERING           ),
   _STR( EPSIG_METERING_BURST            ),
   _STR( EPSIG_NO_BATTERY                ),
   _STR( EPSIG_NORMAL_POLARITY           ),
   _STR( EPSIG_REDUCED_BATTERY           ),
   _STR( EPSIG_REVERSE_POLARITY          ),
   _STR( EPSIG_STEADY_FULL_BATTERY       ),
   _STR( EPSIG_STEADY_LOOP_CLOSE         ),
   _STR( EPSIG_STEADY_LOOP_OPEN          ),
   _STR( EPSIG_STEADY_NO_BATTERY         ),
   _STR( EPSIG_STEADY_NORMAL_POLARITY    ),
   _STR( EPSIG_STEADY_REDUCED_BATTERY    ),
   _STR( EPSIG_STEADY_REVERSED_POLARITY  ),
   _STR( EPSIG_CADENCE_RING_BASE         ),
   _STR( EPSIG_CADENCE_RING_MAX          ),
   _STR( EPSIG_DAA_DISABLE               ),
   _STR( EPSIG_DAA_ENABLE                ),

   _STR( CMGR_INVALID_HANDLE             )
};

/* This text map should be identical to enum CMGREVT defined in cmgrMainCfg.h
 */
static CMTEXTMAP cmCmEvtTextMap[] =
{
   _STR( eCMGREVT_ONHOOK             ),
   _STR( eCMGREVT_OFFHOOK            ),
   _STR( eCMGREVT_OFFHOOK_IN_LOCKSTATE ),
   _STR( eCMGREVT_LINE_ACTIVE        ),
   _STR( eCMGREVT_LINE_INACTIVE      ),
   _STR( eCMGREVT_MWI_ON             ),
   _STR( eCMGREVT_MWI_OFF            ),
   _STR( eCMGREVT_OPER_OK            ),
   _STR( eCMGREVT_OPER_NOK           ),
   _STR( eCMGREVT_OPER_PROGRESS      ),
   _STR( eCMGREVT_OPER_ACTIVECALLS   ),
   _STR( eCMGREVT_CALL_STATS         ),
   _STR( eCMGREVT_GLOB_STATS         ),
   _STR( eCMGREVT_NO_SEC             ),
   _STR( eCMGREVT_DIALPLAN_ERROR     ),
   _STR( eCMGREVT_OPER_NOK_FORBIDDEN ),
   _STR( eCMGREVT_MESSAGE            ),
   _STR( eCMGREVT_MSG_HDL            ),
   _STR( eCMGREVT_MSG_RSP            ),
   _STR( eCMGREVT_CALL_NEW           ),
   _STR( eCMGREVT_CALL_RINGBACK      ),
   _STR( eCMGREVT_CALL_CONNECT       ),
   _STR( eCMGREVT_CALL_ENDED         ),
   _STR( eCMGREVT_SVC_APPLY          ),
   _STR( eCMGREVT_SVC_DENY           ),
   _STR( eCMGREVT_CONF_ESTAB         ),
   _STR( eCMGREVT_CALL_XFER          ),
#if CMGRCFG_DEBUG_INFO
   _STR( eCMGREVT_DEBUG_INFO         ),
#endif
   _STR( eCMGREVT_TARGETS_UPDATE     ),
   _STR( eCMGREVT_PUBLISH_TARGET     ),
   _STR( eCMGREVT_SUB_OK             ),
   _STR( eCMGREVT_SUB_NOK            ),
   _STR( eCMGREVT_SUB_MWI_OK         ),
   _STR( eCMGREVT_SUB_MWI_NOK        ),
   _STR( eCMGREVT_SUB_UAP_OK         ),
   _STR( eCMGREVT_SUB_UAP_NOK        ),
   _STR( eCMGREVT_SUB_CFR_OK         ),
   _STR( eCMGREVT_SUB_CFR_NOK        ),
   _STR( eCMGREVT_CFG_USR_ADD_FAIL   ),
   _STR( eCMGREVT_STATUS_COMPLETED   ),
   _STR( eCMGREVT_ANNOUNCECHECK      ),

   _STR( CMGR_INVALID_HANDLE         )
};

/* This text map should be identical to enum CMGRSESCMD defined in cmgrMainCfg.h */
static CMTEXTMAP cmSesCmdTextMap[] =
{
   _STR( eCMGRSESCMD_CREATE          ),
   _STR( eCMGRSESCMD_CREATE_INT      ),
   _STR( eCMGRSESCMD_CREATE_BARGEIN  ),
   _STR( eCMGRSESCMD_UPDATE          ),
   _STR( eCMGRSESCMD_UNMUTE_INT      ),
   _STR( eCMGRSESCMD_MUTE            ),
   _STR( eCMGRSESCMD_MUTE_INT        ),
   _STR( eCMGRSESCMD_TERMINATE       ),
   _STR( eCMGRSESCMD_TERMINATE_INT   ),
   _STR( eCMGRSESCMD_TERMINATE_BARGEIN),
   _STR( eCMGRSESCMD_STATS           ),
   _STR( eCMGRSESCMD_ACTMONTHRES     ),
   _STR( eCMGRSESCMD_NEWRTPONLY      ),

   _STR( CMGR_INVALID_HANDLE         )
};

/* This text map should be identical to enum CMGRPHYCMD defined in cmgrMainCfg.h */
static CMTEXTMAP cmEptCmdTextMap[] =
{
   _STR( eCMGRPHYCMD_INIT    ),
   _STR( eCMGRPHYCMD_DEINIT  ),
   _STR( eCMGRPHYCMD_CREATE  ),
   _STR( eCMGRPHYCMD_DESTROY ),
   _STR( eCMGRPHYCMD_SIGNAL  ),

   _STR( CMGR_INVALID_HANDLE )
};

extern volatile BOS_BOOL shutdownVoice;

extern CCTKDFTALLCFG gCfgBlkDefault;

/* Structure for storing IP family */
static CFGPROVIPFAMILYCFG ipFamilyCfg;

/* ---- Callback Declarations  ------------------------------------ */
void cmEndpointCtlCb( CMGREPCMD *pCmd );
BOS_STATUS cmProvCb( PROV_CFG_ITEM cfgItem, PROV_CFG_IDX *pCfgIx, void *pData, CFG_ACCESS_ACT eCfgAct );
void cmStatusCb( BOS_UINT32 uRid, CMGRSTATUS eStatus );
BOS_UINT32 cmSesCtlCb( CMGRSESCMD eCmd, BOS_UINT32 uPhy, BOS_UINT32 uHdl, BOS_UINT32 uCid, BOS_UINT32 uLine, void *pData );
void cmEventCb ( CMGREVT eEvt, BOS_UINT32 uApp, BOS_UINT32 uUsr, BOS_UINT32 uLine, void *pData );
void cmEgressPktRecvCb( int rtpHandle, void *packet, int length );
void cmEgressRtcpRecvCb( int rtpHandle, void *packet, int length );
#if CMGRCFG_FIREWALL_CONTROL
void cmFirewallCb( CMGRFWCMD eCmd, BOS_UINT32 uUsr, void *pData );
#endif
void vrgEndptEventCb( ENDPT_STATE *endptState, int cxid, EPEVT event, void *pdata, int length, int data );
void vrgEndptPacketCb( ENDPT_STATE *endptState, int uHdl, EPPACKET *epPacketp, int length );

/* ---- Private Function Declarations  ------------------------------------ */
static BOOL  isWidebandCodec( CODEC_TYPE  type );
/* Configuration functions */
static void                cmCfgInitialize( CMGRCFGBLK * pCmCfg);
static CFGSIPUSERCFG*      cmCfgGetUser( char* index );
static void                cmCfgDelUser( void* ptr );
static CFGEPTLINECFG*      cmCfgGetLine( int index );
static void                cmCfgDelLine( void* ptr );
static CFGSIPPCSCF*        cmCfgGetPcscf( char* index );
static BOS_STATUS          cmCfgSetPcscf( CFGSIPPCSCF* pcscf, char* index );
static void                deletePCSCFTargetList( CFGPCSCFTARGETADDRLIST *pList );
static void                cmCfgDelPcscf( void* ptr );
static CFGEPTCODECCFG*     cmCfgGetCodec( char* user );
static void                cmCfgDelCodec( void* ptr );
static CFGPROVDEVICECFG*   cmCfgGetDevice( void );
static void                cmCfgDelDevice( void* ptr );
static CFGSIPBASICCALL*    cmCfgGetBasicCall( char* index );
static BOS_STATUS          cmCfgSetBasicCall( CFGSIPBASICCALL* basicCall, char* index );
static void                cmCfgDelBasicCall( void* ptr );
static CFGSIPINTERNALCALL* cmCfgGetInternalCall( BOS_UINT32 index );
static void                cmCfgDelInternalCall( void* ptr );
static CFGSIPNOANS*        cmCfgGetNoAnswer( char* user );
static void                cmCfgDelNoAnswer( void* ptr );
static CFGSIPCALLHOLD*     cmCfgGetCallHold( char* user );
static void                cmCfgDelCallHold( void* ptr );
static CFGEPTSTATUSCFG*    cmCfgGetEptStatus( int index );
static void                cmCfgDelEptStatus( void* ptr );
static CFGSIPHELDMEDIA*    cmCfgGetHeldMedia( char* user );
static void                cmCfgDelHeldMedia( void* ptr );
static CFGEPTCODECLIST*    cmCfgGetCodecList( char* user);
static void                cmCfgDelCodecList( void* ptr );
static CFGSIPCALLWAIT*     cmCfgGetCallWait( char* user );
static BOS_STATUS          cmCfgSetCallWait( CFGSIPCALLWAIT* callWait, char* user );
static void                cmCfgDelCallWait( void* ptr );
static CFGSIPTHREEWAYCALL* cmCfgGetCallConferencing( char* user );
static BOS_STATUS          cmCfgSetCallConferencing( CFGSIPTHREEWAYCALL* confCall, char* user );
static void                cmCfgDelCallConferencing( void* ptr );
static CFGSIPCALLXFER*     cmCfgGetCallTransfer( char* user );
static void                cmCfgDelCallTransfer( void* ptr );
static CFGSIPCALLBARR*     cmCfgGetCallBarring( char* user);
static BOS_STATUS          cmCfgSetCallBarring( CFGSIPCALLBARR* callBarring, char* user );
static void                cmCfgDelCallBarring( void* ptr );
static CFGSIPAUTOCALL*     cmCfgGetCallReturn( char* user );
static void                cmCfgDelCallReturn( void* ptr );
static CFGSIPAUTOCALL*     cmCfgGetCallRedial( char* user );
static void                cmCfgDelCallRedial( void* ptr );
static CFGSIPCID*          cmCfgGetCallIdStatus( char* user );
static void                cmCfgDelCallIdStatus( void* ptr );
static CFGSIPCIDDISPLAY*   cmCfgGetCallIdConf( char* user );
static void                cmCfgDelCallIdConf( void* ptr );
static CFGSIPCIDBLOCK*     cmCfgGetCallIdBlockOnce( char* user );
static void                cmCfgDelCallIdBlockOnce( void* ptr );
static CFGSIPCIDDEL*       cmCfgGetCallIdUnblockOnce( char* user );
static void                cmCfgDelCallIdUnblockOnce( void* ptr );
static CFGSIPACR*          cmCfgGetAnonCallRejection( char* user );
static void                cmCfgDelAnonCallRejection( void* ptr );
static CFGSIPDND*          cmCfgGetDoNotDisturb( char* user );
static void                cmCfgDelDoNotDisturb( void* ptr );
static CFGSIPHOTLINE*      cmCfgGetWarmLine( char* user );
static BOS_STATUS          cmCfgSetWarmLine( CFGSIPHOTLINE* warmLine, char* user );
static void                cmCfgDelWarmLine( void* ptr );
static CFGSIPMWI*          cmCfgGetMwi( char* user );
static void                cmCfgDelMwi( void* ptr );
static CFGSIPUNSOLICITEDNOTIFY*     cmCfgGetUnsolicitedMwi( char* user );
static void                cmCfgDelUnsolicitedMwi( void* ptr );
static CFGSIPUNSOLICITEDNOTIFY*     cmCfgGetUnsolicitedUAProfile( char* user );
static void                cmCfgDelUnsolicitedUAProfile( void* ptr );
static CFGSIPDIGITMAPEXTVAR*  cmCfgGetExtVar( char* user, char* varName );
static void                cmCfgDelExtVar( void* ptr );
#ifdef BRCM_SIP_TLS_SUPPORT
static CFGSECTLSCFG*       cmCfgGetTls( void );
static void                cmCfgDelTls( void* ptr );
#endif /* BRCM_SIP_TLS_SUPPORT */
static CFGSIPCONTACT*      cmCfgGetSipContactHdr( char *index );
static void                cmCfgDelSipContactHdr( CFGSIPCONTACT *pContact );
static CFGSIPEMERGE* cmCfgGetSipEmergency( char* index );
static void cmCfgDelSipEmergency( void* ptr );
static CFGSIPACTSTAT* cmCfgGetActStat( char* user );
static void cmCfgDelActStat( void* ptr );
static CFGSIPBLV* cmCfgGetBusyLineVerify( char* ptr );
static void cmCfgDelBusyLineVerify( void* ptr );
static CFGSIPSCF* cmCfgGetSelectiveCallFwd( char* ptr );
static void cmCfgDelSelectiveCallFwd( void* ptr );
static CFGSIPUNSOLICITEDNOTIFY* cmCfgGetUnsolicitedNotify( char* ptr );
static void cmCfgDelUnsolicitedNotify( void* ptr );
static CFGSIPLOCALSPEEDDIALING* cmCfgGetLocalSpeedDialing( char* ptr );
static void cmCfgDelLocalSpeedDialing( void* ptr );

static BOS_BOOL            convertDialplanToCmDmap( char* pDpIn, char* pDpOut, int vpInst, int lineInst );
static CFGSIPDIGITMAP*     cmCfgGetDigitMap( char* index );
static void                cmCfgDelDigitMap( void* ptr );
static void                setEndptGains( unsigned int uPhy );
static void                setExtensionCallStatus( unsigned int uTerm, CMGREVT data );
/* Mapping functions */
static void                mapMediaInfo( int uPhy, CMGRMEDINFO* cmMediaInfo, EPZCNXPARAM* eptCnxParam, CMVRG_MAP_DIRECTION direction );
static void                mapStreamInfo( CODECCNXLIST* vrgCnxList, CCTKSTRMINFO* cctkStreamInfo, BOS_UINT32 uPhy );
static void                mapStreamConfig( EPZCNXPARAM* eptCnxParam, CMGRMEDINFO* cmMediaInfo );
static char*               getStrFromId( BOS_UINT32 itemId, CMTEXTMAP map[] );
static BOS_UINT32          getIdFromStr( char* itemStr, CMTEXTMAP map[] );
static BOS_UINT32          getCctkTraceGroup( char* traceGroupStr );
static CODEC_TYPE          getAmrPrefRate( BOS_UINT32 uPhy, BOS_BOOL bWideband, BOS_BOOL bOctetAlign, BOS_UINT32 uModeSet );
#if CCTKCFG_RED
static int                 getRedundancyLevel( BOS_UINT32 uPhy );
#endif
/* T38 session tracking */
static BOS_STATUS          mapCmToT38Session( int uHdl, int * pHdlT38 );
static BOS_STATUS          mapT38ToCmSession( int t38Hdl, int * pCmHdl );
static BOS_STATUS          reserveNewT38SessionEntry( int uHdl );
static BOS_STATUS          assignT38Session( int cmHdl, int t38SessionHdl );
static BOS_STATUS          freeT38Session( int cmHdl );
static BOS_STATUS          t38SessionListInit( void );
static BOS_STATUS          t38SessionListDeInit( void );
#if CMGRCFG_FIREWALL_CONTROL
/* Firewall-related functions */
static BOS_STATUS          cmFirewallInit( void );
#endif
/* Stream and media-related functions */
static int                 rtpCreateConnection( CMGRMEDINFO* pCmMediaInfo );
static int                 rtpUpdateConnection( BOS_UINT32 uHdl, CMGRMEDINFO* pCmMediaInfo );
static void                addVoiceCallLog( BOS_UINT32 cmLine, CCTKCDRINFO* pCdr, char *pCallTrace );
static void                addVoiceCallLogSession( BOS_UINT32 cmLine, int callLogInst, CCTKCDRINFO* pCdr, char *pCallTrace );
/* Callback message queue */
static BOS_STATUS          cmCbMsgQInit( void );
static BOS_STATUS          cmCbMsgQDeInit( void );

#ifdef BRCM_VOICE_SRTP_SUPPORT
static BOS_STATUS cmSrtpInit( void );
static BOS_STATUS cmSrtpDeinit( void );
static BOS_STATUS cmSrtpCreateStream( int cnxid, BOS_UINT16* headerSize, CCTKCRYPTOINFO* localCrypto, CCTKCRYPTOINFO* remoteCrypto );
static BOS_STATUS cmSrtpModifyStream( int cnxid, BOS_UINT16* headerSize, CCTKCRYPTOINFO* localCrypto, CCTKCRYPTOINFO* remoteCrypto );
static BOS_STATUS cmSrtpDeleteStream( int cnxid );
static BOS_STATUS cmSrtpProtect( int cnxid, void* packet, int* length, int type );
static BOS_STATUS cmSrtpUnprotect( int cnxid, void* packet, int* length, int type );
#endif /* BRCM_VOICE_SRTP_SUPPORT */

static EPMEDIATYPE getMediaType( void * pPacket, int pktLength, int uHdl );
static BOOL validatePktSubLength( int currentLen, int newSubLen, int maxLen );
static void getUserFromSipUriHelper( char *sipUri, char *szUser, int maxLen );
static void copyCallStatsHelper( CCTKCALLMETRICS *pCallMetrics, EPZCNXSTATS *pCnxStats );
static void copyExtCallStatsHelper( CCTKEXTCALLSTATS *pExtCallStats, EPVOIPMETRICS *pVoipMetrics );

static CmsRet getFirstActiveSipNetworkInst( int vpInst, int *networkInst );
static CmsRet getFirstActiveSipNetworkInstForFirstVp( int *vpInst, int *networkInst );


/***********************************************************************************
** FUNCTION:   cmHandleHookStateEvents
**
** PURPOSE:    Handle hook state events
**
** PARAMETERS: eEvt - CMGR event
**             uApp - terminal number
**
** RETURNS:    None
**
** NOTE:
***********************************************************************************/
static void cmHandleHookStateEvents(CMGREVT eEvt, BOS_UINT32 uApp)
{
   char tempObj[MAX_STR] = { 0 };
   DAL_VOICE_PARMS parms = { 0 };
   BOS_UINT32 uTermId = dispMapTermNumToTermId( uApp );

   if( uTermId == DISPATCH_INVALID )
       return;

   voiceCmsAcquireLock();

   // Get instance mapping
   dalVoice_mapSpNumToVpInst( 0, &parms.op[0] );
   parms.op[1] = uTermId;
   dalVoice_mapPotsFxsNumToInst( &parms, &parms.op[1]);

   voiceCmsReleaseLock();

   switch (eEvt)
   {
      case eCMGREVT_LINE_ACTIVE:
      {
         voiceCmsAcquireLock();

         dalVoice_GetVoiceFxsLineHookState( &parms, tempObj, sizeof(tempObj));
         if (!strncmp(tempObj, MDMVS_ONHOOK, sizeof(tempObj)))
         {
            dalVoice_SetVoiceFxsLineHookState( &parms, MDMVS_ONHOOKWITHACTIVITY);
         }

         voiceCmsReleaseLock();
      }
      break;

      case eCMGREVT_LINE_INACTIVE:
      {
         voiceCmsAcquireLock();

         dalVoice_GetVoiceFxsLineHookState( &parms, tempObj, sizeof(tempObj));
         if (!strncmp(tempObj, MDMVS_ONHOOKWITHACTIVITY, sizeof(tempObj)))
         {
            dalVoice_SetVoiceFxsLineHookState( &parms, MDMVS_ONHOOK);
         }

         voiceCmsReleaseLock();
      }
      break;

      case eCMGREVT_ONHOOK:
      {
         voiceCmsAcquireLock();

         dalVoice_SetVoiceFxsLineHookState( &parms, MDMVS_ONHOOK);

         voiceCmsReleaseLock();
#ifdef BRCM_PKTCBL_SUPPORT
         voiceEventLogAdd( VOICELOGEVENT_HOOKSTATE_ON_HOOK, dispMapTermNumToEndptId( uApp ) );
#endif /* BRCM_PKTCBL_SUPPORT */
      }
      break;

      case eCMGREVT_OFFHOOK:
      {
         voiceCmsAcquireLock();

         dalVoice_SetVoiceFxsLineHookState( &parms, MDMVS_OFFHOOK);

         voiceCmsReleaseLock();
#ifdef BRCM_PKTCBL_SUPPORT
         voiceEventLogAdd( VOICELOGEVENT_HOOKSTATE_OFF_HOOK, dispMapTermNumToEndptId( uApp ) );
#endif /* BRCM_PKTCBL_SUPPORT */
      }
      break;

      default:
      break;
   }
}

/***********************************************************************************
** FUNCTION:   cmInit( void )
**
** PURPOSE:    Initializaes the Call Manager.
**
** PARAMETERS: None
**
** RETURNS:    None.
**
** NOTE:
***********************************************************************************/
void cmInit( void )
{
   int  i, vpInst = 0, lineInst = 0, numLine;
   CMGRCFGBLK cmCfg;  /* Call manager main config block */
#if VOICE_IPV6_SUPPORT
   char ipFamily[ MAX_STR ];
#endif
   DAL_VOICE_PARMS parms; /* Used for dal functions */

   /* initialize cnxparams */
   memset( epCnxParams, 0, sizeof(epCnxParams));

   /* Initialize the t38 session list */
   t38SessionListInit();

   /* Initialize the Callback Message Queue */
   cmCbMsgQInit();

   cmCfgInitialize(&cmCfg);      /* Initialize the Call Manager configuration items */

   voiceCmSigLogSetup();   /* Set up SIP Packet Logging */

   cmgrInit( &cmStatusCb );/* Init Call Manager */

   /* Start call manager using the predefined configuration block */
   cmgrStartup( &cmStatusCb, &cmCfg );

#ifdef BRCM_VOICE_SRTP_SUPPORT
   cmSrtpInit();
#endif

   /* Aquire Lock */
   voiceCmsAcquireLock();

   dalVoice_mapSpNumToVpInst( 0, &vpInst );
   parms.op[0] = vpInst; 

   /* reset line statistics */
   dalVoice_GetNumOfLine( &parms, &numLine );
   for( i = 0; i < numLine; i++)
   {
      dalVoice_mapAcntNumToLineInst( vpInst, i, &lineInst );

      parms.op[1] = lineInst;

      dalVoice_ResetCcLineStats( &parms );
   }
   /* Release Lock */
   voiceCmsReleaseLock();

#if VOICE_IPV6_SUPPORT
   voiceCmsAcquireLock();
   dalVoice_GetIpFamily( &parms, (char*)ipFamily, MAX_STR);
   voiceCmsReleaseLock();
   if ( !strncmp( ipFamily, MDMVS_IPV6, sizeof(ipFamily)) )
   {
      ipFamilyCfg.IpAddressFamily = BOS_IPADDRESS_TYPE_V6;
   }
   else
#endif
   {
      ipFamilyCfg.IpAddressFamily = BOS_IPADDRESS_TYPE_V4;
   }
}

/***********************************************************************************
** FUNCTION:   cmDeInit( void )
**
** PURPOSE:    DeInitializes the Call Manager.
**
** PARAMETERS: None
**
** RETURNS:    None.
**
** NOTE:
***********************************************************************************/
void cmDeInit( void )
{
   /* Shutdown call manager */
   cmgrDeinit(CMGR_DEINIT_MAXTIMEOUT);

   /* De-Init the callback message queue once the shutdown is completed */
   cmCbMsgQDeInit();

   /* De-Init t38 session list */
   t38SessionListDeInit();

#ifdef BRCM_VOICE_SRTP_SUPPORT
   cmSrtpDeinit();
#endif

   /* De-init SIP-LOG IPs */
   voiceCmSigLogDeinit();
}


/***********************************************************************************
** FUNCTION:   cmEndpointCtlCb
**
** PURPOSE:    Callback functionality for endpoint action control outside of
**             the Call Manager.
**
** PARAMETERS: pCmd - the command to be passed to the endpoint.  This is a
**                    generic command interface which can be used for many
**                    purposes.
**
** RETURNS:    None.
**
** NOTE:
***********************************************************************************/
void cmEndpointCtlCb( CMGREPCMD *pCmd )
{
   BOS_ASSERT( pCmd );
   char ipFamily[ MAX_STR ];

   char * tempCmd = getStrFromId( pCmd->eAction, cmEptCmdTextMap );

   CMINTFLOG_INFO(( "%s", tempCmd ));

   switch( pCmd->eAction )
   {
      case eCMGRPHYCMD_INIT:
      {
         CMINTFLOG_INFO(( "Initialized with %p", pCmd->cmd.init.evt ));
         /* Setup callback */
         vrgCmCtl = pCmd->cmd.init.evt;

         /* Endpoint configuration objects */
         ENDPT_INIT_CFG vrgEndptInitCfg = {0};
         DAL_VOICE_PARMS parms = {0}; /* Used for dal functions */
         int vpInst = -1; /* Maps CM<->MDM lines */
         char tempObj[MAX_STR] = {0};
         int totalExt = 0, extInst = 0, termId = -1, termType = -1, numPhysFxsEndpt = 0;
         CmsRet ret;

         /* Aquire Lock */
         voiceCmsAcquireLock();

         /* We only support a single country profile and IP family setting for our entire
          * system at one time therefore just get settings for the first voice profile */
         dalVoice_mapSpNumToVpInst( 0, &vpInst );
         parms.op[0] = vpInst;
         parms.op[1] = 0; /* Since it's a VoiceProfile setting, no need to use the line instance */

         /* Setup endpoint configuration for country profile */
         dalVoice_GetRegionVrgCode( &parms, tempObj, MAX_STR );
         vrgEndptInitCfg.country = (VRG_COUNTRY)atoi(tempObj);

         dalVoice_GetIpFamily( &parms, (char*)ipFamily, MAX_STR );

         dalVoice_GetNumOfExtension( &parms, &totalExt );

         /* Setup endpoint configuration for boosted loop current */
         dalVoice_GetNumPhysFxsEndpt( &numPhysFxsEndpt );
         for ( int i = 0; i < numPhysFxsEndpt; i++ )
         {
            int fxsInst = -1;
            parms.op[1] = i;
            dalVoice_mapPotsFxsNumToInst( &parms, &fxsInst );
            parms.op[1] = fxsInst;

            memset( tempObj, 0, sizeof(tempObj) );
            ret = dalVoice_GetEndPntBoostedLoopCurrent( &parms, tempObj, sizeof(tempObj) );
            if ( CMSRET_SUCCESS == ret && tempObj[0] != '\0' && i < VOICE_MAX_PHYS_ENDPT )
            {
               vrgEndptInitCfg.bBoostedLoopCurrent[i] = ( BOS_TRUE == convertStringToBool( tempObj ) ? 1 : 0 );
            }
         }

         /* Release Lock */
         voiceCmsReleaseLock();

         vrgEndptInit( &vrgEndptInitCfg,  /* ENDPT_INIT_CFG */
                       vrgEndptEventCb,   /* endptEventCallback */
                       vrgEndptPacketCb,  /* endptPacketCallback */
                       NULL,              /* getProvisDataCallback */
                       NULL,              /* setProvisDataCallback */
                       NULL,              /* endptPacketReleaseCallback (not used) */
                       NULL );            /* endptTaskShutdownCallback (not used */

         /* Initialize the RTP stack */
         rtpInit();

         /* Signal dispatch to create all endpoints */
         if( dispPhyCreate() != BOS_STATUS_OK )
         {
            CMINTFLOG_ERROR(( "dispPhyCreate failed" ));
         }
         /* Configure Dispatch layer now that cmgr is initialized and endpoints have been created */
         if( dispConfigure() != BOS_STATUS_OK )
         {
            CMINTFLOG_ERROR(( "dispConfigure failed" ));
            exit( -1 );
         }

         voiceCmsAcquireLock();
         for( unsigned int i=0; i < totalExt; i++)
         {
            dalVoice_mapExtNumToExtInst( vpInst, i, &extInst  );
            parms.op[1] = extInst;
            dalVoice_GetCallCtrlExtAssocType( &parms, &termType );
            if(termType == TERMTYPE_FXS) 
            {
               /* Only set endpoint ID in extension for FXS terminals for now */ 
               parms.op[1] = parms.op[2]; /* fxs instance id in op[2] */
               dalVoice_mapPotsFxsInstToNum( &parms, &termId );
               BOS_UINT32 endptNum = dispMapTermIdToEndptId( termId, termType );
               parms.op[1] = extInst;
               dalVoice_SetCallCtrlExtEpId( &parms, endptNum );
            }
         }
         dalVoice_DeleteAllActiveCallStats();
         voiceCmsReleaseLock();
      }
      break;

      case eCMGRPHYCMD_DEINIT:
      {
         /* DeInit RTP stack */
         rtpDeinit();

         /* Shutdown the Endpoint Layer */
         vrgEndptDeinit();

         vrgCmCtl = NULL;

         CMINTFLOG_INFO(( "De-initialized" ));
         /* Call manager is deinitialized. Erase callback */
      }
      break;

      case eCMGRPHYCMD_CREATE:
      {
         /* All endpoint creation is done in terminal init */
      }
      break;

      case eCMGRPHYCMD_DESTROY:
      {
         /* All endpoint deletion is done in terminal init */
      }
      break;

      case eCMGRPHYCMD_SIGNAL:
      {
         BOS_UINTP value;
         EPSIG vrgSignal;
         char* tempSig;
         BOS_UINT32 uTerminal = pCmd->uPhy;                      /* Terminal number */
         BOS_UINT32 uEp = dispMapTermNumToEndptId( uTerminal );  /* Assigned Endpoint */
         BOS_UINT32 uLine = pCmd->cmd.sig.uLine;                 /* SIP Line number */
         BOS_UINT32 uCid = pCmd->cmd.sig.uCid;                   /* Call id */

         vrgSignal = (EPSIG) mapItem( pCmd->cmd.sig.uSig, cmEpSigMap, CM_TO_VRG );

         if(vrgSignal == CMGR_INVALID_HANDLE)
         {
            CMINTFLOG_ERROR(( "Could not map call manager signal %d.", (EPTSIG)pCmd->cmd.sig.uSig ));
            return;
         }

         /* Fill in signal information */
         switch ( (EPTSIG)pCmd->cmd.sig.uSig )
         {
            case eEPTSIG_INGRESS_DTMF:
            {
               value = (BOS_UINTP)pCmd->cmd.sig.pData;
            }
            break;

            case eEPTSIG_CALLID:
            {
               if( pCmd->cmd.sig.eAct == eCMGREPSIGACT_STOP )
               {
                  value = FALSE;
               }
               else
               {
                  /* vrgEndpt expects the CLID string in the value field */
                  value = (BOS_UINTP)pCmd->cmd.sig.pData;
               }
            }
            break;

            case eEPTSIG_OSI: 
            { 
               if( pCmd->cmd.sig.eAct == eCMGREPSIGACT_STOP )  
               { 
                  value = FALSE; 
               }
               else
               {
                  /* points to 32-bit integer osiTimeout supplied by caller */
                  value =*(BOS_UINT32 *)(pCmd->cmd.sig.pData);
               }
            } 
            break;

            case eEPTSIG_VMWI:
            {
               /* For VMWI, pData shows the number of waiting messages. Note that our CLASS 
                * state machine only accepts ON/OFF at this point */
               value = (BOS_UINTP)pCmd->cmd.sig.pData;
            }
            break; 

            case eEPTSIG_NULL:
            {
               /* Ignore */
               return;
            }
            break;

            default:
            {
               switch ( pCmd->cmd.sig.eAct )
               {
                  case eCMGREPSIGACT_START:
                  case eCMGREPSIGACT_REPEAT:
                  {
                     value = TRUE; /* Signal ON */
                  }
                  break;

                  case eCMGREPSIGACT_STOP:
                  default:
                  {
                     value = FALSE; /* Signal OFF */
                  }
                  break;
               }
            }
            break;
         }

         tempSig = getStrFromId( vrgSignal, vrgEpSigTextMap );

         if( ( uTerminal == DISPATCH_INVALID ) ||
             ( uEp == DISPATCH_INVALID ) )
         {
            CMINTFLOG_ERROR(( "No dispatched endpoint for user [%d]", pCmd->uPhy ));
            return;
         }

         CMINTFLOG_INFO(( "Line [%X], Terminal [%X], AssignedEpt [%X], Cid [%X], Signal [%s | %d], Value [%s]",
            uLine,                                     /* SIP line number */
            uTerminal,                                 /* Terminal number */
            uEp,                                       /* Endpoint, if valid */
            uCid,                                      /* call Id */
            (tempSig == NULL) ? "(unknown)" : tempSig, /* Signal (string) */
            vrgSignal,                                 /* Signal (#) */
            (value == FALSE) ? "OFF" :                 /* Signal value */
               ( (vrgSignal == EPSIG_CALLID) ? (char*)value : "ON" ) ));

         if( mapTermNumToTermType( uTerminal ) == TERMTYPE_FXO )
         {
            /* Handle FXO cases */
            switch( (EPTSIG)pCmd->cmd.sig.uSig )
            {
               case eEPTSIG_RINGING:
               case eEPTSIG_RINGINT:
               case eEPTSIG_RING0:
               case eEPTSIG_RING1:
               case eEPTSIG_RING2:
               case eEPTSIG_RING3:
               case eEPTSIG_RING4:
               case eEPTSIG_RING5:
               case eEPTSIG_RING6:
               case eEPTSIG_RING7:
               case eEPTSIG_CALLID_RINGING:
               case eEPTSIG_CALLID_RINGINT:
               case eEPTSIG_CALLID_RING0:
               case eEPTSIG_CALLID_RING1:
               case eEPTSIG_CALLID_RING2:
               case eEPTSIG_CALLID_RING3:
               case eEPTSIG_CALLID_RING4:
               case eEPTSIG_CALLID_RING5:
               case eEPTSIG_CALLID_RING6:
               case eEPTSIG_CALLID_RING7:
               {
                  /* Ringing the FXO terminal means we need to sieze the line and make
                  ** an outgoing FXO call. This call will be to  the string stored in
                  ** pCmd->cmd.sig.pData.
                  */
                  char* dialString = (char*)pCmd->cmd.sig.pData;

                  if( pCmd->cmd.sig.eAct == eCMGREPSIGACT_STOP )
                  {
                     break;
                  }

                  if( dialString == NULL || strlen( dialString ) <= 0 )
                  {
                     /* Nothing to dial. Send onhook right away. */
                     CMINTFLOG_ERROR(( "No dialstring! Going onhook." ));
                     vrgCmCtl( eEPTEVT_ONHOOK, uTerminal, pCmd->cmd.sig.uSes, NULL );
                     return;
                  }

                  /* Send EPSIG_OFFHOOK to seize the line */
                  vrgEndptSignal( (ENDPT_STATE *)&vrgEndptArchive[ uEp ],       /* Pointer to the endpoint state object */
                                  (pCmd->cmd.sig.uSes == CMGR_INVALID_HANDLE)
                                     ? -1 : pCmd->cmd.sig.uSes,                 /* VRG cnxId */
                                  EPSIG_OFFHOOK,                                /* Signal */
                                  TRUE,                                         /* Signal Value */
                                  -1,                                           /* Duration - not used */
                                  -1,                                           /* Period - not used */
                                  -1 );                                         /* Repetition - not used */

                  CMINTFLOG_INFO(( "Sent offhook. Preparing to dial \"%s\".", dialString ));

                  /* Send EPSIG_PSTNCALLSETUP with dailstring and endpoint # of the PSTN endpoint */
                  vrgEndptSignal( (ENDPT_STATE *)&vrgEndptArchive[ uEp ],       /* Pointer to the endpoint state object */
                                  (pCmd->cmd.sig.uSes == CMGR_INVALID_HANDLE)
                                     ? -1 : pCmd->cmd.sig.uSes,                 /* VRG cnxId */
                                  EPSIG_PSTNCALLSETUP,                          /* Signal */
                                  (BOS_UINTP)dialString,                        /* Signal Value */
                                  strlen( dialString ),                         /* Duration - not used */
                                  -1,                                           /* Period - not used */
                                  -1 );                                         /* Repetition - not used */

                  break;
               }

               case EPSIG_RINGBACK:
               {
                  vrgEndptSignal( (ENDPT_STATE *)&vrgEndptArchive[ uEp ],
                                  -1,
                                  vrgSignal,
                                  value,
                                  -1,
                                  -1,
                                  -1 );
                  break;
               }
               default:
               break;
            }
         }
         else
         {
            /* Standard FXS case - end the signal to the endpoint */
            CMINTFLOG_INFO(( "vrgEndptSignal: Endpt [%X], Cnx [%X], Signal [%s | %d], Value [%s]",
               uEp,                                       /* Endpoint, if valid */
               pCmd->cmd.sig.uSes,                        /* VRG cnxId */
               (tempSig == NULL) ? "(unknown)" : tempSig, /* Signal (string) */
               vrgSignal,                                 /* Signal (#) */
               (value == FALSE) ? "OFF" :                 /* Signal value */
                  ( (vrgSignal == EPSIG_CALLID) ? (char*)value : "ON" ) ));
            if( uEp == DISPATCH_INVALID )
            {
               CMINTFLOG_INFO(( "No endpoint assigned to terminal %X", uTerminal ));
               break;
            }

            vrgEndptSignal( (ENDPT_STATE *)&vrgEndptArchive[ uEp ],       /* Pointer to the endpoint state object */
                            -1,                                           /* VRG cnxId */
                            vrgSignal,                                    /* Signal */
                            value,                                        /* For most signals: 1 on, 0 off. For CLID, a null-terminated string*/
                            -1,                                           /* Duration - not used */
                            -1,                                           /* Period - not used */
                            -1 );                                         /* Repetition - not used */
         }
      }
      break;

      default:
      {
         CMINTFLOG_ERROR(( "Unknown endpoint cmd [%d] received from Call Manager.", pCmd->eAction ));
      }
      break;
   }
}

/***************************************************************************
** FUNCTION:   cmProvCb
**
** PURPOSE:    Callback functionality for provisioning control
**             outside of the Call Manager.
**
** PARAMETERS: cfgItem  - the provisioning item of interest.
**             pCfgIx   - the index associated with the provisioning
**                        item. (Sometimes optional)
**             pData    - pointer to the placeholder for the provisioning
**                        information.
**             eCfgAct  - the provisioning action to take.
**
** RETURNS:    BOS_STATUS_OK on success, BOS_STATUS_ERR otherwise.
**
** NOTE:       The content for pData is dependent on the provisioning item
**             and action.  Usually a double pointer for GET operations and
**             a single pointer for DELETE operations.
***************************************************************************/
BOS_STATUS cmProvCb ( PROV_CFG_ITEM cfgItem,
                      PROV_CFG_IDX *pCfgIx,
                      void *pData,
                      CFG_ACCESS_ACT eCfgAct )
{
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst; /* Maps CM<->MDM lines */
   char tempObj[MAX_STR] = { 0 };
   BOS_UINT32 uId = 0;
   char *pcCharIdx = NULL;
   PROV_CFG_IDX *pNext = NULL;

   BOS_ASSERT( pData );

   char* tempAct = getStrFromId( eCfgAct, cmCfgItemActTextMap );
   char* tempItem = getStrFromId( cfgItem, cmCfgItemTextMap );
   if ( pCfgIx )
   {
      uId = pCfgIx->uIndex;
      pcCharIdx = (char *) pCfgIx->pcCharIdx;
      pNext = pCfgIx->pNext;
      CMINTFLOG_DEBUG(( "Action [%s], Item [%s], Index[%d, %s] ",
         (tempAct == NULL) ? "(null)" : tempAct ,
         (tempItem == NULL) ? "(null)" : tempItem ,
         uId,
         (pcCharIdx != NULL) ? (const char *)pcCharIdx : "(null)" ));
   }
   else
   {
      CMINTFLOG_DEBUG(( "Action [%s], Item [%s], Index[NULL] ",
         (tempAct == NULL) ? "(null)" : tempAct ,
         (tempItem == NULL) ? "(null)" : tempItem ));
   }

   switch( cfgItem )
   {
      /* SIP user configuration */
      case CFGITEM(SIP, PCSCFConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPPCSCF**)pData = cmCfgGetPcscf( (char*)pcCharIdx );
               if( *(CFGSIPPCSCF**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%s]",
                     (tempItem == NULL) ? "(null)" : tempItem,
                     (pcCharIdx != NULL) ? (const char *)pcCharIdx : "(null)" ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelPcscf( pData );
            }
            break;

            case CFG_ITEM_SET:
            {
               return cmCfgSetPcscf( (CFGSIPPCSCF*)pData, (char*)pcCharIdx );
            }
            break;

            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      /* Endpoint status */
      case CFGITEM(EPT,  StatusConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGEPTSTATUSCFG**)pData = cmCfgGetEptStatus( uId );
               if( *(CFGEPTSTATUSCFG**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%d]",
                     (tempItem == NULL) ? "(null)" : tempItem,
                     uId ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelEptStatus( pData );
            }
            break;

            case CFG_ITEM_SET:
            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      /* Endpoint codec list */
      case CFGITEM(EPT, CodecList):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGEPTCODECLIST**)pData = cmCfgGetCodecList( (char*)pcCharIdx );
               if( *(CFGEPTCODECLIST**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%d]",
                     (tempItem == NULL) ? "(null)" : tempItem, uId ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelCodecList( pData );
            }
            break;

            case CFG_ITEM_SET:
            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      /* User configuration */
      case CFGITEM(SIP, UserConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               if( pcCharIdx == NULL )
               {
                  /* This portion of code determines how many sip accounts ( lines/cctkUsers ) will be created */
                  int i = 0, j = 0, spMax = 0, clientMax = 0, clientInst = 0;
                  int count = 0;

                  CmsRet eRet = CMSRET_SUCCESS;

                  CFGSIPUSERCFG* userHead = NULL;
                  CFGSIPUSERCFG* nextUser = NULL;
                  CFGSIPUSERCFG* prevUser = NULL;

                  voiceCmsAcquireLock();
                  dalVoice_GetNumSrvProv( &spMax );
                  voiceCmsReleaseLock();

                  if( spMax <= 0 )
                  {
                     CMINTFLOG_ERROR(( "no available sip configuration" ));
                     return BOS_STATUS_ERR;
                  }

                  for( i = 0; i < spMax; i++ )
                  {
                     voiceCmsAcquireLock();
                     dalVoice_mapSpNumToVpInst( i, &vpInst );
                     voiceCmsReleaseLock();

                     CMINTFLOG_DEBUG(( "voice service instance number = %d", i));

                     /* there can be multiple sip networks exist in voice service
                     ** but we only need 1 sip network at the moment ( first
                     ** actived one )
                     */
                     parms.op[0] = vpInst;

                     voiceCmsAcquireLock();
                     dalVoice_GetNumSipClient( &parms, &clientMax );
                     voiceCmsReleaseLock();

                     if( clientMax <= 0 )
                     {
                        CMINTFLOG_ERROR(( "no available sip client configuration" ));
                        return BOS_STATUS_ERR;
                     }

                     CMINTFLOG_DEBUG(( "total sip client (%d)", clientMax));

                     /* only take configuration from sip client which associate with network */
                     for( j = 0, count = 0; j < clientMax; j++ )
                     {
                        parms.op[0] = vpInst;
                        parms.op[1] = j;

                        voiceCmsAcquireLock();
                        eRet = dalVoice_mapAcntNumToClientInst( &parms, &clientInst );
                        voiceCmsReleaseLock();

                        if ( ( eRet != CMSRET_SUCCESS ) || ( clientInst <= 0 ) )
                        {
                           CMINTFLOG_ERROR(( "mapAcntNumToClientInst error, vpInst=%d, j=%d, clientInst=%d",
                              vpInst, j, clientInst ));
                           continue;
                        }

                        CMINTFLOG_DEBUG(( "accnt number %d, clientInst %d", j, clientInst ));
                        parms.op[0] = vpInst;
                        parms.op[1] = clientInst;

                        voiceCmsAcquireLock();
                        eRet = dalVoice_GetSipClientNetworkAssoc( &parms );
                        voiceCmsReleaseLock();

                        /* network instance is returned in op[2] */
                        if( eRet == CMSRET_SUCCESS ) 
                        {
                           count++;

                           parms.op[0] = vpInst;
                           parms.op[1] = parms.op[2];

                           BOS_BOOL imsMode = BOS_FALSE;
                           memset( tempObj, 0, sizeof(tempObj) );
                           voiceCmsAcquireLock();
                           dalVoice_GetSipMode( &parms, (char*)tempObj, sizeof(tempObj) );
                           voiceCmsReleaseLock();
                           if( strlen( tempObj ) && !strcmp( tempObj, MDMVS_IMS ) )
                           {
                              imsMode = BOS_TRUE;
                           }

                           memset( tempObj, 0, sizeof(tempObj) );
                           voiceCmsAcquireLock();
                           if ( imsMode )
                           {
                              dalVoice_GetSipUserAgentDomain( &parms, (char*)tempObj, sizeof(tempObj) );
                           }
                           else
                           {
                              /* Get the registrar server address */
                              dalVoice_GetSipRegistrarServer( &parms, (char*)tempObj, sizeof(tempObj) );
                           }
                           voiceCmsReleaseLock();

                           parms.op[0] = vpInst;
                           parms.op[1] = clientInst;

                           char tempSipURI[MAX_STR] = { 0 };
                           voiceCmsAcquireLock();
                           dalVoice_GetVlSipURIUser( &parms, (char*)tempSipURI, sizeof(tempSipURI) );
                           voiceCmsReleaseLock();

                           /* If the user id is empty, update the user id.
                            * For PacketCable, this (IMPU) has already been autogenerated.
                            */
                           if ( strlen(tempSipURI) == 0 )
                           {
                              if ( !voiceUtilGenerateIpBasedPublicId( vpInst, count, tempSipURI, sizeof(tempSipURI) ) )
                              {
                                 voiceLogErr( "Error, generating IP-based Public ID failed" );
                              }

                              voiceLogDebug( "Set public ID to [%s] for SIP account %d", tempSipURI, count );

                              voiceCmsAcquireLock();
                              dalVoice_SetVlSipURI( &parms, tempSipURI ); /* Save the user id */
                              voiceCmsReleaseLock();
                           }

                           nextUser = cmCfgGetUser( tempSipURI );
                           if( nextUser != NULL )
                           {
                               /* Add Line to our Line table */
                              dispSetLineStatus( j, MDMVS_DISABLED );

                              if( userHead == NULL )
                              {
                                 userHead = nextUser;
                              }
                              if( prevUser == NULL )
                              {
                                 prevUser = nextUser;
                              }
                              else
                              {
                                 prevUser->pNext = nextUser;
                                 prevUser = nextUser;
                              }
                           }
                        }
                     }
                  }
                  *(CFGSIPUSERCFG**)pData = userHead;
               }
               else
               {
                  *(CFGSIPUSERCFG**)pData = cmCfgGetUser( (char*)pcCharIdx );
               }

               if( *(CFGSIPUSERCFG**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%d]",
                     (tempItem == NULL) ? "(null)" : tempItem, uId ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelUser( pData );
            }
            break;

            case CFG_ITEM_SET:
            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      /* Network device configuration */
      case CFGITEM(PRV,  DevConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGPROVDEVICECFG**)pData = cmCfgGetDevice();
               if( *(CFGPROVDEVICECFG**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%d]",
                     (tempItem == NULL) ? "(null)" : tempItem, uId ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelDevice( pData );
            }
            break;

            case CFG_ITEM_SET:
            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

#ifdef BRCM_SIP_TLS_SUPPORT
      case CFGITEM(PRV,  SecConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSECTLSCFG**)pData = cmCfgGetTls();
               if( *(CFGSECTLSCFG**)pData == NULL )
               {
                  char *pVarName = (pNext == NULL) ? NULL : (char *) pNext->pcCharIdx;
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%s] for varName [%s]",
                     (tempItem == NULL) ? "(null)" : tempItem,
                     ((char*)pcCharIdx == NULL) ? "(null)" : (char*)pcCharIdx ,
                     (pVarName == NULL) ? "(null)" : pVarName ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelTls( pData );
            }
            break;

            case CFG_ITEM_SET:
            {
            }
            break;

            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;
#endif /* BRCM_SIP_TLS_SUPPORT */

      /* Endpoint line configuration */
      case CFGITEM(EPT,  LineConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGEPTLINECFG**)pData = cmCfgGetLine( uId );

               if( *(CFGEPTLINECFG**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%d]",
                     (tempItem == NULL) ? "(null)" : tempItem, uId ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelLine( pData );
            }
            break;

            case CFG_ITEM_SET:
            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      /* General codec configuration */
      case CFGITEM(EPT,  CodecConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGEPTCODECCFG**)pData = cmCfgGetCodec( (char*)pcCharIdx );
               if( *(CFGEPTCODECCFG**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%d]",
                     (tempItem == NULL) ? "(null)" : tempItem, uId ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelCodec( pData );
            }
            break;

            case CFG_ITEM_SET:
            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      /* Basic call configuration */
      case CFGITEM(SIP,  BasicCallConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPBASICCALL**)pData = cmCfgGetBasicCall( (char*)pcCharIdx );
               if( *(CFGSIPBASICCALL**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%d]",
                     (tempItem == NULL) ? "(null)" : tempItem, uId ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelBasicCall( pData );
            }
            break;

            case CFG_ITEM_SET:
            {
               return cmCfgSetBasicCall( (CFGSIPBASICCALL*)pData, (char*)pcCharIdx );
            }
            break;

            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      /* Internal call configuration */
      case CFGITEM(SIP,  InternalCallConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPINTERNALCALL**)pData = cmCfgGetInternalCall(uId );
               if( *(CFGSIPINTERNALCALL**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%d]",
                     (tempItem == NULL) ? "(null)" : tempItem, uId ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelInternalCall( pData );
            }
            break;

            case CFG_ITEM_SET:
            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      /* Digit map */
      case CFGITEM(SIP,  DigitMapConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPDIGITMAP**)pData = cmCfgGetDigitMap( (char*)pcCharIdx );
               if( *(CFGSIPDIGITMAP**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%d]",
                     (tempItem == NULL) ? "(null)" : tempItem, uId ));
                  return BOS_STATUS_ERR;
              }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelDigitMap( pData );
            }
            break;

            case CFG_ITEM_SET:
            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      /* Configuration for when to trigger a no-answer timeout */
      case CFGITEM(SIP,  NoAnsConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPNOANS**)pData = cmCfgGetNoAnswer( (char*)pcCharIdx );
               if( *(CFGSIPNOANS**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%d]",
                     (tempItem == NULL) ? "(null)" : tempItem, uId ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelNoAnswer( pData );
            }
            break;

            case CFG_ITEM_SET:
            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      /* Call hold configuration */
      case CFGITEM(SIP,  CallHoldConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPCALLHOLD**)pData = cmCfgGetCallHold( (char*)pcCharIdx );
               if( *(CFGSIPCALLHOLD**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%d]",
                     (tempItem == NULL) ? "(null)" : tempItem, uId ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelCallHold( pData );
            }
            break;

            case CFG_ITEM_SET:
            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      /* Held media configuration */
      case CFGITEM(SIP,  HeldMediaConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPHELDMEDIA**)pData = cmCfgGetHeldMedia( (char*)pcCharIdx );
               if( *(CFGSIPHELDMEDIA**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%d]",
                     (tempItem == NULL) ? "(null)" : tempItem, uId ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelHeldMedia( pData );
            }
            break;

            case CFG_ITEM_SET:
            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      /* Call Forwarding */
      case CFGITEM(SIP,  CallFwdConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPCALLFWD**)pData = vcmf_getCallFwd( (char*)pcCharIdx );
               if( *(CFGSIPCALLFWD**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%s]",
                     (tempItem == NULL) ? "(null)" : tempItem,
                     ((char*)pcCharIdx == NULL) ? "(null)" : (char*)pcCharIdx ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               vcmr_delCallFwd( pData );
            }
            break;

            case CFG_ITEM_SET:
            {
               return vcmr_setCallFwd( (CFGSIPCALLFWD*)pData, (char*)pcCharIdx );
            }
            break;

            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      /* Call Forwarding */
      case CFGITEM(SIP,  CallFwdBusyConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPCALLFWDBUSY**)pData = vcmr_getCallFwdBusy( (char*)pcCharIdx );
               if( *(CFGSIPCALLFWDBUSY**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%s]",
                     (tempItem == NULL) ? "(null)" : tempItem,
                     ((char*)pcCharIdx == NULL) ? "(null)" : (char*)pcCharIdx ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               vcmr_delCallFwdBusyNoAns( pData );
            }
            break;

            case CFG_ITEM_SET:
            {
               /* Do nothing, as we can only set call forwarding number in CFGITEM(SIP,  CallFwdConcept) case */
            }
            break;

            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      /* Call Forwarding */
      case CFGITEM(SIP,  CallFwdNoAnsConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPCALLFWDNOANS**)pData = vcmr_getCallFwdNoAns( (char*)pcCharIdx );
               if( *(CFGSIPCALLFWDNOANS**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%s]",
                     (tempItem == NULL) ? "(null)" : tempItem,
                     ((char*)pcCharIdx == NULL) ? "(null)" : (char*)pcCharIdx ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               vcmr_delCallFwdBusyNoAns( pData );
            }
            break;

            case CFG_ITEM_SET:
            {
               /* Do nothing, as we can only set call forwarding number in CFGITEM(SIP,  CallFwdConcept) case */
            }
            break;

            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      /* Call Waiting */
      case CFGITEM(SIP,  CallWaitConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPCALLWAIT**)pData = cmCfgGetCallWait( (char*)pcCharIdx );
               if( *(CFGSIPCALLWAIT**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%s]",
                     (tempItem == NULL) ? "(null)" : tempItem,
                     ((char*)pcCharIdx == NULL) ? "(null)" : (char*)pcCharIdx ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelCallWait( pData );
            }
            break;

            case CFG_ITEM_SET:
            {
               return cmCfgSetCallWait( (CFGSIPCALLWAIT*)pData, (char*)pcCharIdx );
            }
            break;

            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      /* Call Conferencing */
      case CFGITEM(SIP,  ThreeWayCallConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPTHREEWAYCALL**)pData = cmCfgGetCallConferencing( (char*)pcCharIdx );
               if( *(CFGSIPTHREEWAYCALL**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%s]",
                     (tempItem == NULL) ? "(null)" : tempItem,
                     ((char*)pcCharIdx == NULL) ? "(null)" : (char*)pcCharIdx ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelCallConferencing( pData );
            }
            break;

            case CFG_ITEM_SET:
            {
               return cmCfgSetCallConferencing( (CFGSIPTHREEWAYCALL*)pData, (char*)pcCharIdx );
            }
            break;
            
            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      /* Call Transfer */
      case CFGITEM(SIP,  CallXfrConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPCALLXFER**)pData = cmCfgGetCallTransfer( (char*)pcCharIdx );
               if( *(CFGSIPCALLXFER**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%s]",
                     (tempItem == NULL) ? "(null)" : tempItem,
                     ((char*)pcCharIdx == NULL) ? "(null)" : (char*)pcCharIdx ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelCallTransfer( pData );
            }
            break;

            case CFG_ITEM_SET:
            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      /* Call Barring */
      case CFGITEM(SIP,  CallBarrConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPCALLBARR**)pData = cmCfgGetCallBarring( (char*)pcCharIdx );
               if( *(CFGSIPCALLBARR**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%s]",
                     (tempItem == NULL) ? "(null)" : tempItem,
                     ((char*)pcCharIdx == NULL) ? "(null)" : (char*)pcCharIdx ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelCallBarring( pData );
            }
            break;

            case CFG_ITEM_SET:
            {
               return cmCfgSetCallBarring( (CFGSIPCALLBARR*)pData, (char*)pcCharIdx );
            }
            break;

            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      /* Call Return */
      case CFGITEM(SIP,  AutoCallbackConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPAUTOCALL**)pData = cmCfgGetCallReturn( (char*)pcCharIdx );
               if( *(CFGSIPAUTOCALL**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%s]",
                     (tempItem == NULL) ? "(null)" : tempItem,
                     ((char*)pcCharIdx == NULL) ? "(null)" : (char*)pcCharIdx ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelCallReturn( pData );
            }
            break;

            case CFG_ITEM_SET:
            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      /* Call Redial */
      case CFGITEM(SIP,  AutoRecallConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPAUTOCALL**)pData = cmCfgGetCallRedial( (char*)pcCharIdx );
               if( *(CFGSIPAUTOCALL**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%s]",
                     (tempItem == NULL) ? "(null)" : tempItem,
                     ((char*)pcCharIdx == NULL) ? "(null)" : (char*)pcCharIdx ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelCallRedial( pData );
            }
            break;

            case CFG_ITEM_SET:
            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      /* Outgoing Call ID status */
      case CFGITEM(SIP,  CIDConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPCID**)pData = cmCfgGetCallIdStatus( (char*)pcCharIdx );
               if( *(CFGSIPCID**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%s]",
                     (tempItem == NULL) ? "(null)" : tempItem,
                     ((char*)pcCharIdx == NULL) ? "(null)" : (char*)pcCharIdx ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelCallIdStatus( pData );
            }
            break;

            case CFG_ITEM_SET:
            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      /* Call Id configuration */
      case CFGITEM(SIP,  CIDDisplayConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPCIDDISPLAY**)pData = cmCfgGetCallIdConf( (char*)pcCharIdx );
               if( *(CFGSIPCIDDISPLAY**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%s]",
                     (tempItem == NULL) ? "(null)" : tempItem,
                     ((char*)pcCharIdx == NULL) ? "(null)" : (char*)pcCharIdx ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelCallIdConf( pData );
            }
            break;

            case CFG_ITEM_SET:
            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      /* One-time Call Id Blocking */
      case CFGITEM(SIP,  CIDBlkConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPCIDBLOCK**)pData = cmCfgGetCallIdBlockOnce( (char*)pcCharIdx );
               if( *(CFGSIPCIDBLOCK**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%s]",
                     (tempItem == NULL) ? "(null)" : tempItem,
                     ((char*)pcCharIdx == NULL) ? "(null)" : (char*)pcCharIdx ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelCallIdBlockOnce( pData );
            }
            break;

            case CFG_ITEM_SET:
            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      /* One-time Call Id Unblocking */
      case CFGITEM(SIP,  CIDDelConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPCIDDEL**)pData = cmCfgGetCallIdUnblockOnce( (char*)pcCharIdx );
               if( *(CFGSIPCIDDEL**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%s]",
                     (tempItem == NULL) ? "(null)" : tempItem,
                     ((char*)pcCharIdx == NULL) ? "(null)" : (char*)pcCharIdx ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelCallIdUnblockOnce( pData );
            }
            break;

            case CFG_ITEM_SET:
            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      /* Anonymous call rejection */
      case CFGITEM(SIP,  ACRConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPACR**)pData = cmCfgGetAnonCallRejection( (char*)pcCharIdx );
               if( *(CFGSIPACR**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%s]",
                     (tempItem == NULL) ? "(null)" : tempItem,
                     ((char*)pcCharIdx == NULL) ? "(null)" : (char*)pcCharIdx ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelAnonCallRejection( pData );
            }
            break;

            case CFG_ITEM_SET:
            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      /* Do Not Disturb */
      case CFGITEM(SIP,  DNDConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPDND**)pData = cmCfgGetDoNotDisturb( (char*)pcCharIdx );
               if( *(CFGSIPDND**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%s]",
                     (tempItem == NULL) ? "(null)" : tempItem,
                     ((char*)pcCharIdx == NULL) ? "(null)" : (char*)pcCharIdx ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelDoNotDisturb( pData );
            }
            break;

            case CFG_ITEM_SET:
            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      /* Warm line - an extension of hot-line */
      case CFGITEM(SIP,  HotLineConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPHOTLINE**)pData = cmCfgGetWarmLine( (char*)pcCharIdx );
               if( *(CFGSIPHOTLINE**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%s]",
                     (tempItem == NULL) ? "(null)" : tempItem,
                     ((char*)pcCharIdx == NULL) ? "(null)" : (char*)pcCharIdx ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelWarmLine( pData );
            }
            break;

            case CFG_ITEM_SET:
            {
               return cmCfgSetWarmLine( (CFGSIPHOTLINE*)pData, (char*)pcCharIdx );
            }
            break;

            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      case CFGITEM(SIP,  MWIConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPMWI **)pData = cmCfgGetMwi( (char*)pcCharIdx );
               if( *(CFGSIPMWI**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%s]",
                     (tempItem == NULL) ? "(null)" : tempItem,
                     ((char*)pcCharIdx == NULL) ? "(null)" : (char*)pcCharIdx ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelMwi( pData );
            }
            break;

            case CFG_ITEM_SET:
            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      case CFGITEM(SIP,  UnsolicitedMWIConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPUNSOLICITEDNOTIFY**)pData = cmCfgGetUnsolicitedMwi( (char*)pcCharIdx );
               if( *(CFGSIPUNSOLICITEDNOTIFY**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%s]",
                     (tempItem == NULL) ? "(null)" : tempItem,
                     ((char*)pcCharIdx == NULL) ? "(null)" : (char*)pcCharIdx ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelUnsolicitedMwi( pData );
            }
            break;

            case CFG_ITEM_SET:
            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      case CFGITEM(SIP,  UnsolicitedUAProfileConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPUNSOLICITEDNOTIFY**)pData = cmCfgGetUnsolicitedUAProfile( (char*)pcCharIdx );
               if( *(CFGSIPUNSOLICITEDNOTIFY**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%s]",
                     (tempItem == NULL) ? "(null)" : tempItem,
                     ((char*)pcCharIdx == NULL) ? "(null)" : (char*)pcCharIdx ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelUnsolicitedUAProfile( pData );
            }
            break;

            case CFG_ITEM_SET:
            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      case CFGITEM(SIP,  DigitMapExtVarConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               char *pVarName = (pNext == NULL) ? NULL : (char *) pNext->pcCharIdx;
               *(CFGSIPDIGITMAPEXTVAR**)pData = cmCfgGetExtVar( pcCharIdx, pVarName );
               if( *(CFGSIPDIGITMAPEXTVAR**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%s] for varName [%s]",
                     (tempItem == NULL) ? "(null)" : tempItem,
                     ((char*)pcCharIdx == NULL) ? "(null)" : (char*)pcCharIdx ,
                     (pVarName == NULL) ? "(null)" : pVarName ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelExtVar( pData );
            }
            break;

            case CFG_ITEM_SET:
            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      case CFGITEM(SIP,  ContactHdrConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               // pData is a double pointer of type (CFGSIPCONTACT **)
               *(CFGSIPCONTACT **)pData = cmCfgGetSipContactHdr( (char*)pcCharIdx );
               if( *(CFGSIPCONTACT **)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%s]",
                     (tempItem == NULL) ? "(null)" : tempItem,
                     ((char*)pcCharIdx == NULL) ? "(null)" : (char*)pcCharIdx ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               // pData is a single pointer of type (CFGSIPCONTACT *)
               cmCfgDelSipContactHdr( (CFGSIPCONTACT *)pData );
            }
            break;

            case CFG_ITEM_SET:
            case CFG_ITEM_GET_CB:
            case CFG_ITEM_INIT:
            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      case CFGITEM(SIP,  EServicesConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPEMERGE**)pData = cmCfgGetSipEmergency( (char*)pcCharIdx );
               if( *(CFGSIPEMERGE**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%s]",
                     (tempItem == NULL) ? "(null)" : tempItem,
                     ((char*)pcCharIdx == NULL) ? "(null)" : (char*)pcCharIdx ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelSipEmergency( pData );
            }
            break;

            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      case CFGITEM(SIP,  StatusChangeConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPACTSTAT**)pData = cmCfgGetActStat( (char*)pcCharIdx );
               if( *(CFGSIPACTSTAT**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%s]",
                     (tempItem == NULL) ? "(null)" : tempItem,
                     ((char*)pcCharIdx == NULL) ? "(null)" : (char*)pcCharIdx ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelActStat( pData );
            }
            break;

            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      case CFGITEM(SIP,  BLVConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPBLV**)pData = cmCfgGetBusyLineVerify( (char*)pcCharIdx );
               if( *(CFGSIPBLV**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%s]",
                     (tempItem == NULL) ? "(null)" : tempItem,
                     ((char*)pcCharIdx == NULL) ? "(null)" : (char*)pcCharIdx ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelBusyLineVerify( pData );
            }
            break;

            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      case CFGITEM(SIP,  SCFConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPSCF**)pData = cmCfgGetSelectiveCallFwd( (char*)pcCharIdx );
               if( *(CFGSIPSCF**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%s]",
                     (tempItem == NULL) ? "(null)" : tempItem,
                     ((char*)pcCharIdx == NULL) ? "(null)" : (char*)pcCharIdx ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelSelectiveCallFwd( pData );
            }
            break;

            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      case CFGITEM(SIP,  LocalSpeedDialingConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPLOCALSPEEDDIALING**)pData = cmCfgGetLocalSpeedDialing( (char*)pcCharIdx );
               if( *(CFGSIPLOCALSPEEDDIALING**)pData == NULL )
               {
                  CMINTFLOG_ERROR(( "Unable to get item [%s] at index [%s]",
                     (tempItem == NULL) ? "(null)" : tempItem,
                     ((char*)pcCharIdx == NULL) ? "(null)" : (char*)pcCharIdx ));
                  return BOS_STATUS_ERR;
               }
            }
            break;

            case CFG_ITEM_DEL:
            {
               cmCfgDelLocalSpeedDialing( pData );
            }
            break;

            default:
            {
               CMINTFLOG_DEBUG(( "Ignoring provisioning action [%s],[%s]",
                  (tempAct == NULL) ? "(null)" : tempAct,
                  (tempItem == NULL) ? "(null)" : tempItem ));
            }
            break;
         }
      }
      break;

      /* The following is a list of unused concepts:
      case CFGITEM(SIP,  AnnouncementConcept)
      case CFGITEM(SIP,  SubscrProgPinConcept)
      case CFGITEM(SIP,  SolBlkConcept)
      case CFGITEM(SIP,  DisAlertConcept)
      case CFGITEM(SIP,  SpDialConcept)
      case CFGITEM(SIP,  COTConcept)
      case CFGITEM(SIP,  FeatureCfg)
      case CFGITEM(SIP,  FeatureAct)
      case CFGITEM(SIP,  OperatorDomainConcept)
      case CFGITEM(SIP,  DNSConcept)
      case CFGITEM(SIP,  BSFConcept)
      case CFGITEM(SIP,  PCSCFCritEvtCB)
      case CFGITEM(SIP,  RemoteUserSysConcept)
      case CFGITEM(SIP,  RemoteUserEntryConcept)
      case CFGITEM(SIP,  LineSettingsConcept)
      case CFGITEM(SIP,  RoutingConcept)
      case CFGITEM(SIP,  AlarmConcept)
      case CFGITEM(SIP,  PCSCFDiscoveryEvt)
      case CFGITEM(SIP,  DectStatusConcept
      case CFGITEM(EPT,  CodecVidConcept)
      case CFGITEM(EPT,  AnnounceConcept)
      case CFGITEM(EPT,  CritEvtCB)
      case CFGITEM(EPT,  CodecVidList)
      case CFGITEM(PRV,  ServerConcept)
      case CFGITEM(PRV,  RealmConcept)
      case CFGITEM(PRV,  Status)
      case CFGITEM(PRV,  CfgFile)
      case CFGITEM(PRV,  SysInfo)
      case CFGITEM(PRV,  RingCadenceConcept)
      case CFGITEM(PRV,  DevInternationalConcept)
      case CFGITEM(PRV,  PulseSignalConcept)
      case CFGITEM(PRV,  ToneConcept)
      case CFGITEM(PRV,  DectFPConcept)
      case CFGITEM(PRV,  DectPPConcept)
      case CFGITEM(CFG,  Unknown)
      */

      default:
      {
         CMINTFLOG_ERROR(( "** Item [%s] doesn't exist in provisioning!",
            (tempItem == NULL) ? "(null)" : tempItem ));
         return BOS_STATUS_ERR;
      }
      break;
   }

   return BOS_STATUS_OK;
}

/***********************************************************************************
**  FUNCTION:   cmStatusCb
**
**  PURPOSE:    Callback from Call Manager to deliver status information to the
**              outer application.
**
**  PARAMETERS: uRid - resource identifier, may be used in some specific status
**                     information when necessary.
**              eStatus - the status reported.
**
**  RETURNS:    Nothing.
**
***********************************************************************************/
void cmStatusCb ( BOS_UINT32 uRid, CMGRSTATUS eStatus )
{
   CMINTFLOG_INFO(( "uRid [0x%X], Status [%d] ", uRid, eStatus ));
   switch ( eStatus )
   {
      case eCMGRSTATUS_STARTUP_SUCCESS:
      {

#if CMGRCFG_FIREWALL_CONTROL
         /* Clear all previously created filters */
         voiceSysAccessSetFirewallRule(DELETE_ALL, 0, "", 0, "", 0);
         /* Initialize firewall settings */
         cmFirewallInit();
#endif

         /* Create SIP logging task */
         voiceCmSigLogCreateTask();

         /* Compare the current locale to the locale that was seen the last time voice started.
          * If the locales are different, the endpoint provisioning table needs to be reset to
          * the new locale's defaults. */
         provDefaultsOnLocaleChange();

         /* Update voice app */
         voiceMsgSendIntMsg(CMSMSGVOICEINTERNAL_CMGR_START_SUCCESS);

         CMINTFLOG_INFO(( "CM Initialization Complete" ));
      }
      break;

      case eCMGRSTATUS_SHUTDOWN_FAILURE:
      case eCMGRSTATUS_SHUTDOWN_COMPLETE:
      {
         if( eStatus == eCMGRSTATUS_SHUTDOWN_FAILURE )
         {
            CMINTFLOG_ERROR(( "CM Shutdown Failed" ));
         }

         /* Update voice app */
         voiceMsgSendIntMsg(CMSMSGVOICEINTERNAL_CMGR_STOP_COMPLETE);
      }
      break;

      case eCMGRSTATUS_STARTUP_FAILED:
      {
         /* Update voice app */
         voiceMsgSendIntMsg(CMSMSGVOICEINTERNAL_CMGR_START_FAIL);

         CMINTFLOG_ERROR(( "CM Startup Failed" ));
      }
      break;

      case eCMGRSTATUS_CRITICAL_ERROR:
      case eCMGRSTATUS_COMMAND_SUCCESS:
      case eCMGRSTATUS_COMMAND_FAILED:
      case eCMGRSTATUS_DEINIT_COMPLETE:
      case eCMGRSTATUS_DEINIT_FAILURE:
      default:
      {
         CMINTFLOG_INFO(( "Ignoring cmStatus update %d", eStatus ));
      }
      break;
   }
}

#ifdef BRCM_VOICE_SQM
/****************************************************************************
** FUNCTION:   sendStatsCfg
**
** PURPOSE:    Send stats to voice_sqm application.
**
** PARAMETERS: uEp     - Endpoint index
**             uCnxId  - Connection ID
**             epStats - Pointer to stats info
**
** RETURNS:    None
**
** NOTE:
*****************************************************************************/
static void sendStatsCfg(BOS_UINT32 uEp, BOS_UINT32 uCnxId, EPZCNXSTATS *epStats, EPZCNXPARAM *cnxParm)
{
   // Send message to voice_sqm
   CmsRet ret = CMSRET_SUCCESS;
   BOS_UINT8 msgBuf[sizeof(CmsMsgHeader) + sizeof(EPZCNXSTATS) + sizeof( EPZCNXPARAM) ] = { 0 };
   CmsMsgHeader *pMsg = (CmsMsgHeader *)&msgBuf[0];
   BOS_UINT8 *pData = (BOS_UINT8 *)&pMsg->wordData;

   pMsg->type = CMS_MSG_VOICE_SQM_STATS;
   pMsg->src = EID_VOICE;
   pMsg->dst = EID_VOICE_SQM;
   pMsg->dataLength = sizeof(EPZCNXSTATS) + sizeof(EPZCNXPARAM);
   pMsg->flags_event = 1;
   pData[0] = 0x0;                   // Command - Reserved for future use
   pData[1] = (BOS_UINT8)uEp;        // Endpoint index
   pData[2] = (BOS_UINT8)uCnxId;     // Connection ID
   memcpy(&msgBuf[sizeof(CmsMsgHeader)], epStats, sizeof(EPZCNXSTATS));
   memcpy(&msgBuf[sizeof(CmsMsgHeader) + sizeof(EPZCNXSTATS)], cnxParm, sizeof(EPZCNXPARAM));

   if ((ret = cmsMsg_send(msgHandle, pMsg)) != CMSRET_SUCCESS)
   {
      voiceLogErr("could not send CMS_MSG_VOICE_SQM_STATS msg, ret=%d", ret);
   }
}
#endif // BRCM_VOICE_SQM

/***********************************************************************************
** FUNCTION:   printOneWayTelemetryMarker
**
** PURPOSE:    Prints a telemetry marker for one way calls.
**
** PARAMETERS: uHdl        - The handle for the connection (RTP and VRGEndpt)
**             uLine       - The line for which to save the stats
**             epRtpStats  - RTP statistics queried from the endpoint
**
** RETURNS:    None.
**
** NOTE:       Only applicable in Comcast mode.  These conditions came from the cable
**             code.  This only gets called once at the end of the call.
**
**             The following conditions are checked to determine if the call is one way:
**             - Check for packet loss ratio greater than 50% (either direction)
**             - Check for no packets sent or received (either direction) in silence mode
**             - Check for complete packet loss (either direction)
***********************************************************************************/
static void printOneWayTelemetryMarker( BOS_UINT32 uHdl, BOS_UINT32 uLine, EPZCNXSTATS* epRtpStats )
{
   if ( voiceUtilIsComcastMode() )
   {
      BOS_BOOL oneWay = BOS_FALSE;
      rtcpstats_t rtcpStats = { 0 };

      rtpGetRtcpStats( uHdl, &rtcpStats );

      /* Check conditions for a one way connection */
      if (( epRtpStats->txpkts < 250 ) && ( rtcpStats.dwPrevCumRemotePacketSent < 250 ))
      {
         /* Too few packets sent to make a determination. Ignore call in error check. */
         oneWay = BOS_FALSE;
      }

      /* Check for packet loss ratio greater than 50% (either direction) */
      else if (( rtcpStats.dwPrevCumRemotePacketLost > 0 ) &&
               ( rtcpStats.dwPrevCumRemotePacketLost > ( epRtpStats->txpkts / 2 ) ))
      {
         oneWay = BOS_TRUE;
      }   
      else if (( epRtpStats->lost > 0 ) &&
               ( (unsigned int)epRtpStats->lost > ( epRtpStats->rxpkts / 2 ) ))
      {
         oneWay = BOS_TRUE;
      }

      /* Check for no packets received or sent (either direction) in silence mode */
      else if ( epCnxParams[uHdl].silence )
      {
         /* Silence packets in use. Packet ratios aren't meaninful.
         ** Check for complete packet loss only. */
         if(( epRtpStats->rxpkts == 0 ) || ( epRtpStats->txpkts == 0 ))
         {
            oneWay = BOS_TRUE;
         }
      }

      /* Check for complete packet loss (either direction) */
      else if (( epRtpStats->rxpkts && !epRtpStats->txpkts ) ||
               ( epRtpStats->txpkts && !epRtpStats->rxpkts ))
      {
         oneWay = BOS_TRUE;
      }

      CMINTFLOG_DEBUG(( "uHdl[%d], uLine[%d], one way[%d], Silence[%d],"
                        "Local: tx[%d] rx[%d] loss[%d],"
                        "Remote: tx[%d] loss[%d]",
                        uHdl, uLine, oneWay, epCnxParams[uHdl].silence,
                        epRtpStats->txpkts, epRtpStats->rxpkts, epRtpStats->lost,
                        rtcpStats.dwPrevCumRemotePacketSent, rtcpStats.dwPrevCumRemotePacketLost ));

      if ( oneWay )
      {
         CMINTFLOG_ERROR(( "One way call found on line %d cnx %d.", uLine, uHdl ));
      }
   }
}

/****************************************************************************
** FUNCTION:   cmSesCtlCb
**
** PURPOSE:    Callback functionality for session control outside of
**             the Call Manager.
**
** PARAMETERS: eCmd  - the session command to apply.
**             uPhy  - the physical interface associated with the session.
**             uHdl  - the handle for which this command applies.
**             pData - additional data (may be NULL) necessary to complete
**                     the action.
**
** RETURNS:    The reference index for the session of interest as allocated
**             by the outside world.
**
** NOTE:
*****************************************************************************/
BOS_UINT32 cmSesCtlCb( CMGRSESCMD eCmd,
                       BOS_UINT32 uPhy,
                       BOS_UINT32 uHdl,
                       BOS_UINT32 uCid,
                       BOS_UINT32 uLine,
                       void *pData )
{
   BOS_UINT32 uRet = CMGR_INVALID_HANDLE;  /* Return value */
   EPZCNXPARAM cnxParms;
   CMGRMEDINFO* pCmMediaInfo = (CMGRMEDINFO*)pData;
   BOS_UINT32 uDestTerminal = (BOS_UINT32) ( (BOS_UINTP) pData );
   BOS_UINT32 uFxoEp = DISPATCH_INVALID;
   EPSTATUS ret;
   BOS_UINT32 uTerminal = uPhy;
   BOS_UINT32 uEp = dispMapTermNumToEndptId( uTerminal );
   BOS_UINT32 uOtherEp = DISPATCH_INVALID;
   char* tempCmd = NULL;
   BOS_BOOL internalCall = BOS_FALSE;
   if( ( eCmd == eCMGRSESCMD_CREATE_INT ) ||
       ( eCmd == eCMGRSESCMD_UNMUTE_INT ) ||
       ( eCmd == eCMGRSESCMD_MUTE_INT ) ||
       ( eCmd == eCMGRSESCMD_TERMINATE_INT ) )
   {
      internalCall = BOS_TRUE;
   }

   tempCmd = getStrFromId( eCmd, cmSesCmdTextMap );

   if( uTerminal == DISPATCH_INVALID || uEp == DISPATCH_INVALID )
   {
      CMINTFLOG_ERROR(( "No valid endpoint dispatched for session_cmd [%s | %d]",
         (tempCmd == NULL) ? "(INVALID)" : tempCmd,
         eCmd ));
      return CMGR_INVALID_HANDLE;
   }
   /* If either the src or dest terminal is an FXO terminal,
   ** set the FXO endpoint number.
   */
   if( mapTermNumToTermType( uTerminal ) == TERMTYPE_FXO )
   {
      uFxoEp = dispMapTermNumToEndptId( uTerminal );
   }
   else if( mapTermNumToTermType( uDestTerminal ) == TERMTYPE_FXO )
   {
      uFxoEp = dispMapTermNumToEndptId( uDestTerminal );
   }

   CMINTFLOG_INFO(( "Ep [%X], Terminal [%X], CID [%X], SesHdl [%X], Line [%X], Session_cmd [%s | %d], pData [0x%X]",
      uEp,
      uTerminal,
      uCid,
      uHdl,
      uLine,
      (tempCmd == NULL) ? "(INVALID)" : tempCmd,
      eCmd,
      pData ));

   switch( eCmd )
   {
      case eCMGRSESCMD_CREATE:
      case eCMGRSESCMD_CREATE_INT:
      {
         /* Session creation processing in dispatch */
         dispProcessSesCreate( uTerminal, uCid, uLine );

         if( !internalCall )
         {
#if ENABLE_SESSION_CONTROL
            /* Map media info from CM type to VRG type */
            mapMediaInfo( uEp, pCmMediaInfo, &cnxParms, CM_TO_VRG );

            /* Create the RTP connection using the uHdl as a handle */
            uHdl = rtpCreateConnection( pCmMediaInfo );
            if ( uHdl == CMGR_INVALID_HANDLE )
            {
               /* There was an error creating RTP / RTCP sockets.
                * RTP module has already handled error internally.
                * Clean up dispatch session.
                */
               dispProcessSesDelete( uTerminal, uCid );
               return uHdl;
            } 
#ifdef BRCM_VOICE_SRTP_SUPPORT
            if( pCmMediaInfo->media.ingress.audio.crypto.bIsSpecified &&
                pCmMediaInfo->media.egress.audio.crypto.bIsSpecified )
            {
               if ( cmSrtpCreateStream( uHdl,                                         /* Session id                     */
                                        &(cnxParms.secHdrSize),                       /* Call Manager media info        */
                                        &(pCmMediaInfo->media.egress.audio.crypto),   /* Local crypto configuration     */
                                        &(pCmMediaInfo->media.ingress.audio.crypto) ) /* Remote crypto configuration    */
                     != BOS_STATUS_OK )
               {
                  rtpClose( (int*)&uHdl );
                  dispProcessSesDelete( uTerminal, uCid );
                  uRet = CMGR_INVALID_HANDLE;
                  return uRet;
               }
               else
               {
                  cmSrtpModifyStream( uHdl,                                           /* Session id                     */
                                      &(cnxParms.secHdrSize),                         /* Call Manager media info        */
                                      &(pCmMediaInfo->media.egress.audio.crypto),     /* Local crypto configuration     */
                                      &(pCmMediaInfo->media.ingress.audio.crypto) );  /* Remote crypto configuration    */
               }
            }
#endif /* BRCM_VOICE_SRTP_SUPPORT */
            ret = vrgEndptCreateConnection( (ENDPT_STATE*)&vrgEndptArchive[ uEp ],    /* pointer to the endpoint state */
                                            uHdl,        /* cnx id, call manager calls it a handle */
                                            &cnxParms ); /* connection parameters */
            if( ret != EPSTATUS_SUCCESS )
            {
               CMINTFLOG_ERROR(( "vrgEndptCreateConnection() returned %d", ret ));
#ifdef BRCM_VOICE_SRTP_SUPPORT
               cmSrtpDeleteStream( uHdl );
#endif /* BRCM_VOICE_SRTP_SUPPORT */
               rtpClose( (int*)&uHdl );
               dispProcessSesDelete( uTerminal, uCid );
               uRet = CMGR_INVALID_HANDLE;
               return uRet;
            }
            else
            {
               /* Set proper call state based on cnxParams */
               if( cnxParms.mode == EPCNXMODE_RCVO || cnxParms.mode == EPCNXMODE_INACT )
               {
                  dispSetCallState( uTerminal, uCid, CALL_MUTE );
               }
               else
               {
                  dispSetCallState( uTerminal, uCid, CALL_ACTIVE );
               }

               /* saved cnxparm for later */
               memcpy( (void *)&epCnxParams[ uHdl ], (void *)&cnxParms, sizeof( EPZCNXPARAM ));
            }
#endif /* ENABLE_SESSION_CONTROL */
         } /* !internalCall */
         else
         {
            /*  Use an cid as session handle for internal calls */
            uHdl = uCid;

            /* Run dispatch creation on the other terminal just in case */
            dispProcessSesCreate( uDestTerminal, uCid, uLine );

#if ENABLE_SESSION_CONTROL
            uOtherEp = dispMapTermNumToEndptId( uDestTerminal );
            if( uOtherEp == DISPATCH_INVALID )
            {
               CMINTFLOG_ERROR(( "No destination endpoint specified for internal call" ));
               return uRet;
            }
            ret = vrgEndptLinkInternal( (ENDPT_STATE*)&vrgEndptArchive[ uEp ],      /* Pointer to the endpoint state */
                                        (ENDPT_STATE*)&vrgEndptArchive[ uOtherEp ], /* Pointer to the second endpoint state */
                                        TRUE );                                     /* Link the two endpoints internally */
            if( ret != EPSTATUS_SUCCESS )
            {
               CMINTFLOG_ERROR(( "vrgEndptLinkInternal() returned %d", ret ));
            }
#endif /* ENABLE_SESSION_CONTROL */
         }

         if( uFxoEp != DISPATCH_INVALID )
         {
            CMINTFLOG_INFO(( "Sending PSTN offhook." ));
            vrgEndptSignal( (ENDPT_STATE *)&vrgEndptArchive[ uFxoEp ],    /* Pointer to the endpoint state object */
                            -1,                                           /* VRG cnxId */
                            EPSIG_OFFHOOK,                                /* Signal */
                            TRUE,                                         /* Signal Value */
                            -1,                                           /* Duration - not used */
                            -1,                                           /* Period - not used */
                            -1 );                                         /* Repetition - not used */
         }

         uRet = uHdl;
      }
      break;

      case eCMGRSESCMD_UPDATE:
      case eCMGRSESCMD_UNMUTE_INT:
      {
#if ENABLE_SESSION_CONTROL
         if( !internalCall )
         {
            /* Map media info from CM type to VRG type */
            mapMediaInfo( uEp, pCmMediaInfo, &cnxParms, CM_TO_VRG );

            /* Handle any RTP updates */
            rtpUpdateConnection( uHdl, pCmMediaInfo );

#ifdef BRCM_VOICE_SRTP_SUPPORT
            if( pCmMediaInfo->media.ingress.audio.crypto.bIsSpecified &&
                pCmMediaInfo->media.egress.audio.crypto.bIsSpecified )
            {
               if ( cmSrtpModifyStream( uHdl,                                         /* Session id                     */
                                        &(cnxParms.secHdrSize),                       /* Call Manager media info        */
                                        &(pCmMediaInfo->media.egress.audio.crypto),   /* Local crypto configuration     */
                                        &(pCmMediaInfo->media.ingress.audio.crypto) ) /* Remote crypto configuration    */
                     != BOS_STATUS_OK )
               {
                  uRet = CMGR_INVALID_HANDLE;
                  //return uRet;
               }
            }
#endif /* BRCM_VOICE_SRTP_SUPPORT */
            ret = vrgEndptModifyConnection( (ENDPT_STATE*)&vrgEndptArchive[ uEp ],   /* pointer to the endpoint state */
                                            uHdl,        /* cnx id */
                                            &cnxParms ); /* connection parameters */
            if( ret != EPSTATUS_SUCCESS )
            {
               CMINTFLOG_ERROR(( "vrgEndptModifyConnection() returned %d", ret ));
            }
            else
            {
               /* Set proper call state based on cnxParams */
               if( cnxParms.mode == EPCNXMODE_RCVO || cnxParms.mode == EPCNXMODE_INACT )
               {
                  dispSetCallState( uTerminal, uCid, CALL_MUTE );
               }
               else
               {
                  dispSetCallState( uTerminal, uCid, CALL_ACTIVE );
               }

               /* saved cnxparm for later */
               memcpy( (void *)&epCnxParams[ uHdl ],  (void *)&cnxParms, sizeof( EPZCNXPARAM ));
            }
         } /* !internalCall */
         else
         {
            dispSetCallState( uDestTerminal, uCid, CALL_ACTIVE );

            uOtherEp = dispMapTermNumToEndptId( uDestTerminal );
            if( uOtherEp == DISPATCH_INVALID )
            {
               CMINTFLOG_ERROR(( "No destination endpoint specified for internal call" ));
               return uRet;
            }
            ret = vrgEndptLinkInternal( (ENDPT_STATE*)&vrgEndptArchive[ uEp ],
                                        (ENDPT_STATE*)&vrgEndptArchive[ uOtherEp ],
                                        TRUE );
            if( ret != EPSTATUS_SUCCESS )
            {
               CMINTFLOG_ERROR(( "vrgEndptLinkInternal() return %d", ret ));
            }
         }
#endif /* ENABLE_SESSION_CONTROL */
         uRet = uHdl;
      }
      break;

      case eCMGRSESCMD_MUTE:
      case eCMGRSESCMD_MUTE_INT:
      {
         dispSetCallState( uTerminal, uCid, CALL_MUTE );

#if ENABLE_SESSION_CONTROL
         CMINTFLOG_INFO(( "Muting connection: ses handle [%X] pData [0x%X]", uHdl, pData ));

         if( !internalCall )
         {
            ret = vrgEndptMuteConnection( (ENDPT_STATE*)&vrgEndptArchive[ uEp ],   /* pointer to the endpoint state */
                                          uHdl,        /* cnx id */
                                          TRUE );      /* whether or not to mute - currently, CM doesnt
                                                          support muting and unmuting, only muting once. */
            if( ret != EPSTATUS_SUCCESS )
            {
               CMINTFLOG_ERROR(( "vrgEndptMuteConnection() returned %d", ret ));
            }
         } /* !internalCall */
         else
         {
            uOtherEp = dispMapTermNumToEndptId( uDestTerminal );
            if( uOtherEp == DISPATCH_INVALID )
            {
               CMINTFLOG_ERROR(( "No destination endpoint specified for internal call" ));
               return uRet;
            }
            ret = vrgEndptLinkInternal( (ENDPT_STATE*)&vrgEndptArchive[ uEp ],
                                        (ENDPT_STATE*)&vrgEndptArchive[ uOtherEp ],
                                        FALSE ); /* Unlink */
            if( ret != EPSTATUS_SUCCESS )
            {
               CMINTFLOG_ERROR(( "vrgEndptLinkInternal() return %d", ret ));
            }
         } /* internalCall */
#endif
         uRet = uHdl;
      }
      break;

      case eCMGRSESCMD_STATS:
      {
#if ENABLE_SESSION_CONTROL
         CCTKCALLMETRICS* pStats = (CCTKCALLMETRICS*)pData;
         EPZCNXSTATS epRtpStats;

         memset( pStats, 0, sizeof(CCTKCALLMETRICS) );
         memset( &epRtpStats, 0, sizeof(EPZCNXSTATS) );

         /* cnxId is not valid, hence no point to get stats*/
         if (uHdl == CMGR_INVALID_HANDLE)
         {
            uRet = uHdl;
            break;
         }

         /* Get the endpoint stats */
         if( vrgEndptGetRtpStats( (ENDPT_STATE*)&vrgEndptArchive[ uEp ], /* pointer to the endpoint state */
                                  uHdl,                                  /* cnxId */
                                  &epRtpStats,                           /* pointer to the EPZCNXSTATS struct */
                                  0 )                                    /* do not reset stats */
               == EPSTATUS_SUCCESS )
         {
#ifdef BRCM_VOICE_SQM
            sendStatsCfg(uEp, uHdl, &epRtpStats, &epCnxParams[uHdl]);
#endif /* BRCM_VOICE_SQM */
            copyCallStatsHelper( pStats, &epRtpStats );

            if (epRtpStats.bFinal == TRUE)
            {
               /* Update the RTP stats in Dispatch. These are cumulative per-line stats, so update them
                *  after the call is completed and final stats are obtained */
               dispUpdateRtpStats( uLine, &epRtpStats );

               if (voiceUtilIsComcastMode())
               {
                  /* Print telemetry marker for one way calls */
                  printOneWayTelemetryMarker( uHdl, uLine, &epRtpStats );

                  /* Print telemetry marker for poor quality calls */
                  #define VAL_emtaStatsCallMOSScore_poor 2  /* Poor MOS threshold - from cable code */
                  if (epRtpStats.localVoipMetrics.uMOSLQ < VAL_emtaStatsCallMOSScore_poor
                      || epRtpStats.localVoipMetrics.uMOSCQ < VAL_emtaStatsCallMOSScore_poor)
                  {
                     CMINTFLOG_ERROR(( "Voice call with poor quality on line %d.", uLine ));
                     CMINTFLOG_DEBUG(( "uMOSLQ: %d, uMOSCQ: %d", 
                                        epRtpStats.localVoipMetrics.uMOSLQ, epRtpStats.localVoipMetrics.uMOSCQ ));
                  }
               }
            }   
         }

         /* Send command to obtain Ecan status. Values will be recorded on response */
         EPCMD_PARMS    consoleCmdParams;
         memset( &consoleCmdParams, 0, sizeof(consoleCmdParams) );

         vrgEndptConsoleCmd( (ENDPT_STATE*)&vrgEndptArchive[ uEp ], EPCMD_HEC_GET_STATE, &consoleCmdParams );
#endif
         uRet = uHdl;
      }
      break;

      case eCMGRSESCMD_TERMINATE:
      case eCMGRSESCMD_TERMINATE_INT:
      {
         int tempHdl = uHdl;
         int t38SessionHdl = CMGR_INVALID_HANDLE;
         if( !internalCall )
         {
#if ENABLE_SESSION_CONTROL
            /* Disable RTCP */
            ret = vrgEndptDeleteConnection( (ENDPT_STATE*)&vrgEndptArchive[ uEp ], uHdl );
            rtpClose( (int*)&uHdl );

#ifdef BRCM_VOICE_SRTP_SUPPORT
            /* No need for return code check since we want to proceed with
            ** other cleanup even if cmSrtpDeleteStream fails. */
            cmSrtpDeleteStream( uHdl );
#endif

            /* Make sure to also clean up any extra T38 sessions we currently have up */
            if( mapCmToT38Session( tempHdl, &t38SessionHdl ) != BOS_STATUS_ERR )
            {
               rtpClose( (int*)&t38SessionHdl );
               freeT38Session( tempHdl );
            }

            if( ret != EPSTATUS_SUCCESS )
            {
               CMINTFLOG_ERROR(( "vrgEndptDeleteConnection() returned %d", ret ));
            }

            /* removes cnxparm */
            memset( (void *)&epCnxParams[ tempHdl ],  0, sizeof( EPZCNXPARAM ));
#endif /* ENABLE_SESSION_CONTROL */
         } /* !internalCall */
         else
         {
#if ENABLE_SESSION_CONTROL
            uOtherEp = dispMapTermNumToEndptId( uDestTerminal );
            if( uOtherEp == DISPATCH_INVALID )
            {
               CMINTFLOG_ERROR(( "No destination endpoint specified for internal call" ));
               return uRet;
            }
            ret = vrgEndptLinkInternal( (ENDPT_STATE*)&vrgEndptArchive[ uEp ],
                                        (ENDPT_STATE*)&vrgEndptArchive[ uOtherEp ],
                                        FALSE ); /* Unlink */
            if( ret != EPSTATUS_SUCCESS )
            {
               CMINTFLOG_ERROR(( "vrgEndptLinkInternal() return %d", ret ));
            }

#endif /* ENABLE_SESSION_CONTROL */
            /* If this was a DECT session, we need to unassign the other
            ** DECT endpoint and add it back to the DECT endpoint pool.
            */
            dispProcessSesDelete( uDestTerminal, uCid );
            if( dispMapTermNumToEndptId( uDestTerminal ) == DISPATCH_INVALID )
            {

               vrgCmCtl( eEPTEVT_ONHOOK,         /* CM event */
                         uDestTerminal,          /* Terminal id */
                         CMGR_INVALID_HANDLE,    /* Session id */
                         NULL );                 /* pData */
            }
         } /* internalCall */
         /* If this was a DECT session, we need to unassign the
         ** endpoint and add it back to the DECT endpoint pool.
         */
         dispProcessSesDelete( uTerminal, uCid );
         if( dispMapTermNumToEndptId( uTerminal ) == DISPATCH_INVALID )
         {
            vrgCmCtl( eEPTEVT_ONHOOK,         /* CM event */
                      uTerminal,              /* Terminal id */
                      CMGR_INVALID_HANDLE,    /* Session id */
                      NULL );                 /* pData */
         }

         uRet = uHdl;
      }
      break;

      case eCMGRSESCMD_CREATE_BARGEIN:
      case eCMGRSESCMD_TERMINATE_BARGEIN:
      case eCMGRSESCMD_ACTMONTHRES:
      case eCMGRSESCMD_NEWRTPONLY:
         CMINTFLOG_INFO(( "Unsupported session command %d,%s", eCmd, (tempCmd == NULL) ? "(INVALID)" : tempCmd ));
         break;

      default:
         CMINTFLOG_ERROR(( "Invalid session command %d,%s", eCmd, (tempCmd == NULL) ? "(INVALID)" : tempCmd ));
         break;
   }

   return uRet;
}

#if CMGRCFG_FIREWALL_CONTROL
/**********************************************************************************
** FUNCTION:   cmFirewallCb
**
** PURPOSE:    Callback functionality for firewall control outside of
**             the Call Manager.
**
** PARAMETERS: eCmd  - the firewall command to apply.
**             uUsr  - the unique id with identifies this session
**             pData - additional data (may be NULL) necessary to control
**                     the firewall action of interest.
**                     When set, this is a CMGRFWINFO structure.
**
** RETURNS:    None.
**
** NOTE:
***********************************************************************************/
void cmFirewallCb( CMGRFWCMD eCmd, BOS_UINT32 uUsr, void *pData )
{
   BOS_ASSERT(pData);
   CMGRFWINFO* pCmFwInfo = (CMGRFWINFO *)pData;
   char mask[CMS_IPADDR_LENGTH];
   char ipAddr[CMS_IPADDR_LENGTH];

   /* Convert IP Address to a string */
   bosIpAddrGetStr(&pCmFwInfo->ipAdd, ipAddr, CMS_IPADDR_LENGTH);
   snprintf(mask, sizeof(mask), "%s", SUBNET_MASK);

   CMINTFLOG_INFO(( "UNIQ:%x IP:%s PORT:%d CMD:%s PROT:%s",
      uUsr,
      ipAddr,
      (int)pCmFwInfo->uPort,
      ( (eCmd == eCMGRFWCMD_OPEN) ? "OPEN" : ( (eCmd == eCMGRFWCMD_CLOSE) ? "CLOSE" : "INVALID" ) ),
      ( (pCmFwInfo->eProt == eCMGRFWPROT_UDP) ? "UDP" : ( (pCmFwInfo->eProt == eCMGRFWPROT_TCP) ? "TCP" : "BOTH" ) ) ));

   voiceSysAccessSetFirewallRule(uUsr, (eCmd == eCMGRFWCMD_OPEN), ipAddr, pCmFwInfo->uPort, mask, pCmFwInfo->eProt);
}
#endif

/***********************************************************************************
** FUNCTION:   cmEventCb
**
** PURPOSE:    Callback functionality for event publication outside of
**             the Call Manager.
**
** PARAMETERS: eEvt  - the event of interest published.
**             uApp  - the app handle for which this event is being published.
**             uUsr  - the user for which this event is being published.
**             uLine - the line handle for which the event occurs (may be INVALID)
**             pData - additional data (may be NULL) associated to the
**                     published event.
**
** RETURNS:    BOS_STATUS.
**
** NOTE:
***********************************************************************************/
void cmEventCb ( CMGREVT eEvt, BOS_UINT32 uApp, BOS_UINT32 uUsr, BOS_UINT32 uLine,void *pData )
{
   char* tempEvt = NULL;
   int i;
   BOS_UINT32 uCbEvt;

   tempEvt = getStrFromId( eEvt, cmCmEvtTextMap );
   uCbEvt = CMGR_INVALID_HANDLE;
   switch( eEvt )
   {
      case eCMGREVT_CALL_CONNECT:
      case eCMGREVT_CALL_ENDED:
      case eCMGREVT_SVC_APPLY:
      case eCMGREVT_SVC_DENY:
      case eCMGREVT_CONF_ESTAB:
      {
         uCbEvt = (pData != NULL) ? *((BOS_UINT32*)pData) : CMGR_INVALID_HANDLE;
      }
      break;

      default:
      break;
   }

   /* update Extension call status based on event id */
   switch( eEvt )
   {
      case eCMGREVT_CALL_CONNECT:
      case eCMGREVT_ONHOOK:
      case eCMGREVT_OFFHOOK:
      case eCMGREVT_CALL_RINGBACK:
      case eCMGREVT_CALL_NEW:
      {
          /* only connect/onhook/offhook/ringback/new
           * will take effect, other events will be ignored
           * NOTE: eCMGREVT_CALL_ENDED is handled in eCMGREVT_OPER_ACTIVECALLS.
           */
         setExtensionCallStatus( uUsr, eEvt );
      }
      break;

      default:
      break;
   }

   CMINTFLOG_INFO(( "id [%X], user [%X], line [%X], evt [%s | %d]",
      uApp,
      uUsr,
      uLine,
      (tempEvt == NULL) ? "(unknown)" : tempEvt,
      eEvt ));

   /* Process any pending commands and send them back to call manager */
   MUTEX_ACQUIRE_NORET( cmCbMsgQMutex, CM_MSGQ_MUTEX_NAME );

   for( i = 0; i < CM_MSGQ_THREADDEPTH; i++ )
   {
      if( uUsr != CMGR_INVALID_HANDLE &&
          uCbEvt != CMGR_INVALID_HANDLE &&
          cmCbMsgQ[i].uTerminal == uUsr &&
          cmCbMsgQ[i].uEvt == uCbEvt )
      {
         CMINTFLOG_INFO(( "Executing command %X", cmCbMsgQ[i].uCmd ));

         /* Execute the pending command */
         cmgrCmd( cmCbMsgQ[i].uCmd, cmCbMsgQ[i].pDat );

         /* Free any extra data that might still be here */
         if( cmCbMsgQ[i].pDat )
         {
            free( cmCbMsgQ[i].pDat );
         }

         /* Wipe the entry in the queue */
         cmCbMsgQ[i].uCmd      = CMGR_INVALID_HANDLE;
         cmCbMsgQ[i].pDat      = NULL;
         cmCbMsgQ[i].uEvt      = CMGR_INVALID_HANDLE;
         cmCbMsgQ[i].uTerminal = CMGR_INVALID_HANDLE;
         break;
      }
   }

   MUTEX_RELEASE_NORET( cmCbMsgQMutex, CM_MSGQ_MUTEX_NAME );

   switch ( eEvt )
   {
      case eCMGREVT_CALL_STATS:
      case eCMGREVT_GLOB_STATS:
      {
         /* Update CDR stats */
         VOICE_CALL_STATS_BLK tmpStats;
         memset( &tmpStats, 0, sizeof(tmpStats) );

         CCTKCDRINFO *pCdr = (CCTKCDRINFO *) pData;
         if ( pCdr )
         {
            tmpStats.incomingCallsReceived = pCdr->cctkStats.incomingCalls;
            tmpStats.incomingCallsAnswered = pCdr->cctkStats.incomingAnsweredCalls;
            tmpStats.incomingCallsConnected = pCdr->cctkStats.incomingConnectedCalls;
            tmpStats.incomingCallsFailed = pCdr->cctkStats.incomingFailedCalls;
            tmpStats.incomingCallsDropped = pCdr->cctkStats.incomingDroppedCalls;
            tmpStats.incomingTotalCallTime = pCdr->cctkStats.incomingCallDuration;
            tmpStats.outgoingCallsAttempted = pCdr->cctkStats.outgoingCalls;
            tmpStats.outgoingCallsAnswered = pCdr->cctkStats.outgoingAnsweredCalls;
            tmpStats.outgoingCallsConnected = pCdr->cctkStats.outgoingConnectedCalls;
            tmpStats.outgoingCallsFailed = pCdr->cctkStats.outgoingFailedCalls;
            tmpStats.outgoingCallsDropped = pCdr->cctkStats.outgoingDroppedCalls;
            tmpStats.outgoingTotalCallTime = pCdr->cctkStats.outgoingCallDuration;

            /* In the context of a CDR event, uUsr is the CCTK user handle */
            dispUpdateCdrStats( uLine, tmpStats );

            if ( voiceUtilIsComcastMode() 
                 && (pCdr->cctkStats.incomingFailedCalls > 0 || pCdr->cctkStats.outgoingFailedCalls > 0) )
            {
               CMINTFLOG_ERROR(( "Voice call failed on line %d.", uLine ));
            }
            
            if ( voiceUtilIsPktcblMode() )
            {
               /* PacketCable mode */

               /* Add call trace based on call-Id */
               char szCallTrace[CCTK_CALL_TRACE_LEN + 1];
               memset( szCallTrace, 0, sizeof(szCallTrace) );

#ifdef BRCM_PKTCBL_SUPPORT
               voicePktcblGetCallTrace( (char*)pCdr->cdr.uCallId, szCallTrace, sizeof(szCallTrace) );
#endif /* BRCM_PKTCBL_SUPPORT */

               /* In PKTCBL mode, add the call trace to call log */
               addVoiceCallLog( uLine, pCdr, szCallTrace );
            }
            else
            {
               /* Add CallLog instance and update voice call list without call trace */
               addVoiceCallLog( uLine, pCdr, NULL );
            }
         }
      }
      break;

      case eCMGREVT_NO_SEC:
      {

#ifdef BRCM_PKTCBL_SUPPORT
         char *pUid = (char *)pData;
         voicePktcblLogRegInvalidSecurity( pUid != NULL ? pUid : "unknown user" );
#endif /* BRCM_PKTCBL_SUPPORT */
      }
      break;

      case eCMGREVT_ONHOOK:
      {
         /* Stop any announcement signals that are being generated */
         BOS_UINT32 uEp = dispMapTermNumToEndptId( uApp );

         vasStop( uEp );
         vasClose( uEp );
      }
      /* fall through */
      case eCMGREVT_LINE_ACTIVE:
      case eCMGREVT_LINE_INACTIVE:
      {
         cmHandleHookStateEvents(eEvt, uApp);
      }
      break;

      case eCMGREVT_MWI_ON:
      case eCMGREVT_MWI_OFF:
      {
         /* eCMGREVT_MWI_ON  = messages waiting
          * eCMGREVT_MWI_OFF = no messages waiting
          */
         char *pszUser = (char *) pData;

         if ( pszUser && pszUser[0] != '\0' )
         {
            DAL_VOICE_PARMS parms = {0}; /* Used for dal functions */
            int vpInst = -1, featInst = -1;
            char value[MAX_STR] = {0};

            dispMapUserIdToCallFeature( pszUser, &vpInst, &featInst );
            if( vpInst == CMGR_INVALID_HANDLE || featInst == CMGR_INVALID_HANDLE )
            {
               CMINTFLOG_ERROR(( "Unable to locate user %s in MDM, looking for featInst",
                  pszUser ));
               return;
            }
            
            parms.op[0] = vpInst;
            parms.op[1] = featInst;

            /* For MWI_ON, this is ClearMWI value of FALSE (no).
             * For MWI_OFF, this is ClearMWI value of TRUE (yes).
             */
            if ( eCMGREVT_MWI_ON == eEvt )
            {
               snprintf( value, sizeof(value), "%s", MDMVS_YES );
            }
            else
            {
               snprintf( value, sizeof(value), "%s", MDMVS_NO );
            }

            voiceCmsAcquireLock();
            dalVoice_SetVMWIStatus( &parms, value );
            voiceCmsReleaseLock();
         }
      }
      break;

      case eCMGREVT_SUB_MWI_OK:
      case eCMGREVT_SUB_MWI_NOK:
      {
         /* Update MWI subscription status */
         char *pszUser = (char *) pData;

         if ( pszUser && pszUser[0] != '\0' )
         {
            DAL_VOICE_PARMS parms = {0}; /* Used for dal functions */
            int vpInst = -1, clientInst = -1;
            char value[MAX_STR] = {0};

            /* Find the sip client */
            dispMapUserIdToSipClient( pszUser, &vpInst, &clientInst );
            if( vpInst == CMGR_INVALID_HANDLE || clientInst == CMGR_INVALID_HANDLE )
            {
               CMINTFLOG_ERROR(( "Unable to locate user %s in MDM, looking for clientInst, MWI",
                  pszUser ));
               return;
            }

            parms.op[0] = vpInst;
            parms.op[1] = clientInst;

            if (eCMGREVT_SUB_MWI_OK == eEvt)
            {
               snprintf( value, sizeof(value), "%s", MDMVS_YES );
            }
            else
            {
               snprintf( value, sizeof(value), "%s", MDMVS_NO );
            }

            voiceCmsAcquireLock();
            dalVoice_SetMWISubscribed( &parms, value );
            voiceCmsReleaseLock();
         }
      }
      break;

      case eCMGREVT_SUB_UAP_OK:
      case eCMGREVT_SUB_UAP_NOK:
      {
         /* Update UAProf subscription status */
         char *pszUser = (char *) pData;

         if ( pszUser && pszUser[0] != '\0' )
         {
            DAL_VOICE_PARMS parms = {0}; /* Used for dal functions */
            int vpInst = -1, clientInst = -1;
            char value[MAX_STR] = {0};

            /* Find the sip client */
            dispMapUserIdToSipClient( pszUser, &vpInst, &clientInst );
            if( vpInst == CMGR_INVALID_HANDLE || clientInst == CMGR_INVALID_HANDLE )
            {
               CMINTFLOG_ERROR(( "Unable to locate user %s in MDM, looking for clientInst, UAP",
                  pszUser ));
               return;
            }

            parms.op[0] = vpInst;
            parms.op[1] = clientInst;

            if (eCMGREVT_SUB_UAP_OK == eEvt)
            {
               snprintf( value, sizeof(value), "%s", MDMVS_YES );
            }
            else
            {
               snprintf( value, sizeof(value), "%s", MDMVS_NO );
            }

            voiceCmsAcquireLock();
            dalVoice_SetUAProfSubscribed( &parms, value );
            voiceCmsReleaseLock();
         }
      }
      break;

      case eCMGREVT_OFFHOOK:
      {
         cmHandleHookStateEvents(eEvt, uApp);

         setEndptGains( uUsr );

         if (voiceUtilIsComcastMode())
         {
            /* Print telemetry marker for line offhook and not in service */
            char lineStatus[MAX_STR] = { 0 };
            dispGetLineStatus( uUsr, lineStatus, sizeof(lineStatus) );
            if (strcmp(lineStatus, MDMVS_UP))
            {
               CMINTFLOG_ERROR(( "Line %d offhook and not in service.", uUsr ));
            }
         }
      }
      break;

      /* Registration progress:
       *   pData: eCMGREVT_OPER_OK = "Registering"
       *          eCMGREVT_OPER_NOK = "Unregistering"
       *          eCMGREVT_OPER_PROGRESS = "Initializing"
       */
      case eCMGREVT_OPER_PROGRESS:
      {
         switch( (CMGREVT) pData )
         {
            /* Registration is occurring */
            case eCMGREVT_OPER_OK:
            {
               dispSetLineStatus( uLine, MDMVS_REGISTERING );
            }
            break;

            /* Deregistration is occurring */
            case eCMGREVT_OPER_NOK:
            {
               dispSetLineStatus( uLine, MDMVS_UNREGISTERING );
            }
            break;

            /* Registration is delayed */
            case eCMGREVT_OPER_PROGRESS:
            {
               dispSetLineStatus( uLine, MDMVS_INITIALIZING );
            }

            default:
            break;
         }
      }
      break;

      case eCMGREVT_OPER_OK:
      {
         dispSetLineStatus( uLine, MDMVS_UP );
      }
      break;

      case eCMGREVT_OPER_NOK:
      case eCMGREVT_OPER_NOK_FORBIDDEN:
      {
         dispSetLineStatus( uLine, MDMVS_DISABLED );

#ifdef BRCM_PKTCBL_SUPPORT
         CMGROOSINFO *pOosInfo = (CMGROOSINFO *)pData;
         char *pUid = NULL;
         if ( pOosInfo )
         {
            pUid = (char *)pOosInfo->uUid;
         }
         voicePktcblLogRegFailure( pUid != NULL ? pUid : "unknown user" );
#endif /* BRCM_PKTCBL_SUPPORT */
      }
      break;

      case eCMGREVT_CALL_ENDED:
      {
         /* Put the FXO on hook once we know all cmgr resources have been cleared up */
         if( mapTermNumToTermType( uUsr ) == TERMTYPE_FXO )
         {
            BOS_UINT32 eptId = dispMapTermNumToEndptId( uUsr );
            if ( eptId != DISPATCH_INVALID )
            {
               CMINTFLOG_INFO(( "Sending PSTN onhook. eptId=%u", eptId ));
               vrgEndptSignal( (ENDPT_STATE *)&vrgEndptArchive[ eptId ],   /* Pointer to the endpoint state object */
                               -1,                                         /* VRG cnxId */
                               EPSIG_ONHOOK,                               /* Signal */
                               TRUE,                                       /* Signal Value */
                               -1,                                         /* Duration - not used */
                               -1,                                         /* Period - not used */
                               -1 );                                       /* Repetition - not used */

               vrgCmCtl( eEPTEVT_ONHOOK, uUsr, CMGR_INVALID_HANDLE, NULL );
               fxoFirstRing = BOS_TRUE;
               fxoPlacedCall = BOS_FALSE;
            }
         }

         /* Tell dispatch that the call should be removed */
         dispProcessIncomingEnd( uUsr, uApp );
      }
      break;

      case eCMGREVT_CONF_ESTAB:
      {
         BOS_UINT32 uApp2 = * (BOS_UINT32 *)pData;

         dispSetCallState( uUsr, uApp2, CALL_ACTIVE );
      }
      break;

      case eCMGREVT_CALL_NEW:
      {
         CMGRCALLDATA *pCallData = (CMGRCALLDATA *)pData;
         BOS_BOOL bRejected = BOS_FALSE;

         if( uLine == CMGR_INVALID_HANDLE )
         {
            CMINTFLOG_INFO(( "New %s call from term [%X]",
               (pCallData->eType == eCMGRCALLTYPE_INCOMING ? "incoming" : "outgoing"),
               pCallData->uSrc ));
         }
         else
         {
            CMINTFLOG_INFO(( "New %s call on line [%X]",
               (pCallData->eType == eCMGRCALLTYPE_INCOMING ? "incoming" : "outgoing"),
               uLine ));
         }

         /* Add the new call in dispatch */
         dispProcessCallNew( uUsr, (uApp != CMGR_INVALID_HANDLE ? uApp : DISPATCH_INVALID), uLine );

         /* For the case of incoming calls, handle endpoint reserving. Outgoing
         ** calls have handsets assigned on offhook, so this only applies to
         ** incoming calls.
         */
         if( pCallData->eType == eCMGRCALLTYPE_INCOMING )
         {
            if( dispProcessIncoming( uUsr, (uApp != CMGR_INVALID_HANDLE) ? uApp : DISPATCH_INVALID ) != BOS_STATUS_OK )
            {
               CMGRREJCALL rejCall;
               rejCall.uPhy = uUsr;
               rejCall.uCid = uApp;
               /* Signal call manager to reject the call for this terminal */
               cmgrCmd( eCMCMD_REJECT_CALL, &rejCall );

               bRejected = BOS_TRUE;
            }
         }

         if (uLine != CMGR_INVALID_HANDLE && !bRejected)
         {
            if (pCallData->eType == eCMGRCALLTYPE_INCOMING)
            {
               dispSetCallStatus(uLine, MDMVS_RINGING);
            }
            else
            {
               dispSetCallStatus(uLine, MDMVS_CALLING);
            }
         }
      }
      break;

      case eCMGREVT_CALL_RINGBACK:
      break;

      case eCMGREVT_CALL_CONNECT:
      {
         if (uLine != CMGR_INVALID_HANDLE)
         {
            dispSetCallStatus(uLine, MDMVS_INCALL);
         }
      }
      break;

      case eCMGREVT_SVC_APPLY:
      {
         CMGRSVC eSvc = *((CMGRSVC *)pData);
         switch(eSvc)
         {
            case eCMGRSVC_LOCAL_HOLD:
            case eCMGRSVC_REMOTE_HOLD:
            {
               CMINTFLOG_INFO(( "Hold (%s) accepted term [%X], call [%X]",
                  (eSvc == eCMGRSVC_LOCAL_HOLD ? "local" : "remote"),
                  uUsr,
                  uApp ));
               dispSetCallState( uUsr, uApp, CALL_MUTE );

               if (uLine != CMGR_INVALID_HANDLE)
               {
                  dispSetCallStatus(uLine, MDMVS_HOLD);
               }
            }
            break;

            case eCMGRSVC_LOCAL_UNHOLD:
            case eCMGRSVC_REMOTE_UNHOLD:
            {
               CMINTFLOG_INFO(( "Unhold (%s) accepted term [%X], call [%X]",
                  (eSvc == eCMGRSVC_LOCAL_HOLD ? "local" : "remote"),
                  uUsr,
                  uApp ));
               dispSetCallState( uUsr, uApp, CALL_ACTIVE );

               if (uLine != CMGR_INVALID_HANDLE)
               {
                  dispSetCallStatus(uLine, MDMVS_INCALL);
               }
            }
            break;

            default:
            break;
         }
      }
      break;

      case eCMGREVT_OPER_ACTIVECALLS:
      {
         CMGRLINESTAT *pStatus = (CMGRLINESTAT *)pData;
         CMINTFLOG_DEBUG(( "Line [%X] has [%X/%X] active calls", uLine, pStatus->uNumActiveCalls, pStatus->uMaxActiveCalls ));

         /* If there are no more active calls (including conference call hangups)
          * then handle the call ending.
          */
         if ( 0 == pStatus->uNumActiveCalls )
         {
            if ( uUsr != CMGR_INVALID_HANDLE )
            {
               setExtensionCallStatus( uUsr, eCMGREVT_CALL_ENDED );
            }
            if ( uLine != CMGR_INVALID_HANDLE )
            {
               dispSetCallStatus( uLine, MDMVS_IDLE );
            }
         }
         else
         {
            if ( uUsr != CMGR_INVALID_HANDLE )
            {
               setExtensionCallStatus( uUsr, eCMGREVT_CALL_CONNECT );
            }
            if ( uLine != CMGR_INVALID_HANDLE )
            {
               dispSetCallStatus( uLine, MDMVS_INCALL );
            }
         }
      }
      break;

      case eCMGREVT_CALL_XFER:
      {
         /* keep current line status  */
         if (uLine != CMGR_INVALID_HANDLE)
         {
            //dispSetCallStatus(uLine, MDMVS_INCALL);
         }

         dispProcessCallNew( uUsr, (pData != NULL) ? *((BOS_UINT32 *)pData) : DISPATCH_INVALID, uLine );
      }
      break;

      case eCMGREVT_TARGETS_UPDATE:
      {
         CMGRTARGETINFO *pTargetInfo = (CMGRTARGETINFO *)pData;
         CMINTFLOG_DEBUG(( "Line [%X] has [%u] targets", uLine, pTargetInfo->uNumTargets ));
#ifdef BRCM_PKTCBL_SUPPORT
         voicePktcblHandleTargetListUpdate(pTargetInfo);
#endif
      }
      break;

      case eCMGREVT_ANNOUNCECHECK:
      {
         BOS_BOOL *pRet = (BOS_BOOL *)pData;
         BOS_BOOL bRet = BOS_FALSE;

         /* Play voice announcement if flag is set in AnnouncementCtrl.
          * Return value of announceCheck is BOS_TRUE if voice announcement
          * was enabled.  BOS_FALSE otherwise.
          */
         bRet = voiceAnnounceCheck( uApp, uLine );
         if ( pRet )
         {
            *pRet = bRet;
         }
      }
      break;

      default:
      break;
   }
}

/***************************************************************************
** FUNCTION:   mapItem
**
** PURPOSE:    Get the mapped type id from the CM<-->VRG map
**
** PARAMETERS: itemId     - the event/signal/item id.
**             map       - the CM<-->VRG map to use
**             direction  - which way to map (VRG->CM or CM->VRG)
**
** RETURNS:    mapped item id on success, CMGR_INVALID_HANDLE otherwise.
**
** NOTE:
***************************************************************************/
BOS_UINT32 mapItem( BOS_UINT32 itemId, CMMAP map[], CMVRG_MAP_DIRECTION direction )
{
   int i = 0;
   BOS_ASSERT(direction == CM_TO_VRG || direction == VRG_TO_CM);
   BOS_ASSERT( map ); /* Assure that the pointer to the map array exists */

   while( map[i].cmId != CMGR_INVALID_HANDLE && map[i].vrgId != CMGR_INVALID_HANDLE )
   {
      if(direction == CM_TO_VRG && map[i].cmId == itemId)
      {
         return map[i].vrgId;
      }
      else if(direction == VRG_TO_CM && map[i].vrgId == itemId)
      {
         return map[i].cmId;
      }
      i++;
   }

   return CMGR_INVALID_HANDLE;
}

/***************************************************************************
** FUNCTION:   mapMediaInfo
**
** PURPOSE:    Map media info between Call Manager media structs and endpoint
**             media structs.
**
** PARAMETERS: uPhy         - physical endpoint id.
**             cmMediaInfo  - pointer to the call manager media info struct
**             eptCnxParam  - pointer to the endpoint media info struct
**             direction    - which way to map data (VRG->CM or CM->VRG)
**
** RETURNS:    nothing.
**
** NOTE:
***************************************************************************/
static void mapMediaInfo( int uPhy, CMGRMEDINFO* cmMediaInfo, EPZCNXPARAM* eptCnxParam, CMVRG_MAP_DIRECTION direction )
{
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, profInst, netInst;
   char *objValue = NULL;
   CmsRet ret;
   char tempObj[MAX_STR] = {0};
   int i = 0;

   BOS_UINT16 uRtcpXrConfig = 0;

   BOS_ASSERT( direction == CM_TO_VRG || direction == VRG_TO_CM );
   BOS_ASSERT( cmMediaInfo );
   BOS_ASSERT( eptCnxParam );

   if( direction == CM_TO_VRG )
   {
      memset( eptCnxParam, 0, sizeof(EPZCNXPARAM) );

      if( getFirstActiveSipNetworkInstForFirstVp( &vpInst, &netInst) != CMSRET_SUCCESS )
      {
         CMINTFLOG_ERROR(( "Unable to find network in MDM" ));
         return;
      }

      parms.op[0] = vpInst;
      parms.op[1] = netInst;

      voiceCmsAcquireLock();

      if( dalVoice_GetSipNetworkVoipProfileAssoc( &parms ) != CMSRET_SUCCESS )
      {
         CMINTFLOG_ERROR(( "Could not find VOIP profile" ));
         voiceCmsReleaseLock();
         return;
      }

      profInst = parms.op[2];
      parms.op[2] = 0;  /* clean op[2] */  

      voiceCmsReleaseLock();
      /* ## 0 - Connection Mode Config ## */

      /* Map the mode information for this stream */
      CCTK_COMBINED_MODE cctkCombinedMode;
      cctkCombinedMode.cctkIngressMode = cmMediaInfo->media.ingress.audio.mode;
      cctkCombinedMode.cctkEgressMode = cmMediaInfo->media.egress.audio.mode;

      for( i = 0; cmMediaModeMap[i].vrgMode != EPCNXMODE_MAX; i++ )
      {
         /* Map combination if cctk ingress/egress mode into a single epcnx_mode */
         if( cctkCombinedMode.cctkIngressMode == cmMediaModeMap[i].cctkMode.cctkIngressMode
             && cctkCombinedMode.cctkEgressMode == cmMediaModeMap[i].cctkMode.cctkEgressMode )
         {
            eptCnxParam->mode = cmMediaModeMap[i].vrgMode;
            break;
         }
      }

      /* Check for loopback cases.
       * RTP direct loopback = EPCNXMODE_SNDRX (placeholder)
       * Media loopback = EPCNXMODE_TEST
       */
      if ( eptCnxParam->mode == EPCNXMODE_LOOP )
      {
         if ( cmMediaInfo->media.ingress.audio.lb.eLbType == eCCTKLBTYPE_PKTLB )
         {
            eptCnxParam->mode = EPCNXMODE_SNDRX;

            /* Setup loopback parameters accordingly.
            */
            eptCnxParam->lbParam.bMirror = cmMediaInfo->media.ingress.audio.lb.bIsSrc;
            eptCnxParam->lbParam.bStart = cmMediaInfo->media.ingress.audio.lb.bIsStart;
            eptCnxParam->lbParam.eMode =
               ( cmMediaInfo->media.ingress.audio.lb.ePktLbType == eCCTKPKTLBTYPE_RTPLB ) ?
                  eEPTRTPLOOPBACK_MODE_DIRECT : eEPTRTPLOOPBACK_MODE_ENCAPSULATED;
            eptCnxParam->lbParam.uPayloadType = cmMediaInfo->media.ingress.audio.lb.uRtpCode;
         }
         else
         {
            eptCnxParam->mode = EPCNXMODE_TEST;
         }
      }
      else if( cmMediaModeMap[i].vrgMode == EPCNXMODE_MAX )
      {
         CMINTFLOG_ERROR(( "No VRG map for CM media mode: ingress [%d], egress [%d]",
            cctkCombinedMode.cctkIngressMode,
            cctkCombinedMode.cctkEgressMode ));
         eptCnxParam->mode = EPCNXMODE_INACT; /* Set the connection to inactive for now */
      }

      /* ## 1 - Codec Mapping Config ## */

      /* Map all the stream info, list of codecs, etc. for ingress and egress */
      mapStreamInfo( &eptCnxParam->cnxParmList.send, &cmMediaInfo->media.ingress, uPhy );
      mapStreamInfo( &eptCnxParam->cnxParmList.recv, &cmMediaInfo->media.egress, uPhy );
      mapStreamConfig( eptCnxParam, cmMediaInfo );

      /* ## 2 - DTMF RELAY Config ## */

      /* Disable RFC2833 initially, then configure it properly based on config and mediainfo */
      eptCnxParam->digitRelayType = EPDTMFRFC2833_DISABLED;
      if( vpInst != CMGR_INVALID_HANDLE && profInst != CMGR_INVALID_HANDLE )
      {
         /* Acquire Lock */
         voiceCmsAcquireLock();

         parms.op[1] = profInst;
         dalVoice_GetDTMFMethod( &parms, tempObj, MAX_STR );

         /* Release Lock */
         voiceCmsReleaseLock();

         if( strlen( tempObj ) )
         {
            if( !strcmp( tempObj, "RFC4733" ) )
            {
               /* If RFC2833 was negotiated on both sides */
               if(cmMediaInfo->media.ingress.audio.bTelEvtUsed && cmMediaInfo->media.egress.audio.bTelEvtUsed)
               {
                  /* CMGR doesnt pass NTE codec in its codec list. Get index in codec list *
                   * to add NTE codec.If full then use overwrite last codec with NTE codec */
                  BOS_UINT32 sendCodecIdx = eptCnxParam->cnxParmList.send.numCodecs < CODEC_MAX_TYPES ?
                                                         eptCnxParam->cnxParmList.send.numCodecs : (CODEC_MAX_TYPES-1);
                  BOS_UINT32 recvCodecIdx = eptCnxParam->cnxParmList.recv.numCodecs < CODEC_MAX_TYPES ?
                                                         eptCnxParam->cnxParmList.recv.numCodecs : (CODEC_MAX_TYPES-1);

                  /* Add NTE codec */
                  eptCnxParam->cnxParmList.send.codecs[sendCodecIdx].type = CODEC_NTE;
                  if( isWidebandCodec(eptCnxParam->cnxParmList.send.codecs[0].type) )
                  {
                     eptCnxParam->cnxParmList.send.codecs[sendCodecIdx].rtpPayloadType = cmMediaInfo->media.ingress.audio.televt.uRtpCodeWB;
                  }
                  else
                  {
                     eptCnxParam->cnxParmList.send.codecs[sendCodecIdx].rtpPayloadType = cmMediaInfo->media.ingress.audio.televt.uRtpCode;
                  }

                  eptCnxParam->cnxParmList.recv.codecs[recvCodecIdx].type = CODEC_NTE;
                  if( isWidebandCodec(eptCnxParam->cnxParmList.recv.codecs[0].type) )
                  {
                     eptCnxParam->cnxParmList.recv.codecs[recvCodecIdx].rtpPayloadType = cmMediaInfo->media.egress.audio.televt.uRtpCodeWB;
                  }
                  else
                  {
                     eptCnxParam->cnxParmList.recv.codecs[recvCodecIdx].rtpPayloadType = cmMediaInfo->media.egress.audio.televt.uRtpCode;
                  }

                  /* Update list of telephone events. */
                  /* allow support for different NTE events. Possible values: CODEC_NTE_DTMF, CODEC_NTE_LCS, etc */
                  eptCnxParam->namedPhoneEvts = cmMediaInfo->media.ingress.audio.televt.uEvtTypes & CCTKNTE_DTMF ? CODEC_NTE_DTMF : 0;

                  /* Update total send codec count */
                  if( eptCnxParam->cnxParmList.send.numCodecs < CODEC_MAX_TYPES )
                  {
                     eptCnxParam->cnxParmList.send.numCodecs++;
                  }

                  /* Update total recv codec count */
                  if( eptCnxParam->cnxParmList.recv.numCodecs < CODEC_MAX_TYPES )
                  {
                     eptCnxParam->cnxParmList.recv.numCodecs++;
                  }

                  /* Enable DTMF Relay */
                  eptCnxParam->digitRelayType = EPDTMFRFC2833_ENABLED;
               }
            }
            else if( !strcmp( tempObj, "SIPInfo" ) )
            {
               /* Enable digit subtraction */
               eptCnxParam->digitRelayType = EPDTMFRFC2833_SUBTRACT;
            }
         }

         /* RTCP-XR config */
         BOS_BOOL bRtcpXrEnable = BOS_FALSE;

         /* Acquire Lock */
         voiceCmsAcquireLock();

         memset( tempObj, 0, sizeof(tempObj) );
         dalVoice_GetRtcpXrEnable( &parms, tempObj, MAX_STR );
         bRtcpXrEnable = convertStringToBool( tempObj );

         memset( tempObj, 0, sizeof(tempObj) );
         dalVoice_GetRtcpXrConfig( &parms, tempObj, MAX_STR );

         /* Release Lock */
         voiceCmsReleaseLock();

         if( bRtcpXrEnable && strlen( tempObj ) )
         {
            int numbytes = 0;
            char hexbuf[32] = { 0 };

            numbytes = cmsUtl_decodeHexStr( hexbuf, sizeof(hexbuf), tempObj );
            for (int i = 0; i < numbytes && numbytes <= sizeof(uRtcpXrConfig); i++)
            {
               uRtcpXrConfig = (uRtcpXrConfig << 8) | (BOS_UINT16)hexbuf[i];
            }

            if (!numbytes)
            {
               CMINTFLOG_ERROR(( "Hex string not valid. tempObj(%s), numbytes(%d), uRtcpXrConfig(0x%X)",
                  tempObj, numbytes, uRtcpXrConfig ));
            }
         }
         else
         {
            uRtcpXrConfig = 0;
         }

         eptCnxParam->rtcpXRConfig = uRtcpXrConfig;
      }

      /* ## 3 - VAD, ComfortNoise and V18 Detection config ## */
      /* CMGR also has a CN codec, may need to incorporate it here as well ( bCnUsed parameter ) */
      if( cmMediaInfo->media.ingress.audio.codec[0].eSilSupp == eCCTKSILSUPP_ON
                              && cmMediaInfo->media.egress.audio.codec[0].eSilSupp == eCCTKSILSUPP_ON)
      {
         eptCnxParam->silence = TRUE;
         eptCnxParam->comfortNoise = HAPI_GCNG_HOTHNOISE;
      }
      else
      {
        eptCnxParam->silence = FALSE;
        eptCnxParam->comfortNoise = HAPI_GCNG_NOISEOFF;
      }

      /*To configure V.18 detection*/
      /* Allocate memory for the object to be obtained through DAL APIs. */
      objValue = cmsMem_alloc( 512, ALLOC_ZEROIZE );
      if ( objValue == NULL )
      {
         CMINTFLOG_ERROR(( "Could not get allocate memory for object." ));
         return; /* ( CMSRET_RESOURCE_EXCEEDED ); */
      }

      CMINTFLOG_INFO(( "setting V18 settings for endpt: %d", uPhy ));

      parms.op[0] = vpInst;
      parms.op[1] = netInst;

      voiceCmsAcquireLock();

      /* Retrieve V.18 support status from the MDM. */
      ret = dalVoice_GetV18Enable( &parms, objValue, 512 );

      voiceCmsReleaseLock();

      if ( ret == CMSRET_SUCCESS )
      {
         eptCnxParam->V18Support = atoi(objValue);
      }

      cmsMem_free( objValue );

      /* ## 4 - T.38/Fax Config ## */

      /* Previously, Call Manager would indicate switching to T38 mode by setting the default   *
       * codec to "CODEC_T38". Call Manager 2 does not have a "T38 codec", so the only way it   *
       * tells us when it enables T38 is by setting the rtp/rtcp ports to 0. When this happens, *
       * we change the set codec to CODEC_T38 to signal hausware to switch to T38 mode.         *
       */
      if( cmMediaInfo->media.ingress.audio.codec[0].uRtpPort == 0 &&
          cmMediaInfo->media.ingress.t38.uPort != 0 )
      {
         eptCnxParam->cnxParmList.send.codecs[0].type = CODEC_T38;
         eptCnxParam->cnxParmList.send.period[0] = T38_PKT_TIME;
         eptCnxParam->dataMode = EPDATAMODE_T38;
         /* CMGR disables RTP on T38, but the endpoint should still be in sendrecv mode */
         eptCnxParam->mode = EPCNXMODE_SNDRX;
      }
      /* If we wish to create endpt connection directly into VBD mode, we should check
      ** somewhere in media info explicitly tell us to do so, like RFC4040
      ** otherwise we should stick with EPDATAMODE_NONE (system already been configured as
      ** autoswitch to VBD )
      */
      else
      {
         /* Set to EPDATAMODE_NONE by default. If CMGR negotiates T38, it will signal to switch
            to T38. or dsp will autoswitch to VBD by default.
         */
         eptCnxParam->dataMode = EPDATAMODE_NONE;
      }
      eptCnxParam->preserveFaxMode = FALSE;
      eptCnxParam->autoEncoder = EPAUTOENC_OFF; /* Disable VBD auto-encoder switching */
      eptCnxParam->t38param.ecMode = (cmMediaInfo->media.ingress.t38.bRedundancy && cmMediaInfo->media.egress.t38.bRedundancy) ? EPT38EC_UDPREDUNDANCY : EPT38EC_NONE;
      eptCnxParam->t38param.maxRemDgrm = T38_MAX_DGRM_SIZE;

      /* ## 5 - V.152 + RED config ## */
      eptCnxParam->vbdparam.vbdMode = EPVBDMODE_LEGACY;
      eptCnxParam->vbdparam.vbdRedMode = EPVBDRED_OFF;
#if CCTKCFG_RED
      {
         /* As VBD preferred codec will be either PCMU or PCMA, we must ensure
          * that both PCMU and PCMA support RFC2198 */
         int codecIdx, conditions = 0;
         for (codecIdx = 0; codecIdx < eptCnxParam->cnxParmList.send.numCodecs; codecIdx++) 
         {
            CODECDESC *pCodec = &eptCnxParam->cnxParmList.send.codecs[codecIdx];

            if(pCodec->type == CODEC_RED || (pCodec->options.rfc2198Type && (pCodec->type == CODEC_PCMU || pCodec->type == CODEC_PCMA)))
            {
               conditions++;
            }
         }

         if (conditions == 3)
         {
            eptCnxParam->vbdparam.vbdMode = EPVBDMODE_V152;
            eptCnxParam->vbdparam.vbdRedMode = EPVBDRED_ON;
            CMINTFLOG_DEBUG(( "uPhy [%d] VBD mode set to V.152 and RED enabled", uPhy ));
         }
      }
#endif

      /* ## 6 - SRTP config ## */
      eptCnxParam->secHdrSize = 0; /* This gets setup later if SRTP is enabled */

      /* ## 7 - RTCP transmission interval */
      eptCnxParam->rtcpIntMs = cmMediaInfo->uRtcpIntervalMs;

      /* ## 8 - RTCP random transmission interval flag */
      eptCnxParam->rtcpRandomInt = cmMediaInfo->bRtcpRandomInt;

      eptCnxParam->localSsrc = 0; /* Custom SSRC value - not needed by the endpoint currently unless we want to use a custom value. */

      /* ## 10 - ECAN config ## */
      eptCnxParam->echocancel = TRUE;
   }
   else if( direction == VRG_TO_CM )
   {
      /* no reason to map from vrg to cm */
   }
}

/***************************************************************************
** FUNCTION:   mapStreamInfo
**
** PURPOSE:    Map stream info between Call Manager stream structs and endpoint
**             connection structs.
**
** PARAMETERS: vrgCnxList      - pointer to the vrg CodecCnxList
**             cctkStreamInfo  - pointer to the cctk stream info struct
**             uPhy            - cmgr physical endpoint id
**
** RETURNS:    nothing.
**
** NOTE:
***************************************************************************/
static void mapStreamInfo( CODECCNXLIST* vrgCnxList, CCTKSTRMINFO* cctkStreamInfo, BOS_UINT32 uPhy )
{
   int i = 0; /* Used to iterate through CCTK codec list */
   int j = 0; /* Index of endpoint codec list */

   vrgCnxList->numCodecs = cctkStreamInfo->audio.uNumCodec;
   /* Since the endpoint only cares about the ptime of the first codec, this is currently setup statically. However,
      in the future we may want to allow each codec to have a pTime in the endpoint. */
   vrgCnxList->numPeriods = 1;
   vrgCnxList->period[0] = ( cctkStreamInfo->audio.codec[0].uPtime ) ? cctkStreamInfo->audio.codec[0].uPtime : CODEC_PTIME_20;
   for( i = 0; i < vrgCnxList->numCodecs; i++ )
   {
      vrgCnxList->codecs[j].type = (CODEC_TYPE) mapItem( cctkStreamInfo->audio.codec[i].eType, cctkCodecMap, CM_TO_VRG );
      vrgCnxList->codecs[j].rtpPayloadType = (UINT8) cctkStreamInfo->audio.codec[i].uRtpCode;

      /* Handle special codecs */
      switch( cctkStreamInfo->audio.codec[i].eType )
      {
         case eCCTKCODEC_G729:
         {
            /* By default G729 maps to G729A in cctkCodecMap. If CCTK specifies a different version, we use it */
            if( cctkStreamInfo->audio.codec[i].parm.eG729Vad == eCCTKG729VAD_YES)
            {
               /* annex-b specified */
               vrgCnxList->codecs[j].type = CODEC_G729B;
            }
         }
         break;

         case eCCTKCODEC_G7231:
         {
            /* By default G7231 maps to G7231A in cctkCodecMap. If CCTK specifies a different version, we use it */
            if( cctkStreamInfo->audio.codec[i].parm.eG7231Vad == eCCTKG7231VAD_NO)
            {
               /* non annex-a specified */
               vrgCnxList->codecs[j].type = CODEC_G7231_63;
            }
         }
         break;

         case eCCTKCODEC_ILBC:
         {
            /* By default ilbc maps to 20ms mode in cctkCodecMap. If CCTK specifies a mode we use it */
            if( cctkStreamInfo->audio.codec[i].parm.eIlbcMode == eCCTKILBCMODE_30MS)
            {
               /* 30 ms mode specified */
               vrgCnxList->codecs[j].type = CODEC_ILBC_30;
            }
         }
         break;

         case eCCTKCODEC_GSMAMR:
         case eCCTKCODEC_AMRWB:
         {
            /* Setup the codec rate and octet alignment here. Special
             * handling for other AMR configuration occurs in
             * mapStreamConfig() */
            BOS_BOOL bWideband = ( cctkStreamInfo->audio.codec[i].eType == eCCTKCODEC_AMRWB );
            CODEC_TYPE amrType = CODEC_NULL;

            /* CCTK provides the amr mode as a bitmap with each bit position
             * indicating an amr mode. Choose the highest bitrate codec
             * available. */
            amrType = getAmrPrefRate( uPhy,
                                      bWideband,
                                      (cctkStreamInfo->audio.codec[i].parm.amrCfg.bOctetAlign == eCCTKAMR_YES),
                                      cctkStreamInfo->audio.codec[i].parm.amrCfg.uModeSet );

            vrgCnxList->codecs[j].type = amrType;
         }
         break;

         case eCCTKCODEC_OPUS:
         {
            /* Currently, we use the ptime to determine the Opus codec's
             * encoder frame rate. We also currently always map to a wideband
             * Opus call. */
            BOS_BOOL bNarrowband = (cctkStreamInfo->audio.codec[i].parm.opusCfg.uRate == 8000);
            switch(cctkStreamInfo->audio.codec[i].uPtime)
            {
               case 5:  vrgCnxList->codecs[j].type = bNarrowband ? CODEC_OPUS_NB_5  : CODEC_OPUS_WB_5;  break;
               case 10: vrgCnxList->codecs[j].type = bNarrowband ? CODEC_OPUS_NB_10 : CODEC_OPUS_WB_10; break;
               case 20: vrgCnxList->codecs[j].type = bNarrowband ? CODEC_OPUS_NB_20 : CODEC_OPUS_WB_20; break;
               case 40: vrgCnxList->codecs[j].type = bNarrowband ? CODEC_OPUS_NB_40 : CODEC_OPUS_WB_40; break;
               case 60: vrgCnxList->codecs[j].type = bNarrowband ? CODEC_OPUS_NB_60 : CODEC_OPUS_WB_60; break;
               default: vrgCnxList->codecs[j].type = bNarrowband ? CODEC_OPUS_NB_20 : CODEC_OPUS_WB_20; break;
            }
         }
         break;

         case eCCTKCODEC_ISAC:
         {
            if(cctkStreamInfo->audio.codec[i].uPtime == 60)
               vrgCnxList->codecs[j].type = CODEC_ISAC_60;
            else
               vrgCnxList->codecs[j].type = CODEC_ISAC_30;
         }
         break;

#if CCTKCFG_RED
         case eCCTKCODEC_RED:
         {
            CCTKREDPARM *redCfg = &cctkStreamInfo->audio.codec[i].parm.redCfg;
            int k;

            if(redCfg->uNumCodec == 0)
            {
               /* RED accepts any codec - use the primary codec and default redundancy level */
               redCfg->uNumCodec = getRedundancyLevel( uPhy ) + 1;
               redCfg->eCodec[0] = cctkStreamInfo->audio.codec[(i == 0) ? 1 : 0].eType;
            }
            else
            {
               /* Check redundancy info - if not all the same codec, set to default */
               for(k = 1; k < redCfg->uNumCodec; k++)
               {
                  CMINTFLOG_INFO(( "no support for multiple codecs - using default" ));
                  if(redCfg->eCodec[k] != redCfg->eCodec[0])
                  {
                     redCfg->uNumCodec = getRedundancyLevel( uPhy ) + 1;
                     break;
                  }
               }
            }

            /* rfc2198Type contains the primary and secondary encoder type
             * opt1 contains the 2198 redundancy level
             * opt2 contains the 2198 codec type. */
            vrgCnxList->codecs[j].options.rfc2198Type = (CODEC_TYPE) mapItem( redCfg->eCodec[0], cctkCodecMap, CM_TO_VRG );
            vrgCnxList->codecs[j].options.opt1 = redCfg->uNumCodec ? redCfg->uNumCodec - 1 : 0;
            for(k = 0; k < cctkStreamInfo->audio.uNumCodec; k++)
            {
               if(cctkStreamInfo->audio.codec[k].eType == redCfg->eCodec[0])
               {
                  vrgCnxList->codecs[j].options.opt2 = cctkStreamInfo->audio.codec[k].uRtpCode;
               }
            }

            CMINTFLOG_DEBUG(( "2198 red level %u, codec %u (pt %u)",
               vrgCnxList->codecs[j].options.opt1,
               vrgCnxList->codecs[j].options.rfc2198Type,
               vrgCnxList->codecs[j].options.opt2 ));
         }
         break;
#endif

         default:
         break;
      }

      CMINTFLOG_DEBUG(( "CCTK codec %d VRG codec %d", cctkStreamInfo->audio.codec[i].eType, vrgCnxList->codecs[j].type ));

      if( vrgCnxList->codecs[j].type == CODEC_MAX_TYPES || vrgCnxList->codecs[j].type == CMGR_INVALID_HANDLE )
      {
         CMINTFLOG_ERROR(( "CCTK codec %d not mapped to VRG codec.", cctkStreamInfo->audio.codec[i].eType ));
         vrgCnxList->codecs[j].type = CODEC_MAX_TYPES; /* Ignore this codec */
         vrgCnxList->numCodecs--; /* Decrease the number of reported codecs */
      }
      else
      {
         j++;
      }
   }
}

/***************************************************************************
** FUNCTION:   mapStreamConfig
**
** PURPOSE:    Map stream configuration between Call Manager stream structs
**             and endpoint connection structs.
**
** PARAMETERS: eptCnxParam   - pointer to the endpoint connection params
**             cmMediaInfo   - pointer to the cctk media info struct
**
** RETURNS:    nothing.
**
** NOTE:
***************************************************************************/
static void mapStreamConfig( EPZCNXPARAM* eptCnxParam, CMGRMEDINFO* cmMediaInfo )
{
   int i;
   CODECCNXPARMLIST *eptCnxParmList = &(eptCnxParam->cnxParmList);

   /* Handle special codec parameters here. */
   for( i = 0; i < cmMediaInfo->media.ingress.audio.uNumCodec; i++ )
   {
      if( cmMediaInfo->media.ingress.audio.codec[i].eType == eCCTKCODEC_AMRWB ||
          cmMediaInfo->media.ingress.audio.codec[i].eType == eCCTKCODEC_GSMAMR )
      {
         /* Set the mode set, octet-alignment, etc. */
         eptCnxParam->amrConfig.modeSet =
            cmMediaInfo->media.ingress.audio.codec[i].parm.amrCfg.uModeSet;
         eptCnxParam->amrConfig.modeChangeNeighbor =
            ( cmMediaInfo->media.ingress.audio.codec[i].parm.amrCfg.bModeChangeNeighbor == eCCTKAMR_YES )
            ? BOS_TRUE : BOS_FALSE;
         eptCnxParam->amrConfig.modeChangePeriod =
            ( cmMediaInfo->media.ingress.audio.codec[i].parm.amrCfg.bModeChangePeriod == eCCTKAMR_YES )
            ? BOS_TRUE : BOS_FALSE;

         /* Calculate the red and ptime based on the passed maxred and ptime parameters */
         eptCnxParam->amrConfig.ptime =
            cmMediaInfo->media.ingress.audio.codec[i].uPtime;
         eptCnxParam->amrConfig.red =
            cmMediaInfo->media.ingress.audio.codec[i].parm.amrCfg.uMaxRed;

         /* If our AMR codec is first in the list and ptime is set to something
          * higher, make sure to reset to 20 */
         if( (eptCnxParmList->recv.codecs[0].type >= CODEC_AMRWB_66 &&
              eptCnxParmList->recv.codecs[0].type <= CODEC_AMRWB_OA_2385) ||
             (eptCnxParmList->recv.codecs[0].type >= CODEC_GSMAMR_12K &&
              eptCnxParmList->recv.codecs[0].type <= CODEC_GSMAMR_OA_475) ||
             eptCnxParmList->recv.codecs[0].type == CODEC_GSMEFR )
         {
            eptCnxParmList->recv.period[0] = CODEC_PTIME_20;
         }
         if( (eptCnxParmList->send.codecs[0].type >= CODEC_AMRWB_66 &&
              eptCnxParmList->send.codecs[0].type <= CODEC_AMRWB_OA_2385) ||
             (eptCnxParmList->send.codecs[0].type >= CODEC_GSMAMR_12K &&
              eptCnxParmList->send.codecs[0].type <= CODEC_GSMAMR_OA_475) ||
             eptCnxParmList->send.codecs[0].type == CODEC_GSMEFR )
         {
            eptCnxParmList->send.period[0] = CODEC_PTIME_20;
         }
         break;
      }
   }
}

/***************************************************************************
** FUNCTION:   getStrFromId
**
** PURPOSE:    Get the string representation from the item id text map
**
** PARAMETERS: itemId   - the event/signal/item id.
**             map      - the CMTEXTMAP to use
**
** RETURNS:    string representation of item on success, NULL otherwise.
**
** NOTE:
***************************************************************************/
static char* getStrFromId( BOS_UINT32 itemId, CMTEXTMAP map[] )
{
   int i = 0;
   char* retStr = NULL;

   BOS_ASSERT(map);
   while( map[i].uId != CMGR_INVALID_HANDLE )
   {
      if( map[i].uId == itemId )
      {
         retStr = ( char * )map[i].sId;
         break;
      }
      i++;
   }

   return retStr;
}

/***************************************************************************
** FUNCTION:   getIdFromStr
**
** PURPOSE:    Get the item id using the string representation map
**
** PARAMETERS: itemStr  - the string representation of event/signal/item id.
**             map      - the CMTEXTMAP to use
**
** RETURNS:    item Id, CMGR_INVALID_HANDLE otherwise.
**
** NOTE:
***************************************************************************/
static BOS_UINT32 getIdFromStr( char* itemStr, CMTEXTMAP map[] )
{
   int i = 0;
   BOS_UINT32 retId = CMGR_INVALID_HANDLE;

   BOS_ASSERT(map);
   while( map[i].uId != CMGR_INVALID_HANDLE )
   {
      if( strcmp(map[i].sId,itemStr) == 0 )
      {
         retId = map[i].uId;
         break;
      }
      i++;
   }

   return retId;
}

/***************************************************************************
** FUNCTION:   getCctkTraceGroup
**
** PURPOSE:    Get the trace group from the trace group string
**
** PARAMETERS: traceGroupStr  - the string representation of event/signal/item id.
**
**
** RETURNS:    item Id, CMGR_INVALID_HANDLE otherwise.
**
** NOTE: Tracegroup string can contain multiple groups separated by "|"
***************************************************************************/
static BOS_UINT32 getCctkTraceGroup( char* traceGroupStr )
{
   BOS_UINT32 compiledTraceGroup = 0;
   BOS_UINT32 i=0;

   /* Loop through entire tracegroup map */
   while( cmCctkTraceGrpMap[i].uId != CMGR_INVALID_HANDLE )
   {
      /* Check if specific tracegroup is present in the traceGroup string */
      if( strstr( traceGroupStr,cmCctkTraceGrpMap[i].sId ) )
      {
         compiledTraceGroup |= cmCctkTraceGrpMap[i].uId;
      }

      i++;
   }

   if( !compiledTraceGroup )
   {
      compiledTraceGroup = CCTK_TRACEGRP_NONE;
   }

   return compiledTraceGroup;
}

/***************************************************************************
** FUNCTION:   getAmrPrefRate
**
** PURPOSE:    Get the preferred rate of the AMR call
**
** PARAMETERS: uPhy - phy interface in question (unused in TR-104v2)
**             bWideband - whether widenabd AMR is used or not
**             bOctetAlign - whether the codec is octet-aligned
**             uModeSet - modeset parameter to select the highest rate supported by the modeset 
**
** RETURNS:    item Id, CMGR_INVALID_HANDLE otherwise.
**
** NOTE:       Picks the highest supported rate in the mode set
**             
***************************************************************************/
static CODEC_TYPE getAmrPrefRate( BOS_UINT32 uPhy, BOS_BOOL bWideband, BOS_BOOL bOctetAlign, BOS_UINT32 uModeSet )
{
   int i, j;
   int vpInst, netInst;
   char tempObj[1024] = {0};
   char *pToken = NULL, *pLast = NULL;
   char delim[2] = ",";
   char szPrefix[] = "X_BROADCOM_COM_";
   DAL_VOICE_PARMS parms = { 0 };
   CmsRet ret = CMSRET_SUCCESS;
   CMAMRMAP* amrModeList = (bWideband ? amrWbModeList : amrNbModeList);
   CODEC_TYPE amrType = CODEC_NULL;

   if( getFirstActiveSipNetworkInstForFirstVp( &vpInst, &netInst) != CMSRET_SUCCESS )
   {
      CMINTFLOG_ERROR(( "Unable to find network in MDM" ));
      return 0;
   }

   parms.op[0] = vpInst;
   parms.op[1] = netInst;

   /* Mode set of 0 means all modes are acceptable */
   if(uModeSet == 0)
   {
      uModeSet = (bWideband ? 0x1FF : 0xFF);
   }

   /* First we try to find the preferred rate from our list of codecs and match
    * against the mode set. If it matches, we use that as the codec. */
   memset(tempObj, 0, sizeof(tempObj));

   voiceCmsAcquireLock();
   /* Get the list of codecs to check AMR config options */
   ret = dalVoice_GetSipNetworkCodecList( &parms, tempObj, sizeof(tempObj) );
   if( ret != CMSRET_SUCCESS || !strlen(tempObj) )
   {
      /* Release Lock */
      voiceCmsReleaseLock();

      CMINTFLOG_ERROR(( "Unable to find codec list. Returning default AMR codec" ));
      if (bWideband)
      {
         return CODEC_AMRWB_2385;
      }
      else
      {
         return CODEC_GSMAMR_12K;
      }
   }
   voiceCmsReleaseLock();

   pToken = strtok_r( tempObj, delim, &pLast );
   while( pToken != NULL )
   {
      BOS_BOOL bMatched = BOS_FALSE;

      if( strstr( pToken, szPrefix ) != NULL )
      {
         pToken = (char*)(pToken + strlen(szPrefix));
      }
      /* Search through the codec-list map */
      for( i = 0; cmCodecNameList[i].uId != CMGR_INVALID_HANDLE; i++ )
      {
         if( !strcmp( pToken, (char*)cmCodecNameList[i].sId ) )
         {
            if( ( bWideband &&
                  cmCodecNameList[i].uId >= CODEC_AMRWB_66 &&
                  cmCodecNameList[i].uId <= CODEC_AMRWB_OA_2385 ) ||
                ( !bWideband &&
                  cmCodecNameList[i].uId >= CODEC_GSMAMR_12K &&
                  cmCodecNameList[i].uId <= CODEC_GSMAMR_OA_475 ) )
            {
               bMatched = BOS_TRUE;
               /* Switch to the right mode as required */
               for(j = 0; amrModeList[j].eCodec != CMGR_INVALID_HANDLE; j++)
               {
                  if(amrModeList[j].eCodecOA == cmCodecNameList[i].uId ||
                     amrModeList[j].eCodec   == cmCodecNameList[i].uId)
                  {
                     if( (1 << amrModeList[j].uMode) & uModeSet )
                     {
                        return (bOctetAlign ? amrModeList[j].eCodecOA : amrModeList[j].eCodec);
                     }
                     break;
                  }
               }
            }
            break;
         }
      }
      if( bMatched )
      {
         break;
      }
      pToken = strtok_r( NULL, delim, &pLast );
   }

   /* Select the highest rate mode in the modeset */
   for( unsigned int i = 0; amrModeList[i].eCodec != CMGR_INVALID_HANDLE; i++ )
   {
      if( (1 << amrModeList[i].uMode) & uModeSet )
      {
         /* Use octet-aligned codec if required */
         amrType = (bOctetAlign ? amrModeList[i].eCodecOA : amrModeList[i].eCodec);
      }
   }

   return amrType;
}

#ifdef CCTKCFG_RED
/***************************************************************************
** FUNCTION:   getRedundancyLevel
**
** PURPOSE:    Get the preferred redundancy level
**
** PARAMETERS: uPhy - physical endpoint id
**
** RETURNS:    Preferred redundancy level, 0 indicates no redundancy
**
***************************************************************************/
static int getRedundancyLevel( BOS_UINT32 uPhy )
{
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, netInst; /* Maps CM<->MDM lines */
   char tempObj[MAX_STR] = {0};
   CmsRet  ret;
 
   /* We only support a single user agent port at at time for our entire *
    * implementation therefore just get it from the first active sip network */
   if( getFirstActiveSipNetworkInstForFirstVp( &vpInst, &netInst) != CMSRET_SUCCESS )
   {
      CMINTFLOG_ERROR(( "Unable to find network in MDM" ));
      return 0;
   }

   parms.op[0] = vpInst;
   parms.op[1] = netInst;

   voiceCmsAcquireLock();
   ret = dalVoice_GetSipNetworkVoipProfileAssoc(&parms);
   voiceCmsReleaseLock();
   if( ret != CMSRET_SUCCESS)
   {
      CMINTFLOG_ERROR(( "Unable to find voip profile in MDM" ));
      return 0;
   }
   else
   {  
      parms.op[1] = parms.op[2];
   }

   voiceCmsAcquireLock();
   ret = dalVoice_GetRedOptionString(&parms, tempObj, MAX_STR);
   voiceCmsReleaseLock();
   
   if( ret != CMSRET_SUCCESS)
   {
      CMINTFLOG_ERROR(( "error getting redundancy for profile %d", parms.op[1] ));
   }

   CMINTFLOG_DEBUG(( "red option %s in MDM", tempObj ));

   return atoi(tempObj);
}
#endif

/*****************************************************************************
**  FUNCTION:   cmCfgInitialize
**
**  PURPOSE:    Initializes all configuration before starting Call Manager
**
**  PARAMETERS: pointer to CMGR main configuration block.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgInitialize( CMGRCFGBLK * pCmCfg)
{
   unsigned int numEndpts;

   /* Get the number of endpoints from boardHal */
   numEndpts = vrgEndptGetNumEndpoints();
   if(numEndpts == 0)
   {
      CMINTFLOG_ERROR(( "vrgEndptGetNumEndpoints() returned %u", numEndpts ));
   }

   /* Setup cmCfg with the appropriate function pointers */
   pCmCfg->cmgrEptCtlCb = &cmEndpointCtlCb; /* Endpoint control callback */
   pCmCfg->cmgrEvtCb = &cmEventCb; /* Call Manager event publication callback */
   pCmCfg->cmgrProvCb = &cmProvCb; /* Provisioning callback */
   pCmCfg->cmgrSesCtlCb = &cmSesCtlCb; /* Session control callback */
#if CMGRCFG_ANNOUNCEMENT
   pCmCfg->cmgrAnnCb = NULL;
#endif
#if CMGRCFG_FIREWALL_CONTROL
   pCmCfg->cmgrFwCb = &cmFirewallCb; /* Firewall control callback */
#endif
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetUser
**
**  PURPOSE:    Initializes a user configuration and adds it to the end of the
**              users linked list.
**
**  PARAMETERS: index  - used to determine which user to return.
**
**  RETURNS:    Nothing.
**
**  NOTE:       This function allocates all dynamic memory inside the user's
**              configuration object. When removing the user, make sure to
**              properly free this memory.
**
******************************************************************************/
static CFGSIPUSERCFG* cmCfgGetUser( char* index )
{
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, clientInst, netInst =0, voipInst=0, cmLine; /* Maps CM<->MDM lines */
   int ep = 0;
   char tempObj[MAX_STR] = {0};
   unsigned int i;
   BOS_BOOL bIsPktcblMode = voiceUtilIsPktcblMode();
   CFGSIPCCTKROUTINGTABLE* pRoutingTable = NULL;
   CFGSIPUSERENDPNTMAP*    pCurrentEndpt = NULL;
   CFGSIPUSERENDPNTMAP*    pStartEndpt = NULL;
   CFGSIPUSERCFG* user;

   CmsRet   ret;
   BOS_UINT32  fxoTerm;

   if( index == NULL || strlen( index ) == 0 )
   {
      CMINTFLOG_ERROR(( "index is NULL or no index" ));
      return NULL;
   }

   /* Find the sip client */
   dispMapUserIdToSipClient( index, &vpInst, &clientInst );
   if( vpInst == CMGR_INVALID_HANDLE || clientInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to locate CCTK user %s in MDM", index ));
      return NULL;
   }
   else
   {
      voiceCmsAcquireLock();
      dalVoice_mapSipClientInstToNum ( vpInst, clientInst, &cmLine );
      voiceCmsReleaseLock();
      parms.op[0] = vpInst;
      parms.op[1] = clientInst;
   }

   /* Allocate space for the user */
   user = cm_alloc( sizeof( CFGSIPUSERCFG ) );
   if ( user == NULL )
   {
      CMINTFLOG_ERROR(( "Unable to allocate CFGSIPUSERCFG memory, index=[%s]", index ));
      return NULL;
   }

   /* Allocate all dynamic memory for the user */
   user->pcUserId = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   user->pcDisplayInfo = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   user->pDomainList = (CFGSIPUSERDOMAINLIST*)cm_alloc( sizeof( CFGSIPUSERDOMAINLIST ) );
   user->pDomainList->pcDomain = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof (BOS_UINT8 ) );
   user->Act.pcAdminStatInfo = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   user->Act.pcOperStatInfo = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   user->pcPrivId = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   user->credentials.pCredVal = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   user->pcActiveDomain = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   user->pEndPntMap = NULL;

   /* Setup default values for the user */
   user->sUserType = CFG_SIP_USER_TYPE_USERNAME;
   user->Act.bCfgStatus = BOS_TRUE;
   user->pDomainList->uDomainID = 0;
   snprintf( (char*)user->pcDisplayInfo, MAX_STR, "%s", index );
   snprintf( (char*)user->pcUserId, MAX_STR, "%s", index );

   user->bUserIdFromTempInfo = voiceUtilIsComcastMode();

   user->pNext = NULL;

   user->uIMPUIndex = cmLine;

   pRoutingTable = dispGetRoutingTable();

   if ( pRoutingTable )
   {
      for (i = 0; i < pRoutingTable->uLength; i++)
      {
         CMINTFLOG_DEBUG(( "Routing table entry %d, uLine %d, Terminal %d, total length %d", i,
             pRoutingTable->pLineAssocTable[i].uLine, pRoutingTable->pLineAssocTable[i].uTerminal, pRoutingTable->uLength ));
         if (pRoutingTable->pLineAssocTable[i].uLine == cmLine)
         {
            if (!pStartEndpt)
            {
               /* First entry in the endpoint linked list */
               pStartEndpt = (CFGSIPUSERENDPNTMAP*)cm_alloc( sizeof( CFGSIPUSERENDPNTMAP ) );
               pStartEndpt->bIn = BOS_TRUE;
               pStartEndpt->bOut = BOS_TRUE;
               pStartEndpt->sEndpntNum = pRoutingTable->pLineAssocTable[i].uTerminal;
               pStartEndpt->pNext = NULL;
               user->pEndPntMap = pStartEndpt;
               pCurrentEndpt = pStartEndpt;
            }
            else
            {
               /* At least one entry already exists, need to allocate next one */
               pCurrentEndpt->pNext = (CFGSIPUSERENDPNTMAP*)cm_alloc( sizeof( CFGSIPUSERENDPNTMAP ) );
               pCurrentEndpt = pCurrentEndpt->pNext;
               pCurrentEndpt->bIn = BOS_TRUE;
               pCurrentEndpt->bOut = BOS_TRUE;
               pCurrentEndpt->sEndpntNum = pRoutingTable->pLineAssocTable[i].uTerminal;
               pCurrentEndpt->pNext = NULL;
            }
         }
      }

      /* special case for PSTN line
      ** we need map PSTN line to SIP account,
      ** although in tr104v2 model, PSTN line
      ** should not related to sip */
      /* alway map PSTN line to first SIP line */
      fxoTerm = dispGetFxoTerm();
      if( fxoTerm != DISPATCH_INVALID && cmLine == 0 )
      {
         CMINTFLOG_INFO(( "map PSTN term (%d) to cmLine (%d)", fxoTerm, cmLine ));
         pCurrentEndpt->pNext = (CFGSIPUSERENDPNTMAP*)cm_alloc( sizeof( CFGSIPUSERENDPNTMAP ) );
         pCurrentEndpt = pCurrentEndpt->pNext;
         pCurrentEndpt->bIn = BOS_TRUE;
         pCurrentEndpt->bOut = BOS_TRUE;
         pCurrentEndpt->sEndpntNum = fxoTerm;
         pCurrentEndpt->pNext = NULL;
      }

      dispDelRoutingTable(pRoutingTable);
   }

   /* Setup default values for the user */
   user->uActiveDomain = cmLine; /* domain ID == endpoint # for now. */

   memset(tempObj, 0, MAX_STR);

   /* Aquire Lock */
   voiceCmsAcquireLock();
   dalVoice_GetVlEnable( &parms, tempObj, MAX_STR );

   if( !convertStringToBool( tempObj ) )
   {
      /* User is disabled */
      CMINTFLOG_DEBUG(( "user %s disabled in MDM", index ));
      user->Act.bCfgStatus = BOS_FALSE;
   }
   else
   {
      /* User is enabled */
      user->Act.bCfgStatus = BOS_TRUE;
   }

   memset(tempObj, 0, MAX_STR);
   dalVoice_GetVlSipURIUser( &parms, (char*)tempObj, MAX_STR ); /* Extension */
   if( strlen(tempObj) > 0 )
   {
      snprintf( (char*)user->pcUserId, MAX_STR, "%s", tempObj );
   }
   else
   {
      CMINTFLOG_ERROR(( "Unable to get SIP URI! Defaulting to Physical Id" ));
      snprintf( (char*)user->pcUserId, MAX_STR, "%d", ep );
   }

   memset(tempObj, 0, MAX_STR);
   dalVoice_GetVlCFCallerIDName( &parms, tempObj, MAX_STR ); /* Display Name */
   if( strlen(tempObj) > 0 )
   {
      snprintf( (char*)user->pcDisplayInfo, MAX_STR, "%s", tempObj );
   }
   else
   {
      /* If there is no display name, use the user id */
      snprintf( (char*)user->pcDisplayInfo, MAX_STR, "%s", (char*)user->pcUserId );
   }

   /* Copy AuthUserName and AuthPassword from MDM. */
   memset(tempObj, 0, MAX_STR);
   dalVoice_GetVlSipAuthUserName( &parms, tempObj, MAX_STR ); /* AuthUserName */
   snprintf( (char*)user->pcPrivId, MAX_STR, "%s", tempObj );

   memset(tempObj, 0, MAX_STR);
   user->credentials.CredType = CFG_SIP_USER_CRED_TYPE_PASSWORD;
   dalVoice_GetVlSipAuthPassword( &parms, tempObj, MAX_STR ); /* AuthPassword */
   snprintf( (char*)user->credentials.pCredVal, MAX_STR, "%s", tempObj );

#ifdef BRCM_PKTCBL_SUPPORT
   /* It is possible that the TLV provisioning file contains auth name (IMPI) and
    * auth password.  The priority is to use the TLV file first.  If MDM has not
    * been populated with a auth user/password yet, then generate it if configured
    * to do so inside function voicePktcblGenerateSIPCredentials().
    */
   if ( user->pcPrivId[0] == 0
       && user->credentials.pCredVal[0] == 0 )
   {
      voiceCmsReleaseLock();
      voicePktcblGenerateSIPCredentials( index,
                                         (char*)user->pcPrivId,
                                         MAX_STR,
                                         (char*)user->credentials.pCredVal,
                                         MAX_STR );
      voiceCmsAcquireLock();
   }
#endif /* BRCM_PKTCBL_SUPPORT */

   memset(tempObj, 0, MAX_STR);
   dalVoice_GetMultiUserMode( &parms, tempObj, MAX_STR ); /* Multi-user mode */
   user->bMultiUserMode = convertStringToBool( tempObj );

   /* 
    * Silence suppression parameter comes from a global VoiceService.{i}.SIP object location.
    *  There is no reason for storing it on a per-client basis, as it's usually configured device-wide
    *  in all known scenarios
    */
   memset(tempObj, 0, MAX_STR);
   dalVoice_GetSilenceSuppression( &parms, tempObj, MAX_STR );
   if( !strcmp( tempObj, MDMVS_OFF ) )
   {
      user->eSilSupp = CFG_SILENCE_SUPP_OFF;
   }
   else if( !strcmp( tempObj, MDMVS_ON ) )
   {
      user->eSilSupp = CFG_SILENCE_SUPP_ON;
   }
   else
   {
      user->eSilSupp = CFG_SILENCE_SUPP_NO_SDP;
   }

   memset( tempObj, 0, sizeof(tempObj) );
   ret = dalVoice_GetInitRegDelay( &parms, tempObj, sizeof(tempObj) );
   user->uInitRegDelay = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                           ? atoi( tempObj ) * CMGR_MSEC_2_SEC_DIVIDER
                           : 0 );

   if ( bIsPktcblMode == BOS_FALSE )
   {
      /* In non-PKTCBL mode, we use SIP client's registration retry min and max timers */
      memset( tempObj, 0, sizeof(tempObj) );
      ret = dalVoice_GetRegRetryTimerMin( &parms, tempObj, sizeof(tempObj) );
      user->uRegRetryTimerMin = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                                  ? atoi( tempObj ) * CMGR_MSEC_2_SEC_DIVIDER
                                  : 0 );

      memset( tempObj, 0, sizeof(tempObj) );
      ret = dalVoice_GetRegRetryTimerMax( &parms, tempObj, sizeof(tempObj) );
      user->uRegRetryTimerMax = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                                  ? atoi( tempObj ) * CMGR_MSEC_2_SEC_DIVIDER
                                  : 0 );
   }

   ret = dalVoice_GetSipClientNetworkAssoc( &parms );
   if( ret == CMSRET_SUCCESS){
      netInst = parms.op[2];
      parms.op[2] = 0;  /* clean op[2] */
   }

   parms.op[1] = netInst;
   ret = dalVoice_GetSipNetworkVoipProfileAssoc( &parms );
   if( ret == CMSRET_SUCCESS){
      voipInst = parms.op[2];
      parms.op[2] = 0;  /* clean op[2] */
   }

   if ( bIsPktcblMode == BOS_TRUE )
   {
      /*  
       * In PKTCBL mode, we use the PCSCFMaxTime and PCSCFBaseTimeAllFailed timers as min and max 
       *  registration backoff timers. We use AllFailed timer as minimum because we support only 1 flow per
       *  destination, so a failure of that flow translates into a failure of all flows. Hence the usage of AllFailed as 
       *  minimum backoff timer which is used for RFC5626 calculation of lower bound for registration backoff.
       *
       * PCSCFBaseTimeAllNotFailed timer is thus unused.
       */ 
      memset(tempObj, 0, sizeof(tempObj));
      ret = dalVoice_GetPCSCFMaxTime( &parms, tempObj, sizeof(tempObj) );
      user->uRegRetryTimerMax = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                          ? atoi( tempObj ) * CMGR_MSEC_2_SEC_DIVIDER
                          : 0 );

      memset(tempObj, 0, sizeof(tempObj));
      ret = dalVoice_GetPCSCFBaseTimeAllFailed( &parms, tempObj, sizeof(tempObj) );
      user->uRegRetryTimerMin = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                                    ? atoi( tempObj ) * CMGR_MSEC_2_SEC_DIVIDER
                                    : 0 );
   }

   /* sip network related parameters */
   memset(tempObj, 0, MAX_STR);
   dalVoice_GetSipTransportString( &parms, tempObj, MAX_STR );

   if( !strcmp( tempObj, MDMVS_TLS ) )
   {
      user->bSigSecurity = BOS_TRUE;
   }
   else
   {
      user->bSigSecurity = BOS_FALSE;
   }

   memset(tempObj, 0, MAX_STR);
   dalVoice_GetSipUriForTls( &parms, tempObj, MAX_STR );
   user->bUseSipUriForTls = convertStringToBool(tempObj);

   BOS_BOOL imsMode = BOS_FALSE;
   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetSipMode( &parms, (char*)tempObj, sizeof(tempObj) );
   if( strlen( tempObj ) && !strcmp( tempObj, MDMVS_IMS ) )
   {
      imsMode = BOS_TRUE;
   }

   memset( tempObj, 0, sizeof(tempObj) );
   if ( imsMode )
   {
      dalVoice_GetSipUserAgentDomain( &parms, (char*)tempObj, sizeof(tempObj) );
   }
   else
   {
      /* Sip registrar is used to index with the PCSCF domain */
      dalVoice_GetSipRegistrarServer( &parms, (char*)tempObj, sizeof(tempObj) );
   }

   if( !strlen( tempObj ) )
   {
      /* If there is no registrar, copy a blank one */
      snprintf( tempObj, sizeof(tempObj), "%s", ZERO_IP_ADDRESS );
   }
   snprintf( (char*)user->pcActiveDomain, MAX_STR, "%s", tempObj );
   snprintf( (char*)user->pDomainList->pcDomain, MAX_STR, "%s", tempObj );
   user->pDomainList->pNext = NULL;

   memset(tempObj, 0, MAX_STR);
   /* If the VoiceLineSipURI does not contain a domain name */
   if( ( strchr( (char*)user->pcUserId, '@' ) == NULL ) && ( strlen( (char*)user->pcUserId ) + 1 < MAX_STR ) )
   {
      char* tempAt = (char*)(user->pcUserId + strlen( (char*)user->pcUserId )); /* Get to the end of pcUserId */
      *(tempAt++) = '@';
      *tempAt = '\0';
      dalVoice_GetSipUserAgentDomain( &parms, tempObj, MAX_STR ); /* SIP Active domain */
      /* If no active domain, use the proxy. If no proxy, use bound IP */
      if( !strlen( tempObj ) )
      {
         memset(tempObj, 0, MAX_STR);
         dalVoice_GetSipProxyServer( &parms, tempObj, MAX_STR );
         if( !strlen( tempObj ) || !strcmp( tempObj, ZERO_IP_ADDRESS ) )
         {
            dalVoice_GetBoundIPAddr( &parms, tempObj, MAX_STR );
         }
      }
      snprintf( tempAt, (MAX_STR - strlen( (char*)user->pcUserId )), "%s", tempObj ); /* Copy the domain in */
   }

   /* end of sip network related parameters */

   /* voip profile parameters */
   parms.op[0] = vpInst;
   parms.op[1] = voipInst;
   memset(tempObj, 0, MAX_STR);
   CMINTFLOG_DEBUG(( "get srtp option in the vp (%d) voip profile (%d)", vpInst, voipInst ));
   dalVoice_GetSrtpOption( &parms, tempObj, MAX_STR );
   i = 0;
   while (cmSrtpMap[i].dalSrtpPref != atoi(tempObj) && cmSrtpMap[i].dalSrtpPref != DAL_VOICE_SRTP_MAX)
   {
      i++;
   }

   if (cmSrtpMap[i].dalSrtpPref == DAL_VOICE_SRTP_MAX)
   {
      user->eSrtpPref = CFG_SIP_SRTP_DISABLED;
   }
   else
   {
      user->eSrtpPref = cmSrtpMap[i].cctkSrtpPref;
   }
   /* voip profile parameters */

   /* Release Lock */
   voiceCmsReleaseLock();

   return user;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelUser
**
**  PURPOSE:    Deletes a user configuration.
**
**  PARAMETERS: ptr  - pointer to the user cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelUser( void* ptr )
{
   CFGSIPUSERCFG* user = ptr;
   CFGSIPUSERENDPNTMAP* epMap;
   BOS_ASSERT( ptr );

   cm_free( user->pcUserId );
   cm_free( user->pcDisplayInfo );
   cm_free( user->pDomainList->pcDomain );
   cm_free( user->pDomainList );
   cm_free( user->Act.pcAdminStatInfo );
   cm_free( user->Act.pcOperStatInfo );
   cm_free( user->pcPrivId );
   cm_free( user->credentials.pCredVal );
   cm_free( user->pcActiveDomain );

   /* Clear all endpoint maps */
   epMap = user->pEndPntMap;
   while( epMap )
   {
      CFGSIPUSERENDPNTMAP* epMapTemp = epMap->pNext;
      cm_free( epMap );
      epMap = epMapTemp;
   }

   /* Recursively remove each user */
   if( user->pNext != NULL )
   {
      cmCfgDelUser( (void*)user->pNext );
   }

   cm_free( ptr );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetLine
**
**  PURPOSE:    Gets the endpoint line configuration.
**
**  PARAMETERS: endpoint index
**
**  RETURNS:    Line configuration
**
**  NOTE:       Nothing.
**
******************************************************************************/
static CFGEPTLINECFG* cmCfgGetLine( int index )
{
   CFGEPTLINECFG* line;
   BOS_UINT32 uTerminal = index;
   int numFxs = 0;

   /* Allocate structure */
   line = cm_alloc( sizeof( CFGEPTLINECFG ) );

   /* Set non-zero defaults */
   line->uFaxWaitTime = 10000;
   line->sAnalogAlarmCfgState = CFG_EPT_ANALOG_ALARM_CFG_NONE;
   line->eTermType = ((mapTermNumToTermType( uTerminal ) == TERMTYPE_FXO ) ? CFG_SIP_USER_LINE : CFG_SIP_USER_TERMINAL );
   line->bFaxOnly = BOS_FALSE;
   line->bOverrideCodec = BOS_FALSE;

   voiceCmsAcquireLock();
   dalVoice_GetNumPhysFxsEndpt( &numFxs );
   voiceCmsReleaseLock();
   if (0 <= index && index < numFxs)
   {
      DAL_VOICE_PARMS parms = { 0 }; /* Used for dal functions */
      int vpInst = 0, fxsInst = 0;
      char tempObj[MAX_STR] = { 0 };
      CmsRet ret;

      /* Configure dal argument */
      voiceCmsAcquireLock();
      dalVoice_mapSpNumToVpInst( 0, &vpInst );
      parms.op[0] = vpInst;
      parms.op[1] = index;
      ret = dalVoice_mapPotsFxsNumToInst( &parms, &fxsInst );
      parms.op[1] = fxsInst;
      voiceCmsReleaseLock();

      /* Fill with configured parameters */
      memset(tempObj, 0, sizeof(tempObj));
      voiceCmsAcquireLock();
      ret = dalVoice_GetEndPntDtmfMinPlayout(&parms, tempObj, sizeof(tempObj));
      voiceCmsReleaseLock();
      line->uDtmfMinPlayout = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                                ? atoi( tempObj ) * CMGR_MSEC_2_SEC_DIVIDER
                                : 0 );

      memset(tempObj, 0, sizeof(tempObj));
      voiceCmsAcquireLock();
      ret = dalVoice_GetEndPntFaxDetection(&parms, tempObj, sizeof(tempObj));
      voiceCmsReleaseLock();
      line->bFaxDetection = convertStringToBool( tempObj );

      memset(tempObj, 0, sizeof(tempObj));
      voiceCmsAcquireLock();
      ret = dalVoice_GetEndPntQosPreconditions(&parms, tempObj, sizeof(tempObj));
      voiceCmsReleaseLock();
      line->sQosPreconditions = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                                  ? atoi( tempObj )
                                  : 0 );
   }

   return line;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelLine
**
**  PURPOSE:    Deletes a line configuration.
**
**  PARAMETERS: ptr  - pointer to the line cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelLine( void* ptr )
{
   CFGEPTLINECFG* line = ptr;
   BOS_ASSERT( ptr );

   cm_free( line );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetPcscf
**
**  PURPOSE:    Gets a Pcscf configuration from MDM for the given client
**
**  PARAMETERS: index  - the user in question.
**
**  RETURNS:    Nothing.
**
**  NOTE:       Nothing.
**
******************************************************************************/
static CFGSIPPCSCF* cmCfgGetPcscf( char* index )
{
   int i = 0;
   CFGSIPPCSCF* pcscf = NULL;
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, clientInst;
   char tempObj[MAX_STR] = {0};
   char primaryDomain[MAX_STR] = {0};
   char secondaryDomain[MAX_STR] = {0};
   BOS_BOOL bIsModeSet = BOS_FALSE;
   CmsRet ret;

   if( index == NULL || strlen( index ) == 0 )
   {
      return NULL;
   }

   /* Find the client instance and associated network */
   dispMapUserIdToSipClient( index, &vpInst, &clientInst );
   if( vpInst == CMGR_INVALID_HANDLE || clientInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to locate CCTK user %s in MDM", index ));
      return NULL;
   }
   else
   {
      parms.op[0] = vpInst;
      parms.op[1] = clientInst;
      voiceCmsAcquireLock();
      ret = dalVoice_GetSipClientNetworkAssoc(&parms);
      voiceCmsReleaseLock();
      if (ret == CMSRET_SUCCESS)
      {
         parms.op[1] = parms.op[2];
      }
      else
      {
         CMINTFLOG_ERROR(( "Unable to map client %d to network", clientInst ));
         return NULL;
      }
   }

   /* Allocate space for the configuration */
   pcscf = cm_alloc( sizeof(CFGSIPPCSCF) );

   /* Dynamically allocate memory for pcscf object */
   pcscf->pcPCSCFDomain = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   for ( i = 0; i < CFG_MAX_ADDRLST; i++ )
   {
      /* Dynamically allocate memory for the SIP domain name list */
      pcscf->domainLst.sipDomain[i].pcAddr = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

      /* Dynamically allocate memory for the SIP proxy list */
      pcscf->proxyLst.sipProxy[i].pcAddr = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

      /* Dynamically allocate memory for the outbound proxy list */
      pcscf->obProxyLst.obProxy[i].pcAddr = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

      /* Dynamically allocate memory for the SIP Registrar list */
      pcscf->registrarLst.sipRegistrar[i].pcAddr = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   }

   /* Dynamically allocate memory for the SIP realm */
   pcscf->pcRealm = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   bIsModeSet = voiceUtilIsComcastMode();

   /* Aquire Lock */
   voiceCmsAcquireLock();

   BOS_BOOL imsMode = BOS_FALSE;
   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetSipMode( &parms, (char*)tempObj, sizeof(tempObj) );
   if( strlen( tempObj ) && !strcmp( tempObj, MDMVS_IMS ) )
   {
      imsMode = BOS_TRUE;
   }

   /* Retrieve the SIP registrar address from MDM */
   memset( tempObj, 0, MAX_STR );
   dalVoice_GetPcscfConceptDomain( &parms, tempObj, sizeof(tempObj) );
   if (strlen( tempObj ))
   {
      snprintf( (char*)pcscf->pcPCSCFDomain, MAX_STR, "%s", tempObj );
   }
   else 
   {
      if ( imsMode )
      {
         dalVoice_GetSipUserAgentDomain( &parms, (char*)tempObj, sizeof(tempObj) );
      }
      else
      {
         /* Get the registrar server address */
         dalVoice_GetSipRegistrarServer( &parms, (char*)tempObj, sizeof(tempObj) );
      }
      if( strlen( tempObj ) )
      {
         snprintf( (char*)pcscf->pcPCSCFDomain, MAX_STR, "%s", tempObj );
      }
   }

   /* If no registrar is specified or registrar is 0.0.0.0, clear pcPCSCFDomain and PCSCFAddr*/
   if( !strlen( tempObj ) || !strcmp( (char*)pcscf->pcPCSCFDomain, ZERO_IP_ADDRESS ) )
   {
      pcscf->pcPCSCFDomain[0] = '\0';
      bosIpAddrCreateFromStr( ZERO_IP_ADDRESS, &pcscf->PCSCFAddr );
   }

   memset(tempObj, 0, sizeof(tempObj));
   if ( imsMode )
   {
      dalVoice_GetSipOutboundProxyPort( &parms, tempObj, sizeof(tempObj) );
   }
   else
   {
      dalVoice_GetSipRegistrarServerPort( &parms, tempObj, sizeof(tempObj) );
   }
   pcscf->uSIPPort = (BOS_UINT32)atoi( tempObj );

   /* Retrieve SIP Domain Name
   */
   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetSipUserAgentDomain( &parms, tempObj, sizeof(tempObj) );
   if ( pcscf->domainLst.sipDomain[0].pcAddr && strlen( tempObj ) )
   {
      snprintf( (char*)pcscf->domainLst.sipDomain[0].pcAddr, MAX_STR, "%s", tempObj );
   }
   pcscf->domainLst.uNum++;

   /* Retrieve SIP Proxy
   */
   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetSipProxyServer( &parms, tempObj, sizeof(tempObj) );
   if ( pcscf->proxyLst.sipProxy[0].pcAddr && strcmp( (char*)tempObj, ZERO_IP_ADDRESS ) )
   {
      snprintf( (char*)pcscf->proxyLst.sipProxy[0].pcAddr, MAX_STR, "%s", tempObj );

      memset(tempObj, 0, sizeof(tempObj));
      dalVoice_GetSipProxyServerPort( &parms, tempObj, sizeof(tempObj) );
      pcscf->proxyLst.sipProxy[0].uPort = (BOS_UINT32)atoi( tempObj );
   }
   pcscf->proxyLst.uNum++;

   /* Retrieve SIP Outbound Proxy
   */
   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetSipOutboundProxy( &parms, tempObj, sizeof(tempObj) );
   if ( pcscf->obProxyLst.obProxy[0].pcAddr && strcmp( (char*)tempObj, ZERO_IP_ADDRESS ) )
   {
      snprintf( (char*)pcscf->obProxyLst.obProxy[0].pcAddr, MAX_STR, "%s", tempObj );

      memset(tempObj, 0, sizeof(tempObj));
      dalVoice_GetSipOutboundProxyPort( &parms, tempObj, sizeof(tempObj) );
      pcscf->obProxyLst.obProxy[0].uPort = (BOS_UINT32)atoi( tempObj );

      pcscf->obProxyLst.uNum++;
   }

   /* Retrieve SIP Registrar
   */
   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetSipRegistrarServer( &parms, tempObj, sizeof(tempObj) );
   if ( pcscf->registrarLst.sipRegistrar[0].pcAddr && strcmp( (char*)tempObj, ZERO_IP_ADDRESS ) )
   {
      snprintf( (char*)pcscf->registrarLst.sipRegistrar[0].pcAddr, MAX_STR, "%s", tempObj );

      memset(tempObj, 0, sizeof(tempObj));
      dalVoice_GetSipRegistrarServerPort( &parms, tempObj, sizeof(tempObj) );
      pcscf->registrarLst.sipRegistrar[0].uPort = (BOS_UINT32)atoi( tempObj );
   }
   pcscf->registrarLst.uNum++;

   /* Get realm
   */
   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetSipRealm( &parms, tempObj, sizeof(tempObj) );
   if( strlen( tempObj ) )
   {
      snprintf( (char*)pcscf->pcRealm, MAX_STR, "%s", tempObj );
   }

   /* Set failover mode to disabled if "Enable Failover" flag is not set.
   */
   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetSipFailoverEnable( &parms, tempObj, sizeof(tempObj) );
   pcscf->bBackupRecovery = convertStringToBool( tempObj );

   if ( !pcscf->bBackupRecovery )
   {
      pcscf->uBrSvcMode = eCCTKBRSVCMODE_DISABLED;
   }
   else
   {
      /* Setup failover mode.
      */
      BOS_IP_ADDRESS obIpAddr;

      if ( ( bosIpAddrCreateFromStr( (char*)pcscf->obProxyLst.obProxy[0].pcAddr,
                                    &obIpAddr ) == BOS_STATUS_OK ) &&
            ( pcscf->obProxyLst.uNum ) )
      {
         /* Outbound proxy is an IP Address,
         ** so failover should be in external list mode.
         */
         pcscf->uBrSvcMode = eCCTKBRSVCMODE_EXTLIST;

         /* Add the configured secondary outbound proxy to the list.
         */
         if ( pcscf->obProxyLst.uNum < CFG_MAX_ADDRLST )
         {
            BOS_UINT32 uIdx = pcscf->obProxyLst.uNum;

            memset(tempObj, 0, sizeof(tempObj));
            dalVoice_GetSipSecOutboundProxyAddr( &parms, tempObj, sizeof(tempObj) );
            if ( pcscf->obProxyLst.obProxy[uIdx].pcAddr && strcmp( (char*)tempObj, ZERO_IP_ADDRESS ) )
            {
               snprintf( (char*)pcscf->obProxyLst.obProxy[uIdx].pcAddr, MAX_STR, "%s", tempObj );

               memset(tempObj, 0, sizeof(tempObj));
               dalVoice_GetSipSecOutboundProxyPort( &parms, tempObj, sizeof(tempObj) );
               pcscf->obProxyLst.obProxy[uIdx].uPort = (BOS_UINT32)atoi( tempObj );

               pcscf->obProxyLst.uNum++;
            }
         }
      }
      else
      {
         /* Outbound proxy is a FQDN, so failover should be in DNS resolution mode.
         */
         pcscf->uBrSvcMode = eCCTKBRSVCMODE_DLM;
      }

      memset(primaryDomain, 0, sizeof(primaryDomain));
      dalVoice_GetSipUserAgentDomain( &parms, primaryDomain, sizeof(primaryDomain) );

      memset(secondaryDomain, 0, sizeof(secondaryDomain));
      dalVoice_GetSipSecDomainName( &parms, secondaryDomain, sizeof(secondaryDomain) );

      if (!strlen( secondaryDomain ) && imsMode)
      {
         /* In IMS mode, use primary domain if secondary is not provisioned */
         snprintf( secondaryDomain, sizeof(secondaryDomain), "%s", primaryDomain );
      }  

      /* Add Secondary SIP Domain Name.
      */
      if ( pcscf->domainLst.uNum < CFG_MAX_ADDRLST )
      {
         BOS_UINT32 uIdx = pcscf->domainLst.uNum;

         if ( pcscf->domainLst.sipDomain[uIdx].pcAddr && imsMode )
         {
            snprintf( (char*)pcscf->domainLst.sipDomain[uIdx].pcAddr, MAX_STR, "%s", secondaryDomain );
            CMINTFLOG_INFO(( "Used domain %s as secondary domain", secondaryDomain ));
         }
         pcscf->domainLst.uNum++;
      }

      /* Add Secondary SIP Proxy.
      */
      if ( pcscf->proxyLst.uNum < CFG_MAX_ADDRLST )
      {
         BOS_UINT32 uIdx = pcscf->proxyLst.uNum;

         if (imsMode)
         {
            /* In IMS mode, use secondary domain for proxy value */
            if ( pcscf->proxyLst.sipProxy[uIdx].pcAddr)
            {
               snprintf( (char*)pcscf->proxyLst.sipProxy[uIdx].pcAddr, MAX_STR, "%s", secondaryDomain );
               CMINTFLOG_INFO(( "Used domain %s instead of secondary proxy", secondaryDomain ));
            }
         }
         else
         {
            memset(tempObj, 0, sizeof(tempObj));
            dalVoice_GetSipSecProxyAddr( &parms, tempObj, sizeof(tempObj) );
            if ( pcscf->proxyLst.sipProxy[uIdx].pcAddr && strcmp( (char*)tempObj, ZERO_IP_ADDRESS ) )
            {
               snprintf( (char*)pcscf->proxyLst.sipProxy[uIdx].pcAddr, MAX_STR, "%s", tempObj );
               memset(tempObj, 0, sizeof(tempObj));
               dalVoice_GetSipSecProxyPort( &parms, tempObj, sizeof(tempObj) );
               pcscf->proxyLst.sipProxy[uIdx].uPort = (BOS_UINT32)atoi( tempObj );
            }
         }
         pcscf->proxyLst.uNum++;
      }

      /* Add Secondary SIP Registrar.
      */
      if ( pcscf->registrarLst.uNum < CFG_MAX_ADDRLST )
      {
         BOS_UINT32 uIdx = pcscf->registrarLst.uNum;

         if (imsMode)
         {
            /* In IMS mode, use secondary domain for registrar value */
            if ( pcscf->registrarLst.sipRegistrar[uIdx].pcAddr )
            {
               snprintf( (char*)pcscf->registrarLst.sipRegistrar[uIdx].pcAddr, MAX_STR, "%s", secondaryDomain );
               CMINTFLOG_INFO(( "Used domain %s instead of secondary registrar", secondaryDomain ));
            }
         }
         else
         {
            memset(tempObj, 0, sizeof(tempObj));
            dalVoice_GetSipSecRegistrarAddr( &parms, tempObj, sizeof(tempObj) );
            if ( pcscf->registrarLst.sipRegistrar[uIdx].pcAddr && strcmp( (char*)tempObj, ZERO_IP_ADDRESS ) )
            {
               snprintf( (char*)pcscf->registrarLst.sipRegistrar[uIdx].pcAddr, MAX_STR, "%s", tempObj );
               memset(tempObj, 0, sizeof(tempObj));
               dalVoice_GetSipSecRegistrarPort( &parms, tempObj, sizeof(tempObj) );
               pcscf->registrarLst.sipRegistrar[uIdx].uPort = (BOS_UINT32)atoi( tempObj );
            }
         }
         pcscf->registrarLst.uNum++;
      }

      /* Retrieve Back-To-Primary setting.
      */
      memset(tempObj, 0, sizeof(tempObj));
      dalVoice_GetSipBackToPrimOption( &parms, tempObj, sizeof(tempObj) );
      i = 0;
      while (cmBackToPrimMap[i].backToPrimModeStr != NULL)
      {
         if (!strcmp(tempObj, cmBackToPrimMap[i].backToPrimModeStr))
         {
            break;
         }
         i++;
      }

      if (cmBackToPrimMap[i].backToPrimModeStr == NULL)
      {
         pcscf->uBackToPrimMode = eCCTKBRBACKTOPRIMMODE_DISABLED;
      }
      else
      {
         pcscf->uBackToPrimMode = cmBackToPrimMap[i].cctkModePref;
      }

      memset(tempObj, 0, sizeof(tempObj));
      ret = dalVoice_GetBackToPrimMinTmr( &parms, tempObj, sizeof(tempObj) );
      pcscf->uPrimaryRecoveryTimerMin = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                                          ? atoi( tempObj )
                                          : 0 );

      memset(tempObj, 0, sizeof(tempObj));
      ret = dalVoice_GetBackToPrimMaxTmr( &parms, tempObj, sizeof(tempObj) );
      pcscf->uPrimaryRecoveryTimerMax = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                                          ? atoi( tempObj )
                                          : 0 );
   }

   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetSipOptionsEnable( &parms, tempObj, sizeof(tempObj) );
   pcscf->bSipOptions = convertStringToBool(tempObj);

   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetSimServsXmlFeatureEnable( &parms, tempObj, sizeof(tempObj) );
   pcscf->bSimServsXml = convertStringToBool(tempObj);

   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetSipRegisterRetryInterval( &parms, tempObj, sizeof(tempObj) );
   pcscf->uRegRetryTmr = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                           ? atoi( tempObj ) * CMGR_MSEC_2_SEC_DIVIDER
                           : 0 );
   
   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetPCSCFMaxTime( &parms, tempObj, sizeof(tempObj) );
   pcscf->uMaxTime = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                       ? atoi( tempObj ) * CMGR_MSEC_2_SEC_DIVIDER
                       : 0 );

   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetPCSCFBaseTimeAllFailed( &parms, tempObj, sizeof(tempObj) );
   pcscf->uBaseTimeAllFailed = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                                 ? atoi( tempObj ) * CMGR_MSEC_2_SEC_DIVIDER
                                 : 0 );

   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetPCSCFBaseTimeAllNotFailed( &parms, tempObj, sizeof(tempObj) );
   pcscf->uBaseTimeAllNotFailed = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                                    ? atoi( tempObj ) * CMGR_MSEC_2_SEC_DIVIDER
                                    : 0 );

   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetTimerSubscriptionFailed( &parms, tempObj, sizeof(tempObj) );
   pcscf->uSubscribeRetry = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                              ? atoi( tempObj ) * CMGR_MSEC_2_SEC_DIVIDER
                              : 20 * CMGR_MSEC_2_SEC_DIVIDER );  /* Default to 20 seconds,
                                       ** as this is the same value as the reg retry timer.
                                       */

   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetSubExpTmr( &parms, tempObj, sizeof(tempObj) );
   pcscf->uSubExpTmr = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                         ? atoi( tempObj ) * CMGR_MSEC_2_SEC_DIVIDER
                         : 0 );
   if ( bIsModeSet )
   {
      /* Bounds check:
       * T1: Minimum subscription timer = 60 seconds
       * T3: Maximum subscription timer = 86400 seconds
       */
      if ( pcscf->uSubExpTmr < SUBSCRIBE_MIN_TIMER_SECS * CMGR_MSEC_2_SEC_DIVIDER )
      {
         pcscf->uSubExpTmr = SUBSCRIBE_MIN_TIMER_SECS * CMGR_MSEC_2_SEC_DIVIDER;
      }
      else if ( pcscf->uSubExpTmr > SUBSCRIBE_MAX_TIMER_SECS * CMGR_MSEC_2_SEC_DIVIDER )
      {
         pcscf->uSubExpTmr = SUBSCRIBE_MAX_TIMER_SECS * CMGR_MSEC_2_SEC_DIVIDER;
      }
   }

   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetSipTransportString( &parms, tempObj, sizeof(tempObj) );
   if ( !strcmp( tempObj, MDMVS_TLS ) )
   {
      pcscf->uSigTrans = CFG_SIG_TRANS_TLS | CFG_SIG_TRANS_TCP | CFG_SIG_TRANS_UDP;
   }
   else if ( !strcmp( tempObj, MDMVS_TCP ) )
   {
      pcscf->uSigTrans = CFG_SIG_TRANS_TCP;
   }
   else
   {
      pcscf->uSigTrans = CFG_SIG_TRANS_UDP;
   }

   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetPcscfTcpFallbackEnable( &parms, tempObj, sizeof(tempObj) );

   /* 
    * The meaning of TCP fallback enable flag as defined in PKTCBL and in Broadcom's
    *  TR-104v2 is opposite of the meaning of bIgnoreTcpFallBack flag used by CCTK
    */
   if (BOS_TRUE == convertStringToBool(tempObj))
   {
      pcscf->bIgnoreTcpFallBack = BOS_FALSE;
   }
   else
   {
      pcscf->bIgnoreTcpFallBack = BOS_TRUE;
   }

   /* Get reg retry on 403 timer */
   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetSipRegRetryOn403( &parms, tempObj, sizeof(tempObj) );
   pcscf->uRegRetryTimerOn403 = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                              ? atoi( tempObj )
                              : 0 );

   pcscf->pTargetAddrList = NULL;
   pcscf->tAddrListExpiryTime = 0;
   pcscf->uDiscoveryRetryNegativeTTL = 0;

   /* Get PCSCF Discovery state */
   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetPCSCFDiscoveryState( &parms, tempObj, sizeof(tempObj) );
   pcscf->pcscfDiscState = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                         ? atoi( tempObj )
                         : CFG_PCSCF_DISC_FAILURE );

   /* Get PCSCF Discovery min and max retry timers. */
   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetPCSCFDiscoveryRetryMin( &parms, tempObj, sizeof(tempObj) );
   pcscf->uDiscoveryRetryMin = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                         ? atoi( tempObj )
                         : 30 );
   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetPCSCFDiscoveryRetryMax( &parms, tempObj, sizeof(tempObj) );
   pcscf->uDiscoveryRetryMax = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                         ? atoi( tempObj )
                         : 1800 );

   /* Get SIP timers */

   /* Timer T1 - RTT (round trip) estimate */
   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetSipTimerT1( &parms, tempObj, sizeof(tempObj) );
   pcscf->uTimerT1 = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                       ? atoi( tempObj )
                       : 500 );

   /* Timer T2 - Maximum retransmission interval for non-INVITE requests and INVITE responses */
   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetSipTimerT2( &parms, tempObj, sizeof(tempObj) );
   pcscf->uTimerT2 = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                       ? atoi( tempObj )
                       : 4000 );

   /* Timer T4 - Maximum duration that a message can remain in the network */
   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetSipTimerT4( &parms, tempObj, sizeof(tempObj) );
   pcscf->uTimerT4 = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                       ? atoi( tempObj )
                       : 5000 );

   /* Timer B - INVITE transaction timeout timer */
   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetSipTimerB( &parms, tempObj, sizeof(tempObj) );
   pcscf->uTimerB = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                      ? atoi( tempObj )
                      : 32000 );

   /* Timer D - Wait time for response retransmissions */
   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetSipTimerD( &parms, tempObj, sizeof(tempObj) );
   pcscf->uTimerD = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                      ? atoi( tempObj )
                      : 35000 );

   /* Timer F - Non-INVITE transaction timeout timer */
   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetSipTimerF( &parms, tempObj, sizeof(tempObj) );
   pcscf->uTimerF = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                      ? atoi( tempObj )
                      : 32000 );

   /* Timer H - Wait time for ACK receipt */
   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetSipTimerH( &parms, tempObj, sizeof(tempObj) );
   pcscf->uTimerH = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                      ? atoi( tempObj )
                      : 32000 );

   /* Timer J - Wait time for retransmissions of non-INVITE requests */
   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetSipTimerJ( &parms, tempObj, sizeof(tempObj) );
   pcscf->uTimerJ = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                      ? atoi( tempObj )
                      : 32000 );

   /* Invite Expires - INVITE request "Expires:" header value in seconds */
   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetSipInviteExpires( &parms, tempObj, sizeof(tempObj) );
   pcscf->uInviteExpires = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                             ? atoi( tempObj )
                             : 0 );

   /* Release Lock */
   voiceCmsReleaseLock();

   return pcscf;
}

/*****************************************************************************
**  FUNCTION:   cmCfgSetPcscf
**
**  PURPOSE:    Sets a Pcscf configuration to MDM for the given client
**
**  PARAMETERS: pcscf - The CFGSIPPCSCF to set
**              index - the user in question.
**
**  RETURNS:    BOS_STATUS_OK if set is successful.
**              BOS_STATUS_ERR otherwise.
**
**  NOTE:       This function only sets the SIP port, and any
**              outbound proxies.  Currently only PCSCF Discovery
**              calls this function.
**
******************************************************************************/
static BOS_STATUS cmCfgSetPcscf( CFGSIPPCSCF* pcscf, char* index )
{
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst = CMGR_INVALID_HANDLE, clientInst = CMGR_INVALID_HANDLE;
   char tempObj[MAX_STR] = {0};
   CmsRet ret;

   if ( !pcscf )
   {
      return BOS_STATUS_ERR;
   }

   /* Find the client instance and associated network */
   dispMapUserIdToSipClient( index, &vpInst, &clientInst );
   if( vpInst == CMGR_INVALID_HANDLE || clientInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to locate CCTK user %s in MDM", index ));
      return BOS_STATUS_ERR;
   }
   else
   {
      parms.op[0] = vpInst;
      parms.op[1] = clientInst;
      voiceCmsAcquireLock();
      ret = dalVoice_GetSipClientNetworkAssoc(&parms);
      voiceCmsReleaseLock();
      if (ret == CMSRET_SUCCESS)
      {
         parms.op[1] = parms.op[2];
      }
      else
      {
         CMINTFLOG_ERROR(( "Unable to map client %d to network", clientInst ));
         return BOS_STATUS_ERR;
      }
   }

   /* Aquire Lock */
   voiceCmsAcquireLock();

   /* Write PCSCF Discovery state */
   memset( tempObj, 0, sizeof(tempObj) );
   snprintf( tempObj, sizeof(tempObj), "%d", pcscf->pcscfDiscState );
   dalVoice_SetPCSCFDiscoveryState( &parms, tempObj );

   /* Write SIP Port */
   memset( tempObj, 0, sizeof(tempObj) );
   snprintf( tempObj, sizeof(tempObj), "%u", pcscf->uSIPPort );
   dalVoice_SetSipOutboundProxyPort( &parms, tempObj );

   /* Write outbound proxys to MDM. */
   if ( pcscf->obProxyLst.uNum >= 1 )
   {
      if ( pcscf->obProxyLst.obProxy[0].pcAddr &&
           pcscf->obProxyLst.obProxy[0].pcAddr[0] != '\0' &&
           strcmp( (char*)pcscf->obProxyLst.obProxy[0].pcAddr, ZERO_IP_ADDRESS ) )
      {
         dalVoice_SetSipOutboundProxy( &parms, (char *) pcscf->obProxyLst.obProxy[0].pcAddr );
         /* Primary outbound proxy port is set above. */
      }
   }

   if ( pcscf->obProxyLst.uNum >= 2 )
   {
      if ( pcscf->obProxyLst.obProxy[1].pcAddr &&
           pcscf->obProxyLst.obProxy[1].pcAddr[0] != '\0' &&
           strcmp( (char*)pcscf->obProxyLst.obProxy[1].pcAddr, ZERO_IP_ADDRESS ) )
      {
         dalVoice_SetSipSecOutboundProxyAddr( &parms, (char *) pcscf->obProxyLst.obProxy[1].pcAddr );

         memset( tempObj, 0, sizeof(tempObj) );
         snprintf( tempObj, sizeof(tempObj), "%u", pcscf->obProxyLst.obProxy[1].uPort );
         dalVoice_SetSipSecOutboundProxyPort( &parms, tempObj );
      }
   }

   /* Release Lock */
   voiceCmsReleaseLock();

   return BOS_STATUS_OK;
}

/*
*****************************************************************************
**
** FUNCTION:   deletePCSCFTargetList
**
** PURPOSE:    recursive deletion of CFGPCSCFTARGETADDRLIST
**
** PARAMETERS: pList - List
**
**
** RETURNS:    nothing
**
*****************************************************************************/
static void deletePCSCFTargetList( CFGPCSCFTARGETADDRLIST *pList )
{
   if (pList != NULL)
   {
      deletePCSCFTargetList(pList->pNext);
      free (pList);
      pList = NULL;
   }
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelPcscf
**
**  PURPOSE:    Deletes a Pcscf configuration.
**
**  PARAMETERS: ptr  - pointer to the pcscf cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelPcscf( void* ptr )
{
   CFGSIPPCSCF* pcscf = ptr;
   int i = 0;
   BOS_ASSERT( ptr );

   cm_free( pcscf->pcPCSCFDomain );

   /* Free all allocated SIP Domain Name, SIP Proxy,
   ** SIP Outbound Proxy, SIP Registrar lists.
   */
   for ( i = 0; i < CFG_MAX_ADDRLST; i++ )
   {
      cm_free( pcscf->domainLst.sipDomain[i].pcAddr );
      cm_free( pcscf->proxyLst.sipProxy[i].pcAddr );
      cm_free( pcscf->obProxyLst.obProxy[i].pcAddr );
      cm_free( pcscf->registrarLst.sipRegistrar[i].pcAddr );
   }

   cm_free( pcscf->pcRealm );

   deletePCSCFTargetList( pcscf->pTargetAddrList );

   cm_free( pcscf );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetCodec
**
**  PURPOSE:    Gets a Codec configuration object from MDM.
**
**  PARAMETERS: user  - username to use as index
**              ep    - endpoint id to use.
**
**  RETURNS:    Codec configuration object.
**
**  NOTE:
**
******************************************************************************/
static CFGEPTCODECCFG* cmCfgGetCodec( char* user )
{
   CFGEPTCODECCFG* codec = NULL;
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, profInst, netInst, codecInst, clientInst; /* Maps CM<->MDM lines */
   int  i;
   char tempObj[1024] = {0};
   char* pToken = NULL, *pLast = NULL;
   char delim[2] = ",";
   BOS_BOOL bAmrWbFound = BOS_FALSE, bAmrNbFound = BOS_FALSE;
   CmsRet   ret;
   BOS_BOOL bTlsConfigured = BOS_FALSE;

   if( user == NULL || strlen( user ) == 0 )
   {
      return NULL;
   }
   dispMapUserIdToVoipProfile( user, &vpInst, &profInst );
   dispMapUserIdToSipNetwork( user, &vpInst, &netInst );
   dispMapUserIdToSipClient( user, &vpInst, &clientInst );
   if( vpInst == CMGR_INVALID_HANDLE ||
       clientInst == CMGR_INVALID_HANDLE ||
       netInst == CMGR_INVALID_HANDLE  ||
       profInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to find user %s in MDM", user ));
      return NULL;
   }

   /* Allocate codec configuration block space */
   codec = cm_alloc( sizeof( CFGEPTCODECCFG ) );

   parms.op[0] = vpInst;
   parms.op[1] = netInst;

   memset( tempObj, 0, sizeof( tempObj ) );
   /* Aquire Lock */
   voiceCmsAcquireLock();

   dalVoice_GetSipTransportString( &parms, tempObj, MAX_STR );
   if ( !strcmp( tempObj, MDMVS_TLS ) )
   {
      bTlsConfigured = BOS_TRUE;
   }
   memset(tempObj, 0, MAX_STR);

   /* Get the list of codecs to check AMR config options */
   ret = dalVoice_GetSipNetworkCodecList( &parms, tempObj, sizeof(tempObj) );
   if( ret != CMSRET_SUCCESS || !strlen(tempObj) )
   {
      /* Release Lock */
      voiceCmsReleaseLock();

      CMINTFLOG_ERROR(( "Unable to find codec list for user %s in MDM", user ));
      return NULL;
   }

   CMINTFLOG_DEBUG(( "codec list (%s) for user %s in MDM", tempObj, user ));

   /* find first codec */
   pLast = NULL;
   pToken = strtok_r( tempObj, delim, &pLast );

   CMINTFLOG_DEBUG(( "first codec (%s)", pToken ));

   ret = dalVoice_MapCodecNameToCodecProfileInst( &parms, pToken,  &codecInst );
   if( ret != CMSRET_SUCCESS || codecInst <= 0 )
   {
      /* Release Lock */
      voiceCmsReleaseLock();

      CMINTFLOG_ERROR(( "Unable to find codec profile for user %s in MDM", user ));
      return NULL;
   }

   CMINTFLOG_DEBUG(( "codec profile instance  (%d)", codecInst ));

   /* Get the octet-alignment preference configuration by searching the list of
    * codecs and finding which codec comes first. If not in the list, assume
    * bandwidth efficient */
   while( pToken != NULL )
   {
      char* pCodecName = pToken;
      /* If found, check for X_BROADCOM_COM_ prefix, remove, print Codec */
      if( strstr( pToken, "X_BROADCOM_COM_" ) != NULL )
      {
         pCodecName = (char*)(pCodecName + strlen( "X_BROADCOM_COM_"));
      }

      /* Search through the codec-list map */
      for( i = 0; cmCodecNameList[i].uId != CMGR_INVALID_HANDLE; i++ )
      {
         if( !strcmp( pCodecName, (char*)cmCodecNameList[i].sId ) )
         {
            if( cmCodecNameList[i].uId >= CODEC_AMRWB_66 &&
                cmCodecNameList[i].uId <= CODEC_AMRWB_OA_2385 &&
                !bAmrWbFound )
            {
               if( cmCodecNameList[i].uId >= CODEC_AMRWB_OA_66 )
               {
                  codec->amrWbCfg.bOctetAlign = BOS_TRUE;
               }
               bAmrWbFound = BOS_TRUE;
            }

            if( cmCodecNameList[i].uId >= CODEC_GSMAMR_12K &&
                cmCodecNameList[i].uId <= CODEC_GSMAMR_OA_475 &&
                !bAmrNbFound )
            {
               if( cmCodecNameList[i].uId >= CODEC_GSMAMR_OA_12K )
               {
                  codec->amrNbCfg.bOctetAlign = BOS_TRUE;
               }
               bAmrNbFound = BOS_TRUE;
            }
            break;
         }
      }
      if(bAmrNbFound && bAmrWbFound)
      {
         break;
      }
      pToken = strtok_r( NULL, delim, &pLast );
   }

   /* AMR-WB and NB Configuration - by default, these should not be configured
    * by an endpoint and are used only when offered from a remote party,
    * typically from a cell network gateway. */
   codec->amrWbCfg.uModeSet = 0;
   codec->amrWbCfg.bModeChangeNeighbor = BOS_FALSE;
   codec->amrWbCfg.bModeChangePeriod = BOS_FALSE;
   codec->amrWbCfg.uMaxRed = 0;
   codec->amrWbCfg.uPtime = 0;

   codec->amrNbCfg.uModeSet = 0;
   codec->amrNbCfg.bModeChangeNeighbor = BOS_FALSE;
   codec->amrNbCfg.bModeChangePeriod = BOS_FALSE;
   codec->amrNbCfg.uMaxRed = 0;
   codec->amrNbCfg.uPtime = 0;

   /* get codec ptime */
   parms.op[1] = codecInst;
   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetCodecProfPacketPeriod( &parms, tempObj, sizeof(tempObj));

   pLast = NULL;
   pToken = strtok_r( tempObj, delim, &pLast );

   if (pToken != NULL)
   {
      codec->sG711PktPeriod = atoi( pToken );
   }
   else
   {
      codec->sG711PktPeriod = 0;
   }

   /* 
    * CCTK call manager can use this item to override the silence suppression setting.
    *  Always set to FALSE to disable this silence suppression override in CCTK. This
    *  functionality is NOT used in regular builds, and is handled outside CCTK in PKTCBL 
    *  builds, at the SNMP-TR104 translation level. DO NOT hook up this item to TR-104 in the future
    */
   codec->bSilenceDisable = BOS_FALSE;

   /* get sip client T38 */
   parms.op[1] = clientInst;
   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetT38Enable( &parms, tempObj, MAX_STR );
   codec->bT38Enable = convertStringToBool( tempObj );

   parms.op[1] = profInst;
   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetV18Enable( &parms, tempObj, MAX_STR );
   codec->bV152Enable = ( atoi( tempObj ) ) ? BOS_TRUE : BOS_FALSE;

   /* Only enable DTMF relay when using "RFC2833" DTMF relay method */
   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetDTMFMethod( &parms, tempObj, MAX_STR );
   codec->bDtmfRelayEnabled = ( !strcmp( tempObj, "RFC4733" ) ) ? BOS_TRUE : BOS_FALSE;

   /* Set a bunch of parameters statically for now */
   codec->uTelEvtPayloadNum = 101;
   codec->bRTCPUseNextPort = BOS_FALSE;

   /* Get RTCP configurations */
   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetRtcpEnable( &parms, tempObj, MAX_STR );
   codec->bRTCPEnable = convertStringToBool( tempObj );

   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetRtcpInterval( &parms, tempObj, MAX_STR );
   codec->uRTCPIntervalMs = atoi( tempObj );

   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetRtcpRandomInt( &parms, tempObj, MAX_STR );
   codec->bRTCPRandomInt = convertStringToBool( tempObj );

   /* Get RTCP-XR configurations */
   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetRtcpXrEnable( &parms, tempObj, MAX_STR );
   codec->bRTCPXRepEnable = convertStringToBool( tempObj );

   /* RTCP-XR config bits:
    * This is used directly in mapMediaInfo().
    */

   /* Destination for SIP PUBLISH collector */
   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetRtcpXrPubRepAddr( &parms, tempObj, MAX_STR );
   if( tempObj[0] != '\0' )
   {
      /* Allocate collector destination for PUBLISH */
      codec->pcPubReportAddr = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
      int nOutput = snprintf( (char *) codec->pcPubReportAddr, MAX_STR, "%s", (char *) tempObj );
      if ( nOutput >= MAX_STR )
      {
         /* Truncation occurred */
         CMGRLOG_ERROR(( "truncation occurred: pcPubReportAddr: tried to copy %d bytes "
                         "into dst buffer of size %u",
                         nOutput, MAX_STR ));
      }

      if ( bTlsConfigured == BOS_TRUE )
      {
         CMINTFLOG_ERROR(( "SIP PUBLISH will not be encrypted despite TLS transport setting. "
            "This requires a separate TLS connection with PUBLISH server (not supported)" ));
      }
   }
   else
   {
      codec->pcPubReportAddr = NULL;
   }

#if CCTKCFG_RED
   dalVoice_GetRedOptionString( &parms, tempObj, MAX_STR );
   codec->bREDEnable = 0; /* redundancy is unused and untested at the moment */
#endif

   /* Release Lock */
   voiceCmsReleaseLock();

   return codec;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelCodec
**
**  PURPOSE:    Deletes a codec configuration.
**
**  PARAMETERS: ptr  - pointer to the codec cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelCodec( void* ptr )
{
   CFGEPTCODECCFG* codec = ptr;
   BOS_ASSERT( ptr );

   cm_free( codec->pcPubReportAddr );
   codec->pcPubReportAddr = NULL;
   cm_free( codec );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetDevice
**
**  PURPOSE:    Gets the device configuration.
**
**  PARAMETERS: Nothing.
**
**  RETURNS:    Nothing.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGPROVDEVICECFG* cmCfgGetDevice( void )
{
   /* Always allocate device config */
   CFGPROVDEVICECFG* device = NULL;
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, netInst, voipInst, lineInst;
   char tempObj[MAX_STR] = {0};
   char mdmSipPort[ MAX_STR ] = "1";
   BOS_IP_ADDRESS bosIp;
   BOS_UINT16 rtpMinPort, rtpMaxPort;
   char dnsPriAddr[CMS_IPADDR_LENGTH] = "";
   char dnsSecAddr[CMS_IPADDR_LENGTH] = "";
   CmsRet ret;
   BOS_BOOL toTagMatching = BOS_TRUE;

   /* We only support a single user agent port at at time for our entire *
    * implementation therefore just get it from the first active sip network */
   if( getFirstActiveSipNetworkInstForFirstVp(&vpInst, &netInst) != CMSRET_SUCCESS )
   {
      CMINTFLOG_ERROR(( "Unable to find network in MDM" ));
      return NULL;
   }

   parms.op[0] = vpInst;
   parms.op[1] = netInst;

   voiceCmsAcquireLock();
   ret = dalVoice_GetSipNetworkVoipProfileAssoc(&parms);
   voiceCmsReleaseLock();
   if( ret != CMSRET_SUCCESS)
   {
      CMINTFLOG_ERROR(( "Unable to find voip profile in MDM" ));
      return NULL;
   }
   else
   {  
      voipInst = parms.op[2];
   }

   /* Erase the configuration */
   device = (CFGPROVDEVICECFG*)cm_alloc( sizeof( CFGPROVDEVICECFG ) );

   /* Allocate device memory */
   device->pcFQDN = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   device->pMAC = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   device->pcCountryCode = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   device->pcDevSesIdent = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* Get DNS server configs */
   voiceSysAccessGetDnsInfo(dnsPriAddr, dnsSecAddr, sizeof(dnsPriAddr));
   if( bosIpAddrCreateFromStr( dnsPriAddr, &bosIp ) == BOS_STATUS_OK )
   {
      memcpy( &(device->DnsIpAddressPri), &bosIp, sizeof( BOS_IP_ADDRESS ) );
   }
   if( bosIpAddrCreateFromStr( dnsSecAddr, &bosIp ) == BOS_STATUS_OK )
   {
      memcpy( &(device->DnsIpAddressSec), &bosIp, sizeof( BOS_IP_ADDRESS ) );
   }

   /* Get Pktcbl mode */
   device->bPktcblMode = voiceUtilIsPktcblMode();

   /* Aquire Lock */
   voiceCmsAcquireLock();

   /* We only support a single bound ipaddr at at time for our entire *
    * implementation therefore just get it from the first voice profile */

   /* Get local IP address */
   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetBoundIPAddr( &parms, tempObj, sizeof(tempObj) );
   if( bosIpAddrCreateFromStr( tempObj, &bosIp ) == BOS_STATUS_OK )
   {
      memcpy( &(device->IpAddress), &bosIp, sizeof( BOS_IP_ADDRESS ) );
   }

#if VOICE_IPV6_SUPPORT
   /*
    * Because only one IP stack is currently used in the IPv6 configuration,
    * set the interface ID to zero
    */
   if (bosIp.ipType == BOS_IPADDRESS_TYPE_V6)
   {
      device->uInterface = 0x0;
   }
#endif

   /* Get flag to use built-in SIP stack DNS resolver. */
   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetUseSipStackDnsResolver( &parms, tempObj, sizeof(tempObj) );
   device->bUseSipStackDnsResolver = ( atoi(tempObj) > 0 ? BOS_TRUE : BOS_FALSE );

   /* Get CCTK trace level and trace group */
   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetCCTKTraceLevel( NULL, tempObj, sizeof(tempObj) );
   device->uCctkTraceLvl = (BOS_UINT16)getIdFromStr( tempObj, cmCctkTraceLvlMap );

   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetCCTKTraceGroup( NULL, tempObj, sizeof(tempObj) );
   device->uCctkTraceGrp = (BOS_UINT16)getCctkTraceGroup( tempObj );

   /* Get IMS mode */
   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetSipMode( &parms, (char*)tempObj, sizeof(tempObj) );
   if( strlen( tempObj ) && !strcmp( tempObj, MDMVS_IMS ) )
   {
      device->bImsMode = BOS_TRUE;
   }

   /* Get toTag */
   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetSipToTagMatching( &parms, tempObj, sizeof(tempObj) );
   toTagMatching = convertStringToBool(tempObj);

   /* Configure interop customizations */
   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetCctkInterop( &parms, tempObj, sizeof(tempObj) );
   if( strlen( tempObj ) && strcmp( tempObj, "(null)" ) )
   {
      BOS_UINT64 interop = 0;
      int numbytes = 0;
      char hexbuf[32] = { 0 };

      numbytes = cmsUtl_decodeHexStr( hexbuf, sizeof(hexbuf), tempObj );
      for (int i = 0; i < numbytes && numbytes <= sizeof(interop); i++)
      {
         interop = (interop << 8) | (BOS_UINT64)hexbuf[i];
      }

      if (!numbytes)
      {
         CMINTFLOG_ERROR(( "Hex string not valid. tempObj(%s), numbytes(%d), interop(0x%" PRIX64 ")",
            tempObj, numbytes, interop ));
      }

      device->uCctkInterop = interop;
   }
   else
   {
      /* Default setting */
      device->uCctkInterop =
            CCTK_INTEROP_REGCONTACTHDR   /* Reduce Contact header checking by default
                                          * to comply with the majority of customer
                                          * environments. */
            | CCTK_INTEROP_REGFVRALLRSP  /* Treat all error responses as timeouts. This
                                          * allows the SIP Stack to retry in case of
                                          * 401, 403, and 407 responses. */
            ;
   }

   /* Configure TX signaling customizations */
   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetCctkSigBehaveTx( &parms, tempObj, sizeof(tempObj) );
   if( strlen( tempObj ) && strcmp( tempObj, "(null)" ) )
   {
      BOS_UINT64 sigbehave = 0;
      int numbytes = 0;
      char hexbuf[32] = { 0 };

      numbytes = cmsUtl_decodeHexStr( hexbuf, sizeof(hexbuf), tempObj );
      for (int i = 0; i < numbytes && numbytes <= sizeof(sigbehave); i++)
      {
         sigbehave = (sigbehave << 8) | (BOS_UINT64)hexbuf[i];
      }

      if (!numbytes)
      {
         CMINTFLOG_ERROR(( "Hex string not valid. tempObj(%s), numbytes(%d), sigbehavetx(0x%" PRIX64 ")",
            tempObj, numbytes, sigbehave ));
      }

      device->uCctkSigBehaveTx = sigbehave;
   }
   else
   {
      /* Default setting */
      if (device->bImsMode)
      {
         device->uCctkSigBehaveTx =
               CCTK_SIGBEHVTX_NOFQDNINVIA
#if CCTKCFG_PROXY_FAILOVER
               | CCTK_SIGBEHVTX_FAILONREREG
#endif /* CCTKCFG_PROXY_FAILOVER */
               ;
      }
      else
      {
         device->uCctkSigBehaveTx =
               CCTK_SIGBEHVTX_NOFQDNINVIA
               ;
      }
   }

   /* Configure RX signaling customizations */
   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetCctkSigBehaveRx( &parms, tempObj, sizeof(tempObj) );
   if( strlen( tempObj ) && strcmp( tempObj, "(null)" ) )
   {
      BOS_UINT64 sigbehave = 0;
      int numbytes = 0;
      char hexbuf[32] = { 0 };

      numbytes = cmsUtl_decodeHexStr( hexbuf, sizeof(hexbuf), tempObj );
      for (int i = 0; i < numbytes && numbytes <= sizeof(sigbehave); i++)
      {
         sigbehave = (sigbehave << 8) | (BOS_UINT64)hexbuf[i];
      }

      if (!numbytes)
      {
         CMINTFLOG_ERROR(( "Hex string not valid. tempObj(%s), numbytes(%d), sigbehaverx(0x%" PRIX64 ")",
            tempObj, numbytes, sigbehave ));
      }

      device->uCctkSigBehaveRx = sigbehave;
   }
   else
   {
      /* Default setting */
      if (device->bImsMode)
      {
         device->uCctkSigBehaveRx =
               CCTK_SIGBEHVRX_NONE
#if CCTKCFG_PROXY_FAILOVER
               | CCTK_SIGBEHVRX_REGONINVTIMEOUT
               | CCTK_SIGBEHVRX_REGONINV4XX
               | CCTK_SIGBEHVRX_REGFVRONSTDERR
               | CCTK_SIGBEHVRX_REGFVRRESTARTON305
#endif /* CCTKCFG_PROXY_FAILOVER */
               ;
      }
      else
      {
         device->uCctkSigBehaveRx =
               CCTK_SIGBEHVRX_NONE
#if CCTKCFG_PROXY_FAILOVER
               | CCTK_SIGBEHVRX_REGONINVTIMEOUT
               | CCTK_SIGBEHVRX_REGONINV4XX
#endif
               ;
      }
   }

   /* Get Disable Allow Events flags */
   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetCctkDisableAllowEvts( &parms, tempObj, sizeof(tempObj) );
   if( strlen( tempObj ) && strcmp( tempObj, "(null)" ) )
   {
      BOS_UINT32 disableAllowEvts = 0;
      int numbytes = 0;
      char hexbuf[32] = { 0 };

      numbytes = cmsUtl_decodeHexStr( hexbuf, sizeof(hexbuf), tempObj );
      for (int i = 0; i < numbytes && numbytes <= sizeof(disableAllowEvts); i++)
      {
         disableAllowEvts = (disableAllowEvts << 8) | (BOS_UINT64)hexbuf[i];
      }

      if (!numbytes)
      {
         CMINTFLOG_ERROR(( "Hex string not valid. tempObj(%s), numbytes(%d), disableAllowEvts(0x%08X)",
            tempObj, numbytes, disableAllowEvts ));
      }

      device->uCctkDisableAllowEvts = disableAllowEvts;
   }
   else
   {
      /* Default setting */
      device->uCctkDisableAllowEvts = 0;
   }

   /* Get NoToneOutOfSrv flag */
   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetNoToneOutOfSrv( &parms, tempObj, sizeof(tempObj) );
   device->bNoToneOutOfSrv = convertStringToBool( tempObj );

   /* Get Remove100rel flag */
   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetRemove100rel( &parms, tempObj, sizeof(tempObj) );
   device->bRemove100rel = convertStringToBool( tempObj );

   /* Get bSdpAnswerIn180 flag */
   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetSdpAnswerIn180( &parms, tempObj, sizeof(tempObj) );
   device->bSdpAnswerIn180 = convertStringToBool( tempObj );

   /* Get bPauUsrSwap flag */
   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetPauUsrSwap( &parms, tempObj, sizeof(tempObj) );
   device->bPauUsrSwap = convertStringToBool( tempObj );

   /* Get bSdpFirstAnswerIsFinal flag */
   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetSdpFirstAnswerIsFinal( &parms, tempObj, sizeof(tempObj) );
   device->bSdpFirstAnswerIsFinal = convertStringToBool( tempObj );

   /* Get bUseBandwidth flag */
   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetSdpRFC3556BandwidthSupport( &parms, tempObj, sizeof(tempObj) );
   device->bUseBandwidth = convertStringToBool( tempObj );

   /* Get privacy */
   dalVoice_mapAcntNumToLineInst( vpInst, 0, &lineInst );
   parms.op[1] = lineInst;
   parms.op[2] = DAL_VOICE_FEATURE_CODE_NET_PRIV;
   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetVlCFFeatureStarted( &parms, tempObj, sizeof(tempObj) );
   device->eSipPrivacy = (BOS_UINT32)((  atoi( tempObj ) ) ? eCCTKPRIVLVL_NETID : eCCTKPRIVLVL_NONE );

   /* Get reject anonymous call flag */
   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetVlCFAnonCallBlck( &parms, tempObj, sizeof(tempObj) );
   device->bRejectAnonCalls = ( atoi( tempObj ) ) ? BOS_TRUE : BOS_FALSE;

   /* Release Lock */
   voiceCmsReleaseLock();

   /* Update interop and signaling flags */
   if( toTagMatching )
   {
      /* Enable to-tag matching in CCTK */
      device->uCctkInterop &= ~CCTK_INTEROP_NO_TOTAGMATCH; /* Disable flag to enable to-tag matching (default) */
   }
   else
   {
      /* Disable to-tag matching in CCTK */
      device->uCctkInterop |= CCTK_INTEROP_NO_TOTAGMATCH; /* Enable flag to disable to-tag matching */
   }
   if( device->eSipPrivacy != eCCTKPRIVLVL_NONE )
   {
      device->uCctkSigBehaveTx |= CCTK_SIGBEHVTX_CALLIDNOHOST;
   }
   else
   {
      device->uCctkSigBehaveTx &= ~CCTK_SIGBEHVTX_CALLIDNOHOST;
   }

   snprintf( (char*)device->pcFQDN, MAX_STR, "%s", ZERO_IP_ADDRESS ); /* Pass a dummy FQDN */
   snprintf( (char*)device->pMAC, MAX_STR, "%s", "\x00\xE0\x4C\x03\x1C\xD2" ); /* Pass some dummy MAC - not used in RFC3261 Profile */
   device->bDevEnabled = BOS_TRUE;

   /* Aquire Lock */
   voiceCmsAcquireLock();

   /*** Network parameters ***/
   parms.op[1] = netInst;
   /* Grab the SIP port from MDM */
   dalVoice_GetSipUserAgentPort( &parms, mdmSipPort, sizeof(tempObj) );
   device->uSIPRecvPort = (BOS_UINT32)atoi(mdmSipPort);

   /* Session-Expires */
   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetSipSessionExpires( &parms, tempObj, sizeof(tempObj) );
   device->uSessionExpiry = atoi(tempObj);

   /* Min-SE */
   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetSipMinSE( &parms, tempObj, sizeof(tempObj) );
   device->uSessionMinimum = atoi(tempObj);
  
   /*** Voip Profile parameters ***/
   parms.op[1] = voipInst;

   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetRtpLocalPortMin(&parms, tempObj, sizeof(tempObj));
   rtpMinPort = atoi(tempObj);

   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetRtpLocalPortMax(&parms, tempObj, sizeof(tempObj));
   rtpMaxPort = atoi(tempObj);

   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetKeepAliveSetting( &parms, tempObj, sizeof(tempObj) );
   if (!strncmp(tempObj, MDMVS_ON, sizeof(tempObj)))
   {
      device->sKeepAliveSetting = CFG_KEEPALIVE_SETTING_ON;

      /* Keep alive is tied to in/out-of-service state.
      ** Skip Outbound option-tag in the Required/Supported
      ** header of 200-REG response in order to establish keep
      ** alive sessions.
      */
      device->uCctkInterop &= ~CCTK_INTEROP_KASKIPOOSREPORT;
      device->uCctkInterop |= CCTK_INTEROP_KASKIPOUTBOUND;
   }
   else if (!strncmp(tempObj, MDMVS_CONDITIONAL, sizeof(tempObj)))
   {
      device->sKeepAliveSetting = CFG_KEEPALIVE_SETTING_CONDITIONAL;

      /* Do not associate keep alive status with
      ** in/out-of-service state.  Skip outbound option-tag in
      ** the Required/Supported header of 200-REG response in
      ** order to establish keep alive sessions.
      */
      device->uCctkInterop |= CCTK_INTEROP_KASKIPOOSREPORT;
      device->uCctkInterop |= CCTK_INTEROP_KASKIPOUTBOUND;
   }
   else
   {
      device->sKeepAliveSetting = CFG_KEEPALIVE_SETTING_OFF;

      /* Default is to have keep alive status tied to
      ** in/out-of-service state.  Also, the Outbound option-tag
      ** is mandatory in the Required/Supported header
      ** of 200-REG response in order to establish keep alive
      ** sessions.
      */
      device->uCctkInterop &= ~CCTK_INTEROP_KASKIPOOSREPORT;
      device->uCctkInterop &= ~CCTK_INTEROP_KASKIPOUTBOUND;
   }

   /* Release Lock */
   voiceCmsReleaseLock();

   device->bDisableKeepAlive = BOS_FALSE;
   device->uKeepAliveMaxInterval = 0;
   device->uKeepAliveFailureThreshold = 0;
   device->pcCountryCode[0] = '\0';
   snprintf( (char*)device->pcDevSesIdent, MAX_STR, "CMGR_20_DSL_CLIENT" );

   device->bOperNokIffNoTgtsAvail = BOS_FALSE;
   device->bIncludeNetworkInfo = BOS_FALSE;
   device->pcNetworkInfo = NULL;
   device->bEarlyMedia = BOS_FALSE;
   device->bDisableSubscribe = BOS_FALSE; /* Enable subscriptions by default */
   device->bBargeInEnabled = BOS_FALSE;
   device->bInitRegOn403 = BOS_FALSE;
   device->bFailoverOn503 = BOS_FALSE;

   device->uRtpMinPort  = rtpMinPort;
   device->uRtpMaxPort  = rtpMaxPort;
   device->uRtcpMinPort = rtpMinPort; /* Use the same ports for rtcp */
   device->uRtcpMaxPort = rtpMaxPort;
   device->uT38MinPort  = rtpMinPort; /* Use the same ports for T38 */
   device->uT38MaxPort  = rtpMaxPort;

   /* Initialize location info */
   memset( &device->locInfo, 0, sizeof(CFGSIPLOCATIONINFO) );
   device->locType = CFG_PROV_LOC_INFO_PREF_UNKNOWN;
   device->sNtpTimeAdj = 0;

   return device;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelDevice
**
**  PURPOSE:    Deletes a device configuration.
**
**  PARAMETERS: ptr  - pointer to the device cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelDevice( void* ptr )
{
   CFGPROVDEVICECFG* device = ptr;
   BOS_ASSERT( ptr );

   cm_free( device->pcFQDN );
   cm_free( device->pMAC );
   cm_free( device->pcCountryCode );
   cm_free( device->pcDevSesIdent );

   cm_free( device );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetBasicCall
**
**  PURPOSE:    Initializes the basic call configuration.
**
**  PARAMETERS: index  - user id of the configuration object.
**
**  RETURNS:    Nothing.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGSIPBASICCALL* cmCfgGetBasicCall( char* index )
{
   CFGSIPBASICCALL* basicCall = NULL;
   DAL_VOICE_PARMS parms;
   char tempObj[MAX_STR] = { 0 };
   int vpInst, netInst, profInst, featInst;
   CmsRet ret;

   if( index == NULL || !strlen( index ) )
      return NULL;

   /* Allocate basic call block */
   basicCall = cm_alloc( sizeof( CFGSIPBASICCALL ) );

   /* Try to find the matching line in MDM */
   dispMapUserIdToSipNetwork( index, &vpInst, &netInst );
   dispMapUserIdToVoipProfile( index, &vpInst, &profInst );
   dispMapUserIdToCallFeature( index, &vpInst, &featInst );

   /* Allocate dynamic memory */
   basicCall->Act.pcAdminStatInfo = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   basicCall->Act.pcOperStatInfo = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   basicCall->pPermSeqTone1 = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   basicCall->pPermSeqTone2 = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   basicCall->pPermSeqTone3 = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   basicCall->pPermSeqTone4 = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   basicCall->pHoldRemTone = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   basicCall->pTermOHErrSig = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   basicCall->pcHFMIMEType = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   basicCall->pcHFInfoContent = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* Set some non-zero defaults */
   basicCall->Act.bCfgStatus = BOS_TRUE;
   basicCall->uByeDelay = 500;
   basicCall->uOrigDTTimer = 30000;
   basicCall->uOrigLITimer = 16000;
   basicCall->uOrigRBKTimer = 240000;       /* ringback timeout timer */
   /* used as offhook warning timer in cmFsmOffHookWarn(). No other uses in CCTK call manager */
   basicCall->uPermSeqTimer1 = 20000;
   basicCall->uNEMDSCPValueSig = 0xFF;
   basicCall->uNEMDSCPValueMedia = 0xFF;
   basicCall->bMapRegEvtRej2Deact = BOS_TRUE;
   basicCall->bHfDisabled = BOS_FALSE;
   basicCall->bEndCallsOnOos = BOS_FALSE;
   basicCall->bHfTermOosCall = BOS_FALSE;
   basicCall->bRestoreOnHoldTimeout = BOS_FALSE;
   basicCall->bIgnoreHfNoFeat = BOS_TRUE;
   basicCall->bIssueNetDisc = BOS_TRUE;     /* OSI enabled */
   basicCall->uNetDiscDelay = 6000;         /* 6 second OSI delay */
   basicCall->bInterDigTmrOnRecall = BOS_FALSE;
   basicCall->bPresetMedSes = BOS_FALSE;
   basicCall->bReportPartialDS = BOS_FALSE;
   basicCall->bNonPktc18x = BOS_FALSE;
   basicCall->bNoBWReject488 = BOS_FALSE;
   basicCall->bNetDiscDelayOnRemCallEnd = BOS_FALSE;
   basicCall->eEarlyMediaPref = CFG_SIP_EARLYMEDIAPREF_PREFER183;

   /* Set provisioned parameters */
   if( vpInst == CMGR_INVALID_HANDLE ||
       netInst == CMGR_INVALID_HANDLE ||
       profInst == CMGR_INVALID_HANDLE ||
       featInst == CMGR_INVALID_HANDLE )
   {
      /* Invalid user i.e corredponding line doesnt exist in MDM - Set default */
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", index ));
      basicCall->bInDialogDtmf = BOS_FALSE;
   }
   else
   {
      /*** Voice service parameters ***/
      parms.op[0] = vpInst;

      /*** NETWORK parameters ***/
      parms.op[1] = netInst;

      BOS_BOOL imsMode = BOS_FALSE;
      memset( tempObj, 0, sizeof(tempObj) );
      dalVoice_GetSipMode( &parms, tempObj, sizeof(tempObj) );
      if( !strcmp( tempObj, MDMVS_IMS ) )
      {
         imsMode = BOS_TRUE;
      }

      /*** PROFILE parameters ***/
      parms.op[1] = profInst;

      memset(tempObj, 0, sizeof(tempObj));
      voiceCmsAcquireLock();
      dalVoice_GetDTMFMethod( &parms, tempObj, MAX_STR );
      voiceCmsReleaseLock();
      if( strlen( tempObj ) && !strcmp( tempObj, "SIPInfo" ) )
      {
         basicCall->bInDialogDtmf = BOS_TRUE;
      }
      else
      {
         basicCall->bInDialogDtmf = BOS_FALSE;
      }

      memset(tempObj, 0, sizeof(tempObj));
      voiceCmsAcquireLock();
      dalVoice_GetEuroFlashEnable( &parms, tempObj, MAX_STR );
      voiceCmsReleaseLock();
      if( !strncmp( tempObj, MDMVS_YES, sizeof(MDMVS_YES) ) )
      {
         basicCall->bRRFlash = BOS_TRUE;
      }

      memset(tempObj, 0, sizeof(tempObj));
      voiceCmsAcquireLock();
      dalVoice_GetRtpDSCPMark( &parms, tempObj, MAX_STR );
      voiceCmsReleaseLock();
      if( strlen( tempObj ) )
      {
         /* Left Shift DSCP value by 2 since callmanager needs complete *
          * TOS byte, while MDM only stores DSCP field ( 6 bits )      */
         basicCall->uNEMDSCPValueMedia = (atoi(tempObj)<<2);
      }

      memset(tempObj, 0, sizeof(tempObj));
      voiceCmsAcquireLock();
      dalVoice_GetHookFlashMethod( &parms, tempObj, MAX_STR );
      voiceCmsReleaseLock();
      if( strlen( tempObj ) )
      {
         if ( !strcmp( tempObj, "SIPInfo" ) )
         {
            basicCall->bHfReported = BOS_TRUE;
            snprintf( (char*)basicCall->pcHFMIMEType, MAX_STR, "application/sscc" );
            snprintf( (char*)basicCall->pcHFInfoContent, MAX_STR, "Event=flashhook\r\n" );
         }
      }

      memset(tempObj, 0, sizeof(tempObj));
      voiceCmsAcquireLock();
      dalVoice_GetNonPktcbl18xHandling( &parms, tempObj, MAX_STR );
      voiceCmsReleaseLock();
      if( !strncmp( tempObj, MDMVS_YES, sizeof(MDMVS_YES) ) )
      {
         basicCall->bNonPktc18x = BOS_TRUE;
      }

      /*** Network parameters ***/
      parms.op[1] = netInst;

      memset(tempObj, 0, sizeof(tempObj));
      voiceCmsAcquireLock();
      dalVoice_GetSipDSCPMark( &parms, tempObj, MAX_STR );
      voiceCmsReleaseLock();
      if( strlen( tempObj ) )
      {
         /* Left Shift DSCP value by 2 since callmanager needs complete *
          * TOS byte, while MDM only stores DSCP field ( 6 bits )      */
         basicCall->uNEMDSCPValueSig = ( atoi(tempObj) << 2 );
      }

      if ( imsMode )
      {
         /* Overriding the reg subscribe configuration in IMS mode. */
         basicCall->bDisableRegEvtSub = BOS_FALSE;
      }
      else
      {
         memset(tempObj, 0, sizeof(tempObj));
         voiceCmsAcquireLock();
         ret = dalVoice_GetRegEvtSub(&parms, tempObj, sizeof(tempObj));
         voiceCmsReleaseLock();

         basicCall->bDisableRegEvtSub =
               ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                 ? !convertStringToBool(tempObj)
                 : BOS_FALSE );
      }

      memset(tempObj, 0, sizeof(tempObj));
      voiceCmsAcquireLock();
      ret = dalVoice_GetAllowUnsolicitedRegEvent(&parms, tempObj, sizeof(tempObj));
      voiceCmsReleaseLock();
      basicCall->bAllowUnsolRegEvt =
            ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
              ? convertStringToBool(tempObj)
              : BOS_FALSE );

      /*** Call feature parameters ***/
      parms.op[1] = featInst;

      memset(tempObj, 0, sizeof(tempObj));
      voiceCmsAcquireLock();
      ret = dalVoice_GetNfBCallByeDelay(&parms, tempObj, sizeof(tempObj));
      voiceCmsReleaseLock();
      if ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
      {
         basicCall->uByeDelay = atoi( tempObj ) * CMGR_MSEC_2_SEC_DIVIDER;
      }

      memset(tempObj, 0, sizeof(tempObj));
      voiceCmsAcquireLock();
      ret = dalVoice_GetNfBCallOrigDTTimer(&parms, tempObj, sizeof(tempObj));
      voiceCmsReleaseLock();
      if ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
      {
         basicCall->uOrigDTTimer = atoi( tempObj ) * CMGR_MSEC_2_SEC_DIVIDER;
      }

      voiceCmsAcquireLock();
      dalVoice_GetNfBCallTermOHErrSig(&parms, (char *) basicCall->pTermOHErrSig, MAX_STR * sizeof( BOS_UINT8 ));
      voiceCmsReleaseLock();

      memset(tempObj, 0, sizeof(tempObj));
      voiceCmsAcquireLock();
      ret = dalVoice_GetNfBCallTermErrSigTimer(&parms, tempObj, sizeof(tempObj));
      voiceCmsReleaseLock();
      if ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
      {
         basicCall->uTermErrSigTimer = atoi( tempObj ) * CMGR_MSEC_2_SEC_DIVIDER;
      }

      voiceCmsAcquireLock();
      dalVoice_GetNfBCallPermSeqTone1(&parms, (char *) basicCall->pPermSeqTone1, MAX_STR * sizeof( BOS_UINT8 ));
      voiceCmsReleaseLock();

      memset(tempObj, 0, sizeof(tempObj));
      voiceCmsAcquireLock();
      ret = dalVoice_GetNfBCallPermSeqTimer1(&parms, tempObj, sizeof(tempObj));
      voiceCmsReleaseLock();
      if ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
      {
         basicCall->uPermSeqTimer1 = atoi( tempObj ) * CMGR_MSEC_2_SEC_DIVIDER;
      }

      voiceCmsAcquireLock();
      dalVoice_GetNfBCallPermSeqTone2(&parms, (char *) basicCall->pPermSeqTone2, MAX_STR * sizeof( BOS_UINT8 ));
      voiceCmsReleaseLock();

      memset(tempObj, 0, sizeof(tempObj));
      voiceCmsAcquireLock();
      ret = dalVoice_GetNfBCallPermSeqTimer2(&parms, tempObj, sizeof(tempObj));
      voiceCmsReleaseLock();
      if ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
      {
         basicCall->uPermSeqTimer2 = atoi( tempObj ) * CMGR_MSEC_2_SEC_DIVIDER;
      }

      voiceCmsAcquireLock();
      dalVoice_GetNfBCallPermSeqTone3(&parms, (char *) basicCall->pPermSeqTone3, MAX_STR * sizeof( BOS_UINT8 ));
      voiceCmsReleaseLock();

      memset(tempObj, 0, sizeof(tempObj));
      voiceCmsAcquireLock();
      ret = dalVoice_GetNfBCallPermSeqTimer3(&parms, tempObj, sizeof(tempObj));
      voiceCmsReleaseLock();
      if ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
      {
         basicCall->uPermSeqTimer3 = atoi( tempObj ) * CMGR_MSEC_2_SEC_DIVIDER;
      }

      voiceCmsAcquireLock();
      dalVoice_GetNfBCallPermSeqTone4(&parms, (char *) basicCall->pPermSeqTone4, MAX_STR * sizeof( BOS_UINT8 ));
      voiceCmsReleaseLock();

      memset(tempObj, 0, sizeof(tempObj));
      voiceCmsAcquireLock();
      ret = dalVoice_GetNfBCallPermSeqTimer4(&parms, tempObj, sizeof(tempObj));
      voiceCmsReleaseLock();
      if ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
      {
         basicCall->uPermSeqTimer4 = atoi( tempObj ) * CMGR_MSEC_2_SEC_DIVIDER;
      }

      memset(tempObj, 0, sizeof(tempObj));
      voiceCmsAcquireLock();
      ret = dalVoice_GetNfBCallLORTimer(&parms, tempObj, sizeof(tempObj));
      voiceCmsReleaseLock();
      if ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
      {
         basicCall->uLORTimer = atoi( tempObj ) * CMGR_MSEC_2_SEC_DIVIDER;
      }

      memset(tempObj, 0, sizeof(tempObj));
      voiceCmsAcquireLock();
      ret = dalVoice_GetNfBCallOrigModLongIntDig(&parms, tempObj, sizeof(tempObj));
      voiceCmsReleaseLock();
      if ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
      {
         basicCall->uOrigLITimer = atoi( tempObj ) * CMGR_MSEC_2_SEC_DIVIDER;
      }

      memset(tempObj, 0, sizeof(tempObj));
      voiceCmsAcquireLock();
      ret = dalVoice_GetNfBCallOverrideNotifyRejected( &parms, tempObj, MAX_STR );
      voiceCmsReleaseLock();
      if ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
      {
         basicCall->bMapRegEvtRej2Deact = convertStringToBool(tempObj);
      }

      memset(tempObj, 0, sizeof(tempObj));
      voiceCmsAcquireLock();
      ret = dalVoice_GetHookFlashEnable( &parms, tempObj, MAX_STR );
      voiceCmsReleaseLock();
      if ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
      {
         basicCall->bHfDisabled = !convertStringToBool(tempObj);
      }

      memset(tempObj, 0, sizeof(tempObj));
      voiceCmsAcquireLock();
      ret = dalVoice_GetDialTonePattern( &parms, tempObj, MAX_STR );
      voiceCmsReleaseLock();
      if ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
      {
         if ( !strcmp( tempObj, MDMVS_SPECIALCONDITIONTONE ) )
         {
            basicCall->eDialTonePattern = CFG_SIP_DIALTONEPATTERN_SPECIAL;
         }
         else if ( !strcmp( tempObj, MDMVS_MESSAGEWAITINGTONE ) )
         {
            basicCall->eDialTonePattern = CFG_SIP_DIALTONEPATTERN_MSGWAITING;
         }
         else
         {
            basicCall->eDialTonePattern = CFG_SIP_DIALTONEPATTERN_STANDARD;
         }
      }

      memset(tempObj, 0, sizeof(tempObj));
      voiceCmsAcquireLock();
      ret = dalVoice_GetInterDigitTmrOnRecall( &parms, tempObj, MAX_STR );
      voiceCmsReleaseLock();
      if ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
      {
         basicCall->bInterDigTmrOnRecall = convertStringToBool(tempObj);
      }

      memset(tempObj, 0, sizeof(tempObj));
      voiceCmsAcquireLock();
      ret = dalVoice_GetPresetMediaSes( &parms, tempObj, MAX_STR );
      voiceCmsReleaseLock();
      if ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
      {
         basicCall->bPresetMedSes = convertStringToBool(tempObj);
      }

      memset(tempObj, 0, sizeof(tempObj));
      voiceCmsAcquireLock();
      ret = dalVoice_GetTerminateOosCallOnHookFlash( &parms, tempObj, MAX_STR );
      voiceCmsReleaseLock();
      if ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
      {
         basicCall->bHfTermOosCall = convertStringToBool(tempObj);
      }
   }
   return basicCall;
}

/*****************************************************************************
**  FUNCTION:   cmCfgSetBasicCall
**
**  PURPOSE:    Sets the basic call configuration (currently only the
**              dial tone pattern, and hook flash enable/disable flag).
**
**  PARAMETERS: basicCall - CFGSIPBASICCALL structure containing data to set
**              index     - user id of the configuration object.
**
**  RETURNS:    BOS_STATUS_OK if set was OK,
**              BOS_STATUS type error code otherwise.
**
**  NOTE:       This function sets the dial tone pattern in the calling
**              features section in the MDM (for the 'application/simservs+xml'
**              data handling feature).
**              Reads CFGSIPBASICCALL.eDialTonePattern
**
**              This function sets the hook flash enable/disable flag in the
**              calling features section in the MDM (can be set by
**              'application/simservs+xml' feature).
**              Reads CFGSIPBASICCALL.bHfDisabled
**
******************************************************************************/
static BOS_STATUS cmCfgSetBasicCall( CFGSIPBASICCALL* basicCall, char* index )
{
   DAL_VOICE_PARMS parms = { 0 };
   int vpInst, featInst;
   BOS_BOOL bHookFlashOverride = BOS_FALSE;

   if( index == NULL || !strlen( index ) )
   {
      CMINTFLOG_ERROR(( "Invalid user (NULL or empty)" ));
      return BOS_STATUS_ERR;
   }

   if ( !basicCall )
   {
      CMINTFLOG_ERROR(( "basicCall is NULL" ));
      return BOS_STATUS_ERR;
   }

   /* Try to find the matching line in MDM */
   dispMapUserIdToCallFeature( index, &vpInst, &featInst );

   /* Set provisioned parameters */
   if ( vpInst == CMGR_INVALID_HANDLE ||
        featInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Cannot get call feature, vpInst=0x%08x, featInst=0x%08x",
         vpInst, featInst ));
      return BOS_STATUS_ERR;
   }
   else
   {
      /* Acquire Lock */
      voiceCmsAcquireLock();

      parms.op[0] = vpInst;

      /* Call feature parameters */
      parms.op[1] = featInst;

      char szObj[ MAX_STR ] = { 0 };

      /* Set dial tone pattern */
      switch( basicCall->eDialTonePattern )
      {
         case CFG_SIP_DIALTONEPATTERN_STANDARD:
            snprintf( szObj, sizeof(szObj), "%s", MDMVS_STANDARDDIALTONE );
            break;
         case CFG_SIP_DIALTONEPATTERN_SPECIAL:
            snprintf( szObj, sizeof(szObj), "%s", MDMVS_SPECIALCONDITIONTONE );
            break;
         case CFG_SIP_DIALTONEPATTERN_MSGWAITING:
            snprintf( szObj, sizeof(szObj), "%s", MDMVS_MESSAGEWAITINGTONE );
            break;
         default:
            CMINTFLOG_ERROR(( "Unknown basicCall->eDialTonePattern = %d",
               basicCall->eDialTonePattern ));
            break;
      }
      if ( szObj[0] != '\0' )
      {
         dalVoice_SetDialTonePattern( &parms, szObj );
      }

      /* Set hook flash enable/disable flag */
      memset( szObj, 0, sizeof(szObj) );
      dalVoice_GetVscHookFlashOverride( &parms, szObj, sizeof(szObj) );
      bHookFlashOverride = convertStringToBool( szObj );

      if ( bHookFlashOverride == BOS_TRUE )
      {
         memset( szObj, 0, sizeof(szObj) );
         /* If override is enabled, save new hook flash enable value to MDM */
         if ( basicCall->bHfDisabled )
         {
            snprintf( szObj, sizeof(szObj), "%s", MDMVS_NO );
         }
         else
         {
            snprintf( szObj, sizeof(szObj), "%s", MDMVS_YES );
         }
         dalVoice_SetHookFlashEnable( &parms, szObj );
      }

      /* Release Lock */
      voiceCmsReleaseLock();
   }

   return BOS_STATUS_OK;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelBasicCall
**
**  PURPOSE:    Deletes a basic call configuration.
**
**  PARAMETERS: ptr  - pointer to the basic call cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelBasicCall( void* ptr )
{
   CFGSIPBASICCALL* basicCall = ptr;
   BOS_ASSERT( ptr );

   cm_free( basicCall->Act.pcAdminStatInfo );
   cm_free( basicCall->Act.pcOperStatInfo );
   cm_free( basicCall->pTermOHErrSig );
   cm_free( basicCall->pPermSeqTone1 );
   cm_free( basicCall->pPermSeqTone2 );
   cm_free( basicCall->pPermSeqTone3 );
   cm_free( basicCall->pPermSeqTone4 );
   cm_free( basicCall->pHoldRemTone );
   cm_free( basicCall->pcHFMIMEType );
   cm_free( basicCall->pcHFInfoContent );

   cm_free( basicCall );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetInternalCall
**
**  PURPOSE:    Initializes the internal call configuration.
**
**  PARAMETERS: index  - user id of the configuration object.
**
**  RETURNS:    Nothing.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGSIPINTERNALCALL* cmCfgGetInternalCall( BOS_UINT32 index )
{
   CFGSIPINTERNALCALL * pCfgSipInternalCall = NULL;

   /* Allocate internal call block */
   pCfgSipInternalCall = cm_alloc( sizeof( CFGSIPINTERNALCALL ) );

   /* Allocate dynamic memory */
   pCfgSipInternalCall->pcIntCallClidName = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   pCfgSipInternalCall->pcIntCallClidNumber = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* Assign internal call originiting CLID */
   switch( mapTermNumToTermType( index ) )
   {
      case TERMTYPE_FXO:
      {
         if( strlen((char*)vrgClidRxData.number ) )
         {
            /* If fxo endpoint assign CLID RX information */
            snprintf( (char*)pCfgSipInternalCall->pcIntCallClidName, MAX_STR, "%s", (char*)vrgClidRxData.name );
            snprintf( (char*)pCfgSipInternalCall->pcIntCallClidNumber, MAX_STR, "%s", (char*)vrgClidRxData.number );
            break;
         }
         else
         {
            /* No CLIDRX number, fall-thru to default case */
         }
      }

      case TERMTYPE_FXS:
      default:
      {
         /* Use the terminal number as the name and number */
         snprintf( (char*)pCfgSipInternalCall->pcIntCallClidName, MAX_STR, "%u", index );
         snprintf( (char*)pCfgSipInternalCall->pcIntCallClidNumber, MAX_STR, "%u", index );
      }
      break;
   }

   CMINTFLOG_INFO(( "Name:%s Number:%s",
      (char*)pCfgSipInternalCall->pcIntCallClidName,
      (char*)pCfgSipInternalCall->pcIntCallClidNumber ));

   return pCfgSipInternalCall;
}


/*****************************************************************************
**  FUNCTION:   cmCfgDelInternalCall
**
**  PURPOSE:    Deletes a Internal call configuration.
**
**  PARAMETERS: ptr  - pointer to the Internal call cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelInternalCall( void* ptr )
{
   CFGSIPINTERNALCALL* pCfgSipInternalCall = ptr;

   BOS_ASSERT( ptr );

   cm_free( pCfgSipInternalCall->pcIntCallClidName );
   cm_free( pCfgSipInternalCall->pcIntCallClidNumber );
   cm_free( pCfgSipInternalCall );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetNoAnswer
**
**  PURPOSE:    Gets the no-answer configuration.
**
**  PARAMETERS: user  - CM username
**
**  RETURNS:    New no answer object.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGSIPNOANS* cmCfgGetNoAnswer( char* user )
{
   CFGSIPNOANS* noAns = NULL;
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, featInst;
   char tempObj[MAX_STR] = { 0 };
   CmsRet ret;

   if( user == NULL || !strlen( user ) )
      return NULL;

   dispMapUserIdToCallFeature( user, &vpInst, &featInst );
   if( vpInst == CMGR_INVALID_HANDLE || featInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }

   /* Allocate no-answer configuration */
   noAns = cm_alloc( sizeof( CFGSIPNOANS ) );
   noAns->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   noAns->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* Configure dal argument */
   parms.op[0] = vpInst;
   parms.op[1] = featInst;

   /* Enable configuration */
   noAns->Act.bCfgStatus = BOS_TRUE;

   /* Setup no answer timeout */
   memset(tempObj, 0, sizeof(tempObj));
   voiceCmsAcquireLock();
   ret = dalVoice_GetNoAnsTODuration(&parms, tempObj, sizeof(tempObj));
   voiceCmsReleaseLock();
   noAns->uTODuration = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                          ? atoi( tempObj ) * CMGR_MSEC_2_SEC_DIVIDER
                          : 0 );

   return noAns;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelNoAnswer
**
**  PURPOSE:    Deletes a call transfer configuration.
**
**  PARAMETERS: ptr  - pointer to the cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelNoAnswer( void* ptr )
{
   CFGSIPNOANS* noAns = (CFGSIPNOANS*) ptr;
   BOS_ASSERT( ptr );

   cm_free( noAns->Act.pcAdminStatInfo );
   cm_free( noAns->Act.pcOperStatInfo );

   cm_free( noAns );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetCallHold
**
**  PURPOSE:    Gets the call hold configuration.
**
**  PARAMETERS: user  - CM username
**
**  RETURNS:    New call hold object.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGSIPCALLHOLD* cmCfgGetCallHold( char* user )
{
   CFGSIPCALLHOLD* callHold = NULL;
   DAL_VOICE_PARMS parms = {0}; /* Used for dal functions */
   int vpInst, featInst;
   char tempObj[MAX_STR] = {0};

   if( user == NULL || strlen( user ) == 0 )
   {
      return NULL;
   }

   dispMapUserIdToCallFeature( user, &vpInst, &featInst );
   if( vpInst == CMGR_INVALID_HANDLE || featInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }

   /* Allocate call hold configuration */
   callHold = cm_alloc( sizeof( CFGSIPCALLHOLD ) );

   callHold->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   callHold->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   parms.op[0] = vpInst;
   parms.op[1] = featInst;
   memset(tempObj, 0, sizeof(tempObj));

   /* Acquire lock */
   voiceCmsAcquireLock();

   /* Enable/disable configuration is tied to hook flash enable/disable. */
   dalVoice_GetHookFlashEnable( &parms, tempObj, sizeof(tempObj) );
   callHold->Act.bCfgStatus = convertStringToBool( tempObj );

   /* Release lock */
   voiceCmsReleaseLock();

   return callHold;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelCallHold
**
**  PURPOSE:    Deletes a call transfer configuration.
**
**  PARAMETERS: ptr  - pointer to the cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelCallHold( void* ptr )
{
   CFGSIPCALLHOLD* callHold = (CFGSIPCALLHOLD*) ptr;
   BOS_ASSERT( ptr );

   cm_free( callHold->Act.pcAdminStatInfo );
   cm_free( callHold->Act.pcOperStatInfo );

   cm_free( callHold );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetHeldMedia
**
**  PURPOSE:    Gets the held media configuration.
**
**  PARAMETERS: user  - CM username
**
**  RETURNS:    New held media object.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGSIPHELDMEDIA* cmCfgGetHeldMedia( char* user )
{
   CFGSIPHELDMEDIA* heldMedia = NULL;
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, profInst;
   char tempObj[MAX_STR] = { 0 };

   if( user == NULL || strlen( user ) == 0 )
   {
      return NULL;
   }
   /* Allocate held media configuration */
   heldMedia = cm_alloc( sizeof( CFGSIPHELDMEDIA ) );

   heldMedia->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   heldMedia->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* Enable configuration */
   heldMedia->Act.bCfgStatus = BOS_TRUE;

   /* Configure dal argument */
   dispMapUserIdToVoipProfile( user, &vpInst, &profInst );
   parms.op[0] = vpInst;
   parms.op[1] = profInst;

   /* Get configuration */
   memset(tempObj, 0, sizeof(tempObj));
   voiceCmsAcquireLock();
   dalVoice_GetHeldMediaEnabled( &parms, tempObj, MAX_STR );
   voiceCmsReleaseLock();
   heldMedia->bHeldMediaEnabled = convertStringToBool( tempObj );

   return heldMedia;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelHeldMedia
**
**  PURPOSE:    Deletes a held media configuration.
**
**  PARAMETERS: ptr  - pointer to the cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelHeldMedia( void* ptr )
{
   CFGSIPHELDMEDIA* heldMedia = (CFGSIPHELDMEDIA*) ptr;
   BOS_ASSERT( ptr );

   cm_free( heldMedia->Act.pcAdminStatInfo );
   cm_free( heldMedia->Act.pcOperStatInfo );

   cm_free( heldMedia );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetEptStatus
**
**  PURPOSE:    Obtains the endpoint enable status
**
**  PARAMETERS: endpoint index
**
**  RETURNS:    Nothing.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGEPTSTATUSCFG* cmCfgGetEptStatus( int index )
{
   CFGEPTSTATUSCFG* eptStatus;

   eptStatus = cm_alloc( sizeof( CFGEPTSTATUSCFG ) );

   eptStatus->bEndpointEnabled = BOS_TRUE;
   eptStatus->bRegistered = BOS_TRUE;

   return eptStatus;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelEptStatus
**
**  PURPOSE:    Deletes endpoint enable status.
**
**  PARAMETERS: ptr  - pointer to the endpoint status cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelEptStatus( void* ptr )
{
   CFGEPTSTATUSCFG* eptStatus = ptr;
   BOS_ASSERT( ptr );

   cm_free( eptStatus );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetCodecList
**
**  PURPOSE:    Initializes the codec list configuration.
**
**  PARAMETERS: Nothing.
**
**  RETURNS:    Nothing.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGEPTCODECLIST* cmCfgGetCodecList( char* user )
{
   CFGEPTCODECLIST* codecList = NULL;
   CFGEPTCODECLIST* codecListHead = NULL;
   DAL_VOICE_PARMS parms = {0}; /* Used for dal functions */
   char tempObj[MAX_STR] = {0};
   int vpInst, netInst, i;
   char  delim[2] = ",";
   char *pToken = NULL, *pLast = NULL, *pPrefix = NULL;;
   char  tempBuf[MAX_STR];
   BOS_BOOL bWidebandCodecEnable = BOS_TRUE;

#if FORCE_PCMUA_IN_CODECLIST
   BOS_BOOL bPcmuInList = BOS_FALSE;
   BOS_BOOL bPcmaInList = BOS_FALSE;
#endif /* FORCE_PCMUA_IN_CODECLIST */
   
   if( user == NULL || strlen( user ) == 0 )
   {
      return NULL;
   }

   dispMapUserIdToSipNetwork( user, &vpInst, &netInst );
   if( vpInst == CMGR_INVALID_HANDLE || netInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to find user %s.", user ));
      return NULL;
   }

   parms.op[0] = vpInst;

   memset( tempObj, 0, MAX_STR );
   /* Acquire Lock */
   voiceCmsAcquireLock();
   dalVoice_GetWbCodecEnable( &parms, tempObj, sizeof(tempObj) );
   bWidebandCodecEnable = convertStringToBool( tempObj );

   parms.op[1] = netInst;

   memset( tempObj, 0, MAX_STR );
   dalVoice_GetSipNetworkCodecList( &parms, tempObj, MAX_STR );
   /* Release Lock */
   voiceCmsReleaseLock();

   memset( tempBuf, 0, MAX_STR );

   /* Print out the codec list, one codec at the time */
   pToken = strtok_r( tempObj, delim, &pLast );
   while ( pToken != NULL )
   {
      /* If found, check for X_BROADCOM_COM_ prefix, remove, print Codec */
      if( (pPrefix = strstr( pToken, "X_BROADCOM_COM_" )) != NULL )
      {
         snprintf( tempBuf, sizeof(tempBuf), "%s", (pPrefix + strlen( "X_BROADCOM_COM_" )) );
      }
      else
      {
         snprintf( tempBuf, sizeof(tempBuf), "%s", pToken );
      }

      /* Search through the codec-list map */
      for( i= 0; cmCodecNameList[i].uId != CMGR_INVALID_HANDLE; i++ )
      {
         if( !strcmp( tempBuf, (char*)cmCodecNameList[i].sId ) )
         {

#if FORCE_PCMUA_IN_CODECLIST
            /* Track if the preferred codec list already contains PCMA/U */
            if( cmCodecNameList[i].uId == CODEC_PCMU && bPcmuInList == BOS_FALSE )
            {
               bPcmuInList = BOS_TRUE;
            }

            if( cmCodecNameList[i].uId == CODEC_PCMA && bPcmaInList == BOS_FALSE )
            {
               bPcmaInList = BOS_TRUE;
            }
#endif /* FORCE_PCMUA_IN_CODECLIST */

            if (isWidebandCodec(cmCodecNameList[i].uId) && (bWidebandCodecEnable == BOS_FALSE))
            {
               /* Exclude wideband codecs if so configured */
               break;
            }

            /* Map the codec to a CM codectype */
            CFGCODECTYPE mappedCodecType = mapItem( cmCodecNameList[i].uId, cmCodecMap, VRG_TO_CM );
            CMINTFLOG_DEBUG(( "VRG codec %s CCTK codec %d", cmCodecNameList[i].sId, mappedCodecType ));

            /* If the codec is already included in the list, ignore the duplicate */
            {
               CFGEPTCODECLIST* pCodec = codecListHead;
               while( pCodec != NULL )
               {
                  if(pCodec->codecType == mappedCodecType)
                  {
                     mappedCodecType = CMGR_INVALID_HANDLE;
                     break;
                  }
                  pCodec = pCodec->pNext;
               }
            }

            /* If the codec doesn't exist in our VRG<->CM map yet, break from the for loop */
            if( mappedCodecType == CMGR_INVALID_HANDLE )
            {
               break;
            }

            /* If we haven't set the first codec yet, allocate and set it */
            if( codecListHead == NULL )
            {
               codecList = cm_alloc( sizeof( CFGEPTCODECLIST ) );
               codecListHead = codecList;
            }
            else
            {
               codecList->pNext = cm_alloc( sizeof( CFGEPTCODECLIST ) );
               codecList = codecList->pNext;
            }

            codecList->codecType = mappedCodecType;
            codecList->pNext = NULL;

            break;
         }
      }

      /* Reset buffer */
      memset( tempBuf, 0, MAX_STR );

      /* Find next Codec in list */
      pToken = strtok_r( NULL, delim, &pLast );
   }

#if FORCE_PCMUA_IN_CODECLIST
   /* If the codecListHead isn't set, no codec is added. */
   if( codecListHead == NULL )
   {
       codecList = cm_alloc( sizeof( CFGEPTCODECLIST ) );
       codecListHead = codecList;
       codecList->codecType = eCFG_CODECTYPE_PCMU;
       codecList->pNext = NULL;
       bPcmuInList = BOS_TRUE;
   }
   
   /* If PCMU was not in the preferred codec list, add it at the end */
   if( !bPcmuInList )
   {
      codecList->pNext = cm_alloc( sizeof( CFGEPTCODECLIST ) );
      codecList = codecList->pNext;
      codecList->codecType = eCFG_CODECTYPE_PCMU;
      codecList->pNext = NULL;
   }

   /* If PCMA was not in the preferred codec list, add it at the end */
   if( !bPcmaInList  )
   {
      codecList->pNext = cm_alloc( sizeof( CFGEPTCODECLIST ) );
      codecList = codecList->pNext;
      codecList->codecType = eCFG_CODECTYPE_PCMA;
      codecList->pNext = NULL;
   }
#endif /* FORCE_PCMUA_IN_CODECLIST */

   return codecListHead;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelCodecList
**
**  PURPOSE:    Deletes a codeclist configuration.
**
**  PARAMETERS: ptr  - pointer to the codeclist cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelCodecList( void* ptr )
{
   CFGEPTCODECLIST* codec = ptr;
   CFGEPTCODECLIST* codecNext;
   BOS_ASSERT( ptr );

   while( codec != NULL )
   {
      codecNext = codec->pNext;
      cm_free( codec );
      codec = codecNext;
   }
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetCallWait
**
**  PURPOSE:    Initializes the call wait configuration.
**
**  PARAMETERS: user  - CM username
**
**  RETURNS:    New callwait object.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGSIPCALLWAIT* cmCfgGetCallWait( char* user )
{
   CFGSIPCALLWAIT* callWait = NULL;
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, featInst;
   char tempObj[MAX_STR] = {0};

   if( user == NULL || !strlen( user ) )
      return NULL;

   dispMapUserIdToCallFeature( user, &vpInst, &featInst );
   if( vpInst == CMGR_INVALID_HANDLE || featInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }

   /* Allocate call fwd configuration */
   callWait = cm_alloc( sizeof( CFGSIPCALLWAIT ) );

   callWait->Act.pcAdminStatInfo = cm_alloc( sizeof( BOS_UINT8 ) * MAX_STR );
   callWait->Act.pcOperStatInfo = cm_alloc( sizeof( BOS_UINT8 ) * MAX_STR );

   /* Enable callwaiting tracking by CMGR */
   callWait->bNoCallWaitTracking = BOS_FALSE;

   parms.op[0] = vpInst;
   parms.op[1] = featInst;
   memset(tempObj, 0, sizeof(tempObj));

   /* Acquire lock */
   voiceCmsAcquireLock();

   dalVoice_GetVlCFCallWaiting( &parms, tempObj, sizeof(tempObj) );
   callWait->Act.bCfgStatus = convertStringToBool( tempObj );

   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetCallWaitCancelEnable( &parms, tempObj, sizeof(tempObj) );
   callWait->bCallWaitCancel = convertStringToBool( tempObj );

   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetCallWaitDisconnectTiming( &parms, tempObj, sizeof(tempObj) );
   callWait->uCallWaitDisconnectTiming = (BOS_UINT32)( atoi( tempObj ) * 1000 ); /* in ms */

   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetCallWaitNoTimeout( &parms, tempObj, sizeof(tempObj) );
   callWait->bNoCallWaitTO = convertStringToBool( tempObj );
   

   /* Release lock */
   voiceCmsReleaseLock();

   return callWait;
}

/*****************************************************************************
**  FUNCTION:   cmCfgSetCallWait
**
**  PURPOSE:    Sets a call wait configuration.  Currently sets call waiting
**              enable/disable flag.
**
**  PARAMETERS: ptr  - pointer to the cfg object.
**
**  RETURNS:    BOS_STATUS_OK if set was OK,
**              BOS_STATUS type error code otherwise.
**
**  NOTE:       This function sets the call waiting enable/disable flag
**              (can be set by 'application/simservs+xml' feature).
**              Reads CFGSIPCALLWAIT.Act.bCfgStatus
**
******************************************************************************/
static BOS_STATUS cmCfgSetCallWait( CFGSIPCALLWAIT* callWait, char* user )
{
   DAL_VOICE_PARMS parms = {0};
   int vpInst, featInst;
   char tempObj[MAX_STR] = {0};

   if( user == NULL || !strlen( user ) )
      return BOS_STATUS_ERR;

   dispMapUserIdToCallFeature( user, &vpInst, &featInst );
   if( vpInst == CMGR_INVALID_HANDLE || featInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to locate user %s", (user == NULL) ? "(null)" : user ));
      return BOS_STATUS_ERR;
   }

   parms.op[0] = vpInst;
   parms.op[1] = featInst;

   memset(tempObj, 0, sizeof(tempObj));
   if( callWait->Act.bCfgStatus )
   {
      snprintf( tempObj, sizeof(tempObj), "%s", MDMVS_YES );
   }
   else
   {
      snprintf( tempObj, sizeof(tempObj), "%s", MDMVS_NO );
   }

   /* Acquire lock */
   voiceCmsAcquireLock();

   dalVoice_SetVlCFCallWaiting( &parms, tempObj );

   /* Release lock */
   voiceCmsReleaseLock();

   return BOS_STATUS_OK;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelCallWait
**
**  PURPOSE:    Deletes a call wait configuration.
**
**  PARAMETERS: ptr  - pointer to the cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelCallWait( void* ptr )
{
   CFGSIPCALLWAIT* callWait = ptr;
   BOS_ASSERT( ptr );

   cm_free( callWait->Act.pcAdminStatInfo );
   cm_free( callWait->Act.pcOperStatInfo );

   cm_free( callWait );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetCallConferencing
**
**  PURPOSE:    Gets the threewaycall configuration.
**
**  PARAMETERS: user  - CM username
**
**  RETURNS:    New threewaycall object.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGSIPTHREEWAYCALL* cmCfgGetCallConferencing( char* user )
{
   CFGSIPTHREEWAYCALL* threeWayCall = NULL;
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, featInst, netInst;
   char tempObj[MAX_STR] = {0};

   if( user == NULL || !strlen( user ) )
      return NULL;

   dispMapUserIdToSipNetwork( user, &vpInst, &netInst );
   dispMapUserIdToCallFeature( user, &vpInst, &featInst );
   if( vpInst == CMGR_INVALID_HANDLE || featInst == CMGR_INVALID_HANDLE || netInst == CMGR_INVALID_HANDLE)
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }

   /* Allocate threewaycall configuration */
   threeWayCall = cm_alloc( sizeof( CFGSIPTHREEWAYCALL ) );

   threeWayCall->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   threeWayCall->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   threeWayCall->pConfUri = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   parms.op[0] = vpInst;
   parms.op[1] = featInst;
   parms.op[2] = DAL_VOICE_FEATURE_CODE_CONFERENCING;
   memset( tempObj, 0, sizeof(tempObj) );

   /* Acquire lock */
   voiceCmsAcquireLock();

   dalVoice_GetVlCFFeatureEnabled( &parms, tempObj, MAX_STR );

   /* The value we get from dal is the "number of max sessions allowed
      for this line". If this number is greater than 1, we can assume
      that call conferencing is available, otherwise not */
   if( convertStringToBool( tempObj ) )
   {
      threeWayCall->Act.bCfgStatus = BOS_TRUE;
   }
   else
   {
      threeWayCall->Act.bCfgStatus = BOS_FALSE;
   }

   parms.op[1] = netInst;
   parms.op[2] = 0;
   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetSipConferencingOption( &parms, tempObj, MAX_STR );
   if ( !strcmp(tempObj, MDMVS_REFERSERVER) )
   {
      threeWayCall->eConfOption = CFG_SIP_CONFERENCING_REFER_SERVER;
   }
   else if ( !strcmp(tempObj, MDMVS_REFERPARTICIPANTS) )
   {
      threeWayCall->eConfOption = CFG_SIP_CONFERENCING_REFER_PARTICIPANTS;
   }
   else
   {
      threeWayCall->eConfOption = CFG_SIP_CONFERENCING_LOCAL;
   }

   if ( threeWayCall->eConfOption == CFG_SIP_CONFERENCING_REFER_SERVER || threeWayCall->eConfOption == CFG_SIP_CONFERENCING_REFER_PARTICIPANTS )
   {
      memset(tempObj, 0, sizeof(tempObj));
      dalVoice_GetSipConferencingURI( &parms, tempObj, MAX_STR );
      snprintf( (char *) threeWayCall->pConfUri, MAX_STR, "%s", tempObj );
   }

   threeWayCall->uCallDisconnectTiming = BOS_FALSE;
   threeWayCall->bToggleEnable = BOS_FALSE;

   /* Release lock */
   voiceCmsReleaseLock();

   return threeWayCall;
}

/*****************************************************************************
**  FUNCTION:   cmCfgSetCallConferencing
**
**  PURPOSE:    Sets the threewaycall configuration. (currently only sets
**              the conference calling enable/disable flag)
**
**  PARAMETERS: confCall - conference call config to set
**              user  - CM username
**
**  RETURNS:    BOS_STATUS_OK if set was OK,
**              BOS_STATUS type error code otherwise.
**
**  NOTE:       Set the conference call configuration.
**              (currently only used for 'application/simservs+xml' feature)
**              Reads CFGSIPTHREEWAYCALL.Act.bCfgStatus
**
******************************************************************************/
static BOS_STATUS cmCfgSetCallConferencing( CFGSIPTHREEWAYCALL* confCall, char* user )
{
   DAL_VOICE_PARMS parms = { 0 } ; /* Used for dal functions */
   int vpInst, featInst;
   char tempObj[MAX_STR] = { 0 };

   if( user == NULL || !strlen( user ) )
   {
      CMINTFLOG_ERROR(( "user is NULL or empty!" ));
      return BOS_STATUS_ERR;
   }

   if( confCall == NULL )
   {
      CMINTFLOG_ERROR(( "confCall is NULL!" ));
      return BOS_STATUS_ERR;
   }

   dispMapUserIdToCallFeature( user, &vpInst, &featInst );
   if( vpInst == CMGR_INVALID_HANDLE || featInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return BOS_STATUS_ERR;
   }

   parms.op[0] = vpInst;
   parms.op[1] = featInst;
   parms.op[2] = DAL_VOICE_FEATURE_CODE_CONFERENCING;

   memset(tempObj, 0, sizeof(tempObj));
   if( confCall->Act.bCfgStatus )
   {
      snprintf( tempObj, sizeof(tempObj), "%s", MDMVS_YES );
   }
   else
   {
      snprintf( tempObj, sizeof(tempObj), "%s", MDMVS_NO );
   }

   /* Acquire lock */
   voiceCmsAcquireLock();

   dalVoice_SetVlCFFeatureEnabled( &parms, tempObj );

   /* Release lock */
   voiceCmsReleaseLock();

   return BOS_STATUS_OK;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelCallConferencing
**
**  PURPOSE:    Deletes a threewaycall configuration.
**
**  PARAMETERS: ptr  - pointer to the cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelCallConferencing( void* ptr )
{
   CFGSIPTHREEWAYCALL* threeWayCall = (CFGSIPTHREEWAYCALL*) ptr;
   BOS_ASSERT( ptr );

   cm_free( threeWayCall->Act.pcAdminStatInfo );
   cm_free( threeWayCall->Act.pcOperStatInfo );
   cm_free( threeWayCall->pConfUri);

   cm_free( threeWayCall );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetCallTransfer
**
**  PURPOSE:    Gets the call transfer configuration.
**
**  PARAMETERS: user  - CM username
**
**  RETURNS:    New call transfer object.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGSIPCALLXFER* cmCfgGetCallTransfer( char* user )
{
   CFGSIPCALLXFER* callTransfer = NULL;
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, featInst;
   char tempObj[MAX_STR] = { 0 };
   CmsRet ret;

   if( user == NULL || !strlen( user ) )
      return NULL;

   dispMapUserIdToCallFeature( user, &vpInst, &featInst );
   if( vpInst == CMGR_INVALID_HANDLE || featInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }

   /* Allocate call transfer configuration */
   callTransfer = cm_alloc( sizeof( CFGSIPCALLXFER ) );
   callTransfer->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   callTransfer->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   parms.op[0] = vpInst;
   parms.op[1] = featInst;
   parms.op[2] = DAL_VOICE_FEATURE_CODE_TRANSFER;

   /* Acquire lock */
   voiceCmsAcquireLock();

   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetVlCFFeatureEnabled( &parms, tempObj, MAX_STR );
   callTransfer->Act.bCfgStatus = convertStringToBool( tempObj );

   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetCXNtfyTimeout(&parms, tempObj, sizeof(tempObj));
   callTransfer->uNotifyTO = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                               ? atoi( tempObj ) * CMGR_MSEC_2_SEC_DIVIDER
                               : 0 );

   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetCXEndOnNotify( &parms, tempObj, MAX_STR );
   callTransfer->bEndOnNotify = convertStringToBool( tempObj );

   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetCXInDialogRefer( &parms, tempObj, MAX_STR );
   callTransfer->bInDialogRefer = convertStringToBool( tempObj );

   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetCXIncomingOnly( &parms, tempObj, MAX_STR );
   callTransfer->bIncomingOnly = convertStringToBool( tempObj );

   /* Release lock */
   voiceCmsReleaseLock();

   return callTransfer;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelCallTransfer
**
**  PURPOSE:    Deletes a call transfer configuration.
**
**  PARAMETERS: ptr  - pointer to the cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelCallTransfer( void* ptr )
{
   CFGSIPCALLXFER* callTransfer = (CFGSIPCALLXFER*) ptr;
   BOS_ASSERT( ptr );

   cm_free( callTransfer->Act.pcAdminStatInfo );
   cm_free( callTransfer->Act.pcOperStatInfo );

   cm_free( callTransfer );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetCallBarring
**
**  PURPOSE:    Gets the call barring configuration.
**
**  PARAMETERS: user  - CM username
**
**  RETURNS:    New call barring object.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGSIPCALLBARR* cmCfgGetCallBarring( char* user )
{
   CFGSIPCALLBARR* callBarring = NULL;
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, featInst;
   char tempObj[MAX_STR] = {0};

   if( user == NULL || !strlen( user ) )
      return NULL;

   dispMapUserIdToCallFeature( user, &vpInst, &featInst );
   if( vpInst == CMGR_INVALID_HANDLE || featInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }

   /* Allocate barring configuration */
   callBarring = cm_alloc( sizeof( CFGSIPCALLBARR ) );

   callBarring->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   callBarring->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   callBarring->pcBarringPIN = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   parms.op[0] = vpInst;
   parms.op[1] = featInst;
   parms.op[2] = DAL_VOICE_FEATURE_CODE_CALL_BARRING;

   memset( tempObj, 0, sizeof(tempObj) );
   /* Acquire lock */
   voiceCmsAcquireLock();

   dalVoice_GetVlCFFeatureEnabled( &parms, tempObj, MAX_STR );

   if( convertStringToBool( tempObj ) )
   {
      callBarring->Act.bCfgStatus = BOS_TRUE;
   }
   else
   {
      callBarring->Act.bCfgStatus = BOS_FALSE;
   }

   callBarring->bBarrAll = BOS_FALSE;
   callBarring->bBarrDm = BOS_FALSE;

   /* Get the call barring PIN */
   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetVlCFCallBarringPin( &parms, tempObj, MAX_STR );
   snprintf( (char *) callBarring->pcBarringPIN, MAX_STR, "%s", tempObj );

   /* Get the call barring mode */
   memset( tempObj, 0, sizeof(tempObj));
   dalVoice_GetVlCFCallBarringMode( &parms, tempObj, MAX_STR );

   /* These modes are defined in dal and in voiceCmInterfaceFeature.h */
   if( strcmp( tempObj, CALL_BARRING_MODE_ALL ) == 0 )
   {
      callBarring->bBarrAll = BOS_TRUE;
   }
   else if( strcmp( tempObj, CALL_BARRING_MODE_DIGITMAP ) == 0 )
   {
      callBarring->bBarrDm = BOS_TRUE;
   }

   /* Release lock */
   voiceCmsReleaseLock();

   return callBarring;
}


/*****************************************************************************
**  FUNCTION:   cmCfgSetCallBarring
**
**  PURPOSE:    Sets a call barring configuration.
**
**  PARAMETERS: ptr  - pointer to the cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static BOS_STATUS cmCfgSetCallBarring( CFGSIPCALLBARR* callBarring, char* user )
{
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, featInst;

   if( callBarring == NULL )
   {
      CMINTFLOG_ERROR(( "Null parameter." ));
      return BOS_STATUS_ERR;
   }

   if( user == NULL || !strlen( user ) )
      return BOS_STATUS_ERR;

   dispMapUserIdToCallFeature( user, &vpInst, &featInst );
   if( vpInst == CMGR_INVALID_HANDLE || featInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return BOS_STATUS_ERR;
   }

   parms.op[0] = vpInst;
   parms.op[1] = featInst;

   /* Acquire lock */
   voiceCmsAcquireLock();

   if( callBarring->bBarrAll == BOS_TRUE )
   {
      dalVoice_SetVlCFCallBarringMode( &parms, CALL_BARRING_MODE_ALL );
   }
   else if( callBarring->bBarrDm == BOS_TRUE )
   {
      dalVoice_SetVlCFCallBarringMode( &parms, CALL_BARRING_MODE_DIGITMAP );
   }
   else
   {
      dalVoice_SetVlCFCallBarringMode( &parms, CALL_BARRING_MODE_OFF );
   }

   /* Release lock */
   voiceCmsReleaseLock();

   return BOS_STATUS_OK;
}


/*****************************************************************************
**  FUNCTION:   cmCfgDelCallBarring
**
**  PURPOSE:    Deletes a call barring configuration.
**
**  PARAMETERS: ptr  - pointer to the cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelCallBarring( void* ptr )
{
   CFGSIPCALLBARR* callBarring = (CFGSIPCALLBARR*) ptr;
   BOS_ASSERT( ptr );

   cm_free( callBarring->Act.pcAdminStatInfo );
   cm_free( callBarring->Act.pcOperStatInfo );
   cm_free( callBarring->pcBarringPIN );

   cm_free( callBarring );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetCallReturn
**
**  PURPOSE:    Gets the call return configuration.
**
**  PARAMETERS: user  - CM username
**
**  RETURNS:    New call return object.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGSIPAUTOCALL* cmCfgGetCallReturn( char* user )
{
   CFGSIPAUTOCALL* callReturn = NULL;
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, featInst;
   char tempObj[MAX_STR] = {0};

   if( user == NULL || !strlen( user ) )
      return NULL;

   dispMapUserIdToCallFeature( user, &vpInst, &featInst );
   if( vpInst == CMGR_INVALID_HANDLE || featInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }

   parms.op[0] = vpInst;
   parms.op[1] = featInst;
   parms.op[2] = DAL_VOICE_FEATURE_CODE_CALLRETURN;

   /* Allocate call return configuration */
   callReturn = cm_alloc( sizeof( CFGSIPAUTOCALL ) );
   callReturn->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   callReturn->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   callReturn->uTimer = 0;
   callReturn->uSpRingDuration = 0;
   callReturn->uMaxSubSend = 0;
   callReturn->uMaxSubRec = 0;

   memset(tempObj, 0, sizeof(tempObj));
   /* Acquire lock */
   voiceCmsAcquireLock();

   dalVoice_GetVlCFFeatureEnabled( &parms, tempObj, MAX_STR );

   /* Release lock */
   voiceCmsReleaseLock();

   CMINTFLOG_DEBUG(( "call feature status %s.", tempObj ));
   if( convertStringToBool( tempObj ) )
   {
      callReturn->Act.bCfgStatus = BOS_TRUE;
   }
   else
   {
      callReturn->Act.bCfgStatus = BOS_FALSE;
   }

   return callReturn;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelCallReturn
**
**  PURPOSE:    Deletes a call return configuration.
**
**  PARAMETERS: ptr  - pointer to the cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelCallReturn( void* ptr )
{
   CFGSIPAUTOCALL* callReturn = (CFGSIPAUTOCALL*) ptr;
   BOS_ASSERT( ptr );

   cm_free( callReturn->Act.pcAdminStatInfo );
   cm_free( callReturn->Act.pcOperStatInfo );

   cm_free( callReturn );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetCallRedial
**
**  PURPOSE:    Gets the call redial configuration.
**
**  PARAMETERS: user  - CM username
**
**  RETURNS:    New call redial object.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGSIPAUTOCALL* cmCfgGetCallRedial( char* user )
{
   CFGSIPAUTOCALL* callRedial = NULL;
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, featInst;
   char tempObj[MAX_STR] = {0};

   if( user == NULL || !strlen( user ) )
      return NULL;

   dispMapUserIdToCallFeature( user, &vpInst, &featInst );
   if( vpInst == CMGR_INVALID_HANDLE || featInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }

   parms.op[0] = vpInst;
   parms.op[1] = featInst;
   parms.op[2] = DAL_VOICE_FEATURE_CODE_CALLREDIAL;

   /* Allocate call redial configuration */
   callRedial = cm_alloc( sizeof( CFGSIPAUTOCALL ) );
   callRedial->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   callRedial->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   callRedial->uTimer = 0;
   callRedial->uSpRingDuration = 0;
   callRedial->uMaxSubSend = 0;
   callRedial->uMaxSubRec = 0;

   memset(tempObj, 0, sizeof(tempObj));
   /* Acquire lock */
   voiceCmsAcquireLock();

   dalVoice_GetVlCFFeatureEnabled( &parms, tempObj, MAX_STR );
   /* Release lock */
   voiceCmsReleaseLock();

   if( convertStringToBool( tempObj ) )
   {
      callRedial->Act.bCfgStatus = BOS_TRUE;
   }
   else
   {
      callRedial->Act.bCfgStatus = BOS_FALSE;
   }
   return callRedial;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelCallRedial
**
**  PURPOSE:    Deletes a call redial configuration.
**
**  PARAMETERS: ptr  - pointer to the cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelCallRedial( void* ptr )
{
   CFGSIPAUTOCALL* callRedial = (CFGSIPAUTOCALL*) ptr;
   BOS_ASSERT( ptr );

   cm_free( callRedial->Act.pcAdminStatInfo );
   cm_free( callRedial->Act.pcOperStatInfo );

   cm_free( callRedial );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetCallIdStatus
**
**  PURPOSE:    Gets the call id outgoing status configuration.
**
**  PARAMETERS: user  - CM username
**
**  RETURNS:    New call id status object.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGSIPCID* cmCfgGetCallIdStatus( char* user )
{
   CFGSIPCID* callIdStatus = NULL;
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, featInst;
   char tempObj[MAX_STR] = {0};

   if( user == NULL || !strlen( user ) )
      return NULL;

   dispMapUserIdToCallFeature( user, &vpInst, &featInst );
   if( vpInst == CMGR_INVALID_HANDLE || featInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }

   parms.op[0] = vpInst;
   parms.op[1] = featInst;
   parms.op[2] = DAL_VOICE_FEATURE_CODE_ANON_CALL;

   /* Allocate outgoing Caller ID configuration */
   callIdStatus = cm_alloc( sizeof( CFGSIPCID ) );

   callIdStatus->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   callIdStatus->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* Enable call ID outgoing display configuration */
   callIdStatus->Act.bCfgStatus = BOS_TRUE;
   callIdStatus->sPPS = CFG_SIP_CID_PPS_PUBLIC;

   /* Initialize defaults */
   callIdStatus->bNotCritical = BOS_FALSE;
   callIdStatus->bForcePublic = BOS_FALSE;

   /* Acquire lock */
   voiceCmsAcquireLock();

   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetVlCFFeatureEnabled( &parms, tempObj, MAX_STR );

   if( convertStringToBool( tempObj ) )
   {
      /* Enable per-line anonymous calling */
      callIdStatus->sPPS = CFG_SIP_CID_PPS_ANONYMOUS;
   }
   /* Release lock */
   voiceCmsReleaseLock();

   return callIdStatus;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelCallIdStatus
**
**  PURPOSE:    Deletes a call id status configuration.
**
**  PARAMETERS: ptr  - pointer to the cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelCallIdStatus( void* ptr )
{
   CFGSIPCID* callIdStatus = (CFGSIPCID*) ptr;
   BOS_ASSERT( ptr );

   cm_free( callIdStatus->Act.pcAdminStatInfo );
   cm_free( callIdStatus->Act.pcOperStatInfo );

   cm_free( callIdStatus );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetCallIdConf
**
**  PURPOSE:    Gets the incoming call id display configuration.
**
**  PARAMETERS: user  - CM username
**
**  RETURNS:    New call id status object.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGSIPCIDDISPLAY* cmCfgGetCallIdConf( char* user )
{
   CFGSIPCIDDISPLAY* callId = NULL;
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, featInst;
   char tempObj[MAX_STR] = { 0 };
   CmsRet ret;

   if( user == NULL || !strlen( user ) )
      return NULL;

   dispMapUserIdToCallFeature( user, &vpInst, &featInst );
   if( vpInst == CMGR_INVALID_HANDLE || featInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }

   parms.op[0] = vpInst;
   parms.op[1] = featInst;
   
   /* Allocate configuration */
   callId = cm_alloc( sizeof( CFGSIPCIDDISPLAY ) );
   callId->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   callId->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   callId->pcDefCountry = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* Set call id configuration */
   callId->Act.bCfgStatus = BOS_TRUE; /* Enable the configuration            */

   /* Acquire lock */
   voiceCmsAcquireLock();

   memset( tempObj, 0, sizeof( tempObj ) );
   ret = dalVoice_GetVlCFCallId( &parms, tempObj, sizeof( tempObj ) );
   callId->bCNDActStat = convertStringToBool( tempObj );

   memset( tempObj, 0, sizeof( tempObj ) );
   ret = dalVoice_GetVlCFCallIdName( &parms, tempObj, sizeof( tempObj ) );
   callId->bCNAMDActStat = convertStringToBool( tempObj );

   dalVoice_GetCIDDisDefCountry( &parms, (char *)callId->pcDefCountry, MAX_STR );

   memset( tempObj, 0, sizeof( tempObj ) );
   ret = dalVoice_GetCIDDisCIDCWActStat( &parms, tempObj, sizeof( tempObj ) );
   callId->bCIDCWBlock = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                           ? !convertStringToBool(tempObj)
                           : BOS_FALSE );

   memset( tempObj, 0, sizeof( tempObj ) );
   ret = dalVoice_GetCIDDisDSTInfo( &parms, tempObj, sizeof( tempObj ) );
   convertDSTInfoToTimeAdj(tempObj, &callId->sTimeAdj, &callId->sDSTTimeAdj);

   /* Release lock */
   voiceCmsReleaseLock();

   CMINTFLOG_DEBUG(( "sTimeAdj(%d), sDSTTimeAdj(%d)", callId->sTimeAdj, callId->sDSTTimeAdj ));

   return callId;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelCallIdStatus
**
**  PURPOSE:    Deletes a call id display configuration.
**
**  PARAMETERS: ptr  - pointer to the cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelCallIdConf( void* ptr )
{
   CFGSIPCIDDISPLAY* callId = (CFGSIPCIDDISPLAY*) ptr;
   BOS_ASSERT( ptr );

   cm_free( callId->Act.pcAdminStatInfo );
   cm_free( callId->Act.pcOperStatInfo );
   cm_free( callId->pcDefCountry );

   cm_free( callId );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetCallIdBlockOnce
**
**  PURPOSE:    Gets the call id one-time blocking configuration.
**
**  PARAMETERS: user  - CM username
**
**  RETURNS:    New call id status object.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGSIPCIDBLOCK* cmCfgGetCallIdBlockOnce( char* user )
{
   CFGSIPCIDBLOCK* callIdBlock = NULL;
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, featInst;
   char tempObj[MAX_STR] = { 0 };

   if( user == NULL || !strlen( user ) )
      return NULL;

   dispMapUserIdToCallFeature( user, &vpInst, &featInst );
   if( vpInst == CMGR_INVALID_HANDLE || featInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }

   /* Allocate call ID one-time blocking configuration */
   callIdBlock = cm_alloc( sizeof( CFGSIPCIDBLOCK ) );

   callIdBlock->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   callIdBlock->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* Configure dal argument */
   parms.op[0] = vpInst;
   parms.op[1] = featInst;

   /* Get configuration */
   memset(tempObj, 0, sizeof(tempObj));
   voiceCmsAcquireLock();
   dalVoice_GetCIDCBlkStatus( &parms, tempObj, MAX_STR );
   voiceCmsReleaseLock();
   callIdBlock->Act.bCfgStatus = convertStringToBool( tempObj );

   return callIdBlock;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelCallIdBlockOnce
**
**  PURPOSE:    Deletes a call id block-once configuration.
**
**  PARAMETERS: ptr  - pointer to the cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelCallIdBlockOnce( void* ptr )
{
   CFGSIPCIDBLOCK* callIdBlock = (CFGSIPCIDBLOCK*) ptr;
   BOS_ASSERT( ptr );

   cm_free( callIdBlock->Act.pcAdminStatInfo );
   cm_free( callIdBlock->Act.pcOperStatInfo );

   cm_free( callIdBlock );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetCallIdUnblockOnce
**
**  PURPOSE:    Gets the call id one-time unblocking configuration.
**
**  PARAMETERS: user  - CM username
**
**  RETURNS:    New call id object.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGSIPCIDDEL* cmCfgGetCallIdUnblockOnce( char* user )
{
   CFGSIPCIDDEL* callIdUnblock = NULL;
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, featInst;
   char tempObj[MAX_STR] = { 0 };

   if( user == NULL || !strlen( user ) )
      return NULL;

   dispMapUserIdToCallFeature( user, &vpInst, &featInst );
   if( vpInst == CMGR_INVALID_HANDLE || featInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }

   /* Allocate call ID one-time unblocking configuration */
   callIdUnblock = cm_alloc( sizeof( CFGSIPCIDDEL ) );

   callIdUnblock->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   callIdUnblock->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* Configure dal argument */
   parms.op[0] = vpInst;
   parms.op[1] = featInst;

   /* Get configuration */
   memset(tempObj, 0, sizeof(tempObj));
   voiceCmsAcquireLock();
   dalVoice_GetCIDDelStatus( &parms, tempObj, MAX_STR );
   voiceCmsReleaseLock();
   callIdUnblock->Act.bCfgStatus = convertStringToBool( tempObj );

   return callIdUnblock;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelCallIdUnblockOnce
**
**  PURPOSE:    Deletes a call id unblock-once configuration.
**
**  PARAMETERS: ptr  - pointer to the cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelCallIdUnblockOnce( void* ptr )
{
   CFGSIPCIDDEL* callIdUnblock = (CFGSIPCIDDEL*) ptr;
   BOS_ASSERT( ptr );

   cm_free( callIdUnblock->Act.pcAdminStatInfo );
   cm_free( callIdUnblock->Act.pcOperStatInfo );

   cm_free( callIdUnblock );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetAnonCallRejection
**
**  PURPOSE:    Gets the anonymous call rejection configuration.
**
**  PARAMETERS: user  - CM username
**
**  RETURNS:    New anon. call rejection object.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGSIPACR* cmCfgGetAnonCallRejection( char* user )
{
   CFGSIPACR* callReject = NULL;
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, featInst;
   char tempObj[MAX_STR] = {0};

   if( user == NULL || !strlen( user ) )
      return NULL;

   dispMapUserIdToCallFeature( user, &vpInst, &featInst );
   if( vpInst == CMGR_INVALID_HANDLE || featInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }

   parms.op[0] = vpInst;
   parms.op[1] = featInst;
   parms.op[2] = DAL_VOICE_FEATURE_CODE_ANON_REJECT;

   /* Allocate anonymous call rejection configuration */
   callReject = cm_alloc( sizeof( CFGSIPACR ) );

   callReject->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   callReject->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   memset(tempObj, 0, sizeof(tempObj));
   /* Acquire lock */
   voiceCmsAcquireLock();

   dalVoice_GetVlCFFeatureEnabled( &parms, tempObj, MAX_STR );

   /* Release lock */
   voiceCmsReleaseLock();

   if( convertStringToBool( tempObj ) )
   {
      callReject->Act.bCfgStatus = BOS_TRUE;
   }
   else
   {
      callReject->Act.bCfgStatus = BOS_FALSE;
   }

   callReject->bLocalAcrEnabled = BOS_TRUE;

   return callReject;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelAnonCallRejection
**
**  PURPOSE:    Deletes an anonymous call rejection configuration.
**
**  PARAMETERS: ptr  - pointer to the cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelAnonCallRejection( void* ptr )
{
   CFGSIPACR* callReject = (CFGSIPACR*) ptr;
   BOS_ASSERT( ptr );

   cm_free( callReject->Act.pcAdminStatInfo );
   cm_free( callReject->Act.pcOperStatInfo );

   cm_free( callReject );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetDoNotDisturb
**
**  PURPOSE:    Gets the do not disturb configuration.
**
**  PARAMETERS: user  - CM username
**
**  RETURNS:    New DND object.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGSIPDND* cmCfgGetDoNotDisturb( char* user )
{
   CFGSIPDND* dnd = NULL;
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, featInst;
   char tempObj[MAX_STR] = {0};

   if( user == NULL || !strlen( user ) )
      return NULL;

   dispMapUserIdToCallFeature( user, &vpInst, &featInst );
   if( vpInst == CMGR_INVALID_HANDLE || featInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }

   parms.op[0] = vpInst;
   parms.op[1] = featInst;
   parms.op[2] = DAL_VOICE_FEATURE_CODE_DND;

   /* Allocate Do Not Disturb configuration */
   dnd = cm_alloc( sizeof( CFGSIPDND ) );

   dnd->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   dnd->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   memset(tempObj, 0, sizeof(tempObj));
   /* Acquire lock */
   voiceCmsAcquireLock();

   dalVoice_GetVlCFFeatureEnabled( &parms, tempObj, sizeof(tempObj) );

   /* Release lock */
   voiceCmsReleaseLock();

   if( convertStringToBool( tempObj ) )
   {
      dnd->Act.bCfgStatus = BOS_TRUE;
   }
   else
   {
      dnd->Act.bCfgStatus = BOS_FALSE;
   }

   return dnd;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelDoNotDisturb
**
**  PURPOSE:    Deletes an anonymous call rejection configuration.
**
**  PARAMETERS: ptr  - pointer to the cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelDoNotDisturb( void* ptr )
{
   CFGSIPDND* dnd = (CFGSIPDND*) ptr;
   BOS_ASSERT( ptr );

   cm_free( dnd->Act.pcAdminStatInfo );
   cm_free( dnd->Act.pcOperStatInfo );

   cm_free( dnd );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetWarmLine
**
**  PURPOSE:    Gets the warm line configuration.
**
**  PARAMETERS: user  - CM username
**
**  RETURNS:    New warm line object.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGSIPHOTLINE* cmCfgGetWarmLine( char* user )
{
   CFGSIPHOTLINE* warmLine = NULL;
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, featInst;
   char tempObj[MAX_STR] = { 0 };
   CmsRet ret;

   if( user == NULL || !strlen( user ) )
      return NULL;

   dispMapUserIdToCallFeature( user, &vpInst, &featInst );
   if( vpInst == CMGR_INVALID_HANDLE || featInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }

   parms.op[0] = vpInst;
   parms.op[1] = featInst;
   parms.op[2] = DAL_VOICE_FEATURE_CODE_WARM_LINE;

   /* Allocate warm line configuration */
   warmLine = cm_alloc( sizeof( CFGSIPHOTLINE ) );

   warmLine->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   warmLine->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   warmLine->pHotLineUri = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* Set default warm-line values */
   warmLine->bDisableHfFeat = BOS_FALSE;

   /* Acquire lock */
   voiceCmsAcquireLock();

   /* Set warmline uri to local uri */
   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetVlCFWarmLineNum( &parms, tempObj, MAX_STR );
   snprintf( (char *)warmLine->pHotLineUri, MAX_STR, "%s", tempObj );

   CMINTFLOG_DEBUG(( "hot line uri %s.", warmLine->pHotLineUri ));

   /* Get feature enabled status */
   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetVlCFFeatureEnabled( &parms, tempObj, MAX_STR );
   warmLine->Act.bCfgStatus = convertStringToBool( tempObj );

   CMINTFLOG_DEBUG(( "hot line enable status %s.", tempObj ));

   /* Get feature started status */
   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetVlCFFeatureStarted( &parms, tempObj, MAX_STR );
   warmLine->bStarted = convertStringToBool( tempObj );

   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetWarmLineOffhookTimer(&parms, tempObj, sizeof(tempObj));
   warmLine->uOffHookTimer = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                               ? atoi( tempObj ) * CMGR_MSEC_2_SEC_DIVIDER
                               : 0 );

   /* Release lock */
   voiceCmsReleaseLock();

   return warmLine;
}

/*****************************************************************************
**  FUNCTION:   cmCfgSetWarmLine
**
**  PURPOSE:    Sets a warm line configuration.  Currently sets warm line
**              enable/disable flag, and feature started flag.
**
**  PARAMETERS: ptr  - pointer to the cfg object.
**
**  RETURNS:    BOS_STATUS_OK if set was OK,
**              BOS_STATUS type error code otherwise.
**
**  NOTE:       This function sets warm line enable/disable flag.
**              (can be set by 'application/simservs+xml' feature)
**              Reads CFGSIPHOTLINE.Act.bCfgStatus
**
**              This function sets warm line started flag.
**              Reads CFGSIPHOTLINE.bStarted
**
******************************************************************************/
static BOS_STATUS cmCfgSetWarmLine( CFGSIPHOTLINE* warmLine, char* user )
{
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, featInst;
   char tempObj[MAX_TR104_OBJ_SIZE] = {0};

   if( warmLine == NULL )
   {
      CMINTFLOG_ERROR(( "Null parameter." ));
      return BOS_STATUS_ERR;
   }

   if( user == NULL || !strlen( user ) )
      return BOS_STATUS_ERR;

   dispMapUserIdToCallFeature( user, &vpInst, &featInst );
   if( vpInst == CMGR_INVALID_HANDLE || featInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return BOS_STATUS_ERR;
   }
   parms.op[0] = vpInst;
   parms.op[1] = featInst;
   parms.op[2] = DAL_VOICE_FEATURE_CODE_WARM_LINE;

   if ( warmLine->bStarted )
   {
      snprintf( tempObj, sizeof(tempObj), "%s", MDMVS_YES );
   }
   else
   {
      snprintf( tempObj, sizeof(tempObj), "%s", MDMVS_NO );
   }

   /* Acquire lock */
   voiceCmsAcquireLock();

   /* Only set the started flag for now.  Others can be added later. */
   dalVoice_SetVlCFFeatureStarted( &parms, tempObj );

   /* Set feature flag */
   memset( tempObj, 0, sizeof(tempObj) );
   if ( warmLine->Act.bCfgStatus )
   {
      snprintf( tempObj, sizeof(tempObj), "%s", MDMVS_YES );
   }
   else
   {
      snprintf( tempObj, sizeof(tempObj), "%s", MDMVS_NO );
   }

   dalVoice_SetVlCFFeatureEnabled( &parms, tempObj );

   /* Release lock */
   voiceCmsReleaseLock();

   return BOS_STATUS_OK;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelWarmLine
**
**  PURPOSE:    Deletes a warm line configuration.
**
**  PARAMETERS: ptr  - pointer to the cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelWarmLine( void* ptr )
{
   CFGSIPHOTLINE* warmLine = (CFGSIPHOTLINE*) ptr;
   BOS_ASSERT( ptr );

   cm_free( warmLine->Act.pcAdminStatInfo );
   cm_free( warmLine->Act.pcOperStatInfo );
   cm_free( warmLine->pHotLineUri );

   cm_free( warmLine );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetMwi
**
**  PURPOSE:    Gets the MWI configuration.
**
**  PARAMETERS: user  - CM username
**
**  RETURNS:    New MWI object.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGSIPMWI* cmCfgGetMwi( char* user )
{
   CFGSIPMWI* mwi = NULL;
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, featInst, netInst;
   char tempObj[MAX_STR] = { 0 };
   BOS_BOOL bIsModeSet = BOS_FALSE;
   CmsRet ret;

   if( user == NULL || !strlen( user ))
   {
      return NULL;
   }

   dispMapUserIdToCallFeature( user, &vpInst, &featInst );
   if( vpInst == CMGR_INVALID_HANDLE || featInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }

   /* Allocate MWI configuration */
   mwi = cm_alloc( sizeof( CFGSIPMWI ) );

   mwi->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   mwi->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   mwi->pcMwiSrvDomain = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   parms.op[0] = vpInst;
   parms.op[1] = featInst;

   bIsModeSet = voiceUtilIsComcastMode();

   /* Acquire lock */
   voiceCmsAcquireLock();

   memset( tempObj, 0, sizeof(tempObj) );
   ret = dalVoice_GetVlCFMWIEnable( &parms, tempObj, MAX_STR );
   mwi->Act.bCfgStatus = convertStringToBool( tempObj );

   memset( tempObj, 0, sizeof(tempObj) );
   ret = dalVoice_GetVlCFVisualMWI( &parms, tempObj, MAX_STR );
   if( ret == CMSRET_SUCCESS && strlen(tempObj) )
   {
      mwi->bRemoveVMWI = !( convertStringToBool( tempObj ) );
   }
   else
   {
      mwi->bRemoveVMWI = BOS_FALSE;
   }

   /* Release lock */
   voiceCmsReleaseLock();

   dispMapUserIdToSipNetwork( user, &vpInst, &netInst );
   if( vpInst == CMGR_INVALID_HANDLE || netInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      cmCfgDelMwi( mwi );
      return NULL;
   }

   parms.op[0] = vpInst;
   parms.op[1] = netInst;

   /* Acquire lock */
   voiceCmsAcquireLock();

   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetNfMWISubDuration(&parms, tempObj, sizeof(tempObj));
   mwi->uSubDuration = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                         ? atoi( tempObj )
                         : 0 );
   if ( bIsModeSet )
   {
      /* Bounds check:
       * T1: Minimum subscription timer = 60 seconds
       * T3: Maximum subscription timer = 86400 seconds
       */
      if ( mwi->uSubDuration < SUBSCRIBE_MIN_TIMER_SECS )
      {
         mwi->uSubDuration = SUBSCRIBE_MIN_TIMER_SECS;
      }
      else if ( mwi->uSubDuration > SUBSCRIBE_MAX_TIMER_SECS )
      {
         mwi->uSubDuration = SUBSCRIBE_MAX_TIMER_SECS ;
      }
   }

   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetNfMWISubRetryTimer(&parms, tempObj, sizeof(tempObj));
   mwi->uMWISubRetryTimer = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                         ? atoi( tempObj )
                         : 0 );

   /* Load MWI server address, port. */
   mwi->bMwiSrvSet = BOS_FALSE;

   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetNfMWIAddr(&parms, tempObj, sizeof(tempObj));
   if ( CMSRET_SUCCESS == ret
        && strnlen( tempObj, sizeof(tempObj) )
        && strncmp( tempObj, ZERO_IP_ADDRESS_V4, sizeof(tempObj) )
        && strncmp( tempObj, ZERO_IP_ADDRESS_V6, sizeof(tempObj) )
      )
   {
      /* MWI address could be IPv4 or IPv6 */
      if ( BOS_STATUS_OK == bosIpAddrCreateFromStr( tempObj, &mwi->mwiSrvAddr ) )
      {
         mwi->bMwiSrvSet = BOS_TRUE;
      }
      else
      {
         /* The MWI server address is a FQDN. */
         snprintf( (char *) mwi->pcMwiSrvDomain, MAX_STR, "%s", tempObj );
         mwi->bMwiSrvSet = BOS_TRUE;
      }
   }

   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetNfMWIAddrPort(&parms, tempObj, sizeof(tempObj));
   mwi->uSIPPort = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                      ? atoi( tempObj )
                      : 0 );

   /* MWI Stutter Tone */
   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetNfMWIStutterToneEnabled(&parms, tempObj, sizeof(tempObj));
   mwi->bStutterTone = convertStringToBool(tempObj);

   /* Release lock */
   voiceCmsReleaseLock();

   mwi->bNoOffhookMWI = BOS_TRUE;

   return mwi;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelMwi
**
**  PURPOSE:    Deletes MWI configuration.
**
**  PARAMETERS: ptr  - pointer to the cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelMwi( void* ptr )
{
   CFGSIPMWI* pMwi = (CFGSIPMWI*) ptr;
   BOS_ASSERT( ptr );

   cm_free( pMwi->Act.pcAdminStatInfo );
   cm_free( pMwi->Act.pcOperStatInfo );
   cm_free( pMwi->pcMwiSrvDomain );

   cm_free( pMwi );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetUnsolicitedMwi
**
**  PURPOSE:    Gets the blind MWI configuration.
**
**  PARAMETERS: user  - CM username
**
**  RETURNS:    New blind MWI object.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGSIPUNSOLICITEDNOTIFY* cmCfgGetUnsolicitedMwi( char* user )
{
   CFGSIPUNSOLICITEDNOTIFY* bmwi = NULL;
   DAL_VOICE_PARMS parms = {0}; /* Used for dal functions */
   int vpInst, clientInst;
   char tempObj[MAX_STR] = {0};

   if( user == NULL || !strlen( user ))
   {
      CMINTFLOG_ERROR(( "empty user id" ));
      return NULL;
   }

   /* Find the sip client */
   dispMapUserIdToSipClient( user, &vpInst, &clientInst );
   if( vpInst == CMGR_INVALID_HANDLE || clientInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to locate CCTK user %s in MDM", user ));
      return NULL;
   }
   else
   {
      parms.op[0] = vpInst;
      parms.op[1] = clientInst;
   }

   /* Allocate blind MWI configuration */
   bmwi = cm_alloc( sizeof( CFGSIPUNSOLICITEDNOTIFY ) );

   bmwi->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   bmwi->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   memset(tempObj, 0, sizeof(tempObj));

   /* Acquire lock */
   voiceCmsAcquireLock();

   dalVoice_GetAllowUnsolicitedMWIEvent( &parms, tempObj, MAX_STR );

   /* Release lock */
   voiceCmsReleaseLock();

   if( convertStringToBool( tempObj ) )
   {
      bmwi->Act.bCfgStatus = BOS_TRUE;
   }
   else
   {
      bmwi->Act.bCfgStatus = BOS_FALSE;
   }

   return bmwi;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelUnsolicitedMwi
**
**  PURPOSE:    Deletes blind MWI configuration.
**
**  PARAMETERS: ptr  - pointer to the cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelUnsolicitedMwi( void* ptr )
{
   CFGSIPUNSOLICITEDNOTIFY* pBmwi = (CFGSIPUNSOLICITEDNOTIFY*) ptr;
   BOS_ASSERT( ptr );

   cm_free( pBmwi->Act.pcAdminStatInfo );
   cm_free( pBmwi->Act.pcOperStatInfo );

   cm_free( pBmwi );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetUnsolicitedUAProfile
**
**  PURPOSE:    Gets the unsolicited NOTIFY UA-Profile configuration.
**
**  PARAMETERS: user  - CM username
**
**  RETURNS:    New unsolicited notfiy object.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGSIPUNSOLICITEDNOTIFY* cmCfgGetUnsolicitedUAProfile( char* user )
{
   CFGSIPUNSOLICITEDNOTIFY* uaprof = NULL;
   DAL_VOICE_PARMS parms = {0}; /* Used for dal functions */
   int vpInst, clientInst;
   char tempObj[MAX_STR] = {0};

   if( user == NULL || !strlen( user ))
   {
      CMINTFLOG_ERROR(( "empty user id" ));
      return NULL;
   }

   /* Find the sip client */
   dispMapUserIdToSipClient( user, &vpInst, &clientInst );
   if( vpInst == CMGR_INVALID_HANDLE || clientInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to locate CCTK user %s in MDM", user ));
      return NULL;
   }
   else
   {
      parms.op[0] = vpInst;
      parms.op[1] = clientInst;
   }

   /* Allocate blind MWI configuration */
   uaprof = cm_alloc( sizeof( CFGSIPUNSOLICITEDNOTIFY ) );

   uaprof->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   uaprof->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   memset(tempObj, 0, sizeof(tempObj));

   /* Acquire lock */
   voiceCmsAcquireLock();

   dalVoice_GetAllowUnsolicitedUAProfEvent( &parms, tempObj, MAX_STR );

   /* Release lock */
   voiceCmsReleaseLock();

   if( convertStringToBool( tempObj ) )
   {
      uaprof->Act.bCfgStatus = BOS_TRUE;
   }
   else
   {
      uaprof->Act.bCfgStatus = BOS_FALSE;
   }

   return uaprof;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelUnsolicitedUAProfile
**
**  PURPOSE:    Deletes unsolicited UA Profile configuration.
**
**  PARAMETERS: ptr  - pointer to the cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelUnsolicitedUAProfile( void* ptr )
{
   CFGSIPUNSOLICITEDNOTIFY* pUAprof = (CFGSIPUNSOLICITEDNOTIFY*) ptr;
   BOS_ASSERT( ptr );

   cm_free( pUAprof->Act.pcAdminStatInfo );
   cm_free( pUAprof->Act.pcOperStatInfo );

   cm_free( pUAprof );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetExtVar
**
**  PURPOSE:    Gets the digitmap external variable.
**
**  PARAMETERS: user  - CM username
**
**  RETURNS:    Digit map external variable object.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGSIPDIGITMAPEXTVAR* cmCfgGetExtVar( char* user, char* varName )
{
   CFGSIPDIGITMAPEXTVAR *varData = NULL;
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, nwkInst;
   char tempObj[MAX_STR] = {0};
   CmsRet ret = CMSRET_SUCCESS;
   BOS_BOOL bSuccess = BOS_TRUE;

   if( user == NULL || strlen( user ) == 0 || varName == NULL || strlen( varName ) == 0 )
   {
      return NULL;
   }

   /* get voice service and network instance */
   dispMapUserIdToSipNetwork( user, &vpInst, &nwkInst );
   if( vpInst == CMGR_INVALID_HANDLE || nwkInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }
   parms.op[0] = vpInst;
   parms.op[1] = nwkInst;

   /* Allocate digitmap external variable configuration */
   varData = cm_alloc( sizeof( CFGSIPDIGITMAPEXTVAR ) );
   if ( varData == NULL )
   {
      CMINTFLOG_ERROR(( "Cannot allocate CFGSIPDIGITMAPEXTVAR for user %s.", user ));
      return NULL;
   }

   varData->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   varData->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   varData->pValue = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   varData->Act.bCfgStatus = BOS_FALSE; /* Disable configuration by default */

   /* Acquire lock */
   voiceCmsAcquireLock();
   if(!strcasecmp(varName, DIGITMAP_EXT_PROXY_NAME))
   {
      /* Get proxy server */
      memset(tempObj, 0, MAX_STR);
      ret = dalVoice_GetSipOutboundProxy(&parms, tempObj, MAX_STR );
      if( ret != CMSRET_SUCCESS || !strlen( tempObj ) || !strcmp( tempObj, ZERO_IP_ADDRESS ) )
      {
         /* If outbound proxy is not found, use proxy address */
         memset(tempObj, 0, MAX_STR);
         ret = dalVoice_GetSipProxyServer( &parms, tempObj, MAX_STR );
         if( ret != CMSRET_SUCCESS || !strlen( tempObj ) || !strcmp( tempObj, ZERO_IP_ADDRESS ) )
         {
            CMINTFLOG_DEBUG(( "Unable to find proxy setting for user %s, use \"0.0.0.0\" instead", user ));
            /* If proxy is not found, use bound ip address */
            memset( tempObj, 0, sizeof(tempObj) );
            snprintf( tempObj, sizeof(tempObj), "%s", ZERO_IP_ADDRESS );
         }
      }
   }
   else if(!strcasecmp(varName, DIGITMAP_EXT_PROXY_PORT_NAME))
   {
      BOS_BOOL imsMode = BOS_FALSE;
      memset( tempObj, 0, sizeof(tempObj) );
      dalVoice_GetSipMode( &parms, (char*)tempObj, sizeof(tempObj) );
      if( strlen( tempObj ) && !strcmp( tempObj, MDMVS_IMS ) )
      {
         imsMode = BOS_TRUE;
      }

      memset( tempObj, 0, sizeof(tempObj) );
      if ( imsMode )
      {
         ret = dalVoice_GetSipOutboundProxyPort( &parms, tempObj, sizeof(tempObj) );
      }
      else
      {
         ret = dalVoice_GetSipProxyServerPort( &parms, tempObj, sizeof(tempObj) );
      }

      if( ret != CMSRET_SUCCESS || !strlen( tempObj ) )
      {
         CMINTFLOG_DEBUG(( "Unable to find proxy port for user %s, use \"5060\" instead", user ));
         snprintf( tempObj, sizeof(tempObj), "%s", DEFAULT_SIP_PORT );
      }
   }
   else
   {
      bSuccess = BOS_FALSE;
      CMINTFLOG_ERROR(( "Unknown external var name [%s] for user %s", varName, user ));
   }
   /* Release Lock */
   voiceCmsReleaseLock();

   if ( bSuccess )
   {
      if ( strnlen( tempObj, sizeof(tempObj) ) < MAX_STR )
      {
         snprintf( (char*)varData->pValue, MAX_STR, "%s", tempObj );

         varData->Act.bCfgStatus = BOS_TRUE;
         return varData;
      }
      else
      {
         CMINTFLOG_ERROR(( "MAX_STR size exceeded (%u) when adding %s!", MAX_STR, tempObj ));
      }
   }

   /* If made it here, then an error occured.  Clean up. */
   if ( varData != NULL )
   {
      cmCfgDelExtVar( varData );
   }
   return NULL;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelExtVar
**
**  PURPOSE:    Deletes a digitmap external variable configuration.
**
**  PARAMETERS: ptr  - pointer to the cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelExtVar( void* ptr )
{
   CFGSIPDIGITMAPEXTVAR* varData = (CFGSIPDIGITMAPEXTVAR*) ptr;
   BOS_ASSERT( ptr );

   cm_free( varData->Act.pcAdminStatInfo );
   cm_free( varData->Act.pcOperStatInfo );
   cm_free( varData->pValue );

   cm_free( varData );
}

#ifdef BRCM_SIP_TLS_SUPPORT
/*****************************************************************************
**  FUNCTION:   cmCfgGetDevice
**
**  PURPOSE:    Gets the device configuration.
**
**  PARAMETERS: Nothing.
**
**  RETURNS:    Nothing.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGSECTLSCFG* cmCfgGetTls( void )
{
   /* Always allocate TLS config */
   CFGSECTLSCFG* pTls = cm_alloc( sizeof( CFGSECTLSCFG ) );
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, netInst;
   char tempObj[MAX_STR] = {0};

   pTls->pcPrivKey = (BOS_UINT8*)cm_alloc( (MAX_SIPCERT_LEN+2) * sizeof( BOS_UINT8 ) );
   pTls->ppcCertChain = (BOS_UINT8 **) calloc (MAX_CERTIFICATE_CHAIN_LEN + 1, sizeof(BOS_UINT8*));
   pTls->ppcTrustedCerts = (BOS_UINT8 **) calloc (MAX_CERTIFICATE_CHAIN_LEN + 1, sizeof(BOS_UINT8*));
   pTls->pcCipher = NULL;
   pTls->preGenDhPrime.puPrime = NULL;
   pTls->preGenDhPrime.uLen = 0;

   pTls->ppcTrustedCerts[0] = (BOS_UINT8 *) cm_alloc (MAX_SIPCERT_LEN + 2);
   pTls->ppcCertChain[0] = (BOS_UINT8 *) cm_alloc (MAX_SIPCERT_LEN + 2);

   voiceSysAccessGetCertInfo((char *)pTls->pcPrivKey,
                             (char *)pTls->ppcCertChain[0],
                             (char *)pTls->ppcTrustedCerts[0],
                             MAX_SIPCERT_LEN);

   /* We only support a single bound ipaddr at at time for our entire *
    * implementation therefore just get it from the first voice profile */
   getFirstActiveSipNetworkInstForFirstVp( &vpInst, &netInst );
   parms.op[0] = vpInst;
   parms.op[1] = netInst;

   memset(tempObj, 0, MAX_STR);
   voiceCmsAcquireLock();
   dalVoice_GetSipTransportString( &parms, tempObj, MAX_STR );
   voiceCmsReleaseLock();

   if ( !strcmp( tempObj, MDMVS_TLS ) )
   {
      pTls->bClientAuth = BOS_TRUE;
      pTls->bServerAuth = BOS_TRUE;
   }
   else
   {
      pTls->bClientAuth = BOS_FALSE;
      pTls->bServerAuth = BOS_FALSE;
   }

   return pTls;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelTls
**
**  PURPOSE:    Deletes a TLS configuration.
**
**  PARAMETERS: ptr  - pointer to the device cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelTls( void* ptr )
{
   CFGSECTLSCFG* pTls = ptr;
   unsigned int i = 0;
   BOS_ASSERT( pTls );

   cm_free( pTls->pcPrivKey );

   for (i = 0; i < MAX_CERTIFICATE_CHAIN_LEN+1; i++)
   {
      if (pTls->ppcCertChain[i] != NULL)
         cm_free( pTls->ppcCertChain[i] );
      if (pTls->ppcTrustedCerts[i] != NULL)
         cm_free( pTls->ppcTrustedCerts[i] );
   }

   cm_free( pTls->ppcCertChain );
   cm_free( pTls->ppcTrustedCerts );

   cm_free( pTls );
}
#endif /* BRCM_SIP_TLS_SUPPORT */

/*****************************************************************************
**  FUNCTION:   cmCfgGetDigitMap
**
**  PURPOSE:    Initializes the digit map configuration.
**
**  PARAMETERS: index  - user id of the configuration object.
**
**  RETURNS:    Nothing.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGSIPDIGITMAP* cmCfgGetDigitMap( char* index )
{
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   char tempObj[MAX_DIGITMAP_SIZE] = {0};
   CFGSIPDIGITMAP * pCfgDigitMap = NULL;
   char * digitMapABNF = NULL;
   int vpInst, lineInst;
   BOS_BOOL bSuccess = BOS_TRUE;

   if( index == NULL || strlen( index ) == 0 )
   {
      return NULL;
   }

   /* Init the digit map */
   pCfgDigitMap = cm_alloc( sizeof( CFGSIPDIGITMAP ) );
   digitMapABNF = cm_alloc( MAX_DIGITMAP_SIZE );

   /* If this was a request for a digitmap for a terminal and not a SIP line,
   ** pass it the default internal digitmap. */
   if( strchr( index, '@' ) == NULL )
   {
      vpInst = CMGR_INVALID_HANDLE;
      lineInst = CMGR_INVALID_HANDLE;
   }
   else
   {
      /* Get voice profile for this specifc user */
      dispMapUserIdToSipClient( index, &vpInst, &lineInst );
      parms.op[0] = vpInst;
      parms.op[1] = lineInst;

      if( vpInst != CMGR_INVALID_HANDLE )
      {
         CmsRet  ret = CMSRET_SUCCESS;

         voiceCmsAcquireLock();
         ret = dalVoice_GetCCTKDigitMap( &parms, tempObj, MAX_DIGITMAP_SIZE );
         voiceCmsReleaseLock();

         /* Retrieve the custom digitmap( dialplan ) from MDM */
         if( ret == CMSRET_SUCCESS && strlen(tempObj))
         {
            snprintf( digitMapABNF, MAX_DIGITMAP_SIZE, "%s", tempObj );
#if VOICE_DIALPLAN_DEBUG
            CMINTFLOG_INFO(( "Dialplan: " ));
            int dpLine;
            char* dpLinePrintStart = (char*)digitMapABNF;
            for( dpLine = 1; strchr( dpLinePrintStart, '\n' ); dpLine++ )
            {
               char* lineEnd = strchr( dpLinePrintStart, '\n' );
               *lineEnd = '\0';
                CMINTFLOG_INFO(( "%d: %s", dpLine, dpLinePrintStart ));
               *lineEnd = '\n';
               dpLinePrintStart = lineEnd + 1;
            }
#endif /* VOICE_DIALPLAN_DEBUG */
         }
         /* No custom - Retrieve the default digitmap( dialplan ) from MDM */
         else
         {
            /* TODO: need to convert TR104v2 digit map to CCTK DM */
            voiceCmsAcquireLock();
            dalVoice_GetDigitMap( &parms, tempObj, MAX_DIGITMAP_SIZE );
            voiceCmsReleaseLock();
            if( !strlen( tempObj ) )
            {
               snprintf( tempObj, sizeof(tempObj), "%s", DEFAULT_DIGIT_MAP );
            }

            CMINTFLOG_INFO(( "digitMap: %s", tempObj ));
            if ( convertDialplanToCmDmap( tempObj, digitMapABNF, vpInst, lineInst ) )
            {
#if VOICE_DIALPLAN_DEBUG
               CMINTFLOG_INFO(( "Dialplan:" ));
               int dpLine;
               char* dpLinePrintStart = (char*)digitMapABNF;
               for( dpLine = 1; strchr( dpLinePrintStart, '\n' ); dpLine++ )
               {
                  char* lineEnd = strchr( dpLinePrintStart, '\n' );
                  *lineEnd = '\0';
                   CMINTFLOG_INFO(( "%d: %s", dpLine, dpLinePrintStart ));
                  *lineEnd = '\n';
                  dpLinePrintStart = lineEnd + 1;
               }
#endif /* VOICE_DIALPLAN_DEBUG */
            }
            else
            {
               /* Conversion of dialplan failed.  Free memory and return. */
               CMINTFLOG_ERROR(( "convertDialplanToCmDmap failed, vpInst=%d, lineInst=%d, index=%s",
                  vpInst, lineInst, index ));
               bSuccess = BOS_FALSE;
            }
         }
      }
      else
      {
         /* User was either not present or not connected to any lines */
         CMINTFLOG_INFO(( "CCTKLINE %s not present or not routed to any lines", index ));
         bSuccess = BOS_FALSE;
      }
   }

   if ( !bSuccess )
   {
      cm_free( digitMapABNF );
      cm_free( pCfgDigitMap );
      return NULL;
   }

   /* Fillout digit map structure */
   pCfgDigitMap->Act.bCfgStatus = BOS_TRUE;
   pCfgDigitMap->Act.pcAdminStatInfo = NULL;
   pCfgDigitMap->Act.pcOperStatInfo = NULL;
   pCfgDigitMap->pABNF = (BOS_UINT8*)digitMapABNF;

   return pCfgDigitMap;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelDigitMap
**
**  PURPOSE:    Deletes a digit map configuration.
**
**  PARAMETERS: ptr  - pointer to the digit map cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelDigitMap( void* ptr )
{
   CFGSIPDIGITMAP* pCfgDigitMap = ptr;
   BOS_ASSERT( ptr );

   cm_free( pCfgDigitMap->pABNF );
   cm_free( pCfgDigitMap );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetSipContactHdr
**
**  PURPOSE:    Initializes the sip contact header configuration.
**
**  PARAMETERS: index  - user id of the configuration object.
**
**  RETURNS:    Nothing.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGSIPCONTACT* cmCfgGetSipContactHdr( char* index )
{
   CFGSIPCONTACT* contact = NULL;
   DAL_VOICE_PARMS parms = { 0 };
   char tempObj[MAX_STR] = { 0 };
   int vpInst = 0, clientInst = 0;

   if( index == NULL || !strlen( index ) )
      return NULL;

   /* Allocate basic call block */
   contact = cm_alloc( sizeof( CFGSIPCONTACT ) );
   if ( contact == NULL )
   {
      CMINTFLOG_ERROR(( "Unable to allocate memory for contact, user=[%s]", index ));
      return NULL;
   }

   /* Allocate dynamic memory */
   contact->pcAddr = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   contact->pcUsrParm = (BOS_UINT8*)cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* Try to find the matching line in MDM */
   dispMapUserIdToSipClient( index, &vpInst, &clientInst );

   /* Set provisioned parameters */
   if( contact->pcAddr == NULL || contact->pcUsrParm == NULL
       || vpInst == CMGR_INVALID_HANDLE || clientInst == CMGR_INVALID_HANDLE )
   {
      /* Invalid user i.e corredponding line doesnt exist in MDM - Set default */
      CMINTFLOG_ERROR(( "Unable to lookup user %s or allocate memory.", index ));
      if ( contact )
      {
         cm_free( contact->pcAddr );
         cm_free( contact->pcUsrParm );
      }
      cm_free( contact );
      return NULL;
   }
   else
   {
      /* Valid line exists - Retrieve parameters from MDM */
      parms.op[0] = vpInst;
      parms.op[1] = clientInst;

      memset(tempObj, 0, sizeof(tempObj));
      voiceCmsAcquireLock();
      dalVoice_GetSipContactUri( &parms, tempObj, MAX_STR );
      voiceCmsReleaseLock();
      if( tempObj[0] != '\0' )
      {
         snprintf( (char *) contact->pcAddr, MAX_STR, "%s", tempObj );
         CMINTFLOG_INFO(( "SIP contact hdr %s.", contact->pcAddr ));
      }
   }

   return contact;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelSipContactHdr
**
**  PURPOSE:    Deletes a sip contact header configuration.
**
**  PARAMETERS: pContact - pointer to the contact cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelSipContactHdr( CFGSIPCONTACT *pContact )
{
   BOS_ASSERT( pContact );

   cm_free( pContact->pcAddr);
   cm_free( pContact->pcUsrParm);
   cm_free( pContact );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetSipEmergency
**
**  PURPOSE:    Get the sip emergency configuration
**
**  PARAMETERS: index  - user id of the configuration object.
**
**  RETURNS:    Nothing.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGSIPEMERGE* cmCfgGetSipEmergency( char* index )
{
   CFGSIPEMERGE * pCfgEService = NULL;
   int vpInst, featureInst;
   DAL_VOICE_PARMS parms;
   char tempObj[MAX_STR] = {0};
   CmsRet  ret = CMSRET_SUCCESS;
 
   if( index == NULL || !strlen( index ) )
      return NULL;

   CMINTFLOG_DEBUG(( "enter index (%s)", index ));
   /* If the index contains an '@', only use what's before it */
   if( strchr( index, '@' ) )
   {
      /* Find the user voice line and profile */
      dispMapUserIdToCallFeature( index, &vpInst, &featureInst );
   }
   else
   {
      BOS_UINT32 allocSize = strlen( index ) + 2;
      char* temp = cm_alloc( allocSize );
      snprintf( temp, allocSize, "%s@", index );

      /* Find the user voice line and profile */
      dispMapUserIdToCallFeature( index, &vpInst, &featureInst );
      cm_free( temp );
   }

   if( vpInst != CMGR_INVALID_HANDLE && featureInst != CMGR_INVALID_HANDLE)
   {
        parms.op[0]=vpInst;
        parms.op[1]=featureInst;
   }
   else
   {
      CMINTFLOG_ERROR(( "Unable to map user id %s to instance.", index ));
      return NULL;
   }

   /* Init the emergency structure */
   pCfgEService = cm_alloc( sizeof( CFGSIPEMERGE ) );

   /* Fillout emergency structure */
   pCfgEService->Act.bCfgStatus = BOS_TRUE;
   pCfgEService->Act.pcAdminStatInfo = NULL;
   pCfgEService->Act.pcOperStatInfo = NULL;

   pCfgEService->bOverrideCodec = BOS_FALSE;

   voiceCmsAcquireLock();

   memset(tempObj, 0, MAX_STR);
   ret = dalVoice_GetEServiceNwHoldTime ( &parms, tempObj, MAX_STR );
   if( ret == CMSRET_SUCCESS && strlen(tempObj) )
   {
      pCfgEService->uNwHoldTimer  = atoi(tempObj); /*Network Hold timer (minutes)*/
   }
   else
   {
      CMINTFLOG_ERROR(( "Unable to lookup NwHoldtime." ));
   }

   memset(tempObj, 0, MAX_STR);
   ret = dalVoice_GetEServiceNwHoldDisable ( &parms, tempObj, MAX_STR );
   if( ret == CMSRET_SUCCESS && strlen(tempObj) )
   {
      if(!cmsUtl_strcmp( tempObj, MDMVS_YES ))
      {
         pCfgEService->bNwHoldDisable = BOS_TRUE; /* Disable support for network hold. */
      }
      else
      {
         pCfgEService->bNwHoldDisable = BOS_FALSE; /* Enable support for network hold. */
      }
   }
   else
   {
      CMINTFLOG_ERROR(( "Unable to lookup NwHoldDisable." ));
   }

   memset(tempObj, 0, MAX_STR);
   ret = dalVoice_GetEServiceNwHoldBypass ( &parms, tempObj, MAX_STR );
   if( ret == CMSRET_SUCCESS && strlen(tempObj) )
   {
      if(!cmsUtl_strcmp( tempObj, MDMVS_YES ))
      {
         pCfgEService->bNwHoldBypassChk = BOS_TRUE; /* Ignore incorrectly formatted hold response. */
      }
      else
      {
         pCfgEService->bNwHoldBypassChk = BOS_FALSE; /* Don't ignore incorrectly formatted hold response. */
      }
   }
   else
   {
      CMINTFLOG_ERROR(( "Unable to lookup NwHoldBypassChk." ));
   }

   memset(tempObj, 0, MAX_STR);
   ret = dalVoice_GetEServiceAllow3WayCall ( &parms, tempObj, MAX_STR );
   if( ret == CMSRET_SUCCESS && strlen(tempObj) )
   {
      if(!cmsUtl_strcmp( tempObj, MDMVS_YES ))
      {
         pCfgEService->bEstab3WC = BOS_TRUE; /* Allow creation of a 3-way call by local user. */
      }
      else
      {
         pCfgEService->bEstab3WC = BOS_FALSE; /* Don't allow creation of a 3-way call by local user. */
      }
   }
   else
   {
      CMINTFLOG_ERROR(( "Unable to lookup 3waycall." ));
   }

   memset(tempObj, 0, MAX_STR);
   ret = dalVoice_GetEServiceNoLocInfo ( &parms, tempObj, MAX_STR );
   if( ret == CMSRET_SUCCESS && strlen(tempObj) )
   {
      if(!cmsUtl_strcmp( tempObj, MDMVS_YES ))
      {
         pCfgEService->bNoLocInfo = BOS_TRUE; /* Disable location information */
      }
      else
      {
         pCfgEService->bNoLocInfo = BOS_FALSE; /* Enable location information */
      }
   }
   else
   {
      CMINTFLOG_ERROR(( "Unable to lookup NoLocInfo." ));
   }

   memset(tempObj, 0, MAX_STR);
   ret = dalVoice_GetEServiceDSCPMarkMedia ( &parms, tempObj, MAX_STR );
   if( ret == CMSRET_SUCCESS && strlen(tempObj) )
   {
      pCfgEService->uMediaDSCPVal = atoi(tempObj); /*Emergency Media DSCP value*/
   }
   else
   {
      CMINTFLOG_ERROR(( "Unable to lookup DSCPMarkMedia." ));
   }

   memset(tempObj, 0, MAX_STR);
   ret = dalVoice_GetEServiceDSCPMarkSig ( &parms, tempObj, MAX_STR );
   if( ret == CMSRET_SUCCESS && strlen(tempObj) )
   {
      pCfgEService->uSigDSCPVal   = atoi(tempObj); /*Emergency Sig DSCP value*/
   }
   else
   {
      CMINTFLOG_ERROR(( "Unable to lookup DSCPMarkSig." ));
   }

   memset(tempObj, 0, MAX_STR);
   ret = dalVoice_GetEServiceEndAllCall ( &parms, tempObj, MAX_STR );
   if( ret == CMSRET_SUCCESS && strlen(tempObj) )
   {
      if(!cmsUtl_strcmp( tempObj, MDMVS_YES ))
      {
         pCfgEService->bEndCallAcptIncEmerg = BOS_TRUE; /* End all calls and accept incoming emergency call */
      }
      else
      {
         pCfgEService->bEndCallAcptIncEmerg = BOS_FALSE; /* End all calls and accept incoming emergency call */
      }
   }
   else
   {
      CMINTFLOG_ERROR(( "Unable to lookup end all call." ));
   }

   memset(tempObj, 0, MAX_STR);
   ret = dalVoice_GetEServiceHowlerDuration ( &parms, tempObj, MAX_STR );
   if( ret == CMSRET_SUCCESS && strlen(tempObj) )
   {
      pCfgEService->uHowlTimer  = atoi(tempObj); /*Network Hold timer (minutes)*/
      CMINTFLOG_DEBUG(( "uHowlTimer %d", pCfgEService->uHowlTimer ));
   }
   else
   {
      CMINTFLOG_ERROR(( "Unable to lookup howler duration." ));
   }

   memset(tempObj, 0, MAX_STR);
   dalVoice_GetEServiceDontDiscOnAlarm( &parms, tempObj, MAX_STR );
   pCfgEService->bDontDiscOnAlarm = convertStringToBool(tempObj);

   memset(tempObj, 0, MAX_STR);
   dalVoice_GetOverrideCodecOnEmerg( &parms, tempObj, MAX_STR );
   pCfgEService->bOverrideCodec = convertStringToBool(tempObj);

   voiceCmsReleaseLock();

   return pCfgEService;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelSipEmergency
**
**  PURPOSE:    Deletes a digit map configuration.
**
**  PARAMETERS: ptr  - pointer to the digit map cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelSipEmergency( void* ptr )
{
   CFGSIPEMERGE* pCfgEService = (CFGSIPEMERGE*)ptr;
   BOS_ASSERT( ptr );

   cm_free( pCfgEService );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetActStat
**
**  PURPOSE:    Gets the activation status configuration.
**
**  PARAMETERS: user - user id of the configuration object.
**
**  RETURNS:    New activation status object.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGSIPACTSTAT* cmCfgGetActStat( char* user )
{
   CFGSIPACTSTAT* actStat = NULL;
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, netInst;
   char tempObj[MAX_STR] = { 0 };
   CmsRet ret;

   if( user == NULL || !strlen( user ) )
      return NULL;

   /* Try to find the matching line in MDM */
   dispMapUserIdToSipNetwork( user, &vpInst, &netInst );

   if( vpInst == CMGR_INVALID_HANDLE || netInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }

   /* Allocate block */
   actStat = cm_alloc( sizeof( CFGSIPACTSTAT ) );
   actStat->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   actStat->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* Configure dal argument */
   parms.op[0] = vpInst;
   parms.op[1] = netInst;

   /* Enable configuration */
   actStat->Act.bCfgStatus = BOS_TRUE;

   /* Set parameters */
   memset(tempObj, 0, sizeof(tempObj));
   voiceCmsAcquireLock();
   ret = dalVoice_GetSipRegisterExpires( &parms, tempObj, sizeof(tempObj) );
   voiceCmsReleaseLock();
   actStat->uChgRegExp = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                           ? atoi( tempObj ) * CMGR_MSEC_2_SEC_DIVIDER
                           : 0 );

   return actStat;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelActStat
**
**  PURPOSE:    Deletes an activation status configuration.
**
**  PARAMETERS: ptr  - pointer to the cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelActStat( void* ptr )
{
   CFGSIPACTSTAT* actStat = (CFGSIPACTSTAT*) ptr;
   BOS_ASSERT( ptr );

   cm_free( actStat->Act.pcAdminStatInfo );
   cm_free( actStat->Act.pcOperStatInfo );

   cm_free( actStat );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetBusyLineVerify
**
**  PURPOSE:    Gets the Busy Line Verify (BLV) configuration.
**
**  PARAMETERS: user - user id of the configuration object.
**
**  RETURNS:    New BLV object.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGSIPBLV* cmCfgGetBusyLineVerify( char* user )
{
   CFGSIPBLV* blv = NULL;

   if( user == NULL || !strlen( user ) )
      return NULL;

   /* Allocate block */
   blv = cm_alloc( sizeof( CFGSIPBLV ) );
   blv->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   blv->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* Set configuration status
    * NOTE: Set to BOS_FALSE for now.  This function can be fully implemented
    * in the future.
    */
   blv->Act.bCfgStatus = BOS_FALSE;

   return blv;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelBusyLineVerify
**
**  PURPOSE:    Deletes a Busy Line Verify (BLV) configuration.
**
**  PARAMETERS: ptr  - pointer to the cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelBusyLineVerify( void* ptr )
{
   CFGSIPBLV* blv = (CFGSIPBLV*) ptr;
   BOS_ASSERT( ptr );

   cm_free( blv->Act.pcAdminStatInfo );
   cm_free( blv->Act.pcOperStatInfo );

   cm_free( blv );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetSelectiveCallFwd
**
**  PURPOSE:    Gets the Selective Call Forwarding (SCF) configuration.
**
**  PARAMETERS: user - user id of the configuration object.
**
**  RETURNS:    New SCF object.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGSIPSCF* cmCfgGetSelectiveCallFwd( char* user )
{
   CFGSIPSCF* scf = NULL;
   DAL_VOICE_PARMS parms = { 0 };
   int vpInst, featInst, scfInst;
   char tempObj[MAX_STR] = { 0 };
   CmsRet ret;

   if( user == NULL || !strlen( user ) )
      return NULL;

   /* Obtain feature set instance ID */
   dispMapUserIdToCallFeature( user, &vpInst, &featInst );
   if( vpInst == CMGR_INVALID_HANDLE || featInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }

   voiceCmsAcquireLock();

   /* 
    * Obtain SCF object that is the child of the feature set object. By current design, every 
    *  call feature set object contains only ONE instance of SCF object
    */
   if ((ret = dalVoice_mapFeatureSetInstToScfInst(vpInst, featInst, &scfInst)) != CMSRET_SUCCESS)
   {
      CMINTFLOG_ERROR(( "Unable to map user %s to SCF object", user ));
      voiceCmsReleaseLock();
      return NULL;
   }

   /* Allocate block */
   scf = cm_alloc( sizeof( CFGSIPSCF ) );
   scf->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   scf->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   scf->pcAUID = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   parms.op[0] = vpInst;
   parms.op[1] = featInst;
   parms.op[2] = scfInst;

   dalVoice_GetSCFEnable(&parms, tempObj, sizeof(tempObj));
   scf->Act.bCfgStatus = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                              ? convertStringToBool(tempObj)
                              : BOS_FALSE );

   dalVoice_GetSCFRingReminder(&parms, tempObj, sizeof(tempObj));
   scf->bRingReminder = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                              ? convertStringToBool(tempObj)
                              : BOS_FALSE );

   dalVoice_GetSCFAUID(&parms, (char *)scf->pcAUID, sizeof(scf->pcAUID));
   voiceCmsReleaseLock();

   if ( scf->pcAUID[0] != '\0' )
   {
      if ( !voiceUtilMakeQuotedString( (char*)scf->pcAUID, MAX_TR104_OBJ_SIZE ) )
      {
          CMINTFLOG_ERROR(( "Could not make scf AUID into quoted string.  pcAUID=[%s]",
            (char*)scf->pcAUID ));
      }
   }

   return scf;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelSelectiveCallFwd
**
**  PURPOSE:    Deletes a Selective Call Forward (SCF) configuration.
**
**  PARAMETERS: ptr  - pointer to the cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelSelectiveCallFwd( void* ptr )
{
   CFGSIPSCF* scf = (CFGSIPSCF*) ptr;
   BOS_ASSERT( ptr );

   cm_free( scf->Act.pcAdminStatInfo );
   cm_free( scf->Act.pcOperStatInfo );
   cm_free( scf->pcAUID );

   cm_free( scf );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetUnsolicitedNotify
**
**  PURPOSE:    Gets the Unsolicited Notify configuration.
**
**  PARAMETERS: user - user id of the configuration object.
**
**  RETURNS:    New unsolicited notify object.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
/* Remove "unused function" compiler warning */
__attribute__ ((unused))
static CFGSIPUNSOLICITEDNOTIFY* cmCfgGetUnsolicitedNotify( char* user )
{
   CFGSIPUNSOLICITEDNOTIFY* unsol = NULL;

   if( user == NULL || !strlen( user ) )
      return NULL;

   /* Allocate block */
   unsol = cm_alloc( sizeof( CFGSIPUNSOLICITEDNOTIFY ) );
   unsol->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   unsol->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* Set configuration status
    * NOTE: Set to BOS_FALSE for now.  This function can be fully implemented
    * in the future.
    */
   unsol->Act.bCfgStatus = BOS_FALSE;

   return unsol;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelUnsolicitedNotify
**
**  PURPOSE:    Deletes a unsolicited notify configuration.
**
**  PARAMETERS: ptr  - pointer to the cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
/* Remove "unused function" compiler warning */
__attribute__ ((unused))
static void cmCfgDelUnsolicitedNotify( void* ptr )
{
   CFGSIPUNSOLICITEDNOTIFY* unsol = (CFGSIPUNSOLICITEDNOTIFY*) ptr;
   BOS_ASSERT( ptr );

   cm_free( unsol->Act.pcAdminStatInfo );
   cm_free( unsol->Act.pcOperStatInfo );

   cm_free( unsol );
}

/*****************************************************************************
**  FUNCTION:   cmCfgGetLocalSpeedDialing
**
**  PURPOSE:    Gets the local speed dialing configuration.
**
**  PARAMETERS: user - user id of the configuration object.
**
**  RETURNS:    New local speed dialing config object.
**
**  NOTE:       This function allocates all dynamic memory inside the
**              configuration object.
**
******************************************************************************/
static CFGSIPLOCALSPEEDDIALING* cmCfgGetLocalSpeedDialing( char* user )
{
   CFGSIPLOCALSPEEDDIALING* locSpeedDial = NULL;

   if( user == NULL || !strlen( user ) )
      return NULL;

   /* Allocate block */
   locSpeedDial = cm_alloc( sizeof( CFGSIPLOCALSPEEDDIALING ) );
   locSpeedDial->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   locSpeedDial->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* NOTE: This function can be fully implemented in the future. */

   return locSpeedDial;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelLocalSpeedDialing
**
**  PURPOSE:    Deletes a local speed dialing configuration.
**
**  PARAMETERS: ptr  - pointer to the cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelLocalSpeedDialing( void* ptr )
{
   CFGSIPLOCALSPEEDDIALING* locSpeedDial = (CFGSIPLOCALSPEEDDIALING*) ptr;
   BOS_ASSERT( ptr );

   cm_free( locSpeedDial->Act.pcAdminStatInfo );
   cm_free( locSpeedDial->Act.pcOperStatInfo );

   cm_free( locSpeedDial );
}

/*****************************************************************************
* FUNCTION:   convertDialplanToCmDmap
*
* PURPOSE:    Converts a normal one-line dialplan to a special Call Manager
*             digit map.
*
* PARAMETERS: pDpIn    - the one-line dialplan to convert
*             pDpOut   - output dialplan
*             vpInst   - voice profile instance of profile containing digitmap
*             lineInst - voice line instance (used for line-specific features
*                          such as call barring)
*
* RETURNS:    BOS_FALSE if there was an error during conversion.
*             BOS_TRUE otherwise
*
* NOTE:
*
******************************************************************************/
static BOS_BOOL convertDialplanToCmDmap( char* pDpIn, char* pDpOut, int vpInst, int lineInst )
{
   DAL_VOICE_PARMS parms = {0}, tempParms = {0}; /* Used for dal functions */
   char tempObj[ MAX_STR ] = {0};
#if VOICE_IPV6_SUPPORT
   char ipFamily[ MAX_STR ] = {0};
#endif
   char vrgDialPlan[ MAX_DIGITMAP_SIZE ] = {0};
   char* curChar = NULL;
   char* vrgCurPoint = NULL;
   char* vrgOrChar = NULL;
   char proxyPort[ MAX_STR ] = {0};
   char pstnDialPlan[ MAX_STR ] = {0};
   char cbDialPlan[ MAX_STR ] = {0};
   BOS_BOOL bCbEnabled = BOS_FALSE;
   BOS_BOOL bCbAll = BOS_FALSE;
   BOS_BOOL bCbDm = BOS_FALSE;
   BOS_BOOL proxyDefined = BOS_TRUE;
   BOS_UINT32 uPstnInterface = CMGR_INVALID_HANDLE;
   BOS_BOOL bTlsEnabled = BOS_FALSE;
   BOS_BOOL bUseSipUriForTls = BOS_FALSE;
   CmsRet eRet = CMSRET_SUCCESS;

   /* If valid voice profile instance was passed */
   if( vpInst != CMGR_INVALID_HANDLE )
   {
      parms.op[0] = vpInst;
      parms.op[1] = lineInst;

      /* Get PSTN Info */
      if( vrgEndptGetNumFxoEndpoints() > 0 )
      {
         char pstnPhyInterfaceList[ MAX_STR ] = {0};

         /* We only support a single PSTN endpoint, reset parms */
         tempParms.op[0] = 1;
         tempParms.op[1] = 0;
         /* Aquire Lock */
         voiceCmsAcquireLock();

         dalVoice_GetCallCtrlLineFxoList( &tempParms, pstnPhyInterfaceList, MAX_STR );
         dalVoice_GetPstnDialPlan( &tempParms, pstnDialPlan, MAX_STR );

         /* Release Lock */
         voiceCmsReleaseLock();

         /* If the PSTN interface list was filled, try to parse the interface */
         if( strlen( pstnPhyInterfaceList ) > 0 )
         {
            /* We currently only support one FXO interface, so truncate the list if it contains more than one */
            char* pComma;
            if( (pComma = strchr( pstnPhyInterfaceList, ',' )) != NULL )
            {
               *pComma = '\0';
            }

            /* Parse the list */
            uPstnInterface = (unsigned int)atoi( pstnPhyInterfaceList );

            /* Map the interface id to a CMGR terminal */
            uPstnInterface = dispMapTermIdToTermNum( uPstnInterface, TERMTYPE_FXO );

         }
      }

      /* Aquire Lock */
      voiceCmsAcquireLock();

      /* Get Call barring data */
      parms.op[2] = DAL_VOICE_FEATURE_CODE_CALL_BARRING;
      dalVoice_GetVlCFFeatureEnabled( &parms, tempObj, MAX_STR );
      if( convertStringToBool( tempObj ) )
      {
         bCbEnabled = BOS_TRUE;

         /* Get the call barring mode */
         memset( tempObj, 0, sizeof(tempObj) );
         dalVoice_GetVlCFCallBarringMode( &parms, tempObj, MAX_STR );
         if( strcmp( tempObj, CALL_BARRING_MODE_ALL ) == 0 )
         {
            bCbAll = BOS_TRUE;
         }
         else if( strcmp( tempObj, CALL_BARRING_MODE_DIGITMAP ) == 0 )
         {
            bCbDm = BOS_TRUE;
            /* Acquire the Call Barring digitmap */
            memset( cbDialPlan, 0, MAX_STR * sizeof( char ) );
            dalVoice_GetVlCFCallBarringDigitMap( &parms, (char*)cbDialPlan, MAX_STR );
         }
      }

      eRet = dalVoice_GetSipClientNetworkAssoc( &parms );
      if ( eRet != CMSRET_SUCCESS )
      {
         CMINTFLOG_ERROR(( "Unable to map client %d to network", lineInst ));
         voiceCmsReleaseLock();
         return BOS_STATUS_ERR;
      }
      parms.op[1] = parms.op[2];
      parms.op[2] = 0;

      /* Get proxy port */

      BOS_BOOL imsMode = BOS_FALSE;
      memset( tempObj, 0, sizeof(tempObj) );
      dalVoice_GetSipMode( &parms, tempObj, sizeof(tempObj) );
      if( strlen( tempObj ) && !strcmp( tempObj, MDMVS_IMS ) )
      {
         imsMode = BOS_TRUE;
      }

      memset( tempObj, 0, sizeof(tempObj) );
      if ( imsMode )
      {
         /* In IMS mode, remove port from request-URI and associated SIP headers.
         ** Otherwise, IMS server returns error to the outgoing INVITE request.
         ** In this case, hardcode "0" for port number.
         */
         snprintf( tempObj, sizeof(tempObj), "0" );
      }
      else
      {
         dalVoice_GetSipProxyServerPort( &parms, tempObj, sizeof(tempObj) );
      }
      snprintf( (char*)proxyPort, sizeof(proxyPort), "%s", tempObj );

      memset( tempObj, 0, sizeof(tempObj) );
      dalVoice_GetSipTransportString( &parms, tempObj, MAX_STR );
      if ( !strcmp( tempObj, MDMVS_TLS ) )
      {
         bTlsEnabled = BOS_TRUE;
      }

      memset( tempObj, 0, sizeof(tempObj) );
      dalVoice_GetSipUriForTls( &parms, tempObj, MAX_STR );
      bUseSipUriForTls = convertStringToBool(tempObj);

      /* Get proxy server */
      memset( tempObj, 0, sizeof(tempObj) );
      if ( imsMode )
      {
         dalVoice_GetSipUserAgentDomain( &parms, tempObj, MAX_STR );
      }
      else
      {
         dalVoice_GetSipProxyServer( &parms, tempObj, MAX_STR );
      }
      /* Release Lock */
      voiceCmsReleaseLock();
      if( !strlen( tempObj ) || !strcmp( tempObj, ZERO_IP_ADDRESS ) )
      {
         proxyDefined = BOS_FALSE;
         /* If proxy is not found, use bound ip address */
         voiceCmsAcquireLock();
         dalVoice_GetBoundIPAddr( &parms, tempObj, MAX_STR );
         voiceCmsReleaseLock();
         if( !strlen( tempObj ) )
         {
            CMINTFLOG_ERROR(( "Unable to get bound IP! Exiting." ));
            return BOS_FALSE;
         }
         /* Strip off the last part of the IP address. */
         char* pTemp = tempObj + strlen(tempObj) - 1;
         char delim = '.';
#if VOICE_IPV6_SUPPORT
         voiceCmsAcquireLock();
         dalVoice_GetIpFamily( &parms, ipFamily, MAX_STR );
         voiceCmsReleaseLock();
         if ( !strcmp( ipFamily, MDMVS_IPV6 ) )
         {
            delim = ':';
         }
#endif
         while( pTemp > tempObj && *pTemp != delim )
         {
            pTemp--;
         }

         *(pTemp + 1) = '\0'; /* End the string after this last '.' */
      }

      /* Copy the input dialplan string */
      snprintf( vrgDialPlan, sizeof(vrgDialPlan), "%s", pDpIn );
   }

   /* tempObj is now either the proxy or the first 3 bytes of the ip plus the last '.' */
   curChar = pDpOut;

   COPY_AND_MOVE_FORWARD( curChar, "TIMER S=4 \r\n", pDpOut );
   COPY_AND_MOVE_FORWARD( curChar, "TIMER Z=16 \r\n", pDpOut );
   COPY_AND_MOVE_FORWARD( curChar, "\r\n", pDpOut );

   /* Only add SIP domain and port information if vpInst was valid */
   if( vpInst != CMGR_INVALID_HANDLE )
   {
#if VOICE_IPV6_SUPPORT
      parms.op[0] = vpInst;
      /* Aquire Lock */
      voiceCmsAcquireLock();

      dalVoice_GetIpFamily( &parms, ipFamily, MAX_STR );

      /* Release Lock */
      voiceCmsReleaseLock();
      if ( !strcmp( ipFamily, MDMVS_IPV6 ) && IS_NOT_FQDN(tempObj) )
      {
         COPY_AND_MOVE_FORWARD( curChar, "sdelim = \"@[\"\r\n", pDpOut );
         COPY_AND_MOVE_FORWARD( curChar, "edelim = \"]:\"\r\n", pDpOut );
      }
      else
#endif
      {
         COPY_AND_MOVE_FORWARD( curChar, "sdelim = \"@\"\r\n", pDpOut );
         COPY_AND_MOVE_FORWARD( curChar, "edelim = \":\"\r\n", pDpOut );
      }

      COPY_AND_MOVE_FORWARD( curChar, "domain = \"", pDpOut );
      COPY_AND_MOVE_FORWARD( curChar, tempObj, pDpOut );
      COPY_AND_MOVE_FORWARD( curChar, "\"\r\n", pDpOut );
      COPY_AND_MOVE_FORWARD( curChar, "port = \"", pDpOut );
      if( proxyDefined == BOS_TRUE && strlen( proxyPort ) )
      {
         COPY_AND_MOVE_FORWARD( curChar, proxyPort, pDpOut );
      }
      else
      {
         /* Use default port if none defined */
         COPY_AND_MOVE_FORWARD( curChar, bTlsEnabled ? "5061" : "5060", pDpOut );
      }
      COPY_AND_MOVE_FORWARD( curChar, "\"\r\n", pDpOut );
      COPY_AND_MOVE_FORWARD( curChar, "\r\n", pDpOut );
   }

   /* Main Call Map */
   COPY_AND_MOVE_FORWARD( curChar, "MAP MainTable = \r\n", pDpOut );
   COPY_AND_MOVE_FORWARD( curChar, "   \"(=EmergencyNumbers)\" : EMERGENCY-CALL ( \"sip:\"  #1v \";user=phone\")\r\n", pDpOut );
   COPY_AND_MOVE_FORWARD( curChar, "   \"(=IntNumbers)\" : MAKE-INTERNAL-CALL ( #0v )\r\n", pDpOut );

   /* Only add SIP calling map if vpInst was valid */
   if( vpInst != CMGR_INVALID_HANDLE )
   {
      /* If Call barring per digitmap was enabled, put in the cb map first */
      if( bCbEnabled && bCbDm )
      {
         COPY_AND_MOVE_FORWARD( curChar, "   \"(=CBNumbers)\" : REORDER \r\n", pDpOut );
      }

      /* If call barring all is enabled, all SIP matched numbers should play reorder */
      if( bCbEnabled && bCbAll )
      {
         COPY_AND_MOVE_FORWARD( curChar, "   \"(=SIPNumbers)\" : REORDER\r\n", pDpOut );
      }
      else
      {
         if( bTlsEnabled && !bUseSipUriForTls )
         {
            COPY_AND_MOVE_FORWARD( curChar, "   \"(=SIPNumbers)\" : MAKE-CALL (\"sips:\" #0v =port)\r\n", pDpOut );
         }
         else
         {
            COPY_AND_MOVE_FORWARD( curChar, "   \"(=SIPNumbers)\" : MAKE-CALL (\"sip:\" #0v =port)\r\n", pDpOut );
         }
      }
      COPY_AND_MOVE_FORWARD( curChar, "   \"(=ImmediateVSCs)\" : RETURN \r\n", pDpOut );
      COPY_AND_MOVE_FORWARD( curChar, "   \"(=DelayedVSCs)\" : RETURN \r\n", pDpOut );
   }

   COPY_AND_MOVE_FORWARD( curChar, "   \"(x{0-25})S\" : REORDER \r\n", pDpOut ); /* Catch-all for bad digitmap */
   COPY_AND_MOVE_FORWARD( curChar, "\r\n", pDpOut );
   COPY_AND_MOVE_FORWARD( curChar, "MAP IntNumbers = \r\n", pDpOut );

   /* PSTN + Internal call map */
   if( strlen( pstnDialPlan ) > 0 )
   {
      /* Find the FXO terminal number */
      COPY_AND_MOVE_FORWARD( curChar, "   \"#([0-9*]{1-25})S\" : RETURN ( #1 \":\" )\r\n", pDpOut );
      COPY_AND_MOVE_FORWARD( curChar, "   \"#*\" : RETURN ( \"*:\" )\r\n", pDpOut );            /* Internal call to all terminals */
      COPY_AND_MOVE_FORWARD( curChar, "   \"#([0-9*]{1-25})#\" : RETURN ( #1 \":\" )\r\n", pDpOut ); /* Internal call with terminator */
      vrgCurPoint = pstnDialPlan;
      while( 1 )
      {
         vrgOrChar = strchr( vrgCurPoint, '|' );
         if( vrgOrChar )
         {
            *vrgOrChar = '\0';
         }
         if( strlen( vrgCurPoint ) > 0 )
         {
            char pcPstnTerm[ MAX_STR ] = {0};

            snprintf( pcPstnTerm, sizeof(pcPstnTerm), "%u", (unsigned int)uPstnInterface );

            CLEAN_TIMERS( vrgCurPoint );
            REPLACE_CHAR( vrgCurPoint, 'X', 'x' );

            COPY_AND_MOVE_FORWARD( curChar, "   \"(", pDpOut );
            COPY_AND_MOVE_FORWARD( curChar, vrgCurPoint, pDpOut );
            COPY_AND_MOVE_FORWARD( curChar, ")\" : RETURN ( \"", pDpOut );
            COPY_AND_MOVE_FORWARD( curChar, pcPstnTerm, pDpOut ); /* Specify the PSTN terminal number directly. */
            COPY_AND_MOVE_FORWARD( curChar, ":\" #1 )\r\n", pDpOut );
         }
         vrgCurPoint = vrgOrChar + 1;
         if( !vrgOrChar )
         {
            break;
         }
      }
   }
   else
   {
      /* Internal Call Map only */
      COPY_AND_MOVE_FORWARD( curChar, "   \"#([0-9*]{1-25})S\" : RETURN ( #1 \":\" )\r\n", pDpOut );
      COPY_AND_MOVE_FORWARD( curChar, "   \"#*\" : RETURN ( \"*:\" )\r\n", pDpOut );
      COPY_AND_MOVE_FORWARD( curChar, "   \"#([0-9*]{1-25})#\" : RETURN ( #1 \":\" )\r\n", pDpOut );
   }
   COPY_AND_MOVE_FORWARD( curChar, "\r\n", pDpOut );

   /* SIP Calling and feature codes only activated if vpInst is valid */
   if( vpInst != CMGR_INVALID_HANDLE )
   {
      /* Call Barring map */
      if( bCbEnabled && bCbDm )
      {
         COPY_AND_MOVE_FORWARD( curChar, "MAP CBNumbers = \r\n", pDpOut );
         vrgCurPoint = cbDialPlan;
         while( 1 )
         {
            vrgOrChar = strchr( vrgCurPoint, '|' );
            if( vrgOrChar )
            {
               *vrgOrChar = '\0';
            }
            if( strlen( vrgCurPoint ) > 0 )
            {
               CLEAN_TIMERS( vrgCurPoint );
               REPLACE_CHAR( vrgCurPoint, 'X', 'x' );

               COPY_AND_MOVE_FORWARD( curChar, "   \"(", pDpOut );
               COPY_AND_MOVE_FORWARD( curChar, vrgCurPoint, pDpOut );
               COPY_AND_MOVE_FORWARD( curChar, ")\" : RETURN \r\n", pDpOut );
            }
            vrgCurPoint = vrgOrChar + 1;
            if( !vrgOrChar )
            {
               break;
            }
         }
         COPY_AND_MOVE_FORWARD( curChar, "\r\n", pDpOut );
      }

      COPY_AND_MOVE_FORWARD( curChar, "MAP SIPNumbers = \r\n", pDpOut );

      if( proxyDefined == BOS_TRUE )
      {
         /* Fill out digit map from here */
         vrgCurPoint = vrgDialPlan;
         while( 1 )
         {
            vrgOrChar = strchr( vrgCurPoint, '|' );

            if( vrgOrChar )
            {
               /* Set the or character to a \0 */
               *vrgOrChar = '\0';
            }
            if( strlen( vrgCurPoint ) > 0 )
            {
               /* Copy the vrgCurPoint string to the digit map */
               COPY_AND_MOVE_FORWARD( curChar, "   \"", pDpOut );
               CLEAN_TIMERS( vrgCurPoint );
               REPLACE_CHAR( vrgCurPoint, 'X', 'x' );
               char* pS = strchr( vrgCurPoint, 'S' );
               if( NULL != pS ) COPY_AND_MOVE_FORWARD( curChar, "(", pDpOut );
               /* If an 'x' character exists, replace it with the new
                  format (if there is a +, then {0-15}, otherwise {2}) */
               char* pX = strchr( vrgCurPoint, 'x' );
               if ( pX )
               {
                  while( pX )
                  {
                     int x;
                     char tempChar[ MAX_STR ] = {0};
                     char* pXEnd = pX;

                     /* Try to copy anything before the 'x's */
                     if( vrgCurPoint < pX )
                     {
                        *pX = '\0';
                        COPY_AND_MOVE_FORWARD( curChar, vrgCurPoint, pDpOut );
                        *pX = 'x';
                     }

                     /* Find the end of the 'x' string, counting as we go */
                     for( x = 0; *(char*)(pX + x + 1) == 'x'; x++ );
                     pXEnd = (pX + x) + 1;

                     COPY_AND_MOVE_FORWARD( curChar, "(x", pDpOut );
                     if( *pXEnd == '+' )
                     {
                        snprintf( tempChar, sizeof(tempChar), "{%d-%d})", x, (x > 15) ? (x + 1) : 15 );
                        pXEnd++;
                     }
                     else if( *pXEnd == '.' )
                     {
                        snprintf( tempChar, sizeof(tempChar), "{%d-%d})", x, (x > 15) ? (x + 1) : 15 );
                        pXEnd++;
                     }
                     else
                     {
                        snprintf( tempChar, sizeof(tempChar), ")" );
                        int y;
                        for(y = 0;y < x;y++)
                        {
                           COPY_AND_MOVE_FORWARD( curChar, "x", pDpOut );
                        }
                     }

                     COPY_AND_MOVE_FORWARD( curChar, tempChar, pDpOut );

                     /* move vrgCurPoint to the end of our "parsed" token */
                     vrgCurPoint = pXEnd;
                     pX = strchr( vrgCurPoint, 'x' );
                  }
               }
               else
               {
                  /* Copy everything up to the 'S' if there were no 'x's */
                  if( NULL != pS )
                  {
                     *pS = '\0';
                     COPY_AND_MOVE_FORWARD( curChar, vrgCurPoint, pDpOut );
                     vrgCurPoint = pS;
                     *pS = 'S';
                  }
               }

               if( NULL != pS ) COPY_AND_MOVE_FORWARD( curChar, ")", pDpOut );
               COPY_AND_MOVE_FORWARD( curChar, vrgCurPoint, pDpOut );

               if( *vrgCurPoint == 'S' )
               {
                  COPY_AND_MOVE_FORWARD( curChar, "\" : RETURN ( #1 =sdelim =domain =edelim )\r\n", pDpOut );
               }
               else
               {
                  COPY_AND_MOVE_FORWARD( curChar, "\" : RETURN ( #0 =sdelim =domain =edelim )\r\n", pDpOut );
               }

               /* Move vrgCurPoint to the next '|' part */
               vrgCurPoint = vrgOrChar + 1;
            }
            if( !vrgOrChar )
            {
               break;
            }
         } /* while (1) */
      } /* proxyDefined == BOS_TRUE */
      else
      {
         /* If no proxy is defined, use the default peer-to-peer digit map */
         COPY_AND_MOVE_FORWARD( curChar, "   \"([1-9])00(x)\" : RETURN ( #0 =sdelim =domain #2 =edelim )\r\n", pDpOut );
         COPY_AND_MOVE_FORWARD( curChar, "   \"([1-9])0(xx)\" : RETURN ( #0 =sdelim =domain #2 =edelim )\r\n", pDpOut );
         COPY_AND_MOVE_FORWARD( curChar, "   \"([1-9])1(xx)\" : RETURN ( #0 =sdelim =domain \"1\" #2 =edelim )\r\n", pDpOut );
         COPY_AND_MOVE_FORWARD( curChar, "   \"([1-9])2([0-4]x)\" : RETURN ( #0 =sdelim =domain \"2\" #2 =edelim )\r\n", pDpOut );
         COPY_AND_MOVE_FORWARD( curChar, "   \"([1-9])25([0-4])\" : RETURN ( #0 =sdelim =domain \"25\" #2 =edelim )\r\n", pDpOut );
      }

      COPY_AND_MOVE_FORWARD( curChar, "\r\n", pDpOut );

      COPY_AND_MOVE_FORWARD( curChar, "MAP ImmediateVSCs = \r\n", pDpOut ); // Matches and executes immediate VSCs. Returns nothing
      COPY_AND_MOVE_FORWARD( curChar, "   \"*6[01]\" : CW-TOGGLE; RECALL\r\n", pDpOut ); /* Call waiting toggle */
      COPY_AND_MOVE_FORWARD( curChar, "   \"*74\"    : USEMAP( =ForwardingNumber )\r\n", pDpOut ); /* CF Program */
      COPY_AND_MOVE_FORWARD( curChar, "   \"*71\"    : CF-ACTIVATE; RECALL\r\n", pDpOut ); /* CF Activate */
      COPY_AND_MOVE_FORWARD( curChar, "   \"*75\"    : CF-DEACTIVATE; RECALL\r\n", pDpOut ); /* CF Deactivate */
      COPY_AND_MOVE_FORWARD( curChar, "   \"*85([0-9]{4})0\" : CB-DEACTIVATE (#1)\r\n", pDpOut ); /* CallBarring Deactivate */
      COPY_AND_MOVE_FORWARD( curChar, "   \"*85([0-9]{4})1\" : CB-ACTIVATEALL (#1)\r\n", pDpOut ); /* CallBarring Activate All */
      COPY_AND_MOVE_FORWARD( curChar, "   \"*85([0-9]{4})2\" : CB-ACTIVATEDM (#1)\r\n", pDpOut ); /* CallBarring Activate Digitmap */
      COPY_AND_MOVE_FORWARD( curChar, "   \"*68\"    : AR-ACTIVATE (#0)\r\n", pDpOut );   // Redial
      COPY_AND_MOVE_FORWARD( curChar, "   \"*69\"    : AC-ACTIVATE (#0)\r\n", pDpOut );   // Call Return
      COPY_AND_MOVE_FORWARD( curChar, "   \"*78\"    : WARMLINE-ACTIVATE-VIA-DIIGITMAP (#0)\r\n", pDpOut );   // Warmline
      COPY_AND_MOVE_FORWARD( curChar, "   \"*79\"    : WARMLINE-DEACTIVATE-VIA-DIGITMAP (#0)\r\n", pDpOut );   // Warmline
      COPY_AND_MOVE_FORWARD( curChar, "   \"*80\"    : ACR-ACTIVATE (#0)\r\n", pDpOut ); /* Anonymous call reject enable */
      COPY_AND_MOVE_FORWARD( curChar, "   \"*81\"    : ACR-DEACTIVATE (#0)\r\n", pDpOut ); /* Anonymous call reject disable */
      COPY_AND_MOVE_FORWARD( curChar, "   \"*86\"    : DND-ACTIVATE (#0)\r\n", pDpOut ); /* DND Enable */
      COPY_AND_MOVE_FORWARD( curChar, "   \"*87\"    : DND-DEACTIVATE (#0)\r\n", pDpOut ); /* DND Disable */
      COPY_AND_MOVE_FORWARD( curChar, "\r\n", pDpOut );
      COPY_AND_MOVE_FORWARD( curChar, "MAP DelayedVSCs = \r\n", pDpOut ); // Make some state change, then continue processing dialing
      COPY_AND_MOVE_FORWARD( curChar, "   \"*82\"    : CID-SUPPRESS; RECALL; USEMAP (=MainTable)\r\n", pDpOut ); /* CID block for this call only */
      COPY_AND_MOVE_FORWARD( curChar, "   \"*90\"    : CID-DELIVER; RECALL; USEMAP (=MainTable)\r\n", pDpOut ); /* CID unblock this call only */
      COPY_AND_MOVE_FORWARD( curChar, "\r\n\0", pDpOut );

      COPY_AND_MOVE_FORWARD( curChar, "MAP ForwardingNumber = \r\n", pDpOut );
      COPY_AND_MOVE_FORWARD( curChar, "   \"([0-9*]{1-25})#\" : CF-PROGRAM ( #1 );  RECALL\r\n", pDpOut ); /* This returns a dialstring for forwarding */
//       COPY_AND_MOVE_FORWARD( curChar, "   \"(=IntNumbers)\"  : CF-PROGRAM ( #0v ); RECALL\r\n", pDpOut );
//       COPY_AND_MOVE_FORWARD( curChar, "   \"(=SIPNumbers)\"  : CF-PROGRAM (\"sip:\" #0v =port); RECALL\r\n", pDpOut ); /* This returns a SIPURI for forwarding */
      COPY_AND_MOVE_FORWARD( curChar, "\r\n\0", pDpOut );
//       (\"sip:\" #0v =port); RECALL\r\n", pDpOut );
      COPY_AND_MOVE_FORWARD( curChar, "MAP EmergencyNumbers = \r\n", pDpOut );
      COPY_AND_MOVE_FORWARD( curChar, "   \"911\" : RETURN ( #0 =sdelim =domain =edelim =port )\r\n", pDpOut );
   }

   /* Dump out the final dialplan line-by-line */
#if VOICE_DIALPLAN_DEBUG
   CMINTFLOG_INFO(( "Dialplan:" ));
   int dpLine;
   char* dpLinePrintStart = pDpOut;
   for( dpLine = 1; strchr( dpLinePrintStart, '\n' ); dpLine++ )
   {
      char* lineEnd = strchr( dpLinePrintStart, '\n' );
      *lineEnd = '\0';
       CMINTFLOG_INFO(( "%d: %s", dpLine, dpLinePrintStart ));
      *lineEnd = '\n';
      dpLinePrintStart = lineEnd + 1;
   }
#endif /* VOICE_DIALPLAN_DEBUG */

   return BOS_TRUE;
}

/*****************************************************************************
** FUNCTION:   mapCmToT38Session
**
** PURPOSE:    Maps a CM session handle to a T38 session handle
**
** PARAMETERS: uHdl - Call Manager Session id
**             pHdlT38 - ptr to output variable
**
** RETURNS:    BOS_STATUS_OK on success, BOS_STATUS_ERR otherwise.
**
** NOTE:
**
******************************************************************************/
static BOS_STATUS mapCmToT38Session( int uHdl, int * pHdlT38 )
{
   int i;

   if( pHdlT38 )
   {
      MUTEX_ACQUIRE( cmT38SessMutex, T38_SESS_MUTEX_NAME );

      for( i = 0; i < T38_MAX_CNX; i++ )
      {
         if( uHdl == cmT38SessionMap[i].cmSes )
         {
#if T38_SESS_DEBUG
            CMINTFLOG_INFO(( "cmHdl 0x%08x, t38Hdl 0x%08x", uHdl, cmT38SessionMap[i].t38Hdl ));
#endif /* T38_SESS_DEBUG */

            *pHdlT38 = cmT38SessionMap[i].t38Hdl;
            MUTEX_RELEASE( cmT38SessMutex, T38_SESS_MUTEX_NAME );
            return BOS_STATUS_OK;
         }
      }
#if T38_SESS_DEBUG
      CMINTFLOG_ERROR(( "FAILED for hdl %d", uHdl));
#endif /* T38_SESS_DEBUG */

      *pHdlT38 = CMGR_INVALID_HANDLE;
      MUTEX_RELEASE( cmT38SessMutex, T38_SESS_MUTEX_NAME );
   }

   return BOS_STATUS_ERR;
}

/*****************************************************************************
** FUNCTION:   mapT38ToCmSession
**
** PURPOSE:    Maps a T38 session handle to a CM session handle
**
** PARAMETERS: uHdl - Call Manager Session id
**             pCmHdl - pointer to output variable
**
** RETURNS:    BOS_STATUS_OK on success, BOS_STATUS_ERR otherwise.
**
** NOTE:
**
******************************************************************************/
static BOS_STATUS mapT38ToCmSession( int t38Hdl, int * pCmHdl )
{
   int i;

   if( pCmHdl )
   {
      MUTEX_ACQUIRE( cmT38SessMutex, T38_SESS_MUTEX_NAME );

      for( i = 0; i < T38_MAX_CNX; i++ )
      {
         if( t38Hdl == cmT38SessionMap[i].t38Hdl )
         {
#if T38_SESS_DEBUG
            CMINTFLOG_INFO(( "t38Hdl 0x%08x, cmHdl 0x%08x", t38Hdl, cmT38SessionMap[i].cmSes));
#endif /* T38_SESS_DEBUG */

            *pCmHdl = cmT38SessionMap[i].cmSes;
            MUTEX_RELEASE( cmT38SessMutex, T38_SESS_MUTEX_NAME );
            return BOS_STATUS_OK;
         }
      }
#if T38_SESS_DEBUG
      CMINTFLOG_ERROR(( "FAILED for hdl %d", t38Hdl));
#endif /* T38_SESS_DEBUG */

      *pCmHdl = CMGR_INVALID_HANDLE;
      MUTEX_RELEASE( cmT38SessMutex, T38_SESS_MUTEX_NAME );
   }

   return BOS_STATUS_ERR;
}

/*****************************************************************************
** FUNCTION:   reserveNewT38SessionEntry
**
** PURPOSE:    Reserves a new entry in the T38 sessionlist and assigns to cm hdl
**
** PARAMETERS: uHdl - Call Manager Session id
**
** RETURNS:    BOS_STATUS_OK on success, BOS_STATUS_ERR otherwise.
**
** NOTE:
**
******************************************************************************/
static BOS_STATUS reserveNewT38SessionEntry( int uHdl )
{
   int i;

   MUTEX_ACQUIRE( cmT38SessMutex, T38_SESS_MUTEX_NAME );

   for( i = 0; i < T38_MAX_CNX; i++ )
   {
      if( cmT38SessionMap[i].cmSes == CMGR_INVALID_HANDLE &&
          cmT38SessionMap[i].t38Hdl == CMGR_INVALID_HANDLE )
      {
         cmT38SessionMap[i].cmSes = uHdl;
#if T38_SESS_DEBUG
         CMINTFLOG_INFO(( "cmHdl 0x%08x", uHdl));
#endif /* T38_SESS_DEBUG */

         MUTEX_RELEASE( cmT38SessMutex, T38_SESS_MUTEX_NAME );
         return BOS_STATUS_OK;
      }
   }
#if T38_SESS_DEBUG
   CMINTFLOG_ERROR(( "FAILED for hdl %d", uHdl));
#endif /* T38_SESS_DEBUG */

   MUTEX_RELEASE( cmT38SessMutex, T38_SESS_MUTEX_NAME );

   return BOS_STATUS_ERR;
}

/*****************************************************************************
** FUNCTION:   assignT38Session
**
** PURPOSE:    Assigns a CM session handle to a T38 session handle
**
** PARAMETERS: uHdl - Call Manager Session id
**
** RETURNS:    BOS_STATUS_OK on success, BOS_STATUS_ERR otherwise
**
** NOTE: A session in the t38 session list must be reserved via reserveNewT38SessionEntry
**       prior to calling this function
**
******************************************************************************/
static BOS_STATUS assignT38Session( int cmHdl, int t38SessionHdl )
{
   int i;

   MUTEX_ACQUIRE( cmT38SessMutex, T38_SESS_MUTEX_NAME );

   for( i = 0; i < T38_MAX_CNX; i++ )
   {
      if( cmHdl == cmT38SessionMap[i].cmSes )
      {
#if T38_SESS_DEBUG
         CMINTFLOG_INFO(( "cmHdl 0x%08x, t38Hdl 0x%08x", cmHdl, cmT38SessionMap[i].t38Hdl ));
#endif /* T38_SESS_DEBUG */

         cmT38SessionMap[i].t38Hdl = t38SessionHdl;
         MUTEX_RELEASE( cmT38SessMutex, T38_SESS_MUTEX_NAME );
         return BOS_STATUS_OK;
      }
   }
#if T38_SESS_DEBUG
   CMINTFLOG_ERROR(( "FAILED for hdl %d %d", cmHdl, t38SessionHdl));
#endif /* T38_SESS_DEBUG */

   MUTEX_RELEASE( cmT38SessMutex, T38_SESS_MUTEX_NAME );

   return BOS_STATUS_ERR;
}

/*****************************************************************************
** FUNCTION:   freeT38Session
**
** PURPOSE:    Frees a t38 session
**
** PARAMETERS: cmHdl - Call Manager Session id
**
** RETURNS:    BOS_STATUS_OK on success, BOS_STATUS_ERR otherwise
**
** NOTE:
**
******************************************************************************/
static BOS_STATUS freeT38Session( int cmHdl )
{
   int i;

   MUTEX_ACQUIRE( cmT38SessMutex, T38_SESS_MUTEX_NAME );

   for( i = 0; i < T38_MAX_CNX; i++ )
   {
      if( cmHdl == cmT38SessionMap[i].cmSes )
      {
#if T38_SESS_DEBUG
         CMINTFLOG_INFO(( "cmHdl 0x%08x, t38Hdl 0x%08x", cmHdl, cmT38SessionMap[i].t38Hdl ));
#endif /* T38_SESS_DEBUG */

         cmT38SessionMap[i].t38Hdl = CMGR_INVALID_HANDLE;
         cmT38SessionMap[i].cmSes = CMGR_INVALID_HANDLE;
      }
   }

   MUTEX_RELEASE( cmT38SessMutex, T38_SESS_MUTEX_NAME );

   return( BOS_STATUS_OK );
}


/*****************************************************************************
** FUNCTION:   t38SessionListInit
**
** PURPOSE:    Initializes the t38 session list
**
** PARAMETERS: none
**
** RETURNS:    BOS_STATUS_ERR if not successfull
**
** NOTE:
**
******************************************************************************/
static BOS_STATUS t38SessionListInit( void )
{
   int i;
   char MutexName[16];
   BOS_STATUS bosStatus;

   /* Create the t38 session list access mutex */
   snprintf( MutexName, sizeof( MutexName ), "%s", T38_SESS_MUTEX_NAME );
   bosStatus = bosMutexCreate( MutexName, &cmT38SessMutex );

   if ( bosStatus != BOS_STATUS_OK )
   {
      CMINTFLOG_ERROR(( "T38 session mutex failed with error code (%d)", bosStatus ));
      return( BOS_STATUS_ERR );
   }

   MUTEX_ACQUIRE( cmT38SessMutex, T38_SESS_MUTEX_NAME );

   /* Clear the session list */
   for( i = 0;i < T38_MAX_CNX;i++ )
   {
      cmT38SessionMap[i].cmSes = CMGR_INVALID_HANDLE;
      cmT38SessionMap[i].t38Hdl = CMGR_INVALID_HANDLE;
   }

   MUTEX_RELEASE( cmT38SessMutex, T38_SESS_MUTEX_NAME );

   return( BOS_STATUS_OK );
}

/*****************************************************************************
** FUNCTION:   t38SessionListDeInit
**
** PURPOSE:    DeInitializes the t38 session list
**
** PARAMETERS: none
**
** RETURNS:    BOS_STATUS_ERR if not successfull
**
** NOTE:
**
******************************************************************************/
static BOS_STATUS t38SessionListDeInit( void )
{
   int i;
   BOS_STATUS bosStatus;

   MUTEX_ACQUIRE( cmT38SessMutex, T38_SESS_MUTEX_NAME );

   /* Clear the session list */
   for( i = 0;i < T38_MAX_CNX;i++ )
   {
      cmT38SessionMap[i].cmSes = CMGR_INVALID_HANDLE;
      cmT38SessionMap[i].t38Hdl = CMGR_INVALID_HANDLE;
   }

   MUTEX_RELEASE( cmT38SessMutex, T38_SESS_MUTEX_NAME );

   /* destroy the t38 session list access mutex */
   bosStatus = bosMutexDestroy( &cmT38SessMutex );
   if ( bosStatus != BOS_STATUS_OK )
   {
      CMINTFLOG_ERROR(( "T38 session mutex destroy failed with error code (%d)", bosStatus ));
      return( BOS_STATUS_ERR );
   }

   return( BOS_STATUS_OK );
}

#if CMGRCFG_FIREWALL_CONTROL
/*****************************************************************************
** FUNCTION:   cmFirewallInit
**
** PURPOSE:    Initializes firewall by enabling the SIP port
**
** PARAMETERS: cmCfg - Call manager main configuration block
**
** RETURNS:    BOS_STATUS_ERR if not successfull
**
** NOTE:
**
******************************************************************************/
static BOS_STATUS cmFirewallInit( void )
{
/* Open SIP port here from firewall callback */
   CMGRFWINFO cmgrFwInfo;
   CMGRFWCMD cmgrFwCmd = eCMGRFWCMD_OPEN;
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, netInst; /* Maps CM<->MDM lines */
   char mdmSipPort[ MAX_STR ] = "1";

   getFirstActiveSipNetworkInstForFirstVp( &vpInst, &netInst);

   parms.op[0] = vpInst;
   parms.op[1] = netInst;
   voiceCmsAcquireLock();
   /* Grab the SIP port from MDM */
   dalVoice_GetSipUserAgentPort( &parms, mdmSipPort, MAX_STR );
   /* Release Lock */
   voiceCmsReleaseLock();

   cmgrFwInfo.uPort = atoi(mdmSipPort);
   BOS_UINT32 uUsr = 0;
   cmgrFwInfo.eProt = eCMGRFWPROT_UDP_TCP;

   cmgrFwInfo.ipAdd.ipType = BOS_IPADDRESS_TYPE_V4;
#if VOICE_IPV6_SUPPORT
   char tempObj[MAX_STR] = { 0 };
   voiceCmsAcquireLock();
   dalVoice_GetIpFamily( &parms, tempObj, sizeof(tempObj));
   voiceCmsReleaseLock();
   if (!cmsUtl_strcmp( tempObj, MDMVS_IPV6 ))
   {
      cmgrFwInfo.ipAdd.ipType = BOS_IPADDRESS_TYPE_V6;
   }
#endif
   bosIpAddrCreateZero(bosIpAddrGetType(&cmgrFwInfo.ipAdd), &cmgrFwInfo.ipAdd);
   cmFirewallCb( cmgrFwCmd, uUsr, &cmgrFwInfo );

   return ( BOS_STATUS_OK );
}
#endif

/*****************************************************************************
** FUNCTION:   voiceCmUpdateCctkTrace
**
** PURPOSE:    Configure CCTK trace parameters
**
** PARAMETERS: None.
**
** RETURNS:    Nothing.
**
** NOTE:       None
**
******************************************************************************/
void voiceCmUpdateCctkTrace( void )
{
   CMGRRECONFIG reConfig;
   char tempObj[MAX_STR] = {0};

   /* Update CCTK/SIP logging */
   memset( &reConfig, 0, sizeof( CMGRRECONFIG ) );

   /* Acquire Lock */
   voiceCmsAcquireLock();

   /* Retrieve config from mdm */
   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetCCTKTraceLevel( NULL, tempObj, MAX_STR );
   reConfig.uLevel = (BOS_UINT16)getIdFromStr( tempObj, cmCctkTraceLvlMap );

   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetCCTKTraceGroup( NULL, tempObj, MAX_STR );
   reConfig.uGroup = (BOS_UINT16)getCctkTraceGroup( tempObj );

   /* Release Lock */
   voiceCmsReleaseLock();

   /* Need to update default table as well because it is used by the trace handler */
   CMINTFLOG_INFO(( "Setting CCTK Trace Level to 0x%X", reConfig.uLevel ));
   gCfgBlkDefault.sys.xtl.loc.debug.trace.uLevel = reConfig.uLevel;
   CMINTFLOG_INFO(( "Setting CCTK Trace Group to 0x%X", reConfig.uGroup ));
   gCfgBlkDefault.sys.xtl.loc.debug.trace.uGroup = reConfig.uGroup;

   /* Update call manager */
   reConfig.eCfgAction = eCMCFGACT_CFGTRACE;
   cmgrCmd( eCMCMD_NEWCONFIG, (void *)&reConfig );
}

/*****************************************************************************
** FUNCTION:   setEndptGains
**
** PURPOSE:    Configure endpoint line gains
**
** PARAMETERS: uPhy - endpoint id
**
** RETURNS:    Nothing.
**
** NOTE:
**
******************************************************************************/
static void setEndptGains( unsigned int uTerm )
{
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   EPCMD_PARMS consoleCmdParams;
   int vpInst, extInst;
   CmsRet ret;
   int   rxgain, txgain;
   TERMTYPE  type;
   UINT32    endpt;
   UINT32    termId;

   CMINTFLOG_DEBUG(( "uTerm %d", uTerm ));

   type = mapTermNumToTermType( uTerm );
   endpt = dispMapTermNumToEndptId( uTerm );
   if( endpt == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "invalid endpt id associated to uTerm %d", uTerm ));
      return;
   }

   termId = dispMapTermNumToTermId( uTerm );
   if( termId == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "invalid term id associated to uTerm %d", uTerm ));
      return;
   }

   voiceCmsAcquireLock();
   dalVoice_mapSpNumToSvcInst( 0, &vpInst );
   voiceCmsReleaseLock();

   if( type == TERMTYPE_FXS )
   {
      CMINTFLOG_DEBUG(( "fxs endpoint on terminal(%d)", uTerm ));

      voiceCmsAcquireLock();
      dalVoice_mapExtNumToExtInst( vpInst, termId, &extInst);
      voiceCmsReleaseLock();

      parms.op[0] = vpInst;
      parms.op[1] = extInst;

      voiceCmsAcquireLock();
      dalVoice_GetCallCtrlExtFxsAssoc( &parms );
      voiceCmsReleaseLock();
      parms.op[1] = parms.op[2];
      parms.op[2] = 0;

      /* rx gain */
      voiceCmsAcquireLock();
      ret = dalVoice_GetVoiceFxsLineRxGain(&parms, &rxgain );
      voiceCmsReleaseLock();
      if( ret == CMSRET_SUCCESS )
      {
         memset(&consoleCmdParams, 0, sizeof(consoleCmdParams));
         consoleCmdParams.arg[0] = rxgain;
         vrgEndptConsoleCmd( (ENDPT_STATE *)&vrgEndptArchive[endpt], EPCMD_EGRESSGAIN_SET, &consoleCmdParams );
         CMINTFLOG_DEBUG(( "endpt %d, RX gaindB %d", endpt, consoleCmdParams.arg[0] ));
      }

      /* tx gain */
      voiceCmsAcquireLock();
      ret = dalVoice_GetVoiceFxsLineTxGain(&parms, &txgain );
      voiceCmsReleaseLock();
      if(ret == CMSRET_SUCCESS)
      {
         memset(&consoleCmdParams, 0, sizeof(consoleCmdParams));
         consoleCmdParams.arg[0] = txgain;
         vrgEndptConsoleCmd( (ENDPT_STATE *)&vrgEndptArchive[endpt], EPCMD_INGRESSGAIN_SET, &consoleCmdParams );
         CMINTFLOG_DEBUG(( "endpt %d, TX gaindB %d", endpt, consoleCmdParams.arg[0] ));
      }
   }
   else if( type == TERMTYPE_FXO )
   {
      CMINTFLOG_DEBUG(( "fxo endpoint on terminal(%d)", uTerm ));
   }
   else if( type == TERMTYPE_NOSIG )
   {
      CMINTFLOG_DEBUG(( "nosig endpoint on terminal(%d)", uTerm ));
   }
   else if( type == TERMTYPE_SIP )
   {
      CMINTFLOG_ERROR(( "sip endpoint on terminal(%d) ??? ", uTerm ));
      return;
   }

   return;
}


/*****************************************************************************
 * External Callbacks                                                        *
 ****************************************************************************/


/*****************************************************************************
** FUNCTION:   vrgEndptEventCb
**
** PURPOSE:    Callback function for receiving EPT (Endpoint) events
**
** PARAMETERS: endptState - pointer to the endpoint state data
**             cxid       - connection identifier to report this event against
**             event      - event to be reported
**             data       - extra information (example: reason code)
**
** RETURNS:    Nothing
**
** NOTE:       This callback is called from a thread within the EPT module.
**
******************************************************************************/
void vrgEndptEventCb( ENDPT_STATE *endptState, int cxid, EPEVT event, void *pdata, int length, int data )
{
   BOS_UINT32 cmEvt;
   BOS_UINT32 endpt;
   BOS_UINT32 cmSes;
   void* pEventData = NULL;
   char* tempEvent = getStrFromId( event, vrgEpEvtTextMap );
   EPTDTMF dtmfValue;
   BOS_UINT32 uTerminal;

   endpt = (endptState != NULL) ? endptState->lineId : CMGR_INVALID_HANDLE;
   if( endpt == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_INFO(( "No endpoint specified. Ignoring event [%s]", (tempEvent == NULL) ? "(null)" : tempEvent ));
      return;
   }

   CMINTFLOG_DEBUG(( "endpt[%d] event[%d] pdata[0x%X] length[%d] data[%d]", endptState->lineId , event, pdata, length, data));

   uTerminal = dispMapEndptIdToTermNum( endpt );
   if( uTerminal == DISPATCH_INVALID )
   {
      CMINTFLOG_INFO(( "Unable to find terminal assigned to ep [%d]", endpt ));
      return;
   }

   cmEvt = mapItem( event, cmEpEvtMap, VRG_TO_CM );
   if( cmEvt == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_INFO(( "epEvt [%s] - No map to CMGR event!", (tempEvent == NULL) ? "(null)" : tempEvent ));
      return;
   }

   cmSes = ( cxid < 0 ) ? CMGR_INVALID_HANDLE : cxid;

   if( event == EPEVT_INGRESS_DTMF )
   {
      pEventData = (void*) ( (BOS_UINTP) data );
   }
   else if(event >= EPEVT_DTMF0 && event <= EPEVT_DTMFD)
   {
      if (data == EPDTMFACT_TONEON)
      {
         dtmfValue = eEPTDTMF_TONEON;
      }
      else if (data == EPDTMFACT_TONEOFF)
      {
         dtmfValue = eEPTDTMF_TONEOFF;
      }
      else
      {
         dtmfValue = eEPTDTMF_NOTONE;
      }

      pEventData = (void*) &(dtmfValue);
   }
   else if( event == EPEVT_FAX )
   {
      /* Nothing to do here */
   }
   else if( event == EPEVT_MODEM )
   {
      /* do nothting */
   }

   if( mapTermNumToTermType( uTerminal ) == TERMTYPE_FXO )
   {
      DAL_VOICE_PARMS parms;
      char tempObj[ MAX_STR ] = {0};
      int i;

      memset( &parms, 0, sizeof( DAL_VOICE_PARMS ) );
      memset( tempObj, 0, sizeof( tempObj ) );

      /* Acquire lock */
      voiceCmsAcquireLock();
      dalVoice_mapSpNumToSvcInst( 0, &parms.op[0] );

      /* We only support a single PSTN endpoint, reset parms */
      dalVoice_GetPstnRouteRule( &parms, tempObj, MAX_STR );
      /* Release lock */
      voiceCmsReleaseLock();

      switch ( event )
      {
         case EPEVT_RINGDET:
         {
            /* First ring */
            if( fxoFirstRing == BOS_TRUE )
            {
               /* If this is the first ring, set it to FALSE and wait
               ** for either CLID_RX or the second ring to initiate the call.
               */
               fxoFirstRing = BOS_FALSE;

               /* Clear our clidRx information */
               memset( &vrgClidRxData, 0 , sizeof(EPCLIDRX_DATA) );
            }
            /* Second ring */
            else if( fxoPlacedCall == BOS_FALSE )
            {
               /* Second ring - we need to initiate the call */
               fxoPlacedCall = BOS_TRUE;
               vrgCmCtl( eEPTEVT_OFFHOOK, uTerminal, cmSes, pEventData );

               /* LINE routing */
               if( strcasecmp( PSTN_INC_ROUTING_RULE_SELECT_LINE, tempObj ) == 0 )
               {
                  char* pCur;
                  char* pDelim;

                  memset( tempObj, 0, sizeof(tempObj));
#if 0
                  dispGetFxoRoutingList( tempObj );
#else
                  /* Acquire lock */
                  voiceCmsAcquireLock();
                  dalVoice_GetPstnRouteData( &parms, tempObj, MAX_STR );
                  /* Release lock */
                  voiceCmsReleaseLock();
#endif
                  /* Send '#' */
                  dtmfValue = eEPTDTMF_NOTONE;
                  vrgCmCtl( eEPTEVT_DTMFH, uTerminal, cmSes, &dtmfValue );

                  pCur = (char*)&tempObj[0];
                  while( pCur != NULL )
                  {
                     int j;
                     pDelim = strchr( pCur, ',' );
                     if( pDelim != NULL )
                     {
                        *(pDelim) = '\0';
                     }

                     for( j = 0; pCur[j] != '\0'; j++ )
                     {
                        cmEvt = mapItem( (unsigned int)pCur[j], vrgDigitsMap, VRG_TO_CM );
                        if( cmEvt != CMGR_INVALID_HANDLE )
                        {
                           dtmfValue = eEPTDTMF_NOTONE;
                           vrgCmCtl( cmEvt, uTerminal, cmSes, &dtmfValue );
                        }
                     }

                     /* Send on-off '*' as delimiter */
                     dtmfValue = eEPTDTMF_NOTONE;
                     vrgCmCtl( eEPTEVT_DTMFS, uTerminal, cmSes, &dtmfValue );

                     if( pDelim == NULL )
                     {
                        pCur = NULL;
                     }
                     else
                     {
                        pCur = pDelim + 1;
                     }
                  }

                  /* Send '#' terminator */
                  dtmfValue = eEPTDTMF_NOTONE;
                  vrgCmCtl( eEPTEVT_DTMFH, uTerminal, cmSes, &dtmfValue );
               }
               /* AUTO */
               else if( strcmp( PSTN_INC_ROUTING_RULE_SELECT_AUTO, tempObj ) == 0 )
               {
                  /* Call Everyone by dialing "#*" */

                  /* Send '#' */
                  dtmfValue = eEPTDTMF_NOTONE;
                  vrgCmCtl( eEPTEVT_DTMFH, uTerminal, cmSes, &dtmfValue );

                  /* Send '*' */
                  dtmfValue = eEPTDTMF_NOTONE;
                  vrgCmCtl( eEPTEVT_DTMFS, uTerminal, cmSes, &dtmfValue );
               }
               /* VOIP */
               else
               {
                  memset( tempObj, 0, sizeof( tempObj ) );
                  /* Acquire lock */
                  voiceCmsAcquireLock();
                  dalVoice_GetPstnRouteData( &parms, tempObj, MAX_STR );
                  /* Release lock */
                  voiceCmsReleaseLock();

                  for( i = 0; tempObj[i] != '\0'; i++ )
                  {
                     cmEvt = mapItem( (unsigned int)tempObj[i], vrgDigitsMap, VRG_TO_CM );
                     if( cmEvt != CMGR_INVALID_HANDLE )
                     {
                        dtmfValue = eEPTDTMF_NOTONE;
                        vrgCmCtl( cmEvt, uTerminal, cmSes, &dtmfValue );
                     }
                  }
               }
            }
            /* Subsequent rings */
            else
            {
               /* After second ring - call is placed already, so do nothing */
            }
         }
         break;

         case EPEVT_RINGOFF:
         {
            /* Nothing to do */
         }
         break;

         case EPEVT_RINGEND:
         {
            /* Put the terminal in onhook state */
            CMINTFLOG_INFO(( "Sending ONHOOK for terminal [%d]", uTerminal ));
            vrgCmCtl( eEPTEVT_ONHOOK, uTerminal, cmSes, pEventData );
            fxoFirstRing = BOS_TRUE;
            fxoPlacedCall = BOS_FALSE;
         }
         break;

         case EPEVT_DTMF_CLIDRX:
         case EPEVT_FSK_CLIDRX:
         {
            if( fxoPlacedCall != BOS_TRUE )
            {
               /* Copy over CLIDRX information to our cached variable */
               if( pdata == NULL || length <= 0 || length > (int)sizeof( vrgClidRxData ) )
               {
                  CMINTFLOG_ERROR(( "CLIDRX payload length [%d] invalid (max %u), pdata [0x%X]. Dropping.", length, (unsigned int)sizeof( vrgClidRxData ), pdata ));
                  break;
               }
               memcpy( &vrgClidRxData, pdata, length );
            }
         }
         break;

         /* If FXO did not detect dial tone, send an onhook event to terminate
         ** the call.
         */
         case EPEVT_CPTONETIMEOUT:
         {
            BOS_UINT32 eptId = dispMapTermNumToEndptId( uTerminal );
            if ( eptId != DISPATCH_INVALID )
            {
               /* Put the terminal in onhook state */
               CMINTFLOG_INFO(( "Sending ONHOOK for terminal [%d] eptId [%u]",
                  uTerminal,
                  eptId ));

               vrgEndptSignal( (ENDPT_STATE *)&vrgEndptArchive[ eptId ],   /* Pointer to the endpoint state object */
                               -1,                                         /* VRG cnxId */
                               EPSIG_ONHOOK,                               /* Signal */
                               TRUE,                                       /* Signal Value */
                               -1,                                         /* Duration - not used */
                               -1,                                         /* Period - not used */
                               -1 );                                       /* Repetition - not used */

               vrgCmCtl( eEPTEVT_ONHOOK, uTerminal, cmSes, pEventData );
               fxoFirstRing = BOS_TRUE;
               fxoPlacedCall = BOS_FALSE;
            }
         }
         break;

         /* If FXO did detect a dial tone, send an offhook event for the FXO
         ** terminal to connect the call.
         */
         case EPEVT_OPCOMPLETE:
         {
            CMINTFLOG_INFO(( "Sending OFFHOOK for terminal [%d]", uTerminal ));
            vrgCmCtl( eEPTEVT_OFFHOOK, uTerminal, cmSes, pEventData );
         }

         default:
         break;
      }
      return;
   }
   else if( mapTermNumToTermType( uTerminal ) == TERMTYPE_FXS )
   {
     switch ( event )
     {
         case EPEVT_VBD_STOP:
         {
            if( data != EVEVTVDBSTOP_EXTLOWENERGY ) /* drops VBD_STOP event when reason is not Extended low energy */
            {
                CMINTFLOG_INFO(( "Event EPEVT_VBD_STOP reason %d received.", data ));
                return;
            } 
         }
         break;
         case EPEVT_DIALTONE:
         {
            CMINTFLOG_INFO(( "TERMTYPE_FXS Line[%d],Event EPEVT_DIALTONE received.", endptState->lineId ));
         }
         break;
         case EPEVT_DIALTONE_END:
         {
            CMINTFLOG_INFO(( "TERMTYPE_FXS Line[%d],Event EPEVT_DIALTONE_END received.", endptState->lineId ));
         }
         break;
         case EPEVT_LT_RESULT:
         {
            DAL_VOICE_PARMS parms;
            unsigned int result = TRUE;
            char requested_test[20];

            CMINTFLOG_INFO(( "Event EPEVT_LT_RESULT received on ept (%d), test_id (%d) result (%p).", endpt, data, pdata ));

            memset(&parms, 0, sizeof(parms));
            memset(&requested_test, 0, sizeof(requested_test));

            voiceCmsAcquireLock();

            dalVoice_mapSpNumToVpInst( 0, &parms.op[0] );
            parms.op[1] = endpt;

            dalVoice_mapPotsFxsNumToInst( &parms, &parms.op[1]);
            dalVoice_GetFxsDiagTestSelector( &parms, requested_test, sizeof(requested_test));

            voiceCmsReleaseLock();

            if( data == VRG_LT_VOLT )
            {
                ENDPT_LT_VOLT  volt = ((ENDPT_LT_RESULT *)pdata)->data.volt;
                if(!strcmp(requested_test, MDMVS_FOREIGN_VOLTAGE))
                {
                    if( volt.tac > 50000 || volt.rac > 50000 ||
                        volt.tdc > 135000 || volt.rdc > 135000 )
                    {
                        result = FALSE;
                    }
                }
                else if(!strcmp(requested_test, MDMVS_HAZARD_POTENTIAL))
                {
                    if( volt.tac > 10000 || volt.rac > 10000 ||
                        volt.tdc > 6000 || volt.rdc > 6000 )
                    {
                        result = FALSE;
                    }
                }
            }
            else if( data == VRG_LT_IMPEDANCE )
            {
                ENDPT_LT_IMP  imp = ((ENDPT_LT_RESULT *)pdata)->data.imp;
                if(!strcmp(requested_test, MDMVS_RESISTIVE_FAULTS))
                {
                    if( imp.tg < 150000 || imp.rg < 150000 )
                    {
                        result = FALSE;
                    }
                }
            }
            else if( data == VRG_LT_REN)
            {
                unsigned int ren = ((ENDPT_LT_RESULT *)pdata)->data.u32;
                if(!strcmp(requested_test, MDMVS_REN))
                {
                    if( ren < 175 || ren > 5000 )
                    {
                        result = FALSE;
                    }
                }
            }
            else if( data == VRG_LT_OFFHOOK )
            {
                unsigned int offhook = ((ENDPT_LT_RESULT *)pdata)->data.u32;
                CMINTFLOG_DEBUG(( "offhook (%u)", offhook ));
            }
            else
            {
               CMINTFLOG_ERROR(( "invalid EPEVT_LT_RESULT received on ept (%d), test_id (%d).",
                  endptState->lineId, data ));
            }

            CMINTFLOG_DEBUG(( "ept (%d), test_id (%d) result (%u).", endpt, data, result ));

            voiceCmsAcquireLock();
            dalVoice_SetFxsDiagTestResult( &parms, result?MDMVS_SUCCESS:MDMVS_FAILURE );
            dalVoice_SetFxsDiagTestState( &parms, MDMVS_COMPLETE );
            voiceCmsReleaseLock();
#ifdef BRCM_PKTCBL_SUPPORT
            char diagInfo[MAX_STR] = { 0 };
            snprintf(diagInfo, sizeof(diagInfo), "MAJOR: Voice Line Diagnostics Completed, test ID %d, result %s.", data, result ? MDMVS_SUCCESS:MDMVS_FAILURE);
            voiceEventLogAddInfo( VOICELOGEVENT_LINE_DIAG_RESULTS, 0, diagInfo, strlen(diagInfo)+1 );
#endif /* BRCM_PKTCBL_SUPPORT */

            return;
         }
         break;
         case EPEVT_HEC_GETSTATE:
         {
            DAL_VOICE_PARMS parms;
            memset(&parms, 0, sizeof(parms));

            voiceCmsAcquireLock();

            dalVoice_mapSpNumToVpInst( 0, &parms.op[0] );
            parms.op[1] = endpt;

            dalVoice_mapPotsFxsNumToInst( &parms, &parms.op[1]);
            if (data)
            {
               dalVoice_SetFxsEcanConvergeStatus( &parms, MDMVS_YES );
            }
            else
            {
               dalVoice_SetFxsEcanConvergeStatus( &parms, MDMVS_NO );
            }
            voiceCmsReleaseLock();

         }
         break;
         default:
         break;
     }
   }
   else
   {
      CMINTFLOG_ERROR(( "Unknown terminal type Line[%d]", endptState->lineId ));
   }

   char* tempEvtTxt = getStrFromId( cmEvt, cmEpEvtTextMap );

   CMINTFLOG_INFO(( "cmEvt [%s], endpt [%d], cmSes [%d], pEventData [0x%X]",
      (tempEvtTxt == NULL) ? "(null)" : tempEvtTxt ,
      uTerminal,
      cmSes,
      pEventData ));

   /* Report the event to Call Manager */
   vrgCmCtl( cmEvt, uTerminal, cmSes, pEventData );
}

/*****************************************************************************
* FUNCTION:   vrgEndptPacketCb
*
* PURPOSE:    Receive RTP packet from EPT and send to RTPT module.
*
* PARAMETERS:
*
* RETURNS:
*
* NOTE:       This callback is called from a thread within the EPT module.
*
******************************************************************************/
void vrgEndptPacketCb( ENDPT_STATE *endptState, int uHdl, EPPACKET *epPacketp, int length )
{
   int t38Handle = CMGR_INVALID_HANDLE;
   BOS_ASSERT( NULL != epPacketp );

   if ( uHdl == CMSTREAM_RTPHANDLE_UNASSIGNED )
   {
      return;
   }

#ifdef BRCM_VOICE_SRTP_SUPPORT
   char buf[SRTP_BUF_MAX_SIZE] = {0};

   /* the srtp performes in-place encryption, so the srtp working
    * buffer must bigger than payload length + MAX_SMAPI_AUTH_LEN
    */
   if( SRTP_BUF_MAX_SIZE < (length + MAX_SMAPI_AUTH_LEN) )
   {
      CMINTFLOG_ERROR(( "Session %d got packet size bigger than limit, drop the packet", uHdl ));
      return;
   }

   memcpy((void *)buf, (const void *)epPacketp->packetp, length);

   if ( cmSrtpProtect( uHdl, buf, &length, epPacketp->mediaType ) != BOS_STATUS_OK )
   {
      /* Don't send the packet if the encryption failed */
      //return;
   }
#else
   void *buf = epPacketp->packetp;
#endif /* BRCM_VOICE_SRTP_SUPPORT */

   /* Map the call manager session to our t38 session */
   mapCmToT38Session( uHdl, &t38Handle );
   switch( epPacketp->mediaType )
   {
      case EPMEDIATYPE_RTP:
      {
         rtpSend( uHdl, (RTPPACKET *)buf, length, IP_TOSBITS );
      }
      break;

      case EPMEDIATYPE_T38:
      {
         if( t38Handle != CMGR_INVALID_HANDLE )
         {
            rtpSend( t38Handle,
                     (RTPPACKET *)buf,
                     length,
                     IP_TOSBITS );
         }
         else
         {
            CMINTFLOG_INFO(( "Session %d got T38 Packet with no T38 session created.", t38Handle ));
         }
      }
      break;

      case EPMEDIATYPE_RTCP:
      {
         rtcpSend( uHdl, (RTPPACKET *)buf, length );
      }
      break;

      default:
      break;
   }
}

/*****************************************************************************
* FUNCTION:   getMediaType
*
* PURPOSE:    Determine the media type of the received packet
*
* PARAMETERS: pPacket     - pointer to the received packet
*             pktLength   - actual packet length
*
* RETURNS:    EPMEDIATYPE_RTP or EPMEDIATYPE_T38
*
* NOTE:
*****************************************************************************/
static EPMEDIATYPE getMediaType( void * pPacket, int pktLength, int uHdl )
{
   EPMEDIATYPE mediaType = EPMEDIATYPE_RTP;

   /* To distinguish between T.38 and RTP packets, 2 parameters are used:
    *    1. RTP version field
    *    2. T.38 length
    */

   /* First, check if the RTP version field is there.  If the first 2 bits
    * do not contain the RTP version, then this must be a T.38 packet
   */
   if ( RTPPACKET_IS_VALID_VERSION( (RTPPACKET *) pPacket ) )
   {
      /* The first 2 bits contains the RTP version.  We will assume
       * this is a RTP packet for now.  More error checking will be
       * done later
      */
      mediaType = EPMEDIATYPE_RTP;
   }
   else
   {
      mediaType = EPMEDIATYPE_T38;
   }

   /* Validate that we in fact received an RTP packet.  T.38 packets can be
    * mistakenly categorize as RTP packets if the fax duration was long enough
    * such that the most significant bit of the sequence number is used.  Thus,
    * to avoid potential mistmatch, we need to dig into the payload to verify
    * if a valid T.38 packet was received
   */
   if ( mediaType == EPMEDIATYPE_RTP )
   {
      /* To validate that we have a T.38 packet, we will dig into the payload
       * and check whether the accumulated T.38 lengths plus the header match
       * the actual packet size.  The T.38 packet structure is presented below:
       *
       *               |      IFP #1     |                         |     IFP #2      |
       *   ---------------------------------------------------------------------------------
       *   ||  seqnum  || length | data || # of secondary IFP pkts || length | data ||...
       *   ---------------------------------------------------------------------------------
       * (bytes)  2         1    var               2                  1      var
       */

      UINT8   *pByteData = (UINT8 *)pPacket;
      int      totalReadSize;
      UINT8    ifpPktLength;
      UINT16   numSecondary;
      int      i;

      BOS_ASSERT( pPacket != NULL );

      /* Extract sequence number */
      pByteData += 2;
      totalReadSize = 2;

      /* Extract IFP #1 - length field */
      ifpPktLength = *pByteData++;
      totalReadSize += 1;

      /* Extract IFP #1 - data field */
      if ( validatePktSubLength( totalReadSize, ifpPktLength, pktLength ) == TRUE )
      {
         /* update total read counter and pointer */
         pByteData += ifpPktLength;
         totalReadSize += ifpPktLength;
      }
      else
      {
         /* Not a valid T.38 packet */
         return ( EPMEDIATYPE_RTP );
      }

      /* Extract the 2-bytes field that identifies the number of secondary
       * IFP packets embedded in the T.38 packet
      */
      if ( validatePktSubLength( totalReadSize, 2, pktLength ) == TRUE )
      {
         /* Update total read counter and pointer */
         numSecondary = (UINT16)(*pByteData++ << 8);
         numSecondary = (UINT16)(*pByteData++);
         totalReadSize += 2;
      }
      else
      {
         /* Not a valid T.38 packet */
         return ( EPMEDIATYPE_RTP );
      }

      /* Quick sanity check: since an IFP packet must be at least one byte
       * long, if the number of secondary packets exceeds the maximum
       * remaining packet size, then we know this must not be a valid
       * T.38 packet
      */
      if ( numSecondary > ( pktLength - totalReadSize ) )
      {
         return ( EPMEDIATYPE_RTP );
      }

      /* Loop through all secondary IFP packets and extract the accumulated lengths */
      for ( i = 0; i < numSecondary; i++ )
      {
         /* Extract IFP #x - length field */
         if ( validatePktSubLength( totalReadSize, 1, pktLength ) == TRUE )
         {
            /* Update total read counter and pointer */
            ifpPktLength = *pByteData++;
            totalReadSize += 1;
         }
         else
         {
            /* Not a valid T.38 packet */
            return ( EPMEDIATYPE_RTP );
         }

         /* Extract IFP #x - data field */
         if ( validatePktSubLength( totalReadSize, ifpPktLength, pktLength ) == TRUE )
         {
            /* update total read counter and pointer */
            pByteData += ifpPktLength;
            totalReadSize += ifpPktLength;
         }
         else
         {
            /* Not a valid T.38 packet */
            return ( EPMEDIATYPE_RTP );
         }
      }

      /* Finished extracting all lengths field of the T.38 packet.  If the accumulated
       * length matches the actual packet length, then we know this is a T.38 packet
      */

      if ( totalReadSize == pktLength )
      {
         if ( pktLength >= (int) SIZEOF_B(RTPPACKET) )
         { 
            if ( rtpCompareSSRC( uHdl, (unsigned int)RTPPACKET_GET_SSRC((RTPPACKET*)pPacket) ))
            {
               /* SSRC match -- very probable that it is an RTP packet. */
               return ( EPMEDIATYPE_RTP );
            }
         }
         mediaType = EPMEDIATYPE_T38;
      }
   }

   return ( mediaType );
}

/*****************************************************************************
* FUNCTION:   validatePktSubLength
*
* PURPOSE:    validate if the added sub length is within the specified range
*
* PARAMETERS: currentLen - current length
*             newSubLen  - new sub length to append
*             maxLen     - maximum total length
*
* RETURNS:    NOTHING
*
* NOTE:
*****************************************************************************/
static BOOL validatePktSubLength( int currentLen, int newSubLen, int maxLen )
{
   /* Exceeded the max packet size */
   if ( (currentLen) + (newSubLen) > (maxLen) )
   {
      return ( FALSE );
   }

   /* wrap around condition - this is possible when currenLen or newSubLen
    * is very large
   */
   else if ( currentLen > INT_MAX - newSubLen )
   {
      return ( FALSE );
   }

   return ( TRUE );
}

/*****************************************************************************
* FUNCTION:   rtpCreateConnection
*
* PURPOSE:    Sets up an RTP session using media info passed from call manager
*
* PARAMETERS: pCmMediaInfo  - pointer to the call manager media info struct
*
* RETURNS:    rtphandle/cnxid/uHdl.
*
* NOTE:       None.
*
******************************************************************************/
static int rtpCreateConnection( CMGRMEDINFO* pCmMediaInfo )
{
   int uHdl;
   int rc = RTP_NORSC;

   BOS_ASSERT( pCmMediaInfo );

   if( pCmMediaInfo->media.egress.audio.codec[0].uRtpPort != pCmMediaInfo->media.egress.audio.codec[0].uRtcpPort )
   {
      rc = rtpOpen( pCmMediaInfo->media.egress.audio.codec[0].uRtpPort,  /* local RTP port */
                    pCmMediaInfo->media.egress.audio.codec[0].uRtcpPort, /* local RTCP port */
                    &pCmMediaInfo->media.egress.addr,                    /* local IP address */
                    (RTPRECVCB)cmEgressPktRecvCb,                        /* egressPktRecvCb */
                    (RTPRECVCB)cmEgressRtcpRecvCb,                       /* rtcpPktRecvCb */
                    (BOS_UINT8)pCmMediaInfo->uDscp,                      /* tos bits */
                    &uHdl );                                             /* RTP handle */
   }

   if ( rc != RTP_SUCCESS )
   {
      /* rtpOpen had a failure creating RTP / RTCP sockets.
       * RTP module has already handled the error internally. */
      CMINTFLOG_ERROR(( "Unable to open RTP session for RTP/RTCP ports %d/%d",
         pCmMediaInfo->media.egress.audio.codec[0].uRtpPort,
         pCmMediaInfo->media.egress.audio.codec[0].uRtcpPort  ));
      return CMGR_INVALID_HANDLE;
   }

   rtpSetRTPRemote( uHdl, &pCmMediaInfo->media.ingress.addr,
                    pCmMediaInfo->media.ingress.audio.codec[0].uRtpPort );
   rtpSetRTCPRemote( uHdl, &pCmMediaInfo->media.ingress.addr,
                     (UINT16)(pCmMediaInfo->media.ingress.audio.codec[0].uRtcpPort));

   return uHdl;
}

/*****************************************************************************
* FUNCTION:   rtpUpdateConnection
*
* PURPOSE:    Updates an RTP session using media info passed from call manager
*
* PARAMETERS: pCmMediaInfo  - pointer to the call manager media info struct
*
* RETURNS:    rtphandle/cnxid/uHdl.
*
* NOTE:       None.
*
******************************************************************************/
static int rtpUpdateConnection( BOS_UINT32 uHdl, CMGRMEDINFO* pCmMediaInfo )
{
   BOS_ASSERT( pCmMediaInfo );
   int rc;
   int t38SessionHdl = CMGR_INVALID_HANDLE;

   /* If the local t38 port is nonzero, assume we are in t38 mode */
   if( pCmMediaInfo->media.egress.t38.uPort != 0 )
   {
      mapCmToT38Session( uHdl, &t38SessionHdl );
      if( t38SessionHdl == CMGR_INVALID_HANDLE )
      {
         /* Reserve a slot in the t38 session list */
         if( reserveNewT38SessionEntry( uHdl ) == BOS_STATUS_ERR )
         {
            CMINTFLOG_ERROR(( "Unable to create T38 session!" ));
            return CMGR_INVALID_HANDLE;
         }

         /* Open rtp ports for T38 session */
         if(rtpOpen( pCmMediaInfo->media.egress.t38.uPort, /* T38 port */
                     -1,                                   /* RTCP port (unused) */
                     &pCmMediaInfo->media.egress.addr,     /* Local address */
                     (RTPRECVCB)cmEgressPktRecvCb,         /* Egress recv callback */
                     NULL,                                 /* RTCP recv callback (unused) */
                     pCmMediaInfo->uDscp,                  /* TOS bitfield */
                     &t38SessionHdl ) != RTP_SUCCESS)
         {
            CMINTFLOG_ERROR(( "Unable to allocate new T38 session!" ));
            freeT38Session( uHdl );
            return CMGR_INVALID_HANDLE;
         }

         /* Update T38 session list with new handle */
         assignT38Session( uHdl, t38SessionHdl );
      }

      /* Make sure to set any t38 remote port changes */
      if( pCmMediaInfo->media.ingress.t38.uPort != 0 )
      {
         rtpSetRTPRemote( t38SessionHdl,
                         &pCmMediaInfo->media.ingress.addr,
                          pCmMediaInfo->media.ingress.t38.uPort );
      }
   }
   else
   {
      mapCmToT38Session( uHdl, &t38SessionHdl );
      if( t38SessionHdl != CMGR_INVALID_HANDLE )
      {
         rtpClose( (int*)&t38SessionHdl );
         freeT38Session( uHdl );
         CMINTFLOG_DEBUG(( "close T38 handle!" ));
      }
   }

   /* Update audo rtp connection */
   rc = rtpUpdate( pCmMediaInfo->media.egress.audio.codec[0].uRtpPort,  /* local RTP port */
                   pCmMediaInfo->media.egress.audio.codec[0].uRtcpPort, /* local RTCP port */
                   &pCmMediaInfo->media.egress.addr,                    /* local IP address */
                   (RTPRECVCB)cmEgressPktRecvCb,                        /* egressPktRecvCb */
                   (RTPRECVCB)cmEgressRtcpRecvCb,                       /* rtcpPktRecvCb */
                   (BOS_UINT8)pCmMediaInfo->uDscp,                      /* tos bits */
                   uHdl );                                              /* RTP handle */

   if ( rc != RTP_SUCCESS )
   {
      CMINTFLOG_ERROR(( "Unable to update RTP session." ));
      return CMGR_INVALID_HANDLE;
   }
   /* Don't update the remote ports if they are set to 0 */
   if( pCmMediaInfo->media.ingress.audio.codec[0].uRtpPort && (UINT16)(pCmMediaInfo->media.ingress.audio.codec[0].uRtcpPort) )
   {
      rtpSetRTPRemote( uHdl, &pCmMediaInfo->media.ingress.addr,
                       pCmMediaInfo->media.ingress.audio.codec[0].uRtpPort );
      rtpSetRTCPRemote( uHdl, &pCmMediaInfo->media.ingress.addr,
                        (UINT16)(pCmMediaInfo->media.ingress.audio.codec[0].uRtcpPort));
   }
   return uHdl;
}

/*****************************************************************************
* FUNCTION:   cmEgressPktRecvCb
*
* PURPOSE:    Receive a packet from the RTP module and send it to EPT.
*
* PARAMETERS: rtpHandle  - RTP module connection index
*             packet     - pointer to the RTPPACKET* packet
*             length     - length of the RTP packet
*
* RETURNS:
*
* NOTE:       This callback is called from a thread within the RTP module.
*
******************************************************************************/
void cmEgressPktRecvCb( int rtpHandle, void *packet, int length )
{
   EPPACKET egressPacket;
   /* Set default to rtp stream and overwrite later if T.38. */
   int packetHandle = rtpHandle;

   egressPacket.packetp = packet;
   egressPacket.mediaType = getMediaType( egressPacket.packetp, length, rtpHandle );
   if ( egressPacket.mediaType == EPMEDIATYPE_T38 )
   {
      if ( mapT38ToCmSession( rtpHandle, &packetHandle ) == BOS_STATUS_ERR )
      {
         /* Don't play out the packet if handler is not valid */
         CMINTFLOG_ERROR(( "WARNING: This T.38 packet comes too early! Have to drop the early bird:( " ));
         return;
      }
   }

#ifdef BRCM_VOICE_SRTP_SUPPORT
   if ( cmSrtpUnprotect( packetHandle, packet, &length, egressPacket.mediaType ) != BOS_STATUS_OK )
   {
      /* Don't play out the packet if the decryption failed */
      return;
   }
#endif /* BRCM_VOICE_SRTP_SUPPORT */

   /* Pass the packet to the endpoint. We can pass the first endpoint archive state because
      the vrgEndptPacket doesn't care about the line id, but endpointdrv needs an ENDPT_STATE
      object with filled-out function pointers to call the right endpoint function. */
   vrgEndptPacket( (ENDPT_STATE*)&vrgEndptArchive[ 0 ], packetHandle, &egressPacket, length, 0 );
}


/*****************************************************************************
* FUNCTION:   cmEgressRtcpRecvCb
*
* PURPOSE:    Receive a packet from the RTCP module and send it to EPT.
*
* PARAMETERS: rtpHandle  - RTP module connection index
*             packet     - pointer to the RTPPACKET* packet
*             length     - length of the RTP packet
*
* RETURNS:
*
* NOTE:       This callback is called from a thread within the RTP module.
*
******************************************************************************/
void cmEgressRtcpRecvCb( int rtpHandle, void *packet, int length )
{
   EPPACKET egressPacket;

   egressPacket.mediaType = EPMEDIATYPE_RTCP;

   egressPacket.packetp = packet;

#ifdef BRCM_VOICE_SRTP_SUPPORT
   if ( cmSrtpUnprotect( rtpHandle, packet, &length, egressPacket.mediaType) != BOS_STATUS_OK )
   {
      /* Don't play out the packet if the decryption failed */
      return;
   }
#endif /* BRCM_VOICE_SRTP_SUPPORT */

   /* Transmit an endpt packet to the endpt */
   vrgEndptPacket( (ENDPT_STATE*)&vrgEndptArchive[0], rtpHandle, &egressPacket, length, 0 );
}


#ifdef BRCM_VOICE_SRTP_SUPPORT
/*****************************************************************************
* FUNCTION:    cmSrtpInit
*
* PURPOSE:     Initialize SRTP
*
* PARAMETERS:
*
* RETURNS:     BOS_STATUS
*
* NOTE:
*
******************************************************************************/
static BOS_STATUS cmSrtpInit( void )
{
   int               i;
   SMAPI_ERRORCODE   smapiRetCode;
   BOS_STATUS        bosStatus;
   char              MutexName[16];

   snprintf( MutexName, sizeof( MutexName ), "%s", SRTP_MUTEX_NAME );

   for ( i = 0; i < sizeof(secureCnxidCtxMapper)/sizeof(secureCnxidCtxMapper[0]); i++ )
   {
      secureCnxidCtxMapper[i] = NULL;
      bosStatus = bosMutexCreate( MutexName, &mapperMutex[i] );
      if ( bosStatus != BOS_STATUS_OK )
      {
         CMINTFLOG_ERROR(( "SRTP mutex failed with error code (%d)", bosStatus ));
         return( BOS_STATUS_ERR );
      }
   }

   smapiRetCode = SMAPI_LibraryInit();
   if ( smapiRetCode != SMAPI_NO_ERROR )
   {
      CMINTFLOG_ERROR(( "Secure Protocol SMAPI_RTP library init failed with error code (%d)", smapiRetCode ));
      return( BOS_STATUS_ERR );
   }
   else
   {
      CMINTFLOG_INFO(( "Secure Protocol SMAPI_RTP library initialized OK: (%d)", smapiRetCode ));
   }
   return( BOS_STATUS_OK );
}


/*****************************************************************************
* FUNCTION:    cmSrtpDeinit
*
* PURPOSE:     Deinitialize SRTP
*
* PARAMETERS:
*
* RETURNS:     BOS_STATUS
*
* NOTE:
*
******************************************************************************/
static BOS_STATUS cmSrtpDeinit( void )
{
   SMAPI_ERRORCODE   smapiRetCode;
   BOS_STATUS        bosStatus;
   BOS_STATUS        retCode = BOS_STATUS_OK;
   int               i;

   smapiRetCode = SMAPI_LibraryDeinit();
   if (smapiRetCode != SMAPI_NO_ERROR)
   {
      CMINTFLOG_ERROR(( "Secure Protocol SMAPI_RTP library deinit failed with error code (%d)", smapiRetCode));
      retCode = BOS_STATUS_ERR;
   }

   for ( i = 0; i < sizeof(mapperMutex)/sizeof(mapperMutex[0]); i++ )
   {
      bosStatus = bosMutexDestroy( &mapperMutex[i] );
      if (bosStatus != BOS_STATUS_OK)
      {
         CMINTFLOG_ERROR(( "SRTP mutex failed with error code  (%d)", bosStatus));
      }
   }

   return( retCode );
}


/*****************************************************************************
* FUNCTION:    cmSrtpCreateStream
*
* PURPOSE:     Prepare SRTP for outgoing/incoming communication
*              (creates SRTP context and inbound/outbound policy)
*
* PARAMETERS:  cnxid       -  connection id
*              cnxparam    -  endpoint connection parameters structure
*
* RETURNS:     BOS_STATUS
*
* NOTE:
*
******************************************************************************/
static BOS_STATUS cmSrtpCreateStream( int cnxid, BOS_UINT16* headerSize, CCTKCRYPTOINFO* localCrypto, CCTKCRYPTOINFO* remoteCrypto )
{
   SMAPI_ERRORCODE         retCode;
   int                     secHdrSize;
   PSMAPI_RTP_DESCRIPTOR_t pDescriptor;
   int                     layout[2];  // for SMAPI-SRTP, Key Material are just key + salt
   int                     layoutsize;
   unsigned char*          key;

   /* Get the signature size */
   SMAPI_AllocRTPDescriptor( &pDescriptor );
   SMAPI_InitializeDescriptor( pDescriptor );
   SMAPI_getAuthTagLen( pDescriptor, SMAPI_RTP, &secHdrSize );
   SMAPI_FreeRTPDescriptor( pDescriptor );

   CMINTFLOG_DEBUG(( "Signature size: (%d)", secHdrSize ));

   /* Set secHdrSize for current connection */
   *headerSize = (BOS_UINT16)secHdrSize;

   MUTEX_ACQUIRE( mapperMutex[cnxid], SRTP_MUTEX_NAME );

   /* Create a SMAPI_RTP secure protection context */
   retCode = SMAPI_CreateContext( &(secureCnxidCtxMapper[cnxid]) );
   if ( retCode != SMAPI_NO_ERROR )
   {
      MUTEX_RELEASE( mapperMutex[cnxid], SRTP_MUTEX_NAME );
      CMINTFLOG_ERROR(( "Create Context Failed: (%d)", retCode ));
      return BOS_STATUS_ERR;
   }

   /*
   ** Recv Stream Policy is avaliable.
   ** Add the recv stream policy as a template (as we don't have an SMAPI_SSRC)
   */
   SMAPI_AllocRTPDescriptor( &pDescriptor );
   SMAPI_InitializeDescriptor( pDescriptor );

   layoutsize = 2;

   /* Local master key. */
   key = remoteCrypto->cKeySalt;

   SMAPI_getMasterKeyLayout( pDescriptor, layout, &layoutsize );

   retCode = SMAPI_setMasterKey( pDescriptor, key, layout[0]+layout[1] );
   if ( retCode != SMAPI_NO_ERROR )
   {
      CMINTFLOG_ERROR(( "Setting master key failed: (%d)", retCode ));
   }

   if ( secureCnxidCtxMapper[cnxid] == NULL )
   {
      SMAPI_FreeRTPDescriptor( pDescriptor );
      MUTEX_RELEASE( mapperMutex[cnxid], SRTP_MUTEX_NAME  );
      return ( BOS_STATUS_ERR );
   }

   /* Create inbound policy */
   retCode = SMAPI_CreatePolicy( secureCnxidCtxMapper[cnxid], SMAPI_ANY_INBOUND, 0, pDescriptor );

   SMAPI_FreeRTPDescriptor( pDescriptor );
   if ( retCode && retCode != SMAPI_ERROR_DESCRIPTOR_NOT_COMPLETED )
   {
      CMINTFLOG_ERROR(( "Create Recv Stream Policy Failed: (%d)", retCode ));
      MUTEX_RELEASE( mapperMutex[cnxid], SRTP_MUTEX_NAME  );
      return ( BOS_STATUS_ERR );
   }

   /* Add the send stream policy as a template (as we don't have an SMAPI_SSRC) */
   SMAPI_AllocRTPDescriptor( &pDescriptor );
   SMAPI_InitializeDescriptor( pDescriptor );

   key = localCrypto->cKeySalt;

   SMAPI_getMasterKeyLayout( pDescriptor, layout, &layoutsize );
   SMAPI_setMasterKey( pDescriptor, key, layout[0]+layout[1] );

   /* This is a template */

   if ( secureCnxidCtxMapper[cnxid] == NULL )
   {
      MUTEX_RELEASE( mapperMutex[cnxid], SRTP_MUTEX_NAME );
      return ( BOS_STATUS_ERR );
   }

   /* Create outbound policy */
   retCode = SMAPI_CreatePolicy( secureCnxidCtxMapper[cnxid], SMAPI_ANY_OUTBOUND, 0, pDescriptor );

   SMAPI_FreeRTPDescriptor( pDescriptor );

   MUTEX_RELEASE( mapperMutex[cnxid], SRTP_MUTEX_NAME );

   if ( retCode && retCode != SMAPI_ERROR_DESCRIPTOR_NOT_COMPLETED )
   {
      CMINTFLOG_ERROR(( "Create Send Stream Policy Failed: (%d)", retCode ));
      return ( BOS_STATUS_ERR );
   }

   return( BOS_STATUS_OK );
}


/*****************************************************************************
* FUNCTION:    cmSrtpModifyStream
*
* PURPOSE:     Modify SRTP communication
*              (sets up authentication and cipher)
*
* PARAMETERS:  cnxid       -  connection id
*              cnxparam    -  endpoint connection parameters structure
*
* RETURNS:     BOS_STATUS
*
* NOTE:
*
******************************************************************************/
static BOS_STATUS cmSrtpModifyStream( int cnxid, BOS_UINT16* headerSize, CCTKCRYPTOINFO* localCrypto, CCTKCRYPTOINFO* remoteCrypto )
{
   BOS_STATUS retCode = BOS_STATUS_OK;

   retCode = cmSrtpDeleteStream( cnxid );
   if (retCode != BOS_STATUS_OK)
   {
      CMINTFLOG_ERROR(( "failed to delete stream %d", cnxid ));
      return retCode;
   }

   retCode = cmSrtpCreateStream(cnxid, headerSize, localCrypto, remoteCrypto);
   if (retCode != BOS_STATUS_OK)
   {
      CMINTFLOG_ERROR(( "failed to create stream %d", cnxid ));
   }

   return retCode;
}


/*****************************************************************************
* FUNCTION:    cmSrtpDeleteStream
*
* PURPOSE:     Delete SRTP communication
*              (deletes SRTP context)
*
* PARAMETERS:  cnxid       -  connection id
*
* RETURNS:     BOS_STATUS
*
* NOTE:
*
******************************************************************************/
static BOS_STATUS cmSrtpDeleteStream( int cnxid )
{
   SMAPI_ERRORCODE   smapiRetCode;
   BOS_STATUS        retCode = BOS_STATUS_OK;

   MUTEX_ACQUIRE( mapperMutex[cnxid], SRTP_MUTEX_NAME );

   if ( secureCnxidCtxMapper[cnxid] == NULL )
   {
      MUTEX_RELEASE( mapperMutex[cnxid], SRTP_MUTEX_NAME );
      return BOS_STATUS_ERR;
   }

   smapiRetCode = SMAPI_DeleteContext( secureCnxidCtxMapper[cnxid] );
   secureCnxidCtxMapper[cnxid] = NULL;
   if ( smapiRetCode != SMAPI_NO_ERROR )
   {
      CMINTFLOG_ERROR(( "SMAPI_RTP context deletion failed with error code: (%d)", smapiRetCode ));
      retCode = BOS_STATUS_ERR;
   }

   MUTEX_RELEASE( mapperMutex[cnxid], SRTP_MUTEX_NAME );

   return( retCode );
}


/*****************************************************************************
* FUNCTION:    cmSrtpProtect
*
* PURPOSE:     Protect RTP packet before sending to the network
*
* PARAMETERS:  cnxid       -  connection id
*              packet      -  pointer to packet payload
*              length      -  length of packet payload
*              type        -  type of packet (RTP, RTCP)
*
* RETURNS:     BOS_STATUS
*
* NOTE:
*
******************************************************************************/
static BOS_STATUS cmSrtpProtect( int cnxid, void* packet, int* length, int type )
{
   SMAPI_ERRORCODE   smapiRetCode;
   int               srclen;

   MUTEX_ACQUIRE( mapperMutex[cnxid], SRTP_MUTEX_NAME );

   if ( secureCnxidCtxMapper[cnxid] == NULL )
   {
      MUTEX_RELEASE( mapperMutex[cnxid], SRTP_MUTEX_NAME );
      return BOS_STATUS_OK; /* No SRTP stream created for this handle */
   }

   /* encrypt and sign */
   /* we don't know the size of outbuffer */
   srclen = *length;
   /* Outbuffer length passed to SMAPI needs to be large enough to accomodate for data + authorization header length */
   *length += MAX_SMAPI_AUTH_LEN;

   if(type == EPMEDIATYPE_RTP)
      smapiRetCode = SMAPI_ProtectRTP( secureCnxidCtxMapper[cnxid], (unsigned char *)packet, srclen, (unsigned char*)packet, length );
   else if(type == EPMEDIATYPE_RTCP)
      smapiRetCode = SMAPI_ProtectRTCP( secureCnxidCtxMapper[cnxid], (unsigned char *)packet, srclen, (unsigned char*)packet, length );
   else
   {
      CMINTFLOG_ERROR(( "Invalid packet type %d", type ));
      MUTEX_RELEASE( mapperMutex[cnxid], SRTP_MUTEX_NAME );
      return BOS_STATUS_ERR;
   }

   MUTEX_RELEASE( mapperMutex[cnxid], SRTP_MUTEX_NAME );
   if ( smapiRetCode < SMAPI_NO_ERROR )
   {
      CMINTFLOG_ERROR(( "PACKETSEND: Fails : (%d)", smapiRetCode ));
      return BOS_STATUS_ERR;
   }

   return BOS_STATUS_OK;
}


/*****************************************************************************
* FUNCTION:    cmSrtpUnprotect
*
* PURPOSE:     Unprotect RTP packet before sending to the network
*
* PARAMETERS:  cnxid       -  connection id
*              packet      -  pointer to packet payload
*              length      -  length of packet payload
*              type        -  type of packet (RTP, RTCP)
*
* RETURNS:     BOS_STATUS
*
* NOTE:
*
******************************************************************************/
static BOS_STATUS cmSrtpUnprotect( int cnxid, void* packet, int* length, int type )
{
   SMAPI_ERRORCODE   smapiRetCode;

   MUTEX_ACQUIRE( mapperMutex[cnxid], SRTP_MUTEX_NAME );

   if ( secureCnxidCtxMapper[cnxid] == NULL )
   {
      MUTEX_RELEASE( mapperMutex[cnxid], SRTP_MUTEX_NAME );
      return BOS_STATUS_OK; /* No SRTP stream created for this handle */
   }

   if(type == EPMEDIATYPE_RTP)
      smapiRetCode = SMAPI_UnprotectRTP( secureCnxidCtxMapper[cnxid], (unsigned char*)packet, *length, (unsigned char*)packet, length );
   else if(type == EPMEDIATYPE_RTCP)
      smapiRetCode = SMAPI_UnprotectRTCP( secureCnxidCtxMapper[cnxid], (unsigned char*)packet, *length, (unsigned char*)packet, length );
   else
   {
      CMINTFLOG_ERROR(( "Invalid packet type %d", type ));
      MUTEX_RELEASE( mapperMutex[cnxid], SRTP_MUTEX_NAME );
      return BOS_STATUS_ERR;
   }

   MUTEX_RELEASE( mapperMutex[cnxid], SRTP_MUTEX_NAME );
   if ( smapiRetCode < SMAPI_NO_ERROR )
   {
      CMINTFLOG_ERROR(( "PACKETRECEIVE: Fails : (%d)", smapiRetCode ));
      return BOS_STATUS_ERR;
   }

   return BOS_STATUS_OK;
}
#endif /* BRCM_VOICE_SRTP_SUPPORT */

/*****************************************************************************
** FUNCTION:   cmPostCbCmdQ
**
** PURPOSE:    Queue a command for a given event returned from CM. This allows
**             asynchronous processing of events without requiring state saving
**             in dispatch or call manager.
**
** PARAMETERS: uCmd      - The command to run in CM
**             pDat      - The extra data associated with the command
**             uEvt      - The callback event to wait for from CM
**             uTerminal - The terminal on which the callback should occur
**
** RETURNS:    Nothing
******************************************************************************/
void cmPostCbCmdQ( BOS_UINT32 uCmd, void* pDat, BOS_UINT32 uEvt, BOS_UINT32 uTerminal )
{
   int i;

   MUTEX_ACQUIRE_NORET( cmCbMsgQMutex, CM_MSGQ_MUTEX_NAME );

   /* Post the event to the queue */
   for( i = 0; i < CM_MSGQ_THREADDEPTH; i++ )
   {
      if( cmCbMsgQ[i].uCmd == CMGR_INVALID_HANDLE )
      {
         cmCbMsgQ[i].uCmd      = uCmd;
         cmCbMsgQ[i].pDat      = pDat;
         cmCbMsgQ[i].uEvt      = uEvt;
         cmCbMsgQ[i].uTerminal = uTerminal;
         break;
      }
   }

   MUTEX_RELEASE_NORET( cmCbMsgQMutex, CM_MSGQ_MUTEX_NAME );

   if( i >= CM_MSGQ_THREADDEPTH )
   {
      CMINTFLOG_ERROR(( "No space left in queue" ));
      if( pDat )
      {
         free( pDat );
      }
   }
}


/*****************************************************************************
** FUNCTION:   cmCbMsgQInit
**
** PURPOSE:    Initializes the callback message queue
**
** PARAMETERS: none
**
** RETURNS:    BOS_STATUS_ERR if not successfull
**
** NOTE:
**
******************************************************************************/
static BOS_STATUS cmCbMsgQInit( void )
{
   int i;
   char MutexName[16];
   BOS_STATUS bosStatus;

   snprintf( MutexName, sizeof( MutexName ), "%s", CM_MSGQ_MUTEX_NAME );
   bosStatus = bosMutexCreate( MutexName, &cmCbMsgQMutex );

   if ( bosStatus != BOS_STATUS_OK )
   {
      CMINTFLOG_ERROR(( "Callback Message Queue mutex creation failed with error code (%d)", bosStatus ));
      return( BOS_STATUS_ERR );
   }

   MUTEX_ACQUIRE( cmCbMsgQMutex, CM_MSGQ_MUTEX_NAME );

   /* Initialize the callback message queue */
   for( i = 0; i < CM_MSGQ_THREADDEPTH; i++ )
   {
      cmCbMsgQ[i].uCmd      = CMGR_INVALID_HANDLE;
      cmCbMsgQ[i].pDat      = NULL;
      cmCbMsgQ[i].uEvt      = CMGR_INVALID_HANDLE;
      cmCbMsgQ[i].uTerminal = CMGR_INVALID_HANDLE;
   }

   MUTEX_RELEASE( cmCbMsgQMutex, CM_MSGQ_MUTEX_NAME );

   return( BOS_STATUS_OK );
}

/*****************************************************************************
** FUNCTION:   cmCbMsgQDeInit
**
** PURPOSE:    DeInitializes the callback message queue
**
** PARAMETERS: none
**
** RETURNS:    BOS_STATUS_ERR if not successfull
**
** NOTE:
**
******************************************************************************/
static BOS_STATUS cmCbMsgQDeInit( void )
{
   int i;
   BOS_STATUS bosStatus;

   CMINTFLOG_DEBUG(( "enter" ));
   MUTEX_ACQUIRE( cmCbMsgQMutex, CM_MSGQ_MUTEX_NAME );

   /* Initialize the callback message queue */
   for( i = 0; i < CM_MSGQ_THREADDEPTH; i++ )
   {
      cmCbMsgQ[i].uCmd      = CMGR_INVALID_HANDLE;
      cmCbMsgQ[i].pDat      = NULL;
      cmCbMsgQ[i].uEvt      = CMGR_INVALID_HANDLE;
      cmCbMsgQ[i].uTerminal = CMGR_INVALID_HANDLE;
   }

   MUTEX_RELEASE( cmCbMsgQMutex, CM_MSGQ_MUTEX_NAME );

   /* Destroy the message queue access mutex */
   bosStatus = bosMutexDestroy( &cmCbMsgQMutex );
   if ( bosStatus != BOS_STATUS_OK )
   {
      CMINTFLOG_ERROR(( "Callback Message Queue mutex destroy failed with error code (%d)", bosStatus ));
      return( BOS_STATUS_ERR );
   }
   return( BOS_STATUS_OK );
}

static BOOL   isWidebandCodec( CODEC_TYPE  type )
{
   switch( type )
   {
       case CODEC_G722_MODE_1:
       case CODEC_LINPCM256:
       case CODEC_AMRWB_66:    /* AMR WB codec @ 6.6 kbps */
       case CODEC_AMRWB_885:   /* AMR WB codec @ 8.85 kbps */
       case CODEC_AMRWB_1265:  /* AMR WB codec @ 12.65 kbps */
       case CODEC_AMRWB_1425:  /* AMR WB codec @ 14.25 kbps */
       case CODEC_AMRWB_1585:  /* AMR WB codec @ 15.85 kbps */
       case CODEC_AMRWB_1825:  /* AMR WB codec @ 18.25 kbps */
       case CODEC_AMRWB_1985:  /* AMR WB codec @ 19.85 kbps */
       case CODEC_AMRWB_2305:  /* AMR WB codec @ 23.05 kbps */
       case CODEC_AMRWB_2385:  /* AMR WB codec @ 23.85 kbps */
       case CODEC_AMRWB_OA_66:    /* AMR WB octet-aligned codec @ 6.6 kbps */
       case CODEC_AMRWB_OA_885:   /* AMR WB octet-aligned codec @ 8.85 kbps */
       case CODEC_AMRWB_OA_1265:  /* AMR WB octet-aligned codec @ 12.65 kbps */
       case CODEC_AMRWB_OA_1425:  /* AMR WB octet-aligned codec @ 14.25 kbps */
       case CODEC_AMRWB_OA_1585:  /* AMR WB octet-aligned codec @ 15.85 kbps */
       case CODEC_AMRWB_OA_1825:  /* AMR WB octet-aligned codec @ 18.25 kbps */
       case CODEC_AMRWB_OA_1985:  /* AMR WB octet-aligned codec @ 19.85 kbps */
       case CODEC_AMRWB_OA_2305:  /* AMR WB octet-aligned codec @ 23.05 kbps */
       case CODEC_AMRWB_OA_2385:  /* AMR WB octet-aligned codec @ 23.85 kbps */
       {
          return TRUE;
       }
       break;
       default:
       break;
   }
   return FALSE;
}

/*****************************************************************************
** FUNCTION:   addVoiceCallLog
**
** PURPOSE:    Creates a CallLog instance, and adds a Session instance.
**
** PARAMETERS: cmLine     -  line id of the call manager line on which this call ended
**             pCdr       -  pointer to the cdr info for this call
**             pCallTrace -  buffer containing the call trace
**
** RETURNS:    BOS_STATUS_ERR if not successfull
**
** NOTE:       This function will acquire and release its own cms lock.
**             There is no need to acquire cms lock before calling this function.
**
******************************************************************************/
static void addVoiceCallLog( BOS_UINT32 cmLine, CCTKCDRINFO* pCdr, char *pCallTrace )
{
   char *pCaller = NULL, *pCallee = NULL;
   char *pDirection = NULL, *pCallReason = NULL;
   char szCallerNum[MAX_STR] = {0};
   char szCalleeNum[MAX_STR] = {0};
   int   vpInst = -1, logInst = -1;
   unsigned int  duration = 0;
   struct tm *timeInfo = NULL;
   char szStartTime[MAX_STR] = {0};
   char szStopTime[MAX_STR] = {0};
   unsigned int count = 0;
   DAL_VOICE_PARMS parms = {0};
   CmsRet ret = CMSRET_SUCCESS;

   /* Acquire Lock */
   voiceCmsAcquireLock();

   dalVoice_mapSpNumToVpInst( 0, &vpInst );
   parms.op[0] = vpInst;

   /* First, make room in the call log list if needed, i.e. trim the oldest call log(s) */
   dalVoice_TrimCallLogInstance( &parms, &count );

   /* Add CallLog instance, and populate it. */
   ret = dalVoice_AddCallLogInstance( &parms, &logInst );
   if( ret == CMSRET_SUCCESS && logInst > 0 )
   {
      CmsRet setRetVal;

      /* op[1] = Voice call list instance id */
      parms.op[1] = logInst;

      /* Set call direction, duration, calling party, and called party
       * based on whether the call was incoming, outgoing, or missed.
       */
      if( pCdr->bIncoming )
      {
         /* Incoming direction */
         pDirection = MDMVS_INCOMING;
         duration = pCdr->cctkStats.incomingCallDuration;
         pCaller = (char*)pCdr->remoteSip;
         pCallee = (char*)pCdr->localSip;
      }
      else
      {
         /* Outgoing direction */
         pDirection = MDMVS_OUTGOING;
         duration = pCdr->cctkStats.outgoingCallDuration;
         pCaller = (char*)pCdr->localSip;
         pCallee = (char*)pCdr->remoteSip;
      }
      /* Extract the "user" portion of the SIP-URI. */
      getUserFromSipUriHelper( pCaller, szCallerNum, sizeof(szCallerNum) );
      getUserFromSipUriHelper( pCallee, szCalleeNum, sizeof(szCalleeNum) );

      setRetVal = dalVoice_SetCallLogDirection( &parms, pDirection );
      if( setRetVal != CMSRET_SUCCESS )
      {
         CMINTFLOG_ERROR(( "Can't add direction, setRetVal = %d", setRetVal ));
      }
      setRetVal = dalVoice_SetCallLogDuration( &parms, duration );
      if( setRetVal != CMSRET_SUCCESS )
      {
         CMINTFLOG_ERROR(( "Can't add duration, setRetVal = %d", setRetVal ));
      }
      setRetVal = dalVoice_SetCallLogCallingParty( &parms, szCallerNum );
      if( setRetVal != CMSRET_SUCCESS )
      {
         CMINTFLOG_ERROR(( "Can't add calling number, setRetVal = %d", setRetVal ));
      }
      setRetVal = dalVoice_SetCallLogCalledParty( &parms, szCalleeNum );
      if( setRetVal != CMSRET_SUCCESS )
      {
         CMINTFLOG_ERROR(( "Can't add called number, setRetVal = %d", setRetVal ));
      }

      /* Set call reason */
      if( !pCdr->cdr.bAccepted )
      {
         if( pCdr->bIncoming )
         {
            if( pCdr->cdr.bLocalDisconnect )
            {
               /* Local reject */
               pCallReason = MDMVS_LOCALREJECT;
            }
            else
            {
               /* Remote cancel */
               pCallReason = MDMVS_REMOTEDISCONNECT;
            }
         }
         else
         {
            if( pCdr->cdr.bLocalDisconnect )
            {
               /* Local cancel */
               pCallReason = MDMVS_LOCALDISCONNECT;
            }
            else
            {
               /* Remote reject */
               pCallReason = MDMVS_REMOTEREJECT;
            }
         }
      }
      else if( pCdr->cdr.bLocalDisconnect )
      {
         /* Local disconnect */
         pCallReason = MDMVS_LOCALDISCONNECT;
      }
      else 
      {
         /* Remote disconnect */
         pCallReason = MDMVS_REMOTEDISCONNECT;
      }

      setRetVal = dalVoice_SetCallLogReason( &parms, pCallReason );
      if( setRetVal != CMSRET_SUCCESS )
      {
         CMINTFLOG_ERROR(( "Can't add call reason, setRetVal = %d", setRetVal ));
      }

      /* Get date-time of call start. This follows ISO 8601 time format.
      ** The "call" starts when the call is answered (2xx response to INVITE).
      */
      timeInfo = localtime(&pCdr->cdr.timeAnswer);
      strftime(szStartTime, MAX_STR, "%Y-%m-%dT%H:%M:%S%z", timeInfo);
      setRetVal = dalVoice_SetCallLogStartDateTime( &parms, szStartTime );
      if( setRetVal != CMSRET_SUCCESS )
      {
         CMINTFLOG_ERROR(( "Can't add start date-time, setRetVal = %d", setRetVal ));
      }

      /* Get date-time of call stop. This follows ISO 8601 time format.
      ** The "call" ends when the BYE is sent to received.
      */
      timeInfo = localtime(&pCdr->cdr.timeStop);
      strftime(szStopTime, MAX_STR, "%Y-%m-%dT%H:%M:%S%z", timeInfo);
      setRetVal = dalVoice_SetCallLogStopDateTime( &parms, szStopTime );
      if( setRetVal != CMSRET_SUCCESS )
      {
         CMINTFLOG_ERROR(( "Can't add stop date-time, setRetVal = %d", setRetVal ));
      }

      setRetVal = dalVoice_SetCallLogUsedLineAssoc( &parms, cmLine );
      if( setRetVal != CMSRET_SUCCESS )
      {
         CMINTFLOG_ERROR(( "Can't add UsedLine association, setRetVal = %d", setRetVal ));
      }

      /* Now add call log session (and subtrees), and populate it. */
      addVoiceCallLogSession( cmLine, logInst, pCdr, pCallTrace );

   }
   else
   {
      CMINTFLOG_ERROR(( "Can't add new calllog instance ret = %d", ret ));
   }

   /* Release Lock */
   voiceCmsReleaseLock();

   CMINTFLOG_DEBUG(( "trimed %u old log entries", count ));

   if ( pDirection )
   {
      CMINTFLOG_INFO(( "call on line [%d] %s: caller=%s,callee=%s (%s)",
         cmLine,
         (strncmp(pDirection, MDMVS_OUTGOING, MAX_STR) == 0 ? "To" : "From"),
         szCallerNum,
         szCalleeNum,
         szStartTime ));
   }
}

/*****************************************************************************
** FUNCTION:   addVoiceCallLogSession
**
** PURPOSE:    Creates a CallLog Session instance, and populates it.
**
** PARAMETERS: cmLine -  line id of the call manager line on which this call ended
**             callLogInst - calllog instance ID to add session instance
**             pCdr        -  pointer to the cdr info for this call
**             pCallTrace -  buffer containing the call trace
**
** RETURNS:    BOS_STATUS_ERR if not successfull
**
** NOTE:       Caller is responsible for acquiring the cms lock before calling
**             this function.
**
******************************************************************************/
static void addVoiceCallLogSession( BOS_UINT32 cmLine, int callLogInst, CCTKCDRINFO* pCdr, char *pCallTrace )
{
   CmsRet setRetVal = CMSRET_SUCCESS;
   int vpInst = -1, sessionInst = -1;
   DAL_VOICE_PARMS parms = {0};
   unsigned int duration = 0;
   struct tm *timeInfo = NULL;
   char szStartTime[MAX_STR] = {0};
   char szStopTime[MAX_STR] = {0};
   char szIp[BOS_IP_ADDRESS_MAX_STR_LEN] = {0};
   BOS_UINT32 lossRate = 0;
   BOS_UINT32 packetsLost = 0;
   BOS_UINT32 totalExpected = 0;

   /* Find vpInst of the cmLine */
   dalVoice_mapSpNumToVpInst( 0, &vpInst );
   parms.op[0] = vpInst;
   parms.op[1] = callLogInst;

   /* Create session instance */
   setRetVal = dalVoice_AddCallLogSessionInstance( &parms, &sessionInst );
   if(setRetVal == CMSRET_SUCCESS && sessionInst > 0)
   {
      CmsRet sessionRetVal;

      parms.op[2] = sessionInst;

      /* Set start */
      /* Get date-time of call start. This follows ISO 8601 time format.
      ** The "call" starts when the call is answered (2xx response to INVITE).
      */
      timeInfo = localtime(&pCdr->cdr.timeAnswer);
      strftime(szStartTime, MAX_STR, "%Y-%m-%dT%H:%M:%S%z", timeInfo);
      sessionRetVal = dalVoice_SetCallLogSessionStartDateTime( &parms, szStartTime );
      if( sessionRetVal != CMSRET_SUCCESS )
      {
         CMINTFLOG_ERROR(( "Can't add session start date-time, sessionRetVal = %d", sessionRetVal ));
      }

      /* Set end */
      /* Get date-time of call end. This follows ISO 8601 time format.
      ** The "call" ends when BYE is sent or received.
      */
      timeInfo = localtime(&pCdr->cdr.timeStop);
      strftime(szStopTime, MAX_STR, "%Y-%m-%dT%H:%M:%S%z", timeInfo);
      sessionRetVal = dalVoice_SetCallLogSessionStopDateTime( &parms, szStopTime );
      if( sessionRetVal != CMSRET_SUCCESS )
      {
         CMINTFLOG_ERROR(( "Can't add session stop date-time, sessionRetVal = %d", sessionRetVal ));
      }
      
      /* Set duration */
      if( pCdr->bIncoming )
      {
         /* Incoming direction */
         duration = pCdr->cctkStats.incomingCallDuration;
      }
      else
      {
         /* Outgoing direction */
         duration = pCdr->cctkStats.outgoingCallDuration;
      }
      sessionRetVal = dalVoice_SetCallLogSessionDuration( &parms, duration );
      if ( sessionRetVal != CMSRET_SUCCESS )
      {
         CMINTFLOG_ERROR(( "Can't add session duration, sessionRetVal = %d", sessionRetVal ));
      }

      /* Write RTCP-XR stats */
      sessionRetVal = dalVoice_SetCallLogSessionStatsLocalValid( &parms, ( pCdr->cctkMetrics.bExtCallStatsLoc ? TRUE : FALSE ) );
      if ( sessionRetVal != CMSRET_SUCCESS )
      {
         CMINTFLOG_ERROR(( "Can't add session LocalValid flag, sessionRetVal = %d", sessionRetVal ));
      }
      else
      {
         if ( pCdr->cctkMetrics.bExtCallStatsLoc )
         {
            CCTKEXTCALLSTATS *pLocStats = &pCdr->cctkMetrics.extCallStatsLoc;
            dalVoice_SetCallLogSessionStatsSsrcOfSource( &parms, pLocStats->uSSRCOfSource );
            dalVoice_SetCallLogSessionStatsLossRate( &parms, pLocStats->uNetPktLossRate );
            dalVoice_SetCallLogSessionStatsDiscardRate( &parms, pLocStats->uJbDiscardRate );
            dalVoice_SetCallLogSessionStatsBurstDensity( &parms, pLocStats->uBurstLossDensity );
            dalVoice_SetCallLogSessionStatsGapDensity( &parms, pLocStats->uGapLossDensity );
            dalVoice_SetCallLogSessionStatsBurstDuration( &parms, pLocStats->uBurstDuration );
            dalVoice_SetCallLogSessionStatsGapDuration( &parms, pLocStats->uGapDuration );
            dalVoice_SetCallLogSessionStatsRoundTripDelay( &parms, pLocStats->uRdTripNetDelay );
            dalVoice_SetCallLogSessionStatsEndSystemDelay( &parms, pLocStats->uEndSystemDelay );
            dalVoice_SetCallLogSessionStatsSignalLevel( &parms, pLocStats->sSignalLevel );
            dalVoice_SetCallLogSessionStatsNoiseLevel( &parms, pLocStats->sNoiseLevel );
            dalVoice_SetCallLogSessionStatsRERL( &parms, pLocStats->sResidualEchoRetLoss );
            dalVoice_SetCallLogSessionStatsGMin( &parms, pLocStats->uMinGapThreshold );
            dalVoice_SetCallLogSessionStatsRFactor( &parms, pLocStats->uRFactor );
            dalVoice_SetCallLogSessionStatsExtRFactor( &parms, pLocStats->uExtRFactor );
            dalVoice_SetCallLogSessionStatsMOSLQ( &parms, pLocStats->uEstMOSLQ );
            dalVoice_SetCallLogSessionStatsMOSCQ( &parms, pLocStats->uEstMOSCQ );
            dalVoice_SetCallLogSessionStatsPLC( &parms, pLocStats->uPktLossConcealmentType );
            dalVoice_SetCallLogSessionStatsJBAdaptive( &parms, pLocStats->uJbAdaptive );
            dalVoice_SetCallLogSessionStatsJBRate( &parms, pLocStats->uJbRate );
            dalVoice_SetCallLogSessionStatsJBNominal( &parms, pLocStats->uJbNominal );
            dalVoice_SetCallLogSessionStatsJBMaximum( &parms, pLocStats->uJbMax );
            dalVoice_SetCallLogSessionStatsJBAbsMax( &parms, pLocStats->uJbAbsMax );
         }
      }

      sessionRetVal = dalVoice_SetCallLogSessionStatsRemoteValid( &parms, ( pCdr->cctkMetrics.bExtCallStatsRem ? TRUE : FALSE ) );
      if ( sessionRetVal != CMSRET_SUCCESS )
      {
         CMINTFLOG_ERROR(( "Can't add session RemoteValid flag, sessionRetVal = %d", sessionRetVal ));
      }
      else
      {
         if ( pCdr->cctkMetrics.bExtCallStatsRem )
         {
            CCTKEXTCALLSTATS *pRemStats = &pCdr->cctkMetrics.extCallStatsRem;
            dalVoice_SetCallLogSessionStatsRemSsrcOfSource( &parms, pRemStats->uSSRCOfSource );
            dalVoice_SetCallLogSessionStatsRemLossRate( &parms, pRemStats->uNetPktLossRate );
            dalVoice_SetCallLogSessionStatsRemDiscardRate( &parms, pRemStats->uJbDiscardRate );
            dalVoice_SetCallLogSessionStatsRemBurstDensity( &parms, pRemStats->uBurstLossDensity );
            dalVoice_SetCallLogSessionStatsRemGapDensity( &parms, pRemStats->uGapLossDensity );
            dalVoice_SetCallLogSessionStatsRemBurstDuration( &parms, pRemStats->uBurstDuration );
            dalVoice_SetCallLogSessionStatsRemGapDuration( &parms, pRemStats->uGapDuration );
            dalVoice_SetCallLogSessionStatsRemRoundTripDelay( &parms, pRemStats->uRdTripNetDelay );
            dalVoice_SetCallLogSessionStatsRemEndSystemDelay( &parms, pRemStats->uEndSystemDelay );
            dalVoice_SetCallLogSessionStatsRemSignalLevel( &parms, pRemStats->sSignalLevel );
            dalVoice_SetCallLogSessionStatsRemNoiseLevel( &parms, pRemStats->sNoiseLevel );
            dalVoice_SetCallLogSessionStatsRemRERL( &parms, pRemStats->sResidualEchoRetLoss );
            dalVoice_SetCallLogSessionStatsRemGMin( &parms, pRemStats->uMinGapThreshold );
            dalVoice_SetCallLogSessionStatsRemRFactor( &parms, pRemStats->uRFactor );
            dalVoice_SetCallLogSessionStatsRemExtRFactor( &parms, pRemStats->uExtRFactor );
            dalVoice_SetCallLogSessionStatsRemMOSLQ( &parms, pRemStats->uEstMOSLQ );
            dalVoice_SetCallLogSessionStatsRemMOSCQ( &parms, pRemStats->uEstMOSCQ );
            dalVoice_SetCallLogSessionStatsRemPLC( &parms, pRemStats->uPktLossConcealmentType );
            dalVoice_SetCallLogSessionStatsRemJBAdaptive( &parms, pRemStats->uJbAdaptive );
            dalVoice_SetCallLogSessionStatsRemJBRate( &parms, pRemStats->uJbRate );
            dalVoice_SetCallLogSessionStatsRemJBNominal( &parms, pRemStats->uJbNominal );
            dalVoice_SetCallLogSessionStatsRemJBMaximum( &parms, pRemStats->uJbMax );
            dalVoice_SetCallLogSessionStatsRemJBAbsMax( &parms, pRemStats->uJbAbsMax );
         }
      }

      /* Write Call Trace */
      if ( pCallTrace && pCallTrace[0] != '\0' )
      {
         sessionRetVal = dalVoice_SetCallLogSessionStatsCallTrace( &parms, pCallTrace );
         if ( sessionRetVal != CMSRET_SUCCESS )
         {
            CMINTFLOG_ERROR(( "Can't add session call trace, sessionRetVal = %d", sessionRetVal ));
         }
      }

      /* Write Session Source stats (assume Source = local, regardless of direction of call) */

      /* FarEndIPAddress */
      if ( bosIpAddrGetStr( &pCdr->cnx.ipRem, szIp, sizeof(szIp) ) != BOS_STATUS_OK )
      {
         CMINTFLOG_ERROR(( "Can't convert remote ip adress" ));
      }
      else
      {
         sessionRetVal = dalVoice_SetCallLogSessionSrcRtpFarEndIpAddress( &parms, szIp );
         if ( sessionRetVal != CMSRET_SUCCESS )
         {
            CMINTFLOG_ERROR(( "Can't add session source RTP far end IP address, sessionRetVal = %d", sessionRetVal ));
         }
      }

      /* FarEndUDPPort */
      sessionRetVal = dalVoice_SetCallLogSessionSrcRtpFarEndUDPPort( &parms, pCdr->cnx.uPortRem );
      if ( sessionRetVal != CMSRET_SUCCESS )
      {
         CMINTFLOG_ERROR(( "Can't add session source RTP far end UDP port, sessionRetVal = %d", sessionRetVal ));
      }

      /* LocalUDPPort */
      sessionRetVal = dalVoice_SetCallLogSessionSrcRtpLocalUDPPort( &parms, pCdr->cnx.uPortLcl );
      if ( sessionRetVal != CMSRET_SUCCESS )
      {
         CMINTFLOG_ERROR(( "Can't add session source RTP local UDP port, sessionRetVal = %d", sessionRetVal ));
      }

      sessionRetVal = dalVoice_SetCallLogSessionSrcRtpPeakJitter( &parms, pCdr->cctkMetrics.callStats.uLclPeakJitter );
      if ( sessionRetVal != CMSRET_SUCCESS )
      {
         CMINTFLOG_ERROR(( "Can't add session source peak jitter, sessionRetVal = %d", sessionRetVal ));
      }

      sessionRetVal = dalVoice_SetCallLogSessionSrcRtpMeanJitter( &parms, pCdr->cctkMetrics.callStats.uLclMeanJitter );
      if ( sessionRetVal != CMSRET_SUCCESS )
      {
         CMINTFLOG_ERROR(( "Can't add session source mean jitter, sessionRetVal = %d", sessionRetVal ));
      }

      sessionRetVal = dalVoice_SetCallLogSessionSrcRtpMinJitter( &parms, pCdr->cctkMetrics.callStats.uLclMinJitter );
      if ( sessionRetVal != CMSRET_SUCCESS )
      {
         CMINTFLOG_ERROR(( "Can't add session source mean jitter, sessionRetVal = %d", sessionRetVal ));
      }

      /* PacketsReceived */
      sessionRetVal = dalVoice_SetCallLogSessionSrcRtpPacketsReceived( &parms, pCdr->cctkMetrics.callStats.uLclPktRecvd );
      if ( sessionRetVal != CMSRET_SUCCESS )
      {
         CMINTFLOG_ERROR(( "Can't add session source RTP packets received, sessionRetVal = %d", sessionRetVal ));
      }

      /* PacketsSent */
      sessionRetVal = dalVoice_SetCallLogSessionSrcRtpPacketsSent( &parms, pCdr->cctkMetrics.callStats.uLclPktSent );
      if ( sessionRetVal != CMSRET_SUCCESS )
      {
         CMINTFLOG_ERROR(( "Can't add session source RTP packets received, sessionRetVal = %d", sessionRetVal ));
      }

      /* PacketsLost */
      packetsLost = (pCdr->cctkMetrics.callStats.sLclPktLost < 0 ? 0 : pCdr->cctkMetrics.callStats.sLclPktLost);
      sessionRetVal = dalVoice_SetCallLogSessionSrcRtpPacketsLost( &parms, packetsLost );
      if ( sessionRetVal != CMSRET_SUCCESS )
      {
         CMINTFLOG_ERROR(( "Can't add session source RTP packets lost, sessionRetVal = %d", sessionRetVal ));
      }

      /* PacketsDiscarded */
      sessionRetVal = dalVoice_SetCallLogSessionSrcRtpPacketsDiscarded( &parms, pCdr->cctkMetrics.callStats.uLclPktDiscarded );
      if ( sessionRetVal != CMSRET_SUCCESS )
      {
         CMINTFLOG_ERROR(( "Can't add session source RTP packets discarded, sessionRetVal = %d", sessionRetVal ));
      }

      /* BytesReceived */
      sessionRetVal = dalVoice_SetCallLogSessionSrcRtpBytesReceived( &parms, pCdr->cctkMetrics.callStats.uLclOctetRecvd );
      if ( sessionRetVal != CMSRET_SUCCESS )
      {
         CMINTFLOG_ERROR(( "Can't add session source RTP bytes received, sessionRetVal = %d", sessionRetVal ));
      }

      /* BytesSent */
      sessionRetVal = dalVoice_SetCallLogSessionSrcRtpBytesSent( &parms, pCdr->cctkMetrics.callStats.uLclOctetSent );
      if ( sessionRetVal != CMSRET_SUCCESS )
      {
         CMINTFLOG_ERROR(( "Can't add session source RTP bytes sent, sessionRetVal = %d", sessionRetVal ));
      }

      /* ReceivePacketLossRate */
      /* 
       * Discarded packet count is not part of loss rate, because packets discarded by the DSP
       *  for various reasons have been received and are already counted as received packets. 
       *  I.e. totalExpected in this case should only be received + lost. Including discarded 
       *  count in totalExpected is incorrect because it will double count the discarded packets.
       */
      /* lossRate = ( # lost * 100 ) / ( # received + # lost ) */
      totalExpected = pCdr->cctkMetrics.callStats.uLclPktRecvd +
                      packetsLost;
      /* Avoid divide by zero */
      if ( totalExpected > 0 )
      {
         lossRate = (BOS_UINT32)( ( (float)packetsLost * 100.0 ) /
                                    (float)totalExpected );
      }
      else
      {
         lossRate = 0;
      }
      sessionRetVal = dalVoice_SetCallLogSessionSrcRtpReceivePacketLossRate( &parms, lossRate );
      if ( sessionRetVal != CMSRET_SUCCESS )
      {
         CMINTFLOG_ERROR(( "Can't add session source RTP ReceivePacketLossRate, sessionRetVal = %d, packetsLost=%u, "
            "uLclPktRecvd=%u, packetsLost=%u, uLclPktDiscarded=%u",
            sessionRetVal, packetsLost,
            pCdr->cctkMetrics.callStats.uLclPktRecvd, packetsLost, pCdr->cctkMetrics.callStats.uLclPktDiscarded ));
      }

      /* ReceiveInterarrivalJitter */
      sessionRetVal = dalVoice_SetCallLogSessionSrcRtpReceiveInterarrivalJitter( &parms, pCdr->cctkMetrics.callStats.uLclJitter );
      if ( sessionRetVal != CMSRET_SUCCESS )
      {
         CMINTFLOG_ERROR(( "Can't add session source RTP ReceiveInterarrivalJitter, sessionRetVal = %d", sessionRetVal ));
      }

      /* RoundTripDelay */
      if ( pCdr->cctkMetrics.bExtCallStatsLoc )
      {
         CCTKEXTCALLSTATS *pLocStats = &pCdr->cctkMetrics.extCallStatsLoc;
         sessionRetVal = dalVoice_SetCallLogSessionSrcRtpRoundTripDelay( &parms, pLocStats->uRdTripNetDelay );
         if ( sessionRetVal != CMSRET_SUCCESS )
         {
            CMINTFLOG_ERROR(( "Can't add session source RTP RoundTripDelay, sessionRetVal = %d", sessionRetVal ));
         }
      }

      /* AverageTxDelay */
      sessionRetVal = dalVoice_SetCallLogSessionSrcRtpAverageTxDelay( &parms, pCdr->cctkMetrics.callStats.uLclLatency );
      if ( sessionRetVal != CMSRET_SUCCESS )
      {
         CMINTFLOG_ERROR(( "Can't add session source RTP AverageTxDelay, sessionRetVal = %d", sessionRetVal ));
      }

   }
   else
   {
      CMINTFLOG_ERROR(( "Can't add new session instance in calllog, logInst=%d setRetVal = %d", callLogInst, setRetVal ));
   }
}


/***********************************************************************************
** FUNCTION:   getFirstActiveSipNetworkInst
**
** PURPOSE:    Obtains the first network instance for which "Enable" status is on
**
** PARAMETERS: vpInst - instance of voice profile we are working with
**
** RETURNS:    networkInst - instance of the first active network, if found
**
** NOTE:
***********************************************************************************/
static CmsRet getFirstActiveSipNetworkInst( int vpInst, int *networkInst )
{
    DAL_VOICE_PARMS parms;
    int   j, networkMax, netInst;
    char  tmp[16];
    UBOOL8  found;
    CmsRet  ret;

    if( networkInst == NULL)
        return CMSRET_INVALID_PARAM_VALUE;

    memset(&parms, 0, sizeof(parms));
    parms.op[0] = vpInst;

    voiceCmsAcquireLock();
    ret = dalVoice_GetNumSipNetwork( &parms, &networkMax );
    voiceCmsReleaseLock();
   
    if( ret != CMSRET_SUCCESS || networkMax <= 0 )
        return CMSRET_INVALID_PARAM_VALUE;

    voiceCmsAcquireLock();
    for( j = 0, found = BOS_FALSE; j < networkMax; j++ )
    {
        parms.op[1] = j;
        ret = dalVoice_mapNetworkNumToInst( &parms, &netInst );
        if( ret != CMSRET_SUCCESS)
            continue;

        parms.op[1] = netInst;
        memset( tmp, 0, sizeof(tmp));
        ret = dalVoice_GetSipNetworkEnabled( &parms, tmp, sizeof(tmp));
        if( ret != CMSRET_SUCCESS )
            continue;

        if( convertStringToBool( tmp ) )
        {
            found = BOS_TRUE;
            break;
        }
    }
    voiceCmsReleaseLock();

    if( found ){
        *networkInst = netInst;
        CMINTFLOG_DEBUG(( "actived sip network inst (%d), total(%d)",
            netInst, networkMax));
    }
    else{
        ret = CMSRET_INVALID_PARAM_VALUE;
    }

   return ret;
}

/***********************************************************************************
** FUNCTION:   getFirstActiveSipNetworkInstForFirstVp
**
** PURPOSE:    Obtains the first network instance for which "Enable" status is on
**             for the first VP.
**
** PARAMETERS: None.
**
** RETURNS:    vpInst - instance of the first voice provider
**             networkInst - instance of the first active network, if found
** NOTE:
***********************************************************************************/
static CmsRet getFirstActiveSipNetworkInstForFirstVp( int *vpInst, int *networkInst )
{
   CmsRet ret;

   if ( NULL == vpInst || NULL == networkInst )
   {
      return CMSRET_INVALID_ARGUMENTS;
   }

   *vpInst = -1;
   *networkInst = -1;

   voiceCmsAcquireLock();
   ret = dalVoice_mapSpNumToVpInst( 0, vpInst );
   voiceCmsReleaseLock();

   if( ret != CMSRET_SUCCESS || *vpInst <= 0 )
   {
      CMINTFLOG_ERROR(( "no voice service instance exist" ));
      return ret;
   }

   return getFirstActiveSipNetworkInst( *vpInst, networkInst );
}

/***********************************************************************************
** FUNCTION:   getUserFromSipUriHelper
**
** PURPOSE:    Extract the user from a string containing a SIP-URI.
**
** PARAMETERS: sipUri - string containing a SIP-URI.
**             szUser - buffer containing the extracted user
**             maxLen - size of szUser buffer
**
** RETURNS:    void
**
** NOTE:       Example:
**             "My example" <sip:user@domain.net:5060>;tag=abcdef
**             extracts szUser = "user"
**
**             Example:
**             user@domain.net
**             extracts szUser = "user"
***********************************************************************************/
static void getUserFromSipUriHelper( char *sipUri, char *szUser, int maxLen )
{
   char *pPtr = NULL;
   char *pTok = NULL;
   char *pszSipUri = NULL;
   char *sipTag = "sip:";

   if ( !sipUri || !szUser || !maxLen )
   {
      return;
   }

   /* Clear szUser */
   memset( szUser, 0, maxLen );

   /* Make local copy of sipUri */
   pszSipUri = strdup( sipUri );

   /* Look for "sip:" */
   pPtr = strstr( pszSipUri, sipTag );
   if ( pPtr )
   {
      /* Move first index to just after "sip:" */
      pPtr += strlen(sipTag);
   }
   else
   {
      /* Didn't find "sip:" */
      pPtr = pszSipUri;
   }

   /* Grab string before the next '@' */
   pTok = strtok( pPtr, "@" );
   if ( pTok )
   {
      /* Copy to szUser, and done. */
      snprintf( szUser, maxLen, "%s", pTok );
   }

   free( pszSipUri );
}


/*****************************************************************************
** FUNCTION:   setExtensionCallStatus
**
** PURPOSE:    updated MDM call control extension call status
**
** PARAMETERS: uTerm - term number, global number cross whole system.
**             data  - call control event
**
** RETURNS:    Nothing.
**
** NOTE:
**
******************************************************************************/
static void setExtensionCallStatus( unsigned int uTerm, CMGREVT data )
{
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   UINT32          termId;
   int             vpInst, extInst;
   CmsRet          ret;
   char           *cms_stat = NULL;
   char            current_stat[32];

   CMINTFLOG_DEBUG(( "uTerm %u state %u", uTerm, data ));

   cms_stat = getStrFromId( (BOS_UINT32)data, cmLineStateMap );
   if( cms_stat )
   {
      CMINTFLOG_INFO(( "uTerm %u state %u map to (%s)", uTerm, data, cms_stat ));

      termId = dispMapTermNumToTermId( uTerm );
      CMINTFLOG_INFO(("uTerm %u temrId %d", uTerm, termId));
      if( termId == DISPATCH_INVALID )
      {
         CMINTFLOG_ERROR(( "invalid term id associated to uTerm %u", uTerm ));
         return;
       }

       voiceCmsAcquireLock();
       dalVoice_mapSpNumToSvcInst( 0, &vpInst );

       ret = dalVoice_mapExtNumToExtInst( vpInst, termId, &extInst);
       if( ret != CMSRET_SUCCESS )
       {
          voiceCmsReleaseLock();
          CMINTFLOG_ERROR(( "invalid extension id %u", termId ));
          return;
       }

       parms.op[0] = vpInst;
       parms.op[1] = extInst;

       memset(current_stat, 0, sizeof(current_stat));
       dalVoice_GetCallCtrlExtCallStatus( &parms, current_stat, sizeof(current_stat) );

       /* if the line is already in idle state, don't try to change it
        * to disconnected
        */
       if( data == eCMGREVT_CALL_ENDED && !strcasecmp( current_stat, MDMVS_IDLE ))
       {
          voiceCmsReleaseLock();
          CMINTFLOG_INFO(( "ignore uTerm %u state change from idle to disconnected", uTerm ));
          return;
       }
       else
       {
          ret = dalVoice_SetCallCtrlExtCallStatus( &parms, cms_stat );
          if( ret != CMSRET_SUCCESS )
          {
             CMINTFLOG_ERROR(( "can't set extension %u status", termId ));
          }
       }
       voiceCmsReleaseLock();
   }
   return;
}

/*****************************************************************************
** FUNCTION:   copyCallStatsHelper
**
** PURPOSE:    Copy call statistics from EPZCNXSTATS to CCTKCALLMETRICS.
**
** PARAMETERS: pCallMetrics - destination of call statistics
**             pCnxStats    - source of call statistics
**
** RETURNS:    Nothing.
**
** NOTE:
**
******************************************************************************/
static void copyCallStatsHelper( CCTKCALLMETRICS *pCallMetrics, EPZCNXSTATS *pCnxStats )
{
   if ( pCallMetrics && pCnxStats )
   {
      memset( pCallMetrics, 0, sizeof(CCTKCALLMETRICS) );

      pCallMetrics->bFinal = pCnxStats->bFinal;

      /* Copy the relevant call statistics data */
      pCallMetrics->callStats.uLclSSRC = pCnxStats->localSSRC;
      pCallMetrics->callStats.uLclPktSent = pCnxStats->txpkts;
      pCallMetrics->callStats.uLclOctetSent = pCnxStats->txbytes;
      pCallMetrics->callStats.uLclPktRecvd = pCnxStats->rxpkts;
      pCallMetrics->callStats.uLclOctetRecvd = pCnxStats->rxbytes;
      pCallMetrics->callStats.sLclPktLost = pCnxStats->lost;
      pCallMetrics->callStats.uLclPktDiscarded = pCnxStats->discarded;
      pCallMetrics->callStats.uLclJitter = pCnxStats->jitter;
      pCallMetrics->callStats.uLclMinJitter = pCnxStats->interarrMinJitter;
      pCallMetrics->callStats.uLclMeanJitter = pCnxStats->interarrMeanJitter;
      pCallMetrics->callStats.uLclPeakJitter = pCnxStats->interarrMaxJitter;
      pCallMetrics->callStats.uLclLatency = pCnxStats->latency;
      pCallMetrics->callStats.uRemSSRC = pCnxStats->remoteSSRC;

      /* Copy RTXP XR call stats */
      if ( pCnxStats->bLocalCollected )
      {
         copyExtCallStatsHelper( &pCallMetrics->extCallStatsLoc,
                                 &pCnxStats->localVoipMetrics );
      }
      pCallMetrics->bExtCallStatsLoc = pCnxStats->bLocalCollected;

      if ( pCnxStats->bRemoteCollected )
      {
         copyExtCallStatsHelper( &pCallMetrics->extCallStatsRem,
                                 &pCnxStats->remoteVoipMetrics );
      }
      pCallMetrics->bExtCallStatsRem = pCnxStats->bRemoteCollected;
   }
}

/*****************************************************************************
** FUNCTION:   copyExtCallStatsHelper
**
** PURPOSE:    Copy RTCPXR call statistics from EPVOIPMETRICS
**             to CCTKEXTCALLSTATS.
**
** PARAMETERS: pExtCallStats - destination of call statistics
**             pVoipMetrics  - source of call statistics
**
** RETURNS:    Nothing.
**
** NOTE:
**
******************************************************************************/
static void copyExtCallStatsHelper( CCTKEXTCALLSTATS *pExtCallStats, EPVOIPMETRICS *pVoipMetrics )
{
   if ( pExtCallStats && pVoipMetrics )
   {
      memset( pExtCallStats, 0, sizeof(CCTKEXTCALLSTATS) );

      pExtCallStats->uSSRCOfSource = pVoipMetrics->uSSRCOfSource;
      pExtCallStats->uNetPktLossRate = pVoipMetrics->uLossRate;
      pExtCallStats->uJbDiscardRate = pVoipMetrics->uDiscardRate;
      pExtCallStats->uBurstLossDensity = pVoipMetrics->uBurstDensity;
      pExtCallStats->uGapLossDensity = pVoipMetrics->uGapDensity;
      pExtCallStats->uBurstDuration = pVoipMetrics->uBurstDuration;
      pExtCallStats->uGapDuration = pVoipMetrics->uGapDuration;
      pExtCallStats->uRdTripNetDelay = pVoipMetrics->uRoundTripDelay;
      pExtCallStats->uEndSystemDelay = pVoipMetrics->uEndSystemDelay;
      pExtCallStats->sSignalLevel = pVoipMetrics->sSignalLevel;
      pExtCallStats->sNoiseLevel = pVoipMetrics->sNoiseLevel;
      pExtCallStats->sResidualEchoRetLoss = pVoipMetrics->sRERL;
      pExtCallStats->uMinGapThreshold = pVoipMetrics->uGMin;
      pExtCallStats->uRFactor = pVoipMetrics->uRFactor;
      pExtCallStats->uExtRFactor = pVoipMetrics->uExtRFactor;
      pExtCallStats->uEstMOSLQ = pVoipMetrics->uMOSLQ;
      pExtCallStats->uEstMOSCQ = pVoipMetrics->uMOSCQ;
      pExtCallStats->uPktLossConcealmentType = pVoipMetrics->uPLC;
      pExtCallStats->uJbAdaptive = pVoipMetrics->uJbAdaptive;
      pExtCallStats->uJbRate = pVoipMetrics->uJbRate;
      pExtCallStats->uJbNominal = pVoipMetrics->uJbNominal;
      pExtCallStats->uJbMax = pVoipMetrics->uJbMax;
      pExtCallStats->uJbAbsMax = pVoipMetrics->uJbAbsMax;
   }
}
