/***********************************************************************
*
<:copyright-BRCM:2019:proprietary:standard

   Copyright (c) 2019 Broadcom 
   All Rights Reserved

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

#include <stdio.h>
#include <string.h>
#include "bcm_ulog.h"
#include "CuTest.h"


#include "cms_mdm.h"
#include "cms_phl.h"
#include "cms_msg.h"
#include "cms_eid.h"
#include "cms_obj.h"
#include "cms_util.h"
#include "cms_lck.h"
#include "bcm_comp_md.h"
#include "bcm_generic_voice_hal.h"
#include "mta_hal.h"          // from RDK
#include "bcm_generic_hal.h"
#include "bcm_voice_sys_hal.h"
#include "voice_dhcp_hal.h"

/**************************************************************************
 *
 * Notes on running this unit test:
 *
 * In BDK mode:
 * 0. To be extra careful, you may want first type "restoredefault" in the
 *    CMS/sysmgmt CLI ensure you start with a clean voice data model.  This
 *    will cause the system to reboot.
 * 1. Stop the voice stack using: killall voice_md
 * 2. do a ps to verify the voice app and "bcm_msgd -c voice" are dead.  If not,
 *    kill them.
 * 3. Run the test: cutest_voice_hal
 * 4. After test is finished, reboot the system to return to normal state.
 *
 * In RDK mode:
 * 0. To be extra careful, you may want to put the voice settings in a default
 *    state.  Unknown how to do this in RDK, but you could run "restoredefault"
 *    in the UBoot booloader.
 * 1. Wait about 60 seconds after system boots.  Then stop voice using:
 *    systemctl stop CcspMtaAgentSsp.service
 * 2. do a ps to verify the voice app, "bcm_msgd -c voice", and CcspMtaAgentSsp
 *    are dead.  If not, kill them.
 * 3. Run the test: cutest_voice_hal
 * 4. After test is finished, reboot the system to return to normal state.
 *
 **************************************************************************/

static void *msgHandle=NULL;
static const char *myNamespaces[] = {"Device.Services.VoiceService.",
                              ""};

/* 
 * Voice callbacks below are implemented as stub functions, always returning SUCCESS
 *  No functionality is needed from them in the present test environment.
 */
static UBOOL8 cbSubsIfInfo(char *pIntfName, UBOOL8 enable)
{
   return 1;
}

static UBOOL8 cbSetFirewallRule(BcmVoiceSysFirewallRuleType *pFirewallRule)
{  
   return 1;
}

static UBOOL8 cbGetCertInfo(BcmVoiceSysCertificateInfoType *pCertInfo)
{
   UBOOL8 res;

   bcmuLog_debug("pCertInfo(%p)", pCertInfo);

   /* Not supported yet */
   res = 0;
   
   return res;
}

/** Verify init works.  This must be the first test.
 */
static void initTest(CuTest *tc)
{
   int rc;

   bcmuLog_notice("starting...");

   BcmuLogLevel logLevel=BCMULOG_LEVEL_ERR;

   bcmuLog_setLevel(logLevel);

   rc = mta_hal_InitDB();
   CuAssertTrue(tc, (rc == RETURN_OK));

   if (BCMRET_SUCCESS != compMd_initVoiceNorth(myNamespaces, &msgHandle))
   {
      bcmuLog_error("initVoiceInTestMode failed...");
   }
   else
   {
      bcmuLog_error("initVoiceInTestMode successful.");
   }

   bcmvoicesys_hal_register_cb(cbSubsIfInfo, cbSetFirewallRule, cbGetCertInfo);
   bcmuLog_notice("passed.");
}


/** Verify we can read the MDM via the PHL API.
  * // TODO: could also add a MDM obj api test.
 */
