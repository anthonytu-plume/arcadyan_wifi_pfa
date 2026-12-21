/***********************************************************************
 *
 *  Copyright (c) 2006-2007  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2011:proprietary:standard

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

#ifndef BCMWRAPPER_H
#define BCMWRAPPER_H
 
#include "cms.h"
#include "cms_core.h"
#include "cms_util.h"
#include "cms_qdm.h"
#include "inc/tr69cdefs.h"
#include "bcm_webproto.h"   // for eWanState

#include "bcm_generic_hal_defs.h"  // for BcmGenericParamInfo

#define COMMANDKEY_LENGTH         33     // DO NOT CHANGE IT.
#define MAX_GWSTATEDATA_BUFSIZE   1024

// V1 -- used by REL6.1 and previous released SDK.
typedef struct gwStateData_v1_32
{
   char     rebootCommandKey[COMMANDKEY_LENGTH];
   char     downloadCommandKey[COMMANDKEY_LENGTH];
   char     newParameterKey_OBSOLETE[COMMANDKEY_LENGTH];  /* saved in MDM, do not use this field */
   int      contactedState;
   int      dlFaultStatus;
   int      retryCount;
   uint32_t   startDLTime;
   uint32_t   endDLTime;
   char     dlFaultMsg[129];
   int      informEvCount;
   unsigned char informEvList[64];
   int      dataModel;
   int      cwmpVersion;
   UBOOL8   doSendAutonTransferComplete;
   char     padforexpansion[315];
} GWStateData_v1_32;

typedef struct gwStateData_v1_64
{
   char     rebootCommandKey[COMMANDKEY_LENGTH];
   char     downloadCommandKey[COMMANDKEY_LENGTH];
   char     newParameterKey_OBSOLETE[COMMANDKEY_LENGTH];  /* saved in MDM, do not use this field */
   int      contactedState;
   int      dlFaultStatus;
   int      retryCount;
   uint64_t   startDLTime;
   uint64_t   endDLTime;
   char     dlFaultMsg[129];
   int      informEvCount;
   unsigned char informEvList[64];
   int      dataModel;
   int      cwmpVersion;
   UBOOL8   doSendAutonTransferComplete;
   char     padforexpansion[315];
} GWStateData_v1_64;

#define GWSTATE_V1_32_SIZE  (sizeof(GWStateData_v1_32))
#define GWSTATE_V1_64_SIZE  (sizeof(GWStateData_v1_64))

// rev1.32 -- used by REL6.2 (32-bits build)
typedef struct gwStateData_v1p_32
{
   char     rebootCommandKey[COMMANDKEY_LENGTH];
   char     downloadCommandKey[COMMANDKEY_LENGTH];
   char     newParameterKey_OBSOLETE[COMMANDKEY_LENGTH];  /* saved in MDM, do not use this field */
   int      contactedState;
   int      dlFaultStatus;
   int      retryCount;
   uint32_t startDLTime;
   uint32_t endDLTime;
   char     dlFaultMsg[129];
   int      informEvCount;
   unsigned char informEvList[64];
   int      dataModel;
   int      cwmpVersion;
   UBOOL8   doSendAutonTransferComplete;
   unsigned int  scheduledInformDelaySeconds;
   char     scheduleInformCommandKey[COMMANDKEY_LENGTH];
   char     padforexpansion[278];
} __attribute__((__packed__)) GWStateData_v1p_32;

// rev1.64 -- used by REL6.2 (64-bits build)
typedef struct gwStateData_v1p_64
{
   char     rebootCommandKey[COMMANDKEY_LENGTH];
   char     downloadCommandKey[COMMANDKEY_LENGTH];
   char     newParameterKey_OBSOLETE[COMMANDKEY_LENGTH];  /* saved in MDM, do not use this field */
   int      contactedState;
   int      dlFaultStatus;
   int      retryCount;
   uint64_t startDLTime;
   uint64_t endDLTime;
   char     dlFaultMsg[129];
   int      informEvCount;
   unsigned char informEvList[64];
   int      dataModel;
   int      cwmpVersion;
   UBOOL8   doSendAutonTransferComplete;
   unsigned int  scheduledInformDelaySeconds;
   char     scheduleInformCommandKey[COMMANDKEY_LENGTH];
   char     padforexpansion[278];
} __attribute__((__packed__)) GWStateData_v1p_64;

