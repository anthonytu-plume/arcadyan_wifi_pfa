/***********************************************************************
 *
 *  Copyright (c) 2018 Broadcom
 *  All Rights Reserved
 *
 * <:label-BRCM:2018:proprietary:omcid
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
:>
 *
 ************************************************************************/

/*****************************************************************************
*    Description:
*
*      OMCI header file for ME attribute definitions.
*
*****************************************************************************/

#ifndef OMCIATTR_DEFS_H
#define OMCIATTR_DEFS_H

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include <string.h>


/* ---- Constants and Types ----------------------------------------------- */

/* Table attribute related definitions. */
#define OMCI_ENTRY_SIZE_64              64
#define OMCI_ENTRY_SIZE_60              60
#define OMCI_ENTRY_SIZE_52              52
#define OMCI_ENTRY_SIZE_48              48
#define OMCI_ENTRY_SIZE_40              40
#define OMCI_ENTRY_SIZE_36              36
#define OMCI_ENTRY_SIZE_34              34
#define OMCI_ENTRY_SIZE_32              32
#define OMCI_ENTRY_SIZE_25              25
#define OMCI_ENTRY_SIZE_24              24
#define OMCI_ENTRY_SIZE_20              20
#define OMCI_ENTRY_SIZE_16              16
#define OMCI_ENTRY_SIZE_14              14
#define OMCI_ENTRY_SIZE_8               8

/* Attribute size definitions. */
#define OMCI_SERIAL_NUM_LEN              8
#define OMCI_VENDOR_ID_LEN               4

#define OMCI_MACADDR_LEN                 6
#define OMCI_SWIMAGE_VER_LEN            14
#define OMCI_IPHOST_ONUID_LEN           25
#define OMCI_IPHOST_HOSTNAME_LEN        25
#define OMCI_IPHOST_DOMAINNAME_LEN      25

#define OMCI_IPV4_ADDR_LEN              4
#define OMCI_IPV6_ADDR_LEN              16

#define OMCI_EXTPM_CONTROL_BLOCK_SIZE   16

#define OMCI_EXTVLAN_TAGRULE_LEN        16

#define OMCI_OLTG_TODINFO_LEN           14

/* Common table attribute Set ctrl opcode. */
#define OPCODE_NONE                     0x0
#define OPCODE_SET                      0x1
#define OPCODE_DEL                      0x2
#define OPCODE_CLEARALL                 0x3

/*
 * Reboot/Activate image flag:
 * 00 Reboot unconditionally
 * 01 Reboot only if no POTS/VoIP calls are in progress
 * 10 Reboot only if no emergency call is in progress
 * 11 Reserved
 */
typedef enum
{
    REBOOT_UC = 0,
    REBOOT_NOVC,
    REBOOT_NOEC,
    REBOOT_RSVD
} OmciRebootFlag;

typedef struct
{
    UINT8 serialNum[OMCI_SERIAL_NUM_LEN];
} OmciOnuSerialNum;

/* Clause 9.1.16. */
#define OMCI_MFG_STR_LEN        25
#define OMCI_MFG_SERIAL_TOTAL   50      /* Two 25-byte parts concatenated. */

typedef struct
{
    char manufacturerName[OMCI_MFG_STR_LEN + 1];   /* Null-terminated working buf. */
    char serialNumPart1[OMCI_MFG_STR_LEN + 1];
    char serialNumPart2[OMCI_MFG_STR_LEN + 1];
    char modelName[OMCI_MFG_STR_LEN + 1];
    char mfgDate[OMCI_MFG_STR_LEN + 1];
    char hwRevision[OMCI_MFG_STR_LEN + 1];
    char fwRevision[OMCI_MFG_STR_LEN + 1];
    UINT8 macAddr[OMCI_MACADDR_LEN];                /* Raw 6-byte MAC. */
} OmciMfgData;

/* Clause 9.1.4. */
typedef struct
{
    UBOOL8 isCommitted;
    UBOOL8 isActive;
    UBOOL8 isValid;
    char imgVersion[OMCI_SWIMAGE_VER_LEN + 1];
} OmciSwImgInfo;

// VLAN filter and treatment definitions are defined to match with ITU-T
// G.988 clause 9.3.13 Extended VLAN tagging operation configuration data

