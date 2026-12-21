/***********************************************************************
 *
 *  Copyright (c) 2008 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2012:proprietary:omcid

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
*      Constants and Macros related to OMCI Performance Monitoring (PM).
*      Definitions are used by omcipm thread and omcisdk library.
*
*****************************************************************************/

#ifndef _OMCI_PM_DEFS_H_
#define _OMCI_PM_DEFS_H_

/* ---- Include Files ----------------------------------------------------- */

#include "omcipm_drv_api.h"
#include "bcm_common_llist.h"
#include "omcicust_defs.h"
#include "omcitest_defs.h"
#include "omcipkt_defs.h"


/* ---- Constants and Types ----------------------------------------------- */

#define BCM_ALARM_BYTE_NUM_MAX  OMCI_PACKET_ALARM_BITMAP_SIZE

#define MSECS_PER_SEC           1000
#define SECS_PER_MINUTE         60

#define MAX_COUNTER_ATTR_NUM    14
#define MAX_THRESHOLD_NUM       MAX_COUNTER_ATTR_NUM
#define MAX_THRESHOLD_VALUE     0xFFFFFFFF
#define MAX_THRESHOLD_VALUE64   (UINT64)0xFFFFFFFFFFFFFFFF
#define EXTPM_GLOBAL_DISABLE    (UINT16)0x4000

#define WAIT_ALARM_TEST_TIME (MSECS_PER_SEC * 1)                  // 1 second
#define WAIT_ALARM_ARC_TIME (MSECS_PER_SEC * 8)                   // 8 second
/*
 * The multicast polling interval must be used as divisor in PM in order to
 * get correct "Current multicast bandwidth" estimation.
 */
#define WAIT_MULTICAST_TIME (MSECS_PER_SEC * 8)                   // 8 second
#define WAIT_GEM_TIME (MSECS_PER_SEC * 15)                        // 15 seconds
#define WAIT_ENET_TIME (MSECS_PER_SEC * 15)                       // 15 seconds
#define WAIT_ANI_TIME (MSECS_PER_SEC * 30)                        // 30 seconds
#define WAIT_GAL_ENET_TIME (MSECS_PER_SEC * SECS_PER_MINUTE * 1)  // 1 minute
#define WAIT_VOIP_TIME (MSECS_PER_SEC * SECS_PER_MINUTE * 1)      // 1 minute
#define WAIT_MOCA_ENET_TIME (MSECS_PER_SEC * 30)                  // 30 seconds
#define WAIT_MOCA_INTF_TIME (MSECS_PER_SEC * SECS_PER_MINUTE * 1) // 1 minute
#define WAIT_IP_HOST_TIME (MSECS_PER_SEC * SECS_PER_MINUTE * 1)   // 1 minute
#define WAIT_TEST_TIME (MSECS_PER_SEC * 1)                        // 1 second
#define WAIT_15_MIN (MSECS_PER_SEC * SECS_PER_MINUTE * 15)        // 15 minutes
#define WAIT_MAC_BRIDGE_TIME (MSECS_PER_SEC * SECS_PER_MINUTE * 1)// 1 minute

#define MOCA_PORT_MAX       OMCI_PHY_MOCA_PORT_MAX
#define GPON_PORT_MAX       CONFIG_BCM_MAX_GEM_PORTS
#define ETHERNET_PORT_MAX   OMCI_PHY_ETH_PORT_MAX
#define VOIP_PORT_MAX       OMCI_PHY_POTS_PORT_MAX

#define INVALID_PHY_PORT    0xFFFF

#define INVALID_OBJ_ID      0x80000000

#define PM_OBJTYPE_ANY      0xFFFF

#define MULTICAST_ENET_ID   0
#define MULTICAST_MOCA_ID   1
#define MULTICAST_VEIP_ID   2


/* PM definitions. */

typedef struct
{
    UINT8 state;
    UINT8 classID;
    UINT16 portID;
} BCM_OMCI_PM_DEBUG, *PBCM_OMCI_PM_DEBUG;

typedef struct
{
    UINT16 objType;
    UINT16 objID;
    UINT16 portID;
    UINT16 thresholdID;
    UINT8  interval_End;
    UINT8  tpType;
    UINT16 parentMeClass;
    UINT16 parentMeInstance;
    UINT16 accumulationDisable;
    UINT16 tcaDisable;
    UINT16 controlFields;
    UINT16 tci;
    /* To facilitate the integration with lower layer drivers. */
    UINT64 handle;
} BCM_OMCI_PM, *PBCM_OMCI_PM;

