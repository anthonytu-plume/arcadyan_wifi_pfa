/***********************************************************************
 *
 * Copyright (c) 2017 Broadcom
 * All Rights Reserved
 *
 * <:label-BRCM:2017:DUAL/GPL:standard
 *
 * Unless you and Broadcom execute a separate written software license
 * agreement governing use of this software, this software is licensed
 * to you under the terms of the GNU General Public License version 2
 * (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
 * with the following added to such license:
 *
 *    As a special exception, the copyright holders of this software give
 *    you permission to link this software with independent modules, and
 *    to copy and distribute the resulting executable under terms of your
 *    choice, provided that you also meet, for each linked independent
 *    module, the terms and conditions of the license of that module.
 *    An independent module is a module which is not derived from this
 *    software.  The special exception does not apply to any modifications
 *    of the software.
 *
 * Not withstanding the above, under no circumstances may you combine
 * this software in any way with any other Broadcom software provided
 * under a license other than the GPL, without Broadcom's express prior
 * written consent.
 *
 * :>
 *
 ************************************************************************/

/*****************************************************************************
*    Description:
*
*      OMCI Inter Process Communication related definitions, used by CMS
*      Messaging or OMCI IPC.
*
*****************************************************************************/

#ifndef _OMCI_MSG_DEFS_H
#define _OMCI_MSG_DEFS_H

/* ---- Include Files ----------------------------------------------------- */

#include "os_defs.h"


/* ---- Constants and Types ----------------------------------------------- */

#define OMCI_DEBUG_MSG_DATA_LEN_MAX 512
#define OMCI_INVALID_VLAN 0xFFFF
#define OMCI_TRACERT_HOPS_MAX 7
#define OMCI_ICMP_MSG_LEN 30
#define OMCI_IGMP_IFNAME_LEN 16

typedef enum
{
    OMCI_DUMP_MIB_ALL   = 0,
    OMCI_DUMP_DM        = 1,
    /* Between OMCI_DUMP_DM and OMCI_DUMP_MIB_RESET: dump OMCI ME. */
    OMCI_DUMP_MIB_RESET = 0x0ffff,
    OMCI_DUMP_OMCID     = 0x10000,
    OMCI_DUMP_PM_MIN    = 0x10001,
    OMCI_DUMP_PM_ALL    = OMCI_DUMP_PM_MIN,
    OMCI_DUMP_PM_THR,
    OMCI_DUMP_PM_ALARM,
    OMCI_DUMP_PM_ADMIN,
    OMCI_DUMP_PM_COUNTER,
    OMCI_DUMP_PM_MAX    = 0x10020,
    OMCI_DUMP_PAL_MIN   = 0x10021,
    OMCI_DUMP_PAL_TC    = OMCI_DUMP_PAL_MIN,
    OMCI_DUMP_PAL_CONF,
    OMCI_DUMP_PAL_MAX   = 0x10030,
    OMCI_DUMP_PERSIST   = 0x10040
} OmciDumpInfoCmd;

typedef enum
{
    OMCI_FLOW_NONE = 0,
    OMCI_FLOW_UPSTREAM,
    OMCI_FLOW_DOWNSTREAM,
    OMCI_FLOW_BOTH,
} OmciFLowDirection;

typedef enum
{
    OMCI_IGMP_PHY_NONE = 0,
    OMCI_IGMP_PHY_ETHERNET,
    OMCI_IGMP_PHY_MOCA,
    OMCI_IGMP_PHY_WIRELESS,
    OMCI_IGMP_PHY_POTS,
    OMCI_IGMP_PHY_GPON
} OmciIgmpPhyType;

typedef enum
{
    OMCI_IGMP_MSG_JOIN = 0,
    OMCI_IGMP_MSG_RE_JOIN,
    OMCI_IGMP_MSG_LEAVE
} OmciIgmpMsgType;

typedef enum
{
    OMCI_DEBUG_DATA_NONE = 0,
    OMCI_DEBUG_DATA_CMAC_MSG,
    OMCI_DEBUG_DATA_GET_MSK,
    OMCI_DEBUG_DATA_CLR_MSK,
    OMCI_DEBUG_DATA_DDI,
    OMCI_DEBUG_DATA_DDI_OMCID,
    OMCI_DEBUG_DATA_MAX
} OmciDebugDataType;

#ifndef BCM_MCAST_MAX_SRC_IF
#define BCM_MCAST_MAX_SRC_IF 10
#endif

#ifndef BCM_MCAST_INVALID_VID
#define BCM_MCAST_INVALID_VID 0xFFFF
#endif

/*
 * Shared by mcpd and mod-mcastd-brcm so the two stacks can't drift.
 * A macro (not a static inline function) so it costs nothing to parse
 * or lint in the ~50+ other translation units that pull in this header
 * transitively via omcicmn_defs.h/omci_ipc.h without ever using it.
 */
