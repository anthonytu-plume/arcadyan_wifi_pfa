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
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>

#include "CuTest.h"
#include "bcm_ulog.h"
#include "vlan_hal.h"  // RDK VLAN HAL header file

// These 4 are return code from "hidden" util functions inside Broadcom's
// vlan hal impl.
#define GROUP_EXIST       0
#define GROUP_NOT_EXIST   1
#define VIF_EXIST      0
#define VIF_NOT_EXIST  1

#define TEST_GROUP_NAME  "cutestBr"
// In RDK, eth0 is renamed as erouter0 for ethWan, so use eth1 for vlan testing.
#define TEST_If_NAME     "eth1"
#define TEST_GROUP_VID   "100"

int group_exists(const char *groupName)
{
   char pathname[1000] = {0};
   struct stat statbuf;
   int rc;

   snprintf(pathname, sizeof(pathname), "/sys/devices/virtual/net/%s", groupName);
   rc = stat(pathname, &statbuf);
   if (rc == 0)
   {
      // file is found, bridge exists.
      return 1;
   }
   return 0;
}

/* Verify basic addGroup functionality */
void addGroup(CuTest *tc)
{
    int rc;
    
    bcmuLog_notice("##########################################");
    bcmuLog_notice("### start to add groupName : %s", TEST_GROUP_NAME);
    bcmuLog_notice("    verify bridge currently does not exist on the system...");
    rc = _is_this_group_available_in_linux_bridge(TEST_GROUP_NAME);
    CuAssertTrue(tc, (rc == GROUP_NOT_EXIST));

    bcmuLog_notice("    adding group : %s ", TEST_GROUP_NAME);
    rc = vlan_hal_addGroup(TEST_GROUP_NAME, TEST_GROUP_VID);
    CuAssertTrue(tc, (rc == RETURN_OK));

    bcmuLog_notice("    verify bridge exists on the system...");
    rc = _is_this_group_available_in_linux_bridge(TEST_GROUP_NAME);
    CuAssertTrue(tc, (rc == GROUP_EXIST));
    bcmuLog_notice("    passed!!");
    bcmuLog_notice("##########################################");
    //vlan_hal_printAllGroup();
}


/* Verify basic addGroup functionality */
void delGroup(CuTest *tc)
{
    int rc;
    
    bcmuLog_notice("##########################################");
    bcmuLog_notice("### start to del groupName : %s", TEST_GROUP_NAME);
    bcmuLog_notice("    verify bridge currently exists on the system...");
    rc = _is_this_group_available_in_linux_bridge(TEST_GROUP_NAME);
    CuAssertTrue(tc, (rc == GROUP_EXIST));

    bcmuLog_notice("    delete group : %s", TEST_GROUP_NAME);
    rc = vlan_hal_delGroup(TEST_GROUP_NAME);
    CuAssertTrue(tc, (rc == RETURN_OK));

    bcmuLog_notice("   verify bridge no longer exists on the system...");
    rc = _is_this_group_available_in_linux_bridge(TEST_GROUP_NAME);
    CuAssertTrue(tc, (rc == GROUP_NOT_EXIST));

    bcmuLog_notice("   passed!!");
    bcmuLog_notice("##########################################");
}

/* Verify basic addVif functionality */
void addVif(CuTest *tc)
{
    int rc;
    
    bcmuLog_notice("##########################################");
    bcmuLog_notice("### start to add VIF: %s.%s to GROUP: %s",
                    TEST_If_NAME,TEST_GROUP_VID, TEST_GROUP_NAME);

    bcmuLog_notice("    verify bridge exists on the system...");
    rc = _is_this_group_available_in_linux_bridge(TEST_GROUP_NAME);
    CuAssertTrue(tc, (rc == GROUP_EXIST));

    bcmuLog_notice("    verify VIF currently does not exist on the system...");
    rc = _is_this_interface_available_in_linux_bridge(TEST_If_NAME,TEST_GROUP_VID);
    CuAssertTrue(tc, (rc == VIF_NOT_EXIST));
    
    bcmuLog_notice("    adding VIF : %s.%s ", TEST_If_NAME,TEST_GROUP_VID);
    rc = vlan_hal_addInterface(TEST_GROUP_NAME, TEST_If_NAME, TEST_GROUP_VID);
    CuAssertTrue(tc, (rc == RETURN_OK));

    bcmuLog_notice("    passed!!");
    bcmuLog_notice("##########################################");
    //vlan_hal_printGroup(TEST_GROUP_NAME);
}

/* Verify basic delVif functionality */
void delVif(CuTest *tc)
{
    int rc;

    bcmuLog_notice("##########################################");
    bcmuLog_notice("### start to del VIF: %s.%s from GROUP: %s",
                    TEST_If_NAME,TEST_GROUP_VID, TEST_GROUP_NAME);

    bcmuLog_notice("    verify bridge exists on the system...");
    rc = _is_this_group_available_in_linux_bridge(TEST_GROUP_NAME);
    CuAssertTrue(tc, (rc == GROUP_EXIST));

    bcmuLog_notice("    verify VIF currently exist on the system...");
    rc = _is_this_interface_available_in_given_linux_bridge(TEST_If_NAME,TEST_GROUP_NAME,TEST_GROUP_VID);
    CuAssertTrue(tc, (rc == VIF_EXIST));

    // This test really belongs in printInfo, but we need to print it before
    // we delete it.
    bcmuLog_notice("    printGroup of %s", TEST_GROUP_NAME);
    rc = vlan_hal_printGroup(TEST_GROUP_NAME);
    CuAssertTrue(tc, (rc == RETURN_OK));

    bcmuLog_notice("    deleteing VIF : %s.%s ", TEST_If_NAME,TEST_GROUP_VID);
    rc = vlan_hal_delInterface(TEST_GROUP_NAME, TEST_If_NAME, TEST_GROUP_VID);
    CuAssertTrue(tc, (rc == RETURN_OK));

    bcmuLog_notice("    passed!!");
    bcmuLog_notice("##########################################");
    //vlan_hal_printGroup(TEST_GROUP_NAME);
}

/* Verify the print functions. */
void printInfo(CuTest *tc)
{
   int rc;

   bcmuLog_notice("##########################################");
   bcmuLog_notice("test various print commands\n");

   bcmuLog_notice("printAllGroup");
   rc = vlan_hal_printAllGroup();
   CuAssertTrue(tc, (rc == RETURN_OK));

   bcmuLog_notice("print_all_vlanId_Configuration");
   rc = print_all_vlanId_Configuration();
   CuAssertTrue(tc, (rc == RETURN_OK));

   bcmuLog_notice("    passed!!");
}

/*
 * Put this function at the bottom of the file.
 * It registers this suite of tests with the main tester.
 */
CuSuite *vlanGetSuite()
{
   CuSuite *suite = CuSuiteNew("vlan");

   SUITE_ADD_TEST(suite, addGroup);
   SUITE_ADD_TEST(suite, addVif);
   SUITE_ADD_TEST(suite, printInfo);

   SUITE_ADD_TEST(suite, delVif);
   SUITE_ADD_TEST(suite, delGroup);
   SUITE_ADD_TEST(suite, printInfo);

   return suite;
}
