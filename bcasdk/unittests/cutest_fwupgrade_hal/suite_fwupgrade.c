/***********************************************************************
*
<:copyright-BRCM:2022:proprietary:standard

   Copyright (c) 2022 Broadcom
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
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include "bcm_ulog.h"
#include "CuTest.h"
#include "fwupgrade_hal.h"


static void fwupgradeFunc(void *data)
{
   int flags = *(int*)data;
   INT rc;

   pthread_detach(pthread_self());

   rc = (flags == 0) ? fwupgrade_hal_download() :
     fwupgrade_hal_update_and_factoryreset();
   if (rc != RETURN_OK)
   {
      bcmuLog_error("fwupgrade_hal_download(%d) failed, rc=%d",
        flags, rc);
   }
}

static INT downloadProc(INT flags, ULONG *pRebootReady)
{
   pthread_t fwupgradeThread;
   INT dlStatus = 0;
   ULONG rebootReady = 0;
   INT rc = RETURN_ERR;
   unsigned int count = 0;

   bcmuLog_notice("Starting..., flags=%d", flags);

   /* Create a child thread to download and flash the image. */
   if (pthread_create(&fwupgradeThread, NULL, (void*)&fwupgradeFunc,
     &flags) != 0)
   {
      rc = RETURN_ERR;
      bcmuLog_error("Failed to create firmware download thread");
      goto out1;
   }

   /* Give fwupgradeThread chance to run. */
   sleep(2);

   bcmuLog_notice("Waiting for firmware download...");

   while (1)
   {
      dlStatus = fwupgrade_hal_get_download_status();

      if ((dlStatus >= 0) && (dlStatus <= 100))
      {
         bcmuLog_notice("Waiting for firmware download, status=%d, count=%u",
           dlStatus, count++);
         if (count >= 12)
         {
            bcmuLog_notice("Wait for too long, status=%d, count=%u. Abort",
              dlStatus, count);
            break;
         }
         else
         {
            sleep(10);
         }
      }
      else if (dlStatus == 200)
      {
         /* Download is completed. */
         break;
      }
      else if (dlStatus >= 400)
      {
         bcmuLog_notice("Firmware download failed with status %d", dlStatus);
         goto out1;
      }
   }

   bcmuLog_notice("Firmware download completed");

   bcmuLog_notice(" Waiting for reboot ready...");

   count = 0;

   while (1)
   {
      rc = fwupgrade_hal_reboot_ready(&rebootReady);

      if ((rc == RETURN_OK) && (rebootReady == 1))
      {
         break;
      }
      else
      {
         bcmuLog_notice("Waiting for reboot ready, count=%u", count++);
         if (count >= 6)
         {
            bcmuLog_notice("Wait for too long, status=%d, count=%u, "
              "rc=%d. Abort", rebootReady, count, rc);
            break;
         }
         else
         {
            sleep(10);
         }
      }
   }

   bcmuLog_notice("Waiting for reboot ready over");

out1:
   *pRebootReady = rebootReady;
   return rc;
}

void setDownloadUrl(CuTest *tc)
{
   char url[256];
   char fileName[128];
   INT rc;

   bcmuLog_notice("Starting...");

   printf("\n\nPlease type file server URL (example: ftp://172.30.40.50/) "
     "and then the Enter key...\n");
   scanf("%s", url);
   printf("URL=%s\n", url);

   printf("\n\nPlease type firmware file name (example: image.pkgtb) "
     "and then the Enter key...\n");
   scanf("%s", fileName);
   printf("fileName=%s\n", fileName);

   rc = fwupgrade_hal_set_download_url(url, fileName);
   bcmuLog_debug("rc=%d", rc);

   CuAssertTrue(tc, (rc == RETURN_OK));

   bcmuLog_notice("Passed.\n");
}

void getDownloadUrl(CuTest *tc)
{
   char url[1024] = {0};
   char filename[1024] = {0};
   INT rc;

   bcmuLog_notice("Starting...");

   rc = fwupgrade_hal_get_download_url(url, filename);
   bcmuLog_notice("rc=%d url=%s, filename=%s", rc, url, filename);

   CuAssertTrue(tc, (rc == RETURN_OK));

   bcmuLog_notice("Passed.\n");
}

void setDownloadInterface(CuTest *tc)
{
   unsigned int interface;
   INT rc;

   bcmuLog_notice("Starting...");

   interface = 1;
   rc = fwupgrade_hal_set_download_interface(interface);
   bcmuLog_notice("rc=%d interface=%d", rc, interface);

   CuAssertTrue(tc, (rc == RETURN_OK));

   bcmuLog_notice("Passed.\n");
}

void getDownloadInterface(CuTest *tc)
{
   unsigned int interface = 0;
   INT rc;

   bcmuLog_notice("Starting...");

   rc = fwupgrade_hal_get_download_interface(&interface);
   bcmuLog_notice("rc=%d interface=%d", rc, interface);

   CuAssertTrue(tc, (rc == RETURN_OK));
   CuAssertTrue(tc, (interface == 0) || (interface == 1));

   bcmuLog_notice("Passed.\n");
}

void runDownload(CuTest *tc)
{
   ULONG rebootReady = 0;
   INT rc = RETURN_ERR;

   rc = downloadProc(0, &rebootReady);

   CuAssertTrue(tc, (rc == RETURN_OK));
   CuAssertTrue(tc, (rebootReady == 1));

   bcmuLog_notice("Passed.\n");
}

void runDownloadFactoryReset(CuTest *tc)
{
   ULONG rebootReady = 0;
   INT rc = RETURN_ERR;

   rc = downloadProc(1, &rebootReady);

   CuAssertTrue(tc, (rc == RETURN_OK));
   CuAssertTrue(tc, (rebootReady == 1));

   bcmuLog_notice("Passed.\n");
}

void getDownloadStatus(CuTest *tc)
{
   INT rc;

   bcmuLog_notice("Starting...");

   rc = fwupgrade_hal_get_download_status();
   bcmuLog_notice("rc=%d", rc);

   /* 200: Download is completed and waiting for reboot. */
   CuAssertTrue(tc, (rc <= 200));

   bcmuLog_notice("Passed.\n");
}

void getDownloadRebootReady(CuTest *tc)
{
   ULONG val;
   INT rc;

   bcmuLog_notice("Starting...");

   rc = fwupgrade_hal_reboot_ready(&val);
   bcmuLog_notice("rc=%d", rc);

   CuAssertTrue(tc, (rc == RETURN_OK));

   /* Reboot ready. */
   CuAssertTrue(tc, (val == 1));

   bcmuLog_notice("Passed.\n");
}

/*
 * Put this function at the bottom of the file.
 * It registers this suite of tests with the main tester.
 */
CuSuite *fwupgradeGetSuite()
{
   CuSuite *suite = CuSuiteNew("fwupgrade");

   SUITE_ADD_TEST(suite, setDownloadUrl);
   SUITE_ADD_TEST(suite, getDownloadUrl);
   SUITE_ADD_TEST(suite, setDownloadInterface);
   SUITE_ADD_TEST(suite, getDownloadInterface);
   SUITE_ADD_TEST(suite, runDownload);
   /* SUITE_ADD_TEST(suite, runDownloadFactoryReset); */
   SUITE_ADD_TEST(suite, getDownloadStatus);
   SUITE_ADD_TEST(suite, getDownloadRebootReady);

   return suite;
}