#define OMCI_TAGGING_RULE_SIZE        16

// start position and length below is
// defined in term of byte
#define OMCI_OUTER_FILTER_START       0
#define OMCI_INNER_FILTER_START       4
#define OMCI_FILTER_LEN               4
#define OMCI_OUTER_TREATMENT_START    8
#define OMCI_INNER_TREATMENT_START    12
#define OMCI_TREATMENT_LEN            4

// VLAN filter fields definitions
// start position and length below is
// defined in term of bit from right to left
#define OMCI_FILTER_PRIO_START        31
#define OMCI_FILTER_PRIO_LEN          4
#define OMCI_FILTER_VLANID_START      27
#define OMCI_FILTER_VLANID_LEN        13
#define OMCI_FILTER_TPID_DE_START     14
#define OMCI_FILTER_TPID_DE_LEN       3
#define OMCI_FILTER_ETHER_TYPE_START  3
#define OMCI_FILTER_ETHER_TYPE_LEN    4

// Filter priority definition
#define OMCI_FILTER_PRIO_MIN          0
#define OMCI_FILTER_PRIO_MAX          7
#define OMCI_FILTER_PRIO_NONE         8
#define OMCI_FILTER_PRIO_DEFAULT      14
#define OMCI_FILTER_IGNORE            15

// Filter VLANID definition
#define OMCI_FILTER_VLANID_MIN        0
#define OMCI_FILTER_VLANID_MAX        4094
#define OMCI_FILTER_VLANID_NONE       4096

#define OMCI_FILTER_DONT_CARE         (-1)

// Filter type definition
typedef enum
{
    OMCI_FILTER_TYPE_UNTAG = 0,
    OMCI_FILTER_TYPE_SINGLE_TAG,
    OMCI_FILTER_TYPE_DOUBLE_TAG,
    OMCI_FILTER_TYPE_TRIPLE_TAG
} OmciFilterType;

// Filter TPID/DE definition
typedef enum
{
    OMCI_FILTER_TPID_DE_NONE = 0,
    OMCI_FILTER_TPID_8100_DE_X = 4,
    OMCI_FILTER_TPID_INPUT_DE_X,
    OMCI_FILTER_TPID_INPUT_DE_0,
    OMCI_FILTER_TPID_INPUT_DE_1
} OmciFilterTpidDeType;

// Filter Ethernet definition
#define OMCI_FILTER_ETHER_0800        0x0800
#define OMCI_FILTER_ETHER_8863        0x8863
#define OMCI_FILTER_ETHER_8864        0x8864
#define OMCI_FILTER_ETHER_0806        0x0806
#define OMCI_FILTER_ETHER_86DD        0x86DD
#define OMCI_FILTER_ETHER_888E        0x888E

typedef enum
{
    OMCI_FILTER_ETHER_NONE = 0,
    OMCI_FILTER_ETHER_IPOE,
    OMCI_FILTER_ETHER_PPPOE, /* add etherType = 0x8863 */
    OMCI_FILTER_ETHER_ARP,
    OMCI_FILTER_ETHER_IPV6,
    OMCI_FILTER_ETHER_EAPOL,
    OMCI_FILTER_ETHER_PPPOE_2 = 15 /* ETHER_PPPOE needs to add 0x8863 and 0x8864,
                                 create PPPOE_2 to add etherType = 0x8864 */
} OmciFilterEtherType;

// VLAN tag filter information
typedef struct OmciVlanTagFilter
{
    UINT8                 prio;
    UINT16                vlanId;
    OmciFilterTpidDeType  tpid_de;
} OmciVlanTagFilter_t;

// Size of DSCP to Pbit Mapping
#define OMCI_DSCP_PBIT_MAPPING_SIZE 24

typedef enum
{
    OMCI_UNMARKED_FRAME_DSCP_TO_PBIT = 0,
    OMCI_UNMARKED_FRAME_DEFAULT_PBIT,
    OMCI_UNMARKED_FRAME_NONE
} OmciUnmarkedFrameOption;

/* Maximum number of DSCP. */
#define OMCI_DSCP_NUM_MAX       64

