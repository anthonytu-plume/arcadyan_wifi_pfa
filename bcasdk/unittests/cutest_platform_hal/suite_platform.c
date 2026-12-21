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
#include <stdlib.h>
#include <string.h>
#include "bcm_ulog.h"
#include "cms_version.h"
#include "CuTest.h"
#include "platform_hal.h"  // this is the RDK header file



/** Verify GetModelName returns expected string.
 */
void getModelName(CuTest *tc)
{
   char buf[64]={0};
   int rc;

   bcmuLog_notice("starting...");

   rc = platform_hal_GetModelName(buf);
   bcmuLog_debug("rc=%d modelName=%s", rc, buf);

   CuAssertTrue(tc, (rc == 0));
   // Just check for the beginning of the string.  If wrong, go through
   // CuAssert to fail the test.
   if ((strncmp(buf, "963", 3)) &&
       (strncmp(buf, "968", 3)))
   {
      bcmuLog_error("bad model name: expected 963*/968* got %s", buf);
      CuAssertStrEquals(tc, "963*/968*", buf);
   }

   bcmuLog_notice("passed.");
}

/** Verify GetSoftwareVersion returns expected string.
 */
void getSoftwareVersion(CuTest *tc)
{
   char buf[64]={0};
   int rc;

   bcmuLog_notice("starting...");


   rc = platform_hal_GetSoftwareVersion(buf, sizeof(buf));
   bcmuLog_notice("rc=%d SW_version=%s", rc, buf);

   CuAssertTrue(tc, (rc == 0));
   // Just check for the beginning of the string.  If wrong, go through
   // CuAssert to fail the test.
   if (strncmp(buf, CMS_RELEASE_VERSION, 4))
   {
      bcmuLog_error("bad software version: expected %s got %s", CMS_RELEASE_VERSION, buf);
      CuAssertStrEquals(tc, CMS_RELEASE_VERSION, buf);
   }

   bcmuLog_notice("passed.");
}


/** Verify GetBootloaderVersion returns OK.
 */
void getBootloaderVersion(CuTest *tc)
{
   char buf[64]={0};
   int rc;

   bcmuLog_notice("starting...");

   rc = platform_hal_GetBootloaderVersion(buf, sizeof(buf));
   bcmuLog_notice("rc=%d bootloader_ver=%s", rc, buf);

   CuAssertTrue(tc, (rc == 0));
   CuAssertTrue(tc, (strlen(buf) > 0));

   // Do not check the expected value anymore.
   // The value will change along with the release.

   bcmuLog_notice("passed.");
}


/** Verify GetFirmwareName returns OK.
 */
void getFirmwareName(CuTest *tc)
{
   char buf[64]={0};
   int rc;

   bcmuLog_notice("starting...");

   rc = platform_hal_GetFirmwareName(buf, sizeof(buf));
   bcmuLog_notice("rc=%d firmwareName=%s", rc, buf);

   CuAssertTrue(tc, (rc == 0));

   // Do not check the expected value anymore.
   // The name will change along with the release.

   bcmuLog_notice("passed.");
}

void getFirmwareBankInfo(CuTest *tc)
{
   int rc;
   PFW_BANK_INFO pfw_bank = NULL;

   bcmuLog_notice("starting...");

   pfw_bank = malloc(sizeof(FW_BANK_INFO));
   rc = platform_hal_GetFirmwareBankInfo(INACTIVE_BANK, pfw_bank);
   bcmuLog_notice("rc=%d INACTIVE_BANK name=%s, state=%s",
      rc, pfw_bank->fw_name, pfw_bank->fw_state);

   // Only check the return value for inactive bank
   CuAssertTrue(tc, (rc == 0));

   bcmuLog_notice("passed.");
}


/** Verify GetBaseMacAddress returns expected string.
 */
void getBaseMacAddress(CuTest *tc)
{
   char buf[64]={0};
   int rc;

   bcmuLog_notice("starting...");


   rc = platform_hal_GetBaseMacAddress(buf);
   bcmuLog_notice("rc=%d base macaddr=%s", rc, buf);

   CuAssertTrue(tc, (rc == 0));
   // Just check for colons in the string.
   if (buf[2] != ':' || buf[5] != ':' || buf[8] != ':' ||
       buf[11] != ':' || buf[14] != ':')
   {
      bcmuLog_error("bad mac address: expected xx:xx:xx:yy:yy:yy got %s", buf);
      CuAssertStrEquals(tc, "xx:xx:xx:yy:yy:yy", buf);
   }

   bcmuLog_notice("passed.");
}


static ULONG totalMem=0;
static ULONG freeMem=0;
static ULONG usedMem=0;

/** Verify GetTotalMemory returns a reasonable value.
 */