static void readMdmPhlTest(CuTest *tc)
{
   const char *fullPath = "Device.Services.VoiceService.1.X_BROADCOM_COM_BoundIfName";
   MdmPathDescriptor pathDesc = EMPTY_PATH_DESCRIPTOR;
   PhlGetParamValue_t *paramValues=NULL;
   int numParamValueEntries=0;
   BcmRet ret;

   bcmuLog_notice("starting...");

   ret = cmsMdm_fullPathToPathDescriptor(fullPath, &pathDesc);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("Unrecognized param %s (ret=%d)", fullPath, ret);
   }
   CuAssertTrue(tc, (ret == BCMRET_SUCCESS));

   ret = cmsPhl_getParameterValues(&pathDesc, 1, TRUE,
                                   &paramValues, &numParamValueEntries);
   CuAssertTrue(tc, (ret == BCMRET_SUCCESS));
   CuAssertTrue(tc, (numParamValueEntries == 1));

   printf("BoundIfName=%s\n", paramValues[0].pValue);
   cmsPhl_freeGetParamValueBuf(paramValues, numParamValueEntries);

   bcmuLog_notice("passed.");
}


/** Verify the callback mechanism works.
 */
int gotCallback=0;

static int lineStatusCallbackFunc(MTAMGMT_MTA_STATUS *status_array, int len)
{
   bcmuLog_notice("Got correct callback!");
   gotCallback = 1;
   return 0;
}

/** Note that bcm_generic_setParameterValues() cannot be used because the
 *  parameter is a read-only value.
 */
static void setLineRegisterStatus(CuTest *tc)
{
   CmsRet ret;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;

   ret = cmsLck_acquireLockWithTimeout(5000);
   CuAssertTrue(tc, (ret == CMSRET_SUCCESS));

#if defined(MDMOID_SIP_CLIENT)
   // MDMOID_SIP_CLIENT is defined when TR-104v2 build is used, as this object is part of TR-104v2 XML
   //  Hence, MDMOID_SIP_CLIENT define will automatically propagate through CMS build environment (autogenerated mdm_objectid.h and up)
   //  We need to use these defines because nothing else propagates to cutest_voice_hal build environment
   //  that is suitable for TR-104v1 vs v2 selection
   SipClientObject *obj=NULL;
   ret = cmsObj_getNextFlags( MDMOID_SIP_CLIENT, &iidStack, OGF_NO_VALUE_UPDATE,
                              (void **)&obj );
   if (ret != CMSRET_SUCCESS)
   {
      bcmuLog_error("Could not get any SIP_CLIENT object!, ret=%d", ret);
   }
   CuAssertTrue(tc, (ret == CMSRET_SUCCESS));

   REPLACE_STRING_IF_NOT_EQUAL(obj->status, "Disabled");
   ret = cmsObj_setFlags((const void *)obj, &iidStack, OSF_NO_ACCESSPERM_CHECK);
   CuAssertTrue(tc, (ret == CMSRET_SUCCESS));

   // Allow time for change to take effect
   sleep(1);

   REPLACE_STRING_IF_NOT_EQUAL(obj->status, "Deregistering");
   ret = cmsObj_setFlags((const void *)obj, &iidStack, OSF_NO_ACCESSPERM_CHECK);
   CuAssertTrue(tc, (ret == CMSRET_SUCCESS));

#elif defined(MDMOID_VOICE_LINE)
   // MDMOID_VOICE_LINE is defined when TR-104v1 build is used, as this object is part of TR-104v1 XML
   //  Hence, MDMOID_VOICE_LINE define will automatically propagate through CMS build environment (autogenerated mdm_objectid.h and up)
   //  We need to use these defines because nothing else propagates to cutest_voice_hal build environment
   //  that is suitable for TR-104v1 vs v2 selection
   VoiceLineObject *obj=NULL;
   ret = cmsObj_getNextFlags( MDMOID_VOICE_LINE, &iidStack, OGF_NO_VALUE_UPDATE,
                              (void **)&obj );
   CuAssertTrue(tc, (ret == CMSRET_SUCCESS));

   REPLACE_STRING_IF_NOT_EQUAL(obj->status, "Disabled");
   ret = cmsObj_set((const void *)obj, &iidStack);
   CuAssertTrue(tc, (ret == CMSRET_SUCCESS));

   // Allow time for change to take effect
   sleep(1);

   REPLACE_STRING_IF_NOT_EQUAL(obj->status, "Unregistering");
   ret = cmsObj_set((const void *)obj, &iidStack);
   CuAssertTrue(tc, (ret == CMSRET_SUCCESS));

#else
   #ERROR This should never happen!
#endif

   cmsObj_free((void **)&obj);

   cmsLck_releaseLock();
}