typedef struct OmciDscpPbitMappingInfo
{
    UBOOL8                  isDscpToPbitAllZero;
    UINT8                   dscpToPbit[OMCI_DSCP_NUM_MAX];
    UINT32                  defaultPBitMarking;
    OmciUnmarkedFrameOption unmarkedFrameOption;
} OmciDscpPbitMappingInfo_t;

// VLAN treatment fields definitions
#define OMCI_TREATMENT_REMOVE_START      31
#define OMCI_TREATMENT_REMOVE_LEN        2
#define OMCI_TREATMENT_PRIO_START        19
#define OMCI_TREATMENT_PRIO_LEN          4
#define OMCI_TREATMENT_VLANID_START      15
#define OMCI_TREATMENT_VLANID_LEN        13
#define OMCI_TREATMENT_TPID_DE_START     2
#define OMCI_TREATMENT_TPID_DE_LEN       3

// Treatment priority definition
#define OMCI_TREATMENT_PRIO_MIN                 0
#define OMCI_TREATMENT_PRIO_MAX                 7
#define OMCI_TREATMENT_PRIO_COPY_FROM_INNER     8
#define OMCI_TREATMENT_PRIO_COPY_FROM_OUTER     9
#define OMCI_TREATMENT_PRIO_DERIVE_FROM_DSCP    10
#define OMCI_TREATMENT_PRIO_DONT_ADD            15

// Treatment VLANID definition
#define OMCI_TREATMENT_VLANID_MIN               0
#define OMCI_TREATMENT_VLANID_MAX               4094
#define OMCI_TREATMENT_VLANID_COPY_FROM_INNER   4096
#define OMCI_TREATMENT_VLANID_COPY_FROM_OUTER   4097

// Treatment TPID/DE definition
typedef enum
{
    OMCI_TREATMENT_TPID_DE_COPY_FROM_INNER = 0,
    OMCI_TREATMENT_TPID_DE_COPY_FROM_OUTER,
    OMCI_TREATMENT_TPID_OUTPUT_DE_COPY_FROM_INNER,
    OMCI_TREATMENT_TPID_OUTPUT_DE_COPY_FROM_OUTER,
    OMCI_TREATMENT_TPID_8100_DE_X,
    OMCI_TREATMENT_TPID_DE_RESERVED,
    OMCI_TREATMENT_TPID_OUTPUT_DE_0,
    OMCI_TREATMENT_TPID_OUTPUT_DE_1
} OmciTreatmentTpidDeType;

// VLAN tag treatment information
typedef struct OmciVlanTagTreatment
{
    UINT8                   prio;
    UINT16                  vlanId;
    OmciTreatmentTpidDeType tpid_de;
} OmciVlanTagTreatment_t;

// VLAN tag treatment removal type
typedef enum
{
    OMCI_TREATMENT_REMOVE_NONE = 0,
    OMCI_TREATMENT_REMOVE_OUTER,
    OMCI_TREATMENT_REMOVE_BOTH,
    OMCI_TREATMENT_DISCARD_FRAME
} OmciTreatmentRemoveType;

typedef struct OmciVlanTagRule
{
    OmciVlanTagFilter_t    filter;
    OmciVlanTagTreatment_t treatment;
} OmciVlanTagRule_t;

typedef struct OmciExtVlanTagOper
{
    OmciVlanTagRule_t       outer;
    OmciVlanTagRule_t       inner;
    OmciFilterType          filterType;
    OmciFilterEtherType     etherType;
    OmciTreatmentRemoveType removeType;
    /* Additional fields as the result of attribute parsing. */
    UBOOL8                  isDefaultFilter;
    UBOOL8                  isDefaultTagRule;
    /* Insertion-order counter for OMCI_RFVTO_SORT_NONE. */
    UINT32                  writeSeq;
} OmciExtVlanTagOper_t;

typedef enum
{
    OMCI_XVLAN_DOWNSTREAM_INVERSE = 0,
    OMCI_XVLAN_DOWNSTREAM_NONE,
    OMCI_XVLAN_DOWNSTREAM_VIDPBITF,
    OMCI_XVLAN_DOWNSTREAM_VIDF,
    OMCI_XVLAN_DOWNSTREAM_PBITF,
    OMCI_XVLAN_DOWNSTREAM_VIDPBITD, /* 5 */
    OMCI_XVLAN_DOWNSTREAM_VIDD,
    OMCI_XVLAN_DOWNSTREAM_PBITD,
    OMCI_XVLAN_DOWNSTREAM_DISCARD,
    OMCI_XVLAN_DOWNSTREAM_MAX
} OmciExtVlanDownstreamMode;