typedef enum
{
    OMCIPM_COUNTER_TYPE_A = 0,
    OMCIPM_COUNTER_TYPE_B,
    OMCIPM_COUNTER_TYPE_BASE,
    OMCIPM_COUNTER_TYPE_MAX
} BCM_OMCIPM_COUNTER_TYPE;

typedef struct
{
    BCM_COMMON_DECLARE_LL_ENTRY();
    UINT16 oid;
    UINT16 meId;
    UINT8 adminState;
} OMCIPM_ADMIN_ENTRY, *POMCIPM_ADMIN_ENTRY;

typedef struct
{
    BCM_COMMON_DECLARE_LL_ENTRY();
    BCM_OMCI_PM omcipm;
    UINT8 reportedAlarmBits[BCM_ALARM_BYTE_NUM_MAX];
    /* TRUE: base stats has been initialized. */
    UINT8 initBaseFlag;
    /* PM counters debug flag. */
    UINT8 debugFlag;
    /* PM stats data. */
    void *pm[OMCIPM_COUNTER_TYPE_MAX];
} BCM_OMCIPM_ENTRY, *PBCM_OMCIPM_ENTRY;

/* Common header for both 32-bit and 64-bit entries. */
#define DECLARE_OMCIPM_THRENTRY_HDR \
    BCM_COMMON_DECLARE_LL_ENTRY(); \
    UINT16 objectType; \
    UINT16 objectID;

typedef struct
{
    DECLARE_OMCIPM_THRENTRY_HDR
} OMCIPM_THRENTRY_HDR, *POMCIPM_THRENTRY_HDR;

typedef struct
{
    DECLARE_OMCIPM_THRENTRY_HDR
    UINT32 thresholdValue1;
    UINT32 thresholdValue2;
    UINT32 thresholdValue3;
    UINT32 thresholdValue4;
    UINT32 thresholdValue5;
    UINT32 thresholdValue6;
    UINT32 thresholdValue7;
    UINT32 thresholdValue8;
    UINT32 thresholdValue9;
    UINT32 thresholdValue10;
    UINT32 thresholdValue11;
    UINT32 thresholdValue12;
    UINT32 thresholdValue13;
    UINT32 thresholdValue14;
} BCM_OMCIPM_THRESHOLD_ENTRY, *PBCM_OMCIPM_THRESHOLD_ENTRY;

/* Must have the same size as BCM_OMCIPM_THRESHOLD_ENTRY. */
typedef struct
{
    DECLARE_OMCIPM_THRENTRY_HDR
    UINT32 thresholdValue[MAX_THRESHOLD_NUM];
} BCM_OMCIPM_THRESHOLD_ARRAY, *PBCM_OMCIPM_THRESHOLD_ARRAY;

typedef struct
{
    DECLARE_OMCIPM_THRENTRY_HDR
    UINT64 thresholdValue1;
    UINT64 thresholdValue2;
    UINT64 thresholdValue3;
    UINT64 thresholdValue4;
    UINT64 thresholdValue5;
    UINT64 thresholdValue6;
    UINT64 thresholdValue7;
    UINT64 thresholdValue8;
    UINT64 thresholdValue9;
    UINT64 thresholdValue10;
    UINT64 thresholdValue11;
    UINT64 thresholdValue12;
    UINT64 thresholdValue13;
    UINT64 thresholdValue14;
} BCM_OMCIPM_THRESHOLD_ENTRY64, *PBCM_OMCIPM_THRESHOLD_ENTRY64;

typedef struct
{
    DECLARE_OMCIPM_THRENTRY_HDR
    UINT64 thresholdValue[MAX_THRESHOLD_NUM];
} BCM_OMCIPM_THRESHOLD_ARRAY64, *PBCM_OMCIPM_THRESHOLD_ARRAY64;

typedef struct
{
    UINT64 receivedPayloadBytes_64;
    UINT64 transmittedPayloadBytes_64;
    UINT32 transmittedGEMFrames;
    UINT32 receivedGEMFrames;
    UINT32 receivedPayloadBytes_32;
    UINT32 transmittedPayloadBytes_32;
} BCM_OMCI_PM_GEM_PORT_COUNTER_64, *PBCM_OMCI_PM_GEM_PORT_COUNTER_64;

