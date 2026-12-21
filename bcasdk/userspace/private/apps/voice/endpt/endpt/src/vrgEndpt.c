/****************************************************************************
*
*  <:copyright-BRCM:2009:proprietary:voice
*
*     Copyright (c) 2009 Broadcom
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
****************************************************************************
*    Filename: vrgEndpt.c
*
****************************************************************************
*    Description:
*
*      Voice Residential Gateway (VRG) Endpoint abstraction layer.
*
****************************************************************************/


/*
*****************************************************************************
** INCLUDE FILES
*****************************************************************************
*/

#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <pthread.h>
#include <string.h>
#include <str.h>

#include <endpoint_api.h>
#include <env.h>
#include <endpt.h>                     /* Endpoint include file */
#include <codec.h>                     /* codec map */

#include <boardhal.h>

#include <bosSem.h>
#include <bosTask.h>
#include <bosSocket.h>

#include <hapi_cmtd.h>                 /* CMTD Service */
#include <hapi_faxr.h>                 /* FXR Service */
#include <hapi_net.h>                  /* Net VHD API */
#include <hapi_rtp.h>                  /* RTP Service */
#include <hapi_swb.h>
#include <lhapiExtension.h>
#include <knl_framesync.h>

#include <hdspCmd.h>                   /* DSP interface */
#include <hdspInit.h>
#include <hdspVhd.h>

#include <classStm.h>                  /* CLASS state machine */
#include <istw.h>
#include <vrgEndptCfg.h>
#include <vrgLog.h>
#include <vrgProv.h>                   /* Endpoint provisioning */
#include <vrgRing.h>                   /* Provisioned Ring Cadences */

#include "vrgEndptPrivate.h"

#include <tpProfiles.h>

/*
*****************************************************************************
** CONSTANTS
*****************************************************************************
*/
#define RTP_PACKET_HDR_SIZE     12

/*
*****************************************************************************
** LOCAL VARIABLES
*****************************************************************************
*/
/* VRG command and event dispatcher task id variable */
BOS_TASK_ID vrgDispProcessTaskId;

/* VRG endpoint command Queue */
MEMCIRCBUFDRV vrgEptCmdQ;

/* VRG Event Queue */
MEMCIRCBUFDRV vrgEventQ;

/* Binary semaphore for synchronizing PSTN callback commands */
BOS_SEMLITE   vrgPstnSem;

#if VRG_ENDPT_CFG_DECTCALLMGR_SUPPORT
/* Binary semaphore for synchronizing DECT callback commands */
BOS_SEMLITE   vrgDectSem;
#endif

/* Binary semaphore for synchronizing NTE callback commands */
BOS_SEMLITE   vrgNteSem;

/* The purpose of this mutex is to ensure that the initialization and
 * deinitialization phase do not occur at the same time.
 */
static pthread_mutex_t endptInitDeinitLock = PTHREAD_MUTEX_INITIALIZER;
static BOOL endptInitialized = FALSE;

ENDPTZCONFIG endptConfig;


/*
** Mapping from PTE and CAS events to Endpoint events
*/
const EPZPTEDIGIT2EPEVTMAP digit2epevtMap[] =
{
   /* PTE event              EP event     CAS pulse evt */
   { HAPI_PTE_DTMFDDGT0,     EPEVT_DTMF0, 10                 },
   { HAPI_PTE_DTMFDDGT1,     EPEVT_DTMF1, 1                  },
   { HAPI_PTE_DTMFDDGT2,     EPEVT_DTMF2, 2                  },
   { HAPI_PTE_DTMFDDGT3,     EPEVT_DTMF3, 3                  },
   { HAPI_PTE_DTMFDDGT4,     EPEVT_DTMF4, 4                  },
   { HAPI_PTE_DTMFDDGT5,     EPEVT_DTMF5, 5                  },
   { HAPI_PTE_DTMFDDGT6,     EPEVT_DTMF6, 6                  },
   { HAPI_PTE_DTMFDDGT7,     EPEVT_DTMF7, 7                  },
   { HAPI_PTE_DTMFDDGT8,     EPEVT_DTMF8, 8                  },
   { HAPI_PTE_DTMFDDGT9,     EPEVT_DTMF9, 9                  },
   { HAPI_PTE_DTMFDDGTSTR,   EPEVT_DTMFS, CAS_CTL_EVENT_NONE },
   { HAPI_PTE_DTMFDDGTPND,   EPEVT_DTMFH, CAS_CTL_EVENT_NONE },
   { HAPI_PTE_DTMFDDGTA,     EPEVT_DTMFA, CAS_CTL_EVENT_NONE },
   { HAPI_PTE_DTMFDDGTB,     EPEVT_DTMFB, CAS_CTL_EVENT_NONE },
   { HAPI_PTE_DTMFDDGTC,     EPEVT_DTMFC, CAS_CTL_EVENT_NONE },
   { HAPI_PTE_DTMFDDGTD,     EPEVT_DTMFD, CAS_CTL_EVENT_NONE },
   { HAPI_PTE_DTMFDDGTERROR, EPEVT_NULL , CAS_CTL_EVENT_NONE }
};

/*
** Default Endpoint State
*/
VRG_ENDPT vrgEndpt[VRG_ENDPT_CFG_NUM_ENDPT];

/*
**  Note: If PSTN is enabled then we have an additional Endpoint which is of type
**  PSTN. However, this leads to the unusual situation that the number of endpoints
**  is actually greater than the number of possible connections. Thus, the size of
**  this array must be increased by 1 to compensate.
*/
CNXSTATE vrgCnxState[VRG_ENDPT_CFG_NUM_CNX+1];


/*
** Default Endpoint Capabilities
*/
EPZCAP vrgEndptCap[VRG_GLOBAL_CFG_MAX_NUM_DSP];
static const EPZCAP defaultVrgEndptCap =
{
   {10 | (1<<15), 30},     /* Packetazation period: 10-30 msec */

   { 0 },                  /* Codec array */

   CODEC_NTE_DTMF |        /* Bit-encoded value representing named telephone events */
   CODEC_NTE_LCS,

   TRUE,                   /* Echo cancelation */
   TRUE,                   /* Silence Suppression */

   /* Connection mode capabilities */
   {
      EPCNXMODE_SNDO,            /* Send only */
      EPCNXMODE_RCVO,            /* Receive only */
      EPCNXMODE_SNDRX,           /* Send-Receive */
      EPCNXMODE_INACT,           /* Inactive */
      EPCNXMODE_CONF,            /* Conference */
      EPCNXMODE_REPLCATE,        /* Replicate */
      EPCNXMODE_TEST,            /* Network Continuity test */
      EPCNXMODE_LOOP,            /* Network Loopback test */
      EPCNXMODE_TRANSCODE,       /* Transcode */
      EPCNXMODE_MAX
   },

   EPTYPE_FXS,             /* Default endpoint type */
   EPCLIDTYPE_FSK,         /* Default CLID type */
   { 0 },                  /* mCap array */
   EPVBDMODE_LEGACY,       /* Voice band data default mode */
   0                       /* Voice band data default max redundancy level (ie disabled) */
};

/*
** DSP capabilities - this list needs to be expanded when we have multi-DSP support
*/
BOARD_HAL_DSP_CFG   gDspCfg;

VRG_CLASS_FSK       fskParmsPlaceHolder[VRG_ENDPT_CFG_NUM_ENDPT];

/*
** Maximum number of the required VHDs based on physical number of endpoints
*/
int gMaxNumCnxVhd;

/*
*****************************************************************************
** LOCAL FUNCTION PROTOTYPES
*****************************************************************************
*/
static EPSTATUS vrgCreateEndptSemaphores(void);
static void vrgDestroyEndptSemaphores(void);

#if FLEXIBLE_CONFERENCING_SUPPORTED
static EPSTATUS InitCnxVhd( CNXSTATE*, BOOL, VRG_COUNTRY country );
#else
static EPSTATUS InitCnxVhd( CNXSTATE*, BOOL, BOOL, VRG_COUNTRY country );
#endif

static RTPPKT_TYPE RtpGetPacketType( RTPSTATE *state, RTPPACKET* rtpPacket, int length, BOOL bGR303Support );
static UINT8 RtpGetNtePayloadType(RTPSTATE *state, UINT8 sendFlag);
static void RtpParsePacket( RTPSTATE* state, RTPPACKET* rtpPacket, int length);

#define VRG_DATA_MODE_T38(mode) \
   (((mode) == EPDATAMODE_T38 || (mode) == EPDATAMODE_T38_MUTE) ? 1 : 0 )

#define VRG_VALIDATE_INITIALIZATION()    \
   pthread_mutex_lock( &endptInitDeinitLock );\
   if( !endptInitialized )               \
   {                                     \
      pthread_mutex_unlock( &endptInitDeinitLock );\
      VRG_LOG_ERROR(( VRG_LOG_MOD_EPT, "%s: Endpoint is not properly initialized", __FUNCTION__ )); \
      return EPSTATUS_ERROR;             \
   }                                     \
   pthread_mutex_unlock( &endptInitDeinitLock )

#define POST_EPTCMD_WAIT_FOR_SEM_RETURN_ERROR(cmdQ, cmd, cmd_sem)          \
   do {                                                                    \
      if ((cmd_sem) == NULL) {                                             \
         VRG_LOG_ERROR((VRG_LOG_MOD_EPT,                                   \
            "%s: cmd_sem is NULL\n", __FUNCTION__));                       \
         return EPSTATUS_ERROR;                                            \
      }                                                                    \
      if (bosSemLiteCreate(NULL, 0, 1, (cmd_sem)) != BOS_STATUS_OK) {      \
         VRG_LOG_ERROR((VRG_LOG_MOD_EPT, "Error creating cmd_sem!\n"));    \
         return EPSTATUS_ERROR;                                            \
      }                                                                    \
      if ((cmdQ) == (MEMCIRCBUFDRV)-1) {                                   \
         VRG_LOG_ERROR((VRG_LOG_MOD_EPT,                                   \
            "%s: command queue not created (handle == -1)\n", __FUNCTION__));\
         bosSemLiteDestroy(cmd_sem);                                       \
         return EPSTATUS_ERROR;                                            \
      }                                                                    \
      if (VrgQueuePost((cmdQ), (void *)(cmd), sizeof(VRG_EPT_CMD *)) !=    \
          BUF_STATUS_OK) {                                                 \
         VRG_LOG_ERROR((VRG_LOG_MOD_EPT,                                   \
            "%s: VrgQueuePost failed!\n", __FUNCTION__));                  \
         bosSemLiteDestroy(cmd_sem);                                       \
         return EPSTATUS_ERROR;                                            \
      }                                                                    \
      if (bosSemLiteTake(cmd_sem) != BOS_STATUS_OK) {                      \
         VRG_LOG_ERROR((VRG_LOG_MOD_EPT,                                   \
            "%s: bosSemLiteTake failed!\n", __FUNCTION__));                \
         bosSemLiteDestroy(cmd_sem);                                       \
         return EPSTATUS_ERROR;                                            \
      }                                                                    \
      bosSemLiteDestroy(cmd_sem);                                          \
   } while (0)

/*
*****************************************************************************
** FUNCTIONS
*****************************************************************************
*/

/*
*****************************************************************************
** FUNCTION:   writeToFile
**
** PURPOSE:    Opens and writes data to a file.
**
** PARAMETERS: pFile  - pointer to file path
**             pValue - Pointer to data to write
**             len    - Length of data to write
**
** RETURNS:    None
**
** NOTES:      This function replaces the system("echo 0 > /filepath") call
**             that was used before because it was causing a crash.  There
**             appears to be a known issue with the system() function
**             library.
**
*****************************************************************************
*/
static void writeToFile(const char *pFile, const char *pData, UINT32 len)
{
   int fp = open(pFile, O_RDWR);
   if (fp < 0)
   {
      VRG_LOG_ERROR(( VRG_LOG_MOD_EPT, "Error opening file '%s'", pFile ));
   }
   else
   {
      write(fp, pData, len);
      close(fp);
   }
}