static void callbackTest(CuTest *tc)
{
   bcmuLog_notice("starting...");

   printf("Sleeping for 2 seconds to ensure startup has completed...\n");
   sleep(2);

   // Register our callback function
   mta_hal_LineRegisterStatus_callback_register(lineStatusCallbackFunc);

   // This will trigger the callback by writing to the SIP client object, and invoking the appropriate
   //  RCL function. It will send the message to invoke callback
   printf("Setting line register status...\n");
   setLineRegisterStatus(tc);

   // Sleep a little to make sure message is processed.
   sleep(2);
   printf("gotCallback=%d\n", gotCallback);
   CuAssertTrue(tc, (gotCallback == 1));
   bcmuLog_notice("passed.");
}


static void getParameterNamesTest(CuTest *tc)
{
   const char *fullpath = "Device.";
   BcmGenericParamInfo *paramInfoArray = NULL;
   UINT32 numParamInfos = 0;
   UINT32 i;
   BcmRet ret;

   bcmuLog_notice("starting...");

   ret = bcm_generic_getParameterNames(fullpath, FALSE, 0,
                                       &paramInfoArray, &numParamInfos);
   CuAssertTrue(tc, (ret == BCMRET_SUCCESS));
   CuAssertTrue(tc, (numParamInfos > 10));
   printf("Dump of all %d parameter names:\n", numParamInfos);
   for (i=0; i < numParamInfos; i++)
   {
      printf("[%03d] %s (type=%s)\n", i,
             paramInfoArray[i].fullpath,
             paramInfoArray[i].type);
   }

   bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);

   bcmuLog_notice("passed.");
}

static void getParameterValuesTest(CuTest *tc)
{
   const char *names[1]={"Device.Services.VoiceService."};
   UINT32 numNames=sizeof(names)/sizeof(char *);
   BcmGenericParamInfo *paramInfoArray = NULL;
   UINT32 numParamInfos = 0;
   UINT32 i;
   BcmRet ret;

   bcmuLog_notice("starting...");

   ret = bcm_generic_getParameterValues(names, numNames, FALSE, 0,
                                        &paramInfoArray, &numParamInfos);
   CuAssertTrue(tc, (ret == BCMRET_SUCCESS));
   CuAssertTrue(tc, (numParamInfos > 10));
   printf("Dump of all parameter %dvalues:\n", numParamInfos);
   for (i=0; i < numParamInfos; i++)
   {
      printf("[%03d] %s (type=%s) %s\n", i,
             paramInfoArray[i].fullpath,
             paramInfoArray[i].type,
             paramInfoArray[i].value);
   }

   bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);

   bcmuLog_notice("passed.");
}


static void getParameterValuesTest2(CuTest *tc)
{
   
   const char *names[3]={"Device.Services.VoiceService.1.SIP.",
                   "Device.Services.VoiceService.1.CallControl.",
                   "Device.Services.VoiceService.1.X_BROADCOM_COM_BoundIfName"};
   UINT32 numNames = sizeof(names)/sizeof(char *);
   BcmGenericParamInfo *paramInfoArray = NULL;
   UINT32 numParamInfos = 0;
   UINT32 i;
   BcmRet ret;

   bcmuLog_notice("starting...");

   ret = bcm_generic_getParameterValues(names, numNames, FALSE, 0,
                                        &paramInfoArray, &numParamInfos);
   CuAssertTrue(tc, (ret == BCMRET_SUCCESS));
   CuAssertTrue(tc, (numParamInfos > 10));
   printf("Dump of selected parameter values:\n");
   for (i=0; i < numParamInfos; i++)
   {
      printf("[%03d] %s (type=%s) %s\n", i,
             paramInfoArray[i].fullpath,
             paramInfoArray[i].type,
             paramInfoArray[i].value);
   }
   // TODO verify all returned values are subtree of requested names
   // TODO: another interesting test would be to set nextLevelOnly=TRUE, and
   // verify no subtree traversal.

   bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);

   bcmuLog_notice("passed.");
}


