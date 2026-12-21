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
*      OMCI user-customizable definitions.
*
*****************************************************************************/

#ifndef _OMCICUST_DEFS_H
#define _OMCICUST_DEFS_H

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "omcicmn_defs.h"
#include "tmctl_defs.h"


/* ---- Constants and Types ----------------------------------------------- */

/* ------------------------------------------------------------------------ */
/* OMCI MIB related definitions.                                            */
/* ------------------------------------------------------------------------ */

/*
 * Maximum ME class ID can be supported should be updated when more ME
 * are added in omcime_defs.h.
 */
#define OMCI_ME_STD_CLASS_MAX       468
/*
 * Vendor specific MEs: START and END are inclusive.
 * Must align with OMCI_ME_INFO_VENDOR indexes.
 */
#define OMCI_ME_VEN_CLASS_START     65528
#define OMCI_ME_VEN_CLASS_END       65535
#define OMCI_ME_VEN_CLASS_NUM \
  (OMCI_ME_VEN_CLASS_END - OMCI_ME_VEN_CLASS_START + 1)
#define OMCI_ME_SUPPORTED_MAX (OMCI_ME_STD_CLASS_MAX + OMCI_ME_VEN_CLASS_NUM)

/*
 * OMCI MIB: Enhanced security control ME.
 * The ONU supports AES-CMAC-128 by default. The ONU_PSK_LEN and
 * ONU_RESULT_TABLE_SIZE should be adjusted in order to extend the support
 * to HMAC-SHA-256 or HMAC-SHA-512.
 * The ONUAuthenticationResultTable size and OLTAuthResultTable
 * size are implicit in the choice of hash algorithm.
 */
#define ONU_PSK_LEN        			16 /* 128 bits. */
#define ESC_ONU_RESULT_TABLE_SIZE               1
#define ESC_ONU_CHALLENGE_TABLE_SIZE            3
#define ESC_OLT_CHALLENGE_TABLE_SIZE_MAX        16

/* ------------------------------------------------------------------------ */
/* OMCI MIB: equipment related definitions.                                 */
/* ------------------------------------------------------------------------ */

#define OMCI_CARD_HOLDER_NUM_MAX       7
/* Value of MS byte is 1 for virtual circuit pack. */
#define OMCI_CARD_HOLDER_XG_ETH_MEID   0x010A
#define OMCI_CARD_HOLDER_FE_ETH_MEID   0x0105
#define OMCI_CARD_HOLDER_ETH_MEID      0x0101
#define OMCI_CARD_HOLDER_MOCA_MEID     0x0102
#define OMCI_CARD_HOLDER_POTS_MEID     0x0103
#define OMCI_CARD_HOLDER_VEIP_MEID     0x0104
#define OMCI_CARD_HOLDER_GPON_MEID     0x0180
#define OMCI_PHY_ETH_PORT_MAX          12
#define OMCI_HGU_ETH_PORT_MAX          OMCI_PHY_ETH_PORT_MAX
#define OMCI_PHY_MOCA_PORT_MAX         1
#define OMCI_PHY_POTS_PORT_MAX         2
#define OMCI_PHY_VEIP_PORT_MAX         1
/* Default number of VEIPs (true and dummy) in OMCI MIB. */
#define OMCI_TVEIP_NUM_DFLT            1
#define OMCI_DVEIP_NUM_DFLT            0
#define OMCI_PHY_GPON_PORT_MAX         1
/* Maximum possible number of data T-CONTs. */
#define OMCI_TCONT_MAX                 32
/* Default number of T-CONTs in OMCI MIB. */
#define OMCI_TCONT_DFLT                8
#define OMCI_IP_HOST_MAX               1
#define OMCI_IPV6_HOST_MAX             1

#define OMCI_FIRST_USPQ_MEID           0x8000
#define OMCI_FIRST_MOCA_MEID           (((OMCI_CARD_HOLDER_MOCA_MEID & 0xFF) << 8) + 1)
#define OMCI_FIRST_POTS_MEID           (((OMCI_CARD_HOLDER_POTS_MEID & 0xFF) << 8) + 1)
#define OMCI_FIRST_VEIP_MEID           (((OMCI_CARD_HOLDER_VEIP_MEID & 0xFF) << 8) + 1)
#define OMCI_FIRST_ANIG_MEID           (((OMCI_CARD_HOLDER_GPON_MEID & 0xFF) << 8) + 1)

