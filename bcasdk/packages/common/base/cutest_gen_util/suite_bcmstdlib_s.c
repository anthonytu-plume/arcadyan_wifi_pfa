/***********************************************************************
 *
 * Copyright (c) 2025 Broadcom 
 * All Rights Reserved
 *
<:label-BRCM:2025:proprietary:standard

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
#include "CuTest.h"
#include "genutil_bcmstdlib_s.h"


/** Verify good call work
 */
void memcpy_s_1(CuTest *tc)
{
   char buf[1024]={0};
   char *src, *dest;
   const char *teststr="01234567";  // 8 byte test string
   int datalen = strlen(teststr);
   int rc;

   bcmuLog_notice("Starting... test good calls");

   src = buf;
   dest = &(buf[datalen]);
   snprintf(src, sizeof(buf), "%s", teststr);  // we will write null term into dest, but that is ok

   rc = memcpy_s(dest, sizeof(buf)-datalen, src, datalen);  // only copy string, not null term
   CuAssertTrue(tc, (rc == 0));

   rc = memcmp(dest, src, datalen);
   CuAssertTrue(tc, (rc == 0));

    // Now switch positions of src and dst
    memset(buf, 0, sizeof(buf));
    dest = buf;
    src = &(buf[datalen]);
    snprintf(src, sizeof(buf)-datalen, "%s", teststr);

    rc = memcpy_s(dest, datalen, src, datalen);  // only copy string, not null term
    CuAssertTrue(tc, (rc == 0));

    rc = memcmp(dest, src, datalen);
    CuAssertTrue(tc, (rc == 0));

    bcmuLog_notice("Passed.");
}

/** Verify bad calls are rejected
 */
void memcpy_s_2(CuTest *tc)
{
   char buf[1024]={0};
   char *src, *dest;
   const char *teststr="A1234567";  // 8 byte test string
   int datalen = strlen(teststr);
   int rc;

   bcmuLog_notice("Starting... test bad calls");

   src = buf;
   dest = &(buf[datalen]);

   // dest is NULL, will return error but dest cannot be zeroized
   dest[0] = 'x';
   rc = memcpy_s(NULL, 0, src, 6);
   CuAssertTrue(tc, (rc == EINVAL));
   CuAssertTrue(tc, dest[0] == 'x');

   // src is NULL, will return error and dest gets zeroized
   rc = memcpy_s(dest, 5, NULL, 0);
   CuAssertTrue(tc, (rc == EINVAL));
   CuAssertTrue(tc, buf[datalen] == '\0');

   // dest too big, but should not get zero'd
   dest[0] = 'x';
   rc = memcpy_s(dest, GENUTIL_COPY_MAX+1, src, 6);
   CuAssertTrue(tc, (rc == EINVAL));
   CuAssertTrue(tc, dest[0] == 'x');

   // count > dest size, but no overlap, dest gets zeroized
   dest[0] = 'x';
   dest[2] = 'x';
   dest[4] = 'x';
   rc = memcpy_s(dest, 5, src, 6);
   CuAssertTrue(tc, (rc == ERANGE));
   CuAssertTrue(tc, dest[0] == '\0');
   CuAssertTrue(tc, dest[2] == '\0');
   CuAssertTrue(tc, dest[4] == '\0');

   // [src, src+count] overlaps dest, dest is not zeroized
   dest[0] = 'x';
   rc = memcpy_s(dest, sizeof(buf)-datalen, src, datalen+1);
   CuAssertTrue(tc, (rc == ERANGE));
   CuAssertTrue(tc, dest[0] == 'x');

   // Now switch positions of src and dst.  dest is lower address.
   dest = buf;
   src = &(buf[datalen]);
   snprintf(src, sizeof(buf)-datalen, "%s", teststr);

   // [dest, dest+destsz] overlaps src
   dest[0] = 'x';
   dest[2] = 'x';
   dest[7] = 'x';
   rc = memcpy_s(dest, datalen+1, src, datalen);
   CuAssertTrue(tc, (rc == ERANGE));

   // Verify dest is zeroized up to src, but src is not touched
   CuAssertTrue(tc, dest[0] == '\0');
   CuAssertTrue(tc, dest[2] == '\0');
   CuAssertTrue(tc, dest[7] == '\0');
   CuAssertTrue(tc, src[0] == 'A');

   // count > dest size, but no overlap, so dest is zeroized
   dest[0] = 'x';
   dest[2] = 'x';
   dest[4] = 'x';
   rc = memcpy_s(dest, 5, src, 6);
   CuAssertTrue(tc, (rc == ERANGE));
   CuAssertTrue(tc, dest[0] == '\0');
   CuAssertTrue(tc, dest[2] == '\0');
   CuAssertTrue(tc, dest[4] == '\0');

   bcmuLog_notice("Passed.");
}

/** Verify good call work
 */
void strlcpy_1(CuTest *tc)
{
   char buf[1024]={0};
   const char *teststr="A1234567";  // 8 byte test string
   size_t datalen = strlen(teststr);
   size_t rc;
   int cmp;

   bcmuLog_notice("Starting... test good calls");

   memset(buf, 'x', sizeof(buf));
   rc = strlcpy(buf, teststr, sizeof(buf));
   CuAssertTrue(tc, (rc == datalen));

   cmp = memcmp(buf, teststr, datalen+1);
   CuAssertTrue(tc, (cmp == 0));


   memset(buf, 'x', sizeof(buf));
   rc = strlcpy(buf, teststr, datalen+1);  // make buf appear exactly the right size for teststr+null
   CuAssertTrue(tc, (rc == datalen));

   cmp = memcmp(buf, teststr, datalen+1);
   CuAssertTrue(tc, (cmp == 0));

   bcmuLog_notice("Passed.");
}

