/*
* <:copyright-BRCM:2021:proprietary:epon
* 
*    Copyright (c) 2021 Broadcom 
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
*/

#if !defined(VlanUtil_common_h)
#define VlanUtil_common_h

#include "TkPlatform.h"

#define MAX_VLAN_CTL_RULES_NUM 1024 /* Up to 1k rules */

#define MCAST_ANY_VID 0xFFF

#define VLAN_ACTION_NUM 10

#define VLAN_DONT_CARE ~0

#define MAX_VLAN_NUM 2

#define SKBMARK_FLOW_ID_RESERVED_0 0
#define SKBMARK_FLOW_ID_RESERVED_255 255
#define SKBMARK_FLOW_ID_RESERVED_254 254

typedef enum
{
    VLAN_POSITION_BEFORE = 0,
    VLAN_POSITION_AFTER,
    VLAN_POSITION_APPEND, /* always before last if last is occupied. */
    VLAN_POSITION_LAST,   /* always at the bottom of the table */
    VLAN_POSITION_MAX,
} vlan_ruleInsertPosition_t;

typedef enum
{
    VLAN_DIRECTION_RX = 0,
    VLAN_DIRECTION_TX,
    VLAN_DIRECTION_MAX,
} vlan_direction_t;

typedef enum
{
    VLAN_ACTION_ACCEPT = 0,
    VLAN_ACTION_DROP,
    VLAN_ACTION_POP,
    VLAN_ACTION_PUSH,
    VLAN_ACTION_PUSH2,
    VLAN_ACTION_CONTINUE,
    VLAN_ACTION_NONE,
    VLAN_ACTION_COPY,
    VLAN_ACTION_REPLACE,
    VLAN_ACTION_MAX,
} vlan_Action_t;

typedef enum
{
    VLAN_MODE_ONT = 0,
    VLAN_MODE_RG,
    VLAN_MODE_MAX
} vlan_Mode_t;

typedef struct
{
    union
    {
#if __BYTE_ORDER == __BIG_ENDIAN
        struct
        {
            U8 tpidValid : 1;
            U8 pbitValid : 1;
            U8 vidValid : 1;
            U8 isTaggedEtherType : 1;
            U8 ipTosValid : 1;
            U8 unused : 3;
        };
#elif __BYTE_ORDER == __LITTLE_ENDIAN
        struct
        {
            U8 unused : 3;
            U8 ipTosValid : 1;
            U8 isTaggedEtherType : 1;
            U8 vidValid : 1;
            U8 pbitValid : 1;
            U8 tpidValid : 1;
        };
#else
#error "BITFIELD ORDER NOT DEFINED"
#endif
        U8 fiedlFlags;
    };

    vlan_Action_t vlan_action;
    U8 tagIndex;
    U8 pbit;
    U16 vid;
    U16 tpid;
} Vlan_Action_Data;

typedef struct
{
    union
    {
#if __BYTE_ORDER == __BIG_ENDIAN
        struct
        {
            U8 tpidValid : 1;
            U8 pbitValid : 1;
            U8 vidValid : 1;
            U8 unused : 5;
        };
#elif __BYTE_ORDER == __LITTLE_ENDIAN
        struct
        {
            U8 unused : 5;
            U8 vidValid : 1;
            U8 pbitValid : 1;
            U8 tpidValid : 1;
        };
#else
#error "BITFIELD ORDER NOT DEFINED"
#endif
        U8 fiedlFlags;
    };

    U8 tagIndex;
    U8 pbit;
    U16 vid;
    U16 tpid;
} Vlan_Filter_Data;

typedef struct
{
    union
    {
#if __BYTE_ORDER == __BIG_ENDIAN
        struct
        {
            U16 ethTypeValid : 1;
            U16 ipProtoValid : 1;
            U16 ipTosValid : 1;
            U16 srcMacValid : 1;
            U16 dstMacValid : 1;
            U16 skbMarkFlwIdValid : 1;
            U16 skbMarkPortValid : 1;
            U16 devMacAddr : 1;
            U16 qosValid : 1;
            U16 flagsValid : 1;
            U16 unused : 4;
        };
#elif __BYTE_ORDER == __LITTLE_ENDIAN
        struct
        {
            U16 unused : 4;
            U16 flagsValid : 1;
            U16 qosValid : 1;
            U16 devMacAddr : 1;
            U16 skbMarkPortValid : 1;
            U16 skbMarkFlwIdValid : 1;
            U16 dstMacValid : 1;
            U16 srcMacValid : 1;
            U16 ipTosValid : 1;
            U16 ipProtoValid : 1;
            U16 ethTypeValid : 1;
        };
#else
#error "BITFIELD ORDER NOT DEFINED"
#endif
        U16 fiedlFlags;
    };

    /* Clauses */
    U16 ethType;
    U8 ipProto;
    U8 ipTos; /* DSCP */
    U8 srcMac[6];
    U8 dstMac[6];
    U8 skbMarkFlwId;
    U8 skbMarkPort;
    char filterRxIfName[IFNAMESIZ];
    char filterTxIfName[IFNAMESIZ];
    U8 vlanNum;
    Vlan_Filter_Data vlanFilter[MAX_VLAN_NUM];
} RuleClause;

typedef struct
{
    union
    {
#if __BYTE_ORDER == __BIG_ENDIAN
        struct
        {
            U16 skbPriorityValid : 1;
            U16 skbMarkFlowIdValid : 1;
            U16 skbMarkPortValid : 1;
            U16 skbMarkQueueValid : 1;
            U16 dropFrameValid : 1;
            U16 ethTypeValid : 1;
            U16 ipTosValid : 1;
            U16 unused : 9;
        };
#elif __BYTE_ORDER == __LITTLE_ENDIAN
        struct
        {
            U16 unused : 9;
            U16 ipTosValid : 1;
            U16 ethTypeValid : 1;
            U16 dropFrameValid : 1;
            U16 skbMarkQueueValid : 1;
            U16 skbMarkPortValid : 1;
            U16 skbMarkFlowIdValid : 1;
            U16 skbPriorityValid : 1;
        };
#else
#error "BITFIELD ORDER NOT DEFINED"
#endif
        U16 fiedlFlags;
    };

    /* Result */
    U16 ethType;
    U8 ipTos; /* DSCP */
    U8 skbPriority;
    U8 skbMarkFlowId;
    U8 skbMarkPort;
    U8 skbMarkQueue;
    char rxIfName[IFNAMESIZ];
    U8 vlanActionNum; //means how many vlanData arrays are valid
    Vlan_Action_Data vlanData[VLAN_ACTION_NUM];
    U8 isIPv6;
} RuleResult;

typedef struct
{
    RuleClause clause;
    RuleResult result;
} EponVlanRule;

#endif /* VlanUtil_common_h */
