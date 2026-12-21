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
*      OMCI common definitions.
*
*****************************************************************************/

#ifndef _OMCICMN_DEFS_H_
#define _OMCICMN_DEFS_H_


/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "omci_msg.h"
#include "omciattr_defs.h"


/* ---- Constants and Types ----------------------------------------------- */


/* Maximum value of P-bit. */
#define OMCI_PRIO_VAL_MAX       8

#define OMCID_DEBUG_ON          1
#define OMCID_DEBUG_OFF         0

#define RESERVED_SLOTID         0xff
#define INVALID_MEID            0xffff

/*
 * OMCI_MEID_ALL: sentinel meaning "all ME instances" or "start of iteration".
 * Value 0x10000 is intentionally above UINT16_MAX so it can never collide
 * with any real ME instance ID, including 0xffff (OMCIWA_ALLOW_MEID_FFFF).
 * Use this value wherever "apply to / iterate over all instances" is needed.
 */
#define OMCI_MEID_ALL           0x10000U
/* Legacy alias. */
#define INVALID_MEID_DFLT       OMCI_MEID_ALL

#define OMCI_DONT_CARE          (~0)

#define OMCI_IFNAME_LEN         32
#define OMCI_IPADDR_STR_LEN     46
#define OMCI_BRNAME_LEN         16

#define GPON_PLOAM_PASSWD_LEN   36

/* ME administrative state. */
typedef enum
{
    ME_ADMIN_STATE_UNLOCKED  = 0,
    ME_ADMIN_STATE_LOCKED    = 1,
    ME_ADMIN_STATE_SHUTSDOWN = 2   /* PPTP POTS UNI only. */
} OmciAdminState;

/* ME operational state. */

typedef enum
{
    ME_OPER_STATE_ENABLED    = 0,
    ME_OPER_STATE_DISABLED   = 1,
    ME_OPER_STATE_UNKNOWN    = 2  /* Circuit Pack only. */
} OmciOperState;

/* Reference: [ITU-T G.988], 9.2.2 T-CONT. */
typedef enum
{
    OMCI_INIT_ALLOCID        = 0xffff,
    OMCI_INIT_ALLOCID_GPON   = 0xff
} OmciInitAllocIdVal;

/* Reference: [ITU-T G.988], 9.5.1 PPTP Ethernet UNI. */
#define OMCI_LINE_SENSE_UNK     0x00
#define OMCI_LINE_SENSE_10      0x01
#define OMCI_LINE_SENSE_100     0x02
#define OMCI_LINE_SENSE_1000    0x03
#define OMCI_LINE_SENSE_10000   0x04
#define OMCI_LINE_SENSE_2500    0x05
#define OMCI_LINE_SENSE_5000    0x06
#define OMCI_LINE_FULL_DUPLEX   0x00
#define OMCI_LINE_HALF_DUPLEX   0x10

/* VLAN TPID definition. */
#define Q_TAG_TPID              0x8100
#define C_TAG_TPID              0x8100
#define S_TAG_TPID              0x88a8
#define D_TAG_TPID              0x9100

typedef struct
{
    UINT16 oid;
    UINT16 meId;
} OmciObjKey;

typedef enum
{
    OMCI_PM_GET_15_MINUTES = 0,
    OMCI_PM_GET_CURRENT
} OmciPmGetType;

typedef enum
{
    OMCI_ACTION_NONE = 0,
    OMCI_ACTION_CREATE,
    OMCI_ACTION_GET,
    OMCI_ACTION_EDIT,
    OMCI_ACTION_DELETE
} OmciObjectAction;

typedef enum
{
    OMCI_OBJTYPE_NONE = 0,
    OMCI_OBJTYPE_ANI,
    OMCI_OBJTYPE_UNI,
} OmciObjNiType;

typedef enum
{
    OMCI_ENTRY_ACTION_NONE = 0,
    OMCI_ENTRY_ACTION_ADD,
    OMCI_ENTRY_ACTION_EDIT,
    OMCI_ENTRY_ACTION_REMOVE
} OmciEntryAction;

typedef enum
{
    OMCI_ATTR_APPLIED = 0,
    OMCI_ATTR_UNSUPPORTED,
    OMCI_ATTR_FAILED
} OmciAttrFlag;