/* ------------------------------------------------------------------------ */
/* OMCI MIB: traffic management related definitions.                        */
/* ------------------------------------------------------------------------ */

/* Maximum traffic scheduler number per T-CONT. */
#define OMCI_PHY_US_TS_MAX             2
/* Maximum priority queue number per T-CONT. */
#define OMCI_PHY_US_PQ_MAX             8

#define OMCI_ALLOCID_INIT_VAL          0xFFFF

/* Maximum priority queue number per ETH UNI. */
#define OMCI_ETH_DS_PQ_MAX             8

#define OMCI_VEIP_DS_PQ_MAX            8
#define OMCI_MOCA_DS_PQ_MAX            8

/* Default priority queue number per T-CONT. */
#define OMCI_DFLT_PQ_PER_TCONT         8

#define OMCI_PRIO_MAX                  7
#define OMCI_QID_NOT_EXIST             0xff

/* Maximum number of GEM ports sharing one PQ. */
#define GEM_PER_PQ_MAX                 8

#define OMCI_QOS_FLEXIBILITY           0x3F
#define OMCI_QUEUE_SCALE_FACTOR        1536

/* Range of DS queue ME ids is 0x0000 to 0x7FFF. */
#define OMCI_FIRST_DS_PQ_MEID          0x0000
/* Range of US traffic scheduler ME ids is 0x8000 to 0xFFFF. */
#define OMCI_FIRST_US_TS_MEID          0x8000

/* ------------------------------------------------------------------------ */
/* OMCI MIB: software image related definitions.                            */
/* ------------------------------------------------------------------------ */

#define OMCI_SW_IMAGE_0_VERSION   "534F465457415245494D41474530" /* SOFTWAREIMAGE0 */
#define OMCI_SW_IMAGE_1_VERSION   "534F465457415245494D41474531" /* SOFTWAREIMAGE1 */
#define OMCI_SW_IMAGE_VERDFLT_HEX OMCI_SW_IMAGE_0_VERSION
#define OMCI_SW_IMAGE_0_VERDFLT   "SOFTWAREIMAGE0" /* SOFTWAREIMAGE0 */
#define OMCI_SW_IMAGE_1_VERDFLT   "SOFTWAREIMAGE1" /* SOFTWAREIMAGE1 */

#define OMCI_SW_IMAGE_NUM_MAX   2

/* ------------------------------------------------------------------------ */
/* OMCI MIB: misc. definitions.                                             */
/* ------------------------------------------------------------------------ */

#define OMCI_GEM_BLOCK_LEN_DFLT        48

#define MAX_LARGE_STRING_PARTS         15

#define OMCI_RMTDBG_RSP_LEN_MAX        (32 * 1024)

/*
 * Save and restore OMCI MIB delta (OLT-provisioned changes) to/from
 * non-volatile storage. This allows the ONU to avoid reprovisioning
 * after reboot.
 */
#define ENABLE_OMCI_MIB_PERSIST

/* ------------------------------------------------------------------------ */
/* OMCI MIB: protocol and operation related definitions.                    */
/* ------------------------------------------------------------------------ */

/* OMCC protocol version. */
#define OMCC_VERSION_BASELINE   OMCC_VERSION_2012A
#define OMCC_VERSION_EXTENDED   OMCC_VERSION_2014B

/*
 * Maximum number of ME instances to upload. Should be updated when more MEs
 * or instances are added in omcime_defs.h or omcidb_init.c.
 */
#define OMCI_MIB_UPLOAD_INST_MAX  512
#define OMCI_MIB_UPLOAD_FRAG_MAX  16

/* ------------------------------------------------------------------------ */
/* OMCI MIB: adjust the following to tailor the default MIB.                */
/* ------------------------------------------------------------------------ */

