/*
* <:copyright-BRCM:2006:proprietary:standard
*
*    Copyright (c) 2006 Broadcom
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
:>
*/

#include "cms.h"
#include "cms_util.h"
#include "CuTest.h"

/*!\file suite_psp.c
 * \brief Persistent Scratch Pad test functions.
 */

#ifdef skip_this_test
// Since SQA will run this on their boards, do not erase all PSP since there
// might be other important info in there.

/*! \brief 32.1.1 Clear the entire scratch pad.
 *
 * @param tc Test context.
 */
void clearAll(CuTest *tc)
{
   CmsRet ret;

   cmsLog_notice("starting...");

   ret = cmsPsp_clearAll();

   CuAssert(tc, "bad ret code", (ret == CMSRET_SUCCESS));

   cmsLog_notice("passed.");
}
#endif

// Since SQA will run this on their boards, delete any keys we added to PSP
// at the end of the test.  We need to leave the PSP in the same state as
// the begining of the test.
void cleanup(CuTest *tc)
{
   CmsRet ret;

   cmsLog_notice("starting...");

   /* erase the bigz token */
   ret = cmsPsp_set("bigz", NULL, 0);
   CuAssertIntEquals_Msg(tc, "write of 0 length bigz token failed", CMSRET_SUCCESS, ret);

   /* erase the unittest token */
   ret = cmsPsp_set("unittest", NULL, 0);
   CuAssertIntEquals_Msg(tc, "write of 0 length unittest token failed", CMSRET_SUCCESS, ret);

   cmsLog_notice("passed.");
}


/*! \brief 32.1.2 Test setting of a valid token buffer.
 *
 * @param tc Test context.
 */
void setget1(CuTest *tc)
{
   UINT8 origBuf[BUFLEN_256];
   UINT8 newBuf[BUFLEN_256]={0};
   const char *longkey="testreallylongkey";
   SINT32 i=0, eq, count;
   CmsRet ret;

   cmsLog_notice("starting...");

   for (i=0; i < BUFLEN_256; i++)
   {
      origBuf[i] = (UINT8) i;
   }

   cmsLog_debug("write out token unittest with 256 bytes of data");
   ret = cmsPsp_set("unittest", origBuf, BUFLEN_256);
   CuAssert(tc, "bad ret code", (ret == CMSRET_SUCCESS));

   cmsLog_debug("read the token back and verify contents");
   count = cmsPsp_get("unittest", newBuf, BUFLEN_256);
   cmsLog_debug("cmsPsp_get returned %d", count);
   CuAssertIntEquals_Msg(tc, "bad ret code from read", 256, count);

   eq = bcmp(origBuf, newBuf, BUFLEN_256);
   CuAssert(tc, "buffers not equal", (eq == 0));


   cmsLog_debug("now try to read in a non-existent token");
   count = cmsPsp_get("blazz", newBuf, BUFLEN_256);
   CuAssertIntEquals_Msg(tc, "should have gotten return code of 0 for non-existent token", 0, count);


   cmsLog_debug("try to create a key longer than 15 byte limit");
   ret = cmsPsp_set(longkey, newBuf, BUFLEN_256);
   CuAssert(tc, "should be an error", (ret != CMSRET_SUCCESS));
   cmsLog_debug("longkey=%s got ret=%d, as expected", longkey, ret);

   cmsLog_debug("now try to read in a non-existent/ long token");
   count = cmsPsp_get(longkey, newBuf, BUFLEN_256);
   CuAssertIntEquals_Msg(tc, "should have gotten return code of 0 for non-existent token", 0, count);

   cmsLog_notice("passed.");
}


/*! \brief 32.1.3 Verify that kernel will not overflow user buffer if
 *                the supplied user buffer is smaller than the data that
 *                the user asked for.
 *
 * @param tc Test context.
 */
