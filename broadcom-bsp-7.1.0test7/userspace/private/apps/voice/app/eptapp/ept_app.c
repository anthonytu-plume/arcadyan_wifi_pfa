/****************************************************************************
*
* <:copyright-BRCM:2000:proprietary:voice
* 
*    Copyright (c) 2000 Broadcom 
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
*    Filename: ept_app.c
*
****************************************************************************
*    Description:
*
*     Endpoint Demo Application.
*
****************************************************************************/


/* ---- Include Files ---------------------------------------- */

/* Voice App Includes */
#include <voiceLog.h>
#include <tpProfiles.h>

/* CMS Includes */
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
#include <cms.h>
#include <cms_util.h>
#include <cms_core.h>
#include <cms_msg.h>
#include <cms_log.h>
#include "genutil_bcmstdlib_s.h"
#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */

#include <errno.h>

#include <endpoint_api.h>
#include <signalHandler.h>
#include <voiceLog.h>
#include <ctype.h>
#include <getopt.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/wait.h> // For waitpid()

#include <bosInit.h>
#include <bosIpAddr.h>
#include <rtp.h>

#if TPD_CLI_SUPPORT || PBDT_CLI_SUPPORT
#include <endpt.h>
#include <mltApi.h>
#endif /* TPD_CLI_SUPPORT || PBDT_CLI_SUPPORT */

#include "endptProv.h"
#include "endptCmd.h"
#if defined (BRCM_VOICE_EPTCLI)
#include "bcm_ipc_api.h"
#include "ept_ipc.h"
#include "ept_msg.h"
#endif

#include <voiceCfg.h>

#if BRCM_EPTAPP_ANNOUNCEMENT_SUPPORT
#include <sndapi.h>
#include <vasapi.h>
#endif
#if BRCM_VOICE_RECORDING_SUPPORT
#include "vrs.h"
#endif

/* ---- Public Variables ------------------------------------- */

/* ---- Private Constants and Types -------------------------- */

#define STRTOK_R_MACRO( retVal, arg1, arg2, arg3 ) \
{                                                  \
   retVal = strtok_r( arg1, arg2, arg3 );          \
   if ( retVal == NULL )                           \
   {                                               \
      LOGERROR(("Wrong number of arguments"));     \
      return;                                      \
   }                                               \
}

#define VOICE_PROCESS_ADJUSTED_PRIORITY         (-15)
#define UNKNOWN                                 (-1)
#define SEND                                    0
#define RECV                                    1

#define MAX_NUM_ARG                             5
#define MAX_NUM_CNX                             VOICE_MAX_CNX
#define MAX_NUM_LINEID                          VOICE_MAX_PHYS_ENDPT
#define MAX_LENGTH_IPADDR                       128

#define NUM_CNX_MODE                            8
#define NUM_EPT_SIG                             54
#define NUM_PACK_PERIOD                         5
#define NUM_PAYLOAD_TYPE                        (sizeof(eptappPayloadMap)/sizeof(EPTAPP_PAYLOAD_MAP) - 1)
#define NUM_EPTSIG_ARG                          4
#define NUM_CREATE_CNX_ARG                      2
#define NUM_DELETE_CNX_ARG                      2
#define NUM_MODIFY_CNX_ARG                      2
#define NUM_CAPS_ARG                            1

#define NUM_EPTDECTTEST_ARG                     1
#define NUM_EPTLOGLEVEL_ARG                     1

#define RTP_RANGE_LOWER                         5000
#define RTP_RANGE_UPPER                         6000

#define INDEX_OF_SIGNAL                         2
#define INDEX_OF_SET_PARM                       1


#if BRCM_EPTAPP_ANNOUNCEMENT_SUPPORT
#define NUM_EPTVAS_ARG_OPEN                     4
#define NUM_EPTVAS_ARG                          2
#endif

#if BRCM_VOICE_RECORDING_SUPPORT
#define NUM_EPTVRS_ARG_START                    3
#define NUM_EPTVRS_ARG_STOP                     2
#endif

#ifndef XCFG_G729_SUPPORT
#define XCFG_G729_SUPPORT                       0
#endif

#ifndef XCFG_G728_SUPPORT
#define XCFG_G728_SUPPORT                       0
#endif

#ifndef XCFG_G7231_SUPPORT
#define XCFG_G7231_SUPPORT                      0
#endif

#ifndef XCFG_G726_SUPPORT
#define XCFG_G726_SUPPORT                       0
#endif

#ifndef XCFG_ILBC_SUPPORT
#define XCFG_ILBC_SUPPORT                       0
#endif

#ifndef XCFG_BV32_SUPPORT
#define XCFG_BV32_SUPPORT                       0
#endif

#ifndef XCFG_LPCMWB_SUPPORT
#define XCFG_LPCMWB_SUPPORT                     0
#endif

#ifndef XCFG_CLEAR_CHANNEL_SUPPORT
#define XCFG_CLEAR_CHANNEL_SUPPORT              0
#endif

#ifndef XCFG_LINPCM64_SUPPORT
#define XCFG_LINPCM64_SUPPORT                   0
#endif

#ifndef XCFG_G722_SUPPORT
#define XCFG_G722_SUPPORT                       0
#endif

#ifndef XCFG_GSMAMR_SUPPORT
#define XCFG_GSMAMR_SUPPORT                     0
#endif

#ifndef XCFG_GSMEFR_SUPPORT
#define XCFG_GSMEFR_SUPPORT                     0
#endif

#ifndef XCFG_GSMFR_SUPPORT
#define XCFG_GSMFR_SUPPORT                      0
#endif

#ifndef XCFG_GSMHR_SUPPORT
#define XCFG_GSMHR_SUPPORT                      0
#endif

#ifndef XCFG_AMRWB_SUPPORT
#define XCFG_AMRWB_SUPPORT                      0
#endif

#ifndef XCFG_FAX_SUPPORT
#define XCFG_FAX_SUPPORT                        0
#endif

#ifndef XCFG_RED_SUPPORT
#define XCFG_RED_SUPPORT                        0
#endif

#ifndef XCFG_G711_SUPPORT
#define XCFG_G711_SUPPORT                       0
#endif

#ifndef XCFG_EVS_SUPPORT
#define XCFG_EVS_SUPPORT                        0
#endif

#define NUM_CODEC_TYPE    (sizeof(eptappCodecMap)/sizeof(eptappCodecMap[0]))

/* IP address type */
typedef enum CCIPTYPE
{
   CCIPTYPE_V4,          /* IPv4 */
   CCIPTYPE_V6           /* IPv6 */

} CCIPTYPE;

/* IP address in numerical format */
typedef struct CCIPADDR
{
   CCIPTYPE type;       /* IP address type */
   union
   {
      UINT32 v4;        /* IPv4 (4 bytes), host byte ordering */
      UINT8  v6[16];    /* IPv6 (16 bytes) */
   } addr;
} CCIPADDR;

typedef struct cmd cmd_t;
typedef int (cmd_func_t)(cmd_t* cmd, int argc, char **argv);

/* generic command line argument handler */
struct cmd {
   char *name;
   cmd_func_t *func;
   char *help;
   char *syntax;
};

typedef enum ARGUMENT_TYPE
{
   ARGTYPE_INTEGER,
   ARGTYPE_STRING
} ARGUMENT_TYPE;

ENDPT_STATE      *endptArchive[ VOICE_MAX_PHYS_ENDPT ];

static ENDPT_STATE vrgEndptArchive[ VOICE_MAX_PHYS_ENDPT ];

/* Struct that holds all a connection information */
typedef struct EPTAPP_CNX_INFO
{
   EPZCNXPARAM cnxParameters;   /* cnxParm for vrgEndptCreate/Modify/DeleteConnection function */
   char destIPaddr[MAX_LENGTH_IPADDR]; /* Destination IP addr in dot notation */
   int destPortNum;             /* Destination port number */
   char srcIPaddr[MAX_LENGTH_IPADDR]; /* Source IP addr in dot notation */
   int srcPortNum;              /* Source port number */
   int cnxOn;                   /* Indicates whether a connection is on; 1 = on, 0 = off */
   int lineNum;                 /* Indicates which lineId is being used */
} EPTAPP_CNX_INFO;

/* Declare the eptappCnxInfo array and limit array size to max num of cnx */
static EPTAPP_CNX_INFO eptappCnxInfo[MAX_NUM_CNX];

typedef struct EPTAPP_SIG_MAP
{
   EPSIG eptSignal;
   const char *name;
   const char *value;
   const char *info;
} EPTAPP_SIG_MAP;

static EPTAPP_SIG_MAP eptappSigMap[] =
{
   {EPSIG_BUSY,              "busy",                "<off|on>",                         "busy tone"},
   {EPSIG_CONF,              "conf",                "<off|on>",                         "confirmation tone"},
   {EPSIG_DIAL,              "dial",                "<off|on>",                         "dialtone"},
   {EPSIG_MSGW,              "msgw",                "<off|on>",                         "message writing indicator tone"},
   {EPSIG_OHWARN,            "ohwarn",              "<off|on>",                         "offhook warning tone"},
   {EPSIG_RINGING,           "ringing",             "<off|on>",                         "ringer"},
   {EPSIG_VMWI,              "vmwi",                "<off|on>",                         "visual message waiting indicator"},
   {EPSIG_RING0,             "distRing0",           "<off|on>",                         "distinctive ringing  0"},
   {EPSIG_RING1,             "distRing1",           "<off|on>",                         "distinctive ringing  1"},
   {EPSIG_RING2,             "distRing2",           "<off|on>",                         "distinctive ringing  2"},
   {EPSIG_RING3,             "distRing3",           "<off|on>",                         "distinctive ringing  3"},
   {EPSIG_RING4,             "distRing4",           "<off|on>",                         "distinctive ringing  4"},
   {EPSIG_RING5,             "distRing5",           "<off|on>",                         "distinctive ringing  5"},
   {EPSIG_RING6,             "distRing6",           "<off|on>",                         "distinctive ringing  6"},
   {EPSIG_RING7,             "distRing7",           "<off|on>",                         "distinctive ringing  7"},
   {EPSIG_CALLID_RINGING,    "callIDRing",          "<off|on>",                         "enable/disable ring and CLID"},
   {EPSIG_CALLID_RING0,      "distCallIDRing0",     "<off|on>",                         "enable/disable distinctive ring  0 and CLID"},
   {EPSIG_CALLID_RING1,      "distCallIDRing1",     "<off|on>",                         "enable/disable distinctive ring  1 and CLID"},
   {EPSIG_CALLID_RING2,      "distCallIDRing2",     "<off|on>",                         "enable/disable distinctive ring  2 and CLID"},
   {EPSIG_CALLID_RING3,      "distCallIDRing3",     "<off|on>",                         "enable/disable distinctive ring  3 and CLID"},
   {EPSIG_CALLID_RING4,      "distCallIDRing4",     "<off|on>",                         "enable/disable distinctive ring  4 and CLID"},
   {EPSIG_CALLID_RING5,      "distCallIDRing5",     "<off|on>",                         "enable/disable distinctive ring  5 and CLID"},
   {EPSIG_CALLID_RING6,      "distCallIDRing6",     "<off|on>",                         "enable/disable distinctive ring  6 and CLID"},
   {EPSIG_CALLID_RING7,      "distCallIDRing7",     "<off|on>",                         "enable/disable distinctive ring  7 and CLID"},
   {EPSIG_REORDER,           "reorder",             "<off|on>",                         "reorder tone"},
   {EPSIG_SPLASH,            "splash",              "<off|on>",                         "ring splash tone"},
   {EPSIG_RINGBACK,          "ringBack",            "<off|on>",                         "ring back tone"},
   {EPSIG_STUTTER,           "stutter",             "<off|on>",                         "stutter dialtone"},
   {EPSIG_CALLWT,            "callWT",              "<off|on>",                         "call waiting tone"},
   {EPSIG_CALLW1,            "distCallWT1",         "<off|on>",                         "distinctive call waiting tone 1"},
   {EPSIG_CALLW2,            "distCallWT2",         "<off|on>",                         "distinctive call waiting tone 2"},
   {EPSIG_CALLW3,            "distCallWT3",         "<off|on>",                         "distinctive call waiting tone 3"},
   {EPSIG_CALLW4,            "distCallWT4",         "<off|on>",                         "distinctive call waiting tone 4"},
   {EPSIG_SAS_CAS,           "SASCAS",              "<off|on>",                         "combined SAS/CAS tone for CLASS2"},
   {EPSIG_SAS_CAS1,          "distSASCAS1",         "<off|on>",                         "combined SAS/CAS tone for CLASS2(1)"},
   {EPSIG_SAS_CAS2,          "distSASCAS2",         "<off|on>",                         "combined SAS/CAS tone for CLASS2(2)"},
   {EPSIG_SAS_CAS3,          "distSASCAS3",         "<off|on>",                         "combined SAS/CAS tone for CLASS2(3)"},
   {EPSIG_SAS_CAS4,          "distSASCAS4",         "<off|on>",                         "combined SAS/CAS tone for CLASS2(4)"},
   {EPSIG_DTMF0,             "dtmf0",               "<off|on>",                         "egress DTMF 0"},
   {EPSIG_DTMF1,             "dtmf1",               "<off|on>",                         "egress DTMF 1"},
   {EPSIG_DTMF2,             "dtmf2",               "<off|on>",                         "egress DTMF 2"},
   {EPSIG_DTMF3,             "dtmf3",               "<off|on>",                         "egress DTMF 3"},
   {EPSIG_DTMF4,             "dtmf4",               "<off|on>",                         "egress DTMF 4"},
   {EPSIG_DTMF5,             "dtmf5",               "<off|on>",                         "egress DTMF 5"},
   {EPSIG_DTMF6,             "dtmf6",               "<off|on>",                         "egress DTMF 6"},
   {EPSIG_DTMF7,             "dtmf7",               "<off|on>",                         "egress DTMF 7"},
   {EPSIG_DTMF8,             "dtmf8",               "<off|on>",                         "egress DTMF 8"},
   {EPSIG_DTMF9,             "dtmf9",               "<off|on>",                         "egress DTMF 9"},
   {EPSIG_DTMFA,             "dtmfA",               "<off|on>",                         "egress DTMF A"},
   {EPSIG_DTMFB,             "dtmfB",               "<off|on>",                         "egress DTMF B"},
   {EPSIG_DTMFC,             "dtmfC",               "<off|on>",                         "egress DTMF C"},
   {EPSIG_DTMFD,             "dtmfD",               "<off|on>",                         "egress DTMF D"},
   {EPSIG_CALLID,            "callID",              "callerID string",                  "caller ID msg, time in (MM/DD/HH/MM)"},
   {EPSIG_CALLCARD,          "callCard",            "<off|on>",                         "calling card service tone"},
   {EPSIG_NETBUSY,           "netBusy",             "<off|on>",                         "network busy tone"},

   {EPSIG_PSTNCALLSETUP,     "pstnCallSetup",       "<off|on>",                         "PSTN call setup signal (dials a number)"},
   {EPSIG_PSTNCALLSETUP_CONNECTONLY, "pstnCallSetupConnectOnly", "<off|on>",            "PSTN call setup (connect only - no number dialing)"},
   {EPSIG_OFFHOOK,           "pstnOffhook",         "<off|on>",                         "Offhook on PSTN line"},
   {EPSIG_ANSWER,            "pstnAnswer",          "<off|on>",                         "answer incoming PSTN call"},
   {EPSIG_ADMIN_STATUS,      "admin",               "<off|on>",                         "SLIC admin control"},
   {EPSIG_LAST,              "ERROR",               "ERROR",                            "ERROR"}
};

typedef struct EPTAPP_CODEC_MAP
{
   CODEC_TYPE codecType;
   const char *name;
   const char *info;
} EPTAPP_CODEC_MAP;

