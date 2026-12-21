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
*    Filename: voiceCmInterface.c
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
#include <voiceDispatchRouting.h>
#include <voiceUtil.h>
#include <voiceCmSigLog.h>
#include <voiceMsgProcess.h>
#include <voiceSysAccess.h>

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
#define SRTP_BUF_MAX_SIZE 2048     /* send buffer is same as RTP socket read buffer size */
#define MAX_SMAPI_AUTH_LEN 32
#endif

typedef struct CMBACKTOPRIMMAP
{
   CCTKBRBACKTOPRIMMODE         cctkModePref;
   DAL_VOICE_BACKTOPRIM_OPTIONS dalModePref;
} CMBACKTOPRIMMAP;

/* ---- Private Variables ------------------------------------ */
static EPCLIDRX_DATA     vrgClidRxData;                   /* cached CLIDRX string */
static CMEVENTCBQ        cmCbMsgQ[CM_MSGQ_THREADDEPTH]; /* The queue for pending commands to execute on certain callbacks from Call Manager */
static CMGREPEVT         vrgCmCtl = NULL;               /* Callback that allows the endpoint to pass events to call manager */
static CMT38SESSIONMAP   cmT38SessionMap[T38_MAX_CNX];
static BOS_BOOL          fxoFirstRing = BOS_TRUE;       /* FXO first ring indicator */
static BOS_BOOL          fxoPlacedCall = BOS_FALSE;     /* FXO call placed on terminal indicator */

static BOS_MUTEX         cmT38SessMutex;
static BOS_MUTEX         cmCbMsgQMutex;

#ifdef BRCM_VOICE_SRTP_SUPPORT
#define SRTP_MUTEX_NAME  "SRTP_MUTEX"
static BOS_MUTEX         mapperMutex[VOICE_MAX_CNX];
static SMAPI_CTXHANDLE   secureCnxidCtxMapper[VOICE_MAX_CNX];
#endif /* BRCM_VOICE_SRTP_SUPPORT */

#define MAX_SIPCERT_LEN            4096
#define MAX_SIP_TLS_CIPHER_LEN     16
#define MAX_CERTIFICATE_CHAIN_LEN  4
#define DEFAULT_SIP_TLS_CIPHER     "aRSA"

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
   { CODEC_G726_32,                  "G.726"          },  /* From TR-104v1 specification, map it to G726_32 to be consistent with rut_voice.c */
   { CODEC_G726_16,                  "G.726_16"       },
   { CODEC_G726_24,                  "G.726_24"       },
   { CODEC_G726_32,                  "G.726_32"       },
   { CODEC_G726_40,                  "G.726_40"       },
   { CODEC_G728,                     "G.728"          },
   { CODEC_G729,                     "G,729"          },
   { CODEC_G729A,                    "G.729a"         },
   { CODEC_G729B,                    "G.729b"         },
   { CODEC_G729E,                    "G.729e"         },
   { CODEC_BV32,                     "BV32"           },
   { CODEC_LINPCM128,                "LPCMNB"         },
   { CODEC_LINPCM256,                "PCMWIDEBAND"    },
   { CODEC_T38,                      "T38"            },
   { CODEC_NTE,                      "NTE"            },
   { CODEC_RED,                      "RED"            },
   { CODEC_ILBC_30,                  "iLBC"           },  /* From TR-104v1 specification, map it to CODEC_ILBC_30 to be consistent with rut_voice.c */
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
   { eCCTKBRBACKTOPRIMMODE_DISABLED,     DAL_VOICE_BACKTOPRIM_DISABLED  },
   { eCCTKBRBACKTOPRIMMODE_SILENT,       DAL_VOICE_BACKTOPRIM_SILENT  },
   { eCCTKBRBACKTOPRIMMODE_DEREG,        DAL_VOICE_BACKTOPRIM_DEREG   },
   { eCCTKBRBACKTOPRIMMODE_SILENT_DEREG, DAL_VOICE_BACKTOPRIM_SILENT_DEREG   },
   { eCCTKBRBACKTOPRIMMODE_DISABLED,     DAL_VOICE_BACKTOPRIM_MAX }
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

/* This text map should be identical to enum CMGREVT defined in cmgrMainCfg.h */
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

#ifdef  BRCM_OMCI
/* lock to pretect rtpCallStats structure */
static pthread_mutex_t omciLock = PTHREAD_MUTEX_INITIALIZER;
/* Save Call Statistics to share with OMCI Provisioning System */
static BCM_OMCI_PM_RTP_COUNTER rtpCallStats[VOICE_MAX_VOIP_ENDPT];
#endif /* BRCM_OMCI */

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
static void                cmCfgInit( CMGRCFGBLK * pCmCfg);
static CFGSIPUSERCFG*      cmCfgGetUser( char* index );
static void                cmCfgDelUser( void* ptr );
static CFGEPTLINECFG*      cmCfgGetLine( char* index );
static void                cmCfgDelLine( void* ptr );
static CFGSIPPCSCF*        cmCfgGetPcscf( char* index );
static void                cmCfgDelPcscf( void* ptr );
static CFGEPTCODECCFG*     cmCfgGetCodec( char* user, int ep );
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
static CFGEPTCODECLIST*    cmCfgGetCodecList( char* user, int ep );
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
static CFGSIPDIGITMAPEXTVAR*  cmCfgGetExtVar( char* user, char* varName );
static void                cmCfgDelExtVar( void* ptr );
#ifdef BRCM_SIP_TLS_SUPPORT
static CFGSECTLSCFG*       cmCfgGetTls( void );
static void                cmCfgDelTls( void* ptr );
#endif /* BRCM_SIP_TLS_SUPPORT */
static CFGSIPCONTACT* cmCfgGetSipContactHdr( char* index );
static void cmCfgDelSipContactHdr( void* ptr );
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
static void                mapEndpointToVPVL( int ep, int* vp, int* line );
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

#ifdef  BRCM_OMCI
/* OMCI stats update */
static void omciUpdateRtpStats( int endpt, EPZCNXSTATS *stats );
#endif /* BRCM_OMCI */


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
   CMGRCFGBLK cmCfg;  /* Call manager main config block */
#if VOICE_IPV6_SUPPORT
   char ipFamily[ MAX_STR ];
#endif

   /* Initialize the t38 session list */
   t38SessionListInit();

   /* Initialize the Callback Message Queue */
   cmCbMsgQInit();

   cmCfgInit(&cmCfg);      /* Initialize the Call Manager configuration items */

   voiceCmSigLogSetup();   /* Set up SIP Packet Logging */

   cmgrInit( &cmStatusCb );/* Init Call Manager */

   /* Start call manager using the predefined configuration block */
   cmgrStartup( &cmStatusCb, &cmCfg );

#ifdef BRCM_VOICE_SRTP_SUPPORT
   cmSrtpInit();
#endif

#if VOICE_IPV6_SUPPORT
   /* Aquire Lock */
   voiceCmsAcquireLock();

   dalVoice_GetIpFamily( NULL, (char*)ipFamily, MAX_STR);

   /* Release Lock */
   voiceCmsReleaseLock();

   if ( !strcmp(ipFamily, MDMVS_IPV6) )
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
         int vpInst; /* Maps CM<->MDM lines */
         char tempObj[MAX_STR] = {0};

         /* Aquire Lock */
         voiceCmsAcquireLock();

         /* We only support a single country profile and IP family setting for our entire
          * system at one time therefore just get settings for the first voice profile */
         dalVoice_mapSpNumToVpInst( 0, &vpInst );
         parms.op[0] = vpInst;
         parms.op[1] = 0; /* Since it's a VoiceProfile setting, no need to use the line instance */

         /* Setup endpoint configuration */
         dalVoice_GetRegionVrgCode( &parms, tempObj, MAX_STR );

         dalVoice_GetIpFamily( &parms, (char*)ipFamily, MAX_STR);

         /* Release Lock */
         voiceCmsReleaseLock();

         vrgEndptInitCfg.country = (VRG_COUNTRY)atoi(tempObj);

         /* The bBoostedLoopCurrent[ VOICE_MAX_PHYS_ENDPT ] is initialized to 0 from
          * the vrgEndptInitCfg declaration above.
          */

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
                 state machine only accepts ON/OFF at this point */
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
                                  (BOS_UINTP)dialString,                     /* Signal Value */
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
#ifdef BUILD_AVS_DEVICE_SDK
         else if( mapTermNumToTermType( uTerminal ) == TERMTYPE_NOSIG )
         {
            /* Handle NOSIG cases */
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
                  /* Ringing the NOSIG terminal means we need to offhook */
                  /* Send OFFHOOK to cmgr back */

                  setEndptGains( dispMapTermNumToEndptId( uTerminal ) );
                  vrgEndptSendCasEvt((ENDPT_STATE*)&vrgEndptArchive[ uEp ], CAS_CTL_DETECT_EVENT, CAS_CTL_EVENT_OFFHOOK );

                  CMINTFLOG_INFO(( "Sent offhook. on ept(%u)", uEp ));
                  vrgCmCtl( eEPTEVT_OFFHOOK,        /* CM event */
                            uTerminal,              /* Terminal id */
                            CMGR_INVALID_HANDLE,    /* Session id */
                            NULL );                 /* pData */

               }
               break;

               default:
               {
                  CMINTFLOG_INFO(( "block all signals to NOSIG ept(%u)...", uEp ));
               }
               break;
            }
         }