typedef struct OmciExtVlanTagOperInfo
{
    UBOOL8                    tagIsExisted;
    UINT16                    inputTpid;
    UINT16                    outputTpid;
    UINT32                    numberOfEntries;
    UINT32                    defaultRuleNum;
    OmciExtVlanDownstreamMode downstreamMode;
    OmciDscpPbitMappingInfo_t dscp2Pbits;
    OmciExtVlanTagOper_t      *pTagOperTbl;
} OmciExtVlanTagOperInfo_t;

// Max number of VLAN filter entries in VLAN filter list
#define OMCI_TCI_NUM_MAX               12

//VLAN TCI length is defined in term of byte
#define OMCI_TCI_LEN                   2

// VLAN TCI filter fields definitions
// start position and length below is
// defined in term of bit from right to left
#define OMCI_TCI_PBITS_START           15
#define OMCI_TCI_PBITS_LEN             3
#define OMCI_TCI_CFI_START             12
#define OMCI_TCI_CFI_LEN               1
#define OMCI_TCI_VLANID_START          11
#define OMCI_TCI_VLANID_LEN            12

// VLAN TCI filter information. Reference: G.988, clause 9.3.11
typedef struct OmciVlanTciFilter
{
    UINT8                 pbits;
    UINT8                 cfi;
    UINT16                vlanId;
} OmciVlanTciFilter_t;

/*
 * Frame forward operation, TRUE: forward, FALSE: discard.
 * Reference: G.988 clause 9.3.11.
 */
typedef struct
{
    UBOOL8 untaggedFwd;
    UBOOL8 taggedFwd;
} OmciVlanForwardOption_t;

// VLAN TCI filter table information
typedef struct OmciVlanTciFilterInfo
{
    UINT8                 numberOfEntries;
    UINT8                 forwardOperation;
    OmciVlanTciFilter_t *pVlanTciTbl;
} OmciVlanTciFilterInfo_t;

typedef enum
{
    OMCI_VLAN_UPSTREAM_AS_IS = 0,
    OMCI_VLAN_UPSTREAM_TAG,
    OMCI_VLAN_UPSTREAM_PREPEND
} OmciVlanUpstreamMode;

typedef enum
{
    OMCI_VLAN_DOWNSTREAM_AS_IS = 0,
    OMCI_VLAN_DOWNSTREAM_STRIP
} OmciVlanDownstreamMode;

typedef struct OmciVlanTagOperInfo
{
    UBOOL8                 tagIsExisted;
    OmciVlanUpstreamMode   upstreamMode;
    OmciVlanTciFilter_t    upstreamTci;
    OmciVlanDownstreamMode downstreamMode;
} OmciVlanTagOperInfo_t;

/*
 * Multicast Access Control definitions are defined to match with
 * Clause 9.3.27 Multicast Operations Profile in ITU-T G.988.
 */
#define OMCI_MCAST_AC_SIZE                 24
#define OMCI_MCAST_AC_INDEX_START           0
#define OMCI_MCAST_AC_GEM_PORT_ID_START     2
#define OMCI_MCAST_AC_VLAN_START            4
#define OMCI_MCAST_AC_SRC_ADDR_START        6
#define OMCI_MCAST_AC_DST_START_ADDR_START 10
#define OMCI_MCAST_AC_DST_END_ADDR_START   14
#define OMCI_MCAST_AC_BANDWIDTH_START      18
#define OMCI_MCAST_AC_RESERVE_START        22

/* Multicast Access Control Field definition. */
typedef enum
{
    OMCI_MCAST_AC_INDEX = 0,
    OMCI_MCAST_AC_GEM_PORT_ID,
    OMCI_MCAST_AC_VLAN_ID,
    OMCI_MCAST_AC_SRC_ADDR,
    OMCI_MCAST_AC_DST_START_ADDR,
    OMCI_MCAST_AC_DST_END_ADDR,
    OMCI_MCAST_AC_BANDWIDTH
} OmciMcastAccessControlField;

