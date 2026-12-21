/***********************************************************************
 *
 *  Copyright (c) 2017 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2017:proprietary:omcid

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

/*****************************************************************************
*    Description:
*
*      OMCI Wrapper SAL definition header file.
*
*****************************************************************************/

#ifndef _OWRUT_DEFS_H_
#define _OWRUT_DEFS_H_

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "omci_msg.h"
#include "omci_object.h"
#include "omcicfg_defs.h"
#include "omci_dm_defs.h"
#include "omcivoice_defs.h"


/* ---- Constants and Types ----------------------------------------------- */

#define OWRUT_MAC_ADDR_LEN      OMCI_MACADDR_LEN
#define OWRUT_ONT_ID_LEN        OMCI_IPHOST_ONUID_LEN
#define OWRUT_DOMAIN_NAME_LEN   OMCI_IPHOST_DOMAINNAME_LEN
#define OWRUT_HOST_NAME_LEN     OMCI_IPHOST_HOSTNAME_LEN

/* TC layer alarms detected at the ONU. */
#define TC_ALARM_ID_LOS       (1<<1)
#define TC_ALARM_ID_LOF       (1<<2)
#define TC_ALARM_ID_SF        (1<<3)
#define TC_ALARM_ID_SD        (1<<4)
#define TC_ALARM_ID_LCDG      (1<<5)
#define TC_ALARM_ID_TF        (1<<6)
#define TC_ALARM_ID_SUF       (1<<7)
#define TC_ALARM_ID_MEM       (1<<8)
#define TC_ALARM_ID_DACT      (1<<9)
#define TC_ALARM_ID_DIS       (1<<10)
#define TC_ALARM_ID_MIS       (1<<11)
#define TC_ALARM_ID_PEE       (1<<12)
#define TC_ALARM_ID_RDI       (1<<13)
#define TC_ALARM_ID_LODS      (1<<14)

/* User may extend the definition for non-CMS platforms. */
typedef union
{
    struct
    {
        void *msgHandle;
        UINT32 eid;
        SINT32 shmId;
        UBOOL8 isDistributedMdm;
    } cms;
    UBOOL8 useConfiguredLogLevel;
} omciRutCxt;

typedef struct
{
    UBOOL8 igmpAdmission;
    UBOOL8 joinForceForward;
    UBOOL8 immediateLeave;
    UINT32 usIgmpRate;
    UINT32 igmpVersion;
    UINT32 igmpFunction;
} omciMcastCfgInfo;

typedef struct
{
    UINT8 macAddress[OWRUT_MAC_ADDR_LEN];
    UINT8 ontId[OWRUT_ONT_ID_LEN];
    UINT32 currentAddress;
    UINT32 currentMask;
    UINT32 currentGateway;
    UINT32 currentPrimaryDns;
    UINT32 currentSecondaryDns;
    UINT8 domainName[OWRUT_DOMAIN_NAME_LEN];
    UINT8 hostName[OWRUT_HOST_NAME_LEN];
} omciIpv4HostInfo;

typedef struct
{
    UINT8 ontId[OWRUT_ONT_ID_LEN];
    UINT32 ipAddress;
    UINT32 mask;
    UINT32 gateway;
    UINT32 primaryDns;
    UINT32 secondaryDns;
} omciIpv4HostCfgData;

typedef struct
{
    UBOOL8 stopFlag;
    SINT32 oldPid;
    SINT32 newPid;
    char *onuIdStr;
    char *ifNameP;
} omciIpv4DhcpCfg;

typedef struct
{
    UINT32 dhcpcPid;
    UBOOL8 assigned;
    omciIpv4HostInfo dhcpData;
} omciIpv4DhcpInfo;

typedef struct
{
    UBOOL8 delFlag;
    UINT16 meId;
    UINT8 ipOptions;
    UINT8 connectionStatus;     /* As defined in OmciConnectType. */
    char *ifNameP;
    omciIpv4HostCfgData cfgData;
} omciIpv4HostCfg;

typedef struct
{
    UINT8 len;
    OmciIpv6Addr prefix;
    UINT32 plt;
    UINT32 vlt;
} omciOnLinkPrefix;