static EPTAPP_CODEC_MAP eptappCodecMap[] =
{
   {CODEC_NULL,              "NULL",                "NULL"},
   {CODEC_PCMU,              "PCMU",                "G.711 ulaw"},
   {CODEC_PCMA,              "PCMA",                "G.711 alaw"},
#if XCFG_G726_SUPPORT
   {CODEC_G726_32,           "G726_32",             "G.726 - 32 kbps"},
#endif
#if XCFG_G7231_SUPPORT
   {CODEC_G7231_63,          "G7231_63",            "G.723.1 - 6.3 kbps"},
   {CODEC_G7231A_63,         "G7231A_63",           "G.723.1A - 6.3 kbps"},
#endif
#if XCFG_G729_SUPPORT
   {CODEC_G729A,             "G729A",               "G.729A"},
#endif
#if XCFG_BV32_SUPPORT
   {CODEC_BV32,              "BV32",                "BRCM Broadvoice - 32 kbps"},
#endif
   {CODEC_NTE,               "NTE",                 "Named telephone events"},
#if XCFG_ILBC_SUPPORT
   {CODEC_ILBC_20,           "ILBC_20",             "iLBC - 20 ms frame / 15.2 kbps"},
   {CODEC_ILBC_30,           "ILBC_30",             "iLBC - 30 ms frame / 13.3 kbps"},
#endif
#if XCFG_FAX_SUPPORT
   {CODEC_T38,               "T38",                 "T.38 fax relay"},
#endif
#if XCFG_G722_SUPPORT
   {CODEC_G722_MODE_1,       "G722_MODE_1",         "G.722 Mode 1 - 64 kbps"},
#endif
#if XCFG_GSMAMR_SUPPORT
   {CODEC_GSMAMR_12K,        "GSMAMR_12K",          "GSM AMR codec @ 12.2 kbps"},
   {CODEC_GSMAMR_10K,        "GSMAMR_10K",          "GSM AMR codec @ 10.2 kbps"},
   {CODEC_GSMAMR_795,        "GSMAMR_795",          "GSM AMR codec @ 7.95 kbps"},
   {CODEC_GSMAMR_740,        "GSMAMR_740",          "GSM AMR codec @ 7.4 kbps"},
   {CODEC_GSMAMR_670,        "GSMAMR_670",          "GSM AMR codec @ 6.7 kbps"},
   {CODEC_GSMAMR_590,        "GSMAMR_590",          "GSM AMR codec @ 5.9 kbps"},
   {CODEC_GSMAMR_515,        "GSMAMR_515",          "GSM AMR codec @ 5.15 kbps"},
   {CODEC_GSMAMR_475,        "GSMAMR_475",          "GSM AMR codec @ 4.75 kbps"},
   {CODEC_GSMAMR_OA_12K,     "GSMAMR_OA_12K",       "GSM AMR OA codec @ 12.2 kbps"},
   {CODEC_GSMAMR_OA_10K,     "GSMAMR_OA_10K",       "GSM AMR OA codec @ 10.2 kbps"},
   {CODEC_GSMAMR_OA_795,     "GSMAMR_OA_795",       "GSM AMR OA codec @ 7.95 kbps"},
   {CODEC_GSMAMR_OA_740,     "GSMAMR_OA_740",       "GSM AMR OA codec @ 7.4 kbps"},
   {CODEC_GSMAMR_OA_670,     "GSMAMR_OA_670",       "GSM AMR OA codec @ 6.7 kbps"},
   {CODEC_GSMAMR_OA_590,     "GSMAMR_OA_590",       "GSM AMR OA codec @ 5.9 kbps"},
   {CODEC_GSMAMR_OA_515,     "GSMAMR_OA_515",       "GSM AMR OA codec @ 5.15 kbps"},
   {CODEC_GSMAMR_OA_475,     "GSMAMR_OA_475",       "GSM AMR OA codec @ 4.75 kbps"},
#endif
#if XCFG_GSMEFR_SUPPORT
   {CODEC_GSMEFR,            "GSMEFR",              "GSM EFR codec @ 12.2 kbps"},
#endif
#if XCFG_GSMFR_SUPPORT
   {CODEC_GSMFR,             "GSMFR",               "GSM FR codec @ 13.2 kbps"},
#endif
#if XCFG_GSMHR_SUPPORT
   {CODEC_GSMHR,             "GSMHR",               "GSM HR codec @ 5.6 kbps"},
#endif
#if XCFG_AMRWB_SUPPORT
   {CODEC_AMRWB_66,          "AMRWB_66",            "AMR WB codec @ 6.6 kbps"},
   {CODEC_AMRWB_885,         "AMRWB_885",           "AMR WB codec @ 8.85 kbps"},
   {CODEC_AMRWB_1265,        "AMRWB_1265",          "AMR WB codec @ 12.65 kbps"},
   {CODEC_AMRWB_1425,        "AMRWB_1425",          "AMR WB codec @ 14.25 kbps"},
   {CODEC_AMRWB_1585,        "AMRWB_1585",          "AMR WB codec @ 15.85 kbps"},
   {CODEC_AMRWB_1825,        "AMRWB_1825",          "AMR WB codec @ 18.25 kbps"},
   {CODEC_AMRWB_1985,        "AMRWB_1985",          "AMR WB codec @ 19.85 kbps"},
   {CODEC_AMRWB_2305,        "AMRWB_2305",          "AMR WB codec @ 23.05 kbps"},
   {CODEC_AMRWB_2385,        "AMRWB_2385",          "AMR WB codec @ 23.85 kbps"},
   {CODEC_AMRWB_OA_66,       "AMRWB_OA_66",         "AMR WB OA codec @ 6.6 kbps"},
   {CODEC_AMRWB_OA_885,      "AMRWB_OA_885",        "AMR WB OA codec @ 8.85 kbps"},
   {CODEC_AMRWB_OA_1265,     "AMRWB_OA_1265",       "AMR WB OA codec @ 12.65 kbps"},
   {CODEC_AMRWB_OA_1425,     "AMRWB_OA_1425",       "AMR WB OA codec @ 14.25 kbps"},
   {CODEC_AMRWB_OA_1585,     "AMRWB_OA_1585",       "AMR WB OA codec @ 15.85 kbps"},
   {CODEC_AMRWB_OA_1825,     "AMRWB_OA_1825",       "AMR WB OA codec @ 18.25 kbps"},
   {CODEC_AMRWB_OA_1985,     "AMRWB_OA_1985",       "AMR WB OA codec @ 19.85 kbps"},
   {CODEC_AMRWB_OA_2305,     "AMRWB_OA_2305",       "AMR WB OA codec @ 23.05 kbps"},
   {CODEC_AMRWB_OA_2385,     "AMRWB_OA_2385",       "AMR WB OA codec @ 23.85 kbps"},
#endif
   {CODEC_LINPCM128,         "LINPCM128",           "Narrowband linear PCM"},
   {CODEC_LINPCM256,         "LINPCM256",           "Wideband linear PCM"},
#if XCFG_LINPCM64_SUPPORT
   {CODEC_LINPCM64,          "LINPCM64",            "Linear PCM 64 kbps"},
#endif
#if XCFG_CLEAR_CHANNEL_SUPPORT
   {CODEC_CLEARCHANNEL,      "CLRCHN",              "Clear Channel 64 kbps"},
#endif
#if XCFG_OPUS_SUPPORT
   {CODEC_OPUS_NB_5,         "OPUS_NB_5",           "Opus (nb, 5ms)"},
   {CODEC_OPUS_NB_10,        "OPUS_NB_10",          "Opus (nb, 10ms)"},
   {CODEC_OPUS_NB_20,        "OPUS_NB_20",          "Opus (nb, 20ms)"},
   {CODEC_OPUS_NB_40,        "OPUS_NB_40",          "Opus (nb, 40ms)"},
   {CODEC_OPUS_NB_60,        "OPUS_NB_60",          "Opus (nb, 60ms)"},
   {CODEC_OPUS_WB_5,         "OPUS_WB_5",           "Opus (wb, 5ms)"},
   {CODEC_OPUS_WB_10,        "OPUS_WB_10",          "Opus (wb, 10ms)"},
   {CODEC_OPUS_WB_20,        "OPUS_WB_20",          "Opus (wb, 20ms)"},
   {CODEC_OPUS_WB_40,        "OPUS_WB_40",          "Opus (wb, 40ms)"},
   {CODEC_OPUS_WB_60,        "OPUS_WB_60",          "Opus (wb, 60ms)"},
#endif
#if XCFG_ISAC_SUPPORT
   {CODEC_ISAC_30,           "ISAC_30",             "iSAC (30ms)"},
   {CODEC_ISAC_60,           "ISAC_60",             "iSAC (60ms)"},
#endif
#if XCFG_EVS_SUPPORT
   {CODEC_EVS_2800_NB,       "EVS_2800_NB",         "EVS codec @ 2.8  kbps in NB mode"},
   {CODEC_EVS_7200_NB,       "EVS_7200_NB",         "EVS codec @ 7.2  kbps in NB mode"},
   {CODEC_EVS_8000_NB,       "EVS_8000_NB",         "EVS codec @ 8    kbps in NB mode"},
   {CODEC_EVS_9600_NB,       "EVS_9600_NB",         "EVS codec @ 9.6  kbps in NB mode"},
   {CODEC_EVS_13200_NB,      "EVS_13200_NB",        "EVS codec @ 13.2 kbps in NB mode"},
   {CODEC_EVS_16400_NB,      "EVS_16400_NB",        "EVS codec @ 16.4 kbps in NB mode"},
   {CODEC_EVS_24400_NB,      "EVS_24400_NB",        "EVS codec @ 24.4 kbps in NB mode"},
   {CODEC_EVS_2800_WB,       "EVS_2800_WB",         "EVS codec @ 2.8  kbps in WB mode"},
   {CODEC_EVS_7200_WB,       "EVS_7200_WB",         "EVS codec @ 7.2  kbps in WB mode"},
   {CODEC_EVS_8000_WB,       "EVS_8000_WB",         "EVS codec @ 8    kbps in WB mode"},
   {CODEC_EVS_9600_WB,       "EVS_9600_WB",         "EVS codec @ 9.6  kbps in WB mode"},
   {CODEC_EVS_13200_WB,      "EVS_13200_WB",        "EVS codec @ 13.2 kbps in WB mode"},
   {CODEC_EVS_16400_WB,      "EVS_16400_WB",        "EVS codec @ 16.4 kbps in WB mode"},
   {CODEC_EVS_24400_WB,      "EVS_24400_WB",        "EVS codec @ 24.4 kbps in WB mode"},
   {CODEC_EVS_32000_WB,      "EVS_32000_WB",        "EVS codec @ 32   kbps in WB mode"},
   {CODEC_EVS_48000_WB,      "EVS_48000_WB",        "EVS codec @ 48   kbps in WB mode"},
   {CODEC_EVS_64000_WB,      "EVS_64000_WB",        "EVS codec @ 64   kbps in WB mode"},
   {CODEC_EVS_96000_WB,      "EVS_96000_WB",        "EVS codec @ 96   kbps in WB mode"},
   {CODEC_EVS_128000_WB,     "EVS_128000_WB",       "EVS codec @ 128  kbps in WB mode"},
#endif

   {CODEC_MAX_TYPES,         "MAX_TYPES",           "30"},
   {CODEC_UNKNOWN,           "UNKNOWN",             "UNKNOWN"}
};

typedef struct EPTAPP_CNXMODE_MAP
{
   EPCNXMODE eptCnxMode;
   const char *name;
   const char *info;
} EPTAPP_CNXMODE_MAP;

static EPTAPP_CNXMODE_MAP eptappCnxModeMap[] =
{
   {EPCNXMODE_SNDO,          "sndo",                "send only mode"},
   {EPCNXMODE_RCVO,          "rcvo",                "receive only mode"},
   {EPCNXMODE_SNDRX,         "sndrx",               "send and receive mode"},
   {EPCNXMODE_CONF,          "conf",                "conference mode"},
   {EPCNXMODE_INACT,         "inact",               "inactive mode"},
   {EPCNXMODE_TRANSCODE,     "transcode",           "transcode mode"},
   {EPCNXMODE_MAX,           "ERROR",               "ERROR"}
};

typedef struct EPTAPP_PERIOD_MAP
{
   CODEC_PKT_PERIOD period;
   const char *name;
   const char *info;
} EPTAPP_PERIOD_MAP;

static EPTAPP_PERIOD_MAP eptappPeriodMap[]  =
{
   {CODEC_PTIME_5,           "5",                   "ptime = 5 ms"},
   {CODEC_PTIME_10,          "10",                  "ptime = 10 ms"},
   {CODEC_PTIME_20,          "20",                  "ptime = 20 ms"},
   {CODEC_PTIME_30,          "30",                  "ptime = 30 ms"},
   {CODEC_PTIME_40,          "40",                  "ptime = 40 ms"},
   {CODEC_PTIME_ANY,         "NONE",                "NONE"}
};


typedef struct EPTAPP_PAYLOAD_MAP
{
   RTP_PAYLOAD_TYPE payType;
   const char *name;
   const char *info;
} EPTAPP_PAYLOAD_MAP;

static EPTAPP_PAYLOAD_MAP eptappPayloadMap[] =
{
   {RTP_PAYLOAD_PCMU,        "0",                "G.711 mu-law 64 kbps" },
   {RTP_PAYLOAD_G726_32,     "2",                "G.726-32" },
   {RTP_PAYLOAD_GSM,         "3",                "GSM full rate" },
   {RTP_PAYLOAD_G723,        "4",                "G.723" },
   {RTP_PAYLOAD_PCMA,        "8",                "G.711 A-law 64 kbps" },
   {RTP_PAYLOAD_G722,        "9",                "G.722" },
   {RTP_PAYLOAD_CNA,         "13",               "Comfort noise"},
   {RTP_PAYLOAD_G728,        "15",               "G.728"},
   {RTP_PAYLOAD_G729,        "18",               "G.729"},
   {RTP_PAYLOAD_CN,          "19",               "Comfort noise"},
   {100,                     "100",              "Payload type 100"},
   {101,                     "101",              "Payload type 101"},
   {110,                     "110",              "Payload type 110"},
   {119,                     "119",              "Payload type 119"},
   {120,                     "120",              "Payload type 120"},
   {122,                     "122",              "Payload type 122"},
   {RTP_PAYLOAD_INVALID,     "INVALID",          "INVALID"}
};


#if BRCM_EPTAPP_ANNOUNCEMENT_SUPPORT
/*
** Voice Announcement
*/
typedef struct EPTAPP_VAS_MAP
{
   VAS_CMD eptVas;
   const char *name;
   const char *info;
} EPTAPP_VAS_MAP;

static EPTAPP_VAS_MAP eptappVasMap[] =
{
   {VAS_OPEN,              "open",           "open announcement file"},
   {VAS_PLAY,              "play",           "play announcement"},
   {VAS_PAUSE,             "pause",          "pause announcement"},
   {VAS_RESUME,            "resume",         "resume announcement"},
   {VAS_STOP,              "stop",           "stop announcement"},
   {VAS_CLOSE,             "close",          "close announcement file"},
   {VAS_REPEAT,            "repeat",         "repeat announcement file"},
   {VAS_LAST,              "ERROR",          "ERROR"}
};
#endif

#if BRCM_VOICE_RECORDING_SUPPORT
/*
** Voice Recording
*/
typedef struct EPTAPP_VRS_MAP
{
   VRS_CMD eptVrs;
   const char *name;
   const char *info;
} EPTAPP_VRS_MAP;

static EPTAPP_VRS_MAP eptappVrsMap[] =
{
   {VRS_START,             "start",          "start voice recording"},
   {VRS_STOP,              "stop",           "stop voice recording"},
   {VRS_LAST,              "ERROR",          "ERROR"}
};
#endif

typedef struct EPTAPP_SET_MAP
{
   int (*eptappSetFunc)( char **arg, int cnxId );
   const char *name;
   const char *args;
   const char *info;
   int numArgs;
} EPTAPP_SET_MAP;

typedef struct EPTAPP_ARGULIST_MAP
{
   int value;
   const char *name;
   const char *info;
} EPTAPP_ARGULIST_MAP;

typedef struct EPTAPP_DATA_MODE_MAP
{
   EPDATAMODE mode;
   const char *name;
   const char *info;
} EPTAPP_DATA_MODE_MAP;

typedef struct EPTAPP_VBD_MODE_MAP
{
   EPVBDMODE mode;
   const char *name;
   const char *info;
} EPTAPP_VBD_MODE_MAP;

typedef struct EPTAPP_DTMF_TYPE_MAP
{
   /* RFC2833 support is upgraded to RFC4733, hence this varibale is representing RFC4733 now. */
   EPDTMFRFC2833CONFIG type;
   const char *name;
   const char *info;
} EPTAPP_DTMF_TYPE_MAP;

/* cnxId mappings */
typedef struct CNX_TABLE
{
   int rtp;     /* maps cnxId to rtp handle */
   int endpt;   /* maps cnxId to endpt ID */
} CNX_TABLE;

/* Endpoint type names */
typedef struct EPTAPP_EPTYPE_MAP
{
   EPTYPE epType;
   const char *name;
} EPTAPP_EPTYPE_MAP;

static EPTAPP_EPTYPE_MAP eptypeMap[] =
{
   {EPTYPE_FXS,          "FXS"},
   {EPTYPE_PSTN,         "PSTN"},
   {EPTYPE_DECT,         "DECT"},
   {EPTYPE_NOSIG,        "NOSIG"},
};

/* ---- Private Variables ------------------------------------ */

/* Indicates whether we are executing from the context of the exception handler */
static int exceptionHandlerContext = 0;
#if defined (BRCM_VOICE_EPTCLI)
static bcmIpcMsgQueue_t eptQ;
#endif

ENDPT_STATE endptObjState[MAX_NUM_LINEID];

CNX_TABLE cnxTable[MAX_NUM_CNX];

/* Indicates the number of codecs set for a particular cnx */
int numCodecsSet[2][MAX_NUM_CNX];

static EPTAPP_ARGULIST_MAP eptappOffOnMap[] =
{
   {0,                       "off",                 "(egress) off"},
   {1,                       "on",                  "(egress) on"},
   {2,                       "ioff",                "ingress off"},
   {3,                       "ion",                 "ingress on"},
   {4,                       "boff",                "both off"},
   {5,                       "bon",                 "both on"},
   {0,                       NULL,                  NULL}
};

static EPTAPP_ARGULIST_MAP eptappSilenceMap[] =
{
   {0,                       "off",                 "off"},
   {1,                       "trans",               "transparent"},
   {2,                       "cons",                "conservative"},
   {3,                       "aggr",                "aggressive"},
   {0,                       NULL,                  NULL}
};

static EPTAPP_ARGULIST_MAP eptappCmfrtNoiseMap[] =
{
   {0,                       "off",                 "off"},
   {1,                       "white",               "white noise"},
   {2,                       "hot",                 "hot noise"},
   {3,                       "appCNG",              "Appendix II CNG"},
   {0,                       NULL,                  NULL}
};

static EPTAPP_ARGULIST_MAP eptappPresFaxMap[] =
{
   {0,                        "off",                 "does not preserve fax mode"},
   {1,                       "noswitch",            "does not switch cnx to fax mode if already in fax mode"},
   {0,                       NULL,                  NULL}
};

static EPTAPP_DATA_MODE_MAP eptappDataModeMap[] =
{
   {EPDATAMODE_NONE,         "off",                 "CDIS (Call Discriminator Service) disabled"},
   {EPDATAMODE_VBD,          "VBD",                 "Voice Band Data mode"},
   {EPDATAMODE_T38,          "T38",                 "T38 Fax Relay mode"},
   {EPDATAMODE_NONE,         NULL,                  NULL}
};

static EPTAPP_DTMF_TYPE_MAP eptappDTMFTypeMap[] =
{
   {EPDTMFRFC2833_DISABLED,         "off",            "disabled"},
   {EPDTMFRFC2833_ENABLED,          "on",             "enabled"},
   {EPDTMFRFC2833_SUBTRACT,         "onsub",          "enabled with dtmf tone subtraction feature"},
   {EPDTMFRFC2833_DISABLED,         NULL,             NULL}
};

const char *eptappSendRecvMap[3] = {"Send", "Recv", NULL};
/* ---- Private Function Prototypes -------------------------- */

static int eptapp_start(SINT32 *sShmId, BOS_BOOL bBdkMode);
static void eptapp_stop( void );
static void eptapp_help( char *cmdLine );
static void eptapp_show( char *cmdLine );
static void eptapp_createcnx( char *cmdLine );
static void eptapp_deletecnx( char *cmdLine );
static void eptapp_modifycnx( char *cmdLine );
static void eptapp_eptsig( char *cmdLine );
static void eptapp_set( char *cmdLine );
static void eptapp_loglevel( char *cmdLine );
static void eptapp_caps( char *cmdLine );

