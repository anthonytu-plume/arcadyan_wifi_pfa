/*
 * <:copyright-BRCM:2016:proprietary:standard
 *
 *    Copyright (c) 2016 Broadcom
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

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/select.h>
#include <sys/types.h>
#include <unistd.h>
#include <signal.h>
#include <sys/time.h>
#include <string.h>
#include <syslog.h>
#include <netinet/in.h>
#include <netdb.h>
#include <linux/if.h>
#include <sys/ioctl.h>
#include <fcntl.h>

#include "cms_util.h"
#include "cms_core.h"
#include "cms_msg.h"
#include "cms_msg_modsw.h"
#include "cms_qdm.h"
#include "cms_params_modsw.h"

#include "bcm_webproto.h"
#include "inc/tr69cdefs.h"
#include "SOAPParser/RPCState_public.h"
#include "bcmLibIF/bcmWrapper.h"
#include "bcmLibIF/bcmConfig.h"
#include "informer_public.h"

#include "cms_linklist.h"
#include "bcm_generic_hal_utils.h"
#include "genutil_bcmstdlib_s.h"


extern void proto_Init(void);  /* in protocol.h */
extern void changeNameSpaceCwmpVersionURL(int version);
extern void handleNotificationLimit(char *notificationLimitName,
                                    int notificationLimitValue,
                                    CmsEventHandler limitInformFunc);
extern void manageableDeviceNotificationLimitFunc(void *handle);
#ifdef SUPPORT_TR69C_VENDOR_RPC
extern void registerVendorSpecificRPCs(void);
extern void unregisterVendorSpecificRPCs(void);
#endif /* SUPPORT_TR69C_VENDOR_RPC */
extern void freeOpReqList(ChangeDuStateOpReqInfo *pOpReqList);
extern UBOOL8 areAllDuStateChangeResponsesReceived
   (ChangeDuStateOpReqInfo *pOpReqList);
#ifdef SUPPORT_TR69C_AUTONOMOUS_TRANSFER_COMPLETE
extern AutonomousFileTransferStats autonomousCompleteStats;
extern UBOOL8 doSendAutonTransferComplete;
extern CmsRet autonomousFileTypeToFileTypeStr(UINT32 fileType, char **fileStr);
extern void freeInitAutonomousCompleteStats(AutonomousFileTransferStats *pAutonomousCompleteStats);
#endif

#ifdef SUPPORT_STUN
extern void stun_configChanged(void);
#endif


/** external data **/
extern int sendGETRPC;              /* send a GetRPCMetods */
extern UBOOL8 rebootingFlag;        /*set if we are doing system reboot or factoryreset*/
extern UBOOL8 needDisconnect;
extern UBOOL8 loggingSOAP;
extern ACSState acsState;
extern int tr69cTerm;
extern const char *RootDevice;
extern LimitNotificationQInfo limitNotificationList;
extern ChangeDuStateOpReqInfo *pAutonResult;
extern eSessionState  sessionState;
extern eXMPPStatus g_XMPPStatus;
extern HttpTask      httpTask;       /* http io desc */

extern void eventLoop(void);  // in eventCms.c
extern void eventLoop_stop(void);
extern void acsState_cleanup(void);
extern void usage(char *progName);
extern CmsEntityId g_eIdTR69C;     // initialized to EID_TR69C (the default)
extern char *g_tr69cTempFile;

/** public data **/
void *msgHandle = NULL;

// This global struct contains the event listeners and CMS tmrHandle, which are
// used by this app and libbcm_webproto.so.  Also, it has callbacks needed by
// libbcm_webproto.so.
WebprotoCB webprotoAppCB;


/* forward declaration */
void getAndRespondSessionStatus(const CmsMsgHeader *msg);
void deregisterEvents(void);
void allResponseReceived(void);
void main_cleanup(SINT32 code);
UBOOL8 checkDuStateChangePolicy(char *operationTypeList, char *failureCodeList);
extern void goSendAutonomousDuStateComplete(void);
extern void delayedTermFunc(void *handle);
extern void tr69c_sigTermHandler(int sig);
static void registerSmdMessageListener(void);
static void registerInterestInEvent(CmsMsgType msgType, UBOOL8 positive, void *msgData, UINT32 msgDataLen);
static void readMessageFromSmd(void *handle);

static void handleDuStateChangeResponse(const CmsMsgHeader *msg);
static void handleAutonDuStateChangeResponse(const CmsMsgHeader *msg);

#ifdef SUPPORT_TR69C_AUTONOMOUS_TRANSFER_COMPLETE
static void handleAutonomousTransferComplete(const CmsMsgHeader *msg);
extern CmsRet autonomousFileTypeToFileTypeStr(UINT32 fileType, char **fileStr);
extern void freeInitAutonomousCompleteStats(AutonomousFileTransferStats *pAutonomousCompleteStats);
extern void goSendAutonomousTransferComplete(void);
extern UBOOL8 checkAutonomousTransferCompletePolicy(UBOOL8 isDownload, UINT32 failureCode, char *fileTypeStr);
#endif

int g_TR069WANIPChanged = -1;
int g_initFinished = FALSE;
UINT32 g_atmDiagRequests = 0;
UBOOL8 g_pingDiagRequested = FALSE;
UBOOL8 g_tracertDiagRequested = FALSE;
UBOOL8 g_uploadDiagRequested = FALSE;
UBOOL8 g_downloadDiagRequested = FALSE;
UBOOL8 g_udpechoDiagRequested = FALSE;
UBOOL8 g_obudpstDiagRequested = FALSE;
UBOOL8 g_serverselectionDiagRequested = FALSE;
UBOOL8 g_ethcableDiagRequested = FALSE;
static int g_req_id = 0;

// Starting in 504L03, tr69c will always open its own server socket.  (No more
// inheriting server socket from smd.)
extern UBOOL8 openConnReqServerSocket;



#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1

/* the extended 2nd entity map */
#if defined(SUPPORT_DM_LEGACY98) || defined(SUPPORT_DM_HYBRID)
const static sOidMap g_OidMapE2E [] =
{
   /* TODO:: open this if needs to enable multiple tr69c supporting in TR98 */

   //{.stdOid = MDMOID_MANAGEMENT_SERVER,                                                .eeOid = MDMOID_E2_MANAGEMENT_SERVER},

   {.stdOid = INVALIDE_MDM_MAX_OID, /* ensure this is the last one!! */                      .eeOid = INVALIDE_MDM_MAX_OID},
};

#else /* Pure TR181 */
const static sOidMap g_OidMapE2E [] =
{
   {.stdOid = MDMOID_TR69C_CFG,                                                        .eeOid = MDMOID_E2_TR69C_CFG},
   {.stdOid = MDMOID_CWMP_MANAGEMENT_SERVER,                                           .eeOid = MDMOID_E2_DEV2_CWMP_MANAGEMENT_SERVER},
   {.stdOid = MDMOID_DEV2_MANAGEMENT_SERVER,                                           .eeOid = MDMOID_E2_DEV2_MANAGEMENT_SERVER},
   {.stdOid = MDMOID_DEV2_MANAGEMENT_SERVER_MANAGEABLE_DEVICE,                         .eeOid = MDMOID_E2_DEV2_MANAGEMENT_SERVER_MANAGEABLE_DEVICE},
   {.stdOid = MDMOID_DEV2_AUTON_XFER_COMPLETE_POLICY,                                  .eeOid = MDMOID_E2_DEV2_AUTON_XFER_COMPLETE_POLICY},
   {.stdOid = MDMOID_DEV2_MANAGEMENT_SERVER_DOWNLOAD_AVAILABILITY,                     .eeOid = MDMOID_E2_DEV2_MANAGEMENT_SERVER_DOWNLOAD_AVAILABILITY},
   {.stdOid = MDMOID_DEV2_MANAGEMENT_SERVER_DOWNLOAD_AVAILABILITY_ANNOUNCEMENT,        .eeOid = MDMOID_E2_DEV2_MANAGEMENT_SERVER_DOWNLOAD_AVAILABILITY_ANNOUNCEMENT},
   {.stdOid = MDMOID_DEV2_MANAGEMENT_SERVER_DOWNLOAD_AVAILABILITY_ANNOUNCEMENT_GROUP,  .eeOid = MDMOID_E2_DEV2_MANAGEMENT_SERVER_DOWNLOAD_AVAILABILITY_ANNOUNCEMENT_GROUP},
   {.stdOid = MDMOID_DEV2_MANAGEMENT_SERVER_DOWNLOAD_AVAILABILITY_QUERY,               .eeOid = MDMOID_E2_DEV2_MANAGEMENT_SERVER_DOWNLOAD_AVAILABILITY_QUERY},
   {.stdOid = MDMOID_DEV2_DU_STATE_CHANGE_COMPL_POLICY,                                .eeOid = MDMOID_E2_DEV2_DU_STATE_CHANGE_COMPL_POLICY},
   {.stdOid = MDMOID_DEV2_MANAGEMENT_SERVER_EMBEDDED_DEVICE,                           .eeOid = MDMOID_E2_DEV2_MANAGEMENT_SERVER_EMBEDDED_DEVICE},
   {.stdOid = MDMOID_DEV2_MANAGEMENT_SERVER_VIRTUAL_DEVICE,                            .eeOid = MDMOID_E2_DEV2_MANAGEMENT_SERVER_VIRTUAL_DEVICE},

   {.stdOid = INVALIDE_MDM_MAX_OID, /* ensure this is the last one!! */                      .eeOid = INVALIDE_MDM_MAX_OID},
};

const static sOidParamMap g_OidParamMapE2E [] =
{
   {
      .oid = MDMOID_DEV2_DEVICE_INFO,
      .pm = {
         {.stdPname = "SerialNumber",                       .eePname = "X_BROADCOM_COM_E2E_SerialNumber"},
         {.stdPname = "ProvisioningCode",                   .eePname = "X_BROADCOM_COM_E2E_ProvisioningCode"}
       }
   },

   {  .oid = INVALIDE_MDM_MAX_OID } /* ensure this is the last one!! */
};

#endif // defined(SUPPORT_DM_LEGACY98) || defined(SUPPORT_DM_HYBRID)


#if defined(BRCM_PKTCBL_SUPPORT)
/* the Blacklist of RpcMethods which aren't supported by tr69c_2 */
const static eRPCMethods g_e2eRpcMethodsBL [] =
{
   rpcUnknown,
   rpcAddObject,
   rpcDeleteObject,
   rpcReboot,
   rpcDownload,
   rpcScheduleDownload,
   rpcUpload,
   rpcGetQueuedTransfers,
   rpcFactoryReset,
   rpcChangeDuState,

   INVALID_MAX_RPC_METHOD /* ensure this is the last one!! */
};
#else // defined(BRCM_PKTCBL_SUPPORT)
/* stub */
const static eRPCMethods g_e2eRpcMethodsBL [] =
{
   //rpcUnknown,

   INVALID_MAX_RPC_METHOD /* ensure this is the last one!! */
};
#endif //defined(BRCM_PKTCBL_SUPPORT)


/*
 *  Function: Test whether the Oid is recognized.
 *               For example, the eeOid is unrecognized for EID_TR69C, vice versa.
 *  Input: Oid
 *  Return: TRUE/FALSE.
 */
UBOOL8 isOidRecognized(MdmObjectId Oid)
{
   const sOidMap *OidMapEe = g_OidMapE2E;
   int i = 0;

   if (EID_TR69C == g_eIdTR69C)
   {
      while(INVALIDE_MDM_MAX_OID != OidMapEe[i].eeOid)
      {
         if (Oid == OidMapEe[i].eeOid)
         {
            cmsLog_debug("Oid(%d) unrecognized!", Oid);
            return FALSE;
         }
         i++;
      }
   }
   else if (EID_TR69C_2 == g_eIdTR69C)
   {
      while(INVALIDE_MDM_MAX_OID != OidMapEe[i].stdOid)
      {
         if (Oid == OidMapEe[i].stdOid)
         {
            cmsLog_debug("Oid(%d) unrecognized!", Oid);
            return FALSE;
         }
         i++;
      }
   }

   return TRUE;
} 


/*
 *  Function: Test whether the pName(parameter name) of the given Oid is recognized.
 *         For example, the "X_BROADCOM_COM_E2E_SerialNumber" is unrecognized for EID_TR69C, vice versa.
 *  Input: Oid -
 *         pName -
 *  Return: TRUE/FALSE.
 */
UBOOL8 isPnameRecognized(MdmObjectId oid, char *pName)
{
   const sOidParamMap *oidParamMapEe = g_OidParamMapE2E;
   int i = 0;

   while(INVALIDE_MDM_MAX_OID != oidParamMapEe[i].oid)
   {
      if (oid == oidParamMapEe[i].oid)
      {
         int j = 0;
         for (j = 0; j < MAX_PARAM_MAP_NUM_PER_OID; j++)
         {
            const sParamMap *pNameMap = NULL;

            pNameMap = &oidParamMapEe[i].pm[j];
            if (!pNameMap->stdPname || !pNameMap->eePname)
               break;
            
            if (((EID_TR69C == g_eIdTR69C) && !cmsUtl_strcmp(pName, pNameMap->eePname)) ||
              ((EID_TR69C_2 == g_eIdTR69C) && !cmsUtl_strcmp(pName, pNameMap->stdPname)))
            {
               cmsLog_debug("Unrecognized! Oid(%d), pName(%s)", oid, pName);
               return FALSE;
            }
         }

         break;
      }
      i++;
   }

   return TRUE;
}


/*
 *  Function: Re-map stdPname(standard parameter) to eePname(extended entity parameter)
 *  Return: eePname(no need to free after use) if it is existed; otherwise, return NULL.
 */
