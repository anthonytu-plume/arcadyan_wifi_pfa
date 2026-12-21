/*
#
#  Copyright 2012, Broadcom Corporation
#
# <:label-BRCM:2012:proprietary:standard
# 
#  This program is the proprietary software of Broadcom and/or its
#  licensors, and may only be used, duplicated, modified or distributed pursuant
#  to the terms and conditions of a separate, written license agreement executed
#  between you and Broadcom (an "Authorized License").  Except as set forth in
#  an Authorized License, Broadcom grants no license (express or implied), right
#  to use, or waiver of any kind with respect to the Software, and Broadcom
#  expressly reserves all rights in and to the Software and all intellectual
#  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
#  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
#  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
# 
#  Except as expressly set forth in the Authorized License,
# 
#  1. This program, including its structure, sequence and organization,
#     constitutes the valuable trade secrets of Broadcom, and you shall use
#     all reasonable efforts to protect the confidentiality thereof, and to
#     use this information only in connection with your use of Broadcom
#     integrated circuit products.
# 
#  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
#     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
#     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
#     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
#     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
#     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
#     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
#     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
#     PERFORMANCE OF THE SOFTWARE.
# 
#  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
#     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
#     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
#     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
#     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
#     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
#     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
#     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
#     LIMITED REMEDY.
# :>
*/

#ifndef _SSK_H_
#define _SSK_H_

/*!\file ssk.h
 * \brief Private header file for ssk.  Many function have now been moved to
 *        userspace/private/libs/ssk_util and ssk_util.h.  Check there if you
 *        don't find the function you are looking for here.
 *
 */

#include "cms.h"
#include "cms_msg.h"
#include "ssk_util.h"


extern void *msgHandle;


/** For auto detection, each WAN connection (IPoE/PPPoE) will be tried for the following seconds
  * and this value can be changed accordingly for getting an external IP in dhcp and pppoe.
  */
#define AUTO_DETECT_TASK_INTERVAL          20



/*
 * Answer a query msg about whether any WAN connection is up or
 * if a specific WAN connection is up.  "UP" is defined as having an IPv4
 * or IPv6 address.
 */
void processGetWanConnStatus(CmsMsgHeader *msg);

void processGetWanConnStatus_igd(CmsMsgHeader *msg);

void processGetWanConnStatus_dev2(CmsMsgHeader *msg);

#if defined(SUPPORT_DM_LEGACY98)
#define processGetWanConnStatus(m)  processGetWanConnStatus_igd((m))
#elif defined(SUPPORT_DM_HYBRID)
#define processGetWanConnStatus(m)  processGetWanConnStatus_igd((m))
#elif defined(SUPPORT_DM_PURE181)
#define processGetWanConnStatus(m)  processGetWanConnStatus_dev2((m))
#elif defined(SUPPORT_DM_DETECT)
#define processGetWanConnStatus(m)  (cmsMdm_isDataModelDevice2() ? \
                                     processGetWanConnStatus_dev2((m)) : \
                                     processGetWanConnStatus_igd((m)))
#endif




/*
 * Process a msg from DHCPv4 client.
 */
void processDhcpcStateChanged(CmsMsgHeader *msg);

void processDhcpcStateChanged_igd(CmsMsgHeader *msg);

void processDhcpcStateChanged_dev2(CmsMsgHeader *msg);

#if defined(SUPPORT_DM_LEGACY98)
#define processDhcpcStateChanged(m)  processDhcpcStateChanged_igd((m))
#elif defined(SUPPORT_DM_HYBRID)
#define processDhcpcStateChanged(m)  processDhcpcStateChanged_igd((m))
#elif defined(SUPPORT_DM_PURE181)
#define processDhcpcStateChanged(m)  processDhcpcStateChanged_dev2((m))
#elif defined(SUPPORT_DM_DETECT)
#define processDhcpcStateChanged(m)  (cmsMdm_isDataModelDevice2() ? \
                                      processDhcpcStateChanged_dev2((m)) : \
                                      processDhcpcStateChanged_igd((m)))
#endif


/*
 * Process CMS_MSG_DHCPC_REQ_OPTION_REPORT msg from DHCPv4 client.
 */
void processDhcpcReqOptionReport(CmsMsgHeader *msg);

void processDhcpcReqOptionReport_igd(CmsMsgHeader *msg);

