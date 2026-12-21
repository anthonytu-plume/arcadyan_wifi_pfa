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
*    Filename: voiceCmInterface.h
*
****************************************************************************
*    Description:
*
*      This file contains the API for the voice callmanager Interface.
*
****************************************************************************/

#ifndef _VOICE_CMINTF_H_
#define _VOICE_CMINTF_H_

/* ---- Includes  --------------------------------------------------------------- */
#include <env.h>
#include <endpoint_api.h>
#include <cfgAccess.h>
#include <cmgrApi.h>
#include <cctkApi.h>
#include <eptTypes.h>
#include <dal_voice.h>
#ifdef  BRCM_OMCI
#include "omcipm_drv_api.h"
#endif /* BRCM_OMCI */

/* ---- Private Constants ------------------------------------------------------- */
#define MAX_STR                           191
#define VOICE_DIALPLAN_DEBUG              0 /* Set to 1 to enable dialplan prints */
#define ENABLE_SESSION_CONTROL            1 /* Set to 0 to disable external session control */
#define MAX_DIGITMAP_SIZE                 12288 /* Allow up to 12k for the digitmap */
#define RTP_MIN_LOCAL_PORT                53456
#define RTP_MAX_LOCAL_PORT                63456
#define T38_MAX_CNX                       VOICE_MAX_CNX
#define T38_MAX_DGRM_SIZE                 160
#define T38_PKT_TIME                      20 /* 20ms packetization time */
#define T38_SESS_MUTEX_NAME               "T38_SESS_MUTEX"
#define T38_SESS_DEBUG                    0 /* Enable this to get error level printouts from all t38 session list accesses */
#define DEFAULT_DIGIT_MAP                 "[1-9]xxx|xx+*|xx+#|00x.T|011x.T|x+T"
#define ZERO_IP_ADDRESS_V4                "0.0.0.0"
#define ZERO_IP_ADDRESS_V6                "::"
#define ZERO_IP_ADDRESS                   (ipFamilyCfg.IpAddressFamily == BOS_IPADDRESS_TYPE_V4) ? ZERO_IP_ADDRESS_V4 : ZERO_IP_ADDRESS_V6
#define SUBNET_MASK_V4                    "255.255.255.255"
#define SUBNET_MASK_V6                    "ffff:ffff:ffff:ffff:ffff:ffff:ffff:ffff"
#define SUBNET_MASK                       (ipFamilyCfg.IpAddressFamily == BOS_IPADDRESS_TYPE_V4) ? SUBNET_MASK_V4 : SUBNET_MASK_V6
#define CMSTREAM_RTPHANDLE_UNASSIGNED     0xFFFF
#define IP_TOSBITS                        0x80
#define PSTN_INC_ROUTING_RULE_SELECT_LINE "Line"
#define PSTN_INC_ROUTING_RULE_SELECT_VOIP "Voip"
#define PSTN_INC_ROUTING_RULE_SELECT_AUTO "Auto"
#define FORCE_PCMUA_IN_CODECLIST          1
#define CM_MSGQ_THREADDEPTH               20
#define CM_MSGQ_MUTEX_NAME                "CM_MSGQ_MUTEX"
#define DIGITMAP_EXT_PROXY_NAME           "extVarProxy"
#define DIGITMAP_EXT_PROXY_PORT_NAME      "extVarProxyPort"
#define DIGITMAP_EXT_DIALPLAN_NAME        "extVarDialPlan"
#define DIGITMAP_EXT_AUDIO_PORT           "extVarAudioPort"
#define DEFAULT_SIP_PORT                  "5060"
#define DEFAULT_AUDIO_PORT                "2"
#define DAL_MAX_INT     12 /* Maximum length of an integer if represented as a string */
#define DAL_MAX_PHYREF  33 /* Maximum length of the phyreference list */

#define CMGR_DEINIT_MAXTIMEOUT            10000  /* 10 seconds */
#define CMGR_DELAY_TIME                   10

/* ---- Private Macros ----------------------------- */
#define _STR( arg )                       { arg, #arg }
#if VOICE_IPV6_SUPPORT
# define IS_NOT_FQDN(x) (ipFamilyCfg.IpAddressFamily == BOS_IPADDRESS_TYPE_V6) ? ((strchr(x, ':') == NULL) ? 0 : 1) : 0
#endif