#if BRCM_EPTAPP_ANNOUNCEMENT_SUPPORT
static void eptapp_vas( char *cmdLine);
static void dispVasTable();
#endif

#if BRCM_VOICE_RECORDING_SUPPORT
static void eptapp_vrs( char *cmdLine);
static void dispVrsTable();
#endif

static void dispSigTable();
static void dispCnxModeTable();
static void dispCodecTable();
static void dispPeriodTable();
static void dispPayloadTable();
static void dispHelp();
static void dispInfo( char *arg, char *command );
static void showAll();
static void showOne( char *cmdLine );
static void dispCnxParm( int index );
static void dispCaps( EPZCAP *capabilities );
static void dispLine( char* string, char* value );

static int setSignal( EPSIG signal, char* value, int lineId, int cnxId );
static int getCnxID( int rtpHandle );

static int eptappSetCnxDefaults( char **arg, int cnxId );
static int eptappSetRtpDest( char **arg, int cnxId );
static int eptappSetRtpSrc( char **arg, int cnxId );
static int eptappSetMode( char **arg, int cnxId );
static int eptappSetCodec( char **arg, int cnxId );
static int eptappSetPayload( char **arg, int cnxId );
static int eptappSetNumCodecs( char **arg, int cnxId );
static int eptappSetNumPeriods( char **arg, int cnxId );
static int eptappSetPackPeriod( char **arg, int cnxId );
static int eptappSetEcho( char **arg, int cnxId );
static int eptappSetSilence( char **arg, int cnxId );
static int eptappSetCmfrtNoise( char **arg, int cnxId );
static int eptappSetPresFax( char **arg, int cnxId );
static int eptappSetDataMode( char **arg, int cnxId );
static int eptappSetAutoEncoder( char **arg, int cnxId );
static int eptappSetDTMFType( char **arg, int cnxId );
static int eptappSetRTCPIntMs( char **arg, int cnxId );
static int eptappSetLogLevel( char **argv );

static BOOL isLineIdValid( int lineId );
static BOOL isCnxIdValid( int cnxId );

#if defined (BRCM_VOICE_EPTCLI)
static int eptappIpcInit(void);
static int eptappIpcShutdown(void);
#endif

static EPTAPP_SET_MAP eptappSetMap[] =
{
   {eptappSetCnxDefaults,    "defaults",            "<None>",                           "default connection values",                                            0},
   {eptappSetMode,           "mode",                "<mode>",                           "cnx mode",                                                             1},
   {eptappSetCodec,          "codec",               "<send|recv> <cdc1> <cdc2>...",     "list of codecs",                                                       5},
   {eptappSetNumCodecs,      "numCodecs",           "<send|recv> <num>",                "number of codecs",    2},
   {eptappSetPayload,        "payType",             "<send|recv> <paytype> <codecNum>", "payload type for specified codec",                                     3},
   {eptappSetPackPeriod,     "period",              "<send|recv> <period> <codecNum>",  "packetization periods for specified codec",                            3},
   {eptappSetNumPeriods,     "numPeriods",          "<send|recv> <num>",                "number of periods requested",                                          2},
   {eptappSetEcho,           "echo",                "<off|on>",                         "enable/disable ECAN",                                                  1},
   {eptappSetSilence,        "silence",             "<off|trans|cons|aggr>",            "voice activity detector (VAD) settings",                               1},
   {eptappSetCmfrtNoise,     "cmfrtNoise",          "<off|white|hot|appCNG>",           "comfort noise settings",                                               1},
   {eptappSetRtpDest,        "rtpDest",             "<IPaddr> <Port#>",                 "RTP Destination (dest IP addr and port #)",                            2},
   {eptappSetRtpSrc,         "rtpSrc",              "<IPaddr> <Port#>",                 "RTP Source (Local RTCP port is internally set to: RTP port + 1)",      2},
   {eptappSetPresFax,        "presFax",             "<off|noswitch>",                   "preserve fax mode",                                                    1},
   {eptappSetDataMode,       "setDataMode",         "<off|VBD|T38>",                    "data mode for cnx",                                                    1},
   {eptappSetAutoEncoder,    "autoEncoder",         "<off|on>",                         "auto encoder switch setting",                                          1},
   {eptappSetDTMFType,       "DTMFType",            "<off|on|onsub>",                   "RFC4733 DTMF relay - digit relay type",                                1},
   {eptappSetRTCPIntMs,      "rtcpIntMs",           "<rtcp interval in ms>",            "rtcp interval in ms",                                                  1},
   {NULL,                    "NULL",                "ERROR",                            "ERROR",                                                                0}
};



static void cmd_usage( void );
static void changeProcessPriority( int adjustedPriority );
static void signalHandler( int sig, siginfo_t* siginfo, void* notused);
static void processVoiceDiagMsg(VoiceDiagMsgBody *diagMsg);
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
static void processCmsMsg(CmsMsgHeader *msgHdr);
static void registerInterestInEvent(CmsMsgType msgType, UBOOL8 positive, void *msgData, UINT32 msgDataLen);
#endif

void *msgHandle=NULL;

/* ---- Private Functions ------------------------------------ */

void rtpRecvCb( int rtpHandle, void *packet, int length )
{
   EPPACKET egressPacket;

   int cnxId;
   int lineId;

   egressPacket.mediaType = EPMEDIATYPE_RTP;
   egressPacket.packetp = packet;

   cnxId = getCnxID(rtpHandle);
   lineId = cnxTable[cnxId].endpt;

   vrgEndptPacket((ENDPT_STATE*)&endptObjState[lineId], cnxId, &egressPacket, length, 0 );
}

void rtcpRecvCb( int rtpHandle, void *packet, int length )
{
   EPPACKET egressPacket;

   int cnxId;
   int lineId;

   egressPacket.mediaType = EPMEDIATYPE_RTCP;
   egressPacket.packetp = packet;

   cnxId = getCnxID(rtpHandle);
   lineId = cnxTable[cnxId].endpt;

   vrgEndptPacket((ENDPT_STATE*)&endptObjState[lineId], cnxId, &egressPacket, length, 0 );
}

void endptEventCb( ENDPT_STATE *pEndptState, int cnxId, EPEVT event, void *pData, int length, int data)
{
   LOG(("Received Endpoint Event(0x%x)", event));

   switch(event)
   {
#if TPD_CLI_SUPPORT
      case EPEVT_MLT_MEASUREMENT:
      {
         MLT_REPORT *pMltReport = (MLT_REPORT *)pData;
         switch (pMltReport->testCase)
         {
            case MLT_RES:
            {
               LOG(("Tip-Gnd: %dOhm\nRng-Gnd: %dOhm\nTip-Rng: %dOhm",
                    pMltReport->testResult.impedance.tipGnd,
                    pMltReport->testResult.impedance.ringGnd,
                    pMltReport->testResult.impedance.tipRing));
               break;
            }
            case MLT_REN:
            {
               LOG(("REN: %dmREN", pMltReport->testResult.ren));
               break;
            }
            case MLT_FEMF:
            {
               LOG(("Tip (AC): %dmVac\nTip (DC): %dmV\nRng (AC): %dmVac\nRng (DC): %dmV\n",
                    pMltReport->testResult.voltage.tipAc,
                    pMltReport->testResult.voltage.tipDc,
                    pMltReport->testResult.voltage.ringAc,
                    pMltReport->testResult.voltage.ringDc));
               break;
            }
            case MLT_OFFHOOK:
            {
               LOG(("On-hook: %d", pMltReport->testResult.isOnhook));
               break;
            }
            case MLT_SELF_ALL:
            {
               LOG(("Ring: %dmVAC, Loop: %duA, Battery: %dmV, Capacitance: %dnF",
                    pMltReport->testResult.self.ring,
                    pMltReport->testResult.self.loop,
                    pMltReport->testResult.self.battery,
                    pMltReport->testResult.self.cap));
               break;
            }
            default:
            {
               LOG(("Unknown Test %x", pMltReport->testCase));
               break;
            }
         }
         break;
      }
#endif /* TPD_CLI_SUPPORT */
#if PBDT_CLI_SUPPORT
      case EPEVT_DIALTONE:
      {
         LOG(("EPEVT_DIALTONE[%d]", pEndptState->lineId));
         break;
      }
      case EPEVT_DIALTONE_END:
      {
         LOG(("EPEVT_DIALTONE_END[%d]", pEndptState->lineId));
         break;
      }
      case EPEVT_DTMF_LEVEL:
      {
         unsigned int * pPower = (unsigned int *)pData;
         if (pPower)
         {
            LOG(("EPEVT_DTMF_LEVEL[%d] = %u", pEndptState->lineId, *pPower));
         }
         else
         {
            LOG(("EPEVT_DTMF_LEVEL[%d] = NULL", pEndptState->lineId));
         }
         break;
      }
#endif /* PBDT_CLI_SUPPORT */
      default:
      {
         break;
      }
   }
}

void ingressPktRecvCb( ENDPT_STATE *endptState, int cnxId, EPPACKET *epPacketp, int length )
{
   int rtpHandle = cnxTable[cnxId].rtp;

#if BRCM_EPTAPP_ANNOUNCEMENT_SUPPORT
   // VAS cnx only
   if((isCnxIdinUse(cnxId)) >= 0)
      return; 
#endif

   switch( epPacketp->mediaType )
   {
      case EPMEDIATYPE_RTP:
      {
         rtpSend( rtpHandle, epPacketp->packetp, length, 128 );
      }
      break;

      case EPMEDIATYPE_RTCP:
      {
         rtcpSend( rtpHandle, epPacketp->packetp, length );
      }
      break;

      default:
      break;
   }
}

void gwSetEndptArchivePtr( int endptNum, ENDPT_STATE *pEndptState )
{
   endptArchive[ endptNum ] = pEndptState;
}

int main(int argc, char *argv[])
{
   int c;

   /* UNINITIALIZED_SHM_ID */
   SINT32 sShmId = 0;
   BOS_BOOL bBdk = BOS_FALSE;

   while ((c = getopt(argc, argv, "m:n")) != -1)
   {
      switch (c)
      {
         case 'm':
            sShmId = atoi(optarg);
            break;

         case 'n':
            bBdk = BOS_TRUE;
            break;

         default:
            printf("usage: voice [-m num] [-n]\n\tm: Shared memory ID\n\tn: Distributed MDM mode\n");
            cmd_usage();
            exit(-1);
      }
   }

   bosInit();

   exceptionHandlerContext = 0;

   return eptapp_start(&sShmId, bBdk);
}

/***************************************************************************
* Function Name: eptapp_start
* Description  : starts eptapp application and receives msg from CLI
* Parameters   : shmId, bBdkMode
* Returns      : err
****************************************************************************/

static int eptapp_start(SINT32 *sShmId, BOS_BOOL bBdkMode)
{
   int i;
   int err = 0;
#if defined (BRCM_VOICE_EPTCLI)
   bcmIpcMsg_t *pMsg = NULL;
   VoiceDiagMsgBody *reqDataP = NULL;
#endif
   ENDPT_INIT_CFG   vrgEndptInitCfg = {0};

   LOGDEBUG(("eptapp_start shmId %d, bdkMode %d", *sShmId, bBdkMode));

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
   CmsRet ret;
   CmsMsgHeader *msgHdr = NULL;

   if (bBdkMode)
   {
      MdmInitConfig mdmConfig;

      memset(&mdmConfig, 0, sizeof(MdmInitConfig));
      mdmConfig.shmAttachAddr = (void *) MDM_SHM_ATTACH_ADDR_VOICE;
      mdmConfig.lockKeyOffset = VOICE_KEY_OFFSET;
      mdmConfig.eid = EID_VOICE;
      mdmConfig.accessBit = NDA_ACCESS_BDK_MD;

      /* Initialize Messaging for VOICE */
      if ((ret = cmsMsg_initOnBus(EID_VOICE, 0, VOICE_MSG_BUS, &msgHandle))
            != CMSRET_SUCCESS)
      {
         voiceLogErr("cmsMsg_initOnBus failed, ret=%d", ret);
         return ret;
      }

      if ((ret = cmsMdm_initWithConfig(&mdmConfig, msgHandle, sShmId))
            != CMSRET_SUCCESS)
      {
         voiceLogErr("cmsMdm_initWithConfig failed, ret=%d", ret);
         cmsMsg_cleanup(&msgHandle);
         return ret;
      }
   }
   else
   {
      /* Initialize Messaging for VOICE */
      if ( (ret = cmsMsg_init(EID_VOICE, &msgHandle)) != CMSRET_SUCCESS )
      {
         LOGERROR(("cmsMsg_init failed, ret=%d", ret));
         exit(-1);
      }

      /* Initialize Mdm layer for VOICE */
      if ( (ret = cmsMdm_init(EID_VOICE, msgHandle, sShmId)) != CMSRET_SUCCESS )
      {
         LOGERROR(("cmsMdm_init failed, ret=%d", ret));
         cmsMsg_cleanup(&msgHandle);
         exit(-1);
      }
   }

   /* Register interest in flash update event */
   registerInterestInEvent(CMS_MSG_CONFIG_WRITTEN, TRUE, NULL, 0);
#elif defined (BRCM_VOICE_EPTCLI)
   err = eptappIpcInit();
   if( err < 0 )
   {
       LOGERROR(("open ipc channels failed"));
       exit(-1); 
   }
#endif /* defined(BRCM_VOICE_EPTCLI) */

   signalRegisterHandler( signalHandler );

   /* Get all the voice log levels from MDM, setting defaults if nothing's
    * available */
   updateVoiceLogLevel();

   if ( !err )
   {
      /* Increase the voice process priority */
      changeProcessPriority( VOICE_PROCESS_ADJUSTED_PRIORITY );

      for ( i = 0; i < VOICE_MAX_PHYS_ENDPT; i++ )
      {
         endptArchive[i] = (ENDPT_STATE *) &vrgEndptArchive[i];
      }

      signalRegisterHandler( signalHandler );

      vrgEndptInitCfg.country = VRG_COUNTRY_NORTH_AMERICA;

      LOG(("Initializing Endpt Driver"));

      /* Update the provision table with locale profile */
      tpUpdateLocaleProfile(vrgEndptInitCfg.country);

      /* The bBoostedLoopCurrent[ VOICE_MAX_PHYS_ENDPT ] is initialized to 0 from
       * the vrgEndptInitCfg declaration above.
       */

      /* Intialize endpoint */
      vrgEndptInit( &vrgEndptInitCfg,
                    endptEventCb,
                    ingressPktRecvCb,
                    NULL,
                    NULL,
                    NULL,
                    NULL );

      /* Creating Endpt */
      for ( i = 0; i < vrgEndptGetNumEndpoints(); i++ )
      {
         vrgEndptCreate( i, i,(ENDPT_STATE *)&endptObjState[i] );
      }

      LOG(("Initializing RTP stack"));

      rtpInit();

      /* Populate arrays */
      for ( i = 0; i < MAX_NUM_CNX; i++ )
      {
         memset(&eptappCnxInfo[i], 0, sizeof(eptappCnxInfo[i])); /* Initialize CnxInfo to all 0s */
         numCodecsSet[SEND][i] = 0;                              /* Initialize num codecs set (send) to 0 */
         numCodecsSet[RECV][i] = 0;                              /* Initialize num codecs set (recv) to 0 */
         cnxTable[i].rtp = UNKNOWN;                              /* Initialize cnxTable.rtp to -1 (off) since 0 can be a cnx */
         cnxTable[i].endpt = UNKNOWN;                            /* Initialize cnxTable.endpt to -1 (off) since 0 can be a cnx */
         eptappCnxInfo[i].lineNum = UNKNOWN;                     /* Must initialize line # to -1 (inactive) instead of 0 */
      }

#if BRCM_EPTAPP_ANNOUNCEMENT_SUPPORT
      VOICE_LOG(("Vas Module initialization ...."));
      if (vasInit() == VAS_STATUS_FAIL )
      {
         VOICE_LOG(("Vas Module initialization failed"));
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
         cmsMsg_cleanup(&msgHandle);
#endif /* defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD) */
         exit(-1);
      }
      VOICE_LOG(("Vas Module initialization completed"));
#endif /* BRCM_EPTAPP_ANNOUNCEMENT_SUPPORT */

#if BRCM_VOICE_RECORDING_SUPPORT
      VOICE_LOG(("Vrs Module initialization ...."));
      if (vrsInit() == VRS_STATUS_FAIL )
      {
         VOICE_LOG(("Vrs Module initialization failed"));
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
         cmsMsg_cleanup(&msgHandle);
#endif /* defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD) */
         exit(-1);
      }
      VOICE_LOG(("Vrs Module initialization completed"));
#endif /* BRCM_VOICE_RECORDING_SUPPORT */

      while ( 1 )
      {
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
         /* receive msg with 1 second timeout */
         ret = cmsMsg_receiveWithTimeout(msgHandle, &msgHdr, 1000);

         if ( ret == CMSRET_SUCCESS )
         {
            processCmsMsg(msgHdr);
            cmsMem_free(msgHdr);
         }
#else

        err = bcm_ipc_msg_recv(&eptQ, 1000, &pMsg);
        if (err > 0 )
        {
            reqDataP = (VoiceDiagMsgBody *)(pMsg->data);

            processVoiceDiagMsg( reqDataP );

            free(pMsg);
        }

#endif
         if ( !isEndptInitialized() )
         {
            LOG(("Endpoint deinitialized. Exiting user tasks..."));
            break;
         }
      }
      LOG(("Voice application deinitialized."));

#if BRCM_EPTAPP_ANNOUNCEMENT_SUPPORT
      vasDeinit();
#endif /* BRCM_EPTAPP_ANNOUNCEMENT_SUPPORT */

#if BRCM_VOICE_RECORDING_SUPPORT
      vrsDeinit();
#endif /* BRCM_VOICE_RECORDING_SUPPORT */

   }

#if defined (BRCM_VOICE_EPTCLI)
   eptappIpcShutdown();
#endif

   LOG(("De-init Endpt driver"));

   /* Call rtpClose only for cnxs that are still connected */
   for ( i = 0; i < MAX_NUM_CNX; i++ )
   {
      if ( cnxTable[i].rtp != -1 )
      {
         rtpClose(&i);
      }
   }

   return( err );
}