void processDhcpcReqOptionReport_dev2(CmsMsgHeader *msg);

#if defined(SUPPORT_DM_LEGACY98)
#define processDhcpcReqOptionReport(m)  processDhcpcReqOptionReport_igd((m))
#elif defined(SUPPORT_DM_HYBRID)
#define processDhcpcReqOptionReport(m)  processDhcpcReqOptionReport_igd((m))
#elif defined(SUPPORT_DM_PURE181)
#define processDhcpcReqOptionReport(m)  processDhcpcReqOptionReport_dev2((m))
#elif defined(SUPPORT_DM_DETECT)
#define processDhcpcReqOptionReport(m)  (cmsMdm_isDataModelDevice2() ? \
                                      processDhcpcReqOptionReport_dev2((m)) : \
                                      processDhcpcReqOptionReport_igd((m)))
#endif




/*
 * Process a msg from PPP client.
 */
void processPppStateChanged(CmsMsgHeader *msg);

void processPppStateChanged_igd(CmsMsgHeader *msg);

void processPppStateChanged_dev2(CmsMsgHeader *msg);

#if defined(SUPPORT_DM_LEGACY98)
#define processPppStateChanged(m)  processPppStateChanged_igd((m))
#elif defined(SUPPORT_DM_HYBRID)
#define processPppStateChanged(m)  processPppStateChanged_igd((m))
#elif defined(SUPPORT_DM_PURE181)
#define processPppStateChanged(m)  processPppStateChanged_dev2((m))
#elif defined(SUPPORT_DM_DETECT)
#define processPppStateChanged(m)  (cmsMdm_isDataModelDevice2() ? \
                                    processPppStateChanged_dev2((m)) : \
                                    processPppStateChanged_igd((m)))
#endif



/* in linkstatus_wan.c */

/** process message to get WAN link status
 *
 */
void processGetWanLinkStatus(CmsMsgHeader *msg);
void processGetWanLinkStatus_igd(CmsMsgHeader *msg);
void processGetWanLinkStatus_dev2(CmsMsgHeader *msg);

#if defined(SUPPORT_DM_LEGACY98)
#define processGetWanLinkStatus(m)  processGetWanLinkStatus_igd(m)
#elif defined(SUPPORT_DM_HYBRID)
#define processGetWanLinkStatus(m)  processGetWanLinkStatus_igd(m)
#elif defined(SUPPORT_DM_PURE181)
#define processGetWanLinkStatus(m)  processGetWanLinkStatus_dev2(m)
#elif defined(SUPPORT_DM_DETECT)
#define processGetWanLinkStatus(m)  (cmsMdm_isDataModelDevice2() ? \
                                     processGetWanLinkStatus_dev2(m) : \
                                     processGetWanLinkStatus_igd(m))
#endif





void processWatchDslLoopDiag(CmsMsgHeader *msg);
#ifdef DMP_X_BROADCOM_COM_GPONWAN_1   
void processGponWanServiceStatusChange(CmsMsgHeader *msg);
void processGponWanServiceStatusChange_igd(CmsMsgHeader *msg);
void processGponWanServiceStatusChange_dev2(CmsMsgHeader *msg);

#if defined(SUPPORT_DM_LEGACY98)
#define processGponWanServiceStatusChange(m)  processGponWanServiceStatusChange_igd(m)
#elif defined(SUPPORT_DM_HYBRID)
#define processGponWanServiceStatusChange(m)  processGponWanServiceStatusChange_igd(m)
#elif defined(SUPPORT_DM_PURE181)
#define processGponWanServiceStatusChange(m)  processGponWanServiceStatusChange_dev2(m)
#elif defined(SUPPORT_DM_DETECT)
#define processGponWanServiceStatusChange(m)  (cmsMdm_isDataModelDevice2() ? \
                                     processGponWanServiceStatusChange_igd(m) : \
                                     processGponWanServiceStatusChange_dev2(m))
#endif
#endif

#ifdef SUPPORT_DSL_BONDING
void setWanDslTrafficTypeAndRestart (void);
void setWanDslTrafficType (void);
#endif /* support_dsl_bonding */

#ifdef DMP_X_BROADCOM_COM_EPONWAN_1   
void processEponWanLinkChange(CmsMsgHeader *msg);
void processEponWanLinkChange_igd(CmsMsgHeader *msg);
void processEponWanLinkChange_dev2(CmsMsgHeader *msg);