#endif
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
**             pData    - pointer to the placeholder for the
**                        provisioning information.
**             eCfgAct  - the provisioning action to take.
**
** RETURNS:    BOS_STATUS_OK on success, BOS_STATUS_ERR otherwise.
**
** NOTE:
***************************************************************************/
BOS_STATUS cmProvCb ( PROV_CFG_ITEM cfgItem,
                      PROV_CFG_IDX *pCfgIx,
                      void *pData,
                      CFG_ACCESS_ACT eCfgAct )
{
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, lineInst; /* Maps CM<->MDM lines */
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
               *(CFGEPTCODECLIST**)pData = cmCfgGetCodecList( (char*)pcCharIdx, uId );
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
                  int i, j, spMax, accntMax;
                  int count = 0;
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
                     dalVoice_GetNumAccPerSrvProv( i, &accntMax );
                     dalVoice_mapSpNumToVpInst( i, &vpInst );
                     voiceCmsReleaseLock();

                     for( j = 0; j < accntMax;j++ )
                     {
                        count++;

                        /* Map Accnt to lineInstance */
                        voiceCmsAcquireLock();
                        dalVoice_mapAcntNumToLineInst( vpInst, j, &lineInst );
                        voiceCmsReleaseLock();
                        CMINTFLOG_DEBUG(( "user %d, lineInst %d", j, lineInst ));

                        parms.op[0] = vpInst;
                        parms.op[1] = lineInst;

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

                        char tempSipURI[MAX_STR] = { 0 };
                        voiceCmsAcquireLock();
                        dalVoice_GetVlSipURI( &parms, (char*)tempSipURI, sizeof(tempSipURI) );
                        voiceCmsReleaseLock();

                        /* If the user id is empty, update the user id.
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
               snprintf(tempObj, sizeof(tempObj), "%u", uId);
               *(CFGEPTLINECFG**)pData = cmCfgGetLine( tempObj );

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
               *(CFGEPTCODECCFG**)pData = cmCfgGetCodec( (char*)pcCharIdx, uId );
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
               /* Do nothing, as we can only set call forwarding number in CFGITEM(SIP,  CallFwdConcept) case */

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
               /* Do nothing, as we can only set call forwarding number in CFGITEM(SIP,  CallFwdConcept) case */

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
                     ((char*)pcCharIdx == NULL) ? "(null)" : (char*)pcCharIdx,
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

      case CFGITEM(SIP,  UnsolicitedUAProfileConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPUNSOLICITEDNOTIFY**)pData = cmCfgGetUnsolicitedNotify( (char*)pcCharIdx );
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
               cmCfgDelUnsolicitedNotify( pData );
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

      case CFGITEM(SIP,  ContactHdrConcept):
      {
         switch (eCfgAct)
         {
            case CFG_ITEM_GET:
            {
               *(CFGSIPCONTACT**)pData = cmCfgGetSipContactHdr( (char*)pcCharIdx );
               if( *(CFGSIPCONTACT**)pData == NULL )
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
               cmCfgDelSipContactHdr( pData );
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
      case CFGITEM(SIP,  UnsolicitedUAProfileConcept)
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
      case CFGITEM(SIP,  DectStatusConcept)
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
            /* Copy the relevant call statistics data */
            pStats->bFinal = epRtpStats.bFinal;

            pStats->callStats.uLclPktSent = epRtpStats.txpkts;
            pStats->callStats.uLclOctetSent = epRtpStats.txbytes;
            pStats->callStats.uLclPktRecvd = epRtpStats.rxpkts;
            pStats->callStats.uLclOctetRecvd = epRtpStats.rxbytes;
            pStats->callStats.sLclPktLost = epRtpStats.lost;
            pStats->callStats.uLclJitter = epRtpStats.jitter;
            pStats->callStats.uLclLatency = epRtpStats.latency;

            pStats->bExtCallStatsLoc = FALSE;
            pStats->bExtCallStatsRem = FALSE;

            if (epRtpStats.bFinal == TRUE)
            {
               /* Update the RTP stats in Dispatch. These are cumulative per-line stats, so update them
                *  after the call is completed and final stats are obtained */
               dispUpdateRtpStats( uLine, &(epRtpStats) );
            }
#ifdef  BRCM_OMCI
            omciUpdateRtpStats( uLine, &(epRtpStats) );
#endif /* BRCM_OMCI */
         }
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
#ifdef BUILD_AVS_DEVICE_SDK
            /* fake onhook event for NOSIG line */
            if( mapTermNumToTermType( uDestTerminal ) == TERMTYPE_NOSIG )
            {
               vrgEndptSendCasEvt( (ENDPT_STATE*)&vrgEndptArchive[ uOtherEp ], CAS_CTL_DETECT_EVENT, CAS_CTL_EVENT_ONHOOK );

               vrgCmCtl( eEPTEVT_ONHOOK,         /* CM event */
                         uDestTerminal,          /* Terminal id */
                         CMGR_INVALID_HANDLE,    /* Session id */
                         NULL );                 /* pData */
            }
#endif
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
void cmEventCb ( CMGREVT eEvt, BOS_UINT32 uApp, BOS_UINT32 uUsr, BOS_UINT32 uLine, void *pData )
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

         CCTKCDRINFO *pCdr = (CCTKCDRINFO *) pData;
         memset( &tmpStats, 0, sizeof(VOICE_CALL_STATS_BLK) );
         tmpStats.incomingCallsReceived = pCdr->cctkStats.incomingCalls;
         tmpStats.incomingCallsAnswered = pCdr->cctkStats.incomingAnsweredCalls;
         tmpStats.incomingCallsConnected = pCdr->cctkStats.incomingConnectedCalls;
         tmpStats.incomingCallsFailed = pCdr->cctkStats.incomingFailedCalls;
         tmpStats.incomingCallsDropped = pCdr->cctkStats.incomingDroppedCalls;
         tmpStats.outgoingCallsAttempted = pCdr->cctkStats.outgoingCalls;
         tmpStats.outgoingCallsAnswered = pCdr->cctkStats.outgoingAnsweredCalls;
         tmpStats.outgoingCallsConnected = pCdr->cctkStats.outgoingConnectedCalls;
         tmpStats.outgoingCallsFailed = pCdr->cctkStats.outgoingFailedCalls;
         tmpStats.outgoingCallsDropped = pCdr->cctkStats.outgoingDroppedCalls;

         /* In the context of a CDR event, uUsr is the CCTK user handle */
         dispUpdateCdrStats( uLine, tmpStats );
      }
      break;

      case eCMGREVT_LINE_ACTIVE:
      case eCMGREVT_LINE_INACTIVE:
      case eCMGREVT_ONHOOK:
      case eCMGREVT_MWI_ON:
      case eCMGREVT_MWI_OFF:
      break;

      case eCMGREVT_OFFHOOK:
      {
         setEndptGains( dispMapTermNumToEndptId( uUsr ) );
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
      {
         dispSetLineStatus( uLine, MDMVS_DISABLED );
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
      {
         ;
      }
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
         CMINTFLOG_INFO(( "Line [%X] has [%X/%X] active calls", uLine, pStatus->uNumActiveCalls, pStatus->uMaxActiveCalls ));

         if ( uLine != CMGR_INVALID_HANDLE
              && 0 == pStatus->uNumActiveCalls )
         {
            dispSetCallStatus( uLine, MDMVS_IDLE );
         }
         else if ( uLine != CMGR_INVALID_HANDLE
              && 0 < pStatus->uNumActiveCalls )
         {
            dispSetCallStatus( uLine, MDMVS_INCALL );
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
   int vpInst, lineInst;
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

      mapEndpointToVPVL( uPhy, &vpInst, &lineInst );
      if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
      {
         CMINTFLOG_ERROR(( "Invalid endpoint %d.", uPhy ));
      }
      parms.op[0] = vpInst;
      parms.op[1] = lineInst;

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
      if( vpInst != CMGR_INVALID_HANDLE && lineInst != CMGR_INVALID_HANDLE )
      {
         /* Acquire Lock */
         voiceCmsAcquireLock();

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
         bRtcpXrEnable = ( atoi( tempObj ) ) ? BOS_TRUE : BOS_FALSE;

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

      eptCnxParam->localSsrc = 0; /* Custom SSRC value - not needed by the endpoint currently unless we want to use a custom value. */

      /* ## 8 - ECAN config ## */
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
                  CMINTFLOG_INFO(( "no suport for multiple codecs - using default" ));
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
** PARAMETERS: traceGroupStr  - the string representation of event/signal/item id.
**
**
** RETURNS:    item Id, CMGR_INVALID_HANDLE otherwise.
**
** NOTE:       If the selected preferred rate doesn't match the uModeSet,
**             pick the highest supported rate in the mode set
***************************************************************************/
static CODEC_TYPE getAmrPrefRate( BOS_UINT32 uPhy, BOS_BOOL bWideband, BOS_BOOL bOctetAlign, BOS_UINT32 uModeSet )
{
   int i, j;
   int vpInst, lineInst;
   char tempObj[1024] = {0};
   char *pToken = NULL, *pLast = NULL;
   char delim[2] = ",";
   DAL_VOICE_PARMS parms;
   CMAMRMAP* amrModeList = (bWideband ? amrWbModeList : amrNbModeList);
   CODEC_TYPE amrType = CODEC_NULL;

   mapEndpointToVPVL( uPhy, &vpInst, &lineInst );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Invalid endpoint %d.", uPhy ));
   }
   parms.op[0] = vpInst;
   parms.op[1] = lineInst;

   /* Mode set of 0 means all modes are acceptable */
   if(uModeSet == 0)
   {
      uModeSet = (bWideband ? 0x1FF : 0xFF);
   }

   /* First we try to find the preferred rate from our list of codecs and match
    * against the mode set. If it matches, we use that as the codec. */
   memset(tempObj, 0, sizeof(tempObj));

   voiceCmsAcquireLock();
   dalVoice_GetVlCLCodecList( &parms, tempObj, 1024 );
   voiceCmsReleaseLock();

   pToken = strtok_r( tempObj, delim, &pLast );
   while( pToken != NULL )
   {
      BOS_BOOL bMatched = BOS_FALSE;

      if(strstr(pToken, "X_BROADCOM_COM_" ) != NULL)
      {
         pToken = (char*)(pToken + strlen("X_BROADCOM_COM_"));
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
                     if( (1 << amrModeList[j].uMode) & uModeSet)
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
      if(bMatched)
      {
         break;
      }
      pToken = strtok_r( NULL, delim, &pLast );
   }

   /* If the codec didnt' match the mode set, select the highest rate mode in
    * the modeset */
   for( i = 0; amrModeList[i].eCodec != CMGR_INVALID_HANDLE; i++ )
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
** RETURNS:    Preferred redundancy level
**
***************************************************************************/
static int getRedundancyLevel( BOS_UINT32 uPhy )
{
   int vpInst, lineInst;
   char tempObj[1024] = {0};
   DAL_VOICE_PARMS parms;

   mapEndpointToVPVL( uPhy, &vpInst, &lineInst );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Invalid endpoint %d.", uPhy ));
      return 0;
   }
   parms.op[0] = vpInst;
   parms.op[1] = lineInst;

   memset(tempObj, 0, sizeof(tempObj));

   voiceCmsAcquireLock();
   dalVoice_GetRedOptionString(&parms, tempObj, 1024);
   voiceCmsReleaseLock();

   CMINTFLOG_INFO(( "uPhy: %d %s in MDM", uPhy, tempObj ));

   return !strcmp(tempObj, "Disabled") ? 0 : atoi(tempObj);
}
#endif

/*****************************************************************************
**  FUNCTION:   cmCfgInit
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
static void cmCfgInit( CMGRCFGBLK * pCmCfg)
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
**  FUNCTION:   mapEndpointToVPVL
**
**  PURPOSE:    Maps an endpoint id to the first TR104 Voice Line/Voice Profile
**              it encounters
**
**  PARAMETERS: (IN)  ep    - the endpoint
**              (OUT) vp    - pointer to the voice profile id
**              (OUT) line  - pointer to the line id
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void mapEndpointToVPVL( int ep, int* vp, int* line )
{
   BOS_UINT32 uTerminal = dispMapEndptIdToTermNum( ep );
   char tempObj[ MAX_STR ] = {0};
   int i;

   memset( tempObj, 0, MAX_STR * sizeof( char ) );

   /* If this endpoint is not assigned to any terminal, we can't go forward
   ** with mapping.
   */
   if( uTerminal == DISPATCH_INVALID )
   {
      *vp = CMGR_INVALID_HANDLE;
      *line = CMGR_INVALID_HANDLE;
      return;
   }
   else
   {
      snprintf(tempObj, sizeof(tempObj), "%u", (unsigned int)uTerminal);
   }

   dispMapCmUserToVPVL( (char*)&tempObj[0], vp, line, &i );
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
static CFGSIPUSERCFG* cmCfgGetUser( char* pIndex )
{
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, lineInst, ep, cmLine; /* Maps CM<->MDM lines */
   char tempObj[MAX_STR] = {0};
   char* at = NULL; /* Address of the '@' sign */
   unsigned int i;
   CFGSIPCCTKROUTINGTABLE* pRoutingTable = NULL;
   CFGSIPUSERENDPNTMAP*    pCurrentEndpt = NULL;
   CFGSIPUSERENDPNTMAP*    pStartEndpt = NULL;
   CFGSIPUSERCFG* user;

   if( pIndex == NULL || strlen( pIndex ) == 0 )
   {
      return NULL;
   }

   /* Allocate space for the user */
   user = cm_alloc( sizeof( CFGSIPUSERCFG ) );
   if ( user == NULL )
   {
      CMINTFLOG_ERROR(( "Unable to allocate CFGSIPUSERCFG memory, pIndex=[%s]", pIndex ));
      return NULL;
   }

   /* Make a copy of pIndex into index */
   BOS_UINT32 allocIndexSize = strlen(pIndex) + 1;
   char* index = cm_alloc( allocIndexSize );
   if ( index == NULL )
   {
      CMINTFLOG_ERROR(( "Unable to allocate index memory, allocIndexSize=%u", allocIndexSize ));
      cm_free( user );
      return NULL;
   }
   snprintf( index, allocIndexSize, "%s", pIndex );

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
   user->bUserIdFromTempInfo = BOS_FALSE;
   user->Act.bCfgStatus = BOS_TRUE;
   *user->Act.pcAdminStatInfo = '\0'; /* empty string */
   *user->Act.pcOperStatInfo = '\0';
   user->pDomainList->uDomainID = 0;
   *user->pDomainList->pcDomain = '\0';
   snprintf( (char*)user->pcDisplayInfo, MAX_STR, "%s", index );
   snprintf( (char*)user->pcUserId, MAX_STR, "%s", index );
   *user->pcActiveDomain = '\0';

   user->pNext = NULL;

   /* If the index contains an '@', only use what's before it */
   if( strchr( index, '@' ) )
   {
      /* Find the user voice line and profile */
      dispMapCmUserToVPVL( index, &vpInst, &lineInst, &ep );

      at = strchr( index, '@' );
      *at = '\0';
   }
   else
   {
      BOS_UINT32 allocSize = strlen( index ) + 2;
      char* temp = cm_alloc( allocSize );
      snprintf( temp, allocSize, "%s@", index );

      /* Find the user voice line and profile */
      dispMapCmUserToVPVL( temp, &vpInst, &lineInst, &ep );
      cm_free( temp );
   }

   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to locate CCTK user %s in MDM", index ));
      cm_free( index );
      cm_free( user );
      return NULL;
   }
   else
   {
      parms.op[0] = vpInst;
      parms.op[1] = lineInst;

      voiceCmsAcquireLock();
      dalVoice_mapVpInstLineInstToCMAcnt ( vpInst, lineInst, &cmLine );
      voiceCmsReleaseLock();
   }

   user->uIMPUIndex = cmLine;

   pRoutingTable = dispGetRoutingTable();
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

   dispDelRoutingTable(pRoutingTable);

   /* If the index contains an '@', only use what's before it */
   if( strchr( index, '@' ) )
   {
      at = strchr( index, '@' );
      *at = '\0';
   }

   /* Setup default values for the user */
   user->uActiveDomain = cmLine; /* domain ID == endpoint # for now. */

   memset(tempObj, 0, MAX_STR);

   /* Aquire Lock */
   voiceCmsAcquireLock();

   dalVoice_GetVlEnable( &parms, tempObj, MAX_STR );

   if( !atoi( tempObj ) )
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

   memset( tempObj, 0, sizeof(tempObj) );

   dalVoice_GetVlSipURI( &parms, (char*)tempObj, MAX_STR ); /* Extension */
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

   memset(tempObj, 0, MAX_STR);
   dalVoice_GetVlSipAuthUserName( &parms, tempObj, MAX_STR ); /* Authname */
   snprintf( (char*)user->pcPrivId, MAX_STR, "%s", tempObj );

   tempObj[0] = DAL_VOICE_SIP_TRANSPORT_UDP;
   dalVoice_GetSipTransport( &parms, tempObj, MAX_STR );

   if (tempObj[0] == DAL_VOICE_SIP_TRANSPORT_TLS)
   {
      user->bSigSecurity = BOS_TRUE;
   }
   else
   {
      user->bSigSecurity = BOS_FALSE;
   }

   memset(tempObj, 0, MAX_STR);
   dalVoice_GetSipUriForTls( &parms, tempObj, MAX_STR );
   user->bUseSipUriForTls = ( atoi( tempObj ) ) ? BOS_TRUE : BOS_FALSE;

   memset(tempObj, 0, MAX_STR);
   user->credentials.CredType = CFG_SIP_USER_CRED_TYPE_PASSWORD;
   dalVoice_GetVlSipAuthPassword( &parms, tempObj, MAX_STR ); /* Password */
   snprintf( (char*)user->credentials.pCredVal, MAX_STR, "%s", tempObj );

   memset(tempObj, 0, MAX_STR);
   dalVoice_GetSipRegistrarServer( &parms, tempObj, MAX_STR ); /* Sip registrar is used to index with the PCSCF domain */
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

   memset(tempObj, 0, MAX_STR);
   dalVoice_GetVlCLSilenceSuppression( &parms, tempObj, MAX_STR );
   user->eSilSupp = ( atoi( tempObj ) ) ? CFG_SILENCE_SUPP_ON : CFG_SILENCE_SUPP_OFF;

   memset(tempObj, 0, MAX_STR);
   dalVoice_GetSrtpOption( &parms, tempObj, MAX_STR );
   i = 0;
   while (cmSrtpMap[i].dalSrtpPref != tempObj[0] && cmSrtpMap[i].dalSrtpPref != DAL_VOICE_SRTP_MAX)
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

   /* Release Lock */
   voiceCmsReleaseLock();

   user->uInitRegDelay = 0;                                          // No delay
   user->uRegRetryTimerMin = ( 30 * CMGR_MSEC_2_SEC_DIVIDER );       // 30 seconds
   user->uRegRetryTimerMax = ( 300 * CMGR_MSEC_2_SEC_DIVIDER );      // 300 seconds

   user->bMultiUserMode = BOS_FALSE;   /* Default to single-user mode */

   if(at != NULL)
   {
      *at = '@';
   }
   cm_free( index );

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
**  PURPOSE:    Gets the line configuration.
**
**  PARAMETERS: Nothing.
**
**  RETURNS:    Nothing.
**
**  NOTE:       Nothing.
**
******************************************************************************/
static CFGEPTLINECFG* cmCfgGetLine( char* index )
{
   CFGEPTLINECFG* line;

   if( index == NULL || strlen( index ) == 0 )
   {
      return NULL;
   }

   line = cm_alloc( sizeof( CFGEPTLINECFG ) );
   BOS_UINT32 uTerminal = atoi(index);

   line->bFaxOnly = BOS_FALSE;
   line->uFaxWaitTime = 10000;
   line->sAnalogAlarmCfgState = CFG_EPT_ANALOG_ALARM_CFG_NONE;
   line->eTermType = ((mapTermNumToTermType( uTerminal ) == TERMTYPE_FXO ) ? CFG_SIP_USER_LINE : CFG_SIP_USER_TERMINAL );
   line->bOverrideCodec = BOS_FALSE;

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
**  PURPOSE:    Gets a Pcscf configuration from MDM indexed by the domain ID
**
**  PARAMETERS: index  - domain name of the user in question.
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
   int vpInst, lineInst; /* Maps CM<->MDM lines */
   char tempObj[MAX_STR] = {0};
   CmsRet ret = CMSRET_SUCCESS;

   if( index == NULL || strlen( index ) == 0 )
   {
      return NULL;
   }

   dispMapCmUserToVPVL( index, &vpInst, &lineInst, &i );

   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to find user %s in MDM", index ));
      return NULL;
   }
   
   parms.op[0] = vpInst;
   parms.op[1] = lineInst;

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

   /* Aquire Lock */
   voiceCmsAcquireLock();

   /* Retrieve the SIP registrar address from MDM */
   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetSipRegistrarServer( &parms, tempObj, sizeof(tempObj) );
   if( strlen( tempObj ) )
   {
      snprintf( (char*)pcscf->pcPCSCFDomain, MAX_STR, "%s", tempObj );
   }

   /* If no registrar is specified or registrar is 0.0.0.0, clear pcPCSCFDomain and PCSCFAddr*/
   if( !strlen( tempObj ) || !strcmp( (char*)pcscf->pcPCSCFDomain, ZERO_IP_ADDRESS ) )
   {
      pcscf->pcPCSCFDomain[0] = '\0';
      bosIpAddrCreateFromStr( ZERO_IP_ADDRESS, &pcscf->PCSCFAddr );
   }

   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetSipRegistrarServerPort( &parms, tempObj, sizeof(tempObj) );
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

   /* Set failover mode to disabled if "Enable Failover" flag is not set.
   */
   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetSipFailoverEnable( &parms, tempObj, sizeof(tempObj) );
   pcscf->bBackupRecovery = ( atoi( tempObj ) ) ? BOS_TRUE : BOS_FALSE;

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

      /* Add Secondary SIP Domain Name.
      */
      if ( pcscf->domainLst.uNum < CFG_MAX_ADDRLST )
      {
         BOS_UINT32 uIdx = pcscf->domainLst.uNum;

         memset(tempObj, 0, sizeof(tempObj));
         dalVoice_GetSipSecDomainName( &parms, tempObj, sizeof(tempObj) );
         if ( pcscf->domainLst.sipDomain[uIdx].pcAddr && strlen( tempObj ) )
         {
            snprintf( (char*)pcscf->domainLst.sipDomain[uIdx].pcAddr, MAX_STR, "%s", tempObj );
         }
         pcscf->domainLst.uNum++;
      }

      /* Add Secondary SIP Proxy.
      */
      if ( pcscf->proxyLst.uNum < CFG_MAX_ADDRLST )
      {
         BOS_UINT32 uIdx = pcscf->proxyLst.uNum;

         memset(tempObj, 0, sizeof(tempObj));
         dalVoice_GetSipSecProxyAddr( &parms, tempObj, sizeof(tempObj) );
         if ( pcscf->proxyLst.sipProxy[uIdx].pcAddr && strcmp( (char*)tempObj, ZERO_IP_ADDRESS ) )
         {
            snprintf( (char*)pcscf->proxyLst.sipProxy[uIdx].pcAddr, MAX_STR, "%s", tempObj );

            memset(tempObj, 0, sizeof(tempObj));
            dalVoice_GetSipSecProxyPort( &parms, tempObj, sizeof(tempObj) );
            pcscf->proxyLst.sipProxy[uIdx].uPort = (BOS_UINT32)atoi( tempObj );
         }
         pcscf->proxyLst.uNum++;
      }

      /* Add Secondary SIP Registrar.
      */
      if ( pcscf->registrarLst.uNum < CFG_MAX_ADDRLST )
      {
         BOS_UINT32 uIdx = pcscf->registrarLst.uNum;

         memset(tempObj, 0, sizeof(tempObj));
         dalVoice_GetSipSecRegistrarAddr( &parms, tempObj, sizeof(tempObj) );
         if ( pcscf->registrarLst.sipRegistrar[uIdx].pcAddr && strcmp( (char*)tempObj, ZERO_IP_ADDRESS ) )
         {
            snprintf( (char*)pcscf->registrarLst.sipRegistrar[uIdx].pcAddr, MAX_STR, "%s", tempObj );

            memset(tempObj, 0, sizeof(tempObj));
            dalVoice_GetSipSecRegistrarPort( &parms, tempObj, sizeof(tempObj) );
            pcscf->registrarLst.sipRegistrar[uIdx].uPort = (BOS_UINT32)atoi( tempObj );
         }
         pcscf->registrarLst.uNum++;
      }

      /* Retrieve Back-To-Primary setting.
      */
      memset(tempObj, 0, sizeof(tempObj));
      dalVoice_GetSipBackToPrimOption( &parms, tempObj, sizeof(tempObj) );
      i = 0;
      while (cmBackToPrimMap[i].dalModePref != tempObj[0] && cmBackToPrimMap[i].dalModePref != DAL_VOICE_BACKTOPRIM_MAX)
      {
         i++;
      }

      if (cmBackToPrimMap[i].dalModePref == DAL_VOICE_BACKTOPRIM_MAX)
      {
         pcscf->uBackToPrimMode = eCCTKBRBACKTOPRIMMODE_DISABLED;
      }
      else
      {
         pcscf->uBackToPrimMode = cmBackToPrimMap[i].cctkModePref;
      }
   }

   /* Get SIP OPTIONS flag
   */
   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetSipOptionsEnable( &parms, tempObj, sizeof(tempObj) );
   pcscf->bSipOptions = ( atoi( tempObj ) ) ? BOS_TRUE : BOS_FALSE;

   /* Get 'application/simservs+xml' feature support flag
   */
   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetSimServsXmlFeatureEnable( &parms, tempObj, sizeof(tempObj) );
   pcscf->bSimServsXml = convertStringToBool(tempObj);

   /* Get register retry value
   */
   memset(tempObj, 0, sizeof(tempObj));
   ret = dalVoice_GetSipRegisterRetryInterval( &parms, tempObj, sizeof(tempObj) );
   pcscf->uRegRetryTmr = ( ( CMSRET_SUCCESS == ret && strnlen( tempObj, sizeof( tempObj ) ) )
                           ? atoi( tempObj ) * CMGR_MSEC_2_SEC_DIVIDER
                           : 0 );

   /* Keep the remaining defaults from failover configuration.
   */
   pcscf->uBaseTimeAllFailed = ( 30 * CMGR_MSEC_2_SEC_DIVIDER );  // 30 seconds
   pcscf->uMaxTime = ( 300 * CMGR_MSEC_2_SEC_DIVIDER );           // 300 seconds
   pcscf->uPrimaryRecoveryTimerMin = 110;                         // 110 seconds
   pcscf->uPrimaryRecoveryTimerMax = 110;                         // 110 seconds
   pcscf->uBaseTimeAllNotFailed = 0;

   /* Set default to UDP */
   memset(tempObj, 0, sizeof(tempObj));
   tempObj[0] = DAL_VOICE_SIP_TRANSPORT_UDP;
   dalVoice_GetSipTransport( &parms, tempObj, sizeof(tempObj) );

   if (tempObj[0] == DAL_VOICE_SIP_TRANSPORT_TLS)
   {
      pcscf->uSigTrans = CFG_SIG_TRANS_TLS | CFG_SIG_TRANS_TCP | CFG_SIG_TRANS_UDP;
   }
   else if (tempObj[0] == DAL_VOICE_SIP_TRANSPORT_TCP)
   {
      pcscf->uSigTrans = CFG_SIG_TRANS_TCP;
   }
   else
   {
      pcscf->uSigTrans = CFG_SIG_TRANS_UDP;
   }

   pcscf->bIgnoreTcpFallBack = BOS_TRUE;

   pcscf->uRegRetryTimerOn403 = 0;
   pcscf->pcscfDiscState = CFG_PCSCF_DISC_FAILURE;
   pcscf->pTargetAddrList = NULL;
   pcscf->tAddrListExpiryTime = 0;
   pcscf->uDiscoveryRetryMin = 0;
   pcscf->uDiscoveryRetryMax = 0;
   pcscf->uDiscoveryRetryNegativeTTL = 0;

   pcscf->uTimerT1 = 500;     /* SIP timer T1. */
   pcscf->uTimerT2 = 3000;    /* SIP timer T2. */
   pcscf->uTimerT4 = 5000;    /* SIP timer T4. */
   pcscf->uTimerB  = 32000;   /* SIP timer B.  */
   pcscf->uTimerD  = 35000;   /* SIP timer D.  */
   pcscf->uTimerF  = 9000;    /* SIP timer F. See RFC3261 for explanation of timer behaviour	*/
   pcscf->uTimerH  = 32000;   /* SIP timer H.  */
   pcscf->uTimerJ  = 32000;   /* SIP timer J.  */

   pcscf->uInviteExpires = 0;

   pcscf->uSubscribeRetry = 20 * CMGR_MSEC_2_SEC_DIVIDER;   /* Subscribe retry timer in ms.
                                                            ** Currently set to 20 seconds, as
                                                            ** this is the default reg retry.
                                                            */
   pcscf->uSubExpTmr = 3600 * CMGR_MSEC_2_SEC_DIVIDER;      // Subscription expiration timer : 3600 seconds

   /* Release Lock */
   voiceCmsReleaseLock();

   return pcscf;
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
static CFGEPTCODECCFG* cmCfgGetCodec( char* user, int ep )
{
   CFGEPTCODECCFG* codec = NULL;
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, lineInst, i; /* Maps CM<->MDM lines */
   char tempObj[1024] = {0};
   char* pToken = NULL, *pLast = NULL;
   char delim[2] = ",";
   BOS_BOOL bAmrWbFound = BOS_FALSE, bAmrNbFound = BOS_FALSE;

   (void)ep; /* Not used */

   if( user == NULL || strlen( user ) == 0 )
   {
      return NULL;
   }

   dispMapCmUserToVPVL( user, &vpInst, &lineInst, &i );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE)
   {
      CMINTFLOG_ERROR(( "Unable to find user %s in MDM", user ));
      return NULL;
   }
   parms.op[0] = vpInst;
   parms.op[1] = lineInst;

   /* Allocate codec configuration block space */
   codec = cm_alloc( sizeof( CFGEPTCODECCFG ) );

   /* SIP PUBLISH is not supported on TR-104v1 */
   codec->pcPubReportAddr = NULL;

   /* Aquire Lock */
   voiceCmsAcquireLock();

   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetVlCLPacketizationPeriod( &parms, tempObj, sizeof(tempObj) );
   codec->sG711PktPeriod = atoi( tempObj );

   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetT38Enable( &parms, tempObj, sizeof(tempObj) );
   codec->bT38Enable = ( atoi( tempObj ) ) ? BOS_TRUE : BOS_FALSE;

   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetV18Enable( &parms, tempObj, sizeof(tempObj) );
   codec->bV152Enable = ( atoi( tempObj ) ) ? BOS_TRUE : BOS_FALSE;

   /* Only enable DTMF relay when using "RFC2833" DTMF relay method */
   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetDTMFMethod( &parms, tempObj, sizeof(tempObj) );
   codec->bDtmfRelayEnabled = ( !strcmp( tempObj, "RFC4733" ) ) ? BOS_TRUE : BOS_FALSE;

   /* Get RTCP-XR configurations */
   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetRtcpXrEnable( &parms, tempObj, MAX_STR );
   codec->bRTCPXRepEnable = ( atoi( tempObj ) ) ? BOS_TRUE : BOS_FALSE;

   /* RTCP-XR config bits:
    * This is used directly in mapMediaInfo().
    */

   /* Set a bunch of parameters statically for now */
   codec->uTelEvtPayloadNum = 101;
   codec->bRTCPUseNextPort = BOS_FALSE;
   codec->uRTCPIntervalMs = 5000;
   codec->bRTCPRandomInt = BOS_FALSE;
   codec->bRTCPEnable = BOS_TRUE;
   codec->bSilenceDisable = BOS_FALSE;

#if CCTKCFG_RED
   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetRedOptionString( &parms, tempObj, sizeof(tempObj) );
   codec->bREDEnable = (!strcmp(tempObj, "Disabled")) ? 0 : 1;
#endif

   /* Get the list of codecs to check AMR config options */
   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetVlCLCodecList( &parms, tempObj, sizeof(tempObj) );

   /* Release Lock */
   voiceCmsReleaseLock();

   /* Get the octet-alignment preference configuration by searching the list of
    * codecs and finding which codec comes first. If not in the list, assume
    * bandwidth efficient */
   pLast = NULL;
   pToken = strtok_r( tempObj, delim, &pLast );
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
   CFGPROVDEVICECFG* device = cm_alloc( sizeof( CFGPROVDEVICECFG ) );
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, lineInst;
   char tempObj[MAX_STR] = {0};
   char mdmSipPort[ MAX_STR ] = "1";
   BOS_IP_ADDRESS bosIp;
   BOS_UINT16 rtpMinPort, rtpMaxPort;
   char dnsPriAddr[CMS_IPADDR_LENGTH] = "";
   char dnsSecAddr[CMS_IPADDR_LENGTH] = "";
   BOS_BOOL toTagMatching = BOS_TRUE;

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

   /* Aquire Lock */
   voiceCmsAcquireLock();

   /* We only support a single bound ipaddr at at time for our entire *
    * implementation therefore just get it from the first voice profile */
   dalVoice_mapSpNumToVpInst( 0, &vpInst );
   parms.op[0] = vpInst;
   parms.op[1] = 0;

   /* Get local IP address */
   memset( tempObj, 0, sizeof(tempObj) );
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

   /* Release Lock */
   voiceCmsReleaseLock();

   snprintf( (char*)device->pcFQDN, MAX_STR, "%s", ZERO_IP_ADDRESS ); /* Pass a dummy FQDN */
   snprintf( (char*)device->pMAC, MAX_STR, "%s", "\x00\xE0\x4C\x03\x1C\xD2" ); /* Pass some dummy MAC - not used in RFC3261 Profile */
   device->bDevEnabled = BOS_TRUE;

   /* Initialize location info */
   memset( &device->locInfo, 0, sizeof(CFGSIPLOCATIONINFO) );
   device->locType = CFG_PROV_LOC_INFO_PREF_UNKNOWN;
   device->sNtpTimeAdj = 0;

   /* Aquire Lock */
   voiceCmsAcquireLock();

   /* We only support a single user agent port at at time for our entire *
    * implementation therefore just get it from the first voice profile */
   dalVoice_mapSpNumToVpInst( 0, &vpInst );
   dalVoice_mapAcntNumToLineInst( vpInst, 0, &lineInst );
   parms.op[0] = vpInst;
   parms.op[1] = lineInst;

   /* Grab the SIP port from MDM */
   dalVoice_GetSipUserAgentPort( &parms, mdmSipPort, sizeof(mdmSipPort) );
   device->uSIPRecvPort = (BOS_UINT32)atoi(mdmSipPort);

   dalVoice_GetRtpLocalPortMin(&parms, tempObj, sizeof(tempObj));
   rtpMinPort = atoi(tempObj);
   dalVoice_GetRtpLocalPortMax(&parms, tempObj, sizeof(tempObj));
   rtpMaxPort = atoi(tempObj);

   /* Get IMS mode */
   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetSipMode( &parms, tempObj, sizeof(tempObj) );
   if( strlen( tempObj ) && !strcmp( tempObj, MDMVS_IMS ) )
   {
      device->bImsMode = BOS_TRUE;
   }

   /* Get toTag */
   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetSipToTagMatching( &parms, tempObj, sizeof(tempObj) );
   toTagMatching = ( atoi( tempObj ) ) ? BOS_TRUE : BOS_FALSE;

   /* Get privacy */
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

   device->bPktcblMode = BOS_FALSE;       // PacketCable mode
   device->bSdpAnswerIn180 = BOS_FALSE;   // SDP answer in 180 response
   device->bPauUsrSwap = BOS_FALSE;       // Do not swap the user with P-Associated-URI user
   device->bNoToneOutOfSrv = BOS_TRUE;    // No tone when out of service
   device->bDisableKeepAlive = BOS_FALSE; // Disable keep-alive
   device->uKeepAliveMaxInterval = 0;
   device->uKeepAliveFailureThreshold = 0;
   device->pcDevSesIdent[0] = '\0';
   snprintf( (char*)device->pcDevSesIdent, MAX_STR, "CMGR_20_DSL_CLIENT" );
   device->bOperNokIffNoTgtsAvail = BOS_FALSE;
   device->bIncludeNetworkInfo = BOS_FALSE;
   device->pcNetworkInfo = NULL;
   device->bEarlyMedia = BOS_FALSE;
   device->bRemove100rel = BOS_FALSE;

   device->uRtpMinPort  = rtpMinPort;
   device->uRtpMaxPort  = rtpMaxPort;
   device->uRtcpMinPort = rtpMinPort; /* Use the same ports for rtcp */
   device->uRtcpMaxPort = rtpMaxPort;
   device->uT38MinPort  = rtpMinPort; /* Use the same ports for T38 */
   device->uT38MaxPort  = rtpMaxPort;

   /* Session timer settings */
   device->uSessionExpiry = 0;   /* Disabled by default */
   device->uSessionMinimum = 0;

   device->bDisableSubscribe = BOS_FALSE; /* Enable subscriptions by default */
   device->bBargeInEnabled = BOS_FALSE;
   device->bInitRegOn403 = BOS_FALSE;
   device->bFailoverOn503 = BOS_FALSE;

   /* Configure interop and signaling customizations */
   device->uCctkInterop =
         CCTK_INTEROP_REGCONTACTHDR   /* Reduce Contact header checking by default
                                       * to comply with the majority of customer
                                       * environments. */
         | CCTK_INTEROP_REGFVRALLRSP  /* Treat all error responses as timeouts. This
                                       * allows the SIP Stack to retry in case of
                                       * 401, 403, and 407 responses. */
         ;
   if( !toTagMatching )
   {
      /* Disable to-tag matching in CCTK */
      device->uCctkInterop |= CCTK_INTEROP_NO_TOTAGMATCH; /* Enable flag to disable to-tag matching */
   }

   if (device->bImsMode)
   {
      device->uCctkSigBehaveTx =
            CCTK_SIGBEHVTX_NOFQDNINVIA
#if CCTKCFG_PROXY_FAILOVER
            | CCTK_SIGBEHVTX_FAILONREREG
#endif /* CCTKCFG_PROXY_FAILOVER */
            ;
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
      device->uCctkSigBehaveTx =
            CCTK_SIGBEHVTX_NOFQDNINVIA
            ;
      device->uCctkSigBehaveRx =
            CCTK_SIGBEHVRX_NONE
#if CCTKCFG_PROXY_FAILOVER
            | CCTK_SIGBEHVRX_REGONINVTIMEOUT
            | CCTK_SIGBEHVRX_REGONINV4XX
#endif
            ;
   }
   if( device->eSipPrivacy != eCCTKPRIVLVL_NONE )
   {
      device->uCctkSigBehaveTx |= CCTK_SIGBEHVTX_CALLIDNOHOST;
   }

   device->uCctkDisableAllowEvts = 0;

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
   char tempObj[MAX_STR] = {0};
   int vpInst, lineInst;
   int i;

   if( index == NULL || strlen( index ) == 0)
   {
      return NULL;
   }

   /* Allocate basic call block */
   basicCall = cm_alloc( sizeof( CFGSIPBASICCALL ) );

   /* Try to find the matching line in MDM */
   dispMapCmUserToVPVL( index, &vpInst, &lineInst, &i );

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

   /* Set some defaults */
   basicCall->Act.bCfgStatus = BOS_TRUE;
   basicCall->pPermSeqTone1[0] = '\0';
   basicCall->pPermSeqTone2[0] = '\0';
   basicCall->pPermSeqTone3[0] = '\0';
   basicCall->pPermSeqTone4[0] = '\0';
   basicCall->uByeDelay = 500;
   basicCall->uOrigDTTimer = 30000;
   basicCall->uOrigLITimer = 16000;
   basicCall->uLORTimer = 0;
   basicCall->bHfReported = BOS_FALSE;
   basicCall->bEndCallsOnOos = BOS_FALSE;
   basicCall->bHfTermOosCall = BOS_FALSE;
   basicCall->bRestoreOnHoldTimeout = BOS_FALSE;
   basicCall->bInterDigTmrOnRecall = BOS_FALSE;
   basicCall->bRRFlash = BOS_FALSE;

   /* used as offhook warning timer in cmFsmOffHookWarn(). No other uses in CCTK call manager */
   basicCall->uPermSeqTimer1 = 20000;
   basicCall->uPermSeqTimer2 = 0;
   basicCall->uPermSeqTimer3 = 0;
   basicCall->uPermSeqTimer4 = 0;
   basicCall->uTermErrSigTimer = 0;
   basicCall->uNEMDSCPValueSig = 0xFF;
   basicCall->uNEMDSCPValueMedia = 0xFF;
   basicCall->bMapRegEvtRej2Deact = BOS_TRUE;
   basicCall->bIgnoreHfNoFeat = BOS_TRUE;
   basicCall->bIssueNetDisc = BOS_TRUE;
   basicCall->uNetDiscDelay = 0;
   basicCall->uOrigRBKTimer = 240000; /* ringback timeout timer */
   basicCall->bPresetMedSes = BOS_FALSE;
   basicCall->bReportPartialDS = BOS_FALSE;
   basicCall->bNonPktc18x = BOS_FALSE;
   basicCall->bNoBWReject488 = BOS_FALSE;
   basicCall->bNetDiscDelayOnRemCallEnd = BOS_FALSE;
   basicCall->bAllowUnsolRegEvt = BOS_FALSE;
   basicCall->eEarlyMediaPref = CFG_SIP_EARLYMEDIAPREF_PREFER183;

   /* Set provisioned parameters */
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      /* Invalid user i.e corredponding line doesnt exist in MDM - Set default */
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", index ));
      basicCall->bInDialogDtmf = BOS_FALSE;
   }
   else
   {
      /* Valid line exists - Retrieve parameters from MDM */
      parms.op[0] = vpInst;
      parms.op[1] = lineInst;

      /* Acquire Lock */
      voiceCmsAcquireLock();

      /* Enable Reg event subscription for IMS mode.
       * Disable Reg event subscription for RFC3261 mode (by default).
       */
      memset( tempObj, 0, sizeof(tempObj) );
      dalVoice_GetSipMode( &parms, tempObj, sizeof(tempObj) );
      if ( !strcmp( tempObj, MDMVS_IMS ) )
      {
         /* Enable reg event subscription */
         basicCall->bDisableRegEvtSub = BOS_FALSE;
      }
      else
      {
         /* Disable reg event subscription */
         basicCall->bDisableRegEvtSub = BOS_TRUE;
      }

      memset( tempObj, 0, sizeof(tempObj) );
      dalVoice_GetDTMFMethod( &parms, tempObj, MAX_STR );

      if( strlen( tempObj ) && !strcmp( tempObj, "SIPInfo" ) )
      {
         basicCall->bInDialogDtmf = BOS_TRUE;
      }
      else
      {
         basicCall->bInDialogDtmf = BOS_FALSE;
      }
      
      memset( tempObj, 0, sizeof(tempObj) );
      dalVoice_GetEuroFlashEnable( &parms, tempObj, MAX_STR );
      if( !strncmp( tempObj, MDMVS_ON, sizeof(MDMVS_ON) ) )
      {
         basicCall->bRRFlash = BOS_TRUE;
      }

      memset( tempObj, 0, sizeof(tempObj) );
      dalVoice_GetSipDSCPMark( &parms, tempObj, MAX_STR );
      if( strlen( tempObj ) )
      {
         /* Left Shift DSCP value by 2 since callmanager needs complete *
          * TOS byte, while MDM only stores DSCP field ( 6 bits )      */
         basicCall->uNEMDSCPValueSig = ( atoi(tempObj) << 2 );
      }

      memset( tempObj, 0, sizeof(tempObj) );
      dalVoice_GetRtpDSCPMark( &parms, tempObj, MAX_STR );
      if( strlen( tempObj ) )
      {
         /* Left Shift DSCP value by 2 since callmanager needs complete *
          * TOS byte, while MDM only stores DSCP field ( 6 bits )      */
         basicCall->uNEMDSCPValueMedia = (atoi(tempObj)<<2);
      }

      memset( tempObj, 0, sizeof(tempObj) );
      dalVoice_GetHookFlashMethod( &parms, tempObj, MAX_STR );
      if( strlen( tempObj ) )
      {
         if ( !strcmp( tempObj, "SIPInfo" ) )
         {
            basicCall->bHfReported = BOS_TRUE;
            snprintf( (char*)basicCall->pcHFMIMEType, MAX_STR, "application/sscc" );
            snprintf( (char*)basicCall->pcHFInfoContent, MAX_STR, "Event=flashhook\r\n" );
         }
      }

      memset( tempObj, 0, sizeof(tempObj) );
      dalVoice_GetHookFlashEnable( &parms, tempObj, MAX_STR );
      if ( 0 == atoi(tempObj) )
      {
         basicCall->bHfDisabled = BOS_TRUE;
      }
      else
      {
         basicCall->bHfDisabled = BOS_FALSE;
      }

      memset( tempObj, 0, sizeof(tempObj) );
      dalVoice_GetDialTonePattern( &parms, tempObj, MAX_STR );
      if ( tempObj[0] != '\0' )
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

      /* Release Lock */
      voiceCmsReleaseLock();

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
   int vpInst, lineInst;
   int i;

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
   dispMapCmUserToVPVL( index, &vpInst, &lineInst, &i );

   /* Set provisioned parameters */
   if ( vpInst == CMGR_INVALID_HANDLE ||
        lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Cannot get call feature, vpInst=0x%08x, lineInst=0x%08x",
         vpInst, lineInst ));
      return BOS_STATUS_ERR;
   }
   else
   {
      /* Acquire Lock */
      voiceCmsAcquireLock();

      parms.op[0] = vpInst;

      /* Calling feature parameters */
      parms.op[1] = lineInst;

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
      if ( basicCall->bHfDisabled )
      {
         snprintf( szObj, sizeof(szObj), "%s", MDMVS_NO );
      }
      else
      {
         snprintf( szObj, sizeof(szObj), "%s", MDMVS_YES );
      }
      dalVoice_SetHookFlashEnable( &parms, szObj );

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
   int vpInst, lineInst, ep;

   if( user == NULL || strlen( user ) == 0 )
   {
      return NULL;
   }

   dispMapCmUserToVPVL( user, &vpInst, &lineInst, &ep );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }

   /* Allocate no-answer configuration */
   noAns = cm_alloc( sizeof( CFGSIPNOANS ) );

   noAns->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   noAns->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* Enable configuration */
   noAns->Act.bCfgStatus = BOS_TRUE;
   /* Setup no answer timeout */
   noAns->uTODuration = 20000; /* 20 seconds */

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
   int vpInst, lineInst, ep;

   if( user == NULL || strlen( user ) == 0 )
   {
      return NULL;
   }

   dispMapCmUserToVPVL( user, &vpInst, &lineInst, &ep );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }

   /* Allocate call hold configuration */
   callHold = cm_alloc( sizeof( CFGSIPCALLHOLD ) );

   callHold->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   callHold->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* Enable configuration */
   callHold->Act.bCfgStatus = BOS_TRUE;

   /* Nothing else to set here */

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
   int vpInst, lineInst, ep;

   if( user == NULL || strlen( user ) == 0 )
   {
      return NULL;
   }

   dispMapCmUserToVPVL( user, &vpInst, &lineInst, &ep );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }

   /* Allocate held media configuration */
   heldMedia = cm_alloc( sizeof( CFGSIPHELDMEDIA ) );

   heldMedia->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   heldMedia->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* Enable configuration */
   heldMedia->Act.bCfgStatus = BOS_TRUE;
   heldMedia->bHeldMediaEnabled = BOS_FALSE;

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
static CFGEPTCODECLIST* cmCfgGetCodecList( char* user, int ep )
{
   CFGEPTCODECLIST* codecList = NULL;
   CFGEPTCODECLIST* codecListHead = NULL;
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   char tempObj[MAX_STR] = {0};
   int vpInst, lineInst, i;
   char  delim[2] = ",";
   char *pToken = NULL, *pLast = NULL, *pPrefix = NULL;;
   char  tempBuf[MAX_STR];

#if FORCE_PCMUA_IN_CODECLIST
   BOS_BOOL bPcmuInList = BOS_FALSE;
   BOS_BOOL bPcmaInList = BOS_FALSE;
#endif /* FORCE_PCMUA_IN_CODECLIST */

   (void)ep; /* Not used */

   if( user == NULL || strlen( user ) == 0 )
   {
      return NULL;
   }

   dispMapCmUserToVPVL( user, &vpInst, &lineInst, &i );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to find user %s.", user ));
      return NULL;
   }
   parms.op[0] = vpInst;
   parms.op[1] = lineInst;

   /* Acquire Lock */
   voiceCmsAcquireLock();

   memset( tempObj, 0, MAX_STR );
   dalVoice_GetVlCLCodecList( &parms, tempObj, MAX_STR );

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
   int vpInst, lineInst, ep;
   char tempObj[MAX_STR] = {0};

   if( user == NULL || strlen( user ) == 0 )
   {
      return NULL;
   }

   dispMapCmUserToVPVL( user, &vpInst, &lineInst, &ep );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }

   /* Allocate call fwd configuration */
   callWait = cm_alloc( sizeof( CFGSIPCALLWAIT ) );

   callWait->Act.pcAdminStatInfo = cm_alloc( sizeof( BOS_UINT8 ) * MAX_STR );
   callWait->Act.pcOperStatInfo = cm_alloc( sizeof( BOS_UINT8 ) * MAX_STR );

   /* Setup call fwd configuration */
   callWait->bNoCallWaitTO = BOS_TRUE; /* Don't timeout on callwaiting if unanswered */

   callWait->bCallWaitCancel = BOS_FALSE;
   callWait->uCallWaitDisconnectTiming = 0;

   /* Enable callwaiting tracking by CMGR */
   callWait->bNoCallWaitTracking = BOS_FALSE;

   callWait->Act.bCfgStatus = BOS_FALSE;

   /* FXO should never enable callwaiting since it can't allow for
   ** multiple simultaneous calls.
   */
   if( mapTermNumToTermType( atoi( user ) ) != TERMTYPE_FXO )
   {
      parms.op[0] = vpInst;
      parms.op[1] = lineInst;

      /* Acquire lock */
      voiceCmsAcquireLock();

      memset( tempObj, 0, sizeof(tempObj) );
      dalVoice_GetVlCFCallWaiting( &parms, tempObj, MAX_STR );

      /* Release lock */
      voiceCmsReleaseLock();

      if( atoi( tempObj ) )
      {
         callWait->Act.bCfgStatus = BOS_TRUE;
      }
   }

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
   int vpInst, lineInst, ep;
   char tempObj[MAX_STR] = {0};

   dispMapCmUserToVPVL( user, &vpInst, &lineInst, &ep );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to locate user %s", (user == NULL) ? "(null)" : user ));
      return BOS_STATUS_ERR;
   }
   parms.op[0] = vpInst;
   parms.op[1] = lineInst;

   memset(tempObj, 0, sizeof(tempObj));
   if( callWait->Act.bCfgStatus )
   {
      snprintf( tempObj, sizeof(tempObj), "on" );
   }
   else
   {
      snprintf( tempObj, sizeof(tempObj), "off" );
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
   int vpInst, lineInst, ep;
   char tempObj[MAX_STR] = {0};

   if( user == NULL || strlen( user ) == 0 )
   {
      return NULL;
   }

   dispMapCmUserToVPVL( user, &vpInst, &lineInst, &ep );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }
   parms.op[0] = vpInst;
   parms.op[1] = lineInst;
   parms.op[2] = DAL_VOICE_FEATURE_CODE_CONFERENCING;

   /* Allocate threewaycall configuration */
   threeWayCall = cm_alloc( sizeof( CFGSIPTHREEWAYCALL ) );

   threeWayCall->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   threeWayCall->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   threeWayCall->pConfUri = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* Acquire lock */
   voiceCmsAcquireLock();

   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetVlCFFeatureEnabled( &parms, tempObj, MAX_STR );
   if( atoi( tempObj ) )
   {
      threeWayCall->Act.bCfgStatus = BOS_TRUE;
   }
   else
   {
      threeWayCall->Act.bCfgStatus = BOS_FALSE;
   }

   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetSipConferencingOption( &parms, tempObj, MAX_STR );
   if (!strcmp(tempObj, MDMVS_REFERSERVER))
   {
      threeWayCall->eConfOption = CFG_SIP_CONFERENCING_REFER_SERVER;
   }
   else if (!strcmp(tempObj, MDMVS_REFERPARTICIPANTS))
   {
      threeWayCall->eConfOption = CFG_SIP_CONFERENCING_REFER_PARTICIPANTS;
   }
   else
   {
      threeWayCall->eConfOption = CFG_SIP_CONFERENCING_LOCAL;
   }

   if ( threeWayCall->eConfOption == CFG_SIP_CONFERENCING_REFER_SERVER || threeWayCall->eConfOption == CFG_SIP_CONFERENCING_REFER_PARTICIPANTS )
   {
      memset( tempObj, 0, sizeof(tempObj) );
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
   int vpInst, lineInst, ep;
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

   dispMapCmUserToVPVL( user, &vpInst, &lineInst, &ep );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return BOS_STATUS_ERR;
   }

   parms.op[0] = vpInst;
   parms.op[1] = lineInst;
   parms.op[2] = DAL_VOICE_FEATURE_CODE_CONFERENCING;

   memset(tempObj, 0, sizeof(tempObj));
   if( confCall->Act.bCfgStatus )
   {
      snprintf( tempObj, sizeof(tempObj), "1" );
   }
   else
   {
      snprintf( tempObj, sizeof(tempObj), "0" );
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
   int vpInst, lineInst, ep;
   char tempObj[MAX_STR] = {0};

   if( user == NULL || strlen( user ) == 0 )
   {
      return NULL;
   }

   dispMapCmUserToVPVL( user, &vpInst, &lineInst, &ep );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }
   parms.op[0] = vpInst;
   parms.op[1] = lineInst;
   parms.op[2] = DAL_VOICE_FEATURE_CODE_TRANSFER;

   /* Allocate call transfer configuration */
   callTransfer = cm_alloc( sizeof( CFGSIPCALLXFER ) );

   callTransfer->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   callTransfer->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* Acquire lock */
   voiceCmsAcquireLock();

   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetVlCFFeatureEnabled( &parms, tempObj, MAX_STR );

   if( atoi( tempObj ) )
   {
      callTransfer->Act.bCfgStatus = BOS_TRUE;
   }
   else
   {
      callTransfer->Act.bCfgStatus = BOS_FALSE;
   }

   callTransfer->uNotifyTO = 10000; /* Notify Timeout */
   callTransfer->bEndOnNotify = BOS_TRUE;   // End call transfer on notify
   callTransfer->bInDialogRefer = BOS_TRUE;
   callTransfer->bIncomingOnly = BOS_FALSE;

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
   int vpInst, lineInst, ep;
   char tempObj[MAX_STR] = {0};

   if( user == NULL || strlen( user ) == 0 )
   {
      return NULL;
   }

   dispMapCmUserToVPVL( user, &vpInst, &lineInst, &ep );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }
   parms.op[0] = vpInst;
   parms.op[1] = lineInst;
   parms.op[2] = DAL_VOICE_FEATURE_CODE_CALL_BARRING;

   /* Allocate barring configuration */
   callBarring = cm_alloc( sizeof( CFGSIPCALLBARR ) );

   callBarring->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   callBarring->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   callBarring->pcBarringPIN = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* Acquire lock */
   voiceCmsAcquireLock();

   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetVlCFFeatureEnabled( &parms, tempObj, MAX_STR );

   if( atoi( tempObj ) )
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
   memset( tempObj, 0, sizeof(tempObj) );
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
   int vpInst, lineInst, ep;

   if( callBarring == NULL )
   {
      CMINTFLOG_ERROR(( "Null parameter." ));
      return BOS_STATUS_ERR;
   }

   dispMapCmUserToVPVL( user, &vpInst, &lineInst, &ep );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return BOS_STATUS_ERR;
   }
   parms.op[0] = vpInst;
   parms.op[1] = lineInst;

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
   int vpInst, lineInst, ep;
   char tempObj[MAX_STR] = {0};

   if( user == NULL || strlen( user ) == 0 )
   {
      return NULL;
   }

   dispMapCmUserToVPVL( user, &vpInst, &lineInst, &ep );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }
   parms.op[0] = vpInst;
   parms.op[1] = lineInst;
   parms.op[2] = DAL_VOICE_FEATURE_CODE_CALLRETURN;

   /* Allocate call return configuration */
   callReturn = cm_alloc( sizeof( CFGSIPAUTOCALL ) );

   callReturn->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   callReturn->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   callReturn->uTimer = 0;
   callReturn->uSpRingDuration = 0;
   callReturn->uMaxSubSend = 0;
   callReturn->uMaxSubRec = 0;

   /* Acquire lock */
   voiceCmsAcquireLock();

   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetVlCFFeatureEnabled( &parms, tempObj, MAX_STR );

   if( atoi( tempObj ) )
   {
      callReturn->Act.bCfgStatus = BOS_TRUE;
   }
   else
   {
      callReturn->Act.bCfgStatus = BOS_FALSE;
   }

   /* Release lock */
   voiceCmsReleaseLock();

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
   int vpInst, lineInst, ep;
   char tempObj[MAX_STR] = {0};

   if( user == NULL || strlen( user ) == 0 )
   {
      return NULL;
   }

   dispMapCmUserToVPVL( user, &vpInst, &lineInst, &ep );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }
   parms.op[0] = vpInst;
   parms.op[1] = lineInst;
   parms.op[2] = DAL_VOICE_FEATURE_CODE_CALLREDIAL;

   /* Allocate call redial configuration */
   callRedial = cm_alloc( sizeof( CFGSIPAUTOCALL ) );

   callRedial->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   callRedial->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   callRedial->uTimer = 0;
   callRedial->uSpRingDuration = 0;
   callRedial->uMaxSubSend = 0;
   callRedial->uMaxSubRec = 0;

   /* Acquire lock */
   voiceCmsAcquireLock();

   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetVlCFFeatureEnabled( &parms, tempObj, MAX_STR );

   if( atoi( tempObj ) )
   {
      callRedial->Act.bCfgStatus = BOS_TRUE;
   }
   else
   {
      callRedial->Act.bCfgStatus = BOS_FALSE;
   }

   /* Release lock */
   voiceCmsReleaseLock();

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
**  PURPOSE:    Gets the outgoing call id configuration.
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
   int vpInst, lineInst, ep;
   char tempObj[MAX_STR] = {0};

   if( user == NULL || strlen( user ) == 0 )
   {
      return NULL;
   }

   dispMapCmUserToVPVL( user, &vpInst, &lineInst, &ep );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }
   parms.op[0] = vpInst;
   parms.op[1] = lineInst;
   parms.op[2] = DAL_VOICE_FEATURE_CODE_ANON_CALL;

   /* Allocate outgoing call id configuration */
   callIdStatus = cm_alloc( sizeof( CFGSIPCID ) );

   callIdStatus->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   callIdStatus->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* Enable outgoing call ID display configuration */
   callIdStatus->Act.bCfgStatus = BOS_TRUE;
   callIdStatus->sPPS = CFG_SIP_CID_PPS_PUBLIC;

   /* Initialize defaults */
   callIdStatus->bNotCritical = BOS_FALSE;
   callIdStatus->bForcePublic = BOS_FALSE;

   /* Acquire lock */
   voiceCmsAcquireLock();

   memset(tempObj, 0, sizeof(tempObj));
   dalVoice_GetVlCFFeatureEnabled( &parms, tempObj, MAX_STR );

   if( atoi( tempObj ) )
   {
      /* Enable anonymous calling */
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
   int vpInst, lineInst, ep;
   char tempObj[MAX_STR] = {0};

   if( user == NULL || strlen( user ) == 0 )
   {
      return NULL;
   }

   dispMapCmUserToVPVL( user, &vpInst, &lineInst, &ep );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }

   parms.op[0] = vpInst;
   parms.op[1] = lineInst;

   /* Allocate configuration */
   callId = cm_alloc( sizeof( CFGSIPCIDDISPLAY ) );

   callId->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   callId->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   callId->pcDefCountry = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* Set call id configuration */
   callId->Act.bCfgStatus = BOS_TRUE; /* Enable the configuration            */

   memset( tempObj, 0, sizeof( tempObj ) );

   /* Acquire lock */
   voiceCmsAcquireLock();

   dalVoice_GetVlCFCallId( &parms, tempObj, MAX_STR );
   if ( atoi( tempObj ) )
   {
      callId->bCNDActStat = BOS_TRUE;    /* Enable call number display       */
   }
   else
   {
      callId->bCNDActStat = BOS_FALSE;   /* Disable call number display      */
   }

   memset( tempObj, 0, sizeof( tempObj ) );
   dalVoice_GetVlCFCallIdName( &parms, tempObj, MAX_STR );
   if ( atoi( tempObj ) )
   {
      callId->bCNAMDActStat = BOS_TRUE;  /* Enable call name display         */
   }
   else
   {
      callId->bCNAMDActStat = BOS_FALSE; /* Disable call name display        */
   }

   /* Release lock */
   voiceCmsReleaseLock();

   callId->sTimeAdj = 0;              /* Local call id time adjustment       */
   callId->sDSTTimeAdj = 0;           /* Remote call id time adjustment      */
   callId->bCIDCWBlock = BOS_FALSE;   /* Allow type 2 (call waiting) call id */

   return callId;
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
**  PURPOSE:    Gets the outgoing call id one-time blocking configuration.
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
   int vpInst, lineInst, ep;

   if( user == NULL || strlen( user ) == 0 )
   {
      return NULL;
   }

   dispMapCmUserToVPVL( user, &vpInst, &lineInst, &ep );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }

   /* Allocate outgoing call id one-time blocking configuration */
   callIdBlock = cm_alloc( sizeof( CFGSIPCIDBLOCK ) );

   callIdBlock->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   callIdBlock->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* For the moment, assume the feature is always supported. Adding the TR-104/SNMP
      side configuration may follow for TR-104v1 at a later date 
    */
   callIdBlock->Act.bCfgStatus = BOS_TRUE;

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
**  PURPOSE:    Gets the outgoing call id one-time unblocking configuration.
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
   int vpInst, lineInst, ep;

   if( user == NULL || strlen( user ) == 0 )
   {
      return NULL;
   }

   dispMapCmUserToVPVL( user, &vpInst, &lineInst, &ep );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }

   /* Allocate outgoing call id one-time unblocking configuration */
   callIdUnblock = cm_alloc( sizeof( CFGSIPCIDDEL ) );

   callIdUnblock->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   callIdUnblock->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* For the moment, assume the feature is always supported. Adding the TR-104/SNMP
      side configuration may follow for TR-104v1 at a later date 
    */
   callIdUnblock->Act.bCfgStatus = BOS_TRUE;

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
   int vpInst, lineInst, ep;
   char tempObj[MAX_STR] = {0};

   dispMapCmUserToVPVL( user, &vpInst, &lineInst, &ep );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }
   parms.op[0] = vpInst;
   parms.op[1] = lineInst;
   parms.op[2] = DAL_VOICE_FEATURE_CODE_ANON_REJECT;

   /* Allocate anonymous call rejection configuration */
   callReject = cm_alloc( sizeof( CFGSIPACR ) );

   callReject->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   callReject->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* Acquire lock */
   voiceCmsAcquireLock();

   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetVlCFFeatureEnabled( &parms, tempObj, MAX_STR );

   if( atoi( tempObj ) )
   {
      callReject->Act.bCfgStatus = BOS_TRUE;
   }
   else
   {
      callReject->Act.bCfgStatus = BOS_FALSE;
   }

   callReject->bLocalAcrEnabled = BOS_TRUE;

   /* Release lock */
   voiceCmsReleaseLock();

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
   int vpInst, lineInst, ep;
   char tempObj[MAX_STR] = {0};

   if( user == NULL || strlen( user ) == 0 )
   {
      return NULL;
   }

   dispMapCmUserToVPVL( user, &vpInst, &lineInst, &ep );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }
   parms.op[0] = vpInst;
   parms.op[1] = lineInst;
   parms.op[2] = DAL_VOICE_FEATURE_CODE_DND;

   /* Allocate do not disturb configuration */
   dnd = cm_alloc( sizeof( CFGSIPDND ) );

   dnd->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   dnd->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* Acquire lock */
   voiceCmsAcquireLock();

   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetVlCFFeatureEnabled( &parms, tempObj, MAX_STR );

   if( atoi( tempObj ) )
   {
      dnd->Act.bCfgStatus = BOS_TRUE;
   }
   else
   {
      dnd->Act.bCfgStatus = BOS_FALSE;
   }

   /* Release lock */
   voiceCmsReleaseLock();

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
   int vpInst, lineInst, ep;
   char tempObj[MAX_STR] = {0};

   if( user == NULL || strlen( user ) == 0 )
   {
      return NULL;
   }

   dispMapCmUserToVPVL( user, &vpInst, &lineInst, &ep );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }
   parms.op[0] = vpInst;
   parms.op[1] = lineInst;
   parms.op[2] = DAL_VOICE_FEATURE_CODE_WARM_LINE;

   /* Allocate warm line configuration */
   warmLine = cm_alloc( sizeof( CFGSIPHOTLINE ) );

   warmLine->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   warmLine->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   warmLine->pHotLineUri = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* Set warm-line offhook timer to 5 second */
   warmLine->Act.bCfgStatus = BOS_FALSE; /* Disable configuration by default */
   warmLine->uOffHookTimer = 5000;
   warmLine->bDisableHfFeat = BOS_FALSE;
   warmLine->bStarted = BOS_FALSE;

   /* Acquire lock */
   voiceCmsAcquireLock();

   /* Set warmline uri to local uri */
   memset( tempObj, 0 , sizeof(tempObj) );
   dalVoice_GetVlCFWarmLineNum( &parms, tempObj, MAX_STR );
   snprintf( (char *)warmLine->pHotLineUri, MAX_STR, "%s", tempObj);

   /* Get feature enabled status */
   memset( tempObj, 0 , sizeof(tempObj) );
   dalVoice_GetVlCFFeatureEnabled( &parms, tempObj, MAX_STR );
   if( atoi( tempObj ) )
   {
      warmLine->Act.bCfgStatus = BOS_TRUE;
   }

   /* Get feature started status */
   memset( tempObj, 0 , sizeof(tempObj) );
   dalVoice_GetVlCFFeatureStarted( &parms, tempObj, MAX_STR );
   if( atoi( tempObj ) )
   {
       warmLine->bStarted = BOS_TRUE;
   }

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
   int vpInst, lineInst, ep;
   char tempObj[MAX_TR104_OBJ_SIZE] = {0};

   if( warmLine == NULL )
   {
      CMINTFLOG_ERROR(( "Null parameter." ));
      return BOS_STATUS_ERR;
   }

   dispMapCmUserToVPVL( user, &vpInst, &lineInst, &ep );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return BOS_STATUS_ERR;
   }
   parms.op[0] = vpInst;
   parms.op[1] = lineInst;
   parms.op[2] = DAL_VOICE_FEATURE_CODE_WARM_LINE;

   if ( warmLine->bStarted )
   {
      snprintf( tempObj, sizeof(tempObj), "1" );
   }
   else
   {
      snprintf( tempObj, sizeof(tempObj), "0" );
   }

   /* Acquire lock */
   voiceCmsAcquireLock();

   /* Only set the started flag for now.  Others can be added later. */
   dalVoice_SetVlCFFeatureStarted( &parms, tempObj );

   /* Set feature flag */
   memset( tempObj, 0, sizeof(tempObj) );
   if ( warmLine->Act.bCfgStatus )
   {
      snprintf( tempObj, sizeof(tempObj), "1" );
   }
   else
   {
      snprintf( tempObj, sizeof(tempObj), "0" );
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
   int vpInst, lineInst, ep;
   char tempObj[MAX_STR] = {0};

   if( user == NULL || strlen( user ) == 0 )
   {
      return NULL;
   }

   dispMapCmUserToVPVL( user, &vpInst, &lineInst, &ep );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }

   parms.op[0] = vpInst;
   parms.op[1] = lineInst;

   /* Allocate MWI configuration */
   mwi = cm_alloc( sizeof( CFGSIPMWI ) );

   mwi->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   mwi->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   mwi->pcMwiSrvDomain = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* Acquire lock */
   voiceCmsAcquireLock();

   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetVlCFMWIEnable( &parms, tempObj, MAX_STR );

   if( atoi( tempObj ) )
   {
      mwi->Act.bCfgStatus = BOS_TRUE;
   }
   else
   {
      mwi->Act.bCfgStatus = BOS_FALSE;
   }

   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetVlCFVisualMWI( &parms, tempObj, MAX_STR );

   if( atoi( tempObj ) )
   {
      mwi->bRemoveVMWI = BOS_FALSE;
   }
   else
   {
      mwi->bRemoveVMWI = BOS_TRUE;
   }

   mwi->uSubDuration = 0;
   mwi->bMwiSrvSet = BOS_FALSE;
   mwi->bStutterTone = BOS_FALSE;
   mwi->bNoOffhookMWI = BOS_TRUE;
   mwi->uMWISubRetryTimer = 0;

   /* Release lock */
   voiceCmsReleaseLock();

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
**  FUNCTION:   cmCfgGetBlindMwi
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
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   int vpInst, lineInst, ep;
   char tempObj[MAX_STR] = {0};

   dispMapCmUserToVPVL( user, &vpInst, &lineInst, &ep );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }

   parms.op[0] = vpInst;
   parms.op[1] = lineInst;

   /* Allocate blind MWI configuration */
   bmwi = cm_alloc( sizeof( CFGSIPUNSOLICITEDNOTIFY ) );

   bmwi->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   bmwi->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* Acquire lock */
   voiceCmsAcquireLock();

   memset( tempObj, 0, sizeof(tempObj) );
   dalVoice_GetVlCFMWIEnable( &parms, tempObj, MAX_STR );

   if( atoi( tempObj ) )
   {
      bmwi->Act.bCfgStatus = BOS_TRUE;
   }
   else
   {
      bmwi->Act.bCfgStatus = BOS_FALSE;
   }

   /* Release lock */
   voiceCmsReleaseLock();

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
   int vpInst, lineInst, ep;
   char tempObj[MAX_STR] = {0};
   CmsRet ret = CMSRET_SUCCESS;
   BOS_BOOL bSuccess = BOS_TRUE;

   if( user == NULL || strlen( user ) == 0 || varName == NULL || strlen( varName ) == 0 )
   {
      return NULL;
   }

   dispMapCmUserToVPVL( user, &vpInst, &lineInst, &ep );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to lookup user %s.", user ));
      return NULL;
   }
   parms.op[0] = vpInst;
   parms.op[1] = lineInst;
   parms.op[2] = DAL_VOICE_FEATURE_CODE_WARM_LINE;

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
      memset(tempObj, 0, sizeof(tempObj));
      ret = dalVoice_GetSipOutboundProxy(&parms, tempObj, sizeof(tempObj) );
      if( ret != CMSRET_SUCCESS || !strlen( tempObj ) || !strcmp( tempObj, ZERO_IP_ADDRESS ) )
      {
         /* If outbound proxy is not found, use proxy address */
         memset(tempObj, 0, sizeof(tempObj));
         ret = dalVoice_GetSipProxyServer( &parms, tempObj, sizeof(tempObj) );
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
      memset(tempObj, 0, sizeof(tempObj));
      ret = dalVoice_GetSipProxyServerPort( &parms, tempObj, MAX_STR );
      if( ret != CMSRET_SUCCESS || !strlen( tempObj ) )
      {
         CMINTFLOG_DEBUG(( "Unable to find proxy port for user %s, use \"5060\" instead", user ));
         snprintf( tempObj, sizeof(tempObj), "%s", DEFAULT_SIP_PORT );
      }
   }