/* Reference: [ITU-T G.988], 9.1.2 ONU2-G */
typedef enum
{
    OMCC_VERSION_2008      = 0x84,
    OMCC_VERSION_2009AMD2A = 0x86,
    OMCC_VERSION_2009AMD2B = 0x96,
    OMCC_VERSION_2012A     = 0xA3,
    OMCC_VERSION_2012B     = 0xB3,
    OMCC_VERSION_2014B     = 0xB4,
} OmccVersion;

/* Reference: [ITU-T G.988], 9.1.5 Cardholder */
typedef enum
{
    OMCI_CPTYPE_NO_LIM = 0,
    OMCI_CPTYPE_10_100_BT = 24,
    OMCI_CPTYPE_POTS = 32,
    OMCI_CPTYPE_MOCA = 46,
    OMCI_CPTYPE_10_100_1000_BT = 47,
    OMCI_CPTYPE_VEIP = 48,
    OMCI_CPTYPE_10G_ETH = 49,
    OMCI_CPTYPE_2P5G_ETH = 50,
    OMCI_CPTYPE_5G_ETH = 51,
    OMCI_CPTYPE_MSA25G25 = 223,
    OMCI_CPTYPE_HSP50G50 = 227,
    OMCI_CPTYPE_HSP50G25 = 228,
    OMCI_CPTYPE_TWDMPON_10G2 = 234,
    OMCI_CPTYPE_TWDMPON_10G10 = 235,
    OMCI_CPTYPE_TWDMPON_2G2 = 236,
    OMCI_CPTYPE_XGPON_10G2488 = 237,
    OMCI_CPTYPE_XGPON_10G10 = 238,
    OMCI_CPTYPE_GPON_2488_1244 = 248,
    OMCI_CPTYPE_UNKNOWN = 255,
} OmciCircuitPackType;

/* Reference: [ITU-T G.988], 9.3.4 MAC bridge port configuration data */
typedef enum
{
    OMCI_BP_TP_PPTP_ETH = 1,
    OMCI_BP_TP_VCC,
    OMCI_BP_TP_MAPPER_SERVICE,
    OMCI_BP_TP_IP_HOST,
    OMCI_BP_TP_GEM_INTERWORKING,
    OMCI_BP_TP_MCAST_GEM_INTERWORKING,
    OMCI_BP_TP_PPTP_XDSL,
    OMCI_BP_TP_PPTP_VDSL,
    OMCI_BP_TP_ETH_FLOW,
    OMCI_BP_TP_PPTP_802_11,
    OMCI_BP_TP_VEIP,
    OMCI_BP_TP_PPTP_MOCA
} OmciBridgePortTpType;

typedef enum
{
    OMCI_MS_TP_BRIDGE = 0,
    OMCI_MS_TP_PPTP_ETH,
    OMCI_MS_TP_IP_HOST,
    OMCI_MS_TP_ETH_FLOW,
    OMCI_MS_TP_PPTP_XDSL,
    OMCI_MS_TP_PPTP_802_11,
    OMCI_MS_TP_PPTP_MOCA,
    OMCI_MS_TP_VEIP,
    OMCI_MS_TP_IW_VCC
} OmciMapperSeriveTpType;

typedef enum
{
    OMCI_VLAN_TP_DEFAULT = 0,
    OMCI_VLAN_TP_IP_HOST,
    OMCI_VLAN_TP_MAPPER_SERVICE,
    OMCI_VLAN_TP_MAC_BRIDGE_PORT,
    OMCI_VLAN_TP_PPTP_XDSL,
    OMCI_VLAN_TP_GEM_INTERWORKING,
    OMCI_VLAN_TP_MCAST_GEM_INTERWORKING,
    OMCI_VLAN_TP_PPTP_MOCA,
    OMCI_VLAN_TP_PPTP_802_11,
    OMCI_VLAN_TP_ETH_FLOW,
    OMCI_VLAN_TP_PPTP_ETH,
    OMCI_VLAN_TP_VEIP,
    OMCI_VLAN_TP_MPLS_TP
} OmciVlanAssociatedType;