#define GWSTATE_V1P_32_SIZE    (sizeof(GWStateData_v1p_32))
#define GWSTATE_V1P_64_SIZE    (sizeof(GWStateData_v1p_64))

// V2 -- used by REL6.3 (fixed size to support both 32/64-bits)
typedef struct gwStateData_v2
{
   char     rebootCommandKey[COMMANDKEY_LENGTH];
   char     downloadCommandKey[COMMANDKEY_LENGTH];
   char     newParameterKey_OBSOLETE[COMMANDKEY_LENGTH];  /* saved in MDM, do not use this field */
   uint32_t contactedState;
   uint32_t dlFaultStatus;
   uint32_t retryCount;
   uint64_t startDLTime;
   uint64_t endDLTime;
   char     dlFaultMsg[129];
   uint32_t informEvCount;
   uint8_t  informEvList[64];
   uint32_t dataModel;
   uint32_t cwmpVersion;
   uint8_t  doSendAutonTransferComplete;
   uint32_t scheduledInformDelaySeconds;
   char     scheduleInformCommandKey[COMMANDKEY_LENGTH];
   char     padforexpansion[650];
} __attribute__((__packed__)) GWStateData_v2;

#define GWSTATE_V2_SIZE     (sizeof(GWStateData_v2))


typedef union uGWStateData
{
   GWStateData_v1_32  v1_32;
   GWStateData_v1_64  v1_64;
   GWStateData_v1p_32 v1p_32;
   GWStateData_v1p_64 v1p_64;
   GWStateData_v2     v2;
   char totalBuffer[MAX_GWSTATEDATA_BUFSIZE];
} uGWStateData;

#define UGWSTATEDATA_SIZE   (sizeof(uGWStateData))



extern const char *webproto_getAcsUrl(void);
extern const char *webproto_getRedirectUrl(void);
extern CmsRet webproto_getFault(void);
extern void webproto_setFault(CmsRet fault);
extern int www_EstablishConnection(struct sockaddr_storage host_addr, int *sock_fd);

// eWanState is defined in bcm_webproto.h
eWanState getWanState(void);
eWanState getRealWanState(const char *ifName);

extern UBOOL8 isAcsIntfConnected(void);
extern UBOOL8 g_isAcsIntfConnected;


// GWStateData convertion functions.
void gwstate_convert_v1_32_to_v2(GWStateData_v1_32 *source, uGWStateData *target);
void gwstate_convert_v1_64_to_v2(GWStateData_v1_64 *source, uGWStateData *target);
void gwstate_convert_v1p_32_to_v2(GWStateData_v1p_32 *source, uGWStateData *target);
void gwstate_convert_v1p_64_to_v2(GWStateData_v1p_64 *source, uGWStateData *target);
void gwstate_convert_v2_to_v1_32(GWStateData_v2 *source, GWStateData_v1_32 *target);
void gwstate_convert_v2_to_v1_64(GWStateData_v2 *source, GWStateData_v1_64 *target);
void gwstate_convert_v2_to_v1p_32(GWStateData_v2 *source, GWStateData_v1p_32 *target);
void gwstate_convert_v2_to_v1p_64(GWStateData_v2 *source, GWStateData_v1p_64 *target);

const char *getInformEvtString(UINT32 evt);
void saveTR69StatusItems(void);
void retrieveTR69StatusItems(void);
void wrapperSaveConfigurations(void);
void wrapperReboot(eInformState rebootContactValue);
UBOOL8 wrapperFactoryReset(void);
void wrapperReset(void);
CmsRet downloadComplete(DownloadReq *r, char *buf);
void setInformState(eInformState state);
CmsRet tr69RetrieveTransferListFromStore(DownloadReqInfo *list, UINT16 *size);
CmsRet tr69SaveTransferList(void);
UBOOL8 isUuidExisted(const char *uuid);
CmsRet pathDescriptorToEuStatusFullPath(const MdmPathDescriptor *pathDesc, char **fullpath);