void setParameterValuesTest(CuTest *tc)
{
   const char *names[1]={"Device.Services.VoiceService.1.X_BROADCOM_COM_LoggingLevel"};
   UINT32 numNames = sizeof(names)/sizeof(char *);
   BcmGenericParamInfo setParamInfoArray[1];
   UINT32 numSetParamInfos = sizeof(setParamInfoArray)/sizeof(BcmGenericParamInfo);
   BcmGenericParamInfo *paramInfoArray = NULL;
   UINT32 numParamInfos = 0;
   BcmRet ret;

   bcmuLog_notice("starting...");

   // Set value.
   memset(setParamInfoArray, 0, sizeof(setParamInfoArray));
   setParamInfoArray[0].fullpath = (char *) names[0];
   setParamInfoArray[0].type = "string";
   setParamInfoArray[0].value = "Notice";
   ret = bcm_generic_setParameterValues(setParamInfoArray, numSetParamInfos, 0);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("SetparameterValues failed, ret=%d", ret);
   }
   CuAssertTrue(tc, (ret == BCMRET_SUCCESS));

   // Read values back.
   ret = bcm_generic_getParameterValues(names, numNames, FALSE, 0,
                                        &paramInfoArray, &numParamInfos);
   CuAssertTrue(tc, (ret == BCMRET_SUCCESS));
   CuAssertTrue(tc, (numParamInfos == 1));

   CuAssertTrue(tc, (strstr(paramInfoArray[0].value, "Notice") != NULL));

   bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);

   bcmuLog_notice("passed.");
}


#define MAX_NUM_LINES 2
static void voiceLinesTest(CuTest *tc)
{
   ULONG lineNumEntries = mta_hal_LineTableGetNumberOfEntries();
   MTAMGMT_MTA_LINETABLE_INFO lineInfo[MAX_NUM_LINES];
   MTAMGMT_MTA_STATUS regStatusArray[MAX_NUM_LINES];
   
   printf("%s: Line number of entries %lu\n", __FUNCTION__, lineNumEntries);
   printf("%s: mta_hal_getLineRegisterStatus returned %d\n", __FUNCTION__, mta_hal_getLineRegisterStatus(regStatusArray, lineNumEntries));

   for (unsigned int i = 0; i < lineNumEntries; i++)
   {
      printf("%s: Line %u, mta_hal_LineTableGetEntry returned %d\n", __FUNCTION__, i, mta_hal_LineTableGetEntry(i, &lineInfo[i]));
      printf("%s: line %u, status %lu\n", __FUNCTION__, i, lineInfo[i].Status);
      printf("%s: Line %u, regStatus %d\n", __FUNCTION__, i, regStatusArray[i]);
   }

}

static void callLogTest(CuTest *tc)
{
   ULONG lineNumEntries = mta_hal_LineTableGetNumberOfEntries();
   PMTAMGMT_MTA_CALLS pCallInfo = NULL;
   PMTAMGMT_MTA_MTALOG_FULL pLogInfo = NULL;
   MTAMGMT_MTA_CALLP callp;
   ULONG callLogCount = 0;
   ULONG mtaLogCount = 0;

   printf("%s: Line number of entries %lu\n", __FUNCTION__, lineNumEntries);

   for (unsigned int i = 0; i < lineNumEntries; i++)
   {
      printf("%s: Line %u, mta_hal_GetCalls returned %d\n", __FUNCTION__, i, mta_hal_GetCalls(i, &callLogCount, &pCallInfo));
      if (pCallInfo != NULL)
      {
         printf("%s: Valid call log set at %u\n", __FUNCTION__, i);
         free(pCallInfo);
      }
      else
      {
         printf("%s: No valid call log set at %u\n", __FUNCTION__, i);      
      }

      printf("%s: Line %u, mta_hal_GetCALLP returned %d\n", __FUNCTION__, i, mta_hal_GetCALLP(i, &callp));
      printf("%s: Line %u, LCState %s, CallPState %s\n", __FUNCTION__, i, callp.LCState, callp.CallPState);
      printf("%s: Line %u, mta_hal_ClearCalls returned %d \n", __FUNCTION__, i, mta_hal_ClearCalls(i));
   }

   printf("%s: mta_hal_GetMtaLog returned %d, mtaLogCount %lu\n", __FUNCTION__, mta_hal_GetMtaLog(&mtaLogCount, &pLogInfo), mtaLogCount);

}