static void eptapp_stop( void )
{
   if ( isEndptInitialized() )
   {
      vrgEndptDeinit();
   }
   else
   {
      LOGERROR(("Endpoint is not initialized"));
   }

}

/***************************************************************************
* Function Name: processVoiceDiagMsg
* Description  : processes the VoiceDiagMsg
* Parameters   : diagMsg - the CLI commands parsed to voiceDiagMsg structure
* Returns      : None
****************************************************************************/
static void processVoiceDiagMsg(VoiceDiagMsgBody *diagMsg)
{
    char* cmd = NULL;

    if( diagMsg == NULL )
    {
        LOGERROR(("empty VOICE_DIAG_MSG\n"));
        return;
    }

    LOGDEBUG(("VOICE_DIAG_MSG: type(%d), len(%d), cmdline(%s)\n",diagMsg->type, diagMsg->dataLen, diagMsg->cmdLine));

    cmd = diagMsg->cmdLine;

    /* Call eptapp function depending on msg subtype */
    switch (diagMsg->type) {
        case VOICE_DIAG_EPTAPP_HELP:
        {
           LOGINFO(("VOICE_DIAG_EPTAPP_HELP: %s\n",cmd));
           eptapp_help(cmd);
           break;
        }
        case VOICE_DIAG_EPTAPP_SHOW:
        {
           LOGINFO(("VOICE_DIAG_EPTAPP_SHOW: %s\n",cmd));
           eptapp_show(cmd);
           break;
        }
        case VOICE_DIAG_EPTAPP_CREATECNX:
        {
           LOGINFO(("VOICE_DIAG_EPTAPP_CREATECNX: %s\n",cmd));
           eptapp_createcnx(cmd);
           break;
        }
        case VOICE_DIAG_EPTAPP_DELETECNX:
        {
           LOGINFO(("VOICE_DIAG_EPTAPP_DELETECNX: %s\n",cmd));
           eptapp_deletecnx(cmd);
           break;
        }
        case VOICE_DIAG_EPTAPP_MODIFYCNX:
        {
           LOGINFO(("VOICE_DIAG_EPTAPP_MODIFYCNX: %s\n",cmd));
           eptapp_modifycnx(cmd);
           break;
        }
        case VOICE_DIAG_EPTAPP_EPTSIG:
        {
           LOGINFO(("VOICE_DIAG_EPTAPP_EPTSIG: %s\n",cmd));
           eptapp_eptsig(cmd);
           break;
        }
        case VOICE_DIAG_EPTAPP_SET:
        {
           LOGINFO(("VOICE_DIAG_EPTAPP_SET: %s\n",cmd));
           eptapp_set(cmd);
           break;
        }
        case VOICE_DIAG_EPTPROV:
        {
           LOGINFO(( "VOICE_DIAG_EPTPROV: %s\n",cmd ));
           endptprov(cmd);
           break;
        }
        case VOICE_DIAG_EPTCMD:
        {
           LOGINFO(( "VOICE_DIAG_EPTCMD: %s\n",cmd ));
           endptcmd(cmd);
           break;
        }
        case VOICE_DIAG_EPTPROBE:
        {
           LOGINFO(( "VOICE_DIAG_EPTPROBE: %s",cmd ));
           /* TODO: GREG - add this back */
           /* endptprobe(cmd); */
           break;
        }
#if BRCM_EPTAPP_ANNOUNCEMENT_SUPPORT
        case VOICE_DIAG_EPTAPP_VAS:
        {
           LOGINFO(( "VOICE_DIAG_EPTAPP_VAS: %s",cmd ));
           eptapp_vas(cmd);
           break;
        }
#endif
#if BRCM_VOICE_RECORDING_SUPPORT
        case VOICE_DIAG_EPTAPP_VRS:
        {
           LOGINFO(( "VOICE_DIAG_EPTAPP_VRS: %s",cmd ));
           eptapp_vrs(cmd);
           break;
        }
#endif
        case VOICE_DIAG_EPTAPP_LOG_LEVEL:
        {
           LOGINFO(("VOICE_DIAG_EPTAPP_LOG_LEVEL: %s\n",cmd));
           eptapp_loglevel(cmd);
           break;
        }
        case VOICE_DIAG_EPTAPP_CAPS:
        {
           LOGINFO(( "VOICE_DIAG_EPTAPP_CAPS: %s\n",cmd ));
           eptapp_caps(cmd);
           break;
        }
        default:
        {
           LOGERROR(( "Unrecognized CMS message type (%d) \n", diagMsg->type ));
           break;
        }
    }
    return;
}


#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
/***************************************************************************
* Function Name: processCmsMsg
* Description  : processes message received from CLI
* Parameters   : msgHdr
* Returns      : None
****************************************************************************/
static void processCmsMsg(CmsMsgHeader *msgHdr)
{
   VoiceDiagMsgBody *diagMsg = NULL;
   
   switch (msgHdr->type)
   {
      case CMS_MSG_VOICE_DIAG:
      {
         if ( msgHdr->dataLength != sizeof(VoiceDiagMsgBody) )
         {
            LOGERROR(( "CMS_MSG_VOICE_DIAG: dataLength %u unexpected, expect exact VoiceDiagMsgBody size %u\n", msgHdr->dataLength, sizeof(VoiceDiagMsgBody) ));
            break;
         }
         diagMsg = (VoiceDiagMsgBody *) (msgHdr + 1);
         LOGINFO(("voice dataLength=%d msg type=%d",  msgHdr->dataLength, diagMsg->type));

         processVoiceDiagMsg( diagMsg );
      }
      break;

      case CMS_MSG_VOICE_CONFIG_CHANGED:
      {
         if (CMSMSGVOICECONFIGCHANGED_MODLOGLEVEL == msgHdr->wordData)
         {
            /* Set voice changed flag */
            VOICE_LOG(("processCmsMsg: CMSMSGVOICECONFIGCHANGED_MODLOGLEVEL"));

            updateVoiceLogLevel();
         }
      }
      break;

      default:
         /* Simply print the message received */
         VOICE_LOG(("processCmsMsg: Message received type = %d, src = %d, length = %d, word = %d",
                     msgHdr->type, msgHdr->src, msgHdr->dataLength, msgHdr->wordData));
      break;
   } /* switch msgHdr->type */
}

static void registerInterestInEvent(CmsMsgType msgType, UBOOL8 positive, void *msgData, UINT32 msgDataLen)
{
   CmsMsgHeader *msg = NULL;
   char *data = NULL;
   void *msgBuf = NULL;
   char *action = (positive) ? "REGISTER" : "UNREGISTER";
   CmsRet ret;

   if ( msgData != NULL && msgDataLen != 0 )
   {
      /* for msg with user data */
      if (msgDataLen > CMS_EVENT_INTEREST_MATCH_DATA_MAX_LENGTH)
      {
         LOGERROR(("%s_EVENT_INTEREST for 0x%x invalid dataLen %u", action, msgType, msgDataLen));
         // should also check for NULL termination, but smd checks it before processing.
         return;
      }
      msgBuf = cmsMem_alloc(sizeof(CmsMsgHeader) + msgDataLen, ALLOC_ZEROIZE);
   }
   else
   {
      msgBuf = cmsMem_alloc(sizeof(CmsMsgHeader), ALLOC_ZEROIZE);
   }

   msg = (CmsMsgHeader *)msgBuf;

   /* fill in the msg header */
   msg->type = (positive) ? CMS_MSG_REGISTER_EVENT_INTEREST : CMS_MSG_UNREGISTER_EVENT_INTEREST;
   msg->src = EID_VOICE;
   msg->dst = EID_SMD;
   msg->flags_request = 1;
   msg->wordData = msgType;

   if ( msgData != NULL && msgDataLen != 0 )
   {
      data = (char *) (msg + 1);
      msg->dataLength = msgDataLen;
      (void)memcpy_s(data, msgDataLen, (char *)msgData, msgDataLen);
   }

   /* Only send the message. Do not wait for a reply in the context of the calling thread.
   ** The reply will be received by the main message handling loop
   */
   /* coverity[tainted_data] Coverity is worried about dataLength, but it is either 0 or sanity checked */
   ret = cmsMsg_send(msgHandle, msg);
   if ( ret != CMSRET_SUCCESS )
   {
      LOGERROR(("%s_EVENT_INTEREST for 0x%x failed, ret=%d", action, msgType, ret));
   }
   else
   {
      LOG(("%s_EVENT_INTEREST for 0x%x succeeded", action, msgType));
   }

   return;
}

#elif defined (BRCM_VOICE_EPTCLI)
/*****************************************************************************
*  FUNCTION:  eptappIpcInit
*  PURPOSE:   EPTAPP IPC initialization.
*  PARAMETERS:
*      None.
*  RETURNS:
*      < 0 for failed operation.
*  NOTES:
*      The IPC is based on the queue abstraction where queue is an entity
*      connecting two endpoints: local and remote.
*
*      since the eptapp will listen to the socket, so it doesn't care
*      about who is the remote, left it empty is OK.
*****************************************************************************/
static int eptappIpcInit(void)
{
    int ret = -1;
    bcmIpcMsgQueueParam_t eptQueueParam;

    (void)unlink(EPTAPP_ENDPOINT);
    memset(&eptQueueParam, 0, sizeof(eptQueueParam));

    eptQueueParam.name = EPTAPP_RX_Q_NAME;
    eptQueueParam.ep_type = BCM_IPC_MSG_QUEUE_EP_DOMAIN_SOCKET;
    eptQueueParam.local_ep_address = EPTAPP_ENDPOINT;
    eptQueueParam.remote_ep_address = NULL;

    ret = bcm_ipc_msg_queue_create(&eptQ, &eptQueueParam);
    if (ret)
    {
        LOGERROR(("EPTAPP ipc queue initialization failed, ret=%d", ret));
        return ret;
    }

    return ret;
}

static int eptappIpcShutdown(void)
{
    int ret = -1;

    ret = bcm_ipc_msg_queue_destroy(&eptQ);
    if (ret)
    {
        LOGERROR(("EPTAPP ipc queue initialization failed, ret=%d", ret));
        return ret;
    }

    return ret;
}

#endif /* BRCM_CMS_BUILD || BRCM_BDK_BUILD */

/***************************************************************************
* Function Name: eptapp_help
* Description  : calls a display help func depending on type of help command.
* Parameters   : cmdLine.
* Returns      : none.
****************************************************************************/

static void eptapp_help( char *cmdLine )
{
   char *cp = NULL;
   char *arg = NULL;

   cp = strdup( cmdLine );

   /* Strip off "help" from cp (cmdLine) */
   strtok(cp, " ");

   /* Get the arg from cp (cmdLine) */
   arg = strtok( NULL, " \n" );

   if ( arg == NULL )
      dispHelp();
   else if ( strcasecmp(arg, "signal") == 0 )
      dispSigTable();
   else if ( strcasecmp(arg, "cnxMode") == 0 )
      dispCnxModeTable();
   else if ( strcasecmp(arg, "codec") == 0 )
      dispCodecTable();
   else if ( strcasecmp(arg, "period") == 0 )
      dispPeriodTable();
   else if ( strcasecmp(arg, "payType") == 0 )
      dispPayloadTable();
#if BRCM_EPTAPP_ANNOUNCEMENT_SUPPORT
   else if ( strcasecmp(arg, "vas") == 0 )
      dispVasTable();
#endif
#if BRCM_VOICE_RECORDING_SUPPORT
   else if ( strcasecmp(arg, "vrs") == 0 )
      dispVrsTable();
#endif
   else
      dispHelp();

   free( cp );
}

/***************************************************************************
* Function Name: eptapp_show
* Description  : calls a show func depending on type of show command.
* Parameters   : cmdLine.
* Returns      : none.
****************************************************************************/
static void eptapp_show( char *cmdLine )
{
   char *cp = NULL;
   char *arg = NULL;

   cp = strdup( cmdLine );

   /* Strip off "show" from cp (cmdLine) */
   strtok(cp, " ");

   /* Get the arg from cp (cmdLine) */
   arg = strtok( NULL, " \n" );

   if ( arg == NULL )
   {
      LOG(("Wrong syntax"));
      dispHelp();
   }
   else if ( strcasecmp( arg, "all" ) == 0 )
   {
      showAll();
   }
   else
   {
      showOne( cmdLine );
   }

   free( cp );
}


/***************************************************************************
* Function Name: eptapp_createcnx
* Description  : creates a connection.
* Parameters   : cmdLine.
* Returns      : none.
****************************************************************************/
static void eptapp_createcnx( char *cmdLine )
{
   int i;
   int lineId, cnxId;                               /* lineId is local */
   int rtpHandle;                                   /* Specify handle index */
   int tos = 184;

   char *arg[MAX_NUM_ARG];
   char *cp;
   EPSTATUS status;

   BOS_IP_ADDRESS destIP;                           /* Dest IP addr as a number */
   BOS_IP_ADDRESS srcIP;                            /* Src IP addr as a number */

   cp = strdup( cmdLine );

   /* Strip off "createcnx" from cp (cmdLine) */
   strtok(cp, " ");

   /* Tokenize cmdLine, arg will contain an array of strings:
    *   lineId, cnxId
    * i will contain the number of arguments */
   for ( i = 0; i < MAX_NUM_ARG; i++ )
   {
      arg[i] = strtok( NULL, " " );
      if (arg[i] == NULL)
      {
         break;
      }
   }

#if 0 // debug

   for ( int j = 0; arg[j] != NULL; j++ )
   {
      LOG(("arg[%d] = %s\n", j, arg[j]));
   }
#endif // debug

   /* See if correct number of arguments is given */
   if ( i == NUM_CREATE_CNX_ARG )
   {
      /* Argument 1 */
      lineId = atoi(arg[0]);
      if ( isLineIdValid(lineId) == FALSE )
         {
         LOG(("Invalid lineId"));
         free( cp );
         return;
      }

      /* Argument 2 */
      cnxId = atoi(arg[1]);
      if ( isCnxIdValid(cnxId) == FALSE )
      {
         LOG(("Invalid cnxId"));
         free( cp );
         return;
      }

      /* Check to see if cnx is already on */
      if ( eptappCnxInfo[cnxId].cnxOn == 0 )
      {
         /* Convert srcIPaddr in standard number and dots notation into binary data */
         bosIpAddrCreateFromStr(eptappCnxInfo[cnxId].srcIPaddr, &srcIP);

         LOG(("Source IP = %s", eptappCnxInfo[cnxId].srcIPaddr ));

         /* Open RTP session, also returns handle index */
         rtpOpen( eptappCnxInfo[cnxId].srcPortNum,     /* Local port */
                  eptappCnxInfo[cnxId].srcPortNum + 1, /* Local rtcp port */
                  &srcIP,                                /* Local addr */
                  (RTPRECVCB)rtpRecvCb,                  /* Receive callback function */
                  (RTPRECVCB)rtcpRecvCb,                 /* RTCP callback function */
                  tos,
                  &rtpHandle );                          /* Handle index to be returned*/

         LOG(("rtpHandle = %d", rtpHandle));

         /* Update cnxTable.rtp indexed by the returned handle from rtpOpen */
         cnxTable[cnxId].rtp = rtpHandle;

         /* Update cnxTable.endpt indexed by the lineId */
         cnxTable[cnxId].endpt = lineId;

         /* Convert destIPaddr in standard number and dots notation into binary data */
         bosIpAddrCreateFromStr(eptappCnxInfo[cnxId].destIPaddr, &destIP);

         LOG(( "Destination IP = %s", eptappCnxInfo[cnxId].destIPaddr ));

         /* Set remote rtp connections */
         rtpSetRTPRemote( rtpHandle, &destIP, eptappCnxInfo[cnxId].destPortNum );

         /* Set rtcp remote port */
         rtpSetRTCPRemote( rtpHandle, &destIP, eptappCnxInfo[cnxId].destPortNum + 1 );

         /* Set the local line ID */
         endptObjState[lineId].lineId = lineId;

         /* Create a connection */
         status = vrgEndptCreateConnection( (ENDPT_STATE*)&endptObjState[lineId], cnxId, &eptappCnxInfo[cnxId].cnxParameters );

         if ( status == EPSTATUS_SUCCESS )
         {
            /* Update CnxInfo */
            eptappCnxInfo[cnxId].cnxOn = 1;
         }
         else
         {
            LOGERROR(("create connected returned %d\n", status));
         }
      }
      else
      {
         LOG(("Connection is already created"));
      }
   }
   else
   {
      LOG(("Incorrect number of arguments"));
      dispHelp();
   }

   free( cp );
   //sendAudioFile( lineId, cnxId );
}

/***************************************************************************
* Function Name: eptapp_deletecnx
* Description  : deletes a connection.
* Parameters   : cmdLine.
* Returns      : none.
****************************************************************************/

static void eptapp_deletecnx( char *cmdLine )
{
   int i, j;
   int lineId, cnxId;
   int rtpHandle;

   char *cp;
   char *arg[MAX_NUM_ARG];

   EPSTATUS status;

   cp = strdup(cmdLine);

   /* Strip off "deletecnx" from cp (cmdLine) */
   strtok(cp, " ");

   /* Tokenize cmdLine, arg will contain an array of strings: first entry = lineId,
    * second entry = cnxId
    * i will contain the number of arguments */
   for ( i = 0, arg[i] = strtok( NULL, " " ); arg[i] != NULL; arg[++i] = strtok( NULL, " " ) );
   for ( j = 0; arg[j] != NULL; j++ )
   {
      //LOG(("arg[%d] = %s", j, arg[j]));
   }

   /* See if correct number of arguments is given */
   if ( i == NUM_DELETE_CNX_ARG )
   {
      lineId = atoi(arg[0]);
      if ( isLineIdValid(lineId) == FALSE )
      {
         LOG(("Invalid lineId"));
         free( cp );
         return;
      }

      cnxId = atoi(arg[1]);
      if ( isCnxIdValid(cnxId) == FALSE )
      {
         LOG(("Invalid cnxId"));
         free( cp );
         return;
      }

      if ( eptappCnxInfo[cnxId].cnxOn == 1 )
      {
         /* Set the local lindID */
         endptObjState[lineId].lineId = lineId;

         /* Delete a connection */
         status = vrgEndptDeleteConnection( (ENDPT_STATE*)&endptObjState[lineId], cnxId );

         if ( status == EPSTATUS_SUCCESS )
         {
            /* Retrieve which handle index is associated with the cnxId */
            rtpHandle = cnxTable[cnxId].rtp;

            /* Close RTP session as indexed by the handle */
            rtpClose(&rtpHandle);

            /* Update cnxTable */
            cnxTable[cnxId].rtp = -1;
            cnxTable[cnxId].endpt = -1;

            /* Update CnxInfo */
            eptappCnxInfo[cnxId].cnxOn = 0;
         }
      }
      else
      {
         LOG(("Connection is already deleted"));
      }
   }
   else
   {
      LOG(("Incorrect number of arguments"));
      dispHelp();
   }

   free( cp );
}