typedef struct
{
    OmciIpv6Addr ipAddr;
    OmciIpv6Addr defaultRouter;
    OmciIpv6Addr primaryDns;
    OmciIpv6Addr secondaryDns;
    omciOnLinkPrefix onLinkPrefix;
} omciIpv6HostCfgData;

typedef struct
{
    OmciIpv6Addr ipAddr;
    UINT32 addrPltime;
    UINT32 addrVltime;
} OmciIpv6AddrInfo;

typedef struct
{
    omciOnLinkPrefix prefix;
    UINT8 prefixLen;
    UINT8 prefixFlag;
    UINT32 prefixPltime;
    UINT32 prefixVltime;
} omciIpv6OnLinkPrefixInfo;

typedef struct
{
    OmciIpv6Addr linkLocalAddr;
    OmciIpv6AddrInfo curAddr;
    OmciIpv6Addr curDefaultRouter;
    OmciIpv6Addr curPrimaryDns;
    OmciIpv6Addr curSecondaryDns;
    omciIpv6OnLinkPrefixInfo curPrefix;
} omciIpv6DhcpRAData;

typedef struct
{
    UINT32 dhcpcPid;
    UBOOL8 isSrcRA;
    UINT8 MFlag;
    UINT8 OFlag;
    OmciEntryAction ipAddrAction;
    OmciEntryAction defaultRouterAction;
    OmciEntryAction dnsAction;
    OmciEntryAction prefixAction;

    omciIpv6DhcpRAData dhcpRAData;
} omciIpv6DhcpRAInfo;

typedef struct
{
    UBOOL8 delFlag;
    UINT16 meId;
    UINT8 ipOptions;
    UINT8 connectionStatus;     /* As defined in OmciConnectType. */
    char *ifNameP;
    omciIpv6HostCfgData cfgData;
} omciIpv6HostCfg;

typedef struct
{
    UBOOL8 stopFlag;
    SINT32 oldPid;
    SINT32 newPid;
    UINT8 ipOptions;
    UINT8 MFlag;
    UINT8 OFlag;
    char *onuIdStr;
    char *ifNameP;
} omciIpv6DhcpCfg;

typedef struct
{
    UINT16 meId;
    UINT32 portId;
    UINT32 protocol;
    UINT32 tos;
} omciTcpUdpData;

typedef struct
{
    UBOOL8 addFlag;
    UINT16 ipHostMeId;
    UINT16 ipHostOptions;
    char *ifNameP;
    omciTcpUdpData cfgData;
} omciTcpUdpCfg;

typedef struct
{
    UINT8 slotNo;  /* 0: ONU-G, 1..254 slot number. */
    UINT8 id;      /* Instance id. */
} OmciSwImgId;

typedef struct
{
    UBOOL8 isFlashingInProgress;
    BcmRet flashingResult;
} OmciSwdlStatus;

typedef union
{
    UINT32 gemPortId;
} GponObjKey;

typedef enum
{
    GPONIF_STATUS_UP = 1,
    GPONIF_STATUS_DOWN,
    GPONIF_STATUS_UNKNOWN,
    GPONIF_STATUS_DORMANT,
    GPONIF_STATUS_NOTPRESENT,
    GPONIF_STATUS_LLDOWN,
    GPONIF_STATUS_ERROR
} eGponIfOperStatus;

typedef struct
{
    UINT16 onuId;
    UINT8 onuState;     /* O1 to O9. */
    UINT8 ifStatus;     /* As defined in eGponIfOperStatus. */
} GponOnuTcLayerStatus;

typedef struct
{
    UBOOL8 isPresent;   /* Whether the transceiver is present. */
    SINT16 temperature; /* Unit: 0.1 Celsius. */
    SINT16 voltage;     /* Unit: mV. */
    UINT16 biasCurrent; /* Unit: uA. */
    SINT16 txPower;     /* Unit: 0.1dBm. */
    SINT16 rxPower;     /* Unit: 0.1dBm. */
} GponOpticalTrxData;

/* Misc. OMCI configuration to be exposed externally. */
typedef struct
{
    UINT16 sfThr;
    UINT16 sdThr;
} OmciAniCfg;

/* Default OMCI MIB data that is never changed at run time. */
typedef struct
{
    char *onuVersion;
    char *onuEquipmentId;
    char *onuVendorId;
    char *onuSn;
} OmciDfltMibData;

typedef void (*OmciEndswdlCallback)(OmciSwImgId swId, OmciSwImgInfo *swInfoP);