/* Alarm definitions. */

#define INIT_ALARM_SEQ_VALUE 1

// NOTE Alarm number start at 0.
// AniG Alarms
#define BCM_ALARM_ID_ANIG_LO_RX_OPTICAL_PWR     (0)
#define BCM_ALARM_ID_ANIG_HI_RX_OPTICAL_PWR     (1)
#define BCM_ALARM_ID_ANIG_SF_VAL                (2)
#define BCM_ALARM_ID_ANIG_SD_VAL                (3)
#define BCM_ALARM_ID_ANIG_LO_TX_OPTICAL_PWR     (4)
#define BCM_ALARM_ID_ANIG_HI_TX_OPTICAL_PWR     (5)
#define BCM_ALARM_ID_ANIG_LASER_BIAS_CURRENT    (6)

// Ethernet UNI Alarm
#define BCM_ALARM_ID_LOS_VAL                    (0)

// OntG Alarms
#define BCM_ALARM_ID_ONTG_POWERING_VAL          (1)
#define BCM_ALARM_ID_ONTG_BATTERY_MISSING_VAL   (2)
#define BCM_ALARM_ID_ONTG_BATTERY_FAILURE_VAL   (3)
#define BCM_ALARM_ID_ONTG_BATTERY_LOW_VAL       (4)

#define ARC_DISABLE_STR                         "0"
#define ARC_ENSABLE_STR                         "1"

// NOTE: Change this value to allow an alarm declaration soak time in seconds
// (G.988 Clause 7.2 recommends 2.5 +/- 0.5 seconds)
#define BCM_SOAK_DECLARE_SECS   0
// NOTE: Change this value to allow an alarm retire soak time in seconds
// (G.988 Clause 7.2 recommends 10.5 +/- 0.5 seconds)
#define BCM_SOAK_RETIRE_SECS    0

#define ARC_INTERVAL_INDEF      255

// AniG
#define DEFAULT_RX_THRESHOLD_VAL_NP (0xFF)
#define DEFAULT_TX_THRESHOLD_VAL_NP (0x81)

enum
{
    ALARM_SOAK_GPON_SF = 0,
    ALARM_SOAK_GPON_SD,
    ALARM_SOAK_ANIG_LO_RX_PWR,
    ALARM_SOAK_ANIG_HI_RX_PWR,
    ALARM_SOAK_ANIG_LO_TX_PWR,
    ALARM_SOAK_ANIG_HI_TX_PWR,
    ALARM_SOAK_ENET_LOS_PORT0,
    ALARM_SOAK_ENET_LOS_PORT1,
    ALARM_SOAK_ENET_LOS_PORT2,
    ALARM_SOAK_ENET_LOS_PORT3,
    ALARM_SOAK_ENET_LOS_PORT4,
    ALARM_SOAK_ENET_LOS_PORT5,
    ALARM_SOAK_ENET_LOS_PORT6,
    ALARM_SOAK_ENET_LOS_PORT7,
    ALARM_SOAK_ONTG_POWERING,
    ALARM_SOAK_ONTG_BATTERY_MISSING,
    ALARM_SOAK_ONTG_BATTERY_FAILURE,
    ALARM_SOAK_ONTG_BATTERY_LOW,
    MAX_ALARM_SOAK_LIST
};

typedef enum
{
    ALARM_FREQ_1_SEC = 0,
    ALARM_FREQ_2_SEC,
    ALARM_FREQ_4_SEC,
    ALARM_FREQ_8_SEC,
    MAX_ALARM_LIST
} ALARM_TIMER_FREQ;

typedef enum
{
    ALARM_SOAK_IDLE = 0,
    ALARM_SOAK_ACTIVE,
    ALARM_SOAK_DECLARE,
    ALARM_SOAK_RETIRE
} ALARM_SOAK_TYPE;

typedef enum
{
    ALARM_POLL_TIMER_ENET = 0,
    ALARM_POLL_TIMER_ANI_G,
    ALARM_POLL_TIMER_ARC,
    ALARM_POLL_TIMER_BMU,
    ALARM_POLL_TIMER_MAX
} ALARM_TIMER_TYPE;