void getTotalMem(CuTest *tc)
{
   int rc;

   bcmuLog_notice("starting...");

   rc = platform_hal_GetTotalMemorySize(&totalMem);
   bcmuLog_notice("rc=%d totalMem=%lu KB (%lu MB)", rc, totalMem*1024, totalMem);

   CuAssertTrue(tc, (rc == 0));
   // Just make sure totalMemory (in MB) is some sane amount, at least 128MB
   CuAssertTrue(tc, (totalMem > 128));

   bcmuLog_notice("passed.");
}

/** Verify GetFreeMemory returns a reasonable value.
 */
void getFreeMem(CuTest *tc)
{
   int rc;

   bcmuLog_notice("starting...");

   rc = platform_hal_GetFreeMemorySize(&freeMem);
   bcmuLog_notice("rc=%d freeMem=%lu KB (%lu MB)", rc, freeMem*1024, freeMem);

   CuAssertTrue(tc, (rc == 0));
   CuAssertTrue(tc, (totalMem > freeMem));

   bcmuLog_notice("passed.");
}

/** Verify GetUsedMemory returns a reasonable value.
 */
void getUsedMem(CuTest *tc)
{
   int rc;
   ULONG expUsed, expUsedUpper, expUsedLower;

   bcmuLog_notice("starting...");

   rc = platform_hal_GetUsedMemorySize(&usedMem);
   bcmuLog_notice("rc=%d usedMem=%lu KB (%lu MB)", rc, usedMem*1024, usedMem);

   CuAssertTrue(tc, (rc == 0));

   // Free and used memory can change dynamically, so compare +/- 10%
   expUsed = totalMem - freeMem;
   expUsedUpper = expUsed + (expUsed / 10);
   expUsedLower = expUsed - (expUsed / 10);
   bcmuLog_notice("%lu > %lu > %lu", expUsedUpper, usedMem, expUsedLower);

   CuAssertTrue(tc, (expUsedUpper > usedMem && usedMem > expUsedLower));

   bcmuLog_notice("passed.");
}

void getTotalDisk(CuTest *tc)
{
   char buf[64]={0};
   int totalDisk=0;
   int rc;

   bcmuLog_notice("starting...");

   rc = platform_hal_GetHardware(buf);
   bcmuLog_debug("rc=%d flash size=%s MB", rc, buf);

   CuAssertTrue(tc, (rc == 0));
   totalDisk = atoi(buf);
   CuAssertTrue(tc, (totalDisk > 0));

   bcmuLog_notice("passed.");
}

void getDiskUsed(CuTest *tc)
{
   char buf[64]={0};
   int usedMem=0;
   int rc;

   bcmuLog_notice("starting...");

   rc = platform_hal_GetHardware_MemUsed(buf);
   bcmuLog_notice("rc=%d usedMem=%s MB", rc, buf);

   usedMem = atoi(buf);
   CuAssertTrue(tc, (usedMem > 0));
   CuAssertTrue(tc, (rc == 0));

   bcmuLog_notice("passed.");
}


void getDiskFree(CuTest *tc)
{
   char buf[64]={0};
   int rc;

   bcmuLog_notice("starting...");

   rc = platform_hal_GetHardware_MemFree(buf);
   bcmuLog_notice("rc=%d freeMem=%s MB", rc, buf);

   // For read-only filesystem, this is 0, so no point in checking value.
   CuAssertTrue(tc, (rc == 0));

   bcmuLog_notice("passed.");
}


void setImageState(CuTest *tc)
{
   int rc;

   bcmuLog_notice("starting...");

   // Very hard to do a unittest for this function since it would require
   // knowing the state of both images in the flash and doing a few reboots.
   // So just make the call and verify that we don't get an error.
   // See additional comments in platform_hal_SetDeviceCodeImageValid.
   printf("You might see an error message about /dev/watchdog (EBUSY), wdtd.  Safe to ignore.\n");
   fflush(stdout);
   rc = platform_hal_SetDeviceCodeImageValid(TRUE);
   CuAssertTrue(tc, (rc == 0));

   bcmuLog_notice("passed.");
}

static int add_dhcp_opt_to_list(dhcp_opt_list ** opt_list, int opt, char * opt_val)
{

    if ((opt_list == NULL) || (opt <= 0) ||(opt >= DHCPV4_OPT_END) )
    {
        return -1;
    }

    dhcp_opt_list * new_dhcp_opt = malloc (sizeof(dhcp_opt_list));
    if (new_dhcp_opt == NULL)
    {
        return -1;
    }
    memset (new_dhcp_opt, 0, sizeof(dhcp_opt_list));
    new_dhcp_opt->dhcp_opt = opt;
    new_dhcp_opt->dhcp_opt_val = opt_val;

    if (*opt_list != NULL)
    {
        new_dhcp_opt->next = *opt_list;
    }
    *opt_list = new_dhcp_opt;

    return 0;

}