#define ENABLE_ME_ESC
#define ENABLE_ME_POWER_SHEDDING
#define ENABLE_ME_DYNA_POWER_MGMT
#define ENABLE_ME_8021X_PORT_AUTH
/*
 * Per G.988, Dot1X Port Extension Package is associated with a PPTP that
 * performs IEEE 802.1X authentication of CPE (e.g., Ethernet or DSL), not
 * with VEIP. Disabled by default.
 */
#undef DOT1X_PORT_EXT_PKG_VEIP_ENABLED

#define ENABLE_ME_GEM_PMHD_9844

/*
 * Some deployment scenarios need "PPTP_ETH_UNI as VEIP" enabled
 * by default, and ignore the configuration file setting.
 * Set ENABLE_PPTPETHUNI_AS_VEIP for this purpose.
 */
#undef ENABLE_PPTPETHUNI_AS_VEIP

/* The default QoS queue map is device-specific. */
#ifdef BCM_PON
#define OMCI_QID_PRIO_MAP_DFLT         QID_PRIO_MAP_Q0P7
#else
#define OMCI_QID_PRIO_MAP_DFLT         QID_PRIO_MAP_Q7P7
#endif /* BCM_PON */

/* Create UNI-G instance for VEIP. */
#define VEIP_UNI_ENABLED

/* ------------------------------------------------------------------------ */
/* OMCISDK implementation related definitions.                              */
/* ------------------------------------------------------------------------ */

/* ------------------------------------------------------------------------ */
/* OMCISDK: adjust the following to tailor the stack behavior.              */
/* ------------------------------------------------------------------------ */

#define OMCI_BRIDGE_AGEING_TIME_DEFAULT 300

/* MAC limit can be disabled for simple BBF TR-156 type applications. */
#define OMCI_MACLIMIT_ENABLED

/* Bridge table maximum size: 512 entries * 8 bytes per entry. */
#define OMCI_BRIDGE_TABLE_MAX_SIZE      4096

/* Add default VLAN filter as first entry if VlanTciFilterTbl exists. */
#define DEFAULT_VLANFILTER_ENABLED 1

/* Do not send AVC. */
#undef OMCID_DISABLE_AVC

/* Uses OMCI (instead of RG) for the GEM-queue mapping in ONU/RG mode. */
#undef FORCE_OMCI_QUEUE_MAPPING

/*
 * In the ONU/RG (HGU) backhaul mode, by default, OMCISDK applies the OMCI
 * Priority Queue ME configuration on VEIP to a physical ETH UNI port.
 * This behavior is required to support BBF.247 test cases.
 *
 * Define this flag to disable the default setting.
 */
#undef SKIP_TM_ON_HGU_UNI

/* Skip qid lookup when the ONU-G traffic management option is rate-controlled. */
#undef SUPPORT_QOS_CAR

/* ------------------------------------------------------------------------ */
/* OMCISDK: workarounds.                                                    */
/* ------------------------------------------------------------------------ */