char *stdPname2eePname(MdmObjectId oid, char *stdPname)
{
   if (!stdPname)
      return NULL;

   /* no need to remap for EID_TR69C */
   if (EID_TR69C == g_eIdTR69C)
   {
      return NULL;
   }

   if (EID_TR69C_2 == g_eIdTR69C)
   {
      const sOidParamMap *oidParamMapEe = g_OidParamMapE2E;
      int i = 0;
      while(INVALIDE_MDM_MAX_OID != oidParamMapEe[i].oid)
      {
         if (oid == oidParamMapEe[i].oid)
         {
            int j = 0;

            for (j = 0; j < MAX_PARAM_MAP_NUM_PER_OID; j++)
            {
               const sParamMap *pNameMap = NULL;

               pNameMap = &oidParamMapEe[i].pm[j];
               if (!pNameMap->stdPname)
                  break;

               if (!cmsUtl_strcmp(stdPname, pNameMap->stdPname))
               {
                  cmsLog_debug("Oid(%d), map stdPname(%s) to eePname(%s)", 
                     oid, pNameMap->stdPname, pNameMap->eePname);
                  return pNameMap->eePname;
               }
            }

            break;
         }
         i++;
      }
   }

   /* no need to remap */
   return NULL;
}


/*
 *  Function: Re-map eePname(extended entity parameter) to stdPname(standard parameter)
 *  Return: stdPname(no need to free after use) if it is existed; otherwise, return NULL.
 */
char *eePname2stdPname(MdmObjectId oid, char *eePname)
{
   if (!eePname)
      return NULL;

   /* no need to remap for EID_TR69C */
   if (EID_TR69C == g_eIdTR69C)
   {
      return NULL;
   }

   if (EID_TR69C_2 == g_eIdTR69C)
   {
      const sOidParamMap *oidParamMapEe = g_OidParamMapE2E;
      int i = 0;
      while(INVALIDE_MDM_MAX_OID != oidParamMapEe[i].oid)
      {
         if (oid == oidParamMapEe[i].oid)
         {
            int j = 0;

            for (j = 0; j < MAX_PARAM_MAP_NUM_PER_OID; j++)
            {
               const sParamMap *pNameMap = NULL;

               pNameMap = &oidParamMapEe[i].pm[j];
               if (!pNameMap->eePname)
                  break;

               if (!cmsUtl_strcmp(eePname, pNameMap->eePname))
               {
                  cmsLog_debug("Oid(%d), map eePname(%s) to stdPname(%s)", 
                     oid, pNameMap->eePname, pNameMap->stdPname);
                  return pNameMap->stdPname;
               }
            }

            break;
         }
         i++;
      }
   }

   /* no need to remap */
   return NULL;
}
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1


/*
 *  Function: Re-map stdOid(standard Oid) to eeOid(extended entity Oid)
 *  Return: eeOid if it is existed; otherwise, still return stdOid.
 */
MdmObjectId stdOid2EeOid (MdmObjectId stdOid)
{
#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
   /* no need to remap for EID_TR69C */
   if (EID_TR69C == g_eIdTR69C)
   {
      return stdOid;
   }

   if (EID_TR69C_2 == g_eIdTR69C)
   {
      const sOidMap *OidMapEe;
      int i = 0;
      OidMapEe = g_OidMapE2E;
      while(INVALIDE_MDM_MAX_OID != OidMapEe[i].stdOid)
      {
         if (stdOid == OidMapEe[i].stdOid)
         {
            cmsLog_debug("Map stdOid(%d) to eeOid(%d)", stdOid, OidMapEe[i].eeOid);
            return OidMapEe[i].eeOid;
         }
         i++;
      }
   }
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1

   /* no eeOid for given stdOid, so eeOid == stdOid */
   return stdOid;
}


/*
 *  Function: Re-map eeOid(extended entity Oid) to stdOid(standard Oid)
 *  Return: stdOid if it is existed; otherwise, still return eeOid.
 */
MdmObjectId eeOid2StdOid (MdmObjectId eeOid)
{
#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
   /* no need to remap for EID_TR69C */
   if (EID_TR69C == g_eIdTR69C)
   {
      return eeOid;
   }

   if (EID_TR69C_2 == g_eIdTR69C)
   {
      const sOidMap *OidMapEe;
      int i = 0;
      OidMapEe = g_OidMapE2E;
      while(INVALIDE_MDM_MAX_OID != OidMapEe[i].eeOid)
      {
         if (eeOid == OidMapEe[i].eeOid)
         {
            cmsLog_debug("Map eeOid(%d) to stdOid(%d)", eeOid, OidMapEe[i].stdOid);
            return OidMapEe[i].stdOid;
         }
         i++;
      }
   }
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1

   /* no stdOid for given eeOid, so stdOid == eeOid */
   return eeOid;
}


/*
 *  Function: get standard pathDesc or extended entity pathDesc by fullpath
 *  Return: extended entity pathDesc if it is existed; otherwise, return standard pathDesc.
 */
CmsRet tr69c_fullPathToPathDescriptor(const char *fullpath, MdmPathDescriptor *pathDesc)
{
   CmsRet ret;
   ret = cmsMdm_fullPathToPathDescriptor(fullpath, pathDesc);
   if (CMSRET_SUCCESS != ret)
   {
      return ret;
   }

#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
   if (EID_TR69C_2 == g_eIdTR69C)
   {
      char *pName = NULL;

      pathDesc->oid = stdOid2EeOid(pathDesc->oid);
      if (IS_PARAM_NAME_PRESENT(pathDesc) && 
         ((pName = stdPname2eePname(pathDesc->oid, pathDesc->paramName)) != NULL))
      {
         strncpy(pathDesc->paramName, pName, MAX_MDM_PARAM_NAME_LENGTH);
         pathDesc->paramName[MAX_MDM_PARAM_NAME_LENGTH] = '\0';
      }
   }
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1

   return ret;
}

// Similar to the above tr69c_fullPathToPathDescriptor, but this one returns
// a translated fullpath for second TR69.
// In all cases, caller must free returned fullpath.
CmsRet tr69c_fullPathToXlateFullPath(const char *fullpath, char **xlateFullpath)
{
   CmsRet ret = CMSRET_SUCCESS;

#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
   if (EID_TR69C_2 == g_eIdTR69C)
   {
      // xlate needed.  Convert fullpath to pathDesc, convert oid,
      // then convert back to fullpath.
      MdmPathDescriptor pathDesc = EMPTY_PATH_DESCRIPTOR;
      ret = cmsMdm_fullPathToPathDescriptor(fullpath, &pathDesc);
      if (CMSRET_SUCCESS == ret)
      {
         char *pName = NULL;

         pathDesc.oid = stdOid2EeOid(pathDesc.oid);
         if (IS_PARAM_NAME_PRESENT(&pathDesc) && 
         ((pName = stdPname2eePname(pathDesc.oid, pathDesc.paramName)) != NULL))
         {
            strncpy(pathDesc.paramName, pName, MAX_MDM_PARAM_NAME_LENGTH);
            pathDesc.paramName[MAX_MDM_PARAM_NAME_LENGTH] = '\0';
         }
         return cmsMdm_pathDescriptorToFullPath(&pathDesc, xlateFullpath);
      }
      else
      {
         // we don't know this fullpath, just return a copy in the end (no xlate)
         ret = CMSRET_SUCCESS;
      }
   }
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1

   // no xlate needed, so just make a copy of
   // the original fullpath, which caller must free.
   *xlateFullpath = cmsMem_strdup(fullpath);

   return ret;
}


/*
 *  Function: get standard fullpath by pathDesc
 *  Input: standard pathDesc or extended entity pathDesc
 *  Return: standard fullpath.
 */
CmsRet tr69c_pathDescriptorToStdFullPath(const MdmPathDescriptor *pathDesc, char **fullpath)
{
#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
   if (EID_TR69C_2 == g_eIdTR69C)
   {
      MdmPathDescriptor tmp_pathDesc;
      char *pName = NULL;

      memcpy(&tmp_pathDesc, pathDesc, sizeof(MdmPathDescriptor));
      tmp_pathDesc.oid = eeOid2StdOid(tmp_pathDesc.oid);
      if (IS_PARAM_NAME_PRESENT(&tmp_pathDesc) && 
         ((pName = eePname2stdPname(tmp_pathDesc.oid, tmp_pathDesc.paramName)) != NULL))
      {
         strncpy(tmp_pathDesc.paramName, pName, MAX_MDM_PARAM_NAME_LENGTH);
         tmp_pathDesc.paramName[MAX_MDM_PARAM_NAME_LENGTH] = '\0';
      }
      return cmsMdm_pathDescriptorToFullPath(&tmp_pathDesc, fullpath);
   }
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1

   return cmsMdm_pathDescriptorToFullPath(pathDesc, fullpath);
}

// Similar to the above tr69c_pathDescriptorToStdFullPath, but this one takes
// a translated fullpath and returns a standard fullpath.
// In all cases, caller must free the returned fullpath.
CmsRet tr69c_xlateFullPathToStdFullPath(const char *xlateFullpath, char **fullpath)
{
   CmsRet ret = CMSRET_SUCCESS;

#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
   MdmPathDescriptor pathDesc = EMPTY_PATH_DESCRIPTOR;

   ret = cmsMdm_fullPathToPathDescriptor(xlateFullpath, &pathDesc);
   if (CMSRET_SUCCESS == ret)
   {
      if (EID_TR69C == g_eIdTR69C)
      {
         // no xlate needed. Just check if the path/Oid is recognized
         if ((!IS_PARAM_NAME_PRESENT(&pathDesc) && !isOidRecognized(pathDesc.oid)) ||
              (IS_PARAM_NAME_PRESENT(&pathDesc) && !isPnameRecognized(pathDesc.oid, pathDesc.paramName)))
         {  
            // we don't recognize this xlateFullpath, just return a copy in the end (no xlate)
            ret = CMSRET_SUCCESS_UNRECOGNIZED_DATA_IGNORED;
         }
      }   
      else if (EID_TR69C_2 == g_eIdTR69C)
      {
         // xlate needed.  Convert fullpath to pathDesc, convert oid,
         // then convert back to fullpath.
         if ((!IS_PARAM_NAME_PRESENT(&pathDesc) && isOidRecognized(pathDesc.oid)) ||
              (IS_PARAM_NAME_PRESENT(&pathDesc) && isPnameRecognized(pathDesc.oid, pathDesc.paramName)))
         {
            char *pName = NULL;

            pathDesc.oid = eeOid2StdOid(pathDesc.oid);
            if (IS_PARAM_NAME_PRESENT(&pathDesc) && 
            ((pName = eePname2stdPname(pathDesc.oid, pathDesc.paramName)) != NULL))
            {
               strncpy(pathDesc.paramName, pName, MAX_MDM_PARAM_NAME_LENGTH);
               pathDesc.paramName[MAX_MDM_PARAM_NAME_LENGTH] = '\0';
            }
            return cmsMdm_pathDescriptorToFullPath(&pathDesc, fullpath);
         }

         // we don't recognized this xlateFullpath, just return a copy in the end (no xlate)
         ret = CMSRET_SUCCESS_UNRECOGNIZED_DATA_IGNORED;
      }
   }
   else
   {
      // we don't know this xlateFullpath, just return a copy in the end (no xlate)
      ret = CMSRET_SUCCESS;
   }
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1

   // no xlate needed, so just make a copy of
   // the original fullpath, which caller must free.
   *fullpath = cmsMem_strdup(xlateFullpath);

   return ret;
}


/*
 *  Function: test whether the RpcMethod is supported
 *  Input: RpcMethod
 *  Return: TRUE/FALSE.
 */
UBOOL8 isRpcMethodSupport(eRPCMethods m)
{
   cmsLog_debug("In: RPCMethod(%d)", m);

#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
   const eRPCMethods *RpcMethodsBL = NULL;
   int i = 0;

   if (EID_TR69C_2 == g_eIdTR69C)
   {
      RpcMethodsBL = g_e2eRpcMethodsBL;
      while(INVALID_MAX_RPC_METHOD != RpcMethodsBL[i])
      {
         if (m == RpcMethodsBL[i])
         {
            cmsLog_debug("RPCMethod(%d) not support", m);
            return FALSE;
         }
         i++;
      }
   }
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1

   return TRUE; /* support all by default */
}


// Since tr69c never exits, we don't need to deregister events anymore.  But
// leave it here for the memory leak checkers.
void deregisterEvents(void)
{
   registerInterestInEvent(INFORM_EVENT_BOOT, FALSE, NULL, 0);
   registerInterestInEvent(CMS_MSG_ACS_CONFIG_CHANGED, FALSE, NULL, 0);
   registerInterestInEvent(CMS_MSG_TR69C_CONFIG_CHANGED, FALSE, NULL, 0);
   registerInterestInEvent(CMS_MSG_TR69_ACTIVE_NOTIFICATION, FALSE, NULL, 0);
   registerInterestInEvent(CMS_MSG_WAN_CONNECTION_UP, FALSE, NULL, 0);
   registerInterestInEvent((CmsMsgType) CMS_MSG_RESPONSE_DU_STATE_CHANGE, FALSE, NULL, 0);
   registerInterestInEvent(CMS_MSG_DIAG, FALSE, NULL, 0);
#ifdef SUPPORT_STUN
   registerInterestInEvent(CMS_MSG_STUN_CONFIG_CHANGED, FALSE, NULL, 0);
#endif
#ifdef DMP_DSLDIAGNOSTICS_1
   registerInterestInEvent(CMS_MSG_DSL_LOOP_DIAG_COMPLETE, FALSE, NULL, 0);
#endif
#ifdef DMP_X_BROADCOM_COM_SELT_1
   registerInterestInEvent(CMS_MSG_DSL_SELT_DIAG_COMPLETE, FALSE, NULL, 0);
#endif
}