/***************************************************************************
* Function Name: getCnxID
* Description  : retrieves cnxId indexed by rtphandle from cnxTable.
* Parameters   : cnxId.
* Returns      : handleID.
****************************************************************************/

static int getCnxID( int rtpHandle )
{
   int i;

   for ( i = 0; i < MAX_NUM_CNX; i++ )
   {
      if ( cnxTable[i].rtp == rtpHandle )
      {
         break;
      }
   }
   return (i);
}

/***************************************************************************
* Function Name: eptapp_modifycnx
* Description  : modifies a connection.
* Parameters   : cmdLine.
* Returns      : none.
****************************************************************************/

static void eptapp_modifycnx( char *cmdLine )
{
   int i, j;
   int lineId, cnxId;

   char *cp;
   char *arg[MAX_NUM_ARG];

   cp = strdup(cmdLine);

   /* Strip off "modifycnx" from cp (cmdLine) */
   strtok(cp, " ");

   /* Tokenize cmdLine, arg will contain an array of strings: first entry = lineId,
    * second entry = cnxId
    * i will contain the number of arguments */
   for ( i = 0, arg[i] = strtok( NULL, " " ); arg[i] != NULL; arg[++i] = strtok( NULL, " " ) );

   for ( j = 0; arg[j] != NULL; j++ )
   {
      //LOG(("arg[%d] = %s", j, arg[j]));
   }

   /* See if correct number of arguments is given */
   if ( i == NUM_MODIFY_CNX_ARG )
   {
      lineId = atoi(arg[0]);
      if ( isLineIdValid(lineId) == FALSE )
      {
         LOG(("Invalid lineId"));
         free( cp );
         return;
      }

      cnxId = atoi(arg[1]);
      if ( isCnxIdValid(cnxId) == FALSE )
      {
         LOG(("Invalid cnxId"));
         free( cp );
         return;
      }

      /* Check to see if chosen cnx is connected */
      if ( eptappCnxInfo[cnxId].cnxOn == 1 )
      {
         /* Set the local lineId */
          endptObjState[lineId].lineId = lineId;

         /* Modify a connection based on most recent cnxParm */
         vrgEndptModifyConnection( (ENDPT_STATE*)&endptObjState[lineId], cnxId, &eptappCnxInfo[cnxId].cnxParameters );
      }
      else
      {
         LOG(("Selected connection is not connected"));
      }
   }
   else
   {
      LOG(("Incorrect number of arguments"));
      dispHelp();
   }

   free( cp );
}

/***************************************************************************
* Function Name: eptapp_eptsig
* Description  : sends ept sigal to ept.
* Parameters   : cmdLine.
* Returns      : none.
****************************************************************************/

static void eptapp_eptsig( char *cmdLine )
{
   int i, j, k;

   char *arg[MAX_NUM_ARG];
   char *cp;

   /* Copy cmdLine to cp */
   cp = strdup( cmdLine );

   /* Strip off "eptsig" from cp (cmdLine) */
   strtok(cp, " ");

   /* Tokenize cp (cmdLine), arg will contain an array of strings: first entry = lineId,
    * second entry = signal, third entry = value.
    * i will contain the number of arguments entered by the user */
   for ( i = 0, arg[i] = strtok( NULL, " " ); arg[i] != NULL;)
   {
      if( i == 1 && strcmp(arg[1],"callID") == 0)
      {
         char* callStr = cp;
         /* Offset callStr by all the tokens we've had so far                    **
         ** For instance, if cmdLine = "eptsig 0 callID blahblah blahblah", we   **
         ** need to strip off "eptsig 0 callID", which are the first 3 args.     **
         ** We also need to offset by another 3 to account for the spaces.       */
         callStr += strlen("eptsig") + strlen(arg[0]) + strlen(arg[1]) + 3;
         arg[++i] = callStr;
         /* Since i counts the number of arguments starting from 1 and we        **
         ** break when i is only 2, increment i to show that we have 3 arguments */
         i++;
         break;
      }
      else
      {
         arg[++i] = strtok( NULL, " " );
      }
   }

   for ( j = 0; arg[j] != NULL; j++ )
   {
      //LOG(("arg[%d] = %s", j, arg[j]));
   }

   if (i != NUM_EPTSIG_ARG)
   {
      LOG(("Wrong number of parameters"));
      free( cp );
      return;
   }

   /* Go through table to see which signal is being set */
   for ( j = 0; eptappSigMap[j].eptSignal != EPSIG_LAST ; j++ )
   {
      if ( strcasecmp(arg[INDEX_OF_SIGNAL], eptappSigMap[j].name) == 0 )
      {
         int lineId = atoi(arg[INDEX_OF_SIGNAL - 2]);
         int cnxId = atoi(arg[INDEX_OF_SIGNAL - 1]);
         char* value = strdup(arg[INDEX_OF_SIGNAL + 1]);

         /* Perform signal function */
         k = setSignal(eptappSigMap[j].eptSignal, value, lineId, cnxId);

         free( value );

         if ( k == 0 )
            LOG(("Error sending endpoint signal to endpoint"));
         break;
      }
   }

   /* Check to see if we searched through entire table, if so, incorrect param is used */
   if ( eptappSigMap[j].eptSignal == EPSIG_LAST )
   {
      LOG(("Unknown signal: %s", arg[INDEX_OF_SIGNAL]));
      dispSigTable();
   }

   free( cp );
}

/***************************************************************************
* Function Name: eptapp_loglevel
* Description  : set eptapp loglevel
* Parameters   : cmdLine.
* Returns      : none.
****************************************************************************/
static void eptapp_loglevel( char *cmdLine )
{
   int i;
   char *arg[MAX_NUM_ARG];
   char *cp;

   /* Copy cmdLine to cp */
   cp = strdup( cmdLine );

   /* Strip off "loglevel" from cp (cmdLine) */
   strtok(cp, " ");

   /* Tokenize cp (cmdLine), arg will contain an array of strings:
    * first entry = loglevel */
   for ( i = 0, arg[i] = strtok( NULL, " " ); arg[i] != NULL; arg[++i] = strtok( NULL, " " ) );

   if (i != NUM_EPTLOGLEVEL_ARG)
   {
      LOG(("Wrong number of parameters"));
      free( cp );
      return;
   }

   eptappSetLogLevel( arg );

   free( cp );
}

#if BRCM_EPTAPP_ANNOUNCEMENT_SUPPORT
/***************************************************************************
* Function Name: eptapp_vas
* Description  : sends command to vas.
* Parameters   : cmdLine.
* Returns      : none.
****************************************************************************/
static void eptapp_vas( char *cmdLine )
{
   int      i,j;
   int      lineId;
   int      cnxId;
   int      count;
   int      msec;
   char     *arg[MAX_NUM_ARG];
   char     *fname = NULL;
   char     *cp = NULL;
   int      ret = 0;
   VAS_CMD  cmd = VAS_NULL;
 
   /* Copy cmdLine to cp */
   cp = strdup( cmdLine );

   /* Strip off "vas" from cp (cmdLine) */
   strtok(cp, " ");

   /* Tokenize cp (cmdLine), arg will contain an array of strings */
   for ( i = 0, arg[i] = strtok( NULL, " " ); arg[i] != NULL; arg[++i] = strtok( NULL, " " ) );

   if(arg[0] == NULL )
   {
      LOG(("Unknown command"));
      dispVasTable();
      free (cp);
      return;
   }
   
   /* Go through table to see which vas command is being set */
   for ( j = 0; eptappVasMap[j].eptVas != VAS_LAST ; j++ )
   {
      if ( strcasecmp(arg[0], eptappVasMap[j].name) == 0 )
      {
         cmd = eptappVasMap[j].eptVas;
         break;
      }
   }
   
   /* Check to see if we searched through entire table, if so, incorrect command is used */
   if ( eptappVasMap[j].eptVas == VAS_LAST )
   {
      LOG(("Unknown command"));
      dispVasTable();
      free (cp);
      return;
   }

   /* process the vas commands */
   switch( cmd )
   {
      case VAS_OPEN:
      {
         if ( i != NUM_EPTVAS_ARG_OPEN )
         {
            LOG(("Wrong number of parameters"));
            free( cp );
            return;
         }

         lineId = atoi(arg[1]);
         cnxId = atoi(arg[2]);

         if ( isCnxIdValid(cnxId) == FALSE )
         {
            VOICE_LOG(("Invalid cnxId"));
            free( cp );
            return;
         }

         if ( isLineIdValid(lineId) == FALSE )
         {
            VOICE_LOG(("Invalid lineId"));
            free( cp );
            return;
         }
         fname = strdup(arg[3]);

         /* open file */
         VOICE_LOG(("vasCliCmd open"));
         ret = vasOpen(fname, lineId, cnxId);
         free( fname );
         break;
      }

      case VAS_PLAY:
      {
         if ( i != NUM_EPTVAS_ARG )
         {
            LOG(("Wrong number of parameters"));
            free( cp );
            return;
         }

         cnxId = atoi(arg[1]);

         if ( isCnxIdValid(cnxId) == FALSE )
         {
            VOICE_LOG(("Invalid cnxId"));
            free( cp );
            return;
         }

         /* play announcement */
         VOICE_LOG(("vasCliCmd play"));
         ret = vasPlay( (ENDPT_STATE *)(endptObjState), cnxId);
         break;
      }

      case VAS_PAUSE:
      {
         if ( i != NUM_EPTVAS_ARG )
         {
            LOG(("Wrong number of parameters"));
            free( cp );
            return;
         }

         cnxId = atoi(arg[1]);

         if ( isCnxIdValid(cnxId) == FALSE )
         {
            VOICE_LOG(("Invalid cnxId"));
            free( cp );
            return;
         }

         /* pause announcement */
         VOICE_LOG(("vasCliCmd pause"));
         ret = vasPause(cnxId);
         break;
      }

      case VAS_RESUME:
      {
         if ( i != NUM_EPTVAS_ARG )
         {
            LOG(("Wrong number of parameters"));
            free( cp );
            return;
         }

         cnxId = atoi(arg[1]);

         if ( isCnxIdValid(cnxId) == FALSE )
         {
            VOICE_LOG(("Invalid cnxId"));
            free( cp );
            return;
         }

         /* resume announcement */
         VOICE_LOG(("vasCliCmd resume"));
         ret = vasResume(cnxId);
         break;
      }

      case VAS_STOP:
      {
         if ( i != NUM_EPTVAS_ARG )
         {
            LOG(("Wrong number of parameters"));
            free( cp );
            return;
         }

         cnxId = atoi(arg[1]);

         if ( isCnxIdValid(cnxId) == FALSE )
         {
            VOICE_LOG(("Invalid cnxId"));
            free( cp );
            return;
         }

         /* stop announcement */
         VOICE_LOG(("vasCliCmd stop"));
         ret = vasStop(cnxId);
         break;
      }

      case VAS_CLOSE:
      {
         if ( i != NUM_EPTVAS_ARG )
         {
            LOG(("Wrong number of parameters"));
            free( cp );
            return;
         }

         cnxId = atoi(arg[1]);

         if ( isCnxIdValid(cnxId) == FALSE )
         {
            VOICE_LOG(("Invalid cnxId"));
            free( cp );
            return;
         }

         /* close file */
         VOICE_LOG(("vasCliCmd close"));
         ret = vasClose(cnxId);
         break;
      }

      case VAS_REPEAT:
      {
         if ( i != (NUM_EPTVAS_ARG_OPEN) )
         {
            LOG(("Wrong number of parameters"));
            free( cp );
            return;
         }

         cnxId = atoi(arg[1]);
         count = atoi(arg[2]);
         msec  = atoi(arg[3]);
         
         if ( isCnxIdValid(cnxId) == FALSE )
         {
            VOICE_LOG(("Invalid cnxId"));
            free( cp );
            return;
         }
         
         if ( (count < 0) || (msec < 0) )
         {
            VOICE_LOG(("Invalid values"));
            free( cp );
            return;
         }

         /* repeat playout */
         VOICE_LOG(("vasCliCmd repeat"));
         ret = vasRepeat(cnxId, count, msec);
         break;
      }
      
      default:
      {
         /* unrecognized command */
         VOICE_LOG(("vasCliCmd command not found"));
         dispVasTable();
         break;
      }

   } /* switch */

   if ( ret == 0 )
   {
      LOG(("Error during VAS command %d", ret));
   }

   free( cp );

}
#endif

#if BRCM_VOICE_RECORDING_SUPPORT
/***************************************************************************
* Function Name: eptapp_vrs
* Description  : sends command to vrs.
* Parameters   : cmdLine.
* Returns      : none.
****************************************************************************/
static void eptapp_vrs( char *cmdLine )
{
   int      i,j;
   int      cnxId;
   char     *arg[MAX_NUM_ARG];
   char     *fname = NULL;
   char     *cp = NULL;
   int      ret = 0;
   VRS_CMD  cmd = VRS_NULL;

   LOG(( "vrs - cmdLine = %s", cmdLine ));
   
   /* Copy cmdLine to cp */
   cp = strdup( cmdLine );

   /* Strip off "vrs" from cp (cmdLine) */
   strtok(cp, " ");

   /* Tokenize cp (cmdLine), arg will contain an array of strings */
   for ( i = 0, arg[i] = strtok( NULL, " " ); arg[i] != NULL; arg[++i] = strtok( NULL, " " ) );

   if(arg[0] == NULL )
   {
      LOG(("Unknown command"));
      dispVrsTable();
      free (cp);
      return;
   }
   
   /* Go through table to see which vas command is being set */
   for ( j = 0; eptappVrsMap[j].eptVrs != VRS_LAST ; j++ )
   {
      if ( strcasecmp(arg[0], eptappVrsMap[j].name) == 0 )
      {
         cmd = eptappVrsMap[j].eptVrs;
         break;
      }
   }
   
   /* Check to see if we searched through entire table, if so, incorrect command is used */
   if ( eptappVrsMap[j].eptVrs == VRS_LAST )
   {
      LOG(("Unknown command"));
      dispVrsTable();
      free (cp);
      return;
   }

   /* process the vrs commands */
   switch( cmd )
   {
      case VRS_START:
      {
         if ( i != NUM_EPTVRS_ARG_START )
         {
            LOG(("Wrong number of parameters"));
            free( cp );
            return;
         }
         cnxId = atoi(arg[1]);

         if ( isCnxIdValid(cnxId) == FALSE )
         {
            VOICE_LOG(("Invalid cnxId"));
            free( cp );
            return;
         }
         fname = strdup(arg[2]);
         
         /* start voice recording */
         VOICE_LOG(("vrsCliCmd start"));
         ret = vrsStart(cnxId, fname);
         free( fname );
         break;
      }

      case VRS_STOP:
      {
         if ( i != NUM_EPTVRS_ARG_STOP  )
         {
            LOG(("Wrong number of parameters"));
            free( cp );
            return;
         }

         cnxId = atoi(arg[1]);
         if ( isCnxIdValid(cnxId) == FALSE )
         {
            VOICE_LOG(("Invalid cnxId"));
            free( cp );
            return;
         }

         /* stop voice recording */
         VOICE_LOG(("vrsCliCmd stop"));
         ret = vrsStop(cnxId);
         break;
      }

      default:
      {
         /* unrecognized command */
         VOICE_LOG(("vrsCliCmd command not found"));
         dispVrsTable();
         break;
      }

   } /* switch */
   
   if ( ret == 0 )
   {
      LOG(("Error during VRS command %d", ret));
   }
   free( cp );

}
#endif

/***************************************************************************
* Function Name: eptapp_set
* Description  : sets connection parm.
* Parameters   : cmdLine.
* Returns      : none.
****************************************************************************/

static void eptapp_set( char *cmdLine )
{
   int i, j, k;
   int cnxId;
   int numArgs;
   int setIndex;

   char *arg[MAX_NUM_ARG] = { 0 };
   char *cp = NULL;
   char *cid = NULL;
   char *parm = NULL;

   cp = strdup( cmdLine );

   /* Strip off "set" from cp (cmdLine) */
   strtok(cp, " ");

   /* Strip off cnxId from cp (cmdLine) */
   cid = strtok( NULL, " " );

   /* Strip off parm from cp (cmdLine) */
   parm = strtok( NULL, " " );

   /* Check to see if user has entered in any values for cid and parm */
   if ( cid == NULL || parm == NULL )
   {
      LOG(("Wrong syntax"));
      dispHelp();
      free( cp );
      return;
   }

   /* Tokenize cmdLine, arg will contain an array of strings containing the arguments:
    * i will contain the number of arguments for that parm entered by the user */
   for ( i = 0, arg[i] = strtok( NULL, " " ); arg[i] != NULL; arg[++i] = strtok( NULL, " " ) );

   numArgs = i;

   /* Check to see if user has entered in any values for arguments - exception for defaults */
   if ( arg[0] == NULL && strcasecmp(parm,"defaults") != 0 )
   {
      LOG(("Wrong syntax\n"));
      dispHelp();
      free( cp );
      return;
   }

   for ( j = 0; arg[j] != NULL; j++ )
   {
      //LOG(("arg[%d] = %s", j, arg[j]));
   }

   cnxId = atoi(cid);
   if ( isCnxIdValid(cnxId) == FALSE )
   {
      LOG(("Invalid cnxId"));
      free( cp );
      return;
   }

   /* Go through table to see which param is being set, j = index of which set function we're currently on */
   for ( j = 0; eptappSetMap[j].eptappSetFunc != NULL ; j++ )
   {
      if ( strcasecmp(parm, eptappSetMap[j].name) == 0 )
      {
         setIndex = j;

         /* Check to see if user has inputted the correct # of arg */
         if ( ((numArgs) == eptappSetMap[setIndex].numArgs) || ((strcasecmp(parm, "codec") == 0) && ((numArgs) <= eptappSetMap[setIndex].numArgs)) )
         {
            /* If num of argument is correct, perform appropriate set function */
            k = eptappSetMap[setIndex].eptappSetFunc( arg, cnxId );
            if ( k == 0 )
            {
               VOICE_LOGERROR(("Error setting connection param \n"));
            }
         }
         else
         {
            LOG(("Wrong number of argument for setting the %s parameter", eptappSetMap[j].name));
            dispHelp();
         }
         break;
      }
   }

   /* Check to see if we searched through entire table, if so, incorrect param is used */
   if ( eptappSetMap[j].eptappSetFunc == NULL )
   {
      LOG(("Wrong parameter name"));
      dispHelp();
   }

   free( cp );
}

