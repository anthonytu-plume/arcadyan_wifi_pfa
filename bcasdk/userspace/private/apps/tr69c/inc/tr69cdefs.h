/***********************************************************************
 *
 *  Copyright (c) 2006-2007  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2011:proprietary:standard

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
 *
 ************************************************************************/

#ifndef TR69C_DEFS_H
#define TR69C_DEFS_H

#include <time.h>
#include "cms.h"
#include "cms_image.h"
#include "cms_tmr.h"
#include "cms_tms.h"
#include "cms_msg_modsw.h"
#include "cms_linklist.h"
#include "qdm_xmppc.h"
#include "bcm_webproto.h"

#define DATA_MODEL_TR98         98
#define DATA_MODEL_TR181        181
/* CWMP version: MAJOR | MINOR: 0x0100 for cwmpv1.0, 0x0102 for cwmp v1.2 */
#define CWMP_VERSION_MAJOR_1 0x0100
#define CWMP_VERSION_MINOR_1 0x0001
#define CWMP_VERSION_MINOR_2 0x0002
#define CWMP_VERSION_MINOR_3 0x0003
#define CWMP_VERSION_1_0     (CWMP_VERSION_MAJOR_1)
#define CWMP_VERSION_1_1     (CWMP_VERSION_MAJOR_1|CWMP_VERSION_MINOR_1)
#define CWMP_VERSION_1_2     (CWMP_VERSION_MAJOR_1|CWMP_VERSION_MINOR_2)
#define CWMP_VERSION_1_3     (CWMP_VERSION_MAJOR_1|CWMP_VERSION_MINOR_3)

typedef enum {
    TRX_OK=0,
    TRX_REBOOT,
    TRX_ERR, /* for internal error */
    TRX_INVALID_PARAMETER_VALUE
}TRX_STATUS;

typedef enum {
    NOTIFICATION_OFF = 0,
    PASSIVE_NOTIFICATION,
    ACTIVE_NOTIFICATION
} eNotification;



#define NOREBOOT eACSNeverContacted

extern eInformState  informState;

extern WebprotoCB webprotoAppCB;  // delared in mainCms.c


/* TR-069 session enum 
 *  eSessionStart - sending 1st Inform
 *  eSessionAuthentication - sending 2nd Inform
 *  eSessionDeliveryConfirm - receiving InformResponse
 *  eSessionEnd - receiving 204 No Content or 200 OK 
 */
typedef enum {
   eSessionUnknown,
   eSessionStart,
   eSessionAuthenticating,
   eSessionDeliveryConfirm,
   eSessionEnd
} eSessionState;

#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
/*  The extended oid entity map struct
 *  stdOid - the standard Oid
 *  eeOid - the extended Oid
 */
typedef struct _sOidMap
{
   MdmObjectId stdOid;
   MdmObjectId eeOid;
}sOidMap;


/*  The extended parameter entity map struct
 *  stdPname - the standard pName
 *  eePname  - the extended pName
 */
typedef struct _sParamMap
{
   char *stdPname;
   char *eePname;
}sParamMap;

/* To save memory, only define a small parameter map number per Oid.
 * if need a big num, suggest to extend the entire Oid.
 */
#define MAX_PARAM_MAP_NUM_PER_OID 5

/*  The extended parameter entity map struct
 *  oid - the oid
 *  pm - the pName map array.
 */
typedef struct _sOidParamMap
{
   MdmObjectId oid;
   sParamMap pm[MAX_PARAM_MAP_NUM_PER_OID];
}sOidParamMap;
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1

/*
* Define CPEVARNAMEINSTANCE in standardparams.c to create an
 * instance of all the CPE parameter strings.
 * undef VARINSTANCE to create a extern to the string pointer
 * If CPEVARNAMEINSTANCE is defined 
 * SVAR(X) creates a char string constant of X and labels it with
 * the variable name X.
 * SSVAR(X,Y) creates a char string constant of Y and labels it with
 * the variable name X. This is used for strings that can't be C labels.
 *                                                                       
 * If CPEVARNAMEINSTANCE is NOT defined SVAR generates
 * a extern of the form   extern const char X[];
*/
#ifdef CPEVARNAMEINSTANCE
/*#define mkstr(S) # S  */
#define SVAR(X) const char X[]=#X
#define SSVAR(X,Y) const char X[]=#Y
#else
#define SVAR(X) extern char X[]
#define SSVAR(X,Y) extern char X[]
#endif