#if defined(SUPPORT_DM_LEGACY98)
#define processEponWanLinkChange(m)  processEponWanLinkChange_igd(m)
#elif defined(SUPPORT_DM_HYBRID)
#define processEponWanLinkChange(m)  processEponWanLinkChange_igd(m)
#elif defined(SUPPORT_DM_PURE181)
#define processEponWanLinkChange(m)  processEponWanLinkChange_dev2(m)
#elif defined(SUPPORT_DM_DETECT)
#define processEponWanLinkChange(m)  (cmsMdm_isDataModelDevice2() ? \
                                     processEponWanLinkChange_dev2(m) : \
                                     processEponWanLinkChange_igd(m))
#endif
#endif

#if defined (DMP_X_BROADCOM_COM_GPONWAN_1) || defined (DMP_X_BROADCOM_COM_EPONWAN_1) || defined (DMP_DEVICE2_OPTICAL_1)
void processWanPortSetOpstate(CmsMsgHeader *msg);
#endif

/** Refresh our info about wan link status
 */
UBOOL8 checkWanLinkStatusLocked_igd(const char *intfName);


/* in connstatus.c  and ssk2_connstatus.c
 *
 * process ppp request change message 
 *
 */
void processRequestPppChange(const CmsMsgHeader *msg);
void processRequestPppChange_igd(const CmsMsgHeader *msg);
void processRequestPppChange_dev2(const CmsMsgHeader *msg);

#if defined(SUPPORT_DM_LEGACY98)
#define processRequestPppChange(m)  processRequestPppChange_igd(m)
#elif defined(SUPPORT_DM_HYBRID)
#define processRequestPppChange(m)  processRequestPppChange_igd(m)
#elif defined(SUPPORT_DM_PURE181)
#define processRequestPppChange(m)  processRequestPppChange_dev2(m)
#elif defined(SUPPORT_DM_DETECT)
#define processRequestPppChange(m)  (cmsMdm_isDataModelDevice2() ? \
                                     processRequestPppChange_dev2(m) : \
                                     processRequestPppChange_igd(m))
#endif



CmsRet processWatchWanConnectionMsg(CmsMsgHeader *msg);



/** process message to get LAN link status
 */
void processGetLanLinkStatus(CmsMsgHeader *msg);
void processGetLanLinkStatus_igd(CmsMsgHeader *msg);
void processGetLanLinkStatus_dev2(CmsMsgHeader *msg);

#if defined(SUPPORT_DM_LEGACY98)
#define processGetLanLinkStatus(m)  processGetLanLinkStatus_igd(m)
#elif defined(SUPPORT_DM_HYBRID)
#define processGetLanLinkStatus(m)  processGetLanLinkStatus_igd(m)
#elif defined(SUPPORT_DM_PURE181)
#define processGetLanLinkStatus(m)  processGetLanLinkStatus_dev2(m)
#elif defined(SUPPORT_DM_DETECT)
#define processGetLanLinkStatus(m)  (cmsMdm_isDataModelDevice2() ? \
                                     processGetLanLinkStatus_dev2(m) : \
                                     processGetLanLinkStatus_igd(m))
#endif


/** Top level function for ssk to trigger a check of the link statuses of
 * the LAN side interfaces.
 */
UBOOL8 checkLanLinkStatusLocked_igd(const char *intfName);


void processDhcpdDenyVendorId(CmsMsgHeader *msg);
void processDhcpdDenyVendorId_igd(CmsMsgHeader *msg);
void processDhcpdDenyVendorId_dev2(CmsMsgHeader *msg);

#if defined(SUPPORT_DM_LEGACY98)
#define processDhcpdDenyVendorId(m)  processDhcpdDenyVendorId_igd(m)
#elif defined(SUPPORT_DM_HYBRID)
#define processDhcpdDenyVendorId(m)  processDhcpdDenyVendorId_igd(m)
#elif defined(SUPPORT_DM_PURE181)
#define processDhcpdDenyVendorId(m)  processDhcpdDenyVendorId_dev2(m)
#elif defined(SUPPORT_DM_DETECT)
#define processDhcpdDenyVendorId(m)  (cmsMdm_isDataModelDevice2() ? \
                                     processDhcpdDenyVendorId_dev2(m) : \
                                     processDhcpdDenyVendorId_igd(m))