/***************************************************************************
* Function Name: eptapp_caps
* Description  : checks endpoint capabilities.
* Parameters   : cmdLine.
* Returns      : none.
****************************************************************************/
static void eptapp_caps( char *cmdLine )
{
   int i;
   int lineId;                               /* lineId is local */

   char *arg[MAX_NUM_ARG];
   char *cp;
   EPSTATUS status;
   EPZCAP caps = {0};

   cp = strdup( cmdLine );

   /* Strip off "caps" from cp (cmdLine) */
   strtok(cp, " ");

   /* Tokenize cmdLine, arg will contain an array of strings:
    *   lineId, cnxId
    * i will contain the number of arguments */
   for ( i = 0, arg[i] = strtok( NULL, " " ); arg[i] != NULL; arg[++i] = strtok( NULL, " " ) );

   /* See if correct number of arguments is given */
   if ( i == NUM_CAPS_ARG )
   {
      /* Argument 1 */
      lineId = atoi(arg[0]);
      if ( isLineIdValid(lineId) == FALSE )
      {
         LOG(("Invalid lineId"));
         free( cp );
         return;
      }

      /* Obtain capabilities from endpoint API */
      status = vrgEndptCapabilities( (ENDPT_STATE*)&endptObjState[lineId], &caps );

      if ( status == EPSTATUS_SUCCESS )
      {
         dispCaps(&caps);
      }
      else
      {
         LOGERROR(("caps returned %d\n", status));
      }
   }
   else
   {
      LOG(("Incorrect number of arguments"));
      dispHelp();
   }

   free( cp );
}

/***************************************************************************
* Function Name: dispSigTable
* Description  : displays a list of possible signals to send to endpointL.
* Parameters   : none.
* Returns      : none.
****************************************************************************/

static void dispSigTable()
{
   int i = 0;

   dispInfo("signal", "eptsig");

   LOG(("<signal>             <value>                        Comments:"));

   while (eptappSigMap[i].eptSignal != EPSIG_LAST)
   {
      LOG(("%-18s %-18s - %-40s", eptappSigMap[i].name, eptappSigMap[i].value, eptappSigMap[i].info));
      i++;
   }
}

/***************************************************************************
* Function Name: dispCnxModeTable
* Description  : displays a list of possible cnxMode to set as cnxParm.
* Parameters   : none.
* Returns      : none.
****************************************************************************/

static void dispCnxModeTable()
{
   int i = 0;

   dispInfo("mode", "set mode");

   LOG(("<mode>          Comments:"));

   while ( eptappCnxModeMap[i].eptCnxMode != EPCNXMODE_MAX )
   {
      LOG(("%-15s - %-60s", eptappCnxModeMap[i].name, eptappCnxModeMap[i].info));
      i++;
   }
}

/***************************************************************************
* Function Name: dispCodecTable
* Description  : displays a list of possible codecs to set as cnxParm.
* Parameters   : none.
* Returns      : none.
****************************************************************************/

static void dispCodecTable()
{
   /* i = 1 is for offset */
   int i = 1;

   dispInfo("codec", "set codec");

   LOG(("<codec>              Comments:"));

   while (eptappCodecMap[i].codecType != CODEC_MAX_TYPES)
   {
      LOG(("%-20s - %-40s", eptappCodecMap[i].name, eptappCodecMap[i].info));
      i++;
   }
}

/***************************************************************************
* Function Name: dispPeriodTable
* Description  : displays a list of possible pack period to set as cnxParm.
* Parameters   : none.
* Returns      : none.
****************************************************************************/

static void dispPeriodTable()
{
   int i = 0;

   dispInfo("period", "set period");

   LOG(("<period>        Comments:"));
   while ( eptappPeriodMap[i].period != CODEC_PTIME_ANY )
   {
      LOG(("%-15s - %-25s", eptappPeriodMap[i].name, eptappPeriodMap[i].info));
      i++;
   }
}


/***************************************************************************
* Function Name: dispPayloadTable
* Description  : displays a list of possible payload types to set for a codec.
* Parameters   : none.
* Returns      : none.
****************************************************************************/
static void dispPayloadTable()
{
   int i = 0;

   dispInfo("payType", "set payType");

   LOG(("<payType>        Comments:"));
   while ( eptappPayloadMap[i].payType != RTP_PAYLOAD_INVALID )
   {
      LOG(("%-15s - %-25s", eptappPayloadMap[i].name, eptappPayloadMap[i].info));
      i++;
   }
}


#if BRCM_EPTAPP_ANNOUNCEMENT_SUPPORT
/***************************************************************************
* Function Name: dispVasTable
* Description  : displays a list of possible commands to send to endpointL.
* Parameters   : none.
* Returns      : none.
****************************************************************************/
static void dispVasTable()
{
   int i = 0;

   dispInfo("vas", "eptvas");

   LOG(("<cmd>            Comments:"));

   while (eptappVasMap[i].eptVas != VAS_LAST)
   {
      LOG(("%-18s - %-40s", eptappVasMap[i].name, eptappVasMap[i].info));
      i++;
   }
}

#endif


#if BRCM_VOICE_RECORDING_SUPPORT
/***************************************************************************
* Function Name: dispVrsTable
* Description  : displays a list of possible commands to send to endpointL.
* Parameters   : none.
* Returns      : none.
****************************************************************************/
static void dispVrsTable()
{
   int i = 0;

   dispInfo("vrs", "eptvrs");

   LOG(("<cmd>                Comments:"));

   while (eptappVrsMap[i].eptVrs != VRS_LAST)
   {
      LOG(("%-18s - %-40s", eptappVrsMap[i].name, eptappVrsMap[i].info));
      i++;
   }
}
#endif

/***************************************************************************
* Function Name: dispInfo
* Description  : displays help info for "help X" commands.
* Parameters   : argument, command
* Returns      : none.
****************************************************************************/

static void dispInfo( char *arg, char *command )
{
   LOG(("Use one of the following in place of <%s> in the voice eptapp %s command:", arg, command));
}


/***************************************************************************
* Function Name: dispHelp
* Description  : displays command syntax.
* Parameters   : none.
* Returns      : none.
****************************************************************************/

static void dispHelp()
{
   int i = 0;

   LOG(("--------------------------------------------------"));
   LOG(("Command syntax: "));
   LOG(("voice eptapp help                       -  show command syntax"));
   LOG(("   voice eptapp help signal             -  show available signals"));
   LOG(("   voice eptapp help cnxMode            -  show available cnx modes"));
   LOG(("   voice eptapp help codec              -  show supported codecs"));
   LOG(("   voice eptapp help period             -  show supported packetization periods"));
   LOG(("   voice eptapp help payType            -  show supported payload types"));
#if BRCM_EPTAPP_ANNOUNCEMENT_SUPPORT
   LOG(("   voice eptapp help vas                -  show supported vas commands"));
#endif
#if BRCM_VOICE_RECORDING_SUPPORT
   LOG(("   voice eptapp help vrs                -  show supported vrs commands"));
#endif
   LOG((" "));
   LOG(("voice eptapp loglevel <0-8>                            -  set eptapp log level"));
   LOG(("voice eptapp show <cnxId|All|hookStatus>               -  show connection parameters or FXO hook status"));
   LOG(("voice eptapp createcnx <lineId> <cnxId>                -  create a connection"));
   LOG(("voice eptapp modifycnx <lineId> <cnxId>                -  modify a connection"));
   LOG(("voice eptapp deletecnx <lineId> <cnxId>                -  delete a connection"));
   LOG(("voice eptapp eptsig <lineId> <cnxId> <signal> <value>  -  send signal in ingress direction on cnxId from endpoint"));
   LOG(("voice eptapp eptsig <lineId>   -1    <signal> <value>  -  send signal in egress direction to endpoint"));
#if BRCM_EPTAPP_ANNOUNCEMENT_SUPPORT
   LOG(("voice eptapp vas <open>   <lineId> <cnxId> <file_name> -  open file for voice announcment"));
   LOG(("voice eptapp vas <play>   <cnxId>                      -  play voice announcment"));
   LOG(("voice eptapp vas <pause>  <cnxId>                      -  pause voice announcment"));
   LOG(("voice eptapp vas <resume> <cnxId>                      -  resume voice announcment"));
   LOG(("voice eptapp vas <stop>   <cnxId>                      -  stop voice announcment"));
   LOG(("voice eptapp vas <close>  <cnxId>                      -  close voice announcment"));
#endif
#if BRCM_VOICE_RECORDING_SUPPORT
   LOG(("voice eptapp vrs <start>  <cnxId> <file_path_name>     -  start voice recording"));
   LOG(("voice eptapp vrs <stop>   <cnxId>                      -  stop voice recording"));
#endif
   LOG((""));
   LOG(("voice eptapp set <cnxId> <param> <arg1> <arg2>... - set connection parameters"));
   LOG(("   %-15s %-25s:", "Parameter", "Possible value" ));
   while( eptappSetMap[i].eptappSetFunc != NULL )
   {
      LOG(("   %-15s %-25s - %-40s",eptappSetMap[i].name, eptappSetMap[i].args, eptappSetMap[i].info));
      i++;
   }
   LOG(("--------------------------------------------------"));
}

/***************************************************************************
* Function Name: showAll
* Description  : show the create cnx params for all created connections.
* Parameters   : cmdLine.
* Returns      : none.
****************************************************************************/

static void showAll()
{
   int i;

   /* Display cnx param for cnx i */
   for ( i = 0; i < MAX_NUM_CNX; i++ )
   {
      dispCnxParm(i);
   }
}

/***************************************************************************
* Function Name: showOne
* Description  : show the create cnx params for specified cnx.
* Parameters   : cmdLine.
* Returns      : none.
****************************************************************************/

static void showOne( char *cmdLine )
{
   int cnxId;

   char *number;
   char *cp;

   cp = strdup( cmdLine );

   /* strip off "show" from cp (cmdLine) */
   strtok( cp, " " );

   /* num = specified cnxId from input */
   number = strtok( NULL, " \n" );

   cnxId = atoi(number);
   if ( isCnxIdValid(cnxId) == FALSE )
   {
      LOG(("Invalid cnxId"));
   }
   else
   {
      dispCnxParm(cnxId);
   }

   free( cp );
}

/***************************************************************************
* Function Name: dispCnxParm
* Description  : displays the cnx parm of the indexed cnx.
* Parameters   : cmdLine.
* Returns      : none.
****************************************************************************/

static void dispCnxParm( int index )
{
   int i, j, k;
   char num[10] = { 0 };

   LOG(("Connection Parms for Connection %d:",index));
   LOG(("-----------------------------------"));

   /* Displays whether the cnx is on */
   if ( eptappCnxInfo[index].cnxOn )
   {
      LOG(("Connection %d is connected", index));
   }
   else
   {
      LOG(("Connection %d is not connected", index));
   }

   /* Display RTP destination info */
   dispLine("RTP Destination IP address", eptappCnxInfo[index].destIPaddr);
   snprintf( num, sizeof(num) - 1, "%d", eptappCnxInfo[index].destPortNum );
   dispLine("RTP Destination port #", num);

   /* Display RTP source info */
   dispLine("RTP Source IP address", eptappCnxInfo[index].srcIPaddr);
   snprintf( num, sizeof(num) - 1, "%d", eptappCnxInfo[index].srcPortNum );
   dispLine("RTP Source port #", num);

   /* Get the index of the enum of which cnxMode is being used */
   for ( i = 0; i < NUM_CNX_MODE; i++ )
   {
      if ( eptappCnxInfo[index].cnxParameters.mode == eptappCnxModeMap[i].eptCnxMode )
      break;
   }

   dispLine("Connection mode", (char*)eptappCnxModeMap[i].name);

   /* List of codecs (send) */
   for ( i = 0; i < numCodecsSet[SEND][index]; i++ )
   {
      /* Get the index of the enum of which codec is being used */
      for ( j = 0; j < NUM_CODEC_TYPE; j++ )
      {
         if ( eptappCnxInfo[index].cnxParameters.cnxParmList.send.codecs[i].type == eptappCodecMap[j].codecType )
         break;
      }

      if ( i == 0 )
      {
         LOG(("List of Codecs(send)               : codec[%d]: %s - %s", i, eptappCodecMap[j].name, eptappCodecMap[j].info));
      }
      else
      {
         LOG(("                                   : codec[%d]: %s - %s", i, eptappCodecMap[j].name, eptappCodecMap[j].info));
      }
   }
   if ( i == 0 )
   {
      LOG(("List of Codecs(send)               : None"));
   }

   /* List of codecs (recv) */
   for ( i = 0; i < numCodecsSet[RECV][index]; i++ )
   {
      /* Get the index of the enum of which codec is being used */
      for ( j = 0; j < NUM_CODEC_TYPE; j++ )
      {
         if ( eptappCnxInfo[index].cnxParameters.cnxParmList.recv.codecs[i].type == eptappCodecMap[j].codecType )
         break;
      }
      if ( i == 0 )
      {
         LOG(("List of Codecs(recv)               : codec[%d]: %s - %s", i, eptappCodecMap[j].name, eptappCodecMap[j].info));
      }
      else
      {
         LOG(("                                   : codec[%d]: %s - %s", i, eptappCodecMap[j].name, eptappCodecMap[j].info));
      }
   }
   if ( i == 0 )
   {
      LOG(("List of Codecs(recv)               : None"));
   }
   snprintf( num, sizeof(num) - 1, "%d", numCodecsSet[SEND][index] );
   dispLine("Number of Codecs (Send)", num);
   snprintf( num, sizeof(num) - 1, "%d", numCodecsSet[RECV][index] );
   dispLine("Number of Codecs (Recv)", num);
   snprintf( num, sizeof(num) - 1, "%d", eptappCnxInfo[index].cnxParameters.cnxParmList.send.numPeriods );
   dispLine("Number of Periods (Send)", num);
   snprintf( num, sizeof(num) - 1, "%d", eptappCnxInfo[index].cnxParameters.cnxParmList.recv.numPeriods );
   dispLine("Number of Periods (Recv)", num);


   /* Payload type for send */
   for ( i = 0; i < numCodecsSet[SEND][index]; i++ )
   {
      /* j contains index of the name of the codec */
      for ( j = 0; j < NUM_CODEC_TYPE; j++ )
      {
         if ( eptappCnxInfo[index].cnxParameters.cnxParmList.send.codecs[i].type == eptappCodecMap[j].codecType )
         break;
      }
      /* i contains index of the set codec */
      /* k contains index of the payload type */
      for ( k = 0; k < NUM_PAYLOAD_TYPE; k++ )
      {
         if ( eptappCnxInfo[index].cnxParameters.cnxParmList.send.codecs[i].rtpPayloadType == eptappPayloadMap[k].payType )
         break;
      }
      if ( i == 0 )
      {
         LOG(("Payload type (send)                : Codec %s: %s", eptappCodecMap[j].name, eptappPayloadMap[k].name));
      }
      else
      {
         LOG(("                                   : Codec %s: %s", eptappCodecMap[j].name, eptappPayloadMap[k].name));
      }
   }
   if ( i == 0 )
   {
      LOG(("Payload type (send)                : None"));
   }

   /* Payload type for recv */
   for ( i = 0; i < numCodecsSet[SEND][index]; i++ )
   {
      /* j contains index of the name of the codec */
      for ( j = 0; j < NUM_CODEC_TYPE; j++ )
      {
         if ( eptappCnxInfo[index].cnxParameters.cnxParmList.recv.codecs[i].type == eptappCodecMap[j].codecType )
         break;
      }
      /* i contains index of the set codec */
      /* k contains index of the payload type */
      for ( k = 0; k < NUM_PAYLOAD_TYPE; k++ )
      {
         if ( eptappCnxInfo[index].cnxParameters.cnxParmList.recv.codecs[i].rtpPayloadType == eptappPayloadMap[k].payType )
         break;
      }
      if ( i == 0 )
      {
         LOG(("Payload type (recv)                : Codec %s: %s", eptappCodecMap[j].name, eptappPayloadMap[k].name));
      }
      else
      {
         LOG(("                                   : Codec %s: %s", eptappCodecMap[j].name, eptappPayloadMap[k].name));
      }
   }
   if ( i == 0 )
   {
      LOG(("Payload type (recv)                : None"));
   }



   /* Packetization period for send */
   for ( i = 0; i < numCodecsSet[SEND][index]; i++ )
   {
      /* j contains index of the name of the codec */
      for ( j = 0; j < NUM_CODEC_TYPE; j++ )
      {
         if ( eptappCnxInfo[index].cnxParameters.cnxParmList.send.codecs[i].type == eptappCodecMap[j].codecType )
         break;
      }
      /* i contains index of the set codec */
      /* k contains index of the pack period */
      for ( k = 0; k < NUM_PACK_PERIOD; k++ )
      {
         if ( eptappCnxInfo[index].cnxParameters.cnxParmList.send.period[i] == eptappPeriodMap[k].period )
         break;
      }
      if ( i == 0 )
      {
         LOG(("Packetization period (send)        : Codec %s: %s ms", eptappCodecMap[j].name, eptappPeriodMap[k].name));
      }
      else
      {
         LOG(("                                   : Codec %s: %s ms", eptappCodecMap[j].name, eptappPeriodMap[k].name));
      }
   }
   if ( i == 0 )
   {
      LOG(("Packetization period (send)        : None"));
   }

   /* Packetization period for recv */
   for ( i = 0; i < numCodecsSet[RECV][index]; i++ )
   {
      /* j contains index of the name of the codec */
      for ( j = 0; j < NUM_CODEC_TYPE; j++ )
      {
         if ( eptappCnxInfo[index].cnxParameters.cnxParmList.recv.codecs[i].type == eptappCodecMap[j].codecType )
         break;
      }
      /* i contains index of the set codec */
      /* k contains index of the pack period */

      for ( k = 0; k < NUM_PACK_PERIOD; k++ )
      {
         if ( eptappCnxInfo[index].cnxParameters.cnxParmList.recv.period[i] == eptappPeriodMap[k].period )
         break;
      }
      if ( i == 0 )
      {
         LOG(("Packetization period (recv)        : Codec %s: %s ms", eptappCodecMap[j].name, eptappPeriodMap[k].name));
      }
      else
      {
         LOG(("                                   : Codec %s: %s ms", eptappCodecMap[j].name, eptappPeriodMap[k].name));
      }
   }
   if ( i == 0 )
   {
      LOG(("Packetization period (recv)        : None"));
   }

   /* ECAN */
   if ( eptappCnxInfo[index].cnxParameters.echocancel == 1 )
      dispLine("ECAN", "on");
   else if ( eptappCnxInfo[index].cnxParameters.echocancel == 0 )
      dispLine("ECAN", "off");
   else
      dispLine("ECAN", "error");

   /* Silence */
   if ( eptappCnxInfo[index].cnxParameters.silence == 0 )
      dispLine("VAD", "off");
   else if ( eptappCnxInfo[index].cnxParameters.silence == 1 )
      dispLine("VAD", "transparent");
   else if ( eptappCnxInfo[index].cnxParameters.silence == 2 )
      dispLine("VAD", "conservative");
   else if ( eptappCnxInfo[index].cnxParameters.silence == 3 )
      dispLine("VAD", "aggressive");
   else
      dispLine("VAD", "error");
   /* Comfort noise */
   if ( eptappCnxInfo[index].cnxParameters.comfortNoise == 0 )
      dispLine("CNG", "off");
   else if ( eptappCnxInfo[index].cnxParameters.comfortNoise == 1 )
      dispLine("CNG", "white noise");
   else if ( eptappCnxInfo[index].cnxParameters.comfortNoise == 2 )
      dispLine("CNG", "hot noise");
   else if ( eptappCnxInfo[index].cnxParameters.comfortNoise == 3 )
      dispLine("CNG", "Appendix II CNG");
   else
      dispLine("CNG", "error");

   /* Presv fax*/
   if ( eptappCnxInfo[index].cnxParameters.preserveFaxMode == 1 )
      dispLine("Preserve fax mode", "does not switch cnx to fax mode if already in fax mode");
   else if ( eptappCnxInfo[index].cnxParameters.preserveFaxMode == 0 )
      dispLine("Preserve fax mode", "off");
   else
      dispLine("Preserve fax mode", "error");

   /* Sec header size */
   snprintf( num, sizeof(num) - 1, "%u", eptappCnxInfo[index].cnxParameters.secHdrSize );
   dispLine("Security header size", num);

   /* Data mode */
   if ( eptappCnxInfo[index].cnxParameters.dataMode == EPDATAMODE_NONE )
      dispLine("Data mode", "none");
   else if ( eptappCnxInfo[index].cnxParameters.dataMode == EPDATAMODE_VBD )
      dispLine("Data mode", "VBD (Voice Band Data)");
   else if ( eptappCnxInfo[index].cnxParameters.dataMode == EPDATAMODE_T38 )
      dispLine("Data mode", "T38 fax relay");
   else if ( eptappCnxInfo[index].cnxParameters.dataMode == EPDATAMODE_T38_MUTE )
      dispLine("Data mode", "T38 fax relay but mute until codec explicitly switched to T38");
   else
      dispLine("Data mode", "error");

   /* Auto encoder */
   if ( eptappCnxInfo[index].cnxParameters.autoEncoder == EPAUTOENC_OFF )
      dispLine("Auto encoder", "off");
   else if ( eptappCnxInfo[index].cnxParameters.autoEncoder == EPAUTOENC_ON )
      dispLine("Auto encoder", "on");
   else
      dispLine("Auto encoder", "error");

   /* VBD param */
   if ( eptappCnxInfo[index].cnxParameters.vbdparam.vbdMode == EPVBDMODE_LEGACY )
      dispLine("VBD Mode", "Legacy VBD mode");
   else if ( eptappCnxInfo[index].cnxParameters.vbdparam.vbdMode == EPVBDMODE_V152 )
      dispLine("VBD Mode", "V.152 mode");
   else if ( eptappCnxInfo[index].cnxParameters.vbdparam.vbdMode == EPVBDMODE_NONE )
      dispLine("VBD Mode", "None");
   else
      dispLine("VBD Mode", "error");

   /* DTMF relay type */
   if ( eptappCnxInfo[index].cnxParameters.digitRelayType == EPDTMFRFC2833_DISABLED )
      dispLine("RFC4733 DTMF relay", "disabled");
   else if ( eptappCnxInfo[index].cnxParameters.digitRelayType == EPDTMFRFC2833_ENABLED )
      dispLine("RFC4733 DTMF relay", "enabled");
   else if ( eptappCnxInfo[index].cnxParameters.digitRelayType == EPDTMFRFC2833_SUBTRACT )
      dispLine("RFC4733 DTMF relay", "enabled with DTMF tone subtraction feature");
   else
      dispLine("RFC4733 DTMF relay", "error");

#if XCFG_EVS_SUPPORT
   /* EVS configs */
   LOG(("EVS configs => ptime:%d bwidth:%d mode:%d vbr:%d \n", 
         eptappCnxInfo[index].cnxParameters.evsConfig.ptime,
         eptappCnxInfo[index].cnxParameters.evsConfig.mode,
         eptappCnxInfo[index].cnxParameters.evsConfig.vbr ));
#endif

   LOG((" "));
}