#define omciMsg_fillWanTci(_wanTci, _wan_vlans) \
do { \
    int _fwt_i; \
    const int *_fwt_vlans = (_wan_vlans); \
    for (_fwt_i = 0; _fwt_i < BCM_MCAST_MAX_SRC_IF; _fwt_i++) \
    { \
        (_wanTci)[_fwt_i] = _fwt_vlans ? \
            (UINT16)_fwt_vlans[_fwt_i] : BCM_MCAST_INVALID_VID; \
    } \
} while (0)

/** Data body for OMCI_IPC_IGMP_ACL_REQ.
 *
 */
typedef struct
{
    UINT16  lanTci;
    UINT16  wanTci[BCM_MCAST_MAX_SRC_IF];
    UINT32  sourceIpAddress;
    UINT32  groupIpAddress;
    UINT32  clientIpAddress;
    UINT16  phyPort;
    OmciIgmpPhyType phyType;
    OmciIgmpMsgType msgType;
    UINT32  igmpVersion;
    /*
     * Source Linux interface name. When non-empty, the receiver resolves
     * the actual ETH port oamIdx from this name instead of trusting
     * phyPort, since the numeric suffix of an ifname (e.g. "eth1") does
     * not reliably match the hardware port's OAM index across builds.
     * phyPort is kept for backward compatibility with senders that do
     * not populate ifName.
     */
    char    ifName[OMCI_IGMP_IFNAME_LEN];
} OmciIgmpMsgBody;

typedef struct {
   SINT8 nbrOfTags;          /**< Number of VLAN tags */
   SINT32 pbits;             /**< VLAN p-bits associated with the WAN service */
   SINT32 vlanId;            /**< VLAN ID associated with the WAN service */
   UBOOL8 serviceStatus;     /**< If TRUE, the WAN service is created */
   UBOOL8 igmpEnabled;       /**< Is IGMP Snooping/Proxy enabled on this WAN service. */
} GponWanServiceParams;

typedef enum
{
    OMCI_SERVICE_UNICAST = 0,
    OMCI_SERVICE_MULTICAST,
    OMCI_SERVICE_BROADCAST
} OmciGponWanServiceType;

/*
 * Both gemPortIndex and portID will become deprecated. A GEM port does not
 * represent a link or an interface. In BBF TR-156, a GEM port represents
 * a traffic class or a queue.
 */
typedef struct {
   UINT32 gemPortIndex;               /**< GEM port index */
   UINT16 portID;                     /**< The TC layer GEM port ID that maps to the GEM port index. e.g. GEM port 3000 maps to index 0 */
   OmciFLowDirection flowDirection;   /**< Gem Port flow direction */
   OmciGponWanServiceType serviceType;/**< Type of GemPort - Bi-directional, Multicast or Broadcast  */
} GponWanLinkParams;

typedef struct {
    char   l2Ifname[CMS_IFNAME_LENGTH];
    GponWanServiceParams serviceParams;
    GponWanLinkParams    linkParams;
} OmciServiceMsgBody;

/** Data body for CMS_MSG_PING_STATE_CHANGED message type for OMCI.
 *
 */
typedef struct
{
   UINT16 tcid;                /**< transaction id provided by omcid */
   UINT16 result;              /**< ping result */
   union
   {
     UINT16 responseTime[15];  /**< response time */
     UINT8 icmpReply[OMCI_ICMP_MSG_LEN];      /**< pkt of unexpected ICMP response */
   } msg;
} OmciPingDataMsgBody;

/** Data body for CMS_MSG_TRACERT_STATE_CHANGED message type for OMCI.
 *  TODO: update the neighbour definition to support IPv6.
 *  Note the IPv4 neighbour data from busybox is in network order.
 *
 */
typedef struct
{
   UINT16 tcid;                /**< transaction id provided by omcid */
   UINT16 result;              /**< traceroute result */
   UINT16 hops;                /**< neighbour count */
   union
   {
     UINT32 neighbour[OMCI_TRACERT_HOPS_MAX];   /**< neighbour list */
     UINT8 icmpReply[OMCI_ICMP_MSG_LEN];        /**< pkt of unexpected ICMP response */
   } msg;
} OmciTracertDataMsgBody;

/** Data body for the OMCI_IPC_SET_DEBUG_DATA_REQ
 *
 */
typedef struct
{
   UINT16 msgType; /* OmciDebugDataType */
   UINT16 dataLen;
   UINT8  data[OMCI_DEBUG_MSG_DATA_LEN_MAX];
} OmciDebugData;

/** Data body for the CMS_MSG_GET_GPON_OMCI_STATS
 *
 */
typedef struct
{
    UINT32 rxGoodPackets;
    UINT32 rxBaseLinePackets;
    UINT32 rxExtendedPackets;
    UINT32 rxLengthErrors;
    UINT32 rxCrcErrors;
    UINT32 rxOtherErrors;
    UINT32 txAvcPackets;
    UINT32 txAlarmPackets;
    UINT32 txResponsePackets;
    UINT32 txRetransmissions;
    UINT32 txErrors;
} OmciPacketStats;


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */


#endif /* _OMCI_MSG_DEFS_H */