typedef struct
{
    UINT16 omciOid;
    UINT32 gemPortId;
} OmciGemObjKey;

/* Used as a resource key. */
typedef union
{
    OmciSwImgId swId;
    OmciObjKey oidMeId;
    OmciPhyInfo_t uniPort;
    OmciGemObjKey gemKey;
} OwSalResourceId;

/* Action related definitions. */

typedef enum
{
    OWSAL_ACTION_MIN,
    OWSAL_ACTION_KILLPROC,
    OWSAL_ACTION_REBOOT,
    OWSAL_ACTION_RESETCONFIG,
    OWSAL_ACTION_RESTARTMCAST,
    OWSAL_ACTION_STARTPING,
    OWSAL_ACTION_STARTTRACEROUTE,
    OWSAL_ACTION_SYSTEMACTION,
    OWSAL_ACTION_MAX
} eOwSalActionType;

typedef struct
{
    char *cmdP;
    UINT32 pid;
} OmciL3TestParams;

typedef struct
{
    char *taskP;
    char *cmdP;
    UBOOL8 timeoutFlag;
} OmciSysActionParams;

typedef struct
{
    SINT32 pid;
} OmciProcessParams;

typedef union
{
    OmciL3TestParams l3TestParams;
    OmciProcessParams processParams;
    OmciRebootInfo rebootParams;
    OmciSysActionParams sysActionParams;
} OwSalActionParams;

/* Event related definitions. */

typedef enum
{
    OWSAL_EVENT_MIN,
    OWSAL_EVENT_MIBRESET,
    OWSAL_EVENT_L2SVCSTATUS,
    OWSAL_EVENT_MAX
} eOwSalEventType;

typedef struct
{
    OmciServiceMsgBody serviceInfo;
    UINT8 sendFlags;
} OmciL2ServiceParams;

typedef union
{
    OmciL2ServiceParams l2SvcParams;
} OwSalEventParams;

/* SWDL related definitions. */

typedef enum
{
    OWSAL_ACTSWDL_MIN,
    OWSAL_ACTSWDL_START,
    OWSAL_ACTSWDL_DLSECTION,
    OWSAL_ACTSWDL_END,
    OWSAL_ACTSWDL_ACTIVATE,
    OWSAL_ACTSWDL_COMMIT,
    OWSAL_ACTSWDL_SETVALID,
    OWSAL_ACTSWDL_MAX
} eOwSalActionSwdlType;

typedef struct
{
    UINT32 imgSize;
} OmciStartSwdlParams;

typedef struct
{
    UINT8 *bufP;
    UINT32 bufLen;
} OmciDlSectionParams;

typedef struct
{
    UINT32 imgCrc;
    UINT32 imgSize;
    OmciEndswdlCallback cbFunc;
} OmciEndSwdlParams;

typedef union
{
    OmciStartSwdlParams startSwdlParams;
    OmciDlSectionParams dlSectionParams;
    OmciEndSwdlParams endSwdlParams;
    OmciSwImgInfo imgInfoParams;
} OwSalActionSwdlParams;

/* Get related definitions. */

typedef enum
{
    OWSAL_GET_MIN,

    /* Configuration. */
    OWSAL_GET_INITCFG,
    OWSAL_GET_BRGFWDCFG,
    OWSAL_GET_MCASTCFG,
    OWSAL_GET_TMCFG,
    OWSAL_GET_XPONCFG,

    /* Status/Info. */
    OWSAL_GET_SWDLSTATUS,
    OWSAL_GET_SWIMGINFO,

    /* Stats. */
    OWSAL_GET_DNSSTAS,
    OWSAL_GET_MAX
} eOwSalGetType;

typedef struct
{
    OmciSysConf *omciConfP;
} OmciInitCfgParams;

typedef struct
{
    UINT32 brgFwdMask;
} OmciBrgFwdParams;

typedef struct
{
    UINT32 owner;
    UINT32 scheme;
} OmciTmSchemeParams;

typedef struct
{
    void *dnsPmP;
    UINT32 pmStatus;
} OmciDnsStats;

