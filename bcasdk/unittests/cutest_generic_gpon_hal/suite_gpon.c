/***********************************************************************
*
<:copyright-BRCM:2020:proprietary:standard

   Copyright (c) 2020 Broadcom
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
#include <stdlib.h>
#include <unistd.h>
#include "bcm_ulog.h"
#include "bcm_retcodes.h"
#include "CuTest.h"
#include "bcm_generic_hal.h"
#include "bcm_generic_gpon_hal.h"
#include "cms_eid.h"  // for EID_GPON_MD


#define MAX_TRY 3
#define MAX_SLEEP_UPDOWN 60


/** Verify GetParameterName returns correct values
 * Expect to receive the full X_RDK_ONT data model.
 */
void getParameterNames(CuTest *tc)
{
    const char *fullpath = "Device.";
    BcmGenericParamInfo *paramInfoArray = NULL;
    UINT32 numParamInfos = 0;
    UINT32 i;
    BcmRet ret;

    bcmuLog_notice("Starting...");

    ret = bcm_generic_getParameterNames(fullpath, FALSE, 0,
                                        &paramInfoArray, &numParamInfos);
    if (ret == BCMRET_SUCCESS)
    {
        printf("\nGot %d parameters\n", numParamInfos);
        for (i = 0; i < numParamInfos; i++)
        {
            // Could also print out type, profile, writable, and isPassword.
            printf("[%03d] %s\n", i, paramInfoArray[i].fullpath);
        }

        bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);
    }
    else
    {
        bcmuLog_error("getParamNames failed, retcode %d", ret);
    }

    CuAssertTrue(tc, (ret == BCMRET_SUCCESS));
    bcmuLog_notice("Passed.");
}

/** Verify GetParameterValue
 */
void getParameterValues(CuTest *tc)
{
    const char *getParamValuesTestPath[] =
      {
       "Device.X_RDK_ONT.Gtc.TotalFecCodeWords",
       "Device.X_RDK_ONT.Gtc.HecErrorCount",
       "Device.X_RDK_ONT.Ploam.SerialNumber",
       "Device.X_RDK_ONT.Omci.RxBaseLineMessageCountValid",
       "Device.X_RDK_ONT.Omci.RxExtendedMessageCountValid",
       "Device.X_RDK_ONT.Ploam.RegistrationTimers.TO1",
       "Device.X_RDK_ONT.PhysicalMedia.1.Enable",
       "Device.X_RDK_ONT.PhysicalMedia.1.Alias",
       "Device.X_RDK_ONT.PhysicalMedia.1.Upstream",
       "Device.X_RDK_ONT.PhysicalMedia.1.Voltage.VoltageLevel",
      };
    UINT32 numFullpaths=sizeof(getParamValuesTestPath)/sizeof(char *);
    BcmGenericParamInfo *paramInfoArray = NULL;
    UINT32 numParamInfos = 0;
    UINT32 i;
    BcmRet ret;

    bcmuLog_notice("Starting...");

    ret = bcm_generic_getParameterValues(getParamValuesTestPath, numFullpaths,
                                         FALSE, 0,
                                         &paramInfoArray, &numParamInfos);

    if (ret == BCMRET_SUCCESS)
    {
        printf("\nGot %d parameters\n", numParamInfos);
        for (i = 0; i < numParamInfos; i++)
        {
            // could also print out profile, writable, and isPassword.
             printf("[%03d] %s (%s) %s\n", i,
                    paramInfoArray[i].fullpath,
                    paramInfoArray[i].type,
                    paramInfoArray[i].value);
         }

         bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);
    }
    else
    {
         bcmuLog_error("getParamValues failed, retcode %d", ret);
    }

    CuAssertTrue(tc, (ret == BCMRET_SUCCESS));
    bcmuLog_notice("Passed.");
}

int suite_gpon_publishInterfaceCallback(int pub, const BcmGponHalInterfaceStatus *status)
{
    bcmuLog_notice("Entered: pub=%d status: intfName=%s isLinkUp=%d fullpath=%s",
                   pub, status->intfName, status->isLinkUp, status->fullpath);
    return RETURN_OK;
}

/*
 * To test the GPON link status, connect the ONU to the OLT via the PON link,
 * perform ONU activation, and send OMCI messages.
 */
void linkUpDownTest(CuTest *tc __attribute__((unused)))
{
    int try = 0;

    while (try < MAX_TRY)
    {
        printf("Now send OMCI configuration\n");
        sleep(MAX_SLEEP_UPDOWN);
        try++;
    }
}

void halInit(CuTest *tc __attribute__((unused)))
{
    BcmGponHalConfig halConfig;
    int rc;

    bcmuLog_notice("\n===Starting hal_init===\n");
    memset(&halConfig, 0, sizeof(halConfig));
    halConfig.publishInterfaceStatusFp = suite_gpon_publishInterfaceCallback;
    halConfig.startApp = 1;
    halConfig.serverEid = EID_GPON_MD;  // pretend to be gpon_md (the real gpon_md must be killed before starting this test).
    rc = bcm_gpon_hal_init(&halConfig);
    if (rc != RETURN_OK)
    {
        bcmuLog_error("bcm_gpon_hal_init init failed ret=%d", rc);
        exit(-1);
    }

    /* Sleep for a few seconds to ensure data model is completely initialized. */
    sleep(5);

    bcmuLog_notice("Passed.");
    CuAssertTrue(tc, (rc == RETURN_OK));
}


/*
 * Put this function at the bottom of the file.
 * It registers this suite of tests with the main tester.
 */
CuSuite *genericGetSuite()
{
    CuSuite *suite = CuSuiteNew("generic_gpon_hal");

    SUITE_ADD_TEST(suite, halInit);
    SUITE_ADD_TEST(suite, getParameterNames);
    SUITE_ADD_TEST(suite, getParameterValues);
    SUITE_ADD_TEST(suite, linkUpDownTest);

    return suite;
}