/*
 * OMCI workarounds for certain OLT implementations or lab environment.
 * Each workaround addresses specific compatibility issues with certain OLT
 * implementations. Enable/disable these macros based on deployment
 * requirements.
 *
 * Note: The OLT vendor's name should not be referenced in workarounds or
 * within the OMCISDK source code.
 *
 * Format: OMCIWA_<DESCRIPTIVE_NAME>
 *
 * - IGNORE_MAPPERME_SET_IWTPPTR_NULL:
 *   Setting interworkTPPointer in 802.1p mapper to 0xFFFF (null) may
 *   break the model path checking. This workaround ignores the null
 *   pointer setting from the OLT.
 *
 * - LIMIT_SWDL_WINDOW_SIZE_63:
 *   Limits SWDL (Software Download) window size to 63. Some OLT
 *   implementations do not work properly if the window size exceeds 64.
 *
 * - AUTO_CREATE_MBPCDME:
 *   Some OLT implementations do not send the OMCI Create command for
 *   the MAC Bridge Port Config Data ME instance associated with the VEIP
 *   interface. As a result, the ONU does not have a complete ANI-to-UNI
 *   path in the OMCI data model. This workaround auto-creates missing
 *   MAC Bridge Port ME instances to address this OLT issue.
 *
 * - BYPASS_INVALID_VTFME:
 *   Some OLT implementations send invalid VlanTaggingFilterData ME
 *   configuration for multicast GEM ports: VlanFilterList is empty
 *   and ForwardOperation is 0x10. This workaround creates a default
*    rule to pass downstream multicast traffic.
 *
 * - ALLOW_MEID_FFFF:
 *   Some OLT implementations use 0xFFFF (INVALID_MEID) as the
 *   MacBridgePortConfigData ME ID for multicast GEM ports. This
 *   workaround relaxes MEID validation to allow the 0xFFFF value.
 *
 * - ENABLE_EXEC_DEBUG_CMD:
 *   When enabled, commands specified in OMCI_DBGCMD_FILE_NAME are
 *   executed for testing purposes after OMCISDK completes the Ethernet
 *   service configuration.
 *
 * - CREATE_DUMMY_VEIPME:
 *   Some OLT implementations expect both a PPTP_ETH_UNI and a VEIP ME
 *   instance to be instantiated in the ONU OMCI MIB. The VEIP ME instance
 *   is not used for data path integration or OMCI Set operations. This
 *   workaround creates a dummy VEIP ME instance for interoperability.
 *
 * - IGNORE_EXTVLANME_DISCARDRULE:
 *   Some OLT implementations set the remove type in an Extended VLAN ME
 *   default rule to DISCARD_FRAME but still expect the ONU to pass frames.
 *   This workaround ignores such discard rules to allow frame forwarding.
 *
 * - PRIORITIZE_DS_SINGLETAG_OVER_UNTAG_RULE:
 *   swapTagRules() normally orders non-default Extended VLAN downstream
 *   rules as 0-tagged > 1-tagged > 2-tagged. In case one 0-tagged rule and
 *   one 1-tagged rule both translate to the same ANI-side VLAN, this
 *   ordering makes the 0-tagged rule match first, and the OLT may instead
 *   expect the inverse of the 1-tagged rule to apply in the downstream
 *   direction. This workaround swaps the priority so 1-tagged rules are
 *   ordered before 0-tagged (untagged) rules.
 *
 * - ADD_VENDOR_SPECIFIC_DS_RULES:
 *   Add default vendor-specific downstream pass-through rules for untagged
 *   and priority-tagged (VID = 0) traffic per GEM port, along with downstream
 *   EAPOL tag processing rules on the UNI port.
 *
 * - REPORT_TOTAL_QUEUES_AND_SCHEDS_IN_ONU2G:
 *   By default (ITU-T G.988 compliant), ONU2-G ME TotalPriorityQueueNumber
 *   and TotalTrafficSchedulerNumber report 0 (values are reported per
 *   CircuitPack). Some OLT implementations expect the total counts across
 *   all CircuitPack ME instances (ANI & UNI) to be reported in the ONU2-G
 *   ME as well. This workaround populates ONU2-G TotalPriorityQueueNumber
 *   and TotalTrafficSchedulerNumber with the sum across all CircuitPack
 *   ME instances.
 *
 * - ALLOW_EXT_MSG_PADDING:
 *   Some OLT implementations pad downstream extended OMCI frames (Device
 *   ID 0x0B) with trailing bytes (e.g. padding to 48 bytes when msgLen is 0),
 *   which violates ITU-T G.988 Table 11.2-2. When enabled, OMCID logs an
 *   error message but accepts the padded frame as valid instead of
 *   discarding it.
 */