#endif


/*
 * Process a msg from DHCPv6 client.
 */
void processDhcp6cStateChanged(const CmsMsgHeader *msg);
void processDhcp6cStateChanged_igd(const CmsMsgHeader *msg);
void processDhcp6cStateChanged_dev2(const CmsMsgHeader *msg);

#if defined(SUPPORT_DM_LEGACY98)
#define processDhcp6cStateChanged(m)  processDhcp6cStateChanged_igd((m))
#elif defined(SUPPORT_DM_HYBRID)
#define processDhcp6cStateChanged(m)  processDhcp6cStateChanged_dev2((m))
#elif defined(SUPPORT_DM_PURE181)
#define processDhcp6cStateChanged(m)  processDhcp6cStateChanged_dev2((m))
#elif defined(SUPPORT_DM_DETECT)
#define processDhcp6cStateChanged(m)  processDhcpcStateChanged_dev2((m))
#endif


/*
 * Process a msg from Router Advertisement.
 */
void processRAStatus6Info(const CmsMsgHeader *msg);
void processRAStatus6Info_igd(const CmsMsgHeader *msg);
void processRAStatus6Info_dev2(const CmsMsgHeader *msg);

#if defined(SUPPORT_DM_LEGACY98)
#define processRAStatus6Info(m)  processRAStatus6Info_igd((m))
#elif defined(SUPPORT_DM_HYBRID)
#define processRAStatus6Info(m)  processRAStatus6Info_dev2((m))
#elif defined(SUPPORT_DM_PURE181)
#define processRAStatus6Info(m)  processRAStatus6Info_dev2((m))
#elif defined(SUPPORT_DM_DETECT)
#define processRAStatus6Info(m)  processRAStatus6Info_dev2((m))
#endif


/* in lanhosts.c */
void processLanHostInfoMsg(CmsMsgHeader *msg);
void processLanHostInfoMsg_igd(CmsMsgHeader *msg);
void processLanHostInfoMsg_dev2(CmsMsgHeader *msg);

#if defined(SUPPORT_DM_LEGACY98)
#define processLanHostInfoMsg(m)  processLanHostInfoMsg_igd((m))
#elif defined(SUPPORT_DM_HYBRID)
#define processLanHostInfoMsg(m)  processLanHostInfoMsg_igd((m))
#elif defined(SUPPORT_DM_PURE181)
#define processLanHostInfoMsg(m)  processLanHostInfoMsg_dev2((m))
#elif defined(SUPPORT_DM_DETECT)
#define processLanHostInfoMsg(m)  (cmsMdm_isDataModelDevice2() ? \
                                     processLanHostInfoMsg_dev2((m)) : \
                                     processLanHostInfoMsg_igd((m)))
#endif



/** Push the various ACS related params that we received via DHCP into
 * the data model object.
 */
void setAcsParams(const char *acsURL, const char *provisioningCode,
                       UINT32 minWaitInterval, UINT32 intervalMultiplier);
void setAcsParams_igd(const char *acsURL, const char *provisioningCode,
                       UINT32 minWaitInterval, UINT32 intervalMultiplier);
void setAcsParams_dev2(const char *acsURL, const char *provisioningCode,
                       UINT32 minWaitInterval, UINT32 intervalMultiplier);

#if defined(SUPPORT_DM_LEGACY98)
#define setAcsParams(u, p, w, m)    setAcsParams_igd((u), (p), (w), (m))
#elif defined(SUPPORT_DM_HYBRID)
#define setAcsParams(u, p, w, m)    setAcsParams_igd((u), (p), (w), (m))
#elif defined(SUPPORT_DM_PURE181)
#define setAcsParams(u, p, w, m)    setAcsParams_dev2((u), (p), (w), (m))
#elif defined(SUPPORT_DM_DETECT)
#define setAcsParams(u, p, w, m)    (cmsMdm_isDataModelDevice2() ? \
                                    setAcsParams_dev2((u), (p), (w), (m)) : \
                                    setAcsParams_igd((u), (p), (w), (m)))
#endif

#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
/** Push the various ACS2 related params that we received via DHCP into
 * the data model object.
 */
void setAcs2Params(const char *acsURL, const char *provisioningCode,
                       UINT32 minWaitInterval, UINT32 intervalMultiplier);