/* ---- Constants and Macros ---------------------------------- */
/* Voice CM Interface logging macros */
#define cmintfLogErr(fmt,...)               voiceLog(VOICE_MODULE_CMINTF, VOICE_LOGLEVEL_ERROR,   __FUNCTION__, fmt, ##__VA_ARGS__)
#define cmintfLogInfo(fmt,...)              voiceLog(VOICE_MODULE_CMINTF, VOICE_LOGLEVEL_INFO,    __FUNCTION__, fmt, ##__VA_ARGS__)
#define cmintfLogDebug(fmt,...)             voiceLog(VOICE_MODULE_CMINTF, VOICE_LOGLEVEL_DEBUG,   __FUNCTION__, fmt, ##__VA_ARGS__)

#define CMINTFLOG_ERROR(fmt)                cmintfLogErr fmt
#define CMINTFLOG_INFO(fmt)                 cmintfLogInfo fmt
#define CMINTFLOG_DEBUG(fmt)                cmintfLogDebug fmt


/* ---- Private Types -------------------------- */
/* Call Manager to endpoint generic map struct. Each individual map
   will be terminated with an entry where both fields are set to
   "CMGR_INVALID_HANDLE". Since there are cases where maps are not
   1:1 between the endpoint and Call Manager, always use the first
   entry found in a search from top to bottom. */
typedef struct CMMAP
{
   const BOS_UINT32 cmId;
   const BOS_UINT32 vrgId;
} CMMAP;

typedef struct CMTEXTMAP
{
   const BOS_UINT32 uId;
   const char* sId;
} CMTEXTMAP;

typedef enum
{
   VRG_TO_CM,
   CM_TO_VRG
} CMVRG_MAP_DIRECTION;

typedef struct CMAMRMAP
{
   const BOS_UINT32 eCodec;
   const BOS_UINT32 eCodecOA;
   const BOS_UINT16 uMode;
} CMAMRMAP;

/* Combined ingress and egress media modes */
typedef struct CCTK_COMBINED_MODE
{
   CCTKMEDMODE cctkIngressMode;
   CCTKMEDMODE cctkEgressMode;
} CCTK_COMBINED_MODE;

typedef struct CMMEDIAMODEMAP
{
   const CCTK_COMBINED_MODE cctkMode;
   const EPCNXMODE vrgMode;
} CMMEDIAMODEMAP;

typedef struct CMT38SESSIONMAP
{
   BOS_UINT32 cmSes;
   BOS_UINT32 t38Hdl;
} CMT38SESSIONMAP;

typedef struct CMEVENTCBQ
{
   BOS_UINT32 uCmd;
   void*      pDat;
   BOS_UINT32 uEvt;
   BOS_UINT32 uTerminal;
} CMEVENTCBQ;

typedef struct CFGPROVIPFAMILYCFGtag
{
  BOS_IP_ADDRESS_TYPE IpAddressFamily;
}CFGPROVIPFAMILYCFG;

typedef struct CMSRTPMAP
{
   CFGSIPSRTPPREF         cctkSrtpPref;
   DAL_VOICE_SRTP_OPTIONS dalSrtpPref;
} CMSRTPMAP;


/* ---- Functions  -------------------------------------------------------------- */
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
                      CFG_ACCESS_ACT eCfgAct );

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
void cmInit( void );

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
void cmDeInit( void );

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
void vrgEndptEventCb( ENDPT_STATE *endptState, int cxid, EPEVT event, void *pdata, int length, int data );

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
void cmPostCbCmdQ( BOS_UINT32 uCmd, void* pDat, BOS_UINT32 uEvt, BOS_UINT32 uTerminal );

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
void voiceCmUpdateCctkTrace( void );

#ifdef  BRCM_OMCI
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
void omciGetRtpStats( int endpt, BCM_OMCI_PM_RTP_COUNTER *pstats );
#endif /*  BRCM_OMCI */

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
BOS_UINT32 mapItem( BOS_UINT32 itemId, CMMAP map[], CMVRG_MAP_DIRECTION direction );

#endif /* _VOICE_CMINTF_H_ */