#undef  OMCIWA_IGNORE_MAPPERME_SET_IWTPPTR_NULL
#undef  OMCIWA_LIMIT_SWDL_WINDOW_SIZE_63
#undef  OMCIWA_AUTO_CREATE_MBPCDME
#define OMCIWA_BYPASS_INVALID_VTFME
#define OMCIWA_ALLOW_MEID_FFFF
#undef  OMCIWA_ENABLE_EXEC_DEBUG_CMD
#undef  OMCIWA_CREATE_DUMMY_VEIPME
#undef  OMCIWA_IGNORE_EXTVLANME_DISCARDRULE
#undef  OMCIWA_PRIORITIZE_DS_SINGLETAG_OVER_UNTAG_RULE
#undef  OMCIWA_ADD_VENDOR_SPECIFIC_DS_RULES
#undef  OMCIWA_REPORT_TOTAL_QUEUES_AND_SCHEDS_IN_ONU2G
#undef  OMCIWA_ALLOW_EXT_MSG_PADDING

/* Some OLT implementations do not work properly if the window size exceeds 64. */
#ifdef OMCIWA_LIMIT_SWDL_WINDOW_SIZE_63
#define OMCI_WINDOW_SIZE_DEF (63)  /*  (64 - 1) */
#else
#define OMCI_WINDOW_SIZE_DEF (127) /* (128 - 1) */
#endif /* OMCIWA_LIMIT_SWDL_WINDOW_SIZE_63 */

/*
 * Some OLT implementations expect both a PPTP_ETH_UNI and a VEIP ME instance
 * to be instantiated in the ONU OMCI MIB. The VEIP ME instance is not used
 * for data path integration or any OMCI Set operations. Creates a dummy VEIP
 * ME instance for this purpose.
 */
#ifdef OMCIWA_CREATE_DUMMY_VEIPME
#undef OMCI_PHY_VEIP_PORT_MAX
#undef OMCI_TVEIP_NUM_DFLT
#undef OMCI_DVEIP_NUM_DFLT
#define OMCI_PHY_VEIP_PORT_MAX   2
#define OMCI_TVEIP_NUM_DFLT      1
#define OMCI_DVEIP_NUM_DFLT      1
#endif /* OMCIWA_CREATE_DUMMY_VEIPME */

/* ------------------------------------------------------------------------ */
/* OMCISDK: directory paths and file names used by omcid.                   */
/* ------------------------------------------------------------------------ */

/* JSON configuration files. */
#define OMCI_DATA_DIR               "/data/omci/"
#define OMCI_CONF_JSON_FILE_DIR     OMCI_DATA_DIR
#define OMCI_CONF_JSON_FILE_NAME    "omci_conf.json"
#define OMCI_CONF_SCHEMA_FILE_DIR   OMCI_DATA_DIR
#define OMCI_CONF_SCHEMA_FILE_NAME  "omci_attrval.txt"

/*
 * Debug command file for testing:
 * When OMCIWA_ENABLE_EXEC_DEBUG_CMD is enabled, commands specified
 * in OMCI_DBGCMD_FILE_NAME are executed for testing purposes after OMCISDK
 * completes the Ethernet service configuration.
 */
#define OMCI_DBGCMD_FILE_NAME       OMCI_DATA_DIR "omcidbg.cmd"

/*
 * ONU Remote Debug ME (G.988 class 158): allowed command strings.
 * Vendors install a text file at this path: one command per line (exact
 * match after trim). Empty lines and lines whose first non-whitespace
 * character is '#' are ignored. If the file is missing or unreadable,
 * only the command "help" is accepted (see omcimwll_rdebug.c).
 *
 * At omcid startup, if this file does not exist, an embedded factory default
 * is written into OMCI_DATA_DIR (see omcimwll_rdebug.c). User edits on /data
 * persist across upgrades.
 */
#define OMCI_RMTDBG_WHITELIST_FILE_NAME   OMCI_DATA_DIR "rmtdbg_whitelist.txt"
/* Maximum whitelist lines read per command check (bounds file parsing). */
#define OMCI_RMTDBG_WHITELIST_MAX_LINES   64

/* Default path for the MIB persist file. */
#define MIB_PERSIST_FILE            OMCI_DATA_DIR "mib_persist.bin"

/* Backtrace log file when omcid crashes. */
#define OMCI_BACKTRACE_FILE_NAME    OMCI_DATA_DIR "omcid_dump.txt"

/*
 * File path where the omcid debug dump results (text) are redirected.
 * Used for the omcid/omcicli communication.
 */