typedef struct
{
    UBOOL8 updtPending;
    UINT32 rxPower;
    UINT32 txPower;
} AniGOpticalParms_t;

typedef struct
{
    UBOOL8 initFlag;
    int linkState;
    UINT8 lineSpeed;
    UINT8 lineDuplex;
    UINT16 objectID;
    UBOOL8 updtPending;
} BCM_OMCIPM_LINE_SENSE_REC;

typedef void (*ALARM_CB_FUNC)(void);
typedef UINT8 (*ARC_CB_FUNC)(UINT32 cbParam);

typedef struct
{
    UINT16 objectType;
    UINT16 objectID;
} BCM_OMCIPM_OBJ, *PBCM_OMCIPM_OBJ;

typedef struct
{
    BCM_COMMON_DECLARE_LL_ENTRY();
    UINT16 objectType;
    UINT16 objectID;
    UINT16 arcInterval;
    UBOOL8 delPending;
    time_t expireTime;
    ARC_CB_FUNC cbFunction;
} BCM_OMCIPM_ARC_ENTRY, *PBCM_OMCIPM_ARC_ENTRY;

typedef struct
{
    BCM_COMMON_DECLARE_LL_ENTRY();
    UINT16 objectType;
    UINT16 objectID;
    UINT8 alarmBitmap[BCM_ALARM_BYTE_NUM_MAX];
} BCM_OMCIPM_ALARM_ENTRY, *PBCM_OMCIPM_ALARM_ENTRY;

typedef struct
{
    BCM_COMMON_DECLARE_LL_ENTRY();
    ALARM_TIMER_TYPE timerType;
    ALARM_CB_FUNC cbFunction;
} BCM_OMCIPM_ALARM_TIMER_ENTRY, *PBCM_OMCIPM_ALARM_TIMER_ENTRY;

typedef struct
{
    UINT16 objectType;
    UINT16 objectID;
    time_t soakStartTime;
    UINT8 soakState;
} BCM_ALARM_SOAK_REC, *PBCM_ALARM_SOAK_REC;

typedef struct
{
    UBOOL8 created;
} OmciPmVeipData;

typedef struct
{
    OmciPmVeipData veipData;
} OmciPmRuntimeData;

/* PM module initialization control block. */
typedef struct OmciPmInitCtrl
{
    OnuInvData onuInvData;

    /* OMCI tracing utility. */
    void (*traceCb)(OmciDebugModule module, const char *subModuleNameP,
      const char *funcNameP, const char *formatP, ...);

    /* Send Alarm. */
    void (*sendOmciAlarmCb)(UINT16 oid, UINT16 meId, UINT8 alarmBitmap[]);
    /* Send AVC. */
    void (*sendOmciAvcCb)(UINT16 oid, UINT16 meId, UINT8 attrNum, va_list ap);
    /* Send Test Result. */
    void (*sendOmciTestResultCb)(UINT16 oid, UINT16 meId,
      UINT16 tcId, OmciTestResultType type, void *testResultP);
    /* Send IPC message. */
    int (*sendSimpleIpcCb)(UINT32 msgId);
    /* Set ARC attribute value of the given OMCI object in the OMCI MIB. */
    UBOOL8 (*setArcByOidMeIdCb)(UINT16 oid, UINT16 meId, UBOOL8 arcMode);
    /* Set GEM port encryption state in the OMCI MIB. */
    CmsRet (*setGemEncryptionStateCb)(UINT32 portId, UINT32 state);
    /* Update OMCI object read-only status attributes in the OMCI MIB . */
    CmsRet (*updateOmciObjStatusCb)(void *objP);
    /* Get an OMCI object from the OMCI MIB. */
    UBOOL8 (*getOmciObjCb)(UINT16 oid, UINT16 meId, void **objPP);
    /* Get physical port index of the OMCI object. */
    CmsRet (*getPhyPortIndexFromMeIdCb)(UINT16 oid, UINT16 meId,
      UINT32 *portIdxP, UINT8 *tpTypeP);
} OmciPmInitCtrl;

/* User defined get counter API. */
typedef BCM_OMCI_PM_STATUS (*PM_GET_COUNTER)(BCM_OMCI_PM *omcipmP,
  void *counters);


/* ---- Macro API definitions --------------------------------------------- */

#define pmPrintf omciPrintf

