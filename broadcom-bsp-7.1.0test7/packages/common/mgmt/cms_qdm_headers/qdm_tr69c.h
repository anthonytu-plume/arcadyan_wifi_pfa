/***********************************************************************
 *
 *  Copyright (c) 2012  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2012:proprietary:standard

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

#ifndef _QDM_TR69C_H_
#define _QDM_TR69C_H_


/*!\file qdm_tr69c.h
 * \brief This file contains declarations for Modular Software
 *        Execution Environment query functions.
 *
 */

#include "cms.h"

typedef struct
{
   UBOOL8 enable;
   char *URL;
   char *lastConnectedURL;
   char *username;
   char *password;
   UBOOL8 periodicInformEnable;
   UINT32 periodicInformInterval;
   char *parameterKey;
   char *connectionRequestURL;
   char *connectionRequestUsername;
   char *connectionRequestPassword;
   UINT32 CWMPRetryMinimumWaitInterval;
   UINT32 CWMPRetryIntervalMultiplier;
} Tr69cCfg;

typedef struct {
   char url[BUFLEN_256];
   char connReqUser[BUFLEN_256];
   char connReqPwd[BUFLEN_256];
   char user[BUFLEN_256];
   char pwd[BUFLEN_256];
} QdmTr69cMgmtServerCfg;

typedef struct {
   UBOOL8 enable;
   char transferTypeFilter[BUFLEN_16];
   char resultTypeFilter[BUFLEN_16];
   char fileTypeFilter[BUFLEN_1024];
} QdmTr69cXferCompletePolicy;

typedef struct {
   UBOOL8 enable;
   char opTypeFilter[BUFLEN_32];
   char resultTypeFilter[BUFLEN_16];
   char faultCodeFilter[BUFLEN_256];
} QdmTr69cDuStateChgPolicy;

typedef struct {
   char connectionPath[BUFLEN_256];
   char allowedJabberIds[BUFLEN_1024];
   char connReqJabberId[BUFLEN_256];
} QdmTr69cMgmtServerXmppCfg;


#if defined(DMP_BASELINE_1) && defined(DMP_DEVICE2_BASELINE_1)

#define qdmtr69c_getManagementServerCfg(p)   do { \
   if (mdmLibCtx.dataModel == 181)                \
      qdmtr69c_getManagementServerCfg_dev2(p);    \
   else                                           \
      qdmtr69c_getManagementServerCfg_igd(p);     \
   }while (0);

#elif defined(DMP_DEVICE2_BASELINE_1)

#define qdmtr69c_getManagementServerCfg(p) qdmtr69c_getManagementServerCfg_dev2(p)

#else
/* tr98 */
#define qdmtr69c_getManagementServerCfg(p) qdmtr69c_getManagementServerCfg_igd(p)

#endif /* hybrid, TR181 or TR98 */



/** Get the boundIfName of the TR69 Management server object.
 *
 * @param instance (IN)  tr69c instance index.
 * @param ifName  (OUT)  A buffer of at least CMS_IFNAME_LENGTH bytes long.
 *                       On successful return, will contain the bound ifName.
 *                       Note it could also be MDMVS_ANYWAN or MDMVS_ANYLAN.
 * @param ifNameLen (IN) Size of the ifName buffer.
 *
 * @return CmsRet enum.
 */
CmsRet qdmTr69c_getBoundIfNameLocked(UINT32 instance, char *ifName, UINT32 ifNameLen);

CmsRet qdmTr69c_getBoundIfNameLocked_igd(UINT32 instance __attribute__((unused)), char *ifName, UINT32 ifNameLen);

CmsRet qdmTr69c_getBoundIfNameLocked_dev2(UINT32 instance, char *ifName, UINT32 ifNameLen);