#define OMCI_DUMPOUT_FILE_NAME      "/tmp/omci_dump.out"

/* Debug log and OMCI message capture file. */
#define OMCI_VAR_DIR                "/var/omci/"
#define OMCI_DEBUG_FILE_NAME        OMCI_VAR_DIR "omci.dbg"
#define OMCI_CAPTURE_DIR            OMCI_VAR_DIR
#define OMCI_CAPTURE_BASENAME       "omci.msg"
#define OMCI_CAPTURE_FILE_NAME      OMCI_CAPTURE_DIR OMCI_CAPTURE_BASENAME

/* Target directory for OMCI capture file save/restore operations. */
#define OMCI_CAPTURE_SAVE_DIR       "/mnt/usb1_1/"

/* VPD (Vital Process Data) log. */
#define OMCI_VPD_LOG_NAME           OMCI_VAR_DIR "omcivpd.log"

/* Device for rx/tx OMCI messages. */
#define BCMGPON_FILE                "/dev/bcm_omci"

/* ------------------------------------------------------------------------ */
/* OMCISDK: software datapath (interface, bridge, etc.) related definitions.*/
/* ------------------------------------------------------------------------ */

/* Maximum number of VLAN tags on the ANI-side. */
#define OMCI_VLAN_TAGS_ANI_MAX   3

/*
 * MAX number of supported ANI VIDs defined in Multicast operations profile
 * ME Dynamic ACL.
 */
#define MCAST_VID_LIST_MAX       64

/* MAX number of distinct MOP ME IDs from one MSCI. */
#define MSCI_MOP_ID_LIST_MAX     8

#define DEFAULT_RG_BRIDGE_NAME   "br0"

/* OMCI-created bridge name, brmap%d or bronu%d. */
#define OMCI_BRGNAME_MAPPER      "brmap%d"
#define OMCI_BRGNAME_BRIDGE      "bronu%d"

#define GPON_DEF_IFNAME          "gpondef"
#define OMCI_VEIP_IF_NAME        "veip0"

#define OMCI_MAC_BRG_MAX         OMCI_PHY_ETH_PORT_MAX

/* May be used by both OMCI Bridge and Mapper. */
#define OMCI_BRGID_POOL_MAX      (OMCI_MAC_BRG_MAX * 2)

#define VEIP_DEV_ID              0

/* Special port index for VEIP in ONU/RG (HGU) mode. */
#define PORT_VEIP                0xfff

#define VEIP_DEV_INTERFACE       OMCI_VEIP_IF_NAME

/*
 * Post-VLAN action PM chain id on downstream UNI. This is the last chain
 * before a frame is emitted. The chain id value needs to be fixed so that
 * pm_drv module can work independently.
 * Refer to getTcChainId() and others, make sure the value is unique and
 * does not clash with other chain ids within the same network device.
 * Value: (TC_CHAINID_UNIBASE + (0x1 << 12) + (0x1 << 7))
 */
#define TC_CHAINID_UNIDSPM      (0x1081)

/*
 * Post-GEM port mapping PM chain id on upstream ANI. This is the last chain
 * before a frame is emitted. The chain id value needs to be fixed so that
 * pm_drv module can work independently.
 * Refer to getTcChainId() and others, make sure the value is unique and
 * does not clash with other chain ids within the same network device.
 * Value: ((0x1 << 14))
 */
#define TC_CHAINID_ANIUSPM      (0x4000)

/*
 * Use a LAN port instead of a GPON link for traffic flow debugging purposes.
 * Note in order to verify the pass-through traffic, especially for the
 * multicast service, additional procedures/debug code outside OMCISDK may be
 * needed. For example it may be necessary to set the LAN port as a WAN
 * interface at network device level and below. Refer to relevant documents
 * or source code for more information.
 */
#ifdef OMCI_FLOW_DEBUG
#define GPON_DEV_IFNAME          "eth1"
#else
#define GPON_DEV_IFNAME          GPON_DEF_IFNAME
#endif /* OMCI_FLOW_DEBUG */

/* ------------------------------------------------------------------------ */
/* OMCISDK: miscellaneous.                                                  */
/* ------------------------------------------------------------------------ */