#define getExtPmThrId(cb) \
  (UINT16)(((UINT16)((const UINT8 *)(cb))[0] << 8) | \
           (UINT16)((const UINT8 *)(cb))[1])
#define getExtPmParentMeClass(cb) \
  (UINT16)(((UINT16)((const UINT8 *)(cb))[2] << 8) | \
           (UINT16)((const UINT8 *)(cb))[3])
#define getExtPmParentMeInst(cb) \
  (UINT16)(((UINT16)((const UINT8 *)(cb))[4] << 8) | \
           (UINT16)((const UINT8 *)(cb))[5])
#define getExtPmAccumDisable(cb) \
  (UINT16)(((UINT16)((const UINT8 *)(cb))[6] << 8) | \
           (UINT16)((const UINT8 *)(cb))[7])
#define getExtPmTcaDisable(cb) \
  (UINT16)(((UINT16)((const UINT8 *)(cb))[8] << 8) | \
           (UINT16)((const UINT8 *)(cb))[9])
#define getExtPmCtlFields(cb) \
  (UINT16)(((UINT16)((const UINT8 *)(cb))[10] << 8) | \
           (UINT16)((const UINT8 *)(cb))[11])
#define getExtPmTci(cb) \
  (UINT16)(((UINT16)((const UINT8 *)(cb))[12] << 8) | \
           (UINT16)((const UINT8 *)(cb))[13])

/* Bit 1: continuous accumulation field. */
#define isExtPmContAccum(cf)        (((cf) & 0x1U) ? TRUE : FALSE)
/* Bit 2: direction. */
#define isExtPmDsDir(cf)            (((cf) & 0x2U) ? TRUE : FALSE)
/* Bit 15: pbit. */
#define isExtPmFilterPbit(cf)       (((cf) & 0x4000U) ? TRUE : FALSE)
/* Bit 16: vid. */
#define isExtPmFilterVid(cf)        (((cf) & 0x8000U) ? TRUE : FALSE)
#define isExtPmFilterSet(cf)        (((cf) & 0xC000U) ? TRUE : FALSE)

/*
 * Check whether Lower layer (pm_drv) filter is neeed. ExtPm on GEM requires
 * the LL filter for multicast frames, even if ExtPmFilter not set.
 */
#define isLLExtPmFilterNeeded(_cf, _tpType) \
  ((isExtPmFilterSet(_cf) == TRUE) || \
  ((((_tpType) == OMCI_BP_TP_GEM_INTERWORKING) || \
  ((_tpType) == OMCI_BP_TP_MCAST_GEM_INTERWORKING)) && \
   (isLLExtPmFilterSupported() == TRUE)))

#define initExtPmEthFrameFilters(ff) \
do { \
    (ff).vid = (UINT16)OMCI_DONT_CARE; \
    (ff).pbit = (UINT8)OMCI_DONT_CARE; \
} while (0)

#define setExtPmEthFrameFilters(cf, tcif, ff) \
do { \
    (ff).vid = \
      isExtPmFilterVid(cf) ? ((tcif) & 0xFFFU) : (UINT16)OMCI_DONT_CARE; \
    (ff).pbit = \
      isExtPmFilterPbit(cf) ? (((tcif) >> 13) & 0x7U) : (UINT8)OMCI_DONT_CARE; \
} while (0)

#define setExtPmCtlData(_ctl, _pmP) \
do { \
    memset(&(_ctl), 0, sizeof(_ctl)); \
    if (((_pmP)->tpType == OMCI_BP_TP_PPTP_ETH) || \
      ((_pmP)->tpType == OMCI_BP_TP_VEIP)) \
    { \
        (_ctl).portType = OMCI_PM_ETHFRAME_PORTTYPE_UNI; \
        if ((_pmP)->portID != PORT_VEIP) \
        { \
            omci_pm_getPptpUniIfName((_pmP)->portID, (_ctl).ifName, \
              sizeof((_ctl).ifName)); \
        } \
        else \
        { \
            (_ctl).ifName[0] = '\0'; \
        } \
    } \
    else if (((_pmP)->tpType == OMCI_BP_TP_GEM_INTERWORKING) || \
      ((_pmP)->tpType == OMCI_BP_TP_MCAST_GEM_INTERWORKING)) \
    { \
        (_ctl).portType = OMCI_PM_ETHFRAME_PORTTYPE_GEM; \
        snprintf((_ctl).ifName, sizeof((_ctl).ifName), "%s", GPON_DEF_IFNAME); \
    } \
    else \
    { \
        omciLog_error("Unsupported tpType: %d", (_pmP)->tpType); \
    } \
 \
    (_ctl).handle = &((_pmP)->handle); \
    (_ctl).physPortId = (_pmP)->portID; \
    (_ctl).isDs = isExtPmDsDir((_pmP)->controlFields); \
    setExtPmEthFrameFilters((_pmP)->controlFields, (_pmP)->tci, \
      (_ctl).filters); \
} while (0)

