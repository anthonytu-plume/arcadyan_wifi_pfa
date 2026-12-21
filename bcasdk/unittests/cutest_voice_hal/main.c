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
#include <signal.h>
#include <unistd.h>
#include "bcm_ulog.h"
#include "CuTest.h"

/* Whenever a new suite is defined, declare their "GetSuite" function here */
extern CuSuite * voiceGetSuite();

void RunAllTests(BcmuLogLevel logLevel)
{
   char tmp[64];
   int pid;
   FILE *p = NULL;
   CuString *output;
   CuSuite *allSuites;

   output = CuStringNew();
   allSuites = CuSuiteNew("all");


   /* add the platfrom test suite to allSuites */
   CuSuiteAddSuite(allSuites, voiceGetSuite());

   bcmuLog_setLevel(logLevel);

   /* run the suite */
   CuSuiteRun(allSuites);


   /* collect the results and print them */
   CuSuiteSummary(allSuites, output);
   CuSuiteDetails(allSuites, output);
   printf("%s\n", output->buffer);

   /* Sleep for 10 seconds to allow all tests to finish before killing voice app */
   sleep(10);
   snprintf(tmp, 63, "ps | grep \"voice -m\" > /tmp/voice_pid");
   system(tmp);
   p = fopen("/tmp/voice_pid", "r");
   if (p != NULL)
   {
      if (fgets(tmp, 63, p))
      { 
         pid = atoi(strtok(tmp, " "));
         printf("Killing PID %d\n", pid);
         kill(pid, SIGTERM);
      }
   }
   if (p)
      fclose(p);
   return;
}


void usage(char *progName)
{
   printf("usage: %s [-v num]\n", progName);
   printf("       v: set verbosity, where num==0 is LOG_ERROR, 1 is LOG_NOTICE, all others is LOG_DEBUG\n");
}


SINT32 main(int argc, char *argv[])
{
   BcmuLogLevel logLevel=BCMULOG_DEFAULT_LEVEL;
   SINT32 c, logLevelNum;

   while ((c = getopt(argc, argv, "v:")) != -1)
   {
      switch(c)
      {
      case 'v':
         logLevelNum = atoi(optarg);
         if (logLevelNum == 0)
         {
            logLevel = BCMULOG_LEVEL_ERR;
         }
         else if (logLevelNum == 1)
         {
            logLevel = BCMULOG_LEVEL_NOTICE;
         }
         else
         {
            logLevel = BCMULOG_LEVEL_DEBUG;
         }
         break;

      default:
         usage(argv[0]);
         exit(-1);
      }
   }

   RunAllTests(logLevel);

   return 0;
}