typedef enum
{
    OMCI_XVLAN_TP_MAC_BRIDGE_PORT = 0,
    OMCI_XVLAN_TP_MAPPER_SERVICE,
    OMCI_XVLAN_TP_PPTP_ETH,
    OMCI_XVLAN_TP_IP_HOST,
    OMCI_XVLAN_TP_PPTP_XDSL,
    OMCI_XVLAN_TP_GEM_INTERWORKING,
    OMCI_XVLAN_TP_MCAST_GEM_INTERWORKING,
    OMCI_XVLAN_TP_PPTP_MOCA,
    OMCI_XVLAN_TP_PPTP_802_11,
    OMCI_XVLAN_TP_ETH_FLOW,
    OMCI_XVLAN_TP_VEIP,
    OMCI_XVLAN_TP_MPLS_TP
} OmciXVlanAssociatedType;

typedef enum
{
    OMCI_MCAST_METYPE_MAC_BPCD = 0,
    OMCI_MCAST_METYPE_MAPPER_SVC,
} OmciMcastMeType;

/* Connection status for IP host. */
typedef enum
{
    OMCI_CONN_UNCONFIGURE = 0,
    OMCI_CONN_CONNECTING,
    OMCI_CONN_CONNECTED,
    OMCI_CONN_PENDING_DISCONNECT,
    OMCI_CONN_DISCONNECTING,
    OMCI_CONN_DISCONNECTED
} OmciConnectType;

/* Tracing module definitions. */
typedef enum
{
    OMCI_DEBUG_MODULE_NONE = 0,
    OMCI_DEBUG_MODULE_OMCI,     /* OMCI protocol module (omcid). */
    OMCI_DEBUG_MODULE_MODEL,    /* OMCI data model parsing. */
    OMCI_DEBUG_MODULE_VLAN,     /* VLAN ME parsing, VLAN interfaces/operations. */
    OMCI_DEBUG_MODULE_MIB,      /* OMCI MIB access and wrapper. */
    OMCI_DEBUG_MODULE_FLOW,     /* Data flows derived from OMCI data model. */
    OMCI_DEBUG_MODULE_RULE,     /* VLAN/GPON rules derived from OMCI data model. */
    OMCI_DEBUG_MODULE_MCAST,
    OMCI_DEBUG_MODULE_VOICE,
    OMCI_DEBUG_MODULE_FILE,     /* Writing the trace to file. */
    OMCI_DEBUG_MODULE_HANDLER,  /* OMCI MIB callback functions and omcisdk API. */
    OMCI_DEBUG_MODULE_PM,       /* Performance Monitoring (pm and pmdrv). */
    OMCI_DEBUG_MODULE_PAL,
    OMCI_DEBUG_MODULE_EXT,      /* External interfaces (ipc, rutapi) & events. */
    OMCI_DEBUG_MODULE_UTIL      /* Utility/service modules. */
} OmciDebugModule;

/* Generic resource id. */
typedef struct
{
    UINT32 rcType;
    UINT32 rcId;
} OmciGenRcId;

/* ANI resource type. */
typedef enum
{
    OMCI_RCTYPE_ANI_NONE,
    OMCI_RCTYPE_ANI_TCONT,
    OMCI_RCTYPE_ANI_GEM,
    OMCI_RCTYPE_ANI_MAX
} OmciRcTypeAni;

/* Generic ANI resource id. */
typedef struct
{
    OmciRcTypeAni rcType;
    UINT32 rcId;
} OmciGenRcIdAni;

typedef enum
{
    OMCI_PHY_NONE     = 0,
    OMCI_PHY_ETHERNET = 1,
    OMCI_PHY_MOCA     = 2,
    OMCI_PHY_POTS     = 3,
    OMCI_PHY_VEIP     = 4,
    OMCI_PHY_IPHOSTV4 = 5,
    OMCI_PHY_IPHOSTV6 = 6,
    OMCI_PHY_BRG      = 7,
    OMCI_PHY_GPON     = 8,      /* GEM port, or GPON interface. */
    OMCI_PHY_TCONT    = 9,
    OMCI_PHY_MAX
} OmciPhyType;

typedef OmciGponWanServiceType GemPortType_t;