typedef union
{
    OmciInitCfgParams initCfg;
    OmciBrgFwdParams brgFwdCfg;
    omciMcastCfgInfo mcastCfg;
    OmciTmSchemeParams tmSchemeCfg;
    OmciXponCfgParams xponCfg;
    OmciSwImgInfo imgInfo;
    OmciSwdlStatus swdlStatus;
    OmciDnsStats dnsStats;
} OwSalGetParams;

/* Update (multicast) related definitions. */

typedef enum
{
    OWSAL_UPDTMCAST_MIN,
    OWSAL_UPDTMCAST_SNOOPINGINTF,
    OWSAL_UPDTMCAST_MCASTINTF,
    OWSAL_UPDTMCAST_CFG,
    OWSAL_UPDTMCAST_MAX
} eOwSalUpdateMcastType;

typedef struct
{
    char *mcastBrgIfName;
    UBOOL8 isAdd;
} OmciSnoopingIntfParams;

typedef union
{
    OmciSnoopingIntfParams snoopingIntf;
    omciMcastCfgInfo mcastCfg;
    char *mcastIfNamesP;
} OwSalUpdateMcastParams;

/* Update (mostly used in the ONU/RG mode) related definitions. */

typedef enum
{
    OWSAL_UPDT_MIN,

    /* Transceiver/GPON/OMCI. */
    OWSAL_UPDT_TRXDATA,
    OWSAL_UPDT_TCSTATUS,
    OWSAL_UPDT_TCALARMS,
    OWSAL_UPDT_ETHFLOWS,
    OWSAL_UPDT_OMCIPROV,
    OWSAL_UPDT_UNIOMCICTL,
    OWSAL_UPDT_DFLTMIB,     /* OMCI MIB data (fixed values).  */
    OWSAL_UPDT_OMCICFG,     /* OMCI MIB data (may change at run time). */

    /* Auto-object. */
    OWSAL_UPDT_ADDOBJ,
    OWSAL_UPDT_SETOBJ,
    OWSAL_UPDT_DELOBJ,

    OWSAL_UPDT_MAX
} eOwSalUpdateType;

typedef struct
{
    GponOnuTcLayerStatus status;
    UINT32 alarmMap;
} OmciTcStatusParams;

typedef struct
{
    UBOOL8 operStatus;
} OmciProvParams;

typedef struct
{
    UBOOL8 omciTaken;
} OmciRcOwner;

/* Configuration related to "BBF TR-069 management server" ME. */
typedef struct
{
    OmciObjectAction action;
    OmciObjKey linkedMe;
    UBOOL8 enable;
    UINT32 associatedTag;
    char *acsP;
    UINT8 *usernameP;
    UINT8 *passwordP;
} OmciAcsCfg;

typedef struct
{
    UINT32 gemPortId;
    OmciObjectAction action;
    GemPortType_t gemPortType;
    OmciFLowDirection dir;
} OmciGemCfg;

typedef struct
{
    UBOOL8 enable;
    char *interdomainNameP;
} OmciUniCfg;

typedef struct
{
    void *omciObjP;
    void *bcmPrivDataP;
} OmciAutoObj;

typedef union
{
    GponOpticalTrxData trxData;
    OmciTcStatusParams tcLayerStatus;
    OmciAniCfg aniCfg;
    OmciEthFlows ethFlows;
    OmciProvParams omciProv;
    OmciRcOwner rcOwner;
    OmciAcsCfg acsCfg;
    OmciAutoObj autoObj;
    OmciGemCfg gemCfg;
    OmciUniCfg uniCfg;
    OmciDfltMibData dfltMib;
    OmciSwImgInfo swImgInfo;
} OwSalUpdateParams;

/* Update (IPHOST) related definitions. */

typedef enum
{
    OWSAL_UPDTIPHOST_MIN,
    OWSAL_UPDTIPHOST_TCPUDPTOSRULES,
    OWSAL_UPDTIPHOST_HOSTV4,
    OWSAL_UPDTIPHOST_DHCPV4,
    OWSAL_UPDTIPHOST_HOSTV6,
    OWSAL_UPDTIPHOST_DHCPV6,
    OWSAL_UPDTIPHOST_ADDRV6,
    OWSAL_UPDTIPHOST_DFLTRTV6,
    OWSAL_UPDTIPHOST_MAX
} eOwSalUpdateIpHostType;

typedef struct
{
    OmciEntryAction action;
    OmciIpv6Addr ipAddr;
} OwSalIpv6AddrCfg;