/*
*****************************************************************************
** FUNCTION:   vrgEndptInit
**
** PURPOSE:    Module initialization for the VRG endpoint. The endpoint
**             module is responsible for controlling a set of endpoints.
**             Individual endpoints are initialized using the vrgEndptCreate() API.
**
** PARAMETERS: endptInitCfg      - pointer to endpt cfg block
**             notifyCallback    - Callback to use for event notification
**             packetCallback    - Callback to use for endpoint packets
**             provisionCallback - Callback to get provisioned values. May be
**                                 set to NULL.
**             packetReleaseCallback - Callback to release ownership of
**                                        endpoint packet back to caller
**             taskShutdownCallback - Callback invoked to indicate endpt task
**                                    shutdown
**
** RETURNS:    EPSTATUS
**
*****************************************************************************
*/
EPSTATUS vrgEndptInit
(
   ENDPT_INIT_CFG            *endptInitCfg,
   endptEventCallback         notifyCallback,
   endptPacketCallback        packetCallback,
   endptGetProvCallback       getProvisionCallback,
   endptSetProvCallback       setProvisionCallback,
   endptPacketReleaseCallback packetReleaseCallback,
   endptTaskShutdownCallback  taskShutdownCallback
)
{
   signed int        i, j;
   EPSTATUS          status;

   VRG_COUNTRY       country = endptInitCfg->country;
   UINT32            provItem;
   int               lastLocaleId = 0;
   int               rfp, data, retVal;

   /* Lock endpt init phase */
   pthread_mutex_lock( &endptInitDeinitLock );

   if( endptInitialized )
   {
      VRG_LOG_ERROR(( VRG_LOG_MOD_EPT, "Endpoint already initialized" ));
      pthread_mutex_unlock( &endptInitDeinitLock );
      return ( EPSTATUS_ERROR );
   }

   /* Seed our random number generator using random values from /dev/urandom */
   rfp = open("/dev/urandom", O_RDONLY);
   if ( rfp < 0 )
   {
      VRG_LOG_ERROR(( VRG_LOG_MOD_EPT, "Endpoint cannot open /dev/urandom" ));
      pthread_mutex_unlock( &endptInitDeinitLock );
      return ( EPSTATUS_ERROR );
   }
   read(rfp, &data, sizeof(data));
   close(rfp);
   srand(data);

   /* Initialize provisioning */
   endptProvInit();

   /* Initialize BoardHAL */
   retVal = boardHalInit( endptInitCfg->country );
   if( retVal )
   {
      VRG_LOG_ERROR(( VRG_LOG_MOD_EPT, "ERROR %d: boardHalInit failed", retVal ));
      pthread_mutex_unlock( &endptInitDeinitLock );
      return ( EPSTATUS_ERROR );
   }

   memset( &endptConfig, 0, sizeof( ENDPTZCONFIG ));

#if VRG_ENDPT_CFG_FORCE_PROV_INTEGRITY_CHECK
   if( endptProvIntegrityCheck() != EPSTATUS_SUCCESS )
   {
      VRG_LOG_ERROR(( VRG_LOG_MOD_EPT, "ERROR endpoint provision database is not set properly" ));
   }
#endif /* VRG_ENDPT_CFG_FORCE_PROV_INTEGRITY_CHECK */

   /* Update the provision table with locale profile */
   tpUpdateLocaleProfile(country);
   /* conditional copy of default values to provis if they are undefined in provis */
   endptProvInitDefaults(country);

   /* Optionally set defaults for new locale in case of a change */
   Provision( NULL, EPPROV_LastLocale, &lastLocaleId );
   if( lastLocaleId != country )
   {
      endptProvResetDefaults(country);
      endptProvSetValue(0, EPPROV_LastLocale, &country, sizeof(int));
   }

   /* Init endpt provisioning for boosted loop current (per endpt) */
   for ( int i = 0; i < VOICE_MAX_PHYS_ENDPT && i < vrgEndptGetNumEndpoints(); i++ )
   {
      VRG_LOG_DBG(( VRG_LOG_MOD_EPT, "%s setting boosted loop current for endpt=%d to %u",
         __FUNCTION__, i, endptInitCfg->bBoostedLoopCurrent[i] ));
      endptProvSetValue( i, EPPROV_BoostedLoopCurrent, &endptInitCfg->bBoostedLoopCurrent[i], sizeof(UINT32) );
   }

   /*
   ** Retrieve DSP capabilities
   */
   boardHalDspGetCfg( &gDspCfg );

   /* Shutdown callback no-longer supported. */
   (void) taskShutdownCallback;

   endptConfig.country           = country;
   endptConfig.notify            = notifyCallback;
   endptConfig.packet            = packetCallback;
   endptConfig.getProvision      = getProvisionCallback;
   endptConfig.setProvision      = setProvisionCallback;
   endptConfig.packetRelease     = packetReleaseCallback;

   for( i = 0; i < vrgEndptGetNumEndpoints(); i++)
   {
      memset( &vrgEndpt[i], 0, sizeof( vrgEndpt[i] ));
      vrgEndpt[i].lineVhdHdl      = 0xffff;
      vrgEndpt[i].casCtlHandle    = 0xffff;
      vrgEndpt[i].pstnVhdHdl      = 0xffff;
      vrgEndpt[i].confCnxVhdHdl   = 0x00;
      vrgEndpt[i].country         = country;
      vrgEndpt[i].casCtlBits      = EP_CAS_CTL_LCF;
      vrgEndpt[i].testMode        = TESTMODE_NONE;
      vrgEndpt[i].routedFxsLineId = -1;
      vrgEndpt[i].dspNum          = i / (VRG_ENDPT_CFG_NUM_ENDPT/VRG_GLOBAL_CFG_MAX_NUM_DSP);
      vrgEndpt[i].bGR303Support   = FALSE;
      vrgEndpt[i].lt_state        = LT_NONE;
   }

   for( i = 0; i < VRG_ENDPT_CFG_NUM_CNX; i++)
   {
      memset( &vrgCnxState[i], 0, sizeof( vrgCnxState[i] ));
      vrgCnxState[i].vrgVoiceJBMin    = HAPI_PVE_MIN_JITTER_REG_DEFAULT;
      vrgCnxState[i].vrgVoiceJBMax    = HAPI_PVE_MAX_JITTER_REG_DEFAULT;
      vrgCnxState[i].vrgVoiceJBFixed  = FALSE;
      vrgCnxState[i].vrgVoiceJBTarget = HAPI_PVE_TARGET_JITTER_REG_DEFAULT;
      vrgCnxState[i].vrgDataJBTarget  = HAPI_PVE_VBD_TARGET_JITTER_REG_DEFAULT;
      vrgCnxState[i].cnxId            = CNX_UNUSED;
      vrgCnxState[i].lineId           = BAD_ENDPTID;
      vrgCnxState[i].mode             = EPCNXMODE_INACT;
      vrgCnxState[i].voiceMode        = VM_IDLE;
      vrgCnxState[i].vhdMode          = NETMODE_IDLE;
      vrgCnxState[i].dataMode         = EPDATAMODE_VBD;
      vrgCnxState[i].dspNum           = i / (VRG_ENDPT_CFG_NUM_CNX/VRG_GLOBAL_CFG_MAX_NUM_DSP);
      vrgCnxState[i].bMuteAudio       = FALSE;
      vrgCnxState[i].bMuteT38         = FALSE;
      vrgCnxState[i].t38param.ecMode  = EPT38EC_UDPREDUNDANCY;
      vrgCnxState[i].VadMode          = -1;
      vrgCnxState[i].CngMode          = -1;
      vrgCnxState[i].PlcMode          = -1;
      vrgCnxState[i].localSsrc        = 0;

      /*
      ** Set custom registers for AJC and FAXR
      */
      vrgCnxState[i].ajcCustomReg     = HAPI_PVE_AJC_CUSTOM_DEFAULT;
      vrgCnxState[i].faxrCustomReg    = HAPI_FAXR_CUSTOM_DEFAULT;

      /* Set up structure used for final stats report when connection is deleted */
      vrgCnxState[i].finalConnStats.cnxId = CNX_UNUSED;
      vrgCnxState[i].finalConnStats.finalRtpRtcpStats.bValid = FALSE;
      memset(&vrgCnxState[i].finalConnStats.finalRtpRtcpStats.stats, 0, sizeof(HAPI_RTP_STATS));
      vrgCnxState[i].finalConnStats.finalPveStats.bValid = FALSE;
      memset(&vrgCnxState[i].finalConnStats.finalPveStats.stats, 0, sizeof(HAPI_PVE_STATS));
      vrgCnxState[i].finalConnStats.finalPveState.bValid = FALSE;
      memset(&vrgCnxState[i].finalConnStats.finalPveState.state, 0, sizeof(HAPI_PVE_STATE));

      /*
      ** Initialize RTP state
      */
      RtpInit( &vrgCnxState[i].rtpstate );
   }

   endptConfig.initState |= EPEINIT_CNXSTATE;


   /* Set the default endpoint capabilities */
   for( i = 0 ; i < VRG_GLOBAL_CFG_MAX_NUM_DSP ; i++ )
   {
      vrgEndptCap[i] = defaultVrgEndptCap;
   }


   /*
   ** Copy vocoder and VHD capabilities from the DSP
   **
   ** Note: it is assumed that in the case of multiple DSPs, the same DSP image is used
   **       on all of them, therefore the same capability apply.
   */
   for( i = 0 ; i < VRG_GLOBAL_CFG_MAX_NUM_DSP ; i++ )
   {
      for (j=0; j<CODEC_MAX_TYPES; j++)
      {
         vrgEndptCap[i].codecCap[j] = gDspCfg.codecCapabilities[j];
      }

      /*
      ** Copy VBD capabilities from the DSP
      */
      vrgEndptCap[i].vbdCap = gDspCfg.vbdCapability;
      /*
      ** Copy RFC 2198 capabilities from the DSP
      */
      vrgEndptCap[i].redLvl = gDspCfg.maxRfc2198Level;
   }

   /* Initialize circular buffer driver */
   if ( memCircBufInit() != BUF_STATUS_OK )
   {
      VRG_LOG_ERROR((VRG_LOG_MOD_EPT, "Error initializing memCircBuf driver"));
      pthread_mutex_unlock( &endptInitDeinitLock );
      return ( EPSTATUS_ERROR );
   }

   /*
   ** Low-level HAPI module init.
   */
   lhapiInit( 0 );
   endptConfig.initState |= EPEINIT_LHAPI;

   /* Start the idle state watchdog */
   vrgEndptIstwInit();
   /* Force keeping the entire system active during startup */
   istwEvent(VHD_GLOBAL_ID, ISTW_FORCED_ACTIVE, 1);

   /*
   ** Initialize the VRG dispatcher task to process
   ** endpoint commands and events
   */
   if( VrgDispatcherProcessInit() )
   {
      VRG_LOG_ERROR(( VRG_LOG_MOD_EPT, "ERROR starting VRGDISP service" ));
      pthread_mutex_unlock( &endptInitDeinitLock );
      return ( EPSTATUS_RESOURCES );
   }
   endptConfig.initState |= EPEINIT_VRGDISP;

   vrgCreateEndptSemaphores();

   /*
   ** Initialize CAS control for phones
   */
   if( casCtlInit( CasEventCallback ) != CAS_CTL_SUCCESS )
   {
      VRG_LOG_ERROR(( VRG_LOG_MOD_EPT, "ERROR starting CAS service" ));
      pthread_mutex_unlock( &endptInitDeinitLock );
      return ( EPSTATUS_RESOURCES );
   }
   endptConfig.initState |= EPEINIT_CAS;

   /*
   ** Init HHAPI
   */
   if ( HAPISUCCESS != hdspInit( RmEventCallback, VRG_GLOBAL_CFG_MAX_NUM_DSP ))
   {
      VRG_LOG_ERROR(( VRG_LOG_MOD_EPT, "ERROR starting HHAPI service on DSP %d", i ));
      pthread_mutex_unlock( &endptInitDeinitLock );
      return ( EPSTATUS_RESOURCES );
   }
   endptConfig.initState |= EPEINIT_HDSP;

   /*
   ** Determine if DSP load balancing is required. Default to disabled.
   */
   Provision( NULL, EPPROV_LoadBalancing, &provItem );

   /*
   ** Register callback with board HAL that should be invoked periodically
   ** to invoke the hausware kernel.
   **
   ** The LDX hausware has two major function entries:
   **   - lhapiProcessEntrySync(): this funtion is used to move PCM
   **                              samples from DMA memory space to DSP memory space;
   **   - lhapiKNL_RunReadyThreads(): this function is used to process
   **                              samples within DSP media-queue
   **
   ** On the dedicate DSP/CPU/Userspace LDX platform, the lhapiProcessEntrySync()
   ** will call lhapiKNL_RunReadyThreads() directly.
   **
   ** On the Linux SMP kernel LDX platform, the lhapiProcessEntrySync() will give
   ** semaphore to HTSK kernel thread, HTSK will then call lhapiKNL_RunReadyThreads()
   **
   */
   boardHalDspRegisterCallback( lhapiProcessEntrySync );

   /*
   ** Verify VHD endpoint capabilities
   */
   if (( gDspCfg.maxEndPts < VRG_ENDPT_CFG_NUM_ENDPT/VRG_GLOBAL_CFG_MAX_NUM_DSP ) ||
       ( (SINT16)gDspCfg.maxFullCnxs < (VRG_ENDPT_CFG_NUM_CNX - VRG_ENDPT_CFG_NUM_LITE_CNX)/VRG_GLOBAL_CFG_MAX_NUM_DSP) ||
       (( gDspCfg.maxFullCnxs + gDspCfg.maxLiteCnxs ) < VRG_ENDPT_CFG_NUM_CNX/VRG_GLOBAL_CFG_MAX_NUM_DSP ))
   {
      VRG_LOG_INFO(( VRG_LOG_MOD_EPT, "gDspCfg.maxEndPts: %d", gDspCfg.maxEndPts ));
      VRG_LOG_INFO(( VRG_LOG_MOD_EPT, "gDspCfg.maxFullCnxs: %d", gDspCfg.maxFullCnxs));
      VRG_LOG_INFO(( VRG_LOG_MOD_EPT, "gDspCfg.maxFullCnxs + gDspCfg.maxLiteCnxs: %d", gDspCfg.maxFullCnxs + gDspCfg.maxLiteCnxs ));
      VRG_LOG_ERROR(( VRG_LOG_MOD_EPT, "ERROR - Insufficient number of endpoints or connections on the DSP" ));
      pthread_mutex_unlock( &endptInitDeinitLock );
      return ( EPSTATUS_RESOURCES );
   }

   gMaxNumCnxVhd = 2*boardHalGetNumEndpoints();
   gMaxNumCnxVhd = (gMaxNumCnxVhd > VRG_ENDPT_CFG_NUM_CNX)? VRG_ENDPT_CFG_NUM_CNX: gMaxNumCnxVhd;
   /*
   ** Initialize the pool of secondary connection VHDs - these VHDs are not bound
   ** to a specific endpt, they are free to be used by any endpoint - first come,
   ** first serve.
   */
   for ( j = 0 ; j < VRG_GLOBAL_CFG_MAX_NUM_DSP ; j++ )
   {
#if FLEXIBLE_CONFERENCING_SUPPORTED
      for ( i = 0; i < gMaxNumCnxVhd/VRG_GLOBAL_CFG_MAX_NUM_DSP; i++ )
#else
      for ( i = boardHalGetNumEndpoints()/VRG_GLOBAL_CFG_MAX_NUM_DSP; i < gMaxNumCnxVhd/VRG_GLOBAL_CFG_MAX_NUM_DSP ; i++ )
#endif
      {
         BOOL  bLiteWeightCnx = FALSE;

         if( i >= ((VRG_ENDPT_CFG_NUM_CNX - VRG_ENDPT_CFG_NUM_LITE_CNX)/VRG_GLOBAL_CFG_MAX_NUM_DSP) )
         {
            bLiteWeightCnx = TRUE;
         }

         /* Parms: cnxState, primaryCnx, lite-weightCnx */
#if FLEXIBLE_CONFERENCING_SUPPORTED
         status = InitCnxVhd( &vrgCnxState[j*(VRG_ENDPT_CFG_NUM_CNX/VRG_GLOBAL_CFG_MAX_NUM_DSP)+i], bLiteWeightCnx,
                              country );
#else
         status = InitCnxVhd( &vrgCnxState[j*(VRG_ENDPT_CFG_NUM_CNX/VRG_GLOBAL_CFG_MAX_NUM_DSP)+i], FALSE, bLiteWeightCnx,
                              country );
#endif
         if ( status != EPSTATUS_SUCCESS )
         {
            VRG_LOG_ERROR(( VRG_LOG_MOD_EPT, "ERROR InitCnxVhd for cnx %d failed - %d", i, status ));
            pthread_mutex_unlock( &endptInitDeinitLock );
            return ( status );
         }
      }
   }
   endptConfig.initState |= EPEINIT_CNXVHD;

   if ( vrgEndptGetNumFxoEndpoints() > 0 )
   {
      if ( PSTN_CTL_SUCCESS == pstnCtlInit( endptConfig.country, PstnEventCallback ) )
      {
         VRG_LOG_NOTICE(( VRG_LOG_MOD_EPT, "pstnCtlInit successful" ));
      }
      else
      {
         VRG_LOG_ERROR(( VRG_LOG_MOD_EPT, "pstnCtlInit FAIL" ));
      }
   }

   /* Startup completed. Allow system to go idle now */
   istwEvent(VHD_GLOBAL_ID, ISTW_FORCED_ACTIVE, 0);

   endptInitialized = TRUE;

   /* Init phase complete, release lock */
   pthread_mutex_unlock( &endptInitDeinitLock );

   VRG_LOG_DBG(( VRG_LOG_MOD_EPT, "Resetting dsp-stats and hal-stats."));
   char cData = 0;
   writeToFile("/debug/dsphal/stats/dsp-stats", &cData, sizeof(cData));
   writeToFile("/debug/dsphal/stats/hal-stats", &cData, sizeof(cData));

   return ( EPSTATUS_SUCCESS );
}

