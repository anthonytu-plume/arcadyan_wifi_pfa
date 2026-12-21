/***********************************************************************
 *
 *  Copyright (c) 2018 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2018:proprietary:omcid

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
*      OMCI header file for ME definitions.
*
*      1) Some common abbreviations used in OMCISDK:
*        dacl              - DynamicAccessControlListTable
*        xvlan/ExtVlan     - ExtendedVlanTaggingOperationConfigurationData
*        iwtp              - GemInterworkingTp or MulticastGemInterworkingTp
*        gemctp            - GemPortNetworkCtp
*        mbpcd/bpcd        - MacBridgePortConfigData
*        mbsp              - MacBridgeServiceProfile
*        mapper            - MapperServiceProfile
*        mop               - MulticastOperationsProfile
*        msci              - MulticastSubscriberConfigInfo
*        msm               - MulticastSubscriberMonitor
*        msp               - MulticastServicePackageTable
*        pq                - PriorityQueue
*        rfvto             - RxFrameVlanTagOperTable
*        td                - TrafficDescriptor
*        ts                - TrafficScheduler
*        vtf               - VlanTaggingFilterData
*        (simple)vlan      - VlanTaggingOperationConfigurationData
*
*      2) The following macros are auto-generated from JSON schema:
*
*      2) The following macros are now in separate profile-specific headers:
*        - OMCI_ME_INFO_CORE_AUTO (in omcime_defs_core.h) - Standard MEs
*        - OMCI_ME_INFO_VOICE_AUTO (in omcime_defs_voice.h) - Voice MEs
*
*      To modify, edit the JSON schema files in core/data-model/ and run:
*        cd core/data-model && make
*
*      Note: OMCI_TABLE_ATTR_OPCODE_INFO is manually maintained.
*
*      3) Profile headers are conditionally included based on feature flags:
*        - omcime_core_auto.h (always included)
*        - omcime_voice_auto.h (if DMP_X_ITU_ORG_VOICE_1 defined)
*        - omcime_voice_sip_auto.h (if DMP_X_ITU_ORG_VOICE_SIP_1 defined)
*        - omcime_voice_mgcp_auto.h (if DMP_X_ITU_ORG_VOICE_MGC_1 defined)
*
*****************************************************************************/

#ifndef OMCI_ME_DEFS_H
#define OMCI_ME_DEFS_H

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "omcime_types.h"


/* ---- Constants and Types ----------------------------------------------- */

/* Include auto-generated ME definitions per profile. */

/* Core MEs - Standard ITU-T G.988 MEs (always included). */
#include "omcime_core_auto.h"
#define OMCI_ME_INFO_CORE               OMCI_ME_INFO_CORE_AUTO
#define OMCI_TABLE_ATTR_INFO_CORE       OMCI_TABLE_ATTR_INFO_CORE_AUTO
#define OMCI_ME_GROUP_CORE              OMCI_ME_GROUP_CORE_AUTO

/*
 * Voice MEs - conditional inclusion based on feature flags.
 * VOIP = base voice; SIP and MGCP add protocol-specific MEs when defined.
 */
#ifdef DMP_X_ITU_ORG_VOICE_1
  #include "omcime_voice_auto.h"
  #define OMCI_ME_INFO_VOIP             OMCI_ME_INFO_VOICE_AUTO
  #define OMCI_TABLE_ATTR_INFO_VOIP     OMCI_TABLE_ATTR_INFO_VOICE_AUTO
  #define OMCI_ME_GROUP_VOIP            OMCI_ME_GROUP_VOICE_AUTO
#else
  #define OMCI_ME_INFO_VOIP
  #define OMCI_TABLE_ATTR_INFO_VOIP
  #define OMCI_ME_GROUP_VOIP
#endif
#ifdef DMP_X_ITU_ORG_VOICE_SIP_1
  #include "omcime_voice_sip_auto.h"
  #define OMCI_ME_INFO_SIP              OMCI_ME_INFO_VOICE_SIP_AUTO
  #define OMCI_TABLE_ATTR_INFO_SIP      OMCI_TABLE_ATTR_INFO_VOICE_SIP_AUTO
  #define OMCI_ME_GROUP_SIP             OMCI_ME_GROUP_VOICE_SIP_AUTO
#else
  #define OMCI_ME_INFO_SIP
  #define OMCI_TABLE_ATTR_INFO_SIP
  #define OMCI_ME_GROUP_SIP
#endif
#ifdef DMP_X_ITU_ORG_VOICE_MGC_1
  #include "omcime_voice_mgcp_auto.h"
  #define OMCI_ME_INFO_MGCP             OMCI_ME_INFO_VOICE_MGCP_AUTO
  #define OMCI_TABLE_ATTR_INFO_MGCP     OMCI_TABLE_ATTR_INFO_VOICE_MGCP_AUTO
  #define OMCI_ME_GROUP_MGCP            OMCI_ME_GROUP_VOICE_MGCP_AUTO
#else
  #define OMCI_ME_INFO_MGCP
  #define OMCI_TABLE_ATTR_INFO_MGCP
  #define OMCI_ME_GROUP_MGCP
#endif

#ifndef DMP_X_VDSP_OMCI_1
#define OMCI_ME_INFO_VENDOR
#define OMCI_TABLE_ATTR_INFO_VENDOR
#define OMCI_ME_GROUP_VENDOR
#define OMCI_TABLE_ATTR_OPCODE_INFO_VENDOR
#endif

/*
 * OMCI_TABLE_ATTR_OPCODE_INFO defines opcode injection information for table
 * attributes that have explicit opcode fields (SET, ADD, DELETE operations).
 *
 * This is manually maintained operational configuration, not auto-generated.
 */
#define OMCI_TABLE_ATTR_OPCODE_INFO                                           \
  /* Multicast ACL tables: Control field in first byte, bits 7-6. */          \
  {                                                                           \
      .tableAttrOid = MDMOID_DYNAMIC_ACCESS_CONTROL_LIST_TABLE,               \
      .byteOffset = 0,                                                        \
      .bitShift = 6,                                                          \
      .opcodeMask = 0xC0,                                                     \
  },                                                                          \
  {                                                                           \
      .tableAttrOid = MDMOID_STATIC_ACCESS_CONTROL_LIST_TABLE,                \
      .byteOffset = 0,                                                        \
      .bitShift = 6,                                                          \
      .opcodeMask = 0xC0,                                                     \
  },                                                                          \
  /* Broadcast Key Table: Control field in first byte, bits 1-0. */           \
  {                                                                           \
      .tableAttrOid = MDMOID_BROADCAST_KEY_TABLE,                             \
      .byteOffset = 0,                                                        \
      .bitShift = 0,                                                          \
      .opcodeMask = 0x03,                                                     \
  },                                                                          \
  /* MAC Filter Table: Control field in second byte, bits 7-6. */             \
  {                                                                           \
      .tableAttrOid = MDMOID_MAC_FILTER_TABLE,                                \
      .byteOffset = 1,                                                        \
      .bitShift = 6,                                                          \
      .opcodeMask = 0xC0,                                                     \
  },


/* ---- Macro API definitions --------------------------------------------- */

#define isTestCmdSupported(meClass) \
  ((meClass == 256) || (meClass == 263) || (meClass == 6) || \
   (meClass == 134) || (meClass == 53))


#endif /* OMCI_ME_DEFS_H */