void setget2(CuTest *tc)
{
   UINT8 buf[BUFLEN_256]={0};
   UINT8 buf2[8]={0};
   SINT32 count, eq;

   cmsLog_notice("starting...");

   /*
    * Purposely only ask for 8 bytes from a scratchpad area
    * which we know was set to 256 bytes in the previous test.
    * Kernel should not overflow our buffer, instead, it should 
    * return -256, which indicates that we need a 256 byte buffer
    * to hold the requested data.
    */
   cmsLog_debug("ask for a 256 byte token but only provide 8 byte buffer");
   count = cmsPsp_get("unittest", buf, 8);
   CuAssertIntEquals_Msg(tc, "expected kernel to indicate number of bytes needed", -256, count);

   // Also, kernel should not write any data into buf at all
   eq = bcmp(buf, buf2, 8);
   CuAssert(tc, "buffers not equal", (eq == 0));
   cmsLog_debug("no data written, as expected");

   cmsLog_notice("passed.");
}


/*! \brief 32.1.4 Verify setting of multiple tokens and being able to read them all back.
 *
 * @param tc Test context.
 */
void setget3(CuTest *tc)
{
   UINT8 buf1[BUFLEN_256];
   UINT8 buf2[23];
   UINT8 buf3[711];
   UINT8 newBuf[BUFLEN_1024];
   SINT32 i=0, eq, count;
   CmsRet ret;

   cmsLog_notice("starting...");

   /* this was the pattern from setget1 */
   for (i=0; i < BUFLEN_256; i++)
   {
      buf1[i] = (UINT8) i;
   }

   memset(buf2, 0x31, sizeof(buf2));

   memset(buf3, 0xf0, sizeof(buf3));


   cmsLog_debug("write out token shorty with 23 bytes of data");
   ret = cmsPsp_set("shorty", buf2, sizeof(buf2));
   CuAssertIntEquals_Msg(tc, "write of shorty failed", CMSRET_SUCCESS, ret);

   cmsLog_debug("write out token bigz with 711 bytes of data");
   ret = cmsPsp_set("bigz", buf3, sizeof(buf3));
   CuAssertIntEquals_Msg(tc, "write of biz failed", CMSRET_SUCCESS, ret);


   cmsLog_debug("read unittest token back and verify contents");
   memset(newBuf, 0, sizeof(newBuf));
   count = cmsPsp_get("unittest", newBuf, sizeof(newBuf));
   CuAssertIntEquals_Msg(tc, "bad ret code from read", 256, count);

   eq = bcmp(buf1, newBuf, sizeof(buf1));
   CuAssert(tc, "buffers not equal", (eq == 0));


   cmsLog_debug("read bigz token back and verify contents");
   memset(newBuf, 0, sizeof(newBuf));
   count = cmsPsp_get("bigz", newBuf, sizeof(newBuf));
   CuAssertIntEquals_Msg(tc, "bad ret code from read", 711, count);

   eq = bcmp(buf3, newBuf, sizeof(buf3));
   CuAssert(tc, "buffers not equal", (eq == 0));


   cmsLog_debug("read shorty token back and verify contents");
   memset(newBuf, 0, sizeof(newBuf));
   count = cmsPsp_get("shorty", newBuf, sizeof(newBuf));
   CuAssertIntEquals_Msg(tc, "bad ret code from read", 23, count);

   eq = bcmp(buf2, newBuf, sizeof(buf2));
   CuAssert(tc, "buffers not equal", (eq == 0));


   cmsLog_notice("passed.");
}


/*! \brief 32.1.5 Verify that setting a token with data buf len of 0 deletes the token.
 *
 * @param tc Test context.
 */
