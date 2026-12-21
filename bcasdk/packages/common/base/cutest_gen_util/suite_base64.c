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
#include "os_defs.h"
#include "bcm_ulog.h"
#include "CuTest.h"
#include "genutil_bcmstdlib_s.h"
#include "genutil_base64.h"


/* Verify a binary buffer of 6 can get encoded and decoded again.
 */
void encode_decode_1(CuTest *tc)
{
   UINT8 origBinaryBuffer[BUFLEN_32]={0};
   UINT32 origBinaryBufferLen=6;
   UINT8 *newBinaryBuffer=NULL;
   UINT32 i, newBinaryBufferLen=0;
   char *base64String=NULL;
   UBOOL8 mismatch = FALSE;
   SINT32 rc;

   bcmuLog_notice("starting...");

   /* fill our orig binary buffer with data */
   origBinaryBuffer[0] = 0x30;
   origBinaryBuffer[1] = 0x0;
   origBinaryBuffer[2] = 0xc;
   origBinaryBuffer[3] = 0xa1;
   origBinaryBuffer[4] = 0x37;
   origBinaryBuffer[5] = 0x38;

   rc = genUtl_b64EncodeMalloc(origBinaryBuffer, origBinaryBufferLen, &base64String);
   CuAssertIntEquals_Msg(tc, "encode failed", B64RET_SUCCESS, rc);

   bcmuLog_debug("encoded result=%s", base64String);

   /* now decode the encoded string.  We should get back the same data. */
   rc = genUtl_b64DecodeMalloc(base64String, &newBinaryBuffer, &newBinaryBufferLen);
   CuAssertIntEquals_Msg(tc, "decode failed", B64RET_SUCCESS, rc);

   CuAssertIntEquals_Msg(tc, "length mis-match", origBinaryBufferLen, newBinaryBufferLen);

   for (i=0; i < origBinaryBufferLen; i++)
   {
      if (origBinaryBuffer[i] != newBinaryBuffer[i])
      {
         bcmuLog_error("mismatch detected at index %i, got 0x%02x expected 0x%02x", i, newBinaryBuffer[i], origBinaryBuffer[i]);
         mismatch = TRUE;
      }
   }

   free(base64String);
   free(newBinaryBuffer);

   CuAssertIntEquals_Msg(tc, "mismatch detected", FALSE, mismatch);

   bcmuLog_notice("passed.");
}


/*  Verify a binary string can get encoded and decoded again
 *  using different characters and a non-multiple of 3 length.
 */
void encode_decode_2(CuTest *tc)
{
   UINT8 origBinaryBuffer[BUFLEN_32]={0};
   UINT32 origBinaryBufferLen=7;
   UINT8 *newBinaryBuffer=NULL;
   UINT32 i, newBinaryBufferLen=0;
   char *base64String=NULL;
   UBOOL8 mismatch = FALSE;
   SINT32 rc;

   bcmuLog_notice("starting...");

   /* fill our orig binary buffer with data */
   origBinaryBuffer[0] = 0xff;
   origBinaryBuffer[1] = 0x0;
   origBinaryBuffer[2] = 0x78;
   origBinaryBuffer[3] = 0xaf;
   origBinaryBuffer[4] = 0x2;
   origBinaryBuffer[5] = 0x17;
   origBinaryBuffer[6] = 0xe5;

   rc = genUtl_b64EncodeMalloc(origBinaryBuffer, origBinaryBufferLen, &base64String);
   CuAssertIntEquals_Msg(tc, "encode failed", B64RET_SUCCESS, rc);

   bcmuLog_debug("encoded result=%s", base64String);

   /* now decode the encoded string.  We should get back the same data. */
   rc = genUtl_b64DecodeMalloc(base64String, &newBinaryBuffer, &newBinaryBufferLen);
   CuAssertIntEquals_Msg(tc, "decode failed", B64RET_SUCCESS, rc);   
   CuAssertIntEquals_Msg(tc, "length mis-match", origBinaryBufferLen, newBinaryBufferLen);

   for (i=0; i < origBinaryBufferLen; i++)
   {
      if (origBinaryBuffer[i] != newBinaryBuffer[i])
      {
         bcmuLog_error("mismatch detected at index %i, got 0x%02x expected 0x%02x", i, newBinaryBuffer[i], origBinaryBuffer[i]);
         mismatch = TRUE;
      }
   }

   free(base64String);
   free(newBinaryBuffer);

   CuAssertIntEquals_Msg(tc, "mismatch detected", FALSE, mismatch);

   bcmuLog_notice("passed.");
}


/* Verify a binary string can get encoded and decoded again
 * using different characters and a non-multiple of 3 length.
 */
void encode_decode_3(CuTest *tc)
{
   UINT8 origBinaryBuffer[BUFLEN_32]={0};
   UINT32 origBinaryBufferLen=8;
   UINT8 *newBinaryBuffer=NULL;
   UINT32 i, newBinaryBufferLen=0;
   char *base64String=NULL;
   UBOOL8 mismatch = FALSE;
   SINT32 rc;

   bcmuLog_notice("starting...");

   /* fill our orig binary buffer with data */
   origBinaryBuffer[0] = 0xff;
   origBinaryBuffer[1] = 0x0;
   origBinaryBuffer[2] = 0x78;
   origBinaryBuffer[3] = 0x53;
   origBinaryBuffer[4] = 0x2;
   origBinaryBuffer[5] = 0x17;
   origBinaryBuffer[6] = 0xe5;
   origBinaryBuffer[7] = 0xd8;

   rc = genUtl_b64EncodeMalloc(origBinaryBuffer, origBinaryBufferLen, &base64String);
   CuAssertIntEquals_Msg(tc, "encode failed", B64RET_SUCCESS, rc);

   bcmuLog_debug("encoded result=%s", base64String);

   /* now decode the encoded string.  We should get back the same data. */
   rc = genUtl_b64DecodeMalloc(base64String, &newBinaryBuffer, &newBinaryBufferLen);
   CuAssertIntEquals_Msg(tc, "decode failed", B64RET_SUCCESS, rc);
   CuAssertIntEquals_Msg(tc, "length mis-match", origBinaryBufferLen, newBinaryBufferLen);

   for (i=0; i < origBinaryBufferLen; i++)
   {
      if (origBinaryBuffer[i] != newBinaryBuffer[i])
      {
         bcmuLog_error("mismatch detected at index %i, got 0x%02x expected 0x%02x", i, newBinaryBuffer[i], origBinaryBuffer[i]);
         mismatch = TRUE;
      }
   }

   free(base64String);
   free(newBinaryBuffer);

   CuAssertIntEquals_Msg(tc, "mismatch detected", FALSE, mismatch);

   bcmuLog_notice("passed.");
}


/*
 * Put this function at the bottom of the file.
 * It registers this suite of tests with the main tester.
 */
CuSuite *base64_GetSuite()
{
   CuSuite *suite = CuSuiteNew("base64");

   SUITE_ADD_TEST(suite, encode_decode_1);
   SUITE_ADD_TEST(suite, encode_decode_2);
   SUITE_ADD_TEST(suite, encode_decode_3);

   return suite;
}

