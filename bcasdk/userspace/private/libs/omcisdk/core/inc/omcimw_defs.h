/***********************************************************************
 *
 *  Copyright (c) 2022 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:omcid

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
*      Header file for OMCISDK MiddleWare definitions.
*
*****************************************************************************/

#ifndef _OMCIMW_DEFS_H
#define _OMCIMW_DEFS_H


/* ---- Include Files ----------------------------------------------------- */

#include "omcicmn_defs.h"
#include "omcicust_defs.h"
#include "omci_msg.h"
#include "omciobj_defs.h"
#include "omci_objutil.h"
#include "omcivoice_defs.h"
#include "omci_dm_res.h"
#include "omciflow_defs.h"
#include "rut_mib_l2svc.h"


/* ---- Constants and Types ----------------------------------------------- */

typedef enum
{
    MW_INIT_PHASE_0 = 0,
    MW_INIT_PHASE_1,
    MW_INIT_PHASE_2
} OmciMwInitPhase;

typedef enum
{
    MW_UPDATE_PHASE_0 = 0,
    MW_UPDATE_PHASE_1
} OmciMwUpdatePhase;

typedef struct
{
    /* Callback functions. */
    void (*deleteOmciMib)(void);
    CmsRet (*extractPathFlows)(UINT16 inputTpid, UINT16 outputTpid,
      UINT8 vlanDsMode, UBOOL8 mapperDsMode, OmciExtVlanTagOper_t *tagRuleP,
      UINT8 fwdOper, OmciVlanTciFilter_t *vlanTciP, UINT8 mapperPbits,
      OmciPathFlow_t *pathFlowUsP, OmciPathFlow_t *pathFlowDsP);
} OmicMwInitCfg;

typedef struct
{
    OmciGenObject *objP;
    OmciGenObject *currObjP;
    void *attrExecFlagsP;
    void *attrFailFlagsP;
} OmciMwObjInfo;

typedef struct
{
    OmciObjectAction action;
    CommonTableObject *entryP;
} OmciMwTableObjInfo;

typedef struct
{
    OmciSysConf **omciConfPP;
    OmciInitSysCfg miscSysCfg;
} OmciOnuInitSysCfgContext;

typedef struct
{
    union
    {
        void *linkedObjP;
        void *paramP;
        UINT32 counter32;
        UINT64 counter64;
    };
} OmciGenGetContext;

typedef struct
{
    /* In some cases, a mwLL service API may be invoked twice. */
    OmciMwUpdatePhase updatePhase;
    union
    {
        void *currObjP;
        void *linkedObjP;
        void *paramP;
    };
} OmciGenUpdateContext;

typedef struct
{
    UBOOL8 curPonLinkUp;
    UBOOL8 newPonLinkUp;
} OmciAniGLinkStatusContext;

/*
 * Shared by physical PPTP ETH UNI, true VEIP, and PPTP_ETH_UNI as VEIP.
 * The isUniVeip() macro distinguishes the two cases at the point of use.
 */
typedef struct
{
    OmciAdminState adminState;
    OmciAdminState relatedAdminState;
} OmciPptpEthUniUpdateContext;

typedef struct
{
    OmciAdminState adminState;
    OmciAdminState relatedAdminState;
} OmciPptpPotsUniUpdateContext;

/* Traffic descriptor ME. */
typedef struct
{
    /* Input. */
    MacBridgePortConfigDataObject *mbpcdObjP;
    TrafficDescriptorObject *tdObjP;
    OmciFLowDirection dir;
    UBOOL8 reset;
} OmciTdUpdateContext;

typedef struct
{
    MacBridgeServiceProfileObject *mbspObjP;
    MacBridgePortConfigDataObject *bpcdObjP;
    UBOOL8 reset;
} OmciMacBrgUpdateContext;

typedef struct
{
    MacBridgeServiceProfileObject *mbspObjP;
    MacBridgePortConfigDataObject *bpcdObjP;
    UINT8 *bufP;
    UINT32 bufLen;
} OmciMacBrgGetContext;

typedef struct
{
    TContObject *tcontObjP;
    GemPortType_t gemPortType;
    UINT16 usPQId;
    UINT16 dsPQId;
} OmciGemPortUpdateContext;

typedef struct
{
    GemPortNetworkCtpObject *gemCtpObjP;
    UINT16 dsPQId;
} OmciMBcastGemPortUpdateContext;

typedef struct
{
    OmciMwUpdatePhase updatePhase;
    UBOOL8 isMcast;

    /* mwLL scratchpad, not used by mwHL. */
    UBOOL8 foundBrg;
    OmciBrgInfoList brgList;
} OmciGemPortDeleteContext;

typedef struct
{
    TContObject *tcontObjP;
    GemPortNetworkCtpObject *gemCtpObjP;
    GemPortType_t gemPortType;
} OmciTcontUpdateContext;