#ifdef BUILD_AVS_DEVICE_SDK
   else if(!strcasecmp(varName, DIGITMAP_EXT_AUDIO_PORT))
   {
      memset(tempObj, 0, sizeof(tempObj));
      ret = dalVoice_GetVoiceNoSigPhyInterfaceList( &parms, tempObj, MAX_STR );
      if( ret != CMSRET_SUCCESS || !strlen( tempObj ) )
      {
         CMINTFLOG_DEBUG(( "Unable to find audio port for user %s, use \"5060\" instead", user ));
         snprintf( tempObj, sizeof(tempObj), "%s", DEFAULT_AUDIO_PORT );
      }

      int endptId = atoi(tempObj);
      memset(tempObj, 0, sizeof(tempObj));
      snprintf( tempObj, sizeof(tempObj), "%d", dispMapEndptIdToTermNum ( endptId ) );
   }
#endif /* BUILD_AVS_DEVICE_SDK */
   else
   {
      bSuccess = BOS_FALSE;
      CMINTFLOG_ERROR(( "Unknown external var name [%s] for user %s", varName, user ));
   }
   /* Release Lock */
   voiceCmsReleaseLock();

#ifdef BUILD_AVS_DEVICE_SDK
   CMINTFLOG_DEBUG(( "external var [%s] for user %s is [%s]", varName, user, tempObj ));