/* MAX number of entries in OmciGemServicesInfo_t. */
#define OMCI_GEM_SERVICES_MAX    256

/* Notify Gateway application about per WAN service (VLAN/GEM) based update. */
#undef OMCI_PER_WAN_SERVICE_NOTIFY_ENABLED
/* OMCI->Gateway service/link status notification flags. */
#define OMCI_RG_NOTIFY_FLAG_WANSVC      0x0
#define OMCI_RG_NOTIFY_FLAG_WANIF_FORCE 0x1

/* ------------------------------------------------------------------------ */
/* OMCI message capture configuration.                                      */
/* ------------------------------------------------------------------------ */

/*
 * OMCI message capture buffer size.
 *
 * Sizing considerations:
 * - Each capture message record: 132 bytes (35-byte tag + 96-byte message +
 *   newline)
 * - MIB upload (Baseline message set) for 10KB MIB: ~640 messages
 *   (~320 Get Next requests + respones)
 * - MIB upload (Baseline message set) for 40KB MIB: ~2560 messages
 *   (~1280 Get Next requests + respones)
 * - Default 512KB supports ~4000 messages (MIB upload + Provisioning)
 *
 * Set to 0 to disable capture functionality completely.
 * When set to 0, no capture file is created and no memory is allocated.
 */
#ifndef DEFAULT_LOG_FILE_ALLOC_SIZE
#define DEFAULT_LOG_FILE_ALLOC_SIZE    (512*1024)  /* 512KB default. */
#endif

/* ------------------------------------------------------------------------ */
/* OMCISDK: performance profiling and debugging.                            */
/* ------------------------------------------------------------------------ */

#undef OMCI_PROFILING_ENABLE

/*
 * Per-module PAL timing instrumentation.
 * When defined, each _owpal_update* / _owpal_get* function records the
 * elapsed milliseconds in its module accumulator; omcid_msg.c resets
 * the accumulators at the start of every OMCI message and logs the
 * per-module breakdown whenever a slow-response event is detected.
 * Undefine to eliminate the two clock_gettime() calls per PAL dispatch.
 */
#define ENABLE_OMCIPAL_PROFILING

#define OMCIMIB_MUTEX_TIMER_MAX  1000 /* ms. */
#define RUTCMS_MUTEX_TIMER_MAX   100  /* ms. */
#define OMCIPM_MUTEX_TIMER_MAX   100  /* ms. */

/*
 * Debugging/performance measurement purpose: generate an alert log if the
 * number of OMCI ME instance read accesses in one handleModelPath() cycle
 * exceeds the following alert threshold.
 */
#define OMCIMIB_OBJ_READ_ALERT_THR     0x2000

/* Debugging: number of characters to print per line. */
#define OMCI_PRINT_CHAR_PER_LINE       70

/*
 * OMCI Developer & Lab Debug Feature Flags
 *
 * Disabled by default for field/production builds.
 * Define OMCI_DEV_DEBUG_SUPPORT to enable developer and lab debug tools.
 */
#if defined(OMCI_DEV_DEBUG_SUPPORT)

/* Debugging: unit test code. */
#define OMCI_UNITTEST_SUPPORT

/* Debugging: security/sensitive data. */
#define OMCI_SECDATA_DEBUG

/* Enables raw OMCI message injection over CLI/Web raw modes. */
#define OMCI_RAW_MSG_SUPPORT

/* Enables debug commands to force-set MIB attributes. */
#define OMCI_DEBUG_MIB_SET_SUPPORT

/* Enables debug commands to print/clear MSK. */
#define OMCI_DEBUG_MSK_SUPPORT

/* Enables PSK CLI configuration and cleartext display. */
#define OMCI_DEBUG_PSK_SUPPORT

#endif /* OMCI_DEV_DEBUG_SUPPORT */

/* ------------------------------------------------------------------------ */
/* Customizable data structures.                                            */
/* ------------------------------------------------------------------------ */