/*
 * qid - unique qid within the T-CONT.
 * pqObjP - pointer to priority queue object. Set in a utility API.
 * tcontObjP - pointer to T-CONT object.
 * tsObjP - pointer to traffic scheduler object. When it is NULL,
 *   the traffic scheduler information is not available.
 * tdObjP - pointer to traffic descriptor object. When it is NULL,
 *   the traffic descriptor information is not available.
 * tdUpdatedB - TD update flag, set to false when the information
 *   is not available.
 * isComplexTs - whether it is a complex (other than SP or WRR)
 *   scheduling.
 * tmPolicy - OMCI scheduling policy.
 * numQueues - default number of queues to be created.
 */
typedef struct
{
    UINT16 qid;
    UBOOL8 isDirDs;
    PriorityQueueObject *pqObjP;
    UBOOL8 createQFlag;

    /* Upstream only. */
    struct
    {
        TContObject *tcontObjP;
        TrafficSchedulerObject *tsObjP;
        TrafficDescriptorObject *tdObjP;
        UBOOL8 tdUpdatedB;
        UBOOL8 isComplexTs;
        UINT32 tmPolicy;
        int numQueues;
    } us;
} OmciPQUpdateContext;

typedef struct
{
    UINT16 qid;
    UINT16 tcontMeId;
} OmciUsPQDeleteContext;

typedef struct
{
    MulticastSubscriberConfigInfoObject *msciObjP;
    MulticastOperationsProfileObject *mopObjP;
    UBOOL8 reset;
} OmciMcastCfgUpdateContext;

typedef struct
{
    CommonTableObject *aclEntryP;
    UINT16 mopMeId;
    OmciBrgId brgId;
} OmciMcastAclEntryUpdateContext;

/* Enhanced security control ME. */
typedef struct
{
    OmciObjectAction bcastKeyAction;
    void *bcastKeyObjP;
    void *mskP;
} OmciEscUpdateContext;

typedef struct
{
    OmciObjectAction action;
    OmciAdminState relatedAdminState;
    GemPortNetworkCtpObject *gemCtpObjP;
    OmciGemServicesInfo_t *servicesInfoP;
    UINT32 newSvcFlowNum;
} OmciVeipRgUpdateContext;

typedef enum
{
    IPHCACT_NONE,
    IPHCACT_STARTDHCPV4,
    IPHCACT_STOPDHCPV4,
    IPHCACT_ACTHOSTV4,
    IPHCACT_DEACTHOSTV4,
    IPHCACT_STARTDHCPV6,
    IPHCACT_STOPDHCPV6,
    IPHCACT_ACTHOSTV6,
    IPHCACT_DEACTHOSTV6,
    IPHCACT_MAX
} OmciIpHostAction;

typedef struct
{
    OmciIpHostAction action;
    IpHostConfigDataObject *ipHostP;
    OmciDmIpHostPrivateData *bcmIpHostP;
    SINT32 newDhcpcPid;         /* Returned output. */
    SINT32 currDhcpcPid;
} OmciIpv4HostUpdateContext;

typedef struct
{
    OmciIpHostAction action;
    Ipv6HostConfigDataObject *ipv6HostP;
    OmciDmIpv6HostPrivateData *bcmIpv6HostP;
    SINT32 newDhcpcPid;         /* Returned output. */
    SINT32 currDhcpcPid;
} OmciIpv6HostUpdateContext;

/* TCP/UDP rules on IP host. */
typedef struct
{
    IpHostConfigDataObject *ipHostP;
    OmciDmIpHostPrivateData *bcmIpHostP;
    TcpUdpConfigDataObject *tcpUdpObjP;
    UBOOL8 isAdd;
} OmciTcpUdpUpdateContext;

typedef struct
{
    OmciObjKey linkedMe;
    Tr069ManagementServerObject *tr069ObjP;
    NetworkAddressObject *netAddrObjP;
    AuthenticationSecurityMethodObject *authObjP;
    char *acsP;
} OmciAcsNetAddrUpdateContext;

typedef struct
{
    NetworkDialPlanTableObject *dialPlanObjP;
    UINT8 digitMap[MAX_DIAL_PLAN_STR_SIZE];
} OmciDialPlanUpdateContext;

typedef struct
{
    UINT16 lineIdx;
    SipAgentConfigDataObject *sipAgentObjP;
    char dns1[OMCI_IPADDR_STR_LEN];
    char dns2[OMCI_IPADDR_STR_LEN];
    char *hostPartUriP;
    char *proxyServerAddressP;
    char *outboundProxyAddressP;
    char *sipRegistrarP;
    IpHostConfigDataObject *ipHostObjP;
} OmciSipAgentConfigDataUpdateContext;

typedef struct
{
    UINT16 lineIdx;
    VoiceServiceProfileObject *voiceServiceObjP;
    VoIpMediaProfileObject *mediaProfileObjP;
    RtpProfileDataObject *rtpObjP;
} OmciVoIpMediaProfileUpdateContext;