/*
*****************************************************************************
** FUNCTION:   vrgCreateEndptSemaphores
**
** PURPOSE:    Creates all the binary semaphores used by the dispatcher to
**             communicate with various endpoint tasks.
**
** PARAMETERS:
**
** RETURNS:    EPSTATUS
**
** NOTE:
*****************************************************************************
*/
static EPSTATUS vrgCreateEndptSemaphores(void)
{
   /* Create semaphore for PSTN callback commands */
   if ( bosSemLiteCreate("vrgPstnSem", 0, 1, &vrgPstnSem) != BOS_STATUS_OK )
   {
      VRG_LOG_ERROR((VRG_LOG_MOD_EPT, "Error creating vrgPstnSem"));
      return ( EPSTATUS_ERROR );
   }

#if VRG_ENDPT_CFG_DECTCALLMGR_SUPPORT
   /* Create semaphore for DECT callback commands */
   if ( bosSemLiteCreate("vrgDectSem", 0, 1, &vrgDectSem) != BOS_STATUS_OK )
   {
      VRG_LOG_ERROR((VRG_LOG_MOD_EPT, "Error creating vrgDectSem"));
      return ( EPSTATUS_ERROR );
   }
#endif

   /* Create semaphore for NTE callback commands */
   if ( bosSemLiteCreate("vrgNTESem", 0, 1, &vrgNteSem) != BOS_STATUS_OK )
   {
      VRG_LOG_ERROR((VRG_LOG_MOD_EPT, "Error creating vrgNteSem"));
      return ( EPSTATUS_ERROR );
   }

   return ( EPSTATUS_SUCCESS );
}

/*
*****************************************************************************
** FUNCTION:   vrgDestroyEndptSemaphores
**
** PURPOSE:    Destroys all the binary semaphores used by the dispatcher to
**             communicate with various endpoint tasks.
**
** PARAMETERS:
**
** RETURNS:
**
** NOTE:
*****************************************************************************
*/
static void vrgDestroyEndptSemaphores(void)
{
   /* Destroy all endpoint semahpores */
   bosSemLiteDestroy( &vrgPstnSem );
#if VRG_ENDPT_CFG_DECTCALLMGR_SUPPORT
   bosSemLiteDestroy( &vrgDectSem );
#endif

   bosSemLiteDestroy( &vrgNteSem );
}

/*
*****************************************************************************
** FUNCTION:   vrgEndptCreate
**
** PURPOSE:    Send command to dispatcher to create an endpt object.
**
** PARAMETERS: physId      (in)  Physical interface.
**             lineId      (in)  Endpoint line identifier.
**             endptState  (out) Created endpt object.
**
** RETURNS:    EPSTATUS
**
** NOTE:
*****************************************************************************
*/
EPSTATUS vrgEndptCreate( int physId, int lineId, ENDPT_STATE *endptState )
{
   VRG_EPT_CMD vrgCmd;
   VRG_EPT_CMD *vrgCmdp = &vrgCmd;

   VRG_VALIDATE_INITIALIZATION();

   /* Construct the command */
   vrgCmd.command      = VRG_EPT_CREATE;
   vrgCmd.status       = EPSTATUS_SUCCESS;
   vrgCmd.arguments[0] = (unsigned int)physId;
   vrgCmd.arguments[1] = (unsigned int)lineId;
   vrgCmd.arguments[2] = (unsigned long)endptState;

   /* post the command into cmdQ, wait for response from VRG dispatcher */
   POST_EPTCMD_WAIT_FOR_SEM_RETURN_ERROR( vrgEptCmdQ, &vrgCmdp, &(vrgCmdp->cmd_sem) );

   return vrgCmd.status;
}

/*
*****************************************************************************
** FUNCTION:   vrgEndptDestroy
**
** PURPOSE:    Send command to dispatcher to destroy an endpt object.
**
** PARAMETERS: endptState  (mod) Created endpt object.
**
** RETURNS:    EPSTATUS
**
** NOTE:
*****************************************************************************
*/
EPSTATUS vrgEndptDestroy( ENDPT_STATE *vrgEndptState )
{
   VRG_EPT_CMD vrgCmd;
   VRG_EPT_CMD *vrgCmdp = &vrgCmd;

   VRG_VALIDATE_INITIALIZATION();

   /* Construct the command */
   vrgCmd.command      = VRG_EPT_DESTROY;
   vrgCmd.status       = EPSTATUS_SUCCESS;
   vrgCmd.arguments[0] = (unsigned long)vrgEndptState;

   /* post the command into cmdQ, wait for response from VRG dispatcher */
   POST_EPTCMD_WAIT_FOR_SEM_RETURN_ERROR( vrgEptCmdQ, &vrgCmdp, &(vrgCmdp->cmd_sem) );

   return vrgCmd.status;
}