void setAcs2Params_igd(const char *acsURL, const char *provisioningCode,
                       UINT32 minWaitInterval, UINT32 intervalMultiplier);
void setAcs2Params_dev2(const char *acsURL, const char *provisioningCode,
                       UINT32 minWaitInterval, UINT32 intervalMultiplier);

#if defined(SUPPORT_DM_LEGACY98)
#define setAcs2Params(u, p, w, m)    setAcs2Params_igd((u), (p), (w), (m))
#elif defined(SUPPORT_DM_HYBRID)
#define setAcs2Params(u, p, w, m)    setAcs2Params_igd((u), (p), (w), (m))
#elif defined(SUPPORT_DM_PURE181)
#define setAcs2Params(u, p, w, m)    setAcs2Params_dev2((u), (p), (w), (m))
#elif defined(SUPPORT_DM_DETECT)
#define setAcs2Params(u, p, w, m)    (cmsMdm_isDataModelDevice2() ? \
                                    setAcs2Params_dev2((u), (p), (w), (m)) : \
                                    setAcs2Params_igd((u), (p), (w), (m)))
#endif
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1




CmsRet getIpIntfByFullPath(const char *ipIntfFullPath,
                           InstanceIdStack *ipIntfIidStack,
                           Dev2IpInterfaceObject **ipIntfObj);

UBOOL8 getUpperLayerPathDescFromLowerLayerLocked(const char *lowerLayerFullPath,
                                      MdmObjectId upperLayerOid,
                                      MdmPathDescriptor *upperlayerPathDesc);


#ifdef BRCM_VOICE_SUPPORT

/* in ssk_voice.c */

CmsRet setVoiceBoundIp ( const char * ipAddr );

/** General purpose entry point for TR181 interface stack when a Layer 3
 *  service comes up.  Similar to initVoiceOnLanSideLocked and initVoiceOnWanIntfLocked
 *  on the TR98 side.
 */
void initVoiceOnIntfUpLocked_dev2(UINT32 ipvx, const char *intfName, UBOOL8 isWan);

void initVoiceOnLanSideLocked(const char *ifName);
void initVoiceOnWanIntfLocked(const char *ifName, const char *ipAddr);


/** Check if LAN side br0 is up.  If so, set the boundIpAddr
 *
 */
void initVoiceBoundIpIfLanSideUpLocked(void);
void initVoiceBoundIpIfLanSideUpLocked_igd(void);
void initVoiceBoundIpIfLanSideUpLocked_dev2(void);

#if defined(SUPPORT_DM_LEGACY98)
#define initVoiceBoundIpIfLanSideUpLocked()   initVoiceBoundIpIfLanSideUpLocked_igd()
#elif defined(SUPPORT_DM_HYBRID)
#define initVoiceBoundIpIfLanSideUpLocked()   initVoiceBoundIpIfLanSideUpLocked_igd()
#elif defined(SUPPORT_DM_PURE181)
#define initVoiceBoundIpIfLanSideUpLocked()   initVoiceBoundIpIfLanSideUpLocked_dev2()
#elif defined(SUPPORT_DM_DETECT)
#define initVoiceBoundIpIfLanSideUpLocked()   (cmsMdm_isDataModelDevice2() ? \
                             initVoiceBoundIpIfLanSideUpLocked_dev2() : \
                             initVoiceBoundIpIfLanSideUpLocked_igd())
#endif


/** Check if specified wan ifName is UP, and if so, set the boundIpAddr
 *
 * @param ifName (IN) wan side boundIfName, note: could be MDMVS_ANY_WAN
 *
 */
void initVoiceBoundIpIfWanSideUpLocked(const char *ifName);
void initVoiceBoundIpIfWanSideUpLocked_igd(const char *ifName);
void initVoiceBoundIpIfWanSideUpLocked_dev2(const char *ifName);