/*
 * Multicast Service Package definitions are defined to match with
 * Clause 9.3.28 Multicast Subscriber Config Info in ITU-T G.988.
 */
#define OMCI_MCAST_SP_SIZE                 20
#define OMCI_MCAST_SP_INDEX_START           0
#define OMCI_MCAST_SP_VIDUNI_START          2
#define OMCI_MCAST_SP_MAXGRP_START          4
#define OMCI_MCAST_SP_MAXBW_START           6
#define OMCI_MCAST_SP_MOP_START            10
#define OMCI_MCAST_SP_RESERVE_START        12

/*
 * Multicast Service Package VID(UNI) definition. In BCM OMCI,
 * UNIVID_UNSPEC is also used as input VID for MOP lookup
 * based on UNI only (the UNI VID info is not available).
 */
#define OMCI_MCAST_UNIVID_UNTAGGED       4096
#define OMCI_MCAST_UNIVID_ANYTAGGED      4097
#define OMCI_MCAST_UNIVID_UNSPEC       0xFFFF

/* Multicast Service Package Field definition. */
typedef enum
{
    OMCI_MCAST_SP_INDEX = 0,
    OMCI_MCAST_SP_VIDUNI,
    OMCI_MCAST_SP_MAXGRP,
    OMCI_MCAST_SP_MAXBW,
    OMCI_MCAST_SP_MOP,
    OMCI_MCAST_SP_RESERVE
} OmciMcastServicePackageField;

/* Multicast Upstream IGMP Tag Control Type.  */
typedef enum
{
    OMCI_MCAST_US_TAG_NONE = 0,
    OMCI_MCAST_US_TAG_ADD,
    OMCI_MCAST_US_TAG_REPLACE_TCI,
    OMCI_MCAST_US_TAG_REPLACE_VLAN
} OmciMcastUpstreamTagControl;

#define OmciIgmpUsTagCtlName \
  {"None", "Add", "Replace TCI", "Replace VID"}

/* Multicast Downstream IGMP and Data Control Type. */
typedef enum
{
    OMCI_MCAST_DS_TAG_NONE = 0,
    OMCI_MCAST_DS_TAG_STRIP,
    OMCI_MCAST_DS_TAG_ADD,
    OMCI_MCAST_DS_TAG_REPLACE_TCI,
    OMCI_MCAST_DS_TAG_REPLACE_VLAN,
    OMCI_MCAST_DS_TAG_ADD_FROM_SUBS,
    OMCI_MCAST_DS_TAG_REPLACE_TCI_FROM_SUBS,
    OMCI_MCAST_DS_TAG_REPLACE_VLAN_FROM_SUBS
} OmciMcastDownstreamTagControl;

#define OmciMcastDsTagCtlName \
  {"None", "Strip", "Add", "Replace TCI", "Replace VID", \
   "Add", "Replace TCI (msp)", "Replace VID (msp)"}

/* Clause 9.12.2: IEEE 1588-2008 time representation. */
typedef struct
{
    UINT16 secondsMSB;  /* 16-bit MSB of seconds. */
    UINT32 secondsLSB;  /* 32-bit LSB of seconds. */
    UINT32 nanoSeconds; /* 32-bit nano seconds. */
} OmciGponTimeStamp;

typedef struct
{
    UINT32 superframe;
    OmciGponTimeStamp tStampN;
} OmciGponTimeOfDay;

/* Clause 9.1.14. */
typedef struct
{
    UINT8 powerReductionMgmtCapability;
    UINT8 powerReductionMgmtMode;
    UINT16 itransinit;
    UINT16 itxinit;
    UINT32 maxSleepInterval;
    UINT32 maxReceiverOffInterval;
    UINT32 minAwareInterval;
    UINT32 minActiveHeldInterval;
    UINT32 maxiSleepIntervalDoze;
    UINT32 maxiSleepIntervalCyclicSleep;
} OmciPowerMgmt;

/* Clause 9.1.15. */
typedef enum
{
    OMCI_RESTART_REASON_OTHER = 0,
    OMCI_RESTART_REASON_OLT,
    OMCI_RESTART_REASON_USER_HARD,
    OMCI_RESTART_REASON_TIMER_EXP,
    OMCI_RESTART_REASON_HW_ERR,
    OMCI_RESTART_REASON_HW_AUTO,
    OMCI_RESTART_REASON_OVER_TEMP,
    OMCI_RESTART_REASON_SW_OOM,
    OMCI_RESTART_REASON_SW_AUTO,
    OMCI_RESTART_REASON_USER_SW
} OmciLatestRestartReason;