/*
*****************************************************************************
** FUNCTION:   vrgEndptDeinit
**
** PURPOSE:    VRG endpoint module shutdown - call once during system shutdown.
**             This will shutdown all endpoints and free all resources used by
**             the VRG endpt.
**             This queues an event for the endpoint to process later.
**
** PARAMETERS: none
**
** RETURNS:    EPSTATUS
**
** NOTE:
**
*****************************************************************************
*/
EPSTATUS vrgEndptDeinit( void )
{
   int           i;
   VRG_ENDPT    *state;

   /* Lock endpt deinitialization phase */
   pthread_mutex_lock( &endptInitDeinitLock );

   if( !endptInitialized )
   {
      pthread_mutex_unlock( &endptInitDeinitLock );
      VRG_LOG_ERROR(( VRG_LOG_MOD_EPT, "Endpoint already deinitialized" ));
      return EPSTATUS_ERROR;
   }

   VRG_LOG_NOTICE(( VRG_LOG_MOD_EPT, "Deinitializing endpoint ..." ));

   /* Force keeping the entire system active during shutdown */
   istwEvent(VHD_GLOBAL_ID, ISTW_FORCED_ACTIVE, 1);

   for (i = 0; i < vrgEndptGetNumEndpoints(); i++)
   {
      state = &vrgEndpt[i];

      state->isLineUsed = FALSE;

      /* Shutdown CLASS state machines */
      classStmDeinit( &state->classState );
   }

   if ( endptConfig.initState & EPEINIT_CNXSTATE )
   {
      VRG_LOG_INFO(( VRG_LOG_MOD_EPT, "Deinitializing line VHDs..." ));
      /* Close each endpoint vhd */
      for ( i = 0; i < vrgEndptGetNumEndpoints(); i++ )
      {
         /* Get the endpoint state */
         state = &vrgEndpt[i];

         if ( state->lineVhdHdl != 0xffff )
         {
            /* Close ECAN line VHD */
            if ( hdspVhdClose( state->lineVhdHdl, state->dspNum ) != HAPISUCCESS )
            {
               VRG_LOG_WARN(( VRG_LOG_MOD_EPT, "hdspVhdClose failed for dsp %d, endpt %d, line-vhd 0x%x",
                         state->dspNum, state->endptNum, state->lineVhdHdl ));
            }
         }
         if ( state->endptType == EPTYPE_PSTN && state->pstnVhdHdl )
         {
            /* Close PSTN line VHD */
            if ( hdspVhdClose( state->pstnVhdHdl, state->dspNum ) != HAPISUCCESS )
            {
               VRG_LOG_WARN(( VRG_LOG_MOD_EPT, "hdspVhdClose failed for dsp %d, endpt %d, pstn-vhd 0x%x",
                         state->dspNum, state->endptNum, state->pstnVhdHdl ));
            }
         }
      }
      VRG_LOG_INFO(( VRG_LOG_MOD_EPT, "COMPLETED deinitializing line VHDs." ));
   }

   /* At least one line VHD was created (since EPEINIT_CNXVHD was set ) */
   if ( endptConfig.initState & EPEINIT_CNXVHD )
   {
      VRG_LOG_INFO(( VRG_LOG_MOD_EPT, "Deinitializing connection VHDs..." ));
      /* Close each cnx vhd */
      for ( i = 0; i < gMaxNumCnxVhd; i++ )
      {
         if ( vrgCnxState[i].vhdhdl )
         {
            /* close cnx VHD */
            if ( hdspVhdClose( vrgCnxState[i].vhdhdl, vrgCnxState[i].dspNum ) != HAPISUCCESS )
            {
               VRG_LOG_WARN(( VRG_LOG_MOD_EPT, "hdspVhdClose failed for dsp %d, cnx vhd 0x%x",
                         vrgCnxState[i].dspNum, vrgCnxState[i].vhdhdl ));
            }
         }
      }
      VRG_LOG_INFO(( VRG_LOG_MOD_EPT, "COMPLETED deinitializing connection VHDs." ));
   }
   endptConfig.initState &= ~EPEINIT_CNXVHD;

   /* Shutdown the HHAPI module */
   if ( endptConfig.initState & EPEINIT_HDSP )
   {
      VRG_LOG_INFO(( VRG_LOG_MOD_EPT, "Deinitializing HDSP..." ));
      if ( hdspDeinit() != HAPISUCCESS )
      {
         VRG_LOG_WARN(( VRG_LOG_MOD_EPT, "hdspShutDown failed" ));
      }
      VRG_LOG_INFO(( VRG_LOG_MOD_EPT, "COMPLETED deinitializing HDSP." ));
   }
   endptConfig.initState &= ~EPEINIT_HDSP;

   VRG_LOG_INFO(( VRG_LOG_MOD_EPT, "Deinitializing CAS..." ));
   /* Shutdown the CAS module */
   if ( endptConfig.initState & EPEINIT_CAS )
   {
      if ( casCtlDeinit() != CAS_CTL_SUCCESS )
      {
         VRG_LOG_WARN(( VRG_LOG_MOD_EPT, "casCtlDeinit FAILED" ));
      }
   }
   VRG_LOG_INFO(( VRG_LOG_MOD_EPT, "COMPLETED deinitializing CAS." ));
   endptConfig.initState &= ~EPEINIT_CAS;

   if ( vrgEndptGetNumFxoEndpoints() > 0 )
   {
      VRG_LOG_INFO(( VRG_LOG_MOD_EPT, "Deinitializing PSTN..." ));
      /* Shutdown the PSTN control module */
      if ( pstnCtlDeinit() != PSTN_CTL_SUCCESS )
      {
         VRG_LOG_WARN(( VRG_LOG_MOD_EPT, "FATAL ERROR: pstnCtlDeinit FAILED" ));
      }
      VRG_LOG_INFO(( VRG_LOG_MOD_EPT, "COMPLETED deinitializing PSTN." ));
   }

   VRG_LOG_INFO(( VRG_LOG_MOD_EPT, "Deinitializing VRG dispatcher..." ));
   /* Shutdown the VRG Event Processing module */
   if ( endptConfig.initState & EPEINIT_VRGDISP )
   {
      if ( VrgDispatcherProcessDeinit() != HAPISUCCESS )
      {
         VRG_LOG_WARN(( VRG_LOG_MOD_EPT, "VrgDispatcherProcessDeinit FAILED" ));
      }
   }
   VRG_LOG_INFO(( VRG_LOG_MOD_EPT, "COMPLETED Deinitializing event processing." ));
   endptConfig.initState &= ~EPEINIT_VRGDISP;

   vrgDestroyEndptSemaphores();

   /*
   ** Low-level HAPI module de-init.
   */

   VRG_LOG_INFO(( VRG_LOG_MOD_EPT, "Deinitializing LHAPI..." ));
   if ( endptConfig.initState & EPEINIT_LHAPI )
   {
      lhapiDeinit();
   }
   VRG_LOG_INFO(( VRG_LOG_MOD_EPT, "COMPLETED deinitializing LHAPI." ));
   endptConfig.initState &= ~EPEINIT_LHAPI;

   /* Deinitialize circular buffer driver */
   if ( memCircBufDeinit() != BUF_STATUS_OK )
   {
      VRG_LOG_ERROR((VRG_LOG_MOD_EPT, "Error deinitializing memCircBuf driver"));
   }

   /* We reached the end of vrgEndptDeinit - reset the init state */
   endptConfig.initState = 0;

   /* Deinitialize the endpoint provisioning module */
   endptProvDeinit();

   /* Deinitialize BoardHAL */
   boardHalDeinit();

   VRG_LOG_NOTICE(( VRG_LOG_MOD_EPT, "COMPLETED deinitializing endpoint !" ));

   endptInitialized = FALSE;

   /* Endpt deinitialization complete, unlock */
   pthread_mutex_unlock( &endptInitDeinitLock );

   return EPSTATUS_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:   InitCnxVhd
*
*  PURPOSE:
*
*  PARAMETERS: cnx         - connection state structure
*              bPrimaryCnx - TRUE if the connection to be initialized is the
*                            primary connection. Each endpoint has a dedicated
*                            connection VHD associated with it, known as the
*                            primary VHD.
*              bLiteWeightCnx - TRUE if the connection to be initialized is a
*                               lite-weight connection. Lite-weight connections
*                               do not support advanced vocoders.
*              country     - country code
*
*  RETURNS:    EPSTATUS
*
*  NOTE:
*****************************************************************************/

#if FLEXIBLE_CONFERENCING_SUPPORTED
static EPSTATUS InitCnxVhd( CNXSTATE *cnx, BOOL bLiteWeightCnx,
                            VRG_COUNTRY country )
#else
static EPSTATUS InitCnxVhd( CNXSTATE *cnx, BOOL bPrimaryCnx,
                            BOOL bLiteWeightCnx, VRG_COUNTRY country )
#endif
{
   HSZNETREGS     netregs;
   UINT16         vhdType;
   SINT16         result;
   const char    *cnxType;
   UINT16         status;
   HAPI_PTE_ADM   pteAdmin;
   UINT32         minDetectPower;
   UINT32         pveEgressVolume;

#if !FLEXIBLE_CONFERENCING_SUPPORTED
   if ( bPrimaryCnx )
   {
      cnxType = "Primary";
   }
   else
#endif
   {
      cnxType = "Secondary";
   }

   if ( bLiteWeightCnx )
   {
      vhdType = HAPI_CONFERENCE_VHD;
   }
   else
   {
      vhdType = HAPI_GATEWAY_VHD;
   }

   /*
   ** Open a Connection VHD
   */
   /* Retrieve the country specific PVE/PTE settings */
   Provision(NULL, EPPROV_PteDetectAdmin, &pteAdmin);
   Provision(NULL, EPPROV_PteMinDetectPower, &minDetectPower);
   Provision(NULL, EPPROV_PveEgressVolume, &pveEgressVolume);

   status = hdspVhdOpen( vhdType, CnxVhdEventCallback, cnx->dspNum,
                         pteAdmin, minDetectPower, pveEgressVolume,
                         &(cnx->vhdhdl), 0 );

   if( status != HAPISUCCESS )
   {
      VRG_LOG_ERROR(( VRG_LOG_MOD_EPT, "ERROR hdspVhdOpen Connection VHD failed. DSP %d", cnx->dspNum ));
      return ( EPSTATUS_RESOURCES );
   }
   else
   {
      VRG_LOG_NOTICE(( VRG_LOG_MOD_EPT, "hdspVhdOpen %s Connection VHD success. DSP %d, VHD (0x%x) of type: 0x%x",
                  cnxType, cnx->dspNum, cnx->vhdhdl, vhdType ));
   }

   /*
   ** Retrieve the VHD registers for configuration
   */
   result = hdspSendCmdData( cnx->vhdhdl,
                             HAPINET_CONFIG_GETREGS,
                             HSCMDRESP,
                             sizeof( netregs ),
                             &netregs);

   if( result )
   {
      VRG_LOG_WARN(( VRG_LOG_MOD_EPT, "ERROR getting registers for vhd %d", cnx->vhdhdl ));
   }

   /*
   ** Disable DTMF relay, automatic encoder switch during mode switch,
   ** event reporting (DTMF events are reported by the endpoint VHD),
   ** ECAN control on the NET, as well as FAXR.
   ** DTMF and FAX reley will get reenabled if negotiated via MGCP.
   */

   netregs.hsxPtePacketVoiceOptions &= (~HSNET_PTE_OPTION_DIG_RELAY);
   netregs.hsxPtePacketVoiceOptions &= (~HSNET_PTE_OPTION_DIG_EVT);
   netregs.hsxNetOptions            &= ~(HSNET_NET_OPTION_AUTO_ENC_SWITCH |
                                         HSNET_NET_OPTION_ECAN_CONTROL |
                                         HSNET_NET_OPTION_FAXRELAY);
   netregs.hsxPteCallSetupOptions   &= (~HSNET_PTE_OPTION_DIG_EVT);
   netregs.hsxCallDOptions          |= ( HSNET_CDIS_OPTION_V18ACTIVE | HSNET_CDIS_OPTION_BELL103ACTIVE | HSNET_CDIS_OPTION_CUSTOMTONEACTIVE );

   cnx->netRegs = netregs;

   /*
   ** Send new configuration to the DSP
   */
   result = hdspSendCmdData( cnx->vhdhdl,
                             HAPINET_CONFIG_SETREGS,
                             HSCMDEXTDATA_SYNC,
                             sizeof( netregs ),
                             &netregs);

   if( result )
   {
      VRG_LOG_WARN(( VRG_LOG_MOD_EPT, "ERROR setting registers for line %d", cnx->lineId ));
   }

   /*
   ** Configure the redundancy level if the DSP image supports T.38
   */
   if ( vrgEndptCap[cnx->dspNum].codecCap[CODEC_T38] == CODEC_SUPPORTED )
   {
      result = SetT38EcMode( cnx, cnx->t38param.ecMode );

      if( result )
      {
         VRG_LOG_WARN(( VRG_LOG_MOD_EPT, "ERROR setting T.38 registers for vhd %d", cnx->vhdhdl ));
      }

      /*
      ** Configure faxr service to send faxr events
      */
      result = hdspSendCmd( cnx->vhdhdl,
                            HAPINET_FAXR_SETREG1,
                            HSCMDDATA,
                            OFFSETOF( HSZFAXRREGS, hsxfaxrsendevents ),
                            1 );

      if( result )
      {
         VRG_LOG_WARN(( VRG_LOG_MOD_EPT, "ERROR setting faxr registers for vhd %d", cnx->vhdhdl ));
      }

      /*
      ** Configure faxr service custom register
      */
      result = hdspSendCmd( cnx->vhdhdl,
                            HAPINET_FAXR_SETREG1,
                            HSCMDDATA,
                            OFFSETOF( HSZFAXRREGS, hsxcustomfeatures ),
                            cnx->faxrCustomReg );

      if( result )
      {
         VRG_LOG_WARN(( VRG_LOG_MOD_EPT, "ERROR setting faxr registers for vhd %d", cnx->vhdhdl ));
      }

   }

   /* Configure Auto Switch to VBD for V18 Baudot and Preamble, but not for V18 Ascii (Bell 103) */
   result = hdspSendCmdAsync( cnx->vhdhdl,
                              HAPI_NET_VBD_AUTOSWITCH_MASK,
                              HSCMDDATA,
                              (HAPI_NET_AUTOSWITCH_MASK_V18_BAUDOT | HAPI_NET_AUTOSWITCH_MASK_V18_PREAMBLE),
                              0 );

   if( result )
   {
      VRG_LOG_WARN(( VRG_LOG_MOD_EPT, "ERROR setting VBD auto switch for line %d", cnx->lineId ));
   }

   /*
   ** Update connection state
   */
   cnx->bLiteWeight = bLiteWeightCnx;
#if !FLEXIBLE_CONFERENCING_SUPPORTED
   cnx->bPrimary = bPrimaryCnx;
#endif


   /*
   ** Set the channel into idle mode
   */
   SetVoiceMode( cnx, VM_IDLE );


   /* Set Jitter buffer registers */
   result = hdspVhdSetJitterBuffer( cnx->vhdhdl,
                                    cnx->vrgVoiceJBFixed,
                                    cnx->vrgVoiceJBMin,
                                    cnx->vrgVoiceJBMax,
                                    cnx->vrgVoiceJBTarget,
                                    cnx->vrgDataJBTarget,
                                    cnx->ajcCustomReg );
   if( result )
   {
      VRG_LOG_WARN(( VRG_LOG_MOD_EPT, "ERROR setting jitter buffer registers for Gateway VHD %d", cnx->vhdhdl ));
   }

   return ( EPSTATUS_SUCCESS );
}


/*****************************************************************************
*  FUNCTION:   vrgEndptGetNumEndpoints
*
*  PURPOSE:    Retrieve the number of endpoints in a collection
*
*  PARAMETERS: None
*
*  RETURNS:    Number of endpoints
*
*****************************************************************************/
unsigned int vrgEndptGetNumEndpoints( void )
{
   int numEndpt = boardHalGetNumEndpoints();
   if ( numEndpt < 0 )
   {
      return 0;
   }

   return (unsigned int)numEndpt;
}


/*****************************************************************************
*  FUNCTION:   vrgEndptGetNumFxsEndpoints
*
*  PURPOSE:    Retrieve the number of FXS endpoints in a collection
*
*  PARAMETERS: None
*
*  RETURNS:    Number of FXS endpoints
*
*****************************************************************************/
unsigned int vrgEndptGetNumFxsEndpoints( void )
{
   int numFxsEndpt = boardHalGetNumFxsEndpoints();
   if ( numFxsEndpt < 0 )
   {
      return 0;
   }

   return (unsigned int)numFxsEndpt;
}



/*****************************************************************************
*  FUNCTION:   vrgEndptGetNumFxoEndpoints
*
*  PURPOSE:    Retrieve the number of FXO endpoints in a collection
*
*  PARAMETERS: None
*
*  RETURNS:    Number of FXO endpoints
*
*****************************************************************************/
unsigned int vrgEndptGetNumFxoEndpoints( void )
{
   int numFxoEntpt = boardHalGetNumFxoEndpoints();
   if ( numFxoEntpt < 0 )
   {
      return 0;
   }

   return (unsigned int)numFxoEntpt;
}


/*
*****************************************************************************
** FUNCTION:   vrgEndptGetNumDectEndpoints
**
** PURPOSE:    Retrieve the number of DECT endpoints in a collection
**
** PARAMETERS: None
**
** RETURNS:    Number of DECT endpoints
**
*****************************************************************************
*/
unsigned int vrgEndptGetNumDectEndpoints( void )
{
   int numDectEndpt = boardHalGetNumDectEndpoints();
   if ( numDectEndpt < 0 )
   {
      return 0;
   }

   return (unsigned int)numDectEndpt;
}

#if defined( BRCM_NTR_SUPPORT )
/*****************************************************************************
*  FUNCTION:   vrgEndptNtrCmd
*
*  PURPOSE:    Send command to the dispatcher to execute an NTR command.
*
*  PARAMETERS: ntrParm structure filled in with the new Ndiv_frac value for the
*              PCM feedback control register
*
*  RETURNS:    ntrParm->status = EPSTATUS_SUCCESS if PCM register write is success
*              EPSTATUS_NOTREADY otherwise
*
*****************************************************************************/
EPSTATUS vrgEndptNtrCmd
(
   ENDPT_STATE  *endptState,
   EPNTR_PARMS  *ntrParms
)
{
   VRG_EPT_CMD vrgCmd;
   VRG_EPT_CMD *vrgCmdp = &vrgCmd;

   VRG_VALIDATE_INITIALIZATION();

   /* Construct the command */
   vrgCmd.command      = VRG_EPT_NTR_CMD;
   vrgCmd.arguments[0] = (unsigned long)endptState;
   vrgCmd.arguments[1] = (unsigned int)ntrParms->ntrAction;
   vrgCmd.arguments[2] = (unsigned int)ntrParms->isEnbl;
   vrgCmd.arguments[3] = (unsigned int)ntrParms->pcmStepsAdjust;
   vrgCmd.arguments[4] = (unsigned int)ntrParms->localCount;
   vrgCmd.arguments[5] = (unsigned int)ntrParms->ntrCount;
   vrgCmd.arguments[6] = (unsigned int)ntrParms->ndivInt;
   vrgCmd.arguments[7] = (unsigned int)ntrParms->ndivFrac;

   /* post the command into cmdQ, wait for response from VRG dispatcher */
   POST_EPTCMD_WAIT_FOR_SEM_RETURN_ERROR( vrgEptCmdQ, &vrgCmdp, &(vrgCmdp->cmd_sem) );

   return vrgCmd.status;
}
#endif /* BRCM_NTR_SUPPORT */

/*****************************************************************************
*  FUNCTION:   vrgEndptCapabilities
*
*  PURPOSE:    Send command to dispatcher to retrieve endpt capabilities.
*
*  PARAMETERS: endptState   - a pointer to endpoint state structure
*              capabilities - a pointer to the capabilities struct to populate
*
*  RETURNS:    EPSTATUS
*
*  NOTE:
*****************************************************************************/
EPSTATUS vrgEndptCapabilities
(
   ENDPT_STATE   *endptState,
   EPZCAP        *capabilities
)
{
   VRG_EPT_CMD vrgCmd;
   VRG_EPT_CMD *vrgCmdp = &vrgCmd;

   VRG_VALIDATE_INITIALIZATION();

   /* Construct the command */
   vrgCmd.command      = VRG_EPT_CAPABILITIES;
   vrgCmd.status       = EPSTATUS_SUCCESS;
   vrgCmd.arguments[0] = (unsigned long)endptState;
   vrgCmd.arguments[1] = (unsigned long)capabilities;

   /* post the command into cmdQ, wait for response from VRG dispatcher */
   POST_EPTCMD_WAIT_FOR_SEM_RETURN_ERROR( vrgEptCmdQ, &vrgCmdp, &(vrgCmdp->cmd_sem) );

   return vrgCmd.status;
}

/*****************************************************************************
*  FUNCTION:   vrgEndptSignal
*
*  PURPOSE:    Send command to dispatcher to generate a signal on the endpt.
*
*  PARAMETERS: endptState - a pointer to endpoint state structure
*              cnxId  - connection identifier (-1 if not applicable)
*              signal - signal type code (see EPSIG)
*              value  - signal value
*                       BR signal types - 1
*                       OO signal types - 0 == off, 1 == on
*                       TO signal types - 0 = stop/off, 1= start/on
*                       String types - (char *) cast to NULL-term string value
**             duration   - pulse duration (-1 if not used)
**             period     - pulse period (-1 if not used)
**             repetition - depending on the pulsed signal, this parameter
**                          has different meaning:
**                            - 'em': defines the report pulse count (rpc)
**                            - other pulsed signals: defines the repetition (rep)
**                          (-1 if not used)
*
*  RETURNS:    EPSTATUS
*
*****************************************************************************/
EPSTATUS vrgEndptSignal
(
   ENDPT_STATE   *endptState,
   int            cnxId,
   EPSIG          signal,
   unsigned long  value,
   int            duration,
   int            period,
   int            repetition
)
{
   VRG_EPT_CMD vrgCmd;
   VRG_EPT_CMD *vrgCmdp = &vrgCmd;

   VRG_VALIDATE_INITIALIZATION();

   /* Construct the command */
   vrgCmd.command      = VRG_EPT_SIGNAL;
   vrgCmd.status       = EPSTATUS_SUCCESS;
   vrgCmd.arguments[0] = (unsigned long)endptState;
   vrgCmd.arguments[1] = (unsigned int)cnxId;
   vrgCmd.arguments[2] = (unsigned long)&signal;
   vrgCmd.arguments[3] = (unsigned long)value;
   vrgCmd.arguments[4] = (unsigned int)duration;
   vrgCmd.arguments[5] = (unsigned int)period;
   vrgCmd.arguments[6] = (unsigned int)repetition;

   /* post the command into cmdQ, wait for response from VRG dispatcher */
   POST_EPTCMD_WAIT_FOR_SEM_RETURN_ERROR( vrgEptCmdQ, &vrgCmdp, &(vrgCmdp->cmd_sem) );

   return vrgCmd.status;
}

/*****************************************************************************
*  FUNCTION:   vrgEndptCreateConnection
*
*  PURPOSE:    Send command to dispatcher to create a connection.
*
*  PARAMETERS: endptState - pointer to endpoint state structure
*              cnxId      - connection identifier
*              cnxParam   - ptr to connection parameter block
*
*  RETURNS:    EPSTATUS
*
*  NOTE:
*****************************************************************************/
EPSTATUS vrgEndptCreateConnection
(
   ENDPT_STATE   *endptState,
   int            cnxId,
   EPZCNXPARAM   *cnxParam
)
{
   VRG_EPT_CMD vrgCmd;
   VRG_EPT_CMD *vrgCmdp = &vrgCmd;

   VRG_VALIDATE_INITIALIZATION();

   /* Construct the command */
   vrgCmd.command      = VRG_EPT_CREATE_CNX;
   vrgCmd.status       = EPSTATUS_SUCCESS;
   vrgCmd.arguments[0] = (unsigned long)endptState;
   vrgCmd.arguments[1] = (unsigned int)cnxId;
   vrgCmd.arguments[2] = (unsigned long)cnxParam;

   /* post the command into cmdQ, wait for response from VRG dispatcher */
   POST_EPTCMD_WAIT_FOR_SEM_RETURN_ERROR( vrgEptCmdQ, &vrgCmdp, &(vrgCmdp->cmd_sem) );

   return vrgCmd.status;
}

/*****************************************************************************
*  FUNCTION:   vrgEndptModifyConnection
*
*  PURPOSE:    Send command to the dispatcher to modify a connection.
*
*  PARAMETERS: endptState - pointer to endpoint state structure
*              cnxId      - connection identifier
*              mute       - mute status of the connection
*
*  RETURNS:    EPSTATUS
*
*  NOTE:
*****************************************************************************/
EPSTATUS vrgEndptModifyConnection
(
   ENDPT_STATE   *endptState,
   int            cnxId,
   EPZCNXPARAM   *cnxParam
)
{
   VRG_EPT_CMD vrgCmd;
   VRG_EPT_CMD *vrgCmdp = &vrgCmd;

   VRG_VALIDATE_INITIALIZATION();

   /* Construct the command */
   vrgCmd.command      = VRG_EPT_MODIFY_CNX;
   vrgCmd.status       = EPSTATUS_SUCCESS;
   vrgCmd.arguments[0] = (unsigned long)endptState;
   vrgCmd.arguments[1] = (unsigned int)cnxId;
   vrgCmd.arguments[2] = (unsigned long)cnxParam;

   /* post the command into cmdQ, wait for response from VRG dispatcher */
   POST_EPTCMD_WAIT_FOR_SEM_RETURN_ERROR( vrgEptCmdQ, &vrgCmdp, &(vrgCmdp->cmd_sem) );

   return vrgCmd.status;
}

/*****************************************************************************
*  FUNCTION:   vrgEndptDeleteConnection
*
*  PURPOSE:    Send command to dispatcher to delete a connection.
*
*  PARAMETERS: endptState - a pointer to endpoint state structure
*              cnxId      - connection identifier
*
*  RETURNS:    EPSTATUS
*
*  NOTE:
*****************************************************************************/
EPSTATUS vrgEndptDeleteConnection( ENDPT_STATE *endptState, int cnxId )
{
   VRG_EPT_CMD vrgCmd;
   VRG_EPT_CMD *vrgCmdp = &vrgCmd;

   VRG_VALIDATE_INITIALIZATION();

   /* Construct the command */
   vrgCmd.command      = VRG_EPT_DELETE_CNX;
   vrgCmd.status       = EPSTATUS_SUCCESS;
   vrgCmd.arguments[0] = (unsigned long)endptState;
   vrgCmd.arguments[1] = (unsigned int)cnxId;

   /* post the command into cmdQ, wait for response from VRG dispatcher */
   POST_EPTCMD_WAIT_FOR_SEM_RETURN_ERROR( vrgEptCmdQ, &vrgCmdp, &(vrgCmdp->cmd_sem) );

   return vrgCmd.status;
}

/*****************************************************************************
*  FUNCTION:   vrgEndptGetRtpStats
*
*  PURPOSE:    Send command to dispatcher to get RTP statistics.
*
*  PARAMETERS: endptstate         - endpt state
*              cxid               - connection id
*              epRtpStats         - statistics to be populated
*
*
*  RETURNS:    none
*
*  NOTE:
*****************************************************************************/
EPSTATUS vrgEndptGetRtpStats( ENDPT_STATE *endptState, int cnxId, EPZCNXSTATS *epRtpStats, BOOL bReset )
{
   VRG_EPT_CMD vrgCmd;
   VRG_EPT_CMD *vrgCmdp = &vrgCmd;

   VRG_VALIDATE_INITIALIZATION();

   /* Construct the command */
   vrgCmd.command      = VRG_EPT_GET_RTP_STATS;
   vrgCmd.status       = EPSTATUS_SUCCESS;
   vrgCmd.arguments[0] = (unsigned long)endptState;
   vrgCmd.arguments[1] = (unsigned int)cnxId;
   vrgCmd.arguments[2] = (unsigned long)epRtpStats;
   vrgCmd.arguments[3] = (unsigned int)bReset;

   /* post the command into cmdQ, wait for response from VRG dispatcher */
   POST_EPTCMD_WAIT_FOR_SEM_RETURN_ERROR( vrgEptCmdQ, &vrgCmdp, &(vrgCmdp->cmd_sem) );

   return vrgCmd.status;
}

/*
*****************************************************************************
** FUNCTION:   vrgEndptPacket
**
** PURPOSE:    Transmit a endpt packet to the endpoint. This function is asynchronous,
**             it does not wait for the data to be transmitted  before returning.
**             In addition, the buffer release mechanism is asynchronous.
**             The endpoint owns the packet passed to this function until a callback
**             is invoked releasing the packet back to the caller (endptPacketReleaseCallback).
**             The value of 'bufDesc' will be passed to the callback function so that
**             the caller can identify which packet is being released by the endpoint.
**
** PARAMETERS: endptState - a pointer to endpoint state structure
**             cnxId      - the connection index
**             epPacket   - pointer to the EPPACKET packet (RTP or T.38 UDP)
**             length     - the length of the RTP packet including RTP header
**             bufDesc    - buffer descriptor value that uniquely identifies
**                          the endpt packet. This value is returned in the
**                          callback invoked once the buffer has been completely
**                          transmitted. This value is only meaningful to the
**                          caller and is opaque to the endpoint.
**
** RETURNS:    EPSTATUS
**
** NOTE:       If this function does not return EPSTATUS_SUCCESS, it is the caller's
**             responsibility to free the packet.
**
*****************************************************************************
*/
EPSTATUS vrgEndptPacket
(
   ENDPT_STATE   *endptState,
   int            cnxId,
   EPPACKET      *epPacket,
   int            length,
   unsigned int   bufDesc
)
{
   VRG_ENDPT*        state;
   CNXSTATE*         cnx;
   int               cnxIndex;
   BOOL              packetSent;
   RTPPKT_TYPE       rtpType;
   EPSTATUS          status = EPSTATUS_SUCCESS;

   VRG_VALIDATE_INITIALIZATION();

   /*
   ** Get the connection state
   */
   cnx = GetCnxState( cnxId );
   if( ! cnx )
   {
      status = EPSTATUS_CNX_UNKNOWN;
      VRG_LOG_DBG(( VRG_LOG_MOD_EPT, "%s status %d", __FUNCTION__, status));
      return( status );
   }
   state = GetEndptState( cnx->lineId );
   if( ! state )
   {
      status = EPSTATUS_ENDPT_UNKNOWN;
      VRG_LOG_WARN(( VRG_LOG_MOD_EPT, "%s status %d", __FUNCTION__, status));
      return( status );
   }

   /*
   ** Determine the cnx index for the endpoint
   */
   for( cnxIndex = 0; cnxIndex < VRG_ENDPT_CFG_MAX_CNX_PER_ENDPT; cnxIndex++ )
   {
      if (state->cnx[cnxIndex] == cnx)
      {
         /* cnx index found */
         break;
      }
   }
   if (cnxIndex == VRG_ENDPT_CFG_MAX_CNX_PER_ENDPT)
   {
      /* specified cnx is not within the endpoint's cnx list */
      status = EPSTATUS_CNX_UNKNOWN;
      VRG_LOG_WARN(( VRG_LOG_MOD_EPT, "%s status %d", __FUNCTION__, status));
      return( status );
   }

   /*
   ** Drop corrupted RTP packets before any RTP header field is dereferenced.
   */
   if ( ( epPacket->mediaType == EPMEDIATYPE_RTP ) &&
        ( length <= RTP_PACKET_HDR_SIZE ) )
   {
      status = EPSTATUS_ERROR;
      VRG_LOG_INFO(( VRG_LOG_MOD_EPT, "%s:%d Received corrupted RTP packet, status %d", __FUNCTION__, __LINE__, status));
      return( status );
   }

   /*
   ** first valid RTP packet in receive mode, generate the Media Start event.
   */
   if( cnx->firstValidRTPPkt && ( EPMEDIATYPE_RTP == epPacket->mediaType ) )
   {
      if ( ModeCheck( cnx->mode, RECVMODE) )
      {
         cnx->firstValidRTPPkt = 0;
         (*endptConfig.notify)( state->endptArchive, cnxId, EPEVT_MEDIA, NULL, 0, -1 );
      }
   }

   /*
   ** If in network loopback mode, reflect all packets
   */
   if( cnx->mode == EPCNXMODE_LOOP )
   {
      (*endptConfig.packet)( state->endptArchive, cnx->cnxId, epPacket, length );
   }

   /*
   ** Verify connection is in a mode that is supposed to receive packets
   */
   packetSent = FALSE;

   if ( state->bGR303Support )
   {
      /* RTP packet */
      if ( epPacket->mediaType == EPMEDIATYPE_RTP )
      {
         /* Determine the packet type */
         rtpType = RtpGetPacketType(  &cnx->rtpstate, (RTPPACKET *)epPacket->packetp, length, state->bGR303Support );

         switch ( rtpType )
         {
            /* NTE packet requesting for ringing tones */
            case RTPPKT_RING_EVENT:
            {
               if ( !state->offHook )
               {
                  if( state->casCtlBits != EP_CAS_CTL_RINGING )
                  {
                     /* starts ringing */
                     casCtlRingOn( state->casCtlHandle );

                     state->casCtlBits = EP_CAS_CTL_RINGING;

                     (*endptConfig.notify)( state->endptArchive, -1, EPEVT_RINGING_ON, NULL, 0, -1 );
                  }

                  /* Packet successfully sent */
                  packetSent = TRUE;

               }
               else
               {
                  status = EPSTATUS_BUSY;
                  VRG_LOG_INFO(( VRG_LOG_MOD_EPT, "%s:%d status %d", __FUNCTION__, __LINE__, status));
                  return( status );
               }
            }
            break;

            /* NTE packet to disable ringing and end OSI */
            case RTPPKT_RINGOFF_EVENT:
            {
               /* Always remove OSI */
               if ( state->casCtlBits == EP_CAS_CTL_LCFO )
               {
                  /*
                   * If On-hook then return to ALERTING
                   * (not IDLE as RINGOFF should always be preceded by RING).
                   * If Off-hook then return to ACTIVE.
                   */
                  casCtlSupervisoryDisconnectOff( state->casCtlHandle, TRUE, state->offHook );

                  state->casCtlBits = EP_CAS_CTL_LCF;

                  /* Packet successfully sent */
                  packetSent = TRUE;
               }
               /* Only remove Ring if On-hook */
               else if ( (state->casCtlBits == EP_CAS_CTL_RINGING) && !(state->offHook) )
               {
                  casCtlRingOff( state->casCtlHandle, TRUE );

                  state->casCtlBits = EP_CAS_CTL_LCF;

                  (*endptConfig.notify)( state->endptArchive, -1, EPEVT_RINGING_OFF, NULL, 0, -1 );

                  /* Packet successfully sent */
                  packetSent = TRUE;
               }
               else
               {
                  status = EPSTATUS_BUSY;
                  VRG_LOG_INFO(( VRG_LOG_MOD_EPT, "%s:%d status %d", __FUNCTION__, __LINE__, status));
                  return( status );
               }
            }
            break;

            /* Reverse Loop Current Feed(Reverser battery) */
            case RTPPKT_RLCF_EVENT:
            {
                /* call CAS control function to set the polarity */
                casCtlChangePolarity( state->casCtlHandle,
                         CAS_CTL_POLARITY_REVERSE,
                         CAS_CTL_EVENT_NONE,
                         0 );
            }
            break;
            /* NTE packet requesting for OSI events */
            case RTPPKT_OSI_EVENT:
            {
               if ( state->casCtlBits != EP_CAS_CTL_LCFO )
               {
                  /* Start OSI */
                  casCtlSupervisoryDisconnectOn( state->casCtlHandle );

                  state->casCtlBits = EP_CAS_CTL_LCFO;
               }
               packetSent = TRUE;
            }
            break;

            case RTPPKT_DTMF_EVENT:
            case RTPPKT_MEDIA:
            {
               /* If the packet is smaller than the size of just an RTP header,
                * drop it since the DSP can't even start decoding a NULL
                * payload. */
               if(length <= RTP_PACKET_HDR_SIZE)
               {
                  break;
               }

               /*  No need to do ModeCheck() here.
                *  Send/Recv mode is set in SetRtpMode(); we should pass received pkts to RTP service.
                *  If in receiving mode, rtp packets are counted and processed by DSP;
                *  if in non-receiving mode, rtp packets are counted only.
                  */
               if ( HAPISUCCESS == hdspSendCmdDataAsync( cnx->vhdhdl,
                                       HAPINET_EGRESSRTPPKT,
                                       HSCMDEXTDATA_ASYNC,
                                       length,
                                       (RTPPACKET *) epPacket->packetp ))
               {
                  packetSent = TRUE;
               }
            }
            break;

            default:
            {
            }
         }
      }
      /* T.38 packet */
      if ( epPacket->mediaType == EPMEDIATYPE_T38 )
      {
          if ( IsT38Negotiated( cnx ) )
          {
              if ( HAPISUCCESS == hdspSendT38Packet( cnx->vhdhdl,
                                                     length,
                                                     epPacket->packetp ) )
              {
                 packetSent = TRUE;
              }
              else
              {
                 VRG_LOG_WARN(( VRG_LOG_MOD_EPT, "ENDPT cnx %d: ERROR - T38 packet received in non FAXR mode; dataMode=%d",
                             cnx->cnxId, cnx->dataMode));
              }
           }
      }
      /* RTCP packet */
      if ( epPacket->mediaType == EPMEDIATYPE_RTCP )
      {
         if (HAPISUCCESS == hdspSendCmdDataAsync( cnx->vhdhdl,
                            HAPINET_EGRESSRTCPPKT,
                            HSCMDEXTDATA_ASYNC,
                            length,
                            (RTPPACKET *) epPacket->packetp ))
         {
            packetSent = TRUE;
         }
      }


      if ( packetSent == FALSE )
      {
         status = EPSTATUS_BAD_MODE;
         VRG_LOG_INFO(( VRG_LOG_MOD_EPT, "%s:%d status %d", __FUNCTION__, __LINE__, status));
         return( status );
      }

   }
   else
   {
      /* GR303 Support is false */

      /* Only process packet if we are in the non-mute mode */
      if ( cnx->bMuteT38 == FALSE )
      {
         /* RTP packet */
         if ( epPacket->mediaType == EPMEDIATYPE_RTP )
         {
            /* Determine the packet type */
            rtpType = RtpGetPacketType(  &cnx->rtpstate, (RTPPACKET *)epPacket->packetp, length, state->bGR303Support );

            switch (rtpType)
            {
               /* NTE packet requesting for ringing tones */
               case RTPPKT_RING_EVENT:
               {
                  if ( ModeCheck( cnx->mode, RECVMODE ))
                  {
                     if ( !state->offHook )
                     {
                        if( state->casCtlBits != EP_CAS_CTL_RINGING )
                        {
                           /* starts ringing */
                           casCtlRingOn( state->casCtlHandle );

                           state->casCtlBits = EP_CAS_CTL_RINGING;
                        }
                        packetSent = TRUE;

                     }
                     else
                     {
                        status = EPSTATUS_BUSY;
                        VRG_LOG_INFO(( VRG_LOG_MOD_EPT, "%s:%d status %d", __FUNCTION__, __LINE__, status));
                        return( status );
                     }
                  }
               }
               break;

               /* NTE packet requesting for OSI events */
               case RTPPKT_OSI_EVENT:
               {
                  if ( ModeCheck( cnx->mode, RECVMODE ) )
                  {
                     if ( !state->offHook )
                     {
                        if ( state->casCtlBits != EP_CAS_CTL_LCFO )
                        {
                           /* activate VMWI */
                           casCtlSupervisoryDisconnectOn( state->casCtlHandle );

                           state->casCtlBits = EP_CAS_CTL_LCFO;
                        }
                        packetSent = TRUE;

                     }
                     else
                     {
                        status = EPSTATUS_BUSY;
                        VRG_LOG_INFO(( VRG_LOG_MOD_EPT, "%s:%d status %d", __FUNCTION__, __LINE__, status));
                        return( status );
                     }
                  }
               }
               break;

               case RTPPKT_DTMF_EVENT:
               case RTPPKT_MEDIA:
               {
                  if ( ModeCheck( cnx->mode, RECVMODE ))
                  {
                     if ( state->casCtlBits == EP_CAS_CTL_RINGING )
                     {
                        /* stops ringing */
                        casCtlRingOff( state->casCtlHandle, TRUE );

                        state->casCtlBits = EP_CAS_CTL_LCF;
                     }

                     if ( state->casCtlBits == EP_CAS_CTL_LCFO )
                     {
                        /* End OSI */
                        casCtlSupervisoryDisconnectOff( state->casCtlHandle, FALSE, state->offHook );

                        state->casCtlBits = EP_CAS_CTL_LCF;
                     }
                  }

                  /* If the packet is smaller than the size of just an RTP header,
                   * drop it since the DSP can't even start decoding a NULL
                   * payload. */
                  if(length <= RTP_PACKET_HDR_SIZE)
                  {
                     break;
                  }

                  /*  No need to do ModeCheck() here.
                   *  Send/Recv mode is set in SetRtpMode(); we should pass received pkts to RTP service.
                   *  If in receiving mode, rtp packets are counted and processed by DSP;
                   *  if in non-receiving mode, rtp packets are counted only.
                   */
                  if ( HAPISUCCESS == hdspSendCmdDataAsync( cnx->vhdhdl,
                            HAPINET_EGRESSRTPPKT,
                            HSCMDEXTDATA_ASYNC,
                            length,
                            (RTPPACKET *) epPacket->packetp ))
                  {
                     packetSent = TRUE;
                  }
               }
               break;

               default:
               {
               }

            }
         }

         /* T.38 packet */
         if ( epPacket->mediaType == EPMEDIATYPE_T38 )
         {
            if ( ModeCheck( cnx->mode, RECVMODE ))
            {
               /* Ignore T.38 packets when we are supposed to mute audio and discard
               ** all rogue egress T.38 packets */
               if ( IsT38Negotiated( cnx ) )
               {
                  if ( HAPISUCCESS == hdspSendT38Packet( cnx->vhdhdl,
                                                         length,
                                                         epPacket->packetp ))
                  {
                     packetSent = TRUE;
                  }
               }
               else
               {
                  VRG_LOG_WARN(( VRG_LOG_MOD_EPT, "ENDPT cnx %d: ERROR - T38 packet received in non FAXR mode; dataMode=%d",
                         cnx->cnxId, cnx->dataMode));
               }
            }
         }
      }

      /* RTCP packet */
      if ( epPacket->mediaType == EPMEDIATYPE_RTCP )
      {
         if (HAPISUCCESS == hdspSendCmdDataAsync( cnx->vhdhdl,
                            HAPINET_EGRESSRTCPPKT,
                            HSCMDEXTDATA_ASYNC,
                            length,
                            (RTPPACKET *) epPacket->packetp ))
         {
            packetSent = TRUE;
         }
      }

      if ( packetSent == FALSE )
      {
         status = EPSTATUS_BAD_MODE;
         VRG_LOG_INFO(( VRG_LOG_MOD_EPT, "%s:%d status %d", __FUNCTION__, __LINE__, status));
         return( status );
      }

   }


   /*
   ** Free the buffer back to the caller
   */
   if ( endptConfig.packetRelease != NULL  )
   {
      (*endptConfig.packetRelease)( state->endptArchive, cnxId, bufDesc );
   }

   return ( EPSTATUS_SUCCESS );
}

/*
*****************************************************************************
** FUNCTION:   vrgEndptConsoleCmd
**
** PURPOSE:    Send command to dispatcher to process endpt console command.
**
** PARAMETERS: endptState        - a pointer to endpoint state structure
**                                 (lineId needs to be filled in)
**
**             cmd               - endpoint console command type
**             consoleCmdParams  - additional parameters
**
** RETURNS:    Nothing
**
** NOTE:
*****************************************************************************
*/
EPSTATUS vrgEndptConsoleCmd
(
   ENDPT_STATE   *endptState,
   EPCONSOLECMD   cmd,
   EPCMD_PARMS   *consoleCmdParams
)
{
   VRG_EPT_CMD vrgCmd;
   VRG_EPT_CMD *vrgCmdp = &vrgCmd;

   VRG_VALIDATE_INITIALIZATION();

   /* Construct the command */
   vrgCmd.command      = VRG_EPT_CONSOLE_CMD;
   vrgCmd.status       = EPSTATUS_SUCCESS;
   vrgCmd.arguments[0] = (unsigned long)endptState;
   vrgCmd.arguments[1] = (unsigned long)&cmd;
   vrgCmd.arguments[2] = (unsigned long)consoleCmdParams;

   /* post the command into cmdQ, wait for response from VRG dispatcher */
   POST_EPTCMD_WAIT_FOR_SEM_RETURN_ERROR( vrgEptCmdQ, &vrgCmdp, &(vrgCmdp->cmd_sem) );

   return vrgCmd.status;
}

EPSTATUS vrgEndptSendCasEvt( ENDPT_STATE *endptState, unsigned int casEvtType, unsigned int casCtlEvt )
{
   VRG_EVT vrgEvt;

   VRG_VALIDATE_INITIALIZATION();

   memset( &vrgEvt, 0, sizeof( vrgEvt ));

   vrgEvt.type                = VRG_EVT_TYPE_CAS;
   vrgEvt.evt.cas.handle      = vrgEndpt[ endptState->lineId ].casCtlHandle;
   vrgEvt.evt.cas.eventType   = (CAS_CTL_EVENT_TYPE)casEvtType;
   vrgEvt.evt.cas.eventId     = (CAS_CTL_EVENT)casCtlEvt;

   /* Post this event for the VRG_EVT task to process */
   if( vrgEventQ != -1 )
   {
      if( VrgQueuePost( vrgEventQ, (void*)&vrgEvt, sizeof( vrgEvt )) != BUF_STATUS_OK )
      {
         VRG_LOG_ERROR(( VRG_LOG_MOD_EPT, "%s: VrgQueuePost failed!\n", __FUNCTION__ ));
      }
   }

   return ( EPSTATUS_SUCCESS );
}

/*****************************************************************************
*  FUNCTION:   vrgEndptMuteConnection
*
*  PURPOSE:    Send command to the dispatcher to mute a connection.
*
*  PARAMETERS: endptState - pointer to endpoint state structure
*              cnxId      - connection identifier
*              mute       - mute status of the connection
*
*  RETURNS:    EPSTATUS
*
*  NOTE:
*****************************************************************************/
EPSTATUS vrgEndptMuteConnection
(
   ENDPT_STATE   *endptState,
   int            cnxId,
   BOOL           mute
)
{
   VRG_EPT_CMD vrgCmd;
   VRG_EPT_CMD *vrgCmdp = &vrgCmd;

   VRG_VALIDATE_INITIALIZATION();

   /* Construct the command */
   vrgCmd.command      = VRG_EPT_MUTE_CNX;
   vrgCmd.status       = EPSTATUS_SUCCESS;
   vrgCmd.arguments[0] = (unsigned long)endptState;
   vrgCmd.arguments[1] = (unsigned int)cnxId;
   vrgCmd.arguments[2] = (unsigned int)mute;

   /* post the command into cmdQ, wait for response from VRG dispatcher */
   POST_EPTCMD_WAIT_FOR_SEM_RETURN_ERROR( vrgEptCmdQ, &vrgCmdp, &(vrgCmdp->cmd_sem) );

   return vrgCmd.status;
}

/*****************************************************************************
*  FUNCTION:   vrgEndptLinkInternal
*
*  PURPOSE:    Send command to the dispatcher to link or unlink two endpts.
*
*  PARAMETERS: endptState      - pointer to endpoint state structure
*              otherEndptState - pointer to other endpoint state struct
*              link            - whether or not to link or unlink
*
*  RETURNS:    EPSTATUS
*
*  NOTE:
*****************************************************************************/
EPSTATUS vrgEndptLinkInternal
(
   ENDPT_STATE   *endptState,
   ENDPT_STATE   *otherEndptState,
   BOOL           link
)
{
   VRG_EPT_CMD vrgCmd;
   VRG_EPT_CMD *vrgCmdp = &vrgCmd;

   VRG_VALIDATE_INITIALIZATION();

   /* Construct the command */
   vrgCmd.command      = VRG_EPT_LINK_INT;
   vrgCmd.status       = EPSTATUS_SUCCESS;
   vrgCmd.arguments[0] = (unsigned long)endptState;
   vrgCmd.arguments[1] = (unsigned long)otherEndptState;
   vrgCmd.arguments[2] = (unsigned int)link;

   /* post the command into cmdQ, wait for response from VRG dispatcher */
   POST_EPTCMD_WAIT_FOR_SEM_RETURN_ERROR( vrgEptCmdQ, &vrgCmdp, &(vrgCmdp->cmd_sem) );

   return vrgCmd.status;
}

/*
*****************************************************************************
** FUNCTION:   vrgEndptResetBuildOut
**
** PURPOSE:    Reset build out if there is only 1 cnx assiocated with
**             the current endpt.
**
** PARAMETERS: lineId - current endpt
**             vhdhdl - line vhd handle
**
** RETURNS:    nothing
**
** NOTE:
*****************************************************************************
*/
EPSTATUS vrgEndptResetBuildOut( int lineId, int vhdhdl )
{
   VRG_ENDPT  *state;
   int         i;
   SINT16      status;

   VRG_VALIDATE_INITIALIZATION();

   state = GetEndptState( lineId );

   /*
   ** Check if there are more than 1 active cnx assiocated with the
   ** current endpt.
   */
   for( i = 0; i < VRG_ENDPT_CFG_MAX_CNX_PER_ENDPT; i++ )
   {
      if ( ( state->cnx[i] ) && ( state->cnx[i]->cnxId != CNX_UNUSED ) &&
           ( state->cnx[i]->vhdhdl != vhdhdl ) )
      {
         break;
      }
   }

   /* Only 1 cnx assiocated with the endpt - reset build out */
   if ( i == VRG_ENDPT_CFG_MAX_CNX_PER_ENDPT )
   {
      status = hdspSendCmdData( HAPIRESMAN,
                                HAPI_SWB_CALL_END_CMD,
                                HSCMDDATA,
                                vhdhdl,
                                0 );

      if ( status != HAPISUCCESS )
      {
         VRG_LOG_WARN(( VRG_LOG_MOD_EPT, "ERROR reset build out failed for vhdhdl 0x%x", vhdhdl ));
      }
   }
   return EPSTATUS_SUCCESS;
}

/*
*****************************************************************************
** FUNCTION:   vrgEndptRetrievePlcSettings
**
** PURPOSE:    Determine PLC settings for the codec in question
**
** PARAMETERS: codec - codec type to look up PLC settings for
**
** RETURNS:    PLC type to use
**
** NOTE:
*****************************************************************************
*/
UINT16 vrgEndptRetrievePlcSettings( CODEC_TYPE codec )
{
   UINT32 PLCAlg;

   switch ( codec )
   {
      case ( CODEC_PCMU ):
      case ( CODEC_PCMA ):
      {
         /* PLC algorithm is provisioned to PLC_BVC. Check vrgProv.c file */
         if ( Provision(NULL, EPPROV_PreferredPLCAlg, &PLCAlg) == EPSTATUS_SUCCESS )
         {
            switch ( PLCAlg )
            {
               case ( PLC_BVC ):
               {
                  /* Since BVC offers better loss concealment than GPLC, we'll use
                  ** BVC if the DSP image supports it */
                  if ( gDspCfg.bvcSupport )
                  {
                     return ( PLC_BVC );
                  }
               }
               break;

               case ( PLC_G711_APXI ):
               {
                  if ( gDspCfg.g711Apx1Support )
                  {
                     return ( PLC_G711_APXI );
                  }
               }
               break;

               default:
               {
               }
            }
            break;
         }
         else
         {
            VRG_LOG_ERROR(( VRG_LOG_MOD_EPT, "%s: PLC algorithm is not provisioned!\n", __FUNCTION__ ));
         }
      }
      break;

      default:
      {
      }
      break;
   }

   if ( gDspCfg.gplcSupport )
   {
      return ( PLC_FRAMEREPEAT );
   }

   return ( PLC_OFF );
}

/*
*****************************************************************************
** FUNCTION:   RtpGetPacketType
**
** PURPOSE:    Categorize the RTP packet (media, dtmf, ringing, lcs...etc)
**
** PARAMETERS: state     - pointer to endpoint's RTP state struct
**             rtpPacket - ptr to the RTP packet received
**             length    - length of RTP packet
**             bGR303Support - Indicates whether GR303 (RFC 2833 for trunking) is enabled
**
** RETURNS:    RTP packet type
**
*****************************************************************************
*/
static RTPPKT_TYPE RtpGetPacketType(RTPSTATE* state, RTPPACKET* rtpPacket, int length, BOOL bGR303Support)
{
   RTP_PAYLOAD_TYPE    payloadType;
   RTP_PAYLOAD_TYPE    NTEpayloadType;
   NTE_PAYLOAD*        ntep;

   /* parse packet for info needed */
   RtpParsePacket( state, rtpPacket, length );

   payloadType = rtpPacket->pt;

   if (bGR303Support)
   {
      /* Act based upon the received RTP payload type */
      NTEpayloadType = state->recvNtePayloadType;

      if ( NTEpayloadType == payloadType )
      {
         ntep = state->pPayload;

         /* NULL pPayload means that RtpParsePacket found issues with packet length */
         if (ntep == NULL)
         {
            return ( RTPPKT_UNSUPPORTED );
         }

         if ( ntep->event == RTP_NTE_RING )
         {
            return ( RTPPKT_RING_EVENT );
         }
         else if ( ntep->event == RTP_NTE_RINGOFF )
         {
            return ( RTPPKT_RINGOFF_EVENT );
         }
         else if (ntep->event == RTP_NTE_OSI)
         {
            return ( RTPPKT_OSI_EVENT );
         }
         else if (ntep->event == RTP_NTE_RLCF)
         {
            return ( RTPPKT_RLCF_EVENT );
         }
         else
         {
            return ( RTPPKT_UNSUPPORTED );
         }
      }
      else
      {
         return ( RTPPKT_MEDIA );
      }
   }
   else
   {
      /* Act based upon the received RTP payload type */
      NTEpayloadType = RtpGetNtePayloadType( state, 0 );

      if ( NTEpayloadType == payloadType )
      {
         ntep = state->pPayload;

         /* NULL pPayload means that RtpParsePacket found issues with packet length */
         if (ntep == NULL)
         {
            return ( RTPPKT_UNSUPPORTED );
         }

         if (ntep->event == RTP_NTE_RING)
         {
            return ( RTPPKT_RING_EVENT );
         }
         else if (ntep->event == RTP_NTE_OSI)
         {
            return ( RTPPKT_OSI_EVENT );
         }
         else if ( ntep->event <= RTP_NTE_DTMFD )
         {
            return ( RTPPKT_DTMF_EVENT );
         }
         else
         {
            return ( RTPPKT_UNSUPPORTED );
         }
      }
      else
      {
         return ( RTPPKT_MEDIA );
      }
   }
}

/*
*****************************************************************************
** FUNCTION:   RtpGetNtePayloadType
**
** PURPOSE:    Retrieve a RTP payload type for NTE codec
**
** PARAMETERS: state       - pointer to endpoint's RTP state struct
**             sendFlag    - indicates whether this is an ingress or egress
**                           codec
**
** RETURNS:    codec rate
*****************************************************************************
*/
static UINT8 RtpGetNtePayloadType( RTPSTATE* state, UINT8 sendFlag )
{
   if ( sendFlag )
   {
      return ( state->sendNtePayloadType );
   }
   else
   {
      return ( state->recvNtePayloadType );
   }
}

/*
*****************************************************************************
** FUNCTION:   RtpParsePacket
**
** PURPOSE:    parse RTP data packet and store packet information to ease processing
**
** PARAMETERS: state     - pointer to endpoint's RTP state struct
**             rtpPacket - pointer to the RTP packet
**             length    - length of RTP packet (ie. header + payload) size in bytes
**
** RETURNS:    nothing
**
** NOTE:       The control structure indexed by the handle is updated. 
**              state->pPayload is returned as NULL if the function finds issues or
**              inconsistencies with packet length
*****************************************************************************
*/
static void RtpParsePacket( RTPSTATE* state, RTPPACKET* rtpPacket, int length)
{
   char* buf = (char*) rtpPacket;

   /* No padding, CSRC and extension byte initially */
   memset(&state->stats, 0, sizeof(RTPSTATS));

   /*
    * Before we know anything about the packet, set the state payload to
    *  NULL, so the caller will know what to do with this value. pPayload will
    *  only be valid after all checks are passed 
    */
   state->pPayload = NULL;
   if ( length < (int)sizeof(RTPPACKET) )
   {
      return;
   }

   /* find padding byte */
   if ( rtpPacket->p != 0) /* p == 1 */
   {
      /* last octet of the payload contains the padding size */
      state->stats.bPaddingByte = buf[length-1];
   }

   /* find CSRC source */
   if (rtpPacket->cc != 0) /* cc == 1 to 16 */
   {
      state->stats.wCSRCByte = (UINT16)rtpPacket->cc;
      state->stats.wCSRCByte <<= 2;   /* cc * 4; */
   }
   else
   {
      state->stats.wCSRCByte = 0;
   }

   /* 
    * If the header plus CSRC byte from cc is more than overall length,
    *  return. This means that cc (CSRC count) is not coherent with packet length.
    */
   if ( length < (int)(sizeof(RTPPACKET) + state->stats.wCSRCByte) )
   {
      state->stats.wCSRCByte = 0;
      return;
   }

   /* find extension byte */
   if (rtpPacket->x != 0) /* x == 1 */
   {
      UINT16 extlen;

      /* 
       * If the header plus CSRC plus header extension is more than overall length,
       *  return as the actual length is not coherent with extension and CSRC being present.
       */
      if ( length < (int)(sizeof(RTPPACKET) + state->stats.wCSRCByte + 4) )
      {
         return;
      }

      /* Extension length */
      extlen = *(UINT16*)&buf[sizeof(RTPPACKET) + state->stats.wCSRCByte + 2];

      /*
      ** number of 16 bit byte = (number of 32 bit word + 1) x 2
      ** (+1 comes from the extension descriptor.  Please see section 5.3.1 RFC1889)
      */
      state->stats.wExtensionByte = (UINT16) ((bosSocketNtoHS(extlen) + 1) << 1);
   }

   /* 
    * Final guard to make the payload assignment safe. Header plus CSRC plus extension 
    *  are guaranteed to fit into the provided packet length
    */
   if ( length < (int)(sizeof(RTPPACKET) + state->stats.wCSRCByte + state->stats.wExtensionByte) )
   {
      state->stats.wExtensionByte = 0;
      return;
   }

   state->pPayload = (char*)rtpPacket + sizeof(RTPPACKET) + state->stats.wCSRCByte + state->stats.wExtensionByte;   /* neglect CSRC  */
}

/*
*****************************************************************************
** FUNCTION:   isEndptInitialized
**
** PURPOSE:    returns if endpoint has been initialized
**
** PARAMETERS: None
**
** RETURNS:    TRUE if endpoint has been initialized
**             otherwise FALSE
**
*****************************************************************************
*/
BOOL isEndptInitialized(void)
{
   pthread_mutex_lock( &endptInitDeinitLock );
   BOOL bInit = endptInitialized;
   pthread_mutex_unlock( &endptInitDeinitLock );
   return bInit;
}

/* Deprecated API functions */
EPSTATUS vrgEndptDriverOpen(void) { return EPSTATUS_ERROR; }
EPSTATUS vrgEndptDriverClose(void) { return EPSTATUS_ERROR; }
EPSTATUS vrgEndptProbeSet( int deviceId, int line, int reg, int regSize, void* probeValue, int probeValueSize, int indirectValue ) { return EPSTATUS_ERROR; }
EPSTATUS vrgEndptProbeGet( int deviceId, int line, int reg, int regSize, void* probeValue, int probeValueSize, int indirectValue ) { return EPSTATUS_ERROR; }
EPSTATUS vrgEndptLogOpen(void) { return EPSTATUS_ERROR; }
EPSTATUS vrgEndptLogClose(void) { return EPSTATUS_ERROR; }
EPSTATUS vrgEndptPrintf( char* fmt, va_list vList )
{
   voiceVLog( VOICE_MODULE_GENERAL, VOICE_LOGLEVEL_ALWAYS, NULL, fmt, vList );
   return EPSTATUS_SUCCESS;
}
void vrgEndptSetRtpDroppedPacketResetCallback(void* callback) { (void)callback; }