/* The physical layer identifier for UNI and GEM. */
typedef struct
{
    UINT32 phyId;
    OmciPhyType phyType;
    GemPortType_t gemPortType;  /* Only used when phyType is OMCI_PHY_GPON. */
} OmciPhyInfo_t;

/* OMCI bridge identifier. */
typedef struct
{
    UINT32 id;
    char name[OMCI_BRNAME_LEN];
} OmciBrgId;

// OMCI_SCHEDULE_POLICY_HOL (Head of Line Queueing aka Strict Priority)
// OMCI_SCHEDULE_POLICY_WRR (Weighted Round Robin)
typedef enum
{
    OMCI_SCHEDULE_POLICY_NONE = 0,
    OMCI_SCHEDULE_POLICY_HOL,
    OMCI_SCHEDULE_POLICY_WRR
} OmciSchedulePolicy;

// OMCI_TRAFFIC_MANAGEMENT_PRIO (Priority controlled with flexibly scheduled)
// OMCI_TRAFFIC_MANAGEMENT_RATE (Rate controlled)
// OMCI_TRAFFIC_MANAGEMENT_PRIO_RATE (Priority with flexibly scheduled and rate controlled)
typedef enum
{
    OMCI_TRAFFIC_MANAGEMENT_PRIO = 0,
    OMCI_TRAFFIC_MANAGEMENT_RATE,
    OMCI_TRAFFIC_MANAGEMENT_PRIO_RATE
} OmciTmOption;

// Reference: [ITU-T G.988] 9.2.10 Priority queue definition.
typedef enum
{
    OMCI_COLOUR_MARK_NONE = 0,
    OMCI_COLOUR_MARK_INTERNAL,
    OMCI_COLOUR_MARK_DEI,
    OMCI_COLOUR_MARK_PCP8P0D,
    OMCI_COLOUR_MARK_PCP7P1D,
    OMCI_COLOUR_MARK_PCP6P2D,
    OMCI_COLOUR_MARK_PCP5P3D,
    OMCI_COLOUR_MARK_DSCPAF
} OmciColourMarkType;

// Reference: [ITU-T G.988] 9.13.11 Enhanced security control.
typedef enum
{
    OMCI_CRYPTO_AES_CMAC_128 = 0,
    OMCI_CRYPTO_HMAC_SHA_256,
    OMCI_CRYPTO_HMAC_SHA_512,
} OmciCryptoAlgo;

/* Reboot reason. */
typedef enum
{
    REBOOT_REASON_REBOOT,
    REBOOT_REASON_ACTIMG
} OmciRebootReason;

typedef struct
{
    UINT8 slotId;
    OmciRebootReason reason;
    OmciRebootFlag flag;
} OmciRebootInfo;

/* IP host related definitions. */
typedef struct
{
    UINT8 addr8[OMCI_IPV6_ADDR_LEN];
} OmciIpv6Addr;

/* Interface name used in OMCISDK. */
typedef struct
{
    char name[OMCI_IFNAME_LEN];
} OmciIfName;

#define OMCI_IFNAME_INITIALIZER {.name = {0}}

/* ONU inventory data. */

/* Type of physical interfaces represented as PPTP ETH UNI. */
typedef enum
{
    OMCI_PHY_UNI_ETH = 0,
} OmciEthUniPhyType;

typedef struct
{
    OmciCircuitPackType unitType;
    char ifName[OMCI_IFNAME_LEN];
} OmciInvEthPortName;

#define OMCI_INV_CMN_INFO \
    UBOOL8 exist; \
    UINT8 slotId; \
    UINT16 oid; \
    UINT16 meId; \

typedef struct
{
    OMCI_INV_CMN_INFO
    UINT8 unitType; /* hardware interface unit type. */
    OmciEthUniPhyType phyType;
    OmciEthPortType portType; /* onu or rg. */
    char ifName[OMCI_IFNAME_LEN];
} OmciInvEthPortInfo;

typedef struct
{
    OMCI_INV_CMN_INFO
} OmciInvPotsPortInfo;

typedef struct
{
    OMCI_INV_CMN_INFO
} OmciInvAniPortInfo;

typedef struct
{
    char *objName;
    UINT16 oid;
    UINT32 instId;
    UINT32 meId;
} DefaultObjDef;