/***************************************************************************
* Function Name: dispCaps
* Description  : displays the supplied capabilities
* Parameters   : cmdLine
* Returns      : none.
****************************************************************************/
static void dispCaps( EPZCAP *caps )
{
   char *space = NULL;

   if (caps != NULL)
   {
      LOG(("pCap:\t\t\t0x%x\t0x%x", caps->pCap[0], caps->pCap[1]));
      LOG(("\n"));
      for (int i = 0; i < CODEC_MAX_TYPES && eptappCodecMap[i].codecType != CODEC_MAX_TYPES; i++)
      {
         space = "";
         if (strlen(eptappCodecMap[i].name) < 7)
         {
            space = "\t";
         }
         LOG(("%s:\t\t%s%s", eptappCodecMap[i].name, space, caps->codecCap[i] ? "Supported" : "Not Supported"));
      }
      LOG(("\n"));
      LOG(("nteCap:\t\t\t0x%x", caps->nteCap));
      LOG(("Echo cancellation:\t%s", caps->eCap ? "Supported" : "Not Supported"));
      LOG(("Silence Suppression:\t%s", caps->sCap ? "Supported" : "Not Supported"));
      LOG(("\n"));
      for (int i = 0; i < 16; i++)
      {
         LOG(("mCap [%d]:\t\t%d", i, caps->mCap[i]));
      }
      LOG(("\n"));
      
      for (int i = 0; i <= EPTYPE_NOSIG; i++)
      {
         if ( caps->endptType == eptypeMap[i].epType)
         {
            LOG(("endptType:\t\t%s", eptypeMap[i].name));
            break;
         }
         else if (i == EPTYPE_NOSIG && caps->endptType != eptypeMap[i].epType)
         {
            /* We have reached the end of endpoint type list and have not found the type.
             *  Should not happen, report Unknown
             */
            LOG(("endptType:\t\tUnknown"));
            break;         
         }
      }
         
      LOG(("clidType:\t\t%s", (caps->clidType == EPCLIDTYPE_FSK) ? "FSK" : "DTMF"));
      LOG(("clidData:\t\t%d %d", caps->clidData[0], caps->clidData[1]));
      LOG(("vbdCap:\t\t\t0x%x", caps->vbdCap));
      LOG(("redLvl:\t\t\t%d", caps->redLvl));
   }
}

/***************************************************************************
* Function Name: DispLine
* Description  : displays a formatted line for dispCnxParm.
* Parameters   : string, value.
* Returns      : none.
****************************************************************************/

static void dispLine( char* string, char* value )
{
   LOG(("%-35s: %s", string, value));
}


/***************************************************************************
* Function Name: setSignal
* Description  : send endpoint signal.
* Parameters   : first entry = lineId, second entry = signal, third entry = value.
* Returns      : int: 1 = success, 0 = error.
****************************************************************************/

static int setSignal( EPSIG signal, char* value, int lineId, int cnxId )
{
   int j;

   if ( isLineIdValid(lineId) == FALSE )
   {
      LOG(("Invalid lineId"));
      return (0);
   }

   endptObjState[lineId].lineId = lineId;

   /* Check whether value is on or off */
   for ( j = 0; eptappOffOnMap[j].name != NULL; j++ )
   {
      if ( strcasecmp(value, eptappOffOnMap[j].name) == 0 )
      {
         vrgEndptSignal( (ENDPT_STATE*)&endptObjState[lineId], cnxId, signal, j, -1, -1 , -1);
         return 1;
      }
   }
   /* Case in which value is neither "on" nor "off" but is still valid */
   if ( signal == EPSIG_CALLID )
   {
      unsigned long callid = (unsigned long)value;
      vrgEndptSignal( (ENDPT_STATE*)&endptObjState[lineId], cnxId, signal, callid, -1, -1 , -1);
      return 1;
   }

   if ( eptappOffOnMap[j].name == NULL && signal != EPSIG_CALLID )
   {
      LOG(("<value> must be either \"on\" or \"off\""));
      return (0);
   }
   return 1;
}


/***************************************************************************
* Function Name: eptappSetCnxDefaults
* Description  : sets default cnx values for specified cnx.
* Parameters   : argument array: [0] = null; cnxId.
* Returns      : int: 1 = success, 0 = error.
****************************************************************************/

static int eptappSetCnxDefaults( char **arg, int cnxId )
{
   LOG(("Setting default values for cnx %d", cnxId));

   strncpy( eptappCnxInfo[cnxId].destIPaddr, "0.0.0.0", MAX_LENGTH_IPADDR);
   eptappCnxInfo[cnxId].destIPaddr[MAX_LENGTH_IPADDR-1] = '\0';
   strncpy( eptappCnxInfo[cnxId].srcIPaddr, "0.0.0.0", MAX_LENGTH_IPADDR);
   eptappCnxInfo[cnxId].srcIPaddr[MAX_LENGTH_IPADDR-1] = '\0';
   eptappCnxInfo[cnxId].destPortNum = 0;
   eptappCnxInfo[cnxId].srcPortNum = 0;
   eptappCnxInfo[cnxId].cnxParameters.mode = EPCNXMODE_SNDO;
   eptappCnxInfo[cnxId].cnxParameters.cnxParmList.send.codecs[0].type = CODEC_PCMU;
   eptappCnxInfo[cnxId].cnxParameters.cnxParmList.recv.codecs[0].type = CODEC_PCMU;
   eptappCnxInfo[cnxId].cnxParameters.cnxParmList.send.codecs[0].rtpPayloadType = RTP_PAYLOAD_PCMU;
   eptappCnxInfo[cnxId].cnxParameters.cnxParmList.recv.codecs[0].rtpPayloadType = RTP_PAYLOAD_PCMU;
   eptappCnxInfo[cnxId].cnxParameters.cnxParmList.send.numCodecs = 1;
   eptappCnxInfo[cnxId].cnxParameters.cnxParmList.recv.numCodecs = 1;
   eptappCnxInfo[cnxId].cnxParameters.cnxParmList.send.numPeriods = 1;
   eptappCnxInfo[cnxId].cnxParameters.cnxParmList.recv.numPeriods = 1;
   eptappCnxInfo[cnxId].cnxParameters.cnxParmList.send.period[0] = CODEC_PTIME_20;
   eptappCnxInfo[cnxId].cnxParameters.cnxParmList.recv.period[0] = CODEC_PTIME_20;
   eptappCnxInfo[cnxId].cnxParameters.echocancel = 1;
   eptappCnxInfo[cnxId].cnxParameters.silence = 0;
   eptappCnxInfo[cnxId].cnxParameters.comfortNoise = 0;
   eptappCnxInfo[cnxId].cnxParameters.preserveFaxMode = 0;
   eptappCnxInfo[cnxId].cnxParameters.secHdrSize = 0;
   eptappCnxInfo[cnxId].cnxParameters.dataMode = EPDATAMODE_NONE;
   eptappCnxInfo[cnxId].cnxParameters.autoEncoder = EPAUTOENC_OFF;
   eptappCnxInfo[cnxId].cnxParameters.vbdparam.vbdMode = EPVBDMODE_NONE;
   eptappCnxInfo[cnxId].cnxParameters.digitRelayType = EPDTMFRFC2833_DISABLED;
   eptappCnxInfo[cnxId].cnxParameters.evsConfig.ptime = CODEC_PTIME_20;
   eptappCnxInfo[cnxId].cnxParameters.evsConfig.mode = 0;
   eptappCnxInfo[cnxId].cnxParameters.evsConfig.vbr = 0;
   numCodecsSet[SEND][cnxId] = 1;
   numCodecsSet[RECV][cnxId] = 1;

   return 1;
}


/***************************************************************************
* Function Name: eptappSetRtpDest
* Description  : sets RTP Dest for specified cnx.
* Parameters   : arg array: [0] IPaddr, [1] = port#; cnxId.
* Returns      : int: 1 = success, 0 = error.
****************************************************************************/

static int eptappSetRtpDest( char **arg, int cnxId )
{
   strncpy( eptappCnxInfo[cnxId].destIPaddr, arg[0], MAX_LENGTH_IPADDR);
   eptappCnxInfo[cnxId].destIPaddr[MAX_LENGTH_IPADDR-1] = '\0';
   LOG(("Destination IP addr for connection %d is set to %s", cnxId, eptappCnxInfo[cnxId].destIPaddr));
   eptappCnxInfo[cnxId].destPortNum = atoi(arg[1]);
   LOG(("Destination Port # for connection %d is set to %d", cnxId, eptappCnxInfo[cnxId].destPortNum));
   return 1;
}

/***************************************************************************
* Function Name: eptappSetRtpSrc
* Description  : sets RTP Src for specified cnx.
* Parameters   : argument array: [0] IPaddr, [1] = port#; cnxId.
* Returns      : int: 1 = success, 0 = error.
****************************************************************************/

static int eptappSetRtpSrc( char **arg, int cnxId )
{
   strncpy( eptappCnxInfo[cnxId].srcIPaddr, arg[0], MAX_LENGTH_IPADDR);
   eptappCnxInfo[cnxId].srcIPaddr[MAX_LENGTH_IPADDR-1] = '\0';
   LOG(("Source IP addr for connection %d is set to %s", cnxId, eptappCnxInfo[cnxId].srcIPaddr));
   eptappCnxInfo[cnxId].srcPortNum = atoi(arg[1]);
   LOG(("Source Port # for connection %d is set to %d", cnxId, eptappCnxInfo[cnxId].srcPortNum));
   return 1;
}

/***************************************************************************
* Function Name: eptappSetMode
* Description  : sets VBD Mode for specified cnx.
* Parameters   : argument array: [0] = mode.
* Returns      : int: 1 = success, 0 = error.
****************************************************************************/

static int eptappSetMode( char **arg, int cnxId )
{
   int i;

   /* Go through table to check to see if correct mode is entered */
   for ( i = 0; eptappCnxModeMap[i].eptCnxMode != EPCNXMODE_MAX ; i++ )
   {
      if ( strcasecmp(arg[0], eptappCnxModeMap[i].name) == 0 )
      {
         eptappCnxInfo[cnxId].cnxParameters.mode = eptappCnxModeMap[i].eptCnxMode;
         LOG(("Connection Mode for connection %d is set to %s", cnxId, eptappCnxModeMap[i].info));
         return 1;
      }
   }
   /* If eptCnxMode == EPCNXMODE_MAX, we've reached end of table without finding a match */
   if ( eptappCnxModeMap[i].eptCnxMode == EPCNXMODE_MAX )
   {
      LOG(("Wrong mode is used"));
      dispCnxModeTable();
   }
   return (0);
}

/***************************************************************************
* Function Name: eptappSetCodec
* Description  : sets codec for specified cnx.
* Parameters   : argument array: [0] = send|recv, [1] codec 1, [2] codec 2, ...
* Returns      : int: 1 = success, 0 = error.
****************************************************************************/

static int eptappSetCodec( char **arg, int cnxId )
{
   int i, j, k = 0;
   int numCodecArgs;

   for ( i = 0; eptappSendRecvMap[i] != NULL; i++ )
   {
      /* Check to see if sor is either send or recv */
      if ( strcasecmp(arg[0], eptappSendRecvMap[i]) == 0 )
      {
         /* Get the number of codecs to set */
         for ( j = 0; j < MAX_NUM_ARG && (arg[j] != NULL); j++ );

         /* -1 is for offset from send|recv value */
         numCodecArgs = j - 1;
         LOG(("numCodecArgs = %d", numCodecArgs));

         /* Reset numCodecsSet[SEND][cnxId] to 0 */
         numCodecsSet[i][cnxId] = 0;

         /* Try to set codec for each codec user has entered */
         for ( j = 0; j < numCodecArgs; j++ )
         {
            for ( k = 0; k < NUM_CODEC_TYPE; k++ )
            {
               /* The +1 is an offset to begin searching from first index where codec may be entered */
               if( strcasecmp(eptappCodecMap[k].name, arg[j+1]) == 0 )
               {
                  switch( i )
                  {
                     case SEND:
                     {
                        eptappCnxInfo[cnxId].cnxParameters.cnxParmList.send.codecs[j].type = eptappCodecMap[k].codecType;
                        LOG(("codec[%d] (send) for cnx %d is set to %s", j, cnxId, eptappCodecMap[k].info));
                        numCodecsSet[SEND][cnxId]++;
                        break;
                     }
                     case RECV:
                     {
                        eptappCnxInfo[cnxId].cnxParameters.cnxParmList.recv.codecs[j].type = eptappCodecMap[k].codecType;
                        LOG(("codec[%d] (recv) for cnx %d is set to %s", j, cnxId, eptappCodecMap[k].info));
                        numCodecsSet[RECV][cnxId]++;
                        break;
                     }
                     default:
                     break;
                  }
                  break;
               }
            }
            if(k >= NUM_CODEC_TYPE)
            {
               LOG(("No match for codec: %s", arg[j+1]));
               dispCodecTable();
               return 0;
            }
         }
         /* Check to see if we've gone through whole table */
         if ( eptappCodecMap[k].codecType == CODEC_MAX_TYPES )
         {
            LOG(("Wrong codec type (%s) entered: %s", eptappSendRecvMap[i], arg[j+1]));
            dispCodecTable();
            return (0);
         }

         return 1;
      }
   }
   LOG(("Either send or recv must be used"));
   return (0);
}