/* Alarm bitmap array operations. Alarm number 0 starts from byte 0 MSB. */
#define initAlarmBits(m)            memset((m), 0x0, BCM_ALARM_BYTE_NUM_MAX)
#define setAlarmBit(m, k) \
  do { \
      UINT32 _k = (UINT32)(k); \
      UINT8 *_m = (UINT8 *)(m); \
      if (_k < (BCM_ALARM_BYTE_NUM_MAX * 8U)) \
      { \
          _m[_k / 8U] |= (UINT8)(1U << (7U - (_k % 8U))); \
      } \
  } while (0)
#define clearAlarmBit(m, k) \
  do { \
      UINT32 _k = (UINT32)(k); \
      UINT8 *_m = (UINT8 *)(m); \
      if (_k < (BCM_ALARM_BYTE_NUM_MAX * 8U)) \
      { \
          _m[_k / 8U] &= (UINT8)~(1U << (7U - (_k % 8U))); \
      } \
  } while (0)
#define testAlarmBit(m, k) \
  (((UINT32)(k) < (BCM_ALARM_BYTE_NUM_MAX * 8U)) ? \
    (((((const UINT8 *)(m))[(UINT32)(k) / 8U] & \
       (UINT8)(1U << (7U - ((UINT32)(k) % 8U)))) != 0U) ? TRUE : FALSE) : \
    FALSE)
#define copyAlarmBits(md, ms) \
  (void)memcpy_s((md), BCM_ALARM_BYTE_NUM_MAX, (ms), BCM_ALARM_BYTE_NUM_MAX)

/* TCA only uses first two bytes of the alarm bitmap array. */
#define getTcaAlarmBits(m) \
  (UINT16)(((UINT16)((const UINT8 *)(m))[0] << 8) | \
           (UINT16)((const UINT8 *)(m))[1])
#define setTcaAlarmBits(m, t) \
  do { \
      UINT8 *_m = (UINT8 *)(m); \
      UINT16 _t = (UINT16)(t); \
      _m[0] |= (UINT8)((_t >> 8) & 0xFFU); \
      _m[1] |= (UINT8)(_t & 0xFFU); \
  } while (0)
#define clearTcaAlarmBits(m) \
  do { \
      UINT8 *_m = (UINT8 *)(m); \
      _m[0] = 0; \
      _m[1] = 0; \
  } while (0)

#define getThrVal(is64, p, n) \
  (((UINT32)(n) >= 1U && (UINT32)(n) <= (UINT32)MAX_THRESHOLD_NUM) ? \
    (((is64) == TRUE) ? \
      (((const BCM_OMCIPM_THRESHOLD_ARRAY64 *)(p))-> \
        thresholdValue[(UINT32)(n) - 1U]) : \
      (UINT64)(((const BCM_OMCIPM_THRESHOLD_ARRAY *)(p))-> \
        thresholdValue[(UINT32)(n) - 1U])) : \
    0ULL)

#define isExtPmType(oid) \
  (((oid) == MDMOID_ETHERNET_FRAME_EXTENDED_PM) || \
  ((oid) == MDMOID_ETHERNET_FRAME_EXTENDED_PM64_BIT))

#define getThrEntrySize(oid) \
  (((oid) == MDMOID_THRESHOLD_DATA64_BIT) ? \
   sizeof(BCM_OMCIPM_THRESHOLD_ENTRY64) : sizeof(BCM_OMCIPM_THRESHOLD_ENTRY))

/* Check continuous accumulation. */
#define getExtPmInterval(_e, _c) \
  ((isExtPmContAccum((_e)->omcipm.controlFields) == TRUE) ?  0 : (_c))


/* ---- Function Prototypes ----------------------------------------------- */


#endif /* _OMCI_PM_DEFS_H_ */