typedef struct
{
    UBOOL8 onuEnable;
    UBOOL8 aniEnable;
    UINT8 ploamPwd[GPON_PLOAM_PASSWD_LEN];
    UINT8 ploamPwdLen;
} OmciXponCfgParams;


/* ---- Macro API definitions --------------------------------------------- */

#define setOidMeIdKey(_oidMeId, _oid, _meId) \
{ \
    (_oidMeId).oid = (_oid); \
    (_oidMeId).meId = (_meId); \
}

/*
 * Downstream queue id range: 0 to 0x7FFF;
 * Upstream queue id range: 0x8000 to 0xFFFF.
 */
#define IS_DS_QUEUE(omciQId) (omciQId <= 0x7fff)
#define GetRelatedPortSlotPort(rp) ((rp >> 16) & 0xFFFF)
#define GetRelatedPortPrio(rp) (rp & 0xFFFF)

/* UNI port associated with a "real" physical device. */
#define isPhyUniRealDev(_pt) \
  ((_pt == OMCI_PHY_ETHERNET) || (_pt == OMCI_PHY_MOCA))

/* UNI port associated with IP host. */
#define isPhyUniIpHost(_pt) \
  ((_pt == OMCI_PHY_IPHOSTV4) || (_pt == OMCI_PHY_IPHOSTV6))

#define isPhyUniType(_pt) \
  ((_pt == OMCI_PHY_ETHERNET) || (_pt == OMCI_PHY_MOCA) || \
  (_pt == OMCI_PHY_IPHOSTV4) || (_pt == OMCI_PHY_IPHOSTV6) || \
  (_pt == OMCI_PHY_VEIP) || (_pt == OMCI_PHY_POTS))

/* UNI port associated with VEIP. */
#define isPhyUniVeip(_pt) (_pt == OMCI_PHY_VEIP)

/* UNI port is not a "real" device, it is associated with VEIP or IP host. */
#define isOtherUni(_pt) (isPhyUniVeip(_pt) || isPhyUniIpHost(_pt))

/* Check whether this is a supported UNI. */
#define isSupportedUniType(t) \
  ((t == MDMOID_PPTP_ETHERNET_UNI) || (t == MDMOID_PPTP_MOCA_UNI) || \
   (t == MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT) || \
   (t == MDMOID_IP_HOST_CONFIG_DATA) || \
   (t == MDMOID_IPV6_HOST_CONFIG_DATA))

/* Check whether this is a UNI-side Mapper. */
#define isUniMapper(tpType) \
  ((tpType == OMCI_MS_TP_PPTP_ETH) || (tpType == OMCI_MS_TP_IP_HOST) || \
  (tpType == OMCI_MS_TP_VEIP) || (tpType == OMCI_MS_TP_PPTP_MOCA))

/* Check whether this is a UNI-side MAC bridge port. */
#define isUniMacBpcd(tpType) \
  ((tpType == OMCI_BP_TP_PPTP_ETH) || (tpType == OMCI_BP_TP_PPTP_MOCA) || \
  (tpType == OMCI_BP_TP_IP_HOST) || (tpType == OMCI_BP_TP_VEIP))

/* Check whether this is a ANI-side MAC bridge port. */
#define isAniMacBpcd(tpType) \
  ((tpType == OMCI_BP_TP_MAPPER_SERVICE) || \
   (tpType == OMCI_BP_TP_GEM_INTERWORKING) || \
   (tpType == OMCI_BP_TP_MCAST_GEM_INTERWORKING))

/* Check multicast support. */
#define isMcastSupportedOnUniType(t) \
  ((t == MDMOID_PPTP_ETHERNET_UNI) || (t == MDMOID_PPTP_MOCA_UNI) || \
   (t == MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT))

/* Note: VLAN may be linked to a UNI-side MAC bridge port. */
#define isVlanSupportedOnUniType(t) \
  ((t == MDMOID_PPTP_ETHERNET_UNI) || (t == MDMOID_PPTP_MOCA_UNI) || \
   (t == MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT) || \
   (t == MDMOID_IP_HOST_CONFIG_DATA) || \
   (t == MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA))