static void dhcpTest(CuTest *tc)
{
   MTAMGMT_MTA_DHCP_INFO dhcpInfo;
   MTAMGMT_MTA_STATUS ipv4Status;
   MTAMGMT_MTA_STATUS ipv6Status;

   printf("%s: mta_hal_GetDHCPInfo returned %d\n", __FUNCTION__, mta_hal_GetDHCPInfo(&dhcpInfo));
   printf("%s: mta_hal_getDhcpStatus returned %d\n", __FUNCTION__, mta_hal_getDhcpStatus(&ipv4Status, &ipv6Status));
   printf("%s: ipv4Status %d, ipv6Status %d\n", __FUNCTION__, ipv4Status, ipv6Status);
}

static void sipLogTest(CuTest *tc)
{
   BOOLEAN logEnable1 = 0;
   BOOLEAN logEnable2 = 0;
   ULONG mtaLogCount = 0;
   PMTAMGMT_MTA_MTALOG_FULL pMtaLog = NULL;

   printf("%s: mta_hal_GetCallSignallingLogEnable returned %d\n", __FUNCTION__, mta_hal_GetCallSignallingLogEnable(&logEnable1));
   printf("%s: logEnable1 %d\n\n", __FUNCTION__, logEnable1);

   logEnable1 = 0;
   printf("%s: mta_hal_SetCallSignallingLogEnable returned %d\n", __FUNCTION__, mta_hal_SetCallSignallingLogEnable(logEnable1));

   printf("%s: mta_hal_GetCallSignallingLogEnable returned %d\n", __FUNCTION__, mta_hal_GetCallSignallingLogEnable(&logEnable2));
   printf("%s: logEnable2 %d\n\n", __FUNCTION__, logEnable2);

   printf("%s: mta_hal_GetCallSignallingLogEnable returned %d\n", __FUNCTION__, mta_hal_GetMtaLog(&mtaLogCount, &pMtaLog));
}

static void cfgStatTest(CuTest *tc)
{
   MTAMGMT_MTA_STATUS cfgStat;
   printf("%s: mta_hal_getConfigFileStatus returned %d\n", __FUNCTION__, mta_hal_getConfigFileStatus(&cfgStat));

   printf("%s: cfgStat %d\n\n", __FUNCTION__, cfgStat);
}

static void operStatTest(CuTest *tc)
{
   MTAMGMT_MTA_STATUS operStat;
   printf("%s: mta_hal_getMtaOperationalStatus returned %d\n", __FUNCTION__, mta_hal_getMtaOperationalStatus(&operStat));

   printf("%s: operStat %d\n\n", __FUNCTION__, operStat);
}

static void provStatTest(CuTest *tc)
{
   MTAMGMT_MTA_PROVISION_STATUS provStat;
   printf("%s: mta_hal_getMtaProvisioningStatus returned %d\n", __FUNCTION__, mta_hal_getMtaProvisioningStatus(&provStat));

   printf("%s: provStat %d\n\n", __FUNCTION__, provStat);
}

static void resetTest(CuTest *tc)
{
   ULONG resetCount = 0xFFFFFFFF;
   printf("%s: mta_hal_devResetNow returned %d, resetCount %lu\n", __FUNCTION__, mta_hal_Get_MTAResetCount(&resetCount), resetCount);
   printf("%s: mta_hal_devResetNow returned %d\n", __FUNCTION__, mta_hal_devResetNow(TRUE));
}