#endif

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
   int vpInst;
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

   /* Aquire Lock */
   voiceCmsAcquireLock();

   /* We only support a single bound ipaddr at at time for our entire *
    * implementation therefore just get it from the first voice profile */
   dalVoice_mapSpNumToVpInst( 0, &vpInst );
   parms.op[0] = vpInst;
   parms.op[1] = 0;

   tempObj[0] = DAL_VOICE_SIP_TRANSPORT_UDP;
   dalVoice_GetSipTransport( &parms, tempObj, MAX_STR );

   /* Release Lock */
   voiceCmsReleaseLock();

   if (tempObj[0] == DAL_VOICE_SIP_TRANSPORT_TLS)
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
   int i;
   BOS_BOOL bSuccess = BOS_TRUE;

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
      dispMapCmUserToVPVL( index, &vpInst, &lineInst, &i );
      parms.op[0] = vpInst;
      parms.op[1] = 0;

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
         /* No custom - Retrieve the default digitmap( dialplan ) from MDM */
         else
         {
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

   if( index == NULL || !strlen( index ) )
      return NULL;

   /* Allocate basic call block */
   contact = cm_alloc( sizeof( CFGSIPCONTACT ) );

   /* This function can be fully implemented in the future. */

   return contact;
}

/*****************************************************************************
**  FUNCTION:   cmCfgDelSipContactHdr
**
**  PURPOSE:    Deletes a sip contact header configuration.
**
**  PARAMETERS: ptr  - pointer to the contact cfg object.
**
**  RETURNS:    Nothing.
**
**  NOTE:
**
******************************************************************************/
static void cmCfgDelSipContactHdr( void* ptr )
{
   CFGSIPCONTACT* contact = (CFGSIPCONTACT *)ptr;
   BOS_ASSERT( ptr );

   cm_free( contact );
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
   int vpInst, lineInst, ept;
   DAL_VOICE_PARMS parms;
   char tempObj[MAX_STR] = {0};
   CmsRet  ret = CMSRET_SUCCESS;
 
   CMINTFLOG_DEBUG(( "enter." ));

   /* Init the emergency structure */
   pCfgEService = cm_alloc( sizeof( CFGSIPEMERGE ) );

   /* If the index contains an '@', only use what's before it */
   if( strchr( index, '@' ) )
   {
      /* Find the user voice line and profile */
      dispMapCmUserToVPVL( index, &vpInst, &lineInst, &ept );
   }
   else
   {
      BOS_UINT32 allocSize = strlen( index ) + 2;
      char* temp = cm_alloc( allocSize );
      snprintf( temp, allocSize, "%s@", index );

      /* Find the user voice line and profile */
      dispMapCmUserToVPVL( temp, &vpInst, &lineInst, &ept );
      cm_free( temp );
   }

   if( vpInst != CMGR_INVALID_HANDLE && lineInst != CMGR_INVALID_HANDLE )
   {
        parms.op[0]=vpInst;
        parms.op[1]=lineInst;
   }
   else
   {
      CMINTFLOG_ERROR(( "Unable to map user id %s to instance.", index ));
      return pCfgEService;
   }

   /* Fillout emergency structure */
   pCfgEService->Act.bCfgStatus = BOS_TRUE;
   pCfgEService->Act.pcAdminStatInfo = NULL;
   pCfgEService->Act.pcOperStatInfo = NULL;
   pCfgEService->bDontDiscOnAlarm = BOS_FALSE;  // Don't disconnect on alarm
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
   ret = dalVoice_GetEServiceHowlerDuration ( &parms, tempObj, MAX_STR );
   if( ret == CMSRET_SUCCESS && strlen(tempObj) )
   {
      pCfgEService->uHowlTimer  = atoi(tempObj); /*Howler duration (seconds)*/
      CMINTFLOG_DEBUG(( "Howler timer %d", pCfgEService->uHowlTimer));
   }
   else
   {
      CMINTFLOG_ERROR(( "Unable to lookup howler tone duration." ));
   }

   memset(tempObj, 0, MAX_STR);
   ret = dalVoice_GetEServiceNwHoldDisable ( &parms, tempObj, MAX_STR );
   if( ret == CMSRET_SUCCESS && strlen(tempObj) )
   {
      pCfgEService->bNwHoldDisable = (!cmsUtl_strcmp( tempObj, MDMVS_YES )) ? BOS_TRUE : BOS_FALSE;
   }
   else
   {
      CMINTFLOG_ERROR(( "Unable to lookup NwHoldDisable." ));
   }

   memset(tempObj, 0, MAX_STR);
   ret = dalVoice_GetEServiceNwHoldBypass ( &parms, tempObj, MAX_STR );
   if( ret == CMSRET_SUCCESS && strlen(tempObj) )
   {
      pCfgEService->bNwHoldBypassChk = (!cmsUtl_strcmp( tempObj, MDMVS_YES )) ? BOS_TRUE : BOS_FALSE;
   }
   else
   {
      CMINTFLOG_ERROR(( "Unable to lookup NwHoldBypassChk." ));
   }

   memset(tempObj, 0, MAX_STR);
   ret = dalVoice_GetEServiceAllow3WayCall ( &parms, tempObj, MAX_STR );
   if( ret == CMSRET_SUCCESS && strlen(tempObj) )
   {
      pCfgEService->bEstab3WC = (!cmsUtl_strcmp( tempObj, MDMVS_YES )) ?  BOS_TRUE : BOS_FALSE;
   }
   else
   {
      CMINTFLOG_ERROR(( "Unable to lookup 3waycall." ));
   }

   memset(tempObj, 0, MAX_STR);
   ret = dalVoice_GetEServiceNoLocInfo ( &parms, tempObj, MAX_STR );
   if( ret == CMSRET_SUCCESS && strlen(tempObj) )
   {
      pCfgEService->bNoLocInfo = (!cmsUtl_strcmp( tempObj, MDMVS_YES )) ? BOS_TRUE : BOS_FALSE;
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
      pCfgEService->bEndCallAcptIncEmerg = (!cmsUtl_strcmp( tempObj, MDMVS_YES )) ? BOS_TRUE : BOS_FALSE;
   }
   else
   {
      CMINTFLOG_ERROR(( "Unable to lookup end all call." ));
   }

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
   CFGSIPEMERGE* pCfgEService = ptr;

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
   int vpInst, lineInst;
   char tempObj[MAX_STR] = { 0 };
   CmsRet ret;
   int i = 0;

   if( user == NULL || !strlen( user ) )
      return NULL;

   /* Try to find the matching line in MDM */
   dispMapCmUserToVPVL( user, &vpInst, &lineInst, &i );

   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_ERROR(( "Unable to find user %s in MDM", user ));
      return NULL;
   }

   /* Allocate block */
   actStat = cm_alloc( sizeof( CFGSIPACTSTAT ) );
   actStat->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   actStat->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* Configure dal argument */
   parms.op[0] = vpInst;
   parms.op[1] = lineInst;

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

   if( user == NULL || !strlen( user ) )
      return NULL;

   /* Allocate block */
   scf = cm_alloc( sizeof( CFGSIPSCF ) );
   scf->Act.pcAdminStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );
   scf->Act.pcOperStatInfo = cm_alloc( MAX_STR * sizeof( BOS_UINT8 ) );

   /* Set configuration status
    * NOTE: Set to BOS_FALSE for now.  This function can be fully implemented
    * in the future.
    */
   scf->Act.bCfgStatus = BOS_FALSE;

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

   /* If valid voice profile instance was passed */
   if( vpInst != CMGR_INVALID_HANDLE )
   {
      /* Aquire Lock */
      voiceCmsAcquireLock();

      parms.op[0] = vpInst;
      parms.op[1] = lineInst;

      /* Get PSTN Info */
      if( vrgEndptGetNumFxoEndpoints() > 0 )
      {
         char pstnPhyInterfaceList[ MAX_STR ] = {0};

         /* We only support a single PSTN endpoint, reset parms */
         tempParms.op[0] = 1;
         tempParms.op[1] = 0;
         dalVoice_GetVoiceFxoPhyInterfaceList( &tempParms, pstnPhyInterfaceList, MAX_STR );
         dalVoice_GetPstnDialPlan( &tempParms, pstnDialPlan, MAX_STR );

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

            /* Release Lock */
            voiceCmsReleaseLock();

            /* Map the interface id to a CMGR terminal */
            uPstnInterface = dispMapTermIdToTermNum( uPstnInterface, TERMTYPE_FXO );

            /* Aquire Lock */
            voiceCmsAcquireLock();
         }
      }

      /* Get Call barring data */
      memset( tempObj, 0, sizeof(tempObj) );
      parms.op[2] = DAL_VOICE_FEATURE_CODE_CALL_BARRING;
      dalVoice_GetVlCFFeatureEnabled( &parms, tempObj, MAX_STR );
      if( atoi( tempObj ) )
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
            memset( cbDialPlan, 0, sizeof(cbDialPlan) );
            dalVoice_GetVlCFCallBarringDigitMap( &parms, cbDialPlan, MAX_STR );
         }
      }

      /* Get proxy port */
      memset( tempObj, 0, sizeof(tempObj) );
      dalVoice_GetSipProxyServerPort( &parms, tempObj, MAX_STR );
      snprintf( proxyPort, sizeof(proxyPort), "%s", tempObj );

      tempObj[0] = DAL_VOICE_SIP_TRANSPORT_UDP;
      dalVoice_GetSipTransport( &parms, tempObj, MAX_STR );
      if (tempObj[0] == DAL_VOICE_SIP_TRANSPORT_TLS)
      {
         bTlsEnabled = BOS_TRUE;
      }

      memset( tempObj, 0, sizeof(tempObj) );
      dalVoice_GetSipUriForTls( &parms, tempObj, MAX_STR );
      bUseSipUriForTls = ( atoi( tempObj ) ) ? BOS_TRUE : BOS_FALSE;

      /* Get proxy server */
      memset( tempObj, 0, sizeof(tempObj) );
      dalVoice_GetSipProxyServer( &parms, tempObj, MAX_STR );
      if( !strlen( tempObj ) || !strcmp( tempObj, ZERO_IP_ADDRESS ) )
      {
         proxyDefined = BOS_FALSE;
         /* If proxy is not found, use bound ip address */
         dalVoice_GetBoundIPAddr( &parms, tempObj, MAX_STR );
         if( !strlen( tempObj ) )
         {
            CMINTFLOG_ERROR(( "Unable to get bound IP! Exiting." ));
            voiceCmsReleaseLock();
            return BOS_FALSE;
         }
         /* Strip off the last part of the IP address. */
         char* pTemp = tempObj + strlen(tempObj) - 1;
         char delim = '.';
#if VOICE_IPV6_SUPPORT
         dalVoice_GetIpFamily( &parms, ipFamily, MAX_STR);
         if (!strcmp( ipFamily, MDMVS_IPV6  )  )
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
      /* Release Lock */
      voiceCmsReleaseLock();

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

      dalVoice_GetIpFamily( &parms, ipFamily, MAX_STR);

      /* Release Lock */
      voiceCmsReleaseLock();
      if (!strcmp( ipFamily, MDMVS_IPV6  ) && IS_NOT_FQDN(tempObj) )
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
#ifdef BUILD_AVS_DEVICE_SDK
      COPY_AND_MOVE_FORWARD( curChar, "audioport = &extVarAudioPort\r\n", pDpOut );
#endif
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
#ifdef BUILD_AVS_DEVICE_SDK
      COPY_AND_MOVE_FORWARD( curChar, "   \"##\" : RETURN ( =audioport \":\" )\r\n", pDpOut );
#endif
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
                        for( y = 0; y < x; y++ )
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
   char* dpLinePrintStart = (char*)pDpOut;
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
   int vpInst; /* Maps CM<->MDM lines */
   char mdmSipPort[ MAX_STR ] = "1";

   /* Aquire Lock */
   voiceCmsAcquireLock();
   dalVoice_mapSpNumToVpInst( 0, &vpInst );
   parms.op[0] = vpInst;
   parms.op[1] = 0;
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

#ifdef BUILD_AVS_DEVICE_SDK
   cmgrFwInfo.uPort = 5000; /* hard code for wakeWordEngine */
   cmgrFwInfo.eProt = eCMGRFWPROT_TCP;

   cmFirewallCb( cmgrFwCmd, uUsr, &cmgrFwInfo );
#endif /* BUILD_AVS_DEVICE_SDK */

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
static void setEndptGains( unsigned int uPhy )
{
   DAL_VOICE_PARMS parms; /* Used for dal functions */
   EPCMD_PARMS consoleCmdParams;
   char tempObj[MAX_STR] = {0};
   int vpInst, lineInst;
   CmsRet ret;

   memset(&consoleCmdParams, 0, sizeof(consoleCmdParams));

   mapEndpointToVPVL( uPhy, &vpInst, &lineInst );
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE)
   {
      CMINTFLOG_INFO(( "Couldn't map vp/line for ep (%d), use default", uPhy));
   }
   else
   {
      parms.op[0] = vpInst;
      parms.op[1] = lineInst;

      /* Set RX gain */
      voiceCmsAcquireLock();
      ret = dalVoice_GetVlVPRecieveGain(&parms, tempObj, MAX_STR );
      voiceCmsReleaseLock();
      if( ret == CMSRET_SUCCESS )
      {
         consoleCmdParams.arg[0] = atoi(tempObj);
         CMINTFLOG_DEBUG(( "endpt %d, RX gaindB %d", uPhy, atoi(tempObj) ));
      }
      else
      {
         CMINTFLOG_ERROR(( "Couldn't get egress gain for vp %d line %d, use default", parms.op[0], parms.op[1] ));
      }
   }

   vrgEndptConsoleCmd( (ENDPT_STATE *)&vrgEndptArchive[uPhy], EPCMD_EGRESSGAIN_SET, &consoleCmdParams );

   memset(&consoleCmdParams, 0, sizeof(consoleCmdParams));
   if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE)
   {
      CMINTFLOG_INFO(( "Couldn't map vp/line for ep (%d), use default", uPhy));
   }
   else
   {
      /* Set TX gain */
      voiceCmsAcquireLock();
      ret = dalVoice_GetVlVPTransmitGain(&parms, tempObj, MAX_STR );
      voiceCmsReleaseLock();
      if(ret == CMSRET_SUCCESS)
      {
         consoleCmdParams.arg[0] = atoi(tempObj);
         CMINTFLOG_DEBUG(( "endpt %d, TX gaindB %d", uPhy, atoi(tempObj) ));
      }
      else
      {
         CMINTFLOG_ERROR(( "Couldn't get ingress gain for vp %d line %d, use default", parms.op[0], parms.op[1] ));
      }
   }

   vrgEndptConsoleCmd( (ENDPT_STATE *)&vrgEndptArchive[uPhy], EPCMD_INGRESSGAIN_SET, &consoleCmdParams );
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

   CMINTFLOG_DEBUG(( "endpt[%d] event[%d] pdata[0x%X] length[%d] data[%d]", endptState->lineId , event, pdata, length, data));

   endpt = (endptState != NULL) ? endptState->lineId : CMGR_INVALID_HANDLE;
   if( endpt == CMGR_INVALID_HANDLE )
   {
      CMINTFLOG_INFO(( "No endpoint specified. Ignoring event [%s]", (tempEvent == NULL) ? "(null)" : tempEvent ));
      return;
   }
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
      DAL_VOICE_PARMS parms, tempParms;
      int vpInst, lineInst;
      char tempObj[ MAX_STR ] = {0};
      int i;

      memset( &parms, 0, sizeof( DAL_VOICE_PARMS ) );
      memset( tempObj, 0, sizeof(tempObj) );

      mapEndpointToVPVL( endpt, &vpInst, &lineInst );
      if( vpInst == CMGR_INVALID_HANDLE || lineInst == CMGR_INVALID_HANDLE )
      {
         CMINTFLOG_ERROR(( "Unable to find VPVL for endpoint [%X]", endpt ));
         return;
      }
      parms.op[0] = vpInst;
      parms.op[1] = lineInst;

      /* Acquire lock */
      voiceCmsAcquireLock();

      /* We only support a single PSTN endpoint, reset parms */
      tempParms.op[0] = 1;
      tempParms.op[1] = 0;
      dalVoice_GetPstnRouteRule( &tempParms, tempObj, MAX_STR );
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
               if( strcmp( PSTN_INC_ROUTING_RULE_SELECT_LINE, tempObj ) == 0 )
               {
                  char* pCur;
                  char* pDelim;

                  memset( tempObj, 0, sizeof(tempObj) );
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
                  memset( tempObj, 0, sizeof(tempObj) );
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
               CMINTFLOG_INFO(( "Sending PSTN ONHOOK for terminal [%d], eptId [%u]",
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
         default:
         break;
     }
   }
   else
   {
      CMINTFLOG_INFO(( "Unknown terminal type Line[%d]", endptState->lineId ));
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
         pCmMediaInfo->media.egress.audio.codec[0].uRtcpPort ));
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

   CMINTFLOG_INFO(( "Signature size: (%d)", secHdrSize ));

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