#define isMcastSupportedOnMacBpType(t) \
  ((t == OMCI_BP_TP_PPTP_ETH) || (t == OMCI_BP_TP_PPTP_MOCA) || \
   (t == OMCI_BP_TP_VEIP))

#define isCircuitPackTypeEth(_cptype) \
  (((_cptype) == OMCI_CPTYPE_10_100_BT) || \
   ((_cptype) == OMCI_CPTYPE_10_100_1000_BT) || \
   ((_cptype) == OMCI_CPTYPE_10G_ETH) || \
   ((_cptype) == OMCI_CPTYPE_2P5G_ETH) || \
   ((_cptype) == OMCI_CPTYPE_5G_ETH))

#define isCircuitPackTypeVeip(_cptype) \
  ((_cptype) == OMCI_CPTYPE_VEIP)

#define isCircuitPackTypeGpon(_cptype) \
  (((_cptype) == OMCI_CPTYPE_GPON_2488_1244) || \
  ((_cptype) == OMCI_CPTYPE_XGPON_10G2488) || \
  ((_cptype) == OMCI_CPTYPE_XGPON_10G10) || \
  ((_cptype) == OMCI_CPTYPE_MSA25G25) || \
  ((_cptype) == OMCI_CPTYPE_HSP50G50) || \
  ((_cptype) == OMCI_CPTYPE_HSP50G25) || \
  ((_cptype) == OMCI_CPTYPE_TWDMPON_10G10) || \
  ((_cptype) == OMCI_CPTYPE_TWDMPON_2G2) || \
  ((_cptype) == OMCI_CPTYPE_TWDMPON_10G2))

#define isCircuitPackTypeHsp(_cptype) \
  (((_cptype) == OMCI_CPTYPE_HSP50G50) || \
  ((_cptype) == OMCI_CPTYPE_HSP50G25))

#define isCircuitPackTypeTwdm(_cptype) \
  (((_cptype) == OMCI_CPTYPE_TWDMPON_10G10) || \
  ((_cptype) == OMCI_CPTYPE_TWDMPON_2G2) || \
  ((_cptype) == OMCI_CPTYPE_TWDMPON_10G2))

#define GetUniMeSlotId(meId) (UINT8)((meId >> 8) & 0xFF)
#define GetCircuitPackSlotId(meId) (UINT8)(meId & 0xFF)

/* IPv4 related definitions. */
#define isStaticIp(opt)                 ((opt & 0x01) == 0)
#define isPingRspDisbled(opt)           ((opt & 0x02) == 0)
#define isTraceRtRspDisabled(opt)       ((opt & 0x04) == 0)
#define isIpStackDisabled(opt)          ((opt & 0x08) == 0)

/* IPv6 related definitions. */
#define isIpv6StackDisabled(opt)        ((opt & 0x01) == 0)
#define isIpv6RsDisbled(opt)            ((opt & 0x02) == 0)
#define isIpv6DhcpDisabled(opt)         ((opt & 0x04) == 0)
#define isIpv6PingRspDisbled(opt)       ((opt & 0x08) == 0)

/* Common operations. */

#define isValidMeId(_meId)   ((_meId) != INVALID_MEID)
#define isValidMeIdEx(_meId) (((_meId) != INVALID_MEID) && ((_meId) != 0))
#define getMeIdFromPtr(_p)   (((_p) == NULL) ? INVALID_MEID : *(_p))

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif

#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif

#define testSetPtr(p, v) if (p) {*p = v;}

#define CHECK_INTF_PTR(intf) (intf != NULL) ? intf : "(null)"

#define getVidFromTci(_tci) (((UINT16)(_tci)) & 0x0FFF)

#define getOmciIfNameStr(_ifp) ((_ifp)->name)

#define initDefaultXponCfgParams(_xponCfgP) \
{ \
  (_xponCfgP)->onuEnable = TRUE; \
  (_xponCfgP)->aniEnable = TRUE; \
  (_xponCfgP)->ploamPwdLen = 0; \
  memset(&((_xponCfgP)->ploamPwd), 0x0, sizeof((_xponCfgP)->ploamPwd)); \
}


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */


#endif /* _OMCICMN_DEF_H_ */