typedef struct
{
    UINT16 lineIdx;
    char *userPartAorP;
    SipUserDataObject *sipUserObjP;
    VoIpAppServiceProfileObject *vaspObjP;
    AuthenticationSecurityMethodObject *authObjP;
    SipAgentConfigDataObject *sipAgentObjP;
    NetworkAddressObject *netAddrObjP;
    TcpUdpConfigDataObject *tcpUdpObjP;

    OmciDialPlanUpdateContext dialPlanCtx;
} OmciSipUserDataUpdateContext;

/* Make sure lineIdx is the firt parameter. */
typedef struct
{
    UINT16 lineIdx;
    void *objP;
    void *paramP;
} OmciVoiceGenUpdateContext;

/* Partial default OMCI MIB content. */
typedef struct
{
    OnuGObject *onuGObjP;
    Onu2GObject *onu2GObjP;
    AniGObject *aniGObjP;
    /* ethUniObjP can be either PptpEthernetUni or Veip. */
    void *ethUniObjP;
    SoftwareImageObject *swImgObjP[OMCI_SW_IMAGE_NUM_MAX];
} OmciDfltMibDataContext;


/* ---- Macro API definitions --------------------------------------------- */

#define initIObjInfo(_info, _no, _co, _ef, _ff) \
do { \
    (_info).objP = (OmciGenObject*)(_no); \
    (_info).currObjP = (OmciGenObject*)(_co); \
    (_info).attrExecFlagsP = (void*)(_ef); \
    (_info).attrFailFlagsP = (void*)(_ff); \
} while (0)

#define initITableObjInfo(_info, _a, _to) \
do { \
    (_info).action = (_a); \
    (_info).entryP = (CommonTableObject*)(_to); \
} while (0)

#define cmpIntAttrSetExecFlag(_ef, _no, _co, _a) \
do { \
    if ((_no)->_a != (_co)->_a) \
    { \
        (_ef)._a = 1; \
    } \
} while (0)

#define cmpStrAttrSetExecFlag(_ef, _no, _co, _a) \
do { \
    if (isHexStrParamEqual((_no)->_a, (_co)->_a) != TRUE) \
    { \
        (_ef)._a = 1; \
    } \
} while (0)

/*
 * Flag an error for an attribute set operation that is valid from the
 * OMCI data model perspective, but not supported by the implementation,
 * therefore is not executed. In many cases, a real OLT implementation
 * never sets such attribute, but the ONU OMCI implementation still chooses
 * to enforce the validation to ensure the OMCI MIB and the actual lower
 * layer configuration are consistent, in case such operation occurs.
 */
#define cmpIntAttrSetUnSupFlag(_ff, _no, _co, _a) \
do { \
    if ((_no)->_a != (_co)->_a) \
    { \
        (_ff)._a = 1; \
        omciLog_error("Set operation on %s not supported", #_a); \
    } \
} while (0)

#define setExecAttrFlag(_f, _a) \
do { \
    (_f)._a = 1; \
} while (0)

#define getAttrFlagVal(_f) ((_f)._anyData)

#define isAnyExecAttrFlagSet(_f) (((_f)._anyData != 0) ? TRUE : FALSE)
#define isAnyFailAttrFlagSet(_f) (((_f)._anyData != 0) ? TRUE : FALSE)

/*
 * Definitions related to attribute execution result operations.
 *
 * For getRetFromAttrFailFlags(), there are several cases from MWHL/MWLL:
 * - Return success.
 * - Return error, AttrFailFlag is set to indicate failed attributes.
 * - Return error, AttrFailFlag is not set (either not needed or
 *   not possible).
 *
 * setAttrFailFlagOnErrMsg() may be used in a Create/Set/Get callback
 * function and when a particular ME attribute is updated.
 */
#define getRetFromAttrFailFlags(_ret, _flag) \
  (((_flag)._anyData == 0) ? (_ret) : BCMRET_INVALID_PARAM_VALUE)
#define setAttrFailFlagOnErrMsg(_flag, _attr, _ret, _meId, _msg) \
do { \
    BcmRet _fRet = (BcmRet)(_ret); \
    if ((_msg) != NULL) \
    { \
        omciLogMeIdMsgOnErr((_msg), (_meId), (_fRet)); \
    } \
 \
    if ((_flag) != NULL) \
    { \
        if (_fRet != BCMRET_SUCCESS) \
        { \
            (_flag)->_attr = OMCI_ATTR_FAILED; \
        } \
    } \
} while (0)

#define omciMwRetOnInvalidArg(_arg) \
do { \
    if ((_arg) == NULL) \
    { \
        omciLog_error("Invalid input, %s is NULL", (#_arg)); \
        return BCMRET_INVALID_ARGUMENTS; \
    } \
} while (0)

#define omciMwHLTrace(fmt, arg...) \
    do { \
        omciTrace(OMCI_DEBUG_MODULE_HANDLER, "mwhl", __FUNCTION__, fmt, ##arg); \
    } while (0)

#define omciMwLLTrace(fmt, arg...) \
    do { \
        omciTrace(OMCI_DEBUG_MODULE_HANDLER, "mwll", __FUNCTION__, fmt, ##arg); \
    } while (0)


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */


#endif /* _OMCIMW_DEFS_H */