#if defined(SUPPORT_DM_LEGACY98)
#define qdmTr69c_getBoundIfNameLocked(i,j,k)   qdmTr69c_getBoundIfNameLocked_igd((i),(j),(k))
#elif defined(SUPPORT_DM_HYBRID)
#define qdmTr69c_getBoundIfNameLocked(i,j,k)   qdmTr69c_getBoundIfNameLocked_igd((i),(j),(k))
#elif defined(SUPPORT_DM_PURE181)
#define qdmTr69c_getBoundIfNameLocked(i,j,k)   qdmTr69c_getBoundIfNameLocked_dev2((i),(j),(k))
#elif defined(SUPPORT_DM_DETECT)
#define qdmTr69c_getBoundIfNameLocked(i,j,k)       (cmsMdm_isDataModelDevice2() ? \
                                     qdmTr69c_getBoundIfNameLocked_dev2((i),(j),(k)) : \
                                     qdmTr69c_getBoundIfNameLocked_igd((i),(j),(k)))
#endif

/** Get the URL of the TR69 Management server object.
 *
 * @param url      (OUT)  A buffer of maximum 256 bytes long.
 *                        On successful return, will contain the URL.
 * @param urlLen   (IN)   Size of the url buffer.
 *
 * @return CmsRet enum.
 */
CmsRet qdmTr69c_getUrlLocked(char *url, UINT32 urlLen);

CmsRet qdmTr69c_getUrlLocked_igd(char *url, UINT32 urlLen);

CmsRet qdmTr69c_getUrlLocked_dev2(char *url, UINT32 urlLen);

#if defined(SUPPORT_DM_LEGACY98)
#define qdmTr69c_getUrlLocked(i,j)   qdmTr69c_getUrlLocked_igd((i),(j))
#elif defined(SUPPORT_DM_HYBRID)
#define qdmTr69c_getUrlLocked(i,j)   qdmTr69c_getUrlLocked_igd((i),(j))
#elif defined(SUPPORT_DM_PURE181)
#define qdmTr69c_getUrlLocked(i,j)   qdmTr69c_getUrlLocked_dev2((i),(j))
#elif defined(SUPPORT_DM_DETECT)
#define qdmTr69c_getUrlLocked(i,j)       (cmsMdm_isDataModelDevice2() ? \
                                     qdmTr69c_getUrlLocked_dev2((i),(j)) : \
                                     qdmTr69c_getUrlLocked_igd((i),(j)))
#endif


/** Get the autonomous transfer policy of the TR69 Management server object.
 *
 * @param policy  (OUT)  Pointer to QdmTr69cXferCompletePolicy structure to receive policy configuration.
 * @return CmsRet enum.
 */
CmsRet qdmTr69c_getAutonXferCompletePolicyLocked(QdmTr69cXferCompletePolicy *policy);
CmsRet qdmTr69c_getAutonXferCompletePolicyLocked_igd(QdmTr69cXferCompletePolicy *policy);
CmsRet qdmTr69c_getAutonXferCompletePolicyLocked_dev2(QdmTr69cXferCompletePolicy *policy);

#if defined(SUPPORT_DM_LEGACY98)
#define qdmTr69c_getAutonXferCompletePolicyLocked(p) qdmTr69c_getAutonXferCompletePolicyLocked_igd((p))
#elif defined(SUPPORT_DM_HYBRID)
#define qdmTr69c_getAutonXferCompletePolicyLocked(p) qdmTr69c_getAutonXferCompletePolicyLocked_igd((p))
#elif defined(SUPPORT_DM_PURE181)
#define qdmTr69c_getAutonXferCompletePolicyLocked(p) qdmTr69c_getAutonXferCompletePolicyLocked_dev2((p))
#elif defined(SUPPORT_DM_DETECT)
#define qdmTr69c_getAutonXferCompletePolicyLocked(p) (cmsMdm_isDataModelDevice2() ? \
                                                      qdmTr69c_getAutonXferCompletePolicyLocked_dev2((p)) : \
                                                      qdmTr69c_getAutonXferCompletePolicyLocked_igd((p)))
#endif

/** Get the DU State Change policy of the TR69 Management server object.
 *
 * @param policy  (OUT)  Pointer to QdmTr69cDuStateChgPolicy structure to receive policy configuration.
 * @return CmsRet enum.
 */
CmsRet qdmTr69c_getDuStateChangePolicyLocked(QdmTr69cDuStateChgPolicy *policy);
CmsRet qdmTr69c_getDuStateChangePolicyLocked_igd(QdmTr69cDuStateChgPolicy *policy);
CmsRet qdmTr69c_getDuStateChangePolicyLocked_dev2(QdmTr69cDuStateChgPolicy *policy);