#if defined(SUPPORT_DM_LEGACY98)
#define initVoiceBoundIpIfWanSideUpLocked(i)   initVoiceBoundIpIfWanSideUpLocked_igd((i))
#elif defined(SUPPORT_DM_HYBRID)
#define initVoiceBoundIpIfWanSideUpLocked(i)   initVoiceBoundIpIfWanSideUpLocked_igd((i))
#elif defined(SUPPORT_DM_PURE181)
#define initVoiceBoundIpIfWanSideUpLocked(i)   initVoiceBoundIpIfWanSideUpLocked_dev2((i))
#elif defined(SUPPORT_DM_DETECT)
#define initVoiceBoundIpIfWanSideUpLocked(i)   (cmsMdm_isDataModelDevice2() ? \
                             initVoiceBoundIpIfWanSideUpLocked_dev2((i)) : \
                             initVoiceBoundIpIfWanSideUpLocked_igd((i)))
#endif


void initializeVoice(void);
#if DMP_X_BROADCOM_COM_EPON_1
void processEponMacBootInd();
#endif /* DMP_X_BROADCOM_COM_EPON_1 */

#endif /* BRCM_VOICE_SUPPORT */

#ifdef DMP_STORAGESERVICE_1
/** Validates the recived message and on success adds MDMOID_PHYSICAL_MEDIUM
 * object
 *
 * @param msg (IN) Msg with details about physical storage device to be added 
 *
 * @return none
 */
void processAddPhysicalMediumMsg(CmsMsgHeader *msg);

/** Validates the recived message and on success removes a MDMOID_PHYSICAL_MEDIUM
 * object 
 *
 * @param msg (IN) Msg with details about physical storage device to be deleted 
 *
 * @return none
 */
void processRemovePhysicalMediumMsg(CmsMsgHeader *msg);

/** Validates the recived message and on success adds MDMOID_LOGICAL_VOLUME
 * object
 *
 * @param msg (IN) Msg with  physical device name and partition number to be added 
 *
 * @return none
 */
void processAddLogicalVolumeMsg(CmsMsgHeader *msg);

/** Validates the recived message and on success removes MDMOID_LOGICAL_VOLUME
 * object
 *
 * @param msg (IN) Msg with  physical device name and partition number to be deleted 
 *
 * @return none
 */
void processRemoveLogicalVolumeMsg(CmsMsgHeader *msg);

/** Initialize storage service.
 *
 * @return none
 */
void initStorageService(void);
#endif


#ifdef DMP_DEVICE2_USBHOSTSBASIC_1
void processUsbDeviceStateChange(CmsMsgHeader *msg);
#endif

/*
 * periodic functions, in ssk_periodic.c and ssk2_periodic.c
 */


/** Force update of the Uptime param in the MDM.
 *
 */
void sskPeriodic_updateUptime(void);
void sskPeriodic_updateUptime_igd(void);
void sskPeriodic_updateUptime_dev2(void);

#if defined(SUPPORT_DM_LEGACY98)
#define sskPeriodic_updateUptime()  sskPeriodic_updateUptime_igd()
#elif defined(SUPPORT_DM_HYBRID)
#define sskPeriodic_updateUptime()  sskPeriodic_updateUptime_igd()
#elif defined(SUPPORT_DM_PURE181)
#define sskPeriodic_updateUptime()  sskPeriodic_updateUptime_dev2()
#elif defined(SUPPORT_DM_DETECT)
#define sskPeriodic_updateUptime()  (cmsMdm_isDataModelDevice2() ? \
                                     sskPeriodic_updateUptime_dev2() : \
                                     sskPeriodic_updateUptime_igd())
#endif




/** Age and delete expired portmappings.
 *
 */
void sskPeriodic_expirePortMappings(void);
void sskPeriodic_expirePortMappings_igd(void);
void sskPeriodic_expirePortMappings_dev2(void);

#if defined(SUPPORT_DM_LEGACY98)
#define sskPeriodic_expirePortMappings()  sskPeriodic_expirePortMappings_igd()
#elif defined(SUPPORT_DM_HYBRID)
#define sskPeriodic_expirePortMappings()  sskPeriodic_expirePortMappings_igd()
#elif defined(SUPPORT_DM_PURE181)
#define sskPeriodic_expirePortMappings()  sskPeriodic_expirePortMappings_dev2()
#elif defined(SUPPORT_DM_DETECT)
#define sskPeriodic_expirePortMappings()  (cmsMdm_isDataModelDevice2() ? \
                                     sskPeriodic_expirePortMappings_dev2() : \
                                     sskPeriodic_expirePortMappings_igd())
#endif




/*
 * TR181 Connection status functions (IPv6), in ssk2_connstatus6.c
 */