#ifdef  BRCM_OMCI
/*****************************************************************************
* FUNCTION:    omciUpdateRtpStats
*
* PURPOSE:     Update local omci statistics
*
* PARAMETERS:  endpt - endpoint index
*              cdrInfo - pointer to statistics data
*
* RETURNS:     Nothing
*
* NOTE:        The rules used to update these stats are taken from ITU G.988
*              (OMCI).
*****************************************************************************/
static void omciUpdateRtpStats( int endpt, EPZCNXSTATS *stats )
{
   if( !stats )
       return;

   if( endpt>=0 )
   {
       pthread_mutex_lock(&omciLock);
       /* OMCI accumulates statistics over an interval using the Call Stats directly. */

       /* Specification does not qualify "Error": keep clear for now */
       rtpCallStats[endpt].rtpErrors = 0;

       /* CMGR accumulates over all time as required by OMCI */
       rtpCallStats[endpt].packetLoss = stats->lost;

       /* CMGR provides a per-call snapshot, OMCI wants the all-time maximum */   
       rtpCallStats[endpt].maxJitter = stats->jitter;

       /* Tthe following needs to be added to the RTCP Interval */
       rtpCallStats[endpt].maxTimeBetweenRtcpPackets = 0;

       /* OMCI requires continues accumulating over all time */
       rtpCallStats[endpt].bufferOverflows = stats->overRuns;

       /* Same logic for Underflow */
       rtpCallStats[endpt].bufferUnderflows = stats->underRuns;

       pthread_mutex_unlock(&omciLock);
   }
}