/***************************************************************************
* Function Name: eptappSetNumCodecs
* Description  : sets number of codecs for specified cnx.
* Parameters   : argument array: [0] = send|recv, [1] = num; cnxId.
* Returns      : int: 1 = success, 0 = error.
****************************************************************************/

static int eptappSetNumCodecs( char **arg, int cnxId )
{
   int i;
   int numCodecsToSet = atoi(arg[1]);

   for ( i = 0; eptappSendRecvMap[i] != NULL; i++ )
   {
      /* Check to see either send or recv */
      if ( strcasecmp(arg[0], eptappSendRecvMap[i]) == 0 )
      {
         /* See if num entered == numCodecsSet[i][cnxId], if so, do nothing */
         if ( numCodecsToSet == numCodecsSet[i][cnxId] )
         {
            LOG(("Number entered (%d) is the same as the previous number of codecs set (%d)", numCodecsToSet, numCodecsSet[i][cnxId]));
            return 1;
         }
         else
         {
            switch( i )
            {
               case SEND:
               {
                  eptappCnxInfo[cnxId].cnxParameters.cnxParmList.send.numCodecs = numCodecsToSet;
                  LOG(("Number of Codecs (send) is set to %d", numCodecsToSet));
                  numCodecsSet[SEND][cnxId] = numCodecsToSet;
                  break;
               }
               case RECV:
               {
                  eptappCnxInfo[cnxId].cnxParameters.cnxParmList.recv.numCodecs = numCodecsToSet;
                  LOG(("Number of Codecs (recv) is set to %d", numCodecsToSet));
                  numCodecsSet[RECV][cnxId] = numCodecsToSet;
                  break;
               }
               default:
               break;
            }
            return 1;
         }
      }
   }
   LOG(("Either send or recv must be used"));
   return (0);
}

/***************************************************************************
* Function Name: eptappSetNumPeriods
* Description  : sets number of codecs for specified cnx.
* Parameters   : argument array: [0] = send|recv, [1] = num; cnxId.
* Returns      : int: 1 = success, 0 = error.
****************************************************************************/

static int eptappSetNumPeriods( char **arg, int cnxId )
{
   int i;
   int numPeriods = atoi(arg[1]);

   for ( i = 0; eptappSendRecvMap[i] != NULL; i++ )
   {
      /* Check to see if either send or recv */
      if ( strcasecmp(arg[0], eptappSendRecvMap[i]) == 0 )
      {
         switch( i )
         {
            case SEND:
            {
               eptappCnxInfo[cnxId].cnxParameters.cnxParmList.send.numPeriods = numPeriods;
               break;
            }
            case RECV:
            {
               eptappCnxInfo[cnxId].cnxParameters.cnxParmList.recv.numPeriods = numPeriods;
               break;
            }
            default:
            break;
         }
         LOG(("Number of Periods (%s) is set to %d", eptappSendRecvMap[i], numPeriods));
         return 1;
      }
   }
   LOG(("Either send or recv must be used"));
   dispHelp();
   return (0);
}


/***************************************************************************
* Function Name: eptappSetPayload
* Description  : sets payload type for codec index
* Parameters   : argument array: [0] = send|recv, [1] = payload type,
*                [2] = codecNum; cnxId.
* Returns      : int: 1 = success, 0 = error.
****************************************************************************/

static int eptappSetPayload( char **arg, int cnxId )
{
   int i, j;
   int index = atoi(arg[2]);

   for ( i = 0; eptappSendRecvMap[i] != NULL; i++ )
   {
      /* Check to see if either send or recv */
      if ( strcasecmp(arg[0], eptappSendRecvMap[i]) == 0 )
      {
         /* Check to see if index is within the numCodecsSet[i][cnxId] */
         if ( (index + 1 <= numCodecsSet[i][cnxId]) && index >= 0 )
         {
            for ( j = 0; j < NUM_PAYLOAD_TYPE; j++ )
            {
               /* Check to see if period is entered correctly */
               if ( strcasecmp(arg[1], eptappPayloadMap[j].name) == 0 )
               {
                  switch ( i )
                  {
                     case SEND:
                     {
                        eptappCnxInfo[cnxId].cnxParameters.cnxParmList.send.codecs[index].rtpPayloadType = eptappPayloadMap[j].payType;
                        break;
                     }
                     case RECV:
                     {
                        eptappCnxInfo[cnxId].cnxParameters.cnxParmList.recv.codecs[index].rtpPayloadType = eptappPayloadMap[j].payType;
                        break;
                     }
                     default:
                     break;
                  }
                  LOG(("Payload Type (%s) for codec[%d] is set to %s", eptappSendRecvMap[i], index, eptappPayloadMap[j].name));
                  return 1;
               }
            }
            LOG(("Wrong Payload Type (%s) entered", eptappSendRecvMap[i]));
            dispPayloadTable();
            return (0);
         }
         else
         {
            LOG(("Index is out of bounds"));
            return (0);
         }
      }
   }
   LOG(("Either send or recv must be used"));
   return (0);
}



/***************************************************************************
* Function Name: eptappSetPackPeriod
* Description  : sets packetization period for specified cnx.
* Parameters   : argument array: [0] = send|recv, [1] = period, [2] = codecNum;
*                cnxId.
* Returns      : int: 1 = success, 0 = error.
****************************************************************************/

static int eptappSetPackPeriod( char **arg, int cnxId )
{
   int i, j;
   int index = atoi(arg[2]);

   for ( i = 0; eptappSendRecvMap[i] != NULL; i++ )
   {
      /* Check to see if either send or recv */
      if ( strcasecmp(arg[0], eptappSendRecvMap[i]) == 0 )
      {
         /* Check to see if index is within the numCodecsSet[i][cnxId] */
         if ( (index + 1 <= numCodecsSet[i][cnxId]) && index >= 0 )
         {
            for ( j = 0; j < NUM_PACK_PERIOD; j++ )
            {
               /* Check to see if period is entered correctly */
               if ( strcasecmp(arg[1], eptappPeriodMap[j].name) == 0 )
               {
                  switch ( i )
                  {
                     case SEND:
                     {
                        eptappCnxInfo[cnxId].cnxParameters.cnxParmList.send.period[index] = eptappPeriodMap[j].period;
                        break;
                     }
                     case RECV:
                     {
                        eptappCnxInfo[cnxId].cnxParameters.cnxParmList.recv.period[index] = eptappPeriodMap[j].period;
                        break;
                     }
                     default:
                     break;
                  }
                  LOG(("Packetization Period (%s) for codec[%d] is set to %s ms", eptappSendRecvMap[i], index, eptappPeriodMap[j].name));
                  return 1;
               }
            }
            LOG(("Wrong Packetization Period (%s) entered", eptappSendRecvMap[i]));
            dispPeriodTable();
            return (0);
         }
         else
         {
            LOG(("Index is out of bounds"));
            return (0);
         }
      }
   }
   LOG(("Either send or recv must be used"));
   return (0);
}

/***************************************************************************
* Function Name: eptappSetEcho
* Description  : sets echo for specified cnx.
* Parameters   : argument array: [0] = value.
* Returns      : int: 1 = success, 0 = error.
****************************************************************************/

static int eptappSetEcho( char **arg, int cnxId )
{
   int i;

   /* Check to see if value is either on or off */
   for ( i = 0; eptappOffOnMap[i].name != NULL; i++ )
   {
      if ( strcasecmp(arg[0], eptappOffOnMap[i].name) == 0 )
      {
         eptappCnxInfo[cnxId].cnxParameters.echocancel = eptappOffOnMap[i].value;
         LOG(("ECAN for connection %d is set to %s", cnxId, eptappOffOnMap[i].info));
         return 1;
      }
   }
   return (0);
}

/***************************************************************************
* Function Name: eptappSetSilence
* Description  : sets VAD for specified cnx.
* Parameters   : argument array: [0] = value.
* Returns      : int: 1 = success, 0 = error.
****************************************************************************/

static int eptappSetSilence( char **arg, int cnxId )
{
   int i;

   /* Check to see if value is entered correctly */
   for ( i = 0; eptappSilenceMap[i].name != NULL; i++)
   {
      if ( strcasecmp(arg[0], eptappSilenceMap[i].name) == 0 )
      {
         eptappCnxInfo[cnxId].cnxParameters.silence = eptappSilenceMap[i].value;
         LOG(("VAD for connection %d is set to %s", cnxId, eptappSilenceMap[i].info));
         return 1;
      }
   }
   return (0);
}

/***************************************************************************
* Function Name: eptappSetCmfrtNoise
* Description  : sets cmfrt noise settings for specified cnx.
* Parameters   : argument array: [0] = value.
* Returns      : int: 1 = success, 0 = error.
****************************************************************************/

static int eptappSetCmfrtNoise( char **arg, int cnxId )
{
   int i;

   for ( i = 0; eptappCmfrtNoiseMap[i].name != NULL; i++ )
   {
      /* Check to see if value is entered correctly */
      if ( strcasecmp(arg[0], eptappCmfrtNoiseMap[i].name) == 0 )
      {
         eptappCnxInfo[cnxId].cnxParameters.comfortNoise = eptappCmfrtNoiseMap[i].value;
         LOG(("CNG for connection %d is set to %s", cnxId, eptappCmfrtNoiseMap[i].info));
         return 1;
      }
   }
   LOG(("Wrong value is used"));
   dispHelp();
   return (0);
}

/***************************************************************************
* Function Name: eptappSetPresFax
* Description  : sets preserve fax settings for specified cnx.
* Parameters   : argument array: [0] = value.
* Returns      : int: 1 = success, 0 = error.
****************************************************************************/

static int eptappSetPresFax( char **arg, int cnxId )
{
   int i;

   for ( i = 0; eptappPresFaxMap[i].name != NULL; i++ )
   {
      /* Check to see if value is entered correctly */
      if ( strcasecmp(arg[0], eptappPresFaxMap[i].name) == 0 )
      {
         eptappCnxInfo[cnxId].cnxParameters.preserveFaxMode = eptappPresFaxMap[i].value;
         LOG(("Preserve Fax Mode for connection %d is set to %s", cnxId, eptappPresFaxMap[i].info));
         return 1;
      }
   }
   LOG(("Wrong value is used"));
   dispHelp();
   return (0);
}


/***************************************************************************
* Function Name: eptappSetDataMode
* Description  : sets data mode for specified cnx.
* Parameters   : argument array: [0] = value.
* Returns      : int: 1 = success, 0 = error.
****************************************************************************/

static int eptappSetDataMode( char **arg, int cnxId )
{
   int i;

   for ( i = 0; eptappDataModeMap[i].name != NULL; i++ )
   {
      /* Check to see if value is entered correctly */
      if ( strcasecmp(arg[0], eptappDataModeMap[i].name) == 0 )
      {
         eptappCnxInfo[cnxId].cnxParameters.dataMode = eptappDataModeMap[i].mode;
         LOG(("Data Mode for connection %d is set to %s", cnxId, eptappDataModeMap[i].info));
         return 1;
      }
   }
   LOG(("Wrong value is used"));
   dispHelp();
   return (0);
}

/***************************************************************************
* Function Name: eptappSetAutoEncoder
* Description  : sets auto encoder for specified cnx.
* Parameters   : argument array: [0] = value.
* Returns      : int: 1 = success, 0 = error.
****************************************************************************/

static int eptappSetAutoEncoder( char **arg, int cnxId )
{
   int i;

   for ( i = 0; eptappOffOnMap[i].name != NULL; i++ )
   {
      /* Check to see if value is entered correctly */
      if ( strcasecmp(arg[0], eptappOffOnMap[i].name) == 0 )
      {
         eptappCnxInfo[cnxId].cnxParameters.autoEncoder = eptappOffOnMap[i].value;
         LOG(("Auto Encoder for connection %d is set to %s", cnxId, eptappOffOnMap[i].info));
         return 1;
      }
   }
   LOG(("Wrong value is used"));
   dispHelp();
   return (0);
}

/***************************************************************************
* Function Name: eptappSetDTMFType
* Description  : sets DTMF Type for specified cnx.
* Parameters   : argument array: [0] = value.
* Returns      : int: 1 = success, 0 = error.
****************************************************************************/

static int eptappSetDTMFType( char **arg, int cnxId )
{
   int i;

   for ( i = 0; eptappDTMFTypeMap[i].name != NULL; i++ )
   {
      /* Check to see if value is entered correctly */
      if ( strcasecmp(arg[0], eptappDTMFTypeMap[i].name) == 0 )
      {
         eptappCnxInfo[cnxId].cnxParameters.digitRelayType = eptappDTMFTypeMap[i].type;
         LOG(("RFC4733 DTMF Relay for connection %d is set to %s", cnxId, eptappDTMFTypeMap[i].info));

      if ( strcasecmp("off", eptappDTMFTypeMap[i].name) == 0 )
      {
         eptappCnxInfo[cnxId].cnxParameters.namedPhoneEvts &= ~CODEC_NTE_DTMF;
         LOG(("RFC4733 namedPhoneEvts are unset=0x%x", eptappCnxInfo[cnxId].cnxParameters.namedPhoneEvts ));
      }
      else
      {
         eptappCnxInfo[cnxId].cnxParameters.namedPhoneEvts |= CODEC_NTE_DTMF;
         LOG(("RFC4733 namedPhoneEvts are set=0x%x", eptappCnxInfo[cnxId].cnxParameters.namedPhoneEvts ));
      }

         return 1;
      }
   }
   LOG(("Wrong value is used"));
   dispHelp();
   return (0);
}

/***************************************************************************
* Function Name: eptappSetRTCPIntMs
* Description  : sets rtcpinterval for specified cnx.
* Parameters   : argument array: [0] = value.
* Returns      : int: 1 = success, 0 = error.
****************************************************************************/

static int eptappSetRTCPIntMs( char **arg, int cnxId )
{

   char *value = NULL;

   value = strdup(arg[0]);

   if( value )
   {
      eptappCnxInfo[cnxId].cnxParameters.rtcpIntMs = atoi(value);
      LOG(("RTCP Interval for connection %d is set to %dms", cnxId, atoi(value)));
      free(value);
      return 1;
   }

   LOG(("Wrong value is used"));
   dispHelp();

   free(value);
   return (0);
}

/***************************************************************************
* Function Name: eptappSetLogLevel
* Description  : sets rtcpinterval for specified cnx.
* Parameters   : level value.
* Returns      : int: 1 = success, 0 = error.
****************************************************************************/
static int eptappSetLogLevel( char **arg )
{
   int  i;
   VOICE_LOGLEVEL level = VOICE_LOGLEVEL_ERROR;

   if( arg[0] )
   {
       level = (VOICE_LOGLEVEL)atoi(arg[0]);

       if( level >= 0 && level <= VOICE_LOGLEVEL_ALWAYS )
       {
          for ( i = 0; i < VOICE_MODULE_MAX; i++)
          {
              voiceSetLogLevel( i, level );
          }
          LOG(("Set loglevel to %d", level));
          return 1;
       }
   }

   LOGERROR(("Wrong value is used"));
   dispHelp();
   return (0);
}

/******************************************************************************
* FUNCTION:   signalHandler
*
* PURPOSE:    Signal handler for the SIP application
*
* PARAMETERS: sig    - signal number
*             siginfo- siginfo structure
*             notused- this parameter is not used
*
* RETURNS:    None
*
* NOTE:       The parameters should not be passed by the user
*             The parameters are passed when the registerd signal
*             handler is invoked.
*
*****************************************************************************/
void signalHandler( int sig, siginfo_t* siginfo, void* notused)
{
   /* Calling system() causes signal 17, SIGCHLD but this is completely fine */
   if ( sig == SIGCHLD )
   {
      pid_t chld_pid;

      do {
         chld_pid = waitpid( -1, NULL, WNOHANG );
      } while( chld_pid > 0 );

      return;
   }
   /* Print out the signal info */
   signalPrintInfo( sig, siginfo );

   /* Deinitialize the voice app */
   exceptionHandlerContext = 1;
   eptapp_stop();
}

/* use -20 to + 20 for adjusted priority ( minus values indicate increased priority ) */
static void changeProcessPriority( int adjustedPriority )
{
   int oldpriority;
   int ps;

   ps = getpid();
   oldpriority = getpriority(PRIO_PROCESS, ps);

   LOG(("Process %d priority is %d", ps, oldpriority));

   if (setpriority(PRIO_PROCESS, ps, adjustedPriority) == 0)
   {
      LOG(("Process %d: old priority %d, new priority %d", ps, oldpriority, adjustedPriority ));
   }
   else
   {
      LOG(("Process %d: couldn't change priority", ps));
   }
}

void cmd_usage( void )
{
   LOG(("Usage: voice [-h] <command> [arguments]"));
   LOG((" -h, this message"));
   LOG(("syntax: voice -m xxx -p xxx.xxx.xxx.xxx\n"));
}

static BOOL isLineIdValid( int lineId )
{
   if ( (lineId >= 0) && (lineId < vrgEndptGetNumEndpoints()) )
   {
      return TRUE;
   }
   else
   {
      return FALSE;
   }
}


static BOOL isCnxIdValid( int cnxId )
{
   if ( (cnxId >= 0) && (cnxId < MAX_NUM_CNX) )
   {
      return TRUE;
   }
   else
   {
      return FALSE;
   }
}



#define PACKET_PERIOD_MS               20
#define SAMPLES_PER_MS                 8     /* 8kHz sampling */
#define SAMPLES_PER_PACKET_PERIOD      (PACKET_PERIOD_MS * SAMPLES_PER_MS)
#define BYTES_PER_SAMPLE               2     /* 16-bit linear samples */

typedef struct RTPPACKET_FULL
{
   RTPPACKET hdr;
   unsigned short buf[SAMPLES_PER_PACKET_PERIOD];
} RTPPACKET_FULL;