/** Verify bad calls are rejected.
 */
void strlcpy_2(CuTest *tc)
{
   char buf[1024]={0};
   const char *teststr="A1234567";  // 8 byte test string
   size_t datalen = strlen(teststr);
   size_t rc;

   bcmuLog_notice("Starting... test bad calls");

   rc = strlcpy(buf, NULL, sizeof(buf));
   CuAssertTrue(tc, (rc == 0));

   rc = strlcpy(NULL, teststr, sizeof(buf));
   CuAssertTrue(tc, (rc == datalen));
   
   rc = strlcpy(buf, teststr, 0);
   CuAssertTrue(tc, (rc == datalen));

   memset(buf, 'x', sizeof(buf));
   rc = strlcpy(buf, teststr, 4);  // string will get truncated, but terminating null is set
   CuAssertTrue(tc, (rc == datalen));  // still return datalen
   CuAssertTrue(tc, buf[0] == 'A');
   CuAssertTrue(tc, buf[1] == '1');
   CuAssertTrue(tc, buf[2] == '2');
   CuAssertTrue(tc, buf[3] == '\0');

   bcmuLog_notice("Passed.");
}

/** Verify good call work
 */
void strlcat_1(CuTest *tc)
{
   char buf[1024]={0};
   size_t rc;
   int cmp;

   bcmuLog_notice("Starting... test good calls");

   // easy case, lots of room
   memset(buf, 'x', sizeof(buf));
   snprintf(buf, sizeof(buf), "cat");
   rc = strlcat(buf, "hat", sizeof(buf));
   CuAssertTrue(tc, (rc == 6));

   cmp = memcmp(buf, "cathat", 7);  // compare strings, including null
   CuAssertTrue(tc, (cmp == 0));
   CuAssertTrue(tc, buf[7] == 'x');  // we did not write past the buf


   // exact fit
   memset(buf, 'x', sizeof(buf));
   snprintf(buf, sizeof(buf), "cat");
   rc = strlcat(buf, "hat", 7);
   CuAssertTrue(tc, (rc == 6));

   cmp = memcmp(buf, "cathat", 7);  // compare strings, including null
   CuAssertTrue(tc, (cmp == 0));
   CuAssertTrue(tc, buf[7] == 'x');  // we did not write past the buf


   // no data in src
   memset(buf, 'x', sizeof(buf));
   snprintf(buf, sizeof(buf), "cat");
   rc = strlcat(buf, "", 7);
   CuAssertTrue(tc, (rc == 3));

   cmp = memcmp(buf, "cat", 4);  // compare strings, including null
   CuAssertTrue(tc, (cmp == 0));
   CuAssertTrue(tc, buf[4] == 'x');  // we did not write past orig data

   bcmuLog_notice("Passed.");
}

/** Verify bad calls are rejected.
 */
void strlcat_2(CuTest *tc)
{
   char buf[1024]={0};
   size_t rc;
   int cmp;

   bcmuLog_notice("Starting... test bad calls");

   // No null termination in dest (destsz is only set to 3, should be at least 4)
   memset(buf, 'x', sizeof(buf));
   snprintf(buf, sizeof(buf), "cat");
   rc = strlcat(buf, "12345", 3);
   CuAssertTrue(tc, (rc == 3));  // destsz is returned

   cmp = memcmp(buf, "cat", 4);  // the original buf is still there
   CuAssertTrue(tc, (cmp == 0));

   // dest is already completely full, not able to take anything from src.
   memset(buf, 'x', sizeof(buf));
   snprintf(buf, sizeof(buf), "cat");
   rc = strlcat(buf, "12345", 4);
   CuAssertTrue(tc, (rc == 7));  // strlen(dest) + strlen(src)--up to destsz is returned

   cmp = memcmp(buf, "cat", 4);  // the original buf is still there
   CuAssertTrue(tc, (cmp == 0));
   CuAssertTrue(tc, buf[4] == 'x');  // we did not write past the orig buf

   // not enough room, src will be truncated, and dest is null terminated
   memset(buf, 'x', sizeof(buf));
   snprintf(buf, sizeof(buf), "cat");
   rc = strlcat(buf, "12345", 7);
   CuAssertTrue(tc, (rc == 8));  // strlen(dest) + strlen(src) is returned

   cmp = memcmp(buf, "cat123", 7);  // compare strings, src is truncated but null is still there
   CuAssertTrue(tc, (cmp == 0));
   CuAssertTrue(tc, buf[7] == 'x');  // we did not write past the null

   bcmuLog_notice("Passed.");
}


/*
 * Put this function at the bottom of the file.
 * It registers this suite of tests with the main tester.
 */
CuSuite *bcmstdlib_s_GetSuite()
{
   CuSuite *suite = CuSuiteNew("bcmstdlib_s");

   SUITE_ADD_TEST(suite, memcpy_s_1);
   SUITE_ADD_TEST(suite, memcpy_s_2);
   SUITE_ADD_TEST(suite, strlcpy_1);
   SUITE_ADD_TEST(suite, strlcpy_2);
   SUITE_ADD_TEST(suite, strlcat_1);
   SUITE_ADD_TEST(suite, strlcat_2);

   return suite;
}