/*****************************************************************************
* FUNCTION:    omciGetRtpStats
*
* PURPOSE:     get local omci statistics for endpt
*
* PARAMETERS:  endpt - endpoint index
*              pstats - pointer to statistics data structure
*
* RETURNS:     Nothing
*
* NOTE:        The rules used to update these stats are taken from ITU G.988
*              (OMCI).
*****************************************************************************/
void omciGetRtpStats( int endpt, BCM_OMCI_PM_RTP_COUNTER *pstats )
{

   if( !pstats )
       return;

   if( endpt >= 0 )
   {
       pthread_mutex_lock(&omciLock);

       /* OMCI accumulates statistics over an interval using the Call Stats directly. */

       /* Specification does not qualify "Error": keep clear for now */
       pstats->rtpErrors = rtpCallStats[endpt].rtpErrors;

       /* CMGR accumulates over all time as required by OMCI */
       pstats->packetLoss = rtpCallStats[endpt].packetLoss;

       /* CMGR provides a per-call snapshot, OMCI wants the all-time maximum */   
       pstats->maxJitter = rtpCallStats[endpt].maxJitter;

       /* Tthe following needs to be added to the RTCP Interval */
       pstats->maxTimeBetweenRtcpPackets = 0;

       /* OMCI requires continues accumulating over all time */
       pstats->bufferOverflows = rtpCallStats[endpt].bufferOverflows;

       /* Same logic for Underflow */
       pstats->bufferUnderflows = rtpCallStats[endpt].bufferUnderflows;

       pthread_mutex_unlock(&omciLock);
   }
   else
   {
       memset( pstats, 0, sizeof(BCM_OMCI_PM_RTP_COUNTER));
   }
}
#endif /* BRCM_OMCI */