SSVAR(InternetGatewayDevice, InternetGatewayDevice.);
SSVAR(Device, Device.);

SSVAR(ManagementServer, ManagementServer.);
SSVAR(WANDevice, WANDevice.);
SSVAR(WANConnectionDevice, WANConnectionDevice.);
SVAR(URL);
SVAR(ConnectionRequestURL);
SVAR(Username);
SVAR(Password);
SVAR(PeriodicInformEnable);
SVAR(PeriodicInformInterval);
SVAR(ConnectionRequestUsername);
SVAR(ConnectionRequestPassword);

typedef enum {
   rpcUnknown=0,
   rpcGetRPCMethods,
   rpcSetParameterValues,
   rpcGetParameterValues,
   rpcGetParameterNames,
   rpcGetParameterAttributes,
   rpcSetParameterAttributes,
   rpcAddObject,
   rpcDeleteObject,
   rpcReboot,
   rpcDownload,
   rpcScheduleDownload,
   rpcUpload,
   rpcGetQueuedTransfers,
   rpcScheduleInform,
   rpcFactoryReset, 
   rpcChangeDuState,           /******** last rpc method ******/
   rpcInformResponse,          /* responses start here */
   rpcTransferCompleteResponse,
   rpcGetRPCMethodsResponse,
   rpcFault,                   /* soapenv:Fault response from ACS */
   rpcChangeDuStateResponse,
   rpcDuStateChangeCompleteResponse,
   rpcVendorSpecific,
   rpcAutonTransferCompleteResponse,
   rpcAutonDuStateChangeCompleteResponse,
} eRPCMethods;

#define LAST_RPC_METHOD    rpcChangeDuState


/* must match eRPCMethods (enumeration of methods, see above) */
/* this is only used for debugging purposes; it checks if this method is supported, and print YES or NO. */
typedef struct RpcMethods {
    unsigned   rpcGetRPCMethods:1;
    unsigned   rpcSetParameterValues:1;
    unsigned   rpcGetParameterValues:1;
    unsigned   rpcGetParameterNames:1;
    unsigned   rpcGetParameterAttributes:1;
    unsigned   rpcSetParameterAttributes:1;
    unsigned   rpcReboot:1;
    unsigned   rpcDownload:1;
    unsigned   rpcScheduleDownload:1;
    unsigned   rpcUpload:1;
    unsigned   rpcGetQueuedTransfers:1;
    unsigned   rpcFactoryReset:1;
    unsigned   rpcScheduleInform:1;
    unsigned   rpcChangeDuState:1;
    unsigned   rpcVendorSpecific:1;
} RpcMethods;

typedef struct ACSState {
    char        *acsURL;        /* URL of ACS */
    char        *acsUser;
    char        *acsPwd;
    char        *informTime;    /* next ACS inform Time */
    UINT32      informInterval; /* inform interval in seconds (data model defines this as UINT32, not time_t) */
    int         informEnable;   /* True if inform to be performed*/
    int         maxEnvelopes;   /* Number of max env returned in inform response*/
    int         holdRequests;   /* hold request to ACS if true */
    int         noMoreRequests; /* don't send any more Req to ACS */
    RpcMethods  acsRpcMethods;  /* methods from GetRPCMethods response*/
    char        *rebootCommandKey; /* key for reboot command key */
    char        *downloadCommandKey;    /* key for download cmd*/
    int         noneConnReqAuth;  /* no connection request authentication*/
    char        *boundIfName;     /* name of interface which tr69c works on, see description in data model */
    char        *connReqURL;
    char        *connReqIpAddr; /* IP address part of connReqURL -- part of the inform msg */
    char        *connReqIpAddrFullPath; /* full path to the parameter that holds the connReqIpAddr, part of the inform msg */
    char        *connReqPath;   /* path part of connReqURL -- used by listener.c */
    char        *connReqUser;
    char        *connReqPwd;
    char        *kickURL;
    char        upgradesManaged;
    char        *provisioningCode;
    int         retryCount;     /* reset on each ACS response*/
    int         fault;          /* last operation fault code */
    int         dlFaultStatus;  /* download fault status */
    char        *dlFaultMsg;    /* download fault message */
    time_t      startDLTime;    /* start download time */
    time_t      endDLTime;      /* complete download time*/
    time_t      scheduledInformTime;       /* schedule inform time */
    char        *scheduleInformCommandKey; /* key for scheduleInform*/
    char        *manufacturer;      /**< from deviceInfo */
    char        *manufacturerOUI;   /**< from deviceInfo */
    char        *productClass;      /**< from deviceInfo */
    char        *serialNumber;      /**< from deviceInfo */
    struct ChangeDuStateOpReqInfo *duStateOpList;  /**< each DU Operatation save, opResultStruct can be built later  */
    char        *duStateChangeCommandKey; /*  command key */
    unsigned    currentDuChangeReqId;
    unsigned    pendingDuReq;
    int         dataModel;        /* the data model which client communicates with ACS: TR98, TR181 */
    int         cwmpVersion;      /* default is v1.2, but can revert back to 1.0 */
    char        *redirectURL;     /* redirect ACS URL */
    unsigned    enableCWMP;
} ACSState;