typedef union
{
    omciTcpUdpCfg tcpUdpCfg;
    omciIpv4HostCfg hostv4Cfg;
    omciIpv4DhcpCfg dhcpv4Cfg;
    omciIpv6HostCfg hostv6Cfg;
    omciIpv6DhcpCfg dhcpv6Cfg;
    OwSalIpv6AddrCfg addrv6Cfg;
} OwSalUpdateIpHostParams;

/* Get (Voice) related definitions. */

typedef enum
{
    OWSAL_GETVOICE_MIN,
    OWSAL_GETVOICE_OWNER,
    OWSAL_GETVOICE_RTPSTATS,
    OWSAL_GETVOICE_MAX
} eOwSalGetVoiceType;

typedef struct
{
    UBOOL8 isOmci;
} OmciVoiceOwner;

/* Same as BCM_OMCI_PM_RTP_COUNTER. */
typedef struct
{
    UINT32 rtpErrors;
    UINT32 packetLoss;
    UINT32 maxJitter;
    UINT32 maxTimeBetweenRtcpPackets;
    UINT32 bufferUnderflows;
    UINT32 bufferOverflows;
    UINT32 pmStatus;
} OmciRtpStats;

typedef union
{
    OmciVoiceOwner owner;
    OmciRtpStats rtpStats;
} OwSalGetVoiceParams;

/* Update (Voice) related definitions. */

typedef enum
{
    OWSAL_UPDTVOICE_MIN,
    OWSAL_UPDTVOICE_POTSUNI_ADMINMODE,
    OWSAL_UPDTVOICE_ALLPOTSUNI_ADMINMODE,
    OWSAL_UPDTVOICE_SIPDNS,
    OWSAL_UPDTVOICE_BOUNDIFADDR,
    OWSAL_UPDTVOICE_MEDIAPROF,
    OWSAL_UPDTVOICE_VOIPSVCPROF,
    OWSAL_UPDTVOICE_RTPPROF,
    OWSAL_UPDTVOICE_POTSUNI,
    OWSAL_UPDTVOICE_APPSVCPROF,
    OWSAL_UPDTVOICE_VOIPCFGDATA,
    OWSAL_UPDTVOICE_NETWORK_DIALPLAN,
    OWSAL_UPDTVOICE_SIP_AGT_CFGDATA,
    OWSAL_UPDTVOICE_SIP_REG_HSTIME,
    OWSAL_UPDTVOICE_SIP_REG_EXPTIME,
    OWSAL_UPDTVOICE_SIP_OBPROXY_ADDR,
    OWSAL_UPDTVOICE_SIP_AUTH_USERNAME,
    OWSAL_UPDTVOICE_SIP_AUTH_PASSWORD,
    OWSAL_UPDTVOICE_SIP_USERPARTAOR,
    OWSAL_UPDTVOICE_SIP_PROXYSERVER_ADDR,
    OWSAL_UPDTVOICE_SIP_REGISTRAR_ADDR,
    OWSAL_UPDTVOICE_COMPLETE,
    OWSAL_UPDTVOICE_MAX
} eOwSalUpdateVoiceType;

typedef struct
{
    UBOOL8 enable;
} OmciPotsAdminMode;

typedef struct
{
    char *dns1;
    char *dns2;
} OmciSipDnsParams;

typedef struct
{
    UINT32 ipHostMeId;
    char *ipAddr;
} OmciVoipBoundIfAddr;

typedef struct
{
    void *omciObjP;
} OmciVoipObj;

typedef struct
{
    void *omciObjP;
    char *strP;
} OmciVoipSipAgentParams;

typedef struct
{
    UINT8 digitMap[MAX_DIAL_PLAN_STR_SIZE];
    UINT32 critDigitTimer;
    UINT32 partDigitTimer;
} OmciVoipDialPlan;

typedef union
{
    OmciPotsAdminMode adminMode;
    OmciSipDnsParams sipDns;
    OmciVoipBoundIfAddr boundIfAddr;
    OmciVoipObj omciObj;
    OmciVoipSipAgentParams sipAgent;
    OmciVoipDialPlan dialPlan;
    char *genStrP;
    UINT32 genIntVal;
} OwSalUpdateVoiceParams;


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */


#endif /* _OWRUT_DEFS_H_ */
