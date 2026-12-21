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
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "bcm_retcodes.h"
#include "bcm_ulog.h"
#include "genutil_bcmstdlib_s.h"  // for strlcpy
#include "CuTest.h"


/* Whenever a new suite is defined, declare their "GetSuite" function here */
extern CuSuite * jsonHalClientGetSuite();

/* this var really belongs in suite_json_hal_client_dsl.c, but we need to
 * declare it here so we know the size.
 */
char configFile[1024];


void RunAllTests(BcmuLogLevel logLevel)
{

   CuString *output;
   CuSuite *allSuites;

   output = CuStringNew();
   allSuites = CuSuiteNew("all");


   /* add the platfrom test suite to allSuites */
   CuSuiteAddSuite(allSuites, jsonHalClientGetSuite());

   bcmuLog_setLevel(logLevel);

   /* run the suite */
   CuSuiteRun(allSuites);


   /* collect the results and print them */
   CuSuiteSummary(allSuites, output);
   CuSuiteDetails(allSuites, output);
   printf("%s\n", output->buffer);

   return;
}


void usage(char *progName)
{
   printf("usage: %s [-v num] configFile\n", progName);
   printf("       v: set verbosity, where 0 is LOG_ERROR, 1 is LOG_NOTICE, all others is LOG_DEBUG\n");
}

SINT32 main(int argc, char *argv[])
{
   SINT32 c;
   size_t rs = 0;
   int verbosity=0; /* default: BCMULOG_LEVEL_ERR */
   BcmuLogLevel logLevel=BCMULOG_LEVEL_ERR;

   while ((c = getopt(argc, argv, "v:")) != -1)
   {
      switch(c)
      {
      case 'v':
         verbosity = atoi(optarg);
         if (verbosity == 0)
         {
            logLevel = BCMULOG_LEVEL_ERR;
         }
         else if (verbosity == 1)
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

   // JSON HAL config file, used by json_hal_client_init
   rs = strlcpy(configFile, argv[argc-1], sizeof(configFile));
   if (rs >= sizeof(configFile))
   {
      printf("configfile path too long!\n");
      exit(-1);
   }

   RunAllTests(logLevel);

   return 0;
}