#if defined(SUPPORT_DM_LEGACY98)
#define qdmTr69c_getDuStateChangePolicyLocked(p) qdmTr69c_getDuStateChangePolicyLocked_igd((p))
#elif defined(SUPPORT_DM_HYBRID)
#define qdmTr69c_getDuStateChangePolicyLocked(p) qdmTr69c_getDuStateChangePolicyLocked_igd((p))
#elif defined(SUPPORT_DM_PURE181)
#define qdmTr69c_getDuStateChangePolicyLocked(p) qdmTr69c_getDuStateChangePolicyLocked_dev2((p))
#elif defined(SUPPORT_DM_DETECT)
#define qdmTr69c_getDuStateChangePolicyLocked(p) (cmsMdm_isDataModelDevice2() ? \
                                                  qdmTr69c_getDuStateChangePolicyLocked_dev2((p)) : \
                                                  qdmTr69c_getDuStateChangePolicyLocked_igd((p)))
#endif

/** Get some parameters from Management server configuration object.
 *
 * @param cfg  (OUT)  Pointer to QdmTr69cMgmtServerCfg structure to receive configuration.
 * @return CmsRet enum.
 */

CmsRet qdmTr69c_getManagementServerCfgLocked(QdmTr69cMgmtServerCfg *cfg);
CmsRet qdmTr69c_getManagementServerCfgLocked_igd(QdmTr69cMgmtServerCfg *cfg);
CmsRet qdmTr69c_getManagementServerCfgLocked_dev2(QdmTr69cMgmtServerCfg *cfg);

#if defined(SUPPORT_DM_LEGACY98)
#define qdmTr69c_getManagementServerCfgLocked(p)    qdmTr69c_getManagementServerCfgLocked_igd((p))
#elif defined(SUPPORT_DM_HYBRID)
#define qdmTr69c_getManagementServerCfgLocked(p)    qdmTr69c_getManagementServerCfgLocked_igd((p))
#elif defined(SUPPORT_DM_PURE181)
#define qdmTr69c_getManagementServerCfgLocked(p)    qdmTr69c_getManagementServerCfgLocked_dev2((p))
#elif defined(SUPPORT_DM_DETECT)
#define qdmTr69c_getManagementServerCfgLocked(p)   (cmsMdm_isDataModelDevice2() ? \
                                                            qdmTr69c_getManagementServerCfgLocked_dev2((p)): \
                                                            qdmTr69c_getManagementServerCfgLocked_igd((p)))
#endif

/** Get XMPP related parameters from Management server configuration object.
 *
 * @param cfg (OUT) Pointer to QdmTr69cMgmtServerXmppCfg structure.
 * @return CmsRet enum.
 */
CmsRet qdmTr69c_getManagementServerXmppCfgLocked_dev2(QdmTr69cMgmtServerXmppCfg *cfg);
CmsRet qdmTr69c_getManagementServerXmppCfgLocked_igd(QdmTr69cMgmtServerXmppCfg *cfg);
CmsRet qdmTr69c_getManagementServerXmppCfgLocked(QdmTr69cMgmtServerXmppCfg *cfg);

#if defined(SUPPORT_DM_LEGACY98)
#define qdmTr69c_getManagementServerXmppCfgLocked(p)    qdmTr69c_getManagementServerXmppCfgLocked_igd((p))
#elif defined(SUPPORT_DM_HYBRID)
#define qdmTr69c_getManagementServerXmppCfgLocked(p)    qdmTr69c_getManagementServerXmppCfgLocked_igd((p))
#elif defined(SUPPORT_DM_PURE181)
#define qdmTr69c_getManagementServerXmppCfgLocked(p)    qdmTr69c_getManagementServerXmppCfgLocked_dev2((p))
#elif defined(SUPPORT_DM_DETECT)
#define qdmTr69c_getManagementServerXmppCfgLocked(p)   (cmsMdm_isDataModelDevice2() ? \
                                                            qdmTr69c_getManagementServerXmppCfgLocked_dev2((p)): \
                                                            qdmTr69c_getManagementServerXmppCfgLocked_igd((p)))
#endif

#endif /* _QDM_TR69C_H_ */