static void free_opt_list_data (dhcp_opt_list * opt_list)
{
    dhcp_opt_list * tmp_node = NULL;

    if (opt_list == NULL)
    {
        return;
    }

    while (opt_list)
    {
        tmp_node = opt_list;
        opt_list = opt_list->next;
        if (tmp_node->dhcp_opt_val)
        {
            // DHCPv4 send opt will have opt_val
            free(tmp_node->dhcp_opt_val);
        }
        free(tmp_node);
    }
}

#define VDR_MAX_DHCP_OPTION_LEN      384 
void getDhcpv4Options(CuTest *tc)
{
   int rc;
   char *pbuf_option43 = NULL;
   char *pbuf_option60 = NULL;
   char *pbuf_option125 = NULL;
   dhcp_opt_list * req_opt_list = NULL;
   dhcp_opt_list * send_opt_list = NULL;

   bcmuLog_notice("starting...");

   pbuf_option43 = (char *)malloc(VDR_MAX_DHCP_OPTION_LEN);
   pbuf_option60 = (char *)malloc(VDR_MAX_DHCP_OPTION_LEN);
   pbuf_option125 = (char *)malloc(VDR_MAX_DHCP_OPTION_LEN);

   memset(pbuf_option43, 0, VDR_MAX_DHCP_OPTION_LEN);
   memset(pbuf_option60, 0, VDR_MAX_DHCP_OPTION_LEN);
   memset(pbuf_option125, 0, VDR_MAX_DHCP_OPTION_LEN);
   add_dhcp_opt_to_list(&send_opt_list, DHCPV4_OPT_43, pbuf_option43);
   add_dhcp_opt_to_list(&send_opt_list, DHCPV4_OPT_60, pbuf_option60);
   add_dhcp_opt_to_list(&send_opt_list, DHCPV4_OPT_125, pbuf_option125);

   rc = platform_hal_GetDhcpv4_Options(&req_opt_list, &send_opt_list);
   bcmuLog_debug("option43: %s\n", pbuf_option43);
   bcmuLog_debug("option60: %s\n", pbuf_option60);
   bcmuLog_debug("option125: %s\n", pbuf_option125);

   CuAssertTrue(tc, (rc == 0));
   free_opt_list_data(req_opt_list);
   free_opt_list_data(send_opt_list);

   bcmuLog_notice("passed.");
}

void getDhcpv6Options(CuTest *tc)
{
   int rc;
   char *pbuf_option17 = NULL;
   dhcp_opt_list * req_opt_list = NULL;
   dhcp_opt_list * send_opt_list = NULL;

   bcmuLog_notice("starting...");

   pbuf_option17 = (char *)malloc(VDR_MAX_DHCP_OPTION_LEN);

   memset(pbuf_option17, 0, VDR_MAX_DHCP_OPTION_LEN);
   add_dhcp_opt_to_list(&send_opt_list, DHCPV6_OPT_17, pbuf_option17);
   rc = platform_hal_GetDhcpv6_Options(&req_opt_list, &send_opt_list);
   bcmuLog_debug("option17: %s\n", pbuf_option17);
   

   CuAssertTrue(tc, (rc == 0));
   free_opt_list_data (req_opt_list);
   free_opt_list_data (send_opt_list);

   bcmuLog_notice("passed.");
}

void getCpuSpeed(CuTest *tc)
{
   char buf[64]={0};
   double speed=0;
   int rc;

   bcmuLog_notice("starting...");

   rc = platform_hal_GetCPUSpeed(buf);

   speed = strtod(buf, NULL);
   bcmuLog_notice("rc=%d speed=%s(=%.2f) MHZ", rc, buf, speed);

   CuAssertTrue(tc, (speed > 0));
   CuAssertTrue(tc, (rc == 0));

   bcmuLog_notice("passed.");
}

/*
 * Put this function at the bottom of the file.
 * It registers this suite of tests with the main tester.
 */
CuSuite *platformGetSuite()
{
   CuSuite *suite = CuSuiteNew("platform");

   SUITE_ADD_TEST(suite, getDhcpv4Options);
   SUITE_ADD_TEST(suite, getDhcpv6Options);

   SUITE_ADD_TEST(suite, getModelName);
   SUITE_ADD_TEST(suite, getSoftwareVersion);
   SUITE_ADD_TEST(suite, getBootloaderVersion);
   SUITE_ADD_TEST(suite, getFirmwareName);
   SUITE_ADD_TEST(suite, getFirmwareBankInfo);
   SUITE_ADD_TEST(suite, getBaseMacAddress);
   SUITE_ADD_TEST(suite, getTotalMem);  // order is important
   SUITE_ADD_TEST(suite, getFreeMem);   // order is important
   SUITE_ADD_TEST(suite, getUsedMem);   // order is important
   SUITE_ADD_TEST(suite, getTotalDisk);
   SUITE_ADD_TEST(suite, getDiskUsed);
   SUITE_ADD_TEST(suite, getDiskFree);
   SUITE_ADD_TEST(suite, getCpuSpeed);
   SUITE_ADD_TEST(suite, setImageState);

   return suite;
}