static void lineDiagTest(CuTest *tc)
{
   printf("%s: mta_hal_TriggerDiagnostics returned %d\n", __FUNCTION__, mta_hal_TriggerDiagnostics(0));
}

static void voiceDhcpHalTest(CuTest *tc)
{
   uint8_t rc = 0;

   {
      VoicePktcCapabilitiesType pktcCapabilities = { 0 };
      rc = voice_hal_get_pktc_capabilities(&pktcCapabilities);
      CuAssertTrue(tc, (rc == 1));
      printf("%s: pktcCapabilities.pktcblVersion %d\n", __FUNCTION__, pktcCapabilities.pktcblVersion);
      printf("%s: pktcCapabilities.numEndpoints %d\n", __FUNCTION__, pktcCapabilities.numEndpoints);
      printf("%s: pktcCapabilities.tgtSupport %d\n", __FUNCTION__, pktcCapabilities.tgtSupport);
      printf("%s: pktcCapabilities.httpDownload %d\n", __FUNCTION__, pktcCapabilities.httpDownload);
      printf("%s: pktcCapabilities.nvramInfoStorage %d\n", __FUNCTION__, pktcCapabilities.nvramInfoStorage);
      printf("%s: pktcCapabilities.supportedCodecsLen %d\n", __FUNCTION__, pktcCapabilities.supportedCodecsLen);
      printf("%s: pktcCapabilities.supportedCodecs[0] %d\n", __FUNCTION__, pktcCapabilities.supportedCodecs[0]);
      printf("%s: pktcCapabilities.supportedCodecs[1] %d\n", __FUNCTION__, pktcCapabilities.supportedCodecs[1]);
      printf("%s: pktcCapabilities.supportedCodecs[2] %d\n", __FUNCTION__, pktcCapabilities.supportedCodecs[2]);
      printf("%s: pktcCapabilities.supportedCodecs[3] %d\n", __FUNCTION__, pktcCapabilities.supportedCodecs[3]);
      printf("%s: pktcCapabilities.supportedCodecs[4] %d\n", __FUNCTION__, pktcCapabilities.supportedCodecs[4]);
      printf("%s: pktcCapabilities.supportedCodecs[5] %d\n", __FUNCTION__, pktcCapabilities.supportedCodecs[5]);
      printf("%s: pktcCapabilities.supportedCodecs[6] %d\n", __FUNCTION__, pktcCapabilities.supportedCodecs[6]);
      printf("%s: pktcCapabilities.supportedCodecs[7] %d\n", __FUNCTION__, pktcCapabilities.supportedCodecs[7]);
      printf("%s: pktcCapabilities.supportedCodecs[8] %d\n", __FUNCTION__, pktcCapabilities.supportedCodecs[8]);
      printf("%s: pktcCapabilities.supportedCodecs[9] %d\n", __FUNCTION__, pktcCapabilities.supportedCodecs[9]);
      printf("%s: pktcCapabilities.supportedCodecs[10] %d\n", __FUNCTION__, pktcCapabilities.supportedCodecs[10]);
      printf("%s: pktcCapabilities.silenceSuppression %d\n", __FUNCTION__, pktcCapabilities.silenceSuppression);
      printf("%s: pktcCapabilities.echoCancellation %d\n", __FUNCTION__, pktcCapabilities.echoCancellation);
      printf("%s: pktcCapabilities.ugsAd %d\n", __FUNCTION__, pktcCapabilities.ugsAd);
      printf("%s: pktcCapabilities.ifIndexStart %d\n", __FUNCTION__, pktcCapabilities.ifIndexStart);
      printf("%s: pktcCapabilities.supportedProvFlow %d\n", __FUNCTION__, pktcCapabilities.supportedProvFlow);
      printf("%s: pktcCapabilities.t38Version %d\n", __FUNCTION__, pktcCapabilities.t38Version);
      printf("%s: pktcCapabilities.t38ErrorCorrection %d\n", __FUNCTION__, pktcCapabilities.t38ErrorCorrection);
      printf("%s: pktcCapabilities.rfc2833 %d\n", __FUNCTION__, pktcCapabilities.rfc2833);
      printf("%s: pktcCapabilities.voiceMetrics %d\n", __FUNCTION__, pktcCapabilities.voiceMetrics);
      printf("%s: pktcCapabilities.supportedMibsLen %d\n", __FUNCTION__, pktcCapabilities.supportedMibsLen);
      printf("%s: pktcCapabilities.supportedMibs[0] %d\n", __FUNCTION__, pktcCapabilities.supportedMibs[0]);
      printf("%s: pktcCapabilities.supportedMibs[1] %d\n", __FUNCTION__, pktcCapabilities.supportedMibs[1]);
      printf("%s: pktcCapabilities.supportedMibs[2] %d\n", __FUNCTION__, pktcCapabilities.supportedMibs[2]);
      printf("%s: pktcCapabilities.multiGrants %d\n", __FUNCTION__, pktcCapabilities.multiGrants);
      printf("%s: pktcCapabilities.v_152 %d\n", __FUNCTION__, pktcCapabilities.v_152);
      printf("%s: pktcCapabilities.certBootstrapping %d\n", __FUNCTION__, pktcCapabilities.certBootstrapping);
      printf("%s: pktcCapabilities.ipAddrProvCap %d\n", __FUNCTION__, pktcCapabilities.ipAddrProvCap);
   }

   {
      char ifName[64] = { 0 };

      /* Set new ifName */
      snprintf(ifName, sizeof(ifName), "test_ifName");
      rc = voice_hal_set_bound_interface_name(ifName, sizeof(ifName));
      CuAssertTrue(tc, (rc == 1));
      ifName[0] = '\0';

      /* Verify new ifName is set */
      rc = voice_hal_get_bound_interface_name(ifName, sizeof(ifName));
      CuAssertTrue(tc, (rc == 1));
      printf("%s: ifName %s\n", __FUNCTION__, ifName);
      CuAssertTrue(tc, (strcmp(ifName, "test_ifName") == 0));
   }

   {
      IP_MODE ipMode = IPV6_ONLY;
      rc = voice_hal_set_ip_mode(ipMode);
      CuAssertTrue(tc, (rc == 1));
      rc = voice_hal_get_ip_mode(&ipMode);
      CuAssertTrue(tc, (rc == 1));
      printf("%s: ipMode %d\n", __FUNCTION__, ipMode);
      CuAssertTrue(tc, (ipMode == IPV6_ONLY));
   }
}