void setget4(CuTest *tc)
{
   UINT8 buf3[711];
   UINT8 newBuf[BUFLEN_1024];
   SINT32 eq, count;
   CmsRet ret;

   cmsLog_notice("starting...");

   /* erase the shorty token */
   ret = cmsPsp_set("shorty", NULL, 0);
   CuAssertIntEquals_Msg(tc, "write of 0 length shorty token failed", CMSRET_SUCCESS, ret);

   /* shorty token should be gone now */
   cmsLog_debug("try to read shorty token back");
   memset(newBuf, 0, sizeof(newBuf));
   count = cmsPsp_get("shorty", newBuf, sizeof(newBuf));
   CuAssertIntEquals_Msg(tc, "shorty token should be gone", 0, count);


   cmsLog_debug("bigz token should still be present");
   memset(newBuf, 0, sizeof(newBuf));
   count = cmsPsp_get("bigz", newBuf, sizeof(newBuf));
   CuAssertIntEquals_Msg(tc, "bad ret code from read", 711, count);

   memset(buf3, 0xf0, sizeof(buf3));
   eq = bcmp(buf3, newBuf, sizeof(buf3));
   CuAssert(tc, "buffers not equal", (eq == 0));

   cmsLog_notice("passed.");
}


/*! \brief 32.1.6 Verify multiple writes to the same token name.
 * 
 
 * @param tc Test context.
 */
void setget5(CuTest *tc)
{
   UINT8 buf3[1024];
   UINT8 newBuf[BUFLEN_1024];
   SINT32 eq, count;
   CmsRet ret;

   cmsLog_notice("starting...");

   memset(buf3, 0xf0, sizeof(buf3));

   cmsLog_debug("write out token bigz with the same 711 bytes of data");
   ret = cmsPsp_set("bigz", buf3, 711);
   CuAssertIntEquals_Msg(tc, "write of biz failed", CMSRET_SUCCESS, ret);


   cmsLog_debug("read bigz token back and verify contents");
   memset(newBuf, 0, sizeof(newBuf));
   count = cmsPsp_get("bigz", newBuf, sizeof(newBuf));
   CuAssertIntEquals_Msg(tc, "bad ret code from read", 711, count);

   eq = bcmp(buf3, newBuf, 711);
   CuAssert(tc, "buffers not equal", (eq == 0));
   
   /*
    * Write to the same token, but now more data.
    */
   memset(buf3, 0xf1, sizeof(buf3));

   cmsLog_debug("write out token bigz with more data (803)");
   ret = cmsPsp_set("bigz", buf3, 803);
   CuAssertIntEquals_Msg(tc, "write of biz failed", CMSRET_SUCCESS, ret);


   cmsLog_debug("read bigz token back and verify contents");
   memset(newBuf, 0, sizeof(newBuf));
   count = cmsPsp_get("bigz", newBuf, sizeof(newBuf));
   CuAssertIntEquals_Msg(tc, "bad ret code from read", 803, count);

   eq = bcmp(buf3, newBuf, 803);
   CuAssert(tc, "buffers not equal", (eq == 0));


   /*
    * Write to the same token, but now less data.
    */
   memset(buf3, 0xf1, sizeof(buf3));

   cmsLog_debug("write out token bigz with less data (400)");
   ret = cmsPsp_set("bigz", buf3, 400);
   CuAssertIntEquals_Msg(tc, "write of biz failed", CMSRET_SUCCESS, ret);


   cmsLog_debug("read bigz token back and verify contents");
   memset(newBuf, 0, sizeof(newBuf));
   count = cmsPsp_get("bigz", newBuf, sizeof(newBuf));
   CuAssertIntEquals_Msg(tc, "bad ret code from read", 400, count);

   eq = bcmp(buf3, newBuf, 400);
   CuAssert(tc, "buffers not equal", (eq == 0));

   cmsLog_notice("passed.");
}

/*
 * Put this function at the bottom of the file.
 * It registers this suite of tests with the main tester.
 */
CuSuite *psp_GetSuite()
{
   CuSuite *suite = CuSuiteNew("psp");

   SUITE_ADD_TEST(suite, setget1);
   SUITE_ADD_TEST(suite, setget2);
   SUITE_ADD_TEST(suite, setget3);
   SUITE_ADD_TEST(suite, setget4);
   SUITE_ADD_TEST(suite, setget5);
   SUITE_ADD_TEST(suite, cleanup);

   return suite;
}