/* Clause 9.3.14: ActionRegister. */
typedef enum
{
    OMCI_DOT1X_PORT_ACTION_FORCE_REAUTH   = 1,
    OMCI_DOT1X_PORT_ACTION_FORCE_UNAUTH   = 2,
    OMCI_DOT1X_PORT_ACTION_FORCE_AUTH     = 3
} OmciDot1XPortAction;

/* Clause 9.3.14: Controlled directions. */
typedef enum
{
    OMCI_DOT1X_CTRL_DIR_BOTH              = 0,
    OMCI_DOT1X_CTRL_DIR_UPSTREAM_ONLY     = 1
} OmciDot1XCtrlDir;

/* Clause 9.3.14: Authenticator PAE state. */
typedef enum
{
    OMCI_DOT1X_PAE_STATE_INITIALIZE       = 0,
    OMCI_DOT1X_PAE_STATE_DISCONNECTED     = 1,
    OMCI_DOT1X_PAE_STATE_CONNECTING       = 2,
    OMCI_DOT1X_PAE_STATE_AUTHENTICATING   = 3,
    OMCI_DOT1X_PAE_STATE_AUTHENTICATED    = 4,
    OMCI_DOT1X_PAE_STATE_ABORTING         = 5,
    OMCI_DOT1X_PAE_STATE_HELD             = 6,
    OMCI_DOT1X_PAE_STATE_FORCE_AUTH       = 7,
    OMCI_DOT1X_PAE_STATE_FORCE_UNAUTH     = 8,
    OMCI_DOT1X_PAE_STATE_RESTART          = 9
} OmciDot1XPaeState;

/* Clause 9.3.14: Backend authentication state. */
typedef enum
{
    OMCI_DOT1X_BACKEND_STATE_REQUEST      = 0,
    OMCI_DOT1X_BACKEND_STATE_RESPONSE     = 1,
    OMCI_DOT1X_BACKEND_STATE_SUCCESS      = 2,
    OMCI_DOT1X_BACKEND_STATE_FAIL         = 3,
    OMCI_DOT1X_BACKEND_STATE_TIMEOUT      = 4,
    OMCI_DOT1X_BACKEND_STATE_IDLE         = 5,
    OMCI_DOT1X_BACKEND_STATE_INITIALIZE   = 6,
    OMCI_DOT1X_BACKEND_STATE_IGNORE       = 7
} OmciDot1XBackendAuthState;

/* Clause 9.3.14: Authenticator controlled port status. */
typedef enum
{
    OMCI_DOT1X_PORT_STATUS_AUTHORIZED     = 1,
    OMCI_DOT1X_PORT_STATUS_UNAUTHORIZED   = 2
} OmciDot1XPortStatus;


/* ---- Macro API definitions --------------------------------------------- */

/* Reference: G.988 Table 9.3.11-1 - Forward operation attribute values. */
#define isFwdOperToDiscardUntagged(_fo) \
  (((_fo >= 0x02) && (_fo <= 0x14) && ((_fo % 2) == 0)) || \
   ((_fo >= 0x15) && (_fo <= 0x21) && ((_fo % 2) != 0)))
#define isFwdOperToDiscardTagged(_fo) (_fo == 0x01)
#define isFwdOperToBridgeTagged(_fo) \
  ((_fo == 0x00) || (_fo == 0x02) || (_fo == 0x15))

/* Positive vid investigation: code points for bridging untagged frames. */
#define vidForwardUntagged(_fo) \
  ((_fo == 0x03) || (_fo == 0x0F) || (_fo == 0x16) || (_fo == 0x1C))
/* Positive pbit investigation: code points for bridging untagged frames. */
#define pbitForwardUntagged(_fo) \
  ((_fo == 0x07) || (_fo == 0x11) || (_fo == 0x18) || (_fo == 0x1E))
/* Positive tci investigation: code points for bridging untagged frames. */
#define tciForwardUntagged(_fo) \
  ((_fo == 0x0B) || (_fo == 0x13) || (_fo == 0x1A) || (_fo == 0x20))