static void initLoggingFromConfig(UBOOL8 useConfiguredLogLevel)
{
   Tr69cCfgObject *obj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret;

   if ((ret = cmsLck_acquireLockWithTimeout(TR69C_BOOTUP_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
   {
      cmsLog_error("failed to get lock, ret=%d", ret);
      cmsLck_dumpInfo();
      return;
   }

   if ((ret = cmsObj_get(stdOid2EeOid(MDMOID_TR69C_CFG), &iidStack, 0, (void **) &obj)) != CMSRET_SUCCESS)
   {
      cmsLog_error("get of TR69C_CFG object failed, ret=%d", ret);
   }
   else
   {
      if (useConfiguredLogLevel)
      {
         cmsLog_setLevel(cmsUtl_logLevelStringToEnum(obj->loggingLevel));
      }

      cmsLog_setDestination(cmsUtl_logDestinationStringToEnum(obj->loggingDestination));

      loggingSOAP = obj->loggingSOAP;

      cmsObj_free((void **) &obj);
   }

   cmsLck_releaseLock();
}


static void registerSmdMessageListener(void)
{
   SINT32 fd;

   cmsMsg_getEventHandle(msgHandle, &fd);

   if (fd != CMS_INVALID_FD)
   {
      cmsLog_debug("registering fd=%d with listener for messages from smd", fd);
      setListener(fd, readMessageFromSmd, NULL);
   }
   else
   {
      cmsLog_error("Invalid msg comm fd %d", fd);
   }

   return;
}


static void unregisterSmdMessageListener(void)
{
   SINT32 fd;

   cmsMsg_getEventHandle(msgHandle, &fd);

   if (fd != CMS_INVALID_FD)
   {
      cmsLog_debug("unregistering fd=%d with listener for messages from smd", fd);
      stopListener(fd);
   }
   else
   {
      cmsLog_error("Invalid msg comm fd %d", fd);
   }

   return;
}


/** Register or unregister our interest for some event events with smd.
 *
 * If a management entity changes the ACS config, it will send out
 * this notification and we will get it, possibly waking us up.
 *
 * @param msgType (IN) The notification message/event that we are
 *                     interested in or no longer interested in.
 * @param positive (IN) If true, then register, else unregister.
 * @param data     (IN) Any optional data to send with the message.
 * @param dataLength (IN) Length of the data
 */
void registerInterestInEvent(CmsMsgType msgType, UBOOL8 positive, void *msgData, UINT32 msgDataLen)
{
   CmsMsgHeader *msg;
   char *data;
   void *msgBuf;
   char *action __attribute__ ((unused)) = (positive) ? "REGISTER" : "UNREGISTER";
   CmsRet ret;


   if (msgData != NULL && msgDataLen != 0)
   {
      /* for msg with user data */
      if (msgDataLen > CMS_EVENT_INTEREST_MATCH_DATA_MAX_LENGTH)
      {
         cmsLog_error("%s_EVENT_INTEREST for 0x%x invalid dataLen %u",
                      (positive) ? "REGISTER" : "UNREGISTER", msgType,
                      msgDataLen);
         // should also check for NULL termination, but smd checks it before processing.
         return;
      }
      msgBuf = cmsMem_alloc(sizeof(CmsMsgHeader) + msgDataLen, ALLOC_ZEROIZE);
   }
   else
   {
      msgBuf = cmsMem_alloc(sizeof(CmsMsgHeader), ALLOC_ZEROIZE);
   }

   msg = (CmsMsgHeader *)msgBuf;

   /* fill in the msg header */
   msg->type = (positive) ? CMS_MSG_REGISTER_EVENT_INTEREST : CMS_MSG_UNREGISTER_EVENT_INTEREST;
   msg->src = g_eIdTR69C;
   msg->dst = EID_SMD;
   msg->flags_request = 1;
   msg->wordData = msgType;

   if (msgData != NULL && msgDataLen != 0)
   {
      data = (char *) (msg + 1);
      msg->dataLength = msgDataLen;
      (void)memcpy_s(data, msgDataLen, (char *)msgData, msgDataLen);
   }

   /* coverity[tainted_data] Coverity is worried about dataLength, but it is either 0 or sanity checked */
   ret = cmsMsg_sendAndGetReply(msgHandle, msg);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("%s_EVENT_INTEREST for 0x%x failed, ret=%d", action, msgType, ret);
   }
   else
   {
      cmsLog_debug("%s_EVENT_INTEREST for 0x%x succeeded", action, msgType);
   }

   cmsMem_free(msgBuf);

   return;
}


#ifdef DMP_BASELINE_1

/* Copy settings from the MDM into acsState.
 * As a side effect, global variable.
 */
int updateTr69cCfgInfo_igd(void)
{
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   ManagementServerObject *acsCfg = NULL;
   UBOOL8 connReqURLchanged = FALSE;
   CmsRet ret;

   /* This function uses MDM auto-locking. Try to free MDM objects as soon as possible so the
   * MDM lock can be released.
   * It is important that this function do not access any objects in other zones because when this 
   * function is called, ssk/httpd has probably locked its MDM zones and is trying to do something
   * in the tr69 zone. otherwise, it will probably result in a circular deadlock.
   */

   cmsLog_notice("Entered");

   /*
    * Fill in our deviceInfo params only if has not been done before.
    * Once we've filled it in, no need to do it again.  It will not
    * change while the system is still up.
    */
   if (acsState.manufacturer == NULL)
   {
      IGDDeviceInfoObject *deviceInfoObj=NULL;

      if ((ret = cmsObj_get(MDMOID_IGD_DEVICE_INFO, &iidStack, 0, (void **) &deviceInfoObj)) != CMSRET_SUCCESS)
      {
         cmsLog_error("could not get device info object!, ret=%d", ret);
      }
      else
      {
         cmsLog_debug("got deviceInfo object");
         cmsLog_debug("%s/%s/%s/%s", deviceInfoObj->manufacturer, deviceInfoObj->manufacturerOUI, deviceInfoObj->productClass, deviceInfoObj->serialNumber);

         CMSMEM_REPLACE_STRING(acsState.manufacturer, deviceInfoObj->manufacturer);
         CMSMEM_REPLACE_STRING(acsState.manufacturerOUI, deviceInfoObj->manufacturerOUI);
         CMSMEM_REPLACE_STRING(acsState.productClass, deviceInfoObj->productClass);
         CMSMEM_REPLACE_STRING(acsState.serialNumber, deviceInfoObj->serialNumber);

         cmsObj_free((void **) &deviceInfoObj);
      }
   }


   /*
    * Get managment server object.
    */
   INIT_INSTANCE_ID_STACK(&iidStack);
   if ((ret = cmsObj_get(MDMOID_MANAGEMENT_SERVER, &iidStack, 0, (void *) &acsCfg)) != CMSRET_SUCCESS)
   {
      cmsLog_error("get of MANAGEMENT_SERVER failed, ret=%d", ret);
      return 0;
   }

   // IGD data model does not support to disable CWMP
   acsState.enableCWMP = TRUE;

   // Always copy boundIfName to acsState.
   if (acsCfg->X_BROADCOM_COM_BoundIfName != NULL)
   {
      REPLACE_STRING_IF_NOT_EQUAL(acsState.boundIfName,
                                  acsCfg->X_BROADCOM_COM_BoundIfName);
      cmsLog_debug("acsstate.boundIfName=%s <<= acsCfg.boundifname=%s",
                   acsState.boundIfName, acsCfg->X_BROADCOM_COM_BoundIfName);
   }

   // ACS URL
   /* case 1) : tr69c is alive, if URL is changed, we need to update acsState.acsURL, and reset retryCount
    *              to 0.
    *              Because lastConnectedURL can't be changed before cpe received InformResponse from ACS
    *              successfully, we can't reset retryCount at case 3.
    *
    * case 2) : tr69c is exit normally(such as we only have periodic inform, no retry, and out of select time
    *              out) or cpe just boot, when tr69c is launch again for some reason(value change, periodicinform),
    *		     we need to initialize acsState.acsURL.
    *
    * case 3) : we will add  INFORM_EVENT_BOOTSTRAP in this case, because acsState.acsURL will lose
    *               its value when tr69c exit.(we will set the value of acsCfg->lastConnectedURL when we
    *               receive Informresponse)
    *
    */
   if(acsCfg->URL != NULL)
   {
      /*case 1: tr69c is alive, */
      if(acsState.acsURL != NULL)
      {
         if (cmsUtl_strcmp(acsState.acsURL, acsCfg->URL) != 0)
         {
            cmsMem_free(acsState.acsURL);
            acsState.acsURL = cmsMem_strdup(acsCfg->URL);
            acsState.retryCount = 0; //reset retryCount when ACS URL is changed.
            acsState.cwmpVersion = CWMP_VERSION_1_2;
            changeNameSpaceCwmpVersionURL(acsState.cwmpVersion);
            needDisconnect = TRUE;
            cmsLog_debug("acsURL changed, add eIEBootStrap inform event");
         }
      }
      else /*case 2 : cpe just boot or tr69c exit normally*/
      {
         acsState.acsURL = cmsMem_strdup(acsCfg->URL);
      }
      cmsLog_debug("acsState.acsURL=%s", acsState.acsURL);

      /*case 3 */
      if ((acsCfg->lastConnectedURL == NULL) ||
          (cmsUtl_strcmp(acsCfg->lastConnectedURL, acsCfg->URL) != 0))
      {
         addInformEventToList(INFORM_EVENT_BOOTSTRAP);
         cmsLog_debug("setting acsURL for the first time, add eIEBootStrap event to inform list. lastConnectedURL=%s, acsCfg->URL=%s",
         acsCfg->lastConnectedURL, acsCfg->URL);

         /* when bootstrap is sent, parameters on table 5 of TR98 specification
          * needs to be reset back to default Active Notification.
          */
         setDefaultActiveNotification();
      }
   }
   else
   {
      /* if acsURL is not configured, don't bother updating other info yet
       * because they are all related to having a connection with the ACS.
       * When acsURL is configured, tr69c will get CMS_MSG_ACS_CONFIG_CHANGED,
       * and this function will be called again.
       */
      cmsObj_free((void **)&acsCfg);
      return 0;
   }

   // ACS username
   REPLACE_STRING_IF_NOT_EQUAL(acsState.acsUser, acsCfg->username);

   // ACS password
   REPLACE_STRING_IF_NOT_EQUAL(acsState.acsPwd, acsCfg->password);

   // connectionRequestUsername
   REPLACE_STRING_IF_NOT_EQUAL(acsState.connReqUser, acsCfg->connectionRequestUsername);

   // connectionRequestPassword
   REPLACE_STRING_IF_NOT_EQUAL(acsState.connReqPwd, acsCfg->connectionRequestPassword);

   // Periodic Inform Interval and Time
   if (acsState.informInterval != acsCfg->periodicInformInterval ||
       cmsUtl_strcmp(acsCfg->periodicInformTime, acsState.informTime))
   {
      acsState.informInterval = acsCfg->periodicInformInterval;
      CMSMEM_REPLACE_STRING(acsState.informTime, acsCfg->periodicInformTime);

      if (acsState.informEnable == TRUE)
      {
         cancelPeriodicInform();
         resetPeriodicInform(acsCfg->periodicInformTime,
                             acsCfg->periodicInformInterval);
      }
   }

   // Periodic Inform Enable
   if (acsState.informEnable != acsCfg->periodicInformEnable)
   {
      acsState.informEnable = acsCfg->periodicInformEnable;
      if (acsState.informEnable == TRUE)
      {
         resetPeriodicInform(acsCfg->periodicInformTime,
                             acsCfg->periodicInformInterval);
         cmsLog_debug("periodic inform is now enabled, add event INFORM_EVENT_PERIODIC");
      }
      else
      {
         cancelPeriodicInform();
      }
   }

   /* ManageableDeviceNotificationLimit.  Update limitNotificationList. */
   if (acsCfg->manageableDeviceNotificationLimit != 0)
   {
      handleNotificationLimit("InternetGatewayDevice.ManagementServer.ManageableDeviceNumberOfEntries",
                              (int)acsCfg->manageableDeviceNotificationLimit,manageableDeviceNotificationLimitFunc);
   }

   cmsObj_free((void **)&acsCfg);

   // connectionRequestURL
   connReqURLchanged = updateConnectionRequestURL_igd(acsState.boundIfName);

   cmsLog_debug("Exit");
   return connReqURLchanged;
}


// update Connection Request information from the MDM into acsState.
void updateConnectionRequestInfo_igd(void)
{
   CmsRet ret;

   if ((ret = cmsLck_acquireLockWithTimeout(TR69C_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not get lock, ret=%d", ret);
   }
   else
   {
      InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
      ManagementServerObject *acsCfg = NULL;

      if ((ret = cmsObj_get(MDMOID_MANAGEMENT_SERVER, &iidStack, OGF_NO_VALUE_UPDATE, (void *) &acsCfg)) != CMSRET_SUCCESS)
      {
         cmsLog_error("get of MANAGEMENT_SERVER failed, ret=%d", ret);
      }
      else
      {
         // connectionRequestUsername
         REPLACE_STRING_IF_NOT_EQUAL(acsState.connReqUser, acsCfg->connectionRequestUsername);

         // connectionRequestPassword
         REPLACE_STRING_IF_NOT_EQUAL(acsState.connReqPwd, acsCfg->connectionRequestPassword);

         cmsObj_free((void **)&acsCfg);
      }

      cmsLck_releaseLock();
   }
}

#endif /* DMP_BASELINE_1  */

void updateConnectionRequestInfo(void)
{
#if defined(SUPPORT_DM_LEGACY98)
   updateConnectionRequestInfo_igd();
#elif defined(SUPPORT_DM_HYBRID)
   updateConnectionRequestInfo_igd();
#elif defined(SUPPORT_DM_PURE181)
   updateConnectionRequestInfo_dev2();
#elif defined(SUPPORT_DM_DETECT)
   if (cmsMdm_isDataModelDevice2())
      updateConnectionRequestInfo_dev2();
   else
      updateConnectionRequestInfo_igd();
#endif
}


// This function updates tr69c app settings (connectionRequestAuthentication
// and loggingSOAP).  Different than updating the Device.ManagementServer
// settings and sync'ing with acsState, which is done by updateTr69cCfgInfo.
void updateTr69cAppConfig(void)
{
   CmsRet ret;

   if ((ret = cmsLck_acquireLockWithTimeout(TR69C_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not get lock, ret=%d", ret);
   }
   else
   {
      InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
      Tr69cCfgObject *tr69cCfg = NULL;

      if ((ret = cmsObj_get(stdOid2EeOid(MDMOID_TR69C_CFG), &iidStack, 0, (void *) &tr69cCfg)) != CMSRET_SUCCESS)
      {
         cmsLog_error("get of TR69C_CFG failed, ret=%d", ret);
      }
      else
      {
         loggingSOAP = tr69cCfg->loggingSOAP;
         acsState.noneConnReqAuth = (tr69cCfg->connectionRequestAuthentication == TRUE) ? 0 : 1;
         cmsObj_free((void **) &tr69cCfg);
      }

      cmsLck_releaseLock();
   }
}


// This was the code that got executed as a result of CMS_MSG_SYSTEM_BOOT.
// But since this message is not sent in BDK, this function will be called
// on tr69c startup, so it works the same for CMS and BDK.
void setSystemBootState(void)
{
   cmsLog_notice("adding proper event(s) to informEvList");

   /* according to TR69c spec, after reboot event, the session retry count
      must be set to 0. */
   acsState.retryCount = 0;

   /* system just booted up */
   addInformEventToList(INFORM_EVENT_BOOT);

#ifdef SUPPORT_TR69C_AUTONOMOUS_TRANSFER_COMPLETE
   /* It is possible system boots after an image download */
   {
      CmsImageTransferStats stats;
      char *fileTypeStr=NULL;
      UBOOL8 sendNotification;
      CmsRet ret;

      ret = cmsImg_getImageTransferStats(&stats);
      if (ret == CMSRET_SUCCESS)
      {
         if (autonomousFileTypeToFileTypeStr(stats.fileType,&fileTypeStr) != CMSRET_SUCCESS)
         {
            cmsLog_error("Autonomous file tranfer complete, fileType not supported %d",stats.fileType);
            return;
         }
         sendNotification = checkAutonomousTransferCompletePolicy(stats.isDownload,stats.faultCode,fileTypeStr);
         if (sendNotification)
         {
            addInformEventToList(INFORM_EVENT_AUTON_TRANSFER_COMPLETE);
            doSendAutonTransferComplete = TRUE;
         }
      }
   }
#endif /* SUPPORT_TR69C_AUTONOMOUS_TRANSFER_COMPLETE */
}


void readMessageFromSmd(void *handle)
{
   CmsMsgHeader *msg;
   CmsRet ret;
   int count __attribute__ ((unused)) = 0;
   int timeout, needInform;

   if (handle == NULL)
   {
      timeout = 0;
   }
   else
   {
      timeout = *(int*)handle;
   }

   /*
    * At startup, call receiveWithTimeout with a timeout of BOOTUP_MSG_RECEIVE_TIMEOUT.
    * After the first message is used, timeout is 0.
    * There should already be a message waiting for me.
    */
   while ((ret = cmsMsg_receiveWithTimeout(msgHandle, &msg, timeout)) == CMSRET_SUCCESS)
   {
      timeout = 0;
      switch((UINT32) msg->type)
      {
      case CMS_MSG_SYSTEM_BOOT:
         // Nothing needs to be done for this message.  See setSystemBootState();
         break;

      case CMS_MSG_ACS_CONFIG_CHANGED:
         cmsLog_notice("got ACS config changed");

         /* updateTR69cCfgInfo adds inform event to list if necessary */
         g_TR069WANIPChanged = 0;
         needInform = updateTr69cCfgInfo();

         if (!acsState.enableCWMP) // disable CWMP => stop tr69c
         {
            eventLoop_stop();
         }
         else if (!IS_EMPTY_STRING(acsState.acsURL))  // no point in doing anything if acsURL is not set
         {
            if (!IS_EMPTY_STRING(acsState.connReqURL))
            {
               delayAccessToMdm(3);
               if (g_initFinished == FALSE)
               {
                  cmsLog_debug("newly config'd ACS intf is up, start informer now");
                  initInformer();
               }
               else if (needInform)
               {
                  sendInform(NULL);
               }
            }
         }

         break;

      case CMS_MSG_TR69C_CONFIG_CHANGED:
         updateTr69cAppConfig();
         break;

#ifdef SUPPORT_STUN
      case CMS_MSG_STUN_CONFIG_CHANGED:
         cmsLog_debug("got STUN config changed");
         stun_configChanged();
      break;
#endif

      case CMS_MSG_TR69_ACTIVE_NOTIFICATION:
         cmsLog_notice("got CMS_MSG_TR69_ACTIVE_NOTIFICATION");
         delayAccessToMdm(3);  // extra delay to avoid deadlock
         updateTr69cCfgInfo();

         // determine if the changes in the MDM were not made by ACS/tr69c.
         {
            UINT32  numChangedParams = 0;
            UINT32  realNumChangedParams = 0;
            char  **arrayChangedParams = NULL;

            cmsPhl_getChangedParams(&arrayChangedParams, &numChangedParams);
            if (numChangedParams > 0)
            {
               realNumChangedParams = bcmwrap_filterChangedParams(arrayChangedParams, numChangedParams);
               if (realNumChangedParams > 0)
               {
                  addInformEventToList(INFORM_EVENT_VALUE_CHANGE);
                  if (g_initFinished)
                     sendInform(NULL);
               }

               cmsUtl_freeArrayOfStrings(&arrayChangedParams, realNumChangedParams);
            }
         }
         break;

      case CMS_MSG_WAN_CONNECTION_UP:
      {
         char *data = (char *) (msg+1);

         if (msg->dataLength == 0)
         {
            cmsLog_error("invalid dataLength 0 for CMS_MSG_WAN_CONNECTION_UP");
            break;
         }

         // We also receive this message when LAN intf configured with DHCP receives IP addr.
         cmsLog_notice("got WAN_CONNECTION_UP msg, data=%s", data);

#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
         // In BDK mode, each tr69c will get this message becasue message routing path(smd -> tr69_md -> tr69c)
         // cannot support forwarding with the specific interest(wan ifname) like in CMS.
         // So, here ignore the message which is not from the bound WAN.
         if (cmsUtl_strcmp(acsState.boundIfName, data) && 
             cmsUtl_strcmp(acsState.boundIfName, MDMVS_ANY_WAN))
         {
            cmsLog_debug("ignore WAN_CONNECTION_UP msg, data=%s, boundIfName=%s", data, acsState.boundIfName);
            break;
         }
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1

         g_TR069WANIPChanged = 0;
         updateTr69cCfgInfo();

         if (!IS_EMPTY_STRING(acsState.acsURL))  // no point in doing anything if acsURL is not set
         {
            if (!IS_EMPTY_STRING(acsState.connReqURL))
            {
               if (g_initFinished == FALSE)
               {
                  cmsLog_debug("ACS intf has come up for first time, start informer now");
                  initInformer();
               }
               else
               {
                  cmsLog_debug("ACS intf up (second+ time)");

                  // Our ACS Wan connection could have gone down and then up and
                  // got a new IP address, or some other WAN connection has come up.
                  // updateTr69cCfgInfo will check that and indicate by setting
                  // g_TR069WANIPChanged.
                  if (g_TR069WANIPChanged == 1)
                  {
                     addInformEventToList(INFORM_EVENT_VALUE_CHANGE);
                     sendInform(NULL);
                  }
               }
            }
         }
         break;
      }

      case CMS_MSG_SET_LOG_LEVEL:
         cmsLog_debug("got set log level to %d", msg->wordData);
         cmsLog_setLevel(msg->wordData);
         if ((ret = cmsMsg_sendReply(msgHandle, msg, CMSRET_SUCCESS)) != CMSRET_SUCCESS)
         {
            cmsLog_error("send response for msg 0x%x failed, ret=%d", msg->type, ret);
         }
         break;

      case CMS_MSG_SET_LOG_DESTINATION:
         cmsLog_debug("got set log destination to %d", msg->wordData);
         cmsLog_setDestination(msg->wordData);
         if ((ret = cmsMsg_sendReply(msgHandle, msg, CMSRET_SUCCESS)) != CMSRET_SUCCESS)
         {
            cmsLog_error("send response for msg 0x%x failed, ret=%d", msg->type, ret);
         }
         break;

      case CMS_MSG_PING_STATE_CHANGED:
         // if the ACS requested a ping diagnostic, then send inform to ACS.
         // Starting with 504L02P1, PING_STATE_CHANGED is always sent to tr69c
         // even if tr69c did not request it, e.g. started by httpd.  But if
         // it is a "ping in progress" msg, it is not sent to tr69c, so no
         // need to check that here.
         cmsLog_notice("got CMS_MSG_PING_STATE_CHANGED, pingDiagRequested=%d", g_pingDiagRequested);
         if (g_pingDiagRequested)
         {
            g_pingDiagRequested = FALSE;
            addInformEventToList(INFORM_EVENT_DIAGNOSTICS_COMPLETE);
            if (g_initFinished)
               sendInform(NULL);
         }
         break;

      case CMS_MSG_TRACERT_STATE_CHANGED:
         // See comments in the ping diag case above.
         cmsLog_notice("got CMS_MSG_TRACERT_STATE_CHANGED, tracertDiagRequested=%d", g_tracertDiagRequested);
         if (g_tracertDiagRequested)
         {
            g_tracertDiagRequested = FALSE;
            addInformEventToList(INFORM_EVENT_DIAGNOSTICS_COMPLETE);
            if (g_initFinished)
               sendInform(NULL);
         }
         break;

      case CMS_MSG_UPLOAD_DIAG_COMPLETE:
         // if the ACS requested an upload diagnostic, then send inform to ACS.
         // Starting with 504L02P1, UPLOAD_DIAG_COMPLETE is always sent to tr69c
         // even if tr69c did not request it.
         cmsLog_notice("got CMS_MSG_UPLOAD_DIAG_COMPLETE, uploadDiagRequested=%d", g_uploadDiagRequested);
         if (g_uploadDiagRequested)
         {
            g_uploadDiagRequested = FALSE;
            addInformEventToList(INFORM_EVENT_DIAGNOSTICS_COMPLETE);
            if (g_initFinished)
               sendInform(NULL);
         }
         break;

      case CMS_MSG_DOWNLOAD_DIAG_COMPLETE:
         // See comments above.
         cmsLog_notice("got CMS_MSG_DOWNLOAD_DIAG_COMPLETE, downloadDiagRequested=%d", g_downloadDiagRequested);
         if (g_downloadDiagRequested)
         {
            g_downloadDiagRequested = FALSE;
            addInformEventToList(INFORM_EVENT_DIAGNOSTICS_COMPLETE);
            if (g_initFinished)
               sendInform(NULL);
         }
         break;

      case CMS_MSG_UDPECHO_DIAG_COMPLETE:
         // See comments above.
         cmsLog_notice("got CMS_MSG_UDPECHO_DIAG_COMPLETE, udpechoDiagRequested=%d", g_udpechoDiagRequested);
         if (g_udpechoDiagRequested)
         {
            g_udpechoDiagRequested = FALSE;
            addInformEventToList(INFORM_EVENT_DIAGNOSTICS_COMPLETE);
            if (g_initFinished)
               sendInform(NULL);
         }
         break;

      case CMS_MSG_OBUDPST_DIAG_COMPLETE:
         // See comments above.
         cmsLog_notice("got CMS_MSG_OBUDPST_DIAG_COMPLETE, obudpstDiagRequested=%d", g_obudpstDiagRequested);
         if (g_obudpstDiagRequested)
         {
            g_obudpstDiagRequested = FALSE;
            addInformEventToList(INFORM_EVENT_DIAGNOSTICS_COMPLETE);
            if (g_initFinished)
               sendInform(NULL);
         }
         break;

      case CMS_MSG_SERVERSELECTION_DIAG_COMPLETE:
         // See comments above.
         cmsLog_notice("got CMS_MSG_SERVERSELECTION_DIAG_COMPLETE, serverselectionDiagRequested=%d", g_serverselectionDiagRequested);
         if (g_serverselectionDiagRequested)
         {
            g_serverselectionDiagRequested = FALSE;
            addInformEventToList(INFORM_EVENT_DIAGNOSTICS_COMPLETE);
            if (g_initFinished)
               sendInform(NULL);
         }
         break;

      case CMS_MSG_ETHCABLE_DIAG_COMPLETE:
         // See comments above.
         cmsLog_notice("got CMS_MSG_ETHCABLE_DIAG_COMPLETE, ethcableDiagRequested=%d", g_ethcableDiagRequested);
         if (g_ethcableDiagRequested)
         {
            g_ethcableDiagRequested = FALSE;
            addInformEventToList(INFORM_EVENT_DIAGNOSTICS_COMPLETE);
            if (g_initFinished)
               sendInform(NULL);
         }
         break;

      case CMS_MSG_DIAG:
         // This msg is obsolete.  See PING_STATE_CHANGED and DIAG_COMPLETE
         // messages above.
         cmsLog_debug("got CMS_MSG_DIAG");
         addInformEventToList(INFORM_EVENT_DIAGNOSTICS_COMPLETE);
         if (g_initFinished)
            sendInform(NULL);
         break;

#ifdef DMP_DEVICE2_ATMLOOPBACK_1
      case CMS_MSG_ATM_OAM_DIAG_COMPLETE:
         cmsLog_debug("got CMS_MSG_ATM_OAM_DIAG_COMPLETE");
         if (g_atmDiagRequests)
         {
            g_atmDiagRequests--;
            addInformEventToList(INFORM_EVENT_DIAGNOSTICS_COMPLETE);
            if (g_initFinished)
               sendInform(NULL);
         }
         break;
#endif

#ifdef DMP_DSLDIAGNOSTICS_1
      case CMS_MSG_DSL_LOOP_DIAG_COMPLETE:
         cmsLog_debug("got CMS_MSG_DSL_LOOP_DIAG_COMPLETE");
         addInformEventToList(INFORM_EVENT_DIAGNOSTICS_COMPLETE);
         if (g_initFinished)
            sendInform(NULL);
         break;
#endif /* DMP_DSLDIAGNOSTICS_1  */
#ifdef DMP_X_BROADCOM_COM_SELT_1
      case CMS_MSG_DSL_SELT_DIAG_COMPLETE:
         cmsLog_debug("got CMS_MSG_DSL_SELT_DIAG_COMPLETE");
         addInformEventToList(INFORM_EVENT_DIAGNOSTICS_COMPLETE);
         if (g_initFinished)
            sendInform(NULL);
         break;
#endif /* DMP_X_BROADCOM_COM_SELT_1   */
      case CMS_MSG_TR69_GETRPCMETHODS_DIAG:
         addInformEventToList(INFORM_EVENT_PERIODIC);
         if (g_initFinished)
            sendInform(NULL);
         sendGETRPC = 1;
         cmsLog_debug("got CMS_MSG_TR69_GETRPCMETHODS_DIAG");
         break;

      case CMS_MSG_MANAGEABLE_DEVICE_NOTIFICATION_LIMIT_CHANGED:
         if (acsState.dataModel == DATA_MODEL_TR98)
         {
            /* coverity[underflow] handleNotificationLimit will sanity check arg 2 */
            handleNotificationLimit("InternetGatewayDevice.ManagementServer.ManageableDeviceNumberOfEntries",
                                    (int)msg->wordData,manageableDeviceNotificationLimitFunc);
         }
         else
         {
            /* coverity[underflow] handleNotificationLimit will sanity check arg 2 */
            handleNotificationLimit("Device.ManagementServer.ManageableDeviceNumberOfEntries",
                                    (int)msg->wordData,manageableDeviceNotificationLimitFunc);
         }
         break;

#ifdef SUPPORT_DEBUG_TOOLS
      case CMS_MSG_MEM_DUMP_STATS:
         cmsMem_dumpMemStats();
         break;
#endif

#ifdef CMS_MEM_LEAK_TRACING
      case CMS_MSG_MEM_DUMP_TRACEALL:
         cmsMem_dumpTraceAll();
         break;

      case CMS_MSG_MEM_DUMP_TRACE50:
         cmsMem_dumpTrace50();
         break;

      case CMS_MSG_MEM_DUMP_TRACECLONES:
         cmsMem_dumpTraceClones();
         break;
#endif

      case CMS_MSG_RESPONSE_DU_STATE_CHANGE:
         cmsLog_debug("got CMS_MSG_RESPONSE_DU_STATE_CHANGE");
         if (acsState.duStateOpList == NULL)
         {
            /* the DU state change is trigger by other management application and not TR69 ACS */
            handleAutonDuStateChangeResponse(msg);
         }
         else
         {
            handleDuStateChangeResponse(msg);
         }
         break;

      case CMS_MSG_GET_TR69C_SESSION_STATUS:
         cmsLog_debug("got CMS_MSG_IS_TR69C_SESSION_ENDED");
         getAndRespondSessionStatus(msg);
         break;

#ifdef SUPPORT_TR69C_AUTONOMOUS_TRANSFER_COMPLETE
      case CMS_MSG_AUTONOMOUS_TRANSFER_COMPLETE:
         cmsLog_debug("got CMS_MSG_AUTONOMOUS_TRANSFER_COMPLETE");
         handleAutonomousTransferComplete(msg);
         break;
#endif

      case CMS_MSG_XMPP_CONNECTION_UP:
         cmsLog_debug("got CMS_MSG_XMPP_CONNECTION_UP");
         g_XMPPStatus = XMPP_STATUS_UP;
         break;

      case CMS_MSG_XMPP_REQUEST_SEND_CONNREQUEST_EVENT:
         cmsLog_debug("got XMPP_REQUEST_SEND_CONNREQUEST_EVENT");

         /* send Inform doesn not return anything, so I will do some checking here first.
          * There are several reason request cannot be sent out: session is ongoing,
          * ACS configuration is not set.
          */
         if ((isAcsConnected() || (acsState.acsURL == NULL) || acsState.acsURL[0] == '\0'))
         {
            if ((ret = cmsMsg_sendReply(msgHandle, msg, CMSRET_REQUEST_DENIED)) != CMSRET_SUCCESS)
            {
               cmsLog_error("send response (request denied) for msg 0x%x failed, ret=%d", msg->type, ret);
            }
         }
         else
         {
            addInformEventToList(INFORM_EVENT_CONNECTION_REQUEST);
            if (g_initFinished)
               sendInform(NULL);
            if ((ret = cmsMsg_sendReply(msgHandle, msg, CMSRET_SUCCESS)) != CMSRET_SUCCESS)
            {
               cmsLog_error("send response (request fulfilled) for msg 0x%x failed, ret=%d", msg->type, ret);
            }
         }
         break;

      default:
         cmsLog_error("unrecognized msg 0x%x from 0x%" PRIx64 " (flags=0x%x)",
                      msg->type, msg->src, msg->flags.all);
         break;
      }

      CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
   }

   if (ret == CMSRET_DISCONNECTED)
   {
      if (tr69cTerm == 0)
      {
         CmsRet r2;
         if (!cmsFil_isFilePresent(SMD_SHUTDOWN_IN_PROGRESS))
         {
            cmsLog_error("lost connection to smd, exiting now.");
         }
         unregisterSmdMessageListener();
#ifdef SUPPORT_TR69C_VENDOR_RPC
         unregisterVendorSpecificRPCs();
#endif /* SUPPORT_TR69C_VENDOR_RPC */
         tr69cTerm = 1;
         r2 = cmsTmr_set(webprotoAppCB.tmrHandle, delayedTermFunc, 0, DELAYED_TERMINAL_ACTION_DELAY, "sig_delayed_proc");
         if (r2 != CMSRET_SUCCESS)
         {
            cmsLog_error("setting delayed signal processing timer failed, ret=%d", r2);
         }
      }
   }
}

#define START_UP_ARGS "v:m:e:u:i:b:r:of:I:dx"
int main(int argc, char** argv)
{
   SINT32      c, logLevelNum;
   SINT32      shmId=UNINITIALIZED_SHM_ID;
   CmsLogLevel logLevel=DEFAULT_LOG_LEVEL;
   UBOOL8      useConfiguredLogLevel=TRUE;
   int         distributedTr69Comp=0;
   const char *busName = NULL;
   char       *interestedConfigId=NULL;   // for dual-tr69 support
   int         instanceID = 1;
   int         bootLaunched = 1;
   CmsRet      ret;


   /* First, parse the instanceID to determine whether it is EID_TR69C or EID_TR69C_2 */
   while ((c = getopt(argc, argv, START_UP_ARGS)) != -1)
   {
      switch(c)
      {
         case 'v':
            logLevelNum = atoi(optarg);
            if (logLevelNum == 0)
            {
               logLevel = LOG_LEVEL_ERR;
            }
            else if (logLevelNum == 1)
            {
               logLevel = LOG_LEVEL_NOTICE;
            }
            else
            {
               logLevel = LOG_LEVEL_DEBUG;
            }
            useConfiguredLogLevel = FALSE;
            break;

         case 'I':
            instanceID = atoi(optarg);
            if (1 == instanceID)
            {
               g_eIdTR69C = EID_TR69C;
               g_tr69cTempFile = TR69C_TEMP_FILE;
            }
#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
            else if (2 == instanceID)
            {
               g_eIdTR69C = EID_TR69C_2;
               g_tr69cTempFile = TR69C_TEMP_FILE_2;
            }
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
            else
            {
               printf("Unsupported! instanceID %d\n", instanceID);
               exit(1);
            }

            break;

         default:
            break;
      }
   }
   optind = 1; /* reset optind for parsing args from the beginning again */

   cmsLog_init(g_eIdTR69C); /* auto get AppName from EntityInfo */
   cmsLog_setHeaderMask(CMSLOG_HDRMASK_APPNAME|
                        CMSLOG_HDRMASK_THREAD_ID|
                        CMSLOG_HDRMASK_LEVEL|
                        CMSLOG_HDRMASK_TIMESTAMP|
                        CMSLOG_HDRMASK_LOCATION);
   cmsLog_setLevel(logLevel);

   cmsLog_notice("Entered: instanceID=%d, eId=0x%" PRIx64, instanceID, g_eIdTR69C);

   /* parse command line args */
   while ((c = getopt(argc, argv, START_UP_ARGS)) != -1)
   {
      switch(c)
      {
         case 'm':
            shmId = atoi(optarg);
            break;

         case 'o':
            // openConnReqServerSocket is already TRUE by default, leaving
            // this option here for backward compat.
            openConnReqServerSocket = TRUE;
            break;

         case 'd':
            distributedTr69Comp = 1;
            break;

         case 'v':
         case 'I':
            /* has been parsed in the first round of getopt, just a stub to avoid hitting the default error handler */
            break;

         // -x means tr69c is not launched on boot
         // which means the sysmgmt should be ready, no need to wait
         case 'x':
            bootLaunched = 0;
            break;

         default:
            usage(argv[0]);
            break;
      }
   }

   bcmwrap_initSnoopRBT();

   // register callback funcs needed by libbcm_webproto
   // This struct contains listeners and CMS tmrHandle
   memset(&webprotoAppCB, 0, sizeof(webprotoAppCB));
   cmsTmr_init(&(webprotoAppCB.tmrHandle));
   webprotoAppCB.listeners = NULL;
   webprotoAppCB.getAcsUrl = webproto_getAcsUrl;
   webprotoAppCB.getRedirectUrl = webproto_getRedirectUrl;
   webprotoAppCB.getFault = webproto_getFault;
   webprotoAppCB.setFault = webproto_setFault;
   webprotoAppCB.getWanState = getWanState;
   webprotoAppCB.isTimeSynchronized = isTimeSynchronized;
   webprotoAppCB.establishConnection = www_EstablishConnection;
   webproto_setCallbacks(&webprotoAppCB);

   /*
    * Detach myself from the terminal so I don't get any control-c/sigint.
    * On the desktop, it is smd's job to catch control-c and exit.
    * When tr69c detects that smd has exited, tr69c will also exit.
    */
   if (setsid() == -1)
   {
      cmsLog_error("Could not detach from terminal");
   }
   else
   {
      cmsLog_debug("detached from terminal");
   }

   /* set signal masks */
   signal(SIGPIPE, SIG_IGN); /* Ignore SIGPIPE signals */
   signal(SIGTERM, tr69c_sigTermHandler);
   signal(SIGINT, tr69c_sigTermHandler);

#ifdef USE_DMALLOC
/*
# basic debugging for non-freed memory
0x403       --   log-stats, log-non-free, check-fence

# same as above plus heap check
0xc03       -- log-stats, log-non-free, check-fence, check-heap

# same as above plus error abort
0x400c0b    -- log-stats, log-non-free, log-trans, check-fence, check-heap, error-abort

# debug with extensive checking (very extensive)
0x700c2b    -- log-stats, log-non-free, log-trans, log-admin, check-fence,
               check-heap, realloc-copy, free-blank, error-abort

Just replace the hex number below to change the dmalloc option,
eg. change "debug=0x403,log=gotToSyslog" to "debug=0x400c0b,log=gotToSyslog for more
checking.
*/

   // setup dmalloc options:   log_unfree is called in period inform for now.
   dmalloc_debug_setup("debug=0x700c2b,log=goToSyslog");
   printf("\n*** DMALLOC Initialized***\n");
#endif // USE_DMALLO

   // Note that in 504L01 and 504L02, in BDK mode, tr69c ran in the sysmgmt component.
   // Starting in 504L03, in BDK mode, tr69c runs in the tr69 component.
   busName = distributedTr69Comp ? TR69_MSG_BUS : SMD_MESSAGE_ADDR;
   cmsLog_notice("calling cmsMsg_init with eid=0x%" PRIx64 " busName=%s", g_eIdTR69C, busName);
   if ((ret = cmsMsg_initOnBus(g_eIdTR69C, 0, busName, &msgHandle)) != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsMsg_init failed, ret=%d", ret);
      return 0;
   }

   if (distributedTr69Comp)
   {
      MdmInitConfig mdmConfig;
      if (bootLaunched)
      {
         // TODO: This is a bit of a mess, to be cleaned up later.
         // tr69_md starts before sysmgmt_md so that Device.ManagementServer
         // can appear on the Bus in case any code in sysmgmt tries to access it.
         // But we have to delay any access to sysmgmt MDM until after sysmgmt
         // is fully started.
         cmsLog_notice("wait 20 seconds for sysmgmt to come up...");
         sleep(20);
         // If for some strange reason we reboot the system during the 20 second
         // sleep, tr69c will be sent a SIGTERM, which causes us to return
         // from this sleep.  Check for tr69cTerm and exit immediately.
         // Do not attach to MDM.
         if (tr69cTerm)
         {
            cmsLog_notice("got tr69cTerm during init, exit immediately");
            exit(0);
         }
      }

      cmsLog_notice("calling BDK cmsMdm_init with shmId=%d", shmId);
      // Because we are attaching to existing MDM, we can leave most of the
      // mdmConfig empty.
      memset(&mdmConfig, 0, sizeof(MdmInitConfig));
      mdmConfig.eid = g_eIdTR69C;
      mdmConfig.accessBit = NDA_ACCESS_TR69C;
      mdmConfig.shmAttachAddr = (void *) MDM_SHM_ATTACH_ADDR_TR69;
      mdmConfig.lockKeyOffset = TR69_KEY_OFFSET;
      ret = cmsMdm_initWithConfig(&mdmConfig, msgHandle, &shmId);
   }
   else
   {
      // CMS classic Monolithic MDM init
      cmsLog_notice("calling CMS classic cmsMdm_init with shmId=%d", shmId);
      ret = cmsMdm_initWithAcc(g_eIdTR69C, NDA_ACCESS_TR69C, msgHandle, &shmId);
   }

   if (ret != CMSRET_SUCCESS)
   {
      cmsMsg_cleanup(&msgHandle);
      cmsLog_error("cmsMdm_init error ret=%d", ret);
      return 0;
   }
   cmsLog_debug("MDM initialized!!");

   initLoggingFromConfig(useConfiguredLogLevel);

   /*
    * First zero out our copy of the ACSState before populating it.
    */
   memset(&acsState, 0, sizeof(ACSState));

   /* After we attach to MDM, figure out which data model we are using */
   /* initialize parameters */
   if (cmsMdm_isDataModelDevice2())
   {
      acsState.dataModel = DATA_MODEL_TR181;
      RootDevice = (Device);
   }
   else
   {
      acsState.dataModel = DATA_MODEL_TR98;
      RootDevice = (InternetGatewayDevice);
   }

   CMSMEM_REPLACE_STRING(acsState.informTime, UNKNOWN_DATETIME_STRING);

#ifdef SUPPORT_TR69C_AUTONOMOUS_TRANSFER_COMPLETE
   freeInitAutonomousCompleteStats(&autonomousCompleteStats);
#endif

   /* set acsState.noneAuthConfig */
   updateTr69cAppConfig();

   /* read saved state from persistent scratch pad, including informState */
   retrieveTR69StatusItems();

   /* clear limit notification list */
   memset((char*)&limitNotificationList,0,sizeof(limitNotificationList));

   /* retrieve tr69c configuration from MDM, including acsUrl, ManageableDeviceLimitNotification if any */
   updateTr69cCfgInfo();

   cmsLog_debug("acsState.manufacturer   = %s", acsState.manufacturer);
   cmsLog_debug("acsState.manufacturerOUI= %s", acsState.manufacturerOUI);
   cmsLog_debug("acsState.productClass   = %s", acsState.productClass);
   cmsLog_debug("acsState.serialNumber   = %s", acsState.serialNumber);
   cmsLog_debug("acsState.acsURL         = %s", acsState.acsURL);
   cmsLog_debug("acsState.boundIfName    = %s", acsState.boundIfName);
   cmsLog_debug("acsState.acsUser        = %s", acsState.acsUser);
   cmsLog_debug("acsState.acsPwd         = %s", acsState.acsPwd);
   cmsLog_debug("acsState.connReqURL     = %s", acsState.connReqURL);
   cmsLog_debug("acsState.connReqIpAddr  = %s", acsState.connReqIpAddr);
   if (acsState.connReqIpAddrFullPath != NULL)
   {
      cmsLog_debug("acsState.connReqIpAddrFullPath= %s", acsState.connReqIpAddrFullPath);
   }
   cmsLog_debug("acsState.connReqUser    = %s", acsState.connReqUser);
   cmsLog_debug("acsState.connReqPwd     = %s", acsState.connReqPwd);
   cmsLog_debug("acsState.informEnable   = %d", acsState.informEnable);
   cmsLog_debug("acsState.informInterval = %u", acsState.informInterval);
   cmsLog_debug("informState             = %d", informState);
   cmsLog_debug("acsState.EnableCWMP     = %d", acsState.enableCWMP);

   /*
    * Register our interest for ACS_CONFIG_CHANGED event with smd.
    */
   if (EID_TR69C == g_eIdTR69C)
   {
      interestedConfigId = MULTI_TR69C_CONFIG_INDEX_1;
   }
#ifdef DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1
   else if (EID_TR69C_2 == g_eIdTR69C)
   {
      interestedConfigId = MULTI_TR69C_CONFIG_INDEX_2;
   }
#endif // DMP_X_BROADCOM_COM_MULTIPLE_TR69C_SUPPORT_1

   if (interestedConfigId == NULL)
   {
      // it should be impossible to reach this block, but Coverity does not
      // realize that g_eIdTR69C is statically initialized in main.c and that
      // the -I arg does not allow it to be set to an unexpected value.
      cmsLog_error("g_eIdTR69C unexpected value 0x%" PRIx64 ", cannot registerInterestInEvent", g_eIdTR69C);
   }
   else
   {
   // In BDK mode, tr69_md will get all these messages.
   registerInterestInEvent(CMS_MSG_WAN_CONNECTION_UP, TRUE, NULL, 0);
   registerInterestInEvent(CMS_MSG_ACS_CONFIG_CHANGED, TRUE, interestedConfigId, strlen(interestedConfigId)+1);
   registerInterestInEvent(CMS_MSG_TR69C_CONFIG_CHANGED, TRUE, interestedConfigId, strlen(interestedConfigId)+1);
   registerInterestInEvent(CMS_MSG_TR69_ACTIVE_NOTIFICATION, TRUE, NULL, 0);
   registerInterestInEvent(CMS_MSG_TR69_GETRPCMETHODS_DIAG, TRUE, NULL, 0);
   registerInterestInEvent((CmsMsgType) CMS_MSG_RESPONSE_DU_STATE_CHANGE, TRUE, NULL, 0); // TODO, follow the way tr69c DBus mode does it?
#ifdef SUPPORT_STUN
   registerInterestInEvent(CMS_MSG_STUN_CONFIG_CHANGED, TRUE, interestedConfigId, strlen(interestedConfigId)+1);
#endif
#ifdef DMP_DSLDIAGNOSTICS_1
   registerInterestInEvent(CMS_MSG_DSL_LOOP_DIAG_COMPLETE, TRUE, NULL, 0);
#endif
#ifdef DMP_X_BROADCOM_COM_SELT_1
   registerInterestInEvent(CMS_MSG_DSL_SELT_DIAG_COMPLETE, TRUE, NULL, 0);
#endif
   }


   // In CMS, this handles CMS messages from CMS.
   // In BDK, this handles CMS messages from tr69_md or whoever is pretending
   // to be smd.  As far as tr69c is concerned, it just gets CMS messages from
   // some app.
   registerSmdMessageListener();


#ifdef SUPPORT_TR69C_VENDOR_RPC
   /* do vendor specific registration */
   registerVendorSpecificRPCs();
#endif

   /* INIT Protocol http, ssl */
   // I think it is safe to do this before WAN connection is up.
   proto_Init();

   setSystemBootState();

   if (acsState.enableCWMP)
   {
      // There are 3 places where we call initInformer(): here, WAN_CONNECTION_UP,
      // and ACS_CONFIG_CHANGED.  Keep the logic in these 3 places consistent.
      // Since this is startup, we know that g_initFinished is FALSE.
      // Do check here and go into main event loop (no more checkStartupPreReqs).
      if (!IS_EMPTY_STRING(acsState.acsURL))
      {
         if (!IS_EMPTY_STRING(acsState.connReqURL))
         {
            cmsLog_debug("ACS intf is already connected, start informer now");
            initInformer();
         }
      }

      /*
       * This is where everything happens.
       */
      eventLoop();
   }

   cmsLog_notice("Exit tr69c");
   /*
    * Cleanup before exiting.
    * There is one other exit point in informer.c: acsDisconnect.
    * Eventually that should be consolidated into here.
    */
   main_cleanup(0);

   return(0); /* not reached, since main_cleanup calls exit */
}  /* End of main() */


/** Cleanup all resources before exiting.  This makes resource checkers happy.
 *
 * This function does not return.  It will cause the program to exit.
 *
 * @param code (IN) exit code.
 */
void main_cleanup(SINT32 code)
{
   cmsLog_notice("exiting with code %d", code);

   freeAllListeners();

   acsState_cleanup();
   cmsMdm_cleanup();
   cmsMsg_cleanup(&msgHandle);
   cmsTmr_cleanup(&(webprotoAppCB.tmrHandle));
   cmsLog_cleanup();
   exit(code);
}


static CmsRet du_install(const char *url,
                         const char *uuid,
                         const char *username,
                         const char *password,
                         const char *EERef,
                         LIST_TYPE  *du_resp_list)
{
   CmsMsgHeader *reqMsg = NULL;
   DUrequestStateChangedMsgBody *msgPayload = NULL;
   CmsEntityId destEid = EID_INVALID;
   CmsRet ret = CMSRET_SUCCESS;

   reqMsg = cmsMem_alloc(sizeof(CmsMsgHeader) + sizeof(DUrequestStateChangedMsgBody),
         ALLOC_ZEROIZE);
   if(reqMsg == NULL)
   {
      return CMSRET_RESOURCE_EXCEEDED;
   }

   /* initialize header fields */
   reqMsg->type = (CmsMsgType) CMS_MSG_REQUEST_DU_STATE_CHANGE;
   reqMsg->src = cmsMsg_getHandleEid(msgHandle);
   reqMsg->flags_event = 1;
   reqMsg->flags_bounceIfNotRunning = 1;
   reqMsg->dataLength = sizeof(DUrequestStateChangedMsgBody);

   /* copy file into the payload and send message */
   msgPayload = (DUrequestStateChangedMsgBody*)(reqMsg + 1);

   msgPayload->reqId = ++g_req_id;
   cmsUtl_strncpy(msgPayload->operation, SW_MODULES_OPERATION_INSTALL, sizeof(msgPayload->operation));
   cmsUtl_strncpy(msgPayload->URL, url, sizeof(msgPayload->URL));
   cmsUtl_strncpy(msgPayload->UUID, uuid, sizeof(msgPayload->UUID));
   cmsUtl_strncpy(msgPayload->username, username, sizeof(msgPayload->username));
   cmsUtl_strncpy(msgPayload->password, password, sizeof(msgPayload->password));

   //EERef should be a fullpath to ExecEnv instance, end with '.'
   if (EERef == NULL || strlen(EERef) == 0)
   {
      qdmModsw_getExecEnvFullPathByNameLocked(NULL,
                                              msgPayload->execEnvFullPath,
                                              sizeof(msgPayload->execEnvFullPath));
   }
   else
   {
      char tmpFullPath[CMS_MAX_FULLPATH_LENGTH];
      UINT32 len;
      /* tr69 specification has an '.' at then end of EE fullpath, and we store it  without '.'.
      * Just take out '.' from EE fullpath
      */
      cmsUtl_strncpy(tmpFullPath, EERef, sizeof(tmpFullPath));
      len = cmsUtl_strlen(tmpFullPath);

      if (len > 0 && tmpFullPath[len-1]  == '.')
      {
         tmpFullPath[len-1] = '\0';
      }
      cmsUtl_strncpy(msgPayload->execEnvFullPath, tmpFullPath, sizeof(msgPayload->execEnvFullPath));
   }

#ifdef SUPPORT_SWMOD_BUS_PROXY
   /* Only tr69_proxy handles all DU state change request in BDK */
   destEid = EID_TR69_PROXY;
#else
   ret = qdmModsw_getMngrEidByExecEnvFullPathLocked(msgPayload->execEnvFullPath,
                                                    &destEid);
#endif
   if (ret != CMSRET_SUCCESS)
   {
      /* this also should not fail for the same reason as above. */
      cmsLog_error("Could not get Mngr Eid for %s (ret=%d)",
            msgPayload->execEnvFullPath, ret);
      ret = CMSRET_INTERNAL_ERROR;
      goto grace_exit;
   }
   else
   {
      reqMsg->dst = destEid;
   }

   if((ret = cmsMsg_send(msgHandle, reqMsg)) != CMSRET_SUCCESS)
   {
      cmsLog_error("Failed to send message (ret=%d)", ret);
   }
   else
   {
      ENTRY_TYPE *list_entry = cmsMem_alloc(sizeof(ENTRY_TYPE), ALLOC_ZEROIZE);

      if (list_entry == NULL)
      {
         ret = CMSRET_RESOURCE_EXCEEDED;
         goto grace_exit;
      }

      cmsLog_debug("Sent req message op=%s dstEid=0x%" PRIx64,
            msgPayload->operation, reqMsg->dst);

      list_entry->keyType = KEY_STRING;
      list_entry->key = cmsMem_alloc(BUFLEN_8, ALLOC_ZEROIZE);
      snprintf(list_entry->key, BUFLEN_8, "%d", g_req_id);
      list_entry->data = NULL;
      addEnd(list_entry, du_resp_list);
   }

grace_exit:
   CMSMEM_FREE_BUF_AND_NULL_PTR(reqMsg);
   return ret;
}


static int
du_init_update(const char *uuid,
               const char *version,
               const char *url,
               const char *username,
               const char *password,
               const DUObject *duObj,
               CmsMsgHeader **reqMsg)
{
   CmsRet ret = CMSRET_SUCCESS;
   CmsEntityId destEid = EID_INVALID;
   DUrequestStateChangedMsgBody *msgPayload = NULL;
   UBOOL8 emptyUuid = FALSE, emptyUrl = FALSE, emptyVersion = FALSE;

   emptyUuid = IS_EMPTY_STRING(uuid);
   emptyVersion = IS_EMPTY_STRING(version);
   emptyUrl = IS_EMPTY_STRING(url);

#ifdef SUPPORT_SWMOD_BUS_PROXY
   /* Only tr69_proxy handles all DU state change request in BDK */
   destEid = EID_TR69_PROXY;
#else
   ret = qdmModsw_getMngrEidByExecEnvFullPathLocked(duObj->executionEnvRef,
                                                    &destEid);
#endif

   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not get mngrEid for execEnvRef=%s duid=%s",
                   duObj->executionEnvRef, duObj->DUID);
      return ret;
   }

   *reqMsg = cmsMem_alloc(sizeof(CmsMsgHeader) + sizeof(DUrequestStateChangedMsgBody),
                          ALLOC_ZEROIZE);
   if (*reqMsg == NULL)
   {
      cmsLog_error("Alloc msg memory error.");
      return CMSRET_RESOURCE_EXCEEDED;
   }

   /* initialize header fields */
   (*reqMsg)->type = (CmsMsgType) CMS_MSG_REQUEST_DU_STATE_CHANGE;
   (*reqMsg)->src = cmsMsg_getHandleEid(msgHandle);
   (*reqMsg)->flags_event = 1;
   (*reqMsg)->flags_bounceIfNotRunning = 1;
   (*reqMsg)->dataLength = sizeof(DUrequestStateChangedMsgBody);
   (*reqMsg)->dst = destEid;

   /* copy info into the payload and send message */
   msgPayload = (DUrequestStateChangedMsgBody *) ((*reqMsg) + 1);

   strncpy(msgPayload->operation,
           SW_MODULES_OPERATION_UPDATE,
           sizeof(msgPayload->operation));

   if (emptyUuid == FALSE)
   {
      strncpy(msgPayload->UUID, uuid, sizeof(msgPayload->UUID)-1);
   }
   else
   {
      strncpy(msgPayload->UUID, duObj->UUID, sizeof(msgPayload->UUID)-1);
   }

   if (emptyVersion == FALSE)
   {
      strncpy(msgPayload->version, version, sizeof(msgPayload->version)-1);
   }
   else
   {
      strncpy(msgPayload->version, duObj->version, sizeof(msgPayload->version)-1);
   }

   if (emptyUrl == FALSE)
   {
      strncpy(msgPayload->URL, url, sizeof(msgPayload->URL)-1);
      strncpy(msgPayload->username, username, sizeof(msgPayload->username)-1);
      strncpy(msgPayload->password, password, sizeof(msgPayload->password)-1);
   }
   else
   {
      strncpy(msgPayload->URL, duObj->URL, sizeof(msgPayload->URL)-1);
      strncpy(msgPayload->username,
              duObj->X_BROADCOM_COM_Username,
              sizeof(msgPayload->username)-1);
      strncpy(msgPayload->password,
              duObj->X_BROADCOM_COM_Password,
              sizeof(msgPayload->password)-1);
   }

   strncpy(msgPayload->execEnvFullPath,
           duObj->executionEnvRef,
           sizeof(msgPayload->execEnvFullPath)-1);

   msgPayload->reqId = ++g_req_id;

   return ret;
}


static int
du_add_update(LIST_TYPE *du_resp_list)
{
   ENTRY_TYPE *list_entry = cmsMem_alloc(sizeof(ENTRY_TYPE), ALLOC_ZEROIZE);

   if (list_entry == NULL)
   {
      cmsLog_error("Fail to allocate LIST_ENTRY!");
      return CMSRET_RESOURCE_EXCEEDED;
   }

   list_entry->keyType = KEY_STRING;

   list_entry->key = cmsMem_alloc(BUFLEN_8, ALLOC_ZEROIZE);
   if (list_entry->key == NULL)
   {
      cmsLog_error("Fail to allocate LIST_ENTRY KEY!");
      CMSMEM_FREE_BUF_AND_NULL_PTR(list_entry);
      return CMSRET_RESOURCE_EXCEEDED;
   }
   snprintf(list_entry->key, BUFLEN_8, "%d", g_req_id);

   list_entry->data = NULL;

   addEnd(list_entry, du_resp_list);

   return CMSRET_SUCCESS;
}


static int
du_update(const char *uuid,
          const char *version,
          const char *url,
          const char *username,
          const char *password,
          LIST_TYPE  *du_resp_list)
{
   CmsRet ret = CMSRET_SUCCESS;
   CmsMsgHeader *reqMsg = NULL;
   DUObject *duObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   UBOOL8 emptyUuid = FALSE, emptyUrl = FALSE;

   emptyUuid = IS_EMPTY_STRING(uuid);
   emptyUrl = IS_EMPTY_STRING(url);

   if (emptyUuid == FALSE && emptyUrl == FALSE)
   {
      /* UUID populated, URL populated: The CPE MUST Update the DU
       * with the matching UUID and update its internal URL */
      while (cmsObj_getNextFlags(MDMOID_DU,
                                 &iidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&duObj) == CMSRET_SUCCESS)
      {
         if (cmsUtl_strcmp(duObj->UUID, uuid) == 0)
         {
            ret = du_init_update(uuid, version,
                                 url, username, password,
                                 duObj, &reqMsg);
            if (ret != CMSRET_SUCCESS)
            {
               CMSMEM_FREE_BUF_AND_NULL_PTR(reqMsg);
               cmsObj_free((void **) &duObj);
               return ret;
            }

            ret = cmsMsg_send(msgHandle, reqMsg);
            if (ret != CMSRET_SUCCESS)
            {
               cmsLog_error("Failed to send message (ret=%d)", ret);
               CMSMEM_FREE_BUF_AND_NULL_PTR(reqMsg);
               cmsObj_free((void **) &duObj);
               return ret;
            }

            ret = du_add_update(du_resp_list);
            if (ret != CMSRET_SUCCESS)
            {
               CMSMEM_FREE_BUF_AND_NULL_PTR(reqMsg);
               cmsObj_free((void **) &duObj);
               return ret;
            }

            cmsLog_debug("Sent req message op=%s dstEid=0x%" PRIx64,
                         SW_MODULES_OPERATION_UPDATE, reqMsg->dst);

            CMSMEM_FREE_BUF_AND_NULL_PTR(reqMsg);
         }

         cmsObj_free((void **) &duObj);
      }
   }
   else if (emptyUuid == FALSE && emptyUrl == TRUE)
   {
      /* UUID populated, URL empty: The CPE MUST Update the DU
       * with the matching UUID based on its internal URL
       * (the CPE SHOULD use the credentials that were last used
       * to Install or Update this DU) */
      while (cmsObj_getNextFlags(MDMOID_DU,
                                 &iidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&duObj) == CMSRET_SUCCESS)
      {
         if (cmsUtl_strcmp(duObj->UUID, uuid) == 0)
         {
            ret = du_init_update(uuid, version,
                                 url, username, password,
                                 duObj, &reqMsg);
            if (ret != CMSRET_SUCCESS)
            {
               CMSMEM_FREE_BUF_AND_NULL_PTR(reqMsg);
               cmsObj_free((void **) &duObj);
               return ret;
            }

            ret = cmsMsg_send(msgHandle, reqMsg);
            if (ret != CMSRET_SUCCESS)
            {
               cmsLog_error("Failed to send message (ret=%d)", ret);
               CMSMEM_FREE_BUF_AND_NULL_PTR(reqMsg);
               cmsObj_free((void **) &duObj);
               return ret;
            }

            ret = du_add_update(du_resp_list);
            if (ret != CMSRET_SUCCESS)
            {
               CMSMEM_FREE_BUF_AND_NULL_PTR(reqMsg);
               cmsObj_free((void **) &duObj);
               return ret;
            }

            cmsLog_debug("Sent req message op=%s dstEid=0x%" PRIx64,
                         SW_MODULES_OPERATION_UPDATE, reqMsg->dst);

            CMSMEM_FREE_BUF_AND_NULL_PTR(reqMsg);
         }

         cmsObj_free((void **) &duObj);
      }
   }
   else if (emptyUuid == TRUE && emptyUrl == FALSE)
   {
      /* UUID empty, URL populated: The CPE MUST Update the DU
       * that last used the URL at either Install or Update
       * (i.e. matches the URL Parameter in the DeploymentUnit.{i}. table) */
      while (cmsObj_getNextFlags(MDMOID_DU,
                                 &iidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&duObj) == CMSRET_SUCCESS)
      {
         if (cmsUtl_strcmp(duObj->URL, url) == 0)
         {
            ret = du_init_update(uuid, version,
                                 url, username, password,
                                 duObj, &reqMsg);
            if (ret != CMSRET_SUCCESS)
            {
               CMSMEM_FREE_BUF_AND_NULL_PTR(reqMsg);
               cmsObj_free((void **) &duObj);
               return ret;
            }

            ret = cmsMsg_send(msgHandle, reqMsg);
            if (ret != CMSRET_SUCCESS)
            {
               cmsLog_error("Failed to send message (ret=%d)", ret);
               CMSMEM_FREE_BUF_AND_NULL_PTR(reqMsg);
               cmsObj_free((void **) &duObj);
               return ret;
            }

            ret = du_add_update(du_resp_list);
            if (ret != CMSRET_SUCCESS)
            {
               CMSMEM_FREE_BUF_AND_NULL_PTR(reqMsg);
               cmsObj_free((void **) &duObj);
               return ret;
            }

            cmsLog_debug("Sent req message op=%s dstEid=0x%" PRIx64,
                         SW_MODULES_OPERATION_UPDATE, reqMsg->dst);

            CMSMEM_FREE_BUF_AND_NULL_PTR(reqMsg);
         }

         cmsObj_free((void **) &duObj);
      }
   }
   else
   {
      /* UUID empty, URL empty: The CPE MUST Update all DUs based on
       * their internal URL (the CPE SHOULD use the credentials that
       * were last used to Install or Update the DU) */
      while (cmsObj_getNextFlags(MDMOID_DU,
                                 &iidStack,
                                 OGF_NO_VALUE_UPDATE,
                                 (void **)&duObj) == CMSRET_SUCCESS)
      {
         ret = du_init_update(uuid, version,
                              url, username, password,
                              duObj, &reqMsg);
         if (ret != CMSRET_SUCCESS)
         {
            CMSMEM_FREE_BUF_AND_NULL_PTR(reqMsg);
            cmsObj_free((void **) &duObj);
            return ret;
         }

         ret = cmsMsg_send(msgHandle, reqMsg);
         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("Failed to send message (ret=%d)", ret);
            CMSMEM_FREE_BUF_AND_NULL_PTR(reqMsg);
            cmsObj_free((void **) &duObj);
            return ret;
         }

         ret = du_add_update(du_resp_list);
         if (ret != CMSRET_SUCCESS)
         {
            CMSMEM_FREE_BUF_AND_NULL_PTR(reqMsg);
            cmsObj_free((void **) &duObj);
            return ret;
         }

         cmsLog_debug("Sent req message op=%s dstEid=0x%" PRIx64,
                      SW_MODULES_OPERATION_UPDATE, reqMsg->dst);

         CMSMEM_FREE_BUF_AND_NULL_PTR(reqMsg);

         cmsObj_free((void **) &duObj);
      }
   }

   return ret;
}


static CmsRet du_uninstall(const char *uuid,
                           const char *version,
                           const char *EERef,
                           LIST_TYPE  *du_resp_list)
{
   CmsRet ret = CMSRET_SUCCESS;
   CmsMsgHeader *reqMsg = NULL;
   DUrequestStateChangedMsgBody *msgPayload = NULL;
   DUObject *duObj = NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   UBOOL8 found = FALSE;
   CmsEntityId destEid = EID_INVALID;

   reqMsg = cmsMem_alloc(sizeof(CmsMsgHeader) + sizeof(DUrequestStateChangedMsgBody),
                         ALLOC_ZEROIZE);
   if (reqMsg == NULL)
   {
      return CMSRET_RESOURCE_EXCEEDED;
   }

   /* initialize header fields */
   reqMsg->type = (CmsMsgType) CMS_MSG_REQUEST_DU_STATE_CHANGE;
   reqMsg->src = cmsMsg_getHandleEid(msgHandle);
   reqMsg->flags_event = 1;
   reqMsg->flags_bounceIfNotRunning = 1;
   reqMsg->dataLength = sizeof(DUrequestStateChangedMsgBody);

   /* fill in the message body, some info must come from DuObj */
   msgPayload = (DUrequestStateChangedMsgBody *) (reqMsg + 1);
   cmsUtl_strncpy(msgPayload->operation,
                  SW_MODULES_OPERATION_UNINSTALL,
                  sizeof(msgPayload->operation));

   while ((cmsObj_getNextFlags(MDMOID_DU, &iidStack,
                               OGF_NO_VALUE_UPDATE,
                               (void **)&duObj) == CMSRET_SUCCESS))
   {
      if(cmsUtl_strcmp(duObj->UUID, uuid) == 0)
      {
         // Passing version parameter, need to check with duObj's version
         if (!IS_EMPTY_STRING(version) && cmsUtl_strcmp(duObj->version, version) != 0)
         {
            cmsObj_free((void **) &duObj);
            continue;
         }

         // Passing EERef parameter, need to check with duObj's executionEnvRef
         if (!IS_EMPTY_STRING(EERef))
         {
            char tmpFullPath[CMS_MAX_FULLPATH_LENGTH];
            UINT32 len;
            /* tr69 specification has an '.' at then end of EE fullpath, and we store it  without '.'.
            * Just take out '.' from EE fullpath
            */
            cmsUtl_strncpy(tmpFullPath, EERef, sizeof(tmpFullPath));
            len = cmsUtl_strlen(tmpFullPath);

            if (len > 0 && tmpFullPath[len-1] == '.')
            {
               tmpFullPath[len-1] = '\0';
            }
            if (cmsUtl_strcmp(tmpFullPath, duObj->executionEnvRef) != 0)
            {
               cmsObj_free((void **) &duObj);
               continue;
            }
         }

#ifdef SUPPORT_SWMOD_BUS_PROXY
         /* Only tr69_proxy handles all DU state change request in BDK */
         destEid = EID_TR69_PROXY;
#else
         ret = qdmModsw_getMngrEidByExecEnvFullPathLocked
                  (duObj->executionEnvRef, &destEid);
         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("could not get mngrEid for execEnvRef=%s duid=%s",
                         duObj->executionEnvRef, duObj->DUID);
            cmsObj_free((void **) &duObj);
            continue;
         }
         else
#endif
         {
            msgPayload->reqId = ++g_req_id;
            cmsUtl_strncpy(msgPayload->version,
                           duObj->version,
                           sizeof(msgPayload->version));
            cmsUtl_strncpy(msgPayload->UUID,
                           duObj->UUID,
                           sizeof(msgPayload->UUID));
            cmsUtl_strncpy(msgPayload->execEnvFullPath,
                           duObj->executionEnvRef,
                           sizeof(msgPayload->execEnvFullPath));
            reqMsg->dst = destEid;
            found = TRUE;
            if((ret = cmsMsg_send(msgHandle, reqMsg)) != CMSRET_SUCCESS)
            {
                cmsLog_error("Failed to send message (ret=%d)", ret);
            }
            else
            {
                ENTRY_TYPE *list_entry = cmsMem_alloc
                   (sizeof(ENTRY_TYPE), ALLOC_ZEROIZE);

                if (list_entry == NULL)
                {
                   ret = CMSRET_RESOURCE_EXCEEDED;
                   cmsObj_free((void **) &duObj);
                   break;
                }

                list_entry->keyType = KEY_STRING;
                list_entry->key = cmsMem_alloc(BUFLEN_8, ALLOC_ZEROIZE);
                snprintf(list_entry->key, BUFLEN_8, "%d", g_req_id);
                list_entry->data = NULL;
                addEnd(list_entry, du_resp_list);
            }
         }
      }

      cmsObj_free((void **) &duObj);
   }

   if (!found)
   {
      cmsLog_error("Could not find %s (%s) for %s(ret=%d)",
                   uuid, version, EERef, ret);
      ret = CMSRET_DU_UNKNOWN;
   }
   else
   {
      cmsLog_debug("Found DU(s) to uninstall");
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(reqMsg);

   return ret;
}


CmsRet sendReqToExecEnvMngrLocked(ChangeDuStateOpReqInfo *opReq)
{
   CmsRet ret = CMSRET_SUCCESS;

   if (opReq->operationType == eDuInstall)
   {
      ret = du_install(opReq->url, opReq->uuid, opReq->user, opReq->pwd,
                       opReq->execEnvFullPath, &(opReq->du_resp_list));
   }
   else if (opReq->operationType == eDuUpdate)
   {
      ret = du_update(opReq->uuid, opReq->version,
                      opReq->url, opReq->user, opReq->pwd,
                      &(opReq->du_resp_list));
   }
   else if (opReq->operationType == eDuUninstall)
   {
      ret = du_uninstall(opReq->uuid, opReq->version,
                         opReq->execEnvFullPath, &(opReq->du_resp_list));
   }

   return (ret);
}


static CmsRet addDuStateChangeRespone(const CmsMsgHeader *msg,
                                      ChangeDuStateOpReqInfo *opReq)
{
   char key[8];
   DuResponseStateChangedEntry *du_resp_entry = NULL;
   DUresponseStateChangedMsgBody *du_resp = NULL;
   ENTRY_TYPE *list_entry = NULL;
   ENTRY_TYPE *prev_entry = NULL;
   CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

   du_resp = (DUresponseStateChangedMsgBody *) (msg+1);

   snprintf(key, sizeof(key), "%d", du_resp->reqId);

   if (findEntry(&(opReq->du_resp_list),
                 (void *)key,
                 KEY_STRING,
                 &prev_entry,
                 &list_entry))
   {
      du_resp_entry = cmsMem_alloc
         (sizeof(DuResponseStateChangedEntry), ALLOC_ZEROIZE);

      if (du_resp_entry == NULL)
      {
         cmsLog_error("Cannot allocate memory for DU response entry");
         return CMSRET_RESOURCE_EXCEEDED;
      }

      du_resp_entry->num_of_du =
         msg->dataLength / sizeof(DUresponseStateChangedMsgBody);

      du_resp_entry->du_list = cmsMem_alloc(msg->dataLength, ALLOC_ZEROIZE);

      if (du_resp_entry->du_list == NULL)
      {
         cmsLog_error("Cannot allocate memory for list of responsd DUs");
         cmsMem_free(du_resp_entry);
         return CMSRET_RESOURCE_EXCEEDED;
      }

      memcpy(du_resp_entry->du_list, du_resp, msg->dataLength);

      list_entry->data = du_resp_entry;

      ret = CMSRET_SUCCESS;
   }

   return ret;
}

/*
 * We received a response about a DU State Change request we sent out.
 * Update acsState structure
 */
void handleDuStateChangeResponse(const CmsMsgHeader *msg)
{
   DUresponseStateChangedMsgBody *msgResBody = (DUresponseStateChangedMsgBody *)(msg+1);
   ChangeDuStateOpReqInfo *pAcsStateOpResult = acsState.duStateOpList;
   int found = 0;

   if (msg->dataLength < sizeof(DUresponseStateChangedMsgBody))
   {
      cmsLog_error("dataLength %u too small for DUresponseStateChangedMsgBody", msg->dataLength);
      return;
   }

   if (pAcsStateOpResult == NULL)
   {
      /* something is really wrong, this is not supposed to be NULL */
      cmsLog_error("Something is wrong, acsState's record of OP request is NULL");
      return;
   }

   cmsLog_debug("operation=%s URL=%s UUID=%s version=%s",
                 msgResBody->operation, msgResBody->URL, msgResBody->UUID,
                 msgResBody->version);

   if (strcmp(msgResBody->operation, SW_MODULES_OPERATION_INSTALL) == 0)
   {
      /* so now, look for the DU request in the list */
      while (pAcsStateOpResult != NULL)
      {
         if (pAcsStateOpResult->operationType == eDuInstall)
         {
            if ((cmsUtl_strcmp(pAcsStateOpResult->url, msgResBody->URL)) == 0)
            {
               found = 1;
               break;
            }

         }
         pAcsStateOpResult = pAcsStateOpResult->next;
      } /* while */
   }
   else if (cmsUtl_strcmp(msgResBody->operation,SW_MODULES_OPERATION_UNINSTALL) == 0)
   {
      /* so now, look for the DU request in the list */
      while (pAcsStateOpResult != NULL)
      {
         if (pAcsStateOpResult->operationType == eDuUninstall)
         {
            if (IS_EMPTY_STRING(pAcsStateOpResult->version) == TRUE)
            {
               found = (cmsUtl_strcmp(pAcsStateOpResult->uuid, msgResBody->UUID) == 0);
            }
            else
            {
               found = ((cmsUtl_strcmp(pAcsStateOpResult->version, msgResBody->version) == 0) &&
                        (cmsUtl_strcmp(pAcsStateOpResult->uuid, msgResBody->UUID) == 0));
            }
            if (found)
            {
               break;
            }
         }
         pAcsStateOpResult = pAcsStateOpResult->next;
      } /* while */
   }
   else if (cmsUtl_strcmp(msgResBody->operation,SW_MODULES_OPERATION_UPDATE) == 0)
   {
      /* so now, look for the DU request in the list */
      while (pAcsStateOpResult != NULL)
      {
         if (pAcsStateOpResult->operationType == eDuUpdate)
         {
            if (IS_EMPTY_STRING(pAcsStateOpResult->uuid) == FALSE &&
                IS_EMPTY_STRING(pAcsStateOpResult->url) == FALSE)
            {
               if (cmsUtl_strcmp(pAcsStateOpResult->uuid, msgResBody->UUID) == 0 &&
                   cmsUtl_strcmp(pAcsStateOpResult->url, msgResBody->URL) == 0 )
               {
                  found = 1;
                  break;
               }
            }
            else if (IS_EMPTY_STRING(pAcsStateOpResult->uuid) == FALSE &&
                     IS_EMPTY_STRING(pAcsStateOpResult->url) == TRUE)
            {
               if (cmsUtl_strcmp(pAcsStateOpResult->uuid, msgResBody->UUID) == 0)
               {
                  found = 1;
                  break;
               }
            }
            else if (IS_EMPTY_STRING(pAcsStateOpResult->uuid) == TRUE &&
                     IS_EMPTY_STRING(pAcsStateOpResult->url) == FALSE)
            {
               if (cmsUtl_strcmp(pAcsStateOpResult->url, msgResBody->URL) == 0)
               {
                  found = 1;
                  break;
               }
            }
            else
            {
               found = 1;
               break;
            }
         }
         pAcsStateOpResult = pAcsStateOpResult->next;
      } /* while */
   }

   if (found)
   {
      addDuStateChangeRespone(msg, pAcsStateOpResult);
   }

   if (areAllDuStateChangeResponsesReceived(acsState.duStateOpList) == TRUE)
   {
      allResponseReceived();
   }
} /* handleDuStateChangeResponse */


void handleAutonDuStateChangeResponse(const CmsMsgHeader *msg)
{
   int i = 0;
   int numDuResp = 0;
   DUresponseStateChangedMsgBody *pDuResp = NULL;
   UBOOL8 sendNotification;
   char opList[BUFLEN_32]={0};
   /* allow for 120 DUs; max request is 16 */
   char faultCodeList[BUFLEN_256]={0};
   char faultCodeStr[BUFLEN_8]={0};
   UINT32 faultCodeCount=0;
   UINT32 resultBits = 0;

   /* pAutonResult stores the info for AutonDuStateComplete */
   if (pAutonResult != NULL)
   {
      freeOpReqList(pAutonResult);
   }

   pAutonResult = cmsMem_alloc(sizeof(ChangeDuStateOpReqInfo),ALLOC_ZEROIZE);
   if (pAutonResult == NULL)
   {
      cmsLog_error("cmsMem_alloc of %zu for pAutonResult failed",
                   sizeof(ChangeDuStateOpReqInfo));
      return;
   }

   /* first find out how many DUs are in the message */
   numDuResp = (msg->dataLength)/(sizeof(DUresponseStateChangedMsgBody));

   pAutonResult->numDuResp = numDuResp;
   pAutonResult->duResp = cmsMem_alloc
      ((sizeof(DUresponseStateChangedMsgBody)*numDuResp), ALLOC_ZEROIZE);

   if (pAutonResult->duResp == NULL)
   {
      cmsLog_error("Cannot allocate memory for list of responsd DUs");
      freeOpReqList(pAutonResult);
      return;
   }

   pDuResp = (DUresponseStateChangedMsgBody *)(msg+1);

   (void)memcpy_s(pAutonResult->duResp, sizeof(DUresponseStateChangedMsgBody)*numDuResp,
                  pDuResp, sizeof(DUresponseStateChangedMsgBody)*numDuResp);

   for (i = 0, pDuResp = pAutonResult->duResp;
        i < numDuResp && pDuResp != NULL;
        i++, pDuResp++)
   {
      if (strcmp(pDuResp->operation, SW_MODULES_OPERATION_INSTALL) == 0)
      {
         resultBits |= RESULT_BIT_DU_OP_INSTALL;
      }
      else if (cmsUtl_strcmp(pDuResp->operation,SW_MODULES_OPERATION_UPDATE) == 0)
      {
         resultBits |= RESULT_BIT_DU_OP_UPDATE;
      }
      else
      {
         resultBits |= RESULT_BIT_DU_OP_UNINSTALL;
      }

      if (pDuResp->faultCode != CMSRET_SUCCESS)
      {
         if (faultCodeCount == 0)
         {
            snprintf(faultCodeStr, sizeof(faultCodeStr), "%d", pDuResp->faultCode);

         }
         else if (faultCodeCount < RESULT_FAULT_CODE_COUNT_MAX)
         {
            snprintf(faultCodeStr, sizeof(faultCodeStr), ",%d", pDuResp->faultCode);
         }

         if (faultCodeCount < RESULT_FAULT_CODE_COUNT_MAX)
         {
            strcat(faultCodeList, faultCodeStr);
            faultCodeCount++;
         }
      }
   }

   /* build the opList based on the bits detection above */
   if ((resultBits & RESULT_BIT_DU_OP_INSTALL) == RESULT_BIT_DU_OP_INSTALL)
   {
      strcat(opList,"Install");
   }
   if ((resultBits & RESULT_BIT_DU_OP_UNINSTALL) == RESULT_BIT_DU_OP_UNINSTALL)
   {
      if (opList[0] == '\0')
      {
         strcat(opList,"Uninstall");
      }
      else
      {
         strcat(opList,",Uninstall");
      }
   }
   if ((resultBits & RESULT_BIT_DU_OP_UPDATE) == RESULT_BIT_DU_OP_UPDATE)
   {
      if (opList[0] == '\0')
      {
         strcat(opList,"Update");
      }
      else
      {
         strcat(opList,",Update");
      }
   }

   sendNotification = checkDuStateChangePolicy(opList,faultCodeList);

   if (sendNotification)
   {
      goSendAutonomousDuStateComplete();
   }
   else
   {
      cmsLog_debug("Autonomous DuState Change not sent due to DuStateStateChange Policy");
   }
} /* handleAutonDuStateChangeResponse */


void getAndRespondSessionStatus(const CmsMsgHeader *msg)
{
   UINT32 status = 1; /* session is still active */
   CmsMsgHeader replyMsg = EMPTY_MSG_HEADER;
   CmsRet ret;

   if (sessionState == eSessionEnd)
   {
      /* session ended */
      status = 0;
   }

   cmsLog_debug("WAN Link status=%d", status);

   replyMsg.type = msg->type;
   replyMsg.src = g_eIdTR69C;
   replyMsg.dst = msg->src;
   replyMsg.flags_request = 0;
   replyMsg.flags_response = 1;
   replyMsg.wordData = status;

   if ((ret = cmsMsg_send(msgHandle, &replyMsg)) != CMSRET_SUCCESS)
   {
      cmsLog_error("msg send failed, ret=%d",ret);
   }
}


#ifdef SUPPORT_TR69C_AUTONOMOUS_TRANSFER_COMPLETE
void handleAutonomousTransferComplete(const CmsMsgHeader *msg)
{
   UBOOL8 sendNotification;
   char *fileTypeStr=NULL;
   char dateTimeBuf[BUFLEN_64];

   AutonomousTransferCompleteMsgBody *msgBody = (AutonomousTransferCompleteMsgBody *)(msg + 1);

   if (msg->dataLength < sizeof(AutonomousTransferCompleteMsgBody))
   {
      cmsLog_error("dataLength %u too small for AutonomousTransferCompleteMsgBody", msg->dataLength);
      return;
   }

   if (autonomousFileTypeToFileTypeStr(msgBody->fileType,&fileTypeStr) != CMSRET_SUCCESS)
   {
      cmsLog_error("Autonomous file tranfer complete, fileType not supported %d",msgBody->fileType);
      return;
   }

   /* Autonomous Policy filter notification under 4 conditions:
    * 1. Transfer Complete Notification enable?
    * 2. Type filter: Upload, Download or both
    * 3. Result filter: success, failure or both
    * 4. FileType filter: comma seperated config, firmware
    */
   sendNotification = checkAutonomousTransferCompletePolicy(msgBody->isDownload,msgBody->faultCode,fileTypeStr);
   if (sendNotification)
   {
      autonomousCompleteStats.isDownload = msgBody->isDownload;
      autonomousCompleteStats.fileType = fileTypeStr;
      autonomousCompleteStats.fileSize = msgBody->fileSize;
      autonomousCompleteStats.fault.faultCode = msgBody->faultCode;
      REPLACE_STRING_IF_NOT_EQUAL(autonomousCompleteStats.fault.faultString, msgBody->faultStr);
      cmsTms_getXSIDateTime(msgBody->startTime, dateTimeBuf, sizeof(dateTimeBuf));
      CMSMEM_REPLACE_STRING(autonomousCompleteStats.startTime,dateTimeBuf);
      cmsTms_getXSIDateTime(msgBody->completeTime, dateTimeBuf, sizeof(dateTimeBuf));
      CMSMEM_REPLACE_STRING(autonomousCompleteStats.completeTime,dateTimeBuf);
      goSendAutonomousTransferComplete();
   }
   else
   {
      cmsMem_free(fileTypeStr);
   }
} /* handleAutonomousTransferComplete */

#endif /* SUPPORT_TR69C_AUTONOMOUS_TRANSFER_COMPLETE */