/*
 * Put this function at the bottom of the file.
 * It registers this suite of tests with the main tester.
 */
CuSuite *voiceGetSuite()
{
   CuSuite *suite = CuSuiteNew("voice");

   SUITE_ADD_TEST(suite, initTest);
   SUITE_ADD_TEST(suite, readMdmPhlTest);
   SUITE_ADD_TEST(suite, getParameterNamesTest);
   SUITE_ADD_TEST(suite, getParameterValuesTest);
   SUITE_ADD_TEST(suite, getParameterValuesTest2);
   SUITE_ADD_TEST(suite, setParameterValuesTest);

   SUITE_ADD_TEST(suite, callbackTest);
   SUITE_ADD_TEST(suite, voiceLinesTest);
   SUITE_ADD_TEST(suite, callLogTest);
   SUITE_ADD_TEST(suite, dhcpTest);
   SUITE_ADD_TEST(suite, sipLogTest);

   SUITE_ADD_TEST(suite, operStatTest);
   SUITE_ADD_TEST(suite, provStatTest);
   SUITE_ADD_TEST(suite, cfgStatTest);
   SUITE_ADD_TEST(suite, lineDiagTest);

   SUITE_ADD_TEST(suite, voiceDhcpHalTest);

   SUITE_ADD_TEST(suite, resetTest);

   return suite;
}