typedef enum {
   eTransferNotInitialized = 0, /* used internally */
   eTransferNotYetStarted =1,
   eTransferInProgress    =2,
   eTransferCompleted     =3,
   eTransferRejected      =4    /* used internally */
} eTransferState;
#define TRANSFER_QUEUE_SIZE 16
#define SCHEDULE_DOWNLOAD_MAX_WINDOWS 8

typedef struct TimeWindowEntry {
   unsigned int windowStart;
   unsigned int windowEnd;
   int          windowMode;
} TimeWindowEntry;

typedef struct DownloadReq {
   eFileType efileType;
   char   *commandKey;
   char    *url;
   char    *user;
   char    *pwd;
   int     fileSize;
   char    *fileName;   /* ignore in this implementation- everything is in memory */
   int     delaySec;
   long    baseTime;
   eTransferState state;
   int     numTimeWindows; /* 0: Download RPC uses delaySec only; >0: ScheduleDownload */
   TimeWindowEntry timeWindows[SCHEDULE_DOWNLOAD_MAX_WINDOWS];
   time_t  scheduleReqWallTime; /* ScheduleDownload: time(NULL) when RPC accepted; offset 0 */
} DownloadReq;

typedef struct DownloadReqInfo {
   eFileType   efileType;
   char        commandKey[33];
   char        url[256];
   char        user[256];
   char        pwd[256];
   int         fileSize;
   char        fileName[256];  /* ignore in this implementation- everything is in memory */
   int         delaySec;
   eTransferState state;    
   eRPCMethods rpcMethod;     
} DownloadReqInfo;

typedef struct TransferQInfo {
   DownloadReq request;
   eRPCMethods rpcMethod;   
} TransferQInfo;

typedef struct TransferInfo {
   int mostRecentCompleteIndex;
   TransferQInfo queue[TRANSFER_QUEUE_SIZE];
} TransferInfo;

typedef struct LimitNotificationInfo {
   char *parameterFullPathName; /* for example, IGD.ManagementServer.ManageableDeviceNumberOfEntries */
   int notificationPending; /* 1 = pending; 0 = nothing to send */
   int limitValue;          /* how often do we send active notification, in ms rather than Second */
   CmsEventHandler func;    /* notification timer function */
   CmsTimestamp lastSent;   /* the time stamp at which the last notification was sent */
   struct LimitNotificationInfo *next;
} LimitNotificationInfo;

typedef struct LimitNotificationQInfo {
   int count;  
   LimitNotificationInfo *limitEntry;
} LimitNotificationQInfo;


// Do not change the vendorCfg token.  Must be kept in sync with cms_psp.h.
// DownloadVendorConfigInfo has been moved to cms_psp.h

/* keep this due to bcmWrapperDbus.c still uses it instead of tr69c_getScratchPadKey() */
#define VENDOR_CFG_INFO_TOKEN     "vendorCfg"

/* this is the maximum number of Vendor Config instances via Download RPC we keep track of in MDM */
#define MAX_NUMBER_OF_VENDOR_CONFIG_RECORD 16

/* TR69C scratch-pad keys */
/* Note: the scratch-pad allowed max token name len is 15 */
/* for EID_TR69C */
#define SPK_TR69C_1_TRANSFER            "tr69c_transfer"
#define SPK_TR69C_1_ACSSTATE            "tr69c_acsState"
#define SPK_TR69C_1_ACSSTATE_V2         "tr69AcsStateV2"
#define SPK_TR69C_1_VENDOR_CFG_TOKEN    "vendorCfg"

/* for EID_TR69C_2 */
/* Note: the scratch-pad allowed max token name len is 15 */
#define SPK_TR69C_2_TRANSFER            "tr69c_transfer2"
#define SPK_TR69C_2_ACSSTATE            "tr69c_acsState2"
#define SPK_TR69C_2_ACSSTATE_V2         "tr69AcsState2V2"
#define SPK_TR69C_2_VENDOR_CFG_TOKEN    "vendorCfg2"