/* Positive vid investigation: code points for forwarding tagged frames. */
#define vidForwardTagged(_fo) \
  ((_fo == 0x03) || (_fo == 0x04) || \
   (_fo == 0x0F) || (_fo == 0x10) || \
   (_fo == 0x1C) || (_fo == 0x1D))

/* Positive pbit investigation: code points for forwarding tagged frames. */
#define pbitForwardTagged(_fo) \
  ((_fo == 0x07) || (_fo == 0x08) || \
   (_fo == 0x11) || (_fo == 0x12) || \
   (_fo == 0x1E) || (_fo == 0x1F))

/* Positive tci investigation: code points for forwarding tagged frames. */
#define tciForwardTagged(_fo) \
  ((_fo == 0x0B) || (_fo == 0x0C) || \
   (_fo == 0x13) || (_fo == 0x14) || \
   (_fo == 0x20) || (_fo == 0x21))

/* Check whether Extended VLAN ME downstream mode sets VID or pbits. */
#define isDsModeSetVid(_dsMode) \
  (((_dsMode) == OMCI_XVLAN_DOWNSTREAM_INVERSE) || \
   ((_dsMode) == OMCI_XVLAN_DOWNSTREAM_VIDPBITF) || \
   ((_dsMode) == OMCI_XVLAN_DOWNSTREAM_VIDF) || \
   ((_dsMode) == OMCI_XVLAN_DOWNSTREAM_VIDPBITD) || \
   ((_dsMode) == OMCI_XVLAN_DOWNSTREAM_VIDD))

#define isDsModeSetPbits(_dsMode) \
  (((_dsMode) == OMCI_XVLAN_DOWNSTREAM_INVERSE) || \
   ((_dsMode) == OMCI_XVLAN_DOWNSTREAM_VIDPBITF) || \
   ((_dsMode) == OMCI_XVLAN_DOWNSTREAM_PBITF) || \
   ((_dsMode) == OMCI_XVLAN_DOWNSTREAM_VIDPBITD) || \
   ((_dsMode) == OMCI_XVLAN_DOWNSTREAM_PBITD))

/* Is Extended VLAN ME downstream mode set to discard if no match is found. */
#define isDsModeDiscardOnNoMatch(_dsMode) \
  (((_dsMode) == OMCI_XVLAN_DOWNSTREAM_VIDPBITD) || \
   ((_dsMode) == OMCI_XVLAN_DOWNSTREAM_VIDD) || \
   ((_dsMode) == OMCI_XVLAN_DOWNSTREAM_PBITD))

/*
 * Unbounded hex-string length (same as strlen). Only use when (s) is known
 * NUL-terminated and scanning the full string is safe.
 */
#define paramLenHexStr(_s) strlen((_s))

/*
 * Bounded length: characters before terminating NUL or (max), whichever is
 * smaller — same semantics as strnlen(s, max). Use for OMCI HEXBINARY row
 * buffers (e.g. table entries sized by OMCI_ENTRY_SIZE_*).
 * Returns 0 if (_s) is NULL.
 */
#define paramLenHexStrMax(_s, _max) \
  (((_s) == NULL) ? (UINT32)0 \
   : (UINT32)strnlen((const char *)(_s), (size_t)(_max)))

#define isHexStrParamEqual(_n, _c) (omciUtl_strcmp((_n), (_c)) == 0)

/* IPv6 related definitions. */
#define getIpv6AddrFromHexStr(_ap, _hp) \
{ \
    UINT32 size = 0; \
    UINT8 *buf = NULL; \
 \
    omciUtl_hexStringToBinaryBuf((_hp), &buf, &size); \
    if (size >= OMCI_IPV6_ADDR_LEN) \
    { \
        (void)memcpy_s((_ap), OMCI_IPV6_ADDR_LEN, buf, OMCI_IPV6_ADDR_LEN); \
    } \
    else \
    { \
        memset((_ap), 0x0, OMCI_IPV6_ADDR_LEN); \
        omciLog_notice("Invalid ipv6 hexstr %s", (_hp)); \
    } \
    omciMem_checkAndFree(buf); \
}


#endif /* OMCIATTR_DEFS_H */