void processPppv6StateUp_dev2(const InstanceIdStack *pppIntfIidStack, const char *localIntfId, const char *remoteIntfId);
void processPppv6StateDown_dev2(const InstanceIdStack *pppIntfIidStack);


void processPingStateChanged(CmsMsgHeader *msg);
void processPingStateChanged_igd(CmsMsgHeader *msg);
void processPingStateChanged_dev2(CmsMsgHeader *msg);
#if defined(SUPPORT_DM_LEGACY98)
#define processPingStateChanged(m)  processPingStateChanged_igd((m))
#elif defined(SUPPORT_DM_HYBRID)
#define processPingStateChanged(m)  processPingStateChanged_igd((m))
#elif defined(SUPPORT_DM_PURE181)
#define processPingStateChanged(m)  processPingStateChanged_dev2((m))
#elif defined(SUPPORT_DM_DETECT)
#define processPingStateChanged(m)  (cmsMdm_isDataModelDevice2() ? \
                                     processPingStateChanged_dev2((m)) : \
                                     processPingStateChanged_igd((m)))
#endif

#ifdef DMP_DEVICE2_TRACEROUTE_1
void processTracertStateChanged_dev2(CmsMsgHeader *msg);
#endif

void processDownloadDiagComplete();
void processDownloadDiagComplete_igd();
void processDownloadDiagComplete_dev2();
#if defined(SUPPORT_DM_LEGACY98)
#define processDownloadDiagComplete()  processDownloadDiagComplete_igd()
#elif defined(SUPPORT_DM_HYBRID)
#define processDownloadDiagComplete()  processDownloadDiagComplete_igd()
#elif defined(SUPPORT_DM_PURE181)
#define processDownloadDiagComplete()  processDownloadDiagComplete_dev2()
#elif defined(SUPPORT_DM_DETECT)
#define processDownloadDiagComplete()  (cmsMdm_isDataModelDevice2() ? \
                                        processDownloadDiagComplete_dev2() : \
                                        processDownloadDiagComplete_igd())
#endif

void processUploadDiagComplete();
void processUploadDiagComplete_igd();
void processUploadDiagComplete_dev2();
#if defined(SUPPORT_DM_LEGACY98)
#define processUploadDiagComplete()  processUploadDiagComplete_igd()
#elif defined(SUPPORT_DM_HYBRID)
#define processUploadDiagComplete()  processUploadDiagComplete_igd()
#elif defined(SUPPORT_DM_PURE181)
#define processUploadDiagComplete()  processUploadDiagComplete_dev2()
#elif defined(SUPPORT_DM_DETECT)
#define processUploadDiagComplete()  (cmsMdm_isDataModelDevice2() ? \
                                        processUploadDiagComplete_dev2() : \
                                        processUploadDiagComplete_igd())
#endif

void processSampleSetStatusChanged(CmsMsgHeader *msg);
void processSampleSetStatusChanged_igd(CmsMsgHeader *msg);
void processSampleSetStatusChanged_dev2(CmsMsgHeader *msg);
#if defined(SUPPORT_DM_LEGACY98)
#define processSampleSetStatusChanged(m)  processSampleSetStatusChanged_igd((m))
#elif defined(SUPPORT_DM_HYBRID)
#define processSampleSetStatusChanged(m)  processSampleSetStatusChanged_igd((m))
#elif defined(SUPPORT_DM_PURE181)
#define processSampleSetStatusChanged(m)  processSampleSetStatusChanged_dev2((m))
#elif defined(SUPPORT_DM_DETECT)
#define processSampleSetStatusChanged(m)  (cmsMdm_isDataModelDevice2() ? \
                                     processSampleSetStatusChanged_dev2((m)) : \
                                     processSampleSetStatusChanged_igd((m)))
#endif




void processWifiBridgeRequest_dev2(const char *wifiIntfName,
                                   const char *reqBrName);

void processBridgeGetStatus_dev2(const char *brName,
                                 char *subIntfs);

void processUpdateHostDevice_dev2(CmsMsgHeader *msg);


/* vendor config update function has been moved from SSK to TR69 for TR181 */
void processVendorConfigUpdate(CmsMsgHeader *msg);
void processVendorConfigUpdate_igd(CmsMsgHeader *msg);
#define processVendorConfigUpdate(m)   processVendorConfigUpdate_igd((m))


#endif /* _SSK_H_ */