/*************** BEGIN FUNCTIONS MUST ALREADY HAVE MDM LOCK ********************/


/** Return the full MDM path to the specified IP addr.
 *
 * @param ipvx  (IN) If CMS_AF_SELECT_IPV4, return path to IPv4 addr.
 *                   If CMS_AF_SELECT_IPV6, return path to IPv6 addr.
 *                   If CMS_AF_SELECT_IPVX, try to return path to IPv6 addr
 *                   first, but if not found, then try to return path to
 *                   IPv6 addr.
 * @param ipAddr (IN) The IP address to search for.
 * 
 * @return the MDM fullPath to the ipAddr, or NULL if the ipAddr was not
 *         found.  Caller is responsible for freeing the fullPath buffer
 *         using cmsMem_free.
 */
char *getFullPathToIpvxAddrLocked(UINT32 ipvx, const char *ipAddr);
char *getFullPathToIpvxAddrLocked_igd(UINT32 ipvx, const char *ipAddr);
char *getFullPathToIpvxAddrLocked_dev2(UINT32 ipvx, const char *ipAddr);

#if defined(SUPPORT_DM_LEGACY98)
#define getFullPathToIpvxAddrLocked(v, a)  getFullPathToIpvxAddrLocked_igd((v), (a))
#elif defined(SUPPORT_DM_HYBRID)
#define getFullPathToIpvxAddrLocked(v, a)  getFullPathToIpvxAddrLocked_igd((v), (a))
#elif defined(SUPPORT_DM_PURE181)
#define getFullPathToIpvxAddrLocked(v, a)  getFullPathToIpvxAddrLocked_dev2((v), (a))
#elif defined(SUPPORT_DM_DETECT)
#define getFullPathToIpvxAddrLocked(v, a)  (cmsMdm_isDataModelDevice2() ? \
                               getFullPathToIpvxAddrLocked_dev2((v), (a)) : \
                               getFullPathToIpvxAddrLocked_igd((v), (a)))
#endif



// updateCredentialsInfo should be called from function that
// is already get MDM lock such as doSetParameterValues
void updateCredentialsInfo(void);
CmsRet setMSrvrURL(const char *value);
CmsRet setMSrvrInformInterval(UINT32 interval);
CmsRet setMSrvrInformEnable(UBOOL8 enable);
CmsRet setMSrvrBoundIfName(const char *boundIfName);

/*************** END FUNCTIONS MUST ALREADY HAVE MDM LOCK ********************/


/** Functions related to snooping of setParameterValues. */

void bcmwrap_initSnoopRBT();
void bcmwrap_expireSnoopEntries();
UBOOL8 bcmwrap_lookupSnoopEntry(const char *fullpath_type_value);
void bcmwrap_snoopSetParamValues(const char *fullpath,
                                 const char *type,
                                 const char *value);
UINT32 bcmwrap_filterChangedParams(char **array_of_changed_params,
                                   UINT32 numParams);

// See warning about this func in bcmWrapperCms.c.
void clearNotificationOnParam(char *fullpath_type_value_str);


// This is called from downloadComplete if a config file is detected.
CmsRet tr69SaveConfigFileInfo(DownloadReq *r);


void setDefaultActiveNotification(void);

int getConnectionRequestPort(void);


#ifdef DMP_DSLDIAGNOSTICS_1
void getDslLoopDiagResultsAndLinkUp(UINT32 lineId);
CmsRet dslLoopDiag_getParamValue(char *paramName, char **paramValue);
void freeDslLoopDiagResults(void);
#endif /* DMP_DSLDIAGNOSTICS_1 */

int getAutonXferCompletePolicyLocked(QdmTr69cXferCompletePolicy *policy);
int getDuStateChangePolicyLocked(QdmTr69cDuStateChgPolicy *policy);

void bcmwrap_checkDiagRequests(BcmGenericParamInfo *paramInfo);

#endif /*BCMWRAPPER_H*/