#define INVALID_MAX_RPC_METHOD (LAST_RPC_METHOD + 1)


/*
 * MAXINFORMEVENTS is the maximum number of events and "method" sub-codes
 * that tr69c currently needs to send to the ACS.  Note that the event
 * codes are transfered to a separate GWStateData structure for saving
 * to flash.  That structure has 64 hardcoded slots to store the
 * event and method sub-codes.
 */
#define MAXINFORMEVENTS 64

typedef struct InformEvList {
   unsigned char    informEvList[MAXINFORMEVENTS];
   int              informEvCnt;   /* number of events in list */
   eRPCMethods      mMethod;      /* set if M <method> event required */
} InformEvList;


struct informEvtTableEntry {
   UINT32 informEvt;
   const char *str;
};



#define CHANGEDUSTATE_TIMEOUT 1440000      /* 24 hours * 60 min * 1000 ms */
#define MAX_DU_OP_REQUEST   16
#define RESULT_BIT_DU_OP_INSTALL     0x1
#define RESULT_BIT_DU_OP_UPDATE      0x2
#define RESULT_BIT_DU_OP_UNINSTALL   0x4
#define RESULT_FAULT_CODE_COUNT_MAX  120

typedef enum {
   eDuNoop=0,
   eDuInstall,
   eDuUpdate,
   eDuUninstall
} eOperationType;

typedef struct ChangeDuStateOp {
   struct ChangeDuStateOp *next;
   eOperationType operationType;
   char    *url;
   char    *uuid;
   char    *user;
   char    *pwd;
   char    *exeEnvRef;
   char    *version;
   unsigned fault;   /* fault code on this operation */
} ChangeDuStateOp;

typedef struct faultStruct
{
   unsigned faultCode;
   char *faultString;
}faultStruct;

/* we basically need to save operationType, URL for install (UUID might be empty from ACS), UUID (for update and uninstall) */ 
typedef struct ChangeDuStateOpReqInfo
{
   struct ChangeDuStateOpReqInfo *next;
   eOperationType operationType;
   char *url;
   char uuid[BUFLEN_40];  // uuid is 36 bytes, 40 to match DUrequestStateChangedMsgBody
   char *version;
   char *user;
   char *pwd;
   char execEnvFullPath[BUFLEN_256];
   struct faultStruct fault;
   LIST_TYPE du_resp_list; /* only used for legacy tr69c */
   UINT32 numDuResp; /* only used for dbus tr69c */
   DUresponseStateChangedMsgBody *duResp; /* only used for dbus tr69c */
} ChangeDuStateOpReqInfo;

typedef struct DuResponseStateChangedEntry
{
   UINT16 num_of_du;
   DUresponseStateChangedMsgBody *du_list;
} DuResponseStateChangedEntry;

typedef enum {
   SPKT_ACSSTATE,    /* tr69c_acsState */
   SPKT_ACSSTATE_V2, /* tr69c_acsState_v2 */
   SPKT_TRANSFER,    /* tr69c_transfer */
   SPKT_VENDOR_CFG_TOKEN /* vendorCfg */
} eScratchPadKeyType;

#ifdef SUPPORT_TR69C_AUTONOMOUS_TRANSFER_COMPLETE

#define FILETYPE_FIRMWARE_UPGRADE "1 Firmware Upgrade Image"
#define FILETYPE_WEB_CONTENT      "2 Web Content"
#define FILETYPE_VENDOR_CONFIG    "3 Vendor Configuration File"
#define FILETYPE_VENDOR_LOG       "4 Vendor Log File"
#define FILETYPE_TONE_FILE        "4 Tone File"
#define FILETYPE_RINGER_FILE      "5 Ringer File"
#define FILETYPE_VENDOR_CONFIG_I  "6 Vendor Configuration File i"
#define FILETYPE_VENDOR_LOG_I     "7 Vendor Log File i"

typedef struct autonomousFileTransferStats
{
   UBOOL8 isDownload;
   char *fileType;
   UINT32 fileSize;
   struct faultStruct fault;
   char *startTime;
   char *completeTime;
} AutonomousFileTransferStats;
#endif /* SUPPORT_TR69C_AUTONOMOUS_TRANSFER_COMPLETE */

#ifdef USE_DMALLOC
#include "dmalloc.h"
#endif // USE_DMALLOC

#endif   // TR69C_DEFS_H