typedef struct
{
    /* ANI ports. */
    UINT32 ponAniNumHw;
    OmciInvAniPortInfo aniPortInfo[OMCI_PHY_GPON_PORT_MAX];
    /*
     * Total number of ETH UNI ports to be represented as PPTP ETH UNI
     * or VEIP in the OMCI MIB.
     */
    UINT32 ethUniNumHw;
    /* PPTP_ETH_UNI as VEIP ME id if not INVALID_MEID. */
    UINT16 veipPptpUniMeId;
    OmciInvEthPortInfo ethPortInfo[OMCI_PHY_ETH_PORT_MAX];
    /* POTS ports. */
    UINT32 potsUniNumHw;
    OmciInvPotsPortInfo potsPortInfo[OMCI_PHY_POTS_PORT_MAX];
} OnuInvData;

/*
 * System configuration data used for OMCI stack and default OMCI MIB
 * initialization.
 */
typedef struct
{
    UINT8 macAddr[MAC_ADDR_LEN];
    UBOOL8 srInd;
    OmciOnuSerialNum onuSn;
    OmciXponCfgParams xponCfg;
    OmciPowerMgmt powerMgmt;
    OmciSwImgInfo swInfo[OMCI_SW_IMAGE_NUM_MAX];

    UINT32 brgFwdMask;
    UINT32 altQueueMap;
    UINT32 ethUniNumHw;
    OmciInvEthPortName ethPortInfo[OMCI_PHY_ETH_PORT_MAX];
    UINT32 qosTmOwner;
    UINT32 qidPrioMapScheme;
    OmciLatestRestartReason rebootReason;

    UBOOL8 isvoiceOmciManaged;
    OmciMfgData mfgData;
} OmciInitSysCfg;

/* OMCI endpoint related to a Linux VLAN interface name. */
typedef struct
{
    OmciObjNiType niType;
    OmciPhyInfo_t phyPort;
    /* Additional info. */
    union
    {
        UINT32 aniDevId;
        OmciBrgId uniBrgId;
    };
} OmciIfEndPt;

/* Caller provides buffers for devNameP and vifNameP. */
typedef struct
{
    char *devNameP;
    UINT32 devNameLen;
    char *vifNameP;
    UINT32 vifNameLen;
} OmciAniUniVifNames;


/* ---- Macro API definitions --------------------------------------------- */

#define rutGpon_getVeipId()            OMCI_FIRST_VEIP_MEID
#define isQidValid(_qid)  (_qid != OMCI_QID_NOT_EXIST)

/*
 * Extended VLAN ME rule parsing mode to determine whether an entry is a
 * default rule:
 *  - In loose mode, only check Filter outer/inner priority fields.
 *  - In strict mode, a rule is a default rule if its filtering part exactly
 *    matches the filtering part of one of the ONU-created predefined rules.
 *
 * Check functions using the following API for more details.
 */
#define rutMib_isExtVlanParseModeStrict()  TRUE

/*
 * The range of Extended VLAN ME downstream mode defined in G.988 is [0..8].
 * OMCISDK uses the first 4 bits of a UINT8 variable for Vendor/Operator
 * Specific Features (VOSF). EEEESSSS, where E: extension, S: standard.
 * Note getExtDsMode() does not handle the unmatched discard or inverse
 * codepoints. Refer to functions calling getExtDsMode() for more details.
 */
#define getStdDsMode(_dsMode)   (UINT8)((_dsMode) & 0x0F)
#define getExtDsMode(_dsMode) \
  (((UINT8)(((_dsMode) >> 4) & 0x0F) == OMCI_XVLAN_DOWNSTREAM_INVERSE) ? \
  OMCI_XVLAN_DOWNSTREAM_DISCARD : (UINT8)(((_dsMode) >> 4) & 0x0F))
/* o: omciDsMode, l: localDsMode. */
#define getExtVlanApplyDsMode(_o, _l) \
  (((_l) == (UINT8)OMCI_DONT_CARE) ? (_o) : \
   ((_l) <= 0xF) ? (_l) : \
   ((_o) == 0x0) ? ((_l) & 0xF0) : (_o))


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */


#endif /* _OMCICUST_DEFS_H */
